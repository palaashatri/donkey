#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/stack_delta.h"

namespace {

using donkey::Architecture;
using donkey::BinaryImage;
using donkey::IrBlock;
using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrOperand;
using donkey::IrStatement;
using donkey::Section;
using donkey::StackDelta;
using donkey::StackDeltas;

BinaryImage synthetic_image(std::size_t size) {
  BinaryImage image;
  image.path = "<synthetic>";
  image.architecture = Architecture::X86_64;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = size;
  image.entry_point = 0x1000;
  Section section;
  section.id = donkey::SectionId{1};
  section.name = ".text";
  section.type = "synthetic";
  section.file_offset = 0;
  section.file_size = size;
  section.address = 0x1000;
  section.virtual_size = size;
  section.readable = true;
  section.executable = true;
  section.has_file_data = true;
  image.sections.push_back(section);
  donkey::Segment segment;
  segment.index = 0;
  segment.name = ".text";
  segment.file_offset = 0;
  segment.file_size = size;
  segment.virtual_address = 0x1000;
  segment.virtual_size = size;
  segment.readable = true;
  segment.executable = true;
  image.segments.push_back(segment);
  return image;
}

std::vector<std::byte> bytes_of(std::initializer_list<std::uint8_t> values) {
  std::vector<std::byte> out;
  out.reserve(values.size());
  for (const std::uint8_t value : values) {
    out.push_back(static_cast<std::byte>(value));
  }
  return out;
}

IrStatement make_statement(IrOp op, IrOperand dest, IrOperand a = IrOperand{},
                           IrOperand b = IrOperand{}, std::uint64_t address = 0) {
  IrStatement statement;
  statement.op = op;
  statement.dest = std::move(dest);
  statement.a = std::move(a);
  statement.b = std::move(b);
  statement.width = 8;
  statement.source_address = address;
  return statement;
}

IrStatement branch_to(std::uint32_t block, std::uint64_t address = 0) {
  IrStatement statement = make_statement(IrOp::Branch, IrOperand{}, IrOperand::block_ref(block));
  statement.source_address = address;
  return statement;
}

IrStatement conditional_branch_to(std::uint32_t block, std::uint64_t address = 0) {
  IrStatement statement = make_statement(IrOp::CondBranch, IrOperand{});
  statement.b = IrOperand::block_ref(block);
  statement.source_address = address;
  return statement;
}

IrStatement return_statement(std::uint64_t address = 0) {
  return make_statement(IrOp::Return, IrOperand{}, IrOperand{}, IrOperand{}, address);
}

IrOperand stack_register(std::string name = "rsp") {
  return IrOperand::register_ref(std::move(name), 8);
}

}  // namespace

TEST(StackDelta, PushPopAndCallAtEachInstruction) {
  // push rbp; mov rbp, rsp; call 0x2000; pop rbp; ret
  const auto data = bytes_of({
      0x55,                          // 0x1000 push rbp
      0x48, 0x89, 0xe5,              // 0x1001 mov rbp, rsp
      0xe8, 0xf7, 0x0f, 0x00, 0x00,  // 0x1004 call 0x2000
      0x5d,                          // 0x1009 pop rbp
      0xc3,                          // 0x100a ret
  });
  const BinaryImage image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());
  donkey::LiftOptions options;
  options.run_passes = false;  // the lifter's own push/pop lowering
  auto lifted =
      donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front(), options);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;

  const StackDeltas deltas = donkey::stack_deltas(lifted.value(), Architecture::X86_64);
  EXPECT_EQ(deltas.return_address_size, 8);
  EXPECT_TRUE(deltas.complete);

  // push: the instruction starts at 0 and ends at -8, though its store runs at -8.
  ASSERT_TRUE(deltas.before_instruction(0x1000).has_value());
  ASSERT_TRUE(deltas.after_instruction(0x1000).has_value());
  EXPECT_EQ(*deltas.before_instruction(0x1000), 0);
  EXPECT_EQ(*deltas.after_instruction(0x1000), -8);
  // mov rbp, rsp: the frame pointer is at -8 from the next statement on.
  EXPECT_EQ(*deltas.before_instruction(0x1001), -8);
  EXPECT_EQ(*deltas.after_instruction(0x1001), -8);
  // The call sees rsp at -8 and its callee starts 8 bytes lower (the return address).
  ASSERT_TRUE(deltas.before_instruction(0x1004).has_value());
  EXPECT_EQ(*deltas.before_instruction(0x1004), -8);
  ASSERT_TRUE(deltas.callee_entry(0x1004).has_value());
  EXPECT_EQ(*deltas.callee_entry(0x1004), -16);
  // pop restores rsp, and ret sees it back at the entry value.
  EXPECT_EQ(*deltas.before_instruction(0x1009), -8);
  EXPECT_EQ(*deltas.after_instruction(0x1009), 0);
  EXPECT_EQ(*deltas.before_instruction(0x100a), 0);
}

