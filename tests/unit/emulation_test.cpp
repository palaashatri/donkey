// G27-T1: the user-facing emulation API over the IR interpreter. The same
// machine `evaluate_ir` runs as the corpus oracle, with register presets, a
// register/memory read-back, and stops reported as outcome values.

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/debug/debug.h"
#include "donkey/debug/emulate_start.h"
#include "donkey/ir/abi.h"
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

/// One unresolved import call to `target` with `arguments`, its result in
/// `dest` (G27-T2): no signature is inferred, so only a library model, callee
/// IR or an import hook can answer it — and the first two do not apply here.
IrStatement call_imported(std::uint64_t target, std::uint64_t source_address,
                          const std::vector<IrOperand>& arguments,
                          const std::string& dest = "rax") {
  IrStatement statement = make_statement(IrOp::Call, source_address);
  statement.a = IrOperand::constant_value(target, 8);
  statement.dest = IrOperand::register_ref(dest, 8);
  statement.call_arguments = arguments;
  statement.signature_inferred = false;
  return statement;
}

IrStatement load_register_from(const std::string& dest, std::uint64_t address,
                               std::uint64_t source_address) {
  IrStatement statement = make_statement(IrOp::Load, source_address);
  statement.dest = IrOperand::register_ref(dest, 8);
  statement.a = IrOperand::memory_reference("", "", 1, address, 8);
  return statement;
}

/// `rax = rax + reg;` as a hand-written Add statement.
IrStatement add_register(const std::string& reg, std::uint64_t source_address) {
  IrStatement statement = make_statement(IrOp::Add, source_address);
  statement.dest = IrOperand::register_ref("rax", 8);
  statement.a = IrOperand::register_ref("rax", 8);
  statement.b = IrOperand::register_ref(reg, 8);
  return statement;
}

}  // namespace

TEST(Emulation, APresetWritesTheWidthItsRegisterNameSpells) {
  EXPECT_EQ(donkey::ir_preset_width("ah", Architecture::X86_64), 1);
  EXPECT_EQ(donkey::ir_preset_width("r9w", Architecture::X86_64), 2);
  EXPECT_EQ(donkey::ir_preset_width("eax", Architecture::X86), 4);
  EXPECT_EQ(donkey::ir_preset_width("rax", Architecture::X86_64), 8);
  EXPECT_EQ(donkey::ir_preset_width("w3", Architecture::AArch64), 4);
  EXPECT_EQ(donkey::ir_preset_width("x3", Architecture::AArch64), 8);
}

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

TEST(Emulation, WritableImageWritesStayInTheCopy) {
  // *(u64 *)0x2000 = 0x1122334455667788; rax = *(u64 *)0x2000; return rax;
  constexpr std::uint64_t kData = 0x2000;
  IrFunction function = hand_function();
  IrStatement store = make_statement(IrOp::Store, 0x1000);
  store.a = IrOperand::memory_reference("", "", 1, kData, 8);
  store.b = IrOperand::constant_value(0x1122334455667788ULL, 8);
  function.blocks[0].statements.push_back(store);
  function.blocks[0].statements.push_back(load_register_from("rax", kData, 0x1004));
  function.blocks[0].statements.push_back(return_rax(0x1008));

  BinaryImage image = synthetic_image(0x100, Architecture::X86_64);
  Section data;
  data.id = donkey::SectionId{2};
  data.name = ".data";
  data.type = "synthetic";
  data.file_offset = 0x100;
  data.file_size = 16;
  data.address = kData;
  data.virtual_size = 16;
  data.readable = true;
  data.writable = true;
  data.has_file_data = true;
  image.sections.push_back(data);
  std::vector<std::byte> file(0x110, std::byte{0});
  file[0x100] = std::byte{0xAA};
  const std::vector<std::byte> file_before = file;

  {  // The default (the oracle's) image stays read-only: the store stops.
    donkey::IrEvalMemory memory(image, file);
    auto outcome = donkey::emulate_ir(function, {}, memory, x86_options());
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    EXPECT_EQ(outcome.value().stop, donkey::IrEmulationStop::Memory);
    EXPECT_EQ(outcome.value().code, "ir.eval_memory");
    EXPECT_FALSE(outcome.value().return_value.has_value());
    const auto* bytes = memory.region(kData);
    ASSERT_NE(bytes, nullptr);
    EXPECT_EQ((*bytes)[0], 0xAA);
  }
  {  // Opt-in writable image: the store lands in the copy, loads back, and
    // is reported; the caller's file bytes are exactly as they were.
    donkey::IrEvalMemory memory(image, file, true);
    auto outcome = donkey::emulate_ir(function, {}, memory, x86_options());
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    const donkey::IrEmulationOutcome& result = outcome.value();
    EXPECT_EQ(result.stop, donkey::IrEmulationStop::Returned);
    ASSERT_TRUE(result.return_value.has_value());
    EXPECT_EQ(*result.return_value, 0x1122334455667788ULL);
    const auto* bytes = memory.region(kData);
    ASSERT_NE(bytes, nullptr);
    EXPECT_EQ((*bytes)[0], 0x88);
    EXPECT_EQ((*bytes)[7], 0x11);
    ASSERT_EQ(result.memory_writes.size(), 1U);
    EXPECT_EQ(result.memory_writes[0].address, kData);
    EXPECT_EQ(result.memory_writes[0].bytes.size(), 8U);
    EXPECT_EQ(result.memory_writes[0].bytes[0], 0x88);
    EXPECT_EQ(file, file_before);
  }
}

