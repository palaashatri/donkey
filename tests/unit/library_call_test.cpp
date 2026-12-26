// Calls through import stubs with library prototypes (G22-T4): the arguments and result come from
// the prototype, the caller stays Partial (an import is not executed), and an argument register
// past the prototype that the caller writes and does not read is reported, never taken as an
// argument. Fixtures: tests/fixtures/stubs (PROVENANCE.md there) and synthetic code.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"

namespace {

using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrStatement;

donkey::BinaryImage raw_image(std::size_t size) {
  donkey::BinaryImage image;
  image.path = "<synthetic>";
  image.architecture = donkey::Architecture::X86_64;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = size;
  image.entry_point = 0x1000;
  donkey::Section section;
  section.id = donkey::SectionId{1};
  section.name = ".text";
  section.type = "synthetic";
  section.file_size = size;
  section.address = 0x1000;
  section.virtual_size = size;
  section.readable = true;
  section.executable = true;
  section.has_file_data = true;
  image.sections.push_back(section);
  donkey::Segment segment;
  segment.name = ".text";
  segment.file_size = size;
  segment.virtual_address = 0x1000;
  segment.virtual_size = size;
  segment.readable = true;
  segment.executable = true;
  image.segments.push_back(segment);
  return image;
}

std::vector<std::byte> bytes(std::initializer_list<int> values) {
  std::vector<std::byte> out;
  for (const int value : values) {
    out.push_back(static_cast<std::byte>(value));
  }
  return out;
}

/// Lifts the function at 0x1000 of `code`, with `prototypes` and no same-image call resolution
/// (the callee at 0x1010 stands in for an import stub). `import_name`, when given, is the name
/// the stub imports; `code` is also the loaded file, so a format string in it is readable.
IrFunction lift_with(const std::vector<std::byte>& code,
                     std::map<std::uint64_t, donkey::CallPrototype> prototypes,
                     donkey::BinaryFormat format = donkey::BinaryFormat::Raw,
                     const std::string& import_name = {}, std::uint64_t import_stub = 0x1010) {
  donkey::BinaryImage image = raw_image(code.size());
  image.format = format;
  auto analyzed = donkey::analyze(image, code);
  EXPECT_TRUE(analyzed.has_value());
  IrFunction none;
  if (!analyzed) {
    return none;
  }
  if (!import_name.empty()) {
    for (donkey::Function& function : analyzed.value().functions) {
      if (function.address == import_stub) {
        function.import_name = import_name;
      }
    }
  }
  const auto& functions = analyzed.value().functions;
  const auto found = std::find_if(functions.begin(), functions.end(),
                                  [](const donkey::Function& f) { return f.address == 0x1000; });
  EXPECT_NE(found, functions.end());
  if (found == functions.end()) {
    return none;
  }
  donkey::LiftOptions options;
  options.resolve_calls = false;
  options.file_bytes = std::span<const std::byte>(code);
  options.call_prototypes =
      std::make_shared<const std::map<std::uint64_t, donkey::CallPrototype>>(std::move(prototypes));
  auto lifted = donkey::lift_function(image, analyzed.value(), *found, options);
  EXPECT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  return lifted ? lifted.value() : none;
}

const IrStatement* the_call(const IrFunction& function) {
  for (const auto& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Call) {
        return &statement;
      }
    }
  }
  return nullptr;
}

bool has_note(const IrFunction& function, const std::string& part) {
  return std::any_of(function.notes.begin(), function.notes.end(),
                     [&](const std::string& note) { return note.find(part) != std::string::npos; });
}

donkey::CallPrototype prototype(std::vector<std::uint8_t> widths, std::uint8_t result,
                                bool variadic = false) {
  donkey::CallPrototype out;
  out.parameter_widths = std::move(widths);
  out.return_width = result;
  out.variadic = variadic;
  out.source = "test-lib 1";
  return out;
}