TEST(StackDelta, DifferentDeltasAtAJoinAreUnknown) {
  IrFunction function;
  function.blocks.resize(4);
  function.blocks[0].statements.push_back(make_statement(
      IrOp::Sub, stack_register(), stack_register(), IrOperand::constant_value(8, 8), 0x1000));
  function.blocks[0].statements.push_back(conditional_branch_to(2, 0x1001));
  function.blocks[1].statements.push_back(make_statement(
      IrOp::Sub, stack_register(), stack_register(), IrOperand::constant_value(8, 8), 0x1010));
  function.blocks[1].statements.push_back(branch_to(3, 0x1011));
  function.blocks[2].statements.push_back(branch_to(3, 0x1020));
  function.blocks[3].statements.push_back(make_statement(
      IrOp::Add, stack_register(), stack_register(), IrOperand::constant_value(8, 8), 0x1030));
  function.blocks[3].statements.push_back(return_statement(0x1031));

  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::X86_64);
  // The two predecessors reach the join at -16 and -8: neither value is kept.
  ASSERT_NE(deltas.statement(3, 0), nullptr);
  EXPECT_FALSE(deltas.statement(3, 0)->before.has_value());
  EXPECT_FALSE(deltas.statement(3, 0)->after.has_value());
  EXPECT_FALSE(deltas.complete);
}

TEST(StackDelta, AArch64SpHasNoReturnAddress) {
  IrFunction function;
  function.blocks.resize(1);
  function.blocks[0].statements.push_back(make_statement(IrOp::Sub, stack_register("sp"),
                                                         stack_register("sp"),
                                                         IrOperand::constant_value(16, 8), 0x1000));
  function.blocks[0].statements.push_back(make_statement(
      IrOp::Assign, IrOperand::register_ref("x29", 8), stack_register("sp"), IrOperand{}, 0x1001));
  function.blocks[0].statements.push_back(make_statement(
      IrOp::Call, IrOperand{}, IrOperand::constant_value(0x2000, 8), IrOperand{}, 0x1004));
  function.blocks[0].statements.push_back(make_statement(IrOp::Add, stack_register("sp"),
                                                         stack_register("sp"),
                                                         IrOperand::constant_value(16, 8), 0x1008));
  function.blocks[0].statements.push_back(return_statement(0x100c));

  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::AArch64);
  EXPECT_EQ(deltas.return_address_size, 0);
  EXPECT_EQ(*deltas.before_instruction(0x1004), -16);
  // AArch64 pushes nothing for a call: the callee's sp is the caller's.
  ASSERT_TRUE(deltas.callee_entry(0x1004).has_value());
  EXPECT_EQ(*deltas.callee_entry(0x1004), -16);
  // x29 was set to sp after the subtraction.
  ASSERT_GT(deltas.frame_pointer[0].size(), 2U);
  EXPECT_EQ(deltas.frame_pointer[0][2], std::optional<std::int64_t>(-16));
  EXPECT_EQ(*deltas.before_instruction(0x100c), 0);
}