TEST(Emulation, ImportHookSuppliesResultAndMemory) {
  // rax = imported_fn(rdi, rsi); rdx = *(u64 *)kBuffer; rax = rax + rdx; return rax;
  constexpr std::uint64_t kTarget = 0x5000;
  constexpr std::uint64_t kBuffer = 0x200000;
  IrFunction function = hand_function();
  function.blocks[0].statements.push_back(call_imported(
      kTarget, 0x1000, {IrOperand::register_ref("rdi", 8), IrOperand::register_ref("rsi", 8)}));
  function.blocks[0].statements.push_back(load_register_from("rdx", kBuffer, 0x1004));
  function.blocks[0].statements.push_back(add_register("rdx", 0x1008));
  function.blocks[0].statements.push_back(return_rax(0x100c));
  function.call_names[kTarget] = "imported_fn";

  std::uint64_t seen_target = 0;
  std::string seen_name;
  std::vector<std::uint64_t> seen_arguments;
  std::size_t seen_steps = 0;
  bool wrote = false;
  bool unmapped_write_refused = false;
  donkey::IrImportHook hook = [&](const donkey::IrImportHookContext& context) {
    seen_target = context.target;
    seen_name = context.name;
    seen_arguments = context.arguments;
    seen_steps = context.steps;
    wrote = context.memory.write(kBuffer, 8, 42);
    unmapped_write_refused = !context.memory.write(0x7f000000, 8, 1);
    donkey::IrImportHookResult result;
    result.return_value = context.arguments.at(0) + context.arguments.at(1);
    result.registers = {{"rcx", 7, 8}};
    result.steps_used = 3;
    return std::optional<donkey::IrImportHookResult>(result);
  };

  donkey::IrEvalMemory memory;
  ASSERT_TRUE(memory.add_region(kBuffer, std::vector<std::uint8_t>(16, 0)));
  donkey::IrEmulationOptions options = x86_options();
  options.eval.import_hook = &hook;
  options.initial_registers = {{"rdi", 40, 8}, {"rsi", 2, 8}};
  auto outcome = donkey::emulate_ir(function, {}, memory, options);
  ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
  const donkey::IrEmulationOutcome& result = outcome.value();
  EXPECT_EQ(result.stop, donkey::IrEmulationStop::Returned);
  ASSERT_TRUE(result.return_value.has_value());
  // The hook's return (42) and its memory write (42 at kBuffer) both flow on.
  EXPECT_EQ(*result.return_value, 84U);
  EXPECT_EQ(seen_target, kTarget);
  EXPECT_EQ(seen_name, "imported_fn");
  EXPECT_EQ(seen_arguments, std::vector<std::uint64_t>({40, 2}));
  EXPECT_EQ(seen_steps, 1U);
  EXPECT_TRUE(wrote);
  EXPECT_TRUE(unmapped_write_refused);
  EXPECT_EQ(register_value(result, "rcx"), std::optional<std::uint64_t>(7));

  // An unresolved call as the lifter leaves it — no destination register —
  // delivers the hook's value to the ABI return register instead.
  IrFunction no_dest = hand_function();
  IrStatement call = call_imported(
      kTarget, 0x1000, {IrOperand::register_ref("rdi", 8), IrOperand::register_ref("rsi", 8)});
  call.dest = IrOperand::none();
  no_dest.blocks[0].statements.push_back(call);
  no_dest.blocks[0].statements.push_back(return_rax(0x1004));
  no_dest.call_names[kTarget] = "imported_fn";
  donkey::IrEvalMemory second_memory;
  ASSERT_TRUE(second_memory.add_region(kBuffer, std::vector<std::uint8_t>(16, 0)));
  auto no_dest_outcome = donkey::emulate_ir(no_dest, {}, second_memory, options);
  ASSERT_TRUE(no_dest_outcome.has_value()) << no_dest_outcome.diagnostic().code;
  ASSERT_TRUE(no_dest_outcome.value().return_value.has_value());
  EXPECT_EQ(*no_dest_outcome.value().return_value, 42U);
  EXPECT_EQ(register_value(no_dest_outcome.value(), "rax"), std::optional<std::uint64_t>(42));
}

TEST(Emulation, DeclinedHookStopsAsIrEvalCall) {
  constexpr std::uint64_t kTarget = 0x5000;
  IrFunction function = hand_function();
  function.blocks[0].statements.push_back(
      call_imported(kTarget, 0x1000, {IrOperand::constant_value(40, 8)}));
  function.blocks[0].statements.push_back(return_rax(0x1004));
  function.call_names[kTarget] = "imported_fn";

  donkey::IrImportHook declining =
      [](const donkey::IrImportHookContext&) -> std::optional<donkey::IrImportHookResult> {
    return std::nullopt;
  };
  {  // A hook that declines: the stop is the one from before hooks existed.
    donkey::IrEvalMemory memory;
    donkey::IrEmulationOptions options = x86_options();
    options.eval.import_hook = &declining;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    EXPECT_EQ(outcome.value().stop, donkey::IrEmulationStop::Call);
    EXPECT_EQ(outcome.value().code, "ir.eval_call");
    EXPECT_EQ(outcome.value().message, "the call has no callee IR to run");
    EXPECT_FALSE(outcome.value().return_value.has_value());
  }
  {  // No hook at all: the same stop, and no invented return value.
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, x86_options());
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    EXPECT_EQ(outcome.value().stop, donkey::IrEmulationStop::Call);
    EXPECT_EQ(outcome.value().code, "ir.eval_call");
    EXPECT_FALSE(outcome.value().return_value.has_value());
  }
}

TEST(Emulation, HeapAllocatesInsideItsRegionAndStopsPastIt) {
  constexpr std::uint64_t kTarget = 0x5000;
  uint64_t heap_base_first = 0;
  std::vector<std::uint64_t> first_run;
  // The same run twice, on fresh memories: bump addresses are deterministic.
  for (int run = 0; run < 2; ++run) {
    IrFunction function = hand_function();
    function.blocks[0].statements.push_back(call_imported(kTarget, 0x1000, {}, "rax"));
    function.blocks[0].statements.push_back(call_imported(kTarget, 0x1004, {}, "rbx"));
    function.blocks[0].statements.push_back(call_imported(kTarget, 0x1008, {}, "rcx"));
    function.blocks[0].statements.push_back(call_imported(kTarget, 0x100c, {}, "rdx"));
    function.blocks[0].statements.push_back(return_rax(0x1010));
    function.call_names[kTarget] = "allocating_import";

    const std::size_t sizes[] = {13, 13, 13, 64};
    const std::size_t aligns[] = {8, 8, 16, 8};
    std::vector<std::uint64_t> allocated;
    std::size_t calls = 0;
    donkey::IrImportHook hook = [&](const donkey::IrImportHookContext& context) {
      const std::size_t index = calls++;
      std::optional<std::uint64_t> ptr = context.allocate(sizes[index], aligns[index]);
      allocated.push_back(ptr.value_or(0));
      donkey::IrImportHookResult result;
      result.return_value = ptr.value_or(0);
      return std::optional<donkey::IrImportHookResult>(result);
    };

    donkey::IrEvalMemory memory;
    donkey::IrEmulationOptions options = x86_options();
    options.eval.heap_size = 64;
    options.eval.import_hook = &hook;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    const donkey::IrEmulationOutcome& result = outcome.value();
    // The fourth allocation (64 bytes past offset 45 of 64) stops the run.
    EXPECT_EQ(result.stop, donkey::IrEmulationStop::HeapExhausted);
    EXPECT_EQ(result.code, "emulation.heap_exhausted");
    EXPECT_FALSE(result.return_value.has_value());
    EXPECT_EQ(calls, 4U);
    ASSERT_EQ(allocated.size(), 4U);
    EXPECT_EQ(result.heap_size, 64U);
    EXPECT_NE(result.heap_base, 0U);
    EXPECT_EQ(allocated[0], result.heap_base);
    EXPECT_EQ(allocated[1], result.heap_base + 16);
    EXPECT_EQ(allocated[2], result.heap_base + 32);
    EXPECT_EQ(allocated[3], 0U);
    EXPECT_EQ(result.heap_used, 45U);
    // The heap is a mapped writable region of exactly the requested size.
    bool saw_heap = false;
    for (const auto& info : memory.regions()) {
      if (info.base == result.heap_base) {
        saw_heap = true;
        EXPECT_TRUE(info.writable);
        EXPECT_EQ(info.size, 64U);
      }
    }
    EXPECT_TRUE(saw_heap);
    if (run == 0) {
      heap_base_first = result.heap_base;
      first_run = allocated;
    } else {
      EXPECT_EQ(result.heap_base, heap_base_first);
      EXPECT_EQ(allocated, first_run);
    }
  }

  // The heap caps are refusals before anything runs.
  BinaryImage small;
  Section tiny;
  tiny.name = ".text";
  tiny.virtual_size = 1024;
  small.sections.push_back(tiny);
  auto bounds = donkey::emulation_memory_bounds(small, 64 * 1024, 0, 65 * 1024 * 1024);
  ASSERT_FALSE(bounds);
  EXPECT_EQ(bounds.diagnostic().code, "emulation.heap_too_large");

  IrFunction function = hand_function();
  function.blocks[0].statements.push_back(return_rax(0x1000));
  donkey::IrEmulationOptions options = x86_options();
  options.eval.heap_size = 65 * 1024 * 1024;
  donkey::IrEvalMemory memory;
  auto outcome = donkey::emulate_ir(function, {}, memory, options);
  ASSERT_FALSE(outcome.has_value());
  EXPECT_EQ(outcome.diagnostic().code, "emulation.heap_too_large");

  // No placement above the mapped regions: a region reaching the top of the
  // address space (its end is the last byte) leaves no aligned room, refused
  // by name before running. A region whose end would overflow is refused by
  // add_region itself, so this is the closest reachable layout.
  donkey::IrEvalMemory top;
  ASSERT_TRUE(top.add_region(0xfffffffffffff000ULL, std::vector<std::uint8_t>(4095, 0)));
  std::uint64_t placed = 0;
  EXPECT_FALSE(top.add_heap_region(16, placed));
  options.eval.heap_size = 64;
  donkey::IrEvalMemory placed_memory;
  ASSERT_TRUE(placed_memory.add_region(0xfffffffffffff000ULL, std::vector<std::uint8_t>(4095, 0)));
  auto refused = donkey::emulate_ir(function, {}, placed_memory, options);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "emulation.no_heap_space");
}