// 0x1000: mov edx, 1; 0x1005: call 0x1010; 0x100a: ret; 0x1010: ret (the "import").
const std::vector<std::byte> kDeadRdx = bytes({0xba, 0x01, 0x00, 0x00, 0x00, 0xe8, 0x06, 0x00, 0x00,
                                               0x00, 0xc3, 0x90, 0x90, 0x90, 0x90, 0x90, 0xc3});

}  // namespace

// stubs_x86_64: `117e: ... call 1070 <puts@plt>`. With `int puts(char *)` at the stub, the call
// passes rdi (8 bytes) and its result is rax; the caller is Partial and says why.
TEST(Ir, LibraryPrototypeSuppliesTheArgumentsOfAnImportCall) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/stubs/stubs_x86_64");
  ASSERT_TRUE(loaded.has_value());
  auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value());
  const auto& functions = analysis.value().functions;
  const auto caller = std::find_if(functions.begin(), functions.end(),
                                   [](const donkey::Function& f) { return f.address == 0x117e; });
  ASSERT_NE(caller, functions.end());
  donkey::LiftOptions options;
  options.call_prototypes = std::make_shared<const std::map<std::uint64_t, donkey::CallPrototype>>(
      std::map<std::uint64_t, donkey::CallPrototype>{{0x1070, prototype({8}, 4)}});
  auto lifted = donkey::lift_function(loaded.value().image, analysis.value(), *caller, options);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  const IrStatement* call = the_call(lifted.value());
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(call->dest.reg, "rax");
  EXPECT_EQ(call->signature_source, "test-lib 1");
  EXPECT_FALSE(call->signature_inferred);
  EXPECT_TRUE(lifted.value().partial);
  EXPECT_TRUE(has_note(lifted.value(), "a call to an imported function is not executed"));
  EXPECT_FALSE(has_note(lifted.value(), "follow no modelled ABI"));
  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rax = puts(rdi); /* prototype from test-lib 1 */"),
            std::string::npos)
      << text.value();
}

TEST(Ir, VariadicPrototypeLeavesTheCallPartial) {
  const IrFunction function = lift_with(kDeadRdx, {{0x1010, prototype({8}, 4, true)}});
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_arguments.size(), 1U);  // the fixed part only
  EXPECT_TRUE(function.partial);
  EXPECT_TRUE(has_note(function, "variadic call shows its fixed arguments only"));
  // A variadic callee may read rdx: no mismatch is reported.
  EXPECT_FALSE(has_note(function, "possible argument mismatch"));
}

namespace {

/// A function at 0x1000: `setup` (which sets the argument registers), then a call of the stub at
/// 0x1030, `xor eax, eax; ret`. The stub is a `ret` at 0x1030 and `format` is at 0x1040.
std::vector<std::byte> printf_program(const std::vector<int>& setup, std::string_view format) {
  std::vector<std::byte> code;
  for (const int value : setup) {
    code.push_back(static_cast<std::byte>(value));
  }
  const std::int64_t after_call = static_cast<std::int64_t>(0x1000 + code.size() + 5);
  const std::int64_t displacement = static_cast<std::int64_t>(0x1030) - after_call;
  EXPECT_GE(displacement, 0);
  EXPECT_LE(displacement, 0x7fffffff);
  const std::uint32_t value = static_cast<std::uint32_t>(displacement);
  code.insert(code.end(), {std::byte{0xe8}, std::byte(value & 0xff), std::byte((value >> 8) & 0xff),
                           std::byte((value >> 16) & 0xff), std::byte((value >> 24) & 0xff)});
  code.insert(code.end(), {std::byte{0x31}, std::byte{0xc0}, std::byte{0xc3}});  // xor eax; ret
  code.resize(0x30, std::byte{0x90});  // up to the stub at 0x1030
  code.push_back(std::byte{0xc3});     // the "import": ret
  code.resize(0x40, std::byte{0x90});  // up to the format at 0x1040
  for (const char c : format) {
    code.push_back(static_cast<std::byte>(c));
  }
  code.push_back(std::byte{0});
  return code;
}

/// lea rdi, [rip+0x39] (the format at 0x1040); mov esi, 7; mov edx, 9.
const std::vector<int> kFormatSetup = {0x48, 0x8d, 0x3d, 0x39, 0x00, 0x00, 0x00, 0xbe, 0x07,
                                       0x00, 0x00, 0x00, 0xba, 0x09, 0x00, 0x00, 0x00};

}  // namespace