TEST(StackDelta, LeaOfAConstantAdjustsTheStackAndFramePointer) {
  // lea rsp, [rsp - 8]; lea rbp, [rsp + 16]; lea rsp, [rbp - 8]; ret
  IrFunction function;
  function.blocks.resize(1);
  auto& statements = function.blocks[0].statements;
  statements.push_back(make_statement(IrOp::Lea, stack_register(),
                                      IrOperand::memory_reference("rsp", "", 1, -8, 8), IrOperand{},
                                      0x1000));
  statements.push_back(make_statement(IrOp::Lea, IrOperand::register_ref("rbp", 8),
                                      IrOperand::memory_reference("rsp", "", 1, 16, 8), IrOperand{},
                                      0x1001));
  statements.push_back(make_statement(IrOp::Lea, stack_register(),
                                      IrOperand::memory_reference("rbp", "", 1, -8, 8), IrOperand{},
                                      0x1002));
  statements.push_back(return_statement(0x1003));

  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::X86_64);
  EXPECT_TRUE(deltas.complete);
  EXPECT_EQ(*deltas.before_instruction(0x1000), 0);
  EXPECT_EQ(*deltas.after_instruction(0x1000), -8);
  EXPECT_EQ(*deltas.before_instruction(0x1001), -8);
  EXPECT_EQ(*deltas.after_instruction(0x1001), -8);
  // The frame pointer is 8 from the second lea on: rsp was -8 and the lea adds 16.
  ASSERT_GT(deltas.frame_pointer[0].size(), 2U);
  EXPECT_EQ(deltas.frame_pointer[0][2], std::optional<std::int64_t>(8));
  // lea rsp, [rbp - 8] is 8 - 8.
  EXPECT_EQ(*deltas.after_instruction(0x1002), 0);
  EXPECT_EQ(*deltas.before_instruction(0x1003), 0);
}

TEST(StackDelta, LeaThroughAnIndexIsUnknown) {
  // lea rsp, [rsp + rax * 8]: the index is not a constant the dataflow knows.
  IrFunction function;
  function.blocks.resize(1);
  function.blocks[0].statements.push_back(
      make_statement(IrOp::Lea, stack_register(),
                     IrOperand::memory_reference("rsp", "rax", 8, 0, 8), IrOperand{}, 0x1000));
  function.blocks[0].statements.push_back(return_statement(0x1001));
  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::X86_64);
  EXPECT_FALSE(deltas.complete);
  EXPECT_FALSE(deltas.statement(0, 0)->after.has_value());
}

TEST(StackDelta, LeaveRestoresTheStackFromTheFramePointer) {
  IrFunction function;
  function.blocks.resize(1);
  auto& statements = function.blocks[0].statements;
  statements.push_back(make_statement(IrOp::Sub, stack_register(), stack_register(),
                                      IrOperand::constant_value(8, 8), 0x1000));
  statements.push_back(make_statement(IrOp::Store, IrOperand::memory_reference("rsp", "", 1, 0, 8),
                                      IrOperand::register_ref("rbp", 8), IrOperand{}, 0x1000));
  statements.push_back(make_statement(IrOp::Assign, IrOperand::register_ref("rbp", 8),
                                      stack_register(), IrOperand{}, 0x1001));
  statements.push_back(make_statement(IrOp::Sub, stack_register(), stack_register(),
                                      IrOperand::constant_value(16, 8), 0x1004));
  // leave: rsp = rbp; rbp = [rsp]; rsp = rsp + 8
  statements.push_back(make_statement(IrOp::Assign, stack_register(),
                                      IrOperand::register_ref("rbp", 8), IrOperand{}, 0x1007));
  statements.push_back(make_statement(IrOp::Load, IrOperand::register_ref("rbp", 8),
                                      IrOperand::memory_reference("rsp", "", 1, 0, 8), IrOperand{},
                                      0x1008));
  statements.push_back(make_statement(IrOp::Add, stack_register(), stack_register(),
                                      IrOperand::constant_value(8, 8), 0x1009));
  statements.push_back(return_statement(0x100a));

  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::X86_64);
  EXPECT_EQ(*deltas.before_instruction(0x1007), -24);
  EXPECT_EQ(*deltas.before_instruction(0x1008), -8);
  EXPECT_EQ(*deltas.before_instruction(0x1009), -8);
  EXPECT_EQ(*deltas.before_instruction(0x100a), 0);
  // The frame pointer is known before leave and forgotten by the load from the stack.
  EXPECT_EQ(deltas.frame_pointer[0][3], std::optional<std::int64_t>(-8));
  EXPECT_EQ(deltas.frame_pointer[0][4], std::optional<std::int64_t>(-8));
  EXPECT_FALSE(deltas.frame_pointer[0][6].has_value());
  EXPECT_TRUE(deltas.complete);
}