TEST(Emulation, HookStepsAreChargedToTheBudget) {
  constexpr std::uint64_t kTarget = 0x5000;
  IrFunction function = hand_function();
  function.blocks[0].statements.push_back(call_imported(kTarget, 0x1000, {}));
  function.blocks[0].statements.push_back(return_rax(0x1004));
  function.call_names[kTarget] = "slow_import";

  const auto run_with = [&](std::size_t hook_steps, std::size_t max_steps) {
    donkey::IrImportHook hook = [hook_steps](const donkey::IrImportHookContext&) {
      donkey::IrImportHookResult result;
      result.return_value = 42;
      result.steps_used = hook_steps;
      return std::optional<donkey::IrImportHookResult>(result);
    };
    donkey::IrEvalMemory memory;
    donkey::IrEmulationOptions options = x86_options();
    options.eval.max_steps = max_steps;
    options.eval.import_hook = &hook;
    return donkey::emulate_ir(function, {}, memory, options);
  };

  {  // Within budget: the call's own step plus the hook's three, then return.
    auto outcome = run_with(3, 10);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    EXPECT_EQ(outcome.value().stop, donkey::IrEmulationStop::Returned);
    ASSERT_TRUE(outcome.value().return_value.has_value());
    EXPECT_EQ(*outcome.value().return_value, 42U);
    EXPECT_EQ(outcome.value().steps, 5U);
  }
  {  // Burning past the cap stops the run at the cap, with no return value.
    auto outcome = run_with(100, 10);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    EXPECT_EQ(outcome.value().stop, donkey::IrEmulationStop::StepLimit);
    EXPECT_EQ(outcome.value().code, "ir.eval_step_limit");
    EXPECT_EQ(outcome.value().steps, 10U);
    EXPECT_FALSE(outcome.value().return_value.has_value());
  }
}

// G27-T4 (M3): a mid-function start at a statement boundary, with the flag
// bits a debugger stop would report consumed until the first compare.
TEST(Emulation, StartsAtAStatementBoundaryWithPresetFlags) {
  const auto branch_function = [] {
    IrFunction function = hand_function();
    IrStatement branch = make_statement(IrOp::CondBranch, 0x1000);
    branch.condition = donkey::IrCondition::Zero;
    branch.b = IrOperand::block_ref(2);
    function.blocks[0].statements.push_back(branch);
    IrBlock& fallthrough = function.blocks.emplace_back();
    fallthrough.address = 0x1004;
    fallthrough.statements.push_back(assign_rax(222, 0x1004));
    fallthrough.statements.push_back(return_rax(0x1008));
    IrBlock& taken = function.blocks.emplace_back();
    taken.address = 0x100c;
    taken.statements.push_back(assign_rax(111, 0x100c));
    taken.statements.push_back(return_rax(0x1010));
    return function;
  };

  {  // ZF set at the boundary: the branch with no preceding compare is taken,
     // and the exported bits are the preset ones.
    IrFunction function = branch_function();
    donkey::IrEmulationOptions options = x86_options();
    options.start_source_address = 0x1000;
    donkey::IrFlagBits preset;
    preset.zf = true;
    options.initial_flags = preset;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    ASSERT_TRUE(outcome.value().return_value.has_value());
    EXPECT_EQ(*outcome.value().return_value, 111U);
    EXPECT_EQ(outcome.value().block, 2U);
    EXPECT_TRUE(outcome.value().flags.zf);
    EXPECT_FALSE(outcome.value().flags.cf);
    EXPECT_EQ(outcome.value().flags.nzcv, 4U);
  }
  {  // ZF clear: the fallthrough runs.
    IrFunction function = branch_function();
    donkey::IrEmulationOptions options = x86_options();
    options.start_source_address = 0x1000;
    donkey::IrFlagBits preset;
    preset.cf = true;
    options.initial_flags = preset;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    ASSERT_TRUE(outcome.value().return_value.has_value());
    EXPECT_EQ(*outcome.value().return_value, 222U);
    EXPECT_TRUE(outcome.value().flags.cf);
    EXPECT_FALSE(outcome.value().flags.zf);
  }
  {  // A compare at the start consumes the preset: ZF was preset, but the
     // compare of rax (5) against 0 clears it, so the equal branch is not
     // taken and the exported bits are the compare's.
    IrFunction function = hand_function();
    IrStatement compare = make_statement(IrOp::Compare, 0x1000);
    compare.a = IrOperand::register_ref("rax", 8);
    compare.b = IrOperand::constant_value(0, 8);
    function.blocks[0].statements.push_back(compare);
    IrStatement branch = make_statement(IrOp::CondBranch, 0x1004);
    branch.condition = donkey::IrCondition::Equal;
    branch.b = IrOperand::block_ref(2);
    function.blocks[0].statements.push_back(branch);
    IrBlock& fallthrough = function.blocks.emplace_back();
    fallthrough.address = 0x1008;
    fallthrough.statements.push_back(assign_rax(222, 0x1008));
    fallthrough.statements.push_back(return_rax(0x100c));
    IrBlock& taken = function.blocks.emplace_back();
    taken.address = 0x1010;
    taken.statements.push_back(assign_rax(111, 0x1010));
    taken.statements.push_back(return_rax(0x1014));

    donkey::IrEmulationOptions options = x86_options();
    options.start_source_address = 0x1000;
    options.initial_registers = {{"rax", 5, 8}};
    donkey::IrFlagBits preset;
    preset.zf = true;
    options.initial_flags = preset;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    ASSERT_TRUE(outcome.value().return_value.has_value());
    EXPECT_EQ(*outcome.value().return_value, 222U);
    EXPECT_FALSE(outcome.value().flags.zf);
    EXPECT_EQ(outcome.value().steps, 4U);
  }
  {  // Starting at a later statement skips the earlier ones, presets and all.
    IrFunction function = branch_function();
    donkey::IrEmulationOptions options = x86_options();
    options.start_source_address = 0x1004;
    options.initial_registers = {{"rax", 999, 8}};
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    ASSERT_TRUE(outcome.value().return_value.has_value());
    EXPECT_EQ(*outcome.value().return_value, 222U);
    EXPECT_EQ(outcome.value().steps, 2U);
    EXPECT_EQ(outcome.value().source_address, 0x1008U);
  }
}

