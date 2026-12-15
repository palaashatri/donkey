// G27-T1: the user-facing emulation API over the IR interpreter. The same
// machine `evaluate_ir` runs as the corpus oracle, with register presets, a
// register/memory read-back, and stops reported as outcome values.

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
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"

namespace {

using donkey::Architecture;
using donkey::BinaryImage;
using donkey::IrBlock;
using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrOperand;
using donkey::IrStatement;
using donkey::Section;

std::vector<std::byte> bytes_of(std::initializer_list<std::uint8_t> bytes) {
  std::vector<std::byte> out;
  out.reserve(bytes.size());
  for (const std::uint8_t byte : bytes) {
    out.push_back(static_cast<std::byte>(byte));
  }
  return out;
}

std::vector<std::byte> aarch64_bytes(std::initializer_list<std::uint32_t> words) {
  std::vector<std::byte> out;
  for (const std::uint32_t word : words) {
    for (int shift = 0; shift < 32; shift += 8) {
      out.push_back(static_cast<std::byte>((word >> shift) & 0xFF));
    }
  }
  return out;
}

BinaryImage synthetic_image(std::size_t size, Architecture architecture) {
  BinaryImage image;
  image.path = "<synthetic>";
  image.architecture = architecture;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = architecture == Architecture::AArch64 ? 64 : 64;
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

std::optional<IrFunction> lift_bytes(const std::vector<std::byte>& data,
                                     Architecture architecture) {
  BinaryImage image = synthetic_image(data.size(), architecture);
  auto analyzed = donkey::analyze(image, data);
  if (!analyzed || analyzed.value().functions.empty()) {
    return std::nullopt;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  if (!lifted || !donkey::verify_ir(lifted.value())) {
    return std::nullopt;
  }
  return lifted.value();
}

std::optional<std::uint64_t> register_value(const donkey::IrEmulationOutcome& outcome,
                                            const std::string& name) {
  for (const donkey::IrRegisterValue& reg : outcome.registers) {
    if (reg.name == name) {
      return reg.value;
    }
  }
  return std::nullopt;
}

IrStatement make_statement(IrOp op, std::uint64_t source_address) {
  IrStatement statement;
  statement.op = op;
  statement.source_address = source_address;
  statement.width = 8;
  return statement;
}

IrStatement assign_rax(std::uint64_t value, std::uint64_t source_address) {
  IrStatement statement = make_statement(IrOp::Assign, source_address);
  statement.dest = IrOperand::register_ref("rax", 8);
  statement.a = IrOperand::constant_value(value, 8);
  return statement;
}

IrStatement return_rax(std::uint64_t source_address) {
  IrStatement statement = make_statement(IrOp::Return, source_address);
  statement.a = IrOperand::register_ref("rax", 8);
  return statement;
}

IrFunction hand_function() {
  IrFunction function;
  function.address = 0x1000;
  function.name = "hand_function";
  function.return_width = 8;
  IrBlock block;
  block.address = 0x1000;
  function.blocks.push_back(std::move(block));
  return function;
}

donkey::IrEmulationOptions x86_options() {
  donkey::IrEmulationOptions options;
  options.eval.architecture = Architecture::X86_64;
  options.eval.convention = donkey::IrCallingConvention::SysV64;
  return options;
}

}  // namespace

TEST(Emulation, ReturnsTheSameValueAndMemoryAsEvaluateIr) {
  // mov rax, rdi; add rax, rsi; mov [rdx], rax; ret
  const auto data = bytes_of({0x48, 0x89, 0xf8, 0x48, 0x01, 0xf0, 0x48, 0x89, 0x02, 0xc3});
  const auto lifted = lift_bytes(data, Architecture::X86_64);
  ASSERT_TRUE(lifted.has_value());
  constexpr std::uint64_t kBuffer = 0x200000;

  donkey::IrEvalOptions eval_options;
  eval_options.architecture = Architecture::X86_64;
  eval_options.convention = donkey::IrCallingConvention::SysV64;
  const std::uint64_t arguments[] = {40, 2, kBuffer};
  donkey::IrEvalMemory oracle_memory;
  ASSERT_TRUE(oracle_memory.add_region(kBuffer, std::vector<std::uint8_t>(16, 0)));
  auto oracle = donkey::evaluate_ir(*lifted, arguments, oracle_memory, eval_options);
  ASSERT_TRUE(oracle.has_value()) << oracle.diagnostic().code;
  EXPECT_EQ(oracle.value().return_value, 42U);

  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(kBuffer, std::vector<std::uint8_t>(16, 0)));
  donkey::IrEmulationOptions options = x86_options();
  options.initial_registers = {{"rdi", 40, 8}, {"rsi", 2, 8}, {"rdx", kBuffer, 8}};
  auto outcome = donkey::emulate_ir(*lifted, {}, memory, options);
  ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
  const donkey::IrEmulationOutcome& result = outcome.value();
  EXPECT_EQ(result.stop, donkey::IrEmulationStop::Returned);
  ASSERT_TRUE(result.return_value.has_value());
  EXPECT_EQ(*result.return_value, oracle.value().return_value);
  EXPECT_EQ(result.steps, oracle.value().steps);
  EXPECT_EQ(register_value(result, "rax"), std::optional<std::uint64_t>(42));
  // The stored value landed in both memories, and only in the buffer.
  const auto* oracle_bytes = oracle_memory.region(kBuffer);
  const auto* bytes = memory.region(kBuffer);
  ASSERT_NE(oracle_bytes, nullptr);
  ASSERT_NE(bytes, nullptr);
  EXPECT_EQ(*bytes, *oracle_bytes);
  EXPECT_EQ((*bytes)[0], 42);
  // The reported write is the one changed byte, at the buffer.
  ASSERT_EQ(result.memory_writes.size(), 1U);
  EXPECT_EQ(result.memory_writes[0].address, kBuffer);
  EXPECT_EQ(result.memory_writes[0].bytes, std::vector<std::uint8_t>{42});
  EXPECT_FALSE(result.memory_writes_truncated);
  // Region enumeration (M2) sees the buffer and the evaluator's stack.
  EXPECT_GE(memory.mapped_bytes(), 16U);
  bool saw_buffer = false;
  for (const auto& info : memory.regions()) {
    if (info.base == kBuffer) {
      saw_buffer = true;
      EXPECT_TRUE(info.writable);
      EXPECT_EQ(info.size, 16U);
    }
  }
  EXPECT_TRUE(saw_buffer);
}

TEST(Emulation, ReturnsTheSameValueOnAArch64) {
  // add x0, x0, x1; ret
  const auto data = aarch64_bytes({0x8b010000, 0xd65f03c0});
  const auto lifted = lift_bytes(data, Architecture::AArch64);
  ASSERT_TRUE(lifted.has_value());

  donkey::IrEmulationOptions options;
  options.eval.architecture = Architecture::AArch64;
  options.eval.convention = donkey::IrCallingConvention::Aapcs64;
  options.initial_registers = {{"x0", 40, 8}, {"x1", 2, 8}};
  donkey::IrEvalMemory memory;
  auto outcome = donkey::emulate_ir(*lifted, {}, memory, options);
  ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
  const donkey::IrEmulationOutcome& result = outcome.value();
  EXPECT_EQ(result.stop, donkey::IrEmulationStop::Returned);
  ASSERT_TRUE(result.return_value.has_value());
  EXPECT_EQ(*result.return_value, 42U);
  EXPECT_EQ(register_value(result, "x0"), std::optional<std::uint64_t>(42));
}

TEST(Emulation, StoppedRunReportsItsRegistersAndStop) {
  {
    IrFunction function = hand_function();
    function.blocks[0].statements.push_back(assign_rax(5, 0x1000));
    IrStatement unsupported = make_statement(IrOp::Unsupported, 0x1004);
    unsupported.text = "mystery op";
    function.blocks[0].statements.push_back(unsupported);
    function.blocks[0].statements.push_back(return_rax(0x1005));

    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, x86_options());
    ASSERT_TRUE(outcome.has_value());
    const donkey::IrEmulationOutcome& result = outcome.value();
    EXPECT_EQ(result.stop, donkey::IrEmulationStop::Unsupported);
    EXPECT_EQ(result.code, "ir.eval_unsupported");
    EXPECT_NE(result.message.find("mystery op"), std::string::npos);
    EXPECT_FALSE(result.return_value.has_value());
    EXPECT_EQ(result.source_address, 0x1004U);
    EXPECT_EQ(result.block, 0U);
    EXPECT_EQ(result.statement, 1U);
    EXPECT_EQ(result.steps, 2U);
    // The register written before the stop is reported, not discarded.
    EXPECT_EQ(register_value(result, "rax"), std::optional<std::uint64_t>(5));
  }
  {
    IrFunction function = hand_function();
    IrStatement branch = make_statement(IrOp::Branch, 0x1000);
    branch.a = IrOperand::block_ref(0);
    function.blocks[0].statements.push_back(branch);

    donkey::IrEmulationOptions options = x86_options();
    options.eval.max_steps = 5;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value());
    const donkey::IrEmulationOutcome& result = outcome.value();
    EXPECT_EQ(result.stop, donkey::IrEmulationStop::StepLimit);
    EXPECT_EQ(result.code, "ir.eval_step_limit");
    EXPECT_EQ(result.steps, 5U);
    EXPECT_EQ(result.source_address, 0x1000U);
    EXPECT_EQ(result.block, 0U);
    EXPECT_EQ(result.statement, 0U);
  }
}