// printf's prototype is variadic, and the constant format at rdi names two integer arguments:
// rsi and rdx follow it in the call, each as wide as its conversion.
TEST(Ir, VariadicCallCountsItsArgumentsFromAConstantFormatString) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %d"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 3U);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(call->call_arguments[1].reg, "rsi");
  EXPECT_EQ(call->call_arguments[1].width, 4U);
  EXPECT_EQ(call->call_arguments[2].reg, "rdx");
  EXPECT_EQ(call->call_arguments[2].width, 4U);
  EXPECT_EQ(call->dest.reg, "rax");
  EXPECT_TRUE(function.partial);  // the import is not executed
  EXPECT_FALSE(has_note(function, "variadic call"));
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(
      text.value().find("rax = printf(rdi, (u32)rsi, (u32)rdx); /* prototype from test-lib 1 */"),
      std::string::npos)
      << text.value();
}

// A pointer conversion is 8 bytes wide, and a literal %% reads nothing.
TEST(Ir, VariadicCallWidthsFollowTheConversions) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%% %s %p"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 3U);
  EXPECT_EQ(call->call_arguments[1].width, 8U);
  EXPECT_EQ(call->call_arguments[2].width, 8U);
}

// The format register is not a constant of this block (it comes in as rbp): the fixed part
// stays and the call says why.
TEST(Ir, VariadicCallWithoutAConstantFormatKeepsItsFixedArguments) {
  // mov rdi, rbp; nops; mov esi, 7; mov edx, 9
  const std::vector<int> setup = {0x48, 0x89, 0xef, 0x90, 0x90, 0x90, 0x90, 0xbe, 0x07,
                                  0x00, 0x00, 0x00, 0xba, 0x09, 0x00, 0x00, 0x00};
  const IrFunction function =
      lift_with(printf_program(setup, "%d %d"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_arguments.size(), 1U);
  EXPECT_TRUE(has_note(function, "format string is not a constant"));
}

// A double goes in an SSE register (G01 is not done): the integer arguments before it are
// passed, and the call says the rest is missing.
TEST(Ir, VariadicCallWithAFloatingPointConversionStopsThere) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %f %d"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 2U);  // rdi and the %d's rsi
  EXPECT_EQ(call->call_arguments[1].reg, "rsi");
  EXPECT_TRUE(has_note(function, "floating-point argument"));
}

// Seven integer arguments need the seventh on the stack (G21-T3): the six registers print.
TEST(Ir, VariadicCallPastSixIntegerArgumentsStopsAtTheStack) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %d %d %d %d %d %d"),
                {{0x1030, prototype({8}, 4, true)}}, donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 6U);
  EXPECT_EQ(call->call_arguments.back().reg, "r9");
  EXPECT_TRUE(has_note(function, "stack argument"));
}

// `open` is variadic too, but its extra argument is no format string: no argument is read.
TEST(Ir, VariadicCallOfANonFormatFunctionKeepsItsFixedArguments) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %d"), {{0x1030, prototype({8, 4}, 4, true)}},
                donkey::BinaryFormat::Raw, "open", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_arguments.size(), 2U);  // the two fixed parameters
  EXPECT_TRUE(has_note(function, "variadic call shows its fixed arguments only"));
}