TEST(Emulation, RefusesAmbiguousAndNonBoundaryStarts) {
  IrFunction function = hand_function();
  function.blocks[0].statements.push_back(assign_rax(7, 0x1000));
  function.blocks[0].statements.push_back(assign_rax(8, 0x1004));
  function.blocks[0].statements.push_back(assign_rax(9, 0x1004));  // shares 0x1004 (synthesized)
  function.blocks[0].statements.push_back(return_rax(0x1008));

  const auto refuse = [&](std::optional<std::uint64_t> source, std::optional<std::size_t> block,
                          const std::string& code) {
    donkey::IrEmulationOptions options = x86_options();
    options.start_source_address = source;
    options.start_block = block;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_FALSE(outcome.has_value()) << "start unexpectedly accepted";
    EXPECT_EQ(outcome.diagnostic().code, code);
  };

  // Between statements, in no function, and at address 0.
  refuse(0x1002, std::nullopt, "emulation.start_not_at_statement_boundary");
  refuse(0x9999, std::nullopt, "emulation.start_not_at_statement_boundary");
  refuse(0, std::nullopt, "emulation.start_not_at_statement_boundary");
  // Shared by two synthesized statements, with and without a block pick.
  refuse(0x1004, std::nullopt, "emulation.ambiguous_start");
  refuse(0x1004, 0, "emulation.ambiguous_start");
  // A block with no statements / no such block, and a source in another block.
  refuse(std::nullopt, 7, "emulation.start_not_at_statement_boundary");
  refuse(0x1000, 7, "emulation.start_not_at_statement_boundary");

  {  // Positive control: the block alone starts at its first statement.
    donkey::IrEmulationOptions options = x86_options();
    options.start_block = 0;
    donkey::IrEvalMemory memory;
    auto outcome = donkey::emulate_ir(function, {}, memory, options);
    ASSERT_TRUE(outcome.has_value()) << outcome.diagnostic().code;
    ASSERT_TRUE(outcome.value().return_value.has_value());
    EXPECT_EQ(*outcome.value().return_value, 9U);
    EXPECT_EQ(outcome.value().steps, 4U);
  }
}

// For random compare/test operands, the exported flag bits drive every
// condition exactly as the compare that produced them did (G27-T4, M3).
TEST(Emulation, FlagBitsAgreeWithConditionHolds) {
  const donkey::IrCondition kConditions[] = {
      donkey::IrCondition::Equal,
      donkey::IrCondition::NotEqual,
      donkey::IrCondition::UnsignedLess,
      donkey::IrCondition::UnsignedGreaterEqual,
      donkey::IrCondition::UnsignedGreater,
      donkey::IrCondition::UnsignedLessEqual,
      donkey::IrCondition::SignedLess,
      donkey::IrCondition::SignedGreaterEqual,
      donkey::IrCondition::SignedGreater,
      donkey::IrCondition::SignedLessEqual,
      donkey::IrCondition::Zero,
      donkey::IrCondition::NonZero,
      donkey::IrCondition::Negative,
      donkey::IrCondition::Positive,
      donkey::IrCondition::Overflow,
      donkey::IrCondition::NoOverflow,
      donkey::IrCondition::Carry,
      donkey::IrCondition::NoCarry,
      donkey::IrCondition::Parity,
      donkey::IrCondition::NoParity,
  };
  const auto branch_function = [](IrOp op, std::uint64_t a, std::uint64_t b, std::uint8_t width,
                                  donkey::IrCondition condition) {
    IrFunction function = hand_function();
    IrStatement compare = make_statement(op, 0x1000);
    compare.width = width;
    compare.a = IrOperand::constant_value(a, width);
    compare.b = IrOperand::constant_value(b, width);
    function.blocks[0].statements.push_back(compare);
    IrStatement branch = make_statement(IrOp::CondBranch, 0x1004);
    branch.condition = condition;
    branch.b = IrOperand::block_ref(2);
    function.blocks[0].statements.push_back(branch);
    IrBlock& fallthrough = function.blocks.emplace_back();
    fallthrough.address = 0x1008;
    fallthrough.statements.push_back(assign_rax(0, 0x1008));
    fallthrough.statements.push_back(return_rax(0x100c));
    IrBlock& taken = function.blocks.emplace_back();
    taken.address = 0x1010;
    taken.statements.push_back(assign_rax(1, 0x1010));
    taken.statements.push_back(return_rax(0x1014));
    return function;
  };
  const auto same_flags = [](const donkey::IrFlagBits& a, const donkey::IrFlagBits& b) {
    return a.cf == b.cf && a.zf == b.zf && a.sf == b.sf && a.of == b.of && a.pf == b.pf &&
           a.nzcv == b.nzcv;
  };

  std::uint64_t state = 0x9e3779b97f4a7c15ULL;
  const auto next_random = [&state] {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state >> 32U;
  };
  for (const IrOp op : {IrOp::Compare, IrOp::Test}) {
    for (const std::uint8_t width :
         {std::uint8_t{1}, std::uint8_t{2}, std::uint8_t{4}, std::uint8_t{8}}) {
      const std::uint64_t operand_mask = width >= 8 ? ~0ULL : ((1ULL << (width * 8U)) - 1U);
      for (int pair = 0; pair < 4; ++pair) {
        const std::uint64_t a = next_random() & operand_mask;
        const std::uint64_t b = next_random() & operand_mask;
        for (const donkey::IrCondition condition : kConditions) {
          SCOPED_TRACE(std::string(donkey::ir_op_name(op)) + " width " + std::to_string(width) +
                       " a=" + std::to_string(a) + " b=" + std::to_string(b) + " cond " +
                       donkey::ir_condition_name(condition));
          IrFunction function = branch_function(op, a, b, width, condition);
          donkey::IrEvalMemory memory;
          auto reference = donkey::emulate_ir(function, {}, memory, x86_options());
          ASSERT_TRUE(reference.has_value()) << reference.diagnostic().code;
          ASSERT_TRUE(reference.value().return_value.has_value());

          donkey::IrEmulationOptions restarted = x86_options();
          restarted.initial_flags = reference.value().flags;
          restarted.start_source_address = 0x1004;  // the branch, before any compare
          donkey::IrEvalMemory restarted_memory;
          auto again = donkey::emulate_ir(function, {}, restarted_memory, restarted);
          ASSERT_TRUE(again.has_value()) << again.diagnostic().code;
          ASSERT_TRUE(again.value().return_value.has_value());
          EXPECT_EQ(*again.value().return_value, *reference.value().return_value);
          EXPECT_TRUE(same_flags(again.value().flags, reference.value().flags));
        }
      }
    }
  }
}