TEST(Emulation, OutOfBoundsReadStopsWithMemoryDiagnostic) {
  IrFunction function = hand_function();
  IrStatement load = make_statement(IrOp::Load, 0x1000);
  load.dest = IrOperand::register_ref("rax", 8);
  load.a = IrOperand::memory_reference("", "", 1, 0x7f000000, 8);
  function.blocks[0].statements.push_back(load);
  function.blocks[0].statements.push_back(return_rax(0x1004));

  donkey::IrEvalMemory memory;
  auto outcome = donkey::emulate_ir(function, {}, memory, x86_options());
  ASSERT_TRUE(outcome.has_value());
  const donkey::IrEmulationOutcome& result = outcome.value();
  EXPECT_EQ(result.stop, donkey::IrEmulationStop::Memory);
  EXPECT_EQ(result.code, "ir.eval_memory");
  EXPECT_FALSE(result.return_value.has_value());
}

TEST(Emulation, RefusesBadPresetsBeforeRunning) {
  IrFunction function = hand_function();
  function.blocks[0].statements.push_back(return_rax(0x1000));

  const auto refuse = [&](const std::vector<donkey::IrRegisterValue>& presets, Architecture arch,
                          bool caller_stack, const std::vector<std::uint64_t>& arguments,
                          const std::string& code) {
    donkey::IrEmulationOptions options = x86_options();
    options.eval.architecture = arch;
    if (arch == Architecture::AArch64) {
      options.eval.convention = donkey::IrCallingConvention::Aapcs64;
    }
    // Element by element: GCC 13 at -O2 reports a false null dereference for the vector copy.
    options.initial_registers.clear();
    for (const donkey::IrRegisterValue& preset : presets) {
      options.initial_registers.push_back(preset);
    }
    options.caller_provided_stack = caller_stack;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, arguments, memory, options);
    ASSERT_FALSE(outcome.has_value()) << "preset unexpectedly accepted";
    EXPECT_EQ(outcome.diagnostic().code, code);
  };

  refuse({{"bogusreg", 1, 8}}, Architecture::X86_64, false, {}, "emulation.invalid_register");
  refuse({{"rax", 1, 8}, {"eax", 2, 4}}, Architecture::X86_64, false, {},
         "emulation.invalid_register");
  refuse({{"rax", 1, 3}}, Architecture::X86_64, false, {}, "emulation.invalid_register_width");
  refuse({{"__stack_chk_guard", 1, 8}}, Architecture::X86_64, false, {},
         "emulation.invalid_register");
  refuse({{"xzr", 1, 8}}, Architecture::AArch64, false, {}, "emulation.invalid_register");
  // With a caller-provided stack no stack argument is placed, so arguments
  // past the six System V registers are refused before anything runs.
  refuse({}, Architecture::X86_64, true, {1, 2, 3, 4, 5, 6, 7}, "emulation.too_many_arguments");

  // The memory bounds are checked from the headers, before copying.
  BinaryImage big;
  Section huge;
  huge.name = ".huge";
  huge.virtual_size = 300ULL * 1024ULL * 1024ULL;
  big.sections.push_back(huge);
  auto bounds = donkey::emulation_memory_bounds(big, 64 * 1024, 0);
  ASSERT_FALSE(bounds);
  EXPECT_EQ(bounds.diagnostic().code, "emulation.section_too_large");
  EXPECT_NE(bounds.diagnostic().message.find(".huge"), std::string::npos);

  BinaryImage total;
  Section first;
  first.name = ".a";
  first.virtual_size = 200ULL * 1024ULL * 1024ULL;
  Section second;
  second.name = ".b";
  second.virtual_size = 200ULL * 1024ULL * 1024ULL;
  Section third;
  third.name = ".c";
  third.virtual_size = 200ULL * 1024ULL * 1024ULL;
  total.sections = {first, second, third};
  bounds = donkey::emulation_memory_bounds(total, 64 * 1024, 0);
  ASSERT_FALSE(bounds);
  EXPECT_EQ(bounds.diagnostic().code, "emulation.memory_too_large");

  BinaryImage small;
  Section tiny;
  tiny.name = ".text";
  tiny.virtual_size = 1024;
  small.sections.push_back(tiny);
  EXPECT_TRUE(donkey::emulation_memory_bounds(small, 64 * 1024, 0));
}