TEST(StackDelta, SignedOverflowBecomesUnknownWithoutUndefinedBehavior) {
  // sub rsp, 0x7fffffffffffffff; sub rsp, 2; call 0x2000; ret
  IrFunction function;
  function.blocks.resize(1);
  auto& statements = function.blocks[0].statements;
  statements.push_back(make_statement(IrOp::Sub, stack_register(), stack_register(),
                                      IrOperand::constant_value(0x7fffffffffffffffULL, 8), 0x1000));
  statements.push_back(make_statement(IrOp::Sub, stack_register(), stack_register(),
                                      IrOperand::constant_value(2, 8), 0x1001));
  statements.push_back(make_statement(IrOp::Call, IrOperand{}, IrOperand::constant_value(0x2000, 8),
                                      IrOperand{}, 0x1002));
  statements.push_back(return_statement(0x1003));

  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::X86_64);
  EXPECT_FALSE(deltas.complete);
  EXPECT_EQ(deltas.before_instruction(0x1001), std::optional<std::int64_t>(-0x7fffffffffffffffLL));
  EXPECT_FALSE(deltas.after_instruction(0x1001).has_value());
  EXPECT_FALSE(deltas.callee_entry(0x1002).has_value());
}

TEST(StackDelta, NegativeAddImmediateStillTracksAndCalleeEntryChecksUnderflow) {
  // add rsp, -16; sub rsp, 0x7ffffffffffffff0 (hits INT64_MIN); call 0x2000 (callee_entry would
  // underflow INT64_MIN - 8 -> unknown); ret
  IrFunction function;
  function.blocks.resize(1);
  auto& statements = function.blocks[0].statements;
  statements.push_back(make_statement(IrOp::Add, stack_register(), stack_register(),
                                      IrOperand::constant_value(0xfffffffffffffff0ULL, 8), 0x1000));
  statements.push_back(make_statement(IrOp::Sub, stack_register(), stack_register(),
                                      IrOperand::constant_value(0x7ffffffffffffff0ULL, 8), 0x1001));
  statements.push_back(make_statement(IrOp::Call, IrOperand{}, IrOperand::constant_value(0x2000, 8),
                                      IrOperand{}, 0x1002));
  statements.push_back(return_statement(0x1003));

  const StackDeltas deltas = donkey::stack_deltas(function, Architecture::X86_64);
  EXPECT_TRUE(deltas.complete);
  EXPECT_EQ(deltas.after_instruction(0x1000), std::optional<std::int64_t>(-16));
  EXPECT_EQ(deltas.before_instruction(0x1002),
            std::optional<std::int64_t>(-0x7fffffffffffffffLL - 1LL));
  EXPECT_FALSE(deltas.callee_entry(0x1002).has_value());
}