namespace {

/// An image whose `.text` sits at the mock adapter's entry address and whose
/// `.data` quad at 0x100002000 holds `data_value` (G27-T4 mock tests).
struct MockStopImage {
  BinaryImage image;
  std::vector<std::byte> file;
};

MockStopImage mock_stop_image(std::uint64_t data_value) {
  MockStopImage out;
  out.file.assign(0x1010, std::byte{0});
  for (int i = 0; i < 8; ++i) {
    out.file[0x1000 + static_cast<std::size_t>(i)] =
        static_cast<std::byte>((data_value >> (8 * i)) & 0xffU);
  }
  out.image.path = "<mock-stop>";
  out.image.architecture = Architecture::X86_64;
  out.image.format = donkey::BinaryFormat::Raw;
  out.image.bits = 64;
  out.image.entry_point = 0x100001000;
  Section text;
  text.id = donkey::SectionId{1};
  text.name = ".text";
  text.file_offset = 0;
  text.file_size = 0x1000;
  text.address = 0x100001000;
  text.virtual_size = 0x1000;
  text.readable = true;
  text.executable = true;
  text.has_file_data = true;
  out.image.sections.push_back(text);
  Section data;
  data.id = donkey::SectionId{2};
  data.name = ".data";
  data.file_offset = 0x1000;
  data.file_size = 16;
  data.address = 0x100002000;
  data.virtual_size = 16;
  data.readable = true;
  data.writable = true;
  data.has_file_data = true;
  out.image.sections.push_back(data);
  return out;
}

std::unique_ptr<donkey::debug::DebugAdapter> launched_mock(std::uint64_t simulated_aslr_base) {
  auto adapter = donkey::debug::create_debug_adapter(/*mock=*/true, simulated_aslr_base);
  donkey::debug::LaunchConfig config;
  config.binary_path = "/tmp/test_target";
  config.stop_at_entry = true;
  auto launched = adapter->launch(config);
  EXPECT_TRUE(launched.has_value()) << (launched.has_value() ? "" : launched.diagnostic().message);
  EXPECT_EQ(adapter->state(), donkey::debug::SessionState::Stopped);
  return adapter;
}

void plant_stack_qword(donkey::debug::DebugAdapter& adapter, std::uint64_t address,
                       std::uint64_t value) {
  std::array<std::byte, 8> bytes{};
  for (int i = 0; i < 8; ++i) {
    bytes[static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xffU);
  }
  auto written = adapter.write_memory(address, bytes);
  ASSERT_TRUE(written.has_value()) << written.diagnostic().message;
  EXPECT_EQ(written.value(), 8U);
}

}  // namespace

TEST(Emulation, FromMockStop) {
  // rax = *(u64 *)rsp; rax += rdi; return rax -- started at the mock entry
  // stop (static PC 0x100001000), with 40 planted at [rsp] and rdi = 2, the
  // hand-computed result is 42, and the live mock target is untouched.
  auto adapter = launched_mock(0);
  plant_stack_qword(*adapter, 0x7ffe0000, 40);
  ASSERT_TRUE(adapter->write_register("rdi", 2).has_value());

  const MockStopImage fixture = mock_stop_image(0);
  IrFunction function = hand_function();
  function.address = 0x100001000;
  IrStatement load = make_statement(IrOp::Load, 0x100001000);
  load.dest = IrOperand::register_ref("rax", 8);
  load.a = IrOperand::memory_reference("rsp", "", 1, 0, 8);
  function.blocks[0].statements.push_back(load);
  function.blocks[0].statements.push_back(add_register("rdi", 0x100001004));
  function.blocks[0].statements.push_back(return_rax(0x100001008));

  donkey::debug::EmulateFromStopOptions options;
  options.stack_capture_bytes = 4096;
  auto ran =
      donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file, function, options);
  ASSERT_TRUE(ran.has_value()) << (ran.has_value()
                                       ? ""
                                       : ran.diagnostic().code + ": " + ran.diagnostic().message);
  const donkey::debug::EmulateFromStopResult& result = ran.value();
  EXPECT_FALSE(result.ran_in_runtime_space);
  EXPECT_EQ(result.capture.runtime_pc, 0x100001000U);
  EXPECT_EQ(result.capture.static_pc, 0x100001000U);
  EXPECT_TRUE(result.capture.has_stack);
  EXPECT_EQ(result.capture.stack_pointer, std::optional<std::uint64_t>(0x7ffe0000));
  EXPECT_EQ(result.capture.stack_base, 0x7ffe0000U);
  EXPECT_EQ(result.capture.stack_bytes.size(), 2048U);
  ASSERT_GE(result.capture.stack_bytes.size(), 8U);
  EXPECT_EQ(result.capture.stack_bytes[0], 40);
  EXPECT_TRUE(result.capture.refused_registers.empty());
  ASSERT_TRUE(result.capture.flags.has_value());
  EXPECT_TRUE(result.capture.flags->zf);  // rflags 0x246 at the mock stop
  EXPECT_TRUE(result.capture.flags->pf);
  EXPECT_FALSE(result.capture.flags->cf);
  ASSERT_TRUE(result.outcome.return_value.has_value());
  EXPECT_EQ(*result.outcome.return_value, 42U);
  EXPECT_EQ(result.outcome.steps, 3U);
  EXPECT_EQ(register_value(result.outcome, "rax"), std::optional<std::uint64_t>(42));

  // The same inputs through a direct `emulate_ir` agree exactly.
  {
    donkey::IrEvalMemory memory(fixture.image, fixture.file);
    ASSERT_TRUE(memory.add_region(result.capture.stack_base, result.capture.stack_bytes));
    donkey::IrEmulationOptions direct = x86_options();
    direct.caller_provided_stack = true;
    direct.initial_registers = result.capture.registers;
    direct.initial_flags = result.capture.flags;
    direct.start_source_address = result.capture.static_pc;
    auto again = donkey::emulate_ir(function, {}, memory, direct);
    ASSERT_TRUE(again.has_value()) << again.diagnostic().code;
    EXPECT_EQ(again.value().return_value, result.outcome.return_value);
    EXPECT_EQ(again.value().steps, result.outcome.steps);
    EXPECT_EQ(again.value().registers.size(), result.outcome.registers.size());
    for (std::size_t i = 0; i < again.value().registers.size(); ++i) {
      EXPECT_EQ(again.value().registers[i].name, result.outcome.registers[i].name);
      EXPECT_EQ(again.value().registers[i].value, result.outcome.registers[i].value);
    }
  }

  // The live target is exactly as it was: still stopped, same stack bytes,
  // same registers (the emulation's rax=42 never reached it).
  EXPECT_EQ(adapter->state(), donkey::debug::SessionState::Stopped);
  auto live_stack = adapter->read_memory(0x7ffe0000, 8);
  ASSERT_TRUE(live_stack.has_value());
  EXPECT_EQ(static_cast<std::uint8_t>(live_stack.value()[0]), 40);
  auto live_registers = adapter->read_registers();
  ASSERT_TRUE(live_registers.has_value());
  bool saw_rax = false;
  for (const auto& reg : live_registers.value()) {
    if (reg.name == "rax") {
      saw_rax = true;
      EXPECT_EQ(reg.value, 0U);
    }
  }
  EXPECT_TRUE(saw_rax);
}