// A conversion the format reader does not model stops the count, and the call says where.
TEST(Ir, VariadicCallStopsAtAnUnmodelledConversion) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %y"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 2U);
  EXPECT_TRUE(has_note(function, "up to the first not modelled"));
}

// A call between the format's load and the printf call may change rdi: the earlier lea is
// stale, so the format is not taken for the call's.
TEST(Ir, VariadicCallDoesNotFollowTheFormatAcrossAnEarlierCall) {
  // lea rdi, [rip+0x39]; call 0x1020; mov esi, 7
  const std::vector<int> setup = {0x48, 0x8d, 0x3d, 0x39, 0x00, 0x00, 0x00, 0xe8, 0x14,
                                  0x00, 0x00, 0x00, 0xbe, 0x07, 0x00, 0x00, 0x00};
  const IrFunction function =
      lift_with(printf_program(setup, "%d %d"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "printf", 0x1030);
  const IrStatement* call = nullptr;
  for (const auto& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Call && statement.a.constant == 0x1030) {
        call = &statement;
      }
    }
  }
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_arguments.size(), 1U);
  EXPECT_TRUE(has_note(function, "format string is not a constant"));
}

// The format is the last fixed parameter, not always the first: for
// snprintf(char*, size_t, const char*, ...) it is rdx, and the variadic arguments follow in
// rcx and r8.
TEST(Ir, VariadicCallFindsTheFormatInItsPrototypePosition) {
  // lea rdx, [rip+0x39]; mov ecx, 7; mov r8d, 9
  const std::vector<int> setup = {0x48, 0x8d, 0x15, 0x39, 0x00, 0x00, 0x00, 0xb9, 0x07,
                                  0x00, 0x00, 0x00, 0x41, 0xb8, 0x09, 0x00, 0x00, 0x00};
  const IrFunction function =
      lift_with(printf_program(setup, "%d %d"), {{0x1030, prototype({8, 8, 8}, 4, true)}},
                donkey::BinaryFormat::Raw, "snprintf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 5U);
  EXPECT_EQ(call->call_arguments[3].reg, "rcx");
  EXPECT_EQ(call->call_arguments[4].reg, "r8");
  EXPECT_FALSE(has_note(function, "variadic call"));
}

// A scanf conversion stores through a pointer, so each of its arguments is 8 bytes wide,
// whatever the length modifier: `%d` is an int * and `%s` a char *.
TEST(Ir, VariadicScanfCountsItsArgumentsFromAConstantFormatString) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %s"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "scanf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 3U);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(call->call_arguments[1].reg, "rsi");
  EXPECT_EQ(call->call_arguments[1].width, 8U);
  EXPECT_EQ(call->call_arguments[2].reg, "rdx");
  EXPECT_EQ(call->call_arguments[2].width, 8U);
  EXPECT_EQ(call->dest.reg, "rax");
  EXPECT_TRUE(function.partial);  // the import is not executed
  EXPECT_FALSE(has_note(function, "variadic call"));
  auto text = donkey::format_pseudocode(function);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("rax = scanf(rdi, rsi, rdx); /* prototype from test-lib 1 */"),
            std::string::npos)
      << text.value();
}

// In scanf `%*d` suppresses the store: unlike printf's `*`, it reads no argument, so the next
// conversion takes the next register.
TEST(Ir, VariadicScanfSuppressedConversionReadsNoArgument) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%*d %d"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "scanf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 2U);
  EXPECT_EQ(call->call_arguments[1].reg, "rsi");
}