TEST(Emulation, CallerStackIsNotOverwritten) {
  // rax = *(u64 *)rsp; return rax;
  IrFunction function = hand_function();
  IrStatement load = make_statement(IrOp::Load, 0x1000);
  load.dest = IrOperand::register_ref("rax", 8);
  load.a = IrOperand::memory_reference("rsp", "", 1, 0, 8);
  function.blocks[0].statements.push_back(load);
  function.blocks[0].statements.push_back(return_rax(0x1004));

  constexpr std::uint64_t kStack = 0x300000;
  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(kStack, std::vector<std::uint8_t>(64, 0)));
  ASSERT_TRUE(memory.write(kStack, 8, 0x1122334455667788ULL));
  const std::vector<std::uint8_t> before = *memory.region(kStack);

  donkey::IrEmulationOptions options = x86_options();
  options.caller_provided_stack = true;
  options.initial_registers = {{"rsp", kStack, 8}};
  auto outcome = donkey::emulate_ir(function, {}, memory, options);
  ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
  const donkey::IrEmulationOutcome& result = outcome.value();
  EXPECT_EQ(result.stop, donkey::IrEmulationStop::Returned);
  ASSERT_TRUE(result.return_value.has_value());
  EXPECT_EQ(*result.return_value, 0x1122334455667788ULL);
  EXPECT_EQ(register_value(result, "rsp"), std::optional<std::uint64_t>(kStack));
  // No stack region was created and no fake return address was written: the
  // caller's bytes are exactly as they were, and nothing was written.
  EXPECT_EQ(memory.regions().size(), 1U);
  EXPECT_EQ(memory.mapped_bytes(), 64U);
  ASSERT_NE(memory.region(kStack), nullptr);
  EXPECT_EQ(*memory.region(kStack), before);
  EXPECT_TRUE(result.memory_writes.empty());
}