// The M6 probe (G27-T4): under a fabricated non-zero ASLR delta, a function
// with an absolute in-image operand is refused (`emulation.address_space`)
// while register-only code runs in the runtime address space; at delta zero
// the same absolute function runs over the static image.
TEST(Emulation, AddressSpaceRefusalAndRuntimeSpaceUnderDelta) {
  const auto absolute_function = [] {
    IrFunction function = hand_function();
    function.address = 0x100001000;
    function.blocks[0].statements.push_back(load_register_from("rax", 0x100002000, 0x100001000));
    function.blocks[0].statements.push_back(add_register("rdi", 0x100001004));
    function.blocks[0].statements.push_back(return_rax(0x100001008));
    return function;
  };
  const auto register_only_function = [] {
    IrFunction function = hand_function();
    function.address = 0x100001000;
    IrStatement copy = make_statement(IrOp::Assign, 0x100001000);
    copy.dest = IrOperand::register_ref("rax", 8);
    copy.a = IrOperand::register_ref("rdi", 8);
    function.blocks[0].statements.push_back(copy);
    IrStatement add_one = make_statement(IrOp::Add, 0x100001004);
    add_one.dest = IrOperand::register_ref("rax", 8);
    add_one.a = IrOperand::register_ref("rax", 8);
    add_one.b = IrOperand::constant_value(1, 8);
    function.blocks[0].statements.push_back(add_one);
    function.blocks[0].statements.push_back(return_rax(0x100001008));
    return function;
  };
  const MockStopImage fixture = mock_stop_image(40);
  constexpr std::uint64_t kRuntimeBase = 0x100040000;  // static 0x100000000 + 0x40000

  {  // Non-zero delta, absolute in-image operand: refused, nothing adjusted.
    auto adapter = launched_mock(kRuntimeBase);
    ASSERT_TRUE(adapter->write_register("rdi", 2).has_value());
    auto ran = donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file,
                                                absolute_function());
    ASSERT_FALSE(ran.has_value());
    EXPECT_EQ(ran.diagnostic().code, "emulation.address_space");
    EXPECT_NE(ran.diagnostic().message.find("0x100002000"), std::string::npos);
    EXPECT_EQ(adapter->state(), donkey::debug::SessionState::Stopped);
  }
  {  // Same delta, register-only code: runs in the runtime address space.
    auto adapter = launched_mock(kRuntimeBase);
    ASSERT_TRUE(adapter->write_register("rdi", 41).has_value());
    auto ran = donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file,
                                                register_only_function());
    ASSERT_TRUE(ran.has_value()) << (ran.has_value()
                                         ? ""
                                         : ran.diagnostic().code + ": " + ran.diagnostic().message);
    EXPECT_TRUE(ran.value().ran_in_runtime_space);
    EXPECT_EQ(ran.value().capture.static_pc, 0x100001000U);
    ASSERT_TRUE(ran.value().outcome.return_value.has_value());
    EXPECT_EQ(*ran.value().outcome.return_value, 42U);
  }
  {  // Delta zero: the absolute function runs over the static image.
    auto adapter = launched_mock(0);
    ASSERT_TRUE(adapter->write_register("rdi", 2).has_value());
    auto ran = donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file,
                                                absolute_function());
    ASSERT_TRUE(ran.has_value()) << (ran.has_value()
                                         ? ""
                                         : ran.diagnostic().code + ": " + ran.diagnostic().message);
    EXPECT_FALSE(ran.value().ran_in_runtime_space);
    ASSERT_TRUE(ran.value().outcome.return_value.has_value());
    EXPECT_EQ(*ran.value().outcome.return_value, 42U);
  }
}

namespace {

IrStatement rw_assign(const char* reg, std::uint64_t value, std::uint8_t width,
                      std::uint64_t address) {
  IrStatement stmt = make_statement(IrOp::Assign, address);
  stmt.dest = IrOperand::register_ref(reg, width);
  stmt.a = IrOperand::constant_value(value, width);
  stmt.width = width;
  return stmt;
}

IrStatement rw_ret(const char* reg, std::uint8_t width, std::uint64_t address) {
  IrStatement stmt = make_statement(IrOp::Return, address);
  stmt.a = IrOperand::register_ref(reg, width);
  stmt.width = width;
  return stmt;
}

IrStatement rw_cmp(std::uint64_t address) {
  IrStatement stmt = make_statement(IrOp::Compare, address);
  stmt.a = IrOperand::register_ref("rdi", 8);
  stmt.b = IrOperand::constant_value(0, 8);
  stmt.width = 8;
  return stmt;
}

IrStatement rw_cbranch(std::uint32_t target, std::uint64_t address) {
  IrStatement stmt = make_statement(IrOp::CondBranch, address);
  stmt.condition = donkey::IrCondition::Equal;
  stmt.b = IrOperand::block_ref(target);
  return stmt;
}

IrStatement rw_branch(std::uint32_t target, std::uint64_t address) {
  IrStatement stmt = make_statement(IrOp::Branch, address);
  stmt.a = IrOperand::block_ref(target);
  return stmt;
}

}  // namespace

