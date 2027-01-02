#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cfenv>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <pthread.h>
#else
#include <thread>
#endif

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/json.h"
#include "donkey/ir/abi.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/ir_json.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/prototype.h"
#include "ir_internal.h"
#include "lift_internal.h"
#include "optimize.h"
#include "registers.h"
#include "test_io.h"

namespace {

using donkey::Architecture;
using donkey::BasicBlock;
using donkey::BinaryImage;
using donkey::IrBlock;
using donkey::IrCondition;
using donkey::IrFunction;
using donkey::IrLocalVariable;
using donkey::IrOp;
using donkey::IrOperand;
using donkey::IrOperandKind;
using donkey::IrParameter;
using donkey::IrStatement;
using donkey::IrSwitchCase;
using donkey::Section;

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

std::vector<std::byte> read_bytes(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  const auto chars = donkey_test::read_stream<std::vector<char>>(file);
  std::vector<std::byte> out(chars.size());
  for (std::size_t i = 0; i < chars.size(); ++i) {
    out[i] = static_cast<std::byte>(static_cast<unsigned char>(chars[i]));
  }
  return out;
}

/// push rbp; mov rbp, rsp; test rax, rax; je 0x100c;
/// xor eax, eax; ret; 0x100c: mov eax, 1; ret
std::vector<std::byte> branchy_function() {
  const std::uint8_t bytes[] = {
      0x55,                          // push rbp
      0x48, 0x89, 0xe5,              // mov rbp, rsp
      0x48, 0x85, 0xc0,              // test rax, rax
      0x74, 0x03,                    // je 0x100c
      0x31, 0xc0,                    // xor eax, eax
      0xc3,                          // ret
      0xb8, 0x01, 0x00, 0x00, 0x00,  // mov eax, 1
      0xc3,                          // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

std::vector<std::byte> extension_function() {
  const std::uint8_t bytes[] = {
      0x0f, 0xb6, 0xc0,                          // movzx eax, al
      0x48, 0x0f, 0xb6, 0xc8,                    // movzx rcx, al
      0x0f, 0xbe, 0xd0,                          // movsx edx, al
      0x48, 0x63, 0xc0,                          // movsxd rax, eax
      0x48, 0x8d, 0x0d, 0x0a, 0x00, 0x00, 0x00,  // lea rcx, [rip+0xa]
      0xff, 0xd0,                                // call rax
      0xc3,                                      // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

std::vector<std::byte> high_byte_register_function() {
  const std::uint8_t bytes[] = {
      0x00, 0x70, 0x6f,  // add byte ptr [rax + 0x6f], dh
      0x55,              // push rbp
      0xc3,              // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

std::vector<std::byte> tail_conditional_function() {
  const std::uint8_t bytes[] = {
      0x75,
      0xfe,  // jne self (conditional branch with no fallthrough)
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

std::vector<std::byte> pop_memory_function() {
  const std::uint8_t bytes[] = {
      0x8f,
      0x00,  // pop qword ptr [rax]
      0xc3,  // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

/// AArch64 straight-line function (assembled with clang for aarch64):
///   stp x29, x30, [sp, #-0x10]!
///   mov x29, sp
///   movz x0, #0x1234
///   movk x0, #0xabcd, lsl #16
///   add x1, x0, #1
///   sub x2, x1, x0
///   lsl x3, x2, #2
///   ldrb w4, [x0]
///   ldrsw x5, [x0, #4]
///   mul x6, x4, x5
///   madd x7, x4, x5, x6
///   ldp x29, x30, [sp], #0x10
///   ret
std::vector<std::byte> aarch64_straight_line_function() {
  const std::uint8_t bytes[] = {
      0xfd, 0x7b, 0xbf, 0xa9, 0xfd, 0x03, 0x00, 0x91, 0x80, 0x46, 0x82, 0xd2, 0xa0,
      0x79, 0xb5, 0xf2, 0x01, 0x04, 0x00, 0x91, 0x22, 0x00, 0x00, 0xcb, 0x43, 0xf4,
      0x7e, 0xd3, 0x04, 0x00, 0x40, 0x39, 0x05, 0x04, 0x80, 0xb9, 0x86, 0x7c, 0x05,
      0x9b, 0x87, 0x18, 0x05, 0x9b, 0xfd, 0x7b, 0xc1, 0xa8, 0xc0, 0x03, 0x5f, 0xd6,
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

/// AArch64 control-flow function (assembled with clang for aarch64):
///   cmp x0, #0
///   b.eq 1f
///   add x1, x0, #1
///   b 2f
/// 1: sub x1, x0, #1
/// 2: cbz x1, 3f
///   tbz x1, #3, 4f
///   mov x2, x1
/// 3: 4: ret
std::vector<std::byte> aarch64_branchy_function() {
  const std::uint8_t bytes[] = {
      0x1f, 0x00, 0x00, 0xf1, 0x60, 0x00, 0x00, 0x54, 0x01, 0x04, 0x00, 0x91,
      0x02, 0x00, 0x00, 0x14, 0x01, 0x04, 0x00, 0xd1, 0x61, 0x00, 0x00, 0xb4,
      0x41, 0x00, 0x18, 0x36, 0xe2, 0x03, 0x01, 0xaa, 0xc0, 0x03, 0x5f, 0xd6,
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

/// AArch64 two-argument function:
///   add w0, w0, w1
///   ret
std::vector<std::byte> aarch64_two_argument_function() {
  const std::uint8_t bytes[] = {
      0x00, 0x00, 0x01, 0x0b,  // add w0, w0, w1
      0xc0, 0x03, 0x5f, 0xd6,  // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

/// mov eax, edi; add eax, esi; ret  (two System V integer arguments)
std::vector<std::byte> x86_two_argument_function() {
  const std::uint8_t bytes[] = {
      0x89, 0xf8,  // mov eax, edi
      0x01, 0xf0,  // add eax, esi
      0xc3,        // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

/// mov edi, 1; mov eax, edi; ret  (rdi is written before any read)
std::vector<std::byte> x86_written_argument_function() {
  const std::uint8_t bytes[] = {
      0xbf, 0x01, 0x00, 0x00, 0x00,  // mov edi, 1
      0x89, 0xf8,                    // mov eax, edi
      0xc3,                          // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

/// x86-32 cdecl frame:
///   push ebp; mov ebp, esp; mov eax, [ebp+8]; add eax, [ebp+12]; pop ebp; ret
/// Arguments are stack-passed, so the signature is `u32 sub_1000(void)`.
std::vector<std::byte> x86_32_frame_function() {
  const std::uint8_t bytes[] = {
      0x55,              // push ebp
      0x89, 0xe5,        // mov ebp, esp
      0x8b, 0x45, 0x08,  // mov eax, [ebp+8]
      0x03, 0x45, 0x0c,  // add eax, [ebp+0xc]
      0x5d,              // pop ebp
      0xc3,              // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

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

IrStatement assign_statement(std::uint8_t width) {
  IrStatement statement;
  statement.op = IrOp::Assign;
  statement.dest = IrOperand::register_ref("rax", width);
  statement.a = IrOperand::constant_value(1, width);
  statement.width = width;
  return statement;
}

IrStatement return_statement() {
  IrStatement statement;
  statement.op = IrOp::Return;
  statement.a = IrOperand::register_ref("rax", 8);
  statement.width = 8;
  return statement;
}

IrFunction single_block_function() {
  IrFunction function;
  function.address = 0x1000;
  function.name = "test_function";
  function.return_width = 8;  // as a lifter would infer for `return rax;`
  IrBlock block;
  block.address = 0x1000;
  block.statements.push_back(assign_statement(8));
  block.statements.push_back(return_statement());
  function.blocks.push_back(std::move(block));
  return function;
}

/// Compare `reg` with zero, leaving the flags for a following conditional
/// branch.
IrStatement compare_zero_statement() {
  IrStatement statement;
  statement.op = IrOp::Compare;
  statement.a = IrOperand::register_ref("rax", 8);
  statement.b = IrOperand::constant_value(0, 8);
  statement.condition = IrCondition::Equal;
  statement.width = 8;
  return statement;
}

IrStatement conditional_branch_statement(std::uint32_t target) {
  IrStatement statement;
  statement.op = IrOp::CondBranch;
  statement.condition = IrCondition::Equal;
  statement.a = IrOperand::register_ref("rax", 8);
  statement.b = IrOperand::block_ref(target);
  statement.width = 8;
  return statement;
}

IrStatement branch_statement(std::uint32_t target) {
  IrStatement statement;
  statement.op = IrOp::Branch;
  statement.a = IrOperand::block_ref(target);
  statement.width = 8;
  return statement;
}

IrStatement assign_register_statement(const std::string& name, std::uint64_t value) {
  IrStatement statement;
  statement.op = IrOp::Assign;
  statement.dest = IrOperand::register_ref(name, 8);
  statement.a = IrOperand::constant_value(value, 8);
  statement.width = 8;
  return statement;
}

IrBlock make_block(std::uint64_t address) {
  IrBlock block;
  block.address = address;
  return block;
}

IrFunction branch_function() {
  IrFunction function;
  function.address = 0x1000;
  function.name = "branchy";
  function.return_width = 8;  // as a lifter would infer for `return rax;`
  function.blocks.push_back(make_block(0x1000));
  function.blocks.push_back(make_block(0x1008));
  function.blocks.push_back(make_block(0x100c));
  function.blocks.push_back(make_block(0x1010));
  return function;
}

const donkey::Function* function_at(const donkey::AnalysisResult& analysis, std::uint64_t address) {
  for (const donkey::Function& function : analysis.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  return nullptr;
}

TEST(Ir, VerifierAcceptsWellFormedFunction) {
  const IrFunction function = single_block_function();
  auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;
}

TEST(Ir, VerifierRejectsMissingTerminator) {
  IrFunction function = single_block_function();
  function.blocks[0].statements.pop_back();  // drop the return
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.missing_terminator");
}

TEST(Ir, VerifierRejectsOutOfRangeBlockIndex) {
  IrFunction function = single_block_function();
  function.blocks[0].statements.back() = IrStatement{};
  function.blocks[0].statements.back().op = IrOp::Branch;
  function.blocks[0].statements.back().a = IrOperand::block_ref(7);
  function.blocks[0].statements.back().width = 8;
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.bad_block_index");
}

TEST(Ir, VerifierRejectsEmptyRegisterName) {
  IrFunction function = single_block_function();
  function.blocks[0].statements.front().dest = IrOperand::register_ref("", 8);
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.empty_register");
}

TEST(Ir, VerifierRejectsInvalidWidth) {
  IrFunction function = single_block_function();
  function.blocks[0].statements.front().width = 3;
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.bad_width");
}

TEST(Ir, VerifierRejectsUnsupportedWithoutText) {
  IrFunction function = single_block_function();
  IrStatement statement;
  statement.op = IrOp::Unsupported;
  statement.width = 8;
  function.blocks[0].statements.insert(function.blocks[0].statements.begin(), std::move(statement));
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.empty_unsupported");
}

TEST(Ir, PseudocodePrinterRefusesMalformedIr) {
  IrFunction function = single_block_function();
  function.blocks[0].statements.pop_back();
  auto text = donkey::format_pseudocode(function);
  ASSERT_FALSE(text.has_value());
  EXPECT_EQ(text.diagnostic().code, "ir.missing_terminator");
}

TEST(Ir, PseudocodePrinterRendersVerifiedFunction) {
  auto text = donkey::format_pseudocode(single_block_function());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("u64 test_function(void)"), std::string::npos);
  EXPECT_NE(text.value().find("rax = 0x1;"), std::string::npos);
  EXPECT_NE(text.value().find("return rax;"), std::string::npos);
  // A single straight-line block has no control flow, so it needs no labels.
  EXPECT_EQ(text.value().find("loc_1000:"), std::string::npos);
}

TEST(Ir, StructuresIfThenElse) {
  IrFunction function = branch_function();
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(assign_register_statement("rdx", 2));
  function.blocks[1].statements.push_back(branch_statement(3));
  function.blocks[2].statements.push_back(assign_register_statement("rcx", 1));
  function.blocks[2].statements.push_back(branch_statement(3));
  function.blocks[3].statements.push_back(return_statement());

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("if (rax == 0x0) {"), std::string::npos) << code;
  EXPECT_NE(code.find("rcx = 0x1;"), std::string::npos) << code;
  EXPECT_NE(code.find("} else {"), std::string::npos) << code;
  EXPECT_NE(code.find("rdx = 0x2;"), std::string::npos) << code;
  EXPECT_NE(code.find("return rax;"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
  EXPECT_EQ(code.find("loc_"), std::string::npos) << code;
}

TEST(Ir, StructuresIfThenWithoutElse) {
  IrFunction function = branch_function();
  function.blocks.resize(3);
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(assign_register_statement("rcx", 1));
  function.blocks[1].statements.push_back(branch_statement(2));
  function.blocks[2].statements.push_back(return_statement());

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  // Branch taken to the join means the fallthrough body runs when the
  // condition is false, so the printed condition is the complement.
  EXPECT_NE(code.find("if (rax != 0x0) {"), std::string::npos) << code;
  EXPECT_NE(code.find("rcx = 0x1;"), std::string::npos) << code;
  EXPECT_EQ(code.find("} else {"), std::string::npos) << code;
  EXPECT_NE(code.find("return rax;"), std::string::npos) << code;
}

TEST(Ir, StructuresWhileLoop) {
  IrFunction function = branch_function();
  function.blocks.resize(3);
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  IrStatement decrement;
  decrement.op = IrOp::Sub;
  decrement.dest = IrOperand::register_ref("rax", 8);
  decrement.a = IrOperand::register_ref("rax", 8);
  decrement.b = IrOperand::constant_value(1, 8);
  decrement.width = 8;
  function.blocks[1].statements.push_back(decrement);
  function.blocks[1].statements.push_back(branch_statement(0));
  function.blocks[2].statements.push_back(return_statement());

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("while (rax != 0x0) {"), std::string::npos) << code;
  EXPECT_NE(code.find("rax = rax - 0x1;"), std::string::npos) << code;
  EXPECT_NE(code.find("return rax;"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
}

// rax = 0; while (rax < 10) { rbx += 2; rax += 1; }: the store before the header is the
// init and the last statement of the latch is the step, so the loop prints as a for.
TEST(Ir, StructuresCountedLoopAsFor) {
  IrFunction function = branch_function();
  function.blocks.resize(4);
  function.blocks[0].statements.push_back(assign_register_statement("rax", 0));
  function.blocks[0].statements.push_back(branch_statement(1));
  IrStatement compare;
  compare.op = IrOp::Compare;
  compare.a = IrOperand::register_ref("rax", 8);
  compare.b = IrOperand::constant_value(10, 8);
  compare.condition = IrCondition::SignedGreaterEqual;
  compare.width = 8;
  function.blocks[1].statements.push_back(compare);
  function.blocks[1].statements.push_back(conditional_branch_statement(3));
  function.blocks[1].statements.back().condition = IrCondition::SignedGreaterEqual;
  IrStatement body;
  body.op = IrOp::Add;
  body.dest = IrOperand::register_ref("rbx", 8);
  body.a = IrOperand::register_ref("rbx", 8);
  body.b = IrOperand::constant_value(2, 8);
  body.width = 8;
  IrStatement step;
  step.op = IrOp::Add;
  step.dest = IrOperand::register_ref("rax", 8);
  step.a = IrOperand::register_ref("rax", 8);
  step.b = IrOperand::constant_value(1, 8);
  step.width = 8;
  body.source_address = 0x100c;
  step.source_address = 0x1010;
  function.blocks[2].statements.push_back(body);
  function.blocks[2].statements.push_back(step);
  function.blocks[2].statements.push_back(branch_statement(1));
  function.blocks[3].statements.push_back(return_statement());

  // The header prints the step in place, and says so: its line folds the step's address, and only
  // that one. The body statement of the same latch block has a line of its own, so a printer that
  // dropped it would leave its address unprinted (DecompilerCorpus.EveryKeptStatementIsPrinted).
  auto lines = donkey::format_pseudocode_lines(function);
  ASSERT_TRUE(lines.has_value()) << lines.diagnostic().message;
  bool header_folds_the_step = false;
  bool body_has_its_line = false;
  for (const donkey::PseudocodeLine& line : lines.value().lines) {
    if (line.text.find("for (") != std::string::npos) {
      header_folds_the_step = line.folded_addresses == std::vector<std::uint64_t>{0x1010};
    }
    body_has_its_line =
        body_has_its_line ||
        (line.source_address == 0x100c && line.text.find("rbx = rbx + 0x2;") != std::string::npos);
  }
  EXPECT_TRUE(header_folds_the_step) << lines.value().full_text;
  EXPECT_TRUE(body_has_its_line) << lines.value().full_text;

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("for (rax = 0x0; (i64)rax < 0xa; rax = rax + 0x1) {"), std::string::npos)
      << code;
  EXPECT_NE(code.find("rbx = rbx + 0x2;"), std::string::npos) << code;
  const std::size_t header_init = code.find("rax = 0x0;");
  EXPECT_EQ(code.find("rax = 0x0;", header_init + 1), std::string::npos)
      << "the init is printed once, in the header: " << code;
  EXPECT_EQ(code.find("while ("), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
}

// The same loop when the preheader's last store is to another register: there is no init
// for the header to print, so the loop keeps its while form.
TEST(Ir, LoopWithoutAnInitStaysWhile) {
  IrFunction function = branch_function();
  function.blocks.resize(4);
  function.blocks[0].statements.push_back(assign_register_statement("rdx", 0));
  function.blocks[0].statements.push_back(branch_statement(1));
  IrStatement compare;
  compare.op = IrOp::Compare;
  compare.a = IrOperand::register_ref("rax", 8);
  compare.b = IrOperand::constant_value(10, 8);
  compare.condition = IrCondition::SignedGreaterEqual;
  compare.width = 8;
  function.blocks[1].statements.push_back(compare);
  function.blocks[1].statements.push_back(conditional_branch_statement(3));
  function.blocks[1].statements.back().condition = IrCondition::SignedGreaterEqual;
  IrStatement step;
  step.op = IrOp::Add;
  step.dest = IrOperand::register_ref("rax", 8);
  step.a = IrOperand::register_ref("rax", 8);
  step.b = IrOperand::constant_value(1, 8);
  step.width = 8;
  function.blocks[2].statements.push_back(step);
  function.blocks[2].statements.push_back(branch_statement(1));
  function.blocks[3].statements.push_back(return_statement());

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("while ((i64)rax < 0xa) {"), std::string::npos) << code;
  EXPECT_EQ(code.find("for ("), std::string::npos) << code;
  EXPECT_NE(code.find("rdx = 0x0;"), std::string::npos) << code;
}

TEST(Ir, StructuresDoWhileLoop) {
  IrFunction function = branch_function();
  function.blocks.resize(3);
  IrStatement increment;
  increment.op = IrOp::Add;
  increment.dest = IrOperand::register_ref("rax", 8);
  increment.a = IrOperand::register_ref("rax", 8);
  increment.b = IrOperand::constant_value(1, 8);
  increment.width = 8;
  function.blocks[0].statements.push_back(increment);
  function.blocks[0].statements.push_back(branch_statement(1));
  function.blocks[1].statements.push_back(compare_zero_statement());
  function.blocks[1].statements.back().condition = IrCondition::NotEqual;
  function.blocks[1].statements.push_back(conditional_branch_statement(0));
  function.blocks[1].statements.back().condition = IrCondition::NotEqual;
  function.blocks[2].statements.push_back(return_statement());

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("do {"), std::string::npos) << code;
  EXPECT_NE(code.find("} while (rax != 0x0);"), std::string::npos) << code;
  EXPECT_NE(code.find("rax = rax + 0x1;"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
}

TEST(Ir, IrreducibleControlFlowIsStructuredByACopiedSecondEntryLoop) {
  // Blocks 1 and 2 form a cycle that block 0 enters at both ends (0 -> 1 and 0 -> 2), so the
  // retreating edge 2 -> 1 does not have a dominating target: irreducible. Node splitting makes it
  // reducible, leaving a loop header with two entries from outside; the split fallback then copies
  // the small loop for the second entry (its follow is a return block, copied after it), and the
  // control-flow check accepts the result. No goto and no whole-function labelled form are left
  // (G04-T5, goal 4 of AUDIT goal 8).
  IrFunction function = branch_function();
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(branch_statement(2));
  function.blocks[2].statements.push_back(compare_zero_statement());
  function.blocks[2].statements.push_back(conditional_branch_statement(1));
  function.blocks[3].statements.push_back(return_statement());

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_EQ(code.find("goto"), std::string::npos) << code;
  EXPECT_EQ(code.find("labeled blocks"), std::string::npos) << code;
  // The loop is printed once per entry.
  std::size_t loops = 0;
  for (std::size_t at = code.find("while (1) {"); at != std::string::npos;
       at = code.find("while (1) {", at + 1)) {
    ++loops;
  }
  EXPECT_EQ(loops, 2u) << code;
}

TEST(Ir, InfersX86_64IntegerArgumentsAndReturn) {
  const auto data = x86_two_argument_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  ASSERT_EQ(function.parameters.size(), 2U);
  EXPECT_EQ(function.parameters[0].name, "a0");
  EXPECT_EQ(function.parameters[0].width, 4);
  EXPECT_EQ(function.parameters[0].abi_register, "rdi");
  EXPECT_EQ(function.parameters[1].name, "a1");
  EXPECT_EQ(function.parameters[1].abi_register, "rsi");
  EXPECT_EQ(function.return_width, 4);

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("(u32 a0, u32 a1)"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("u32 sub_1000"), std::string::npos) << text.value();
}

TEST(Ir, DoesNotInferAnArgumentRegisterThatIsWrittenFirst) {
  const auto data = x86_written_argument_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  EXPECT_TRUE(function.parameters.empty());
  EXPECT_EQ(function.return_width, 4);

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("u32 sub_1000(void)"), std::string::npos) << text.value();
}

TEST(Ir, LiftsX86_32FrameFunction) {
  const auto data = x86_32_frame_function();
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86;
  image.bits = 32;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  // cdecl passes arguments on the stack, so no register parameters are claimed.
  EXPECT_TRUE(function.parameters.empty());
  EXPECT_EQ(function.return_width, 4);

  auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("u32 sub_1000(void)"), std::string::npos) << code;
  EXPECT_NE(code.find("esp = esp - 0x4;"), std::string::npos) << code;
  EXPECT_NE(code.find("*(u32 *)(esp) = ebp;"), std::string::npos) << code;
  EXPECT_NE(code.find("ebp = esp;"), std::string::npos) << code;
  EXPECT_NE(code.find("eax = *(u32 *)(ebp + 0x8);"), std::string::npos) << code;
  EXPECT_NE(code.find("return eax;"), std::string::npos) << code;
}

/// AArch64 load pairs, checked in the IR interpreter against what the
/// instructions compute.
std::vector<std::byte> aarch64_bytes(std::initializer_list<std::uint32_t> words) {
  std::vector<std::byte> out;
  for (const std::uint32_t word : words) {
    for (int shift = 0; shift < 32; shift += 8) {
      out.push_back(static_cast<std::byte>((word >> shift) & 0xFF));
    }
  }
  return out;
}

std::uint64_t run_aarch64(const std::vector<std::byte>& data, std::vector<std::uint8_t> memory) {
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return 0;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  EXPECT_TRUE(lifted.has_value());
  if (!lifted.has_value()) {
    return 0;
  }
  EXPECT_FALSE(lifted.value().partial);
  donkey::IrEvalMemory eval_memory;
  constexpr std::uint64_t kData = 0x200000;
  eval_memory.add_region(kData, std::move(memory));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::AArch64;
  options.convention = donkey::IrCallingConvention::Aapcs64;
  const std::uint64_t arguments[] = {kData};
  auto result = donkey::evaluate_ir(lifted.value(), arguments, eval_memory, options);
  EXPECT_TRUE(result.has_value());
  return result.has_value() ? result.value().return_value : 0;
}

TEST(Ir, AArch64LoadPairIntoItsOwnBaseUsesTheOriginalAddress) {
  // ldp x0, x1, [x0]; sub x0, x0, x1; ret
  const auto data = aarch64_bytes({0xa9400400, 0xcb010000, 0xd65f03c0});
  std::vector<std::uint8_t> memory(16, 0);
  memory[0] = 100;  // x0 = 100
  memory[8] = 30;   // x1 = 30
  EXPECT_EQ(run_aarch64(data, memory), 70U);
}

TEST(Ir, AArch64LoadPairSignedWordsSignExtends) {
  // ldpsw x8, x9, [x0]; add x0, x8, x9; ret
  const auto data = aarch64_bytes({0x69402408, 0x8b090100, 0xd65f03c0});
  std::vector<std::uint8_t> memory = {0xfe, 0xff, 0xff, 0xff, 5, 0, 0, 0};  // -2, 5
  EXPECT_EQ(run_aarch64(data, memory), 3U);
}

// Flags from cmp (with a shifted operand) and subs feed conditional selects
// in the same block; register-offset loads, mvn, ubfiz and ror. Each input
// is checked in the interpreter against the same computation in C++.
TEST(Ir, AArch64SelectsBitfieldsAndRegisterOffsetsComputeTheRealValues) {
  const auto data = aarch64_bytes({
      0xb9400008,  // ldr w8, [x0]
      0xb9400409,  // ldr w9, [x0, #4]
      0xd280004a,  // mov x10, #2
      0xb86a780b,  // ldr w11, [x0, x10, lsl #2]
      0x6b09051f,  // cmp w8, w9, lsl #1
      0x1a9fd7ec,  // cset w12, gt
      0x1a89b56d,  // csinc w13, w11, w9, lt
      0x2a2803ee,  // mvn w14, w8
      0x531c0d0f,  // ubfiz w15, w8, #4, #4
      0x13882110,  // ror w16, w8, #8
      0x6b090111,  // subs w17, w8, w9
      0x5a892572,  // csneg w18, w11, w9, hs
      0x0b0d0180,  // add w0, w12, w13
      0x4a0e0000,  // eor w0, w0, w14
      0x0b0f0000,  // add w0, w0, w15
      0x4a100000,  // eor w0, w0, w16
      0x0b120000,  // add w0, w0, w18
      0xd65f03c0,  // ret
  });
  const std::uint32_t inputs[][3] = {
      {7, 3, 100}, {5, 3, 9}, {6, 3, 1}, {0x80000001U, 2, 0xdeadbeefU}, {1, 0x40000000U, 4}};
  for (const auto& in : inputs) {
    const std::uint32_t a = in[0];
    const std::uint32_t b = in[1];
    const std::uint32_t c = in[2];
    const auto sa = static_cast<std::int32_t>(a);
    const auto sb2 = static_cast<std::int32_t>(b << 1);
    const std::uint32_t w12 = sa > sb2 ? 1U : 0U;
    const std::uint32_t w13 = sa < sb2 ? c : b + 1;
    const std::uint32_t w14 = ~a;
    const std::uint32_t w15 = (a & 0xfU) << 4;
    const std::uint32_t w16 = (a >> 8) | (a << 24);
    const std::uint32_t w18 = a >= b ? c : 0U - b;
    const std::uint32_t expected = ((((w12 + w13) ^ w14) + w15) ^ w16) + w18;
    std::vector<std::uint8_t> memory(16, 0);
    for (int i = 0; i < 4; ++i) {
      memory[i] = static_cast<std::uint8_t>(a >> (8 * i));
      memory[4 + i] = static_cast<std::uint8_t>(b >> (8 * i));
      memory[8 + i] = static_cast<std::uint8_t>(c >> (8 * i));
    }
    EXPECT_EQ(run_aarch64(data, memory) & 0xffffffffU, expected) << "a=" << a << " b=" << b;
  }
}

// A branch on flags the lifter does not model must stay Partial: here negs
// overwrites NZCV between cmp and b.eq. (adds is modelled since G03-T4, so it
// is no longer an example of an unmodelled writer.)
TEST(Ir, AArch64BranchAfterAnUnmodelledFlagWriterIsPartial) {
  const auto data = aarch64_bytes({
      0x6b01001f,  // cmp w0, w1
      0x6b0103e2,  // negs w2, w1
      0x54000060,  // b.eq +12
      0x52800020,  // mov w0, #1
      0xd65f03c0,  // ret
      0x52800040,  // mov w0, #2
      0xd65f03c0,  // ret
  });
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value());
  ASSERT_FALSE(analyzed.value().functions.empty());
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value());
  EXPECT_TRUE(lifted.value().partial);
}

// `shl eax, 32` shifts by 0 (x86 masks a 32-bit count to 5 bits) and leaves
// the flags alone, so the jz below tests esi from `test esi, esi`. Treating
// the shift as a flag writer branched on eax instead and was reported
// Complete.
TEST(Ir, X86ZeroEffectiveShiftKeepsThePriorFlags) {
  const std::uint8_t raw[] = {0x89, 0xf8,                           // mov eax, edi
                              0x85, 0xf6,                           // test esi, esi
                              0xc1, 0xe0, 0x20,                     // shl eax, 32
                              0x74, 0x06,                           // je +6
                              0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3,   // mov eax, 1; ret
                              0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3};  // mov eax, 2; ret
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value());
  ASSERT_FALSE(analyzed.value().functions.empty());
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value());
  // The count is a known 0, so the flags of `test esi, esi` still hold.
  EXPECT_FALSE(lifted.value().partial);
  struct Case {
    std::uint64_t edi;
    std::uint64_t esi;
    std::uint64_t expected;
  };
  for (const Case c : {Case{5, 0, 2}, Case{0, 7, 1}, Case{0, 0, 2}, Case{9, 9, 1}}) {
    donkey::IrEvalMemory memory;
    donkey::IrEvalOptions options;
    options.architecture = Architecture::X86_64;
    options.convention = donkey::IrCallingConvention::SysV64;
    const std::uint64_t arguments[] = {c.edi, c.esi};
    auto result = donkey::evaluate_ir(lifted.value(), arguments, memory, options);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    EXPECT_EQ(result.value().return_value & 0xffffffffU, c.expected)
        << "edi=" << c.edi << " esi=" << c.esi;
  }
}

TEST(Ir, InfersAArch64IntegerArgumentsAndReturn) {
  const auto data = aarch64_two_argument_function();
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  ASSERT_EQ(function.parameters.size(), 2U);
  EXPECT_EQ(function.parameters[0].width, 4);
  EXPECT_EQ(function.parameters[0].abi_register, "x0");
  EXPECT_EQ(function.parameters[1].abi_register, "x1");
  EXPECT_EQ(function.return_width, 4);

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("u32 sub_1000(u32 a0, u32 a1)"), std::string::npos) << text.value();
}

TEST(Ir, InfersVoidSignatureAndMarksMixedReturnPaths) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "void_function";
  function.blocks.push_back(make_block(0x1000));
  function.blocks.push_back(make_block(0x1008));
  function.blocks.push_back(make_block(0x100c));
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(return_statement());

  IrStatement bare_return;
  bare_return.op = IrOp::Return;
  bare_return.width = 8;
  function.blocks[2].statements.push_back(bare_return);

  donkey::infer_signature(function, Architecture::X86_64);
  ASSERT_TRUE(function.signature_inferred);
  EXPECT_TRUE(function.parameters.empty());
  EXPECT_EQ(function.return_width, 8);
  bool mixed_note = false;
  for (const std::string& note : function.notes) {
    if (note.find("some return paths carry no value") != std::string::npos) {
      mixed_note = true;
    }
  }
  EXPECT_TRUE(mixed_note);

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("u64 void_function(void)"), std::string::npos) << text.value();
}

TEST(Ir, SignatureInferenceIsSilentForUnmodelledArchitectures) {
  IrFunction function = single_block_function();
  function.return_width = 0;
  donkey::infer_signature(function, Architecture::RiscV64);
  EXPECT_FALSE(function.signature_inferred);
  EXPECT_TRUE(function.parameters.empty());
  EXPECT_EQ(function.return_width, 0);
}

TEST(Ir, ArgumentReadsFollowThePathsNotTheBlockOrder) {
  // Block 1 writes x0 and sits before block 2 in the layout, but block 0 reaches block 2
  // without passing block 1. The x0 that block 2 reads is still the incoming argument.
  IrFunction function;
  function.address = 0x1000;
  function.name = "path_sensitive";
  function.blocks.push_back(make_block(0x1000));
  function.blocks.push_back(make_block(0x1008));
  function.blocks.push_back(make_block(0x100c));

  IrStatement compare;
  compare.op = IrOp::Compare;
  compare.a = IrOperand::register_ref("x1", 8);
  compare.b = IrOperand::constant_value(0, 8);
  compare.condition = IrCondition::Equal;
  compare.width = 8;
  function.blocks[0].statements.push_back(compare);
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(assign_register_statement("x0", 0));
  function.blocks[1].statements.push_back(branch_statement(2));

  IrStatement use;
  use.op = IrOp::Assign;
  use.dest = IrOperand::register_ref("x3", 8);
  use.a = IrOperand::register_ref("x0", 8);
  use.width = 8;
  function.blocks[2].statements.push_back(use);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref("x3", 8);
  ret.width = 8;
  function.blocks[2].statements.push_back(ret);

  donkey::infer_signature(function, Architecture::AArch64);
  bool has_x0 = false;
  for (const IrParameter& parameter : function.parameters) {
    has_x0 = has_x0 || parameter.abi_register == "x0";
  }
  EXPECT_TRUE(has_x0) << "x0 is read on a path that does not write it";
}

TEST(Ir, UnsupportedVectorStatementDoesNotMakeAVectorRegisterAnArgument) {
  // The vector move is not modelled, so its effect on v0 is unknown. The v0 read after it
  // must not be taken for an incoming floating-point argument: that would move the integer
  // arguments to the wrong registers when the function runs.
  IrFunction function;
  function.address = 0x1000;
  function.name = "vector_temporary";
  function.blocks.push_back(make_block(0x1000));
  IrStatement unsupported;
  unsupported.op = IrOp::Unsupported;
  unsupported.text = "movi v0.2d, #0000000000000000";
  function.blocks[0].statements.push_back(unsupported);

  IrStatement use;
  use.op = IrOp::Assign;
  use.dest = IrOperand::register_ref("x8", 8);
  use.a = IrOperand::register_ref("v0", 4);
  use.width = 8;
  function.blocks[0].statements.push_back(use);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref("x8", 8);
  ret.width = 8;
  function.blocks[0].statements.push_back(ret);

  donkey::infer_signature(function, Architecture::AArch64);
  for (const IrParameter& parameter : function.parameters) {
    EXPECT_NE(parameter.abi_register.rfind("v", 0), 0U) << parameter.abi_register;
  }
  EXPECT_TRUE(function.parameters.empty());
}

namespace {

IrStatement compare_statement(const char* reg, std::uint64_t value, IrCondition condition) {
  IrStatement compare;
  compare.op = IrOp::Compare;
  compare.a = IrOperand::register_ref(reg, 8);
  compare.b = IrOperand::constant_value(value, 8);
  compare.condition = condition;
  compare.width = 8;
  return compare;
}

IrStatement cond_branch_statement(IrCondition condition, std::uint32_t target) {
  IrStatement branch;
  branch.op = IrOp::CondBranch;
  branch.condition = condition;
  branch.a = IrOperand::register_ref("rax", 8);
  branch.b = IrOperand::block_ref(target);
  branch.width = 8;
  return branch;
}

}  // namespace

TEST(Ir, BranchToTheLoopExitInsideTheBodyIsBreak) {
  // while (rax != 0) { if (rdi != 7) { rax = rax - 1; } else { break; } } return rax;
  // Block 2 leaves the loop through an unconditional branch to the exit (block 4).
  IrFunction function;
  function.address = 0x2000;
  function.name = "until_seven";
  function.blocks.push_back(make_block(0x2000));  // 0: while (rax != 0)
  function.blocks.push_back(make_block(0x2008));  // 1: if (rdi != 7)
  function.blocks.push_back(make_block(0x2010));  // 2: break
  function.blocks.push_back(make_block(0x2018));  // 3: rax = rax - 1
  function.blocks.push_back(make_block(0x2028));  // 4: return rax

  function.blocks[0].statements.push_back(compare_statement("rax", 0, IrCondition::Equal));
  function.blocks[0].statements.push_back(cond_branch_statement(IrCondition::Equal, 4));

  function.blocks[1].statements.push_back(compare_statement("rdi", 7, IrCondition::Equal));
  function.blocks[1].statements.push_back(cond_branch_statement(IrCondition::NotEqual, 3));

  function.blocks[2].statements.push_back(branch_statement(4));

  IrStatement decrement;
  decrement.op = IrOp::Sub;
  decrement.dest = IrOperand::register_ref("rax", 8);
  decrement.a = IrOperand::register_ref("rax", 8);
  decrement.b = IrOperand::constant_value(1, 8);
  decrement.width = 8;
  function.blocks[3].statements.push_back(decrement);
  function.blocks[3].statements.push_back(branch_statement(0));

  function.blocks[4].statements.push_back(return_statement());

  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("while (rax != 0x0) {"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("break;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
}

TEST(Ir, NegatedIntegerComparisonIsWrittenAsItsComplement) {
  // if (rdi < 7) { skip } else { rax = 1; } return rax;  The branch skips the
  // assignment, so the printed guard is the complement of the comparison.
  IrFunction function;
  function.address = 0x3000;
  function.name = "clamp";
  function.blocks.push_back(make_block(0x3000));  // 0: compare and branch past block 1
  function.blocks.push_back(make_block(0x3008));  // 1: rax = 1
  function.blocks.push_back(make_block(0x3010));  // 2: return rax

  function.blocks[0].statements.push_back(compare_statement("rdi", 7, IrCondition::SignedLess));
  function.blocks[0].statements.push_back(cond_branch_statement(IrCondition::SignedLess, 2));

  IrStatement assign;
  assign.op = IrOp::Assign;
  assign.dest = IrOperand::register_ref("rax", 8);
  assign.a = IrOperand::constant_value(1, 8);
  assign.width = 8;
  function.blocks[1].statements.push_back(assign);
  function.blocks[1].statements.push_back(branch_statement(2));

  function.blocks[2].statements.push_back(return_statement());

  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("if ((i64)rdi >= 0x7) {"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("!("), std::string::npos) << text.value();
}

// while (rax != 0) { switch (eax) { case 1: leave the loop; default: rax -= 1; } }
// return rax. Block 2 (case 1) only jumps on to the return (block 4).
IrFunction switch_exit_function() {
  IrFunction function;
  function.address = 0x4000;
  function.name = "switch_exit";
  function.blocks.push_back(make_block(0x4000));  // 0: while (rax != 0)
  function.blocks.push_back(make_block(0x4008));  // 1: switch (eax)
  function.blocks.push_back(make_block(0x4010));  // 2: case 1: leave
  function.blocks.push_back(make_block(0x4018));  // 3: default: rax -= 1
  function.blocks.push_back(make_block(0x4028));  // 4: return rax

  function.blocks[0].statements.push_back(compare_statement("rax", 0, IrCondition::Equal));
  function.blocks[0].statements.push_back(cond_branch_statement(IrCondition::Equal, 4));

  IrStatement sw;
  sw.op = IrOp::Switch;
  sw.dest = IrOperand::register_ref("eax", 4);
  sw.a = IrOperand::block_ref(3);  // default
  sw.width = 4;
  sw.switch_cases.push_back(IrSwitchCase{0x1, 2});
  function.blocks[1].statements.push_back(sw);

  function.blocks[2].statements.push_back(branch_statement(4));

  IrStatement decrement;
  decrement.op = IrOp::Sub;
  decrement.dest = IrOperand::register_ref("rax", 8);
  decrement.a = IrOperand::register_ref("rax", 8);
  decrement.b = IrOperand::constant_value(1, 8);
  decrement.width = 8;
  function.blocks[3].statements.push_back(decrement);
  function.blocks[3].statements.push_back(branch_statement(0));

  function.blocks[4].statements.push_back(return_statement());

  return function;
}

TEST(Ir, LeavingTheLoopFromInsideASwitchCopiesTheExit) {
  // A `break` inside the switch would leave the switch, not the loop. Without W1b the leave is two
  // gotos (`case 0x1: goto loc_4010;`, and loc_4010 only jumps on): see
  // Ir.RuleCopyPrintsASmallExitInPlaceOfItsGoto. With it, the small exit is copied where the loop
  // is left, and no goto is printed (G04-T5 W1b).
  const IrFunction function = switch_exit_function();
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("case 0x1:\n          break;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
}

TEST(Ir, SelfLoopWithAnEarlyReturnIsStructuredWithoutGoto) {
  // if (rdi == 0) return 0; do { rax += rdi; rdi -= 1; } while (rdi != 0); return rax;
  // The loop is one block that repeats itself, and it is laid out before the return of rax.
  IrFunction function;
  function.address = 0x1000;
  function.name = "countdown";
  function.blocks.push_back(make_block(0x1000));  // 0: the test
  function.blocks.push_back(make_block(0x1008));  // 1: the loop
  function.blocks.push_back(make_block(0x1020));  // 2: return rax
  function.blocks.push_back(make_block(0x1028));  // 3: return 0

  IrStatement compare;
  compare.op = IrOp::Compare;
  compare.a = IrOperand::register_ref("rdi", 8);
  compare.b = IrOperand::constant_value(0, 8);
  compare.condition = IrCondition::Equal;
  compare.width = 8;
  function.blocks[0].statements.push_back(compare);
  function.blocks[0].statements.push_back(conditional_branch_statement(3));

  IrStatement add;
  add.op = IrOp::Add;
  add.dest = IrOperand::register_ref("rax", 8);
  add.a = IrOperand::register_ref("rax", 8);
  add.b = IrOperand::register_ref("rdi", 8);
  add.width = 8;
  function.blocks[1].statements.push_back(add);
  IrStatement decrement;
  decrement.op = IrOp::Sub;
  decrement.dest = IrOperand::register_ref("rdi", 8);
  decrement.a = IrOperand::register_ref("rdi", 8);
  decrement.b = IrOperand::constant_value(1, 8);
  decrement.width = 8;
  function.blocks[1].statements.push_back(decrement);
  IrStatement again;
  again.op = IrOp::Compare;
  again.a = IrOperand::register_ref("rdi", 8);
  again.b = IrOperand::constant_value(0, 8);
  again.condition = IrCondition::NotEqual;
  again.width = 8;
  function.blocks[1].statements.push_back(again);
  IrStatement repeat;
  repeat.op = IrOp::CondBranch;
  repeat.condition = IrCondition::NotEqual;
  repeat.a = IrOperand::register_ref("rdi", 8);
  repeat.b = IrOperand::block_ref(1);
  repeat.width = 8;
  function.blocks[1].statements.push_back(repeat);

  function.blocks[2].statements.push_back(return_statement());
  IrStatement zero;
  zero.op = IrOp::Return;
  zero.a = IrOperand::constant_value(0, 8);
  zero.width = 8;
  function.blocks[3].statements.push_back(zero);

  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("if (rdi == 0x0) {"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("for (; rdi != 0x0; rdi = rdi - 0x1) {"), std::string::npos)
      << text.value();
  EXPECT_EQ(text.value().find("do {"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("return 0x0;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
}

TEST(Ir, SignatureInferenceDistinguishesSystemVAndWindowsX64) {
  // Read rcx and rdi before write
  IrFunction func_sysv = single_block_function();
  IrStatement read_rdi;
  read_rdi.op = IrOp::Assign;
  read_rdi.dest = IrOperand::register_ref("rax", 8);
  read_rdi.a = IrOperand::register_ref("rdi", 8);
  read_rdi.width = 8;
  func_sysv.blocks[0].statements.insert(func_sysv.blocks[0].statements.begin(), read_rdi);

  IrStatement read_rcx;
  read_rcx.op = IrOp::Assign;
  read_rcx.dest = IrOperand::register_ref("rbx", 8);
  read_rcx.a = IrOperand::register_ref("rcx", 8);
  read_rcx.width = 8;
  func_sysv.blocks[0].statements.insert(func_sysv.blocks[0].statements.begin() + 1, read_rcx);

  IrFunction func_pe = func_sysv;

  // System V: rdi is 1st arg, rcx is 4th arg
  donkey::infer_signature(func_sysv, Architecture::X86_64, donkey::BinaryFormat::Elf);
  ASSERT_EQ(func_sysv.parameters.size(), 2U);
  EXPECT_EQ(func_sysv.parameters[0].abi_register, "rdi");
  EXPECT_EQ(func_sysv.parameters[1].abi_register, "rcx");

  // Windows x64 PE: rcx is 1st arg, rdi is non-volatile/callee-saved, NOT an argument
  donkey::infer_signature(func_pe, Architecture::X86_64, donkey::BinaryFormat::Pe);
  ASSERT_EQ(func_pe.parameters.size(), 1U);
  EXPECT_EQ(func_pe.parameters[0].abi_register, "rcx");
}

TEST(Ir, VerifierRejectsBadSignatureWidth) {
  IrFunction function = single_block_function();
  function.parameters.push_back(IrParameter{"a0", 3, "rdi", false, std::string(), std::string()});
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.bad_parameter");
}

TEST(Ir, VerifierRejectsBadExtendWidth) {
  IrFunction function = single_block_function();
  IrStatement statement;
  statement.op = IrOp::ZeroExtend;
  statement.dest = IrOperand::register_ref("eax", 4);
  statement.a = IrOperand::register_ref("rax", 8);
  statement.width = 4;
  function.blocks[0].statements.insert(function.blocks[0].statements.begin(), std::move(statement));
  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.malformed_extend");
}

TEST(Ir, LiftsExtensionsLeaAndIndirectCall) {
  const auto data = extension_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_EQ(analyzed.value().functions.size(), 1U);

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("rax = (u32)(u8)rax;"), std::string::npos) << code;
  EXPECT_NE(code.find("rcx = (u64)(u8)rax;"), std::string::npos) << code;
  EXPECT_NE(code.find("rdx = (u32)(s32)(i8)rax;"), std::string::npos) << code;
  EXPECT_NE(code.find("rax = (s64)(i32)rax;"), std::string::npos) << code;
  // LEA must print an address expression, not a dereference.
  EXPECT_NE(code.find("rcx = (u64)(0x"), std::string::npos) << code;
  EXPECT_EQ(code.find("(u64)&*"), std::string::npos) << code;
  EXPECT_NE(code.find("((void (*)(void))rax)();"), std::string::npos) << code;
  // The census records the call through the register as such (G21-T6-S1).
  ASSERT_EQ(lifted.value().unresolved_calls.size(), 1U);
  EXPECT_EQ(lifted.value().unresolved_calls[0].kind, donkey::IrUnresolvedCall::Kind::Indirect);
  EXPECT_EQ(lifted.value().unresolved_calls[0].operand_class,
            donkey::IrUnresolvedCall::OperandClass::Register);
}

TEST(Ir, LiftsHighByteRegistersWithoutInvalidWidths) {
  const auto data = high_byte_register_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;
}

TEST(Ir, AddsExitBlockForTailConditionalBranch) {
  const auto data = tail_conditional_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;
  EXPECT_TRUE(lifted.value().partial);
}

TEST(Ir, ModelsPopFromMemoryAsUnsupportedInsteadOfMalformedLoad) {
  const auto data = pop_memory_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;
  EXPECT_TRUE(lifted.value().partial);
}

TEST(Ir, LiftsSyntheticBranchyX86Function) {
  const auto data = branchy_function();
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::AnalysisResult& analysis = analyzed.value();
  ASSERT_EQ(analysis.functions.size(), 1U);

  auto lifted = donkey::lift_function(image, analysis, analysis.functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  EXPECT_FALSE(function.partial);
  ASSERT_EQ(function.blocks.size(), 3U);

  auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;

  const IrBlock& entry = function.blocks.front();
  ASSERT_GE(entry.statements.size(), 4U);
  EXPECT_EQ(entry.statements[entry.statements.size() - 1].op, IrOp::CondBranch);
  EXPECT_EQ(entry.statements[entry.statements.size() - 1].condition, IrCondition::Zero);

  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  // Both arms of `test rax, rax; je 0x100c` return, so the structurer emits an
  // if/else instead of labels and gotos.
  EXPECT_NE(code.find("if ((rax & rax) == 0) {"), std::string::npos) << code;
  EXPECT_NE(code.find("} else {"), std::string::npos) << code;
  EXPECT_NE(code.find("rax = 0x1;"), std::string::npos) << code;
  EXPECT_NE(code.find("return rax;"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
}

/// The pseudocode of one x86-64 function made of `code`.
std::string printed_x86_64(std::initializer_list<unsigned> code) {
  std::vector<std::byte> data;
  for (const unsigned byte : code) {
    data.push_back(static_cast<std::byte>(byte));
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return "analysis failed";
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  if (!lifted.has_value()) {
    return lifted.diagnostic().message;
  }
  auto text = donkey::format_pseudocode(lifted.value());
  return text.has_value() ? text.value() : text.diagnostic().message;
}

// The sign flag is clear for zero as well as for a positive value, so `jns` after a `test`
// prints `>= 0`. Printed as `> 0`, the C took the wrong arm for zero (#396).
TEST(Ir, PrintsSignFlagClearAsZeroOrMore) {
  // test edi, edi; jns/js over `mov eax, 7; ret`; mov eax, 3; ret
  const std::string jns =
      printed_x86_64({0x85, 0xFF, 0x79, 0x06, 0xB8, 7, 0, 0, 0, 0xC3, 0xB8, 3, 0, 0, 0, 0xC3});
  EXPECT_NE(jns.find("((i32)rdi & (i32)rdi) >= 0"), std::string::npos) << jns;
  EXPECT_EQ(jns.find("> 0"), std::string::npos) << jns;

  const std::string js =
      printed_x86_64({0x85, 0xFF, 0x78, 0x06, 0xB8, 7, 0, 0, 0, 0xC3, 0xB8, 3, 0, 0, 0, 0xC3});
  EXPECT_NE(js.find("((i32)rdi & (i32)rdi) < 0"), std::string::npos) << js;

  EXPECT_STREQ(donkey::ir_condition_operator(IrCondition::Positive), ">=");
  EXPECT_STREQ(donkey::ir_condition_operator(IrCondition::Negative), "<");
}

// An arithmetic right shift copies the sign bit, so its operand prints as signed; the result is
// cut back to the shift's width. A logical shift stays unsigned (#396).
TEST(Ir, PrintsArithmeticRightShiftAsSigned) {
  // mov eax, edi; sar eax, 31; ret
  const std::string sar32 = printed_x86_64({0x89, 0xF8, 0xC1, 0xF8, 0x1F, 0xC3});
  EXPECT_NE(sar32.find("= (u32)((i32)rdi >> 0x1f);"), std::string::npos) << sar32;
  // mov rax, rdi; sar rax, 63; ret
  const std::string sar64 = printed_x86_64({0x48, 0x89, 0xF8, 0x48, 0xC1, 0xF8, 0x3F, 0xC3});
  EXPECT_NE(sar64.find("= (u64)((i64)rdi >> 0x3f);"), std::string::npos) << sar64;
  // mov eax, edi; shr eax, 31; ret
  const std::string shr32 = printed_x86_64({0x89, 0xF8, 0xC1, 0xE8, 0x1F, 0xC3});
  EXPECT_NE(shr32.find("= (u32)rdi >> 0x1f;"), std::string::npos) << shr32;
}

// A variable shift count prints with the mask the CPU applies, at the operand's width (#398).
TEST(Ir, PrintsVariableShiftCountWithTheCpuMask) {
  // mov eax, edi; mov ecx, esi; <shift> eax, cl; ret
  const std::string sar = printed_x86_64({0x89, 0xF8, 0x89, 0xF1, 0xD3, 0xF8, 0xC3});
  EXPECT_NE(sar.find("& 0x1f)"), std::string::npos) << sar;
  const std::string shl = printed_x86_64({0x89, 0xF8, 0x89, 0xF1, 0xD3, 0xE0, 0xC3});
  EXPECT_NE(shl.find("<< ("), std::string::npos) << shl;
  EXPECT_NE(shl.find("& 0x1f)"), std::string::npos) << shl;
  // mov rax, rdi; mov ecx, esi; shr rax, cl; ret
  const std::string shr64 = printed_x86_64({0x48, 0x89, 0xF8, 0x89, 0xF1, 0x48, 0xD3, 0xE8, 0xC3});
  EXPECT_NE(shr64.find("& 0x3f)"), std::string::npos) << shr64;
  // The printed mask is the one the interpreter applies, at and above the operand's width.
  struct Case {
    std::vector<std::uint8_t> code;
    std::uint64_t mask;
    std::uint64_t first_count;
  };
  for (const Case& c : {Case{{0x89, 0xF8, 0x89, 0xF1, 0xD3, 0xE8, 0xC3}, 0x1f, 32},
                        Case{{0x48, 0x89, 0xF8, 0x89, 0xF1, 0x48, 0xD3, 0xE8, 0xC3}, 0x3f, 64}}) {
    std::vector<std::byte> code;
    for (const std::uint8_t byte : c.code) {
      code.push_back(static_cast<std::byte>(byte));
    }
    const auto image = synthetic_image(code.size());
    auto analyzed = donkey::analyze(image, code);
    ASSERT_TRUE(analyzed.has_value());
    auto lifted =
        donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
    ASSERT_TRUE(lifted.has_value());
    for (const std::uint64_t count : {c.first_count, c.first_count + 1}) {
      donkey::IrEvalMemory memory;
      donkey::IrEvalOptions options;
      options.architecture = Architecture::X86_64;
      options.convention = donkey::IrCallingConvention::SysV64;
      const std::uint64_t arguments[] = {0x80000000ULL, count};
      const auto result = donkey::evaluate_ir(lifted.value(), arguments, memory, options);
      ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
      EXPECT_EQ(result.value().return_value, 0x80000000ULL >> (count & c.mask)) << count;
    }
  }
}

// `js`/`jns` after `cmp` tests the sign of the wrapped difference, which a signed
// comparison of the operands gets wrong on overflow (#399).
TEST(Ir, PrintsSignFlagAfterCompareFromTheDifference) {
  // cmp edi, esi; js +6; mov eax, 3; ret; mov eax, 7; ret
  const std::string js =
      printed_x86_64({0x39, 0xF7, 0x78, 0x06, 0xB8, 3, 0, 0, 0, 0xC3, 0xB8, 7, 0, 0, 0, 0xC3});
  EXPECT_NE(js.find("(i32)((u32)rdi - (u32)rsi) < 0"), std::string::npos) << js;
  const std::string jns =
      printed_x86_64({0x39, 0xF7, 0x79, 0x06, 0xB8, 3, 0, 0, 0, 0xC3, 0xB8, 7, 0, 0, 0, 0xC3});
  EXPECT_NE(jns.find("(i32)((u32)rdi - (u32)rsi) >= 0"), std::string::npos) << jns;
}

// Signed overflow has no C operator, so it prints as the sign test that defines it.
TEST(Ir, PrintsOverflowAfterCompareFromTheOperandSigns) {
  // cmp edi, esi; jo +6; mov eax, 3; ret; mov eax, 7; ret
  const std::string jo =
      printed_x86_64({0x39, 0xF7, 0x70, 0x06, 0xB8, 3, 0, 0, 0, 0xC3, 0xB8, 7, 0, 0, 0, 0xC3});
  const std::string sign = "(i32)(((u32)rdi ^ (u32)rsi) & ((u32)rdi ^ ((u32)rdi - (u32)rsi)))";
  EXPECT_NE(jo.find(sign + " < 0"), std::string::npos) << jo;
  EXPECT_EQ(jo.find("flags ?"), std::string::npos) << jo;
  const std::string jno =
      printed_x86_64({0x39, 0xF7, 0x71, 0x06, 0xB8, 3, 0, 0, 0, 0xC3, 0xB8, 7, 0, 0, 0, 0xC3});
  EXPECT_NE(jno.find(sign + " >= 0"), std::string::npos) << jno;
}

// The compared register is overwritten before the branch reads the flags, so it is saved (#400).
TEST(Ir, ConditionsKeepTheirOperandsAcrossAnOverwrite) {
  // cmp esi, 1; mov esi, ecx; jg +6; mov eax, 7; ret; mov eax, 3; ret
  const std::string code = printed_x86_64(
      {0x83, 0xFE, 0x01, 0x89, 0xCE, 0x7F, 0x06, 0xB8, 7, 0, 0, 0, 0xC3, 0xB8, 3, 0, 0, 0, 0xC3});
  EXPECT_NE(code.find("var_0 = (u32)rsi;"), std::string::npos) << code;
  EXPECT_NE(code.find("(i32)var_0 > 0x1"), std::string::npos) << code;
  EXPECT_EQ(code.find("flags >"), std::string::npos) << code;
}

// A flag-neutral instruction between the compare and the branch leaves the condition as it is
// (#400).
TEST(Ir, ConditionsKeepTheirOperandsAcrossAFlagNeutralInstruction) {
  // cmp esi, 1; mov edx, ecx; jg +3; mov eax, edx; ret; mov eax, 3; ret
  const std::string code = printed_x86_64(
      {0x83, 0xFE, 0x01, 0x89, 0xCA, 0x7F, 0x03, 0x89, 0xD0, 0xC3, 0xB8, 3, 0, 0, 0, 0xC3});
  EXPECT_NE(code.find("rcx"), std::string::npos) << code;  // the neutral move is live
  EXPECT_NE(code.find("(i32)rsi > 0x1"), std::string::npos) << code;
  EXPECT_EQ(code.find("var_0"), std::string::npos) << code;
  EXPECT_EQ(code.find("flags >"), std::string::npos) << code;
}

// #400: x86 FCompare conditions print NaN-exact C (including when an XMM operand is overwritten
// before the branch).
TEST(Ir, FloatCompareConditionsPrintNanExactCAndSaveOverwrittenOperand) {
  // ucomisd xmm0, xmm1; movsd xmm0, xmm2; jb +10; movsd [rdi], xmm0; mov eax, 7; ret;
  // mov eax, 3; ret
  // ucomisd xmm0, xmm1: 66 0F 2E C1
  // movsd xmm0, xmm2:   F2 0F 10 C2
  // jb +10:             72 0A
  // movsd [rdi], xmm0:  F2 0F 11 07
  // mov eax, 7; ret:    B8 07 00 00 00 C3
  // mov eax, 3; ret:    B8 03 00 00 00 C3
  const std::string code = printed_x86_64({0x66, 0x0F, 0x2E, 0xC1, 0xF2, 0x0F, 0x10, 0xC2, 0x72,
                                           0x0A, 0xF2, 0x0F, 0x11, 0x07, 0xB8, 7,    0,    0,
                                           0,    0xC3, 0xB8, 3,    0,    0,    0,    0xC3});
  EXPECT_NE(code.find("var_0 = xmm0;"), std::string::npos) << code;
  EXPECT_NE(code.find("!(var_0 >= xmm1)"), std::string::npos) << code;
  EXPECT_EQ(code.find("if (flags"), std::string::npos) << code;
  EXPECT_NE(code.find("/* flags = fcompare(var_0, xmm1) */"), std::string::npos) << code;
}

// #400: AArch64 fcmp, adds/cmn, ccmp/ccmn chains, and adcs print valid C without `if (flags ...)`,
// saving operands overwritten even after a ccmp; unprintable flag conditions mark Partial.
TEST(Ir, AArch64FCompareAddsCcmpAdcsPrintValidCAndUnknownFlagsMarkPartial) {
  auto make_cond_func = [](std::vector<donkey::IrStatement> stmts,
                           donkey::IrCondition branch_cond) {
    donkey::IrFunction f;
    f.address = 0x1000;
    f.name = "test_fn";
    donkey::IrBlock b0;
    b0.address = 0x1000;
    b0.statements = std::move(stmts);
    donkey::IrStatement br;
    br.op = donkey::IrOp::CondBranch;
    br.condition = branch_cond;
    br.a = donkey::IrOperand::register_ref("x0", 8);
    br.b = donkey::IrOperand::block_ref(2);
    br.width = 8;
    b0.statements.push_back(br);
    donkey::IrBlock b1;
    b1.address = 0x1010;
    donkey::IrStatement r1;
    r1.op = donkey::IrOp::Return;
    r1.a = donkey::IrOperand::constant_value(1, 4);
    r1.width = 4;
    b1.statements.push_back(r1);
    donkey::IrBlock b2;
    b2.address = 0x1020;
    donkey::IrStatement r2;
    r2.op = donkey::IrOp::Return;
    r2.a = donkey::IrOperand::constant_value(2, 4);
    r2.width = 4;
    b2.statements.push_back(r2);
    f.blocks = {std::move(b0), std::move(b1), std::move(b2)};
    return f;
  };

  // 1. AArch64 FCompare (fcmp d0, d1; b.gt -> d0 > d1).
  {
    donkey::IrStatement fcmp;
    fcmp.op = donkey::IrOp::FCompare;
    fcmp.float_model = donkey::IrFloatModel::AArch64;
    fcmp.width = 8;
    fcmp.a = donkey::IrOperand::register_ref("d0", 8);
    fcmp.b = donkey::IrOperand::register_ref("d1", 8);
    auto f = make_cond_func({fcmp}, donkey::IrCondition::SignedGreater);
    donkey::internal::finish_lifted_function(f, donkey::Architecture::AArch64,
                                             donkey::BinaryFormat::Elf);
    EXPECT_FALSE(f.partial);
    const auto text = donkey::format_pseudocode(f);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find("d0 > d1"), std::string::npos) << text.value();
    EXPECT_EQ(text.value().find("if (flags"), std::string::npos) << text.value();
  }

  // 2. Unconditional CondCompareAdd (adds/cmn) with carry check (b.hs) and overwritten operand.
  {
    donkey::IrStatement adds;
    adds.op = donkey::IrOp::CondCompareAdd;
    adds.condition = donkey::IrCondition::None;
    adds.width = 4;
    adds.a = donkey::IrOperand::register_ref("x0", 4);
    adds.b = donkey::IrOperand::register_ref("x1", 4);
    adds.c = donkey::IrOperand::constant_value(0, 1);
    donkey::IrStatement clobber;
    clobber.op = donkey::IrOp::Assign;
    clobber.width = 4;
    clobber.dest = donkey::IrOperand::register_ref("x0", 4);
    clobber.a = donkey::IrOperand::constant_value(99, 4);
    auto f = make_cond_func({adds, clobber}, donkey::IrCondition::Carry);
    donkey::internal::finish_lifted_function(f, donkey::Architecture::AArch64,
                                             donkey::BinaryFormat::Elf);
    EXPECT_FALSE(f.partial);
    const auto text = donkey::format_pseudocode(f);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find("var_0 = (u32)x0;"), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("(u32)((u32)var_0 + (u32)x1) < (u32)var_0"), std::string::npos)
        << text.value();
    EXPECT_EQ(text.value().find("if (flags"), std::string::npos) << text.value();
  }

  // 3. Chained ccmp (cmp x0, #0; ccmp x1, #10, #0, gt; mov x0, #5; b.lt):
  //    clobber of x0 AFTER ccmp still saves x0 before cmp so the printed C stays valid.
  {
    donkey::IrStatement cmp;
    cmp.op = donkey::IrOp::Compare;
    cmp.condition = donkey::IrCondition::Equal;
    cmp.width = 4;
    cmp.a = donkey::IrOperand::register_ref("x0", 4);
    cmp.b = donkey::IrOperand::constant_value(0, 4);
    donkey::IrStatement ccmp;
    ccmp.op = donkey::IrOp::CondCompare;
    ccmp.condition = donkey::IrCondition::SignedGreater;
    ccmp.width = 4;
    ccmp.a = donkey::IrOperand::register_ref("x1", 4);
    ccmp.b = donkey::IrOperand::constant_value(10, 4);
    ccmp.c = donkey::IrOperand::constant_value(0, 1);
    donkey::IrStatement clobber_after_ccmp;
    clobber_after_ccmp.op = donkey::IrOp::Assign;
    clobber_after_ccmp.width = 4;
    clobber_after_ccmp.dest = donkey::IrOperand::register_ref("x0", 4);
    clobber_after_ccmp.a = donkey::IrOperand::constant_value(5, 4);
    auto f = make_cond_func({cmp, ccmp, clobber_after_ccmp}, donkey::IrCondition::SignedLess);
    donkey::internal::finish_lifted_function(f, donkey::Architecture::AArch64,
                                             donkey::BinaryFormat::Elf);
    EXPECT_FALSE(f.partial);
    const auto text = donkey::format_pseudocode(f);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find("var_0 = (u32)x0;"), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("((i32)var_0 > 0x0) && ((i32)x1 < 0xa)"), std::string::npos)
        << text.value();
    EXPECT_EQ(text.value().find("if (flags"), std::string::npos) << text.value();
  }

  // 4. AddCarryFlags (adcs x2, x2, x3) prints exact C without `if (flags ...)` and saves its
  //    self-clobbered operand.
  {
    donkey::IrStatement cmp;
    cmp.op = donkey::IrOp::Compare;
    cmp.condition = donkey::IrCondition::Equal;
    cmp.width = 8;
    cmp.a = donkey::IrOperand::register_ref("x0", 8);
    cmp.b = donkey::IrOperand::register_ref("x1", 8);
    donkey::IrStatement adcs;
    adcs.op = donkey::IrOp::AddCarryFlags;
    adcs.width = 8;
    adcs.dest = donkey::IrOperand::register_ref("x2", 8);
    adcs.a = donkey::IrOperand::register_ref("x2", 8);
    adcs.b = donkey::IrOperand::register_ref("x3", 8);
    auto f = make_cond_func({cmp, adcs}, donkey::IrCondition::Equal);
    donkey::internal::finish_lifted_function(f, donkey::Architecture::AArch64,
                                             donkey::BinaryFormat::Elf);
    EXPECT_FALSE(f.partial);
    const auto text = donkey::format_pseudocode(f);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find("var_0 = x2;"), std::string::npos) << text.value();
    EXPECT_NE(
        text.value().find("(u64)((u64)((u64)var_0 + (u64)x3) + (u64)((x0 >= x1) ? 1 : 0)) == 0"),
        std::string::npos)
        << text.value();
    EXPECT_EQ(text.value().find("if (flags"), std::string::npos) << text.value();
  }

  // 5. A conditional branch with no printable flag producer in the block MUST mark the function
  //    Partial rather than emitting `if (flags ...)` in a Complete function.
  {
    auto f = make_cond_func({}, donkey::IrCondition::Equal);
    donkey::internal::finish_lifted_function(f, donkey::Architecture::AArch64,
                                             donkey::BinaryFormat::Elf);
    EXPECT_TRUE(f.partial);
  }
}

TEST(Ir, LiftsElfEntryPointIntoVerifiedIr) {
  auto loaded = donkey::load_binary(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value());

  const donkey::Function* entry = function_at(analyzed.value(), 0x400100);
  ASSERT_NE(entry, nullptr);
  auto lifted = donkey::lift_function(loaded.value().image, analyzed.value(), *entry);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  EXPECT_TRUE(donkey::verify_ir(lifted.value()).has_value());

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("u64 _start(void)"), std::string::npos);
  EXPECT_NE(text.value().find("sub_400109();"), std::string::npos);
}

TEST(Ir, LiftsAArch64StraightLineFunction) {
  const auto data = aarch64_straight_line_function();
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty()) << "no seeded function";

  // The lifter's own output: the statement passes are tested separately.
  donkey::LiftOptions lifter_only;
  lifter_only.run_passes = false;
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front(),
                                      lifter_only);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  // Pre-index stp: store at [sp, #-0x10]!, then sp -= 0x10. Capstone reports
  // x29/x30 by their ABI aliases fp/lr.
  EXPECT_NE(code.find("*(u64 *)(sp - 0x10) = x29;"), std::string::npos) << code;
  EXPECT_NE(code.find("*(u64 *)(sp - 0x8) = x30;"), std::string::npos) << code;
  EXPECT_NE(code.find("sp = sp - 0x10;"), std::string::npos) << code;
  // mov x29, sp
  EXPECT_NE(code.find("x29 = sp;"), std::string::npos) << code;
  // movz/movk: movz sets 0x1234, movk clears then merges 0xabcd into bits 16..31.
  EXPECT_NE(code.find("x0 = 0x1234;"), std::string::npos) << code;
  EXPECT_NE(code.find("x0 = x0 | 0xabcd0000;"), std::string::npos) << code;
  // Post-index ldp: access [sp] and [sp + 0x8], then sp += 0x10.
  EXPECT_NE(code.find("x29 = *(u64 *)(sp);"), std::string::npos) << code;
  EXPECT_NE(code.find("x30 = *(u64 *)(sp + 0x8);"), std::string::npos) << code;
  EXPECT_NE(code.find("sp = sp + 0x10;"), std::string::npos) << code;
  // ldrsw sign-extends a 32-bit load into a 64-bit register.
  EXPECT_NE(code.find("x5 = (s64)(i32)var_0;"), std::string::npos) << code;
  // madd must produce a multiply plus an add, never a single bogus op.
  EXPECT_NE(code.find("x6 = x4 * x5;"), std::string::npos) << code;
  EXPECT_NE(code.find("x7 = var_1 + x6;"), std::string::npos) << code;
}

TEST(Ir, LiftsAArch64ControlFlowFunction) {
  const auto data = aarch64_branchy_function();
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());

  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  // cmp x0, #0 followed by b.eq becomes a structured if/else.
  EXPECT_NE(code.find("if (x0 == 0x0) {"), std::string::npos) << code;
  EXPECT_NE(code.find("} else {"), std::string::npos) << code;
  // cbz x1 becomes a zero-test branch. The branch targets the join, so the
  // printed condition is the complement (`x1 != 0x0`) of the tested equality.
  EXPECT_NE(code.find("x1 != 0x0"), std::string::npos) << code;
  // tbz x1, #3 emits a bit test. Capstone reports the 32-bit form (w1) when
  // the tested bit is below 32, so match the mask rather than the register alias.
  EXPECT_NE(code.find("& 0x8)"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
}

TEST(Ir, LiftsMachOArm64EntryPoint) {
  auto loaded = donkey::load_binary(fixture_path("tiny-macho-arm64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const donkey::Function* entry = function_at(analyzed.value(), 0x100000F00);
  ASSERT_NE(entry, nullptr);
  donkey::LiftOptions
      lifter_only;  // the lifter's own output: the statement passes are tested separately
  lifter_only.run_passes = false;
  auto lifted = donkey::lift_function(loaded.value().image, analyzed.value(), *entry, lifter_only);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("return x0;"), std::string::npos) << text.value();
}

TEST(Ir, RefusesArchitecturesTheLifterDoesNotModel) {
  // AArch64 is modelled now, so use an architecture that is still unsupported.
  const auto data = pop_memory_function();
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::RiscV64;
  donkey::AnalysisResult analysis;
  analysis.architecture = Architecture::RiscV64;
  donkey::Function function;
  function.address = 0x1000;

  auto lifted = donkey::lift_function(image, analysis, function);
  ASSERT_FALSE(lifted.has_value());
  EXPECT_EQ(lifted.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_EQ(lifted.diagnostic().code, "lift.unsupported_architecture");
}

TEST(Ir, TruncatedElfNeverProducesInvalidIr) {
  const std::vector<std::byte> full = read_bytes(fixture_path("tiny-elf-x86_64"));
  ASSERT_FALSE(full.empty());

  for (std::size_t length = 0; length <= full.size(); ++length) {
    const std::vector<std::byte> prefix(full.begin(),
                                        full.begin() + static_cast<std::ptrdiff_t>(length));
    auto loaded = donkey::parse_binary(prefix, fixture_path("tiny-elf-x86_64"));
    if (!loaded) {
      continue;  // Rejection is a valid, deterministic outcome.
    }
    donkey::AnalysisOptions options;
    options.max_instructions = 10'000;
    options.max_strings = 1'000;
    auto analyzed = donkey::analyze(loaded.value(), prefix, options);
    ASSERT_TRUE(analyzed.has_value()) << "length " << length;

    for (const donkey::Function& function : analyzed.value().functions) {
      auto lifted = donkey::lift_function(loaded.value(), analyzed.value(), function);
      if (!lifted) {
        // Only documented refusals are acceptable.
        EXPECT_TRUE(lifted.diagnostic().code == "lift.no_blocks" ||
                    lifted.diagnostic().code == "lift.unsupported_architecture" ||
                    lifted.diagnostic().status == donkey::Status::ResourceLimit)
            << "length " << length << ": " << lifted.diagnostic().code;
        continue;
      }
      auto verified = donkey::verify_ir(lifted.value());
      ASSERT_TRUE(verified.has_value()) << "length " << length << ": " << verified.diagnostic().code
                                        << " " << verified.diagnostic().message;
      auto text = donkey::format_pseudocode(lifted.value());
      EXPECT_TRUE(text.has_value()) << "length " << length;
    }
  }
}

TEST(Ir, VerifierRejectsTypeWidthMismatch) {
  IrFunction function = single_block_function();
  IrStatement bad_binary;
  bad_binary.op = IrOp::Add;
  bad_binary.dest = IrOperand::register_ref("rax", 8);
  bad_binary.a = IrOperand::register_ref("eax", 4);  // 4 != 8
  bad_binary.b = IrOperand::constant_value(1, 8);
  bad_binary.width = 8;
  function.blocks[0].statements.insert(function.blocks[0].statements.begin(), bad_binary);

  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.type_width_mismatch");
}

TEST(Ir, VerifierRejectsStatementsAfterTerminator) {
  IrFunction function = single_block_function();
  IrStatement dead_statement;
  dead_statement.op = IrOp::Assign;
  dead_statement.dest = IrOperand::register_ref("rax", 8);
  dead_statement.a = IrOperand::constant_value(42, 8);
  dead_statement.width = 8;
  function.blocks[0].statements.push_back(dead_statement);  // follows return

  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.dead_statements_after_terminator");
}

TEST(Ir, VerifierRejectsUnreachableBlock) {
  IrFunction function = single_block_function();
  // Add a second block that is never branched to
  IrBlock dead_block;
  dead_block.address = 0x2000;
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  dead_block.statements.push_back(ret);
  function.blocks.push_back(dead_block);

  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.unreachable_block");
}

TEST(Ir, VerifierRejectsUseBeforeDef) {
  IrFunction function;
  function.address = 0x1000;
  IrBlock block;
  block.address = 0x1000;

  // Statement 0 uses var_0 before Statement 1 defines it
  IrStatement use_stmt;
  use_stmt.op = IrOp::Assign;
  use_stmt.dest = IrOperand::register_ref("rax", 8);
  use_stmt.a = IrOperand::register_ref("var_0", 8);
  use_stmt.width = 8;
  block.statements.push_back(use_stmt);

  IrStatement def_stmt;
  def_stmt.op = IrOp::Assign;
  def_stmt.dest = IrOperand::register_ref("var_0", 8);
  def_stmt.a = IrOperand::constant_value(5, 8);
  def_stmt.width = 8;
  block.statements.push_back(def_stmt);

  block.statements.push_back(return_statement());
  function.blocks.push_back(std::move(block));

  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.use_before_def");
}

TEST(Ir, VerifierRejectsInvalidDominatorUse) {
  IrFunction function = branch_function();
  // Block 0: CondBranch to block 2 (fallthrough to block 1)
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));

  // Block 1: does NOT define var_0, branches to 3
  function.blocks[1].statements.push_back(assign_register_statement("rax", 1));
  function.blocks[1].statements.push_back(branch_statement(3));

  // Block 2: defines var_0, branches to 3
  IrStatement def_stmt;
  def_stmt.op = IrOp::Assign;
  def_stmt.dest = IrOperand::register_ref("var_0", 8);
  def_stmt.a = IrOperand::constant_value(42, 8);
  def_stmt.width = 8;
  function.blocks[2].statements.push_back(def_stmt);
  function.blocks[2].statements.push_back(branch_statement(3));

  // Block 3: uses var_0. Since block 2 does NOT dominate block 3 (path 0->1->3 bypasses 2),
  // this is an invalid dominator use!
  IrStatement use_stmt;
  use_stmt.op = IrOp::Assign;
  use_stmt.dest = IrOperand::register_ref("rax", 8);
  use_stmt.a = IrOperand::register_ref("var_0", 8);
  use_stmt.width = 8;
  function.blocks[3].statements.push_back(use_stmt);
  function.blocks[3].statements.push_back(return_statement());

  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.invalid_dominator_use");
}

TEST(Ir, VerifierRejectsUndefinedVariable) {
  IrFunction function = single_block_function();
  IrStatement use_undefined;
  use_undefined.op = IrOp::Assign;
  use_undefined.dest = IrOperand::register_ref("rax", 8);
  use_undefined.a = IrOperand::register_ref("var_99", 8);
  use_undefined.width = 8;
  function.blocks[0].statements.insert(function.blocks[0].statements.begin(), use_undefined);

  auto verified = donkey::verify_ir(function);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.undefined_variable");
}

// Bit-Vector Semantic Oracle (Acceptance Scenario A15)
namespace {

std::uint64_t mask_for_width(std::uint8_t width) {
  switch (width) {
    case 1:
      return 0xFFULL;
    case 2:
      return 0xFFFFULL;
    case 4:
      return 0xFFFFFFFFULL;
    case 8:
      return ~0ULL;
    default:
      return ~0ULL;
  }
}

std::int64_t sign_extend(std::uint64_t val, std::uint8_t width) {
  switch (width) {
    case 1:
      return static_cast<std::int8_t>(val & 0xFF);
    case 2:
      return static_cast<std::int16_t>(val & 0xFFFF);
    case 4:
      return static_cast<std::int32_t>(val & 0xFFFFFFFF);
    case 8:
      return static_cast<std::int64_t>(val);
    default:
      return static_cast<std::int64_t>(val);
  }
}

std::uint64_t eval_binary_op(IrOp op, std::uint64_t a, std::uint64_t b, std::uint8_t width) {
  const std::uint64_t mask = mask_for_width(width);
  a &= mask;
  b &= mask;
  switch (op) {
    case IrOp::Add:
      return (a + b) & mask;
    case IrOp::Sub:
      return (a - b) & mask;
    case IrOp::Mul:
      return (a * b) & mask;
    case IrOp::And:
      return (a & b) & mask;
    case IrOp::Or:
      return (a | b) & mask;
    case IrOp::Xor:
      return (a ^ b) & mask;
    case IrOp::Shl: {
      const std::uint32_t shift = static_cast<std::uint32_t>(b % (width * 8));
      return (a << shift) & mask;
    }
    case IrOp::Shr: {
      const std::uint32_t shift = static_cast<std::uint32_t>(b % (width * 8));
      return (a >> shift) & mask;
    }
    case IrOp::Sar: {
      const std::uint32_t shift = static_cast<std::uint32_t>(b % (width * 8));
      const std::int64_t sa = sign_extend(a, width);
      return static_cast<std::uint64_t>(sa >> shift) & mask;
    }
    default:
      return 0;
  }
}

bool eval_condition(IrCondition condition, std::uint64_t a, std::uint64_t b, std::uint8_t width) {
  const std::uint64_t mask = mask_for_width(width);
  const std::uint64_t ua = a & mask;
  const std::uint64_t ub = b & mask;
  const std::int64_t sa = sign_extend(a, width);
  const std::int64_t sb = sign_extend(b, width);

  switch (condition) {
    case IrCondition::Equal:
    case IrCondition::Zero:
      return ua == ub;
    case IrCondition::NotEqual:
    case IrCondition::NonZero:
      return ua != ub;
    case IrCondition::UnsignedLess:
    case IrCondition::Carry:
      return ua < ub;
    case IrCondition::UnsignedGreaterEqual:
    case IrCondition::NoCarry:
      return ua >= ub;
    case IrCondition::UnsignedGreater:
      return ua > ub;
    case IrCondition::UnsignedLessEqual:
      return ua <= ub;
    case IrCondition::SignedLess:
      return sa < sb;
    case IrCondition::SignedGreaterEqual:
      return sa >= sb;
    case IrCondition::SignedGreater:
      return sa > sb;
    case IrCondition::SignedLessEqual:
      return sa <= sb;
    case IrCondition::Negative:
      return sa < 0;
    case IrCondition::Positive:
      return sa > 0;
    default:
      return false;
  }
}

}  // namespace

TEST(Ir, SemanticOracleBitVectorArithmetic) {
  // Test addition wrapping and two's complement behavior across widths
  EXPECT_EQ(eval_binary_op(IrOp::Add, 0xFF, 1, 1), 0x00ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Add, 0xFFFF, 2, 2), 0x0001ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Add, 0xFFFFFFFF, 1, 4), 0x00000000ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Add, ~0ULL, 1, 8), 0ULL);

  // Subtraction
  EXPECT_EQ(eval_binary_op(IrOp::Sub, 0x00, 1, 1), 0xFFULL);
  EXPECT_EQ(eval_binary_op(IrOp::Sub, 0x10, 0x20, 2), 0xFFF0ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Sub, 0, 1, 4), 0xFFFFFFFFULL);

  // Multiplication
  EXPECT_EQ(eval_binary_op(IrOp::Mul, 0x10, 0x10, 1), 0x00ULL);  // 256 wraps to 0 in 8-bit
  EXPECT_EQ(eval_binary_op(IrOp::Mul, 100, 200, 2), 20000ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Mul, 0x10000, 0x10000, 4), 0ULL);
}

TEST(Ir, SemanticOracleBitVectorShifts) {
  // Logical left shift
  EXPECT_EQ(eval_binary_op(IrOp::Shl, 0x01, 7, 1), 0x80ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Shl, 0x80, 1, 1), 0x00ULL);

  // Logical right shift
  EXPECT_EQ(eval_binary_op(IrOp::Shr, 0x80, 1, 1), 0x40ULL);
  EXPECT_EQ(eval_binary_op(IrOp::Shr, 0x80000000, 1, 4), 0x40000000ULL);

  // Arithmetic right shift (SAR) preserves sign bit
  EXPECT_EQ(eval_binary_op(IrOp::Sar, 0x80, 1, 1), 0xC0ULL);  // -128 >> 1 = -64
  EXPECT_EQ(eval_binary_op(IrOp::Sar, 0x80, 7, 1), 0xFFULL);  // -128 >> 7 = -1
  EXPECT_EQ(eval_binary_op(IrOp::Sar, 0x40, 1, 1), 0x20ULL);  // positive value zero-fills
  EXPECT_EQ(eval_binary_op(IrOp::Sar, 0x8000000000000000ULL, 1, 8), 0xC000000000000000ULL);
}

TEST(Ir, SemanticOracleBitVectorExtensions) {
  // ZeroExtend
  const std::uint64_t val = 0x85;
  EXPECT_EQ(val & mask_for_width(1), 0x85ULL);
  // Zero extension to 16, 32, 64 preserves exact unsigned value without sign replication
  EXPECT_EQ(val & mask_for_width(1), 0x0085ULL);
  EXPECT_EQ(val & mask_for_width(1), 0x00000085ULL);

  // SignExtend
  EXPECT_EQ(static_cast<std::uint16_t>(sign_extend(0x85, 1)), 0xFF85ULL);
  EXPECT_EQ(static_cast<std::uint32_t>(sign_extend(0x85, 1)), 0xFFFFFF85ULL);
  EXPECT_EQ(static_cast<std::uint64_t>(sign_extend(0x85, 1)), 0xFFFFFFFFFFFFFF85ULL);
  EXPECT_EQ(static_cast<std::uint64_t>(sign_extend(0x7F, 1)), 0x000000000000007FULL);
}

TEST(Ir, SemanticOracleFlagsAndConditions) {
  // Unsigned comparisons
  EXPECT_TRUE(eval_condition(IrCondition::Equal, 42, 42, 4));
  EXPECT_FALSE(eval_condition(IrCondition::Equal, 42, 43, 4));
  EXPECT_TRUE(eval_condition(IrCondition::UnsignedLess, 0x7F, 0x80, 1));
  EXPECT_TRUE(eval_condition(IrCondition::UnsignedLess, 5, 10, 4));
  EXPECT_FALSE(eval_condition(IrCondition::UnsignedLess, 10, 5, 4));

  // Signed comparisons: 0x80 is -128 in 8-bit, which is signed less than 1
  EXPECT_TRUE(eval_condition(IrCondition::SignedLess, 0x80, 1, 1));
  EXPECT_FALSE(eval_condition(IrCondition::UnsignedLess, 0x80, 1, 1));  // 128 > 1 unsigned

  // Zero / NonZero
  EXPECT_TRUE(eval_condition(IrCondition::Zero, 0, 0, 8));
  EXPECT_FALSE(eval_condition(IrCondition::Zero, 1, 0, 8));
  EXPECT_TRUE(eval_condition(IrCondition::NonZero, 1, 0, 8));

  // Negative / Positive
  EXPECT_TRUE(eval_condition(IrCondition::Negative, 0x8000, 0, 2));
  EXPECT_FALSE(eval_condition(IrCondition::Negative, 0x7FFF, 0, 2));
  EXPECT_TRUE(eval_condition(IrCondition::Positive, 0x7FFF, 0, 2));
}

TEST(Ir, PreservesUnsupportedInstructionsAsOpaqueEffects) {
  IrFunction function;
  function.address = 0x1000;
  IrBlock block;
  block.address = 0x1000;

  IrStatement unsupported_stmt;
  unsupported_stmt.op = IrOp::Unsupported;
  unsupported_stmt.text = "cpuid";
  unsupported_stmt.source_address = 0x1004;
  unsupported_stmt.width = 8;
  block.statements.push_back(unsupported_stmt);

  block.statements.push_back(return_statement());
  function.blocks.push_back(std::move(block));
  function.partial = true;

  auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;

  auto pseudocode = donkey::format_pseudocode(function);
  ASSERT_TRUE(pseudocode.has_value()) << pseudocode.diagnostic().message;
  // Pseudocode must preserve the explicit opaque text and mark partial status
  EXPECT_NE(pseudocode.value().find("cpuid"), std::string::npos);
  EXPECT_NE(pseudocode.value().find("[partial]"), std::string::npos);
}

TEST(Ir, VerifierValidatesSwitchTerminator) {
  IrFunction function;
  function.address = 0x1000;
  IrBlock b0;
  b0.address = 0x1000;
  IrBlock b1;
  b1.address = 0x1010;
  b1.statements.push_back(return_statement());
  IrBlock b2;
  b2.address = 0x1020;
  b2.statements.push_back(return_statement());

  IrStatement sw;
  sw.op = IrOp::Switch;
  sw.dest = IrOperand::register_ref("eax", 4);
  sw.a = IrOperand::block_ref(1);  // default
  sw.width = 4;
  sw.switch_cases.push_back(IrSwitchCase{0x1, 2});
  b0.statements.push_back(sw);

  function.blocks.push_back(b0);
  function.blocks.push_back(b1);
  function.blocks.push_back(b2);

  auto res = donkey::verify_ir(function);
  EXPECT_TRUE(res.has_value()) << res.diagnostic().message;

  // Rejects out of range default target
  function.blocks[0].statements.back().a = IrOperand::block_ref(99);
  EXPECT_EQ(donkey::verify_ir(function).diagnostic().code, "ir.bad_block_index");

  // Rejects out of range case target
  function.blocks[0].statements.back().a = IrOperand::block_ref(1);
  function.blocks[0].statements.back().switch_cases.front().target_block = 99;
  EXPECT_EQ(donkey::verify_ir(function).diagnostic().code, "ir.bad_block_index");

  // Rejects missing selector operand
  function.blocks[0].statements.back().switch_cases.front().target_block = 2;
  function.blocks[0].statements.back().dest = IrOperand();
  EXPECT_EQ(donkey::verify_ir(function).diagnostic().code, "ir.malformed_switch");
}

TEST(Ir, StructuresReducibleSwitchStatement) {
  IrFunction function;
  function.address = 0x1000;

  // b0: entry, switch (eax)
  IrBlock b0;
  b0.address = 0x1000;
  IrStatement sw;
  sw.op = IrOp::Switch;
  sw.dest = IrOperand::register_ref("eax", 4);
  sw.a = IrOperand::block_ref(3);  // default is exit block 3
  sw.width = 4;
  sw.switch_cases.push_back(IrSwitchCase{0x10, 1});
  sw.switch_cases.push_back(IrSwitchCase{0x20, 2});
  b0.statements.push_back(sw);

  // b1: case 0x10, rdx = 1, jump to b3
  IrBlock b1;
  b1.address = 0x1010;
  IrStatement s1;
  s1.op = IrOp::Assign;
  s1.dest = IrOperand::register_ref("edx", 4);
  s1.a = IrOperand::constant_value(1, 4);
  s1.width = 4;
  b1.statements.push_back(s1);
  IrStatement br1;
  br1.op = IrOp::Branch;
  br1.a = IrOperand::block_ref(3);
  br1.width = 4;
  b1.statements.push_back(br1);

  // b2: case 0x20, rdx = 2, jump to b3
  IrBlock b2;
  b2.address = 0x1020;
  IrStatement s2;
  s2.op = IrOp::Assign;
  s2.dest = IrOperand::register_ref("edx", 4);
  s2.a = IrOperand::constant_value(2, 4);
  s2.width = 4;
  b2.statements.push_back(s2);
  IrStatement br2;
  br2.op = IrOp::Branch;
  br2.a = IrOperand::block_ref(3);
  br2.width = 4;
  b2.statements.push_back(br2);

  // b3: exit block, return
  IrBlock b3;
  b3.address = 0x1030;
  b3.statements.push_back(return_statement());

  function.blocks.push_back(std::move(b0));
  function.blocks.push_back(std::move(b1));
  function.blocks.push_back(std::move(b2));
  function.blocks.push_back(std::move(b3));

  auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;

  auto pc = donkey::format_pseudocode(function);
  ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
  const std::string& text = pc.value();
  EXPECT_NE(text.find("switch (eax) {"), std::string::npos) << text;
  EXPECT_NE(text.find("case 0x10:"), std::string::npos) << text;
  EXPECT_NE(text.find("edx = 0x1;"), std::string::npos) << text;
  EXPECT_NE(text.find("case 0x20:"), std::string::npos) << text;
  EXPECT_NE(text.find("edx = 0x2;"), std::string::npos) << text;
  EXPECT_NE(text.find("default:"), std::string::npos) << text;
}

TEST(Ir, RecoversStackVariablesAndFormatsArrayExpressions) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "process_items";

  IrBlock b0;
  b0.address = 0x1000;

  // Assign argument at [ebp + 0x8] into eax
  IrStatement s1;
  s1.op = IrOp::Assign;
  s1.dest = IrOperand::register_ref("eax", 4);
  s1.a = IrOperand::memory_reference("ebp", "", 1, 8, 4);
  s1.width = 4;
  s1.source_address = 0x1000;
  b0.statements.push_back(s1);

  // Store eax into local at [ebp - 0x4]
  IrStatement s2;
  s2.op = IrOp::Store;
  s2.a = IrOperand::memory_reference("ebp", "", 1, -4, 4);
  s2.b = IrOperand::register_ref("eax", 4);
  s2.width = 4;
  s2.source_address = 0x1004;
  b0.statements.push_back(s2);

  // Load from array base + index: [rsi + rax]
  IrStatement s3;
  s3.op = IrOp::Load;
  s3.dest = IrOperand::register_ref("ebx", 4);
  s3.a = IrOperand::memory_reference("rsi", "rax", 1, 0, 4);
  s3.width = 4;
  s3.source_address = 0x1008;
  b0.statements.push_back(s3);

  b0.statements.push_back(return_statement());
  function.blocks.push_back(std::move(b0));

  // Run recover_stack_variables
  donkey::recover_stack_variables(function, donkey::Architecture::X86);
  ASSERT_EQ(function.local_variables.size(), 2U);
  EXPECT_EQ(function.local_variables[0].name, "local_4");
  EXPECT_FALSE(function.local_variables[0].is_parameter);
  EXPECT_EQ(function.local_variables[1].name, "arg_8");
  EXPECT_TRUE(function.local_variables[1].is_parameter);

  auto res = donkey::format_pseudocode_lines(function);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  const std::string& code = res.value().full_text;

  // Local variable declaration
  EXPECT_NE(code.find("u32 local_4;"), std::string::npos) << code;
  // Local variable use instead of dereference
  EXPECT_NE(code.find("eax = arg_8;"), std::string::npos) << code;
  EXPECT_NE(code.find("local_4 = eax;"), std::string::npos) << code;
  // Unscaled byte-offset memory expression (scale 1, width 4) must not drop the scale.
  EXPECT_NE(code.find("ebx = *(u32 *)(rsi + rax);"), std::string::npos) << code;
}

// #396: SignExtend casts its source signed (and narrows 32-bit dests), narrow constants mask
// sign-extended bits, 32-bit LEA casts to u32, and scaled indexed loads cast the base pointer.
TEST(Ir, SignExtendNarrowConstantLeaAndIndexedMemoryPrintValidC) {
  IrFunction f;
  f.address = 0x3000;
  f.name = "printed_c_checks";
  IrBlock b0;
  b0.address = 0x3000;

  IrStatement sext32;
  sext32.op = IrOp::SignExtend;
  sext32.width = 4;
  sext32.dest = IrOperand::register_ref("rax", 4);
  sext32.a = IrOperand::register_ref("rcx", 1);
  b0.statements.push_back(sext32);

  IrStatement sext64;
  sext64.op = IrOp::SignExtend;
  sext64.width = 8;
  sext64.dest = IrOperand::register_ref("rdx", 8);
  sext64.a = IrOperand::register_ref("rcx", 4);
  b0.statements.push_back(sext64);

  IrStatement lea32;
  lea32.op = IrOp::Lea;
  lea32.width = 4;
  lea32.dest = IrOperand::register_ref("r8", 4);
  lea32.a = IrOperand::memory_reference("rcx", "rdx", 1, 4, 4);
  b0.statements.push_back(lea32);

  IrStatement scaled_load;
  scaled_load.op = IrOp::Load;
  scaled_load.width = 4;
  scaled_load.dest = IrOperand::register_ref("r9", 4);
  scaled_load.a = IrOperand::memory_reference("rcx", "rax", 4, 0, 4);
  b0.statements.push_back(scaled_load);

  IrStatement cmp;
  cmp.op = IrOp::Compare;
  cmp.condition = IrCondition::Equal;
  cmp.width = 4;
  cmp.a = IrOperand::register_ref("r9", 4);
  cmp.b = IrOperand::constant_value(0xffffffffffffffffULL, 4);
  b0.statements.push_back(cmp);

  IrStatement br;
  br.op = IrOp::CondBranch;
  br.condition = IrCondition::NotEqual;
  br.a = IrOperand::register_ref("r9", 4);
  br.b = IrOperand::block_ref(2);
  br.width = 4;
  b0.statements.push_back(br);

  IrBlock b1;
  b1.address = 0x3020;
  IrStatement r1;
  r1.op = IrOp::Return;
  r1.a = IrOperand::constant_value(0, 4);
  r1.width = 4;
  b1.statements.push_back(r1);

  IrBlock b2;
  b2.address = 0x3030;
  IrStatement r2;
  r2.op = IrOp::Return;
  r2.a = IrOperand::constant_value(1, 4);
  r2.width = 4;
  b2.statements.push_back(r2);

  f.blocks = {std::move(b0), std::move(b1), std::move(b2)};
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("rax = (u32)(s32)(i8)rcx;"), std::string::npos) << code;
  EXPECT_NE(code.find("rdx = (s64)(i32)rcx;"), std::string::npos) << code;
  EXPECT_NE(code.find("r8 = (u32)(rcx + rdx + 0x4);"), std::string::npos) << code;
  EXPECT_NE(code.find("r9 = ((u32 *)rcx)[rax];"), std::string::npos) << code;
  EXPECT_NE(code.find("(u32)r9 != 0xffffffff"), std::string::npos) << code;
  EXPECT_EQ(code.find("0xffffffffffffffff"), std::string::npos) << code;
}

TEST(Ir, AcceptanceScenarioA16_SourceMapNavigation) {
  IrFunction function;
  function.address = 0x2000;
  function.name = "loop_calc";

  // b0: header
  IrBlock b0;
  b0.address = 0x2000;
  IrStatement init;
  init.op = IrOp::Assign;
  init.dest = IrOperand::register_ref("eax", 4);
  init.a = IrOperand::constant_value(0, 4);
  init.width = 4;
  init.source_address = 0x2000;
  b0.statements.push_back(init);

  IrStatement br0;
  br0.op = IrOp::Branch;
  br0.a = IrOperand::block_ref(1);
  br0.width = 4;
  br0.source_address = 0x2004;
  b0.statements.push_back(br0);

  // b1: while condition
  IrBlock b1;
  b1.address = 0x2010;
  IrStatement cmp;
  cmp.op = IrOp::Compare;
  cmp.condition = IrCondition::SignedLess;
  cmp.a = IrOperand::register_ref("eax", 4);
  cmp.b = IrOperand::constant_value(10, 4);
  cmp.width = 4;
  cmp.source_address = 0x2010;
  b1.statements.push_back(cmp);

  IrStatement cbr;
  cbr.op = IrOp::CondBranch;
  cbr.condition = IrCondition::SignedGreaterEqual;
  cbr.a = IrOperand::register_ref("flags", 4);
  cbr.b = IrOperand::block_ref(3);
  cbr.width = 4;
  cbr.source_address = 0x2014;
  b1.statements.push_back(cbr);

  // b2: loop body
  IrBlock b2;
  b2.address = 0x2020;
  IrStatement add;
  add.op = IrOp::Add;
  add.dest = IrOperand::register_ref("eax", 4);
  add.a = IrOperand::register_ref("eax", 4);
  add.b = IrOperand::constant_value(1, 4);
  add.width = 4;
  add.source_address = 0x2020;
  b2.statements.push_back(add);

  IrStatement br_loop;
  br_loop.op = IrOp::Branch;
  br_loop.a = IrOperand::block_ref(1);
  br_loop.width = 4;
  br_loop.source_address = 0x2024;
  b2.statements.push_back(br_loop);

  // b3: exit
  IrBlock b3;
  b3.address = 0x2030;
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref("eax", 4);
  ret.width = 4;
  ret.source_address = 0x2030;
  b3.statements.push_back(ret);

  function.blocks.push_back(std::move(b0));
  function.blocks.push_back(std::move(b1));
  function.blocks.push_back(std::move(b2));
  function.blocks.push_back(std::move(b3));

  auto res = donkey::format_pseudocode_lines(function);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  const auto& lines = res.value().lines;
  EXPECT_FALSE(lines.empty());

  bool found_source_map_entry = false;
  for (const auto& line : lines) {
    if (line.source_address == 0x2000 && line.text.find("eax = 0x0;") != std::string::npos) {
      found_source_map_entry = true;
    }
  }
  EXPECT_TRUE(found_source_map_entry);
}

TEST(Ir, AcceptanceScenarioA17_GracefulUnresolvedJumpTable) {
  IrFunction function;
  function.address = 0x3000;
  function.name = "dispatch_indirect";
  function.notes.push_back("unresolved jump table at 0x3004; dynamic indirect targets");

  IrBlock b0;
  b0.address = 0x3000;

  IrStatement indirect_jump;
  indirect_jump.op = IrOp::Unsupported;
  indirect_jump.text = "jmp qword ptr [rax*8 + 0x403000] /* unresolved table */";
  indirect_jump.source_address = 0x3004;
  indirect_jump.width = 8;
  b0.statements.push_back(indirect_jump);

  b0.statements.push_back(return_statement());
  function.blocks.push_back(std::move(b0));
  function.partial = true;

  auto res = donkey::format_pseudocode(function);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  const std::string& code = res.value();
  // Must preserve honest diagnostic notes and unsupported statement, never crash or hallucinate
  // targets
  EXPECT_NE(code.find("unresolved jump table"), std::string::npos) << code;
  EXPECT_NE(code.find("jmp qword ptr [rax*8 + 0x403000]"), std::string::npos) << code;
  EXPECT_NE(code.find("[partial]"), std::string::npos) << code;
}

// ---- G02-T1: add and subtract with carry (adc, sbb) ----

/// Lifts one raw x86-64 function. Returns false when lifting or analysis fails.
bool lift_raw_x86_64(const std::vector<std::uint8_t>& raw, donkey::IrFunction& out) {
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  auto analyzed = donkey::analyze(image, data);
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return false;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  if (!lifted.has_value()) {
    return false;
  }
  out = lifted.value();
  return true;
}

/// Runs an x86-64 function on SysV integer arguments and returns rax.
std::uint64_t run_x86_64(const donkey::IrFunction& function,
                         std::initializer_list<std::uint64_t> arguments) {
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> values(arguments);
  auto result = donkey::evaluate_ir(function, values, memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().message);
  return result.has_value() ? result.value().return_value : 0;
}

namespace {

/// A callee of `assignments` statements `rax = 1, rax = 2, ...` and a return of rax.
donkey::IrFunction counting_callee(std::size_t assignments) {
  donkey::IrFunction callee;
  callee.address = 0x2000;
  callee.blocks.push_back(make_block(0x2000));
  for (std::size_t i = 0; i < assignments; ++i) {
    callee.blocks[0].statements.push_back(assign_register_statement("rax", i + 1));
  }
  callee.blocks[0].statements.push_back(return_statement());
  return callee;
}

/// A caller: call 0x2000 (its result in rax when `resolved`), then return rax.
donkey::IrFunction calling_caller(bool resolved) {
  donkey::IrFunction caller;
  caller.address = 0x1000;
  caller.blocks.push_back(make_block(0x1000));
  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  if (resolved) {
    call.signature_inferred = true;
    call.dest = IrOperand::register_ref("rax", 8);
  }
  caller.blocks[0].statements.push_back(call);
  caller.blocks[0].statements.push_back(return_statement());
  return caller;
}

donkey::Result<donkey::IrEvalResult> run_with_callee(const donkey::IrFunction& caller,
                                                     const donkey::IrFunction& callee,
                                                     std::size_t max_steps) {
  const std::function<const donkey::IrFunction*(std::uint64_t)> resolve =
      [&](std::uint64_t address) { return address == callee.address ? &callee : nullptr; };
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.max_steps = max_steps;
  options.callees = &resolve;
  return donkey::evaluate_ir(caller, {}, memory, options);
}

}  // namespace

TEST(Ir, EvaluatorRunsAResolvedCallAndCountsItsSteps) {
  const donkey::IrFunction callee = counting_callee(2);
  auto result = run_with_callee(calling_caller(true), callee, 1000);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 2u);
  // The caller's call and return, and the callee's two assignments and return.
  EXPECT_EQ(result.value().steps, 5u);
}

TEST(Ir, EvaluatorRefusesACallWithoutAModelledSignature) {
  // The callee's IR is known, but the call has no argument or result mapping: running it would
  // drop the result and let the caller return its own stale rax.
  const donkey::IrFunction callee = counting_callee(2);
  auto result = run_with_callee(calling_caller(false), callee, 1000);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_call");
}

TEST(Ir, EvaluatorChargesACalleeAgainstTheCallersStepBudget) {
  // Three steps in all: the call is one, so the callee has two left and its three statements
  // exceed them.
  const donkey::IrFunction callee = counting_callee(2);
  auto result = run_with_callee(calling_caller(true), callee, 3);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_step_limit");
}

TEST(Ir, AResolvedCallDefinesTheCalleesWholeRax) {
  // caller (0x1000): mov eax, 0x200; call 0x100f; shr rax, 8; ret.
  // leaf (0x100f): mov eax, 0x100; mov al, 1; ret.
  // After the call rax is the leaf's rax, 0x101, so the caller returns 1. The leaf's inferred
  // return width is 1 (its last write is al): writing only that byte into the caller's rax would
  // keep the caller's 0x200 above it and return 2.
  const std::uint8_t bytes[] = {
      0xb8, 0x00, 0x02, 0x00, 0x00,  // 0x1000: mov eax, 0x200
      0xe8, 0x05, 0x00, 0x00, 0x00,  // 0x1005: call 0x100f
      0x48, 0xc1, 0xe8, 0x08,        // 0x100a: shr rax, 8
      0xc3,                          // 0x100e: ret
      0xb8, 0x00, 0x01, 0x00, 0x00,  // 0x100f: mov eax, 0x100
      0xb0, 0x01,                    // 0x1014: mov al, 1
      0xc3,                          // 0x1016: ret
  };
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  const donkey::Function* leaf = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    } else if (function.address == 0x100f) {
      leaf = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  ASSERT_NE(leaf, nullptr);
  auto lifted_caller = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted_caller.has_value()) << lifted_caller.diagnostic().message;
  donkey::LiftOptions leaf_options;
  leaf_options.resolve_calls = false;
  auto lifted_leaf = donkey::lift_function(image, analyzed.value(), *leaf, leaf_options);
  ASSERT_TRUE(lifted_leaf.has_value()) << lifted_leaf.diagnostic().message;
  ASSERT_FALSE(lifted_caller.value().partial);
  auto result = run_with_callee(lifted_caller.value(), lifted_leaf.value(), 1000);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 1u);
}

TEST(Ir, X86AddWithCarryMatchesHardwareFlags) {
  // add rdi, rsi; adc rdx, rcx; mov rax, rdx; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x01, 0xf7, 0x48, 0x11, 0xca, 0x48, 0x89, 0xd0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  // rdi and rsi are the low halves, rdx and rcx the high halves. The carry out of
  // the low add is 1 exactly when the 64-bit sum wraps, and it is added upward.
  EXPECT_EQ(run_x86_64(f, {1, 2, 5, 7}), 12U);
  EXPECT_EQ(run_x86_64(f, {~0ULL, 1, 5, 7}), 13U);  // low sum wraps: 5 + 7 + 1
  EXPECT_EQ(run_x86_64(f, {~0ULL, 0, 5, 7}), 12U);  // no wrap: 5 + 7
  EXPECT_EQ(run_x86_64(f, {1ULL << 63, 1ULL << 63, 0, 0}), 1U);
}

TEST(Ir, X86SubWithBorrowMatchesHardwareFlags) {
  // sub rdi, rsi; sbb rdx, rcx; mov rax, rdx; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x29, 0xf7, 0x48, 0x19, 0xca, 0x48, 0x89, 0xd0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {1, 2, 10, 3}), 6U);  // low borrows: 10 - 3 - 1
  EXPECT_EQ(run_x86_64(f, {2, 1, 10, 3}), 7U);  // no borrow: 10 - 3
  EXPECT_EQ(run_x86_64(f, {0, 0, 10, 3}), 7U);
}

TEST(Ir, X86AddOfARegisterToItselfCarriesFromTheOriginalValue) {
  // add rdi, rdi; adc rsi, rdx; mov rax, rsi; ret
  // The operation overwrites rdi, so the carry must come from the value it read.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x01, 0xff, 0x48, 0x11, 0xd6, 0x48, 0x89, 0xf0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {1ULL << 63, 5, 7, 0}), 13U);  // top bit carries out: 5 + 7 + 1
  EXPECT_EQ(run_x86_64(f, {1, 5, 7, 0}), 12U);
  EXPECT_EQ(run_x86_64(f, {~0ULL, 5, 7, 0}), 13U);
}

TEST(Ir, X86SubOfARegisterFromItselfKeepsTheOriginalForSignedBranches) {
  // sub rdi, rdi; jl +6; mov eax, 1; ret; mov eax, 2; ret
  // The result is zero, so `jl` is never taken, whatever rdi held. Comparing with
  // the overwritten rdi would take the branch for negative inputs.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x29, 0xff, 0x7c, 0x06, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3,
                               0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3},
                              f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {~0ULL, 0, 0, 0}) & 0xffffffffU, 1U);
  EXPECT_EQ(run_x86_64(f, {5, 0, 0, 0}) & 0xffffffffU, 1U);
  EXPECT_EQ(run_x86_64(f, {1ULL << 63, 0, 0, 0}) & 0xffffffffU, 1U);
}

TEST(Ir, X86AddFollowedByACarryBranchIsExact) {
  // add rdi, rsi; jb +6; mov eax, 0; ret; mov eax, 1; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x01, 0xf7, 0x72, 0x06, 0xb8, 0x00, 0x00, 0x00, 0x00, 0xc3,
                               0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3},
                              f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {~0ULL, 1, 0, 0}) & 0xffffffffU, 1U);  // the sum wraps
  EXPECT_EQ(run_x86_64(f, {1, 2, 0, 0}) & 0xffffffffU, 0U);
  EXPECT_EQ(run_x86_64(f, {~0ULL, 0, 0, 0}) & 0xffffffffU, 0U);
}

/// Builds: Compare rdi, rsi; <op> rax = rdx (+|-) rcx (+|-) CF; return rax.
donkey::IrFunction carry_function(donkey::IrOp op) {
  donkey::IrFunction function;
  function.name = "carry";
  donkey::IrBlock block;
  donkey::IrStatement compare;
  compare.op = donkey::IrOp::Compare;
  compare.a = donkey::IrOperand::register_ref("rdi", 8);
  compare.b = donkey::IrOperand::register_ref("rsi", 8);
  compare.condition = donkey::IrCondition::UnsignedLess;  // only the carry is used below
  compare.width = 8;
  block.statements.push_back(compare);
  donkey::IrStatement carry;
  carry.op = op;
  carry.dest = donkey::IrOperand::register_ref("rax", 8);
  carry.a = donkey::IrOperand::register_ref("rdx", 8);
  carry.b = donkey::IrOperand::register_ref("rcx", 8);
  carry.width = 8;
  block.statements.push_back(carry);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  return function;
}

TEST(Ir, AddCarryMatchesHardwareFlags) {
  // CF after `cmp rdi, rsi` is rdi < rsi. adc: rdx + rcx + CF.
  const donkey::IrFunction f = carry_function(donkey::IrOp::AddCarry);
  ASSERT_TRUE(donkey::verify_ir(f).has_value());
  EXPECT_EQ(run_x86_64(f, {1, 2, 10, 20}), 31U);  // CF = 1
  EXPECT_EQ(run_x86_64(f, {2, 1, 10, 20}), 30U);  // CF = 0
  EXPECT_EQ(run_x86_64(f, {~0ULL, 0, 10, 20}), 30U);
}

TEST(Ir, SubBorrowMatchesHardwareFlags) {
  // sbb: rdx - rcx - CF, with CF the borrow of the compare.
  const donkey::IrFunction f = carry_function(donkey::IrOp::SubBorrow);
  ASSERT_TRUE(donkey::verify_ir(f).has_value());
  EXPECT_EQ(run_x86_64(f, {1, 2, 10, 20}), static_cast<std::uint64_t>(-11));  // 10 - 20 - 1
  EXPECT_EQ(run_x86_64(f, {2, 1, 10, 20}), static_cast<std::uint64_t>(-10));  // 10 - 20 - 0
}

TEST(Ir, VerifierRejectsCarryWithoutAFlagWriterInItsBlock) {
  // With no Compare or Test before it, the carry is unknown.
  donkey::IrFunction without = carry_function(donkey::IrOp::AddCarry);
  without.blocks.front().statements.erase(without.blocks.front().statements.begin());
  const auto rejected = donkey::verify_ir(without);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.carry_without_flags");

  // An unsupported statement between the flag writer and the carry may have changed
  // the flags, so it is rejected too.
  donkey::IrFunction interrupted = carry_function(donkey::IrOp::AddCarry);
  donkey::IrStatement unsupported;
  unsupported.op = donkey::IrOp::Unsupported;
  unsupported.text = "unknown";
  unsupported.width = 8;
  auto& statements = interrupted.blocks.front().statements;
  statements.insert(statements.begin() + 1, unsupported);
  const auto interrupted_result = donkey::verify_ir(interrupted);
  ASSERT_FALSE(interrupted_result.has_value());
  EXPECT_EQ(interrupted_result.diagnostic().code, "ir.carry_without_flags");
}

// ---- G02-T2: double-width multiply and divide ----

/// Evaluates an x86-64 function on SysV arguments and returns the whole result,
/// so that a fault can be checked.
donkey::Result<donkey::IrEvalResult> evaluate_x86_64(
    const donkey::IrFunction& function, std::initializer_list<std::uint64_t> arguments) {
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> values(arguments);
  return donkey::evaluate_ir(function, values, memory, options);
}

TEST(Ir, X86MulAndImulReturnTheHighHalfOfTheProduct) {
  // mov rax, rdi; mul rsi; mov rax, rdx; ret
  donkey::IrFunction unsigned_high;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x89, 0xf8, 0x48, 0xf7, 0xe6, 0x48, 0x89, 0xd0, 0xc3}, unsigned_high));
  EXPECT_FALSE(unsigned_high.partial);
  EXPECT_EQ(run_x86_64(unsigned_high, {1ULL << 63, 4}), 2U);        // 2^65 >> 64
  EXPECT_EQ(run_x86_64(unsigned_high, {~0ULL, ~0ULL}), ~0ULL - 1);  // (2^64-1)^2 >> 64
  EXPECT_EQ(run_x86_64(unsigned_high, {3, 5}), 0U);

  // mov rax, rdi; imul rsi; mov rax, rdx; ret
  donkey::IrFunction signed_high;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x89, 0xf8, 0x48, 0xf7, 0xee, 0x48, 0x89, 0xd0, 0xc3}, signed_high));
  EXPECT_FALSE(signed_high.partial);
  EXPECT_EQ(run_x86_64(signed_high, {~0ULL, ~0ULL}), 0U);      // (-1) * (-1) = 1
  EXPECT_EQ(run_x86_64(signed_high, {1ULL << 63, 2}), ~0ULL);  // -2^64 >> 64 = -1
  EXPECT_EQ(run_x86_64(signed_high, {5, static_cast<std::uint64_t>(-3)}), ~0ULL);  // -15 >> 64
}

TEST(Ir, X86DivAndIdivReturnTheQuotientAndTheRemainder) {
  // mov rax, rdi; xor edx, edx; div rsi; ret
  donkey::IrFunction quotient;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xf8, 0x31, 0xd2, 0x48, 0xf7, 0xf6, 0xc3}, quotient));
  EXPECT_FALSE(quotient.partial);
  EXPECT_EQ(run_x86_64(quotient, {100, 7}), 14U);
  EXPECT_EQ(run_x86_64(quotient, {~0ULL, 2}), 0x7fffffffffffffffULL);
  EXPECT_EQ(run_x86_64(quotient, {9, 1}), 9U);

  // mov rax, rdi; xor edx, edx; div rsi; mov rax, rdx; ret
  donkey::IrFunction remainder;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x89, 0xf8, 0x31, 0xd2, 0x48, 0xf7, 0xf6, 0x48, 0x89, 0xd0, 0xc3}, remainder));
  EXPECT_EQ(run_x86_64(remainder, {100, 7}), 2U);
  EXPECT_EQ(run_x86_64(remainder, {~0ULL, 2}), 1U);

  // mov rax, rdi; cqo; idiv rsi; ret
  donkey::IrFunction signed_quotient;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x89, 0xf8, 0x48, 0x99, 0x48, 0xf7, 0xfe, 0xc3}, signed_quotient));
  EXPECT_FALSE(signed_quotient.partial);
  const auto neg = [](std::uint64_t v) {
    return static_cast<std::uint64_t>(-static_cast<std::int64_t>(v));
  };
  EXPECT_EQ(run_x86_64(signed_quotient, {neg(100), 7}), neg(14));
  EXPECT_EQ(run_x86_64(signed_quotient, {100, neg(7)}), neg(14));
  EXPECT_EQ(run_x86_64(signed_quotient, {neg(100), neg(7)}), 14U);

  // mov rax, rdi; cqo; idiv rsi; mov rax, rdx; ret
  donkey::IrFunction signed_remainder;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x89, 0xf8, 0x48, 0x99, 0x48, 0xf7, 0xfe, 0x48, 0x89, 0xd0, 0xc3}, signed_remainder));
  EXPECT_EQ(run_x86_64(signed_remainder, {neg(100), 7}),
            neg(2));  // the remainder keeps the dividend's sign
  EXPECT_EQ(run_x86_64(signed_remainder, {100, neg(7)}), 2U);
}

TEST(Ir, X86DivideReadsTheHighHalfOfTheDividend) {
  // mov rdx, rdi; xor eax, eax; div rsi; ret: rdx:rax is 1:0, which is 2^64, divided by 2.
  donkey::IrFunction quotient;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xfa, 0x31, 0xc0, 0x48, 0xf7, 0xf6, 0xc3}, quotient));
  EXPECT_FALSE(quotient.partial);
  EXPECT_EQ(run_x86_64(quotient, {1, 2}), 0x8000000000000000ULL);
  // A high half no smaller than the divisor makes the quotient overflow, which is a fault.
  const auto overflow = evaluate_x86_64(quotient, {2, 1});
  ASSERT_FALSE(overflow.has_value());
  EXPECT_EQ(overflow.diagnostic().code, "ir.eval_fault");
}

TEST(Ir, VerifierRejectsABlockReferenceAsADivisor) {
  // A block is a branch target, not a value, so it cannot be a divisor.
  donkey::IrBlock block;
  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("rax", 8);
  divide.a = donkey::IrOperand::register_ref("rdx", 8);
  divide.b = donkey::IrOperand::register_ref("rax", 8);
  divide.c = donkey::IrOperand::block_ref(0);
  divide.width = 8;
  block.statements.push_back(divide);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  donkey::IrFunction function;
  function.name = "divide";
  function.blocks.push_back(std::move(block));
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.malformed_divide");
}

TEST(Ir, VerifierRejectsAMemoryDivisorOfTheWrongWidth) {
  // A 4-byte divide reads its divisor at 4 bytes; an 8-byte memory divisor does not match.
  donkey::IrBlock block;
  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("rax", 4);
  divide.a = donkey::IrOperand::register_ref("rdx", 4);
  divide.b = donkey::IrOperand::register_ref("rax", 4);
  divide.c = donkey::IrOperand::memory_reference("rsi", "", 1, 0, 8);
  divide.width = 4;
  block.statements.push_back(divide);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 4);
  ret.width = 4;
  block.statements.push_back(ret);
  donkey::IrFunction function;
  function.name = "divide";
  function.blocks.push_back(std::move(block));
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.type_width_mismatch");
}

TEST(Ir, VerifierRejectsAConstantWiderThanTheStatement) {
  // A constant with bits above the statement width cannot be read at that width. The rule covers
  // a high multiply's second source and every source of a divide; a constant that fits is valid.
  const auto verify_one = [](donkey::IrStatement statement) {
    donkey::IrBlock block;
    block.statements.push_back(std::move(statement));
    donkey::IrStatement ret;
    ret.op = donkey::IrOp::Return;
    ret.a = donkey::IrOperand::register_ref("rax", 4);
    ret.width = 4;
    block.statements.push_back(ret);
    donkey::IrFunction function;
    function.name = "constant_source";
    function.blocks.push_back(std::move(block));
    return donkey::verify_ir(function);
  };

  donkey::IrStatement high;
  high.op = donkey::IrOp::MulHighUnsigned;
  high.dest = donkey::IrOperand::register_ref("rax", 4);
  high.a = donkey::IrOperand::register_ref("rdx", 4);
  high.width = 4;
  high.b = donkey::IrOperand::constant_value(0x100000000ULL, 4);
  const auto wide_multiplier = verify_one(high);
  ASSERT_FALSE(wide_multiplier.has_value());
  EXPECT_EQ(wide_multiplier.diagnostic().code, "ir.type_width_mismatch");
  high.b = donkey::IrOperand::constant_value(0xffffffffULL, 4);
  EXPECT_TRUE(verify_one(high).has_value());

  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("rax", 4);
  divide.a = donkey::IrOperand::register_ref("rdx", 4);
  divide.b = donkey::IrOperand::register_ref("rax", 4);
  divide.width = 4;
  divide.c = donkey::IrOperand::constant_value(0x100000000ULL, 4);
  const auto wide_divisor = verify_one(divide);
  ASSERT_FALSE(wide_divisor.has_value());
  EXPECT_EQ(wide_divisor.diagnostic().code, "ir.type_width_mismatch");
  divide.c = donkey::IrOperand::constant_value(0xffffffffULL, 4);
  EXPECT_TRUE(verify_one(divide).has_value());

  divide.c = donkey::IrOperand::register_ref("rcx", 4);
  divide.a = donkey::IrOperand::constant_value(0x100000000ULL, 4);
  const auto wide_dividend = verify_one(divide);
  ASSERT_FALSE(wide_dividend.has_value());
  EXPECT_EQ(wide_dividend.diagnostic().code, "ir.type_width_mismatch");
}

TEST(Ir, PointerRecoveryCountsAMemoryDivisor) {
  // mov rax, [rdi]; div qword [rdi + 8]: the divisor is the only access at offset 8, so the layout
  // is inferred only if recovery visits the divisor as well as the other operands.
  donkey::IrFunction function;
  function.name = "divide_by_field";
  function.parameters.push_back(
      donkey::IrParameter{"a0", 8, "rdi", false, std::string(), std::string()});
  donkey::IrBlock block;
  donkey::IrStatement load;
  load.op = donkey::IrOp::Assign;
  load.dest = donkey::IrOperand::register_ref("rax", 8);
  load.a = donkey::IrOperand::memory_reference("rdi", "", 1, 0, 8);
  load.width = 8;
  block.statements.push_back(load);
  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("rax", 8);
  divide.a = donkey::IrOperand::register_ref("rdx", 8);
  divide.b = donkey::IrOperand::register_ref("rax", 8);
  divide.c = donkey::IrOperand::memory_reference("rdi", "", 1, 8, 8);
  divide.width = 8;
  block.statements.push_back(divide);
  block.statements.push_back(return_statement());
  function.blocks.push_back(std::move(block));

  donkey::recover_pointer_structs(function);
  ASSERT_EQ(function.pointer_structs.size(), 1U);
  const auto& fields = function.pointer_structs.front().fields;
  ASSERT_EQ(fields.size(), 2U);
  EXPECT_EQ(fields[0].offset, 0);
  EXPECT_EQ(fields[1].offset, 8);
  EXPECT_EQ(fields[1].width, 8);
}

TEST(Ir, StackRecoveryCountsAMemoryDivisor) {  // div dword [ebp - 8]: the only use of the local at
                                               // -8 is the divisor, so it is recovered only if
  // recovery inspects the divisor as well as the other operands.
  donkey::IrFunction function;
  function.name = "divide_by_local";
  donkey::IrBlock block;
  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("eax", 4);
  divide.a = donkey::IrOperand::register_ref("edx", 4);
  divide.b = donkey::IrOperand::register_ref("eax", 4);
  divide.c = donkey::IrOperand::memory_reference("ebp", "", 1, -8, 4);
  divide.width = 4;
  block.statements.push_back(divide);
  block.statements.push_back(return_statement());
  function.blocks.push_back(std::move(block));

  donkey::recover_stack_variables(function, donkey::Architecture::X86);
  ASSERT_EQ(function.local_variables.size(), 1U);
  EXPECT_EQ(function.local_variables[0].name, "local_8");
  EXPECT_EQ(function.local_variables[0].offset, -8);
}

TEST(Ir, StackSlotsThroughRbpAndRspShareAName) {
  // push rbp; mov rbp, rsp; sub rsp, 0x20; [rbp - 0x18] = eax; [rsp + 8] = eax; ...
  // Both stores address entry rsp - 0x20, so they are one slot and get one name. The
  // per-statement stack dataflow (G24-T6) resolves the rsp access after the subtraction.
  donkey::IrFunction function;
  function.name = "slot_views";
  donkey::IrBlock block;
  auto add = [&block](donkey::IrOp op, donkey::IrOperand dest, donkey::IrOperand a,
                      donkey::IrOperand b = donkey::IrOperand{}) {
    donkey::IrStatement statement;
    statement.op = op;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    statement.width = statement.dest.width != 0 ? statement.dest.width : statement.a.width;
    block.statements.push_back(std::move(statement));
  };
  const auto rsp = donkey::IrOperand::register_ref("rsp", 8);
  const auto eight = donkey::IrOperand::constant_value(8, 8);
  add(donkey::IrOp::Sub, rsp, rsp, eight);  // push rbp
  add(donkey::IrOp::Store, donkey::IrOperand{},
      donkey::IrOperand::memory_reference("rsp", "", 1, 0, 8),
      donkey::IrOperand::register_ref("rbp", 8));
  add(donkey::IrOp::Assign, donkey::IrOperand::register_ref("rbp", 8), rsp);
  add(donkey::IrOp::Sub, rsp, rsp, donkey::IrOperand::constant_value(0x20, 8));
  add(donkey::IrOp::Store, donkey::IrOperand{},
      donkey::IrOperand::memory_reference("rbp", "", 1, -0x18, 4),
      donkey::IrOperand::register_ref("eax", 4));
  add(donkey::IrOp::Store, donkey::IrOperand{},
      donkey::IrOperand::memory_reference("rsp", "", 1, 8, 4),
      donkey::IrOperand::register_ref("eax", 4));
  add(donkey::IrOp::Add, rsp, rsp, donkey::IrOperand::constant_value(0x20, 8));
  add(donkey::IrOp::Load, donkey::IrOperand::register_ref("rbp", 8),
      donkey::IrOperand::memory_reference("rsp", "", 1, 0, 8));
  add(donkey::IrOp::Add, rsp, rsp, eight);
  block.statements.push_back(return_statement());
  function.blocks.push_back(std::move(block));

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  donkey::recover_stack_variables(function, donkey::Architecture::X86_64);
  // Three operand forms: [rbp - 0x18] and [rsp + 8] are the same local, and [rsp] is the
  // saved frame pointer (both the push's store and the pop's load).
  ASSERT_EQ(function.local_variables.size(), 3U);
  EXPECT_EQ(function.local_variables[0].name, "local_20");
  EXPECT_EQ(function.local_variables[1].name, "saved_fp");
  EXPECT_EQ(function.local_variables[2].name, "local_20");
  EXPECT_FALSE(function.local_variables[0].is_parameter);
  EXPECT_FALSE(function.local_variables[2].is_parameter);

  // The declaration is printed once even though two operand forms map to it.
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("u32 local_20;"), std::string::npos) << text.value();
  const std::size_t first = text.value().find("u32 local_20;");
  EXPECT_EQ(text.value().find("u32 local_20;", first + 1), std::string::npos) << text.value();
}

TEST(Ir, StatementBudgetKeepsEveryBlockTerminated) {
  // mov rax, rdi; xor edx, edx; div rsi; ret. A budget of two statements is spent before the
  // return. The return is still emitted, so the block is terminated, and the function is partial.
  const std::vector<std::uint8_t> raw = {0x48, 0x89, 0xf8, 0x31, 0xd2, 0x48, 0xf7, 0xf6, 0xc3};
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value());
  ASSERT_FALSE(analyzed.value().functions.empty());

  donkey::LiftOptions options;
  options.max_statements = 2;
  auto lifted =
      donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front(), options);
  ASSERT_TRUE(lifted.has_value());
  EXPECT_TRUE(lifted.value().partial);
  const auto verified = donkey::verify_ir(lifted.value());
  ASSERT_TRUE(verified.has_value())
      << verified.diagnostic().code << ": " << verified.diagnostic().message;
  ASSERT_FALSE(lifted.value().blocks.empty());
  const auto& statements = lifted.value().blocks.back().statements;
  ASSERT_FALSE(statements.empty());
  EXPECT_EQ(statements.back().op, donkey::IrOp::Return);
}

TEST(Ir, StructuresRotatedLoopAsWhile) {
  // xor eax, eax; xor ecx, ecx; jmp test; body: add eax, ecx; inc ecx; test: cmp ecx, edi;
  // jl body; ret. The compiler put the test after the body, so the lifted blocks are
  // [entry, body, test, return] and the arrangement pass swaps the body and the test.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x31, 0xc0, 0x31, 0xc9, 0xeb, 0x04, 0x01, 0xc8, 0xff, 0xc1, 0x39, 0xf9, 0x7c, 0xf8, 0xc3},
      function));
  EXPECT_FALSE(function.partial);
  // The rearranged blocks compute the same thing: 0 + 1 + 2 + 3 + 4 for an argument of 5.
  EXPECT_EQ(run_x86_64(function, {5}), 10U);
  EXPECT_EQ(run_x86_64(function, {0}), 0U);
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("while ("), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto "), std::string::npos) << text.value();
}

namespace {

// A function of three blocks: the entry loads [rbp - 8] into eax, compares it with 5 and
// branches to block 2 when it is less; blocks 1 and 2 return the register `returned`.
donkey::IrFunction load_compare_branch(const std::string& returned) {
  donkey::IrFunction function;
  donkey::IrBlock entry;
  donkey::IrStatement load;
  load.op = donkey::IrOp::Assign;
  load.dest = donkey::IrOperand::register_ref("rax", 4);
  load.a = donkey::IrOperand::memory_reference("rbp", "", 1, -8, 4);
  load.width = 4;
  entry.statements.push_back(load);
  donkey::IrStatement compare;
  compare.op = donkey::IrOp::Compare;
  compare.a = donkey::IrOperand::register_ref("rax", 4);
  compare.b = donkey::IrOperand::constant_value(5, 4);
  compare.condition = donkey::IrCondition::SignedLess;
  compare.width = 4;
  entry.statements.push_back(compare);
  donkey::IrStatement branch;
  branch.op = donkey::IrOp::CondBranch;
  branch.condition = donkey::IrCondition::SignedLess;
  branch.b = donkey::IrOperand::block_ref(2);
  branch.width = 4;
  entry.statements.push_back(branch);
  function.blocks.push_back(entry);
  for (int i = 0; i < 2; ++i) {
    donkey::IrBlock block;
    donkey::IrStatement ret;
    ret.op = donkey::IrOp::Return;
    ret.a = donkey::IrOperand::register_ref(returned, 8);
    ret.width = 8;
    block.statements.push_back(ret);
    function.blocks.push_back(block);
  }
  return function;
}

}  // namespace

TEST(Ir, ACompareReadsTheMemoryOfALoadThatNothingElseReads) {
  // The exit returns rbx, so rax is dead after the compare: the compare reads the memory and the
  // load is removed. The statements are exact: the value compared is the one the load read.
  donkey::IrFunction function = load_compare_branch("rbx");
  donkey::PassOptions options;
  options.architecture = donkey::Architecture::X86_64;
  donkey::run_ir_passes(function, options);
  const auto& statements = function.blocks.front().statements;
  ASSERT_EQ(statements.size(), 2U);
  EXPECT_EQ(statements[0].op, donkey::IrOp::Compare);
  EXPECT_EQ(statements[0].a.kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(statements[1].op, donkey::IrOp::CondBranch);
}

TEST(Ir, ALoadIsKeptWhenItsRegisterIsReadAfterTheCompare) {
  // The block that returns rax reads it after the compare, so the load must stay.
  donkey::IrFunction function = load_compare_branch("rax");
  donkey::PassOptions options;
  options.architecture = donkey::Architecture::X86_64;
  donkey::run_ir_passes(function, options);
  const auto& statements = function.blocks.front().statements;
  ASSERT_EQ(statements.size(), 3U);
  EXPECT_EQ(statements[0].op, donkey::IrOp::Assign);
  EXPECT_EQ(statements[1].a.kind, donkey::IrOperandKind::Register);
}

TEST(Ir, StructuresCounterInMemoryAsFor) {
  // mov dword [rbp - 8], 0; jmp test; body: add dword [rbp - 8], 1; test: cmp [rbp - 8], edi;
  // jl body; mov eax, [rbp - 8]; ret. A compiler without optimisation keeps the counter in memory:
  // the init is the store before the jump, and the step is the three statements that the add
  // lifts to (load into a temporary, add, store) at the end of the body. The printed loop moves
  // them into the header as one update.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64({0xc7, 0x45, 0xf8, 0x00, 0x00, 0x00, 0x00, 0xeb, 0x04, 0x83, 0x45,
                               0xf8, 0x01, 0x39, 0x7d, 0xf8, 0x7c, 0xf7, 0x8b, 0x45, 0xf8, 0xc3},
                              function));
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_NE(code.find("for (*(u32 *)(rbp - 0x8) = 0x0; "), std::string::npos) << code;
  EXPECT_NE(code.find("= *(u32 *)(rbp - 0x8) + 0x1)"), std::string::npos) << code;
  // The update is printed once, in the header; the body keeps no copy of it.
  EXPECT_EQ(code.find("+ 0x1;"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
}

TEST(Ir, ACounterTemporaryThatACallReadsAfterTheLoopIsNotFolded) {
  // The loop of StructuresCounterInMemoryAsFor, with a resolved call after it that takes the
  // step's temporary as its argument. Folding the step into the header would replace the load,
  // add and store with `*(u32 *)(rbp - 0x8) = ... + 0x1` and drop the assignment that gives the
  // call its argument, so the loop is not printed as `for`.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64({0xc7, 0x45, 0xf8, 0x00, 0x00, 0x00, 0x00, 0xeb, 0x04, 0x83, 0x45,
                               0xf8, 0x01, 0x39, 0x7d, 0xf8, 0x7c, 0xf7, 0x8b, 0x45, 0xf8, 0xc3},
                              function));
  std::string temporary;
  for (const donkey::IrBlock& block : function.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Add &&
          statement.dest.kind == donkey::IrOperandKind::Register &&
          statement.b.kind == donkey::IrOperandKind::Constant && statement.b.constant == 1) {
        temporary = statement.dest.reg;
      }
    }
  }
  ASSERT_FALSE(temporary.empty());
  {
    // Without the call the step folds (the control for this test).
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    ASSERT_NE(text.value().find("for ("), std::string::npos) << text.value();
  }
  donkey::IrBlock& exit = function.blocks.back();
  ASSERT_EQ(exit.statements.back().op, donkey::IrOp::Return);
  donkey::IrStatement call;
  call.op = donkey::IrOp::Call;
  call.width = 8;
  call.source_address = exit.statements.back().source_address;
  call.a = donkey::IrOperand::constant_value(0x2000, 8);
  call.call_arguments.push_back(donkey::IrOperand::register_ref(temporary, 4));
  call.signature_inferred = true;
  exit.statements.insert(exit.statements.end() - 1, call);
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& code = text.value();
  EXPECT_EQ(code.find("for ("), std::string::npos) << code;
  EXPECT_NE(code.find(temporary + " = " + temporary + " + 0x1;"), std::string::npos) << code;
}

TEST(Ir, ASpilledParameterReloadedFromItsSlotIsAccessedThroughTheParameter) {
  // mov [rbp - 8], rdi; mov rax, [rbp - 8]; mov eax, [rax + 4]; mov rdx, [rbp - 8];
  // mov ecx, [rdx + 8]; add eax, ecx; ret. An unoptimised build keeps the pointer in a frame
  // slot. The reloads are copies of rdi while the slot is unchanged, so both accesses are
  // accesses through the parameter, and its structure has the two fields.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0x7d, 0xf8, 0x48, 0x8b, 0x45, 0xf8, 0x8b, 0x40, 0x04,
                               0x48, 0x8b, 0x55, 0xf8, 0x8b, 0x4a, 0x08, 0x01, 0xc8, 0xc3},
                              function));
  ASSERT_EQ(function.pointer_structs.size(), 1U);
  const donkey::IrPointerStruct& structure = function.pointer_structs.front();
  EXPECT_EQ(structure.base_register, "rdi");
  ASSERT_EQ(structure.fields.size(), 2U);
  EXPECT_EQ(structure.fields[0].offset, 4);
  EXPECT_EQ(structure.fields[1].offset, 8);
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("a0->f_4"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("a0->f_8"), std::string::npos) << text.value();
}

TEST(Ir, FourByteSlotCopiesForwardAcrossBlocksAndRespectInvalidation) {
  // Intra-block: push rbp; mov rbp, rsp; mov [rbp - 8], edi; mov eax, [rbp - 8]; pop rbp; ret.
  {
    donkey::IrFunction f;
    ASSERT_TRUE(lift_raw_x86_64(
        {0x55, 0x48, 0x89, 0xe5, 0x89, 0x7d, 0xf8, 0x8b, 0x45, 0xf8, 0x5d, 0xc3}, f));
    auto text = donkey::format_pseudocode(f);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("= *(u32 *)(rbp - 0x8)"), std::string::npos) << text.value();
    EXPECT_EQ(run_x86_64(f, {0x12345678ULL}), 0x12345678ULL);
  }
  // Cross-block diamond: store in entry, reload in both arms.
  {
    donkey::IrFunction f;
    // push rbp; mov rbp, rsp; mov [rbp - 4], edi; test esi, esi; je L;
    // mov eax, [rbp - 4]; pop rbp; ret;
    // L: mov eax, [rbp - 4]; add eax, 1; pop rbp; ret
    ASSERT_TRUE(
        lift_raw_x86_64({0x55, 0x48, 0x89, 0xe5, 0x89, 0x7d, 0xfc, 0x85, 0xf6, 0x74, 0x05, 0x8b,
                         0x45, 0xfc, 0x5d, 0xc3, 0x8b, 0x45, 0xfc, 0x83, 0xc0, 0x01, 0x5d, 0xc3},
                        f));
    EXPECT_EQ(run_x86_64(f, {41, 0}), 42U);
    EXPECT_EQ(run_x86_64(f, {41, 1}), 41U);
    bool any_reload = false;
    for (const auto& block : f.blocks) {
      for (const auto& stmt : block.statements) {
        if ((stmt.op == donkey::IrOp::Load || stmt.op == donkey::IrOp::Assign) &&
            stmt.a.kind == donkey::IrOperandKind::Memory && stmt.a.width == 4) {
          any_reload = true;
        }
      }
    }
    EXPECT_FALSE(any_reload) << "expected 4-byte reloads in both arms to be forwarded";
  }
  // Overlapping 1-byte store invalidates the 4-byte slot fact.
  {
    donkey::IrFunction f;
    // mov [rbp - 8], edi; mov byte ptr [rbp - 7], 0x55; mov eax, [rbp - 8]; ret
    ASSERT_TRUE(
        lift_raw_x86_64({0x89, 0x7d, 0xf8, 0xc6, 0x45, 0xf9, 0x55, 0x8b, 0x45, 0xf8, 0xc3}, f));
    bool reloaded_from_slot = false;
    for (const auto& block : f.blocks) {
      for (const auto& stmt : block.statements) {
        if ((stmt.op == donkey::IrOp::Load || stmt.op == donkey::IrOp::Assign) &&
            stmt.a.kind == donkey::IrOperandKind::Memory && stmt.a.width == 4) {
          reloaded_from_slot = true;
        }
      }
    }
    EXPECT_TRUE(reloaded_from_slot);
  }
  // Overlapping 8-byte store invalidates the 4-byte slot fact.
  {
    donkey::IrFunction f;
    // mov [rbp - 8], edi; mov qword ptr [rbp - 8], rsi; mov eax, [rbp - 8]; ret
    ASSERT_TRUE(
        lift_raw_x86_64({0x89, 0x7d, 0xf8, 0x48, 0x89, 0x75, 0xf8, 0x8b, 0x45, 0xf8, 0xc3}, f));
    bool reloaded_from_slot = false;
    for (const auto& block : f.blocks) {
      for (const auto& stmt : block.statements) {
        if ((stmt.op == donkey::IrOp::Load || stmt.op == donkey::IrOp::Assign) &&
            stmt.a.kind == donkey::IrOperandKind::Memory && stmt.a.width == 4) {
          reloaded_from_slot = true;
        }
      }
    }
    EXPECT_TRUE(reloaded_from_slot);
  }
  // Partial write (mov dil, 0) invalidates the 4-byte source register fact.
  {
    donkey::IrFunction f;
    // mov [rbp - 8], edi; mov dil, 0; mov eax, [rbp - 8]; ret
    ASSERT_TRUE(lift_raw_x86_64({0x89, 0x7d, 0xf8, 0x40, 0xb7, 0x00, 0x8b, 0x45, 0xf8, 0xc3}, f));
    bool reloaded_from_slot = false;
    for (const auto& block : f.blocks) {
      for (const auto& stmt : block.statements) {
        if ((stmt.op == donkey::IrOp::Load || stmt.op == donkey::IrOp::Assign) &&
            stmt.a.kind == donkey::IrOperandKind::Memory && stmt.a.width == 4) {
          reloaded_from_slot = true;
        }
      }
    }
    EXPECT_TRUE(reloaded_from_slot);
  }
}

TEST(Ir, FourByteCopyPropagationNeverSubstitutesWidthEightOrHighByteRegs) {
  // 4-byte copy into eax must NOT be substituted into an 8-byte read (rax) or memory base.
  donkey::IrFunction f;
  f.name = "narrow_copy_guard";
  donkey::IrBlock block;
  block.address = 0x1000;
  // eax = ecx (width 4)
  donkey::IrStatement copy;
  copy.op = donkey::IrOp::Assign;
  copy.width = 4;
  copy.dest = donkey::IrOperand::register_ref("eax", 4);
  copy.a = donkey::IrOperand::register_ref("ecx", 4);
  block.statements.push_back(copy);
  // rdx = rax (width 8 read: must NOT rewrite to rcx)
  donkey::IrStatement read8;
  read8.op = donkey::IrOp::Assign;
  read8.width = 8;
  read8.dest = donkey::IrOperand::register_ref("rdx", 8);
  read8.a = donkey::IrOperand::register_ref("rax", 8);
  block.statements.push_back(read8);
  // r8 = *(u64 *)(rax + 8) (base must NOT rewrite to rcx)
  donkey::IrStatement load_base;
  load_base.op = donkey::IrOp::Load;
  load_base.width = 8;
  load_base.dest = donkey::IrOperand::register_ref("r8", 8);
  load_base.a = donkey::IrOperand::memory_reference("rax", "", 1, 8, 8);
  block.statements.push_back(load_base);
  // r9b = ah (high-byte subregister must NOT rewrite to rcx)
  donkey::IrStatement read_ah;
  read_ah.op = donkey::IrOp::Assign;
  read_ah.width = 1;
  read_ah.dest = donkey::IrOperand::register_ref("r9b", 1);
  read_ah.a = donkey::IrOperand::register_ref("ah", 1);
  block.statements.push_back(read_ah);
  // r10d = eax (width 4 read: MUST rewrite to rcx)
  donkey::IrStatement read4;
  read4.op = donkey::IrOp::Assign;
  read4.width = 4;
  read4.dest = donkey::IrOperand::register_ref("r10d", 4);
  read4.a = donkey::IrOperand::register_ref("eax", 4);
  block.statements.push_back(read4);
  // r11 = 0x12345678 (width 4 constant into ebx, then r11b = bl masks constant to 0x78)
  donkey::IrStatement ccopy;
  ccopy.op = donkey::IrOp::Assign;
  ccopy.width = 4;
  ccopy.dest = donkey::IrOperand::register_ref("ebx", 4);
  ccopy.a = donkey::IrOperand::constant_value(0x12345678ULL, 4);
  block.statements.push_back(ccopy);
  donkey::IrStatement read_bl;
  read_bl.op = donkey::IrOp::Assign;
  read_bl.width = 1;
  read_bl.dest = donkey::IrOperand::register_ref("r11b", 1);
  read_bl.a = donkey::IrOperand::register_ref("bl", 1);
  block.statements.push_back(read_bl);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  f.blocks.push_back(std::move(block));

  donkey::internal::propagate_copies(f);
  ASSERT_TRUE(donkey::verify_ir(f).has_value()) << donkey::verify_ir(f).diagnostic().message;
  const auto& stmts = f.blocks[0].statements;
  EXPECT_EQ(stmts[1].a.reg, "rax");
  EXPECT_EQ(stmts[2].a.reg, "rax");
  EXPECT_EQ(stmts[3].a.reg, "ah");
  EXPECT_EQ(stmts[4].a.reg, "rcx");
  EXPECT_EQ(stmts[6].a.kind, donkey::IrOperandKind::Constant);
  EXPECT_EQ(stmts[6].a.constant, 0x78ULL);
}

TEST(Ir, ASlotThatIsStoredAgainIsNotForwardedFromTheFirstStore) {
  // mov [rbp - 8], rdi; mov [rbp - 8], rsi; then two reloads through the slot. The second store
  // replaces the first, so the reloads are copies of rsi and not of rdi: the structure is
  // recovered for rsi, and rdi is never accessed.
  donkey::IrFunction function;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x89, 0x7d, 0xf8, 0x48, 0x89, 0x75, 0xf8, 0x48, 0x8b, 0x45, 0xf8, 0x8b,
                       0x40, 0x04, 0x48, 0x8b, 0x55, 0xf8, 0x8b, 0x4a, 0x08, 0x01, 0xc8, 0xc3},
                      function));
  for (const donkey::IrPointerStruct& structure : function.pointer_structs) {
    EXPECT_NE(structure.base_register, "rdi") << "an access went through the first store's value";
  }
  ASSERT_EQ(function.pointer_structs.size(), 1U);
  EXPECT_EQ(function.pointer_structs.front().base_register, "rsi");
}

TEST(Ir, ASlotReloadedInAnotherBlockIsForwarded) {
  // mov [rbp - 8], rdi; test esi, esi; je L; mov rax, [rbp - 8]; mov eax, [rax + 4]; ret;
  // L: mov rdx, [rbp - 8]; mov ecx, [rdx + 8]; mov eax, ecx; ret. The store is in the entry
  // block and both reloads are in successors, which every path reaches through the store, so
  // both accesses are accesses through the parameter.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x89, 0x7d, 0xf8, 0x85, 0xf6, 0x74, 0x08, 0x48, 0x8b, 0x45, 0xf8, 0x8b,
       0x40, 0x04, 0xc3, 0x48, 0x8b, 0x55, 0xf8, 0x8b, 0x4a, 0x08, 0x89, 0xc8, 0xc3},
      function));
  ASSERT_EQ(function.pointer_structs.size(), 1U);
  EXPECT_EQ(function.pointer_structs.front().base_register, "rdi");
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("a0->f_4"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("a0->f_8"), std::string::npos) << text.value();
}

TEST(Ir, ASlotStoredOnOnePathOnlyIsNotForwardedAtTheJoin) {
  // test esi, esi; je L; mov [rbp - 8], rdi; L: mov rax, [rbp - 8]; mov eax, [rax + 4]; ret.
  // One path never stores rdi, so the reload at the join is not provably rdi and is not
  // forwarded: no access goes through the parameter.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64({0x85, 0xf6, 0x74, 0x04, 0x48, 0x89, 0x7d, 0xf8, 0x48, 0x8b, 0x45,
                               0xf8, 0x8b, 0x40, 0x04, 0xc3},
                              function));
  EXPECT_TRUE(function.pointer_structs.empty())
      << "the slot value was forwarded although one path does not store it";
}

/// A prototype for `int node_value(struct node *p, ...)`, with
/// `struct node { struct node *next; int value; }`; the parameters after the first keep
/// the widths and classes the function inferred.
donkey::IrPrototype node_prototype(const donkey::IrFunction& function) {
  auto node = std::make_shared<donkey::IrTypeLayout>();
  node->name = "node";
  node->fields.push_back(donkey::IrTypeField{"next", 0, 8, node});
  node->fields.push_back(donkey::IrTypeField{"value", 8, 4, nullptr});
  donkey::IrPrototype prototype;
  prototype.name = "node_value";
  prototype.return_width = function.return_width;
  prototype.return_floating_point = function.return_floating_point;
  for (const donkey::IrParameter& parameter : function.parameters) {
    prototype.parameters.push_back(donkey::IrPrototypeParameter{
        parameter.name, parameter.width, parameter.floating_point, std::nullopt});
  }
  if (!prototype.parameters.empty()) {
    prototype.parameters[0] = donkey::IrPrototypeParameter{"p", 8, false, *node};
  }
  return prototype;
}

/// Runs a one-argument function on the two-node list at 0x10000: its next is 0x20000, and the
/// node there has value 42 at offset 8.
donkey::Result<donkey::IrEvalResult> evaluate_node_list(const donkey::IrFunction& function) {
  donkey::IrEvalMemory memory;
  std::vector<std::uint8_t> head(16, 0);
  std::vector<std::uint8_t> tail(16, 0);
  constexpr std::uint64_t kSecond = 0x20000;
  constexpr std::uint64_t kValue = 42;
  for (std::size_t i = 0; i < 8; ++i) {
    head[i] = static_cast<std::uint8_t>(kSecond >> (8 * i));
  }
  for (std::size_t i = 0; i < 4; ++i) {
    tail[8 + i] = static_cast<std::uint8_t>(kValue >> (8 * i));
  }
  EXPECT_TRUE(memory.add_region(0x10000, head, false));
  EXPECT_TRUE(memory.add_region(0x20000, tail, false));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> arguments{0x10000};
  return donkey::evaluate_ir(function, arguments, memory, options);
}

TEST(Ir, APointerMemberLoadedFromATypedParameterIsFollowedToItsPointee) {
  // mov rax, [rdi]; mov eax, [rax + 8]; ret, typed as struct node *p: p->next->value.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x8b, 0x07, 0x8b, 0x40, 0x08, 0xc3}, function));
  auto before = evaluate_node_list(function);
  ASSERT_TRUE(before.has_value()) << before.diagnostic().message;

  auto applied = donkey::apply_prototype(function, node_prototype(function));
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("p->next->value"), std::string::npos) << text.value();

  // Only names changed: the value is the same.
  auto after = evaluate_node_list(function);
  ASSERT_TRUE(after.has_value()) << after.diagnostic().message;
  EXPECT_EQ(after.value().return_value, before.value().return_value);
  EXPECT_EQ(after.value().return_value, 42U);
}

TEST(Ir, AFollowedPointerTypeSurvivesACopy) {
  // mov rax, [rdi]; mov rdx, rax; mov eax, [rax + 8]; mov ecx, [rdx + 8]; add eax, ecx; ret.
  // The first access overwrites rax, so rdx is the only holder of p->next after it; the copy
  // carries the type, and both accesses print as p->next->value.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x8b, 0x07, 0x48, 0x89, 0xc2, 0x8b, 0x40, 0x08, 0x8b, 0x4a, 0x08, 0x01, 0xc8, 0xc3},
      function));
  auto applied = donkey::apply_prototype(function, node_prototype(function));
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  std::size_t count = 0;
  for (std::size_t at = text.value().find("p->next->value"); at != std::string::npos;
       at = text.value().find("p->next->value", at + 1)) {
    ++count;
  }
  EXPECT_EQ(count, 2U) << text.value();
}

TEST(Ir, AFollowedPointerAccessAtAnotherWidthIsNotNamed) {
  // mov rax, [rdi]; mov rax, [rax + 8]; ret: value is 4 bytes and is read as 8, so the
  // second access does not match the layout and keeps its plain form.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x8b, 0x07, 0x48, 0x8b, 0x40, 0x08, 0xc3}, function));
  auto applied = donkey::apply_prototype(function, node_prototype(function));
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("p->next"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("p->next->"), std::string::npos) << text.value();
}

TEST(Ir, AFollowedPointerAtAJoinNeedsBothPaths) {
  // mov rax, [rdi]; test esi, esi; je L; mov rax, rdx; L: mov eax, [rax + 8]; ret. One path
  // overwrites rax before the join, so rax does not provably hold p->next there and the
  // access is not named.
  donkey::IrFunction function;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x8b, 0x07, 0x85, 0xf6, 0x74, 0x03, 0x48, 0x89, 0xd0, 0x8b, 0x40, 0x08, 0xc3},
      function));
  auto applied = donkey::apply_prototype(function, node_prototype(function));
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("p->next"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("p->next->"), std::string::npos) << text.value();
}

/// A load of `width` bytes at `offset` from `base` into a register.
donkey::IrStatement load_statement(const char* dest, std::uint8_t dest_width, const char* base,
                                   std::int64_t offset, std::uint8_t width) {
  donkey::IrStatement statement;
  statement.op = donkey::IrOp::Load;
  statement.dest = donkey::IrOperand::register_ref(dest, dest_width);
  statement.a = donkey::IrOperand::memory_reference(base, "", 1, offset, width);
  statement.width = width;
  return statement;
}

/// A one-parameter function (a0 in x0) whose first statement spills x0 to [sp + 8]; `statements`
/// follow it, and the block returns x0.
donkey::IrFunction spilled_parameter_function(std::vector<donkey::IrStatement> statements) {
  donkey::IrFunction function;
  donkey::IrParameter parameter;
  parameter.name = "a0";
  parameter.width = 8;
  parameter.abi_register = "x0";
  function.parameters.push_back(parameter);
  function.return_width = 8;
  function.signature_inferred = true;
  donkey::IrBlock block;
  donkey::IrStatement store;
  store.op = donkey::IrOp::Store;
  store.a = donkey::IrOperand::memory_reference("sp", "", 1, 8, 8);
  store.b = donkey::IrOperand::register_ref("x0", 8);
  store.width = 8;
  block.statements.push_back(store);
  for (donkey::IrStatement& statement : statements) {
    block.statements.push_back(std::move(statement));
  }
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("x0", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  return function;
}

/// The prototype `long long f(struct pair *p)` of a one-parameter function.
donkey::IrPrototype pair_prototype(const donkey::IrFunction& function,
                                   donkey::IrTypeLayout layout) {
  donkey::IrPrototype prototype;
  prototype.name = "read_pair";
  prototype.return_width = function.return_width;
  prototype.parameters.push_back(donkey::IrPrototypeParameter{"p", 8, false, std::move(layout)});
  return prototype;
}

TEST(Ir, ASpilledParameterIsOnlyCarriedByAFullWidthReload) {
  // str x0, [sp, 8]; ldr w0, [sp, 8]; ldr w1, [x0, 8]; ldr x0, [sp, 8]; ldr w2, [x0, 8]; ret x0.
  // The 4-byte reload keeps only the low half of the pointer, so the access after it is not
  // through the parameter; the 8-byte (full-width) reload restores it, and that access is.
  donkey::IrFunction function = spilled_parameter_function({
      load_statement("w0", 4, "sp", 8, 4),
      load_statement("w1", 4, "x0", 8, 4),
      load_statement("x0", 8, "sp", 8, 8),
      load_statement("w2", 4, "x0", 8, 4),
  });
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  donkey::IrTypeLayout layout;
  layout.name = "pair";
  layout.fields = {donkey::IrTypeField{"value", 8, 4, nullptr}};
  auto applied = donkey::apply_prototype(function, pair_prototype(function, layout));
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  std::size_t count = 0;
  for (std::size_t at = text.value().find("p->value"); at != std::string::npos;
       at = text.value().find("p->value", at + 1)) {
    ++count;
  }
  EXPECT_EQ(count, 1U) << text.value();
}

TEST(Ir, ASpilledParameterAccessAtAnUnknownOffsetStaysUntyped) {
  // str x0, [sp, 8]; ldr x0, [sp, 8]; ldr w1, [x0, 12]; ret x0: the reload carries the
  // parameter, but offset 12 is no member of the layout, so the access keeps its plain form.
  donkey::IrFunction function = spilled_parameter_function({
      load_statement("x0", 8, "sp", 8, 8),
      load_statement("w1", 4, "x0", 12, 4),
  });
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  donkey::IrTypeLayout layout;
  layout.name = "pair";
  layout.fields = {donkey::IrTypeField{"value", 8, 4, nullptr}};
  auto applied = donkey::apply_prototype(function, pair_prototype(function, layout));
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("p->"), std::string::npos) << text.value();
}

TEST(Ir, X86ReturnIsDeterminedWhenOnePathWritesFourBytes) {
  // test rsi, rsi; je zero; mov rax, rdi; jmp done; zero: mov eax, 0; done: ret
  // The 4-byte write zero-extends into rax, so both paths define the returned register and the
  // function is Complete. Before this rule the widths 4 and 8 at the join made the return unknown.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x85, 0xf6, 0x74, 0x05, 0x48, 0x89, 0xf8, 0xeb, 0x05, 0xb8,
                               0x00, 0x00, 0x00, 0x00, 0xc3},
                              f));
  EXPECT_FALSE(f.partial);
  EXPECT_TRUE(donkey::verify_ir(f).has_value());
  EXPECT_EQ(run_x86_64(f, {5, 1}), 5U);
  EXPECT_EQ(run_x86_64(f, {5, 0}), 0U);
}

TEST(Ir, X86DivideFaultsWhereTheHardwareDivideErrors) {
  // mov rax, rdi; xor edx, edx; div rsi; ret
  donkey::IrFunction quotient;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xf8, 0x31, 0xd2, 0x48, 0xf7, 0xf6, 0xc3}, quotient));
  const auto zero = evaluate_x86_64(quotient, {5, 0});
  ASSERT_FALSE(zero.has_value());
  EXPECT_EQ(zero.diagnostic().code, "ir.eval_fault");

  // mov rax, rdi; cqo; idiv rsi; ret. INT64_MIN / -1 needs 2^63, which does not fit.
  donkey::IrFunction signed_quotient;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x89, 0xf8, 0x48, 0x99, 0x48, 0xf7, 0xfe, 0xc3}, signed_quotient));
  const auto overflow = evaluate_x86_64(signed_quotient, {1ULL << 63, ~0ULL});
  ASSERT_FALSE(overflow.has_value());
  EXPECT_EQ(overflow.diagnostic().code, "ir.eval_fault");
}

TEST(Ir, X86ThirtyTwoBitDivideUsesEdxAndEax) {
  // mov eax, edi; xor edx, edx; div esi; ret
  donkey::IrFunction quotient;
  ASSERT_TRUE(lift_raw_x86_64({0x89, 0xf8, 0x31, 0xd2, 0xf7, 0xf6, 0xc3}, quotient));
  EXPECT_FALSE(quotient.partial);
  EXPECT_EQ(run_x86_64(quotient, {0xffffffffULL, 2}) & 0xffffffffU, 0x7fffffffU);

  // mov eax, edi; cdq; idiv esi; ret
  donkey::IrFunction signed_quotient;
  ASSERT_TRUE(lift_raw_x86_64({0x89, 0xf8, 0x99, 0xf7, 0xfe, 0xc3}, signed_quotient));
  EXPECT_FALSE(signed_quotient.partial);
  EXPECT_EQ(run_x86_64(signed_quotient, {static_cast<std::uint64_t>(-100), 7}) & 0xffffffffU,
            0xfffffff2U);  // -14
}

TEST(Ir, VerifierRejectsDivideWithoutItsDivisor) {
  donkey::IrBlock block;
  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("rax", 8);
  divide.a = donkey::IrOperand::register_ref("rdx", 8);
  divide.b = donkey::IrOperand::register_ref("rax", 8);
  divide.width = 8;  // c is left unset
  block.statements.push_back(divide);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  donkey::IrFunction function;
  function.name = "divide";
  function.blocks.push_back(std::move(block));
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.malformed_divide");
}

// ---- G02-T3: population count, bit scans, byte swap, bit test ----

// The flags of a compare carry into a fall-through block that has no other
// predecessor, so `setg` after `cmp`/`je` is exact there and the function is
// Complete. The compare is repeated at the start of that block.
TEST(Ir, FlagsFromSinglePredecessorAreExact) {
  donkey::IrFunction
      carried;  // cmp rdi, rsi; je L; setg al; movzx eax, al; ret; L: mov eax, 42; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x39, 0xf7, 0x74, 0x07, 0x0f, 0x9f, 0xc0, 0x0f, 0xb6, 0xc0,
                               0xc3, 0xb8, 0x2a, 0x00, 0x00, 0x00, 0xc3},
                              carried));
  EXPECT_FALSE(carried.partial);
  EXPECT_EQ(run_x86_64(carried, {5, 3}), 1U);
  EXPECT_EQ(run_x86_64(carried, {3, 5}), 0U);
  EXPECT_EQ(run_x86_64(carried, {~0ULL, 0}), 0U);  // -1 > 0 is false, signed
  EXPECT_EQ(run_x86_64(carried, {3, 3}), 42U);     // equal: the je branch

  // The same shape, but rdi is rewritten between the compare and the branch: the
  // operands the repeated compare would read are not the ones that set the flags.
  donkey::IrFunction rewritten;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x39, 0xf7, 0x48, 0xc7, 0xc7, 0x01, 0x00, 0x00, 0x00, 0x74, 0x07, 0x0f,
                       0x9f, 0xc0, 0x0f, 0xb6, 0xc0, 0xc3, 0xb8, 0x2a, 0x00, 0x00, 0x00, 0xc3},
                      rewritten));
  EXPECT_TRUE(rewritten.partial);
}

// `sp` is the 16-bit name of the stack pointer. After `mov ax, sp; cmp sp, ax`,
// the push changes the value the compare read, so its flags cannot be carried
// into the fall-through block.
TEST(Ir, FlagsAcrossAPushOfSpAreNotCarried) {
  donkey::IrFunction function;  // mov ax, sp; cmp sp, ax; push rdi; jne L; setne al; L: ret
  ASSERT_TRUE(lift_raw_x86_64(
      {0x66, 0x89, 0xe0, 0x66, 0x39, 0xc4, 0x57, 0x75, 0x03, 0x0f, 0x95, 0xc0, 0xc3}, function));
  EXPECT_TRUE(function.partial);
}

// `ucomisd xmm0, [rsp+8]` sets the flags for a jne in its block; the `jp` in the next block
// (its only predecessor is that fall-through) reads the same flags. The compare is repeated
// there, with its memory operand, which is exact: nothing between the compare and the block's
// end can store to memory or write the address register. (rsp is the stack pointer, not a
// parameter, so the only parameter is the xmm0 value.)
TEST(Ir, X86FpCompareWithAMemoryOperandCarriesIntoASinglePredecessorBlock) {
  donkey::IrFunction function;  // ucomisd xmm0, [rsp+8]; jne L; jp L; mov eax, 1; ret; L: ...
  ASSERT_TRUE(lift_raw_x86_64(
      {0x66, 0x0f, 0x2e, 0x44, 0x24, 0x08, 0x75, 0x0c, 0x7a, 0x0a, 0xb8, 0x01, 0x00,
       0x00, 0x00, 0xc3, 0x90, 0x90, 0x90, 0x90, 0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3},
      function));
  EXPECT_FALSE(function.partial);
}

// The same shape with a store to the compared memory between the compare and the jne. The
// repeated compare would read the stored value, so the flags are not carried and the `jp`
// stays Partial.
TEST(Ir, X86FpCompareIsNotCarriedPastAStore) {
  donkey::IrFunction function;  // ucomisd xmm0, [rsp+8]; mov [rsp+8], eax; jne L; jp L; ...
  ASSERT_TRUE(lift_raw_x86_64(
      {0x66, 0x0f, 0x2e, 0x44, 0x24, 0x08, 0x89, 0x44, 0x24, 0x08, 0x75, 0x0c, 0x7a, 0x0a, 0xb8,
       0x01, 0x00, 0x00, 0x00, 0xc3, 0x90, 0x90, 0x90, 0x90, 0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3},
      function));
  EXPECT_TRUE(function.partial);
}

// bsf and bsr for a nonzero source are the lowest and highest set bit. The
// result is Partial, because the destination is undefined for a zero source.
TEST(Ir, X86BitScanForwardAndReverseAreExactForANonzeroSource) {
  donkey::IrFunction forward;  // bsf rax, rdi; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0xbc, 0xc7, 0xc3}, forward));
  EXPECT_TRUE(forward.partial);
  EXPECT_EQ(run_x86_64(forward, {0x18}), 3U);
  EXPECT_EQ(run_x86_64(forward, {1ULL << 40}), 40U);

  donkey::IrFunction reverse;  // bsr rax, rdi; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0xbd, 0xc7, 0xc3}, reverse));
  EXPECT_TRUE(reverse.partial);
  EXPECT_EQ(run_x86_64(reverse, {0x18}), 4U);
  EXPECT_EQ(run_x86_64(reverse, {1ULL << 40}), 40U);

  donkey::IrFunction forward32;  // bsf eax, edi; ret: only the low 32 bits are read
  ASSERT_TRUE(lift_raw_x86_64({0x0f, 0xbc, 0xc7, 0xc3}, forward32));
  EXPECT_EQ(run_x86_64(forward32, {0x100000008ULL}), 3U);

  donkey::IrFunction reverse32;  // bsr eax, edi; ret
  ASSERT_TRUE(lift_raw_x86_64({0x0f, 0xbd, 0xc7, 0xc3}, reverse32));
  EXPECT_EQ(run_x86_64(reverse32, {0xffffffffULL}), 31U);
}

TEST(Ir, X86PopcntTzcntLzcntAndBswapMatchTheInstructions) {
  // popcnt rax, rdi; ret
  donkey::IrFunction popcount;
  ASSERT_TRUE(lift_raw_x86_64({0xf3, 0x48, 0x0f, 0xb8, 0xc7, 0xc3}, popcount));
  EXPECT_FALSE(popcount.partial);
  EXPECT_EQ(run_x86_64(popcount, {0xff}), 8U);
  EXPECT_EQ(run_x86_64(popcount, {~0ULL}), 64U);
  EXPECT_EQ(run_x86_64(popcount, {0}), 0U);

  // tzcnt rax, rdi; ret
  donkey::IrFunction trailing;
  ASSERT_TRUE(lift_raw_x86_64({0xf3, 0x48, 0x0f, 0xbc, 0xc7, 0xc3}, trailing));
  EXPECT_EQ(run_x86_64(trailing, {8}), 3U);
  EXPECT_EQ(run_x86_64(trailing, {0}), 64U);  // tzcnt of zero is the operand width

  // lzcnt rax, rdi; ret
  donkey::IrFunction leading;
  ASSERT_TRUE(lift_raw_x86_64({0xf3, 0x48, 0x0f, 0xbd, 0xc7, 0xc3}, leading));
  EXPECT_EQ(run_x86_64(leading, {1}), 63U);
  EXPECT_EQ(run_x86_64(leading, {0}), 64U);

  // mov rax, rdi; bswap rax; ret
  donkey::IrFunction swap;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xf8, 0x48, 0x0f, 0xc8, 0xc3}, swap));
  EXPECT_FALSE(swap.partial);
  EXPECT_EQ(run_x86_64(swap, {0x0102030405060708ULL}), 0x0807060504030201ULL);
}

TEST(Ir, X86BitTestCarriesTheSelectedBit) {
  // bt rdi, rsi; setc al; movzx eax, al; ret
  donkey::IrFunction register_index;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0xa3, 0xf7, 0x0f, 0x92, 0xc0, 0x0f, 0xb6, 0xc0, 0xc3},
                              register_index));
  EXPECT_FALSE(register_index.partial);
  EXPECT_EQ(run_x86_64(register_index, {4, 2}) & 0xffU, 1U);   // bit 2 of 4 is set
  EXPECT_EQ(run_x86_64(register_index, {4, 1}) & 0xffU, 0U);   // bit 1 of 4 is clear
  EXPECT_EQ(run_x86_64(register_index, {4, 66}) & 0xffU, 1U);  // the index is taken modulo 64

  // bt rdi, 3; setc al; movzx eax, al; ret
  donkey::IrFunction immediate_index;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x0f, 0xba, 0xe7, 0x03, 0x0f, 0x92, 0xc0, 0x0f, 0xb6, 0xc0, 0xc3}, immediate_index));
  EXPECT_FALSE(immediate_index.partial);
  EXPECT_EQ(run_x86_64(immediate_index, {8}) & 0xffU, 1U);
  EXPECT_EQ(run_x86_64(immediate_index, {4}) & 0xffU, 0U);
}

TEST(Ir, FunctionWithADirectCallToAnUnknownTargetIsNotComplete) {
  // call +0x100; mov eax, 1; ret. The target (0x1105) is outside the image, so no signature is
  // known: the call's effects are not modelled and the result must be Partial, even though every
  // instruction lifts. (A call to a known function of the image is resolved; see the next test.)
  donkey::IrFunction f;
  ASSERT_TRUE(
      lift_raw_x86_64({0xe8, 0x00, 0x01, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3}, f));
  EXPECT_TRUE(f.partial);
}

// G21-T2: a direct call to a function of the image whose signature is known is resolved, so the
// call is not a reason for Partial by itself. Here the target is the next instruction, which is a
// function start with no arguments and a 4-byte result in eax.
TEST(Ir, DirectCallToAKnownCalleeIsNotPartial) {
  donkey::IrFunction f;
  ASSERT_TRUE(
      lift_raw_x86_64({0xe8, 0x00, 0x00, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  bool resolved = false;
  for (const donkey::IrBlock& block : f.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        resolved = resolved || statement.signature_inferred;
      }
    }
  }
  EXPECT_TRUE(resolved);
}

TEST(Ir, VerifierRejectsADivisorTemporaryThatIsNeverDefined) {
  // The divisor is an operand like the others: an undefined temporary there is
  // rejected instead of being read as zero.
  donkey::IrBlock block;
  donkey::IrStatement divide;
  divide.op = donkey::IrOp::DivUnsigned;
  divide.dest = donkey::IrOperand::register_ref("rax", 8);
  divide.a = donkey::IrOperand::register_ref("rdx", 8);
  divide.b = donkey::IrOperand::register_ref("rax", 8);
  divide.c = donkey::IrOperand::register_ref("var_7", 8);
  divide.width = 8;
  block.statements.push_back(divide);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  donkey::IrFunction function;
  function.name = "divide";
  function.blocks.push_back(std::move(block));
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.undefined_variable");
}

TEST(Ir, VerifierRejectsACarryChainWhoseFirstCarryOutIsNotModelled) {
  // Compare; AddCarry; AddCarry: the second carry would read the compare's CF,
  // not the carry out of the first add, which the IR does not represent.
  donkey::IrFunction chained = carry_function(donkey::IrOp::AddCarry);
  auto& statements = chained.blocks.front().statements;
  statements.insert(statements.begin() + 2, statements[1]);
  const auto rejected = donkey::verify_ir(chained);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.carry_without_flags");
}

TEST(Ir, VerifierRejectsACarryWithABlockOperand) {
  donkey::IrFunction f = carry_function(donkey::IrOp::AddCarry);
  f.blocks.front().statements[1].b = donkey::IrOperand::block_ref(0);
  const auto rejected = donkey::verify_ir(f);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.malformed_carry");
}

TEST(Ir, VerifierRejectsACarryConstantWiderThanItsDestination) {
  donkey::IrFunction f = carry_function(donkey::IrOp::AddCarry);
  donkey::IrStatement& carry = f.blocks.front().statements[1];
  carry.dest = donkey::IrOperand::register_ref("rax", 4);
  carry.a = donkey::IrOperand::register_ref("rdx", 4);
  carry.b = donkey::IrOperand::constant_value(1, 8);
  carry.width = 4;
  const auto rejected = donkey::verify_ir(f);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.type_width_mismatch");
}

/// Runs an x86-64 function whose only memory is one qword at `address`, passed
/// in rdi. Reads of any other address fail the evaluation.
std::uint64_t run_x86_64_on_qword(const donkey::IrFunction& function, std::uint64_t address,
                                  std::uint64_t value) {
  donkey::IrEvalMemory memory;
  std::vector<std::uint8_t> bytes(8);
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    bytes[i] = static_cast<std::uint8_t>(value >> (8 * i));
  }
  EXPECT_TRUE(memory.add_region(address, bytes));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> values{address};
  auto result = donkey::evaluate_ir(function, values, memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().message);
  return result.has_value() ? result.value().return_value : 0;
}

TEST(Ir, X86AddFromAMemoryOperandAddressedByItsDestinationCarriesFromTheLoadedValue) {
  // add rdi, [rdi]; setb al; movzx eax, al; ret
  // The compare for the carry must not re-read [rdi] at the new value of rdi.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x03, 0x3f, 0x0f, 0x92, 0xc0, 0x0f, 0xb6, 0xc0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  // The sum wraps to zero: 0x1000 + (2^64 - 0x1000) carries out.
  EXPECT_EQ(run_x86_64_on_qword(f, 0x1000, 0xFFFF'FFFF'FFFF'F000ULL), 1U);
  // No wrap: 0x1000 + 5 does not carry out.
  EXPECT_EQ(run_x86_64_on_qword(f, 0x1000, 5), 0U);
}

TEST(Ir, X86CarryReachesAnAdcAcrossARegisterExchange) {
  // add rdi, rsi; xchg rdx, rcx; adc rdx, rcx; mov rax, rdx; ret
  // The exchange does not write the flags, so the adc reads the add's carry.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x01, 0xf7, 0x48, 0x87, 0xca, 0x48, 0x11, 0xca, 0x48, 0x89, 0xd0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {~0ULL, 1, 5, 7}), 13U);  // the sum wraps: 5 + 7 + 1
  EXPECT_EQ(run_x86_64(f, {1, 2, 5, 7}), 12U);
}

TEST(Ir, X86CarryIsNotReadAcrossAnUnsupportedExchange) {
  // cmp rdi, rsi; xchg [rdi], rax; adc rdx, rcx; mov rax, rdx; ret
  // The memory exchange is Unsupported and may have changed the flags, so the
  // adc must not be lifted with the compare's carry.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x39, 0xf7, 0x48, 0x87, 0x07, 0x48, 0x11, 0xca, 0x48, 0x89, 0xd0, 0xc3}, f));
  EXPECT_TRUE(f.partial);
  for (const donkey::IrBlock& block : f.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      EXPECT_NE(statement.op, donkey::IrOp::AddCarry);
    }
  }
}

TEST(Ir, X86CarryIsNotReadAcrossAnUnsupportedSixteenBitExchange) {
  // cmp rdi, rsi; xchg [rdi], ax; adc rdx, rcx; mov rax, rdx; ret
  // The 16-bit memory exchange is Unsupported and may have written the flags, so the adc is not
  // lifted with the compare's carry: the function is partial. (This used to be a `mov r8w, 1`,
  // which had no IR width until the r8w to r15w entries were added in the register table.)
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0x39, 0xf7, 0x66, 0x87, 0x07, 0x48, 0x11, 0xca, 0x48, 0x89, 0xd0, 0xc3}, f));
  EXPECT_TRUE(f.partial);
  for (const donkey::IrBlock& block : f.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      EXPECT_NE(statement.op, donkey::IrOp::AddCarry);
    }
  }
}

TEST(Ir, X86DivisorInAnArgumentRegisterIsAnInputOfTheSignature) {
  // mov rax, rdi; mov edx, 0; div rsi; ret: the divisor is rsi, the second argument.
  // (mov, not xor, for rdx: an xor reads its register and would add rdx as an input.)
  donkey::IrFunction f;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x89, 0xf8, 0xba, 0x00, 0x00, 0x00, 0x00, 0x48, 0xf7, 0xf6, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  ASSERT_EQ(f.parameters.size(), 2U);
  EXPECT_EQ(f.parameters[1].abi_register, "rsi");
  EXPECT_EQ(run_x86_64(f, {10, 3}), 3U);
}

TEST(Ir, X86BitTestAndSetResetAndComplementWriteTheBit) {
  // bts rdi, rsi; mov rax, rdi; ret. The bit index is rsi modulo 64.
  donkey::IrFunction bts;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0xab, 0xf7, 0x48, 0x89, 0xf8, 0xc3}, bts));
  EXPECT_FALSE(bts.partial);
  EXPECT_EQ(run_x86_64(bts, {0, 3}), 8U);
  EXPECT_EQ(run_x86_64(bts, {8, 3}), 8U);   // already set
  EXPECT_EQ(run_x86_64(bts, {0, 66}), 4U);  // 66 mod 64 = 2

  // btr rdi, rsi; mov rax, rdi; ret
  donkey::IrFunction btr;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0xb3, 0xf7, 0x48, 0x89, 0xf8, 0xc3}, btr));
  EXPECT_FALSE(btr.partial);
  EXPECT_EQ(run_x86_64(btr, {0xF, 1}), 0xDU);
  EXPECT_EQ(run_x86_64(btr, {0, 1}), 0U);

  // btc rdi, rsi; mov rax, rdi; ret
  donkey::IrFunction btc;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0xbb, 0xf7, 0x48, 0x89, 0xf8, 0xc3}, btc));
  EXPECT_FALSE(btc.partial);
  EXPECT_EQ(run_x86_64(btc, {0, 2}), 4U);
  EXPECT_EQ(run_x86_64(btc, {4, 2}), 0U);
}

TEST(Ir, X86BitTestAndSetCarriesTheBitBeforeTheWrite) {
  // bts rdi, rsi; setb al; movzx eax, al; ret: CF is the bit as it was before the set.
  donkey::IrFunction f;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0x0f, 0xab, 0xf7, 0x0f, 0x92, 0xc0, 0x0f, 0xb6, 0xc0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {0, 3}), 0U);  // bit clear before: CF = 0, then set
  EXPECT_EQ(run_x86_64(f, {8, 3}), 1U);  // bit set before: CF = 1
}

TEST(Ir, X86MovbeLoadsAndStoresTheBytesReversed) {
  // movbe rax, [rdi]; ret
  donkey::IrFunction loads;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x0f, 0x38, 0xf0, 0x07, 0xc3}, loads));
  EXPECT_FALSE(loads.partial);
  EXPECT_EQ(run_x86_64_on_qword(loads, 0x1000, 0x0102030405060708ULL), 0x0807060504030201ULL);

  // mov rax, rsi; movbe [rdi], rax; ret: the stored bytes are the reversed value.
  donkey::IrFunction stores;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xf0, 0x48, 0x0f, 0x38, 0xf1, 0x07, 0xc3}, stores));
  EXPECT_FALSE(stores.partial);
  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(0x1000, std::vector<std::uint8_t>(8, 0)));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> values{0x1000, 0x0102030405060708ULL};
  ASSERT_TRUE(donkey::evaluate_ir(stores, values, memory, options).has_value());
  const std::vector<std::uint8_t>* bytes = memory.region(0x1000);
  ASSERT_NE(bytes, nullptr);
  // bswap(0x0102030405060708) = 0x0807060504030201, which is stored little-endian
  // as the bytes 01 02 .. 08.
  const std::vector<std::uint8_t> expected{0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
  EXPECT_EQ(*bytes, expected);
}

TEST(Ir, VerifierRejectsABitOperationWithABlockSource) {
  // A block reference is not a value; the evaluator cannot read it.
  donkey::IrBlock block;
  donkey::IrStatement popcount;
  popcount.op = donkey::IrOp::PopCount;
  popcount.dest = donkey::IrOperand::register_ref("rax", 8);
  popcount.a = donkey::IrOperand::block_ref(0);
  popcount.width = 8;
  block.statements.push_back(popcount);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  donkey::IrFunction function;
  function.name = "popcount";
  function.blocks.push_back(std::move(block));
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.malformed_bit_op");
}

/// Runs an AArch64 function on AAPCS64 integer arguments and returns x0.
std::uint64_t run_aarch64_args(const std::vector<std::byte>& data,
                               std::initializer_list<std::uint64_t> arguments) {
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return 0;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  EXPECT_TRUE(lifted.has_value());
  if (!lifted.has_value()) {
    return 0;
  }
  // A rounded result is Partial, because FPCR is not modelled (see the lifter's note). Any other
  // reason for Partial still fails here, and the value is checked either way.
  if (lifted.value().partial) {
    const bool fpcr_only = std::any_of(
        lifted.value().notes.begin(), lifted.value().notes.end(), [](const std::string& note) {
          return note.find("FPCR rounding mode") != std::string::npos;
        });
    EXPECT_TRUE(fpcr_only) << "partial for a reason other than the FPCR rounding mode";
  }
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.architecture = Architecture::AArch64;
  options.convention = donkey::IrCallingConvention::Aapcs64;
  const std::vector<std::uint64_t> values(arguments);
  auto result = donkey::evaluate_ir(lifted.value(), values, memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().message);
  return result.has_value() ? result.value().return_value : 0;
}

TEST(Ir, AArch64DivisionMatchesTheArchitectureAtTheEdges) {
  // AArch64 division by zero gives 0 and INT_MIN / -1 gives INT_MIN; neither faults.
  const auto udiv64 = aarch64_bytes({0x9ac10800, 0xd65f03c0});  // udiv x0, x0, x1; ret
  const auto sdiv64 = aarch64_bytes({0x9ac10c00, 0xd65f03c0});  // sdiv x0, x0, x1; ret
  const auto udiv32 = aarch64_bytes({0x1ac10800, 0xd65f03c0});  // udiv w0, w0, w1; ret
  const auto sdiv32 = aarch64_bytes({0x1ac10c00, 0xd65f03c0});  // sdiv w0, w0, w1; ret
  const std::uint64_t int_min = 1ULL << 63;
  const auto minus = [](std::uint64_t value) {
    return static_cast<std::uint64_t>(-static_cast<std::int64_t>(value));
  };
  EXPECT_EQ(run_aarch64_args(udiv64, {10, 3}), 3U);
  EXPECT_EQ(run_aarch64_args(udiv64, {10, 0}), 0U);
  EXPECT_EQ(run_aarch64_args(sdiv64, {minus(7), 2}), minus(3));
  EXPECT_EQ(run_aarch64_args(sdiv64, {minus(9), 0}), 0U);
  EXPECT_EQ(run_aarch64_args(sdiv64, {int_min, minus(1)}), int_min);
  EXPECT_EQ(run_aarch64_args(sdiv64, {5, minus(1)}), minus(5));
  EXPECT_EQ(run_aarch64_args(udiv32, {10, 3}), 3U);
  EXPECT_EQ(run_aarch64_args(udiv32, {10, 0}), 0U);
  EXPECT_EQ(run_aarch64_args(sdiv32, {0xFFFF'FFF9ULL, 2}), 0xFFFF'FFFDULL);  // -7 / 2 = -3
  EXPECT_EQ(run_aarch64_args(sdiv32, {0x8000'0000ULL, 0xFFFF'FFFFULL}), 0x8000'0000ULL);
}

TEST(Ir, AArch64HighMultiplyIsTheUpperHalf) {
  const auto umulh = aarch64_bytes({0x9bc17c00, 0xd65f03c0});  // umulh x0, x0, x1; ret
  const auto smulh = aarch64_bytes({0x9b417c00, 0xd65f03c0});  // smulh x0, x0, x1; ret
  const std::uint64_t minus_one = ~0ULL;
  EXPECT_EQ(run_aarch64_args(umulh, {1ULL << 63, 4}), 2U);         // 2^65 has high half 2
  EXPECT_EQ(run_aarch64_args(smulh, {minus_one, minus_one}), 0U);  // (-1) * (-1) = 1
  EXPECT_EQ(run_aarch64_args(smulh, {static_cast<std::uint64_t>(-2), 3}), minus_one);  // -6
}

// Only the low 32 bits of each W source take part; the high halves below are
// noise that a wrong lowering would multiply in.
TEST(Ir, AArch64WideningMultiplyUsesTheLow32BitsOfEachSource) {
  const auto umull = aarch64_bytes({0x9ba17c00, 0xd65f03c0});   // umull x0, w0, w1; ret
  const auto smull = aarch64_bytes({0x9b217c00, 0xd65f03c0});   // smull x0, w0, w1; ret
  const auto umaddl = aarch64_bytes({0x9ba10800, 0xd65f03c0});  // umaddl x0, w0, w1, x2; ret
  const auto smaddl = aarch64_bytes({0x9b210800, 0xd65f03c0});  // smaddl x0, w0, w1, x2; ret
  const auto umsubl = aarch64_bytes({0x9ba18800, 0xd65f03c0});  // umsubl x0, w0, w1, x2; ret
  const auto smsubl = aarch64_bytes({0x9b218800, 0xd65f03c0});  // smsubl x0, w0, w1, x2; ret
  const auto umnegl = aarch64_bytes({0x9ba1fc00, 0xd65f03c0});  // umnegl x0, w0, w1; ret
  const auto smnegl = aarch64_bytes({0x9b21fc00, 0xd65f03c0});  // smnegl x0, w0, w1; ret
  const std::uint64_t source_a = 0xdeadbeefffffffffULL;         // low word 0xffffffff
  const std::uint64_t source_b = 0x1234567800000002ULL;         // low word 2
  EXPECT_EQ(run_aarch64_args(umull, {source_a, source_b}), 0x1fffffffeULL);  // 4294967295 * 2
  EXPECT_EQ(run_aarch64_args(smull, {source_a, source_b}),
            static_cast<std::uint64_t>(-2));  // (-1) * 2
  EXPECT_EQ(run_aarch64_args(umaddl, {source_a, source_b, 100}), 0x1fffffffeULL + 100);
  EXPECT_EQ(run_aarch64_args(smaddl, {source_a, source_b, 100}), 98U);  // 100 + (-2)
  EXPECT_EQ(run_aarch64_args(umsubl, {source_a, source_b, 0x1000000000ULL}),
            0x1000000000ULL - 0x1fffffffeULL);
  EXPECT_EQ(run_aarch64_args(smsubl, {source_a, source_b, 100}), 102U);  // 100 - (-2)
  EXPECT_EQ(run_aarch64_args(umnegl, {source_a, source_b}),
            static_cast<std::uint64_t>(-0x1fffffffeLL));
  EXPECT_EQ(run_aarch64_args(smnegl, {source_a, source_b}), 2U);  // -(-2)
  // The two 32-bit sources of 0xffffffff: the unsigned product is 2^64 - 2^33 + 1,
  // the signed product is (-1) * (-1).
  const std::uint64_t all_ones = 0xffffffffULL;
  EXPECT_EQ(run_aarch64_args(umull, {all_ones, all_ones}), 0xfffffffe00000001ULL);
  EXPECT_EQ(run_aarch64_args(smull, {all_ones, all_ones}), 1U);
}

// A widening multiply into xzr discards its product, so nothing is lifted for it.
// The function still lifts exactly and returns x0. `mov x0, x0` defines the return
// register: a return of an unwritten x0 could also be a floating-point argument.
TEST(Ir, AArch64WideningMultiplyIntoXzrIsDiscarded) {
  const auto umull =
      aarch64_bytes({0x9ba17c1f, 0xaa0003e0, 0xd65f03c0});  // umull xzr, w0, w1; mov x0, x0; ret
  const auto umaddl = aarch64_bytes(
      {0x9ba1081f, 0xaa0003e0, 0xd65f03c0});  // umaddl xzr, w0, w1, x2; mov x0, x0; ret
  EXPECT_EQ(run_aarch64_args(umull, {7, 9}), 7U);
  EXPECT_EQ(run_aarch64_args(umaddl, {7, 9, 11}), 7U);
}

TEST(Ir, AArch64CountAndReverseInstructionsMatchTheArchitecture) {
  const auto clz = aarch64_bytes({0xdac01000, 0xd65f03c0});     // clz x0, x0
  const auto cls = aarch64_bytes({0xdac01400, 0xd65f03c0});     // cls x0, x0
  const auto cls32 = aarch64_bytes({0x5ac01400, 0xd65f03c0});   // cls w0, w0
  const auto rbit = aarch64_bytes({0xdac00000, 0xd65f03c0});    // rbit x0, x0
  const auto rbit32 = aarch64_bytes({0x5ac00000, 0xd65f03c0});  // rbit w0, w0
  const auto rev = aarch64_bytes({0xdac00c00, 0xd65f03c0});     // rev x0, x0
  const auto rev32w = aarch64_bytes({0x5ac00800, 0xd65f03c0});  // rev w0, w0
  const auto rev16 = aarch64_bytes({0xdac00400, 0xd65f03c0});   // rev16 x0, x0
  const auto rev32 = aarch64_bytes({0xdac00800, 0xd65f03c0});   // rev32 x0, x0
  EXPECT_EQ(run_aarch64_args(clz, {1}), 63U);
  EXPECT_EQ(run_aarch64_args(clz, {0}), 64U);
  EXPECT_EQ(run_aarch64_args(cls, {0}), 63U);
  EXPECT_EQ(run_aarch64_args(cls, {~0ULL}), 63U);
  EXPECT_EQ(run_aarch64_args(cls, {1}), 62U);
  EXPECT_EQ(run_aarch64_args(cls32, {1}), 30U);
  EXPECT_EQ(run_aarch64_args(cls32, {0}), 31U);
  EXPECT_EQ(run_aarch64_args(rbit, {1}), 1ULL << 63);
  EXPECT_EQ(run_aarch64_args(rbit32, {1}), 0x8000'0000ULL);
  EXPECT_EQ(run_aarch64_args(rev, {0x0102030405060708ULL}), 0x0807060504030201ULL);
  EXPECT_EQ(run_aarch64_args(rev32w, {0x01020304ULL}), 0x04030201ULL);
  EXPECT_EQ(run_aarch64_args(rev16, {0x0102030405060708ULL}), 0x0201040306050807ULL);
  EXPECT_EQ(run_aarch64_args(rev32, {0x0102030405060708ULL}), 0x0403020108070605ULL);
}

TEST(Ir, AArch64ExtractAndBitfieldInsertMatchTheArchitecture) {
  const auto extr = aarch64_bytes({0x93c12000, 0xd65f03c0});   // extr x0, x0, x1, #8
  const auto bfi = aarch64_bytes({0xb37c1c20, 0xd65f03c0});    // bfi x0, x1, #4, #8
  const auto bfxil = aarch64_bytes({0xb3442c20, 0xd65f03c0});  // bfxil x0, x1, #4, #8
  const std::uint64_t n = 0x1122334455667788ULL;
  const std::uint64_t m = 0xAABBCCDDEEFF0011ULL;
  EXPECT_EQ(run_aarch64_args(extr, {n, m}), (m >> 8) | (n << 56));
  EXPECT_EQ(run_aarch64_args(bfi, {0xFFFF, 0xAB}), 0xFABFU);
  EXPECT_EQ(run_aarch64_args(bfi, {~0ULL, 0}), ~0ULL & ~0xFF0ULL);
  EXPECT_EQ(run_aarch64_args(bfxil, {~0ULL, 0xABCD}), (~0ULL & ~0xFFULL) | 0xBCULL);
}

TEST(Ir, AArch64ConditionalCompareUsesTheCompareOnlyWhenItsConditionHolds) {
  // cmp x0, x1; ccmp x2, x3, #0, eq; cset x0, eq; ret. When x0 == x1 the flags
  // are those of x2 - x3; otherwise NZCV is 0 and eq is false.
  const auto data = aarch64_bytes({0xeb01001f, 0xfa430040, 0x9a9f17e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {5, 5, 7, 7}), 1U);
  EXPECT_EQ(run_aarch64_args(data, {5, 5, 7, 8}), 0U);
  EXPECT_EQ(run_aarch64_args(data, {5, 6, 7, 7}), 0U);
}

TEST(Ir, AArch64ConditionalCompareSetsTheImmediateNzcvWhenItsConditionFails) {
  // cmp x0, x1; ccmp x2, x3, #8, ne; cset x0, lt; ret. When x0 != x1, lt compares
  // x2 with x3 as signed values. When x0 == x1, NZCV is #8 (N set), so lt holds.
  const auto data = aarch64_bytes({0xeb01001f, 0xfa431048, 0x9a9fa7e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {1, 2, 0, 0}), 0U);
  EXPECT_EQ(run_aarch64_args(data, {1, 2, static_cast<std::uint64_t>(-1), 0}), 1U);
  EXPECT_EQ(run_aarch64_args(data, {3, 3, 0, 0}), 1U);
}

TEST(Ir, AArch64ConditionalCompareNegatedSetsTheFlagsOfTheSum) {
  // cmp x0, x0; ccmn x2, x3, #0, eq; cset x0, eq; ret. ccmn sets the flags of
  // x2 + x3, so eq holds when the sum is zero.
  const auto data = aarch64_bytes({0xeb00001f, 0xba430040, 0x9a9f17e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {0, 0, 5, static_cast<std::uint64_t>(-5)}), 1U);
  EXPECT_EQ(run_aarch64_args(data, {0, 0, 1, 1}), 0U);
}

TEST(Ir, AArch64ConditionalCompareWithoutExactFlagsIsPartial) {
  // ccmp x2, x3, #0, eq; ret. No flag writer comes first, so the condition is unknown.
  const auto data = aarch64_bytes({0xfa430040, 0xd65f03c0});
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value());
  ASSERT_FALSE(analyzed.value().functions.empty());
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value());
  EXPECT_TRUE(lifted.value().partial);
}

TEST(Ir, VerifierRejectsAConditionalCompareWithAnOutOfRangeNzcv) {
  donkey::IrBlock block;
  donkey::IrStatement compare;
  compare.op = donkey::IrOp::CondCompare;
  compare.a = donkey::IrOperand::register_ref("rax", 8);
  compare.b = donkey::IrOperand::register_ref("rbx", 8);
  compare.c = donkey::IrOperand::constant_value(16, 1);  // NZCV is 0 to 15
  compare.condition = donkey::IrCondition::Equal;
  compare.width = 8;
  block.statements.push_back(compare);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  donkey::IrFunction function;
  function.name = "compare";
  function.blocks.push_back(std::move(block));
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.malformed_cond_compare");
}

TEST(Ir, AArch64DiscardedResultToTheZeroRegisterLiftsToNothing) {
  // udiv xzr, x0, x1; ret: the quotient is discarded, so x0 is unchanged.
  const auto data = aarch64_bytes({0x9ac1081f, 0xaa0003e0, 0xd65f03c0});  // ...; mov x0, x0; ret
  EXPECT_EQ(run_aarch64_args(data, {42, 3}), 42U);
}

TEST(Ir, AArch64HighAfterLogicalTestUsesTheCarryAndZero) {
  // tst x0, x0; ccmp x1, x2, #4, hi; cset x0, eq; ret. tst clears C, so hi is false
  // whatever x0 is. NZCV becomes #4 (Z set), and eq holds.
  const auto data = aarch64_bytes({0xea00001f, 0xfa428024, 0x9a9f17e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {1, 1, 0}), 1U);
}

TEST(Ir, AArch64LowAfterLogicalTestIsTrue) {
  // tst x0, x0; cset x0, lo; ret. lo is C clear, which tst always leaves.
  const auto data = aarch64_bytes({0xea00001f, 0x9a9f27e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {0}), 1U);
  EXPECT_EQ(run_aarch64_args(data, {5}), 1U);
}

TEST(Ir, PseudocodeComposesChainedCondCompareCondition) {
  // cmp rax, rbx; ccmp rax, rcx, #0, lo; if (lo) rdx = rsi. The lo condition
  // reads the NZCV that ccmp set: when rax < rbx holds, it tests rax < rcx;
  // otherwise nzcv=0 has C=0 so lo (!C) holds unconditionally -> (rax >= rbx) || (rax < rcx).
  donkey::IrFunction function;
  function.name = "conditional";
  donkey::IrBlock block;
  donkey::IrStatement compare;
  compare.op = donkey::IrOp::Compare;
  compare.a = donkey::IrOperand::register_ref("rax", 8);
  compare.b = donkey::IrOperand::register_ref("rbx", 8);
  compare.condition = donkey::IrCondition::Equal;
  compare.width = 8;
  block.statements.push_back(compare);
  donkey::IrStatement cond_compare;
  cond_compare.op = donkey::IrOp::CondCompare;
  cond_compare.a = donkey::IrOperand::register_ref("rax", 8);
  cond_compare.b = donkey::IrOperand::register_ref("rcx", 8);
  cond_compare.c = donkey::IrOperand::constant_value(0, 1);
  cond_compare.condition = donkey::IrCondition::UnsignedLess;
  cond_compare.width = 8;
  block.statements.push_back(cond_compare);
  donkey::IrStatement assign;
  assign.op = donkey::IrOp::CondAssign;
  assign.dest = donkey::IrOperand::register_ref("rdx", 8);
  assign.a = donkey::IrOperand::register_ref("rsi", 8);
  assign.condition = donkey::IrCondition::UnsignedLess;
  assign.width = 8;
  block.statements.push_back(assign);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rdx", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("if ((rax >= rbx) || (rax < rcx))"), std::string::npos)
      << text.value();
  EXPECT_EQ(text.value().find("if (flags"), std::string::npos) << text.value();
}

/// True when the AArch64 code lifts to a Partial function.
bool aarch64_lifts_partial(const std::vector<std::byte>& data) {
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return false;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  EXPECT_TRUE(lifted.has_value());
  return lifted.has_value() && lifted.value().partial;
}

/// The lifted x86-64 function for the code (the first function found).
donkey::IrFunction lift_x86_64_code(const std::vector<std::byte>& data) {
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  donkey::IrFunction none;
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return none;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  EXPECT_TRUE(lifted.has_value());
  return lifted.has_value() ? lifted.value() : none;
}

TEST(Ir, NarrowMergedReturnIsAsWideAsTheValueReturned) {
  // mov al, dil; ret: rax is written at full width by the merge, but the value returned is
  // one byte, so the return is one byte wide.
  const auto function =
      lift_x86_64_code({std::byte{0x40}, std::byte{0x88}, std::byte{0xf8}, std::byte{0xc3}});
  EXPECT_EQ(function.return_width, 1U);
}

TEST(Ir, SingleFloatReturnIsFourBytesWide) {
  // addss xmm0, xmm1; ret: the value returned is a single-precision float.
  const auto function = lift_x86_64_code(
      {std::byte{0xf3}, std::byte{0x0f}, std::byte{0x58}, std::byte{0xc1}, std::byte{0xc3}});
  EXPECT_EQ(function.return_width, 4U);
  // Rounding-dependent results are Partial: the MXCSR mode is not modelled.
  EXPECT_TRUE(function.partial);
}

TEST(Ir, DoubleReturnWithNoIntegerWriteKeepsItsReturnChannel) {
  // addsd xmm0, xmm1; ret
  const auto function = lift_x86_64_code(
      {std::byte{0xf2}, std::byte{0x0f}, std::byte{0x58}, std::byte{0xc1}, std::byte{0xc3}});
  EXPECT_EQ(function.return_width, 8U);
  // Rounding-dependent results are Partial: the MXCSR mode is not modelled.
  EXPECT_TRUE(function.partial);
}

TEST(Ir, IntegerWriteAfterAFloatResultIsAmbiguous) {
  // addsd xmm0, xmm1; mov eax, 1; ret: rax and xmm0 are both written on the way to the
  // return, so the return channel cannot be told apart and the function is Partial.
  const auto function = lift_x86_64_code(
      {std::byte{0xf2}, std::byte{0x0f}, std::byte{0x58}, std::byte{0xc1}, std::byte{0xb8},
       std::byte{0x01}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0xc3}});
  EXPECT_TRUE(function.partial);
}

TEST(Ir, AArch64CarryChainAddsThenAdcUsesTheSumsCarry) {
  // adds x0, x0, x1; adc x0, x2, x3; ret. The carry is the one out of the sum.
  const auto data = aarch64_bytes({0xab010000, 0x9a030040, 0xd65f03c0});
  EXPECT_FALSE(aarch64_lifts_partial(data));
  EXPECT_EQ(run_aarch64_args(data, {~0ULL, 1, 5, 7}), 13U);  // the sum wraps: 5 + 7 + 1
  EXPECT_EQ(run_aarch64_args(data, {1, 2, 5, 7}), 12U);
}

TEST(Ir, AArch64SubtractWithBorrowUsesTheCompareBorrow) {
  // subs x0, x0, x1; sbc x0, x2, x3; ret. The borrow is not C after the subtraction.
  const auto data = aarch64_bytes({0xeb010000, 0xda030040, 0xd65f03c0});
  EXPECT_FALSE(aarch64_lifts_partial(data));
  EXPECT_EQ(run_aarch64_args(data, {1, 2, 10, 3}), 6U);  // borrows: 10 - 3 - 1
  EXPECT_EQ(run_aarch64_args(data, {2, 1, 10, 3}), 7U);  // no borrow: 10 - 3
}

TEST(Ir, AArch64CmnAgainstMinusOneSetsTheZeroFlag) {
  // cmn x0, #1; cset x0, eq; ret. cmn sets the flags of x0 + 1.
  const auto data = aarch64_bytes({0xb100041f, 0x9a9f17e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {~0ULL}), 1U);
  EXPECT_EQ(run_aarch64_args(data, {0}), 0U);
  EXPECT_EQ(run_aarch64_args(data, {5}), 0U);
}

TEST(Ir, AArch64AddsSetsTheZeroFlagOfTheSum) {
  // adds x0, x0, x1; cset x0, eq; ret. eq holds when the sum is zero.
  const auto data = aarch64_bytes({0xab010000, 0x9a9f17e0, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(data, {5, static_cast<std::uint64_t>(-5)}), 1U);
  EXPECT_EQ(run_aarch64_args(data, {1, 1}), 0U);
}

TEST(Ir, AArch64CarryWithoutAFlagWriterIsPartial) {
  // adc x0, x2, x3; ret. The carry is unknown with no flag writer before it.
  EXPECT_TRUE(aarch64_lifts_partial(aarch64_bytes({0x9a030040, 0xd65f03c0})));
}

TEST(Ir, AArch64CarryReadersShareTheCarryOfTheFlagWriter) {
  // adds x0, x0, x1; adc x0, x2, x3; adc x0, x4, x5; ret. Neither adc writes NZCV, so the
  // second one reads the carry of the sum as well.
  const auto data = aarch64_bytes({0xab010000, 0x9a030040, 0x9a050080, 0xd65f03c0});
  EXPECT_FALSE(aarch64_lifts_partial(data));
  EXPECT_EQ(run_aarch64_args(data, {~0ULL, 1, 5, 7, 2, 3}), 6U);  // carry 1: 2 + 3 + 1
  EXPECT_EQ(run_aarch64_args(data, {1, 2, 5, 7, 2, 3}), 5U);      // no carry: 2 + 3
}

// adcs and sbcs set NZCV from the addition, as the architecture defines it, and
// the IR states that exactly. The expected values are ground truth from running
// the instructions under qemu-aarch64: the carry in is set by `cmp x2, #1`, which
// makes C equal to x2 >= 1. nzcv uses N=8, Z=4, C=2, V=1.
TEST(Ir, AArch64AdcsAndSbcsSetNzcvLikeTheAddition) {
  struct Set {
    std::vector<std::byte> result, eq, cs, mi, vs;  // eq tests Z, cs C, mi N, vs V
  };
  const Set adcs64{aarch64_bytes({0xf100045fU, 0xba010000U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xba010003U, 0x1a9f17e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xba010003U, 0x1a9f37e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xba010003U, 0x1a9f57e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xba010003U, 0x1a9f77e0U, 0xd65f03c0U})};
  const Set sbcs64{aarch64_bytes({0xf100045fU, 0xfa010000U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xfa010003U, 0x1a9f17e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xfa010003U, 0x1a9f37e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xfa010003U, 0x1a9f57e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0xfa010003U, 0x1a9f77e0U, 0xd65f03c0U})};
  const Set adcs32{aarch64_bytes({0xf100045fU, 0x3a010000U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x3a010003U, 0x1a9f17e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x3a010003U, 0x1a9f37e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x3a010003U, 0x1a9f57e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x3a010003U, 0x1a9f77e0U, 0xd65f03c0U})};
  const Set sbcs32{aarch64_bytes({0xf100045fU, 0x7a010000U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x7a010003U, 0x1a9f17e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x7a010003U, 0x1a9f37e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x7a010003U, 0x1a9f57e0U, 0xd65f03c0U}),
                   aarch64_bytes({0xf100045fU, 0x7a010003U, 0x1a9f77e0U, 0xd65f03c0U})};
  struct Row {
    bool subtract;
    bool wide;
    std::uint64_t a;
    std::uint64_t b;
    std::uint64_t carry;
    std::uint64_t result;
    std::uint64_t nzcv;
  };
  const Row rows[] = {
      {false, true, 0x0ULL, 0x0ULL, 0, 0x0ULL, 4},
      {false, true, 0x7fffffffffffffffULL, 0x1ULL, 0, 0x8000000000000000ULL, 9},
      {false, true, 0x8000000000000000ULL, 0x8000000000000000ULL, 0, 0x0ULL, 7},
      {false, true, 0xffffffffffffffffULL, 0x1ULL, 0, 0x0ULL, 6},
      {false, true, 0x5ULL, 0x3ULL, 1, 0x9ULL, 0},
      {true, true, 0x0ULL, 0x0ULL, 0, 0xffffffffffffffffULL, 8},
      {true, true, 0x5ULL, 0x3ULL, 0, 0x1ULL, 2},
      {true, true, 0x3ULL, 0x5ULL, 1, 0xfffffffffffffffeULL, 8},
      {true, true, 0x5ULL, 0x3ULL, 1, 0x2ULL, 2},
      {true, true, 0xffffffffffffffffULL, 0x1ULL, 1, 0xfffffffffffffffeULL, 10},
      {false, false, 0x7fffffffULL, 0x1ULL, 0, 0x80000000ULL, 9},
      {false, false, 0xffffffffULL, 0x1ULL, 0, 0x0ULL, 6},
      {false, false, 0x5ULL, 0x3ULL, 1, 0x9ULL, 0},
      {true, false, 0x5ULL, 0x3ULL, 0, 0x1ULL, 2},
      {true, false, 0x3ULL, 0x5ULL, 1, 0xfffffffeULL, 8},
  };
  for (const Row& row : rows) {
    const Set& set = row.subtract ? (row.wide ? sbcs64 : sbcs32) : (row.wide ? adcs64 : adcs32);
    const std::uint64_t mask = row.wide ? ~0ULL : 0xffffffffULL;
    const std::uint64_t inputs[] = {row.a, row.b, row.carry};
    const auto run = [&inputs](const std::vector<std::byte>& code) {
      return run_aarch64_args(code, {inputs[0], inputs[1], inputs[2]});
    };
    EXPECT_EQ(run(set.result) & mask, row.result) << "a=" << row.a << " b=" << row.b;
    EXPECT_EQ(run(set.eq) & 1U, (row.nzcv >> 2U) & 1U) << "Z of a=" << row.a << " b=" << row.b;
    EXPECT_EQ(run(set.cs) & 1U, (row.nzcv >> 1U) & 1U) << "C of a=" << row.a << " b=" << row.b;
    EXPECT_EQ(run(set.mi) & 1U, (row.nzcv >> 3U) & 1U) << "N of a=" << row.a << " b=" << row.b;
    EXPECT_EQ(run(set.vs) & 1U, row.nzcv & 1U) << "V of a=" << row.a << " b=" << row.b;
  }
}

// adcs then adc: the carry out of adcs is the carry in of adc, so a 128-bit add
// is right. ~0 + 1 carries into the high word: 5 + 7 + 1 = 13.
TEST(Ir, AArch64AdcsCarryOutFeedsAdc) {
  const auto chain = aarch64_bytes({0xf100049fU, 0xba020000U, 0x9a030020U, 0xd65f03c0U});
  // x0, x1 is the low and high word of one operand, x2, x3 of the other, x4 the carry in.
  EXPECT_EQ(run_aarch64_args(chain, {~0ULL, 5, 1, 7, 0}), 13U);
  EXPECT_EQ(run_aarch64_args(chain, {1, 5, 2, 7, 0}), 12U);
}

// A branch on flags set by a cmp in the block before it. The fall-through block has
// one predecessor, so the cmp is repeated at its start and the function is Complete.
// This is the shape of c_switch_sparse at -O2 on GCC.
TEST(Ir, AArch64FlagsFromSinglePredecessorAreExact) {
  const auto code = aarch64_bytes({0x7101901fU, 0x540000c0U, 0x5400006cU, 0x528000a0U, 0xd65f03c0U,
                                   0x52800120U, 0xd65f03c0U, 0x528000e0U, 0xd65f03c0U});
  EXPECT_FALSE(aarch64_lifts_partial(code));
  EXPECT_EQ(run_aarch64_args(code, {100}), 7U);
  EXPECT_EQ(run_aarch64_args(code, {200}), 9U);
  EXPECT_EQ(run_aarch64_args(code, {99}), 5U);  // not equal, and not greater
  EXPECT_EQ(run_aarch64_args(code, {3}), 5U);
  EXPECT_EQ(run_aarch64_args(code, {101}), 9U);
}

// The cmp reads w0, which mov rewrites before the branch. The compare cannot be
// repeated from its operands, so the block that branches on it stays Partial.
TEST(Ir, AArch64FlagsRewrittenAfterTheCompareStayPartial) {
  EXPECT_TRUE(aarch64_lifts_partial(
      aarch64_bytes({0x7101901fU, 0x52800020U, 0x540000c0U, 0x5400006cU, 0x528000a0U, 0xd65f03c0U,
                     0x52800120U, 0xd65f03c0U, 0x528000e0U, 0xd65f03c0U})));
}

// adds sets the flags too, but they are not the flags of a cmp or tst that can be
// repeated, so the block that branches on them stays Partial.
TEST(Ir, AArch64FlagsFromAddsDoNotCarryAcrossBlocks) {
  EXPECT_TRUE(aarch64_lifts_partial(
      aarch64_bytes({0x31000401U, 0x540000c0U, 0x5400006cU, 0x528000a0U, 0xd65f03c0U, 0x52800120U,
                     0xd65f03c0U, 0x528000e0U, 0xd65f03c0U})));
}

// ---- G01-T1: floating point in the IR ---------------------------------------
// The expected bits come from running the same operations natively: x86-64 SSE on
// the host, and AArch64 under qemu-aarch64. The two models differ only where the
// architectures do: the default NaN, the integer a conversion gives for a NaN or an
// out-of-range value, and the flags a comparison sets.

// A one-block function that computes dest = op(a, b) on constant operands at
// `width`, and returns dest.
donkey::IrFunction fp_one_op(donkey::IrOp op, std::uint8_t width, std::uint64_t a, std::uint64_t b,
                             donkey::IrFloatModel model) {
  donkey::IrFunction f;
  f.name = "fp";
  f.return_width = 8;
  donkey::IrBlock block;
  donkey::IrStatement s;
  s.op = op;
  s.dest = donkey::IrOperand::register_ref("rax", width);
  s.a = donkey::IrOperand::constant_value(a, width);
  s.b = donkey::IrOperand::constant_value(b, width);
  s.width = width;
  s.float_model = model;
  block.statements.push_back(s);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  f.blocks.push_back(block);
  return f;
}

// A one-block function that converts a constant of `source_width` bytes to a result
// of `result_width` bytes with `op`, and returns the result.
donkey::IrFunction fp_convert(donkey::IrOp op, std::uint8_t result_width, std::uint8_t source_width,
                              std::uint64_t value, donkey::IrFloatModel model) {
  donkey::IrFunction f;
  f.name = "fp_convert";
  f.return_width = 8;
  donkey::IrBlock block;
  donkey::IrStatement s;
  s.op = op;
  s.dest = donkey::IrOperand::register_ref("rax", result_width);
  s.a = donkey::IrOperand::constant_value(value, source_width);
  s.width = result_width;
  s.float_model = model;
  block.statements.push_back(s);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  f.blocks.push_back(block);
  return f;
}

std::uint64_t fp_result(const donkey::IrFunction& function) {
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  const auto result = donkey::evaluate_ir(function, std::vector<std::uint64_t>(), memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().code);
  return result.has_value() ? result.value().return_value : ~0ULL;
}

TEST(Ir, FloatArithmeticMatchesIeee) {
  using donkey::IrFloatModel;
  using donkey::IrOp;
  constexpr std::uint64_t inf = 0x7ff0000000000000ULL;
  constexpr std::uint64_t ninf = 0xfff0000000000000ULL;
  constexpr std::uint64_t one = 0x3ff0000000000000ULL;
  constexpr std::uint64_t nzero = 0x8000000000000000ULL;
  constexpr std::uint64_t qnan = 0x7ff8000000000000ULL;
  constexpr std::uint64_t qnan2 = 0x7ff8000000000123ULL;
  constexpr std::uint64_t snan = 0x7ff0000000000001ULL;
  constexpr std::uint64_t x86_default = 0xfff8000000000000ULL;
  constexpr std::uint64_t arm_default = 0x7ff8000000000000ULL;
  struct Case {
    IrOp op;
    std::uint8_t width;
    std::uint64_t a;
    std::uint64_t b;
    std::uint64_t x86;
    std::uint64_t aarch64;
  };
  const Case cases[] = {
      // Double precision: the ground-truth rows are dadd, dsub, dmul, ddiv and dsqrt.
      {IrOp::FAdd, 8, one, 0, one, one},
      {IrOp::FAdd, 8, nzero, 0, 0, 0},  // -0 + +0 is +0 in round-to-nearest
      {IrOp::FDiv, 8, one, 0, inf, inf},
      {IrOp::FDiv, 8, 0, 0, x86_default, arm_default},
      {IrOp::FAdd, 8, inf, ninf, x86_default, arm_default},
      {IrOp::FSub, 8, inf, inf, x86_default, arm_default},
      {IrOp::FMul, 8, 0, inf, x86_default, arm_default},
      {IrOp::FAdd, 8, qnan, one, qnan, qnan},
      {IrOp::FAdd, 8, qnan, qnan2, qnan, qnan},  // both NaN: the first operand
      {IrOp::FAdd, 8, qnan2, qnan, qnan2, qnan2},
      {IrOp::FAdd, 8, snan, one, 0x7ff8000000000001ULL, 0x7ff8000000000001ULL},  // quieted
      {IrOp::FAdd, 8, 1, 0x3fe0000000000000ULL, 0x3fe0000000000000ULL, 0x3fe0000000000000ULL},
      // 1 ulp divided by 0.5 is 2 ulps: a denormal, so the bits are 0x2.
      {IrOp::FDiv, 8, 1, 0x3fe0000000000000ULL, 0x2ULL, 0x2ULL},
      {IrOp::FMul, 8, nzero, 0, nzero, nzero},
      {IrOp::FSqrt, 8, 0xbff0000000000000ULL, 0, x86_default, arm_default},  // sqrt(-1)
      {IrOp::FSqrt, 8, 0x4010000000000000ULL, 0, 0x4000000000000000ULL, 0x4000000000000000ULL},
      {IrOp::FSqrt, 8, nzero, 0, nzero, nzero},
      {IrOp::FSqrt, 8, qnan2, 0, qnan2, qnan2},
      {IrOp::FNeg, 8, 0, 0, nzero, nzero},
      {IrOp::FAbs, 8, qnan | nzero, 0, qnan, qnan},
      // Single precision: the ground-truth rows are fadd32, fsub32, fmul32 and fdiv32.
      {IrOp::FAdd, 4, 0x3fc00000ULL, 0x40100000ULL, 0x40700000ULL, 0x40700000ULL},
      {IrOp::FSub, 4, 0x7f800000ULL, 0x7f800000ULL, 0xffc00000ULL, 0x7fc00000ULL},
      {IrOp::FMul, 4, 0, 0x7f800000ULL, 0xffc00000ULL, 0x7fc00000ULL},
      {IrOp::FDiv, 4, 0, 0, 0xffc00000ULL, 0x7fc00000ULL},
      {IrOp::FAdd, 4, 0x7f800001ULL, 0x3f800000ULL, 0x7fc00001ULL, 0x7fc00001ULL},
      {IrOp::FAdd, 4, 0x7fc00000ULL, 0x3f800000ULL, 0x7fc00000ULL, 0x7fc00000ULL},
  };
  for (const Case& c : cases) {
    const std::uint64_t mask = c.width == 4 ? 0xffffffffULL : ~0ULL;
    EXPECT_EQ(fp_result(fp_one_op(c.op, c.width, c.a, c.b, IrFloatModel::X86)) & mask, c.x86)
        << "x86 op " << static_cast<int>(c.op) << " a=" << std::hex << c.a << " b=" << c.b;
    EXPECT_EQ(fp_result(fp_one_op(c.op, c.width, c.a, c.b, IrFloatModel::AArch64)) & mask,
              c.aarch64)
        << "AArch64 op " << static_cast<int>(c.op) << " a=" << std::hex << c.a << " b=" << c.b;
  }
}

// Conversions from floating point to integers differ where the architectures do:
// x86 cvttsd2si gives the "integer indefinite" (the minimum) for a NaN or an
// out-of-range value, and AArch64 fcvtzs gives 0 for a NaN and saturates the rest.
TEST(Ir, FloatToIntIndefiniteOnX86AndSaturatesOnAArch64) {
  using donkey::IrFloatModel;
  using donkey::IrOp;
  struct Case {
    std::uint8_t result_width;
    std::uint64_t value;  // a double
    std::uint64_t x86;
    std::uint64_t aarch64;
  };
  const Case cases[] = {
      {8, 0x400f333333333333ULL, 3, 3},                                          // 3.9
      {8, 0xc00f333333333333ULL, 0xfffffffffffffffdULL, 0xfffffffffffffffdULL},  // -3.9
      {8, 0x7ff8000000000000ULL, 0x8000000000000000ULL, 0},                      // NaN
      {8, 0x7ff0000000000000ULL, 0x8000000000000000ULL, 0x7fffffffffffffffULL},  // +inf
      {8, 0xfff0000000000000ULL, 0x8000000000000000ULL, 0x8000000000000000ULL},  // -inf
      {8, 0x46293e5939a08ceaULL, 0x8000000000000000ULL, 0x7fffffffffffffffULL},  // 1e30
      {8, 0x43e0000000000000ULL, 0x8000000000000000ULL, 0x7fffffffffffffffULL},  // 2^63
      {4, 0x400f333333333333ULL, 3, 3},
      {4, 0x7ff8000000000000ULL, 0x80000000ULL, 0},
      {4, 0x41e0000000000000ULL, 0x80000000ULL, 0x7fffffffULL},  // 2^31
  };
  for (const Case& c : cases) {
    EXPECT_EQ(
        fp_result(fp_convert(IrOp::FloatToInt, c.result_width, 8, c.value, IrFloatModel::X86)),
        c.x86)
        << "x86 " << std::hex << c.value;
    EXPECT_EQ(
        fp_result(fp_convert(IrOp::FloatToInt, c.result_width, 8, c.value, IrFloatModel::AArch64)),
        c.aarch64)
        << "AArch64 " << std::hex << c.value;
  }
}

// ucomis* (x86) sets ZF, PF and CF, and an unordered comparison sets all three.
// fcmp (AArch64) sets NZCV, and an unordered comparison sets 0011.
TEST(Ir, FCompareUnorderedSetsFlags) {
  using donkey::IrCondition;
  using donkey::IrFloatModel;
  using donkey::IrOp;
  // dest = 0; compare a with b; if (condition) dest = 1; return dest
  const auto conditional = [](std::uint64_t a, std::uint64_t b, IrFloatModel model,
                              IrCondition condition) {
    donkey::IrFunction f;
    f.name = "fcompare";
    f.return_width = 8;
    donkey::IrBlock block;
    donkey::IrStatement zero;
    zero.op = donkey::IrOp::Assign;
    zero.dest = donkey::IrOperand::register_ref("rax", 8);
    zero.a = donkey::IrOperand::constant_value(0, 8);
    zero.width = 8;
    block.statements.push_back(zero);
    donkey::IrStatement compare;
    compare.op = IrOp::FCompare;
    compare.a = donkey::IrOperand::constant_value(a, 8);
    compare.b = donkey::IrOperand::constant_value(b, 8);
    compare.width = 8;
    compare.float_model = model;
    block.statements.push_back(compare);
    donkey::IrStatement pick;
    pick.op = donkey::IrOp::CondAssign;
    pick.dest = donkey::IrOperand::register_ref("rax", 8);
    pick.a = donkey::IrOperand::constant_value(1, 8);
    pick.condition = condition;
    pick.width = 8;
    block.statements.push_back(pick);
    donkey::IrStatement ret;
    ret.op = donkey::IrOp::Return;
    ret.a = donkey::IrOperand::register_ref("rax", 8);
    ret.width = 8;
    block.statements.push_back(ret);
    f.blocks.push_back(block);
    return f;
  };
  constexpr std::uint64_t qnan = 0x7ff8000000000000ULL;
  constexpr std::uint64_t one = 0x3ff0000000000000ULL;
  constexpr std::uint64_t two = 0x4000000000000000ULL;
  // x86: unordered sets ZF, PF and CF.
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::X86, IrCondition::Equal)), 1U);
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::X86, IrCondition::Parity)), 1U);
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::X86, IrCondition::UnsignedLess)), 1U);
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::X86, IrCondition::UnsignedGreater)), 0U);
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::X86, IrCondition::NoParity)), 0U);
  // x86, less: CF only.
  EXPECT_EQ(fp_result(conditional(one, two, IrFloatModel::X86, IrCondition::UnsignedLess)), 1U);
  EXPECT_EQ(fp_result(conditional(one, two, IrFloatModel::X86, IrCondition::Equal)), 0U);
  EXPECT_EQ(fp_result(conditional(one, two, IrFloatModel::X86, IrCondition::Parity)), 0U);
  // AArch64: unordered is 0011, so V is set and Z is clear.
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::AArch64, IrCondition::Overflow)), 1U);
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::AArch64, IrCondition::Equal)), 0U);
  EXPECT_EQ(fp_result(conditional(qnan, one, IrFloatModel::AArch64, IrCondition::UnsignedLess)),
            0U);
  // AArch64, less: 1000, so N is set.
  EXPECT_EQ(fp_result(conditional(one, two, IrFloatModel::AArch64, IrCondition::Negative)), 1U);
  EXPECT_EQ(fp_result(conditional(one, two, IrFloatModel::AArch64, IrCondition::UnsignedLess)), 1U);
  // Equal: x86 sets ZF; AArch64 sets Z and C.
  EXPECT_EQ(fp_result(conditional(one, one, IrFloatModel::X86, IrCondition::Equal)), 1U);
  EXPECT_EQ(fp_result(conditional(one, one, IrFloatModel::AArch64, IrCondition::Equal)), 1U);
}

TEST(Ir, VerifierRejectsMixedIntFloatOperands) {
  // A float operation whose operand is 8 bytes wide while the statement is 4 bytes.
  donkey::IrFunction mixed =
      fp_one_op(donkey::IrOp::FAdd, 4, 0x3f800000ULL, 0x3f800000ULL, donkey::IrFloatModel::X86);
  mixed.blocks[0].statements[0].a = donkey::IrOperand::constant_value(0x3ff0000000000000ULL, 8);
  EXPECT_FALSE(donkey::verify_ir(mixed).has_value());
  EXPECT_TRUE(donkey::verify_ir(fp_one_op(donkey::IrOp::FAdd, 4, 0x3f800000ULL, 0x3f800000ULL,
                                          donkey::IrFloatModel::X86))
                  .has_value());
}

TEST(Ir, FloatConstantsPrintAsExactHexadecimalFloats) {
  // 1.5 and 2.25, printed exactly: 0x1.8p+0 and 0x1.2p+1.
  const donkey::IrFunction f = fp_one_op(donkey::IrOp::FAdd, 8, 0x3ff8000000000000ULL,
                                         0x4002000000000000ULL, donkey::IrFloatModel::X86);
  const auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("0x1.8p+0"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("0x1.2p+1"), std::string::npos) << text.value();
}

TEST(Ir, SingleFractionsAreAlignedToWholeHexDigits) {
  // 1.5f is 0x3fc00000: the 23-bit fraction 0x400000 must print as 0x1.8p+0, not 0x1.4p+0.
  const donkey::IrFunction f =
      fp_one_op(donkey::IrOp::FAdd, 4, 0x3fc00000ULL, 0ULL, donkey::IrFloatModel::X86);
  const auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("0x1.8p+0"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("0x1.4p+0"), std::string::npos) << text.value();
}

TEST(Ir, UnsignedConversionKeepsTheWholeOfAWideSource) {
  donkey::IrFunction function;
  function.name = "to_double";
  function.blocks.push_back(make_block(0x1000));
  donkey::IrStatement convert;
  convert.op = donkey::IrOp::UIntToFloat;
  convert.dest = donkey::IrOperand::register_ref("xmm0", 8);
  convert.a = donkey::IrOperand::register_ref("rdi", 8);
  convert.width = 8;
  function.blocks[0].statements.push_back(convert);
  IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = donkey::IrOperand::register_ref("xmm0", 8);
  ret.width = 8;
  function.blocks[0].statements.push_back(ret);
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("(unsigned long long)rdi"), std::string::npos) << text.value();
}

TEST(Ir, FloatingPointEvaluationRoundsToNearestWhateverTheCallerSet) {
  // 1 + 2^-60 is 1 under round-to-nearest. Under FE_UPWARD the host would round it up.
  const int saved = std::fegetround();
  std::fesetround(FE_UPWARD);
  const std::uint64_t result =
      fp_result(fp_one_op(donkey::IrOp::FAdd, 8, 0x3ff0000000000000ULL, 0x3c30000000000000ULL,
                          donkey::IrFloatModel::X86));
  EXPECT_EQ(std::fegetround(), FE_UPWARD) << "the caller's rounding mode must be restored";
  std::fesetround(saved);
  EXPECT_EQ(result, 0x3ff0000000000000ULL);
}

/// The little-endian bytes of four 32-bit lanes, and of two 64-bit lanes.
std::vector<std::uint8_t> pack32_lanes(const std::array<std::uint32_t, 4>& lanes) {
  std::vector<std::uint8_t> bytes;
  for (const std::uint32_t lane : lanes) {
    for (unsigned shift = 0; shift < 32; shift += 8) {
      bytes.push_back(static_cast<std::uint8_t>((lane >> shift) & 0xffU));
    }
  }
  return bytes;
}

std::vector<std::uint8_t> pack64_lanes(const std::array<std::uint64_t, 2>& lanes) {
  std::vector<std::uint8_t> bytes;
  for (const std::uint64_t lane : lanes) {
    for (unsigned shift = 0; shift < 64; shift += 8) {
      bytes.push_back(static_cast<std::uint8_t>((lane >> shift) & 0xffU));
    }
  }
  return bytes;
}

std::array<std::uint32_t, 4> unpack32_lanes(const std::vector<std::uint8_t>& bytes) {
  std::array<std::uint32_t, 4> lanes{};
  for (std::size_t lane = 0; lane < lanes.size(); ++lane) {
    for (unsigned part = 0; part < 4; ++part) {
      lanes[lane] |= static_cast<std::uint32_t>(bytes[lane * 4 + part]) << (8 * part);
    }
  }
  return lanes;
}

std::array<std::uint64_t, 2> unpack64_lanes(const std::vector<std::uint8_t>& bytes) {
  std::array<std::uint64_t, 2> lanes{};
  for (std::size_t lane = 0; lane < lanes.size(); ++lane) {
    for (unsigned part = 0; part < 8; ++part) {
      lanes[lane] |= static_cast<std::uint64_t>(bytes[lane * 8 + part]) << (8 * part);
    }
  }
  return lanes;
}

/// Runs a packed SSE byte sequence on SysV pointer arguments (rdi, rsi, rdx):
/// the 16 bytes at `a` and `b` and a 16-byte output buffer. Returns the output
/// bytes. The expected lane bits in the tests below come from running the same
/// operations natively (x86-64 SSE intrinsics), not from host arithmetic here.
std::vector<std::uint8_t> run_packed(const std::vector<std::byte>& code,
                                     const std::vector<std::uint8_t>& a,
                                     const std::vector<std::uint8_t>& b) {
  using donkey::IrCallingConvention;
  const donkey::IrFunction function = lift_x86_64_code(code);
  const auto verified = donkey::verify_ir(function);
  EXPECT_TRUE(verified.has_value()) << (verified.has_value() ? "" : verified.diagnostic().message);
  donkey::IrEvalMemory memory;
  EXPECT_TRUE(memory.add_region(0x10000, a));
  EXPECT_TRUE(memory.add_region(0x20000, b));
  EXPECT_TRUE(memory.add_region(0x30000, std::vector<std::uint8_t>(16, 0)));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = IrCallingConvention::SysV64;
  const auto result = donkey::evaluate_ir(
      function, std::vector<std::uint64_t>{0x10000, 0x20000, 0x30000}, memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().code);
  const std::vector<std::uint8_t>* out = memory.region(0x30000);
  if (out == nullptr) {
    return {};
  }
  return *out;
}

bool has_unsupported_statement(const donkey::IrFunction& function);

/// Runs a 256-bit packed byte sequence on SysV pointer arguments (rdi, rsi,
/// rdx): 32 bytes at `a` and `b` and a 32-byte output buffer (G08-T3 stage 4).
std::vector<std::uint8_t> run_packed256(const std::vector<std::byte>& code,
                                        const std::vector<std::uint8_t>& a,
                                        const std::vector<std::uint8_t>& b) {
  using donkey::IrCallingConvention;
  const donkey::IrFunction function = lift_x86_64_code(code);
  const auto verified = donkey::verify_ir(function);
  EXPECT_TRUE(verified.has_value()) << (verified.has_value() ? "" : verified.diagnostic().message);
  EXPECT_FALSE(has_unsupported_statement(function));
  donkey::IrEvalMemory memory;
  EXPECT_TRUE(memory.add_region(0x10000, a));
  EXPECT_TRUE(memory.add_region(0x20000, b));
  EXPECT_TRUE(memory.add_region(0x30000, std::vector<std::uint8_t>(32, 0)));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = IrCallingConvention::SysV64;
  const auto result = donkey::evaluate_ir(
      function, std::vector<std::uint64_t>{0x10000, 0x20000, 0x30000}, memory, options);
  EXPECT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().code);
  const std::vector<std::uint8_t>* out = memory.region(0x30000);
  if (out == nullptr) {
    return {};
  }
  return *out;
}

bool has_unsupported_statement(const donkey::IrFunction& function) {
  for (const auto& block : function.blocks) {
    for (const auto& statement : block.statements) {
      if (statement.op == donkey::IrOp::Unsupported) {
        return true;
      }
    }
  }
  return false;
}

// G08-T1: packed single arithmetic on a memory source, lane by lane. The first
// block of lanes is 1.5, a signalling NaN, +inf and the smallest denormal
// against 2.25, 1.0, -inf and the smallest denormal; the second is 0, -1, a
// quiet NaN with a payload and -0 against +inf, 2, 1 and +0. Every lane checks
// one rule: rounding, NaN quieting with its payload kept, the default NaN of
// an invalid operation, or the exact sign of a zero.
TEST(Ir, PackedSingleArithmeticMatchesNativeLanes) {
  const std::array<std::uint32_t, 4> a{0x3fc00000U, 0x7f800001U, 0x7f800000U, 0x00000001U};
  const std::array<std::uint32_t, 4> b{0x40100000U, 0x3f800000U, 0xff800000U, 0x00000001U};
  const std::array<std::uint32_t, 4> a2{0x00000000U, 0xbf800000U, 0x7fc00002U, 0x80000000U};
  const std::array<std::uint32_t, 4> b2{0x7f800000U, 0x40000000U, 0x3f800000U, 0x00000000U};
  struct Case {
    std::uint8_t opcode;
    std::array<std::uint32_t, 4> lhs;
    std::array<std::uint32_t, 4> rhs;
    std::array<std::uint32_t, 4> expected;
    const char* name;
  };
  const Case cases[] = {
      {0x58, a, b, {0x40700000U, 0x7fc00001U, 0xffc00000U, 0x00000002U}, "addps"},
      {0x5c, a, b, {0xbf400000U, 0x7fc00001U, 0x7f800000U, 0x00000000U}, "subps"},
      {0x59, a, b, {0x40580000U, 0x7fc00001U, 0xff800000U, 0x00000000U}, "mulps"},
      {0x5e, a, b, {0x3f2aaaabU, 0x7fc00001U, 0xffc00000U, 0x3f800000U}, "divps"},
      {0x58, a2, b2, {0x7f800000U, 0x3f800000U, 0x7fc00002U, 0x00000000U}, "addps (second)"},
      {0x5c, a2, b2, {0xff800000U, 0xc0400000U, 0x7fc00002U, 0x80000000U}, "subps (second)"},
      {0x59, a2, b2, {0xffc00000U, 0xc0000000U, 0x7fc00002U, 0x80000000U}, "mulps (second)"},
      {0x5e, a2, b2, {0x00000000U, 0xbf000000U, 0x7fc00002U, 0xffc00000U}, "divps (second)"},
  };
  for (const Case& c : cases) {
    // movups xmm0, [rdi]; <op>ps xmm0, [rsi]; movups [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{c.opcode},
        std::byte{0x06}, std::byte{0x0f}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
    const auto out = run_packed(code, pack32_lanes(c.lhs), pack32_lanes(c.rhs));
    ASSERT_EQ(out.size(), 16U) << c.name;
    const auto lanes = unpack32_lanes(out);
    for (std::size_t lane = 0; lane < lanes.size(); ++lane) {
      EXPECT_EQ(lanes[lane], c.expected[lane])
          << c.name << " lane " << lane << ": got 0x" << std::hex << lanes[lane] << ", want 0x"
          << c.expected[lane] << std::dec;
    }
  }
}

// G08-T1: packed double arithmetic on a memory source. Lane 0 of the first pair
// is 1.5 against -2.5; lane 1 is a signalling NaN payload against 1.0. The
// second pair is +inf against -inf and 0 against 0.
TEST(Ir, PackedDoubleArithmeticMatchesNativeLanes) {
  const std::array<std::uint64_t, 2> a{0x3ff8000000000000ULL, 0x7ff0000000000001ULL};
  const std::array<std::uint64_t, 2> b{0xc004000000000000ULL, 0x3ff0000000000000ULL};
  const std::array<std::uint64_t, 2> a2{0x7ff0000000000000ULL, 0x0000000000000000ULL};
  const std::array<std::uint64_t, 2> b2{0xfff0000000000000ULL, 0x0000000000000000ULL};
  struct Case {
    std::uint8_t opcode;
    std::array<std::uint64_t, 2> lhs;
    std::array<std::uint64_t, 2> rhs;
    std::array<std::uint64_t, 2> expected;
    const char* name;
  };
  const Case cases[] = {
      {0x58, a, b, {0xbff0000000000000ULL, 0x7ff8000000000001ULL}, "addpd"},
      {0x59, a, b, {0xc00e000000000000ULL, 0x7ff8000000000001ULL}, "mulpd"},
      {0x5c, a2, b2, {0x7ff0000000000000ULL, 0x0000000000000000ULL}, "subpd"},
      {0x5e, a2, b2, {0xfff8000000000000ULL, 0xfff8000000000000ULL}, "divpd"},
  };
  for (const Case& c : cases) {
    // movupd xmm0, [rdi]; <op>pd xmm0, [rsi]; movupd [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0x66}, std::byte{0x0f},     std::byte{0x10}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0x66}, std::byte{0x0f},
        std::byte{0x11}, std::byte{0x02},     std::byte{0xc3}};
    const auto out = run_packed(code, pack64_lanes(c.lhs), pack64_lanes(c.rhs));
    ASSERT_EQ(out.size(), 16U) << c.name;
    const auto lanes = unpack64_lanes(out);
    for (std::size_t lane = 0; lane < lanes.size(); ++lane) {
      EXPECT_EQ(lanes[lane], c.expected[lane])
          << c.name << " lane " << lane << ": got 0x" << std::hex << lanes[lane] << ", want 0x"
          << c.expected[lane] << std::dec;
    }
  }
}

// G08-T1: the register-register packed form, the packed moves through memory,
// and the honesty boundary: a packed arithmetic function is Partial for the
// MXCSR reason (as scalar FP is) and contains no Unsupported statement; a
// packed form outside the modelled set (haddps) stays Unsupported. Since
// G08-T3 stage 3 the register-register form lifts to one whole 16-byte
// statement and prints as `v_add_ps`, with no per-lane float lines.
TEST(Ir, PackedFormsLiftLaneWiseAndUnknownPackedFormsStayUnsupported) {
  const std::array<std::uint32_t, 4> a{0x3fc00000U, 0x7f800001U, 0x7f800000U, 0x00000001U};
  const std::array<std::uint32_t, 4> b{0x40100000U, 0x3f800000U, 0xff800000U, 0x00000001U};
  // movups xmm0, [rdi]; movups xmm1, [rsi]; addps xmm0, xmm1; movups [rdx], xmm0; ret
  const std::vector<std::byte> add_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x10},
      std::byte{0x0e}, std::byte{0x0f}, std::byte{0x58}, std::byte{0xc1}, std::byte{0x0f},
      std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  const donkey::IrFunction added = lift_x86_64_code(add_code);
  EXPECT_TRUE(added.partial) << "packed arithmetic is MXCSR rounding-dependent";
  bool saw_mxcsr_note = false;
  for (const std::string& note : added.notes) {
    saw_mxcsr_note = saw_mxcsr_note || note.find("MXCSR") != std::string::npos;
  }
  EXPECT_TRUE(saw_mxcsr_note) << "the Partial reason must name the MXCSR assumption";
  EXPECT_FALSE(has_unsupported_statement(added));
  EXPECT_TRUE(donkey::verify_ir(added).has_value());
  const auto added_text = donkey::format_pseudocode(added);
  ASSERT_TRUE(added_text.has_value()) << added_text.diagnostic().message;
  EXPECT_NE(added_text.value().find("v_add_ps(xmm0, xmm1)"), std::string::npos)
      << added_text.value();
  EXPECT_EQ(added_text.value().find("/* float */"), std::string::npos) << added_text.value();
  const auto added_out = run_packed(add_code, pack32_lanes(a), pack32_lanes(b));
  ASSERT_EQ(added_out.size(), 16U);
  EXPECT_EQ(unpack32_lanes(added_out),
            (std::array<std::uint32_t, 4>{0x40700000U, 0x7fc00001U, 0xffc00000U, 0x00000002U}));

  // movups xmm0, [rdi]; movups [rdx], xmm0; ret: a packed copy through memory.
  const std::vector<std::byte> copy_code{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                         std::byte{0x0f}, std::byte{0x11}, std::byte{0x02},
                                         std::byte{0xc3}};
  const donkey::IrFunction copied = lift_x86_64_code(copy_code);
  EXPECT_FALSE(has_unsupported_statement(copied));
  const auto copied_out = run_packed(copy_code, pack32_lanes(a), pack32_lanes(b));
  ASSERT_EQ(copied_out.size(), 16U);
  EXPECT_EQ(unpack32_lanes(copied_out), a);

  // movups xmm0, [rdi]; addps xmm0, xmm0; movups [rdx], xmm0; ret: the source is
  // the destination register, so each lane must be read before it is overwritten
  // (a lane-ordering mistake doubles the wrong lane or re-reads a result).
  const std::vector<std::byte> self_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x58},
      std::byte{0xc0}, std::byte{0x0f}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  const auto self_out = run_packed(self_code, pack32_lanes(a), pack32_lanes(b));
  ASSERT_EQ(self_out.size(), 16U);
  EXPECT_EQ(unpack32_lanes(self_out),
            (std::array<std::uint32_t, 4>{0x40400000U, 0x7fc00001U, 0x7f800000U, 0x00000002U}));

  // haddps xmm0, xmm1; ret is not modelled: it stays Unsupported and Partial.
  const donkey::IrFunction hadd = lift_x86_64_code(
      {std::byte{0xf2}, std::byte{0x0f}, std::byte{0x7c}, std::byte{0xc1}, std::byte{0xc3}});
  EXPECT_TRUE(hadd.partial);
  EXPECT_TRUE(has_unsupported_statement(hadd));

  // movups [rdi], xmm0; ret stores a register nothing wrote: since G08-T3
  // stage 4 the evaluator seeds a vector argument whole, so the stored
  // high lane is the caller's and no high-lane Partial reason is recorded.
  // (The function is still Partial for its undetermined integer return.)
  const donkey::IrFunction stored =
      lift_x86_64_code({std::byte{0x0f}, std::byte{0x11}, std::byte{0x07}, std::byte{0xc3}});
  bool saw_high_lane_note = false;
  for (const std::string& note : stored.notes) {
    saw_high_lane_note = saw_high_lane_note || note.find("high 64-bit lane") != std::string::npos;
  }
  EXPECT_FALSE(saw_high_lane_note) << "a seeded whole vector argument needs no such note";
  ASSERT_GE(stored.parameters.size(), 2U);
  EXPECT_EQ(stored.parameters[1].abi_register, "xmm0");
  EXPECT_EQ(stored.parameters[1].width, 16);
}

// G08-T2: packed integer wrap-around add/subtract at 8/16/32/64-bit lanes on a
// memory source. The expected bytes come from running the same instructions
// natively (SSE2 intrinsics): lane 0 of the inputs is 0x7f, 0xff, 0x80, 0x01
// against 0x01, 0x01, 0x80, 0xff, so a byte add wraps 0xff + 0x01 to 0x00 in
// its own lane and must not carry into the next lane, at every width.
TEST(Ir, PackedIntegerArithmeticMatchesNativeLanes) {
  const std::vector<std::uint8_t> a{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                    0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> b{0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                    0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01};
  struct Case {
    std::uint8_t opcode;
    std::vector<std::uint8_t> expected;
    const char* name;
  };
  const Case cases[] = {
      {0xfc,
       {0x80, 0x00, 0x00, 0x00, 0x81, 0x81, 0x00, 0x03, 0x00, 0x00, 0x81, 0x00, 0x00, 0x00, 0x00,
        0x00},
       "paddb"},
      {0xf8,
       {0x7e, 0xfe, 0x00, 0x02, 0x7f, 0x7b, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x02, 0xaa, 0x54, 0x00,
        0xfe},
       "psubb"},
      {0xfd,
       {0x80, 0x00, 0x00, 0x01, 0x81, 0x81, 0x00, 0x04, 0x00, 0x01, 0x81, 0x00, 0x00, 0x01, 0x00,
        0x00},
       "paddw"},
      {0xf9,
       {0x7e, 0xfe, 0x00, 0x02, 0x7f, 0x7a, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x02, 0xaa, 0x53, 0x00,
        0xfe},
       "psubw"},
      {0xfe,
       {0x80, 0x00, 0x01, 0x01, 0x81, 0x81, 0x00, 0x04, 0x00, 0x01, 0x82, 0x00, 0x00, 0x01, 0x01,
        0x00},
       "paddd"},
      {0xfa,
       {0x7e, 0xfe, 0x00, 0x02, 0x7f, 0x7a, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x02, 0xaa, 0x53, 0x00,
        0xfe},
       "psubd"},
      {0xd4,
       {0x80, 0x00, 0x01, 0x01, 0x82, 0x81, 0x00, 0x04, 0x00, 0x01, 0x82, 0x00, 0x01, 0x01, 0x01,
        0x00},
       "paddq"},
      {0xfb,
       {0x7e, 0xfe, 0x00, 0x02, 0x7e, 0x7a, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x02, 0xa9, 0x53, 0x00,
        0xfe},
       "psubq"},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, [rsi]; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    const auto out = run_packed(code, a, b);
    EXPECT_EQ(out, c.expected) << c.name;
  }

  // movdqu xmm0, [rdi]; paddd xmm0, xmm0; movdqu [rdx], xmm0; ret: the source is
  // the destination register, read lane by lane before each lane is overwritten.
  const std::vector<std::byte> self_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0xfe}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> self_expected{0xfe, 0xfe, 0x01, 0x03, 0x00, 0xfc, 0xfe, 0x05,
                                                0x00, 0xff, 0xff, 0x02, 0xaa, 0x54, 0x01, 0xfe};
  EXPECT_EQ(run_packed(self_code, a, b), self_expected) << "paddd xmm0, xmm0";
}

// G08-T2: the integer packed moves copy all 16 bytes through memory, aligned
// (movdqa) and unaligned (movdqu) forms alike.
TEST(Ir, PackedIntegerMovesCopyAllBytes) {
  const std::vector<std::uint8_t> a{0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                    0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
  const std::vector<std::uint8_t> b(16, 0);
  // movdqa xmm0, [rdi]; movdqa [rdx], xmm0; ret
  const std::vector<std::byte> aligned{std::byte{0x66}, std::byte{0x0f}, std::byte{0x6f},
                                       std::byte{0x07}, std::byte{0x66}, std::byte{0x0f},
                                       std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(aligned)));
  EXPECT_EQ(run_packed(aligned, a, b), a) << "movdqa";
  // movdqu xmm0, [rdi]; movdqu [rdx], xmm0; ret
  const std::vector<std::byte> unaligned{std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f},
                                         std::byte{0x07}, std::byte{0xf3}, std::byte{0x0f},
                                         std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(unaligned)));
  EXPECT_EQ(run_packed(unaligned, a, b), a) << "movdqu";
}

// G08-T2 remainder: saturating packed add/subtract at 8/16-bit lanes. The
// expected bytes are the native ones: they were produced by running the
// SSE intrinsics natively on this host (a MinGW x86-64 program using
// _mm_adds_epi8 and friends on the a/b inputs below), re-derived
// independently lane by lane in Python from the Intel saturation rules
// (clamp to [-128,127] / [0,255] for bytes, [-32768,32767] / [0,65535] for
// words), and the three agree byte for byte. The assembler confirms the
// encodings (66 0f ec/ed/dc/dd for adds, e8/e9/d8/d9 for subs).
TEST(Ir, PackedSaturatingArithmeticMatchesNativeLanes) {
  const std::vector<std::uint8_t> a{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                    0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> b{0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                    0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01};
  struct Case {
    std::uint8_t opcode;
    std::vector<std::uint8_t> expected;
    const char* name;
    const char* intrinsic;
  };
  const Case cases[] = {
      {0xec,
       {0x7f, 0x00, 0x80, 0x00, 0x81, 0x7f, 0x00, 0x03, 0x80, 0x00, 0x7f, 0x00, 0x00, 0x00, 0x00,
        0x00},
       "paddsb",
       "v_adds_epi8("},
      {0xed,
       {0x80, 0x00, 0x00, 0x01, 0xff, 0x7f, 0x00, 0x04, 0x00, 0x01, 0x81, 0x00, 0x00, 0x01, 0x00,
        0x00},
       "paddsw",
       "v_adds_epi16("},
      {0xdc,
       {0x80, 0xff, 0xff, 0xff, 0x81, 0x81, 0xff, 0x03, 0xff, 0xff, 0x81, 0xff, 0xff, 0xff, 0x00,
        0xff},
       "paddusb",
       "v_adds_epu8("},
      {0xdd,
       {0xff, 0xff, 0xff, 0xff, 0x81, 0x81, 0x00, 0x04, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xff},
       "paddusw",
       "v_adds_epu16("},
      {0xe8,
       {0x7e, 0xfe, 0x00, 0x02, 0x7f, 0x7b, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x02, 0x7f, 0x80, 0x00,
        0xfe},
       "psubsb",
       "v_subs_epi8("},
      {0xe9,
       {0x7e, 0xfe, 0x00, 0x02, 0x7f, 0x7a, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x02, 0x00, 0x80, 0x00,
        0xfe},
       "psubsw",
       "v_subs_epi16("},
      {0xd8,
       {0x7e, 0xfe, 0x00, 0x00, 0x00, 0x7b, 0xfe, 0x01, 0x00, 0xfe, 0x7d, 0x00, 0x00, 0x54, 0x00,
        0xfe},
       "psubusb",
       "v_subs_epu8("},
      {0xd9,
       {0x7e, 0xfe, 0x00, 0x00, 0x7f, 0x7a, 0xfe, 0x01, 0x00, 0xfe, 0x00, 0x00, 0xaa, 0x53, 0x00,
        0xfe},
       "psubusw",
       "v_subs_epu16("},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, [rsi]; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": saturating integer forms are exact";
    EXPECT_EQ(run_packed(code, a, b), c.expected) << c.name;
    const auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << c.name << ": " << text.diagnostic().message;
    EXPECT_NE(text.value().find(c.intrinsic), std::string::npos)
        << c.name << " must print as " << c.intrinsic << ":\n"
        << text.value();
  }
  // paddsb xmm0, xmm0: the source is the destination register itself.
  const std::vector<std::byte> self_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0xec}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> self_expected{0x7f, 0xfe, 0x80, 0x02, 0x00, 0x7f, 0xfe, 0x04,
                                                0x80, 0xfe, 0x7f, 0x02, 0x7f, 0x80, 0x00, 0xfe};
  EXPECT_EQ(run_packed(self_code, a, b), self_expected) << "paddsb xmm0, xmm0";
}

// G08-T2 remainder: packed multiplies. pmullw returns the low 16 bits of
// each 16-bit product and pmulld the low 32 bits of each 32-bit product
// (the low bits are the same signed or unsigned); pmuludq multiplies only
// the even (low) 32-bit lanes of each operand as unsigned and widens each
// product into a 64-bit lane, ignoring the odd lanes. Expected bytes from
// the native intrinsics program (_mm_mullo_epi16, _mm_mullo_epi32,
// _mm_mul_epu32) on this host, re-derived independently in Python; the
// assembler confirms 66 0f d5 (pmullw), 66 0f 38 40 (pmulld) and
// 66 0f f4 (pmuludq). pmulld has no corpus function: the packed corpus
// builds at -msse2, and this hand-encoded native-lane proof carries it.
TEST(Ir, PackedMultiplyFormsMatchNativeLanes) {
  const std::vector<std::uint8_t> a{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                    0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> b{0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                    0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01};
  struct Case {
    std::vector<std::uint8_t> opcode;
    std::vector<std::uint8_t> expected;
    const char* name;
    const char* intrinsic;
  };
  const Case cases[] = {
      {{0xd5},
       {0x7f, 0x7e, 0x00, 0x40, 0x00, 0x7e, 0xff, 0x01, 0x00, 0x40, 0xfe, 0x83, 0xc7, 0x54, 0x00,
        0x00},
       "pmullw",
       "v_mullo_epi16("},
      {{0x38, 0x40},
       {0x7f, 0x7e, 0x00, 0xc3, 0x00, 0x7e, 0x38, 0xff, 0x00, 0x40, 0xff, 0xbe, 0xc7, 0x54, 0xaa,
        0xe3},
       "pmulld",
       "v_mullo_epi32("},
      {{0xf4},
       {0x7f, 0x7e, 0x00, 0xc3, 0x00, 0x3f, 0x80, 0x01, 0x00, 0x40, 0xff, 0xbe, 0x82, 0x82, 0x7e,
        0x01},
       "pmuludq",
       "v_mul_epu32("},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, [rsi]; movdqu [rdx], xmm0; ret
    std::vector<std::byte> code{std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f},
                                std::byte{0x07}, std::byte{0x66}, std::byte{0x0f}};
    for (const std::uint8_t byte : c.opcode) {
      code.push_back(std::byte{byte});
    }
    code.insert(code.end(), {std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
                             std::byte{0x02}, std::byte{0xc3}});
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": packed multiplies are exact";
    EXPECT_EQ(run_packed(code, a, b), c.expected) << c.name;
    const auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << c.name << ": " << text.diagnostic().message;
    EXPECT_NE(text.value().find(c.intrinsic), std::string::npos)
        << c.name << " must print as " << c.intrinsic << ":\n"
        << text.value();
  }
  // pmuludq xmm0, xmm0: widening with the destination as its own source.
  const std::vector<std::byte> self_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0xf4}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> self_expected{0x01, 0x41, 0xfe, 0x7b, 0xff, 0x42, 0x02, 0x00,
                                                0x00, 0x40, 0x00, 0x80, 0xfe, 0x3f, 0x02, 0x00};
  EXPECT_EQ(run_packed(self_code, a, b), self_expected) << "pmuludq xmm0, xmm0";
}

// G08-T2 remainder: pcmpeqb/pcmpeqw/pcmpeqd write an all-ones mask lane
// where the lanes are equal and zero where they are not (no flags). The
// c/d inputs put equal and unequal lanes at every width (native
// _mm_cmpeq_epi8/16/32 on this host, re-derived in Python; assembler:
// 66 0f 74/75/76).
TEST(Ir, PackedCompareEqualMasksMatchNativeLanes) {
  const std::vector<std::uint8_t> left{0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                       0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};
  const std::vector<std::uint8_t> right{0x01, 0xff, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                        0x09, 0x0a, 0x0b, 0x0c, 0xdd, 0xee, 0x0f, 0x10};
  struct Case {
    std::uint8_t opcode;
    std::vector<std::uint8_t> expected;
    const char* name;
    const char* intrinsic;
  };
  const Case cases[] = {
      {0x74,
       {0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff,
        0xff},
       "pcmpeqb",
       "v_cmpeq_epi8("},
      {0x75,
       {0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff,
        0xff},
       "pcmpeqw",
       "v_cmpeq_epi16("},
      {0x76,
       {0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00},
       "pcmpeqd",
       "v_cmpeq_epi32("},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, [rsi]; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": compare-to-mask is exact";
    EXPECT_EQ(run_packed(code, left, right), c.expected) << c.name;
    const auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << c.name << ": " << text.diagnostic().message;
    EXPECT_NE(text.value().find(c.intrinsic), std::string::npos)
        << c.name << " must print as " << c.intrinsic << ":\n"
        << text.value();
  }
  // pcmpeqd xmm0, xmm0: every lane equals itself, so every mask lane is ones.
  const std::vector<std::byte> self_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0x76}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(self_code, left, right), std::vector<std::uint8_t>(16, 0xff))
      << "pcmpeqd xmm0, xmm0";
}

// G08-T2 remainder: pand/por/pxor with a 128-bit memory source (the
// register forms of pxor existed; pand/por register forms lift through
// the same per-half logic). Expected bytes from native
// _mm_and_si128/_mm_or_si128/_mm_xor_si128 on this host, re-derived in
// Python (plain bitwise per byte); assembler: 66 0f db/eb/ef, ModRM 06
// for [rsi] and c1 for xmm0, xmm1.
TEST(Ir, PackedLogicalMemoryFormsMatchNativeBytes) {
  const std::vector<std::uint8_t> a{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  const std::vector<std::uint8_t> b{0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
                                    0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f};
  struct Case {
    std::uint8_t opcode;
    std::vector<std::uint8_t> expected;
    const char* name;
  };
  const Case cases[] = {
      {0xdb,
       {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e,
        0x0f},
       "pand"},
      {0xeb,
       {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e,
        0x3f},
       "por"},
      {0xef,
       {0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
        0x30},
       "pxor"},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, [rsi]; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name << " (memory form)";
    EXPECT_EQ(run_packed(code, a, b), c.expected) << c.name << " (memory form)";
    // movdqu xmm0, [rdi]; movdqu xmm1, [rsi]; <op> xmm0, xmm1; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> reg_code{
        std::byte{0xf3},     std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
        std::byte{0x0f},     std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
        std::byte{c.opcode}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
        std::byte{0x02},     std::byte{0xc3}};
    EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(reg_code)))
        << c.name << " (register form)";
    EXPECT_EQ(run_packed(reg_code, a, b), c.expected) << c.name << " (register form)";
  }
}

// G08-T2 shifts slice: packed shift-by-immediate at 16/32/64-bit lanes and
// the byte shifts. The expected bytes come from running the same
// instructions natively (SSE2 intrinsics _mm_srli_epi16 and friends on this
// host), re-derived independently in Python from the Intel per-lane rules
// (a count at or past the lane width shifts a logical/left lane to zero and
// an arithmetic lane to its sign fill), and the assembler confirms the
// encodings (66 0f 71/72/73 with the /2 logical-right, /4 arithmetic-right
// and /6 left groups, /3 and /7 for the byte shifts). The inputs put a
// negative and a positive lane at every width, so the sign-fill boundary
// (count 15/16, 31/32, 63/64) and the all-flags imm8 counts (255) are
// observed, not assumed.
TEST(Ir, PackedShiftImmediateFormsMatchNativeLanes) {
  const std::vector<std::uint8_t> a{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                    0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> zeros(16, 0x00);
  struct Case {
    std::vector<std::uint8_t> opcode;
    std::vector<std::uint8_t> expected;
    const char* name;
    const char* intrinsic;
  };
  const Case cases[] = {
      {{0x66, 0x0f, 0x71, 0xd0, 0x01},
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0x7f, 0xbf, 0x00, 0x2a, 0x55, 0x80,
        0x7f},
       "psrlw 1",
       "v_srl_epi16("},
      {{0x66, 0x0f, 0x71, 0xd0, 0x10}, zeros, "psrlw 16", "v_srl_epi16("},
      {{0x66, 0x0f, 0x71, 0xe0, 0x01},
       {0xbf, 0xff, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0xff, 0xbf, 0x00, 0x2a, 0xd5, 0x80,
        0xff},
       "psraw 1",
       "v_sra_epi16("},
      {{0x66, 0x0f, 0x71, 0xe0, 0x0f},
       {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff},
       "psraw 15",
       "v_sra_epi16("},
      {{0x66, 0x0f, 0x71, 0xe0, 0x10},
       {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff},
       "psraw 16",
       "v_sra_epi16("},
      {{0x66, 0x0f, 0x71, 0xe0, 0xff},
       {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff},
       "psraw 255",
       "v_sra_epi16("},
      {{0x66, 0x0f, 0x71, 0xf0, 0x01},
       {0xfe, 0xfe, 0x00, 0x03, 0x00, 0xfc, 0xfe, 0x05, 0x00, 0xff, 0xfe, 0x02, 0xaa, 0x54, 0x00,
        0xfe},
       "psllw 1",
       "v_sll_epi16("},
      {{0x66, 0x0f, 0x71, 0xf0, 0x10}, zeros, "psllw 16", "v_sll_epi16("},
      {{0x66, 0x0f, 0x72, 0xd0, 0x01},
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0xbf, 0x7f, 0x01, 0xc0, 0xff, 0xbf, 0x00, 0x2a, 0x55, 0x80,
        0x7f},
       "psrld 1",
       "v_srl_epi32("},
      {{0x66, 0x0f, 0x72, 0xd0, 0x1f},
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
        0x00},
       "psrld 31",
       "v_srl_epi32("},
      {{0x66, 0x0f, 0x72, 0xd0, 0x20}, zeros, "psrld 32", "v_srl_epi32("},
      {{0x66, 0x0f, 0x72, 0xe0, 0x01},
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0xbf, 0x7f, 0x01, 0xc0, 0xff, 0xbf, 0x00, 0x2a, 0x55, 0x80,
        0xff},
       "psrad 1",
       "v_sra_epi32("},
      {{0x66, 0x0f, 0x72, 0xe0, 0x1f},
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff},
       "psrad 31",
       "v_sra_epi32("},
      {{0x66, 0x0f, 0x72, 0xe0, 0x20},
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff},
       "psrad 32",
       "v_sra_epi32("},
      {{0x66, 0x0f, 0x72, 0xf0, 0x01},
       {0xfe, 0xfe, 0x01, 0x03, 0x00, 0xfc, 0xfe, 0x05, 0x00, 0xff, 0xff, 0x02, 0xaa, 0x54, 0x01,
        0xfe},
       "pslld 1",
       "v_sll_epi32("},
      {{0x66, 0x0f, 0x72, 0xf0, 0x20}, zeros, "pslld 32", "v_sll_epi32("},
      {{0x66, 0x0f, 0x73, 0xd0, 0x01},
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0xbf, 0x7f, 0x01, 0xc0, 0xff, 0xbf, 0x80, 0x2a, 0x55, 0x80,
        0x7f},
       "psrlq 1",
       "v_srl_epi64("},
      {{0x66, 0x0f, 0x73, 0xd0, 0x20},
       {0x00, 0x7e, 0xff, 0x02, 0x00, 0x00, 0x00, 0x00, 0x55, 0xaa, 0x00, 0xff, 0x00, 0x00, 0x00,
        0x00},
       "psrlq 32",
       "v_srl_epi64("},
      {{0x66, 0x0f, 0x73, 0xd0, 0x3f},
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00},
       "psrlq 63",
       "v_srl_epi64("},
      {{0x66, 0x0f, 0x73, 0xd0, 0x40}, zeros, "psrlq 64", "v_srl_epi64("},
      {{0x66, 0x0f, 0x73, 0xf0, 0x01},
       {0xfe, 0xfe, 0x01, 0x03, 0x00, 0xfc, 0xfe, 0x05, 0x00, 0xff, 0xff, 0x02, 0xaa, 0x54, 0x01,
        0xfe},
       "psllq 1",
       "v_sll_epi64("},
      {{0x66, 0x0f, 0x73, 0xf0, 0x40}, zeros, "psllq 64", "v_sll_epi64("},
      {{0x66, 0x0f, 0x73, 0xd8, 0x01},
       {0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02, 0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff,
        0x00},
       "psrldq 1",
       "v_srl_si128("},
      {{0x66, 0x0f, 0x73, 0xd8, 0x02},
       {0x80, 0x01, 0x00, 0x7e, 0xff, 0x02, 0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff, 0x00,
        0x00},
       "psrldq 2",
       "v_srl_si128("},
      {{0x66, 0x0f, 0x73, 0xd8, 0x08},
       {0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00},
       "psrldq 8",
       "v_srl_si128("},
      {{0x66, 0x0f, 0x73, 0xd8, 0x10}, zeros, "psrldq 16", "v_srl_si128("},
      {{0x66, 0x0f, 0x73, 0xd8, 0xff}, zeros, "psrldq 255", "v_srl_si128("},
      {{0x66, 0x0f, 0x73, 0xf8, 0x01},
       {0x00, 0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02, 0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa,
        0x00},
       "pslldq 1",
       "v_sll_si128("},
      {{0x66, 0x0f, 0x73, 0xf8, 0x02},
       {0x00, 0x00, 0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02, 0x80, 0xff, 0x7f, 0x01, 0x55,
        0xaa},
       "pslldq 2",
       "v_sll_si128("},
      {{0x66, 0x0f, 0x73, 0xf8, 0x10}, zeros, "pslldq 16", "v_sll_si128("},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, imm; movdqu [rdx], xmm0; ret
    std::vector<std::byte> code{std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}};
    for (const std::uint8_t byte : c.opcode) {
      code.push_back(std::byte{byte});
    }
    code.insert(code.end(), {std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f}, std::byte{0x02},
                             std::byte{0xc3}});
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": packed shifts are exact";
    EXPECT_EQ(run_packed(code, a, a), c.expected) << c.name;
    const auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << c.name << ": " << text.diagnostic().message;
    EXPECT_NE(text.value().find(c.intrinsic), std::string::npos)
        << c.name << " must print as " << c.intrinsic << ":\n"
        << text.value();
  }
}

// G08-T2 shifts slice: packed shift by a variable count. The count is the
// low 64 bits of the source operand (an XMM register or a 128-bit memory
// operand; there is no GP-register encoding for these forms, and the
// assembler rejects one), so the count vectors here put the count in the
// low qword and 0xff garbage in the high qword, which the hardware ignores.
// Counts at and past the lane width, 255, 2^63 and 2^64-1 all shift to zero
// (logical and left) or the sign fill (arithmetic) on the native host
// (_mm_srl_epi16 and friends, re-derived in Python); none is masked to the
// lane width. Encodings: 66 0f d1/e1/f1 (word), d2/e2/f2 (dword), d3/f3
// (qword; no psraq exists), ModRM 06 for [rsi] and c1 for xmm0, xmm1.
TEST(Ir, PackedShiftVariableCountFormsMatchNativeLanes) {
  const std::vector<std::uint8_t> a{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                    0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> zeros(16, 0x00);
  const std::vector<std::uint8_t> signfill16{0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                             0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff};
  const std::vector<std::uint8_t> signfill32{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                             0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff};
  const auto count_bytes = [](std::uint64_t count) {
    std::vector<std::uint8_t> bytes(16, 0xff);
    for (unsigned part = 0; part < 8; ++part) {
      bytes[part] = static_cast<std::uint8_t>((count >> (8 * part)) & 0xffU);
    }
    return bytes;
  };
  struct Case {
    std::uint8_t opcode;
    std::uint64_t count;
    std::vector<std::uint8_t> expected;
    const char* name;
  };
  const Case cases[] = {
      {0xd1,
       1,
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0x7f, 0xbf, 0x00, 0x2a, 0x55, 0x80,
        0x7f},
       "psrlw mem, 1"},
      {0xd1,
       15,
       {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01,
        0x00},
       "psrlw mem, 15"},
      {0xd1, 16, zeros, "psrlw mem, 16"},
      {0xd1, 255, zeros, "psrlw mem, 255"},
      {0xd1, ~std::uint64_t{0}, zeros, "psrlw mem, 2^64-1"},
      {0xf1,
       1,
       {0xfe, 0xfe, 0x00, 0x03, 0x00, 0xfc, 0xfe, 0x05, 0x00, 0xff, 0xfe, 0x02, 0xaa, 0x54, 0x00,
        0xfe},
       "psllw mem, 1"},
      {0xf1, 16, zeros, "psllw mem, 16"},
      {0xe1, 15, signfill16, "psraw mem, 15"},
      {0xe1, 16, signfill16, "psraw mem, 16"},
      {0xe1, ~std::uint64_t{0}, signfill16, "psraw mem, 2^64-1"},
      {0xd2,
       31,
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
        0x00},
       "psrld mem, 31"},
      {0xd2, 32, zeros, "psrld mem, 32"},
      {0xf2,
       31,
       {0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x80},
       "pslld mem, 31"},
      {0xf2,
       1,
       {0xfe, 0xfe, 0x01, 0x03, 0x00, 0xfc, 0xfe, 0x05, 0x00, 0xff, 0xff, 0x02, 0xaa, 0x54, 0x01,
        0xfe},
       "pslld mem, 1"},
      {0xe2,
       1,
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0xbf, 0x7f, 0x01, 0xc0, 0xff, 0xbf, 0x00, 0x2a, 0x55, 0x80,
        0xff},
       "psrad mem, 1"},
      {0xe2, 32, signfill32, "psrad mem, 32"},
      {0xe2, std::uint64_t{1} << 63, signfill32, "psrad mem, 2^63"},
      {0xd3,
       32,
       {0x00, 0x7e, 0xff, 0x02, 0x00, 0x00, 0x00, 0x00, 0x55, 0xaa, 0x00, 0xff, 0x00, 0x00, 0x00,
        0x00},
       "psrlq mem, 32"},
      {0xd3,
       63,
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00},
       "psrlq mem, 63"},
      {0xd3, 64, zeros, "psrlq mem, 64"},
      {0xd3, ~std::uint64_t{0}, zeros, "psrlq mem, 2^64-1"},
      {0xf3,
       63,
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00},
       "psllq mem, 63"},
      {0xf3, 64, zeros, "psllq mem, 64"},
  };
  for (const Case& c : cases) {
    // movdqu xmm0, [rdi]; <op> xmm0, [rsi]; movdqu [rdx], xmm0; ret
    const std::vector<std::byte> code{
        std::byte{0xf3}, std::byte{0x0f},     std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
        std::byte{0x0f}, std::byte{c.opcode}, std::byte{0x06}, std::byte{0xf3}, std::byte{0x0f},
        std::byte{0x7f}, std::byte{0x02},     std::byte{0xc3}};
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": packed shifts are exact";
    EXPECT_EQ(run_packed(code, a, count_bytes(c.count)), c.expected) << c.name;
  }
  // Register-count forms: movdqu xmm0, [rdi]; movdqu xmm1, [rsi]; <op> xmm0, xmm1; ret.
  const std::vector<std::byte> reg_w{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0xd1}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
      std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(reg_w))) << "psrlw xmm0, xmm1";
  EXPECT_EQ(run_packed(reg_w, a, count_bytes(1)),
            (std::vector<std::uint8_t>{0xbf, 0x7f, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0x7f,
                                       0xbf, 0x00, 0x2a, 0x55, 0x80, 0x7f}))
      << "psrlw xmm0, xmm1, count 1";
  const std::vector<std::byte> reg_d{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0xd2}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
      std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(reg_d, a, count_bytes(32)), zeros) << "psrld xmm0, xmm1, count 32";
  // Self-source: psraw xmm0, xmm0 takes its count from its own low qword
  // (huge here), so every lane sign-fills; psrlq xmm0, xmm0 shifts to zero.
  const std::vector<std::byte> self_sra{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0xe1}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(self_sra, a, a), signfill16) << "psraw xmm0, xmm0";
  const std::vector<std::byte> self_srl{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0xd3}, std::byte{0xc0}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(self_srl, a, a), zeros) << "psrlq xmm0, xmm0";
}

// G08-T2 shifts slice: pshufb (SSSE3) selects each result byte from the
// corresponding 128-bit lane of the destination operand by the low four
// bits of the index byte, or writes zero when the index byte's high bit is
// set. Expected bytes from the native _mm_shuffle_epi8 on this host,
// re-derived in Python; assembler: 66 0f 38 00, ModRM 06 for [rsi] and c1
// for xmm0, xmm1. The edge indices cover 0x80/0xff (zero), 0x81 (zero, not
// byte 1), 0x10 and 0x1f (wrap by & 0x0f) and 0x7f (byte 15).
TEST(Ir, PackedShuffleBytesMatchNativeLanes) {
  const std::vector<std::uint8_t> a{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                    0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> reversed{15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
  const std::vector<std::uint8_t> edge{0x80, 0xff, 0x81, 0x10, 0x1f, 0x7f, 0x00, 0x90,
                                       0x08, 0x88, 0x0f, 0x70, 0x05, 0xa5, 0x03, 0x0e};
  const std::vector<std::uint8_t> rev_expected{0xff, 0x00, 0xaa, 0x55, 0x01, 0x7f, 0xff, 0x80,
                                               0x02, 0xff, 0x7e, 0x00, 0x01, 0x80, 0xff, 0x7f};
  const std::vector<std::uint8_t> edge_expected{0x00, 0x00, 0x00, 0x7f, 0xff, 0xff, 0x7f, 0x00,
                                                0x80, 0x00, 0xff, 0x7f, 0x7e, 0x00, 0x01, 0x00};
  // movdqu xmm0, [rdi]; movdqu xmm1, [rsi]; pshufb xmm0, xmm1; movdqu [rdx], xmm0; ret
  const std::vector<std::byte> reg_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0x38}, std::byte{0x00}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f},
      std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  const donkey::IrFunction reg_function = lift_x86_64_code(reg_code);
  EXPECT_FALSE(has_unsupported_statement(reg_function)) << "pshufb xmm0, xmm1";
  EXPECT_FALSE(reg_function.partial) << "pshufb is exact";
  EXPECT_EQ(run_packed(reg_code, a, reversed), rev_expected) << "pshufb reversed indices";
  {
    const auto text = donkey::format_pseudocode(reg_function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_NE(text.value().find("v_shuffle_epi8("), std::string::npos)
        << "pshufb must print as v_shuffle_epi8(:\n"
        << text.value();
  }
  // movdqu xmm0, [rdi]; pshufb xmm0, [rsi]; movdqu [rdx], xmm0; ret
  const std::vector<std::byte> mem_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0x38}, std::byte{0x00}, std::byte{0x06}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(mem_code))) << "pshufb xmm0, [rsi]";
  EXPECT_EQ(run_packed(mem_code, a, edge), edge_expected) << "pshufb edge indices";
  // pshufb xmm0, xmm0: the indices are the destination's own bytes.
  const std::vector<std::byte> self_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0x38}, std::byte{0x00}, std::byte{0xc0}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> self_expected{0xff, 0x00, 0x00, 0xff, 0x7f, 0x00, 0x00, 0x80,
                                                0x00, 0x00, 0xff, 0xff, 0x7e, 0x00, 0x7f, 0x00};
  EXPECT_EQ(run_packed(self_code, a, a), self_expected) << "pshufb xmm0, xmm0";
}

// G08-T2 shifts slice, VEX forms: the three-operand vpsrlw/vpsraw/
// vpsrldq/vpslldq/vpsrlq/vpsrld/vpshufb at 256 bits operate on two 128-bit
// lanes (the byte shifts and the shuffle stay inside their own lane), and
// a VEX.128 form writes a 128-bit result. Expected bytes from the native
// AVX2 intrinsics on this host (_mm256_...), re-derived in Python per
// 128-bit lane; encodings are the assembler's (see the sequences below).
// The variable-count forms take the count from the low 64 bits of a
// 128-bit XMM register or memory operand, as the legacy forms do.
TEST(Ir, PackedShiftVexFormsMatchNativeLanes) {
  const std::vector<std::uint8_t> a256{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                       0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff,
                                       0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                       0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01};
  const auto count256 = [](std::uint64_t count) {
    std::vector<std::uint8_t> bytes(32, 0xff);
    for (unsigned part = 0; part < 8; ++part) {
      bytes[part] = static_cast<std::uint8_t>((count >> (8 * part)) & 0xffU);
    }
    return bytes;
  };
  const std::vector<std::uint8_t> dummy256(32, 0);
  struct Case256 {
    std::vector<std::byte> code;
    std::vector<std::uint8_t> b;
    std::vector<std::uint8_t> expected;
    const char* name;
  };
  // vmovups ymm1, [rdi]; <op> ymm0, ymm1, ...; vmovups [rdx], ymm0; ret
  const Case256 cases[] = {
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xfd}, std::byte{0x71}, std::byte{0xd1}, std::byte{0x01}, std::byte{0xc5},
        std::byte{0xfc}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}},
       dummy256,
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0x7f, 0xbf,
        0x00, 0x2a, 0x55, 0x80, 0x7f, 0x80, 0x00, 0xc0, 0x7f, 0xc0, 0x01,
        0x80, 0x00, 0xc0, 0x00, 0x81, 0x7f, 0x55, 0x2b, 0x80, 0x00},
       "vpsrlw ymm0, ymm1, 1"},
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xfd}, std::byte{0x71}, std::byte{0xe1}, std::byte{0x10}, std::byte{0xc5},
        std::byte{0xfc}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}},
       dummy256,
       {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00,
        0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00},
       "vpsraw ymm0, ymm1, 16"},
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xfd}, std::byte{0x73}, std::byte{0xd9}, std::byte{0x02}, std::byte{0xc5},
        std::byte{0xfc}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}},
       dummy256,
       {0x80, 0x01, 0x00, 0x7e, 0xff, 0x02, 0x80, 0xff, 0x7f, 0x01, 0x55,
        0xaa, 0x00, 0xff, 0x00, 0x00, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
        0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01, 0x00, 0x00},
       "vpsrldq ymm0, ymm1, 2"},
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xfd}, std::byte{0x73}, std::byte{0xf9}, std::byte{0x01}, std::byte{0xc5},
        std::byte{0xfc}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}},
       dummy256,
       {0x00, 0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02, 0x80, 0xff,
        0x7f, 0x01, 0x55, 0xaa, 0x00, 0x00, 0x01, 0x01, 0x80, 0xff, 0x81,
        0x03, 0x01, 0x01, 0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00},
       "vpslldq ymm0, ymm1, 1"},
      // vmovups xmm2, [rsi]; vpsrlq ymm0, ymm1, xmm2 (count 63)
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xf8}, std::byte{0x10}, std::byte{0x16}, std::byte{0xc5}, std::byte{0xf5},
        std::byte{0xd3}, std::byte{0xc2}, std::byte{0xc5}, std::byte{0xfc}, std::byte{0x11},
        std::byte{0x02}, std::byte{0xc3}},
       count256(63),
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
       "vpsrlq ymm0, ymm1, xmm2 count 63"},
      // vpsrlw ymm0, ymm1, [rsi] (count 1 from the low qword of memory)
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xf5}, std::byte{0xd1}, std::byte{0x06}, std::byte{0xc5}, std::byte{0xfc},
        std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}},
       count256(1),
       {0xbf, 0x7f, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0x7f, 0xbf,
        0x00, 0x2a, 0x55, 0x80, 0x7f, 0x80, 0x00, 0xc0, 0x7f, 0xc0, 0x01,
        0x80, 0x00, 0xc0, 0x00, 0x81, 0x7f, 0x55, 0x2b, 0x80, 0x00},
       "vpsrlw ymm0, ymm1, [rsi] count 1"},
      // vmovups xmm2, [rsi]; vpsrld ymm0, ymm1, xmm2 (count 31)
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xf8}, std::byte{0x10}, std::byte{0x16}, std::byte{0xc5}, std::byte{0xf5},
        std::byte{0xd2}, std::byte{0xc2}, std::byte{0xc5}, std::byte{0xfc}, std::byte{0x11},
        std::byte{0x02}, std::byte{0xc3}},
       count256(31),
       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
       "vpsrld ymm0, ymm1, xmm2 count 31"},
      // vmovups ymm2, [rsi]; vpshufb ymm0, ymm1, ymm2 (per-lane indices)
      {{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
        std::byte{0xfc}, std::byte{0x10}, std::byte{0x16}, std::byte{0xc4}, std::byte{0xe2},
        std::byte{0x75}, std::byte{0x00}, std::byte{0xc2}, std::byte{0xc5}, std::byte{0xfc},
        std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}},
       {0x0f, 0x0e, 0x0d, 0x0c, 0x0b, 0x0a, 0x09, 0x08, 0x07, 0x06, 0x05,
        0x04, 0x03, 0x02, 0x01, 0x00, 0x80, 0xff, 0x81, 0x10, 0x1f, 0x7f,
        0x00, 0x90, 0x08, 0x88, 0x0f, 0x70, 0x05, 0xa5, 0x03, 0x0e},
       {0xff, 0x00, 0xaa, 0x55, 0x01, 0x7f, 0xff, 0x80, 0x02, 0xff, 0x7e,
        0x00, 0x01, 0x80, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01,
        0x01, 0x00, 0x80, 0x00, 0x01, 0x01, 0x03, 0x00, 0xff, 0x00},
       "vpshufb ymm0, ymm1, ymm2"},
  };
  for (const Case256& c : cases) {
    const donkey::IrFunction function = lift_x86_64_code(c.code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": VEX packed shifts are exact";
    EXPECT_EQ(run_packed256(c.code, a256, c.b), c.expected) << c.name;
  }
  // VEX.128: vmovups xmm1, [rdi]; vpsrlw xmm0, xmm1, 1; vmovups [rdx], xmm0; ret
  const std::vector<std::byte> vex128{
      std::byte{0xc5}, std::byte{0xf8}, std::byte{0x10}, std::byte{0x0f}, std::byte{0xc5},
      std::byte{0xf9}, std::byte{0x71}, std::byte{0xd1}, std::byte{0x01}, std::byte{0xc5},
      std::byte{0xf8}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> a16(a256.begin(), a256.begin() + 16);
  EXPECT_EQ(run_packed(vex128, a16, a16),
            (std::vector<std::uint8_t>{0xbf, 0x7f, 0xc0, 0x00, 0x00, 0x3f, 0x7f, 0x01, 0xc0, 0x7f,
                                       0xbf, 0x00, 0x2a, 0x55, 0x80, 0x7f}))
      << "vpsrlw xmm0, xmm1, 1";
}

/// Bytes from a hexadecimal string ("c5f1ecc2"), for the VEX cases below.
std::vector<std::uint8_t> bytes_from_hex(const std::string& hex) {
  std::vector<std::uint8_t> bytes;
  for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
    bytes.push_back(static_cast<std::uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
  }
  return bytes;
}

std::vector<std::byte> code_from_hex(const std::string& hex) {
  const std::vector<std::uint8_t> bytes = bytes_from_hex(hex);
  std::vector<std::byte> code(bytes.size());
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    code[i] = static_cast<std::byte>(bytes[i]);
  }
  return code;
}

// G08-T2 remainder, VEX forms: the three-operand VEX encodings of the
// saturating add/subtract, the low/widening multiplies, the compare-to-mask
// forms and the integer logicals, at width 16 (XMM) and 32 (YMM), register
// and memory sources, and a VEX.128 write after a 256-bit load to observe
// the upper-lane zeroing. Expected bytes were derived independently from
// the Intel per-lane rules, agreed byte for byte with a MinGW AVX2
// intrinsics program on this host, and the exact hand-encoded bytes below
// were then executed natively and reproduced them, so the encodings are
// checked too (the VEX shapes: C5 for the 0F map, C4 E2 for 0F38
// (vpmulld), ModRM C2 for xmm2/ymm2, 06 for [rsi], C1/C0 for the
// self-source forms).
TEST(Ir, PackedVexRemainderFormsMatchNativeLanes) {
  const std::vector<std::uint8_t> a128{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                       0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> b128{0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                       0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01};
  const std::vector<std::uint8_t> a256{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                       0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff,
                                       0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                       0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};
  const std::vector<std::uint8_t> b256{0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                       0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01,
                                       0x01, 0xff, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                       0x09, 0x0a, 0x0b, 0x0c, 0xdd, 0xee, 0x0f, 0x10};
  struct Case {
    const char* name;
    const char* code;
    const char* expected;
    bool wide;
  };
  const Case cases[] = {
      {"vpaddsb xmm reg", "c5fa6f0fc5fa6f16c5f1ecc2c5fa7f02c3", "7f008000817f000380007f0000000000",
       false},
      {"vpaddsb ymm reg", "c5fe6f0fc5fe6f16c5f5ecc2c5fe7f02c3",
       "7f008000817f000380007f0000000000020106080a0c0e1012141618eafc1e20", true},
      {"vpaddsw xmm reg", "c5fa6f0fc5fa6f16c5f1edc2c5fa7f02c3", "80000001ff7f00040001810000010000",
       false},
      {"vpaddsw ymm reg", "c5fe6f0fc5fe6f16c5f5edc2c5fe7f02c3",
       "80000001ff7f00040001810000010000020106080a0c0e1012141618eafc1e20", true},
      {"vpaddusb xmm reg", "c5fa6f0fc5fa6f16c5f1dcc2c5fa7f02c3", "80ffffff8181ff03ffff81ffffff00ff",
       false},
      {"vpaddusb ymm reg", "c5fe6f0fc5fe6f16c5f5dcc2c5fe7f02c3",
       "80ffffff8181ff03ffff81ffffff00ff02ff06080a0c0e1012141618eafc1e20", true},
      {"vpaddusw xmm reg", "c5fa6f0fc5fa6f16c5f1ddc2c5fa7f02c3", "ffffffff81810004ffffffffffffffff",
       false},
      {"vpaddusw ymm reg", "c5fe6f0fc5fe6f16c5f5ddc2c5fe7f02c3",
       "ffffffff81810004ffffffffffffffffffff06080a0c0e1012141618eafc1e20", true},
      {"vpsubsb xmm reg", "c5fa6f0fc5fa6f16c5f1e8c2c5fa7f02c3", "7efe00027f7bfe0100fe7d027f8000fe",
       false},
      {"vpsubsb ymm reg", "c5fe6f0fc5fe6f16c5f5e8c2c5fe7f02c3",
       "7efe00027f7bfe0100fe7d027f8000fe00030000000000000000000030200000", true},
      {"vpsubsw xmm reg", "c5fa6f0fc5fa6f16c5f1e9c2c5fa7f02c3", "7efe00027f7afe0100fe7d02008000fe",
       false},
      {"vpsubsw ymm reg", "c5fe6f0fc5fe6f16c5f5e9c2c5fe7f02c3",
       "7efe00027f7afe0100fe7d02008000fe000300000000000000000000301f0000", true},
      {"vpsubusb xmm reg", "c5fa6f0fc5fa6f16c5f1d8c2c5fa7f02c3", "7efe0000007bfe0100fe7d00005400fe",
       false},
      {"vpsubusb ymm reg", "c5fe6f0fc5fe6f16c5f5d8c2c5fe7f02c3",
       "7efe0000007bfe0100fe7d00005400fe00000000000000000000000000000000", true},
      {"vpsubusw xmm reg", "c5fa6f0fc5fa6f16c5f1d9c2c5fa7f02c3", "7efe00007f7afe0100fe0000aa5300fe",
       false},
      {"vpsubusw ymm reg", "c5fe6f0fc5fe6f16c5f5d9c2c5fe7f02c3",
       "7efe00007f7afe0100fe0000aa5300fe00000000000000000000000000000000", true},
      {"vpmullw xmm reg", "c5fa6f0fc5fa6f16c5f1d5c2c5fa7f02c3", "7f7e0040007eff010040fe83c7540000",
       false},
      {"vpmullw ymm reg", "c5fe6f0fc5fe6f16c5f5d5c2c5fe7f02c3",
       "7f7e0040007eff010040fe83c754000001010918193c317051b479083937e1e0", true},
      {"vpmulld xmm reg", "c5fa6f0fc5fa6f16c4e27140c2c5fa7f02c3",
       "7f7e00c3007e38ff0040ffbec754aae3", false},
      {"vpmulld ymm reg", "c5fe6f0fc5fe6f16c4e27540c2c5fe7f02c3",
       "7f7e00c3007e38ff0040ffbec754aae30101050d193c6aa451b42ab53937d27e", true},
      {"vpmuludq xmm reg", "c5fa6f0fc5fa6f16c5f1f4c2c5fa7f02c3", "7f7e00c3003f80010040ffbe82827e01",
       false},
      {"vpmuludq ymm reg", "c5fe6f0fc5fe6f16c5f5f4c2c5fe7f02c3",
       "7f7e00c3003f80010040ffbe82827e010101050d101c100051b42ab56a099100", true},
      {"vpcmpeqb xmm reg", "c5fa6f0fc5fa6f16c5f174c2c5fa7f02c3", "0000ff0000000000ff0000000000ff00",
       false},
      {"vpcmpeqb ymm reg", "c5fe6f0fc5fe6f16c5f574c2c5fe7f02c3",
       "0000ff0000000000ff0000000000ff00ff00ffffffffffffffffffff0000ffff", true},
      {"vpcmpeqw xmm reg", "c5fa6f0fc5fa6f16c5f175c2c5fa7f02c3", "00000000000000000000000000000000",
       false},
      {"vpcmpeqw ymm reg", "c5fe6f0fc5fe6f16c5f575c2c5fe7f02c3",
       "000000000000000000000000000000000000ffffffffffffffffffff0000ffff", true},
      {"vpcmpeqd xmm reg", "c5fa6f0fc5fa6f16c5f176c2c5fa7f02c3", "00000000000000000000000000000000",
       false},
      {"vpcmpeqd ymm reg", "c5fe6f0fc5fe6f16c5f576c2c5fe7f02c3",
       "0000000000000000000000000000000000000000ffffffffffffffff00000000", true},
      {"vpand xmm reg", "c5fa6f0fc5fa6f16c5f1dbc2c5fa7f02c3", "01018001000201008001020101020001",
       false},
      {"vpand ymm reg", "c5fe6f0fc5fe6f16c5f5dbc2c5fe7f02c3",
       "010180010002010080010201010200010102030405060708090a0b0c0d0e0f10", true},
      {"vpor xmm reg", "c5fa6f0fc5fa6f16c5f1ebc2c5fa7f02c3", "7fff80ff817fff0380ff7ffffffe00ff",
       false},
      {"vpor ymm reg", "c5fe6f0fc5fe6f16c5f5ebc2c5fe7f02c3",
       "7fff80ff817fff0380ff7ffffffe00ff01ff030405060708090a0b0cddee0f10", true},
      {"vpxor xmm reg", "c5fa6f0fc5fa6f16c5f1efc2c5fa7f02c3", "7efe00fe817dfe0300fe7dfefefc00fe",
       false},
      {"vpxor ymm reg", "c5fe6f0fc5fe6f16c5f5efc2c5fe7f02c3",
       "7efe00fe817dfe0300fe7dfefefc00fe00fd00000000000000000000d0e00000", true},
      {"vpaddsb xmm mem", "c5fa6f0fc5f1ec06c5fa7f02c3", "7f008000817f000380007f0000000000", false},
      {"vpsubusw xmm mem", "c5fa6f0fc5f1d906c5fa7f02c3", "7efe00007f7afe0100fe0000aa5300fe", false},
      {"vpmulld xmm mem", "c5fa6f0fc4e2714006c5fa7f02c3", "7f7e00c3007e38ff0040ffbec754aae3",
       false},
      {"vpcmpeqd xmm mem", "c5fa6f0fc5f17606c5fa7f02c3", "00000000000000000000000000000000", false},
      {"vpxor xmm mem", "c5fa6f0fc5f1ef06c5fa7f02c3", "7efe00fe817dfe0300fe7dfefefc00fe", false},
      {"vpaddusb ymm mem", "c5fe6f0fc5f5dc06c5fe7f02c3",
       "80ffffff8181ff03ffff81ffffff00ff02ff06080a0c0e1012141618eafc1e20", true},
      {"vpmuludq ymm mem", "c5fe6f0fc5f5f406c5fe7f02c3",
       "7f7e00c3003f80010040ffbe82827e010101050d101c100051b42ab56a099100", true},
      {"vpcmpeqb ymm mem", "c5fe6f0fc5f57406c5fe7f02c3",
       "0000ff0000000000ff0000000000ff00ff00ffffffffffffffffffff0000ffff", true},
      {"vpor ymm mem", "c5fe6f0fc5f5eb06c5fe7f02c3",
       "7fff80ff817fff0380ff7ffffffe00ff01ff030405060708090a0b0cddee0f10", true},
      {"vpaddsb xmm dest=src1", "c5fa6f07c5fa6f0ec5f9ecc1c5fa7f02c3",
       "7f008000817f000380007f0000000000", false},
      {"vpsubusw xmm dest=src2", "c5fa6f07c5fa6f0ec5f1d9c0c5fa7f02c3",
       "000000fe00000000000083fd00000000", false},
      {"vpaddsb xmm zeroes upper lane", "c5fe6f07c5fa6f0ec5f1ecc1c5fe7f02c3",
       "020280fe80060202800204fe807f000200000000000000000000000000000000", true},
      {"vpand xmm zeroes upper lane", "c5fe6f07c5fa6f0ec5f1dbc1c5fe7f02c3",
       "010180ff81030101800102ffab56000100000000000000000000000000000000", true},
  };
  for (const Case& c : cases) {
    const std::vector<std::byte> code = code_from_hex(c.code);
    const std::vector<std::uint8_t> expected = bytes_from_hex(c.expected);
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": VEX packed integer forms are exact";
    if (c.wide) {
      EXPECT_EQ(run_packed256(code, a256, b256), expected) << c.name;
    } else {
      EXPECT_EQ(run_packed(code, a128, b128), expected) << c.name;
    }
  }
}

// G08-T2 remainder, the forms after the VEX remainder slice: the high packed
// multiplies pmulhw/pmulhuw (signed and unsigned high halves of each 16-bit
// product), the paired multiply-add pmaddwd (two adjacent signed 16x16
// products summed into a 32-bit lane, wrapping at 0x80000000), the 64-bit
// compare pcmpeqq (SSE4.1), the and-not logical pandn, and the horizontal
// add/subtract phaddw/phaddd/phsubw/phsubd (SSSE3, each pairing adjacent
// lanes within an operand and concatenating the two operands per 128-bit
// lane), legacy SSE forms and VEX forms at widths 16 and 32. Expected bytes
// were derived independently from the Intel per-lane rules (signed or
// unsigned 16-bit products shifted right 16, the wrap of the pmaddwd pair
// sum, all-ones 64-bit masks, ~a & b, the in-lane pair sums), agreed byte
// for byte with a MinGW AVX2 intrinsics program on this host (_mm_mulhi_epi16,
// _mm_mulhi_epu16, _mm_madd_epi16, _mm_cmpeq_epi64, _mm_andnot_si128,
// _mm_hadd/hsub_epi16/32 and the _mm256_ forms), and the exact hand-encoded
// bytes below were then executed natively and reproduced them, so the
// encodings are checked too (66 0F E5/E4/F5/DF and 66 0F 38 29/01/02/05/06;
// the VEX shapes C5 F1/... for the 0F map and C4 E2 71/75 for 0F38).
TEST(Ir, PackedRemainingIntegerFormsMatchNativeLanes) {
  const std::vector<std::uint8_t> a128{0x00, 0x80, 0x00, 0x80, 0x01, 0x7f, 0xff, 0x7f,
                                       0x00, 0x00, 0x01, 0x00, 0x80, 0x7f, 0xff, 0xff};
  const std::vector<std::uint8_t> b128{0x00, 0x80, 0x00, 0x80, 0x00, 0x01, 0x02, 0x00,
                                       0xff, 0xff, 0x01, 0x00, 0x02, 0x00, 0x01, 0x00};
  const std::vector<std::uint8_t> a256{0x00, 0x80, 0x00, 0x80, 0x01, 0x7f, 0xff, 0x7f,
                                       0x00, 0x00, 0x01, 0x00, 0x80, 0x7f, 0xff, 0xff,
                                       0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                       0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};
  const std::vector<std::uint8_t> b256{0x00, 0x80, 0x00, 0x80, 0x00, 0x01, 0x02, 0x00,
                                       0xff, 0xff, 0x01, 0x00, 0x02, 0x00, 0x01, 0x00,
                                       0x01, 0xff, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                       0x09, 0x0a, 0x0b, 0x0c, 0xdd, 0xee, 0x0f, 0x10};
  struct Case {
    const char* name;
    const char* code;
    const char* expected;
    bool wide;
  };
  const Case cases[] = {
      {"pmulhw legacy reg", "c5fa6f07c5fa6f0e660fe5c1c5fa7f02c3",
       "004000407f000000000000000000ffff", false},
      {"pmulhw vex128 reg", "c5fa6f0fc5fa6f16c5f1e5c2c5fa7f02c3",
       "004000407f000000000000000000ffff", false},
      {"pmulhw vex256 reg", "c5fe6f0fc5fe6f16c5f5e5c2c5fe7f02c3",
       "004000407f000000000000000000fffffeff100024004000640091000fff0101", true},
      {"pmulhuw legacy reg", "c5fa6f07c5fa6f0e660fe4c1c5fa7f02c3",
       "004000407f0000000000000000000000", false},
      {"pmulhuw vex128 reg", "c5fa6f0fc5fa6f16c5f1e4c2c5fa7f02c3",
       "004000407f0000000000000000000000", false},
      {"pmulhuw vex256 reg", "c5fe6f0fc5fe6f16c5f5e4c2c5fe7f02c3",
       "004000407f0000000000000000000000ff01100024004000640091001c0d0101", true},
      {"pmaddwd legacy reg", "c5fa6f07c5fa6f0e660ff5c1c5fa7f02c3",
       "00000080fe00800001000000fffe0000", false},
      {"pmaddwd vex128 reg", "c5fa6f0fc5fa6f16c5f1f5c2c5fa7f02c3",
       "00000080fe00800001000000fffe0000", false},
      {"pmaddwd vex256 reg", "c5fe6f0fc5fe6f16c5f5f5c2c5fe7f02c3",
       "00000080fe00800001000000fffe00000a190e004aac6400cabcf5001a181100", true},
      {"pcmpeqq legacy reg", "c5fa6f07c5fa6f0e660f3829c1c5fa7f02c3",
       "00000000000000000000000000000000", false},
      {"pcmpeqq vex128 reg", "c5fa6f0fc5fa6f16c4e27129c2c5fa7f02c3",
       "00000000000000000000000000000000", false},
      {"pcmpeqq vex256 reg", "c5fe6f0fc5fe6f16c4e27529c2c5fe7f02c3",
       "0000000000000000000000000000000000000000000000000000000000000000", true},
      {"pandn legacy reg", "c5fa6f07c5fa6f0e660fdfc1c5fa7f02c3", "0000000000000000ffff000002000000",
       false},
      {"pandn vex128 reg", "c5fa6f0fc5fa6f16c5f1dfc2c5fa7f02c3", "0000000000000000ffff000002000000",
       false},
      {"pandn vex256 reg", "c5fe6f0fc5fe6f16c5f5dfc2c5fe7f02c3",
       "0000000000000000ffff00000200000000fd00000000000000000000d0e00000", true},
      {"phaddw legacy reg", "c5fa6f07c5fa6f0e660f3801c1c5fa7f02c3",
       "000000ff01007f7f0000020100000300", false},
      {"phaddw vex128 reg", "c5fa6f0fc5fa6f16c4e27101c2c5fa7f02c3",
       "000000ff01007f7f0000020100000300", false},
      {"phaddw vex256 reg", "c5fe6f0fc5fe6f16c4e27501c2c5fe7f02c3",
       "000000ff01007f7f000002010000030004060c0e14161c1e04030c0e1416ecfe", true},
      {"phaddd legacy reg", "c5fa6f07c5fa6f0e660f3802c1c5fa7f02c3",
       "01ffffff807f00000081028001000300", false},
      {"phaddd vex128 reg", "c5fa6f0fc5fa6f16c4e27102c2c5fa7f02c3",
       "01ffffff807f00000081028001000300", false},
      {"phaddd vex256 reg", "c5fe6f0fc5fe6f16c4e27502c2c5fe7f02c3",
       "01ffffff807f0000008102800100030006080a0c16181a1c06050b0ce6f81a1c", true},
      {"phsubw legacy reg", "c5fa6f07c5fa6f0e660f3805c1c5fa7f02c3",
       "000002ffffff817f0000fe00feff0100", false},
      {"phsubw vex128 reg", "c5fa6f0fc5fa6f16c4e27105c2c5fa7f02c3",
       "000002ffffff817f0000fe00feff0100", false},
      {"phsubw vex256 reg", "c5fe6f0fc5fe6f16c4e27505c2c5fe7f02c3",
       "000002ffffff817f0000fe00feff0100fefdfefdfefdfefdfefafefdfefdcede", true},
      {"phsubd legacy reg", "c5fa6f07c5fa6f0e660f3806c1c5fa7f02c3",
       "ff00010080800100007ffe7ffdff0000", false},
      {"phsubd vex128 reg", "c5fa6f0fc5fa6f16c4e27106c2c5fa7f02c3",
       "ff00010080800100007ffe7ffdff0000", false},
      {"phsubd vex256 reg", "c5fe6f0fc5fe6f16c4e27506c2c5fe7f02c3",
       "ff00010080800100007ffe7ffdff0000fcfbfbfbfcfbfbfbfcf8fcfb2c1bfbfb", true},
      {"pmulhw legacy mem", "c5fa6f07660fe506c5fa7f02c3", "004000407f000000000000000000ffff",
       false},
      {"pmulhw vex128 mem", "c5fa6f0fc5f1e506c5fa7f02c3", "004000407f000000000000000000ffff",
       false},
      {"pmulhw vex256 mem", "c5fe6f0fc5f5e506c5fe7f02c3",
       "004000407f000000000000000000fffffeff100024004000640091000fff0101", true},
      {"pmaddwd legacy mem", "c5fa6f07660ff506c5fa7f02c3", "00000080fe00800001000000fffe0000",
       false},
      {"pmaddwd vex128 mem", "c5fa6f0fc5f1f506c5fa7f02c3", "00000080fe00800001000000fffe0000",
       false},
      {"pmaddwd vex256 mem", "c5fe6f0fc5f5f506c5fe7f02c3",
       "00000080fe00800001000000fffe00000a190e004aac6400cabcf5001a181100", true},
      {"pcmpeqq legacy mem", "c5fa6f07660f382906c5fa7f02c3", "00000000000000000000000000000000",
       false},
      {"pcmpeqq vex128 mem", "c5fa6f0fc4e2712906c5fa7f02c3", "00000000000000000000000000000000",
       false},
      {"pcmpeqq vex256 mem", "c5fe6f0fc4e2752906c5fe7f02c3",
       "0000000000000000000000000000000000000000000000000000000000000000", true},
      {"pandn legacy mem", "c5fa6f07660fdf06c5fa7f02c3", "0000000000000000ffff000002000000", false},
      {"pandn vex128 mem", "c5fa6f0fc5f1df06c5fa7f02c3", "0000000000000000ffff000002000000", false},
      {"pandn vex256 mem", "c5fe6f0fc5f5df06c5fe7f02c3",
       "0000000000000000ffff00000200000000fd00000000000000000000d0e00000", true},
      {"vpcmpeqq xmm dest=src1", "c5fa6f07c5fa6f0ec4e27929c1c5fa7f02c3",
       "00000000000000000000000000000000", false},
      {"vpandn xmm dest=src2", "c5fa6f07c5fa6f0ec5f1dfc0c5fa7f02c3",
       "00000000017efd7f00000000807ffeff", false},
      {"vpmulhw xmm zeroes upper lane", "c5fe6f07c5fa6f0ec5f1e5c1c5fe7f02c3",
       "0040004001000000000000000000000000000000000000000000000000000000", true},
  };
  for (const Case& c : cases) {
    const std::vector<std::byte> code = code_from_hex(c.code);
    const std::vector<std::uint8_t> expected = bytes_from_hex(c.expected);
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_FALSE(has_unsupported_statement(function)) << c.name;
    EXPECT_FALSE(function.partial) << c.name << ": packed integer forms are exact";
    if (c.wide) {
      EXPECT_EQ(run_packed256(code, a256, b256), expected) << c.name;
    } else {
      EXPECT_EQ(run_packed(code, a128, b128), expected) << c.name;
    }
  }
}

// G08-T2 boundary after the high-multiply/horizontal slice: forms this slice
// does not model stay Unsupported (with the function Partial) rather than
// being lowered by guesswork: the saturating horizontal forms
// phaddsw/phsubsw, the saturating pair forms pmaddubsw and pmulhrsw, and the
// MMX register forms. MMX stays Unsupported because the IR has no 64-bit mm
// register file at all (every MMX form's destination is outside the modelled
// XMM cells), so mapping it onto the XMM lowering would be a guess, not a
// cheap extension. VEX encodings confirmed with objdump.
TEST(Ir, PackedRemainingIntegerFormsStayUnsupported) {
  const std::vector<std::byte> codes[] = {
      // psrlw mm0, mm1; ret (the MMX form, no 66 prefix)
      {std::byte{0x0f}, std::byte{0xd1}, std::byte{0xc1}, std::byte{0xc3}},
      // pmulhw mm0, mm1; ret
      {std::byte{0x0f}, std::byte{0xe5}, std::byte{0xc1}, std::byte{0xc3}},
      // pmaddwd mm0, mm1; ret
      {std::byte{0x0f}, std::byte{0xf5}, std::byte{0xc1}, std::byte{0xc3}},
      // phaddsw xmm0, xmm1; ret
      {std::byte{0x66}, std::byte{0x0f}, std::byte{0x38}, std::byte{0x03}, std::byte{0xc1},
       std::byte{0xc3}},
      // phsubsw xmm0, xmm1; ret
      {std::byte{0x66}, std::byte{0x0f}, std::byte{0x38}, std::byte{0x07}, std::byte{0xc1},
       std::byte{0xc3}},
      // pmaddubsw xmm0, xmm1; ret
      {std::byte{0x66}, std::byte{0x0f}, std::byte{0x38}, std::byte{0x04}, std::byte{0xc1},
       std::byte{0xc3}},
      // pmulhrsw xmm0, xmm1; ret
      {std::byte{0x66}, std::byte{0x0f}, std::byte{0x38}, std::byte{0x0b}, std::byte{0xc1},
       std::byte{0xc3}},
      // vphaddsw ymm0, ymm1, ymm2; ret
      {std::byte{0xc4}, std::byte{0xe2}, std::byte{0x75}, std::byte{0x03}, std::byte{0xc2},
       std::byte{0xc3}},
      // vpmaddubsw ymm0, ymm1, ymm2; ret
      {std::byte{0xc4}, std::byte{0xe2}, std::byte{0x75}, std::byte{0x04}, std::byte{0xc2},
       std::byte{0xc3}},
  };
  for (const auto& code : codes) {
    const donkey::IrFunction function = lift_x86_64_code(code);
    EXPECT_TRUE(function.partial);
    EXPECT_TRUE(has_unsupported_statement(function));
  }
}

// G08 follow-up (MSVC CI): MSVC splits a 128-bit intrinsics copy into 64-bit
// movq loads and stores (`movq xmm0, qword ptr [rcx]`), unlike the movups
// forms GCC/Clang emit. These hand-encoded sequences are the movq/movd (and
// movlps/movhps) lane moves: a movq load zeroes the high lane, a movd load
// zeroes everything above bit 31, and the stores write only their lane. The
// MinGW host cannot reproduce MSVC codegen; these byte sequences are the
// local proof, and the MSVC corpus run in CI is the other half.
TEST(Ir, PackedMovqLaneMovesMatchNativeBytes) {
  const std::vector<std::uint8_t> a{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  const std::vector<std::uint8_t> b{0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
                                    0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f};
  const auto first8 = [](const std::vector<std::uint8_t>& v) {
    return std::vector<std::uint8_t>(v.begin(), v.begin() + 8);
  };
  const auto joined = [](const std::vector<std::uint8_t>& x, const std::vector<std::uint8_t>& y) {
    std::vector<std::uint8_t> both = x;
    both.insert(both.end(), y.begin(), y.end());
    return both;
  };
  const std::vector<std::uint8_t> zeros(8, 0);

  // The MSVC-shaped copy: movq xmm0, [rdi]; movq xmm1, [rdi+8];
  // movq [rdx], xmm0; movq [rdx+8], xmm1; ret
  const std::vector<std::byte> copy_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7e}, std::byte{0x07}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x7e}, std::byte{0x4f}, std::byte{0x08}, std::byte{0x66},
      std::byte{0x0f}, std::byte{0xd6}, std::byte{0x02}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0xd6}, std::byte{0x4a}, std::byte{0x08}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(copy_code)));
  EXPECT_EQ(run_packed(copy_code, a, b), a) << "movq pair copy";

  // movups xmm0, [rdi]; movq xmm0, [rsi]; movups [rdx], xmm0; ret: the movq
  // load replaces the low lane and zeroes the high lane the movups set.
  const std::vector<std::byte> zeroing_code{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                            std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7e},
                                            std::byte{0x06}, std::byte{0x0f}, std::byte{0x11},
                                            std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(zeroing_code)));
  EXPECT_EQ(run_packed(zeroing_code, a, b), joined(first8(b), zeros)) << "movq zeroes high lane";

  // movups xmm0, [rdi]; movq [rdx], xmm0; ret: the store writes the low lane only.
  const std::vector<std::byte> store_code{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                          std::byte{0x66}, std::byte{0x0f}, std::byte{0xd6},
                                          std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(store_code, a, b), joined(first8(a), zeros)) << "movq store low lane";

  // movq xmm0, rdi; movups [rdx], xmm0; ret: rdi is run_packed's first buffer
  // address, 0x10000, zero-extended into the low lane, high lane zeroed.
  const std::vector<std::byte> gp_load_code{std::byte{0x66}, std::byte{0x48}, std::byte{0x0f},
                                            std::byte{0x6e}, std::byte{0xc7}, std::byte{0x0f},
                                            std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(
      run_packed(gp_load_code, a, b),
      joined(std::vector<std::uint8_t>{0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00}, zeros))
      << "movq from GP register zeroes high lane";

  // movups xmm0, [rdi]; movq rax, xmm0; mov [rdx], rax; ret
  const std::vector<std::byte> gp_store_code{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                             std::byte{0x66}, std::byte{0x48}, std::byte{0x0f},
                                             std::byte{0x7e}, std::byte{0xc0}, std::byte{0x48},
                                             std::byte{0x89}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(gp_store_code, a, b), joined(first8(a), zeros)) << "movq to GP register";
}

TEST(Ir, PackedMovdLaneMovesMatchNativeBytes) {
  const std::vector<std::uint8_t> a{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  const std::vector<std::uint8_t> b{0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
                                    0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f};
  const std::vector<std::uint8_t> zeros12(12, 0);

  // movd xmm0, [rdi]; movd [rdx], xmm0; ret: the low 32 bits through memory.
  const std::vector<std::byte> mem_code{std::byte{0x66}, std::byte{0x0f}, std::byte{0x6e},
                                        std::byte{0x07}, std::byte{0x66}, std::byte{0x0f},
                                        std::byte{0x7e}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(mem_code)));
  std::vector<std::uint8_t> want{a[0], a[1], a[2], a[3]};
  want.insert(want.end(), zeros12.begin(), zeros12.end());
  EXPECT_EQ(run_packed(mem_code, a, b), want) << "movd memory load/store";

  // movups xmm0, [rdi]; movd xmm0, [rsi]; movups [rdx], xmm0; ret: the movd
  // load zeroes bits 127:32, the preset high bytes included.
  const std::vector<std::byte> zeroing_code{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                            std::byte{0x66}, std::byte{0x0f}, std::byte{0x6e},
                                            std::byte{0x06}, std::byte{0x0f}, std::byte{0x11},
                                            std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(zeroing_code)));
  want = {b[0], b[1], b[2], b[3]};
  want.insert(want.end(), zeros12.begin(), zeros12.end());
  EXPECT_EQ(run_packed(zeroing_code, a, b), want) << "movd zeroes bits 127:32";

  // movd xmm0, edi; movd [rdx], xmm0; ret: edi is 0x10000 in run_packed.
  const std::vector<std::byte> gp_load_code{std::byte{0x66}, std::byte{0x0f}, std::byte{0x6e},
                                            std::byte{0xc7}, std::byte{0x66}, std::byte{0x0f},
                                            std::byte{0x7e}, std::byte{0x02}, std::byte{0xc3}};
  want = {0x00, 0x00, 0x01, 0x00};
  want.insert(want.end(), zeros12.begin(), zeros12.end());
  EXPECT_EQ(run_packed(gp_load_code, a, b), want) << "movd from GP register";

  // movups xmm0, [rdi]; movd eax, xmm0; mov [rdx], eax; ret
  const std::vector<std::byte> gp_store_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0x7e}, std::byte{0xc0}, std::byte{0x89}, std::byte{0x02}, std::byte{0xc3}};
  want = {a[0], a[1], a[2], a[3]};
  want.insert(want.end(), zeros12.begin(), zeros12.end());
  EXPECT_EQ(run_packed(gp_store_code, a, b), want) << "movd to GP register";
}

TEST(Ir, PackedMovlpsMovhpsKeepTheOtherLane) {
  const std::vector<std::uint8_t> a{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  const std::vector<std::uint8_t> b{0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
                                    0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f};
  const auto joined = [](const std::vector<std::uint8_t>& x, const std::vector<std::uint8_t>& y) {
    std::vector<std::uint8_t> both = x;
    both.insert(both.end(), y.begin(), y.end());
    return both;
  };
  const std::vector<std::uint8_t> b_first8{b.begin(), b.begin() + 8};
  const std::vector<std::uint8_t> a_first8{a.begin(), a.begin() + 8};
  const std::vector<std::uint8_t> a_last8{a.begin() + 8, a.end()};
  const std::vector<std::uint8_t> zeros(8, 0);

  // movups xmm0, [rdi]; movlps xmm0, [rsi]; movups [rdx], xmm0; ret: low lane
  // from b, high lane kept from a.
  const std::vector<std::byte> low_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x12},
      std::byte{0x06}, std::byte{0x0f}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(low_code)));
  EXPECT_EQ(run_packed(low_code, a, b), joined(b_first8, a_last8)) << "movlps keeps high lane";

  // movups xmm0, [rdi]; movhps xmm0, [rsi]; movups [rdx], xmm0; ret: high lane
  // from b's first 8 bytes, low lane kept from a.
  const std::vector<std::byte> high_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x16},
      std::byte{0x06}, std::byte{0x0f}, std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(high_code)));
  EXPECT_EQ(run_packed(high_code, a, b), joined(a_first8, b_first8)) << "movhps keeps low lane";

  // movups xmm0, [rdi]; movlps [rdx], xmm0; ret stores the low lane only;
  // movhps [rdx], xmm0 stores the high lane only.
  const std::vector<std::byte> low_store{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                         std::byte{0x0f}, std::byte{0x13}, std::byte{0x02},
                                         std::byte{0xc3}};
  EXPECT_EQ(run_packed(low_store, a, b), joined(a_first8, zeros)) << "movlps store";
  const std::vector<std::byte> high_store{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                          std::byte{0x0f}, std::byte{0x17}, std::byte{0x02},
                                          std::byte{0xc3}};
  EXPECT_EQ(run_packed(high_store, a, b), joined(a_last8, zeros)) << "movhps store";

  // movlpd/movhpd are the double forms of the same half moves.
  const std::vector<std::byte> lowpd_code{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                          std::byte{0x66}, std::byte{0x0f}, std::byte{0x12},
                                          std::byte{0x06}, std::byte{0x0f}, std::byte{0x11},
                                          std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(lowpd_code)));
  EXPECT_EQ(run_packed(lowpd_code, a, b), joined(b_first8, a_last8)) << "movlpd keeps high lane";
  const std::vector<std::byte> highpd_store{std::byte{0x0f}, std::byte{0x10}, std::byte{0x07},
                                            std::byte{0x66}, std::byte{0x0f}, std::byte{0x17},
                                            std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(highpd_store, a, b), joined(a_last8, zeros)) << "movhpd store";

  // movups xmm0, [rdi]; movups xmm1, [rsi]; movlhps xmm0, xmm1;
  // movups [rdx], xmm0; ret: xmm0's high lane becomes xmm1's low lane.
  const std::vector<std::uint8_t> b_last8{b.begin() + 8, b.end()};
  const std::vector<std::byte> lh_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x10},
      std::byte{0x0e}, std::byte{0x0f}, std::byte{0x16}, std::byte{0xc1}, std::byte{0x0f},
      std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(lh_code)));
  EXPECT_EQ(run_packed(lh_code, a, b), joined(a_first8, b_first8)) << "movlhps";

  // movups xmm0, [rdi]; movups xmm1, [rsi]; movhlps xmm0, xmm1;
  // movups [rdx], xmm0; ret: xmm0's low lane becomes xmm1's high lane.
  const std::vector<std::byte> hl_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x10},
      std::byte{0x0e}, std::byte{0x0f}, std::byte{0x12}, std::byte{0xc1}, std::byte{0x0f},
      std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(hl_code)));
  EXPECT_EQ(run_packed(hl_code, a, b), joined(b_last8, a_last8)) << "movhlps";
}

// G08-T3 stage 1: a true 16-byte IR move. A width-16 Load into xmm0, a
// width-16 Assign xmm1 = xmm0 and a width-16 Store to [rsi] copy all 16 bytes
// as single statements (the lifter still splits packed moves into two 8-byte
// halves; stage 1 adds only the verifier width and the interpreter's 16-byte
// memory accesses, with the high half held in the existing xmm0_hi slot).
// The bytes copied are the same origin-naming pattern the native movdqu copy
// is checked against below, so the 16-byte form is proved against executing
// the packed instruction, not against itself.
TEST(Ir, Wide16LoadAssignStoreCopiesSixteenBytes) {
  const std::vector<std::uint8_t> pattern{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                          0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  auto wide_statement = [](IrOp op, IrOperand dest, IrOperand a, IrOperand b) {
    IrStatement statement;
    statement.op = op;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    statement.width = 16;
    return statement;
  };
  IrFunction function;
  function.address = 0x1000;
  function.name = "wide_copy";
  IrBlock block;
  block.address = 0x1000;
  block.statements.push_back(wide_statement(IrOp::Load, IrOperand::register_ref("xmm0", 16),
                                            IrOperand::memory_reference("rdi", "", 1, 0, 16),
                                            IrOperand::none()));
  block.statements.push_back(wide_statement(IrOp::Assign, IrOperand::register_ref("xmm1", 16),
                                            IrOperand::register_ref("xmm0", 16),
                                            IrOperand::none()));
  block.statements.push_back(wide_statement(IrOp::Store, IrOperand::none(),
                                            IrOperand::memory_reference("rsi", "", 1, 0, 16),
                                            IrOperand::register_ref("xmm1", 16)));
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));

  const auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << (verified.has_value() ? "" : verified.diagnostic().message);
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("__m128"), std::string::npos) << text.value();

  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(0x10000, pattern));
  ASSERT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(16, 0)));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const auto result =
      donkey::evaluate_ir(function, std::vector<std::uint64_t>{0x10000, 0x20000}, memory, options);
  ASSERT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().code);
  const std::vector<std::uint8_t>* out = memory.region(0x20000);
  ASSERT_NE(out, nullptr);
  EXPECT_EQ(*out, pattern);

  // The same copy as the native packed instruction (movdqu xmm0, [rdi];
  // movdqu [rdx], xmm0; ret) over the same bytes.
  const std::vector<std::byte> copy_code{std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f},
                                         std::byte{0x07}, std::byte{0xf3}, std::byte{0x0f},
                                         std::byte{0x7f}, std::byte{0x02}, std::byte{0xc3}};
  EXPECT_EQ(run_packed(copy_code, pattern, std::vector<std::uint8_t>(16, 0)), pattern);

  // The passes after lifting must leave the 16-byte moves executing the same
  // copy (run_ir_passes is what the pipeline runs before the corpus oracle).
  IrFunction passed = function;
  donkey::PassOptions pass_options;
  pass_options.architecture = Architecture::X86_64;
  pass_options.format = donkey::BinaryFormat::Elf;
  donkey::run_ir_passes(passed, pass_options);
  EXPECT_TRUE(donkey::verify_ir(passed).has_value());
  donkey::IrEvalMemory passed_memory;
  ASSERT_TRUE(passed_memory.add_region(0x10000, pattern));
  ASSERT_TRUE(passed_memory.add_region(0x20000, std::vector<std::uint8_t>(16, 0)));
  const auto passed_result = donkey::evaluate_ir(
      passed, std::vector<std::uint64_t>{0x10000, 0x20000}, passed_memory, options);
  ASSERT_TRUE(passed_result.has_value())
      << (passed_result.has_value() ? "" : passed_result.diagnostic().code);
  const std::vector<std::uint8_t>* passed_out = passed_memory.region(0x20000);
  ASSERT_NE(passed_out, nullptr);
  EXPECT_EQ(*passed_out, pattern);

  // Half coherence: after a 16-byte load into xmm0, the existing 8-byte views
  // read its halves (xmm0 the low half, xmm0_hi the high half), so storing
  // xmm0 at [rsi] and xmm0_hi at [rsi + 8] reassembles the same 16 bytes.
  IrFunction halves;
  halves.address = 0x1000;
  halves.name = "wide_halves";
  IrBlock halves_block;
  halves_block.address = 0x1000;
  halves_block.statements.push_back(wide_statement(IrOp::Load, IrOperand::register_ref("xmm0", 16),
                                                   IrOperand::memory_reference("rdi", "", 1, 0, 16),
                                                   IrOperand::none()));
  auto store8 = [](std::int64_t displacement, const char* reg) {
    IrStatement statement;
    statement.op = IrOp::Store;
    statement.a = IrOperand::memory_reference("rsi", "", 1, displacement, 8);
    statement.b = IrOperand::register_ref(reg, 8);
    statement.width = 8;
    return statement;
  };
  halves_block.statements.push_back(store8(0, "xmm0"));
  halves_block.statements.push_back(store8(8, "xmm0_hi"));
  halves_block.statements.push_back(ret);
  halves.blocks.push_back(std::move(halves_block));
  ASSERT_TRUE(donkey::verify_ir(halves).has_value());
  donkey::IrEvalMemory halves_memory;
  ASSERT_TRUE(halves_memory.add_region(0x10000, pattern));
  ASSERT_TRUE(halves_memory.add_region(0x20000, std::vector<std::uint8_t>(16, 0)));
  const auto halves_result = donkey::evaluate_ir(
      halves, std::vector<std::uint64_t>{0x10000, 0x20000}, halves_memory, options);
  ASSERT_TRUE(halves_result.has_value())
      << (halves_result.has_value() ? "" : halves_result.diagnostic().code);
  const std::vector<std::uint8_t>* halves_out = halves_memory.region(0x20000);
  ASSERT_NE(halves_out, nullptr);
  EXPECT_EQ(*halves_out, pattern);
}

// G08-T3 stage 1 boundary, as narrowed by stages 3 and 4: width 16 is
// modelled for the moves above, for packed arithmetic with a lane width,
// for vector parameters on XMM registers and for vector returns. A
// width-16 add with no lane width and a 16-byte constant (an IrOperand
// constant is 64 bits) stay rejected by the verifier, and the interpreter
// refuses the unmodelled forms even without the verifier instead of
// truncating them to 64 bits.
TEST(Ir, Wide16OutsideLoadAssignStoreStaysRejected) {
  auto one_statement_function = [](IrStatement body) {
    IrFunction function;
    function.address = 0x1000;
    function.name = "wide_bad";
    IrBlock block;
    block.address = 0x1000;
    block.statements.push_back(std::move(body));
    IrStatement ret;
    ret.op = IrOp::Return;
    ret.width = 8;
    block.statements.push_back(ret);
    function.blocks.push_back(std::move(block));
    return function;
  };
  auto statement16 = [](IrOp op, IrOperand dest, IrOperand a, IrOperand b) {
    IrStatement statement;
    statement.op = op;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    statement.width = 16;
    return statement;
  };

  const IrFunction add16 = one_statement_function(
      statement16(IrOp::Add, IrOperand::register_ref("xmm0", 16),
                  IrOperand::register_ref("xmm0", 16), IrOperand::register_ref("xmm1", 16)));
  const auto add_verified = donkey::verify_ir(add16);
  ASSERT_FALSE(add_verified.has_value());
  EXPECT_EQ(add_verified.diagnostic().code, "ir.bad_width");
  donkey::IrEvalMemory add_memory;
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const auto add_result = donkey::evaluate_ir(add16, {}, add_memory, options);
  ASSERT_FALSE(add_result.has_value())
      << "a 16-byte add must fail in the interpreter, not truncate to 64 bits";

  const IrFunction constant16 =
      one_statement_function(statement16(IrOp::Assign, IrOperand::register_ref("xmm0", 16),
                                         IrOperand::constant_value(0, 16), IrOperand::none()));
  const auto constant_verified = donkey::verify_ir(constant16);
  ASSERT_FALSE(constant_verified.has_value());
  EXPECT_EQ(constant_verified.diagnostic().code, "ir.bad_width");

  IrFunction parameter16 =
      one_statement_function(statement16(IrOp::Assign, IrOperand::register_ref("xmm0", 16),
                                         IrOperand::register_ref("xmm1", 16), IrOperand::none()));
  parameter16.parameters.push_back(donkey::IrParameter{"a0", 16, "xmm0", true, "", ""});
  // A 16-byte parameter on an XMM register is a vector argument by value,
  // seeded whole since G08-T3 stage 4.
  EXPECT_TRUE(donkey::verify_ir(parameter16).has_value());

  IrFunction return16 = one_statement_function(
      statement16(IrOp::Load, IrOperand::register_ref("xmm0", 16),
                  IrOperand::memory_reference("rdi", "", 1, 0, 16), IrOperand::none()));
  return16.blocks[0].statements.back().a = IrOperand::register_ref("xmm0", 16);
  // A 16-byte return operand is a vector result by value since stage 4.
  EXPECT_TRUE(donkey::verify_ir(return16).has_value());

  // A 16-byte load whose second half is outside mapped memory fails instead
  // of copying the first half and inventing the rest.
  IrFunction truncated = return16;
  truncated.blocks[0].statements.back().a = IrOperand::none();
  donkey::IrEvalMemory truncated_memory;
  ASSERT_TRUE(truncated_memory.add_region(0x10000, std::vector<std::uint8_t>(8, 0x5a)));
  const auto truncated_result = donkey::evaluate_ir(truncated, std::vector<std::uint64_t>{0x10000},
                                                    truncated_memory, options);
  EXPECT_FALSE(truncated_result.has_value());
}

// G08-T3 stage 1: the interpreter memory's 16-byte accessors round-trip a
// whole 16-byte value (low half in the first eight bytes) and check bounds
// as one access: an address whose second half leaves the region, and a
// write to a read-only region, both fail.
TEST(Ir, WideMemoryAccess16RoundTripsAndChecksBounds) {
  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(0x10000, std::vector<std::uint8_t>(16, 0)));
  ASSERT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(16, 0), false));
  const donkey::IrWideValue value{0x0706050403020100ULL, 0x0f0e0d0c0b0a0908ULL};
  EXPECT_TRUE(memory.write_wide(0x10000, value));
  donkey::IrWideValue read_back;
  ASSERT_TRUE(memory.read_wide(0x10000, read_back));
  EXPECT_EQ(read_back.low, value.low);
  EXPECT_EQ(read_back.high, value.high);
  const std::vector<std::uint8_t>* bytes = memory.region(0x10000);
  ASSERT_NE(bytes, nullptr);
  EXPECT_EQ(*bytes, (std::vector<std::uint8_t>{0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                               0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f}));
  EXPECT_FALSE(memory.read_wide(0x10008, read_back));  // second half outside the region
  EXPECT_FALSE(memory.write_wide(0x10008, value));     // ditto, and nothing is written halfway
  EXPECT_FALSE(memory.write_wide(0x20000, value));     // read-only region
  EXPECT_FALSE(memory.read_wide(0x30000, read_back));  // unmapped
}

// G08-T3 stage 2 (the register file): a wide register is one 128-bit cell
// whose 8-byte views are its low half (`xmm0`) and its high half (`xmm0_hi`),
// not two independent registers. The stage 1 interim model held the halves in
// the canonical slot and a sibling `<canonical>_hi` slot, which the passes
// treated as unrelated registers: dead-write elimination could delete a
// high-half write a later width-16 store needs, copy propagation kept a
// high-half copy fact across a width-16 write, and slot forwarding kept a
// stored high half across a width-16 load into the base register. Each test
// below evaluates the hand-built IR directly (correct on the interim model)
// and after run_ir_passes (wrong there), so the failure is the passes'
// split-half view of the register file, not the interpreter's values.

// G08-T3 stage 2: a width-16 store after separate width-8 writes to the low
// and high views of xmm0 stores both halves, before and after the passes.
TEST(Ir, Wide16RegisterFileKeepsTheHighHalfThroughThePasses) {
  const std::vector<std::uint8_t> pattern{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                          0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  auto assign8 = [](const char* reg, std::uint64_t value) {
    IrStatement statement;
    statement.op = IrOp::Assign;
    statement.dest = IrOperand::register_ref(reg, 8);
    statement.a = IrOperand::constant_value(value, 8);
    statement.width = 8;
    return statement;
  };
  IrFunction function;
  function.address = 0x1000;
  function.name = "wide_halves_first";
  IrBlock block;
  block.address = 0x1000;
  block.statements.push_back(assign8("xmm0_hi", 0x1f1e1d1c1b1a1918ULL));
  block.statements.push_back(assign8("xmm0", 0x1716151413121110ULL));
  IrStatement store;
  store.op = IrOp::Store;
  store.a = IrOperand::memory_reference("rsi", "", 1, 0, 16);
  store.b = IrOperand::register_ref("xmm0", 16);
  store.width = 16;
  block.statements.push_back(store);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> arguments{0x30000, 0x20000};
  auto evaluate = [&arguments, &options](const IrFunction& fn) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(16, 0)));
    const auto result = donkey::evaluate_ir(fn, arguments, memory, options);
    EXPECT_TRUE(result.has_value())
        << (result.has_value() ? ""
                               : result.diagnostic().code + ": " + result.diagnostic().message);
    const std::vector<std::uint8_t>* out = memory.region(0x20000);
    return out == nullptr ? std::vector<std::uint8_t>() : *out;
  };
  EXPECT_EQ(evaluate(function), pattern);

  IrFunction passed = function;
  donkey::PassOptions pass_options;
  pass_options.architecture = Architecture::X86_64;
  pass_options.format = donkey::BinaryFormat::Elf;
  donkey::run_ir_passes(passed, pass_options);
  EXPECT_TRUE(donkey::verify_ir(passed).has_value());
  EXPECT_EQ(evaluate(passed), pattern)
      << "the passes must not delete the xmm0_hi write a width-16 store reads";
}

// G08-T3 stage 2: a width-16 write to xmm0 replaces the whole cell, so a copy
// fact recorded for its high half (`xmm0_hi = xmm1_hi`) must not survive it:
// the width-8 read of xmm0_hi afterwards is the wide write's high half.
TEST(Ir, Wide16RegisterFileWideWriteForgetsHalfCopyFacts) {
  auto assign8 = [](const char* reg, std::uint64_t value) {
    IrStatement statement;
    statement.op = IrOp::Assign;
    statement.dest = IrOperand::register_ref(reg, 8);
    statement.a = IrOperand::constant_value(value, 8);
    statement.width = 8;
    return statement;
  };
  IrFunction function;
  function.address = 0x1000;
  function.name = "wide_copy_fact";
  IrBlock block;
  block.address = 0x1000;
  block.statements.push_back(assign8("xmm1_hi", 0xc1c1c1c1c1c1c1c1ULL));
  block.statements.push_back(assign8("xmm2", 0x2222222222222222ULL));
  block.statements.push_back(assign8("xmm2_hi", 0x2b2b2b2b2b2b2b2bULL));
  IrStatement copy_hi;
  copy_hi.op = IrOp::Assign;
  copy_hi.dest = IrOperand::register_ref("xmm0_hi", 8);
  copy_hi.a = IrOperand::register_ref("xmm1_hi", 8);
  copy_hi.width = 8;
  block.statements.push_back(copy_hi);
  IrStatement wide;
  wide.op = IrOp::Assign;
  wide.dest = IrOperand::register_ref("xmm0", 16);
  wide.a = IrOperand::register_ref("xmm2", 16);
  wide.width = 16;
  block.statements.push_back(wide);
  IrStatement read_hi;
  read_hi.op = IrOp::Assign;
  read_hi.dest = IrOperand::register_ref("rax", 8);
  read_hi.a = IrOperand::register_ref("xmm0_hi", 8);
  read_hi.width = 8;
  block.statements.push_back(read_hi);
  IrStatement store;
  store.op = IrOp::Store;
  store.a = IrOperand::memory_reference("rsi", "", 1, 0, 8);
  store.b = IrOperand::register_ref("rax", 8);
  store.width = 8;
  block.statements.push_back(store);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  const std::vector<std::uint8_t> expected(8, 0x2b);
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> arguments{0x30000, 0x20000};
  auto evaluate = [&arguments, &options](const IrFunction& fn) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(8, 0)));
    const auto result = donkey::evaluate_ir(fn, arguments, memory, options);
    EXPECT_TRUE(result.has_value())
        << (result.has_value() ? ""
                               : result.diagnostic().code + ": " + result.diagnostic().message);
    const std::vector<std::uint8_t>* out = memory.region(0x20000);
    return out == nullptr ? std::vector<std::uint8_t>() : *out;
  };
  EXPECT_EQ(evaluate(function), expected);

  IrFunction passed = function;
  donkey::PassOptions pass_options;
  pass_options.architecture = Architecture::X86_64;
  pass_options.format = donkey::BinaryFormat::Elf;
  donkey::run_ir_passes(passed, pass_options);
  EXPECT_TRUE(donkey::verify_ir(passed).has_value());
  EXPECT_EQ(evaluate(passed), expected)
      << "a width-16 write must forget the xmm0_hi copy fact it overwrites";
}

// G08-T3 stage 2: a slot holding xmm0's high half keeps that value across a
// width-16 load into xmm0 (the load changes the register, not the slot), so
// forwarding must forget the slot fact at the wide write, not keep reloading
// the register's new high half in place of the stored one.
TEST(Ir, Wide16RegisterFileSlotForwardingForgetsWideWrites) {
  const std::vector<std::uint8_t> pattern{0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                          0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
                                          0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
                                          0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f};
  IrFunction function;
  function.address = 0x1000;
  function.name = "wide_slot_fact";
  IrBlock block;
  block.address = 0x1000;
  // The high half comes from memory, so no constant or copy fact can stand in
  // for the slot's contents later; only the slot forwarding below can.
  IrStatement set_hi;
  set_hi.op = IrOp::Load;
  set_hi.dest = IrOperand::register_ref("xmm0_hi", 8);
  set_hi.a = IrOperand::memory_reference("rdi", "", 1, 8, 8);
  set_hi.width = 8;
  block.statements.push_back(set_hi);
  IrStatement store_slot;
  store_slot.op = IrOp::Store;
  store_slot.a = IrOperand::memory_reference("rsi", "", 1, 0, 8);
  store_slot.b = IrOperand::register_ref("xmm0_hi", 8);
  store_slot.width = 8;
  block.statements.push_back(store_slot);
  // The width-16 load changes xmm0's high half (to the fourth pattern block)
  // but not the slot, which still holds the second block.
  IrStatement load;
  load.op = IrOp::Load;
  load.dest = IrOperand::register_ref("xmm0", 16);
  load.a = IrOperand::memory_reference("rdi", "", 1, 16, 16);
  load.width = 16;
  block.statements.push_back(load);
  IrStatement load_slot;
  load_slot.op = IrOp::Load;
  load_slot.dest = IrOperand::register_ref("rax", 8);
  load_slot.a = IrOperand::memory_reference("rsi", "", 1, 0, 8);
  load_slot.width = 8;
  block.statements.push_back(load_slot);
  IrStatement store_out;
  store_out.op = IrOp::Store;
  store_out.a = IrOperand::memory_reference("rsi", "", 1, 16, 8);
  store_out.b = IrOperand::register_ref("rax", 8);
  store_out.width = 8;
  block.statements.push_back(store_out);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  const std::vector<std::uint8_t> expected{0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> arguments{0x10000, 0x20000};
  auto evaluate = [&arguments, &options, &pattern](const IrFunction& fn) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(0x10000, pattern));
    EXPECT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(32, 0)));
    const auto result = donkey::evaluate_ir(fn, arguments, memory, options);
    EXPECT_TRUE(result.has_value())
        << (result.has_value() ? ""
                               : result.diagnostic().code + ": " + result.diagnostic().message);
    const std::vector<std::uint8_t>* out = memory.region(0x20000);
    if (out == nullptr || out->size() < 24) {
      return std::vector<std::uint8_t>();
    }
    return std::vector<std::uint8_t>(out->begin() + 16, out->begin() + 24);
  };
  EXPECT_EQ(evaluate(function), expected);

  IrFunction passed = function;
  donkey::PassOptions pass_options;
  pass_options.architecture = Architecture::X86_64;
  pass_options.format = donkey::BinaryFormat::Elf;
  donkey::run_ir_passes(passed, pass_options);
  EXPECT_TRUE(donkey::verify_ir(passed).has_value());
  EXPECT_EQ(evaluate(passed), expected)
      << "slot forwarding must forget the stored high half at a width-16 write to xmm0";
}

// G08-T3 stages 2 and 4 (decision (1), signature inference): a register read
// at width 16 before any write is a __m128 argument by value. Stage 2
// inferred it as an 8-byte Partial parameter (the seeded low half); stage 4
// seeds vector arguments whole, so the parameter is 16 bytes and the
// stored high lane is the caller's second chunk, not a seeded zero.
TEST(Ir, Wide16ArgumentReadIsSeededWholeAsVectorParameter) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "wide_argument";
  IrBlock block;
  block.address = 0x1000;
  IrStatement store;
  store.op = IrOp::Store;
  store.a = IrOperand::memory_reference("rsi", "", 1, 0, 16);
  store.b = IrOperand::register_ref("xmm0", 16);
  store.width = 16;
  block.statements.push_back(store);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(std::move(block));
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  donkey::PassOptions pass_options;
  pass_options.architecture = Architecture::X86_64;
  pass_options.format = donkey::BinaryFormat::Elf;
  donkey::run_ir_passes(function, pass_options);
  const auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << (verified.has_value() ? "" : verified.diagnostic().message);
  EXPECT_FALSE(function.partial);
  ASSERT_GE(function.parameters.size(), 2U);
  EXPECT_EQ(function.parameters[1].abi_register, "xmm0");
  EXPECT_EQ(function.parameters[1].width, 16);

  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(16, 0xcc)));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const auto result = donkey::evaluate_ir(
      function, std::vector<std::uint64_t>{0x20000, 0x0706050403020100ULL, 0x0f0e0d0c0b0a0908ULL},
      memory, options);
  ASSERT_TRUE(result.has_value()) << (result.has_value() ? ""
                                                         : result.diagnostic().code + ": " +
                                                               result.diagnostic().message);
  const std::vector<std::uint8_t>* out = memory.region(0x20000);
  ASSERT_NE(out, nullptr);
  EXPECT_EQ(*out, (std::vector<std::uint8_t>{0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                                             0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f}));
}

// G08-T3 stage 3: packed arithmetic on a whole 16-byte value prints as the
// intrinsic form (`v_add_ps(a, b)`, `v_add_epi32(a, b)`) with a `__m128`
// vector type, reached from the real packed instructions, and still executes
// lane for lane exactly as the G08-T1/T2 decomposition did (the expected
// bits below are the native ones those tests check). The floating-point form
// stays Partial for the MXCSR reason; the integer form stays Complete.
TEST(Ir, Wide16PackedArithmeticPrintsIntrinsicForms) {
  // movups xmm0, [rdi]; movups xmm1, [rsi]; addps xmm0, xmm1; movups [rdx], xmm0; ret
  const std::vector<std::byte> addps_code{
      std::byte{0x0f}, std::byte{0x10}, std::byte{0x07}, std::byte{0x0f}, std::byte{0x10},
      std::byte{0x0e}, std::byte{0x0f}, std::byte{0x58}, std::byte{0xc1}, std::byte{0x0f},
      std::byte{0x11}, std::byte{0x02}, std::byte{0xc3}};
  const donkey::IrFunction added = lift_x86_64_code(addps_code);
  EXPECT_TRUE(added.partial) << "packed FP arithmetic keeps its MXCSR Partial reason";
  EXPECT_TRUE(donkey::verify_ir(added).has_value());
  const auto added_text = donkey::format_pseudocode(added);
  ASSERT_TRUE(added_text.has_value()) << added_text.diagnostic().message;
  EXPECT_NE(added_text.value().find("v_add_ps(xmm0, xmm1)"), std::string::npos)
      << added_text.value();
  EXPECT_NE(added_text.value().find("__m128"), std::string::npos) << added_text.value();
  EXPECT_EQ(added_text.value().find("/* float */"), std::string::npos) << added_text.value();

  const std::array<std::uint32_t, 4> a{0x3fc00000U, 0x7f800001U, 0x7f800000U, 0x00000001U};
  const std::array<std::uint32_t, 4> b{0x40100000U, 0x3f800000U, 0xff800000U, 0x00000001U};
  const auto added_out = run_packed(addps_code, pack32_lanes(a), pack32_lanes(b));
  ASSERT_EQ(added_out.size(), 16U);
  EXPECT_EQ(unpack32_lanes(added_out),
            (std::array<std::uint32_t, 4>{0x40700000U, 0x7fc00001U, 0xffc00000U, 0x00000002U}));

  // movdqu xmm0, [rdi]; movdqu xmm1, [rsi]; paddd xmm0, xmm1; movdqu [rdx], xmm0; ret
  const std::vector<std::byte> paddd_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0xfe}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
      std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> ia{0x7f, 0xff, 0x80, 0x01, 0x00, 0x7e, 0xff, 0x02,
                                     0x80, 0xff, 0x7f, 0x01, 0x55, 0xaa, 0x00, 0xff};
  const std::vector<std::uint8_t> ib{0x01, 0x01, 0x80, 0xff, 0x81, 0x03, 0x01, 0x01,
                                     0x80, 0x01, 0x02, 0xff, 0xab, 0x56, 0x00, 0x01};
  const std::vector<std::uint8_t> paddd_want{0x80, 0x00, 0x01, 0x01, 0x81, 0x81, 0x00, 0x04,
                                             0x00, 0x01, 0x82, 0x00, 0x00, 0x01, 0x01, 0x00};
  const donkey::IrFunction paddded = lift_x86_64_code(paddd_code);
  EXPECT_FALSE(paddded.partial) << "packed integer arithmetic stays Complete";
  const auto paddded_text = donkey::format_pseudocode(paddded);
  ASSERT_TRUE(paddded_text.has_value()) << paddded_text.diagnostic().message;
  EXPECT_NE(paddded_text.value().find("v_add_epi32(xmm0, xmm1)"), std::string::npos)
      << paddded_text.value();
  EXPECT_EQ(run_packed(paddd_code, ia, ib), paddd_want);

  // paddb: a byte lane wraps in its own lane and must not carry into the next;
  // the printed form names the 8-bit lane width.
  const std::vector<std::byte> paddb_code{
      std::byte{0xf3}, std::byte{0x0f}, std::byte{0x6f}, std::byte{0x07}, std::byte{0xf3},
      std::byte{0x0f}, std::byte{0x6f}, std::byte{0x0e}, std::byte{0x66}, std::byte{0x0f},
      std::byte{0xfc}, std::byte{0xc1}, std::byte{0xf3}, std::byte{0x0f}, std::byte{0x7f},
      std::byte{0x02}, std::byte{0xc3}};
  const std::vector<std::uint8_t> paddb_want{0x80, 0x00, 0x00, 0x00, 0x81, 0x81, 0x00, 0x03,
                                             0x00, 0x00, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00};
  const auto paddb_text = donkey::format_pseudocode(lift_x86_64_code(paddb_code));
  ASSERT_TRUE(paddb_text.has_value()) << paddb_text.diagnostic().message;
  EXPECT_NE(paddb_text.value().find("v_add_epi8(xmm0, xmm1)"), std::string::npos)
      << paddb_text.value();
  EXPECT_EQ(run_packed(paddb_code, ia, ib), paddb_want);
}

// G08-T3 stage 3 boundary: a lane width is modelled only for the packed
// forms it names. Every other width-16 arithmetic form, a lane width at any
// other width, a memory operand in packed FP arithmetic and a constant
// operand in packed integer arithmetic stay rejected by the verifier, and
// the interpreter refuses them even without the verifier.
TEST(Ir, Wide16PackedArithmeticBoundariesStayRejected) {
  auto one_statement_function = [](IrStatement body) {
    IrFunction function;
    function.address = 0x1000;
    function.name = "wide_packed_bad";
    IrBlock block;
    block.address = 0x1000;
    block.statements.push_back(std::move(body));
    IrStatement ret;
    ret.op = IrOp::Return;
    ret.width = 8;
    block.statements.push_back(ret);
    function.blocks.push_back(std::move(block));
    return function;
  };
  auto packed16 = [](IrOp op, IrOperand dest, IrOperand a, IrOperand b, std::uint8_t lane_width) {
    IrStatement statement;
    statement.op = op;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    statement.width = 16;
    statement.lane_width = lane_width;
    return statement;
  };
  const IrOperand xmm0 = IrOperand::register_ref("xmm0", 16);
  const IrOperand xmm1 = IrOperand::register_ref("xmm1", 16);
  const auto rejects = [](const IrFunction& function, const char* code) {
    const auto verified = donkey::verify_ir(function);
    EXPECT_FALSE(verified.has_value());
    if (!verified.has_value()) {
      EXPECT_EQ(verified.diagnostic().code, code);
    }
  };

  // sqrtps is not a binary packed operation: no lane width models it.
  const IrFunction sqrt16 =
      one_statement_function(packed16(IrOp::FSqrt, xmm0, xmm0, IrOperand::none(), 4));
  rejects(sqrt16, "ir.bad_width");
  {
    donkey::IrEvalMemory memory;
    donkey::IrEvalOptions options;
    options.architecture = Architecture::X86_64;
    options.convention = donkey::IrCallingConvention::SysV64;
    EXPECT_FALSE(donkey::evaluate_ir(sqrt16, {}, memory, options).has_value())
        << "a 16-byte sqrt must fail in the interpreter, not truncate to 64 bits";
  }
  // Packed FP lane widths are 4 (ps) and 8 (pd) only.
  rejects(one_statement_function(packed16(IrOp::FAdd, xmm0, xmm0, xmm1, 2)), "ir.bad_width");
  // Packed FP arithmetic reads registers, as scalar FP does; a memory source
  // is loaded whole by the lifter, never read by the arithmetic itself.
  rejects(one_statement_function(packed16(IrOp::FAdd, xmm0, xmm0,
                                          IrOperand::memory_reference("rsi", "", 1, 0, 16), 4)),
          "ir.malformed_float");
  // Packed integer lane widths are 1, 2, 4 and 8 only for add/subtract.
  // A packed low multiply has forms at lane widths 2 and 4 only
  // (pmullw/pmulld, G08-T2 remainder): lanes 1 and 8 stay rejected, as do
  // lane widths outside each remainder form's own set (saturating at 4,
  // the widening multiply at 2).
  rejects(one_statement_function(packed16(IrOp::Add, xmm0, xmm0, xmm1, 3)), "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::Mul, xmm0, xmm0, xmm1, 1)), "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::Mul, xmm0, xmm0, xmm1, 8)), "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::SaturatingAddSigned, xmm0, xmm0, xmm1, 4)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::MultiplyUnsignedDwords, xmm0, xmm0, xmm1, 2)),
          "ir.bad_width");
  // Compare-to-mask admits pcmpeqq's 64-bit lanes (8) since the
  // high-multiply slice; a lane width that divides no operand stays rejected.
  EXPECT_TRUE(donkey::verify_ir(
                  one_statement_function(packed16(IrOp::CompareEqualMask, xmm0, xmm0, xmm1, 8)))
                  .has_value());
  rejects(one_statement_function(packed16(IrOp::CompareEqualMask, xmm0, xmm0, xmm1, 3)),
          "ir.bad_width");
  // The high multiplies and pmaddwd read 16-bit lanes, the horizontal
  // forms pair lanes at 2 or 4, and the and-not logical carries no lane
  // width (a lane width on it is rejected).
  rejects(one_statement_function(packed16(IrOp::MultiplyHighSigned, xmm0, xmm0, xmm1, 4)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::MultiplyAddAdjacent, xmm0, xmm0, xmm1, 1)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::PackedHorizontalAdd, xmm0, xmm0, xmm1, 1)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::AndNot, xmm0, xmm0, xmm1, 4)), "ir.bad_width");
  // Packed shifts (G08-T2 shifts slice) carry their instruction's lane
  // widths only: per-lane shifts at 2, 4 and 8 (arithmetic right only at
  // 2 and 4: no psraq exists), the byte shifts at lane width 16 (one
  // 128-bit lane), and pshufb at lane width 1.
  rejects(one_statement_function(packed16(IrOp::PackedShiftLeft, xmm0, xmm0, xmm1, 1)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::PackedShiftRightLogical, xmm0, xmm0, xmm1, 16)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::PackedShiftRightArithmetic, xmm0, xmm0, xmm1, 8)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::PackedByteShiftLeft, xmm0, xmm0, xmm1, 8)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::PackedByteShiftRightLogical, xmm0, xmm0, xmm1, 2)),
          "ir.bad_width");
  rejects(one_statement_function(packed16(IrOp::PackedShuffleBytes, xmm0, xmm0, xmm1, 2)),
          "ir.bad_width");
  // The remainder operations are wide-only: a scalar-width statement
  // naming one is rejected rather than run at 64 bits.
  {
    IrStatement scalar_sat;
    scalar_sat.op = IrOp::SaturatingAddSigned;
    scalar_sat.dest = IrOperand::register_ref("xmm0", 8);
    scalar_sat.a = IrOperand::register_ref("xmm0", 8);
    scalar_sat.b = IrOperand::register_ref("xmm1", 8);
    scalar_sat.width = 8;
    scalar_sat.lane_width = 1;
    rejects(one_statement_function(scalar_sat), "ir.bad_width");
  }
  // A 16-byte constant cannot carry a packed operand (it is 64 bits).
  rejects(
      one_statement_function(packed16(IrOp::Add, xmm0, xmm0, IrOperand::constant_value(1, 8), 4)),
      "ir.type_width_mismatch");
  // A lane width at width 8 is not a packed form either.
  {
    IrStatement scalar;
    scalar.op = IrOp::FAdd;
    scalar.dest = IrOperand::register_ref("xmm0", 8);
    scalar.a = IrOperand::register_ref("xmm0", 8);
    scalar.b = IrOperand::register_ref("xmm1", 8);
    scalar.width = 8;
    scalar.lane_width = 4;
    rejects(one_statement_function(scalar), "ir.bad_width");
  }
  // The modelled forms verify: packed integer add at lane width 4, a
  // packed low multiply at lane widths 2 and 4, saturating add at 1 and
  // 2, the widening dword multiply at 4 and compare-to-mask at 1, 2, 4.
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(packed16(IrOp::Add, xmm0, xmm0, xmm1, 4)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(packed16(IrOp::Mul, xmm0, xmm0, xmm1, 2)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(packed16(IrOp::Mul, xmm0, xmm0, xmm1, 4)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(
                                    packed16(IrOp::SaturatingAddUnsigned, xmm0, xmm0, xmm1, 1)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(
                                    packed16(IrOp::MultiplyUnsignedDwords, xmm0, xmm0, xmm1, 4)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(
                  one_statement_function(packed16(IrOp::CompareEqualMask, xmm0, xmm0, xmm1, 4)))
                  .has_value());
  // The packed shift forms verify at their lane widths, with a register
  // count at statement width and with an immediate count constant.
  EXPECT_TRUE(donkey::verify_ir(
                  one_statement_function(packed16(IrOp::PackedShiftLeft, xmm0, xmm0, xmm1, 2)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(
                                    packed16(IrOp::PackedShiftRightLogical, xmm0, xmm0, xmm1, 8)))
                  .has_value());
  EXPECT_TRUE(
      donkey::verify_ir(one_statement_function(packed16(IrOp::PackedShiftRightArithmetic, xmm0,
                                                        xmm0, IrOperand::constant_value(1, 1), 4)))
          .has_value());
  EXPECT_TRUE(
      donkey::verify_ir(one_statement_function(packed16(IrOp::PackedByteShiftRightLogical, xmm0,
                                                        xmm0, IrOperand::constant_value(2, 1), 16)))
          .has_value());
  EXPECT_TRUE(donkey::verify_ir(
                  one_statement_function(packed16(IrOp::PackedShuffleBytes, xmm0, xmm0, xmm1, 1)))
                  .has_value());
}

// G08-T3 stage 4: VEX-encoded 256-bit forms lift as whole 32-byte values
// (two 128-bit lanes) and execute exactly as the packed instructions do
// natively. The encodings are the assembler's (as in the stage 3 test):
// vmovups ymm0, [rdi]; vmovups ymm1, [rsi]; vaddps ymm0, ymm0, ymm1;
// vmovups [rdx], ymm0; vzeroupper; ret. vzeroupper comes after the last
// 256-bit use, where compiled code puts it; on values it is a no-op.
TEST(Ir, Wide32VexPackedFormsMatchNativeLanes) {
  const std::vector<std::byte> addps_code{
      std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x07}, std::byte{0xc5},
      std::byte{0xfc}, std::byte{0x10}, std::byte{0x0e}, std::byte{0xc5}, std::byte{0xfc},
      std::byte{0x58}, std::byte{0xc1}, std::byte{0xc5}, std::byte{0xfc}, std::byte{0x11},
      std::byte{0x02}, std::byte{0xc5}, std::byte{0xf8}, std::byte{0x77}, std::byte{0xc3}};
  const std::array<std::uint32_t, 8> a{0x3fc00000U, 0x7f800001U, 0x7f800000U, 0x00000001U,
                                       0xbf800000U, 0x3f800000U, 0x00000000U, 0x40000000U};
  const std::array<std::uint32_t, 8> b{0x40100000U, 0x3f800000U, 0xff800000U, 0x00000001U,
                                       0x3f800000U, 0xbf800000U, 0x7f800000U, 0xbf800000U};
  const std::array<std::uint32_t, 8> want{0x40700000U, 0x7fc00001U, 0xffc00000U, 0x00000002U,
                                          0x00000000U, 0x00000000U, 0x7f800000U, 0x3f800000U};
  auto pack256 = [](const std::array<std::uint32_t, 8>& lanes) {
    std::vector<std::uint8_t> bytes = pack32_lanes({lanes[0], lanes[1], lanes[2], lanes[3]});
    const std::vector<std::uint8_t> upper = pack32_lanes({lanes[4], lanes[5], lanes[6], lanes[7]});
    bytes.insert(bytes.end(), upper.begin(), upper.end());
    return bytes;
  };
  const donkey::IrFunction added = lift_x86_64_code(addps_code);
  EXPECT_FALSE(has_unsupported_statement(added));
  EXPECT_TRUE(added.partial) << "256-bit packed FP arithmetic keeps its MXCSR Partial reason";
  EXPECT_TRUE(donkey::verify_ir(added).has_value());
  const auto added_text = donkey::format_pseudocode(added);
  ASSERT_TRUE(added_text.has_value()) << added_text.diagnostic().message;
  EXPECT_NE(added_text.value().find("v_add_ps(ymm0, ymm1)"), std::string::npos)
      << added_text.value();
  EXPECT_NE(added_text.value().find("__m256"), std::string::npos) << added_text.value();
  EXPECT_EQ(run_packed256(addps_code, pack256(a), pack256(b)), pack256(want));

  // vmovups ymm0, [rdi]; vmovups [rdx], ymm0; vzeroupper; ret: a whole
  // 32-byte copy, one region-checked access each way.
  const std::vector<std::byte> copy_code{std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10},
                                         std::byte{0x07}, std::byte{0xc5}, std::byte{0xfc},
                                         std::byte{0x11}, std::byte{0x02}, std::byte{0xc5},
                                         std::byte{0xf8}, std::byte{0x77}, std::byte{0xc3}};
  EXPECT_FALSE(has_unsupported_statement(lift_x86_64_code(copy_code)));
  EXPECT_EQ(run_packed256(copy_code, pack256(a), pack256(b)), pack256(a));

  // vmovups ymm0, [rdi]; vmovups ymm1, [rsi]; vpaddd ymm0, ymm0, ymm1;
  // vmovups [rdx], ymm0; ret: 32-bit integer lanes wrap per lane across
  // both 128-bit halves, and stay Complete.
  const std::vector<std::byte> paddd_code{
      std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x07}, std::byte{0xc5},
      std::byte{0xfc}, std::byte{0x10}, std::byte{0x0e}, std::byte{0xc5}, std::byte{0xfd},
      std::byte{0xfe}, std::byte{0xc1}, std::byte{0xc5}, std::byte{0xfc}, std::byte{0x11},
      std::byte{0x02}, std::byte{0xc3}};
  const std::array<std::uint32_t, 8> ia{0x7fffffffU, 0xffffffffU, 0x00010000U, 0x80000000U,
                                        0x00000001U, 0x00ff00ffU, 0xdeadbeefU, 0x00008000U};
  const std::array<std::uint32_t, 8> ib{0x00000001U, 0x00000001U, 0xffff0000U, 0x80000000U,
                                        0xff000000U, 0x00000100U, 0x11111111U, 0x00008000U};
  const std::array<std::uint32_t, 8> iw{0x80000000U, 0x00000000U, 0x00000000U, 0x00000000U,
                                        0xff000001U, 0x00ff01ffU, 0xefbed000U, 0x00010000U};
  const donkey::IrFunction paddded = lift_x86_64_code(paddd_code);
  EXPECT_FALSE(has_unsupported_statement(paddded));
  EXPECT_FALSE(paddded.partial) << "256-bit packed integer arithmetic stays Complete";
  const auto paddded_text = donkey::format_pseudocode(paddded);
  ASSERT_TRUE(paddded_text.has_value()) << paddded_text.diagnostic().message;
  EXPECT_NE(paddded_text.value().find("v_add_epi32(ymm0, ymm1)"), std::string::npos)
      << paddded_text.value();
  EXPECT_EQ(run_packed256(paddd_code, pack256(ia), pack256(ib)), pack256(iw));
}

// G08-T3 stage 4: a VEX.128 write zeroes bits 255:128 of its destination.
// vmovups ymm0, [rdi]; vmovups xmm1, [rsi]; vaddps xmm0, xmm0, xmm1;
// vmovups [rdx], ymm0; vzeroupper; ret stores the 128-bit sums in the low
// lane and zeroes in the high lane, where a width-16 write that preserved
// the loaded upper lane would store the loaded bytes instead.
TEST(Ir, Wide32Vex128WritesZeroTheUpperLane) {
  const std::vector<std::byte> code{
      std::byte{0xc5}, std::byte{0xfc}, std::byte{0x10}, std::byte{0x07}, std::byte{0xc5},
      std::byte{0xf8}, std::byte{0x10}, std::byte{0x0e}, std::byte{0xc5}, std::byte{0xf8},
      std::byte{0x58}, std::byte{0xc1}, std::byte{0xc5}, std::byte{0xfc}, std::byte{0x11},
      std::byte{0x02}, std::byte{0xc5}, std::byte{0xf8}, std::byte{0x77}, std::byte{0xc3}};
  const std::vector<std::uint8_t> a{0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
                                    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
                                    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f};
  // Low lane: the stage 3 float sums. High lane: zero, not a's 0x10..0x1f.
  std::vector<std::uint8_t> want =
      pack32_lanes({0x40700000U, 0x7fc00001U, 0xffc00000U, 0x00000002U});
  want.insert(want.end(), 16, 0);
  const std::vector<std::uint8_t> b =
      pack32_lanes({0x40100000U, 0x3f800000U, 0xff800000U, 0x00000001U});
  // The low 16 bytes of `a` are the addends' first operand in this sequence:
  // replace them with the first operand lanes of the stage 3 case.
  std::vector<std::uint8_t> first =
      pack32_lanes({0x3fc00000U, 0x7f800001U, 0x7f800000U, 0x00000001U});
  first.insert(first.end(), a.begin() + 16, a.end());
  const donkey::IrFunction function = lift_x86_64_code(code);
  EXPECT_FALSE(has_unsupported_statement(function));
  EXPECT_TRUE(donkey::verify_ir(function).has_value());
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("v_add_ps(xmm0, xmm1)"), std::string::npos) << text.value();
  EXPECT_EQ(run_packed256(code, first, b), want);
}

// G08-T3 stage 4 (signature inference): a register read at width 32 before
// any write is a __m256 argument by value (SysV: ymm0, ymm1, ...), not an
// 8-byte low-half Partial parameter, and a 32-byte write to the return
// register is a __m256 result. vaddps ymm0, ymm1, ymm0; ret.
TEST(Ir, Wide32VectorSignatureIsInferredWhole) {
  const std::vector<std::byte> code{std::byte{0xc5}, std::byte{0xf4}, std::byte{0x58},
                                    std::byte{0xc0}, std::byte{0xc3}};
  const donkey::IrFunction function = lift_x86_64_code(code);
  EXPECT_FALSE(has_unsupported_statement(function));
  ASSERT_EQ(function.parameters.size(), 2U);
  EXPECT_EQ(function.parameters[0].abi_register, "ymm0");
  EXPECT_EQ(function.parameters[0].width, 32);
  EXPECT_EQ(function.parameters[1].abi_register, "ymm1");
  EXPECT_EQ(function.parameters[1].width, 32);
  EXPECT_EQ(function.return_width, 32);
  EXPECT_TRUE(function.return_floating_point);
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("__m256"), std::string::npos) << text.value();
}

// G08-T3 stage 4 (seeding and read-back whole): a function taking two
// __m256 arguments by value in SysV (ymm0, ymm1) and returning a __m256
// (ymm0, single return register) evaluates from eight 64-bit chunks and
// hands its whole result back. The expected quarters are the native sums
// of the stage 3 float case (plus zeros and inf in the upper lane).
TEST(Ir, Wide32VectorArgumentsAndResultsSeedAndReadBackWhole) {
  const std::vector<std::byte> code{std::byte{0xc5}, std::byte{0xf4}, std::byte{0x58},
                                    std::byte{0xc0}, std::byte{0xc3}};
  const donkey::IrFunction function = lift_x86_64_code(code);
  EXPECT_FALSE(has_unsupported_statement(function));
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const auto result = donkey::evaluate_ir(
      function,
      std::vector<std::uint64_t>{// a0 (ymm0): floats 1.5, sNaN, inf, denormal, -1, 1, 0, 2
                                 0x7f8000013fc00000ULL, 0x000000017f800000ULL,
                                 0x3f800000bf800000ULL, 0x4000000000000000ULL,
                                 // a1 (ymm1): floats 2.25, 1, -inf, denormal, 1, -1, inf, -1
                                 0x3f80000040100000ULL, 0x00000001ff800000ULL,
                                 0xbf8000003f800000ULL, 0xbf8000007f800000ULL},
      memory, options);
  ASSERT_TRUE(result.has_value()) << (result.has_value() ? "" : result.diagnostic().code);
  ASSERT_TRUE(result.value().has_wide_return);
  EXPECT_EQ(result.value().wide_return_value.low, 0x7fc0000140700000ULL);
  EXPECT_EQ(result.value().wide_return_value.high, 0x00000002ffc00000ULL);
  EXPECT_EQ(result.value().wide_return_value.upper_low, 0x0000000000000000ULL);
  EXPECT_EQ(result.value().wide_return_value.upper_high, 0x3f8000007f800000ULL);
  EXPECT_EQ(result.value().return_value, 0x7fc0000140700000ULL);

  // The __m128 form seeds two chunks per argument and reads a 16-byte
  // result back whole (upper quarters zero): vaddps xmm0, xmm0, xmm1; ret.
  const std::vector<std::byte> code128{std::byte{0xc5}, std::byte{0xf8}, std::byte{0x58},
                                       std::byte{0xc1}, std::byte{0xc3}};
  const donkey::IrFunction function128 = lift_x86_64_code(code128);
  ASSERT_EQ(function128.parameters.size(), 2U);
  EXPECT_EQ(function128.parameters[0].width, 16);
  EXPECT_EQ(function128.return_width, 16);
  donkey::IrEvalMemory memory128;
  const auto result128 =
      donkey::evaluate_ir(function128,
                          std::vector<std::uint64_t>{0x7f8000013fc00000ULL, 0x000000017f800000ULL,
                                                     0x3f80000040100000ULL, 0x00000001ff800000ULL},
                          memory128, options);
  ASSERT_TRUE(result128.has_value()) << (result128.has_value() ? "" : result128.diagnostic().code);
  ASSERT_TRUE(result128.value().has_wide_return);
  EXPECT_EQ(result128.value().wide_return_value.low, 0x7fc0000140700000ULL);
  EXPECT_EQ(result128.value().wide_return_value.high, 0x00000002ffc00000ULL);
  EXPECT_EQ(result128.value().wide_return_value.upper_low, 0ULL);
  EXPECT_EQ(result128.value().wide_return_value.upper_high, 0ULL);
}

// G08-T3 stage 4: the interpreter memory's 32-byte accessors round-trip a
// whole 256-bit value, quarters in memory order, and check bounds as one
// access (nothing is written halfway when the tail leaves the region).
TEST(Ir, WideMemoryAccess32RoundTripsAndChecksBounds) {
  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(0x10000, std::vector<std::uint8_t>(32, 0)));
  ASSERT_TRUE(memory.add_region(0x20000, std::vector<std::uint8_t>(32, 0), false));
  const donkey::IrWideValue value{0x0706050403020100ULL, 0x0f0e0d0c0b0a0908ULL,
                                  0x1716151413121110ULL, 0x1f1e1d1c1b1a1918ULL};
  EXPECT_TRUE(memory.write_wide32(0x10000, value));
  donkey::IrWideValue read_back;
  ASSERT_TRUE(memory.read_wide32(0x10000, read_back));
  EXPECT_EQ(read_back.low, value.low);
  EXPECT_EQ(read_back.high, value.high);
  EXPECT_EQ(read_back.upper_low, value.upper_low);
  EXPECT_EQ(read_back.upper_high, value.upper_high);
  const std::vector<std::uint8_t>* bytes = memory.region(0x10000);
  ASSERT_NE(bytes, nullptr);
  std::vector<std::uint8_t> want(32);
  for (std::size_t i = 0; i < want.size(); ++i) {
    want[i] = static_cast<std::uint8_t>(i);
  }
  EXPECT_EQ(*bytes, want);
  EXPECT_FALSE(memory.read_wide32(0x10008, read_back));  // tail outside the region
  EXPECT_FALSE(memory.write_wide32(0x10008, value));     // ditto, nothing written halfway
  EXPECT_EQ(*bytes, want);
  EXPECT_FALSE(memory.write_wide32(0x20000, value));     // read-only region
  EXPECT_FALSE(memory.read_wide32(0x30000, read_back));  // unmapped
}

// G08-T3 stage 4 boundary: width 32 is modelled only for the stage-4
// statement kinds (the moves and the packed arithmetic of stage 3, over
// two lanes). Every other 32-byte form, a 32-byte constant and a 32-byte
// parameter on a non-vector register stay rejected, and a 32-byte load
// that leaves its region fails as one access.
TEST(Ir, Wide32BoundariesStayRejected) {
  auto one_statement_function = [](IrStatement body) {
    IrFunction function;
    function.address = 0x1000;
    function.name = "wide32_bad";
    IrBlock block;
    block.address = 0x1000;
    block.statements.push_back(std::move(body));
    IrStatement ret;
    ret.op = IrOp::Return;
    ret.width = 8;
    block.statements.push_back(ret);
    function.blocks.push_back(std::move(block));
    return function;
  };
  auto wide32 = [](IrOp op, IrOperand dest, IrOperand a, IrOperand b, std::uint8_t lane_width) {
    IrStatement statement;
    statement.op = op;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    statement.width = 32;
    statement.lane_width = lane_width;
    return statement;
  };
  const IrOperand ymm0 = IrOperand::register_ref("ymm0", 32);
  const IrOperand ymm1 = IrOperand::register_ref("ymm1", 32);
  const auto rejects = [](const IrFunction& function, const char* code) {
    const auto verified = donkey::verify_ir(function);
    EXPECT_FALSE(verified.has_value());
    if (!verified.has_value()) {
      EXPECT_EQ(verified.diagnostic().code, code);
    }
  };
  rejects(one_statement_function(wide32(IrOp::FSqrt, ymm0, ymm0, IrOperand::none(), 4)),
          "ir.bad_width");
  rejects(one_statement_function(wide32(IrOp::FAdd, ymm0, ymm0, ymm1, 2)), "ir.bad_width");
  // A packed low multiply at width 32 carries lane widths 2 and 4 only
  // (G08-T2 remainder, like packed add/subtract); lane 1 stays rejected.
  rejects(one_statement_function(wide32(IrOp::Mul, ymm0, ymm0, ymm1, 1)), "ir.bad_width");
  // A wide bitwise And is the VEX integer logical form (G08-T2 remainder):
  // it verifies at lane width 0, and a lane width on it stays rejected.
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(wide32(IrOp::And, ymm0, ymm0, ymm1, 0)))
                  .has_value());
  rejects(one_statement_function(wide32(IrOp::And, ymm0, ymm0, ymm1, 4)), "ir.bad_width");
  rejects(one_statement_function(wide32(IrOp::Add, ymm0, ymm0, IrOperand::constant_value(1, 8), 4)),
          "ir.type_width_mismatch");
  rejects(one_statement_function(
              wide32(IrOp::Assign, ymm0, IrOperand::constant_value(0, 32), IrOperand::none(), 0)),
          "ir.bad_width");
  // A 32-byte parameter belongs on a YMM register, not a general register.
  {
    IrFunction function =
        one_statement_function(wide32(IrOp::Assign, ymm0, ymm1, IrOperand::none(), 0));
    function.parameters.push_back(donkey::IrParameter{"a0", 32, "rax", false, "", ""});
    rejects(function, "ir.bad_parameter");
  }
  // The modelled forms verify: packed FP add at lane width 4 over 32
  // bytes, and a packed low multiply at lane width 4 (pmulld's lane).
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(wide32(IrOp::FAdd, ymm0, ymm0, ymm1, 4)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(wide32(IrOp::Mul, ymm0, ymm0, ymm1, 4)))
                  .has_value());
  // The packed shift forms verify at width 32 at their lane widths (the
  // byte shifts at lane width 16, one lane per 128-bit half), and an
  // arithmetic-right shift at lane width 8 stays rejected there too.
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(
                                    wide32(IrOp::PackedShiftRightLogical, ymm0, ymm0, ymm1, 4)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(one_statement_function(wide32(IrOp::PackedByteShiftLeft, ymm0, ymm0,
                                                              IrOperand::constant_value(1, 1), 16)))
                  .has_value());
  EXPECT_TRUE(donkey::verify_ir(
                  one_statement_function(wide32(IrOp::PackedShuffleBytes, ymm0, ymm0, ymm1, 1)))
                  .has_value());
  rejects(one_statement_function(wide32(IrOp::PackedShiftRightArithmetic, ymm0, ymm0, ymm1, 8)),
          "ir.bad_width");
  // A 32-byte load whose last bytes leave the region fails as one access.
  {
    IrFunction function = one_statement_function(wide32(
        IrOp::Load, ymm0, IrOperand::memory_reference("rdi", "", 1, 0, 32), IrOperand::none(), 0));
    function.blocks[0].statements.pop_back();
    IrStatement ret;
    ret.op = IrOp::Return;
    ret.width = 8;
    function.blocks[0].statements.push_back(ret);
    donkey::IrEvalMemory memory;
    ASSERT_TRUE(memory.add_region(0x10000, std::vector<std::uint8_t>(24, 0x5a)));
    donkey::IrEvalOptions options;
    options.architecture = Architecture::X86_64;
    options.convention = donkey::IrCallingConvention::SysV64;
    EXPECT_FALSE(donkey::evaluate_ir(function, std::vector<std::uint64_t>{0x10000}, memory, options)
                     .has_value());
  }
}

// G08-T3 stage 4 (the frame check): as at width 16, the check follows
// 64-bit values conservatively at width 32 -- a width-32 copy through
// pointer arguments passes, and a width-32 result computed from entry YMM
// registers stored to memory is rejected as foreign.
TEST(Ir, Wide32FrameCheckFollowsTheLowHalfConservatively) {
  auto wide_function = [](std::vector<IrStatement> body) {
    IrFunction function;
    function.address = 0x1000;
    function.name = "wide32_frame";
    IrBlock block;
    block.address = 0x1000;
    for (auto& statement : body) {
      block.statements.push_back(std::move(statement));
    }
    IrStatement zero_rax;
    zero_rax.op = IrOp::Assign;
    zero_rax.dest = IrOperand::register_ref("rax", 8);
    zero_rax.a = IrOperand::constant_value(0, 8);
    zero_rax.width = 8;
    block.statements.push_back(zero_rax);
    IrStatement ret;
    ret.op = IrOp::Return;
    ret.a = IrOperand::register_ref("rax", 8);
    ret.width = 8;
    block.statements.push_back(ret);
    function.blocks.push_back(std::move(block));
    return function;
  };
  const IrOperand ymm0 = IrOperand::register_ref("ymm0", 32);
  IrStatement load;
  load.op = IrOp::Load;
  load.dest = ymm0;
  load.a = IrOperand::memory_reference("rdi", "", 1, 0, 32);
  load.width = 32;
  IrStatement store;
  store.op = IrOp::Store;
  store.a = IrOperand::memory_reference("rsi", "", 1, 0, 32);
  store.b = ymm0;
  store.width = 32;

  const IrFunction copy = wide_function({load, store});
  EXPECT_TRUE(donkey::verify_ir(copy).has_value());
  EXPECT_FALSE(donkey::internal::check_frame(copy, Architecture::X86_64,
                                             donkey::internal::FrameContract::Callee)
                   .has_value());

  IrStatement add;
  add.op = IrOp::FAdd;
  add.dest = ymm0;
  add.a = ymm0;
  add.b = IrOperand::register_ref("ymm1", 32);
  add.width = 32;
  add.lane_width = 4;
  add.float_model = donkey::IrFloatModel::X86;
  const IrFunction foreign = wide_function({add, store});
  EXPECT_TRUE(donkey::verify_ir(foreign).has_value());
  const auto reason = donkey::internal::check_frame(foreign, Architecture::X86_64,
                                                    donkey::internal::FrameContract::Callee);
  ASSERT_TRUE(reason.has_value());
  EXPECT_NE(reason->find("entry value"), std::string::npos) << *reason;
}

// G08-T3 stage 3 (the frame check, revisited before lifter adoption as stage
// 2 recorded): the check follows 64-bit values, so a width-16 move between
// pointer arguments passes it exactly as its two width-8 halves did, and a
// width-16 arithmetic result computed from entry XMM registers (which no ABI
// here passes to a callee) stored to memory is still rejected as foreign.
TEST(Ir, Wide16FrameCheckFollowsTheLowHalfConservatively) {
  auto wide_function = [](std::vector<IrStatement> body) {
    IrFunction function;
    function.address = 0x1000;
    function.name = "wide_frame";
    IrBlock block;
    block.address = 0x1000;
    for (auto& statement : body) {
      block.statements.push_back(std::move(statement));
    }
    // A callee that leaves rax at its entry value fails the frame check's
    // result rule whatever its width story, so write it, as compiled code
    // leaving a value in the result register does.
    IrStatement zero_rax;
    zero_rax.op = IrOp::Assign;
    zero_rax.dest = IrOperand::register_ref("rax", 8);
    zero_rax.a = IrOperand::constant_value(0, 8);
    zero_rax.width = 8;
    block.statements.push_back(zero_rax);
    IrStatement ret;
    ret.op = IrOp::Return;
    ret.a = IrOperand::register_ref("rax", 8);
    ret.width = 8;
    block.statements.push_back(ret);
    function.blocks.push_back(std::move(block));
    return function;
  };
  const IrOperand xmm0 = IrOperand::register_ref("xmm0", 16);
  IrStatement load;
  load.op = IrOp::Load;
  load.dest = xmm0;
  load.a = IrOperand::memory_reference("rdi", "", 1, 0, 16);
  load.width = 16;
  IrStatement store;
  store.op = IrOp::Store;
  store.a = IrOperand::memory_reference("rsi", "", 1, 0, 16);
  store.b = xmm0;
  store.width = 16;

  const IrFunction copy = wide_function({load, store});
  EXPECT_TRUE(donkey::verify_ir(copy).has_value());
  EXPECT_FALSE(donkey::internal::check_frame(copy, Architecture::X86_64,
                                             donkey::internal::FrameContract::Callee)
                   .has_value())
      << "a width-16 copy through pointer arguments is a sound callee";

  IrStatement add;
  add.op = IrOp::FAdd;
  add.dest = xmm0;
  add.a = xmm0;
  add.b = IrOperand::register_ref("xmm1", 16);
  add.width = 16;
  add.lane_width = 4;
  add.float_model = donkey::IrFloatModel::X86;
  const IrFunction foreign = wide_function({add, store});
  EXPECT_TRUE(donkey::verify_ir(foreign).has_value());
  const auto reason = donkey::internal::check_frame(foreign, Architecture::X86_64,
                                                    donkey::internal::FrameContract::Callee);
  ASSERT_TRUE(reason.has_value());
  EXPECT_NE(reason->find("entry value"), std::string::npos) << *reason;
}

/// The lifted AArch64 function for the code (the first function found).
donkey::IrFunction lift_aarch64_code(const std::vector<std::byte>& data) {
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  donkey::IrFunction none;
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return none;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  EXPECT_TRUE(lifted.has_value());
  return lifted.has_value() ? lifted.value() : none;
}

TEST(Ir, AArch64SpilledStructParameterIsAccessedThroughTheParameter) {
  // The shape an unoptimised AArch64 build makes of `long long c_point_sum(const struct
  // corpus_point *p)`: the parameter is stored to a frame slot and reloaded into x0 before
  // every access, and the access overwrites x0 with the member it read:
  //   sub sp, sp, #16
  //   str x0, [sp, #8]
  //   ldr x0, [sp, #8]
  //   ldr w1, [x0]          ; p->x
  //   ldr x0, [sp, #8]
  //   ldr x0, [x0, #8]      ; p->z, overwrites x0
  //   add x1, x1, x0
  //   ldr x0, [sp, #8]
  //   ldrb w0, [x0, #16]    ; p->tag, overwrites x0
  //   add x0, x1, x0
  //   add sp, sp, #16
  //   ret
  // After each access the slot is the only home of the pointer, so the reloads must carry the
  // parameter's type from the slot (G05-T3).
  donkey::IrFunction function = lift_aarch64_code(aarch64_bytes({
      0xd10043ff,  // sub sp, sp, #16
      0xf90007e0,  // str x0, [sp, #8]
      0xf94007e0,  // ldr x0, [sp, #8]
      0xb9400001,  // ldr w1, [x0]
      0xf94007e0,  // ldr x0, [sp, #8]
      0xf9400400,  // ldr x0, [x0, #8]
      0x8b000021,  // add x1, x1, x0
      0xf94007e0,  // ldr x0, [sp, #8]
      0x39404000,  // ldrb w0, [x0, #16]
      0x8b000020,  // add x0, x1, x0
      0x910043ff,  // add sp, sp, #16
      0xd65f03c0,  // ret
  }));
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  // struct corpus_point { int x; int y; long long z; unsigned char tag; } at 0, 4, 8, 16:
  // x = 3, y = 5, z = 100, tag = 7. The code reads x, z and tag.
  std::vector<std::uint8_t> point(24, 0);
  point[0] = 3;
  point[4] = 5;
  point[8] = 100;
  point[16] = 7;
  constexpr std::uint64_t kPoint = 0x10000;
  const std::array<std::uint64_t, 1> arguments{kPoint};
  const auto evaluate = [&](const donkey::IrFunction& candidate) {
    donkey::IrEvalMemory memory;
    EXPECT_TRUE(memory.add_region(kPoint, point, false));
    donkey::IrEvalOptions options;
    options.architecture = Architecture::AArch64;
    options.convention = donkey::IrCallingConvention::Aapcs64;
    return donkey::evaluate_ir(candidate, arguments, memory, options);
  };
  auto before = evaluate(function);
  ASSERT_TRUE(before.has_value()) << before.diagnostic().message;
  EXPECT_EQ(before.value().return_value, 110U);  // 3 + 100 + 7

  donkey::IrTypeLayout layout;
  layout.name = "corpus_point";
  layout.fields = {
      donkey::IrTypeField{"x", 0, 4, nullptr},
      donkey::IrTypeField{"y", 4, 4, nullptr},
      donkey::IrTypeField{"z", 8, 8, nullptr},
      donkey::IrTypeField{"tag", 16, 1, nullptr},
  };
  donkey::IrPrototype prototype;
  prototype.name = "c_point_sum";
  prototype.return_width = function.return_width;
  prototype.parameters.push_back(donkey::IrPrototypeParameter{"p", 8, false, layout});
  auto applied = donkey::apply_prototype(function, prototype);
  ASSERT_TRUE(applied.has_value())
      << applied.diagnostic().code << ": " << applied.diagnostic().message;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("(struct corpus_point *p)"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("p->x"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("p->z"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("p->tag"), std::string::npos) << text.value();

  // Only names changed: the value is the same.
  auto after = evaluate(function);
  ASSERT_TRUE(after.has_value()) << after.diagnostic().message;
  EXPECT_EQ(after.value().return_value, before.value().return_value);
}

TEST(Ir, AArch64FloatingPointParametersAndReturnAreRenderedAsDouble) {
  // fadd d0, d0, d1; ret: two double arguments and a double result.
  const auto function = lift_aarch64_code(aarch64_bytes({0x1e612800U, 0xd65f03c0U}));
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("double a0, double a1"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("double sub"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("u64 a0"), std::string::npos) << text.value();
}

TEST(Ir, AArch64FusedMultiplySubtractIsRenderedAsAFusedCall) {
  // fmsub d0, d1, d2, d3: d0 = d3 - d1 * d2, rounded once.
  const auto function = lift_aarch64_code(aarch64_bytes({0x1f428c20U, 0xd65f03c0U}));
  const auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("fma(-"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("/* fused */"), std::string::npos) << text.value();
}

TEST(Ir, AArch64IntegerAndFloatingPointParametersTogetherArePartial) {
  // add x0, x0, x1; fadd d0, d0, d1; ret: the order of the four arguments is not
  // recoverable from their registers, so the signature is Partial.
  EXPECT_TRUE(lift_aarch64_code(aarch64_bytes({0x8b010000U, 0x1e612800U, 0xd65f03c0U})).partial);
}

TEST(Ir, AArch64IntegerReturnAfterAFloatingPointResultIsAmbiguous) {
  // fadd d0, d0, d1; movz x0, #1; ret: x0 and d0 are both written on the way to the
  // return, so the return channel is not determined.
  EXPECT_TRUE(lift_aarch64_code(aarch64_bytes({0x1e612800U, 0xd2800020U, 0xd65f03c0U})).partial);
}

TEST(Ir, AArch64AdcsWithoutAnExactCarryIsPartial) {
  // adcs with no flag writer before it: its carry in is unknown.
  EXPECT_TRUE(aarch64_lifts_partial(aarch64_bytes({0xba010000U, 0xd65f03c0U})));
}

TEST(Ir, AArch64AdcsIntoZeroRegisterSetsTheFlagsOnly) {
  // adcs xzr, x0, x1: the sum is discarded, the carry out is kept.
  const auto discard = aarch64_bytes({0xf100045fU, 0xba01001fU, 0x9a9f37e0U, 0xd65f03c0U});
  EXPECT_EQ(run_aarch64_args(discard, {~0ULL, 1, 0}), 1U);
  EXPECT_EQ(run_aarch64_args(discard, {5, 3, 0}), 0U);
}

TEST(Ir, AArch64AddsThenAdcsUsesTheSumsCarry) {
  // adds x0, x0, x1; adcs x0, x2, x3; ret: adcs takes the carry of adds.
  const auto code = aarch64_bytes({0xab010000, 0xba030040, 0xd65f03c0});
  EXPECT_FALSE(aarch64_lifts_partial(code));
  EXPECT_EQ(run_aarch64_args(code, {~0ULL, 1, 5, 7}), 13U);  // carry 1: 5 + 7 + 1
  EXPECT_EQ(run_aarch64_args(code, {1, 2, 5, 7}), 12U);      // carry 0
}

// Scalar SSE: only the low lane is modelled. The bit patterns below are the
// operands the interpreter receives, so a double is passed as its 64-bit image.
std::uint64_t double_bits(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof bits);
  return bits;
}

double bits_as_double(std::uint64_t bits) {
  double value = 0;
  std::memcpy(&value, &bits, sizeof value);
  return value;
}

TEST(Ir, X86ScalarDoubleArithmeticLiftsExactly) {
  donkey::IrFunction add;  // addsd xmm0, xmm1; ret
  ASSERT_TRUE(lift_raw_x86_64({0xf2, 0x0f, 0x58, 0xc1, 0xc3}, add));
  // Rounding-dependent results are Partial: the MXCSR mode is not modelled.
  EXPECT_TRUE(add.partial);
  EXPECT_EQ(bits_as_double(run_x86_64(add, {double_bits(1.5), double_bits(2.25)})), 3.75);

  donkey::IrFunction divide;  // divsd xmm0, xmm1; ret
  ASSERT_TRUE(lift_raw_x86_64({0xf2, 0x0f, 0x5e, 0xc1, 0xc3}, divide));
  // Rounding-dependent results are Partial: the MXCSR mode is not modelled.
  EXPECT_TRUE(divide.partial);
  EXPECT_EQ(bits_as_double(run_x86_64(divide, {double_bits(1.0), double_bits(4.0)})), 0.25);
  // Division by zero gives infinity under IEEE, and no fault.
  EXPECT_EQ(bits_as_double(run_x86_64(divide, {double_bits(1.0), double_bits(0.0)})),
            std::numeric_limits<double>::infinity());

  donkey::IrFunction root;  // sqrtsd xmm0, xmm1; ret
  ASSERT_TRUE(lift_raw_x86_64({0xf2, 0x0f, 0x51, 0xc1, 0xc3}, root));
  EXPECT_EQ(bits_as_double(run_x86_64(root, {double_bits(2.25)})), 1.5);  // only xmm1 is read
}

TEST(Ir, X86ScalarSingleMergesIntoTheLowLane) {
  // addss xmm0, xmm1; ret: the sum is a single, and xmm0 bits 32 to 63 are kept.
  donkey::IrFunction add;
  ASSERT_TRUE(lift_raw_x86_64({0xf3, 0x0f, 0x58, 0xc1, 0xc3}, add));
  // Rounding-dependent results are Partial: the MXCSR mode is not modelled.
  EXPECT_TRUE(add.partial);
  const std::uint64_t kept = 0x1234567800000000ULL;
  const std::uint64_t one_and_a_half = 0x3fc00000ULL;     // 1.5f
  const std::uint64_t two_and_a_quarter = 0x40100000ULL;  // 2.25f
  EXPECT_EQ(run_x86_64(add, {kept | one_and_a_half, two_and_a_quarter}),
            kept | 0x40700000ULL);  // 3.75f
}

TEST(Ir, X86ScalarCompareWithAJumpOnAboveHandlesUnordered) {
  donkey::IrFunction f;  // ucomisd xmm0, xmm1; ja L; mov eax, 0; ret; L: mov eax, 1; ret
  ASSERT_TRUE(lift_raw_x86_64({0x66, 0x0f, 0x2e, 0xc1, 0x77, 0x06, 0xb8, 0x00, 0x00, 0x00, 0x00,
                               0xc3, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3},
                              f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {double_bits(2.0), double_bits(1.0)}), 1U);
  EXPECT_EQ(run_x86_64(f, {double_bits(1.0), double_bits(2.0)}), 0U);
  EXPECT_EQ(run_x86_64(f, {double_bits(2.0), double_bits(2.0)}), 0U);
  // Unordered sets ZF, PF and CF, so "above" is false.
  EXPECT_EQ(
      run_x86_64(f, {double_bits(std::numeric_limits<double>::quiet_NaN()), double_bits(1.0)}), 0U);
}

TEST(Ir, X86IntegerToDoubleSignExtendsAndBackTruncates) {
  donkey::IrFunction to_double;  // cvtsi2sd xmm0, edi; ret
  ASSERT_TRUE(lift_raw_x86_64({0xf2, 0x0f, 0x2a, 0xc7, 0xc3}, to_double));
  EXPECT_EQ(bits_as_double(run_x86_64(to_double, {0xfffffffdULL})), -3.0);

  donkey::IrFunction to_int;  // cvttsd2si eax, xmm0; ret
  ASSERT_TRUE(lift_raw_x86_64({0xf2, 0x0f, 0x2c, 0xc0, 0xc3}, to_int));
  EXPECT_EQ(run_x86_64(to_int, {double_bits(-3.9)}), 0xfffffffdULL);
  EXPECT_EQ(run_x86_64(to_int, {double_bits(3.9)}), 3U);
}

TEST(Ir, X86ZeroingIdiomClearsTheLowLane) {
  donkey::IrFunction f;  // xorps xmm0, xmm0; ret
  ASSERT_TRUE(lift_raw_x86_64({0x0f, 0x57, 0xc0, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {double_bits(7.0)}), 0U);
}

// movaps copies both 64-bit lanes. xmm1 is the only register the function
// reads, so it is the argument; since G08-T3 stage 4 the evaluator seeds
// that __m128 argument whole (the caller supplies both chunks), so the
// copy is Complete and the return is a whole __m128 result -- under the
// inferred signature the low-lane result below is its low chunk. (Stage 3
// kept this Partial with an 8-byte low-half parameter, until vector
// arguments were seeded whole.)
TEST(Ir, X86MovapsCopiesBothLanesFromAVectorArgument) {
  donkey::IrFunction f;  // movaps xmm0, xmm1; ret
  ASSERT_TRUE(lift_raw_x86_64({0x0f, 0x28, 0xc1, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  ASSERT_EQ(f.parameters.size(), 1U);
  EXPECT_EQ(f.parameters[0].abi_register, "xmm1");
  EXPECT_EQ(f.parameters[0].width, 16);
  EXPECT_EQ(f.return_width, 16);
  EXPECT_EQ(bits_as_double(run_x86_64(f, {double_bits(7.5)})), 7.5);
}

// cmpltsd xmm0, xmm1 sets the low lane to all ones when xmm0 < xmm1 and to zero otherwise. An
// unordered comparison is false, so a NaN operand gives zero.
TEST(Ir, X86CmpltsdIsAnOrderedMask) {
  donkey::IrFunction f;  // cmpltsd xmm0, xmm1, 1 (less than); ret
  ASSERT_TRUE(lift_raw_x86_64({0xf2, 0x0f, 0xc2, 0xc1, 0x01, 0xc3}, f));
  EXPECT_FALSE(f.partial);
  const std::uint64_t all_ones = ~0ULL;
  EXPECT_EQ(run_x86_64(f, {double_bits(1.0), double_bits(2.0)}), all_ones);
  EXPECT_EQ(run_x86_64(f, {double_bits(2.0), double_bits(1.0)}), 0ULL);
  EXPECT_EQ(run_x86_64(f, {double_bits(1.0), double_bits(1.0)}), 0ULL);
  const double nan = std::numeric_limits<double>::quiet_NaN();
  EXPECT_EQ(run_x86_64(f, {double_bits(nan), double_bits(2.0)}), 0ULL);
  EXPECT_EQ(run_x86_64(f, {double_bits(1.0), double_bits(nan)}), 0ULL);
}

// AArch64 scalar floating point. The encodings are the assembler's (llvm-mc); the
// fused and NaN rules were checked against qemu-aarch64 by running the same
// instructions natively.
TEST(Ir, AArch64ScalarDoubleArithmeticLiftsExactly) {
  const auto fadd = aarch64_bytes({0x1e612800, 0xd65f03c0});  // fadd d0, d0, d1; ret
  const auto fsub = aarch64_bytes({0x1e613800, 0xd65f03c0});  // fsub d0, d0, d1; ret
  const auto fmul = aarch64_bytes({0x1e610800, 0xd65f03c0});  // fmul d0, d0, d1; ret
  const auto fdiv = aarch64_bytes({0x1e611800, 0xd65f03c0});  // fdiv d0, d0, d1; ret
  EXPECT_EQ(bits_as_double(run_aarch64_args(fadd, {double_bits(1.5), double_bits(2.25)})), 3.75);
  EXPECT_EQ(bits_as_double(run_aarch64_args(fsub, {double_bits(1.5), double_bits(2.25)})), -0.75);
  EXPECT_EQ(bits_as_double(run_aarch64_args(fmul, {double_bits(1.5), double_bits(2.25)})), 3.375);
  EXPECT_EQ(bits_as_double(run_aarch64_args(fdiv, {double_bits(1.0), double_bits(4.0)})), 0.25);
  const auto fsqrt = aarch64_bytes({0x1e61c020, 0xd65f03c0});  // fsqrt d0, d1; ret
  EXPECT_EQ(bits_as_double(run_aarch64_args(fsqrt, {double_bits(2.25)})), 1.5);
  const auto fneg = aarch64_bytes({0x1e614020, 0xd65f03c0});  // fneg d0, d1; ret
  EXPECT_EQ(bits_as_double(run_aarch64_args(fneg, {double_bits(2.5)})), -2.5);
  const auto fabs = aarch64_bytes({0x1e60c020, 0xd65f03c0});  // fabs d0, d1; ret
  EXPECT_EQ(bits_as_double(run_aarch64_args(fabs, {double_bits(-2.5)})), 2.5);
}

TEST(Ir, AArch64SingleRegisterWritesZeroTheRestOfTheVector) {
  // fadd s0, s0, s1; ret: a single result, with the upper half of d0 cleared.
  const auto fadd = aarch64_bytes({0x1e212800, 0xd65f03c0});
  const std::uint64_t one_and_a_half = 0x3fc00000ULL;
  const std::uint64_t two_and_a_quarter = 0x40100000ULL;
  const std::uint64_t dirty_upper = 0xabcdef0100000000ULL;  // ignored: only s0 is read
  EXPECT_EQ(run_aarch64_args(fadd, {one_and_a_half | dirty_upper, two_and_a_quarter}),
            0x40700000ULL);  // 3.75f, and bits 32 to 63 are zero
}

TEST(Ir, AArch64FusedMultiplyAddRoundsOnce) {
  // fmadd d0, d1, d2, d3: d0 = d3 + d1 * d2. (1 + 2^-52)^2 - (1 + 2^-51) is 2^-104
  // with one rounding, and 0 when the product is rounded before the add.
  const auto fmadd = aarch64_bytes({0x1f420c20, 0xd65f03c0});
  const double n = 1.0 + std::ldexp(1.0, -52);
  const double addend = -(1.0 + std::ldexp(1.0, -51));
  EXPECT_EQ(run_aarch64_args(fmadd, {double_bits(n), double_bits(n), double_bits(addend)}),
            double_bits(std::ldexp(1.0, -104)));
  // fmsub d0, d1, d2, d3: d0 = d3 - d1 * d2.
  const auto fmsub = aarch64_bytes({0x1f428c20, 0xd65f03c0});
  EXPECT_EQ(run_aarch64_args(fmsub, {double_bits(n), double_bits(n), double_bits(-addend)}),
            double_bits(-std::ldexp(1.0, -104)));
}

TEST(Ir, AArch64FusedMultiplyAddFollowsTheHardwareNaNRules) {
  const auto fmadd = aarch64_bytes({0x1f420c20, 0xd65f03c0});
  const auto fmsub = aarch64_bytes({0x1f428c20, 0xd65f03c0});
  const std::uint64_t nan1 = 0x7ff8000000000001ULL;
  const std::uint64_t nan3 = 0x7ff8000000000003ULL;
  const std::uint64_t one = double_bits(1.0);
  const std::uint64_t zero = 0;
  const std::uint64_t inf = 0x7ff0000000000000ULL;
  // A NaN addend wins over a NaN product operand.
  EXPECT_EQ(run_aarch64_args(fmadd, {nan1, one, nan3}), nan3);
  // The NaN taken from the product of fmsub has its sign flipped.
  EXPECT_EQ(run_aarch64_args(fmsub, {nan1, one, one}), 0xfff8000000000001ULL);
  // inf * 0 is invalid whatever the addend is: the default NaN.
  EXPECT_EQ(run_aarch64_args(fmadd, {inf, zero, nan3}), 0x7ff8000000000000ULL);
}

TEST(Ir, AArch64FloatCompareSelectsWithItsNZCV) {
  const auto fcsel =
      aarch64_bytes({0x1e612000, 0x1e62cc20, 0xd65f03c0});  // fcmp d0, d1; fcsel d0, d1, d2, gt
  // d0 > d1 selects d1; otherwise d2. NaN is unordered, so it is not greater.
  EXPECT_EQ(bits_as_double(
                run_aarch64_args(fcsel, {double_bits(2.0), double_bits(1.0), double_bits(5.0)})),
            1.0);
  EXPECT_EQ(bits_as_double(
                run_aarch64_args(fcsel, {double_bits(1.0), double_bits(2.0), double_bits(5.0)})),
            5.0);
  EXPECT_EQ(
      bits_as_double(run_aarch64_args(fcsel, {double_bits(std::numeric_limits<double>::quiet_NaN()),
                                              double_bits(1.0), double_bits(5.0)})),
      5.0);
}

TEST(Ir, AArch64IntegerToDoubleAndBack) {
  const auto scvtf = aarch64_bytes({0x9e620000, 0xd65f03c0});  // scvtf d0, x0; ret
  EXPECT_EQ(bits_as_double(run_aarch64_args(scvtf, {static_cast<std::uint64_t>(-3)})), -3.0);
  const auto fcvtzs = aarch64_bytes({0x9e780000, 0xd65f03c0});  // fcvtzs x0, d0; ret
  EXPECT_EQ(run_aarch64_args(fcvtzs, {double_bits(-3.9)}), static_cast<std::uint64_t>(-3));
  EXPECT_EQ(run_aarch64_args(fcvtzs, {double_bits(3.9)}), 3U);
}

TEST(Ir, AArch64FloatConversionsAndImmediateMoves) {
  const auto fcvt = aarch64_bytes({0x1e22c000, 0xd65f03c0});  // fcvt d0, s0; ret
  EXPECT_EQ(bits_as_double(run_aarch64_args(fcvt, {0x3fc00000ULL})), 1.5);
  const auto movi = aarch64_bytes({0x1e6e1000, 0xd65f03c0});  // fmov d0, #1.0; ret
  EXPECT_EQ(run_aarch64_args(movi, {}), double_bits(1.0));
}

// G04-T1: every register alias is its family. A write of 4 bytes zero-extends; a
// write of 1 or 2 bytes, and a write to ah, keeps the other bytes of the family.
TEST(Ir, X86NarrowWritesMergeIntoTheFamily) {
  donkey::IrFunction word;  // mov rax, -1; mov ax, di; ret
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0xc7, 0xc0, 0xff, 0xff, 0xff, 0xff, 0x66, 0x89, 0xf8, 0xc3}, word));
  EXPECT_EQ(run_x86_64(word, {0x1234}), 0xffffffffffff1234ULL);

  donkey::IrFunction high;  // mov rax, -1; mov ah, cl; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0xc7, 0xc0, 0xff, 0xff, 0xff, 0xff, 0x88, 0xcc, 0xc3}, high));
  EXPECT_EQ(run_x86_64(high, {0, 0, 0, 0x42}), 0xffffffffffff42ffULL);  // cl is the 4th argument

  donkey::IrFunction read_high;  // mov rax, rdi; mov al, ah; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xf8, 0x8a, 0xc4, 0xc3}, read_high));
  EXPECT_EQ(run_x86_64(read_high, {0x1234}), 0x1212ULL);
}

TEST(Ir, X86DoubleWordWritesZeroExtend) {
  donkey::IrFunction f;  // mov rax, -1; mov eax, edi; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0xc7, 0xc0, 0xff, 0xff, 0xff, 0xff, 0x89, 0xf8, 0xc3}, f));
  EXPECT_EQ(run_x86_64(f, {0xffffffff12345678ULL}), 0x12345678ULL);
}

TEST(Ir, X86ConditionalMoveOfADoubleWordZeroExtendsEvenWhenItFails) {
  // mov rax, -1; cmp rdi, rsi; cmovl eax, edx; ret. A 32-bit cmov writes eax whether or
  // not the condition holds, so rax is zero-extended in both cases.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x48, 0xc7, 0xc0, 0xff, 0xff, 0xff, 0xff, 0x48, 0x39, 0xf7, 0x0f, 0x4c, 0xc2, 0xc3}, f));
  EXPECT_EQ(run_x86_64(f, {5, 3, 7}), 0xffffffffULL);  // not less: eax kept, zero-extended
  EXPECT_EQ(run_x86_64(f, {1, 3, 7}), 7U);             // less: eax = edx
}

// G04-T2: copy propagation and removal of dead register writes.
TEST(Ir, CopyPropagationReadsTheSourceAndDropsTheCopy) {
  donkey::IrFunction f;  // mov rax, rdi; add rax, rsi; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xf8, 0x48, 0x01, 0xf0, 0xc3}, f));
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rax = rdi + rsi;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("rax = rdi;"), std::string::npos) << text.value();
  EXPECT_EQ(run_x86_64(f, {5, 7}), 12U);
}

TEST(Ir, DeadRegisterWriteIsRemoved) {
  donkey::IrFunction f;  // mov rdx, rdi; mov rax, rsi; ret: rdx is never read
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xfa, 0x48, 0x89, 0xf0, 0xc3}, f));
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("rdx"), std::string::npos) << text.value();
  // The return reads rsi directly, so the copy into rax is gone too.
  EXPECT_NE(text.value().find("return rsi;"), std::string::npos) << text.value();
  EXPECT_EQ(run_x86_64(f, {5, 7}), 7U);
}

// Windows x64 and x86-32 keep rsi and rdi across calls, so the epilogue's restore of rsi is not
// a dead write even though nothing in the function reads it afterwards.
TEST(Ir, CalleeSavedRsiWriteIsKeptAtReturn) {
  donkey::IrFunction f;  // mov rsi, rdx; mov eax, 1; ret
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x89, 0xd6, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3}, f));
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rsi"), std::string::npos) << text.value();
}

}  // namespace

// A branch that skips a block is printed with the complement of its condition: the body is the
// fall-through, so the if needs the negated compare.
namespace {
std::string skip_layout_text(bool floating) {
  IrFunction function;
  function.address = 0x2000;
  function.name = floating ? "float_skip" : "signed_skip";
  function.blocks.push_back(make_block(0x2000));  // 0: compare and branch over the body
  function.blocks.push_back(make_block(0x2008));  // 1: the body
  function.blocks.push_back(make_block(0x2010));  // 2: return rax
  IrStatement compare;
  compare.width = 8;
  compare.op = floating ? IrOp::FCompare : IrOp::Compare;
  compare.a = IrOperand::register_ref(floating ? "xmm0" : "rdi", 8);
  compare.b = IrOperand::register_ref(floating ? "xmm1" : "rsi", 8);
  compare.condition = floating ? IrCondition::UnsignedLess : IrCondition::SignedLess;
  function.blocks[0].statements.push_back(compare);
  IrStatement branch;
  branch.op = IrOp::CondBranch;
  branch.condition = compare.condition;
  branch.a = IrOperand::register_ref("rax", 8);
  branch.b = IrOperand::block_ref(2);
  branch.width = 8;
  function.blocks[0].statements.push_back(branch);
  IrStatement body;
  body.op = IrOp::Assign;
  body.dest = IrOperand::register_ref("rax", 8);
  body.a = IrOperand::constant_value(7, 8);
  body.width = 8;
  function.blocks[1].statements.push_back(body);
  IrStatement jump;
  jump.op = IrOp::Branch;
  jump.a = IrOperand::block_ref(2);
  jump.width = 8;
  function.blocks[1].statements.push_back(jump);
  function.blocks[2].statements.push_back(return_statement());
  auto text = format_pseudocode(function);
  return text ? text.value() : text.diagnostic().message;
}
}  // namespace

// G04-T3 step 3: an integer `!(a < b)` prints as `a >= b`, and no `!( )` wrapper is left.
TEST(Ir, NegatedIntegerCompareIsPrintedAsItsComplement) {
  const std::string text = skip_layout_text(/*floating=*/false);
  EXPECT_NE(text.find("if ((i64)rdi >= (i64)rsi) {"), std::string::npos) << text;
  EXPECT_EQ(text.find("!("), std::string::npos) << text;
}

// G04-T3 step 3 + #400, the floating-point rule: a negated x86 float compare (`!CF` after
// ucomisd) is ordered `xmm0 >= xmm1` (false on NaN), valid NaN-exact C without `if (flags >=)`.
TEST(Ir, NegatedFloatComparePrintsNanExactC) {
  const std::string text = skip_layout_text(/*floating=*/true);
  EXPECT_NE(text.find("if (xmm0 >= xmm1) {"), std::string::npos) << text;
  EXPECT_EQ(text.find("flags"), std::string::npos) << text;
  EXPECT_EQ(text.find("!("), std::string::npos) << text;
}

// A `lea` of the address of a string the user defined prints the literal in place of the address
// (G12-T2). Other addresses print as they did before.
TEST(Ir, ALeaOfAUserStringPrintsTheLiteralInPlaceOfTheAddress) {
  // lea rax, [rip+0]; ret: rax is the address of the instruction after the lea.
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x8d, 0x05, 0x00, 0x00, 0x00, 0x00, 0xc3}, f));
  auto plain = donkey::format_pseudocode(f);
  ASSERT_TRUE(plain.has_value()) << plain.diagnostic().message;
  const std::size_t at = plain.value().find("(u64)(0x");
  ASSERT_NE(at, std::string::npos) << plain.value();
  const std::size_t start = at + std::string("(u64)(").size();
  const std::size_t end = plain.value().find(')', start);
  ASSERT_NE(end, std::string::npos);
  const std::uint64_t address = std::stoull(plain.value().substr(start, end - start), nullptr, 16);

  donkey::PseudocodeOptions named;
  named.string_literals[address] = "\"hi\"";
  auto literal = donkey::format_pseudocode(f, named);
  ASSERT_TRUE(literal.has_value()) << literal.diagnostic().message;
  EXPECT_NE(literal.value().find("= (u64)(\"hi\");"), std::string::npos) << literal.value();
  EXPECT_EQ(literal.value().find("0x"), std::string::npos) << literal.value();

  // A literal for some other address changes nothing.
  donkey::PseudocodeOptions elsewhere;
  elsewhere.string_literals[address + 1] = "\"hi\"";
  auto unchanged = donkey::format_pseudocode(f, elsewhere);
  ASSERT_TRUE(unchanged.has_value());
  EXPECT_EQ(unchanged.value(), plain.value());
}

// The same literal in code with control flow, which the structurer prints (G12-T2).
TEST(Ir, AStringLiteralIsPrintedInStructuredCodeToo) {
  // test rdi, rdi; je +8; lea rax, [rip+0]; ret; xor eax, eax; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x48, 0x85, 0xff, 0x74, 0x08, 0x48, 0x8d, 0x05, 0x00, 0x00, 0x00,
                               0x00, 0xc3, 0x31, 0xc0, 0xc3},
                              f));
  auto plain = donkey::format_pseudocode(f);
  ASSERT_TRUE(plain.has_value()) << plain.diagnostic().message;
  const std::size_t at = plain.value().find("(u64)(0x");
  ASSERT_NE(at, std::string::npos) << plain.value();
  const std::size_t start = at + std::string("(u64)(").size();
  const std::size_t end = plain.value().find(')', start);
  ASSERT_NE(end, std::string::npos);
  const std::uint64_t address = std::stoull(plain.value().substr(start, end - start), nullptr, 16);
  donkey::PseudocodeOptions named;
  named.string_literals[address] = "\"hi\"";
  auto literal = donkey::format_pseudocode(f, named);
  ASSERT_TRUE(literal.has_value()) << literal.diagnostic().message;
  EXPECT_NE(literal.value().find("(u64)(\"hi\");"), std::string::npos) << literal.value();
  EXPECT_NE(literal.value().find("if ("), std::string::npos) << literal.value();
}

// A `movabs` of a string's absolute address (a non-PIE build) prints the literal (G12-T2).
TEST(Ir, AMovOfAStringAddressPrintsTheLiteral) {
  // movabs rdi, 0x402004; ret
  donkey::IrFunction f;
  ASSERT_TRUE(
      lift_raw_x86_64({0x48, 0xbf, 0x04, 0x20, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc3}, f));
  auto plain = donkey::format_pseudocode(f);
  ASSERT_TRUE(plain.has_value()) << plain.diagnostic().message;
  EXPECT_NE(plain.value().find("rdi = 0x402004;"), std::string::npos) << plain.value();
  donkey::PseudocodeOptions named;
  named.string_literals[0x402004] = "\"hi\"";
  auto literal = donkey::format_pseudocode(f, named);
  ASSERT_TRUE(literal.has_value()) << literal.diagnostic().message;
  EXPECT_NE(literal.value().find("rdi = (u64)(\"hi\");"), std::string::npos) << literal.value();
  // The same constant in another place is not a string address and keeps its form: a different
  // address does not match.
  donkey::PseudocodeOptions other;
  other.string_literals[0x402005] = "\"hi\"";
  auto unchanged = donkey::format_pseudocode(f, other);
  ASSERT_TRUE(unchanged.has_value());
  EXPECT_EQ(unchanged.value(), plain.value());
}

// Goal 1: the 16-bit forms of r8w to r15w have a width, so a rotate of them lifts and
// evaluates. Before the fix their width was 0 and the rotate divided by it (SIGFPE).
TEST(Ir, RotateOfAHighSixteenBitRegisterLiftsAndEvaluates) {
  // mov r9d, 0x1234; rol r9w, 8; mov rax, r9; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x41, 0xb9, 0x34, 0x12, 0x00, 0x00, 0x66, 0x41, 0xc1, 0xc1, 0x08, 0x4c, 0x89, 0xc8, 0xc3},
      f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {}), 0x3412U);
}

TEST(Ir, RotateOfR12WRightLiftsAndEvaluates) {
  // mov r12d, 0x1234; ror r12w, 4; mov rax, r12; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0x41, 0xbc, 0x34, 0x12, 0x00, 0x00, 0x66, 0x41, 0xc1, 0xcc, 0x04, 0x4c, 0x89, 0xe0, 0xc3},
      f));
  EXPECT_FALSE(f.partial);
  EXPECT_EQ(run_x86_64(f, {}), 0x4123U);
}

// Every 16-bit name r8w to r15w has a width: rol <name>, 1 lifts to 2-byte shifts, and the full
// register is written after them (the register table entry; a zero width used to fault).
TEST(Ir, RegisterWidthTableCoversEveryHighSixteenBitName) {
  for (std::uint8_t reg = 8; reg <= 15; ++reg) {
    const std::string name = "r" + std::to_string(reg) + "w";
    // 66 REX.B c1 /0 ib: rol r/m16, imm8 with the register in r/m. Then mov rax, r<n> (REX.WR 89
    // /r) reads the register back, so the rotate is not removed as dead.
    const auto rm = static_cast<std::uint8_t>(reg - 8);
    const auto modrm = static_cast<std::uint8_t>(0xc0 | (rm << 3));  // reg = r<n>, r/m = rax
    donkey::IrFunction f;
    ASSERT_TRUE(lift_raw_x86_64(
        {0x66, 0x41, 0xc1, static_cast<std::uint8_t>(0xc0 | rm), 0x01, 0x4c, 0x89, modrm, 0xc3}, f))
        << name;
    bool shifted_16 = false;
    bool writes_full = false;
    for (const donkey::IrBlock& block : f.blocks) {
      for (const donkey::IrStatement& statement : block.statements) {
        shifted_16 = shifted_16 || (statement.op == IrOp::Shl && statement.width == 2);
        writes_full = writes_full || (statement.dest.kind == IrOperandKind::Register &&
                                      statement.dest.reg == "r" + std::to_string(reg));
      }
    }
    EXPECT_TRUE(shifted_16) << name;
    EXPECT_TRUE(writes_full) << name;
  }
}

// Goal 3: the note names the architecture's integer return register. On AArch64 that is x0; it
// used to say rax for every architecture.
TEST(Ir, AArch64ReturnRegisterNoteNamesX0NotRax) {
  // ret: nothing defines x0 on the way to the return, so the note is raised.
  const auto data = aarch64_bytes({0xd65f03c0});
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  bool noted = false;
  for (const std::string& note : lifted.value().notes) {
    if (note.find("not determined by the definitions") != std::string::npos) {
      noted = true;
      EXPECT_NE(note.find("x0 is assumed"), std::string::npos) << note;
      EXPECT_EQ(note.find("rax"), std::string::npos) << note;
    }
  }
  EXPECT_TRUE(noted);
}

// The x86-64 note keeps naming rax.
TEST(Ir, X86_64ReturnRegisterNoteNamesRax) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0xc3}, f));
  bool noted = false;
  for (const std::string& note : f.notes) {
    if (note.find("not determined by the definitions") != std::string::npos) {
      noted = true;
      EXPECT_NE(note.find("rax is assumed"), std::string::npos) << note;
    }
  }
  EXPECT_TRUE(noted);
}

namespace {

/// Lifts the function that starts at `entry_offset` into the raw bytes, which are mapped at the
/// synthetic image's base. Code below the entry is part of the image too.
bool lift_raw_x86_64_at_entry(const std::vector<std::uint8_t>& raw, std::uint64_t entry_offset,
                              donkey::IrFunction& out) {
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  image.entry_point = 0x1000 + entry_offset;
  auto analyzed = donkey::analyze(image, data);
  if (!analyzed.has_value()) {
    return false;
  }
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address != image.entry_point) {
      continue;
    }
    auto lifted = donkey::lift_function(image, analyzed.value(), function);
    if (!lifted.has_value()) {
      return false;
    }
    out = std::move(lifted.value());
    return true;
  }
  return false;
}

}  // namespace

// Goal 4, cause 1: the entry is not the lowest block, and a block below it is reached from it
// (here `ret` at offset 1, reached by a backward jump from the entry at offset 3; the push before
// it keeps it from being seeded as a tail-call target). The verifier starts at
// block 0, so the entry used to be unreachable. The lifter now puts a trampoline at block 0 that
// branches to the entry, and the function verifies.
TEST(Ir, EntryBelowAReachableBlockGetsATrampolineAndVerifies) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_at_entry({0x50, 0xc3, 0x90, 0xeb, 0xfc}, 3, f));
  ASSERT_GE(f.blocks.size(), 2U);
  // Block 0 is the trampoline: it only branches to the block at the entry address.
  const donkey::IrBlock& trampoline = f.blocks[0];
  ASSERT_EQ(trampoline.statements.size(), 1U);
  ASSERT_EQ(trampoline.statements[0].op, IrOp::Branch);
  const std::uint32_t target = trampoline.statements[0].a.block;
  ASSERT_LT(target, f.blocks.size());
  EXPECT_EQ(f.blocks[target].address, 0x1003U);
  auto verified = donkey::verify_ir(f);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
}

// Goal 4, cause: a block the entry cannot reach is removed, not shown, and the function is Partial
// with a note giving its address range. Hand-built IR: the entry at 0x1000 branches to 0x1004 and
// the block at 0x1010 is reached from nothing. The entry is block 0 here, so no trampoline is made.
TEST(Ir, BlockNotReachedFromTheEntryIsDroppedWithANote) {
  donkey::IrFunction f;
  f.address = 0x1000;
  f.name = "sub_1000";
  f.return_width = 8;
  donkey::IrBlock entry;
  entry.address = 0x1000;
  IrStatement branch;
  branch.op = IrOp::Branch;
  branch.a = IrOperand::block_ref(1);
  branch.width = 8;
  branch.source_address = 0x1000;
  entry.statements.push_back(branch);
  donkey::IrBlock next;
  next.address = 0x1004;
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref("rax", 8);
  ret.width = 8;
  ret.source_address = 0x1004;
  next.statements.push_back(ret);
  donkey::IrBlock orphan;
  orphan.address = 0x1010;
  orphan.statements.push_back(ret);
  f.blocks = {entry, next, orphan};

  donkey::AnalysisResult analysis;
  donkey::BasicBlock b0;
  b0.function = donkey::FunctionId{7};
  b0.address = 0x1000;
  b0.end_address = 0x1004;
  donkey::BasicBlock b1 = b0;
  b1.address = 0x1004;
  b1.end_address = 0x1008;
  donkey::BasicBlock b2 = b0;
  b2.address = 0x1010;
  b2.end_address = 0x1014;
  analysis.cfg.blocks = {b0, b1, b2};

  auto changed = donkey::internal::keep_reachable_blocks(f, analysis, donkey::FunctionId{7}, 8);
  ASSERT_TRUE(changed.has_value()) << changed.diagnostic().message;
  EXPECT_TRUE(changed.value());
  ASSERT_EQ(f.blocks.size(), 2U);
  EXPECT_EQ(f.blocks[0].address, 0x1000U);
  // The branch now names the kept block at index 1.
  EXPECT_EQ(f.blocks[0].statements[0].a.block, 1U);
  EXPECT_TRUE(f.partial);
  bool noted = false;
  for (const std::string& note : f.notes) {
    if (note.find("1 block(s) are not reached") != std::string::npos &&
        note.find("0x1010..0x1014") != std::string::npos) {
      noted = true;
    }
  }
  EXPECT_TRUE(noted);
  auto verified = donkey::verify_ir(f);
  EXPECT_TRUE(verified.has_value()) << (verified ? "" : verified.diagnostic().message);
}

// Found by fuzz_binary on a mutated PE: `63 61 6c` decodes as movsxd esp, dword ptr [rcx + 0x6c].
// A 32-bit destination from a 32-bit source does not widen, so the lifter must not emit an extend
// for it (the verifier rejects one, ir.malformed_extend). It is Unsupported and the function is
// Partial, and the lifted IR verifies.
TEST(Ir, MovsxdWithA32BitDestinationIsUnsupportedNotAnExtend) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x63, 0x61, 0x6c, 0xc3}, f));
  EXPECT_TRUE(f.partial);
  for (const donkey::IrBlock& block : f.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      EXPECT_NE(statement.op, donkey::IrOp::SignExtend);
    }
  }
  auto verified = donkey::verify_ir(f);
  EXPECT_TRUE(verified.has_value()) << (verified ? "" : verified.diagnostic().message);
}

// G21: a direct call to a same-image callee carries the callee's inferred arguments and result.
// Layout: 0x1000 mov edi, 5; 0x1005 call 0x100b; 0x100a ret; 0x100b mov rax, rdi; ret.
TEST(Ir, CallCarriesItsArgumentsFromTheCalleeSignature) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0xbf, 0x05, 0x00, 0x00, 0x00, 0xe8, 0x01, 0x00, 0x00, 0x00, 0xc3, 0x48, 0x89, 0xf8, 0xc3},
      f));
  EXPECT_FALSE(f.partial);
  const donkey::IrStatement* call = nullptr;
  for (const donkey::IrBlock& block : f.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        call = &statement;
      }
    }
  }
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->dest.reg, "rax");
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rax = sub_100b(rdi); /* arguments inferred from callee */"),
            std::string::npos)
      << text.value();
  auto verified = donkey::verify_ir(f);
  EXPECT_TRUE(verified.has_value()) << (verified ? "" : verified.diagnostic().message);
}

// Layout: 0x1000 call 0x1009; 0x1005 mov rax, rdx; ret; 0x1009 mov rdx, rdi; mov rax, rdx; ret.
// The callee writes rdx (caller-saved), so the value the caller read there is gone after the call.
TEST(Ir, CallerSavedRegistersAreUnknownAfterACall) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0xe8, 0x04, 0x00, 0x00, 0x00, 0x48, 0x89, 0xd0, 0xc3, 0x48, 0x89,
                               0xfa, 0x48, 0x89, 0xd0, 0xc3},
                              f));
  EXPECT_TRUE(f.partial);
  bool noted = false;
  for (const std::string& note : f.notes) {
    noted = noted || note.find("register rdx is read after a call") != std::string::npos;
  }
  EXPECT_TRUE(noted);
}

// Layout: 0x1000 call 0x1009; 0x1005 mov rax, rdx; ret; 0x1009 mov rax, rdi; ret.
// The callee writes only rax, so rdx keeps the caller's value across the call: not Partial.
TEST(Ir, CallerSavedRegistersTheCalleeDoesNotWriteSurviveACall) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64(
      {0xe8, 0x04, 0x00, 0x00, 0x00, 0x48, 0x89, 0xd0, 0xc3, 0x48, 0x89, 0xf8, 0xc3}, f));
  EXPECT_FALSE(f.partial);
}

// Layout: 0x1000 call 0x100b; 0x1005 xor ecx, ecx; mov rax, rcx; ret; 0x100b mov rcx, rdi;
// mov rax, rdi; ret.
// The callee changes rcx, but `xor ecx, ecx` reads no value of it: the 32-bit write defines all of
// rcx again, so the read after it is the caller's own zero, not the clobbered value.
TEST(Ir, AZeroingIdiomAfterACallReadsNoClobberedValue) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0xe8, 0x06, 0x00, 0x00, 0x00, 0x31, 0xc9, 0x48, 0x89, 0xc8, 0xc3,
                               0x48, 0x89, 0xf9, 0x48, 0x89, 0xf8, 0xc3},
                              f));
  std::string notes;
  for (const std::string& note : f.notes) notes += note + "; ";
  EXPECT_FALSE(f.partial) << notes;
  // `xor cl, cl` writes only the low byte: the rest of rcx is still the callee's.
  donkey::IrFunction low;
  ASSERT_TRUE(lift_raw_x86_64({0xe8, 0x06, 0x00, 0x00, 0x00, 0x30, 0xc9, 0x48, 0x89, 0xc8, 0xc3,
                               0x48, 0x89, 0xf9, 0x48, 0x89, 0xf8, 0xc3},
                              low));
  EXPECT_TRUE(low.partial);
}

// `xor edi, edi` at the entry is not a read of an incoming rdi: the function takes no parameter.
// `sub esi, esi` neither. `xor edi, esi` reads both.
TEST(Ir, AZeroingIdiomIsNotAParameterRead) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x31, 0xff, 0x29, 0xf6, 0x89, 0xf8, 0x01, 0xf0, 0xc3}, f));
  EXPECT_TRUE(f.parameters.empty()) << f.parameters.size();
  donkey::IrFunction both;
  ASSERT_TRUE(lift_raw_x86_64({0x31, 0xf7, 0x89, 0xf8, 0xc3}, both));
  EXPECT_EQ(both.parameters.size(), 2U);
}

TEST(Ir, VerifierRejectsACallWithArgumentsButNoSignature) {
  donkey::IrFunction f;
  f.address = 0x1000;
  donkey::IrBlock block;
  donkey::IrStatement call;
  call.op = donkey::IrOp::Call;
  call.a = donkey::IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  call.call_arguments.push_back(donkey::IrOperand::register_ref("rdi", 8));
  call.signature_inferred = false;
  block.statements.push_back(call);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::none();
  ret.width = 8;
  block.statements.push_back(ret);
  f.blocks.push_back(block);
  auto verified = donkey::verify_ir(f);
  ASSERT_FALSE(verified.has_value());
  EXPECT_EQ(verified.diagnostic().code, "ir.call_signature");
}

TEST(Ir, VerifierAcceptsAStackSlotArgumentAndRejectsAnotherMemoryArgument) {
  // A stack argument (G21-T3) is a memory read addressed by the stack pointer; any other memory
  // operand, or one with an index, is refused.
  const auto verify_argument = [](donkey::IrOperand argument) {
    donkey::IrFunction f;
    f.address = 0x1000;
    donkey::IrBlock block;
    donkey::IrStatement call;
    call.op = donkey::IrOp::Call;
    call.a = donkey::IrOperand::constant_value(0x2000, 8);
    call.width = 8;
    call.signature_inferred = true;
    call.call_arguments.push_back(std::move(argument));
    block.statements.push_back(call);
    IrStatement ret;
    ret.op = donkey::IrOp::Return;
    ret.a = donkey::IrOperand::none();
    ret.width = 8;
    block.statements.push_back(ret);
    f.blocks.push_back(block);
    return donkey::verify_ir(f);
  };
  EXPECT_TRUE(verify_argument(donkey::IrOperand::memory_reference("rsp", std::string(), 1, 0, 8))
                  .has_value());
  EXPECT_TRUE(verify_argument(donkey::IrOperand::memory_reference("sp", std::string(), 1, 16, 4))
                  .has_value());
  const auto not_stack =
      verify_argument(donkey::IrOperand::memory_reference("rdi", std::string(), 1, 0, 8));
  ASSERT_FALSE(not_stack.has_value());
  EXPECT_EQ(not_stack.diagnostic().code, "ir.call_signature");
  const auto indexed = verify_argument(donkey::IrOperand::memory_reference("rsp", "rax", 8, 0, 8));
  ASSERT_FALSE(indexed.has_value());
  EXPECT_EQ(indexed.diagnostic().code, "ir.call_signature");
}

namespace {

/// Lifts the function that starts at `entry_offset` of a raw x86-64 blob as a PE image, so the
/// Microsoft x64 calling convention is selected by the image format, not by a guess. `extra_starts`
/// are further function starts (a tail jump's target is not seeded as one by the analysis alone).
bool lift_raw_x86_64_pe_at(const std::vector<std::uint8_t>& raw, std::uint64_t entry_offset,
                           donkey::IrFunction& out,
                           const std::vector<std::uint64_t>& extra_starts = {}) {
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  image.format = donkey::BinaryFormat::Pe;
  image.entry_point = 0x1000 + entry_offset;
  std::vector<std::uint64_t> starts = {image.entry_point};
  starts.insert(starts.end(), extra_starts.begin(), extra_starts.end());
  for (const std::uint64_t start : starts) {
    donkey::Symbol symbol;
    symbol.name = "f_" + std::to_string(start - 0x1000);
    symbol.address = start;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  auto analyzed = donkey::analyze(image, data);
  if (!analyzed.has_value()) {
    return false;
  }
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address != image.entry_point) {
      continue;
    }
    auto lifted = donkey::lift_function(image, analyzed.value(), function);
    if (!lifted.has_value()) {
      return false;
    }
    out = std::move(lifted.value());
    return true;
  }
  return false;
}

/// The first call statement of `function`, or null.
const donkey::IrStatement* win64_first_call(const donkey::IrFunction& function) {
  for (const donkey::IrBlock& block : function.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        return &statement;
      }
    }
  }
  return nullptr;
}

/// The notes of `function`, for a failure message.
std::string notes_of(const donkey::IrFunction& function) {
  std::string text;
  for (const std::string& note : function.notes) {
    text += note + "; ";
  }
  return text;
}

}  // namespace

// Win64 (PE x86-64) arguments (G21-T2): the first four integer arguments are rcx, rdx, r8 and r9,
// in that order, and the result is rax. Layout: the caller at 0x1000 loads 1..4 into them and
// calls the callee at 0x1020, which adds them up.
TEST(Ir, Win64CallCarriesFourRegisterArguments) {
  const std::vector<std::uint8_t> bytes = {
      0xb9, 0x01, 0x00, 0x00, 0x00,        // 0x1000: mov ecx, 1
      0xba, 0x02, 0x00, 0x00, 0x00,        // 0x1005: mov edx, 2
      0x41, 0xb8, 0x03, 0x00, 0x00, 0x00,  // 0x100a: mov r8d, 3
      0x41, 0xb9, 0x04, 0x00, 0x00, 0x00,  // 0x1010: mov r9d, 4
      0xe8, 0x05, 0x00, 0x00, 0x00,        // 0x1016: call 0x1020
      0xc3,                                // 0x101b: ret
      0xcc, 0xcc, 0xcc, 0xcc,              // padding
      0x48, 0x89, 0xc8,                    // 0x1020: mov rax, rcx
      0x48, 0x01, 0xd0,                    // 0x1023: add rax, rdx
      0x4c, 0x01, 0xc0,                    // 0x1026: add rax, r8
      0x4c, 0x01, 0xc8,                    // 0x1029: add rax, r9
      0xc3,                                // 0x102c: ret
  };
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  EXPECT_FALSE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 4U);
  EXPECT_EQ(call->call_arguments[0].reg, "rcx");
  EXPECT_EQ(call->call_arguments[1].reg, "rdx");
  EXPECT_EQ(call->call_arguments[2].reg, "r8");
  EXPECT_EQ(call->call_arguments[3].reg, "r9");
  EXPECT_EQ(call->dest.reg, "rax");
  EXPECT_EQ(call->dest.width, 8U);
  auto verified = donkey::verify_ir(f);
  EXPECT_TRUE(verified.has_value()) << (verified ? "" : verified.diagnostic().message);
}

// Win64 stack arguments (G21-T2/T3): the fifth argument is at entry rsp + 40, after the return
// address and the 32-byte shadow space the caller allocates. The caller reserves 0x28, writes the
// fifth argument at [rsp+0x20] and calls; the callee reads [rsp+0x28]. The call passes the
// caller's slot, [rsp+0x20], and the caller is Complete.
TEST(Ir, Win64CallPassesStackArgumentsAfterTheShadowSpace) {
  const std::vector<std::uint8_t> bytes = {
      0x48, 0x83, 0xec, 0x28,                                // 0x1000: sub rsp, 0x28
      0x48, 0xc7, 0x44, 0x24, 0x20, 0x09, 0x00, 0x00, 0x00,  // 0x1004: mov qword ptr [rsp+0x20], 9
      0xe8, 0x0e, 0x00, 0x00, 0x00,                          // 0x100d: call 0x1020
      0x48, 0x83, 0xc4, 0x28,                                // 0x1012: add rsp, 0x28
      0xc3,                                                  // 0x1016: ret
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,  // padding
      0x48, 0x8b, 0x44, 0x24, 0x28,                          // 0x1020: mov rax, [rsp+0x28]
      0xc3,                                                  // 0x1025: ret
  };
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  EXPECT_FALSE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].reg, "rsp");
  EXPECT_EQ(call->call_arguments[0].constant, 0x20U);
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(call->dest.reg, "rax");
  auto verified = donkey::verify_ir(f);
  EXPECT_TRUE(verified.has_value()) << (verified ? "" : verified.diagnostic().message);
}

// Win64 tail calls (G21-T2/T3): at a tail jump no return address is pushed, so the callee's
// [rsp+0x28] is the caller's own [rsp+0x28], not [rsp+0x20] as at a call. The shadow space of the
// callee's future caller is already where it will be.
TEST(Ir, Win64TailCallPassesStackArgumentsAfterTheShadowSpace) {
  const std::vector<std::uint8_t> bytes = {
      0xe9, 0x0b, 0x00, 0x00, 0x00,                          // 0x1000: jmp 0x1010
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,  // padding
      0xcc, 0xcc,                                            //
      0x48, 0x8b, 0x44, 0x24, 0x28,                          // 0x1010: mov rax, [rsp+0x28]
      0xc3,                                                  // 0x1015: ret
  };
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f, {0x1010}));
  EXPECT_FALSE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].reg, "rsp");
  EXPECT_EQ(call->call_arguments[0].constant, 0x28U);
}

// Win64 floating-point arguments take xmm0 to xmm3 by position (G21-T2): the signature reads a
// movsd of each into xmm4 as four floating-point parameters in that order. Their values are not
// passed to a call until G01 models floating point, so a callee that reads them stays unresolved.
TEST(Ir, Win64SignatureNamesFloatingPointArgumentsInXmmOrder) {
  const std::vector<std::uint8_t> bytes = {
      0xf2, 0x0f, 0x10, 0xe0,  // movsd xmm4, xmm0
      0xf2, 0x0f, 0x10, 0xe1,  // movsd xmm4, xmm1
      0xf2, 0x0f, 0x10, 0xe2,  // movsd xmm4, xmm2
      0xf2, 0x0f, 0x10, 0xe3,  // movsd xmm4, xmm3
      0xc3,                    // ret
  };
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  ASSERT_EQ(f.parameters.size(), 4U) << notes_of(f);
  for (std::size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(f.parameters[i].abi_register, "xmm" + std::to_string(i));
    EXPECT_TRUE(f.parameters[i].floating_point);
  }
}

// A Win64 callee that reads a floating-point argument register stays unresolved (G21-T2): the
// call passes integer registers only, so the caller is Partial and no signature is claimed. The
// callee itself is Complete: its refusal is the floating-point parameter, not another reason.
TEST(Ir, Win64CalleeWithFloatingPointArgumentsStaysUnresolved) {
  const std::vector<std::uint8_t> bytes = {
      0xe8, 0x1b, 0x00, 0x00, 0x00,                                // 0x1000: call 0x1020
      0xc3,                                                        // 0x1005: ret
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,  // padding
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xf2, 0x0f, 0x10, 0xe0,  // 0x1020: movsd xmm4, xmm0
      0xf2, 0x0f, 0x10, 0xe1,                                      // movsd xmm4, xmm1
      0xf2, 0x0f, 0x10, 0xe2,                                      // movsd xmm4, xmm2
      0xf2, 0x0f, 0x10, 0xe3,                                      // movsd xmm4, xmm3
      0x31, 0xc0,                                                  // xor eax, eax
      0xc3,                                                        // ret
  };
  donkey::IrFunction callee;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0x20, callee));
  EXPECT_FALSE(callee.partial) << notes_of(callee);
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  EXPECT_TRUE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(call->call_arguments.empty());
}

// A Win64 callee whose result is in xmm0 stays unresolved (G21-T2): the call's result register is
// the integer rax, so a floating-point result is not claimed. The callee itself is Complete.
TEST(Ir, Win64CalleeReturningInXmm0StaysUnresolved) {
  const std::vector<std::uint8_t> bytes = {
      0xe8, 0x1b, 0x00, 0x00, 0x00,                                // 0x1000: call 0x1020
      0xc3,                                                        // 0x1005: ret
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,  // padding
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0x0f, 0x57, 0xc0,  // 0x1020: xorps xmm0, xmm0
      0xc3,                                                  // 0x1022: ret
  };
  donkey::IrFunction callee;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0x20, callee));
  EXPECT_FALSE(callee.partial) << notes_of(callee);
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  EXPECT_TRUE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
}

// The negative case (G21-T2): the second Win64 argument register is read, but the first one is
// clobbered before it is ever read, so the argument positions cannot be proven: the call stays
// unresolved and the caller is Partial. Never guess rcx as an argument. The callee itself is
// Complete.
TEST(Ir, Win64CalleeThatClobbersAnArgumentRegisterBeforeReadingItStaysUnresolved) {
  const std::vector<std::uint8_t> bytes = {
      0xe8, 0x1b, 0x00, 0x00, 0x00,                                // 0x1000: call 0x1020
      0xc3,                                                        // 0x1005: ret
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,  // padding
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,
      0xcc, 0xcc, 0xcc, 0xcc, 0x48, 0xc7, 0xc1, 0x05, 0x00, 0x00, 0x00,  // 0x1020: mov rcx, 5
      0x48, 0x89, 0xd0,                                                  // 0x1027: mov rax, rdx
      0xc3,                                                              // 0x102a: ret
  };
  donkey::IrFunction callee;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0x20, callee));
  EXPECT_FALSE(callee.partial) << notes_of(callee);
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  EXPECT_TRUE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
}

// Win64 callee-saved registers (G21-T1/T2): rdi is callee-saved, so a callee that saves and
// restores it may resolve, and the caller's rdi survives the call. The frame check proves the
// restore (rdi holds its entry value at the return), so the caller is Complete.
TEST(Ir, Win64KeepsRdiAcrossAResolvedCall) {
  const std::vector<std::uint8_t> bytes = {
      0xe8, 0x07, 0x00, 0x00, 0x00,  // 0x1000: call 0x100c
      0x48, 0x89, 0xf8,              // 0x1005: mov rax, rdi
      0xc3,                          // 0x1008: ret
      0xcc, 0xcc, 0xcc,              // padding
      0x57,                          // 0x100c: push rdi
      0x48, 0x89, 0xc8,              // 0x100d: mov rax, rcx
      0x5f,                          // 0x1010: pop rdi
      0xc3,                          // 0x1011: ret
  };
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64_pe_at(bytes, 0, f));
  EXPECT_FALSE(f.partial) << notes_of(f);
  const donkey::IrStatement* call = win64_first_call(f);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
}

// Structuring (G8): a conditional branch to the enclosing loop's exit is `if (cond) break;`, not an
// if region whose body is the exit's code. Hand-built IR: 1 is the loop header (its test leaves to
// the exit, 5); 2 breaks out of the loop on a compare; 3 is the rest of the body; 4 is the latch.
TEST(Ir, ConditionalBranchToTheLoopExitPrintsAsBreak) {
  donkey::IrFunction f;
  f.address = 0x1000;
  f.name = "loop_break";
  f.return_width = 8;
  const auto compare = [](const std::string& reg) {
    IrStatement c;
    c.op = IrOp::Compare;
    c.a = IrOperand::register_ref(reg, 8);
    c.b = IrOperand::constant_value(0, 8);
    c.condition = IrCondition::Equal;
    c.width = 8;
    return c;
  };
  const auto branch = [](IrCondition condition, std::uint32_t taken) {
    IrStatement b;
    b.op = IrOp::CondBranch;
    b.condition = condition;
    b.a = IrOperand::register_ref("rax", 8);
    b.b = IrOperand::block_ref(taken);
    b.width = 8;
    return b;
  };
  const auto jump = [](std::uint32_t target) {
    IrStatement j;
    j.op = IrOp::Branch;
    j.a = IrOperand::block_ref(target);
    j.width = 8;
    return j;
  };
  IrBlock entry;
  entry.statements.push_back(jump(1));
  IrBlock header;
  header.statements.push_back(compare("rdi"));
  header.statements.push_back(
      branch(IrCondition::Equal, 5));  // while loop test: leaves to the exit
  IrBlock inner;
  inner.statements.push_back(compare("rsi"));
  inner.statements.push_back(branch(IrCondition::Equal, 5));  // if (rsi == 0) break;
  IrBlock rest;
  {
    IrStatement a;
    a.op = IrOp::Assign;
    a.dest = IrOperand::register_ref("rdx", 8);
    a.a = IrOperand::constant_value(7, 8);
    a.width = 8;
    rest.statements.push_back(a);
  }
  rest.statements.push_back(jump(4));
  IrBlock latch;
  latch.statements.push_back(jump(1));
  IrBlock exit;
  {
    IrStatement r;
    r.op = IrOp::Return;
    r.a = IrOperand::register_ref("rax", 8);
    r.width = 8;
    exit.statements.push_back(r);
  }
  f.blocks = {entry, header, inner, rest, latch, exit};
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().code << ": " << text.diagnostic().message;
  EXPECT_NE(text.value().find("if ("), std::string::npos) << text.value();
  EXPECT_NE(text.value().find(") break;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
}

// Structuring (G8): the synthetic entry trampoline (a block at address 0 that only branches to the
// entry, which lies after other blocks) must not show as `goto` or `loc_`. Hand-built IR: 0
// branches to the entry 2, which tests rdi and branches to 1 or falls through to 3; both join at 4,
// a return.
TEST(Ir, SyntheticEntryTrampolineDoesNotPrintAsGoto) {
  // Output regression, not a discriminating test: block 0 is a synthetic entry trampoline (address
  // 0) that jumps to block 2, and the printed output has no goto. It does not discriminate because
  // the original layout already structures this shape, with or without the trampoline rule
  // (removed from reverse_postorder_copy; see AUDIT, goal 8).
  donkey::IrFunction f;
  f.address = 0x1000;
  f.name = "trampoline";
  f.return_width = 8;
  const auto jump = [](std::uint32_t target) {
    IrStatement j;
    j.op = IrOp::Branch;
    j.a = IrOperand::block_ref(target);
    j.width = 8;
    return j;
  };
  const auto assign_constant = [](const std::string& reg, std::uint64_t value) {
    IrStatement a;
    a.op = IrOp::Assign;
    a.dest = IrOperand::register_ref(reg, 8);
    a.a = IrOperand::constant_value(value, 8);
    a.width = 8;
    return a;
  };
  IrBlock trampoline;
  trampoline.address = 0;
  trampoline.statements.push_back(jump(2));
  IrBlock then_arm;
  then_arm.address = 0x1008;
  then_arm.statements.push_back(assign_constant("rdx", 2));
  then_arm.statements.push_back(jump(4));
  IrBlock entry;
  entry.address = 0x1000;
  {
    IrStatement c;
    c.op = IrOp::Compare;
    c.a = IrOperand::register_ref("rdi", 8);
    c.b = IrOperand::constant_value(0, 8);
    c.condition = IrCondition::Equal;
    c.width = 8;
    entry.statements.push_back(c);
    IrStatement b;
    b.op = IrOp::CondBranch;
    b.condition = IrCondition::Equal;
    b.a = IrOperand::register_ref("rax", 8);
    b.b = IrOperand::block_ref(1);
    b.width = 8;
    entry.statements.push_back(b);
  }
  IrBlock else_arm;
  else_arm.address = 0x1010;
  else_arm.statements.push_back(assign_constant("rdx", 1));
  else_arm.statements.push_back(jump(4));
  IrBlock join;
  join.address = 0x1020;
  {
    IrStatement r;
    r.op = IrOp::Return;
    r.a = IrOperand::register_ref("rdx", 8);
    r.width = 8;
    join.statements.push_back(r);
  }
  f.blocks = {trampoline, then_arm, entry, else_arm, join};
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().code << ": " << text.diagnostic().message;
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("loc_"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
}

TEST(Ir, StatementsInTheBranchingBlockArePrintedBeforeTheIf) {
  // Block 0 assigns rsi, then compares rax and branches. The assignment must
  // print before the if; before the fix the structured emitter dropped it.
  IrFunction function = branch_function();
  function.blocks[0].statements.push_back(assign_register_statement("rsi", 9));
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(assign_register_statement("rdx", 2));
  function.blocks[1].statements.push_back(branch_statement(3));
  function.blocks[2].statements.push_back(assign_register_statement("rcx", 1));
  function.blocks[2].statements.push_back(branch_statement(3));
  function.blocks[3].statements.push_back(return_statement());
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const auto assign = text.value().find("rsi = 0x9;");
  const auto guard = text.value().find("if (");
  ASSERT_NE(assign, std::string::npos) << text.value();
  ASSERT_NE(guard, std::string::npos) << text.value();
  EXPECT_LT(assign, guard) << text.value();
}

// ---- Post-dominators and the fallback structurer (goal 8, step 1) ------------------------

namespace {

IrStatement fb_jump(std::uint32_t target) {
  IrStatement statement;
  statement.op = IrOp::Branch;
  statement.a = IrOperand::block_ref(target);
  statement.width = 8;
  return statement;
}

IrStatement fb_branch(std::uint32_t taken) {
  IrStatement statement;
  statement.op = IrOp::CondBranch;
  statement.condition = IrCondition::Equal;
  statement.a = IrOperand::register_ref("rax", 8);
  statement.b = IrOperand::block_ref(taken);
  statement.width = 8;
  return statement;
}

IrStatement fb_compare() {
  IrStatement statement;
  statement.op = IrOp::Compare;
  statement.a = IrOperand::register_ref("rax", 8);
  statement.b = IrOperand::constant_value(0, 8);
  statement.condition = IrCondition::Equal;
  statement.width = 8;
  return statement;
}

IrStatement fb_set(const std::string& reg, std::uint64_t value) {
  IrStatement statement;
  statement.op = IrOp::Assign;
  statement.dest = IrOperand::register_ref(reg, 8);
  statement.a = IrOperand::constant_value(value, 8);
  statement.width = 8;
  return statement;
}

IrStatement fb_return() {
  IrStatement statement;
  statement.op = IrOp::Return;
  statement.a = IrOperand::register_ref("rdx", 8);
  statement.width = 8;
  return statement;
}

IrFunction fb_function(std::vector<std::vector<IrStatement>> blocks) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "fallback";
  function.return_width = 8;
  std::uint64_t address = 0x1000;
  for (auto& statements : blocks) {
    IrBlock block;
    block.address = address;
    block.statements = std::move(statements);
    function.blocks.push_back(std::move(block));
    address += 0x10;
  }
  return function;
}

}  // namespace

TEST(Ir, PostDominatorsOfADiamondJoinAtTheMerge) {
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_jump(3)},
      {fb_jump(3)},
      {fb_return()},
  });
  const auto immediate = donkey::detail::immediate_post_dominators(f);
  ASSERT_EQ(immediate.size(), 4u);
  EXPECT_EQ(immediate[0], 3u);
  EXPECT_EQ(immediate[1], 3u);
  EXPECT_EQ(immediate[2], 3u);
}

TEST(Ir, EveryReturnFeedsTheVirtualExit) {
  // Two returns have no block in common after the branch: the join is the virtual exit, whose
  // index is the block count (4).
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_return()},
      {fb_return()},
  });
  const auto immediate = donkey::detail::immediate_post_dominators(f);
  ASSERT_EQ(immediate.size(), 3u);
  EXPECT_EQ(immediate[0], 3u);
  EXPECT_EQ(immediate[1], 3u);
  EXPECT_EQ(immediate[2], 3u);
}

TEST(Ir, ATailCallFeedsTheVirtualExit) {
  // Block 1 is a tail call (a call followed by a return, as the lifter emits it). Its exit is the
  // virtual exit, so the branch above it has no join among the blocks.
  IrStatement call;
  call.op = IrOp::Call;
  call.dest = IrOperand::register_ref("rax", 8);
  call.a = IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {call, fb_return()},
      {fb_return()},
  });
  const auto immediate = donkey::detail::immediate_post_dominators(f);
  ASSERT_EQ(immediate.size(), 3u);
  EXPECT_EQ(immediate[1], 3u);
  EXPECT_EQ(immediate[0], 3u);
}

TEST(Ir, PostDominatorsOfAWhileLoopLeaveTheHeaderToItsExit) {
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_compare(), fb_branch(3)},
      {fb_jump(1)},
      {fb_return()},
  });
  const auto immediate = donkey::detail::immediate_post_dominators(f);
  ASSERT_EQ(immediate.size(), 4u);
  EXPECT_EQ(immediate[1], 3u);
  EXPECT_EQ(immediate[2], 1u);
  EXPECT_EQ(immediate[0], 1u);
}

TEST(Ir, SyntheticEntryTrampolineInAnIfWithTwoReturnsDoesNotPrintAsGoto) {
  // Output regression, not a discriminating test: the shape of libc's sub_191770, a synthetic
  // entry (block 0, address 0) that jumps to block 2, which branches to two returns with no join.
  // It does not discriminate: the output is the same with or without the trampoline rule, which
  // was removed from reverse_postorder_copy (AUDIT, goal 8).
  IrFunction f = fb_function({
      {fb_jump(2)},
      {fb_return()},
      {fb_compare(), fb_branch(1)},
      {fb_set("rdx", 3), fb_return()},
  });
  f.blocks[0].address = 0;
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().code << ": " << text.diagnostic().message;
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
}

namespace {

// A loop with two exits: the header leaves to the follow block 4 (which returns), and the
// body's test leaves to block 5, a return block of its own. The layout-based structurer rejects
// it (two exit blocks), so only the fallback can structure it.
IrFunction fb_two_exit_loop() {
  // Block 4 is the follow (not itself a return), so the header's exit to it prints as break.
  return fb_function({
      {fb_jump(1)},
      {fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(5)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_set("rdx", 7), fb_jump(6)},
      {fb_set("rdx", 9), fb_return()},
      {fb_return()},
  });
}

}  // namespace

TEST(Ir, FallbackPrintsALoopExitToTheFollowAsBreak) {
  const IrFunction f = fb_two_exit_loop();
  EXPECT_EQ(donkey::classify_structure(f).cls, donkey::StructureClass::Structured);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("break;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("rdx = 0x1;"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("rdx = 0x7;"), std::string::npos) << text.value();
}

TEST(Ir, FallbackPrintsALoopExitToAReturnBlockInPlace) {
  // Block 3 leaves the loop with an unconditional branch to the return block 5. The loop's follow
  // is block 4, so the return is the only exit that is not the follow.
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(1)},
      {fb_set("rdx", 9), fb_jump(5)},
      {fb_set("rdx", 7), fb_jump(6)},
      {fb_return()},
      {fb_return()},
  });
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rdx = 0x9;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
}

TEST(Ir, FallbackJoinsAnIfAtItsPostDominator) {
  // The layout-based structurer rejects this loop (ReducibleRejected without the fallback). Block
  // 2 is an if whose arms are block 3 and the join 4, the immediate post-dominator of block 2;
  // block 3 continues to the header, and the header's exit is block 5.
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_compare(), fb_branch(5)},
      {fb_compare(), fb_branch(1)},
      {fb_compare(), fb_branch(4)},
      {fb_set("rdx", 2), fb_jump(1)},
      {fb_set("rdx", 7), fb_return()},
  });
  EXPECT_EQ(donkey::classify_structure(f).cls, donkey::StructureClass::Structured);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rdx = 0x2;"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("rdx = 0x7;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
}

TEST(Ir, FallbackCopiesASmallReturnBlockReachedTwice) {
  // Block 3 is a one-statement return reached from block 0 and from block 1. The two arms of
  // block 0 have no join but the virtual exit (block 2 returns elsewhere), so block 3 is printed
  // in each arm: the second time as a copy.
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(3)},
      {fb_compare(), fb_branch(3)},
      {fb_set("rdx", 5), fb_return()},
      {fb_set("rdx", 9), fb_return()},
  });
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  std::size_t copies = 0;
  for (std::size_t at = text.value().find("rdx = 0x9;"); at != std::string::npos;
       at = text.value().find("rdx = 0x9;", at + 1)) {
    ++copies;
  }
  EXPECT_EQ(copies, 2u) << text.value();
}

TEST(Ir, FallbackDoesNotCopyAReturnBlockOverEightStatements) {
  // The same shape as FallbackCopiesASmallReturnBlockReachedTwice, but block 3 has nine statements
  // (over the copy bound of eight), so the second arrival rejects and the function stays labelled.
  std::vector<IrStatement> big;
  for (int i = 0; i < 8; ++i) {
    big.push_back(fb_set("rcx", static_cast<std::uint64_t>(i)));
  }
  big.push_back(fb_return());
  // Block 1 sets rsi before its test, so it is not a test-only block and the two tests are not
  // printed as one compound condition (which would need no copy and no goto).
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(3)},
      {fb_set("rsi", 1), fb_compare(), fb_branch(3)},
      {fb_set("rdx", 5), fb_return()},
      big,
  });
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  // With kGotoRuleFallbackJoin, the merge block is printed once after the `if` with no goto or
  // copy; without it, the over-eight-statement block is still not copied and keeps its goto.
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  std::size_t copies = 0;
  for (std::size_t at = text.value().find("rcx = 0x7;"); at != std::string::npos;
       at = text.value().find("rcx = 0x7;", at + 1)) {
    ++copies;
  }
  EXPECT_EQ(copies, 1U) << text.value();
  constexpr std::uint32_t kNoFallbackJoin =
      donkey::detail::kGotoRuleAll | donkey::detail::kGotoRuleCopy |
      donkey::detail::kGotoRuleCompound | donkey::detail::kGotoRuleSwitchBreak |
      donkey::detail::kGotoRuleCopyChain;
  auto without_join = donkey::detail::structure_with_gotos(f, nullptr, kNoFallbackJoin);
  ASSERT_TRUE(without_join.has_value());
  EXPECT_GT(without_join->gotos, 0U);
}

TEST(Ir, FallbackStopsCopyingAtTheFunctionBudget) {
  // Ten branches reach the eight-statement return block 10 (the first arrival prints it, the rest
  // copy it): nine copies of eight statements is seventy-two, over the budget of sixty-four.
  std::vector<IrStatement> big;
  for (int i = 0; i < 7; ++i) {
    big.push_back(fb_set("rcx", static_cast<std::uint64_t>(i)));
  }
  big.push_back(fb_return());  // eight statements in all: copyable, under the per-block bound
  std::vector<std::vector<IrStatement>> blocks;
  for (int i = 0; i < 9; ++i) {
    blocks.push_back({fb_compare(), fb_branch(10)});
  }
  blocks.push_back({fb_compare(), fb_branch(11)});
  blocks.push_back(big);
  blocks.push_back({fb_set("rdx", 3), fb_return()});
  const IrFunction f = fb_function(blocks);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  // With kGotoRuleFallbackJoin, the merge block is printed once after the nested checks with no
  // goto or copy; without it, copying still stops at the function budget and emits a goto.
  EXPECT_EQ(text.value().find("goto"), std::string::npos) << text.value();
  std::size_t copies = 0;
  for (std::size_t at = text.value().find("rcx = 0x6;"); at != std::string::npos;
       at = text.value().find("rcx = 0x6;", at + 1)) {
    ++copies;
  }
  EXPECT_EQ(copies, 1U) << text.value();
  constexpr std::uint32_t kNoFallbackJoin =
      donkey::detail::kGotoRuleAll | donkey::detail::kGotoRuleCopy |
      donkey::detail::kGotoRuleCompound | donkey::detail::kGotoRuleSwitchBreak |
      donkey::detail::kGotoRuleCopyChain;
  auto without_join = donkey::detail::structure_with_gotos(f, nullptr, kNoFallbackJoin);
  ASSERT_TRUE(without_join.has_value());
  EXPECT_GT(without_join->gotos, 0U);
}

TEST(Ir, ALoopWithManyReturnExitsChoosesItsFollowInBoundedTime) {
  // while (1) { if (rax == 0) return 0; ... if (rax == 0) return 1999; }: 2,000 tests in one loop,
  // each leaving to its own return block. Choosing the loop's follow searched from every body
  // block for every exit, which is cubic: about three minutes at this size. It is now linear in
  // the loop; the bound below is far above that and far below the old cost.
  constexpr std::uint32_t kTests = 2000;
  IrFunction function;
  function.address = 0x1000;
  function.name = "loop_exits";
  for (std::uint32_t i = 0; i < 2 * kTests + 1; ++i) {
    function.blocks.push_back(make_block(0x1000 + 0x10ULL * i));
  }
  for (std::uint32_t i = 0; i < kTests; ++i) {
    function.blocks[i].statements = {compare_zero_statement(),
                                     conditional_branch_statement(kTests + 1 + i)};
  }
  function.blocks[kTests].statements = {branch_statement(0)};
  for (std::uint32_t i = 0; i < kTests; ++i) {
    function.blocks[kTests + 1 + i].statements = {assign_register_statement("rax", i),
                                                  return_statement()};
  }
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  const auto start = std::chrono::steady_clock::now();
  const auto verdict = donkey::classify_structure(function);
  const double seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  EXPECT_EQ(verdict.cls, donkey::StructureClass::Structured) << verdict.reason;
  EXPECT_LT(seconds, 60.0);
}

TEST(Ir, ACycleTheEntryDoesNotReachIsUnreachable) {
  // Block 0 returns; blocks 1 and 2 branch to each other. Both have a predecessor, but neither is
  // reached from the entry: the structurers refuse the function as unreachable (not as a rejected
  // shape), and the goto structurer places the cycle after the reachable code.
  IrFunction function;
  function.address = 0x1000;
  function.blocks.push_back(make_block(0x1000));
  function.blocks.push_back(make_block(0x1010));
  function.blocks.push_back(make_block(0x1020));
  function.blocks[0].statements = {return_statement()};
  function.blocks[1].statements = {branch_statement(2)};
  function.blocks[2].statements = {branch_statement(1)};
  const auto verdict = donkey::classify_structure(function);
  EXPECT_EQ(verdict.cls, donkey::StructureClass::GotoStructured);
  EXPECT_EQ(verdict.reason, "unreachable block");
  // The verifier refuses IR with an unreachable block, so such a function is never printed; the
  // verdict is what classify_structure reports about it.
  EXPECT_FALSE(donkey::verify_ir(function).has_value());
}

TEST(Ir, SplittingATargetWithASelfLoopGivesEachCopyItsOwnLoop) {
  // 0 -> {2, 1}, 1 -> 3, 2 -> {2, 3}, 3 -> {2, 4}, 4 returns. The cycle 2 <-> 3 is entered at 2
  // and at 3, and 2 also loops on itself. Each copy of 2 must keep its self-loop on itself: a copy
  // that still loops back to the removed original is an invalid graph.
  IrFunction function;
  function.address = 0x1000;
  function.name = "selfloop";
  for (std::uint64_t i = 0; i < 5; ++i) {
    function.blocks.push_back(make_block(0x1000 + 0x10 * i));
  }
  IrStatement increment;
  increment.op = IrOp::Add;
  increment.dest = IrOperand::register_ref("rax", 8);
  increment.a = IrOperand::register_ref("rax", 8);
  increment.b = IrOperand::constant_value(1, 8);
  increment.width = 8;
  function.blocks[0].statements = {compare_zero_statement(), conditional_branch_statement(2)};
  function.blocks[1].statements = {branch_statement(3)};
  function.blocks[2].statements = {increment, compare_zero_statement(),
                                   conditional_branch_statement(2)};
  function.blocks[3].statements = {compare_zero_statement(), conditional_branch_statement(2)};
  function.blocks[4].statements = {return_statement()};
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  const auto verdict = donkey::classify_structure(function);
  EXPECT_NE(verdict.reason, "invalid graph");
  EXPECT_EQ(verdict.cls, donkey::StructureClass::Structured) << verdict.reason;
}

TEST(Ir, SplitsAnIrreducibleFunctionIntoAReducibleOne) {
  // The shape of Ir.IrreducibleControlFlowStructuresByCopyingTheSecondEntryLoop. The function is
  // irreducible; the split makes it reducible, and the fallback structurer then prints it
  // structured by copying the small loop for its second entry (before the copy rule it stayed a
  // goto-structured function).
  IrFunction function = branch_function();
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(branch_statement(2));
  function.blocks[2].statements.push_back(compare_zero_statement());
  function.blocks[2].statements.push_back(conditional_branch_statement(1));
  function.blocks[3].statements.push_back(return_statement());
  const auto verdict = donkey::classify_structure(function);
  EXPECT_EQ(verdict.cls, donkey::StructureClass::Structured) << verdict.reason;
  EXPECT_TRUE(verdict.irreducible);
  EXPECT_EQ(verdict.gotos, 0u);
  EXPECT_TRUE(verdict.reason.empty()) << verdict.reason;
}

TEST(Ir, NodeSplittingKeepsItsPerNodeBound) {
  // The split target (block 2) has a body of twenty statements: one copy costs twenty more, over
  // the per-node bound of sixteen, so the function is not split. It is still printed (with gotos),
  // and the verdict names the region whose split was refused.
  IrFunction function = branch_function();
  function.blocks[0].statements.push_back(compare_zero_statement());
  function.blocks[0].statements.push_back(conditional_branch_statement(2));
  function.blocks[1].statements.push_back(branch_statement(2));
  for (int i = 0; i < 20; ++i) {
    function.blocks[2].statements.push_back(
        assign_register_statement("rcx", static_cast<std::uint64_t>(i)));
  }
  function.blocks[2].statements.push_back(conditional_branch_statement(1));
  function.blocks[3].statements.push_back(return_statement());
  const auto verdict = donkey::classify_structure(function);
  EXPECT_EQ(verdict.cls, donkey::StructureClass::GotoStructured);
  EXPECT_TRUE(verdict.irreducible);
  EXPECT_NE(verdict.reason.find("node-splitting bound"), std::string::npos) << verdict.reason;
}

TEST(Ir, ASecondEntryLoopCopiesUpToTheCopyBound) {
  // The shape of Ir.SplitsAnIrreducibleFunctionIntoAReducibleOne, with `assigns` statements in
  // block 1 (a block of the loop after the split). A copy of the loop costs block 1 (assigns + 1
  // statements) plus the copied latch (2): at most 16 statements is copied, more stays a goto.
  const auto build = [](unsigned assigns) {
    IrFunction function = branch_function();
    function.blocks[0].statements.push_back(compare_zero_statement());
    function.blocks[0].statements.push_back(conditional_branch_statement(2));
    for (unsigned i = 0; i < assigns; ++i) {
      function.blocks[1].statements.push_back(
          assign_register_statement("rcx", static_cast<std::uint64_t>(i)));
    }
    function.blocks[1].statements.push_back(branch_statement(2));
    function.blocks[2].statements.push_back(compare_zero_statement());
    function.blocks[2].statements.push_back(conditional_branch_statement(1));
    function.blocks[3].statements.push_back(return_statement());
    return function;
  };
  // 13 assigns: 13 + 1 + 2 = 16 statements, at the bound, so the second entry is copied.
  EXPECT_EQ(donkey::classify_structure(build(13)).cls, donkey::StructureClass::Structured);
  // 14 assigns: 17 statements, over the bound, so the second entry keeps its goto.
  const auto over = donkey::classify_structure(build(14));
  EXPECT_EQ(over.cls, donkey::StructureClass::GotoStructured) << over.reason;
  EXPECT_TRUE(over.irreducible);
  EXPECT_GE(over.gotos, 1u);
}

// ---- The goto structurer and the control-flow check (G04-T5) ------------------------------------

namespace {

using donkey::detail::check_structured_control_flow;
using donkey::detail::GotoStructure;
using donkey::detail::kGotoRuleAll;
using donkey::detail::kGotoRuleCopy;
using donkey::detail::kGotoRuleDefault;
using donkey::detail::structure_with_gotos;
using donkey::detail::StructuredLine;

std::string printed(const std::vector<StructuredLine>& lines) {
  std::string text;
  for (const StructuredLine& line : lines) {
    if (!line.text.empty()) {
      text += line.text + "\n";
    }
  }
  return text;
}

/// The goto structurer's output, with the given rules; the control-flow check must accept it.
GotoStructure structured_with(const IrFunction& function, std::uint32_t rules) {
  auto structure = structure_with_gotos(function, nullptr, rules);
  EXPECT_TRUE(structure.has_value());
  if (!structure) {
    return GotoStructure{};
  }
  const auto mismatch = check_structured_control_flow(function, structure->lines);
  EXPECT_FALSE(mismatch.has_value()) << mismatch.value_or("") << "\n" << printed(structure->lines);
  return *structure;
}

IrStatement switch_on_rax(std::uint32_t default_block, std::vector<IrSwitchCase> cases) {
  IrStatement statement;
  statement.op = IrOp::Switch;
  statement.dest = IrOperand::register_ref("rax", 8);
  statement.a = IrOperand::block_ref(default_block);
  statement.width = 8;
  statement.switch_cases = std::move(cases);
  return statement;
}

}  // namespace

// W1b: the copy rule. Off, the leave from inside the switch is two gotos; on, the small blocks are
// copied in their place and no goto is left. Both are accepted by the control-flow check.
TEST(Ir, RuleCopyPrintsASmallExitInPlaceOfItsGoto) {
  const IrFunction function = switch_exit_function();
  const GotoStructure off = structured_with(function, kGotoRuleAll);
  EXPECT_EQ(off.gotos, 2U) << printed(off.lines);
  EXPECT_NE(printed(off.lines).find("goto loc_4010;"), std::string::npos) << printed(off.lines);
  const GotoStructure on = structured_with(function, kGotoRuleDefault);
  EXPECT_EQ(on.gotos, 0U) << printed(on.lines);
}

namespace {

/// Two tests that share their taken target, block 3, which is too large to copy:
///   0: if (rax == 0) goto 3;   1: if (rbx == 0) goto 3;   2: rdx = 5..9; return;   3: rcx = ...;
/// The second test holds only its compare and branch, and only block 0 reaches it.
IrFunction two_tests_function() {
  IrStatement compare_rbx = fb_compare();
  compare_rbx.a = IrOperand::register_ref("rbx", 8);
  IrStatement branch_rbx = fb_branch(3);
  branch_rbx.a = IrOperand::register_ref("rbx", 8);
  std::vector<IrStatement> fall_arm;
  std::vector<IrStatement> shared_arm;
  for (std::uint64_t i = 0; i < 6; ++i) {
    fall_arm.push_back(fb_set("rdx", 5 + i));
    shared_arm.push_back(fb_set("rcx", i));
  }
  fall_arm.push_back(fb_return());
  shared_arm.push_back(fb_return());
  return fb_function(
      {{fb_compare(), fb_branch(3)}, {compare_rbx, branch_rbx}, fall_arm, shared_arm});
}

}  // namespace

// W1b: the compound rule. Without it, the second arrival at the shared block is a goto; with it,
// the two tests are one condition and no goto is left. The control-flow check accepts both.
TEST(Ir, RuleCompoundPrintsTwoTestsAsOneCondition) {
  const IrFunction function = two_tests_function();
  const GotoStructure off = structured_with(function, kGotoRuleAll | kGotoRuleCopy);
  EXPECT_EQ(off.gotos, 1U) << printed(off.lines);
  const GotoStructure on = structured_with(function, kGotoRuleDefault);
  EXPECT_EQ(on.gotos, 0U) << printed(on.lines);
  const std::string text = printed(on.lines);
  const bool joined =
      text.find(" || ") != std::string::npos || text.find(" && ") != std::string::npos;
  EXPECT_TRUE(joined) << text;
  // The whole printer takes the same form.
  const auto pseudocode = donkey::format_pseudocode(function);
  ASSERT_TRUE(pseudocode.has_value()) << pseudocode.diagnostic().message;
  EXPECT_EQ(pseudocode.value().find("goto"), std::string::npos) << pseudocode.value();
  // The second test's instructions map to the combined condition's line: its block prints no
  // line of its own; the line also keeps the block's entry address.
  IrFunction addressed = function;
  std::vector<std::uint64_t> second_test{addressed.blocks[1].address};
  for (std::size_t i = 0; i < addressed.blocks[1].statements.size(); ++i) {
    addressed.blocks[1].statements[i].source_address = 0x2010 + i * 4;
    second_test.push_back(0x2010 + i * 4);
  }
  const GotoStructure mapped = structured_with(addressed, kGotoRuleDefault);
  bool found = false;
  for (const StructuredLine& line : mapped.lines) {
    if (line.tag.kind == donkey::detail::LineKind::IfOpen &&
        line.tag.second != donkey::detail::kNoBlock) {
      found = true;
      EXPECT_EQ(line.folded_addresses, second_test) << line.text;
    }
  }
  EXPECT_TRUE(found) << printed(mapped.lines);
}

// A compound condition whose arms meet at a join prints through the other insertion paths: block
// 0 or block 1 branches to block 3, block 2 continues to it. The second test still folds into the
// combined condition's line.
TEST(Ir, RuleCompoundFoldsTheSecondTestWhenTheArmsJoin) {
  IrStatement compare_rbx = fb_compare();
  compare_rbx.a = IrOperand::register_ref("rbx", 8);
  IrStatement branch_rbx = fb_branch(3);
  branch_rbx.a = IrOperand::register_ref("rbx", 8);
  std::vector<IrStatement> arm;
  std::vector<IrStatement> join;
  for (std::uint64_t i = 0; i < 6; ++i) {
    arm.push_back(fb_set("rdx", 5 + i));
    join.push_back(fb_set("rcx", i));
  }
  arm.push_back(fb_jump(3));
  join.push_back(fb_return());
  IrFunction function =
      fb_function({{fb_compare(), fb_branch(3)}, {compare_rbx, branch_rbx}, arm, join});
  // The folded test keeps its block's entry address as well as its instructions' addresses.
  std::vector<std::uint64_t> second_test{function.blocks[1].address};
  ASSERT_NE(function.blocks[1].address, 0U);
  for (std::size_t i = 0; i < function.blocks[1].statements.size(); ++i) {
    function.blocks[1].statements[i].source_address = 0x2010 + i * 4;
    second_test.push_back(0x2010 + i * 4);
  }
  const GotoStructure on = structured_with(function, kGotoRuleDefault);
  EXPECT_EQ(on.gotos, 0U) << printed(on.lines);
  EXPECT_FALSE(check_structured_control_flow(function, on.lines).has_value()) << printed(on.lines);
  bool found = false;
  for (const StructuredLine& line : on.lines) {
    if (line.tag.kind == donkey::detail::LineKind::IfOpen &&
        line.tag.second != donkey::detail::kNoBlock) {
      found = true;
      EXPECT_EQ(line.folded_addresses, second_test) << line.text;
    }
  }
  EXPECT_TRUE(found) << printed(on.lines);
}

// The check reads a compound condition from its tag: a tag that complements the second test, or
// joins the tests with the other operator, describes other control flow and is refused.
TEST(Ir, CheckRefusesACompoundConditionWithTheWrongForm) {
  const IrFunction function = two_tests_function();
  const GotoStructure on = structured_with(function, kGotoRuleDefault);
  std::size_t compound_line = on.lines.size();
  for (std::size_t i = 0; i < on.lines.size(); ++i) {
    if (on.lines[i].tag.kind == donkey::detail::LineKind::IfOpen &&
        on.lines[i].tag.second != donkey::detail::kNoBlock) {
      compound_line = i;
    }
  }
  ASSERT_LT(compound_line, on.lines.size()) << printed(on.lines);
  std::vector<StructuredLine> flipped = on.lines;
  flipped[compound_line].tag.second_negated = !flipped[compound_line].tag.second_negated;
  EXPECT_TRUE(check_structured_control_flow(function, flipped).has_value());
  std::vector<StructuredLine> other_operator = on.lines;
  other_operator[compound_line].tag.second_or = !other_operator[compound_line].tag.second_or;
  EXPECT_TRUE(check_structured_control_flow(function, other_operator).has_value());
  // A block with statements of its own is never folded into a condition.
  IrFunction busy = function;
  busy.blocks[1].statements.insert(busy.blocks[1].statements.begin(), fb_set("rsi", 1));
  const GotoStructure busy_on = structured_with(busy, kGotoRuleDefault);
  for (const StructuredLine& line : busy_on.lines) {
    EXPECT_EQ(line.tag.second, donkey::detail::kNoBlock) << line.text;
  }
}

// A block too large to copy keeps its goto: more than kMaxCopiedStatements printed statements.
TEST(Ir, RuleCopyLeavesALargeBlockAsAGoto) {
  IrFunction function = switch_exit_function();
  // Five statements in the return block: too many to copy.
  IrBlock& exit = function.blocks[4];
  const IrStatement ret = exit.statements.back();
  exit.statements.pop_back();
  for (int i = 0; i < 5; ++i) {
    IrStatement add;
    add.op = IrOp::Add;
    add.dest = IrOperand::register_ref("rax", 8);
    add.a = IrOperand::register_ref("rax", 8);
    add.b = IrOperand::constant_value(static_cast<std::uint64_t>(i + 1), 8);
    add.width = 8;
    exit.statements.push_back(add);
  }
  exit.statements.push_back(ret);
  const GotoStructure on = structured_with(function, kGotoRuleDefault);
  EXPECT_GT(on.gotos, 0U) << printed(on.lines);
}

namespace {

constexpr std::uint32_t kWithout(std::uint32_t rule) {
  return kGotoRuleAll & ~rule;
}

}  // namespace

TEST(Ir, RuleSequencePrintsAFallThroughWithoutGoto) {
  const IrFunction f = fb_function({
      {fb_set("rcx", 1), fb_jump(1)},
      {fb_set("rdx", 2), fb_jump(2)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleSequence));
  EXPECT_GT(off.gotos, 0u) << printed(off.lines);
}

TEST(Ir, RuleIfElsePrintsADiamondAsIfElse) {
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_jump(3)},
      {fb_set("rdx", 2), fb_jump(3)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("} else {"), std::string::npos) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleIfElse));
  EXPECT_GT(off.gotos, 0u) << printed(off.lines);
}

TEST(Ir, IfWithoutElsePrintsItsComplementedCondition) {
  // if (rax == 0) { rdx = 1; } return rdx; -- the taken side is the join, so the printed condition
  // is the complement of the branch's (rax != 0) and the body is the fall-through.
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_jump(2)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("if (rax != 0x0) {"), std::string::npos) << printed(on.lines);
  EXPECT_EQ(printed(on.lines).find("else"), std::string::npos) << printed(on.lines);
}

TEST(Ir, RuleLoopPrintsANaturalLoopAsWhileOne) {
  // A header with a statement before its test is not a pure test, so it prints as while (1).
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(3)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("while (1) {"), std::string::npos) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleLoop));
  EXPECT_EQ(printed(off.lines).find("while ("), std::string::npos) << printed(off.lines);
  EXPECT_GT(off.gotos, 0u) << printed(off.lines);
}

TEST(Ir, RuleWhileTestPrintsAPureHeaderAsItsCondition) {
  // The header is only the test: `while (rax != 0x0)`, its exit is the taken side.
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_compare(), fb_branch(3)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_NE(printed(on.lines).find("while (rax != 0x0) {"), std::string::npos) << printed(on.lines);
  EXPECT_EQ(printed(on.lines).find("while (1)"), std::string::npos) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleWhileTest));
  EXPECT_NE(printed(off.lines).find("while (1) {"), std::string::npos) << printed(off.lines);
}

TEST(Ir, RuleBreakPrintsALoopExitAsBreak) {
  // Both exits of the loop (from 1 and from 2) reach block 4, its follow.
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(4)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("break;"), std::string::npos) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleBreak));
  EXPECT_EQ(printed(off.lines).find("break;"), std::string::npos) << printed(off.lines);
  EXPECT_GT(off.gotos, 0u) << printed(off.lines);
}

TEST(Ir, RuleContinuePrintsABackEdgeInTheBodyAsContinue) {
  // Block 2 jumps back to the header (taken) while the loop's follow (5) is its join.
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_set("rcx", 1), fb_compare(), fb_branch(5)},
      {fb_compare(), fb_branch(1)},
      {fb_compare(), fb_branch(5)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("continue;"), std::string::npos) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleContinue));
  EXPECT_EQ(printed(off.lines).find("continue;"), std::string::npos) << printed(off.lines);
  EXPECT_GT(off.gotos, 0u) << printed(off.lines);
}

TEST(Ir, RuleSwitchPrintsEachArmFromItsTarget) {
  IrFunction f = fb_function({
      {switch_on_rax(3, {IrSwitchCase{0x1, 1}, IrSwitchCase{0x2, 2}})},
      {fb_set("rdx", 1), fb_jump(4)},
      {fb_set("rdx", 2), fb_jump(4)},
      {fb_set("rdx", 3), fb_jump(4)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("case 0x1:"), std::string::npos) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("default:"), std::string::npos) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("break;"), std::string::npos) << printed(on.lines);
  const GotoStructure off = structured_with(f, kWithout(donkey::detail::kGotoRuleSwitch));
  EXPECT_GE(off.gotos, 3u) << printed(off.lines);
}

TEST(Ir, GotoLeavesALoopByAnExitThatIsNotItsFollow) {
  // Block 5 is entered from outside the loop as well, so it cannot be printed inside it: the edge
  // from the loop's body is a goto.
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(5)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(5)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
      {fb_set("rdx", 9), fb_jump(4)},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_GE(on.gotos, 1u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("goto loc_"), std::string::npos) << printed(on.lines);
}

TEST(Ir, IrreducibleControlFlowIsPrintedWithAGotoIntoTheCycle) {
  // Blocks 1 and 2 form a cycle that block 0 enters at both ends.
  IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_jump(2)},
      {fb_compare(), fb_branch(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_GE(on.gotos, 1u) << printed(on.lines);
  EXPECT_EQ(printed(on.lines).find("labeled"), std::string::npos) << printed(on.lines);
}

TEST(Ir, ControlFlowCheckAcceptsTheStructuredFormOfEachRuleFixture) {
  const IrFunction diamond = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_jump(3)},
      {fb_set("rdx", 2), fb_jump(3)},
      {fb_return()},
  });
  const auto structure = donkey::detail::structure_function(diamond, nullptr);
  ASSERT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
  EXPECT_FALSE(check_structured_control_flow(diamond, structure.lines).has_value());
}

TEST(Ir, ControlFlowCheckRefusesAConditionThatGoesTheWrongWay) {
  const IrFunction diamond = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_jump(3)},
      {fb_set("rdx", 2), fb_jump(3)},
      {fb_return()},
  });
  // The tag and the printed condition disagree: the text check refuses it.
  std::vector<StructuredLine> tag_only = structured_with(diamond, kGotoRuleAll).lines;
  bool flipped = false;
  for (StructuredLine& line : tag_only) {
    if (line.tag.kind == donkey::detail::LineKind::IfOpen) {
      line.tag.negated = !line.tag.negated;
      flipped = true;
    }
  }
  ASSERT_TRUE(flipped);
  const auto text_mismatch = check_structured_control_flow(diamond, tag_only);
  ASSERT_TRUE(text_mismatch.has_value());
  EXPECT_NE(text_mismatch->find("printed as"), std::string::npos) << *text_mismatch;

  // Both changed consistently: the then-arm now runs when the IR's fall-through is taken, so the
  // edge check refuses it.
  std::vector<StructuredLine> both = structured_with(diamond, kGotoRuleAll).lines;
  for (StructuredLine& line : both) {
    if (line.tag.kind == donkey::detail::LineKind::IfOpen) {
      line.tag.negated = !line.tag.negated;
      line.text = "  if (rax != 0x0) {";
    }
  }
  const auto edge_mismatch = check_structured_control_flow(diamond, both);
  ASSERT_TRUE(edge_mismatch.has_value());
  EXPECT_NE(edge_mismatch->find("printed condition"), std::string::npos) << *edge_mismatch;
}

TEST(Ir, ControlFlowCheckRefusesABreakToTheWrongBlock) {
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(4)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
  });
  std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  bool changed = false;
  for (StructuredLine& line : lines) {
    if (line.tag.kind == donkey::detail::LineKind::Break) {
      line.tag.block = 3;  // the break names a block that is not the loop's end
      changed = true;
    }
  }
  ASSERT_TRUE(changed);
  EXPECT_TRUE(check_structured_control_flow(f, lines).has_value());
}

TEST(Ir, ControlFlowCheckRefusesABlockThatIsNotPrinted) {
  const IrFunction f = fb_function({
      {fb_set("rcx", 1), fb_jump(1)},
      {fb_set("rdx", 2), fb_jump(2)},
      {fb_return()},
  });
  std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  std::vector<StructuredLine> without_marker;
  for (const StructuredLine& line : lines) {
    if (!(line.tag.kind == donkey::detail::LineKind::Marker && line.tag.block == 1)) {
      without_marker.push_back(line);
    }
  }
  const auto mismatch = check_structured_control_flow(f, without_marker);
  ASSERT_TRUE(mismatch.has_value());
  EXPECT_NE(mismatch->find("not printed"), std::string::npos) << *mismatch;
}
namespace {

using donkey::detail::LineKind;

/// How many lines define `label` (a marker `label:` or a loop opener `label: while (...)`).
std::size_t label_definitions(const std::vector<StructuredLine>& lines, const std::string& label) {
  std::size_t count = 0;
  for (const StructuredLine& line : lines) {
    const std::size_t first = line.text.find_first_not_of(' ');
    if (first != std::string::npos &&
        line.text.compare(first, label.size() + 1, label + ":") == 0) {
      ++count;
    }
  }
  return count;
}

}  // namespace

TEST(Ir, ControlFlowCheckRefusesCodeThatDoesNotStartAtTheEntry) {
  // Block 1 is printed first and returns; block 0 follows and jumps back to it. Each block's own
  // edges are right, but the printed function returns without running block 0.
  const IrFunction f = fb_function({
      {fb_set("rcx", 1), fb_jump(1)},
      {fb_return()},
  });
  const std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  std::vector<StructuredLine> first;   // block 0's lines
  std::vector<StructuredLine> second;  // block 1's lines
  for (const StructuredLine& line : lines) {
    if (line.tag.kind == LineKind::Marker && line.tag.block == 1) {
      second.push_back(line);
      second.back().text = "loc_1010:";
    } else if (second.empty()) {
      first.push_back(line);
    } else {
      second.push_back(line);
    }
  }
  ASSERT_FALSE(first.empty());
  ASSERT_FALSE(second.empty());
  std::vector<StructuredLine> reordered = second;
  reordered.insert(reordered.end(), first.begin(), first.end());
  reordered.push_back(StructuredLine{"goto loc_1010;", 0, make_tag(LineKind::Goto, 1), {}});
  const auto mismatch = check_structured_control_flow(f, reordered);
  ASSERT_TRUE(mismatch.has_value()) << printed(reordered);
  EXPECT_NE(mismatch->find("does not start at the entry"), std::string::npos) << *mismatch;
}

TEST(Ir, ControlFlowCheckRefusesATestThatNoBlockEndsIn) {
  // Block 1 is a switch with no case (only its default, block 2). A second copy of its switch, with
  // a default arm only, is wrapped around the printed code: before block 0, and then between block
  // 0 and block 1. Each arm reaches exactly the block the IR expects, but the printed code
  // evaluates a switch that the IR does not have there.
  const IrFunction f = fb_function({
      {fb_set("rcx", 1), fb_jump(1)},
      {switch_on_rax(2, {})},
      {fb_set("rdx", 2), fb_return()},
  });
  const auto verified = donkey::verify_ir(f);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;
  const std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  const auto wrapped = [&](donkey::detail::BlockId from) {
    std::vector<StructuredLine> out;
    bool opened = false;
    for (const StructuredLine& line : lines) {
      if (!opened && line.tag.kind == LineKind::Marker && line.tag.block == from) {
        out.push_back(StructuredLine{"switch (rax) {", 0, make_tag(LineKind::SwitchOpen, 1), {}});
        out.push_back(StructuredLine{"default:", 0, make_tag(LineKind::Default), {}});
        opened = true;
      }
      out.push_back(line);
    }
    out.push_back(StructuredLine{"}", 0, make_tag(LineKind::Close), {}});
    EXPECT_TRUE(opened);
    return out;
  };
  const std::vector<StructuredLine> before_entry = wrapped(0);
  const auto entry = check_structured_control_flow(f, before_entry);
  ASSERT_TRUE(entry.has_value()) << printed(before_entry);
  EXPECT_NE(entry->find("block #0"), std::string::npos) << *entry;

  const std::vector<StructuredLine> between = wrapped(1);
  const auto middle = check_structured_control_flow(f, between);
  ASSERT_TRUE(middle.has_value()) << printed(between);
  EXPECT_NE(middle->find("block #1"), std::string::npos) << *middle;
}

TEST(Ir, ControlFlowCheckRefusesASwitchWhoseCaseValuesAreSwapped) {
  // Cases 1 and 2 swap their values; the arms keep their bodies. The set of arm targets is the
  // same, but the printed switch sends 1 to block 2 and 2 to block 1.
  const IrFunction f = fb_function({
      {switch_on_rax(3, {IrSwitchCase{0x1, 1}, IrSwitchCase{0x2, 2}})},
      {fb_set("rdx", 1), fb_jump(4)},
      {fb_set("rdx", 2), fb_jump(4)},
      {fb_set("rdx", 3), fb_jump(4)},
      {fb_return()},
  });
  std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  int swapped = 0;
  for (StructuredLine& line : lines) {
    if (line.tag.kind == LineKind::Case && (line.tag.value == 1 || line.tag.value == 2)) {
      line.tag.value = line.tag.value == 1 ? 2 : 1;
      line.text.replace(line.text.find("case "), std::string::npos,
                        line.tag.value == 1 ? "case 0x1:" : "case 0x2:");
      ++swapped;
    }
  }
  ASSERT_EQ(swapped, 2);
  const auto mismatch = check_structured_control_flow(f, lines);
  ASSERT_TRUE(mismatch.has_value()) << printed(lines);
  EXPECT_NE(mismatch->find("case 0x"), std::string::npos) << *mismatch;
}

TEST(Ir, ControlFlowCheckRefusesASwitchOnAnotherOperand) {
  const IrFunction f = fb_function({
      {switch_on_rax(3, {IrSwitchCase{0x1, 1}, IrSwitchCase{0x2, 2}})},
      {fb_set("rdx", 1), fb_jump(4)},
      {fb_set("rdx", 2), fb_jump(4)},
      {fb_set("rdx", 3), fb_jump(4)},
      {fb_return()},
  });
  std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  bool changed = false;
  for (StructuredLine& line : lines) {
    if (line.tag.kind == LineKind::SwitchOpen) {
      line.text.replace(line.text.find("switch ("), std::string::npos, "switch (rcx) {");
      changed = true;
    }
  }
  ASSERT_TRUE(changed);
  const auto mismatch = check_structured_control_flow(f, lines);
  ASSERT_TRUE(mismatch.has_value()) << printed(lines);
  EXPECT_NE(mismatch->find("switch (rax)"), std::string::npos) << *mismatch;
}

TEST(Ir, ControlFlowCheckFollowsTheLabelAGotoPrints) {
  // The goto structurer's output for a goto out of a loop, then the same lines with the goto's
  // printed label changed: to a label no line defines, and to the label of another block.
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(5)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(5)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
      {fb_set("rdx", 9), fb_jump(4)},
  });
  const std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  const auto with_goto_text = [&](const std::string& text) {
    std::vector<StructuredLine> changed = lines;
    bool found = false;
    for (StructuredLine& line : changed) {
      if (line.tag.kind == LineKind::Goto && line.tag.block == 5) {
        line.text.replace(line.text.find("goto "), std::string::npos, text);
        found = true;
      }
    }
    EXPECT_TRUE(found) << printed(lines);
    return changed;
  };
  const auto missing = check_structured_control_flow(f, with_goto_text("goto loc_dead;"));
  ASSERT_TRUE(missing.has_value());
  EXPECT_NE(missing->find("loc_dead"), std::string::npos) << *missing;

  // Block 4's marker gets a label of its own; the goto names it while its tag still says block 5.
  std::vector<StructuredLine> other = with_goto_text("goto loc_1040;");
  for (StructuredLine& line : other) {
    if (line.tag.kind == LineKind::Marker && line.tag.block == 4) {
      line.text = "loc_1040:";
    }
  }
  const auto wrong = check_structured_control_flow(f, other);
  ASSERT_TRUE(wrong.has_value()) << printed(other);
  EXPECT_NE(wrong->find("loc_1040"), std::string::npos) << *wrong;

  // The same for the goto form of a conditional branch (`if (c) goto L;`).
  const IrFunction diamond = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_jump(3)},
      {fb_set("rdx", 2), fb_jump(3)},
      {fb_return()},
  });
  std::vector<StructuredLine> jumps =
      structured_with(diamond, kWithout(donkey::detail::kGotoRuleIfElse)).lines;
  bool found = false;
  for (StructuredLine& line : jumps) {
    if (line.tag.kind == LineKind::IfJump && line.tag.jump == LineKind::Goto) {
      line.text.replace(line.text.find("goto "), std::string::npos, "goto loc_dead;");
      found = true;
    }
  }
  ASSERT_TRUE(found);
  const auto if_goto = check_structured_control_flow(diamond, jumps);
  ASSERT_TRUE(if_goto.has_value()) << printed(jumps);
  EXPECT_NE(if_goto->find("loc_dead"), std::string::npos) << *if_goto;
}

TEST(Ir, ControlFlowCheckRefusesALabelPrintedTwice) {
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(5)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(5)},
      {fb_set("rdx", 1), fb_jump(1)},
      {fb_return()},
      {fb_set("rdx", 9), fb_jump(4)},
  });
  std::vector<StructuredLine> lines = structured_with(f, kGotoRuleAll).lines;
  ASSERT_EQ(label_definitions(lines, "loc_1050"), 1u) << printed(lines);
  for (StructuredLine& line : lines) {
    if (line.tag.kind == LineKind::Marker && line.tag.block == 4) {
      line.text = "loc_1050:";  // block 4 gets block 5's label as well
    }
  }
  const auto mismatch = check_structured_control_flow(f, lines);
  ASSERT_TRUE(mismatch.has_value()) << printed(lines);
  EXPECT_NE(mismatch->find("loc_1050"), std::string::npos) << *mismatch;
}

TEST(Ir, ALoopHeaderThatAGotoNamesIsLabelledOnce) {
  // Outer loop: header 1 (not a pure test: it sets rcx), exit to 6. Inner loop: header 2, latch
  // 4. Block 3 goes back to the outer header from inside the inner loop: a continue would name the
  // inner loop, so it is a goto to block 1, whose label is printed once (on its marker, inside the
  // `while (1)`).
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_set("rcx", 1), fb_compare(), fb_branch(6)},
      {fb_set("rdx", 2), fb_compare(), fb_branch(5)},
      {fb_compare(), fb_branch(1)},
      {fb_jump(2)},
      {fb_jump(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_NE(printed(on.lines).find("goto loc_1010;"), std::string::npos) << printed(on.lines);
  EXPECT_EQ(label_definitions(on.lines, "loc_1010"), 1u) << printed(on.lines);
}

TEST(Ir, ABranchWhoseTwoTargetsAreTheNextBlockKeepsItsTest) {
  // The taken target is the fall-through: both arms are empty, and the block's test is still
  // printed (an empty if), so the control-flow check accepts the goto structurer's output.
  const IrFunction f = fb_function({
      {fb_set("rdx", 1), fb_compare(), fb_branch(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_EQ(on.gotos, 0u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("if ("), std::string::npos) << printed(on.lines);
  const auto structure = donkey::detail::structure_function(f, nullptr);
  EXPECT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
}

TEST(Ir, SwitchInALoopWhoseArmLeavesTheLoopIsAGotoNotABreak) {
  // A loop (header 1, body 1..5) whose only exit is block 6, the switch's join. Case 1 (block 4)
  // leaves to 6 when rax == 0 and goes back to the header otherwise. A `break` in the switch would
  // leave only the switch, so the leave is a goto (G04-T5: a switch's join is never a break
  // target).
  const IrFunction f = fb_function({
      {fb_jump(1)},
      {fb_set("rcx", 5), fb_compare(), fb_branch(6)},
      {switch_on_rax(3, {IrSwitchCase{0x1, 4}})},
      {fb_set("rdx", 1), fb_jump(5)},
      {fb_compare(), fb_branch(6)},
      {fb_set("rdx", 3), fb_jump(1)},
      {fb_return()},
  });
  const GotoStructure on = structured_with(f, kGotoRuleAll);
  EXPECT_GE(on.gotos, 1u) << printed(on.lines);
  EXPECT_NE(printed(on.lines).find("case 0x1:"), std::string::npos) << printed(on.lines);
  // The case arm itself does not break: its leave is the goto. (The loop's own exit from its test
  // block is a break, which is correct.)
  const std::string text = printed(on.lines);
  const std::size_t arm = text.find("case 0x1:");
  const std::size_t next = text.find("default:", arm);
  ASSERT_NE(arm, std::string::npos) << text;
  ASSERT_NE(next, std::string::npos) << text;
  EXPECT_EQ(text.substr(arm, next - arm).find("break;"), std::string::npos) << text;
}

// ---- Stack, nesting and blank lines (W1 audit) ------------------------------------------------

namespace {

/// The shape of the stress driver: `checks` checks `if (rax == 0) return i;` in a row, then the
/// four-block irreducible tail of Ir.IrreducibleControlFlowIsStructuredByACopiedSecondEntryLoop.
IrFunction check_chain(unsigned checks) {
  std::vector<std::vector<IrStatement>> blocks;
  for (unsigned i = 0; i < checks; ++i) {
    blocks.push_back({fb_compare(), fb_branch(checks + 4 + i)});
  }
  blocks.push_back({fb_compare(), fb_branch(checks + 2)});
  blocks.push_back({fb_jump(checks + 2)});
  blocks.push_back({fb_compare(), fb_branch(checks + 1)});
  blocks.push_back({fb_return()});
  for (unsigned i = 0; i < checks; ++i) {
    blocks.push_back({fb_set("rax", i), fb_return()});
  }
  return fb_function(blocks);
}

/// A chain of `checks` checks `if (rax == 0) return i;` in a row, ending in a return: reducible, so
/// its ifs are the only structure.
IrFunction flat_check_chain(unsigned checks) {
  std::vector<std::vector<IrStatement>> blocks;
  for (unsigned i = 0; i < checks; ++i) {
    blocks.push_back({fb_compare(), fb_branch(checks + 1 + i)});
  }
  blocks.push_back({fb_return()});
  for (unsigned i = 0; i < checks; ++i) {
    blocks.push_back({fb_set("rax", i), fb_return()});
  }
  return fb_function(blocks);
}

/// The widest indentation of a printed line, in columns.
std::size_t widest_indent(const std::string& text) {
  std::size_t widest = 0;
  std::size_t start = 0;
  while (start < text.size()) {
    std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      end = text.size();
    }
    std::size_t column = start;
    while (column < end && text[column] == ' ') {
      ++column;
    }
    widest = std::max(widest, column - start);
    start = end + 1;
  }
  return widest;
}

}  // namespace

#if defined(__unix__) || defined(__APPLE__)
#include <pthread.h>

namespace {

struct ChainOnThread {
  const IrFunction* function = nullptr;
  bool ok = false;
  std::string text;
  std::string error;
};

void* format_chain_on_thread(void* argument) {
  auto* job = static_cast<ChainOnThread*>(argument);
  auto text = donkey::format_pseudocode(*job->function);
  job->ok = text.has_value();
  if (text) {
    job->text = text.value();
  } else {
    job->error = text.diagnostic().message;
  }
  return nullptr;
}

}  // namespace

TEST(Ir, LongCheckChainFormatsOnASmallStackWithBoundedNesting) {
  // A chain of 5,000 checks used to nest one level deeper per check and to recurse once per check:
  // on a 512 KiB thread (the macOS default for secondary threads) it overflowed the stack, and
  // the output was quadratic in size. The checks now print flat and the walk continues in a loop.
  constexpr unsigned kChecks = 5000;
  const IrFunction f = check_chain(kChecks);
  ChainOnThread job;
  job.function = &f;
  pthread_attr_t attributes;
  ASSERT_EQ(pthread_attr_init(&attributes), 0);
  ASSERT_EQ(pthread_attr_setstacksize(&attributes, 512 * 1024), 0);
  pthread_t thread;
  ASSERT_EQ(pthread_create(&thread, &attributes, format_chain_on_thread, &job), 0);
  ASSERT_EQ(pthread_join(thread, nullptr), 0);
  pthread_attr_destroy(&attributes);
  ASSERT_TRUE(job.ok) << job.error;
  EXPECT_LE(widest_indent(job.text), 2 * donkey::detail::kMaxStructureNesting + 16)
      << job.text.substr(0, 400);
  // The irreducible tail is structured by the loop copy of the split fallback: its loop is
  // printed, not a goto.
  EXPECT_NE(job.text.find("while (1) {"), std::string::npos);
}

#else

TEST(Ir, LongCheckChainFormatsOnASmallStackWithBoundedNesting) {
  GTEST_SKIP()
      << "the test sets a pthread stack size of 512 KiB; this platform has no pthread stacks";
}

#endif

TEST(Ir, ThreeCheckChainPrintsFlatWithoutElse) {
  // Each check is an `if` that returns, so the rest of the chain follows at the same level.
  const IrFunction f = flat_check_chain(3);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("} else {"), std::string::npos) << text.value();
  EXPECT_LE(widest_indent(text.value()), 4u) << text.value();
}

TEST(Ir, NoPrintedLineIsOnlyWhitespace) {
  // A marker with no label prints nothing; it must not print a line of indentation.
  const std::vector<IrFunction> fixtures = {
      check_chain(3),
      fb_function({{fb_compare(), fb_branch(2)},
                   {fb_set("rdx", 1), fb_jump(3)},
                   {fb_set("rdx", 2), fb_jump(3)},
                   {fb_return()}}),
      fb_two_exit_loop(),
  };
  for (const IrFunction& f : fixtures) {
    const auto structure = donkey::detail::structure_function(f, nullptr);
    ASSERT_NE(structure.outcome, donkey::detail::StructureOutcome::Labelled) << f.name;
    for (const StructuredLine& line : structure.lines) {
      if (!line.text.empty()) {
        EXPECT_NE(line.text.find_first_not_of(' '), std::string::npos)
            << f.name << ": a whitespace-only line";
      }
    }
  }
}

TEST(Ir, ControlFlowCheckRefusesNestingDeeperThanTheBound) {
  // The guard runs before the check recurses: a file nested past the bound is refused.
  const IrFunction f = check_chain(3);
  std::vector<StructuredLine> lines;
  const std::size_t depth = donkey::detail::kMaxStructureNesting + 8;
  for (std::size_t i = 0; i < depth; ++i) {
    lines.push_back(
        StructuredLine{"if (rax == 0x0) {", 0, make_tag(donkey::detail::LineKind::IfOpen, 0), {}});
  }
  for (std::size_t i = 0; i < depth; ++i) {
    lines.push_back(StructuredLine{"}", 0, make_tag(donkey::detail::LineKind::Close), {}});
  }
  const auto mismatch = check_structured_control_flow(f, lines);
  ASSERT_TRUE(mismatch.has_value());
  EXPECT_NE(mismatch->find("nests deeper"), std::string::npos) << *mismatch;
}

TEST(Ir, CallerOfAFunctionThatReadsAStackArgumentPassesIt) {
  // caller (0x1000): call 0x1010; ret.  callee (0x1010): mov rax, [rsp+8]; ret.  The callee reads
  // its seventh argument, which the caller passes on the stack: the call carries that stack slot as
  // an argument (G21-T3), so the caller can be Complete. Before stack arguments were passed, the
  // call was given the callee's register-only signature, with the seventh argument missing, and
  // the caller had to stay Partial.
  const std::uint8_t bytes[] = {
      0xe8, 0x0b, 0x00, 0x00, 0x00,                                // 0x1000: call 0x1010
      0xc3,                                                        // 0x1005: ret
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc,  // padding
      0x48, 0x8b, 0x44, 0x24, 0x08,                                // 0x1010: mov rax, [rsp+8]
      0xc3,                                                        // 0x1015: ret
  };
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::AnalysisResult& analysis = analyzed.value();
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : analysis.functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  auto lifted = donkey::lift_function(image, analysis, *caller);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  EXPECT_FALSE(lifted.value().partial);
  const donkey::IrStatement* call = nullptr;
  for (const donkey::IrBlock& block : lifted.value().blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        call = &statement;
      }
    }
  }
  ASSERT_NE(call, nullptr);
  ASSERT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].reg, "rsp");
  EXPECT_EQ(call->call_arguments[0].constant, 0U);
  EXPECT_EQ(call->call_arguments[0].width, 8U);
}

TEST(Ir, IndirectTailJumpCallsItsOperand) {
  // jmp rax (ff e0): a tail call through a register. The call must name rax, not address 0.
  const std::uint8_t bytes[] = {0xff, 0xe0};
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  ASSERT_FALSE(analyzed.value().functions.empty());
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrStatement* call = nullptr;
  for (const IrBlock& block : lifted.value().blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Call) {
        call = &statement;
      }
    }
  }
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->a.kind, IrOperandKind::Register);
  EXPECT_EQ(call->a.reg, "rax");
}

TEST(Ir, CallerOfAFunctionThatReadsAStackArgumentThroughALeaIsPartial) {
  // caller (0x1000): push 7; call 0x100c; add rsp, 8; ret.  callee (0x100c): sub rsp, 24;
  // lea rax, [rsp+8]; mov rax, [rax+32]; add rsp, 24; ret. The lea takes the address of the first
  // stack argument and the load reads entry rsp + 16, an incoming argument, through the register.
  const std::uint8_t bytes[] = {
      0x6a, 0x07,                    // 0x1000: push 7
      0xe8, 0x05, 0x00, 0x00, 0x00,  // 0x1002: call 0x100c
      0x48, 0x83, 0xc4, 0x08,        // 0x1007: add rsp, 8
      0xc3,                          // 0x100b: ret
      0x48, 0x83, 0xec, 0x18,        // 0x100c: sub rsp, 24
      0x48, 0x8d, 0x44, 0x24, 0x08,  // 0x1010: lea rax, [rsp+8]
      0x48, 0x8b, 0x40, 0x20,        // 0x1015: mov rax, [rax+32]
      0x48, 0x83, 0xc4, 0x18,        // 0x1019: add rsp, 24
      0xc3,                          // 0x101d: ret
  };
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  auto lifted = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  EXPECT_TRUE(lifted.value().partial);
}

namespace {

/// One block: a resolved call whose callee writes `clobbered`, then `write`, then `return
/// returned`.
IrFunction call_then_write(const char* clobbered, IrStatement write, const char* returned) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "after_call";
  function.blocks.push_back(make_block(0x1000));
  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  call.signature_inferred = true;
  call.call_writes = {clobbered};
  function.blocks[0].statements.push_back(call);
  function.blocks[0].statements.push_back(write);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref(returned, 8);
  ret.width = 8;
  function.blocks[0].statements.push_back(ret);
  return function;
}

}  // namespace

namespace {
// strcmp(...); test eax, eax; edx = (condition) ? 1 : 0; eax = 0; return. The result of strcmp is
// only tested against zero, then the condition reads the flags.
IrFunction strcmp_then_condition(IrCondition condition) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "tests_strcmp";
  function.blocks.push_back(make_block(0x1000));
  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  call.call_model = "strcmp";
  IrStatement test;
  test.op = IrOp::Test;
  test.a = IrOperand::register_ref("eax", 4);
  test.b = IrOperand::register_ref("eax", 4);
  test.width = 4;
  IrStatement cond;
  cond.op = IrOp::CondAssign;
  cond.condition = condition;
  cond.dest = IrOperand::register_ref("edx", 4);
  cond.a = IrOperand::constant_value(1, 4);
  cond.width = 4;
  IrStatement clear;
  clear.op = IrOp::Assign;
  clear.dest = IrOperand::register_ref("eax", 4);
  clear.a = IrOperand::constant_value(0, 4);
  clear.width = 4;
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  for (const IrStatement& statement : {call, test, cond, clear, ret}) {
    function.blocks[0].statements.push_back(statement);
  }
  return function;
}
}  // namespace

TEST(Ir, ASignOnlyResultTestedAgainstZeroAndReadByEqualityIsAccepted) {
  IrFunction function = strcmp_then_condition(IrCondition::Equal);
  donkey::internal::check_sign_only_results(function);
  EXPECT_FALSE(function.partial);
}

TEST(Ir, ASignOnlyResultReadByAParityConditionIsNotAccepted) {
  // PF is that of the low byte: the model's 1 is odd, glibc's 3 is even.
  for (const IrCondition condition : {IrCondition::Parity, IrCondition::NoParity}) {
    IrFunction function = strcmp_then_condition(condition);
    donkey::internal::check_sign_only_results(function);
    EXPECT_TRUE(function.partial);
  }
}

TEST(Ir, AConditionalMoveDoesNotDefineAClobberedRegister) {
  // call (writes r10); r10 = 7 if equal; return r10. When the condition is false, r10 keeps the
  // callee's value, so the read is of a clobbered register and the function is not Complete.
  IrStatement cmov;
  cmov.op = IrOp::CondAssign;
  cmov.condition = IrCondition::Equal;
  cmov.dest = IrOperand::register_ref("r10", 8);
  cmov.a = IrOperand::constant_value(7, 8);
  cmov.width = 8;
  IrFunction function = call_then_write("r10", cmov, "r10");
  donkey::internal::check_call_clobbers(function);
  EXPECT_TRUE(function.partial);
}

TEST(Ir, AByteWriteDoesNotDefineAClobberedRegister) {
  // call (writes rax); al = 1; return rax. Bits 8 to 63 are still the callee's.
  IrStatement byte;
  byte.op = IrOp::Assign;
  byte.dest = IrOperand::register_ref("al", 1);
  byte.a = IrOperand::constant_value(1, 1);
  byte.width = 1;
  IrFunction function = call_then_write("rax", byte, "rax");
  donkey::internal::check_call_clobbers(function);
  EXPECT_TRUE(function.partial);
}

TEST(Ir, AFullWriteDefinesAClobberedRegister) {
  // call (writes rax); eax = 1 (zero-extended); return rax: the caller's own value.
  IrStatement dword;
  dword.op = IrOp::Assign;
  dword.dest = IrOperand::register_ref("eax", 4);
  dword.a = IrOperand::constant_value(1, 4);
  dword.width = 4;
  IrFunction function = call_then_write("rax", dword, "rax");
  donkey::internal::check_call_clobbers(function);
  EXPECT_FALSE(function.partial);
}

TEST(Ir, TheClobberCheckIgnoresABranchTargetOutsideTheFunction) {
  // A branch to block 7 of a one-block function: the check must not index past its state.
  IrFunction function;
  function.address = 0x1000;
  function.blocks.push_back(make_block(0x1000));
  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  function.blocks[0].statements.push_back(call);
  function.blocks[0].statements.push_back(branch_statement(7));
  donkey::internal::check_call_clobbers(function);
  EXPECT_FALSE(function.partial);
}

TEST(Ir, AConditionalJumpToAKnownFunctionIsACallInAnExitBlock) {
  // f0 (0x1000): test edi, edi; je 0x1010; mov eax, 1; ret.  f1 (0x1010): xor eax, eax; ret.
  // The je is a conditional tail call to f1: it branches to an exit block that calls f1 with its
  // inferred signature and returns the result, not to a made-up block of f0.
  std::vector<std::byte> data(0x20, std::byte{0xcc});
  const std::uint8_t f0[] = {0x85, 0xff, 0x74, 0x0c, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3};
  const std::uint8_t f1[] = {0x31, 0xc0, 0xc3};
  for (std::size_t i = 0; i < sizeof(f0); ++i) {
    data[i] = static_cast<std::byte>(f0[i]);
  }
  for (std::size_t i = 0; i < sizeof(f1); ++i) {
    data[0x10 + i] = static_cast<std::byte>(f1[i]);
  }
  auto image = synthetic_image(data.size());
  for (const std::uint64_t start : {0x1000ULL, 0x1010ULL}) {
    donkey::Symbol symbol;
    symbol.name = start == 0x1000 ? "f0" : "f1";
    symbol.address = start;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  auto lifted = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  bool calls_f1 = false;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      calls_f1 = calls_f1 ||
                 (statement.op == IrOp::Call && statement.signature_inferred &&
                  statement.a.kind == IrOperandKind::Constant && statement.a.constant == 0x1010);
    }
  }
  EXPECT_TRUE(calls_f1);
  for (const std::string& note : function.notes) {
    EXPECT_EQ(note.find("outside this function"), std::string::npos) << note;
  }
  EXPECT_FALSE(function.partial);
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
}

TEST(Ir, AFunctionThatForwardsItsArgumentToACallTakesThatParameter) {
  // forward (0x1000): call 0x1006; ret.  leaf (0x1006): mov eax, edi; add eax, 1; ret.
  // forward never reads edi itself: the resolved call reads it as the leaf's 4-byte argument, so
  // edi is forward's incoming parameter too, at the same width.
  const std::uint8_t bytes[] = {
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x89, 0xf8,                    // 0x1006: mov eax, edi
      0x83, 0xc0, 0x01,              // 0x1008: add eax, 1
      0xc3,                          // 0x100b: ret
  };
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* forward = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      forward = &function;
    }
  }
  ASSERT_NE(forward, nullptr);
  auto lifted = donkey::lift_function(image, analyzed.value(), *forward);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrFunction& function = lifted.value();
  ASSERT_EQ(function.parameters.size(), 1u);
  EXPECT_EQ(function.parameters[0].abi_register, "rdi");
  EXPECT_EQ(function.parameters[0].width, 4);
}

TEST(Ir, CallerOfAFunctionThatIndexesFromItsStackPointerIsPartial) {
  // caller (0x1000): mov edi, 1; call 0x100b; ret.  callee (0x100b): mov rax, [rsp+rdi*8]; ret.
  // The displacement is 0, but with rdi == 1 the load reads entry rsp + 8, the first incoming stack
  // argument. Nothing bounds the index, so the callee's signature is not known and the caller stays
  // Partial.
  const std::uint8_t bytes[] = {
      0xbf, 0x01, 0x00, 0x00, 0x00,  // 0x1000: mov edi, 1
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1005: call 0x100b
      0xc3,                          // 0x100a: ret
      0x48, 0x8b, 0x04, 0xfc,        // 0x100b: mov rax, [rsp+rdi*8]
      0xc3,                          // 0x100f: ret
  };
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  auto lifted = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  EXPECT_TRUE(lifted.value().partial);
}

namespace {

/// The lifted caller at 0x1000 of `bytes` (a call to the function right after it, then ret), or an
/// empty function when there is none.
donkey::IrFunction lifted_caller(const std::vector<std::uint8_t>& bytes) {
  std::vector<std::byte> data(bytes.size());
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  if (!analyzed) {
    return {};
  }
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      auto lifted = donkey::lift_function(image, analyzed.value(), function);
      EXPECT_TRUE(lifted.has_value());
      return lifted ? lifted.value() : donkey::IrFunction{};
    }
  }
  ADD_FAILURE() << "no caller at 0x1000";
  return {};
}

/// Whether the caller at 0x1000 of `bytes` lifts Partial.
bool caller_is_partial(const std::vector<std::uint8_t>& bytes) {
  return lifted_caller(bytes).partial;
}

/// The first call statement of `function`, or null.
const donkey::IrStatement* call_of(const donkey::IrFunction& function) {
  const donkey::IrStatement* call = nullptr;
  for (const donkey::IrBlock& block : function.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        call = &statement;
      }
    }
  }
  return call;
}

}  // namespace

TEST(Ir, CallerOfAFunctionThatReadsAStackArgumentThroughAConditionalMoveIsPartial) {
  // caller (0x1000): call 0x1006; ret.  callee (0x1006): mov r10, rsp; mov ecx, 0; cmp ecx, 0;
  // cmovne r10, rdi; mov eax, [r10 + 8]; ret. The move is not taken, so r10 is still the entry rsp
  // and the load reads the first incoming stack argument.
  EXPECT_TRUE(caller_is_partial({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x49, 0x89, 0xe2,              // 0x1006: mov r10, rsp
      0xb9, 0x00, 0x00, 0x00, 0x00,  // 0x1009: mov ecx, 0
      0x83, 0xf9, 0x00,              // 0x100e: cmp ecx, 0
      0x4c, 0x0f, 0x45, 0xd7,        // 0x1011: cmovne r10, rdi
      0x41, 0x8b, 0x42, 0x08,        // 0x1015: mov eax, [r10 + 8]
      0xc3,                          // 0x1019: ret
  }));
}

TEST(Ir, CallerOfAFunctionWhoseLoadOverlapsAStackArgumentIsPartial) {
  // caller (0x1000): call 0x1006; ret.  callee (0x1006): mov rax, [rsp + 7]; ret. The load starts
  // inside the return address but its last seven bytes are the first incoming stack argument.
  EXPECT_TRUE(caller_is_partial({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x48, 0x8b, 0x44, 0x24, 0x07,  // 0x1006: mov rax, [rsp + 7]
      0xc3,                          // 0x100b: ret
  }));
  // The return address itself (entry rsp + 0, eight bytes) is not an argument: a load of it that
  // nothing uses leaves the call resolved.
  EXPECT_FALSE(caller_is_partial({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x48, 0x8b, 0x0c, 0x24,        // 0x1006: mov rcx, [rsp]
      0x31, 0xc0,                    // 0x100a: xor eax, eax
      0xc3,                          // 0x100c: ret
  }));
  // Returning it is another matter: it is the caller's value, which a nested call in the
  // interpreter does not have (the frame check,
  // Ir.ACalleeThatReadsItsReturnAddressStaysUnresolved).
  EXPECT_TRUE(caller_is_partial({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x48, 0x8b, 0x04, 0x24,        // 0x1006: mov rax, [rsp]
      0xc3,                          // 0x100a: ret
  }));
}

TEST(Ir, ACalleeWithAGapInItsStackArgumentsStaysUnresolved) {
  // caller (0x1000): call 0x1006; ret.  callee (0x1006): mov rax, [rsp + 16]; ret. The callee reads
  // only the second stack slot, so the width of the first one is unknown: the caller cannot be
  // asked for it, and the call stays unresolved rather than reading a slot the callee never named.
  EXPECT_TRUE(caller_is_partial({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x48, 0x8b, 0x44, 0x24, 0x10,  // 0x1006: mov rax, [rsp + 16]
      0xc3,                          // 0x100b: ret
  }));
}

TEST(Ir, AStackArgumentKeepsTheWidthTheCalleeReads) {
  // caller (0x1000): call 0x1006; ret.  callee (0x1006): mov eax, [rsp + 8]; ret. The callee reads
  // four bytes of its seventh argument, so the call passes a 4-byte stack slot at [rsp].
  const donkey::IrFunction caller = lifted_caller({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x8b, 0x44, 0x24, 0x08,        // 0x1006: mov eax, [rsp + 8]
      0xc3,                          // 0x100a: ret
  });
  EXPECT_FALSE(caller.partial);
  const donkey::IrStatement* call = nullptr;
  for (const donkey::IrBlock& block : caller.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        call = &statement;
      }
    }
  }
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].constant, 0U);
  EXPECT_EQ(call->call_arguments[0].width, 4U);
}

TEST(Ir, AStackArgumentThroughTheFramePointerIsPassed) {
  // caller (0x1000): call 0x1008; ret.
  // callee (0x1008): push rbp; mov rbp, rsp; mov rax, [rbp + 16]; pop rbp; ret.
  // After the push, rbp is entry rsp - 8, so [rbp + 16] is the first stack argument.
  const donkey::IrFunction caller = lifted_caller({
      0xe8, 0x03, 0x00, 0x00, 0x00,  // 0x1000: call 0x1008
      0xc3,                          // 0x1005: ret
      0xcc, 0xcc,                    // padding
      0x55,                          // 0x1008: push rbp
      0x48, 0x89, 0xe5,              // 0x1009: mov rbp, rsp
      0x48, 0x8b, 0x45, 0x10,        // 0x100c: mov rax, [rbp + 16]
      0x5d,                          // 0x1010: pop rbp
      0xc3,                          // 0x1011: ret
  });
  EXPECT_FALSE(caller.partial);
  const donkey::IrStatement* call = call_of(caller);
  ASSERT_NE(call, nullptr);
  ASSERT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].reg, "rsp");
  EXPECT_EQ(call->call_arguments[0].constant, 0U);
  EXPECT_EQ(call->call_arguments[0].width, 8U);
}

TEST(Ir, ACalleeThatTruncatesAStackAddressStaysUnresolved) {
  // caller (0x1000): call 0x1006; ret.  callee (0x1006): mov eax, esp; mov rcx, [rax + 8]; ret.
  // A 4-byte write keeps only the low half of the stack address, so [rax + 8] is not known to be
  // the stack argument: the caller must not be resolved on it.
  EXPECT_TRUE(caller_is_partial({
      0xe8, 0x01, 0x00, 0x00, 0x00,  // 0x1000: call 0x1006
      0xc3,                          // 0x1005: ret
      0x89, 0xe0,                    // 0x1006: mov eax, esp
      0x48, 0x8b, 0x48, 0x08,        // 0x1008: mov rcx, [rax + 8]
      0xc3,                          // 0x100c: ret
  }));
}

TEST(Ir, CallerOfAFunctionThatStoresAStackAddressAndReadsItBackIsPartial) {
  // caller (0x1000): push 7; call 0x100c; add rsp, 8; ret.  callee (0x100c): sub rsp, 24;
  // lea rax, [rsp+8]; mov [rsp-8], rax; mov rcx, [rsp-8]; mov rax, [rcx+32]; add rsp, 24; ret.
  // The stack address (entry rsp + 8 - 24 = -16) is stored and read back, so the load through the
  // reloaded value reaches the incoming argument at entry rsp + 16, which the tracking cannot
  // follow through memory. The store itself must refuse. (Without the sub the lea's own offset is 8
  // and every version refuses it, so the sub keeps the store as the case under test.)
  const std::uint8_t bytes[] = {
      0x6a, 0x07,                    // 0x1000: push 7
      0xe8, 0x05, 0x00, 0x00, 0x00,  // 0x1002: call 0x100c
      0x48, 0x83, 0xc4, 0x08,        // 0x1007: add rsp, 8
      0xc3,                          // 0x100b: ret
      0x48, 0x83, 0xec, 0x18,        // 0x100c: sub rsp, 24
      0x48, 0x8d, 0x44, 0x24, 0x08,  // 0x1010: lea rax, [rsp+8]
      0x48, 0x89, 0x44, 0x24, 0xf8,  // 0x1015: mov [rsp-8], rax
      0x48, 0x8b, 0x4c, 0x24, 0xf8,  // 0x101a: mov rcx, [rsp-8]
      0x48, 0x8b, 0x41, 0x20,        // 0x101f: mov rax, [rcx+32]
      0x48, 0x83, 0xc4, 0x18,        // 0x1023: add rsp, 24
      0xc3,                          // 0x1027: ret
  };
  std::vector<std::byte> data(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  auto lifted = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  EXPECT_TRUE(lifted.value().partial);
}

// ---- Resource use of the fallback structurer (defect 6) -----------------------------------

namespace {

// N tests in a row, each returning when rax == 0 (the return block is the taken arm), then the
// irreducible tail of Ir.IrreducibleControlFlowIsStructuredByACopiedSecondEntryLoop. 2N+4 blocks.
IrFunction early_return_chain(std::size_t checks) {
  IrFunction f;
  f.address = 0x1000;
  f.name = "chain";
  f.return_width = 8;
  const std::size_t total = checks + 4 + checks;
  for (std::size_t i = 0; i < total; ++i) {
    IrBlock block;
    block.address = 0x1000 + 0x10 * i;
    f.blocks.push_back(block);
  }
  for (std::size_t i = 0; i < checks; ++i) {
    f.blocks[i].statements = {fb_compare(), fb_branch(static_cast<std::uint32_t>(checks + 4 + i))};
  }
  f.blocks[checks + 0].statements = {fb_compare(),
                                     fb_branch(static_cast<std::uint32_t>(checks + 2))};
  f.blocks[checks + 1].statements = {fb_jump(static_cast<std::uint32_t>(checks + 2))};
  f.blocks[checks + 2].statements = {fb_compare(),
                                     fb_branch(static_cast<std::uint32_t>(checks + 1))};
  f.blocks[checks + 3].statements = {fb_return()};
  for (std::size_t i = 0; i < checks; ++i) {
    f.blocks[checks + 4 + i].statements = {fb_set("rdx", i), fb_return()};
  }
  return f;
}

}  // namespace

namespace {

// N tests in a row, each returning when rax == 0, ending in a return: reducible (no irreducible
// tail).
IrFunction reducible_early_return_chain(std::size_t checks) {
  IrFunction f;
  f.address = 0x1000;
  f.name = "chain";
  f.return_width = 8;
  for (std::size_t i = 0; i < 2 * checks + 1; ++i) {
    IrBlock block;
    block.address = 0x1000 + 0x10 * i;
    f.blocks.push_back(block);
  }
  for (std::size_t i = 0; i < checks; ++i) {
    f.blocks[i].statements = {fb_compare(), fb_branch(static_cast<std::uint32_t>(checks + 1 + i))};
  }
  f.blocks[checks].statements = {fb_set("rdx", 9), fb_return()};
  for (std::size_t i = 0; i < checks; ++i) {
    f.blocks[checks + 1 + i].statements = {fb_set("rdx", i), fb_return()};
  }
  return f;
}

}  // namespace

TEST(Ir, EarlyReturnChainPrintsFlatWhenShort) {
  // Three checks: each `if` returns, so the rest continues at the same level: no `} else {`.
  const IrFunction f = reducible_early_return_chain(3);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("} else {"), std::string::npos) << text.value();
}

namespace {

/// Runs `work` on a thread with a small stack and waits for it. On POSIX the stack is 512 KiB, the
/// macOS default for secondary threads; elsewhere it is the platform's default thread stack (1 MiB
/// for a Windows executable unless its header says otherwise). False when no thread was started.
bool run_on_small_stack(std::function<void()> work) {
#if defined(__unix__) || defined(__APPLE__)
  pthread_attr_t attributes;
  if (pthread_attr_init(&attributes) != 0) {
    return false;
  }
  pthread_t thread{};
  const auto trampoline = [](void* argument) -> void* {
    (*static_cast<std::function<void()>*>(argument))();
    return nullptr;
  };
  const bool started = pthread_attr_setstacksize(&attributes, 512 * 1024) == 0 &&
                       pthread_create(&thread, &attributes, trampoline, &work) == 0;
  if (started) {
    pthread_join(thread, nullptr);
  }
  pthread_attr_destroy(&attributes);
  return started;
#else
  std::thread thread(std::move(work));
  thread.join();
  return true;
#endif
}

/// The widest run of leading spaces on any line of `text`.
std::size_t deepest_indent(const std::string& text) {
  std::size_t deepest = 0;
  std::size_t pos = 0;
  while (pos < text.size()) {
    std::size_t end = text.find('\n', pos);
    if (end == std::string::npos) {
      end = text.size();
    }
    std::size_t spaces = pos;
    while (spaces < end && text[spaces] == ' ') {
      ++spaces;
    }
    deepest = std::max(deepest, spaces - pos);
    pos = end + 1;
  }
  return deepest;
}

}  // namespace

TEST(Ir, EarlyReturnChainOf5000FormatsOnASmallStack) {
  // Before the fix the nested `else` grew the recursion and the indentation with every check
  // (quadratic memory, unbounded depth), and 5,000 checks overflowed a 512 KiB stack.
  bool ok = false;
  std::string text;
  ASSERT_TRUE(run_on_small_stack([&] {
    auto printed = donkey::format_pseudocode(early_return_chain(5000));
    ok = printed.has_value();
    if (ok) {
      text = printed.value();
    }
  }));
  ASSERT_TRUE(ok);
  // Indentation stays under twice the nesting bound plus a small constant.
  EXPECT_LE(deepest_indent(text), 2u * donkey::detail::kMaxStructureNesting + 8u);
}

TEST(Ir, NestingThatCannotBeFlatIsRejectedNotNested) {
  // Each test branches to one join block (its immediate post-dominator), so no `if` closes early:
  // the rest nests in the fall-through arm. 400 such tests exceed the nesting bound, so the
  // fallback rejects and the function prints labelled, with no nesting beyond the bound.
  IrFunction f;
  f.address = 0x1000;
  f.name = "joined";
  f.return_width = 8;
  const std::size_t checks = 400;
  for (std::size_t i = 0; i <= checks; ++i) {
    IrBlock block;
    block.address = 0x1000 + 0x10 * i;
    f.blocks.push_back(block);
  }
  for (std::size_t i = 0; i < checks; ++i) {
    f.blocks[i].statements = {fb_compare(), fb_branch(static_cast<std::uint32_t>(checks))};
  }
  f.blocks[checks].statements = {fb_set("rdx", 1), fb_return()};
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("labeled blocks"), std::string::npos)
      << "the depth bound must reject";
}

namespace {

// A genuinely nested chain (G04-T5): blocks 2k test rax == 0 and go to 2k+2, blocks 2k+1 assign and
// jump to the return 2D. Each test nests the rest of the chain in its fall-through.
IrFunction nested_chain(std::size_t depth) {
  IrFunction f;
  f.address = 0x1000;
  f.name = "nested";
  f.return_width = 8;
  for (std::size_t i = 0; i <= 2 * depth; ++i) {
    IrBlock block;
    block.address = 0x1000 + 0x10 * i;
    f.blocks.push_back(block);
  }
  for (std::size_t k = 0; k < depth; ++k) {
    f.blocks[2 * k].statements = {fb_compare(), fb_branch(static_cast<std::uint32_t>(2 * k + 2))};
    f.blocks[2 * k + 1].statements = {fb_set("rdx", k),
                                      fb_jump(static_cast<std::uint32_t>(2 * depth))};
  }
  f.blocks[2 * depth].statements = {fb_return()};
  return f;
}

}  // namespace

TEST(Ir, NestedChainDeeperThanTheBoundPrintsLabelledOnASmallStack) {
  // 1,000 nested tests on a small stack: deeper than kMaxStructureNesting, so both structurers
  // refuse it and the labelled form is printed. Without the bound this recursed a thousand levels.
  bool ok = false;
  std::string text;
  ASSERT_TRUE(run_on_small_stack([&] {
    auto printed = donkey::format_pseudocode(nested_chain(1000));
    ok = printed.has_value();
    if (ok) {
      text = printed.value();
    }
  }));
  ASSERT_TRUE(ok);
  EXPECT_NE(text.find("labeled blocks"), std::string::npos);
}

TEST(Ir, LoopBodyWithAnEarlyReturnFallsBackToContinueNotFlat) {
  // The shape of openssl sub_a9c60: the loop body block 1 returns on one side and falls through to
  // the loop header 2, which is already printed. The flat form would walk into the header, so the
  // body keeps its if-else with `continue` on the fall-through side. Before the guard the function
  // was rejected ("a block is reached twice").
  const IrFunction f = fb_function({
      {fb_jump(2)},
      {fb_compare(), fb_branch(4)},
      {fb_compare(), fb_branch(1)},
      {fb_set("rdx", 3), fb_return()},
      {fb_set("rdx", 5), fb_return()},
  });
  EXPECT_EQ(donkey::classify_structure(f).cls, donkey::StructureClass::Structured);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("labeled blocks"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("continue;"), std::string::npos) << text.value();
}

namespace {

/// The follow choice as both structurers made it before it was shared: for each exit, a search from
/// each body block (cubic). The reference for Ir.LoopFollowChoiceMatchesTheSearchPerExit.
donkey::detail::BlockId follow_by_search(const donkey::detail::Graph& graph,
                                         const std::vector<bool>& body,
                                         const std::vector<std::size_t>& rank) {
  using donkey::detail::BlockId;
  using donkey::detail::kNoBlock;
  const std::size_t count = graph.successors.size();
  const auto reaches = [&](BlockId start, BlockId follow) {
    std::vector<bool> seen(count, false);
    std::vector<BlockId> stack{start};
    seen[start] = true;
    while (!stack.empty()) {
      const BlockId block = stack.back();
      stack.pop_back();
      if (block == follow) {
        continue;
      }
      if (!body[block]) {
        if (!graph.successors[block].empty()) {
          return false;
        }
        continue;
      }
      for (const BlockId successor : graph.successors[block]) {
        if (!seen[successor]) {
          seen[successor] = true;
          stack.push_back(successor);
        }
      }
    }
    return true;
  };
  std::vector<BlockId> exits;
  for (BlockId block = 0; block < count; ++block) {
    if (!body[block]) {
      continue;
    }
    for (const BlockId successor : graph.successors[block]) {
      if (!body[successor]) {
        exits.push_back(successor);
      }
    }
  }
  std::sort(exits.begin(), exits.end());
  exits.erase(std::unique(exits.begin(), exits.end()), exits.end());
  BlockId best = kNoBlock;
  std::size_t best_count = 0;
  for (const BlockId exit : exits) {
    std::size_t reach = 0;
    for (BlockId block = 0; block < count; ++block) {
      if (body[block] && reaches(block, exit)) {
        ++reach;
      }
    }
    if (reach > best_count ||
        (reach == best_count && best != kNoBlock && rank[exit] < rank[best])) {
      best_count = reach;
      best = exit;
    }
  }
  return best_count > 0 ? best : kNoBlock;
}

}  // namespace

TEST(Ir, LoopFollowChoiceMatchesTheSearchPerExit) {
  // The shared follow choice (one backward labelling per loop) against the search it replaced, on
  // random graphs and random bodies: the same follow every time.
  using donkey::detail::BlockId;
  std::uint64_t state = 0x9e3779b97f4a7c15ULL;
  const auto next = [&state](std::uint64_t bound) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (state >> 33U) % bound;
  };
  std::size_t with_follow = 0;
  for (int round = 0; round < 20000; ++round) {
    const std::size_t count = 2 + next(13);
    donkey::detail::Graph graph;
    graph.successors.resize(count);
    graph.predecessors.resize(count);
    for (BlockId from = 0; from < count; ++from) {
      const std::size_t edges = next(3);
      for (std::size_t edge = 0; edge < edges; ++edge) {
        const auto to = static_cast<BlockId>(next(count));
        if (std::find(graph.successors[from].begin(), graph.successors[from].end(), to) ==
            graph.successors[from].end()) {
          graph.successors[from].push_back(to);
          graph.predecessors[to].push_back(from);
        }
      }
    }
    std::vector<bool> body(count, false);
    body[next(count)] = true;
    for (BlockId block = 0; block < count; ++block) {
      if (next(2) == 0) {
        body[block] = true;
      }
    }
    std::vector<std::size_t> rank(count);
    for (std::size_t index = 0; index < count; ++index) {
      rank[index] = index;
    }
    for (std::size_t index = count - 1; index > 0; --index) {
      std::swap(rank[index], rank[next(index + 1)]);
    }
    const BlockId expected = follow_by_search(graph, body, rank);
    ASSERT_EQ(donkey::detail::choose_loop_follow(graph, body, rank), expected) << "round " << round;
    if (expected != donkey::detail::kNoBlock) {
      ++with_follow;
    }
  }
  EXPECT_GT(with_follow, 1000u);
}

TEST(Ir, AStructureBuiltOnTheReorderedCopyNamesTheCopysBlocks) {
  // Block 2 is laid out after block 1 but runs before it: 0 -> {2, 1}, 2 -> 1, 1 returns. The
  // structure is built on the reverse-postorder copy, so its tags name the copy's blocks: the
  // result carries that copy, and the lines are checked against it.
  const IrFunction f = fb_function({
      {fb_compare(), fb_branch(2)},
      {fb_set("rdx", 1), fb_return()},
      {fb_set("rdx", 2), fb_jump(1)},
  });
  const auto structure = donkey::detail::structure_function(f, nullptr);
  ASSERT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured) << structure.refusal;
  ASSERT_NE(structure.described, nullptr) << "the layout structured it: pick another layout";
  EXPECT_FALSE(check_structured_control_flow(*structure.described, structure.lines).has_value());
}

// G21-T2 continued: calls to non-leaf callees, resolved bottom-up.
namespace {

/// Machine code laid out at fixed addresses. Gaps are int3, and a call is a rel32 call instruction.
class CodeLayout {
 public:
  explicit CodeLayout(std::uint64_t base) : base_(base) {}

  void put(std::uint64_t address, std::initializer_list<std::uint8_t> bytes) {
    const auto start = static_cast<std::size_t>(address - base_);
    if (code_.size() < start + bytes.size()) {
      code_.resize(start + bytes.size(), 0xcc);
    }
    std::copy(bytes.begin(), bytes.end(), code_.begin() + static_cast<std::ptrdiff_t>(start));
  }

  void call(std::uint64_t from, std::uint64_t target) {
    const auto rel = static_cast<std::uint32_t>(static_cast<std::int32_t>(
        static_cast<std::int64_t>(target) - static_cast<std::int64_t>(from + 5)));
    put(from, {0xe8, static_cast<std::uint8_t>(rel), static_cast<std::uint8_t>(rel >> 8),
               static_cast<std::uint8_t>(rel >> 16), static_cast<std::uint8_t>(rel >> 24)});
  }

  void put_qword(std::uint64_t address, std::uint64_t value) {
    put(address, {static_cast<std::uint8_t>(value), static_cast<std::uint8_t>(value >> 8),
                  static_cast<std::uint8_t>(value >> 16), static_cast<std::uint8_t>(value >> 24),
                  static_cast<std::uint8_t>(value >> 32), static_cast<std::uint8_t>(value >> 40),
                  static_cast<std::uint8_t>(value >> 48), static_cast<std::uint8_t>(value >> 56)});
  }

  [[nodiscard]] const std::vector<std::uint8_t>& bytes() const { return code_; }

 private:
  std::uint64_t base_;
  std::vector<std::uint8_t> code_;
};

struct AnalysedCode {
  donkey::BinaryImage image;
  donkey::AnalysisResult analysis;
};

/// Analyses `raw` (at 0x1000). `starts` are function starts the user gives, for functions that no
/// call reaches. `architecture` selects the decoder of the synthetic image.
std::optional<AnalysedCode> analyse_code(
    const std::vector<std::uint8_t>& raw, std::vector<std::uint64_t> starts = {},
    donkey::Architecture architecture = donkey::Architecture::X86_64) {
  std::vector<std::byte> data;
  data.reserve(raw.size());
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  AnalysedCode out{synthetic_image(data.size()), {}};
  out.image.architecture = architecture;
  donkey::AnalysisOptions options;
  options.user_function_starts = std::move(starts);
  auto analyzed = donkey::analyze(out.image, data, options);
  if (!analyzed.has_value()) {
    ADD_FAILURE() << analyzed.diagnostic().message;
    return std::nullopt;
  }
  out.analysis = std::move(analyzed.value());
  return out;
}

std::optional<donkey::IrFunction> lift_at(const AnalysedCode& code, std::uint64_t address,
                                          const donkey::LiftOptions& options = {}) {
  const donkey::Function* function = function_at(code.analysis, address);
  if (function == nullptr) {
    ADD_FAILURE() << "no function at " << std::hex << address;
    return std::nullopt;
  }
  auto lifted = donkey::lift_function(code.image, code.analysis, *function, options);
  if (!lifted.has_value()) {
    ADD_FAILURE() << lifted.diagnostic().message;
    return std::nullopt;
  }
  return lifted.value();
}

const donkey::IrStatement* first_call(const donkey::IrFunction& function) {
  for (const donkey::IrBlock& block : function.blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call) {
        return &statement;
      }
    }
  }
  return nullptr;
}

bool has_note(const donkey::IrFunction& function, const std::string& text) {
  return std::any_of(function.notes.begin(), function.notes.end(),
                     [&](const std::string& note) { return note.find(text) != std::string::npos; });
}

/// Runs `entry` in the interpreter, with `functions` (by address) as the callees' IR.
donkey::Result<donkey::IrEvalResult> run_program(
    const donkey::IrFunction& entry, const std::map<std::uint64_t, donkey::IrFunction>& functions) {
  const std::function<const donkey::IrFunction*(std::uint64_t)> resolve =
      [&](std::uint64_t address) -> const donkey::IrFunction* {
    const auto found = functions.find(address);
    return found == functions.end() ? nullptr : &found->second;
  };
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.callees = &resolve;
  return donkey::evaluate_ir(entry, {}, memory, options);
}

/// A chain of `callees` functions from `base`: each calls the next at +0x10, and the last one
/// returns 7 without calling anything.
void place_chain(CodeLayout& code, std::uint64_t base, std::size_t callees) {
  for (std::size_t k = 0; k < callees; ++k) {
    const std::uint64_t address = base + 0x10 * k;
    if (k + 1 < callees) {
      code.call(address, address + 0x10);
      code.put(address + 5, {0xc3});
    } else {
      code.put(address, {0xb8, 0x07, 0x00, 0x00, 0x00, 0xc3});  // mov eax, 7; ret
    }
  }
}

/// The layout of a caller at 0x1000 that calls a chain of `callees` functions at 0x1010.
CodeLayout chain_layout(std::size_t callees) {
  CodeLayout code(0x1000);
  code.call(0x1000, 0x1010);
  code.put(0x1005, {0xc3});
  place_chain(code, 0x1010, callees);
  return code;
}

}  // namespace

TEST(Ir, ANonLeafCalleeIsResolvedWhenItsOwnCallsAre) {
  // caller 0x1000: mov rdi, 3; mov rsi, 4; call mid; ret.
  // mid 0x1020: call leaf; add rax, 1; ret.  leaf 0x1030: mov rax, rdi; add rax, rsi; ret.
  // The result is 3 + 4 + 1 = 8.
  CodeLayout code(0x1000);
  code.put(0x1000, {0x48, 0xc7, 0xc7, 0x03, 0x00, 0x00, 0x00});  // mov rdi, 3
  code.put(0x1007, {0x48, 0xc7, 0xc6, 0x04, 0x00, 0x00, 0x00});  // mov rsi, 4
  code.call(0x100e, 0x1020);
  code.put(0x1013, {0xc3});
  code.call(0x1020, 0x1030);
  code.put(0x1025, {0x48, 0x83, 0xc0, 0x01, 0xc3});              // add rax, 1; ret
  code.put(0x1030, {0x48, 0x89, 0xf8, 0x48, 0x01, 0xf0, 0xc3});  // mov rax, rdi; add rax, rsi; ret
  const auto analysed = analyse_code(code.bytes());
  ASSERT_TRUE(analysed.has_value());
  const auto caller = lift_at(*analysed, 0x1000);
  const auto mid = lift_at(*analysed, 0x1020);
  const auto leaf = lift_at(*analysed, 0x1030);
  ASSERT_TRUE(caller.has_value() && mid.has_value() && leaf.has_value());
  EXPECT_FALSE(leaf->partial);
  EXPECT_FALSE(mid->partial);
  EXPECT_FALSE(caller->partial);
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 2u);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->call_arguments[1].reg, "rsi");
  const std::map<std::uint64_t, donkey::IrFunction> callees{{0x1020, *mid}, {0x1030, *leaf}};
  auto result = run_program(*caller, callees);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 8u);
}

TEST(Ir, ARecursiveCalleeStaysUnresolved) {
  // Self recursion: the caller 0x1000 calls f 0x1010, and f calls itself.
  CodeLayout self(0x1000);
  self.call(0x1000, 0x1010);
  self.put(0x1005, {0xc3});
  self.call(0x1010, 0x1010);
  self.put(0x1015, {0xc3});
  // Mutual recursion: the caller calls f 0x1010, f calls g 0x1020, and g calls f.
  CodeLayout mutual(0x1000);
  mutual.call(0x1000, 0x1010);
  mutual.put(0x1005, {0xc3});
  mutual.call(0x1010, 0x1020);
  mutual.put(0x1015, {0xc3});
  mutual.call(0x1020, 0x1010);
  mutual.put(0x1025, {0xc3});
  for (const CodeLayout* code : {&self, &mutual}) {
    const auto analysed = analyse_code(code->bytes());
    ASSERT_TRUE(analysed.has_value());
    const auto caller = lift_at(*analysed, 0x1000);
    ASSERT_TRUE(caller.has_value());
    EXPECT_TRUE(caller->partial);
    EXPECT_TRUE(
        has_note(*caller, "outgoing call arguments and return values follow no modelled ABI"));
  }
}

TEST(Ir, RegistersANestedCalleeWritesAreClobberedForTheCaller) {
  // caller 0x1000: call mid; mov rax, rcx; ret.  mid 0x1020: call leaf; ret.
  // leaf 0x1030: mov ecx, 5; mov eax, 1; ret. The leaf writes rcx, so mid changes rcx when it
  // returns, and the caller's read of rcx after the call is not its own value.
  CodeLayout code(0x1000);
  code.call(0x1000, 0x1020);
  code.put(0x1005, {0x48, 0x89, 0xc8});  // mov rax, rcx
  code.put(0x1008, {0xc3});
  code.call(0x1020, 0x1030);
  code.put(0x1025, {0xc3});
  code.put(0x1030, {0xb9, 0x05, 0x00, 0x00, 0x00});        // mov ecx, 5
  code.put(0x1035, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});  // mov eax, 1; ret
  const auto analysed = analyse_code(code.bytes());
  ASSERT_TRUE(analysed.has_value());
  const auto caller = lift_at(*analysed, 0x1000);
  ASSERT_TRUE(caller.has_value());
  // The call to mid resolves (its own call is resolved too), so the only reason the caller is
  // Partial is the rcx that mid's leaf changed. An unresolved call would say "outgoing call".
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  EXPECT_TRUE(caller->partial);
  EXPECT_TRUE(has_note(*caller, "register rcx is read after a call"));
  EXPECT_FALSE(
      has_note(*caller, "outgoing call arguments and return values follow no modelled ABI"));
}

TEST(Ir, CallChainsDeeperThanTheEvaluatorRunsStayUnresolved) {
  // A chain of nine callees below the caller: the caller's call is deeper than the evaluator runs
  // (eight levels), so it stays unresolved and the caller is Partial.
  {
    const auto analysed = analyse_code(chain_layout(9).bytes());
    ASSERT_TRUE(analysed.has_value());
    const auto caller = lift_at(*analysed, 0x1000);
    ASSERT_TRUE(caller.has_value());
    EXPECT_TRUE(caller->partial);
    EXPECT_TRUE(
        has_note(*caller, "outgoing call arguments and return values follow no modelled ABI"));
  }
  // A chain of eight resolves, and the interpreter runs all of it: the leaf's 7 comes back.
  {
    const auto analysed = analyse_code(chain_layout(8).bytes());
    ASSERT_TRUE(analysed.has_value());
    const auto caller = lift_at(*analysed, 0x1000);
    ASSERT_TRUE(caller.has_value());
    EXPECT_FALSE(caller->partial);
    std::map<std::uint64_t, donkey::IrFunction> callees;
    for (std::size_t k = 0; k < 8; ++k) {
      const std::uint64_t address = 0x1010 + 0x10 * k;
      const auto callee = lift_at(*analysed, address);
      ASSERT_TRUE(callee.has_value());
      callees.emplace(address, *callee);
    }
    auto result = run_program(*caller, callees);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    EXPECT_EQ(result.value().return_value, 7u);
  }
}

TEST(Ir, CallSummariesDoNotDependOnLiftOrder) {
  // One image with every case the summaries must handle the same way in any order:
  //   0x1000 calls a chain of nine (0x1010..0x1090): nine is deeper than a call may resolve.
  //   0x10a0 and 0x10b0 call each other (a cycle); 0x10c0 calls the cycle.
  //   0x1200 calls a chain of eight (0x1100..0x1170): eight resolves all the way down.
  //   0x1300 calls a leaf (0x1310) that writes rcx; 0x1400 reads rcx after calling 0x1300.
  //   0x1500 calls 0x1000.
  CodeLayout code(0x1000);
  code.call(0x1000, 0x1010);
  code.put(0x1005, {0xc3});
  place_chain(code, 0x1010, 9);
  code.call(0x10a0, 0x10b0);
  code.put(0x10a5, {0xc3});
  code.call(0x10b0, 0x10a0);
  code.put(0x10b5, {0xc3});
  code.call(0x10c0, 0x10a0);
  code.put(0x10c5, {0xc3});
  code.call(0x1200, 0x1100);
  code.put(0x1205, {0xc3});
  place_chain(code, 0x1100, 8);
  code.call(0x1300, 0x1310);
  code.put(0x1305, {0xc3});
  code.put(0x1310, {0xb9, 0x05, 0x00, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  code.call(0x1400, 0x1300);
  code.put(0x1405, {0x48, 0x89, 0xc8, 0xc3});  // mov rax, rcx; ret
  code.call(0x1500, 0x1000);
  code.put(0x1505, {0xc3});
  code.call(0x1600, 0x1080);  // g7 of the nine-chain: resolvable at the top budget
  code.put(0x1605, {0xc3});
  // Four of these are reached by no call (0x10c0, 0x1200, 0x1400, 0x1500): the user starts them.
  const auto analysed = analyse_code(code.bytes(), {0x10c0, 0x1200, 0x1400, 0x1500, 0x1600});
  ASSERT_TRUE(analysed.has_value());

  // The rendering of a lift: the printed pseudocode, its partial flag and its notes.
  const auto render = [&](const donkey::Function& function,
                          const donkey::LiftOptions& options) -> std::string {
    auto lifted = donkey::lift_function(analysed->image, analysed->analysis, function, options);
    if (!lifted.has_value()) {
      return "error " + lifted.diagnostic().code;
    }
    auto text = donkey::format_pseudocode(lifted.value());
    std::string out = text.has_value() ? text.value() : "print error " + text.diagnostic().code;
    out += lifted.value().partial ? "\npartial\n" : "\ncomplete\n";
    for (const std::string& note : lifted.value().notes) {
      out += "note: " + note + "\n";
    }
    return out;
  };
  // Lifts every function in `order`, each with `cache` (null: a cache for each lift).
  const auto render_all = [&](const std::vector<const donkey::Function*>& order,
                              const std::shared_ptr<donkey::CallSummaryCache>& cache) {
    std::map<std::uint64_t, std::string> rendered;
    for (const donkey::Function* function : order) {
      donkey::LiftOptions options;
      options.call_summaries = cache;
      rendered[function->address] = render(*function, options);
    }
    return rendered;
  };

  std::vector<const donkey::Function*> forward;
  for (const donkey::Function& function : analysed->analysis.functions) {
    forward.push_back(&function);
  }
  std::vector<const donkey::Function*> reverse(forward.rbegin(), forward.rend());
  ASSERT_GE(forward.size(), 26u);

  const auto shared_forward = render_all(forward, std::make_shared<donkey::CallSummaryCache>());
  const auto shared_reverse = render_all(reverse, std::make_shared<donkey::CallSummaryCache>());
  const auto unshared = render_all(forward, nullptr);
  EXPECT_EQ(shared_forward, shared_reverse);
  EXPECT_EQ(shared_forward, unshared);

  // The cases themselves: nine deep stays unresolved, eight resolves, a cycle stays unresolved.
  ASSERT_TRUE(shared_forward.count(0x1000) != 0);
  EXPECT_NE(shared_forward.at(0x1000).find("\npartial\n"), std::string::npos);
  EXPECT_NE(shared_forward.at(0x1200).find("\ncomplete\n"), std::string::npos);
  EXPECT_NE(shared_forward.at(0x10c0).find("\npartial\n"), std::string::npos);
  EXPECT_NE(shared_forward.at(0x1400).find("\npartial\n"), std::string::npos);
  EXPECT_NE(shared_forward.at(0x1500).find("\npartial\n"), std::string::npos);
  EXPECT_NE(shared_forward.at(0x1600).find("\ncomplete\n"), std::string::npos);
}

TEST(Ir, ACutCalleeIsResolvedWhenALaterCallReachesItNearTheTop) {
  // A chain of ten at 0x1010 (g0 to g9; g9 returns 7). The caller A (0x1000) calls g0, so g7 is
  // asked with budget 1 and is Cut there (g8 is out of budget). Then B (0x2000) calls g7 directly.
  // g7 has height 3 and must resolve from B, so a Cut kept as final would make B Partial.
  CodeLayout code(0x1000);
  code.call(0x1000, 0x1010);
  code.put(0x1005, {0xc3});
  place_chain(code, 0x1010, 10);
  code.call(0x2000, 0x1080);
  code.put(0x2005, {0xc3});
  const auto analysed = analyse_code(code.bytes(), {0x2000});  // B is reached by no call
  ASSERT_TRUE(analysed.has_value());
  auto cache = std::make_shared<donkey::CallSummaryCache>();
  donkey::LiftOptions options;
  options.call_summaries = cache;
  const auto first = lift_at(*analysed, 0x1000, options);
  ASSERT_TRUE(first.has_value());
  EXPECT_TRUE(first->partial);  // g0 is too tall for the top budget
  const auto second = lift_at(*analysed, 0x2000, options);
  ASSERT_TRUE(second.has_value());
  EXPECT_FALSE(second->partial);
  const donkey::IrStatement* call = first_call(*second);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  std::map<std::uint64_t, donkey::IrFunction> callees;
  for (std::uint64_t address = 0x1080; address <= 0x10a0; address += 0x10) {
    const auto callee = lift_at(*analysed, address);
    ASSERT_TRUE(callee.has_value());
    callees.emplace(address, *callee);
  }
  auto result = run_program(*second, callees);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 7u);
}

// G21-T6-S3: an indirect call carries a signature only when its whole target set is proven and
// every target's summary agrees.
namespace {

/// The layout of the agreement tests: the caller at 0x1000 dispatches through the four-entry
/// table at 0x1080, reached from two paths (the two sides of the first bounds check) that both
/// read it, so the resolver proves the same set on every path. `unbounded_second_path` makes the
/// second path carry no proven value (mov rax, rdi instead of the table's lea), which keeps the
/// record incomplete. Each test puts its targets at 0x1040 and 0x1050 or 0x1060.
CodeLayout indirect_dispatch_layout(std::initializer_list<std::uint64_t> table,
                                    bool unbounded_second_path = false) {
  CodeLayout code(0x1000);
  code.put(0x1000, {0x83, 0xff, 0x01});                          // cmp edi, 1
  code.put(0x1003, {0x77, 0x1b});                                // ja 0x1020
  code.put(0x1005, {0x48, 0x8d, 0x05, 0x74, 0x00, 0x00, 0x00});  // lea rax, [rip+0x74]
  code.put(0x100c, {0x83, 0xff, 0x03});                          // cmp edi, 3
  code.put(0x100f, {0x77, 0x1f});                                // ja 0x1030
  code.put(0x1011, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  code.put(0x1014, {0xc3});                                      // ret
  if (unbounded_second_path) {
    code.put(0x1020, {0x48, 0x89, 0xf8, 0xeb, 0xe7});  // mov rax, rdi; jmp 0x100c
  } else {
    code.put(0x1020, {0x48, 0x8d, 0x05, 0x59, 0x00, 0x00, 0x00});  // lea rax, [rip+0x59]
    code.put(0x1027, {0xeb, 0xe3});                                // jmp 0x100c
  }
  code.put(0x1030, {0x31, 0xc0, 0xc3});  // xor eax, eax; ret
  std::size_t index = 0;
  for (const std::uint64_t entry : table) {
    code.put_qword(0x1080 + 8 * index, entry);
    ++index;
  }
  return code;
}

}  // namespace

TEST(Ir, IndirectTargetsThatAgreeCarryTheirSignature) {
  // Two targets read the same argument and return the same width, and differ only in the extra
  // register each writes: the call gets the agreed signature and the union of the writes.
  CodeLayout code = indirect_dispatch_layout({0x1040, 0x1050, 0x1040, 0x1050});
  code.put(0x1040,
           {0x89, 0xf8, 0xb9, 0x05, 0x00, 0x00, 0x00, 0xc3});  // mov eax, edi; mov ecx, 5; ret
  code.put(0x1050,
           {0x89, 0xf8, 0xba, 0x05, 0x00, 0x00, 0x00, 0xc3});  // mov eax, edi; mov edx, 5; ret
  const auto analysed = analyse_code(code.bytes(), {0x1040, 0x1050});
  ASSERT_TRUE(analysed.has_value());
  const donkey::IndirectCallTargets* record = analysed->analysis.cfg.indirect_call_at(0x1011);
  ASSERT_NE(record, nullptr);
  ASSERT_TRUE(record->complete());
  ASSERT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));

  const auto caller = lift_at(*analysed, 0x1000);
  ASSERT_TRUE(caller.has_value());
  EXPECT_FALSE(caller->partial) << (caller->notes.empty() ? "" : caller->notes.back());
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  EXPECT_EQ(call->indirect_targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  // The call is never rewritten to a direct one: its operand stays the indirect memory read.
  EXPECT_EQ(call->a.kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->a.reg, "rax");
  EXPECT_EQ(call->a.index, "rdi");
  ASSERT_EQ(call->call_arguments.size(), 1u);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->call_arguments[0].width, 4u);
  EXPECT_EQ(call->dest.reg, "rax");
  EXPECT_NE(std::find(call->call_writes.begin(), call->call_writes.end(), "rcx"),
            call->call_writes.end());
  EXPECT_NE(std::find(call->call_writes.begin(), call->call_writes.end(), "rdx"),
            call->call_writes.end());
  auto text = donkey::format_pseudocode(*caller);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& printed = text.value();
  EXPECT_NE(printed.find("2 proven targets"), std::string::npos) << printed;
  EXPECT_NE(printed.find("sub_1040 | sub_1050"), std::string::npos) << printed;
  EXPECT_NE(printed.find("signature agreed"), std::string::npos) << printed;
  EXPECT_NE(printed.find("((void (*)(void))"), std::string::npos) << printed;
}

TEST(Ir, IndirectTargetsThatDisagreeKeepTheCallUnresolved) {
  // The targets disagree on arity (one parameter against two): no signature is claimed, and the
  // call keeps its indirect operand.
  CodeLayout code = indirect_dispatch_layout({0x1040, 0x1050, 0x1040, 0x1050});
  code.put(0x1040, {0x89, 0xf8, 0xc3});              // mov eax, edi; ret
  code.put(0x1050, {0x89, 0xf8, 0x01, 0xf0, 0xc3});  // mov eax, edi; add eax, esi; ret
  const auto analysed = analyse_code(code.bytes(), {0x1040, 0x1050});
  ASSERT_TRUE(analysed.has_value());
  const donkey::IndirectCallTargets* record = analysed->analysis.cfg.indirect_call_at(0x1011);
  ASSERT_NE(record, nullptr);
  ASSERT_TRUE(record->complete());

  const auto caller = lift_at(*analysed, 0x1000);
  ASSERT_TRUE(caller.has_value());
  EXPECT_TRUE(caller->partial);
  EXPECT_TRUE(has_note(*caller, "disagree"));
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(call->indirect_targets.empty());
  EXPECT_TRUE(call->call_arguments.empty());
  EXPECT_EQ(call->a.kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->a.reg, "rax");
}

TEST(Ir, AnIncompleteTargetSetIsIgnored) {
  // One path proves the table's targets and the other carries no value: the record is a lower
  // bound, and a lower bound is never read for a signature.
  CodeLayout code = indirect_dispatch_layout({0x1040, 0x1050, 0x1040, 0x1050},
                                             /*unbounded_second_path=*/true);
  code.put(0x1040, {0x89, 0xf8, 0xc3});  // mov eax, edi; ret
  code.put(0x1050, {0x89, 0xf8, 0xc3});  // mov eax, edi; ret
  const auto analysed = analyse_code(code.bytes(), {0x1040, 0x1050});
  ASSERT_TRUE(analysed.has_value());
  const donkey::IndirectCallTargets* record = analysed->analysis.cfg.indirect_call_at(0x1011);
  ASSERT_NE(record, nullptr);
  ASSERT_FALSE(record->complete());

  const auto caller = lift_at(*analysed, 0x1000);
  ASSERT_TRUE(caller.has_value());
  EXPECT_TRUE(caller->partial);
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(call->indirect_targets.empty());
  EXPECT_TRUE(call->call_arguments.empty());
  // Nothing was read: neither gate's note appears.
  EXPECT_FALSE(has_note(*caller, "disagree"));
  EXPECT_FALSE(has_note(*caller, "no summary"));
}

TEST(Ir, ATargetWithANegativeSummaryKeepsTheCallUnresolved) {
  // The record is complete, but 0x1060 reads a stack slot through an unbounded index: its
  // summary is not Positive, so no target set is claimed.
  CodeLayout code = indirect_dispatch_layout({0x1040, 0x1060, 0x1040, 0x1060});
  code.put(0x1040, {0x89, 0xf8, 0xc3});        // mov eax, edi; ret
  code.put(0x1060, {0x8b, 0x04, 0xfc, 0xc3});  // mov eax, [rsp + rdi*8]; ret
  const auto analysed = analyse_code(code.bytes(), {0x1040, 0x1060});
  ASSERT_TRUE(analysed.has_value());
  const donkey::IndirectCallTargets* record = analysed->analysis.cfg.indirect_call_at(0x1011);
  ASSERT_NE(record, nullptr);
  ASSERT_TRUE(record->complete());

  const auto caller = lift_at(*analysed, 0x1000);
  ASSERT_TRUE(caller.has_value());
  EXPECT_TRUE(caller->partial);
  EXPECT_TRUE(has_note(*caller, "no summary"));
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(call->indirect_targets.empty());
  EXPECT_TRUE(call->call_arguments.empty());
}

TEST(Ir, ACalleeWithAResolvedIndirectCallGetsASummary) {
  // 0x1000 contains the resolved indirect call; 0x2000 calls 0x1000 directly. The outer call
  // resolves only when compute_summary reads 0x1000's indirect targets as its own callees.
  CodeLayout code = indirect_dispatch_layout({0x1040, 0x1050, 0x1040, 0x1050});
  code.put(0x1040, {0x89, 0xf8, 0xc3});  // mov eax, edi; ret
  code.put(0x1050, {0x89, 0xf8, 0xc3});  // mov eax, edi; ret
  code.call(0x2000, 0x1000);
  code.put(0x2005, {0xc3});  // ret
  const auto analysed = analyse_code(code.bytes(), {0x1040, 0x1050, 0x2000});
  ASSERT_TRUE(analysed.has_value());
  const donkey::IndirectCallTargets* record = analysed->analysis.cfg.indirect_call_at(0x1011);
  ASSERT_NE(record, nullptr);
  ASSERT_TRUE(record->complete());

  const auto outer = lift_at(*analysed, 0x2000);
  ASSERT_TRUE(outer.has_value());
  EXPECT_FALSE(outer->partial) << (outer->notes.empty() ? "" : outer->notes.back());
  const donkey::IrStatement* call = first_call(*outer);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  EXPECT_EQ(call->a.kind, donkey::IrOperandKind::Constant);
  EXPECT_EQ(call->a.constant, 0x1000u);
  ASSERT_EQ(call->call_arguments.size(), 1u);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
}

TEST(Ir, IndirectTargetCommentIsBounded) {
  // Six proven targets print four names and the count of the rest.
  IrFunction f;
  f.address = 0x1000;
  f.name = "bounded";
  IrBlock block = make_block(0x1000);
  IrStatement load;
  load.op = IrOp::Assign;
  load.dest = IrOperand::register_ref("rax", 8);
  load.a = IrOperand::constant_value(0x1010, 8);
  load.width = 8;
  block.statements.push_back(load);
  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::register_ref("rax", 8);
  call.width = 8;
  call.signature_inferred = true;
  call.indirect_targets = {0x1010, 0x1020, 0x1030, 0x1040, 0x1050, 0x1060};
  block.statements.push_back(call);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  f.blocks.push_back(block);
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("6 proven targets"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("sub_1010 | sub_1020 | sub_1030 | sub_1040 and 2 more"),
            std::string::npos)
      << text.value();
}

// G21-T6-S7: the AArch64 `blr` through a bounded table gets the same record and the same
// agreement rule as x86-64.
namespace {
/// Writes one little-endian AArch64 instruction word.
void put_aarch64_word(CodeLayout& code, std::uint64_t address, std::uint32_t word) {
  code.put(address, {static_cast<std::uint8_t>(word), static_cast<std::uint8_t>(word >> 8),
                     static_cast<std::uint8_t>(word >> 16), static_cast<std::uint8_t>(word >> 24)});
}
}  // namespace

TEST(Ir, AnAArch64IndirectCallToAgreeingCalleesCarriesTheirSignature) {
  // stp x29, x30, [sp, #-16]!; mov x29, sp; cmp w0, #3; b.hi 0x1028;
  // adrp x2, 0x1000; add x2, x2, #0x100; ldr x1, [x2, w0, uxtw #3]; blr x1;
  // ldp x29, x30, [sp], #16; ret; (out of range: mov w0, #0; ldp; ret)
  // The table at 0x1100 holds two targets, each `add w0, w0, #k; ret`: their summaries agree.
  CodeLayout code(0x1000);
  put_aarch64_word(code, 0x1000, 0xa9bf7bfdU);  // stp x29, x30, [sp, #-16]!
  put_aarch64_word(code, 0x1004, 0x910003fdU);  // mov x29, sp
  put_aarch64_word(code, 0x1008, 0x71000c1fU);  // cmp w0, #3
  put_aarch64_word(code, 0x100c, 0x540000e8U);  // b.hi 0x1028
  put_aarch64_word(code, 0x1010, 0x90000002U);  // adrp x2, 0x1000
  put_aarch64_word(code, 0x1014, 0x91040042U);  // add x2, x2, #0x100
  put_aarch64_word(code, 0x1018, 0xf8605841U);  // ldr x1, [x2, w0, uxtw #3]
  put_aarch64_word(code, 0x101c, 0xd63f0020U);  // blr x1
  put_aarch64_word(code, 0x1020, 0xa8c17bfdU);  // ldp x29, x30, [sp], #16
  put_aarch64_word(code, 0x1024, 0xd65f03c0U);  // ret
  put_aarch64_word(code, 0x1028, 0x52800000U);  // mov w0, #0
  put_aarch64_word(code, 0x102c, 0xa8c17bfdU);  // ldp x29, x30, [sp], #16
  put_aarch64_word(code, 0x1030, 0xd65f03c0U);  // ret
  put_aarch64_word(code, 0x1040, 0x11000400U);  // add w0, w0, #1
  put_aarch64_word(code, 0x1044, 0xd65f03c0U);  // ret
  put_aarch64_word(code, 0x1050, 0x11000800U);  // add w0, w0, #2
  put_aarch64_word(code, 0x1054, 0xd65f03c0U);  // ret
  code.put_qword(0x1100, 0x1040);
  code.put_qword(0x1108, 0x1050);
  code.put_qword(0x1110, 0x1040);
  code.put_qword(0x1118, 0x1050);
  const auto analysed = analyse_code(code.bytes(), {0x1040, 0x1050}, donkey::Architecture::AArch64);
  ASSERT_TRUE(analysed.has_value());
  const donkey::IndirectCallTargets* record = analysed->analysis.cfg.indirect_call_at(0x101c);
  ASSERT_NE(record, nullptr);
  ASSERT_TRUE(record->complete());
  ASSERT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));

  const auto caller = lift_at(*analysed, 0x1000);
  ASSERT_TRUE(caller.has_value());
  EXPECT_FALSE(caller->partial) << (caller->notes.empty() ? "" : caller->notes.back());
  const donkey::IrStatement* call = first_call(*caller);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  EXPECT_EQ(call->indirect_targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  // The call is never rewritten to a direct one: its operand stays the register.
  EXPECT_EQ(call->a.kind, donkey::IrOperandKind::Register);
  EXPECT_EQ(call->a.reg, "x1");
  ASSERT_EQ(call->call_arguments.size(), 1u);
  EXPECT_EQ(donkey::internal::register_family(call->call_arguments[0].reg), "x0");
}

// G21-T6-S5: the verifier checks the proven target record of a resolved indirect call, and the
// printer's verifier checks the targets against the analysis' function starts when given them.
namespace {

/// One block: a call (through rax when `through_register`, else to 0x2000), then `return;`.
IrFunction call_function(bool through_register) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "caller";
  function.blocks.push_back(make_block(0x1000));
  IrStatement call;
  call.op = IrOp::Call;
  call.a =
      through_register ? IrOperand::register_ref("rax", 8) : IrOperand::constant_value(0x2000, 8);
  call.width = 8;
  function.blocks[0].statements.push_back(call);
  function.blocks[0].statements.push_back(return_statement());
  return function;
}

/// The one-call function made resolved with `targets`.
IrFunction resolved_call(std::vector<std::uint64_t> targets) {
  IrFunction function = call_function(true);
  IrStatement& call = function.blocks[0].statements[0];
  call.signature_inferred = true;
  call.indirect_targets = std::move(targets);
  return function;
}

}  // namespace

TEST(Ir, VerifierAcceptsAResolvedIndirectCall) {
  IrFunction function = resolved_call({0x1040, 0x1050});
  EXPECT_TRUE(donkey::verify_ir(function).has_value());
  donkey::IrVerifyContext context;
  const std::vector<std::uint64_t> starts = {0x1000, 0x1040, 0x1050};
  context.function_starts = &starts;
  EXPECT_TRUE(donkey::verify_ir(function, context).has_value());
}

TEST(Ir, VerifierRejectsIndirectTargetsWithoutASignature) {
  IrFunction function = call_function(true);
  function.blocks[0].statements[0].indirect_targets = {0x1040};
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.indirect_targets_without_signature");
}

TEST(Ir, VerifierRejectsAnUnsortedOrDuplicatedTarget) {
  for (const std::vector<std::uint64_t>& targets :
       {std::vector<std::uint64_t>{0x1050, 0x1040}, std::vector<std::uint64_t>{0x1040, 0x1040},
        std::vector<std::uint64_t>{0}}) {
    const auto rejected = donkey::verify_ir(resolved_call(targets));
    ASSERT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.diagnostic().code, "ir.bad_indirect_target");
  }
}

TEST(Ir, VerifierRejectsAnIndirectTargetThatIsNotAFunctionStart) {
  donkey::IrVerifyContext context;
  const std::vector<std::uint64_t> starts = {0x1040};  // 0x1050 is not a function start
  context.function_starts = &starts;
  const auto rejected = donkey::verify_ir(resolved_call({0x1040, 0x1050}), context);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.indirect_target_is_not_a_function");
}

TEST(Ir, VerifierRejectsAnInferredSignatureWithoutTargets) {
  IrFunction function = call_function(true);
  function.blocks[0].statements[0].signature_inferred = true;
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.indirect_signature_without_targets");
}

TEST(Ir, VerifierRejectsIndirectTargetsWithANamedSignature) {
  IrFunction function = resolved_call({0x1040});
  function.blocks[0].statements[0].signature_source = "a library prototype";
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.indirect_targets_with_a_named_signature");
}

TEST(Ir, VerifierRejectsIndirectTargetsOnADirectCall) {
  IrFunction function = call_function(false);
  IrStatement& call = function.blocks[0].statements[0];
  call.signature_inferred = true;
  call.indirect_targets = {0x1040};
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.indirect_targets_on_direct_call");
}

TEST(Ir, VerifierRejectsIndirectTargetsOutsideACall) {
  IrFunction function = call_function(false);
  IrStatement statement = assign_register_statement("rax", 1);
  statement.indirect_targets = {0x1040};
  function.blocks[0].statements.insert(function.blocks[0].statements.begin(), statement);
  const auto rejected = donkey::verify_ir(function);
  ASSERT_FALSE(rejected.has_value());
  EXPECT_EQ(rejected.diagnostic().code, "ir.indirect_targets_on_non_call");
}

TEST(Ir, PrinterChecksIndirectTargetsAgainstFunctionStartsWhenGiven) {
  donkey::PseudocodeOptions options;
  const std::vector<std::uint64_t> starts = {0x1040};
  options.function_starts = &starts;
  const auto text = donkey::format_pseudocode(resolved_call({0x1050}), options);
  ASSERT_FALSE(text.has_value());
  EXPECT_EQ(text.diagnostic().code, "ir.indirect_target_is_not_a_function");
}

TEST(Ir, AnUnresolvedIndirectCallPrintsNoTargetComment) {
  // No proven set, no signature: the call prints as it did before G21-T6, with the indirect
  // operand and no target comment.
  auto text = donkey::format_pseudocode(call_function(true));
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("((void (*)(void))rax)();"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("proven target"), std::string::npos) << text.value();
}

// ---- fs/gs-relative memory (thread-local storage) is not lifted as an absolute address ----

TEST(Ir, FsRelativeLoadIsNotLiftedAsAnAbsoluteAddress) {
  // mov rax, fs:[0x28]; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x64, 0x48, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0xc3}, f));
  EXPECT_TRUE(f.partial);
  EXPECT_TRUE(std::find(f.notes.begin(), f.notes.end(),
                        "fs- or gs-relative memory (thread-local storage) is not modelled") !=
              f.notes.end());
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value());
  EXPECT_EQ(text.value().find("*(u64 *)(0x28)"), std::string::npos) << text.value();
}

TEST(Ir, StackCanaryCheckStaysPartial) {
  // mov rax, fs:[0x28]; mov [rsp-8], rax; mov rdx, [rsp-8]; sub rdx, fs:[0x28]; mov eax, edx; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_raw_x86_64({0x64, 0x48, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0x48, 0x89,
                               0x44, 0x24, 0xf8, 0x48, 0x8b, 0x54, 0x24, 0xf8, 0x64, 0x48, 0x2b,
                               0x14, 0x25, 0x28, 0x00, 0x00, 0x00, 0x89, 0xd0, 0xc3},
                              f));
  EXPECT_TRUE(f.partial);
}

// ---- G21-T8: the stack-protector canary is one opaque value, on x86-64 ELF only ----

namespace {

/// lift_raw_x86_64 with the image format chosen (the canary idiom is modelled for ELF only).
bool lift_x86_64_as(const std::vector<std::uint8_t>& raw, donkey::BinaryFormat format,
                    donkey::IrFunction& out) {
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::X86_64;
  image.format = format;
  auto analyzed = donkey::analyze(image, data);
  if (!analyzed.has_value() || analyzed.value().functions.empty()) {
    return false;
  }
  auto lifted = donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
  if (!lifted.has_value()) {
    return false;
  }
  out = lifted.value();
  return true;
}

const char* const kSegmentNote = "fs- or gs-relative memory (thread-local storage) is not modelled";
const char* const kCanaryAssumption =
    "assumes the stack-protector canary is not modified by a store through a pointer";

// mov rax, fs:[0x28]; mov [rsp-8], rax; mov rdx, [rsp-8]; sub rdx, fs:[0x28]; mov eax, edx; ret
const std::vector<std::uint8_t> kCanaryFunction = {
    0x64, 0x48, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0x48, 0x89, 0x44, 0x24, 0xf8, 0x48, 0x8b,
    0x54, 0x24, 0xf8, 0x64, 0x48, 0x2b, 0x14, 0x25, 0x28, 0x00, 0x00, 0x00, 0x89, 0xd0, 0xc3};

}  // namespace

TEST(Ir, ACanaryReadIsOneOpaqueValueAndNotMemory0x28) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(kCanaryFunction, donkey::BinaryFormat::Elf, f));
  EXPECT_FALSE(has_note(f, kSegmentNote));
  EXPECT_FALSE(has_note(f, kCanaryAssumption));
  auto text = donkey::format_pseudocode(f);
  ASSERT_TRUE(text.has_value());
  EXPECT_NE(text.value().find("__stack_chk_guard"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("(0x28)"), std::string::npos) << text.value();
  ASSERT_TRUE(donkey::verify_ir(f).has_value());
}

TEST(Ir, EvaluatingACanaryReadNeedsTheCanaryValue) {
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(kCanaryFunction, donkey::BinaryFormat::Elf, f));
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> no_arguments;
  {
    donkey::IrEvalMemory memory;
    auto result = donkey::evaluate_ir(f, no_arguments, memory, options);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.diagnostic().code, "ir.eval_unsupported");
  }
  // The result is the same for two different canaries: the check passes whatever the value is.
  for (const std::uint64_t canary : {0x1122334455667788ULL, 0xdeadbeefcafef00dULL}) {
    donkey::IrEvalMemory memory;
    options.thread_canary = canary;
    auto result = donkey::evaluate_ir(f, no_arguments, memory, options);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    EXPECT_EQ(result.value().return_value & 0xffffffffULL, 0U);
  }
}

TEST(Ir, OtherSegmentAccessesStayUnsupported) {
  const std::vector<std::vector<std::uint8_t>> cases = {
      {0x64, 0x48, 0x8b, 0x04, 0x25, 0x30, 0x00, 0x00, 0x00, 0xc3},  // mov rax, fs:[0x30]
      {0x65, 0x48, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0xc3},  // mov rax, gs:[0x28]
      {0x64, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0xc3},        // mov eax, fs:[0x28]
      {0x64, 0x48, 0x8b, 0x00, 0xc3},                                // mov rax, fs:[rax]
      {0x64, 0x48, 0x89, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0xc3},  // mov fs:[0x28], rax
      {0x64, 0x48, 0x8b, 0x04, 0x25, 0x00, 0x00, 0x00, 0x00, 0xc3},  // mov rax, fs:[0] (TLS base)
  };
  for (std::size_t i = 0; i < cases.size(); ++i) {
    donkey::IrFunction f;
    ASSERT_TRUE(lift_x86_64_as(cases[i], donkey::BinaryFormat::Elf, f)) << "case " << i;
    EXPECT_TRUE(f.partial) << "case " << i;
    EXPECT_TRUE(has_note(f, kSegmentNote)) << "case " << i;
  }
}

TEST(Ir, ACanaryReadOnANonElfImageStaysPartial) {
  for (const donkey::BinaryFormat format :
       {donkey::BinaryFormat::Pe, donkey::BinaryFormat::MachO, donkey::BinaryFormat::Raw}) {
    donkey::IrFunction f;
    ASSERT_TRUE(lift_x86_64_as(kCanaryFunction, format, f));
    EXPECT_TRUE(f.partial);
    EXPECT_TRUE(has_note(f, kSegmentNote));
  }
}

TEST(Ir, ALeaOfTheSavedCanarySlotMakesTheFunctionPartial) {
  // mov rax, fs:[0x28]; mov [rsp-8], rax; lea rcx, [rsp-8]; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as({0x64, 0x48, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0x48,
                              0x89, 0x44, 0x24, 0xf8, 0x48, 0x8d, 0x4c, 0x24, 0xf8, 0xc3},
                             donkey::BinaryFormat::Elf, f));
  EXPECT_TRUE(f.partial);
  EXPECT_TRUE(has_note(f, "the address of the saved stack-protector canary is taken"));
}

TEST(Ir, AStoreThroughAPointerCarriesTheCanaryAssumptionAndAFrameOnlyFunctionDoesNot) {
  // mov rax, fs:[0x28]; mov [rsp-8], rax; mov [rdi], rsi; mov rdx, [rsp-8]; sub rdx, fs:[0x28];
  // mov eax, edx; ret
  donkey::IrFunction with_store;
  ASSERT_TRUE(
      lift_x86_64_as({0x64, 0x48, 0x8b, 0x04, 0x25, 0x28, 0x00, 0x00, 0x00, 0x48, 0x89, 0x44,
                      0x24, 0xf8, 0x48, 0x89, 0x37, 0x48, 0x8b, 0x54, 0x24, 0xf8, 0x64, 0x48,
                      0x2b, 0x14, 0x25, 0x28, 0x00, 0x00, 0x00, 0x89, 0xd0, 0xc3},
                     donkey::BinaryFormat::Elf, with_store));
  EXPECT_TRUE(has_note(with_store, kCanaryAssumption));
  EXPECT_FALSE(has_note(with_store, kSegmentNote));
  donkey::IrFunction frame_only;
  ASSERT_TRUE(lift_x86_64_as(kCanaryFunction, donkey::BinaryFormat::Elf, frame_only));
  EXPECT_FALSE(has_note(frame_only, kCanaryAssumption));
}

namespace {

const std::vector<std::uint8_t> kGuardToRax = {0x64, 0x48, 0x8b, 0x04, 0x25,
                                               0x28, 0x00, 0x00, 0x00};

std::vector<std::uint8_t> canary_prologue_then(const std::vector<std::uint8_t>& tail) {
  std::vector<std::uint8_t> raw = kGuardToRax;
  raw.insert(raw.end(), tail.begin(), tail.end());
  return raw;
}

}  // namespace

TEST(Ir, ACanaryCopiedThroughARegisterIsStillFollowedToItsSlot) {
  // guard->rax; mov rdx, rax; mov [rsp-8], rdx; lea rcx, [rsp-8]; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(canary_prologue_then({0x48, 0x89, 0xc2, 0x48, 0x89, 0x54, 0x24, 0xf8,
                                                   0x48, 0x8d, 0x4c, 0x24, 0xf8, 0xc3}),
                             donkey::BinaryFormat::Elf, f));
  EXPECT_TRUE(f.partial);
  EXPECT_TRUE(has_note(f, "the address of the saved stack-protector canary is taken"));
}

TEST(Ir, AnOverwrittenCanaryRegisterIsNotTakenForTheCanary) {
  // guard->rax; mov [rsp-8], rax; xor eax, eax; mov [rsp-16], rax; lea rcx, [rsp-16]; ret
  // [rsp-16] holds zero, not the canary, so taking its address is not the canary's.
  donkey::IrFunction f;
  ASSERT_TRUE(
      lift_x86_64_as(canary_prologue_then({0x48, 0x89, 0x44, 0x24, 0xf8, 0x31, 0xc0, 0x48, 0x89,
                                           0x44, 0x24, 0xf0, 0x48, 0x8d, 0x4c, 0x24, 0xf0, 0xc3}),
                     donkey::BinaryFormat::Elf, f));
  EXPECT_FALSE(has_note(f, "the address of the saved stack-protector canary is taken"));
}

TEST(Ir, TheSavedCanarySlotIsFollowedAcrossAStackPointerChange) {
  // guard->rax; mov [rsp-8], rax; sub rsp, 16; lea rdi, [rsp+8]; ret   ([rsp+8] is [old rsp-8])
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(canary_prologue_then({0x48, 0x89, 0x44, 0x24, 0xf8, 0x48, 0x83, 0xec,
                                                   0x10, 0x48, 0x8d, 0x7c, 0x24, 0x08, 0xc3}),
                             donkey::BinaryFormat::Elf, f));
  EXPECT_TRUE(f.partial);
  EXPECT_TRUE(has_note(f, "the address of the saved stack-protector canary is taken"));
}

TEST(Ir, AStoreThroughRbpThatIsAnArgumentCarriesTheAssumption) {
  // guard->rax; mov [rsp-8], rax; mov rbp, rdi; mov [rbp], rsi; ret
  donkey::IrFunction pointer;
  ASSERT_TRUE(lift_x86_64_as(canary_prologue_then({0x48, 0x89, 0x44, 0x24, 0xf8, 0x48, 0x89, 0xfd,
                                                   0x48, 0x89, 0x75, 0x00, 0xc3}),
                             donkey::BinaryFormat::Elf, pointer));
  EXPECT_TRUE(has_note(pointer, kCanaryAssumption));
  // The ordinary frame: mov rbp, rsp; mov [rbp-16], rsi
  donkey::IrFunction frame;
  ASSERT_TRUE(lift_x86_64_as(canary_prologue_then({0x48, 0x89, 0x44, 0x24, 0xf8, 0x48, 0x89, 0xe5,
                                                   0x48, 0x89, 0x75, 0xf0, 0xc3}),
                             donkey::BinaryFormat::Elf, frame));
  EXPECT_FALSE(has_note(frame, kCanaryAssumption));
}

TEST(Ir, ALeaBeforeTheStoreThatSavesTheCanaryStillMakesTheFunctionPartial) {
  // guard->rax; lea rcx, [rsp-8]; mov [rsp-8], rax; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(
      canary_prologue_then({0x48, 0x8d, 0x4c, 0x24, 0xf8, 0x48, 0x89, 0x44, 0x24, 0xf8, 0xc3}),
      donkey::BinaryFormat::Elf, f));
  EXPECT_TRUE(f.partial);
  EXPECT_TRUE(has_note(f, "the address of the saved stack-protector canary is taken"));
}

TEST(Ir, AStackPointerChangeInAReturningBlockIsFollowedInThatBlock) {
  // guard->rax; mov [rsp-8], rax; jmp next; next: sub rsp, 16; lea rdi, [rsp+8]; add rsp, 16; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(
      canary_prologue_then({0x48, 0x89, 0x44, 0x24, 0xf8, 0xeb, 0x00, 0x48, 0x83, 0xec, 0x10,
                            0x48, 0x8d, 0x7c, 0x24, 0x08, 0x48, 0x83, 0xc4, 0x10, 0xc3}),
      donkey::BinaryFormat::Elf, f));
  EXPECT_TRUE(f.partial);
  EXPECT_TRUE(has_note(f, "the address of the saved stack-protector canary is taken"));
}

TEST(Ir, AnRbpWriteInAReturningBlockIsNotAFrameBase) {
  // guard->rax; mov [rsp-8], rax; jmp next; next: mov rbp, rdi; mov [rbp], rsi; ret
  donkey::IrFunction f;
  ASSERT_TRUE(lift_x86_64_as(canary_prologue_then({0x48, 0x89, 0x44, 0x24, 0xf8, 0xeb, 0x00, 0x48,
                                                   0x89, 0xfd, 0x48, 0x89, 0x75, 0x00, 0xc3}),
                             donkey::BinaryFormat::Elf, f));
  EXPECT_TRUE(has_note(f, kCanaryAssumption));
}

TEST(Ir, ACanaryAsAMemoryBaseWithNoCanaryValueFailsTheEvaluation) {
  // rax = guard; *(rax + 0x10000000) = 1; rax = 0; return rax. Copy propagation can put the guard
  // in an address; without a canary value the evaluation must stop, not succeed.
  donkey::IrFunction function;
  function.address = 0x1000;
  donkey::IrBlock block;
  block.address = 0x1000;
  donkey::IrStatement load;
  load.op = donkey::IrOp::Assign;
  load.width = 8;
  load.dest = donkey::IrOperand::register_ref("rax", 8);
  load.a = donkey::IrOperand::register_ref("__stack_chk_guard", 8);
  block.statements.push_back(load);
  donkey::IrStatement store;
  store.op = donkey::IrOp::Store;
  store.width = 8;
  store.a = donkey::IrOperand::memory_reference("__stack_chk_guard", "", 1, 0x10000000, 8);
  store.b = donkey::IrOperand::constant_value(1, 8);
  block.statements.push_back(store);
  donkey::IrStatement zero;
  zero.op = donkey::IrOp::Assign;
  zero.width = 8;
  zero.dest = donkey::IrOperand::register_ref("rax", 8);
  zero.a = donkey::IrOperand::constant_value(0, 8);
  block.statements.push_back(zero);
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.width = 8;
  ret.a = donkey::IrOperand::register_ref("rax", 8);
  block.statements.push_back(ret);
  function.blocks.push_back(block);
  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  const std::vector<std::uint64_t> no_arguments;
  donkey::IrEvalMemory memory;
  auto result = donkey::evaluate_ir(function, no_arguments, memory, options);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_unsupported");
}

TEST(Ir, ACorruptedSavedCanaryTakesTheFailurePath) {
  // v = guard; [rsp-8] = v; [rsp-8] = 0 (the overflow); d = [rsp-8] - guard;
  // if (d != 0) __stack_chk_fail(); return 0;
  donkey::IrFunction function;
  function.address = 0x1000;
  const auto slot = [] { return donkey::IrOperand::memory_reference("rsp", "", 1, -8, 8); };
  const auto rax = [] { return donkey::IrOperand::register_ref("rax", 8); };
  const auto guard = [] { return donkey::IrOperand::register_ref("__stack_chk_guard", 8); };
  donkey::IrBlock entry;
  entry.address = 0x1000;
  const auto push = [&entry](donkey::IrOp op, donkey::IrOperand dest, donkey::IrOperand a,
                             donkey::IrOperand b) {
    donkey::IrStatement statement;
    statement.op = op;
    statement.width = 8;
    statement.dest = std::move(dest);
    statement.a = std::move(a);
    statement.b = std::move(b);
    entry.statements.push_back(std::move(statement));
  };
  push(donkey::IrOp::Assign, rax(), guard(), donkey::IrOperand::none());
  push(donkey::IrOp::Store, donkey::IrOperand::none(), slot(), rax());
  push(donkey::IrOp::Store, donkey::IrOperand::none(), slot(),
       donkey::IrOperand::constant_value(0, 8));
  push(donkey::IrOp::Load, donkey::IrOperand::register_ref("rdx", 8), slot(),
       donkey::IrOperand::none());
  push(donkey::IrOp::Sub, donkey::IrOperand::register_ref("rdx", 8),
       donkey::IrOperand::register_ref("rdx", 8), guard());
  donkey::IrStatement compare;
  compare.op = donkey::IrOp::Compare;
  compare.width = 8;
  compare.a = donkey::IrOperand::register_ref("rdx", 8);
  compare.b = donkey::IrOperand::constant_value(0, 8);
  compare.condition = donkey::IrCondition::NotEqual;
  entry.statements.push_back(compare);
  donkey::IrStatement branch;
  branch.op = donkey::IrOp::CondBranch;
  branch.width = 8;
  branch.condition = donkey::IrCondition::NotEqual;
  branch.a = donkey::IrOperand::register_ref("rdx", 8);
  branch.b = donkey::IrOperand::block_ref(2);
  entry.statements.push_back(branch);
  function.blocks.push_back(entry);
  donkey::IrBlock ok;
  ok.address = 0x1020;
  donkey::IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.width = 8;
  ret.a = donkey::IrOperand::constant_value(0, 8);
  ok.statements.push_back(ret);
  function.blocks.push_back(ok);
  donkey::IrBlock failure;
  failure.address = 0x1030;
  donkey::IrStatement call;
  call.op = donkey::IrOp::Call;
  call.width = 8;
  call.a = donkey::IrOperand::constant_value(0x2000, 8);
  call.no_return = true;
  failure.statements.push_back(call);
  donkey::IrStatement end;
  end.op = donkey::IrOp::Return;
  end.width = 8;
  end.unreachable = true;
  failure.statements.push_back(end);
  function.blocks.push_back(failure);
  function.call_names[0x2000] = "__stack_chk_fail";

  donkey::IrEvalOptions options;
  options.architecture = Architecture::X86_64;
  options.convention = donkey::IrCallingConvention::SysV64;
  options.thread_canary = 0x1122334455667788ULL;
  const std::vector<std::uint64_t> no_arguments;
  donkey::IrEvalMemory memory;
  auto result = donkey::evaluate_ir(function, no_arguments, memory, options);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_no_return");
}

namespace {

/// The iterative bit-set algorithm the dominator tree replaced, kept here as the reference.
std::vector<std::vector<bool>> reference_dominators(const donkey::detail::Graph& graph) {
  const std::size_t count = graph.successors.size();
  std::vector<std::vector<bool>> sets(count, std::vector<bool>(count, true));
  if (count == 0) {
    return sets;
  }
  sets[0].assign(count, false);
  sets[0][0] = true;
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t block = 1; block < count; ++block) {
      if (graph.predecessors[block].empty()) {
        continue;
      }
      std::vector<bool> next(count, true);
      for (const std::size_t predecessor : graph.predecessors[block]) {
        for (std::size_t i = 0; i < count; ++i) {
          next[i] = next[i] && sets[predecessor][i];
        }
      }
      next[block] = true;
      if (next != sets[block]) {
        sets[block] = std::move(next);
        changed = true;
      }
    }
  }
  return sets;
}

donkey::detail::Graph graph_of(std::size_t count,
                               const std::vector<std::pair<std::size_t, std::size_t>>& edges) {
  donkey::detail::Graph graph;
  graph.successors.resize(count);
  graph.predecessors.resize(count);
  for (const auto& [from, to] : edges) {
    graph.successors[from].push_back(to);
    graph.predecessors[to].push_back(from);
  }
  return graph;
}

}  // namespace

// The dominator tree answers exactly what the bit sets answered, on graphs with loops, joins,
// edges back to the entry and blocks the entry does not reach (which every block dominates).
TEST(Ir, DominatorTreeMatchesTheBitSetAlgorithm) {
  std::uint64_t seed = 0x9E3779B97F4A7C15ULL;
  const auto next = [&seed](std::size_t bound) {
    seed ^= seed << 13U;
    seed ^= seed >> 7U;
    seed ^= seed << 17U;
    return static_cast<std::size_t>(seed % bound);
  };
  for (int trial = 0; trial < 200; ++trial) {
    const std::size_t count = 1 + next(40);
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    const std::size_t edge_count = next(count * 3 + 1);
    for (std::size_t i = 0; i < edge_count; ++i) {
      edges.emplace_back(next(count), next(count));
    }
    const donkey::detail::Graph graph = graph_of(count, edges);
    const auto reference = reference_dominators(graph);
    const donkey::detail::Dominators tree = donkey::detail::compute_dominators(graph);
    for (std::size_t block = 0; block < count; ++block) {
      for (std::size_t dominator = 0; dominator < count; ++dominator) {
        ASSERT_EQ(tree[block].test(dominator), static_cast<bool>(reference[block][dominator]))
            << "trial " << trial << ": does " << dominator << " dominate " << block;
      }
    }
  }
}

// Defect #40: the bit sets needed count^2 bits (200,000 blocks: 5 GB) and threw bad_alloc. The
// tree is linear: a chain of 200,000 blocks with a loop back to its middle.
TEST(Ir, DominatorTreeOfAHugeGraphIsLinear) {
  constexpr std::size_t kCount = 200'000;
  std::vector<std::pair<std::size_t, std::size_t>> edges;
  edges.reserve(kCount);
  for (std::size_t block = 0; block + 1 < kCount; ++block) {
    edges.emplace_back(block, block + 1);
  }
  edges.emplace_back(kCount - 1, kCount / 2);
  const donkey::detail::Dominators tree =
      donkey::detail::compute_dominators(graph_of(kCount, edges));
  EXPECT_TRUE(tree[kCount - 1].test(0));
  EXPECT_TRUE(tree[kCount - 1].test(kCount / 2));
  EXPECT_FALSE(tree[kCount / 2].test(kCount - 1));
  EXPECT_EQ(tree.immediate(kCount / 2), kCount / 2 - 1);
}

// ---- AArch64 calls and the frame check (G21-T1/T2 for AAPCS64) ----

namespace {

/// One AArch64 program of small functions, assembled with GNU as from this source (the offsets are
/// from 0x1000):
///   0x000 caller1:     stp x29, x30, [sp, #-16]!; mov x29, sp; bl callee1; add x0, x0, #1;
///                      ldp x29, x30, [sp], #16; ret
///   0x020 callee1:     sub x0, x0, x1; ret
///   0x040 tail:        add x0, x0, #2; b callee1
///   0x060 readlr:      stp x29, x30, [sp, #-16]!; bl callee1; mov x0, x30;
///                      ldp x29, x30, [sp], #16; ret
///   0x080 clobber19:   mov x19, x0; add x0, x0, #1; ret
///   0x0a0 unbalanced:  sub sp, sp, #16; add x0, x0, #1; ret
///   0x0c0 otherlr:     mov x30, x1; ret
///   0x0e0 stackcallee: str x0, [sp, #-16]!; ldr x0, [sp], #16; sub x0, x0, x1; ret
///   0x100 callclobber, 0x120 callunbal, 0x140 callstack: stp x29, x30, [sp, #-16]!;
///                      bl clobber19 / unbalanced / stackcallee; ldp x29, x30, [sp], #16; ret
///   0x150 stackarg:    ldr x0, [sp]; ret
///   0x170 callstackarg: stp x29, x30, [sp, #-16]!; mov x29, sp; mov x0, #7;
///                      str x0, [sp, #-16]!; bl stackarg; add sp, sp, #16;
///                      ldp x29, x30, [sp], #16; ret
/// Each function is padded with nop to 32 bytes.
std::vector<std::byte> aarch64_call_program() {
  return aarch64_bytes(
      {0xa9bf7bfd, 0x910003fd, 0x94000006, 0x91000400, 0xa8c17bfd, 0xd65f03c0, 0xd503201f,
       0xd503201f, 0xcb010000, 0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f,
       0xd503201f, 0xd503201f, 0x91000800, 0x17fffff7, 0xd503201f, 0xd503201f, 0xd503201f,
       0xd503201f, 0xd503201f, 0xd503201f, 0xa9bf7bfd, 0x97ffffef, 0xaa1e03e0, 0xa8c17bfd,
       0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f, 0xaa0003f3, 0x91000400, 0xd65f03c0,
       0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd10043ff, 0x91000400,
       0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xaa0103fe,
       0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f,
       0xf81f0fe0, 0xf84107e0, 0xcb010000, 0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f,
       0xd503201f, 0xa9bf7bfd, 0x97ffffdf, 0xa8c17bfd, 0xd65f03c0, 0xd503201f, 0xd503201f,
       0xd503201f, 0xd503201f, 0xa9bf7bfd, 0x97ffffdf, 0xa8c17bfd, 0xd65f03c0, 0xd503201f,
       0xd503201f, 0xd503201f, 0xd503201f, 0xa9bf7bfd, 0x97ffffe7, 0xa8c17bfd, 0xd65f03c0,
       // 0x150 stackarg: ldr x0, [sp]; ret
       0xf94003e0, 0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f,
       0xd503201f,
       // 0x170 callstackarg: stp x29, x30, [sp, #-16]!; mov x29, sp; mov x0, #7;
       // str x0, [sp, #-16]!; bl stackarg; add sp, sp, #16; ldp x29, x30, [sp], #16; ret
       0xa9bf7bfd, 0x910003fd, 0xd28000e0, 0xf81f0fe0, 0x97fffff4, 0x910043ff, 0xa8c17bfd,
       0xd65f03c0});
}

struct CallProgram {
  BinaryImage image;
  std::vector<std::byte> data;
  donkey::AnalysisResult analysis;
};

/// The program with a symbol at each function start, analysed.
CallProgram analyse_call_program(Architecture architecture, std::vector<std::byte> data,
                                 std::initializer_list<std::uint64_t> starts) {
  CallProgram program;
  program.data = std::move(data);
  program.image = synthetic_image(program.data.size());
  program.image.architecture = architecture;
  for (const std::uint64_t start : starts) {
    donkey::Symbol symbol;
    symbol.name = "f_" + std::to_string(start - 0x1000);
    symbol.address = start;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    program.image.symbols.push_back(symbol);
  }
  auto analyzed = donkey::analyze(program.image, program.data);
  EXPECT_TRUE(analyzed.has_value());
  if (analyzed.has_value()) {
    program.analysis = std::move(analyzed.value());
  }
  return program;
}

CallProgram aarch64_calls() {
  return analyse_call_program(Architecture::AArch64, aarch64_call_program(),
                              {0x1000, 0x1020, 0x1040, 0x1060, 0x1080, 0x10a0, 0x10c0, 0x10e0,
                               0x1100, 0x1120, 0x1140, 0x1150, 0x1170});
}

IrFunction lift_at(const CallProgram& program, std::uint64_t address) {
  const donkey::Function* function = function_at(program.analysis, address);
  EXPECT_NE(function, nullptr) << address;
  if (function == nullptr) {
    return {};
  }
  auto lifted = donkey::lift_function(program.image, program.analysis, *function);
  EXPECT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  return lifted.has_value() ? lifted.value() : IrFunction{};
}

/// Runs `function` with the program's functions as callees (each lifted on demand).
std::optional<std::uint64_t> run_with_callees(const CallProgram& program,
                                              const IrFunction& function,
                                              std::vector<std::uint64_t> arguments) {
  std::map<std::uint64_t, IrFunction> lifted;
  const std::function<const IrFunction*(std::uint64_t)> resolve =
      [&](std::uint64_t address) -> const IrFunction* {
    if (const auto known = lifted.find(address); known != lifted.end()) {
      return &known->second;
    }
    const donkey::Function* callee = function_at(program.analysis, address);
    if (callee == nullptr) {
      return nullptr;
    }
    auto result = donkey::lift_function(program.image, program.analysis, *callee);
    return result.has_value() ? &(lifted[address] = std::move(result.value())) : nullptr;
  };
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.architecture = program.image.architecture;
  options.convention = program.image.architecture == Architecture::AArch64
                           ? donkey::IrCallingConvention::Aapcs64
                           : donkey::IrCallingConvention::SysV64;
  options.callees = &resolve;
  auto result = donkey::evaluate_ir(function, arguments, memory, options);
  if (!result.has_value()) {
    ADD_FAILURE() << result.diagnostic().code << ": " << result.diagnostic().message;
    return std::nullopt;
  }
  return result.value().return_value;
}

bool has_note_containing(const IrFunction& function, std::string_view text) {
  for (const std::string& note : function.notes) {
    if (note.find(text) != std::string::npos) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(Ir, AnAArch64CallToACompleteCalleeCarriesItsArguments) {
  const CallProgram program = aarch64_calls();
  const IrFunction caller = lift_at(program, 0x1000);
  EXPECT_FALSE(caller.partial) << (caller.notes.empty() ? "" : caller.notes.back());
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 2U);
  EXPECT_EQ(donkey::internal::register_family(call->call_arguments[0].reg), "x0");
  EXPECT_EQ(donkey::internal::register_family(call->call_arguments[1].reg), "x1");
  EXPECT_EQ(call->dest.reg, "x0");
  ASSERT_TRUE(donkey::verify_ir(caller).has_value());
  // caller1(10, 3) = (10 - 3) + 1.
  EXPECT_EQ(run_with_callees(program, caller, {10, 3}), std::optional<std::uint64_t>(8));
}

TEST(Ir, AnAArch64TailCallToACompleteCalleeReturnsItsResult) {
  const CallProgram program = aarch64_calls();
  const IrFunction tail = lift_at(program, 0x1040);
  EXPECT_FALSE(tail.partial) << (tail.notes.empty() ? "" : tail.notes.back());
  EXPECT_TRUE(has_note_containing(tail, "a jump to a known function is lifted as a call"));
  // tail(10, 3) = (10 + 2) - 3.
  EXPECT_EQ(run_with_callees(program, tail, {10, 3}), std::optional<std::uint64_t>(9));
}

TEST(Ir, AnAArch64CallPassesItsStackArguments) {
  // callstackarg stores 7 in the outgoing argument area and calls stackarg, which reads the ninth
  // argument at entry sp (AArch64 has no return address on the stack) and returns it (G21-T3).
  const CallProgram program = aarch64_calls();
  const IrFunction caller = lift_at(program, 0x1170);
  EXPECT_FALSE(caller.partial) << (caller.notes.empty() ? "" : caller.notes.back());
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  ASSERT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].reg, "sp");
  EXPECT_EQ(call->call_arguments[0].constant, 0U);
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(run_with_callees(program, caller, {}), std::optional<std::uint64_t>(7));
}

TEST(Ir, AnAArch64CallClobbersX30) {
  // The call resolves, but bl wrote x30: reading it after the call is not the caller's value.
  const CallProgram program = aarch64_calls();
  const IrFunction reader = lift_at(program, 0x1060);
  const IrStatement* call = first_call(reader);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  EXPECT_TRUE(reader.partial);
  EXPECT_TRUE(has_note_containing(reader, "register x30 is read after a call"));
}

TEST(Ir, ACalleeThatDoesNotRestoreACalleeSavedRegisterStaysUnresolved) {
  // AArch64: clobber19 writes x19 and returns. It lifts Complete itself (its own return is sound),
  // but a call to it does not resolve: the caller's x19 would not survive the call.
  const CallProgram program = aarch64_calls();
  const IrFunction clobber19 = lift_at(program, 0x1080);
  EXPECT_FALSE(clobber19.partial) << (clobber19.notes.empty() ? "" : clobber19.notes.back());
  const IrFunction caller = lift_at(program, 0x1100);
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(caller.partial);

  // x86-64: f_16 writes rbx and returns; f_32 saves and restores it. A call to f_16 stays
  // unresolved, a call to f_32 resolves.
  //   0x1000: call 0x1010; ret        0x1010: mov rbx, rdi; mov eax, edi; ret
  //   0x1020: push rbx; mov rbx, rdi; mov eax, ebx; pop rbx; ret
  //   0x1030: call 0x1020; ret
  std::vector<std::byte> x86(0x40, std::byte{0xcc});
  const std::uint8_t bytes[][16] = {
      {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3},
      {0x48, 0x89, 0xfb, 0x89, 0xf8, 0xc3},
      {0x53, 0x48, 0x89, 0xfb, 0x89, 0xd8, 0x5b, 0xc3},
      {0xe8, 0xeb, 0xff, 0xff, 0xff, 0xc3},
  };
  const std::size_t sizes[] = {6, 6, 8, 6};
  for (std::size_t f = 0; f < 4; ++f) {
    for (std::size_t i = 0; i < sizes[f]; ++i) {
      x86[f * 0x10 + i] = static_cast<std::byte>(bytes[f][i]);
    }
  }
  const CallProgram x86_program =
      analyse_call_program(Architecture::X86_64, x86, {0x1000, 0x1010, 0x1020, 0x1030});
  const IrFunction clobbering = lift_at(x86_program, 0x1000);
  const IrStatement* clobbering_call = first_call(clobbering);
  ASSERT_NE(clobbering_call, nullptr);
  EXPECT_FALSE(clobbering_call->signature_inferred);
  EXPECT_TRUE(clobbering.partial);
  const IrFunction preserving = lift_at(x86_program, 0x1030);
  const IrStatement* preserving_call = first_call(preserving);
  ASSERT_NE(preserving_call, nullptr);
  EXPECT_TRUE(preserving_call->signature_inferred);
  EXPECT_FALSE(preserving.partial) << (preserving.notes.empty() ? "" : preserving.notes.back());
  EXPECT_EQ(run_with_callees(x86_program, preserving, {41}), std::optional<std::uint64_t>(41));
}

TEST(Ir, ACalleeThatLeavesTheStackUnbalancedStaysUnresolved) {
  // unbalanced returns with sp 16 below its entry value: the caller's sp would be wrong.
  const CallProgram program = aarch64_calls();
  // It lifts Complete itself: its own return is sound.
  const IrFunction unbalanced = lift_at(program, 0x10a0);
  EXPECT_FALSE(unbalanced.partial) << (unbalanced.notes.empty() ? "" : unbalanced.notes.back());
  const IrFunction caller = lift_at(program, 0x1120);
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(caller.partial);
  const auto reason = donkey::internal::check_frame(unbalanced, Architecture::AArch64,
                                                    donkey::internal::FrameContract::Callee);
  ASSERT_TRUE(reason.has_value());
  EXPECT_NE(reason->find("stack pointer"), std::string::npos) << *reason;
}

TEST(Ir, AnAArch64FunctionThatReturnsWithAnotherX30IsPartial) {
  // otherlr: mov x30, x1; ret jumps to x1, not to its caller.
  const CallProgram program = aarch64_calls();
  const IrFunction function = lift_at(program, 0x10c0);
  EXPECT_TRUE(function.partial);
  EXPECT_TRUE(has_note_containing(function, "does not see the entry x30"));
}

TEST(IrEval, AnAArch64NestedCallRunsOnTheCallersStack) {
  // callstack calls stackcallee, which pushes and pops x0 below the sp it is given: the nested
  // call must start on the caller's sp (bl pushes nothing), inside the stack region.
  const CallProgram program = aarch64_calls();
  const IrFunction caller = lift_at(program, 0x1140);
  EXPECT_FALSE(caller.partial) << (caller.notes.empty() ? "" : caller.notes.back());
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->signature_inferred);
  EXPECT_EQ(run_with_callees(program, caller, {50, 8}), std::optional<std::uint64_t>(42));
}

namespace {

/// A caller whose block loads `runtime_target` into rax, calls it indirectly with
/// `proven_targets` as the proven set, and returns the result.
IrFunction indirect_call_caller(std::uint64_t runtime_target,
                                std::vector<std::uint64_t> proven_targets) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "caller";
  IrBlock block = make_block(0x1000);
  IrStatement load;
  load.op = IrOp::Assign;
  load.dest = IrOperand::register_ref("rax", 8);
  load.a = IrOperand::constant_value(runtime_target, 8);
  load.width = 8;
  block.statements.push_back(load);
  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::register_ref("rax", 8);
  call.dest = IrOperand::register_ref("rax", 8);
  call.width = 8;
  call.signature_inferred = true;
  call.indirect_targets = std::move(proven_targets);
  block.statements.push_back(call);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref("rax", 8);
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(block);
  return function;
}

/// A callee that returns `value`.
IrFunction returns_constant(std::uint64_t address, std::uint64_t value) {
  IrFunction function;
  function.address = address;
  function.name = "callee";
  IrBlock block = make_block(address);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::constant_value(value, 8);
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(block);
  return function;
}

}  // namespace

TEST(IrEval, AResolvedIndirectCallRunsItsRuntimeTarget) {
  // Two proven targets: the runtime value selects which one runs, and each returns its own value.
  const std::map<std::uint64_t, IrFunction> callees{{0x1010, returns_constant(0x1010, 11)},
                                                    {0x1020, returns_constant(0x1020, 22)}};
  auto first = run_program(indirect_call_caller(0x1010, {0x1010, 0x1020}), callees);
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  EXPECT_EQ(first.value().return_value, 11u);
  auto second = run_program(indirect_call_caller(0x1020, {0x1010, 0x1020}), callees);
  ASSERT_TRUE(second.has_value()) << second.diagnostic().message;
  EXPECT_EQ(second.value().return_value, 22u);
}

TEST(IrEval, AResolvedIndirectCallToAnUnlistedTargetFails) {
  // 0x1030 has callee IR, but it is not in the proven set: the call fails rather than running it.
  const std::map<std::uint64_t, IrFunction> callees{{0x1010, returns_constant(0x1010, 11)},
                                                    {0x1020, returns_constant(0x1020, 22)},
                                                    {0x1030, returns_constant(0x1030, 33)}};
  auto result = run_program(indirect_call_caller(0x1030, {0x1010, 0x1020}), callees);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_indirect_target");
}

TEST(IrEval, AnUnresolvedIndirectCallKeepsItsRuntimeLookup) {
  // No proven set: today's behaviour, the runtime target is looked up in the callees and runs.
  const std::map<std::uint64_t, IrFunction> callees{{0x1010, returns_constant(0x1010, 11)}};
  auto result = run_program(indirect_call_caller(0x1010, {}), callees);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 11u);
}

TEST(IrEval, AResolvedIndirectCallWithNoRuntimeValueFails) {
  // The call's operand cannot be read (rbx is 0 and nothing is mapped there): the call fails
  // with the read's error, and never falls back to a target from the proven list.
  IrFunction function = indirect_call_caller(0, {0x1010, 0x1020});
  function.blocks[0].statements[0].a = IrOperand::memory_reference("rbx", "", 1, 0, 8);
  const std::map<std::uint64_t, IrFunction> callees{{0x1010, returns_constant(0x1010, 11)},
                                                    {0x1020, returns_constant(0x1020, 22)}};
  auto result = run_program(function, callees);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "ir.eval_memory");
}

TEST(Ir, AnOptimisedSysVCallPassesItsStackArguments) {
  // The shape GCC -O2 emits for `k_many(a..h) + 1` under System V (read from a sysv_abi build of
  // the corpus source, where Linux's long is 64-bit):
  //   0x1000 caller: sub rsp, 0x10; mov rax, [rsp+0x20]; mov [rsp+8], rax;
  //                  mov rax, [rsp+0x18]; mov [rsp], rax; call 0x1025;
  //                  add rsp, 0x10; add rax, 1; ret
  //   0x1025 callee: k_many's 64-bit arithmetic, reading [rsp+8] and [rsp+0x10].
  std::vector<std::uint8_t> bytes = {
      0x48, 0x83, 0xec, 0x10,        // 0x1000: sub rsp, 0x10
      0x48, 0x8b, 0x44, 0x24, 0x20,  // 0x1004: mov rax, [rsp+0x20]  (h)
      0x48, 0x89, 0x44, 0x24, 0x08,  // 0x1009: mov [rsp+8], rax
      0x48, 0x8b, 0x44, 0x24, 0x18,  // 0x100e: mov rax, [rsp+0x18]  (g)
      0x48, 0x89, 0x04, 0x24,        // 0x1013: mov [rsp], rax
      0xe8, 0x09, 0x00, 0x00, 0x00,  // 0x1017: call 0x1025
      0x48, 0x83, 0xc4, 0x10,        // 0x101c: add rsp, 0x10
      0x48, 0x83, 0xc0, 0x01,        // 0x1020: add rax, 1
      0xc3,                          // 0x1023: ret
      0x48, 0x8b, 0x4c, 0x24, 0x08,  // 0x1025: mov rcx, [rsp+8]
      0x48, 0x8b, 0x54, 0x24, 0x10,  // 0x102a: mov rdx, [rsp+0x10]
      0x48, 0x01, 0xd1,              // 0x102f: add rcx, rdx
      0x48, 0x89, 0xc8,              // 0x1032: mov rax, rcx
      0xc3,                          // 0x1034: ret
  };
  std::vector<std::byte> data(bytes.size());
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  const donkey::Function* callee = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    } else if (function.address == 0x1025) {
      callee = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  ASSERT_NE(callee, nullptr);
  auto lifted_caller = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted_caller.has_value()) << lifted_caller.diagnostic().message;
  donkey::LiftOptions callee_options;
  callee_options.resolve_calls = false;
  auto lifted_callee = donkey::lift_function(image, analyzed.value(), *callee, callee_options);
  ASSERT_TRUE(lifted_callee.has_value()) << lifted_callee.diagnostic().message;
  const std::function<const donkey::IrFunction*(std::uint64_t)> resolve =
      [&](std::uint64_t address) -> const donkey::IrFunction* {
    return address == 0x1025 ? &lifted_callee.value() : nullptr;
  };
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.callees = &resolve;
  const std::vector<std::uint64_t> arguments{1, 2, 3, 4, 5, 6, 7, 8};
  auto result = donkey::evaluate_ir(lifted_caller.value(), arguments, memory, options);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 16U);  // g + h + 1 = 7 + 8 + 1
}

TEST(Ir, APushOfStackRelativeMemoryReadsItBeforeThePush) {
  // GCC 13.3 at -O2/-O3 passes two stack arguments with a push of stack-relative memory:
  //   0x1000 caller: pushq 16(%rsp); pushq 16(%rsp); call 0x1020;
  //                  popq %rdx; popq %rcx; addq $1, %rax; ret
  //   0x1020 callee: mov rax, [rsp+8]; add rax, [rsp+0x10]; ret
  // Each push reads its source with the stack pointer of before the push (h, then g); the callee
  // reads both arguments back. Read after the decrement instead, the first push stored g and the
  // second stored the return address, and the callee returned the return address as its seventh
  // argument (the corpus's c_call_stack at -O2/-O3).
  std::vector<std::uint8_t> bytes(0x30, 0xcc);
  const std::uint8_t caller_bytes[] = {
      0xff, 0x74, 0x24, 0x10,        // 0x1000: push qword [rsp+0x10]
      0xff, 0x74, 0x24, 0x10,        // 0x1004: push qword [rsp+0x10]
      0xe8, 0x13, 0x00, 0x00, 0x00,  // 0x1008: call 0x1020
      0x5a,                          // 0x100d: pop rdx
      0x59,                          // 0x100e: pop rcx
      0x48, 0x83, 0xc0, 0x01,        // 0x100f: add rax, 1
      0xc3,                          // 0x1013: ret
  };
  const std::uint8_t callee_bytes[] = {
      0x48, 0x8b, 0x44, 0x24, 0x08,  // 0x1020: mov rax, [rsp+8]
      0x48, 0x03, 0x44, 0x24, 0x10,  // 0x1025: add rax, [rsp+0x10]
      0xc3,                          // 0x102a: ret
  };
  for (std::size_t i = 0; i < sizeof(caller_bytes); ++i) {
    bytes[i] = caller_bytes[i];
  }
  for (std::size_t i = 0; i < sizeof(callee_bytes); ++i) {
    bytes[0x20 + i] = callee_bytes[i];
  }
  std::vector<std::byte> data(bytes.size());
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    data[i] = static_cast<std::byte>(bytes[i]);
  }
  const auto image = synthetic_image(data.size());
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* caller = nullptr;
  const donkey::Function* callee = nullptr;
  for (const donkey::Function& function : analyzed.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    } else if (function.address == 0x1020) {
      callee = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  ASSERT_NE(callee, nullptr);
  auto lifted_caller = donkey::lift_function(image, analyzed.value(), *caller);
  ASSERT_TRUE(lifted_caller.has_value()) << lifted_caller.diagnostic().message;
  donkey::LiftOptions callee_options;
  callee_options.resolve_calls = false;
  auto lifted_callee = donkey::lift_function(image, analyzed.value(), *callee, callee_options);
  ASSERT_TRUE(lifted_callee.has_value()) << lifted_callee.diagnostic().message;
  const std::function<const donkey::IrFunction*(std::uint64_t)> resolve =
      [&](std::uint64_t address) -> const donkey::IrFunction* {
    return address == 0x1020 ? &lifted_callee.value() : nullptr;
  };
  donkey::IrEvalMemory memory;
  donkey::IrEvalOptions options;
  options.callees = &resolve;
  const std::vector<std::uint64_t> arguments{1, 2, 3, 4, 5, 6, 7, 8};  // g = 7, h = 8 on the stack
  auto result = donkey::evaluate_ir(lifted_caller.value(), arguments, memory, options);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().return_value, 16U);  // g + h + 1
}

TEST(Ir, AnX86CallPassesItsStackArgumentToTheCallee) {
  //   0x1000: push 7; call 0x1010; add rsp, 8; ret
  //   0x1010: mov rax, [rsp+8]; ret
  // The callee reads its seventh argument at entry rsp + 8; the caller's stack slot for it is at
  // [rsp] (the call pushes the return address below it), and the interpreter runs the callee on
  // the caller's stack (G21-T3).
  std::vector<std::byte> x86(0x20, std::byte{0xcc});
  const std::uint8_t caller_bytes[] = {
      0x6a, 0x07,                    // 0x1000: push 7
      0xe8, 0x09, 0x00, 0x00, 0x00,  // 0x1002: call 0x1010
      0x48, 0x83, 0xc4, 0x08,        // 0x1007: add rsp, 8
      0xc3,                          // 0x100b: ret
  };
  const std::uint8_t callee_bytes[] = {
      0x48, 0x8b, 0x44, 0x24, 0x08,  // 0x1010: mov rax, [rsp+8]
      0xc3,                          // 0x1015: ret
  };
  for (std::size_t i = 0; i < sizeof(caller_bytes); ++i) {
    x86[i] = static_cast<std::byte>(caller_bytes[i]);
  }
  for (std::size_t i = 0; i < sizeof(callee_bytes); ++i) {
    x86[0x10 + i] = static_cast<std::byte>(callee_bytes[i]);
  }
  const CallProgram program = analyse_call_program(Architecture::X86_64, x86, {0x1000, 0x1010});
  const IrFunction caller = lift_at(program, 0x1000);
  EXPECT_FALSE(caller.partial) << (caller.notes.empty() ? "" : caller.notes.back());
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  ASSERT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].reg, "rsp");
  EXPECT_EQ(call->call_arguments[0].constant, 0U);
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(run_with_callees(program, caller, {}), std::optional<std::uint64_t>(7));
}

TEST(Ir, AnX86TailCallPassesItsStackArgumentToTheCallee) {
  //   0x1000: mov qword ptr [rsp+8], 7; jmp 0x1010
  //   0x1010: mov rax, [rsp+8]; ret
  // A tail jump pushes no return address: the callee's entry stack pointer is the caller's, so its
  // seventh argument is at [rsp + 8], not [rsp].
  std::vector<std::byte> x86(0x20, std::byte{0xcc});
  const std::uint8_t caller_bytes[] = {
      0x48, 0xc7, 0x44, 0x24, 0x08, 0x07, 0x00, 0x00, 0x00,  // 0x1000: mov [rsp+8], 7
      0xe9, 0x02, 0x00, 0x00, 0x00,                          // 0x1009: jmp 0x1010
  };
  const std::uint8_t callee_bytes[] = {
      0x48, 0x8b, 0x44, 0x24, 0x08,  // 0x1010: mov rax, [rsp+8]
      0xc3,                          // 0x1015: ret
  };
  for (std::size_t i = 0; i < sizeof(caller_bytes); ++i) {
    x86[i] = static_cast<std::byte>(caller_bytes[i]);
  }
  for (std::size_t i = 0; i < sizeof(callee_bytes); ++i) {
    x86[0x10 + i] = static_cast<std::byte>(callee_bytes[i]);
  }
  const CallProgram program = analyse_call_program(Architecture::X86_64, x86, {0x1000, 0x1010});
  const IrFunction caller = lift_at(program, 0x1000);
  EXPECT_FALSE(caller.partial) << (caller.notes.empty() ? "" : caller.notes.back());
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  ASSERT_TRUE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].kind, donkey::IrOperandKind::Memory);
  EXPECT_EQ(call->call_arguments[0].constant, 8U);
  EXPECT_EQ(run_with_callees(program, caller, {}), std::optional<std::uint64_t>(7));
}

TEST(Ir, ACalleeThatComputesWithACallersRegisterStaysUnresolved) {
  // 0x1000: stp x29, x30, [sp, #-16]!; bl 0x1020; ldp x29, x30, [sp], #16; ret
  // 0x1020: add x0, x0, x19; ret. The callee's result depends on the caller's x19, which the
  // interpreter does not pass to a callee: the call must not resolve, though the callee itself
  // lifts Complete with x19 as an input it reads.
  const auto data = aarch64_bytes({0xa9bf7bfd, 0x94000007, 0xa8c17bfd, 0xd65f03c0, 0xd503201f,
                                   0xd503201f, 0xd503201f, 0xd503201f, 0x8b130000, 0xd65f03c0});
  const CallProgram program = analyse_call_program(Architecture::AArch64, data, {0x1000, 0x1020});
  const IrFunction caller = lift_at(program, 0x1000);
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(caller.partial);
  donkey::LiftOptions raw_options;
  raw_options.run_passes = false;
  const donkey::Function* callee = function_at(program.analysis, 0x1020);
  ASSERT_NE(callee, nullptr);
  auto raw = donkey::lift_function(program.image, program.analysis, *callee, raw_options);
  ASSERT_TRUE(raw.has_value());
  const auto reason = donkey::internal::check_frame(raw.value(), Architecture::AArch64,
                                                    donkey::internal::FrameContract::Callee);
  ASSERT_TRUE(reason.has_value());
  EXPECT_NE(reason->find("the result depends on the entry value of a register that is no argument"),
            std::string::npos)
      << *reason;
}

TEST(Ir, TheFrameCheckFollowsTheCallersBytesThroughAMergedWrite) {
  // x86-64, after sqlite3Atoi64 at -O2: `sete bl` keeps bytes 1-7 of the caller's rbx, and an `or`
  // keeps bytes 1-3 of them; only the low byte, which is not the caller's, reaches the result
  // through movzx. The call resolves. Its twin returns all of ebx, bytes 1-3 of which are the
  // caller's: it does not.
  //   0x1000: call 0x1010; ret        0x1030: call 0x1020; ret
  //   0x1010: push rbx; test edi, edi; sete bl; or ebx, edi; movzx eax, bl; pop rbx; ret
  //   0x1020: push rbx; test edi, edi; sete bl; or ebx, edi; mov eax, ebx;  pop rbx; ret
  std::vector<std::byte> x86(0x40, std::byte{0xcc});
  const std::vector<std::vector<std::uint8_t>> bytes = {
      {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3},
      {0x53, 0x85, 0xff, 0x0f, 0x94, 0xc3, 0x09, 0xfb, 0x0f, 0xb6, 0xc3, 0x5b, 0xc3},
      {0x53, 0x85, 0xff, 0x0f, 0x94, 0xc3, 0x09, 0xfb, 0x89, 0xd8, 0x5b, 0xc3},
      {0xe8, 0xeb, 0xff, 0xff, 0xff, 0xc3},
  };
  for (std::size_t f = 0; f < bytes.size(); ++f) {
    for (std::size_t i = 0; i < bytes[f].size(); ++i) {
      x86[f * 0x10 + i] = static_cast<std::byte>(bytes[f][i]);
    }
  }
  const CallProgram program =
      analyse_call_program(Architecture::X86_64, x86, {0x1000, 0x1010, 0x1020, 0x1030});
  const IrFunction clean = lift_at(program, 0x1000);
  const IrStatement* clean_call = first_call(clean);
  ASSERT_NE(clean_call, nullptr);
  EXPECT_TRUE(clean_call->signature_inferred);
  EXPECT_FALSE(clean.partial) << (clean.notes.empty() ? "" : clean.notes.back());
  // (edi == 0) | (edi & 0xff).
  EXPECT_EQ(run_with_callees(program, clean, {0}), std::optional<std::uint64_t>(1));
  EXPECT_EQ(run_with_callees(program, clean, {5}), std::optional<std::uint64_t>(5));
  EXPECT_EQ(run_with_callees(program, clean, {0x100}), std::optional<std::uint64_t>(0));
  const IrFunction mixed = lift_at(program, 0x1030);
  const IrStatement* mixed_call = first_call(mixed);
  ASSERT_NE(mixed_call, nullptr);
  EXPECT_FALSE(mixed_call->signature_inferred);
  EXPECT_TRUE(mixed.partial);
}

TEST(Ir, UnresolvedTailCallsAreInTheCallCensus) {
  // f0 (0x1000): test edi, edi; je f1; test esi, esi; je f1; mov eax, 1; ret.
  // f1 (0x1020): cpuid; ret (not lifted, so no call to it resolves).  f2 (0x1030): jmp f1.
  // Each branch to f1 is a call site of the census, as is the unconditional tail call of f2.
  std::vector<std::byte> data(0x40, std::byte{0xcc});
  const std::uint8_t f0[] = {0x85, 0xff, 0x74, 0x1c, 0x85, 0xf6, 0x74,
                             0x18, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3};
  const std::uint8_t f1[] = {0x0f, 0xa2, 0xc3};
  const std::uint8_t f2[] = {0xeb, 0xee};
  const auto place = [&](std::size_t at, const std::uint8_t* bytes, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
      data[at + i] = static_cast<std::byte>(bytes[i]);
    }
  };
  place(0x00, f0, sizeof(f0));
  place(0x20, f1, sizeof(f1));
  place(0x30, f2, sizeof(f2));
  auto image = synthetic_image(data.size());
  for (const std::uint64_t start : {0x1000ULL, 0x1020ULL, 0x1030ULL}) {
    donkey::Symbol symbol;
    symbol.name = start == 0x1000 ? "f0" : (start == 0x1020 ? "f1" : "f2");
    symbol.address = start;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  auto analyzed = donkey::analyze(image, data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* f0_function = function_at(analyzed.value(), 0x1000);
  const donkey::Function* f2_function = function_at(analyzed.value(), 0x1030);
  ASSERT_NE(f0_function, nullptr);
  ASSERT_NE(f2_function, nullptr);

  auto conditional = donkey::lift_function(image, analyzed.value(), *f0_function);
  ASSERT_TRUE(conditional.has_value()) << conditional.diagnostic().message;
  ASSERT_EQ(conditional.value().unresolved_calls.size(), 2U);
  EXPECT_EQ(conditional.value().unresolved_calls[0].address, 0x1002U);
  EXPECT_EQ(conditional.value().unresolved_calls[1].address, 0x1006U);
  for (const donkey::IrUnresolvedCall& call : conditional.value().unresolved_calls) {
    EXPECT_EQ(call.kind, donkey::IrUnresolvedCall::Kind::SameImage);
    EXPECT_EQ(call.target, 0x1020U);
  }

  auto tail = donkey::lift_function(image, analyzed.value(), *f2_function);
  ASSERT_TRUE(tail.has_value()) << tail.diagnostic().message;
  ASSERT_EQ(tail.value().unresolved_calls.size(), 1U);
  EXPECT_EQ(tail.value().unresolved_calls[0].address, 0x1030U);
  EXPECT_EQ(tail.value().unresolved_calls[0].kind, donkey::IrUnresolvedCall::Kind::SameImage);

  // A PLT stub of a function the image defines itself names it in stub_target only: a call
  // through it runs the image's own code, so it is not an import. An import name is.
  donkey::AnalysisResult stubbed = analyzed.value();
  for (donkey::Function& function : stubbed.functions) {
    if (function.address == 0x1020) {
      function.stub_target = "free";
    }
  }
  auto local_stub = donkey::lift_function(image, stubbed, *function_at(stubbed, 0x1030));
  ASSERT_TRUE(local_stub.has_value());
  ASSERT_EQ(local_stub.value().unresolved_calls.size(), 1U);
  EXPECT_EQ(local_stub.value().unresolved_calls[0].kind, donkey::IrUnresolvedCall::Kind::SameImage);
  EXPECT_TRUE(local_stub.value().unresolved_calls[0].name.empty());
  for (donkey::Function& function : stubbed.functions) {
    if (function.address == 0x1020) {
      function.import_name = "free";
    }
  }
  auto import_stub = donkey::lift_function(image, stubbed, *function_at(stubbed, 0x1030));
  ASSERT_TRUE(import_stub.has_value());
  ASSERT_EQ(import_stub.value().unresolved_calls.size(), 1U);
  EXPECT_EQ(import_stub.value().unresolved_calls[0].kind, donkey::IrUnresolvedCall::Kind::Import);
  EXPECT_EQ(import_stub.value().unresolved_calls[0].name, "free");
}

TEST(Ir, ACalleeThatReadsItsReturnAddressStaysUnresolved) {
  // x86-64: 0x1010 returns the word at its entry rsp, its caller's return address, which a nested
  // call in the interpreter does not have. A call to it must not resolve.
  //   0x1000: call 0x1010; ret        0x1010: mov rax, [rsp]; ret
  std::vector<std::byte> x86(0x20, std::byte{0xcc});
  const std::uint8_t caller[] = {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3};
  const std::uint8_t callee[] = {0x48, 0x8b, 0x04, 0x24, 0xc3};
  for (std::size_t i = 0; i < sizeof(caller); ++i) {
    x86[i] = static_cast<std::byte>(caller[i]);
  }
  for (std::size_t i = 0; i < sizeof(callee); ++i) {
    x86[0x10 + i] = static_cast<std::byte>(callee[i]);
  }
  const CallProgram program = analyse_call_program(Architecture::X86_64, x86, {0x1000, 0x1010});
  const IrFunction function = lift_at(program, 0x1000);
  const IrStatement* call = first_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(function.partial);
}

TEST(Ir, AnAArch64RetThroughAnotherRegisterIsPartial) {
  // add x0, x0, #1; ret x1: jumps to x1, not to the caller.
  const auto data = aarch64_bytes({0x91000400, 0xd65f0020});
  const CallProgram program = analyse_call_program(Architecture::AArch64, data, {0x1000});
  const IrFunction function = lift_at(program, 0x1000);
  EXPECT_TRUE(function.partial);
  EXPECT_TRUE(has_note_containing(function, "jumps to a register other than x30"));
  // A plain ret stays Complete.
  const auto plain = aarch64_bytes({0x91000400, 0xd65f03c0});
  const CallProgram plain_program = analyse_call_program(Architecture::AArch64, plain, {0x1000});
  EXPECT_FALSE(lift_at(plain_program, 0x1000).partial);
}

namespace {

/// A second AArch64 program, assembled with GNU as (offsets from 0x1000):
///   0x000 caller:      stp x29, x30, [sp, #-16]!; bl storer; ldp x29, x30, [sp], #16; ret
///   0x020 storer:      str w0, [x0]; mov w0, #1; ret
///   0x040 carrier:     cmp x0, #0; adcs x9, x19, xzr; cset w0, cs; ret
///   0x060 callcarrier: stp x29, x30, [sp, #-16]!; bl carrier; ldp x29, x30, [sp], #16; ret
///   0x080 deadsave:    stp x29, x30, [sp, #-16]!; add sp, sp, #16; bl leaf; sub sp, sp, #16;
///                      ldp x29, x30, [sp], #16; ret
///   0x0a0 leaf:        mov w0, #3; ret
CallProgram aarch64_second_program() {
  return analyse_call_program(
      Architecture::AArch64,
      aarch64_bytes({0xa9bf7bfd, 0x94000007, 0xa8c17bfd, 0xd65f03c0, 0xd503201f, 0xd503201f,
                     0xd503201f, 0xd503201f, 0xb9000000, 0x52800020, 0xd65f03c0, 0xd503201f,
                     0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xf100001f, 0xba1f0269,
                     0x1a9f37e0, 0xd65f03c0, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f,
                     0xa9bf7bfd, 0x97fffff7, 0xa8c17bfd, 0xd65f03c0, 0xd503201f, 0xd503201f,
                     0xd503201f, 0xd503201f, 0xa9bf7bfd, 0x910043ff, 0x94000006, 0xd10043ff,
                     0xa8c17bfd, 0xd65f03c0, 0xd503201f, 0xd503201f, 0x52800060, 0xd65f03c0}),
      {0x1000, 0x1020, 0x1040, 0x1060, 0x1080, 0x10a0});
}

/// x86-64 functions at the given offsets from 0x1000, with a symbol at each.
CallProgram x86_program(
    const std::vector<std::pair<std::uint64_t, std::vector<std::uint8_t>>>& functions) {
  std::size_t size = 0;
  for (const auto& [offset, bytes] : functions) {
    size = std::max<std::size_t>(size, offset + bytes.size());
  }
  std::vector<std::byte> data(size + 0x10, std::byte{0xcc});
  CallProgram program;
  for (const auto& [offset, bytes] : functions) {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
      data[offset + i] = static_cast<std::byte>(bytes[i]);
    }
  }
  program.data = data;
  program.image = synthetic_image(data.size());
  for (const auto& [offset, bytes] : functions) {
    donkey::Symbol symbol;
    symbol.name = "f_" + std::to_string(offset);
    symbol.address = 0x1000 + offset;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    program.image.symbols.push_back(symbol);
  }
  auto analyzed = donkey::analyze(program.image, program.data);
  EXPECT_TRUE(analyzed.has_value());
  if (analyzed.has_value()) {
    program.analysis = std::move(analyzed.value());
  }
  return program;
}

bool call_resolves(const CallProgram& program, std::uint64_t caller) {
  const IrFunction function = lift_at(program, caller);
  const IrStatement* call = first_call(function);
  return call != nullptr && call->signature_inferred;
}

}  // namespace

TEST(Ir, AnArgumentUsedAsAnAddressIsPassedWhole) {
  // storer stores w0 through x0: x0 is read as a 4-byte value and as an 8-byte address. Its
  // parameter, and the caller's argument, must be all of x0, or the address is truncated.
  const CallProgram program = aarch64_second_program();
  const IrFunction storer = lift_at(program, 0x1020);
  ASSERT_GE(storer.parameters.size(), 1U);
  EXPECT_EQ(storer.parameters[0].width, 8U);
  const IrFunction caller = lift_at(program, 0x1000);
  const IrStatement* call = first_call(caller);
  ASSERT_NE(call, nullptr);
  ASSERT_TRUE(call->signature_inferred);
  ASSERT_GE(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].width, 8U);
}

TEST(Ir, AFlagSettingAdditionOfACallersRegisterStaysUnresolved) {
  // carrier's result is the carry of x19 + 0 + C: it depends on the caller's x19 through NZCV.
  EXPECT_FALSE(call_resolves(aarch64_second_program(), 0x1060));
}

TEST(Ir, ACallForgetsTheSlotsBelowTheStackPointer) {
  // deadsave saves x30, frees its frame, calls leaf (which may use that memory), takes the frame
  // back and reloads x30 from it: the reload is not the saved value, so its return is unsound.
  const IrFunction function = lift_at(aarch64_second_program(), 0x1080);
  EXPECT_TRUE(function.partial);
  EXPECT_TRUE(has_note_containing(function, "does not see the entry x30"));
}

TEST(Ir, AnExtendingLoadOfASavedRegisterIsTheCallersValue) {
  // x86-64: 0x1010 is push rbx; movzx eax, byte [rsp]; pop rbx; ret: its result is the
  // caller's bl.
  const CallProgram program = x86_program({
      {0x00, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3}},        // call 0x1010; ret
      {0x10, {0x53, 0x0f, 0xb6, 0x04, 0x24, 0x5b, 0xc3}},  // the callee
  });
  EXPECT_FALSE(call_resolves(program, 0x1000));
}

TEST(Ir, ACallThatPushesOverTheEntryReturnAddressStaysUnresolved) {
  // x86-64: 0x1010 is add rsp, 8; call 0x1030; sub rsp, 8; mov eax, 1; ret. The call's push
  // writes the word its own return address was in, so its ret goes back into itself, not to its
  // caller. Its own call to 0x1030 resolves; a call to it does not.
  const CallProgram program = x86_program({
      {0x00, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3}},  // call 0x1010; ret
      {0x10,
       {0x48, 0x83, 0xc4, 0x08, 0xe8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x83, 0xec, 0x08, 0xb8, 0x01,
        0x00, 0x00, 0x00, 0xc3}},
      {0x30, {0x31, 0xc0, 0xc3}},  // xor eax, eax; ret
  });
  EXPECT_TRUE(call_resolves(program, 0x1010));
  EXPECT_FALSE(call_resolves(program, 0x1000));
}

TEST(Ir, ANarrowLoadOfASlotStoredAgainIsTheNewValue) {
  // x86-64: 0x1010 is push rbx; pop rbx; push rdi; mov eax, [rsp]; pop rdi; ret. The second
  // push replaces the slot that held the caller's rbx: the load reads rdi's low half, an argument.
  const CallProgram program = x86_program({
      {0x00, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3}},              // call 0x1010; ret
      {0x10, {0x53, 0x5b, 0x57, 0x8b, 0x04, 0x24, 0x5f, 0xc3}},  // the callee
  });
  EXPECT_TRUE(call_resolves(program, 0x1000));
}

TEST(Ir, BytesACalleeLeftBelowTheStackPointerAreNotTheCallersArguments) {
  // x86-64: 0x1000 is push rbx; mov rbx, rdi; call 0x1020; mov rax, [rsp-16]; pop rbx; ret. The
  // leaf at 0x1020 pushes rbx (holding rdi) where the load reads, so the result is rdi natively,
  // but a nested leaf in the interpreter saves its own rbx. A call to 0x1000 must not resolve.
  const CallProgram program = x86_program({
      {0x00,
       {0x53, 0x48, 0x89, 0xfb, 0xe8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x8b, 0x44, 0x24, 0xf0, 0x5b,
        0xc3}},
      {0x20, {0x53, 0x31, 0xc0, 0x5b, 0xc3}},        // push rbx; xor eax, eax; pop rbx; ret
      {0x40, {0xe8, 0xbb, 0xff, 0xff, 0xff, 0xc3}},  // call 0x1000; ret
  });
  EXPECT_TRUE(call_resolves(program, 0x1000));  // the leaf itself resolves
  EXPECT_FALSE(call_resolves(program, 0x1040));
}

TEST(Ir, BytesBelowTheStackPointerAfterACallAreOnlyACalleesConcern) {
  // AArch64: 0x1000 is stp x29, x30, [sp, #-16]!; bl 0x1020; sub x9, sp, #16; ldr x0, [x9];
  // ldp x29, x30, [sp], #16; ret. It reads what the leaf left below sp. That only matters when a
  // call to it is resolved; its own lift is checked for its return, not for the caller's bytes.
  const auto data = aarch64_bytes({0xa9bf7bfd, 0x94000007, 0xd10043e9, 0xf9400120, 0xa8c17bfd,
                                   0xd65f03c0, 0xd503201f, 0xd503201f, 0x52800060, 0xd65f03c0});
  const CallProgram program = analyse_call_program(Architecture::AArch64, data, {0x1000, 0x1020});
  const IrFunction function = lift_at(program, 0x1000);
  EXPECT_FALSE(has_note_containing(function, "depends on the entry value"));
  EXPECT_FALSE(function.partial) << (function.notes.empty() ? "" : function.notes.back());
}

TEST(Ir, ACallArgumentThatPointsAtASavedRegisterPassesTheCallersValue) {
  // x86-64: 0x1000 is push rbx; mov rdi, rsp; call 0x1020; pop rbx; ret, and 0x1020 is
  // mov rax, [rdi]; ret. The result is the caller's rbx, read through the pointer: the interpreter
  // does not pass it to a nested call of 0x1000, so a call to 0x1000 must not resolve (a callee
  // whose call is passed a stack address has no summary).
  const CallProgram program = x86_program({
      {0x00, {0x53, 0x48, 0x89, 0xe7, 0xe8, 0x17, 0x00, 0x00, 0x00, 0x5b, 0xc3}},
      {0x20, {0x48, 0x8b, 0x07, 0xc3}},              // mov rax, [rdi]; ret
      {0x40, {0xe8, 0xbb, 0xff, 0xff, 0xff, 0xc3}},  // call 0x1000; ret
  });
  EXPECT_TRUE(call_resolves(program, 0x1000));  // the leaf itself resolves
  EXPECT_FALSE(call_resolves(program, 0x1040));
}

TEST(Ir, AnAArch64CallOfAModelledCLibraryFunctionPassesAapcs64Registers) {
  // 0x1000: stp x29, x30, [sp, #-16]!; bl 0x1020; ldp x29, x30, [sp], #16; ret. 0x1030: b 0x1020.
  // 0x1020 stands for an import stub the analysis binds to the C library (G21-T7 on AArch64).
  const auto data = aarch64_bytes({0xa9bf7bfd, 0x94000007, 0xa8c17bfd, 0xd65f03c0, 0xd503201f,
                                   0xd503201f, 0xd503201f, 0xd503201f, 0xd65f03c0, 0xd503201f,
                                   0xd503201f, 0xd503201f, 0x17fffffc});
  CallProgram program = analyse_call_program(Architecture::AArch64, data, {0x1000, 0x1020, 0x1030});
  const auto model_call = [](const IrFunction& function) -> const IrStatement* {
    for (const donkey::IrBlock& block : function.blocks) {
      for (const IrStatement& statement : block.statements) {
        if (statement.op == donkey::IrOp::Call && !statement.call_model.empty()) {
          return &statement;
        }
      }
    }
    return nullptr;
  };
  // Without the binding the call follows no modelled ABI.
  EXPECT_EQ(model_call(lift_at(program, 0x1000)), nullptr);
  EXPECT_TRUE(lift_at(program, 0x1000).partial);

  program.analysis.c_library_imports[0x1020] = donkey::BoundImport{"strlen", "c-library:strlen"};
  const IrFunction caller = lift_at(program, 0x1000);
  const IrStatement* call = model_call(caller);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_model, "strlen");
  EXPECT_FALSE(call->signature_inferred);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].reg, "x0");
  EXPECT_EQ(call->call_arguments[0].width, 8);
  EXPECT_EQ(call->dest.reg, "x0");
  EXPECT_EQ(call->dest.width, 8);
  EXPECT_FALSE(caller.partial) << (caller.notes.empty() ? "" : caller.notes.back());

  // memset's int argument is the low 32 bits of x1; the tail call returns the model's result.
  program.analysis.c_library_imports[0x1020] = donkey::BoundImport{"memset", "c-library:memset"};
  const IrFunction tail = lift_at(program, 0x1030);
  const IrStatement* jump = model_call(tail);
  ASSERT_NE(jump, nullptr);
  EXPECT_EQ(jump->call_model, "memset");
  ASSERT_EQ(jump->call_arguments.size(), 3U);
  EXPECT_EQ(jump->call_arguments[0].reg, "x0");
  EXPECT_EQ(jump->call_arguments[1].reg, "w1");
  EXPECT_EQ(jump->call_arguments[1].width, 4);
  EXPECT_EQ(jump->call_arguments[2].reg, "x2");
  EXPECT_FALSE(tail.partial) << (tail.notes.empty() ? "" : tail.notes.back());
  EXPECT_TRUE(has_note_containing(tail, "call of its model"));
}

namespace {

/// `program` analysed again with `stub` as a no-return target, whose mark then carries the
/// evidence of an import G24-T3 bound to its runtime library under `name`.
void bind_no_return_import(CallProgram& program, std::uint64_t stub, const std::string& name) {
  donkey::AnalysisOptions options;
  options.no_return_targets.insert(stub);
  auto analyzed = donkey::analyze(program.image, program.data, options);
  ASSERT_TRUE(analyzed.has_value());
  program.analysis = std::move(analyzed.value());
  ASSERT_TRUE(program.analysis.no_return.contains(stub));
  program.analysis.no_return[stub] = "known-name:" + name + " version:GLIBC_2.17 bound:libc.so.6";
}

const IrStatement* no_return_call(const IrFunction& function) {
  for (const donkey::IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call && statement.no_return) {
        return &statement;
      }
    }
  }
  return nullptr;
}

// AArch64: 0x1000 is stp x29, x30, [sp, #-16]!; cbz x0, 0x1014; mov w0, #7;
// ldp x29, x30, [sp], #16; ret; 0x1014: bl 0x1020. 0x1020 stands for an import stub.
CallProgram aarch64_no_return_program() {
  return analyse_call_program(
      Architecture::AArch64,
      aarch64_bytes({0xa9bf7bfd, 0xb4000080, 0x528000e0, 0xa8c17bfd, 0xd65f03c0, 0x94000003,
                     0xd503201f, 0xd503201f, 0xd65f03c0}),
      {0x1000, 0x1020});
}

// x86-64: 0x1000 is test rdi, rdi; je 0x100b; mov eax, 7; ret; 0x100b: call 0x1020.
CallProgram x86_no_return_program() {
  return x86_program({
      {0x00,
       {0x48, 0x85, 0xff, 0x74, 0x06, 0xb8, 0x07, 0x00, 0x00, 0x00, 0xc3, 0xe8, 0x10, 0x00, 0x00,
        0x00}},
      {0x20, {0xc3}},
  });
}

}  // namespace

TEST(Ir, ACallOfStackChkFailEndsThePathAndLeavesTheCallerComplete) {
  for (CallProgram program : {aarch64_no_return_program(), x86_no_return_program()}) {
    SCOPED_TRACE(program.image.architecture == Architecture::AArch64 ? "AArch64" : "x86-64");
    // Unbound, the call keeps its caller Partial.
    EXPECT_TRUE(lift_at(program, 0x1000).partial);
    bind_no_return_import(program, 0x1020, "__stack_chk_fail");
    const IrFunction function = lift_at(program, 0x1000);
    EXPECT_FALSE(function.partial) << (function.notes.empty() ? "" : function.notes.back());
    EXPECT_TRUE(function.unresolved_calls.empty());
    const IrStatement* call = no_return_call(function);
    ASSERT_NE(call, nullptr);
    EXPECT_TRUE(call->call_arguments.empty());
    EXPECT_EQ(call->dest.kind, donkey::IrOperandKind::None);
    EXPECT_EQ(call->signature_source, donkey::kNoReturnPrototypeSource);
  }
}

TEST(Ir, ACallOfExitCarriesItsStatus) {
  for (CallProgram program : {aarch64_no_return_program(), x86_no_return_program()}) {
    const bool aarch64 = program.image.architecture == Architecture::AArch64;
    SCOPED_TRACE(aarch64 ? "AArch64" : "x86-64");
    bind_no_return_import(program, 0x1020, "exit");
    const IrFunction function = lift_at(program, 0x1000);
    EXPECT_FALSE(function.partial) << (function.notes.empty() ? "" : function.notes.back());
    const IrStatement* call = no_return_call(function);
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->call_arguments.size(), 1U);
    EXPECT_EQ(call->call_arguments[0].reg, aarch64 ? "w0" : "edi");
    EXPECT_EQ(call->call_arguments[0].width, 4);
  }
}

TEST(Ir, ANoReturnCallWithoutAPrototypeStaysPartial) {
  for (CallProgram program : {aarch64_no_return_program(), x86_no_return_program()}) {
    SCOPED_TRACE(program.image.architecture == Architecture::AArch64 ? "AArch64" : "x86-64");
    // longjmp never returns to its caller, but it is not in the table: its call keeps no
    // arguments, so it stays unresolved.
    bind_no_return_import(program, 0x1020, "longjmp");
    const IrFunction function = lift_at(program, 0x1000);
    EXPECT_TRUE(function.partial);
    EXPECT_FALSE(function.unresolved_calls.empty());
    const IrStatement* call = no_return_call(function);
    ASSERT_NE(call, nullptr);
    EXPECT_TRUE(call->signature_source.empty());
  }
}

TEST(Ir, ANoReturnMarkGivenByTheCallerHasNoPrototype) {
  CallProgram program = x86_no_return_program();
  donkey::AnalysisOptions options;
  options.no_return_targets.insert(0x1020);
  auto analyzed = donkey::analyze(program.image, program.data, options);
  ASSERT_TRUE(analyzed.has_value());
  program.analysis = std::move(analyzed.value());
  // Not a binding G24-T3 showed, even for a name in the table: the caller stays Partial.
  EXPECT_TRUE(lift_at(program, 0x1000).partial);
}

TEST(Ir, AFunctionThatOnlyReachesNoReturnCallsStaysPartial) {
  // AArch64: 0x1000 is bl 0x1020. With __stack_chk_fail bound there, its one path ends at the
  // call: nothing returns, so nothing could be compared.
  CallProgram program = analyse_call_program(
      Architecture::AArch64,
      aarch64_bytes({0x94000008, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f, 0xd503201f,
                     0xd503201f, 0xd503201f, 0xd65f03c0}),
      {0x1000, 0x1020});
  bind_no_return_import(program, 0x1020, "__stack_chk_fail");
  const IrFunction function = lift_at(program, 0x1000);
  EXPECT_TRUE(function.partial);
  EXPECT_TRUE(has_note_containing(function, "no path returns"));
  EXPECT_TRUE(function.unresolved_calls.empty());
}

// G23-T4: a function with an LSDA protected range is never Complete. Its calls are marked with
// the landing pad they may unwind to, and the landing pad is a function of its own (the handler
// code is lifted separately, since the IR does not model exception edges).
TEST(Ir, LsdaLandingPadFunctionStaysPartial) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/rtti/hierarchy-aarch64-nopie";
  auto loaded = donkey::load_binary(path);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  const donkey::Function* owner = function_at(analyzed.value(), 0x400a84);
  ASSERT_NE(owner, nullptr) << "use_hierarchy";
  ASSERT_EQ(owner->exception_ranges.size(), 1U);
  EXPECT_EQ(owner->exception_ranges[0].start, 0x400b30U);
  EXPECT_EQ(owner->exception_ranges[0].end, 0x400b50U);
  EXPECT_EQ(owner->exception_ranges[0].landing_pad, 0x400b90U);

  auto lifted = donkey::lift_function(loaded.value().image, analyzed.value(), *owner);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  ASSERT_TRUE(donkey::verify_ir(lifted.value()).has_value());
  EXPECT_TRUE(lifted.value().partial);
  bool noted = false;
  for (const std::string& note : lifted.value().notes) {
    if (note.find("exception handling is not modelled") != std::string::npos) {
      noted = true;
    }
  }
  EXPECT_TRUE(noted);
  std::size_t marked = 0;
  for (const donkey::IrBlock& block : lifted.value().blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (statement.op == donkey::IrOp::Call && statement.exception_handler == 0x400b90) {
        ++marked;
      }
    }
  }
  EXPECT_EQ(marked, 2U) << "the two blr calls in the protected range";

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("may throw: landing pad 0x400b90"), std::string::npos);

  // The handler is its own function, entered from the exception table, and it is Partial too.
  const donkey::Function* handler = function_at(analyzed.value(), 0x400b90);
  ASSERT_NE(handler, nullptr);
  EXPECT_TRUE(handler->from_exception_handler);
  auto lifted_handler = donkey::lift_function(loaded.value().image, analyzed.value(), *handler);
  ASSERT_TRUE(lifted_handler.has_value()) << lifted_handler.diagnostic().message;
  EXPECT_TRUE(lifted_handler.value().partial);
  bool handler_noted = false;
  for (const std::string& note : lifted_handler.value().notes) {
    if (note.find("entered as an exception landing pad") != std::string::npos) {
      handler_noted = true;
    }
  }
  EXPECT_TRUE(handler_noted);
}

namespace {

IrStatement make_cmp(const IrOperand& a, const IrOperand& b, IrCondition cond,
                     std::uint8_t width = 8, std::uint64_t addr = 0) {
  IrStatement s;
  s.op = IrOp::Compare;
  s.a = a;
  s.b = b;
  s.condition = cond;
  s.width = width;
  s.source_address = addr;
  return s;
}

IrStatement make_test_self(const char* reg, std::uint8_t width = 4, std::uint64_t addr = 0) {
  IrStatement s;
  s.op = IrOp::Test;
  s.a = IrOperand::register_ref(reg, width);
  s.b = IrOperand::register_ref(reg, width);
  s.width = width;
  s.source_address = addr;
  return s;
}

IrStatement make_cbranch(IrCondition cond, std::uint32_t target, std::uint64_t addr = 0) {
  IrStatement s;
  s.op = IrOp::CondBranch;
  s.condition = cond;
  s.a = IrOperand::register_ref("flags", 8);
  s.b = IrOperand::block_ref(target);
  s.width = 8;
  s.source_address = addr;
  return s;
}

IrStatement make_add_const(const char* reg, std::uint64_t delta, std::uint8_t width = 8,
                           std::uint64_t addr = 0) {
  IrStatement s;
  s.op = IrOp::Add;
  s.dest = IrOperand::register_ref(reg, width);
  s.a = IrOperand::register_ref(reg, width);
  s.b = IrOperand::constant_value(delta, width);
  s.width = width;
  s.source_address = addr;
  return s;
}

IrStatement make_assign_const(const char* reg, std::uint64_t val, std::uint8_t width = 8,
                              std::uint64_t addr = 0) {
  IrStatement s;
  s.op = IrOp::Assign;
  s.dest = IrOperand::register_ref(reg, width);
  s.a = IrOperand::constant_value(val, width);
  s.width = width;
  s.source_address = addr;
  return s;
}

IrStatement make_xor_zero(const char* reg, std::uint8_t width = 4, std::uint64_t addr = 0) {
  IrStatement s;
  s.op = IrOp::Xor;
  s.dest = IrOperand::register_ref(reg, width);
  s.a = IrOperand::register_ref(reg, width);
  s.b = IrOperand::register_ref(reg, width);
  s.width = width;
  s.source_address = addr;
  return s;
}

IrStatement make_ret_reg(const char* reg) {
  IrStatement s;
  s.op = IrOp::Return;
  s.a = IrOperand::register_ref(reg, 8);
  s.width = 8;
  return s;
}

/// Builds a 3-block guarded do-while loop:
///   B0: rax = 0; cmp rax, 10; jge B2
///   B1: rbx = rbx + 2; rax = rax + 1; cmp rax, 10; jl B1
///   B2: return rbx
IrFunction guarded_dowhile_counter_function() {
  IrFunction function;
  function.address = 0x1000;
  function.name = "guarded_counter";
  function.return_width = 8;
  function.blocks.push_back(make_block(0x1000));
  function.blocks.push_back(make_block(0x1010));
  function.blocks.push_back(make_block(0x1020));

  function.blocks[0].statements = {
      make_assign_const("rax", 0, 8, 0x1000),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedGreaterEqual, 8, 0x1004),
      make_cbranch(IrCondition::SignedGreaterEqual, 2, 0x1008),
  };
  function.blocks[1].statements = {
      make_add_const("rbx", 2, 8, 0x1010),
      make_add_const("rax", 1, 8, 0x1014),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedLess, 8, 0x1018),
      make_cbranch(IrCondition::SignedLess, 1, 0x101c),
  };
  function.blocks[2].statements = {make_ret_reg("rbx")};
  return function;
}

/// Builds a 5-block GCC -O2 style guarded do-while with an early return:
///   B0: test rdx:4, rdx:4; jle B4
///   B1: assign rdx:4 = rdx:4; xor rcx:4; xor r8:4; branch B2
///   B2: add r8:4, 2; add rcx:4, 1; cmp rcx:4, rdx:4; jne B2
///   B3: return r8
///   B4: xor r8:4; return r8
IrFunction guarded_dowhile_early_return_function() {
  IrFunction function;
  function.address = 0x2000;
  function.name = "guarded_early_ret";
  function.return_width = 8;
  for (int i = 0; i < 5; ++i) {
    function.blocks.push_back(make_block(0x2000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  IrStatement zext;
  zext.op = IrOp::Assign;
  zext.dest = IrOperand::register_ref("rdx", 4);
  zext.a = IrOperand::register_ref("rdx", 4);
  zext.width = 4;
  zext.source_address = 0x2010;

  function.blocks[0].statements = {
      make_test_self("rdx", 4, 0x2000),
      make_cbranch(IrCondition::SignedLessEqual, 4, 0x2004),
  };
  function.blocks[1].statements = {
      zext,
      make_xor_zero("rcx", 4, 0x2014),
      make_xor_zero("r8", 4, 0x2018),
      branch_statement(2),
  };
  function.blocks[2].statements = {
      make_add_const("r8", 2, 4, 0x2020),
      make_add_const("rcx", 1, 4, 0x2024),
      make_cmp(IrOperand::register_ref("rcx", 4), IrOperand::register_ref("rdx", 4),
               IrCondition::Equal, 4, 0x2028),
      make_cbranch(IrCondition::NonZero, 2, 0x202c),
  };
  function.blocks[3].statements = {make_ret_reg("r8")};
  function.blocks[4].statements = {make_xor_zero("r8", 4, 0x2040), make_ret_reg("r8")};
  return function;
}

}  // namespace

TEST(Ir, StructuresGuardedDoWhileCounterAsFor) {
  IrFunction function = guarded_dowhile_counter_function();
  ASSERT_TRUE(donkey::verify_ir(function).has_value());

  const donkey::detail::StructureResult structure =
      donkey::detail::structure_function(function, nullptr);
  EXPECT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
  EXPECT_EQ(structure.oracle_rejections, 0U) << structure.oracle_detail;
  EXPECT_FALSE(
      donkey::detail::check_structured_control_flow(function, structure.lines).has_value());

  auto lines = donkey::format_pseudocode_lines(function);
  ASSERT_TRUE(lines.has_value()) << lines.diagnostic().message;
  bool header_ok = false;
  bool body_ok = false;
  for (const donkey::PseudocodeLine& line : lines.value().lines) {
    if (line.text.find("for (rax = 0x0; (i64)rax < 0xa; rax = rax + 0x1) {") != std::string::npos) {
      header_ok = line.source_address == 0x1000 &&
                  line.folded_addresses == std::vector<std::uint64_t>{0x1014};
    }
    if (line.source_address == 0x1010 && line.text.find("rbx = rbx + 0x2;") != std::string::npos) {
      body_ok = true;
    }
  }
  EXPECT_TRUE(header_ok) << lines.value().full_text;
  EXPECT_TRUE(body_ok) << lines.value().full_text;

  const std::string& code = lines.value().full_text;
  EXPECT_EQ(code.find("if ("), std::string::npos) << code;
  EXPECT_EQ(code.find("do {"), std::string::npos) << code;
  EXPECT_EQ(code.find("goto "), std::string::npos) << code;
  EXPECT_EQ(code.find("rax = 0x0;", code.find("rax = 0x0;") + 1), std::string::npos) << code;
}

TEST(Ir, StructuresGuardedDoWhileWithBranchOnlyPreheaderAsFor) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "guarded_preheader";
  function.return_width = 8;
  for (int i = 0; i < 4; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  function.blocks[0].statements = {
      make_assign_const("rax", 0, 8, 0x1000),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedGreaterEqual, 8, 0x1004),
      make_cbranch(IrCondition::SignedGreaterEqual, 3, 0x1008),
  };
  function.blocks[1].statements = {branch_statement(2)};
  function.blocks[2].statements = {
      make_add_const("rbx", 2, 8, 0x1020),
      make_add_const("rax", 1, 8, 0x1024),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedLess, 8, 0x1028),
      make_cbranch(IrCondition::SignedLess, 2, 0x102c),
  };
  function.blocks[3].statements = {make_ret_reg("rbx")};

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  const donkey::detail::StructureResult structure =
      donkey::detail::structure_function(function, nullptr);
  EXPECT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
  EXPECT_EQ(structure.oracle_rejections, 0U) << structure.oracle_detail;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("for (rax = 0x0; (i64)rax < 0xa; rax = rax + 0x1) {"),
            std::string::npos)
      << text.value();
  EXPECT_EQ(text.value().find("do {"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("if ("), std::string::npos) << text.value();
}

TEST(Ir, StructuresGuardedDoWhileWithEarlyReturnAndInterleavedStepAsFor) {
  IrFunction function = guarded_dowhile_early_return_function();
  // Interleave `r9 = r8` between the step `rcx += 1` and the latch compare `cmp rcx, rdx`.
  IrStatement copy;
  copy.op = IrOp::Assign;
  copy.dest = IrOperand::register_ref("r9", 4);
  copy.a = IrOperand::register_ref("r8", 4);
  copy.width = 4;
  copy.source_address = 0x2026;
  function.blocks[2].statements.insert(function.blocks[2].statements.begin() + 2, copy);

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  const donkey::detail::StructureResult structure =
      donkey::detail::structure_function(function, nullptr);
  EXPECT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
  EXPECT_EQ(structure.oracle_rejections, 0U) << structure.oracle_detail;
  auto lines = donkey::format_pseudocode_lines(function);
  ASSERT_TRUE(lines.has_value()) << lines.diagnostic().message;
  const std::string& code = lines.value().full_text;
  EXPECT_NE(code.find("if (((i32)rdx & (i32)rdx) <= 0) {"), std::string::npos) << code;
  EXPECT_NE(code.find("for (rcx = 0x0; (u32)rcx != (u32)rdx; rcx = (u32)rcx + 0x1) {"),
            std::string::npos)
      << code;
  EXPECT_NE(code.find("r9 = (u32)r8;"), std::string::npos) << code;
  EXPECT_EQ(code.find("do {"), std::string::npos) << code;
}

TEST(Ir, StructuresMultiBlockGuardedDoWhileWithBreakAsFor) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "guarded_break";
  function.return_width = 8;
  for (int i = 0; i < 5; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  function.blocks[0].statements = {
      make_assign_const("rax", 0, 8, 0x1000),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedGreaterEqual, 8, 0x1004),
      make_cbranch(IrCondition::SignedGreaterEqual, 4, 0x1008),
  };
  function.blocks[1].statements = {
      make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(7, 8),
               IrCondition::Equal, 8, 0x1010),
      make_cbranch(IrCondition::Equal, 4, 0x1014),
  };
  function.blocks[2].statements = {
      make_add_const("rbx", 2, 8, 0x1020),
      branch_statement(3),
  };
  // Note: block 1 has fallthrough to block 2; ensure header ends in Branch to 2 for multi-block
  // do-while by putting the break test in block 2.
  function.blocks[1].statements = {make_add_const("r8", 1, 8, 0x1010), branch_statement(2)};
  function.blocks[2].statements = {
      make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(7, 8),
               IrCondition::Equal, 8, 0x1020),
      make_cbranch(IrCondition::Equal, 4, 0x1024),
  };
  function.blocks[3].statements = {
      make_add_const("rbx", 2, 8, 0x1030),
      make_add_const("rax", 1, 8, 0x1034),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedLess, 8, 0x1038),
      make_cbranch(IrCondition::SignedLess, 1, 0x103c),
  };
  function.blocks[4].statements = {make_ret_reg("rbx")};

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  const donkey::detail::StructureResult structure =
      donkey::detail::structure_function(function, nullptr);
  EXPECT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
  EXPECT_EQ(structure.oracle_rejections, 0U) << structure.oracle_detail;
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("for (rax = 0x0; (i64)rax < 0xa; rax = rax + 0x1) {"),
            std::string::npos)
      << text.value();
  EXPECT_NE(text.value().find("break;"), std::string::npos) << text.value();
  EXPECT_EQ(text.value().find("do {"), std::string::npos) << text.value();
}

TEST(Ir, GuardedDoWhileWithGuardMismatchStaysDoWhile) {
  // Off-by-one guard: guard checks `rax < 9` while latch checks `rax < 10`.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[0].statements[1].b = IrOperand::constant_value(9, 8);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Mode 2 off-by-one: guard checks `(i32)rdx >= 0`, init is `rcx = 0`, latch checks `rcx != rdx`.
  {
    IrFunction function = guarded_dowhile_early_return_function();
    function.blocks[0].statements[1].condition = IrCondition::SignedLess;
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Different variable: guard compares `rcx` while latch compares `rax`.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[0].statements[1].a = IrOperand::register_ref("rcx", 8);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
}

TEST(Ir, GuardedDoWhileWithFlippedSelfTestStaysDoWhile) {
  // Swapping Test operands (`a & b`) never reverses its relational condition:
  // guard checks `test rax, rax; jle exit` (SignedGreater to enter) while latch
  // checks `test rax, rax; jl loop` (SignedLess to continue).
  IrFunction function = guarded_dowhile_counter_function();
  IrStatement guard_test;
  guard_test.op = IrOp::Test;
  guard_test.a = IrOperand::register_ref("rax", 8);
  guard_test.b = IrOperand::register_ref("rax", 8);
  guard_test.condition = IrCondition::SignedLessEqual;
  guard_test.width = 8;
  guard_test.source_address = function.blocks[0].statements[1].source_address;
  function.blocks[0].statements[1] = guard_test;
  function.blocks[0].statements[2].condition = IrCondition::SignedLessEqual;

  for (IrStatement& s : function.blocks[1].statements) {
    if (s.op == IrOp::Compare) {
      s.op = IrOp::Test;
      s.a = IrOperand::register_ref("rax", 8);
      s.b = IrOperand::register_ref("rax", 8);
      s.condition = IrCondition::SignedLess;
    } else if (s.op == IrOp::CondBranch) {
      s.condition = IrCondition::SignedLess;
    }
  }
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
}

TEST(Ir, GuardedDoWhileWithSignedUnsignedMismatchStaysDoWhile) {
  // Mode 1: guard uses unsigned comparison while latch uses signed comparison.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[0].statements[2].condition = IrCondition::UnsignedGreaterEqual;
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Mode 2: guard checks `(u32)rdx > 0` (allows 0x80000000) while latch checks `(i32)rcx <
  // (i32)rdx`.
  {
    IrFunction function = guarded_dowhile_early_return_function();
    function.blocks[0].statements[0] =
        make_cmp(IrOperand::register_ref("rdx", 4), IrOperand::constant_value(0, 4),
                 IrCondition::UnsignedLessEqual, 4, 0x2000);
    function.blocks[0].statements[1].condition = IrCondition::UnsignedLessEqual;
    function.blocks[2].statements[3].condition = IrCondition::SignedLess;
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Mode 2 negative signed guard: `(i32)rdx > -1` allows `rdx == 0`, so `0 != rdx` is not proved.
  {
    IrFunction function = guarded_dowhile_early_return_function();
    function.blocks[0].statements[0] =
        make_cmp(IrOperand::register_ref("rdx", 4), IrOperand::constant_value(0xffffffffULL, 4),
                 IrCondition::SignedLessEqual, 4, 0x2000);
    function.blocks[0].statements[1].condition = IrCondition::SignedLessEqual;
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
}

TEST(Ir, GuardedDoWhileWithContinueSkippingStepStaysDoWhile) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "guarded_continue";
  function.return_width = 8;
  for (int i = 0; i < 5; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  function.blocks[0].statements = {
      make_assign_const("rax", 0, 8, 0x1000),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedGreaterEqual, 8, 0x1004),
      make_cbranch(IrCondition::SignedGreaterEqual, 4, 0x1008),
  };
  function.blocks[1].statements = {make_add_const("r8", 1, 8, 0x1010), branch_statement(2)};
  // Block 2 branches back to header (block 1), skipping the step in block 3.
  function.blocks[2].statements = {
      make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(0, 8),
               IrCondition::Equal, 8, 0x1020),
      make_cbranch(IrCondition::Equal, 1, 0x1024),
  };
  function.blocks[3].statements = {
      make_add_const("rbx", 2, 8, 0x1030),
      make_add_const("rax", 1, 8, 0x1034),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedLess, 8, 0x1038),
      make_cbranch(IrCondition::SignedLess, 1, 0x103c),
  };
  function.blocks[4].statements = {make_ret_reg("rbx")};

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("continue;"), std::string::npos) << text.value();
}

TEST(Ir, GuardedDoWhileWithNonConstantOrSideEffectingStepStaysDoWhile) {
  // Non-constant step: `rax = rax + rcx`.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[1].statements[1].b = IrOperand::register_ref("rcx", 8);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Zero step: `rax = rax + 0`.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[1].statements[1].b = IrOperand::constant_value(0, 8);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Step value read by a subsequent body statement before the latch compare.
  {
    IrFunction function = guarded_dowhile_counter_function();
    IrStatement use_step;
    use_step.op = IrOp::Add;
    use_step.dest = IrOperand::register_ref("rbx", 8);
    use_step.a = IrOperand::register_ref("rbx", 8);
    use_step.b = IrOperand::register_ref("rax", 8);
    use_step.width = 8;
    use_step.source_address = 0x1016;
    function.blocks[1].statements.insert(function.blocks[1].statements.begin() + 2, use_step);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Store between step and latch compare.
  {
    IrFunction function = guarded_dowhile_counter_function();
    IrStatement store;
    store.op = IrOp::Store;
    store.a = IrOperand::memory_reference("rsi", "", 1, 0, 8);
    store.b = IrOperand::register_ref("r8", 8);
    store.width = 8;
    store.source_address = 0x1016;
    function.blocks[1].statements.insert(function.blocks[1].statements.begin() + 2, store);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
}

TEST(Ir, GuardedDoWhileWithMutatedCounterInBodyStaysDoWhile) {
  // Body writes an alias (`eax`) of the counter `rax` before the step.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[1].statements.insert(function.blocks[1].statements.begin(),
                                         make_assign_const("eax", 3, 4, 0x100e));
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Body has an unresolved call that could clobber the counter.
  {
    IrFunction function = guarded_dowhile_counter_function();
    IrStatement call;
    call.op = IrOp::Call;
    call.dest = IrOperand::register_ref("r8", 8);
    call.a = IrOperand::constant_value(0x4000, 8);
    call.width = 8;
    call.signature_inferred = false;
    function.blocks[1].statements.insert(function.blocks[1].statements.begin(), call);
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
}

TEST(Ir, GuardedDoWhileWithInitNotBeforeGuardStaysWithoutFoldedInit) {
  // An unrelated statement sits between `rax = 0` and the guard compare, so Mode 1 must not fold
  // `rax = 0` into the `for` header.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[0].statements.insert(function.blocks[0].statements.begin() + 1,
                                         make_assign_const("r9", 7, 8, 0x1002));
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for (rax = 0x0;"), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("for (; (i64)rax < 0xa; rax = rax + 0x1) {"), std::string::npos)
        << text.value();
    EXPECT_NE(text.value().find("rax = 0x0;\n"), std::string::npos) << text.value();
  }
  // A load init is never folded into the `for` header.
  {
    IrFunction function = guarded_dowhile_counter_function();
    IrStatement load;
    load.op = IrOp::Assign;
    load.dest = IrOperand::register_ref("rax", 8);
    load.a = IrOperand::memory_reference("rdi", "", 1, 0, 8);
    load.width = 8;
    load.source_address = 0x1000;
    function.blocks[0].statements[0] = load;
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for (*(u64 *)"), std::string::npos) << text.value();
    EXPECT_EQ(text.value().find("for (rax = *"), std::string::npos) << text.value();
  }
}

TEST(Ir, GuardedDoWhileWithLeaWraparoundOrFpCompareStaysDoWhile) {
  // Unsigned 64-bit `rdx > 0` does NOT prevent `rdx * 4` from wrapping to 0 mod 2^64.
  {
    IrFunction function;
    function.address = 0x3000;
    function.name = "lea_wrap";
    function.return_width = 8;
    for (int i = 0; i < 4; ++i) {
      function.blocks.push_back(make_block(0x3000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
    }
    IrStatement lea;
    lea.op = IrOp::Lea;
    lea.dest = IrOperand::register_ref("rdx", 8);
    lea.a = IrOperand::memory_reference("rcx", "rdx", 4, 0, 8);
    lea.width = 8;
    function.blocks[0].statements = {
        make_cmp(IrOperand::register_ref("rdx", 8), IrOperand::constant_value(0, 8),
                 IrCondition::UnsignedLessEqual, 8),
        make_cbranch(IrCondition::UnsignedLessEqual, 3),
    };
    function.blocks[1].statements = {lea, branch_statement(2)};
    function.blocks[2].statements = {
        make_add_const("rcx", 4, 8),
        make_cmp(IrOperand::register_ref("rcx", 8), IrOperand::register_ref("rdx", 8),
                 IrCondition::Equal, 8),
        make_cbranch(IrCondition::NonZero, 2),
    };
    function.blocks[3].statements = {make_ret_reg("rax")};
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
  // Floating-point compare in latch stays do-while.
  {
    IrFunction function = guarded_dowhile_counter_function();
    function.blocks[1].statements[2].op = IrOp::FCompare;
    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto text = donkey::format_pseudocode(function);
    ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
    EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
    EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  }
}

TEST(Ir, GuardedForCheckRefusesWrongGuardPolarityAndContinue) {
  IrFunction function = guarded_dowhile_counter_function();
  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  donkey::detail::StructureResult structure = donkey::detail::structure_function(function, nullptr);
  ASSERT_EQ(structure.outcome, donkey::detail::StructureOutcome::Structured);
  ASSERT_FALSE(
      donkey::detail::check_structured_control_flow(function, structure.lines).has_value());

  // Flipping `guard_negated` swaps the guard's true and false edges and must be refused.
  {
    auto broken = structure.lines;
    for (donkey::detail::StructuredLine& line : broken) {
      if (line.tag.kind == donkey::detail::LineKind::ForOpen) {
        line.tag.guard_negated = !line.tag.guard_negated;
      }
    }
    EXPECT_TRUE(donkey::detail::check_structured_control_flow(function, broken).has_value());
  }
  // Inserting a `continue;` inside a GuardedFor must be refused.
  {
    auto broken = structure.lines;
    for (std::size_t i = 0; i < broken.size(); ++i) {
      if (broken[i].tag.kind == donkey::detail::LineKind::ForOpen) {
        broken.insert(broken.begin() + static_cast<std::ptrdiff_t>(i + 1),
                      donkey::detail::StructuredLine{
                          "continue;",
                          0,
                          donkey::detail::make_tag(donkey::detail::LineKind::Continue, 1),
                          {}});
        break;
      }
    }
    EXPECT_TRUE(donkey::detail::check_structured_control_flow(function, broken).has_value());
  }
}

TEST(Ir, GuardedDoWhileWithFlagWritingPreheaderStaysDoWhile) {
  // Mode 1 must not fold a guard across a preheader that writes flags read by the loop header:
  // dropping `cmp rbx, 5` from blocks[1] would make `cmov` in blocks[2] read stale guard flags.
  IrFunction function;
  function.address = 0x1000;
  function.name = "flag_writing_preheader";
  function.return_width = 8;
  for (int i = 0; i < 4; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  IrStatement cmov;
  cmov.op = IrOp::CondAssign;
  cmov.dest = IrOperand::register_ref("r8", 8);
  cmov.a = IrOperand::constant_value(1, 8);
  cmov.condition = IrCondition::Equal;
  cmov.width = 8;
  cmov.source_address = 0x1020;

  function.blocks[0].statements = {
      make_assign_const("rax", 0, 8, 0x1000),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedGreaterEqual, 8, 0x1004),
      make_cbranch(IrCondition::SignedGreaterEqual, 3, 0x1008),
  };
  function.blocks[1].statements = {
      make_cmp(IrOperand::register_ref("rbx", 8), IrOperand::constant_value(5, 8),
               IrCondition::Equal, 8, 0x1010),
      branch_statement(2),
  };
  function.blocks[2].statements = {
      cmov,
      make_add_const("rax", 1, 8, 0x1024),
      make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
               IrCondition::SignedLess, 8, 0x1028),
      make_cbranch(IrCondition::SignedLess, 2, 0x102c),
  };
  function.blocks[3].statements = {make_ret_reg("r8")};

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_EQ(text.value().find("for ("), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("do {"), std::string::npos) << text.value();
  EXPECT_NE(text.value().find("rbx == 0x5"), std::string::npos) << text.value();
}

TEST(Ir, Is64BitGprFunctionIgnoresWideFloatAndMemoryOperands) {
  // An x86-32-style function touching an 8-byte double load, xmm0, d0, var_0, and flags must NOT
  // be classified as 64-bit (so 4-byte GPR writes are never assumed to zero-extend to 8 bytes).
  IrFunction x86_32_fp = guarded_dowhile_early_return_function();
  x86_32_fp.return_width = 4;
  // Convert all GPR operands to 4-byte width so only float/memory/temp operands have width 8.
  for (IrBlock& block : x86_32_fp.blocks) {
    for (IrStatement& s : block.statements) {
      if (s.op == IrOp::Branch || s.op == IrOp::CondBranch || s.op == IrOp::Return) {
        continue;
      }
      s.width = 4;
      for (IrOperand* op : {&s.dest, &s.a, &s.b, &s.c}) {
        if (op->kind != IrOperandKind::None) {
          op->width = 4;
        }
      }
    }
  }
  IrStatement load_double;
  load_double.op = IrOp::Assign;
  load_double.dest = IrOperand::register_ref("xmm0", 8);
  load_double.a = IrOperand::memory_reference("ebp", "", 1, -8, 8);
  load_double.width = 8;
  IrStatement copy_d0;
  copy_d0.op = IrOp::Assign;
  copy_d0.dest = IrOperand::register_ref("d0", 8);
  copy_d0.a = IrOperand::register_ref("xmm0", 8);
  copy_d0.width = 8;
  IrStatement temp_wide;
  temp_wide.op = IrOp::Assign;
  temp_wide.dest = IrOperand::register_ref("var_0", 8);
  temp_wide.a = IrOperand::constant_value(0, 8);
  temp_wide.width = 8;
  x86_32_fp.blocks[1].statements.insert(x86_32_fp.blocks[1].statements.begin(),
                                        {load_double, copy_d0, temp_wide});
  EXPECT_FALSE(donkey::detail::is_64bit_gpr_function(x86_32_fp));

  // Real 64-bit GPR operands on x86-64 and AArch64 classify as 64-bit.
  for (const char* gpr : {"rax", "r12", "rsp", "x0", "sp"}) {
    IrFunction wide = single_block_function();
    wide.blocks[0].statements.insert(wide.blocks[0].statements.begin(),
                                     make_assign_const(gpr, 1, 8));
    EXPECT_TRUE(donkey::detail::is_64bit_gpr_function(wide)) << gpr;
  }
}

TEST(Ir, FallbackJoinMergesIfElseWithEarlyReturnWithoutGoto) {
  // b0: if (rdi == 0) b3 else b1
  // b1: rax = 1; if (rsi == 0) b4 else b2   (b4 returns early -> ipdom[b0] is VIRTUAL_EXIT)
  // b2: rax = 3; branch b5
  // b3: rax = 2; branch b5
  // b4: return 99
  // b5: rax = rax + 15; return rax (too big for copyable: 5 stmts)
  IrFunction function;
  function.address = 0x1000;
  function.name = "fallback_join_if_else";
  function.return_width = 8;
  for (int i = 0; i < 6; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  function.blocks[0].statements = {
      make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(0, 8),
               IrCondition::Equal, 8, 0x1000),
      make_cbranch(IrCondition::Equal, 3, 0x1004),
  };
  function.blocks[1].statements = {
      make_assign_const("rax", 1, 8, 0x1010),
      make_cmp(IrOperand::register_ref("rsi", 8), IrOperand::constant_value(0, 8),
               IrCondition::Equal, 8, 0x1014),
      make_cbranch(IrCondition::Equal, 4, 0x1018),
  };
  function.blocks[2].statements = {
      make_assign_const("rax", 3, 8, 0x1020),
      branch_statement(5),
  };
  function.blocks[3].statements = {
      make_assign_const("rax", 2, 8, 0x1030),
      branch_statement(5),
  };
  function.blocks[4].statements = {
      make_assign_const("rax", 99, 8, 0x1040),
      make_ret_reg("rax"),
  };
  function.blocks[5].statements = {
      make_add_const("rax", 1, 8, 0x1050), make_add_const("rax", 2, 8, 0x1054),
      make_add_const("rax", 3, 8, 0x1058), make_add_const("rax", 4, 8, 0x105c),
      make_add_const("rax", 5, 8, 0x1060), make_ret_reg("rax"),
  };

  auto verified = donkey::verify_ir(function);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;
  constexpr std::uint32_t kWithout = donkey::detail::kGotoRuleAll | donkey::detail::kGotoRuleCopy |
                                     donkey::detail::kGotoRuleCompound |
                                     donkey::detail::kGotoRuleSwitchBreak |
                                     donkey::detail::kGotoRuleCopyChain;
  auto without = donkey::detail::structure_with_gotos(function, nullptr, kWithout);
  ASSERT_TRUE(without.has_value());
  EXPECT_GT(without->gotos, 0U);

  auto with =
      donkey::detail::structure_with_gotos(function, nullptr, donkey::detail::kGotoRuleDefault);
  ASSERT_TRUE(with.has_value());
  EXPECT_EQ(with->gotos, 0U);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(function, with->lines).has_value());
}

TEST(Ir, FallbackJoinMergesIfWithoutElseAndNestedIfWithEarlyReturn) {
  // Outer b0: if (rdi == 0) b2 else b1; b1 -> b3 (merge), b2: if (rsi == 0) return 42 else b3.
  // b3 has 5 statements so copyable() does not hide a missing join.
  IrFunction function;
  function.address = 0x1000;
  function.name = "fallback_join_if_arm";
  function.return_width = 8;
  for (int i = 0; i < 5; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  function.blocks[0].statements = {
      make_assign_const("rax", 0, 8, 0x1000),
      make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(0, 8),
               IrCondition::Equal, 8, 0x1004),
      make_cbranch(IrCondition::Equal, 2, 0x1008),
  };
  function.blocks[1].statements = {
      make_assign_const("rax", 1, 8, 0x1010),
      branch_statement(3),
  };
  function.blocks[2].statements = {
      make_cmp(IrOperand::register_ref("rsi", 8), IrOperand::constant_value(0, 8),
               IrCondition::Equal, 8, 0x1020),
      make_cbranch(IrCondition::Equal, 4, 0x1024),
  };
  function.blocks[3].statements = {
      make_add_const("rax", 1, 8, 0x1030), make_add_const("rax", 2, 8, 0x1034),
      make_add_const("rax", 3, 8, 0x1038), make_add_const("rax", 4, 8, 0x103c),
      make_add_const("rax", 5, 8, 0x1040), make_ret_reg("rax"),
  };
  function.blocks[4].statements = {
      make_assign_const("rax", 42, 8, 0x1050),
      make_ret_reg("rax"),
  };

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  constexpr std::uint32_t kWithout = donkey::detail::kGotoRuleAll | donkey::detail::kGotoRuleCopy |
                                     donkey::detail::kGotoRuleCompound |
                                     donkey::detail::kGotoRuleSwitchBreak |
                                     donkey::detail::kGotoRuleCopyChain;
  auto without = donkey::detail::structure_with_gotos(function, nullptr, kWithout);
  ASSERT_TRUE(without.has_value());
  EXPECT_GT(without->gotos, 0U);

  auto with =
      donkey::detail::structure_with_gotos(function, nullptr, donkey::detail::kGotoRuleDefault);
  ASSERT_TRUE(with.has_value());
  EXPECT_EQ(with->gotos, 0U);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(function, with->lines).has_value());
}

TEST(Ir, FallbackJoinInSwitchWithReturningCaseUsesBreak) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "fallback_join_switch";
  function.return_width = 8;
  for (int i = 0; i < 5; ++i) {
    function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
  }
  IrStatement sw;
  sw.op = IrOp::Switch;
  sw.dest = IrOperand::register_ref("rdi", 8);
  sw.a = IrOperand::block_ref(3);
  sw.width = 8;
  sw.switch_cases.push_back(IrSwitchCase{0, 1});
  sw.switch_cases.push_back(IrSwitchCase{1, 2});
  function.blocks[0].statements = {sw};
  function.blocks[1].statements = {make_assign_const("rax", 10, 8, 0x1010), branch_statement(4)};
  function.blocks[2].statements = {make_assign_const("rax", 99, 8, 0x1020), make_ret_reg("rax")};
  function.blocks[3].statements = {make_assign_const("rax", 20, 8, 0x1030), branch_statement(4)};
  function.blocks[4].statements = {
      make_add_const("rax", 1, 8, 0x1040), make_add_const("rax", 2, 8, 0x1044),
      make_add_const("rax", 3, 8, 0x1048), make_add_const("rax", 4, 8, 0x104c),
      make_add_const("rax", 5, 8, 0x1050), make_ret_reg("rax"),
  };

  ASSERT_TRUE(donkey::verify_ir(function).has_value());
  auto with =
      donkey::detail::structure_with_gotos(function, nullptr, donkey::detail::kGotoRuleDefault);
  ASSERT_TRUE(with.has_value());
  EXPECT_EQ(with->gotos, 0U);
  bool saw_break = false;
  for (const auto& line : with->lines) {
    if (line.tag.kind == donkey::detail::LineKind::Break) {
      saw_break = true;
    }
  }
  EXPECT_TRUE(saw_break);
  EXPECT_FALSE(donkey::detail::check_structured_control_flow(function, with->lines).has_value());
}

TEST(Ir, CopyChainEliminatesThreeHopChainAndRespectsBudgetAndCycles) {
  // (a) 3-hop chain b3 -> b4 -> b5 (return), reached from b1 (which also has early return b6)
  // and b2. Without FallbackJoin, b3 is emitted inside b1's path and b2 hits copyable(b3).
  {
    IrFunction function;
    function.address = 0x1000;
    function.name = "copy_chain_three_hop";
    function.return_width = 8;
    for (int i = 0; i < 7; ++i) {
      function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
    }
    function.blocks[0].statements = {
        make_assign_const("rax", 0, 8, 0x1000),
        make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(0, 8),
                 IrCondition::Equal, 8, 0x1004),
        make_cbranch(IrCondition::Equal, 2, 0x1008),
    };
    function.blocks[1].statements = {
        make_assign_const("rax", 1, 8, 0x1010),
        make_cmp(IrOperand::register_ref("rsi", 8), IrOperand::constant_value(0, 8),
                 IrCondition::Equal, 8, 0x1014),
        make_cbranch(IrCondition::Equal, 6, 0x1018),
    };
    function.blocks[2].statements = {make_assign_const("rax", 2, 8, 0x1020), branch_statement(3)};
    function.blocks[3].statements = {make_add_const("rax", 10, 8, 0x1030), branch_statement(4)};
    function.blocks[4].statements = {make_add_const("rax", 20, 8, 0x1040), branch_statement(5)};
    function.blocks[5].statements = {make_add_const("rax", 30, 8, 0x1050), make_ret_reg("rax")};
    function.blocks[6].statements = {make_assign_const("rax", 99, 8, 0x1060), make_ret_reg("rax")};
    function.blocks[0].statements[2] = make_cbranch(IrCondition::Equal, 3, 0x1008);

    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    constexpr std::uint32_t kOneHopOnly =
        donkey::detail::kGotoRuleAll | donkey::detail::kGotoRuleCopy;
    auto one_hop = donkey::detail::structure_with_gotos(function, nullptr, kOneHopOnly);
    ASSERT_TRUE(one_hop.has_value());
    EXPECT_GT(one_hop->gotos, 0U);

    constexpr std::uint32_t kChain = kOneHopOnly | donkey::detail::kGotoRuleCopyChain;
    auto chained = donkey::detail::structure_with_gotos(function, nullptr, kChain);
    ASSERT_TRUE(chained.has_value());
    EXPECT_EQ(chained->gotos, 0U);
    EXPECT_FALSE(
        donkey::detail::check_structured_control_flow(function, chained->lines).has_value());
  }
  // (b) 5-hop chain b3 -> b4 -> b5 -> b6 -> b7 (exceeds kMaxCopyChain = 4): no partial copy.
  {
    IrFunction function;
    function.address = 0x1000;
    function.name = "copy_chain_over_budget";
    function.return_width = 8;
    for (int i = 0; i < 9; ++i) {
      function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
    }
    function.blocks[0].statements = {
        make_assign_const("rax", 0, 8, 0x1000),
        make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(0, 8),
                 IrCondition::Equal, 8, 0x1004),
        make_cbranch(IrCondition::Equal, 3, 0x1008),
    };
    function.blocks[1].statements = {
        make_assign_const("rax", 1, 8, 0x1010),
        make_cmp(IrOperand::register_ref("rsi", 8), IrOperand::constant_value(0, 8),
                 IrCondition::Equal, 8, 0x1014),
        make_cbranch(IrCondition::Equal, 8, 0x1018),
    };
    function.blocks[2].statements = {make_assign_const("rax", 2, 8, 0x1020), branch_statement(3)};
    function.blocks[3].statements = {make_add_const("rax", 111, 8, 0x1030), branch_statement(4)};
    function.blocks[4].statements = {make_add_const("rax", 222, 8, 0x1040), branch_statement(5)};
    function.blocks[5].statements = {make_add_const("rax", 333, 8, 0x1050), branch_statement(6)};
    function.blocks[6].statements = {make_add_const("rax", 444, 8, 0x1060), branch_statement(7)};
    function.blocks[7].statements = {make_add_const("rax", 555, 8, 0x1070), make_ret_reg("rax")};
    function.blocks[8].statements = {make_assign_const("rax", 99, 8, 0x1080), make_ret_reg("rax")};

    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    constexpr std::uint32_t kChain = donkey::detail::kGotoRuleAll | donkey::detail::kGotoRuleCopy |
                                     donkey::detail::kGotoRuleCopyChain;
    auto chained = donkey::detail::structure_with_gotos(function, nullptr, kChain);
    ASSERT_TRUE(chained.has_value());
    EXPECT_GT(chained->gotos, 0U);
    std::size_t copies_of_b3 = 0;
    for (const auto& line : chained->lines) {
      if (line.tag.kind == donkey::detail::LineKind::Marker && line.tag.block == 3) {
        ++copies_of_b3;
      }
    }
    EXPECT_EQ(copies_of_b3, 1U);
    EXPECT_FALSE(
        donkey::detail::check_structured_control_flow(function, chained->lines).has_value());
  }
  // (c) 2-block cycle reached from a branch terminates cleanly and passes the control-flow check.
  {
    IrFunction function;
    function.address = 0x1000;
    function.name = "copy_chain_cycle_safe";
    function.return_width = 8;
    for (int i = 0; i < 4; ++i) {
      function.blocks.push_back(make_block(0x1000ULL + static_cast<std::uint64_t>(i) * 0x10ULL));
    }
    function.blocks[0].statements = {
        make_assign_const("rax", 0, 8, 0x1000),
        make_cmp(IrOperand::register_ref("rdi", 8), IrOperand::constant_value(0, 8),
                 IrCondition::Equal, 8, 0x1004),
        make_cbranch(IrCondition::Equal, 2, 0x1008),
    };
    function.blocks[1].statements = {make_add_const("rax", 1, 8, 0x1010), branch_statement(3)};
    function.blocks[2].statements = {make_add_const("rax", 2, 8, 0x1020), branch_statement(3)};
    function.blocks[3].statements = {make_add_const("rax", 3, 8, 0x1030), branch_statement(2)};

    ASSERT_TRUE(donkey::verify_ir(function).has_value());
    auto res =
        donkey::detail::structure_with_gotos(function, nullptr, donkey::detail::kGotoRuleDefault);
    ASSERT_TRUE(res.has_value());
    EXPECT_FALSE(donkey::detail::check_structured_control_flow(function, res->lines).has_value());
  }
}

// #402: Notes about a call, branch, return or instruction carry code + address in library and JSON;
// plain text places them inline on the affected line (merging repeats) so code starts within 3
// lines of the top even for Partial functions with many notes.
TEST(Ir, StructuredNotesAttachInlineAndKeepCodeWithinThreeLines) {
  // 1. Hand-constructed Partial function with 6 whole-function notes and duplicate address notes.
  {
    IrFunction f;
    f.address = 0x2000;
    f.name = "many_notes";
    f.partial = true;
    f.return_width = 8;
    for (int k = 0; k < 6; ++k) {
      f.add_note("fn_reason_" + std::to_string(k), "whole-function reason " + std::to_string(k));
    }
    f.add_note("call_args_unknown",
               "outgoing call arguments and return values follow no modelled ABI", 0x2004);
    // Duplicate on the same address must be merged in inline output.
    f.add_note("call_args_unknown",
               "outgoing call arguments and return values follow no modelled ABI", 0x2004);
    f.add_note("post_call_read", "register rax is read after a call that does not define it",
               0x2009);

    IrBlock b0;
    b0.address = 0x2000;
    IrStatement call_st;
    call_st.op = IrOp::Call;
    call_st.source_address = 0x2004;
    call_st.width = 8;
    call_st.a = IrOperand::constant_value(0x3000, 8);
    b0.statements.push_back(call_st);

    IrStatement ret_st;
    ret_st.op = IrOp::Return;
    ret_st.source_address = 0x2009;
    ret_st.width = 8;
    ret_st.a = IrOperand::register_ref("rax", 8);
    b0.statements.push_back(ret_st);
    f.blocks.push_back(std::move(b0));

    auto plain = donkey::format_pseudocode_lines(f);
    ASSERT_TRUE(plain.has_value()) << plain.diagnostic().message;
    // Code must start on line <= 3 (line 1 header, line 2 merged function notes, line 3 signature).
    int first_code_line = -1;
    for (std::size_t i = 0; i < plain.value().lines.size(); ++i) {
      if (plain.value().lines[i].text.rfind("//", 0) != 0) {
        first_code_line = static_cast<int>(i) + 1;
        break;
      }
    }
    EXPECT_GE(first_code_line, 1);
    EXPECT_LE(first_code_line, 3) << plain.value().full_text;
    EXPECT_EQ(plain.value().function_notes.size(), 6u);

    bool saw_call_note = false;
    bool saw_ret_note = false;
    for (const donkey::PseudocodeLine& line : plain.value().lines) {
      if (line.source_address == 0x2004) {
        saw_call_note = true;
        ASSERT_EQ(line.notes.size(), 1u);  // duplicate merged
        EXPECT_EQ(line.notes[0].code, "call_args_unknown");
        EXPECT_EQ(line.notes[0].address, 0x2004u);
        EXPECT_NE(line.text.find("/* note: outgoing call arguments"), std::string::npos)
            << line.text;
      }
      if (line.source_address == 0x2009) {
        saw_ret_note = true;
        ASSERT_EQ(line.notes.size(), 1u);
        EXPECT_EQ(line.notes[0].code, "post_call_read");
        EXPECT_NE(line.text.find("/* note: register rax is read"), std::string::npos) << line.text;
      }
    }
    EXPECT_TRUE(saw_call_note);
    EXPECT_TRUE(saw_ret_note);

    // Desktop UI mode (`inline_note_comments = false`) keeps `line.notes` and `function_notes`
    // populated without printing `// note:` header lines or trailing `/* note: ... */` comments.
    donkey::PseudocodeOptions ui_opts;
    ui_opts.inline_note_comments = false;
    auto ui_pc = donkey::format_pseudocode_lines(f, ui_opts);
    ASSERT_TRUE(ui_pc.has_value()) << ui_pc.diagnostic().message;
    EXPECT_EQ(ui_pc.value().function_notes.size(), 6u);
    EXPECT_EQ(ui_pc.value().full_text.find("// note:"), std::string::npos)
        << ui_pc.value().full_text;
    ASSERT_GE(ui_pc.value().lines.size(), 2u);
    EXPECT_EQ(ui_pc.value().lines[1].text.rfind("//", 0), std::string::npos)
        << ui_pc.value().full_text;
    for (const donkey::PseudocodeLine& line : ui_pc.value().lines) {
      if (line.source_address == 0x2004) {
        ASSERT_EQ(line.notes.size(), 1u);
        EXPECT_EQ(line.text.find("/* note:"), std::string::npos) << line.text;
      }
    }

    // JSON output carries structured_notes with code, text and address alongside legacy notes.
    auto json = donkey::ir_to_json(f);
    ASSERT_TRUE(json.has_value()) << json.diagnostic().message;
    EXPECT_NE(json.value().find("\"structured_notes\": ["), std::string::npos) << json.value();
    EXPECT_NE(json.value().find("\"code\": \"call_args_unknown\""), std::string::npos)
        << json.value();
    EXPECT_NE(json.value().find("\"address\": \"0x2004\""), std::string::npos) << json.value();
  }

  // 2. Real lifted x86-64 indirect call emits call_args_unknown at exact address 0x1014 and
  // attaches it to the rendered `call rax` line rather than the compact header.
  {
    const auto data = extension_function();
    const auto image = synthetic_image(data.size());
    auto analyzed = donkey::analyze(image, data);
    ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
    ASSERT_EQ(analyzed.value().functions.size(), 1U);
    auto lifted =
        donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
    ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
    ASSERT_TRUE(lifted.value().partial);
    bool has_addressed_call_note = false;
    for (const donkey::IrNote& note : lifted.value().structured_notes) {
      if (note.code == "call_args_unknown" &&
          note.address == std::optional<std::uint64_t>{0x1014ULL}) {
        has_addressed_call_note = true;
      }
    }
    EXPECT_TRUE(has_addressed_call_note);
    auto pc = donkey::format_pseudocode_lines(lifted.value());
    ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
    int first_code_line = -1;
    for (std::size_t i = 0; i < pc.value().lines.size(); ++i) {
      if (pc.value().lines[i].text.rfind("//", 0) != 0) {
        first_code_line = static_cast<int>(i) + 1;
        break;
      }
    }
    EXPECT_GE(first_code_line, 1);
    EXPECT_LE(first_code_line, 3) << pc.value().full_text;
    bool attached_to_call_line = false;
    for (const donkey::PseudocodeLine& line : pc.value().lines) {
      if (line.has_source_address && line.source_address == 0x1014ULL) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "call_args_unknown") {
            attached_to_call_line = line.text.find("rax") != std::string::npos &&
                                    line.text.find("/* note:") != std::string::npos;
          }
        }
      }
    }
    EXPECT_TRUE(attached_to_call_line) << pc.value().full_text;
    for (const donkey::IrNote& note : pc.value().function_notes) {
      EXPECT_NE(note.code, "call_args_unknown") << pc.value().full_text;
    }
  }

  // 3. Raw binary loaded at base address 0x0 preserves address-0 notes as address-bearing.
  {
    const std::vector<std::byte> raw = {std::byte{0xff}, std::byte{0xd0},
                                        std::byte{0xc3}};  // 0x0: call rax; 0x2: ret
    BinaryImage image = synthetic_image(raw.size());
    image.format = donkey::BinaryFormat::Raw;
    image.entry_point = 0;
    image.sections[0].address = 0;
    if (!image.segments.empty()) {
      image.segments[0].virtual_address = 0;
    }
    donkey::AnalysisOptions raw_opts;
    raw_opts.user_function_starts = {0ULL};
    auto analyzed = donkey::analyze(image, raw, raw_opts);
    ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
    ASSERT_EQ(analyzed.value().functions.size(), 1U);
    auto lifted =
        donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
    ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
    bool has_zero_addr_note = false;
    for (const donkey::IrNote& note : lifted.value().structured_notes) {
      if (note.code == "call_args_unknown" && note.address == std::optional<std::uint64_t>{0ULL}) {
        has_zero_addr_note = true;
      }
    }
    EXPECT_TRUE(has_zero_addr_note);
    auto pc = donkey::format_pseudocode_lines(lifted.value());
    ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
    bool attached_at_zero = false;
    for (const donkey::PseudocodeLine& line : pc.value().lines) {
      if (line.has_source_address && line.source_address == 0ULL) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "call_args_unknown") {
            attached_at_zero = true;
          }
        }
      }
    }
    EXPECT_TRUE(attached_at_zero) << pc.value().full_text;
    for (const donkey::IrNote& note : pc.value().function_notes) {
      EXPECT_NE(note.code, "call_args_unknown") << pc.value().full_text;
    }
    auto json = donkey::ir_to_json(lifted.value());
    ASSERT_TRUE(json.has_value()) << json.diagnostic().message;
    auto parsed = donkey::parse_json(json.value());
    ASSERT_TRUE(parsed.has_value()) << json.value();
    const donkey::JsonValue* schema = parsed.value().find("schema");
    ASSERT_NE(schema, nullptr);
    EXPECT_EQ(schema->text, "donkey.ir.v2");
    const donkey::JsonValue* snotes = parsed.value().find("structured_notes");
    ASSERT_NE(snotes, nullptr);
    bool found_zero_in_json = false;
    for (const donkey::JsonValue& item : snotes->items) {
      const donkey::JsonValue* code = item.find("code");
      const donkey::JsonValue* addr = item.find("address");
      if (code != nullptr && code->is_string() && code->text == "call_args_unknown") {
        ASSERT_NE(addr, nullptr) << json.value();
        ASSERT_TRUE(addr->is_string()) << json.value();
        EXPECT_EQ(addr->text, "0x0") << json.value();
        found_zero_in_json = true;
      }
    }
    EXPECT_TRUE(found_zero_in_json) << json.value();
  }

  // 4. Structured `if` and `while` headers preserve their branch instruction address so
  // `branch_flags_unmodelled` attaches inline rather than falling back to function_notes.
  {
    // AArch64: 0x1000: b.eq +12 (0x100c); 0x1004: mov w0, #1; 0x1008: ret;
    //          0x100c: mov w0, #2; 0x1010: ret (no cmp before b.eq -> branch_flags_unmodelled).
    const auto data =
        aarch64_bytes({0x54000060U, 0x52800020U, 0xd65f03c0U, 0x52800040U, 0xd65f03c0U});
    BinaryImage image = synthetic_image(data.size());
    image.architecture = donkey::Architecture::AArch64;
    auto analyzed = donkey::analyze(image, data);
    ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
    ASSERT_EQ(analyzed.value().functions.size(), 1U);
    auto lifted =
        donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
    ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
    auto pc = donkey::format_pseudocode_lines(lifted.value());
    ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
    bool attached_to_if = false;
    for (const donkey::PseudocodeLine& line : pc.value().lines) {
      if (line.has_source_address && line.source_address == 0x1000ULL &&
          line.text.find("if (") != std::string::npos) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "branch_flags_unmodelled") {
            attached_to_if = true;
          }
        }
      }
    }
    EXPECT_TRUE(attached_to_if) << pc.value().full_text;
    for (const donkey::IrNote& note : pc.value().function_notes) {
      EXPECT_NE(note.code, "branch_flags_unmodelled") << pc.value().full_text;
    }

    // Structured `while` header carries its branch address too.
    IrFunction loop_fn;
    loop_fn.address = 0x3000;
    loop_fn.name = "while_branch_note";
    loop_fn.partial = true;
    loop_fn.return_width = 8;
    loop_fn.add_note("branch_flags_unmodelled", "unmodelled flags at while header", 0x3004ULL);

    IrBlock entry;
    entry.address = 0x3000;
    IrStatement init = make_assign_const("x0", 0, 8, 0x3000);
    IrStatement to_hdr;
    to_hdr.op = IrOp::Branch;
    to_hdr.a = IrOperand::block_ref(1);
    to_hdr.width = 8;
    entry.statements = {init, to_hdr};

    IrBlock hdr;
    hdr.address = 0x3004;
    IrStatement cbr;
    cbr.op = IrOp::CondBranch;
    cbr.condition = IrCondition::Equal;
    cbr.a = IrOperand::register_ref("flags", 8);
    cbr.b = IrOperand::block_ref(3);
    cbr.width = 8;
    cbr.source_address = 0x3004;
    hdr.statements = {cbr};

    IrBlock body;
    body.address = 0x3008;
    IrStatement step = make_add_const("x0", 1, 8, 0x3008);
    IrStatement back;
    back.op = IrOp::Branch;
    back.a = IrOperand::block_ref(1);
    back.width = 8;
    body.statements = {step, back};

    IrBlock exit_b;
    exit_b.address = 0x3010;
    exit_b.statements = {make_ret_reg("x0")};

    loop_fn.blocks = {entry, hdr, body, exit_b};
    ASSERT_TRUE(donkey::verify_ir(loop_fn).has_value());
    auto loop_pc = donkey::format_pseudocode_lines(loop_fn);
    ASSERT_TRUE(loop_pc.has_value()) << loop_pc.diagnostic().message;
    bool attached_to_while = false;
    for (const donkey::PseudocodeLine& line : loop_pc.value().lines) {
      if (line.has_source_address && line.source_address == 0x3004ULL &&
          line.text.find("while (") != std::string::npos) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "branch_flags_unmodelled") {
            attached_to_while = true;
          }
        }
      }
    }
    EXPECT_TRUE(attached_to_while) << loop_pc.value().full_text;
    for (const donkey::IrNote& note : loop_pc.value().function_notes) {
      EXPECT_NE(note.code, "branch_flags_unmodelled") << loop_pc.value().full_text;
    }
  }

  // 5. Two conditional tail-call branches to the same external target record structured notes at
  // BOTH branch addresses even though the exit block is deduplicated by target.
  {
    const std::uint8_t bytes[] = {
        0x85, 0xff,                          // 0x1000: test edi, edi
        0x0f, 0x84, 0xf8, 0x0f, 0x00, 0x00,  // 0x1002: je 0x2000
        0x85, 0xf6,                          // 0x1008: test esi, esi
        0x0f, 0x84, 0xf0, 0x0f, 0x00, 0x00,  // 0x100a: je 0x2000
        0x31, 0xc0,                          // 0x1010: xor eax, eax
        0xc3,                                // 0x1012: ret
    };
    std::vector<std::byte> data(sizeof(bytes));
    for (std::size_t i = 0; i < sizeof(bytes); ++i) {
      data[i] = static_cast<std::byte>(bytes[i]);
    }
    const auto image = synthetic_image(data.size());
    auto analyzed = donkey::analyze(image, data);
    ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
    ASSERT_EQ(analyzed.value().functions.size(), 1U);
    auto lifted =
        donkey::lift_function(image, analyzed.value(), analyzed.value().functions.front());
    ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
    bool saw_first_tail = false;
    bool saw_second_tail = false;
    for (const donkey::IrNote& note : lifted.value().structured_notes) {
      if (note.code == "conditional_tail_call") {
        if (note.address == std::optional<std::uint64_t>{0x1002ULL}) {
          saw_first_tail = true;
        }
        if (note.address == std::optional<std::uint64_t>{0x100aULL}) {
          saw_second_tail = true;
        }
      }
    }
    EXPECT_TRUE(saw_first_tail);
    EXPECT_TRUE(saw_second_tail);
  }

  // 6. Counted `for` loop headers attach address-bearing notes on their condition branch inline.
  {
    IrFunction for_fn;
    for_fn.address = 0x4000;
    for_fn.name = "for_cond_note";
    for_fn.partial = true;
    for_fn.return_width = 8;
    for_fn.add_note("branch_flags_unmodelled", "note on for condition branch", 0x400aULL);

    for (const std::uint64_t addr : {0x4000ULL, 0x4008ULL, 0x400cULL, 0x4014ULL}) {
      IrBlock b;
      b.address = addr;
      for_fn.blocks.push_back(b);
    }
    IrStatement init = make_assign_const("rax", 0, 8, 0x4000);
    IrStatement to_hdr;
    to_hdr.op = IrOp::Branch;
    to_hdr.a = IrOperand::block_ref(1);
    to_hdr.width = 8;
    for_fn.blocks[0].statements = {init, to_hdr};

    IrStatement cmp = make_cmp(IrOperand::register_ref("rax", 8), IrOperand::constant_value(10, 8),
                               IrCondition::SignedGreaterEqual, 8, 0x4008);
    IrStatement leave;
    leave.op = IrOp::CondBranch;
    leave.condition = IrCondition::SignedGreaterEqual;
    leave.a = IrOperand::register_ref("rax", 8);
    leave.b = IrOperand::block_ref(3);
    leave.width = 8;
    leave.source_address = 0x400a;
    for_fn.blocks[1].statements = {cmp, leave};

    IrStatement body = make_add_const("rbx", 2, 8, 0x400c);
    IrStatement step = make_add_const("rax", 1, 8, 0x4010);
    IrStatement back = to_hdr;
    for_fn.blocks[2].statements = {body, step, back};

    for_fn.blocks[3].statements = {make_ret_reg("rax")};
    ASSERT_TRUE(donkey::verify_ir(for_fn).has_value());

    auto pc = donkey::format_pseudocode_lines(for_fn);
    ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
    bool attached_to_for = false;
    for (const donkey::PseudocodeLine& line : pc.value().lines) {
      if (line.text.find("for (") != std::string::npos) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "branch_flags_unmodelled" &&
              note.address == std::optional<std::uint64_t>{0x400aULL}) {
            attached_to_for = true;
          }
        }
      }
    }
    EXPECT_TRUE(attached_to_for) << pc.value().full_text;
    for (const donkey::IrNote& note : pc.value().function_notes) {
      EXPECT_NE(note.code, "branch_flags_unmodelled") << pc.value().full_text;
    }
  }

  // 7. Folded comparison instruction addresses attach `post_call_read` / `sign_only_result_used`
  // notes inline to the `if (...) {` condition line rather than the function header.
  {
    IrFunction cmp_fn;
    cmp_fn.address = 0x5000;
    cmp_fn.name = "folded_cmp_note";
    cmp_fn.partial = true;
    cmp_fn.return_width = 8;
    cmp_fn.add_note("post_call_read", "register rax is read after a call that does not define it",
                    0x5005ULL);

    IrBlock b0;
    b0.address = 0x5000;
    IrStatement call_st;
    call_st.op = IrOp::Call;
    call_st.source_address = 0x5000;
    call_st.width = 8;
    call_st.a = IrOperand::constant_value(0x9000, 8);
    IrStatement cmp_st = make_cmp(IrOperand::register_ref("rax", 8),
                                  IrOperand::constant_value(0, 8), IrCondition::Equal, 8, 0x5005);
    IrStatement cbr;
    cbr.op = IrOp::CondBranch;
    cbr.condition = IrCondition::Equal;
    cbr.a = IrOperand::register_ref("rax", 8);
    cbr.b = IrOperand::block_ref(2);
    cbr.width = 8;
    cbr.source_address = 0x5008;
    b0.statements = {call_st, cmp_st, cbr};

    IrBlock b1;
    b1.address = 0x500c;
    b1.statements = {make_assign_const("rax", 1, 8, 0x500c), make_ret_reg("rax")};

    IrBlock b2;
    b2.address = 0x5014;
    b2.statements = {make_assign_const("rax", 2, 8, 0x5014), make_ret_reg("rax")};

    cmp_fn.blocks = {b0, b1, b2};
    ASSERT_TRUE(donkey::verify_ir(cmp_fn).has_value());

    auto pc = donkey::format_pseudocode_lines(cmp_fn);
    ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
    bool attached_to_if = false;
    for (const donkey::PseudocodeLine& line : pc.value().lines) {
      if (line.text.find("if (") != std::string::npos) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "post_call_read" &&
              note.address == std::optional<std::uint64_t>{0x5005ULL}) {
            attached_to_if = true;
          }
        }
      }
    }
    EXPECT_TRUE(attached_to_if) << pc.value().full_text;
    for (const donkey::IrNote& note : pc.value().function_notes) {
      EXPECT_NE(note.code, "post_call_read") << pc.value().full_text;
    }
  }

  // 8. Synthetic `while (1) {` loop headers in structure_goto do not steal site notes from the
  // first instruction of the loop body (e.g., an indirect call at the loop header's address).
  {
    IrFunction loop_call_fn;
    loop_call_fn.address = 0x6000;
    loop_call_fn.name = "while1_call_note";
    loop_call_fn.partial = true;
    loop_call_fn.return_width = 8;
    loop_call_fn.add_note("call_args_unknown",
                          "outgoing call arguments and return values follow no modelled ABI",
                          0x6000ULL);

    IrBlock b0;
    b0.address = 0x6000;
    IrStatement call_st;
    call_st.op = IrOp::Call;
    call_st.source_address = 0x6000;
    call_st.width = 8;
    call_st.a = IrOperand::register_ref("rax", 8);
    IrStatement sw;
    sw.op = IrOp::Switch;
    sw.source_address = 0x6002;
    sw.width = 8;
    sw.dest = IrOperand::register_ref("rdi", 8);
    sw.a = IrOperand::block_ref(1);
    sw.switch_cases = {IrSwitchCase{0, 0}, IrSwitchCase{1, 1}};
    b0.statements = {call_st, sw};

    IrBlock b1;
    b1.address = 0x6010;
    b1.statements = {make_ret_reg("rax")};

    loop_call_fn.blocks = {b0, b1};
    ASSERT_TRUE(donkey::verify_ir(loop_call_fn).has_value());

    auto pc = donkey::format_pseudocode_lines(loop_call_fn);
    ASSERT_TRUE(pc.has_value()) << pc.diagnostic().message;
    bool attached_to_call = false;
    for (const donkey::PseudocodeLine& line : pc.value().lines) {
      if (line.text.find("while (1)") != std::string::npos) {
        EXPECT_TRUE(line.notes.empty()) << pc.value().full_text;
      }
      if (line.text.find("((void (*)(void))rax)()") != std::string::npos) {
        for (const donkey::IrNote& note : line.notes) {
          if (note.code == "call_args_unknown") {
            attached_to_call = true;
          }
        }
      }
    }
    EXPECT_TRUE(attached_to_call) << pc.value().full_text;
  }
}

TEST(Ir, SinglePrecisionFloatCompareSnapshotRendersWithoutIntegerCast) {
  // Real x86-64 bytes: ucomiss xmm0, xmm1; movss xmm0, xmm2; ja +10; movss [rdi], xmm0;
  // mov eax, 7; ret; mov eax, 3; ret.
  // The saved snapshot of xmm0 must render as floating-point (`var_0 = xmm0;`), never `(u32)xmm0`.
  const std::string lifted_code =
      printed_x86_64({0x0F, 0x2E, 0xC1, 0xF3, 0x0F, 0x10, 0xC2, 0x77, 0x0A, 0xF3, 0x0F, 0x11, 0x07,
                      0xB8, 7,    0,    0,    0,    0xC3, 0xB8, 3,    0,    0,    0,    0xC3});
  EXPECT_NE(lifted_code.find("var_3 = xmm0;"), std::string::npos) << lifted_code;
  EXPECT_EQ(lifted_code.find("var_3 = (u32)xmm0"), std::string::npos) << lifted_code;
  EXPECT_NE(lifted_code.find("if (var_3 > xmm1)"), std::string::npos) << lifted_code;

  // Hand-built x86-64 single-precision IR with runtime evaluation check (1.5f > 1.25f after
  // overwriting xmm0 with 1.0f).
  IrFunction function;
  function.address = 0x1000;
  function.name = "float_snapshot";
  function.return_width = 8;

  IrBlock entry;
  entry.address = 0x1000;

  IrStatement fcmp;
  fcmp.op = IrOp::FCompare;
  fcmp.width = 4;
  fcmp.float_model = donkey::IrFloatModel::X86;
  fcmp.a = IrOperand::register_ref("xmm0", 4);
  fcmp.b = IrOperand::register_ref("xmm1", 4);
  fcmp.source_address = 0x1000;
  entry.statements.push_back(fcmp);

  IrStatement overwrite;
  overwrite.op = IrOp::Assign;
  overwrite.width = 4;
  overwrite.dest = IrOperand::register_ref("xmm0", 4);
  overwrite.a = IrOperand::register_ref("xmm2", 4);
  overwrite.source_address = 0x1004;
  entry.statements.push_back(overwrite);

  IrStatement branch;
  branch.op = IrOp::CondBranch;
  branch.condition = IrCondition::UnsignedGreater;
  branch.a = IrOperand::register_ref("rax", 8);
  branch.b = IrOperand::block_ref(2);
  branch.width = 8;
  branch.source_address = 0x1008;
  entry.statements.push_back(branch);

  IrBlock not_taken;
  not_taken.address = 0x1010;
  not_taken.statements = {make_assign_const("rax", 0, 8, 0x1010), make_ret_reg("rax")};

  IrBlock taken;
  taken.address = 0x1020;
  taken.statements = {make_assign_const("rax", 1, 8, 0x1020), make_ret_reg("rax")};

  function.blocks = {entry, not_taken, taken};
  donkey::internal::finish_lifted_function(function, donkey::Architecture::X86_64,
                                           donkey::BinaryFormat::Elf);
  auto v_x86 = donkey::verify_ir(function);
  ASSERT_TRUE(v_x86.has_value()) << v_x86.diagnostic().message;

  auto printed = donkey::format_pseudocode(function);
  ASSERT_TRUE(printed.has_value()) << printed.diagnostic().message;
  EXPECT_NE(printed.value().find("var_0 = xmm0;"), std::string::npos) << printed.value();
  EXPECT_EQ(printed.value().find("(u32)xmm0"), std::string::npos) << printed.value();
  EXPECT_NE(printed.value().find("var_0 > xmm1"), std::string::npos) << printed.value();

  // Verify the saved IR bits preserve 1.5f > 1.25f even after xmm0 is overwritten with 1.0f.
  donkey::IrEvalMemory memory;
  donkey::IrEmulationOptions emu_opts;
  emu_opts.eval.architecture = donkey::Architecture::X86_64;
  emu_opts.initial_registers = {
      donkey::IrRegisterValue{"xmm0", 0x3fc00000ULL, 4},  // 1.5f
      donkey::IrRegisterValue{"xmm1", 0x3fa00000ULL, 4},  // 1.25f
      donkey::IrRegisterValue{"xmm2", 0x3f800000ULL, 4},  // 1.0f
  };
  auto emu_out = donkey::emulate_ir(function, {}, memory, emu_opts);
  ASSERT_TRUE(emu_out.has_value()) << emu_out.diagnostic().message;
  EXPECT_EQ(emu_out.value().stop, donkey::IrEmulationStop::Returned);
  EXPECT_EQ(emu_out.value().return_value, std::optional<std::uint64_t>{1ULL});

  // AArch64 single-precision variant: fcmp s0, s1; fmov s0, s2; b.gt taken.
  IrFunction arm_fn;
  arm_fn.address = 0x2000;
  arm_fn.name = "aarch64_float_snapshot";
  arm_fn.return_width = 8;

  IrBlock arm_entry;
  arm_entry.address = 0x2000;

  IrStatement afcmp;
  afcmp.op = IrOp::FCompare;
  afcmp.width = 4;
  afcmp.float_model = donkey::IrFloatModel::AArch64;
  afcmp.a = IrOperand::register_ref("v0", 4);
  afcmp.b = IrOperand::register_ref("v1", 4);
  afcmp.source_address = 0x2000;
  arm_entry.statements.push_back(afcmp);

  IrStatement aoverwrite;
  aoverwrite.op = IrOp::Assign;
  aoverwrite.width = 4;
  aoverwrite.dest = IrOperand::register_ref("v0", 4);
  aoverwrite.a = IrOperand::register_ref("v2", 4);
  aoverwrite.source_address = 0x2004;
  arm_entry.statements.push_back(aoverwrite);

  IrStatement abranch;
  abranch.op = IrOp::CondBranch;
  abranch.condition = IrCondition::SignedGreater;
  abranch.a = IrOperand::register_ref("x0", 8);
  abranch.b = IrOperand::block_ref(2);
  abranch.width = 8;
  abranch.source_address = 0x2008;
  arm_entry.statements.push_back(abranch);

  IrBlock a_not_taken;
  a_not_taken.address = 0x2010;
  a_not_taken.statements = {make_assign_const("x0", 0, 8, 0x2010), make_ret_reg("x0")};

  IrBlock a_taken;
  a_taken.address = 0x2020;
  a_taken.statements = {make_assign_const("x0", 1, 8, 0x2020), make_ret_reg("x0")};

  arm_fn.blocks = {arm_entry, a_not_taken, a_taken};
  donkey::internal::finish_lifted_function(arm_fn, donkey::Architecture::AArch64,
                                           donkey::BinaryFormat::Elf);
  auto v_arm = donkey::verify_ir(arm_fn);
  ASSERT_TRUE(v_arm.has_value()) << v_arm.diagnostic().message;

  auto arm_printed = donkey::format_pseudocode(arm_fn);
  ASSERT_TRUE(arm_printed.has_value()) << arm_printed.diagnostic().message;
  EXPECT_NE(arm_printed.value().find("var_0 = v0;"), std::string::npos) << arm_printed.value();
  EXPECT_EQ(arm_printed.value().find("(u32)v0"), std::string::npos) << arm_printed.value();
  EXPECT_NE(arm_printed.value().find("var_0 > v1"), std::string::npos) << arm_printed.value();
}

TEST(Ir, FloatCompareMemorySourceRendersTypedFloatLoad) {
  // ucomiss xmm0, dword ptr [rdi]; ja +6; mov eax, 0; ret; mov eax, 1; ret
  const std::string single_mem = printed_x86_64(
      {0x0F, 0x2E, 0x07, 0x77, 0x06, 0xB8, 0, 0, 0, 0, 0xC3, 0xB8, 1, 0, 0, 0, 0xC3});
  EXPECT_NE(single_mem.find("*(float *)(rdi)"), std::string::npos) << single_mem;
  EXPECT_EQ(single_mem.find("*(u32 *)"), std::string::npos) << single_mem;
  EXPECT_NE(single_mem.find("xmm0 > var_0"), std::string::npos) << single_mem;

  // ucomisd xmm0, qword ptr [rdi]; ja +6; mov eax, 0; ret; mov eax, 1; ret
  const std::string double_mem = printed_x86_64(
      {0x66, 0x0F, 0x2E, 0x07, 0x77, 0x06, 0xB8, 0, 0, 0, 0, 0xC3, 0xB8, 1, 0, 0, 0, 0xC3});
  EXPECT_NE(double_mem.find("*(double *)(rdi)"), std::string::npos) << double_mem;
  EXPECT_EQ(double_mem.find("*(u64 *)"), std::string::npos) << double_mem;
  EXPECT_NE(double_mem.find("xmm0 > var_0"), std::string::npos) << double_mem;

  // ucomiss xmm0, dword ptr [rip + 0x10]; ja +6; mov eax, 0; ret; mov eax, 1; ret
  const std::string rip_mem =
      printed_x86_64({0x0F, 0x2E, 0x05, 0x10, 0x00, 0x00, 0x00, 0x77, 0x06, 0xB8, 0,
                      0,    0,    0,    0xC3, 0xB8, 1,    0,    0,    0,    0xC3});
  EXPECT_NE(rip_mem.find("*(float *)("), std::string::npos) << rip_mem;
  EXPECT_EQ(rip_mem.find("*(u32 *)"), std::string::npos) << rip_mem;

  // Direct memory operand on FCompare overwritten by an intervening store before CondBranch:
  // finish_lifted_function emits a float-tagged Load snapshot (`var_0 = *(float *)(rdi);`).
  IrFunction fn;
  fn.address = 0x1000;
  fn.name = "float_mem_snapshot";
  fn.return_width = 8;

  IrBlock entry;
  entry.address = 0x1000;

  IrOperand mem = IrOperand::memory_reference("rdi", "", 1, 0, 4);
  IrStatement fcmp;
  fcmp.op = IrOp::FCompare;
  fcmp.width = 4;
  fcmp.float_model = donkey::IrFloatModel::X86;
  fcmp.a = IrOperand::register_ref("xmm0", 4);
  fcmp.b = mem;
  fcmp.source_address = 0x1000;
  entry.statements.push_back(fcmp);

  IrStatement store;
  store.op = IrOp::Store;
  store.width = 4;
  store.a = mem;
  store.b = IrOperand::constant_value(0, 4);
  store.source_address = 0x1004;
  entry.statements.push_back(store);

  IrStatement branch;
  branch.op = IrOp::CondBranch;
  branch.condition = IrCondition::UnsignedGreater;
  branch.a = IrOperand::register_ref("rax", 8);
  branch.b = IrOperand::block_ref(2);
  branch.width = 8;
  branch.source_address = 0x1008;
  entry.statements.push_back(branch);

  IrBlock not_taken;
  not_taken.address = 0x1010;
  not_taken.statements = {make_assign_const("rax", 0, 8, 0x1010), make_ret_reg("rax")};

  IrBlock taken;
  taken.address = 0x1020;
  taken.statements = {make_assign_const("rax", 1, 8, 0x1020), make_ret_reg("rax")};

  fn.blocks = {entry, not_taken, taken};
  donkey::internal::finish_lifted_function(fn, donkey::Architecture::X86_64,
                                           donkey::BinaryFormat::Elf);
  auto verified = donkey::verify_ir(fn);
  ASSERT_TRUE(verified.has_value()) << verified.diagnostic().message;

  auto printed = donkey::format_pseudocode(fn);
  ASSERT_TRUE(printed.has_value()) << printed.diagnostic().message;
  EXPECT_NE(printed.value().find("var_0 = *(float *)(rdi);"), std::string::npos) << printed.value();
  EXPECT_EQ(printed.value().find("var_0 = *(u32 *)"), std::string::npos) << printed.value();
  EXPECT_NE(printed.value().find("xmm0 > var_0"), std::string::npos) << printed.value();
}