// fscanf(FILE *, const char *, ...): the format is the last fixed parameter, rsi, and the first
// variadic argument is rdx.
TEST(Ir, VariadicScanfFindsTheFormatInItsPrototypePosition) {
  // lea rsi, [rip+0x39]; mov edx, 7
  const std::vector<int> setup = {0x48, 0x8d, 0x35, 0x39, 0x00, 0x00,
                                  0x00, 0xba, 0x07, 0x00, 0x00, 0x00};
  const IrFunction function =
      lift_with(printf_program(setup, "%d"), {{0x1030, prototype({8, 8}, 4, true)}},
                donkey::BinaryFormat::Raw, "fscanf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 3U);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");  // the FILE *
  EXPECT_EQ(call->call_arguments[1].reg, "rsi");  // the format
  EXPECT_EQ(call->call_arguments[2].reg, "rdx");  // the %d's int *
  EXPECT_EQ(call->call_arguments[2].width, 8U);
}

// A conversion the scanf reader does not model stops the count, and the call says where.
TEST(Ir, VariadicScanfStopsAtAnUnmodelledConversion) {
  const IrFunction function =
      lift_with(printf_program(kFormatSetup, "%d %y"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "scanf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 2U);
  EXPECT_TRUE(has_note(function, "up to the first not modelled"));
}

// A variadic scanf call whose format is not a constant keeps its fixed arguments and says why,
// as the printf family does.
TEST(Ir, VariadicScanfWithoutAConstantFormatKeepsItsFixedArguments) {
  // mov rdi, rbp; nops; mov esi, 7
  const std::vector<int> setup = {0x48, 0x89, 0xef, 0x90, 0x90, 0x90,
                                  0x90, 0xbe, 0x07, 0x00, 0x00, 0x00};
  const IrFunction function =
      lift_with(printf_program(setup, "%d"), {{0x1030, prototype({8}, 4, true)}},
                donkey::BinaryFormat::Raw, "scanf", 0x1030);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_arguments.size(), 1U);
  EXPECT_TRUE(has_note(function, "format string is not a constant"));
}

// `mov edx, 1` before a call to a one-parameter function, and rdx is not read before the call: the
// prototype is applied unchanged (one argument) and the write is reported, with its address.
TEST(Ir, UnreadArgumentRegisterWriteIsReportedAsAPossibleMismatch) {
  const IrFunction function = lift_with(kDeadRdx, {{0x1010, prototype({4}, 4)}});
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].reg, "rdi");
  EXPECT_EQ(call->call_arguments[0].width, 4U);
  EXPECT_TRUE(has_note(function, "possible argument mismatch: rdx is written at 0x1000"));
  EXPECT_TRUE(function.partial);
}

// The same dead write with a three-parameter prototype: rdx is an argument, nothing is reported.
TEST(Ir, ArgumentRegisterWithinThePrototypeIsNotAMismatch) {
  const IrFunction function = lift_with(kDeadRdx, {{0x1010, prototype({8, 8, 4}, 0)}});
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 3U);
  EXPECT_EQ(call->call_arguments[2].reg, "rdx");
  EXPECT_EQ(call->dest.kind, donkey::IrOperandKind::None);  // void
  EXPECT_FALSE(has_note(function, "possible argument mismatch"));
}

// 0x1000: mov edx, 1; 0x1005: add eax, edx; 0x1007: call 0x1010; 0x100c: ret. The caller reads rdx
// for its own use: that is not evidence of an argument, and not a mismatch.
TEST(Ir, CallerReadOfAnArgumentRegisterIsNotAnExtraArgument) {
  const auto code = bytes({0xba, 0x01, 0x00, 0x00, 0x00, 0x01, 0xd0, 0xe8, 0x04, 0x00, 0x00, 0x00,
                           0xc3, 0x90, 0x90, 0x90, 0xc3});
  const IrFunction function = lift_with(code, {{0x1010, prototype({8}, 4)}});
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->call_arguments.size(), 1U);
  EXPECT_FALSE(has_note(function, "possible argument mismatch"));
}

// A Windows x64 call passes its arguments in other registers: a PE image takes no prototype here.
TEST(Ir, APeCallTakesNoLibraryPrototype) {
  const IrFunction function =
      lift_with(kDeadRdx, {{0x1010, prototype({8}, 4)}}, donkey::BinaryFormat::Pe);
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->call_arguments.empty());
  EXPECT_TRUE(call->signature_source.empty());
  EXPECT_TRUE(has_note(function, "follow no modelled ABI"));
}