TEST(AbiReturnWidth, FollowsPathsNotBlockOrderForWideReturn) {
  IrFunction f;
  f.address = 0x1000;
  f.blocks.resize(3);
  f.blocks[0].address = 0x1000;
  f.blocks[0].statements = {rw_assign("rax", 0x100000001ULL, 8, 0x1000), rw_cmp(0x1004),
                            rw_cbranch(2, 0x1008)};
  f.blocks[1].address = 0x1010;
  f.blocks[1].statements = {rw_assign("eax", 7, 4, 0x1010), rw_ret("rax", 8, 0x1014)};
  f.blocks[2].address = 0x1020;
  f.blocks[2].statements = {rw_ret("rax", 8, 0x1020)};

  donkey::infer_signature(f, Architecture::X86_64);
  EXPECT_EQ(f.return_width, 8U);
  EXPECT_FALSE(f.return_floating_point);
}

TEST(AbiReturnWidth, UnrelatedWideWriteInOtherBranchDoesNotWidenReturn) {
  IrFunction f;
  f.address = 0x2000;
  f.blocks.resize(4);
  f.blocks[0].address = 0x2000;
  f.blocks[0].statements = {rw_assign("eax", 5, 4, 0x2000), rw_cmp(0x2004), rw_cbranch(2, 0x2008)};
  f.blocks[1].address = 0x2010;
  f.blocks[1].statements = {rw_assign("rax", 0x123456789ULL, 8, 0x2010), rw_branch(3, 0x2014)};
  f.blocks[2].address = 0x2020;
  f.blocks[2].statements = {rw_ret("rax", 8, 0x2020)};
  f.blocks[3].address = 0x2030;
  f.blocks[3].statements = {rw_assign("eax", 0, 4, 0x2030), rw_ret("rax", 8, 0x2034)};

  donkey::infer_signature(f, Architecture::X86_64);
  EXPECT_EQ(f.return_width, 4U);
  EXPECT_FALSE(f.return_floating_point);
}

TEST(AbiReturnWidth, IntegerAndFloatingPointReturnWidthsDoNotClobberEachOther) {
  {
    IrFunction f;
    f.address = 0x3000;
    f.blocks.resize(1);
    f.blocks[0].address = 0x3000;
    f.blocks[0].statements = {rw_assign("xmm0", 0, 4, 0x3000), rw_assign("rax", 1, 8, 0x3004),
                              rw_ret("xmm0", 8, 0x3008)};
    donkey::infer_signature(f, Architecture::X86_64);
    EXPECT_EQ(f.return_width, 4U);
    EXPECT_TRUE(f.return_floating_point);
  }
  {
    IrFunction f;
    f.address = 0x3100;
    f.blocks.resize(1);
    f.blocks[0].address = 0x3100;
    f.blocks[0].statements = {rw_assign("eax", 1, 4, 0x3100), rw_assign("xmm0", 0, 8, 0x3104),
                              rw_ret("rax", 8, 0x3108)};
    donkey::infer_signature(f, Architecture::X86_64);
    EXPECT_EQ(f.return_width, 4U);
    EXPECT_FALSE(f.return_floating_point);
  }
}

TEST(AbiReturnWidth, UnreachableBlockDoesNotPolluteReturnWidth) {
  IrFunction f;
  f.address = 0x4000;
  f.blocks.resize(2);
  f.blocks[0].address = 0x4000;
  f.blocks[0].statements = {rw_assign("eax", 3, 4, 0x4000), rw_ret("rax", 8, 0x4004)};
  f.blocks[1].address = 0x4010;
  f.blocks[1].statements = {rw_assign("rax", 0x999999999ULL, 8, 0x4010), rw_ret("rax", 8, 0x4014)};

  donkey::infer_signature(f, Architecture::X86_64);
  EXPECT_EQ(f.return_width, 4U);
  EXPECT_FALSE(f.return_floating_point);
}

TEST(AbiReturnWidth, SwitchSelectorDoesNotWidenReturnWidth) {
  IrFunction f;
  f.address = 0x5000;
  f.blocks.resize(4);
  f.blocks[0].address = 0x5000;
  f.blocks[0].statements = {rw_assign("eax", 1, 4, 0x5000), rw_branch(2, 0x5004)};
  f.blocks[1].address = 0x5010;
  f.blocks[1].statements = {rw_ret("rax", 8, 0x5010)};
  f.blocks[2].address = 0x5020;
  IrStatement sw = make_statement(IrOp::Switch, 0x5020);
  sw.dest = IrOperand::register_ref("rax", 8);
  sw.a = IrOperand::block_ref(3);
  sw.switch_cases.push_back({1, 1});
  f.blocks[2].statements = {sw};
  f.blocks[3].address = 0x5030;
  f.blocks[3].statements = {rw_assign("eax", 2, 4, 0x5030), rw_ret("rax", 8, 0x5034)};

  donkey::infer_signature(f, Architecture::X86_64);
  EXPECT_EQ(f.return_width, 4U);
  EXPECT_FALSE(f.return_floating_point);
}

TEST(AbiReturnWidth, CondAssignPreservesWiderPriorReturnWidthAndUnwrittenFlag) {
  {
    IrFunction f;
    f.address = 0x6000;
    f.blocks.resize(1);
    f.blocks[0].address = 0x6000;
    IrStatement cond = make_statement(IrOp::CondAssign, 0x6004);
    cond.condition = donkey::IrCondition::Equal;
    cond.dest = IrOperand::register_ref("eax", 4);
    cond.a = IrOperand::constant_value(7, 4);
    cond.width = 4;
    f.blocks[0].statements = {rw_assign("rax", 0x100000001ULL, 8, 0x6000), cond,
                              rw_ret("rax", 8, 0x6008)};
    donkey::infer_signature(f, Architecture::X86_64);
    EXPECT_EQ(f.return_width, 8U);
    EXPECT_FALSE(f.return_floating_point);
  }
  {
    IrFunction f;
    f.address = 0x6100;
    f.blocks.resize(1);
    f.blocks[0].address = 0x6100;
    IrStatement cond = make_statement(IrOp::CondAssign, 0x6100);
    cond.condition = donkey::IrCondition::Equal;
    cond.dest = IrOperand::register_ref("eax", 4);
    cond.a = IrOperand::constant_value(7, 4);
    cond.width = 4;
    f.blocks[0].statements = {cond, rw_ret("rax", 8, 0x6104)};
    donkey::infer_signature(f, Architecture::X86_64);
    // Because eax may be unwritten when the condition is false, width falls back to the return
    // operand width (8) rather than claiming 4.
    EXPECT_EQ(f.return_width, 8U);
    EXPECT_FALSE(f.return_floating_point);
  }
}