TEST(Emulation, PresetWidthFourZeroExtendsAndSnapshotExcludesTemporaries) {
  IrFunction function = hand_function();
  IrStatement temporary = make_statement(IrOp::Assign, 0x1000);
  temporary.dest = IrOperand::register_ref("var_0", 8);
  temporary.a = IrOperand::constant_value(9, 8);
  function.blocks[0].statements.push_back(temporary);
  IrStatement copy = make_statement(IrOp::Assign, 0x1004);
  copy.dest = IrOperand::register_ref("rax", 8);
  copy.a = IrOperand::register_ref("var_0", 8);
  function.blocks[0].statements.push_back(copy);
  function.blocks[0].statements.push_back(return_rax(0x1008));

  donkey::IrEvalMemory memory;
  auto outcome = donkey::emulate_ir(function, {}, memory, x86_options());
  ASSERT_TRUE(outcome.has_value());
  ASSERT_TRUE(outcome.value().return_value.has_value());
  EXPECT_EQ(*outcome.value().return_value, 9U);
  EXPECT_FALSE(register_value(outcome.value(), "var_0").has_value());

  // A 4-byte preset of eax zero-extends rax, as a 32-bit write does.
  IrFunction returns_rax = hand_function();
  returns_rax.blocks[0].statements.push_back(return_rax(0x1000));
  donkey::IrEmulationOptions options = x86_options();
  options.initial_registers = {{"eax", 0xffffffffULL, 4}};
  donkey::IrEvalMemory again;
  auto wide = donkey::emulate_ir(returns_rax, {}, again, options);
  ASSERT_TRUE(wide.has_value());
  ASSERT_TRUE(wide.value().return_value.has_value());
  EXPECT_EQ(*wide.value().return_value, 0xffffffffULL);
  EXPECT_EQ(register_value(wide.value(), "rax"), std::optional<std::uint64_t>(0xffffffffULL));

  // r8d is the same canonical register as r8, at width 4.
  donkey::IrEmulationOptions r8_options = x86_options();
  r8_options.initial_registers = {{"r8d", 7, 4}};
  donkey::IrEvalMemory r8_memory;
  auto r8 = donkey::emulate_ir(returns_rax, {}, r8_memory, r8_options);
  ASSERT_TRUE(r8.has_value()) << r8.diagnostic().code;
  EXPECT_EQ(register_value(r8.value(), "r8"), std::optional<std::uint64_t>(7));
}