// A prototype with a parameter the lifter cannot pass in an integer register (width 0 here, as for
// a struct) is not used: the call stays unresolved.
TEST(Ir, APrototypeWithANonIntegerParameterIsNotUsed) {
  const IrFunction function = lift_with(kDeadRdx, {{0x1010, prototype({0}, 4)}});
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->call_arguments.empty());
  EXPECT_TRUE(has_note(function, "follow no modelled ABI"));
}

// The verifier accepts arguments from a library prototype, and still refuses arguments with no
// signature at all.
// A prototype that names no library is not used: the call keeps its unresolved form, which the
// verifier accepts, instead of arguments with no signature.
TEST(Ir, APrototypeWithoutASourceIsNotUsed) {
  donkey::CallPrototype unsourced = prototype({8}, 4);
  unsourced.source.clear();
  const IrFunction function = lift_with(kDeadRdx, {{0x1010, unsourced}});
  const IrStatement* call = the_call(function);
  ASSERT_NE(call, nullptr);
  EXPECT_TRUE(call->call_arguments.empty());
  EXPECT_TRUE(call->signature_source.empty());
  EXPECT_TRUE(donkey::verify_ir(function).has_value());
}

TEST(Ir, VerifierAcceptsLibraryArgumentsAndRefusesUnsourcedOnes) {
  IrFunction function;
  function.address = 0x1000;
  function.name = "f";
  donkey::IrBlock block;
  block.address = 0x1000;
  IrStatement call;
  call.op = IrOp::Call;
  call.a = donkey::IrOperand::constant_value(0x1010, 8);
  call.width = 8;
  call.call_arguments.push_back(donkey::IrOperand::register_ref("rdi", 8));
  call.signature_source = "test-lib 1";
  block.statements.push_back(call);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.width = 8;
  block.statements.push_back(ret);
  function.blocks.push_back(block);
  EXPECT_TRUE(donkey::verify_ir(function).has_value());
  function.blocks[0].statements[0].signature_source.clear();
  const auto refused = donkey::verify_ir(function);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "ir.call_signature");
}

namespace {

donkey::BinaryImage raw_aarch64_image(std::size_t size) {
  donkey::BinaryImage image = raw_image(size);
  image.architecture = donkey::Architecture::AArch64;
  return image;
}

IrFunction lift_aarch64_with(const std::vector<std::byte>& code,
                             std::map<std::uint64_t, donkey::CallPrototype> prototypes) {
  donkey::BinaryImage image = raw_aarch64_image(code.size());
  auto analyzed = donkey::analyze(image, code);
  EXPECT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;
  IrFunction none;
  if (!analyzed) {
    return none;
  }
  const auto& functions = analyzed.value().functions;
  const auto found = std::find_if(functions.begin(), functions.end(),
                                  [](const donkey::Function& f) { return f.address == 0x1000; });
  EXPECT_NE(found, functions.end());
  if (found == functions.end()) {
    return none;
  }
  donkey::LiftOptions options;
  options.resolve_calls = false;
  options.file_bytes = std::span<const std::byte>(code);
  options.call_prototypes =
      std::make_shared<const std::map<std::uint64_t, donkey::CallPrototype>>(std::move(prototypes));
  auto lifted = donkey::lift_function(image, analyzed.value(), *found, options);
  EXPECT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  return lifted ? lifted.value() : none;
}

donkey::CallPrototype a64_prototype(std::vector<std::uint8_t> widths, std::uint8_t result,
                                    bool variadic = false, std::string source = "test-a64 1") {
  donkey::CallPrototype proto;
  proto.parameter_widths = std::move(widths);
  proto.return_width = result;
  proto.variadic = variadic;
  proto.source = std::move(source);
  return proto;
}

}  // namespace