TEST(Emulation, FromMockStopCapturesExtraMemoryAndMaps) {
  auto adapter = launched_mock(0);
  // MockDebugAdapter maps 0x10000..0x2ffff disjoint from the image and stack.
  constexpr std::uint64_t kLiveBuf = 0x12000;
  constexpr std::uint64_t kSynthRw = 0x400000;
  constexpr std::uint64_t kSynthRo = 0x401000;
  plant_stack_qword(*adapter, kLiveBuf, 41);
  ASSERT_TRUE(adapter->write_register("rdi", kLiveBuf).has_value());
  ASSERT_TRUE(adapter->write_register("rsi", kSynthRw).has_value());

  const MockStopImage fixture = mock_stop_image(0);
  // rax = *(u64 *)rdi; rax += 1; *(u64 *)rdi = rax; *(u64 *)rsi = rax; return rax
  IrFunction function = hand_function();
  function.address = 0x100001000;
  IrStatement load = make_statement(IrOp::Load, 0x100001000);
  load.dest = IrOperand::register_ref("rax", 8);
  load.a = IrOperand::memory_reference("rdi", "", 1, 0, 8);
  IrStatement inc = make_statement(IrOp::Add, 0x100001004);
  inc.dest = IrOperand::register_ref("rax", 8);
  inc.a = IrOperand::register_ref("rax", 8);
  inc.b = IrOperand::constant_value(1, 8);
  IrStatement store_live = make_statement(IrOp::Store, 0x100001008);
  store_live.a = IrOperand::memory_reference("rdi", "", 1, 0, 8);
  store_live.b = IrOperand::register_ref("rax", 8);
  IrStatement store_rw = make_statement(IrOp::Store, 0x10000100c);
  store_rw.a = IrOperand::memory_reference("rsi", "", 1, 0, 8);
  store_rw.b = IrOperand::register_ref("rax", 8);
  function.blocks[0].statements = {load, inc, store_live, store_rw, return_rax(0x100001010)};

  donkey::debug::EmulateFromStopOptions options;
  options.stack_capture_bytes = 0;
  options.extra_memory_captures.push_back({kLiveBuf, 16});
  options.extra_maps.push_back({kSynthRw, std::vector<std::uint8_t>(16, 0), true});
  auto ran =
      donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file, function, options);
  ASSERT_TRUE(ran.has_value()) << (ran.has_value()
                                       ? ""
                                       : ran.diagnostic().code + ": " + ran.diagnostic().message);
  ASSERT_EQ(ran.value().capture.extra_memory.size(), 1U);
  EXPECT_EQ(ran.value().capture.extra_memory[0].address, kLiveBuf);
  EXPECT_EQ(ran.value().capture.extra_memory[0].bytes.size(), 16U);
  ASSERT_TRUE(ran.value().outcome.return_value.has_value());
  EXPECT_EQ(*ran.value().outcome.return_value, 42U);

  bool saw_live_write = false;
  bool saw_synth_write = false;
  for (const auto& write : ran.value().outcome.memory_writes) {
    if (write.address == kLiveBuf && !write.bytes.empty() && write.bytes[0] == 42) {
      saw_live_write = true;
    }
    if (write.address == kSynthRw && !write.bytes.empty() && write.bytes[0] == 42) {
      saw_synth_write = true;
    }
  }
  EXPECT_TRUE(saw_live_write);
  EXPECT_TRUE(saw_synth_write);

  // Live target memory and state remain unchanged.
  EXPECT_EQ(adapter->state(), donkey::debug::SessionState::Stopped);
  auto live_after = adapter->read_memory(kLiveBuf, 8);
  ASSERT_TRUE(live_after.has_value());
  EXPECT_EQ(static_cast<std::uint8_t>(live_after.value()[0]), 41);

  // Read-only synthetic map refuses stores with ir.eval_memory.
  IrFunction ro_fn = hand_function();
  ro_fn.address = 0x100001000;
  IrStatement store_ro = make_statement(IrOp::Store, 0x100001000);
  store_ro.a = IrOperand::memory_reference("rsi", "", 1, 0, 8);
  store_ro.b = IrOperand::constant_value(7, 8);
  ro_fn.blocks[0].statements = {store_ro, return_rax(0x100001004)};
  ASSERT_TRUE(adapter->write_register("rsi", kSynthRo).has_value());
  donkey::debug::EmulateFromStopOptions ro_opts;
  ro_opts.stack_capture_bytes = 0;
  ro_opts.extra_maps.push_back({kSynthRo, std::vector<std::uint8_t>(16, 0x55), false});
  auto ro_ran =
      donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file, ro_fn, ro_opts);
  ASSERT_TRUE(ro_ran.has_value()) << (ro_ran.has_value() ? "" : ro_ran.diagnostic().message);
  EXPECT_FALSE(ro_ran.value().outcome.return_value.has_value());
  EXPECT_EQ(ro_ran.value().outcome.code, "ir.eval_memory");
  EXPECT_EQ(adapter->state(), donkey::debug::SessionState::Stopped);
}

TEST(Emulation, FromMockStopRejectsInvalidOverlappingAndUnreadableExtraCaptures) {
  auto adapter = launched_mock(0);
  const MockStopImage fixture = mock_stop_image(0);
  IrFunction fn = hand_function();
  fn.address = 0x100001000;
  fn.blocks[0].statements = {return_rax(0x100001000)};

  const auto expect_code = [&](const donkey::debug::EmulateFromStopOptions& opts,
                               const char* expected) {
    auto res = donkey::debug::emulate_from_stop(*adapter, fixture.image, fixture.file, fn, opts);
    ASSERT_FALSE(res.has_value()) << "expected " << expected;
    EXPECT_EQ(res.diagnostic().code, expected);
    EXPECT_EQ(adapter->state(), donkey::debug::SessionState::Stopped);
  };

  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_memory_captures.push_back({0x10000, 0});
    expect_code(opts, "emulation.invalid_capture_range");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_memory_captures.push_back({std::numeric_limits<std::uint64_t>::max() - 3, 8});
    expect_code(opts, "emulation.invalid_capture_range");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_memory_captures.push_back({0x10000, 32});
    opts.extra_memory_captures.push_back({0x10010, 32});
    expect_code(opts, "emulation.capture_ranges_overlap");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_memory_captures.push_back({0x10000, donkey::debug::kMaxStopExtraCaptureBytes + 1});
    expect_code(opts, "emulation.capture_too_large");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    for (std::size_t i = 0; i <= donkey::debug::kMaxStopExtraCaptureRegions; ++i) {
      opts.extra_memory_captures.push_back({0x10000 + i * 16, 8});
    }
    expect_code(opts, "emulation.capture_too_many_regions");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_memory_captures.push_back({0x500000, 16});  // unmapped in MockDebugAdapter
    expect_code(opts, "emulation.memory_unreadable");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 4096;
    opts.extra_memory_captures.push_back({0x7ffe0000, 16});  // overlaps captured stack
    expect_code(opts, "emulation.capture_overlaps_memory");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_maps.push_back({0x400000, {}, true});
    expect_code(opts, "emulation.invalid_map");
  }
  {
    donkey::debug::EmulateFromStopOptions opts;
    opts.stack_capture_bytes = 0;
    opts.extra_maps.push_back({0x100002000, std::vector<std::uint8_t>(8, 1), true});
    expect_code(opts, "emulation.map_overlaps_memory");
  }
}