TEST(Emulation, RefusesNonCanonicalSpellingsWrappingRangesAndOverCapStacks) {
  IrFunction returns_rax = hand_function();
  returns_rax.blocks[0].statements.push_back(return_rax(0x1000));

  // r08 is a second spelling of r8: refused, so the preset cannot be written to a name
  // that IR never reads.
  donkey::IrEmulationOptions options = x86_options();
  options.initial_registers = {{"r08", 7, 8}};
  donkey::IrEvalMemory memory;
  auto refused = donkey::emulate_ir(returns_rax, {}, memory, options);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "emulation.invalid_register");

  // A range that runs past the top of the address space is refused, not wrapped.
  donkey::IrEvalMemory wrap;
  EXPECT_FALSE(wrap.add_region(~0ULL, std::vector<std::uint8_t>(1, 0)));
  EXPECT_TRUE(wrap.add_region(~0ULL - 1, std::vector<std::uint8_t>(1, 0)));

  // The stack alone over the 512 MiB cap is refused, with or without sections.
  const BinaryImage empty = synthetic_image(0, Architecture::X86_64);
  EXPECT_FALSE(
      static_cast<bool>(donkey::emulation_memory_bounds(empty, 512ULL * 1024ULL * 1024ULL + 1, 0)));
  EXPECT_TRUE(static_cast<bool>(donkey::emulation_memory_bounds(empty, 64 * 1024, 0)));
}

TEST(Emulation, MemoryWritesAreCappedAndFlagged) {
  // mov rax, 0x0101010101010101; test esi, esi; je done;
  // loop: mov [rdi], rax; add rdi, 8; sub esi, 1; jne loop; done: ret
  const auto data = bytes_of({0x48, 0xb8, 0x01, 0x01, 0x01, 0x01, 0x01,
                              0x01, 0x01, 0x01, 0x85, 0xf6, 0x74, 0x0c,  // je done (+12)
                              0x48, 0x89, 0x07,                          // mov [rdi], rax
                              0x48, 0x83, 0xc7, 0x08,                    // add rdi, 8
                              0x83, 0xee, 0x01,                          // sub esi, 1
                              0x75, 0xf4,                                // jne loop (-12)
                              0xc3});                                    // done: ret
  const auto lifted = lift_bytes(data, Architecture::X86_64);
  ASSERT_TRUE(lifted.has_value());
  constexpr std::uint64_t kBuffer = 0x200000;
  constexpr std::size_t kCount = 70000;
  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(kBuffer, std::vector<std::uint8_t>(kCount * 8, 0)));
  donkey::IrEmulationOptions options = x86_options();
  options.initial_registers = {{"rdi", kBuffer, 8}, {"rsi", kCount, 8}};
  auto outcome = donkey::emulate_ir(*lifted, {}, memory, options);
  ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
  const donkey::IrEmulationOutcome& result = outcome.value();
  EXPECT_EQ(result.stop, donkey::IrEmulationStop::Returned);
  // Every stored byte differs from the zero buffer: 560,000 changed bytes,
  // reported up to the 64 KiB cap and flagged as truncated.
  std::size_t reported = 0;
  for (const auto& write : result.memory_writes) {
    reported += write.bytes.size();
  }
  EXPECT_EQ(reported, 64U * 1024U);
  EXPECT_TRUE(result.memory_writes_truncated);
}