// Real stripped AArch64 ELF fixture (`stubs_aarch64`): `0x630 <puts@plt>`.
TEST(Ir, AArch64LibraryPrototypeSuppliesTheArgumentsOfAnImportCall) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/stubs/stubs_aarch64");
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const auto callers = analyzed.value().call_graph.callers_of(0x630);
  ASSERT_FALSE(callers.empty()) << "expected a caller of puts@plt (0x630)";
  const std::uint64_t caller_addr = callers.front().caller;
  const auto found =
      std::find_if(analyzed.value().functions.begin(), analyzed.value().functions.end(),
                   [&](const donkey::Function& f) { return f.address == caller_addr; });
  ASSERT_NE(found, analyzed.value().functions.end());

  donkey::LiftOptions options;
  options.resolve_calls = false;
  options.file_bytes = loaded.value().data;
  options.call_prototypes = std::make_shared<const std::map<std::uint64_t, donkey::CallPrototype>>(
      std::map<std::uint64_t, donkey::CallPrototype>{{0x630, a64_prototype({8}, 4)}});
  auto lifted = donkey::lift_function(loaded.value().image, analyzed.value(), *found, options);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  ASSERT_TRUE(donkey::verify_ir(lifted.value()).has_value());
  EXPECT_TRUE(lifted.value().partial);

  const IrStatement* call = nullptr;
  for (const auto& block : lifted.value().blocks) {
    for (const IrStatement& stmt : block.statements) {
      if (stmt.op == IrOp::Call && stmt.a.kind == donkey::IrOperandKind::Constant &&
          stmt.a.constant == 0x630) {
        call = &stmt;
        break;
      }
    }
  }
  ASSERT_NE(call, nullptr);
  ASSERT_EQ(call->call_arguments.size(), 1U);
  EXPECT_EQ(call->call_arguments[0].reg, "x0");
  EXPECT_EQ(call->call_arguments[0].width, 8U);
  EXPECT_EQ(call->dest.kind, donkey::IrOperandKind::Register);
  EXPECT_EQ(call->dest.reg, "x0");
  EXPECT_EQ(call->dest.width, 8U);
  EXPECT_EQ(call->signature_source, "test-a64 1");

  auto text = donkey::format_pseudocode(lifted.value());
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("puts("), std::string::npos) << text.value();
}

TEST(Ir, AArch64LibraryPrototypeChecksVoidReturnEightArgsMismatchAndRejections) {
  // 0x1000: mov x2, #1 (0xd2800022)
  // 0x1004: bl 0x1010  (0x94000003)
  // 0x1008: ret        (0xd65f03c0)
  // 0x100c: nop        (0xd503201f)
  // 0x1010: ret        (0xd65f03c0)
  const auto kCallWithX2 = bytes({0x22, 0x00, 0x80, 0xd2, 0x03, 0x00, 0x00, 0x94, 0xc0, 0x03,
                                  0x5f, 0xd6, 0x1f, 0x20, 0x03, 0xd5, 0xc0, 0x03, 0x5f, 0xd6});

  // 8-parameter prototype with void return.
  {
    const IrFunction fn =
        lift_aarch64_with(kCallWithX2, {{0x1010, a64_prototype({8, 8, 4, 8, 8, 8, 8, 8}, 0)}});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    const IrStatement* call = the_call(fn);
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->call_arguments.size(), 8U);
    EXPECT_EQ(call->call_arguments[0].reg, "x0");
    EXPECT_EQ(call->call_arguments[2].reg, "x2");
    EXPECT_EQ(call->call_arguments[2].width, 4U);
    EXPECT_EQ(call->call_arguments[7].reg, "x7");
    EXPECT_EQ(call->dest.kind, donkey::IrOperandKind::None);
    EXPECT_FALSE(has_note(fn, "possible argument mismatch"));
  }

  // Unused write to x2 before a 1-arg call reports a possible argument mismatch.
  {
    const IrFunction fn = lift_aarch64_with(kCallWithX2, {{0x1010, a64_prototype({8}, 4)}});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    const IrStatement* call = the_call(fn);
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->call_arguments.size(), 1U);
    EXPECT_TRUE(has_note(fn, "possible argument mismatch: x2 is written at 0x1000"));
    EXPECT_TRUE(fn.partial);
  }

  // Rejections: 9 parameters, width 0, and empty source leave the call unresolved.
  for (const donkey::CallPrototype& bad :
       {a64_prototype({8, 8, 8, 8, 8, 8, 8, 8, 8}, 4), a64_prototype({0}, 4),
        a64_prototype({8}, 4, false, "")}) {
    const IrFunction fn = lift_aarch64_with(kCallWithX2, {{0x1010, bad}});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    const IrStatement* call = the_call(fn);
    ASSERT_NE(call, nullptr);
    EXPECT_TRUE(call->call_arguments.empty());
    EXPECT_TRUE(call->signature_source.empty());
  }

  // Variadic prototype keeps fixed arguments and notes partial variadic handling.
  {
    const IrFunction fn = lift_aarch64_with(kCallWithX2, {{0x1010, a64_prototype({8}, 4, true)}});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    const IrStatement* call = the_call(fn);
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->call_arguments.size(), 1U);
    EXPECT_TRUE(has_note(fn, "a variadic call shows its fixed arguments only"));
  }

  // Tail jump (`0x1000: b 0x1010` = 0x14000004, `0x1010: ret`).
  {
    const auto kTail = bytes({0x04, 0x00, 0x00, 0x14, 0x1f, 0x20, 0x03, 0xd5, 0x1f, 0x20,
                              0x03, 0xd5, 0x1f, 0x20, 0x03, 0xd5, 0xc0, 0x03, 0x5f, 0xd6});
    const IrFunction fn = lift_aarch64_with(kTail, {{0x1010, a64_prototype({8, 4}, 8)}});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value());
    const IrStatement* call = the_call(fn);
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->call_arguments.size(), 2U);
    EXPECT_EQ(call->call_arguments[0].reg, "x0");
    EXPECT_EQ(call->call_arguments[1].reg, "x1");
    EXPECT_EQ(call->call_arguments[1].width, 4U);
    EXPECT_EQ(call->dest.reg, "x0");
    EXPECT_EQ(call->signature_source, "test-a64 1");
    EXPECT_TRUE(fn.partial);
  }
}

// A prototype may pass an argument of 3, 5, 6 or 7 bytes. The call keeps that width,
// and the parameter inferred from it takes a width the verifier accepts.
TEST(Ir, AArch64OddWidthPrototypeArgumentInfersAValidParameterWidth) {
  const auto kTail = bytes({0x04, 0x00, 0x00, 0x14, 0x1f, 0x20, 0x03, 0xd5, 0x1f, 0x20,
                            0x03, 0xd5, 0x1f, 0x20, 0x03, 0xd5, 0xc0, 0x03, 0x5f, 0xd6});
  for (const auto& [argument, parameter] :
       std::vector<std::pair<std::uint8_t, unsigned>>{{3, 4}, {5, 8}, {6, 8}, {7, 8}}) {
    const IrFunction fn = lift_aarch64_with(kTail, {{0x1010, a64_prototype({argument}, 0)}});
    ASSERT_TRUE(donkey::verify_ir(fn).has_value()) << static_cast<unsigned>(argument);
    const IrStatement* call = the_call(fn);
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->call_arguments.size(), 1U);
    EXPECT_EQ(call->call_arguments[0].width, argument);
    ASSERT_EQ(fn.parameters.size(), 1U);
    EXPECT_EQ(fn.parameters[0].width, parameter);
  }
}
