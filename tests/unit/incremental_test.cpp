// G16-T2: incremental re-analysis after an edit. The contract under test is equality with a
// full `analyze` under the new options, field for field, plus the guards that fall back.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/code_pointers.h"
#include "donkey/binary/image.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

donkey::BinaryImage text_image(std::vector<std::byte>& data) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.entry_point = 0x1000;
  image.file_size = data.size();
  donkey::Section text;
  text.name = ".text";
  text.address = 0x1000;
  text.file_offset = 0;
  text.file_size = data.size();
  text.virtual_size = data.size();
  text.executable = true;
  text.readable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  return image;
}

void put(std::vector<std::byte>& data, std::size_t at, std::initializer_list<unsigned> bytes) {
  for (const unsigned byte : bytes) {
    data[at++] = static_cast<std::byte>(byte);
  }
}

// 0x1000 entry: call 0x1010; mov eax, 1; ret        (then nop padding)
// 0x1010 f:     mov ebx, 2; add ebx, 3; ret           (called from entry)
// 0x1020 g:     mov ecx, 4; ret                       (nothing calls it; `mov` opens it, so the
//                                                      gap heuristic does not claim it either)
// 0x1030..0x1070: mov eax, imm; ret                   (six uncalled fillers, full of nops between)
std::vector<std::byte> layout() {
  std::vector<std::byte> data(0x90, std::byte{0x90});
  put(data, 0x00, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  put(data, 0x10, {0xbb, 0x02, 0x00, 0x00, 0x00, 0x83, 0xc3, 0x03, 0xc3});
  put(data, 0x20, {0xb9, 0x04, 0x00, 0x00, 0x00, 0xc3});
  for (std::size_t i = 0; i < 6; ++i) {
    put(data, 0x30 + i * 0x10, {0xb8, static_cast<unsigned>(5 + i), 0x00, 0x00, 0x00, 0xc3});
  }
  return data;
}

donkey::AnalysisResult analyze_or_die(const donkey::BinaryImage& image,
                                      const std::vector<std::byte>& data,
                                      const donkey::AnalysisOptions& options) {
  auto result = donkey::analyze(image, data, options);
  EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
  return result.has_value() ? std::move(result.value()) : donkey::AnalysisResult{};
}

donkey::AnalysisResult clean_previous(const donkey::BinaryImage& image,
                                      const std::vector<std::byte>& data,
                                      const donkey::AnalysisOptions& options) {
  donkey::AnalysisResult previous = analyze_or_die(image, data, options);
  if (previous.partial || !previous.diagnostics.empty() || !previous.cfg.diagnostics.empty()) {
    ADD_FAILURE() << "the fixture previous result must be clean";
    return previous;
  }
  for (const donkey::Function& function : previous.functions) {
    if (function.from_gap) {
      ADD_FAILURE() << "the fixture previous result must have no gap starts";
      break;
    }
  }
  return previous;
}

/// A previous result that may carry gap starts: clean apart from them.
donkey::AnalysisResult gap_previous(const donkey::BinaryImage& image,
                                    const std::vector<std::byte>& data,
                                    const donkey::AnalysisOptions& options) {
  donkey::AnalysisResult previous = analyze_or_die(image, data, options);
  if (previous.partial || !previous.diagnostics.empty() || !previous.cfg.diagnostics.empty()) {
    ADD_FAILURE() << "the fixture previous result must be clean apart from gap starts";
  }
  return previous;
}

/// The gap fixture: 0x1000 push rbp; pop rbp; ret (the entry seed), then padding,
/// 0x1010 push rbp; jmp 0x1030 (a gap start: after the entry's ret, opening like a
/// function, ending in a jump, and targeted by nothing), and 0x1030 push rbx; pop rbx;
/// ret, which only the gap function's jump reaches.
std::vector<std::byte> gap_layout() {
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0x55, 0x5d, 0xc3});
  put(data, 0x10, {0x55, 0xeb, 0x1d});
  put(data, 0x30, {0x53, 0x5b, 0xc3});
  return data;
}

bool has_gap_at(const donkey::AnalysisResult& result, std::uint64_t address) {
  return std::any_of(result.functions.begin(), result.functions.end(),
                     [&](const donkey::Function& function) {
                       return function.from_gap && function.address == address;
                     });
}

bool has_function_at(const donkey::AnalysisResult& result, std::uint64_t address) {
  return std::any_of(result.functions.begin(), result.functions.end(),
                     [&](const donkey::Function& function) { return function.address == address; });
}

/// An x86-64 two-case switch at 0x1000 whose 8-byte-entry table is in `.rodata` at
/// 0x2000 (so the full pass decodes `.text` in one piece and the table leaves no hole).
/// Cases at 0x1013 and 0x1019, default at 0x1020, then two filler functions at 0x1040
/// and 0x1050 that nothing calls.
struct RodataDispatch {
  donkey::BinaryImage image;
  std::vector<std::byte> data;
};

/// An ELF image with `.text` at 0x1000 (`text_size` bytes from the file start) and a
/// 16-byte `.rodata` at 0x2000 (file offset 0x1000) for jump-table entries.
donkey::BinaryImage rodata_table_image(std::size_t text_size, std::size_t rodata_size = 0x10) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.entry_point = 0x1000;
  image.file_size = 0x1000 + rodata_size;
  donkey::Section text;
  text.name = ".text";
  text.address = 0x1000;
  text.file_offset = 0;
  text.file_size = text_size;
  text.virtual_size = text_size;
  text.executable = true;
  text.readable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  donkey::Section rodata;
  rodata.name = ".rodata";
  rodata.address = 0x2000;
  rodata.file_offset = 0x1000;
  rodata.file_size = rodata_size;
  rodata.virtual_size = rodata_size;
  rodata.readable = true;
  rodata.has_file_data = true;
  image.sections.push_back(rodata);
  return image;
}

RodataDispatch rodata_dispatch() {
  RodataDispatch out;
  out.data.assign(0x1010, std::byte{0x90});
  put(out.data, 0x00, {0x83, 0xff, 0x01});                          // cmp edi, 1
  put(out.data, 0x03, {0x77, 0x1b});                                // ja 0x1020
  put(out.data, 0x05, {0x90});                                      // nop
  put(out.data, 0x06, {0x48, 0x8d, 0x15, 0xf3, 0x0f, 0x00, 0x00});  // lea rdx, [rip+0xff3]
  put(out.data, 0x0d, {0xff, 0x24, 0xfa});                          // jmp [rdx+rdi*8]
  put(out.data, 0x13, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // 0x1013: mov eax, 1; ret
  put(out.data, 0x19, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // 0x1019: mov eax, 2; ret
  put(out.data, 0x20, {0x31, 0xc0, 0xc3});                          // 0x1020: xor eax, eax; ret
  put(out.data, 0x40, {0xb8, 0x05, 0x00, 0x00, 0x00, 0xc3});        // 0x1040 filler
  put(out.data, 0x50, {0xb8, 0x06, 0x00, 0x00, 0x00, 0xc3});        // 0x1050 filler
  for (std::size_t i = 0; i < 2; ++i) {
    const std::uint64_t entry = i == 0 ? 0x1013 : 0x1019;
    for (std::size_t b = 0; b < 8; ++b) {
      out.data[0x1000 + i * 8 + b] = static_cast<std::byte>((entry >> (8 * b)) & 0xffU);
    }
  }
  out.image = rodata_table_image(0x60);
  return out;
}

void expect_operand_equal(const donkey::Operand& left, const donkey::Operand& right) {
  EXPECT_EQ(left.kind, right.kind);
  EXPECT_EQ(left.reg, right.reg);
  EXPECT_EQ(left.immediate, right.immediate);
  EXPECT_EQ(left.memory.base, right.memory.base);
  EXPECT_EQ(left.memory.index, right.memory.index);
  EXPECT_EQ(left.memory.scale, right.memory.scale);
  EXPECT_EQ(left.memory.displacement, right.memory.displacement);
  EXPECT_EQ(left.memory.size, right.memory.size);
  EXPECT_EQ(left.memory.writeback, right.memory.writeback);
  EXPECT_EQ(left.memory.post_index, right.memory.post_index);
  EXPECT_EQ(left.memory.segment, right.memory.segment);
  EXPECT_EQ(left.size, right.size);
  EXPECT_EQ(left.shift, right.shift);
  EXPECT_EQ(left.extend, right.extend);
}

void expect_instruction_equal(const donkey::Instruction& left, const donkey::Instruction& right) {
  EXPECT_EQ(left.address, right.address);
  EXPECT_EQ(left.length, right.length);
  EXPECT_EQ(left.bytes, right.bytes);
  EXPECT_EQ(left.mnemonic, right.mnemonic);
  EXPECT_EQ(left.operands, right.operands);
  EXPECT_EQ(left.classification, right.classification);
  EXPECT_EQ(left.direct_target, right.direct_target);
  EXPECT_EQ(left.data_references, right.data_references);
  ASSERT_EQ(left.structured_operands.size(), right.structured_operands.size());
  for (std::size_t i = 0; i < left.structured_operands.size(); ++i) {
    expect_operand_equal(left.structured_operands[i], right.structured_operands[i]);
  }
}

void expect_function_equal(const donkey::Function& left, const donkey::Function& right) {
  EXPECT_EQ(left.id.value(), right.id.value()) << "function at " << std::hex << left.address;
  EXPECT_EQ(left.name, right.name) << "function at " << std::hex << left.address;
  EXPECT_EQ(left.address, right.address);
  EXPECT_EQ(left.end_address, right.end_address);
  EXPECT_EQ(left.block_count, right.block_count);
  EXPECT_EQ(left.has_extent, right.has_extent);
  EXPECT_EQ(left.exported, right.exported);
  EXPECT_EQ(left.from_symbol, right.from_symbol);
  EXPECT_EQ(left.from_unwind, right.from_unwind);
  EXPECT_EQ(left.from_function_starts, right.from_function_starts);
  EXPECT_EQ(left.from_init_fini, right.from_init_fini);
  EXPECT_EQ(left.from_gap, right.from_gap);
  EXPECT_EQ(left.from_data_pointer, right.from_data_pointer);
  EXPECT_EQ(left.data_pointer_evidence, right.data_pointer_evidence);
  EXPECT_EQ(left.from_tail_call, right.from_tail_call);
  EXPECT_EQ(left.tail_call_site, right.tail_call_site);
  EXPECT_EQ(left.estimated, right.estimated);
  EXPECT_EQ(left.import_name, right.import_name);
  EXPECT_EQ(left.stub_target, right.stub_target);
  EXPECT_EQ(left.import_slot, right.import_slot);
  EXPECT_EQ(left.thunk, right.thunk);
  EXPECT_EQ(left.thunk_target, right.thunk_target);
  EXPECT_EQ(left.no_return, right.no_return);
  EXPECT_EQ(left.no_return_reason, right.no_return_reason);
}

void expect_diagnostics_equal(const std::vector<donkey::Diagnostic>& left,
                              const std::vector<donkey::Diagnostic>& right) {
  ASSERT_EQ(left.size(), right.size());
  for (std::size_t i = 0; i < left.size(); ++i) {
    EXPECT_EQ(left[i].status, right[i].status);
    EXPECT_EQ(left[i].code, right[i].code);
    EXPECT_EQ(left[i].message, right[i].message);
    EXPECT_EQ(left[i].offset, right[i].offset);
  }
}

/// The whole contract: incremental == full, field for field.
void expect_analysis_equal(const donkey::AnalysisResult& left,
                           const donkey::AnalysisResult& right) {
  EXPECT_EQ(left.architecture, right.architecture);
  EXPECT_EQ(left.partial, right.partial);
  expect_diagnostics_equal(left.diagnostics, right.diagnostics);

  ASSERT_EQ(left.instructions.size(), right.instructions.size());
  for (std::size_t i = 0; i < left.instructions.size(); ++i) {
    expect_instruction_equal(left.instructions[i], right.instructions[i]);
  }

  ASSERT_EQ(left.functions.size(), right.functions.size());
  for (std::size_t i = 0; i < left.functions.size(); ++i) {
    expect_function_equal(left.functions[i], right.functions[i]);
  }
  ASSERT_EQ(left.cfg.functions.size(), right.cfg.functions.size());
  for (std::size_t i = 0; i < left.cfg.functions.size(); ++i) {
    expect_function_equal(left.cfg.functions[i], right.cfg.functions[i]);
  }

  ASSERT_EQ(left.cfg.blocks.size(), right.cfg.blocks.size());
  for (std::size_t i = 0; i < left.cfg.blocks.size(); ++i) {
    EXPECT_EQ(left.cfg.blocks[i].id.value(), right.cfg.blocks[i].id.value());
    EXPECT_EQ(left.cfg.blocks[i].function.value(), right.cfg.blocks[i].function.value());
    EXPECT_EQ(left.cfg.blocks[i].address, right.cfg.blocks[i].address);
    EXPECT_EQ(left.cfg.blocks[i].end_address, right.cfg.blocks[i].end_address);
    EXPECT_EQ(left.cfg.blocks[i].first_instruction, right.cfg.blocks[i].first_instruction);
    EXPECT_EQ(left.cfg.blocks[i].instruction_count, right.cfg.blocks[i].instruction_count);
  }
  ASSERT_EQ(left.cfg.edges.size(), right.cfg.edges.size());
  for (std::size_t i = 0; i < left.cfg.edges.size(); ++i) {
    EXPECT_EQ(left.cfg.edges[i].from, right.cfg.edges[i].from);
    EXPECT_EQ(left.cfg.edges[i].to, right.cfg.edges[i].to);
    EXPECT_EQ(left.cfg.edges[i].kind, right.cfg.edges[i].kind);
  }
  EXPECT_EQ(left.cfg.partial, right.cfg.partial);
  expect_diagnostics_equal(left.cfg.diagnostics, right.cfg.diagnostics);
  ASSERT_EQ(left.cfg.indirect_calls.size(), right.cfg.indirect_calls.size());
  for (std::size_t i = 0; i < left.cfg.indirect_calls.size(); ++i) {
    EXPECT_EQ(left.cfg.indirect_calls[i].site, right.cfg.indirect_calls[i].site);
    EXPECT_EQ(left.cfg.indirect_calls[i].state, right.cfg.indirect_calls[i].state);
    EXPECT_EQ(left.cfg.indirect_calls[i].targets, right.cfg.indirect_calls[i].targets);
  }
  ASSERT_EQ(left.cfg.jump_tables.size(), right.cfg.jump_tables.size());
  for (std::size_t i = 0; i < left.cfg.jump_tables.size(); ++i) {
    const auto& a = left.cfg.jump_tables[i];
    const auto& b = right.cfg.jump_tables[i];
    EXPECT_EQ(a.jump_address, b.jump_address);
    EXPECT_EQ(a.check_address, b.check_address);
    EXPECT_EQ(a.default_target, b.default_target);
    expect_operand_equal(a.selector, b.selector);
    EXPECT_EQ(a.targets, b.targets);
    EXPECT_EQ(a.table_address, b.table_address);
    EXPECT_EQ(a.entry_size, b.entry_size);
  }

  ASSERT_EQ(left.call_graph.edges.size(), right.call_graph.edges.size());
  for (std::size_t i = 0; i < left.call_graph.edges.size(); ++i) {
    EXPECT_EQ(left.call_graph.edges[i].caller, right.call_graph.edges[i].caller);
    EXPECT_EQ(left.call_graph.edges[i].callee, right.call_graph.edges[i].callee);
    EXPECT_EQ(left.call_graph.edges[i].site, right.call_graph.edges[i].site);
  }
  ASSERT_EQ(left.call_graph.unresolved.size(), right.call_graph.unresolved.size());
  for (std::size_t i = 0; i < left.call_graph.unresolved.size(); ++i) {
    EXPECT_EQ(left.call_graph.unresolved[i].caller, right.call_graph.unresolved[i].caller);
    EXPECT_EQ(left.call_graph.unresolved[i].site, right.call_graph.unresolved[i].site);
  }
  EXPECT_EQ(left.call_graph.orphan_sites, right.call_graph.orphan_sites);

  ASSERT_EQ(left.xrefs.size(), right.xrefs.size());
  for (std::size_t i = 0; i < left.xrefs.size(); ++i) {
    EXPECT_EQ(left.xrefs[i].from, right.xrefs[i].from);
    EXPECT_EQ(left.xrefs[i].to, right.xrefs[i].to);
    EXPECT_EQ(left.xrefs[i].kind, right.xrefs[i].kind);
  }

  ASSERT_EQ(left.strings.size(), right.strings.size());
  for (std::size_t i = 0; i < left.strings.size(); ++i) {
    EXPECT_EQ(left.strings[i].file_offset, right.strings[i].file_offset);
    EXPECT_EQ(left.strings[i].address, right.strings[i].address);
    EXPECT_EQ(left.strings[i].mapped, right.strings[i].mapped);
    EXPECT_EQ(left.strings[i].text, right.strings[i].text);
    EXPECT_EQ(left.strings[i].encoding, right.strings[i].encoding);
  }

  EXPECT_EQ(left.import_slots, right.import_slots);
  EXPECT_EQ(left.no_return, right.no_return);
  ASSERT_EQ(left.c_library_imports.size(), right.c_library_imports.size());
  for (const auto& [address, bound] : left.c_library_imports) {
    const auto found = right.c_library_imports.find(address);
    ASSERT_NE(found, right.c_library_imports.end());
    EXPECT_EQ(bound.name, found->second.name);
    EXPECT_EQ(bound.provenance, found->second.provenance);
  }
}

donkey::IncrementalAnalysis incremental_or_die(const donkey::BinaryImage& image,
                                               const std::vector<std::byte>& data,
                                               const donkey::AnalysisResult& previous,
                                               const donkey::AnalysisOptions& previous_options,
                                               const donkey::AnalysisOptions& new_options) {
  auto incremental =
      donkey::analyze_incremental(image, data, previous, previous_options, new_options);
  EXPECT_TRUE(incremental.has_value()) << "incremental fell back to a full analysis";
  if (incremental.has_value()) {
    EXPECT_TRUE(incremental->has_value()) << incremental->diagnostic().message;
  }
  if (!incremental.has_value() || !incremental->has_value()) {
    return {};
  }
  return std::move(incremental->value());
}

void expect_matches_full(const donkey::BinaryImage& image, const std::vector<std::byte>& data,
                         const donkey::AnalysisResult& previous,
                         const donkey::AnalysisOptions& previous_options,
                         const donkey::AnalysisOptions& new_options,
                         donkey::IncrementalAnalysis* captured = nullptr) {
  const donkey::AnalysisResult full = analyze_or_die(image, data, new_options);
  donkey::IncrementalAnalysis incremental =
      incremental_or_die(image, data, previous, previous_options, new_options);
  expect_analysis_equal(full, incremental.result);
  if (captured != nullptr) {
    *captured = std::move(incremental);
  }
}

}  // namespace

TEST(Incremental, DefinedCodeStartMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  donkey::AnalysisOptions options;
  options.user_code_starts.push_back(0x1020);
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 1u);
}

TEST(Incremental, DefinedInteriorStartMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  // 0x1005 is the `mov eax, 1` inside the entry function's fall-through path: the entry
  // function's walk stops there once it is a start, so it is a dependent, not just a new seed.
  donkey::AnalysisOptions options;
  options.user_function_starts.push_back(0x1005);
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, RemovedFunctionStartMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  donkey::AnalysisOptions options;
  options.removed_function_starts.push_back(0x1010);
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, DataRangeOverFunctionMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1010, 0, 9});
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, DataRangeOneByteMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  // One byte of `mov ebx, 2`: decoding resumes at 0x1011, misaligned, and resyncs later.
  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1010, 1, 1});
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, DataRangeUndoneMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  donkey::AnalysisOptions previous_options;
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x1010, 0, 9});
  const auto previous = clean_previous(image, data, previous_options);

  expect_matches_full(image, data, previous, previous_options, {});
}

TEST(Incremental, NoEditMatchesFull) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);
  expect_matches_full(image, data, previous, previous_options, previous_options);
}

TEST(Incremental, OneFunctionOfManyIsReanalysed) {
  auto data = layout();
  const auto image = text_image(data);
  donkey::AnalysisOptions previous_options;
  for (std::uint64_t at = 0x1020; at <= 0x1070; at += 0x10) {
    previous_options.user_code_starts.push_back(at);
  }
  const auto previous = clean_previous(image, data, previous_options);
  ASSERT_GE(previous.functions.size(), 8u);

  donkey::AnalysisOptions options = previous_options;
  // The `ret` byte of the 0x1040 filler (its fifth byte is the last of `mov eax, imm`):
  // the function stays a seed, only its tail changes.
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1045, 0, 1});
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 1u);
  EXPECT_LT(captured.stats.functions_reanalysed, previous.functions.size());
}

TEST(Incremental, NewDataPointerStartMatchesFull) {
  // 0x1000 entry: call H; ret
  // 0x1010 H: mov eax, 1; jmp C; ret at 0x1020
  // 0x1040 C: push rbp; pop rbp; ret
  // `.data` at 0x2000 (file 0x1000) holds a pointer to C. The jump covers C in the
  // previous result, so the pointer names a covered address and is no start. Declaring
  // the jump data leaves C uncovered: the full analysis seeds it from the data pointer,
  // and the incremental one must find the same seed.
  std::vector<std::byte> data(0x1010, std::byte{0x90});
  put(data, 0x00, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3});
  put(data, 0x10, {0xb8, 0x01, 0x00, 0x00, 0x00});
  put(data, 0x15, {0xe9, 0x26, 0x00, 0x00, 0x00});
  put(data, 0x20, {0xc3});
  put(data, 0x40, {0x55, 0x5d, 0xc3});
  // An ordinary instruction right before C: C is not laid out like a start, so the jump to it
  // does not seed it as a tail-call target (G24-T2), and the pointer test keeps its premise.
  put(data, 0x3b, {0xb8, 0x01, 0x00, 0x00, 0x00});
  for (std::size_t b = 0; b < 8; ++b) {
    data[0x1000 + b] = static_cast<std::byte>((std::uint64_t{0x1040} >> (8 * b)) & 0xffU);
  }
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.entry_point = 0x1000;
  image.file_size = data.size();
  donkey::Section text;
  text.name = ".text";
  text.address = 0x1000;
  text.file_offset = 0;
  text.file_size = 0x1000;
  text.virtual_size = 0x1000;
  text.executable = true;
  text.readable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  donkey::Section pointers;
  pointers.name = ".data";
  pointers.address = 0x2000;
  pointers.file_offset = 0x1000;
  pointers.file_size = 0x10;
  pointers.virtual_size = 0x10;
  pointers.readable = true;
  pointers.has_file_data = true;
  image.sections.push_back(pointers);

  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);
  ASSERT_FALSE(has_function_at(previous, 0x1040))
      << "the pointer must name a covered address in the previous result";

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1015, 0, 5});
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_function_at(full, 0x1040));
  ASSERT_TRUE(std::any_of(full.functions.begin(), full.functions.end(),
                          [](const donkey::Function& function) {
                            return function.from_data_pointer && function.address == 0x1040;
                          }))
      << "the fixture must produce the data pointer start in a full analysis";
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
}

TEST(Incremental, NewTailCallStartMatchesFull) {
  // 0x1000 entry: jmp J (0x1010). The bytes before J are non-padding code, so J does not read
  // as a function start and the jump stays a branch. Declaring them data leaves no decoded
  // instruction running into J: the full analysis seeds J as a tail-call target, and the
  // incremental one must find the same seed.
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0xe9, 0x0b, 0x00, 0x00, 0x00});
  for (std::size_t at = 0x05; at < 0x10; ++at) {
    data[at] = std::byte{0x50};  // push rax: an ordinary instruction, not padding
  }
  put(data, 0x10, {0x55, 0x5d, 0xc3});  // push rbp; pop rbp; ret
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);
  ASSERT_FALSE(has_function_at(previous, 0x1010))
      << "the layout must not start a function in the previous result";

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1005, 0, 11});
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(std::any_of(full.functions.begin(), full.functions.end(),
                          [](const donkey::Function& function) {
                            return function.from_tail_call && function.address == 0x1010;
                          }))
      << "the fixture must produce the tail-call start in a full analysis";
  expect_matches_full(image, data, previous, previous_options, options);
}

// A tail-call start that a previous removal kept out (G24-T2) is found when the removal is
// cleared, and a function that calls it through a constant register (which resolves only to a
// function start) gets its call edge: the incremental result must match the full one.
TEST(Incremental, ClearedRemovalOfATailTargetResolvesAnIndirectCallElsewhere) {
  // 0x1000 entry: call 0x1020; jmp 0x1010 (the tail jump, padding before 0x1010).
  // 0x1010: ret.  0x1020: mov rax, 0x1010; call rax; ret.
  std::vector<std::byte> data(0x30, std::byte{0xcc});
  put(data, 0x00, {0xe8, 0x1b, 0x00, 0x00, 0x00, 0xe9, 0x06, 0x00, 0x00, 0x00});
  put(data, 0x10, {0xc3});
  put(data, 0x20, {0x48, 0xc7, 0xc0, 0x10, 0x10, 0x00, 0x00, 0xff, 0xd0, 0xc3});
  const auto image = text_image(data);
  donkey::AnalysisOptions previous_options;
  previous_options.removed_function_starts.push_back(0x1010);
  const auto previous = clean_previous(image, data, previous_options);
  ASSERT_FALSE(has_function_at(previous, 0x1010))
      << "the removal must keep the tail target out of the previous result";

  const donkey::AnalysisOptions options;
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_function_at(full, 0x1010))
      << "the fixture must seed the tail target once the removal is cleared";
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, PreviousTailCallNoEditMatchesFull) {
  // 0x1000 entry: jmp J (0x1010), with padding before J, so the previous result carries J as a
  // tail-call target. With no edit, the owner must be re-walked without J as a boundary (the
  // full pass's pre-tail graph follows the jump), and J found again.
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0xe9, 0x0b, 0x00, 0x00, 0x00});
  put(data, 0x10, {0x55, 0x5d, 0xc3});
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = analyze_or_die(image, data, previous_options);
  ASSERT_TRUE(std::any_of(previous.functions.begin(), previous.functions.end(),
                          [](const donkey::Function& function) {
                            return function.from_tail_call && function.address == 0x1010;
                          }));
  expect_matches_full(image, data, previous, previous_options, previous_options);
}

TEST(Incremental, RemovedTailCallStartMatchesFull) {
  // Previous: the bytes before J (0x1010) are declared data, so nothing decoded runs into J and
  // it is a tail-call target. The edit decodes them again (a mov ends at J), so the full pass
  // drops the seed; the incremental one must drop it too.
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0xe9, 0x0b, 0x00, 0x00, 0x00});
  put(data, 0x0b, {0xb8, 0x01, 0x00, 0x00, 0x00});  // mov eax, 1: 0x100b to 0x1010
  put(data, 0x10, {0x55, 0x5d, 0xc3});
  const auto image = text_image(data);
  donkey::AnalysisOptions previous_options;
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x100b, 0, 5});
  const auto previous = analyze_or_die(image, data, previous_options);
  ASSERT_TRUE(std::any_of(previous.functions.begin(), previous.functions.end(),
                          [](const donkey::Function& function) {
                            return function.from_tail_call && function.address == 0x1010;
                          }));

  donkey::AnalysisOptions options;  // the data range undone
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_FALSE(std::any_of(full.functions.begin(), full.functions.end(),
                           [](const donkey::Function& function) {
                             return function.from_tail_call && function.address == 0x1010;
                           }));
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, NewGapStartMatchesFull) {
  // 0x1000 entry: call H; ret
  // 0x1010 H: mov eax, 1; jmp C; nop padding; ret; nop padding
  // 0x1040 C: push rbp; pop rbp; ret
  // C is covered by H's jump (and named by it), so the previous result has no gap start.
  // Declaring the jump data removes both: C is uncovered, untargeted, and laid out like a
  // start after the padding that follows the ret at 0x1020, so the full analysis finds it
  // as a gap start and the incremental one must too.
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xc3});
  put(data, 0x10, {0xb8, 0x01, 0x00, 0x00, 0x00});
  put(data, 0x15, {0xe9, 0x26, 0x00, 0x00, 0x00});
  put(data, 0x20, {0xc3});
  put(data, 0x40, {0x55, 0x5d, 0xc3});
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1015, 0, 5});
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(std::any_of(full.functions.begin(), full.functions.end(),
                          [](const donkey::Function& function) {
                            return function.from_gap && function.address == 0x1040;
                          }))
      << "the fixture must produce the gap start in a full analysis";
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 2u);
}

TEST(Incremental, PartialPreviousFallsBack) {
  auto data = layout();
  const auto image = text_image(data);
  donkey::AnalysisOptions previous_options;
  previous_options.max_instructions = 3;
  const auto previous = analyze_or_die(image, data, previous_options);
  ASSERT_TRUE(previous.partial);

  donkey::AnalysisOptions options = previous_options;
  options.user_code_starts.push_back(0x1020);
  auto incremental = donkey::analyze_incremental(image, data, previous, previous_options, options);
  EXPECT_FALSE(incremental.has_value());
}

TEST(Incremental, PreviousGapNoEditMatchesFull) {
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010)) << "the fixture previous result must carry the gap";

  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, previous_options, &captured);
  // The surviving gap function's previous slice is carried, not re-walked; the entry slice
  // is carried too, so nothing is re-walked.
  EXPECT_EQ(captured.stats.functions_reanalysed, 0u);
}

TEST(Incremental, PreviousGapInvalidatedByDataRangeMatchesFull) {
  // Declaring the gap function's bytes data removes the gap function itself, so the full
  // result has no gap start and the incremental one must drop it too.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1010, 0, 3});
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_FALSE(std::any_of(full.functions.begin(), full.functions.end(),
                           [](const donkey::Function& function) { return function.from_gap; }))
      << "the fixture edit must remove every gap start in a full analysis";
  ASSERT_FALSE(has_function_at(full, 0x1010));
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, PreviousGapCoveredByNewStartMatchesFull) {
  // A start at 0x1003 (the padding after the entry's ret) walks through the old gap
  // address in the full pass's first graph, so the gap is covered and disappears; the
  // incremental pre-gap graph must cover it the same way.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options;
  options.user_function_starts.push_back(0x1003);
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_function_at(full, 0x1003));
  ASSERT_FALSE(has_function_at(full, 0x1010)) << "0x1010 must not be a seed in a full analysis";
  ASSERT_FALSE(std::any_of(full.functions.begin(), full.functions.end(),
                           [](const donkey::Function& function) { return function.from_gap; }));
  expect_matches_full(image, data, previous, previous_options, options);
}

TEST(Incremental, PreviousGapTurnedUserStartMatchesFull) {
  // Defining the old gap address as a code start makes it a collected seed: its record
  // provenance (from_gap) changes, so its slice must be re-walked for the CFG entry to
  // match the full pass field for field.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options;
  options.user_code_starts.push_back(0x1010);
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_function_at(full, 0x1010));
  for (const donkey::Function& function : full.functions) {
    if (function.address == 0x1010) {
      EXPECT_FALSE(function.from_gap);
    }
  }
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  // The old gap address is re-walked as a collected seed, and its jump to 0x1030 is a tail-call
  // target (G24-T2), so 0x1030 is re-walked too.
  EXPECT_EQ(captured.stats.functions_reanalysed, 2u);
}

TEST(Incremental, PreviousGapTargetBecomesStartMatchesFull) {
  // In the previous result the gap function's jump reaches 0x1030, so its slice includes
  // that code. Defining a start at 0x1030 makes the jump a tail call out of the gap
  // function in the full pass; the gap slice must be refreshed, not carried.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options;
  options.user_code_starts.push_back(0x1030);
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_gap_at(full, 0x1010));
  ASSERT_TRUE(has_function_at(full, 0x1030));
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 2u);
}

TEST(Incremental, PreviousGapSurvivesUnrelatedEditIsCarried) {
  // Removing an unrelated function's start (the nop-slide filler at 0x1040, a user code
  // start in the previous options) touches no instruction, seed boundary, edge or table
  // target of the gap function at 0x1010, so its previous slice is carried: no function
  // is re-walked at all, and the gap start survives with its provenance.
  auto data = gap_layout();
  const auto image = text_image(data);
  donkey::AnalysisOptions previous_options;
  previous_options.user_code_starts.push_back(0x1040);
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));
  ASSERT_TRUE(has_function_at(previous, 0x1040));

  const donkey::AnalysisOptions options;
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_FALSE(has_function_at(full, 0x1040));
  ASSERT_TRUE(has_gap_at(full, 0x1010));
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 0u);
  EXPECT_EQ(captured.stats.instructions_decoded_again, 0u);
}

TEST(Incremental, PreviousGapInstructionChangeIsRewalked) {
  // Declaring the first byte of the gap function's jump-target block (0x1030, `push rbx`)
  // data changes an instruction inside its slice, so the slice cannot be carried: the
  // gap start itself survives (its straight run still ends in the jump at 0x1011), but
  // it is re-walked, and it is the only function re-walked.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1030, 0, 1});
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_gap_at(full, 0x1010)) << "the fixture edit must keep the gap start";
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 1u);
}

TEST(Incremental, PreviousGapTurnedCollectedStartIsRewalked) {
  // Defining the old gap address as a user function start makes it a collected seed: the
  // gap scan no longer claims it, its record provenance changes (from_gap cleared in both
  // the function list and the CFG entry), and its slice is re-walked under the collected
  // record — the only function re-walked.
  auto data = gap_layout();
  const auto image = text_image(data);
  // Tail-call starts are off: this test is about the gap record, and a tail-call seed would
  // re-walk its own owner too (covered by the G24-T2 incremental tests).
  donkey::AnalysisOptions previous_options;
  previous_options.tail_call_function_starts = false;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options = previous_options;
  options.user_function_starts.push_back(0x1010);
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_function_at(full, 0x1010));
  for (const donkey::Function& function : full.functions) {
    if (function.address == 0x1010) {
      EXPECT_FALSE(function.from_gap);
    }
  }
  for (const donkey::Function& function : full.cfg.functions) {
    if (function.address == 0x1010) {
      EXPECT_FALSE(function.from_gap);
    }
  }
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 1u);
  for (const donkey::Function& function : captured.result.functions) {
    if (function.address == 0x1010) {
      EXPECT_FALSE(function.from_gap);
    }
  }
  for (const donkey::Function& function : captured.result.cfg.functions) {
    if (function.address == 0x1010) {
      EXPECT_FALSE(function.from_gap);
    }
  }
}

TEST(Incremental, PreviousGapRemovedByStartListIsDropped) {
  // Listing the old gap address among the removed starts invalidates it in a full pass
  // (the gap scan erases it), so the incremental result drops the function entirely.
  // Nothing is re-walked to do so: the entry slice is carried and the gap slice is
  // simply absent from the final records.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));

  donkey::AnalysisOptions options;
  options.removed_function_starts.push_back(0x1010);
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_FALSE(has_function_at(full, 0x1010));
  ASSERT_FALSE(std::any_of(full.functions.begin(), full.functions.end(),
                           [](const donkey::Function& function) { return function.from_gap; }));
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 0u);
  EXPECT_FALSE(has_function_at(captured.result, 0x1010));
}

TEST(Incremental, PreviousGapCarriedSliceSurvivesUndo) {
  // Declaring one padding byte (0x1020, between the gap function and its jump target) data is
  // an unrelated edit: no slice owns that byte, and the gap's instructions, boundaries and
  // targets are unchanged, so the gap slice is carried (0 re-walks). The byte's nop leaves
  // the decoded stream, so every later instruction index moves down by one, including the
  // jump target's block at 0x1030: the carried block indices must be remapped. Undoing the data
  // range restores the byte, the indices move back, and the gap slice is carried again (0
  // re-walks), ending field for field at the original full analysis.
  auto data = gap_layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));
  const auto block_index = [](const donkey::AnalysisResult& result, std::uint64_t address) {
    for (const donkey::BasicBlock& block : result.cfg.blocks) {
      if (block.address == address) {
        return static_cast<std::int64_t>(block.first_instruction);
      }
    }
    return std::int64_t{-1};
  };
  const std::int64_t original_index = block_index(previous, 0x1030);
  ASSERT_GE(original_index, 0);

  donkey::AnalysisOptions edited_options;
  edited_options.user_data_ranges.push_back(donkey::UserDataRange{0x1020, 0, 1});
  donkey::IncrementalAnalysis edited;
  expect_matches_full(image, data, previous, previous_options, edited_options, &edited);
  EXPECT_EQ(edited.stats.functions_reanalysed, 0u);
  ASSERT_TRUE(has_gap_at(edited.result, 0x1010));
  EXPECT_EQ(block_index(edited.result, 0x1030), original_index - 1)
      << "the carried block's instruction index must follow the shifted stream";

  donkey::IncrementalAnalysis restored;
  expect_matches_full(image, data, edited.result, edited_options, previous_options, &restored);
  EXPECT_EQ(restored.stats.functions_reanalysed, 0u);
  EXPECT_TRUE(has_gap_at(restored.result, 0x1010));
  EXPECT_EQ(block_index(restored.result, 0x1030), original_index);
}

TEST(Incremental, AddedFunctionStartRevisitsACarriedIndirectCallRecord) {
  // The gap function at 0x1010 is `push rbp; mov eax, 0x1040; call rax; ret`, and 0x1040 is
  // code that no seed names (`mov eax, 1; ret` does not open like a function, so it is not a
  // gap start either). The join drops the target 0x1040 because it is not a function start,
  // leaving an empty record. Adding 0x1040 as a function start changes no instruction, yet a
  // full analysis now resolves the call: the stored record cannot say what it discarded, so
  // the slice must be re-walked.
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0x55, 0x5d, 0xc3});
  put(data, 0x10, {0x55, 0xb8, 0x40, 0x10, 0x00, 0x00, 0xff, 0xd0, 0xc3});
  put(data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = analyze_or_die(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));
  ASSERT_FALSE(has_function_at(previous, 0x1040));

  donkey::AnalysisOptions options;
  options.user_function_starts.push_back(0x1040);
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_TRUE(has_function_at(captured.result, 0x1040));
}

TEST(Incremental, NewNoReturnSlotTargetRevisitsACarriedCallThroughIt) {
  // 32-bit x86: the gap function at 0x1010 is `push ebp; call dword ptr [0x1040]; ret`, and
  // 0x1040 is a self-jump no seed names. The call has no Call edge, but its one data
  // reference is the slot address 0x1040. Adding 0x1040 as a function start changes no
  // instruction; the new function never returns, so a full analysis stops the walk after the
  // call and marks the gap function no-return. The carried slice must be re-walked to match.
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0x55, 0x5d, 0xc3});
  put(data, 0x10, {0x55, 0xff, 0x15, 0x40, 0x10, 0x00, 0x00, 0xc3});
  put(data, 0x40, {0xeb, 0xfe});
  auto image = text_image(data);
  image.architecture = donkey::Architecture::X86;
  image.bits = 32;
  const donkey::AnalysisOptions previous_options;
  const auto previous = analyze_or_die(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));
  ASSERT_FALSE(has_function_at(previous, 0x1040));

  donkey::AnalysisOptions options;
  options.user_function_starts.push_back(0x1040);
  donkey::IncrementalAnalysis captured;
  expect_matches_full(image, data, previous, previous_options, options, &captured);
  EXPECT_TRUE(has_function_at(captured.result, 0x1040));
}

TEST(Incremental, JumpTableUnrelatedEditMatchesFull) {
  // The dispatch slice and its `.rodata` jump table are untouched by removing the second
  // filler's start, so the table record is carried with the slice.
  const RodataDispatch fixture = rodata_dispatch();
  donkey::AnalysisOptions previous_options;
  previous_options.user_code_starts = {0x1040, 0x1050};
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);
  ASSERT_EQ(previous.cfg.jump_tables.front().targets, (std::vector<std::uint64_t>{0x1013, 0x1019}));

  donkey::AnalysisOptions options;
  options.user_code_starts = {0x1040};
  options.removed_function_starts = {0x1050};
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  donkey::IncrementalAnalysis captured;
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options, &captured);
  EXPECT_EQ(captured.stats.functions_reanalysed, 0u);
}

TEST(Incremental, JumpTableTargetMadeDataMatchesFull) {
  // Declaring the second case's bytes data removes its instruction, so the table is
  // unproven in a full pass (one entry lands on no instruction) and the dispatch falls
  // back to an unresolved indirect jump. The re-walked dispatch slice must drop the
  // carried table record.
  const RodataDispatch fixture = rodata_dispatch();
  donkey::AnalysisOptions previous_options;
  previous_options.user_code_starts = {0x1040, 0x1050};
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);

  donkey::AnalysisOptions options = previous_options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1019, 0, 6});
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_TRUE(full.cfg.jump_tables.empty())
      << "the fixture edit must make the table unproven in a full analysis";
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, JumpTableRecoveredByUndoMatchesFull) {
  // The reverse: the previous result has no table (the second case is data), undoing the
  // data range recovers it, and the re-walked dispatch slice must capture the new record.
  const RodataDispatch fixture = rodata_dispatch();
  donkey::AnalysisOptions previous_options;
  previous_options.user_code_starts = {0x1040, 0x1050};
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x1019, 0, 6});
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_TRUE(previous.cfg.jump_tables.empty());

  donkey::AnalysisOptions options;
  options.user_code_starts = {0x1040, 0x1050};
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, JumpTableCaseBecomesStartMatchesFull) {
  // Defining a start at a case target makes the target a seed of its own while the
  // dispatch walk still reaches it through the table (shared instructions between the
  // two slices); the table record must survive the dispatch re-walk.
  const RodataDispatch fixture = rodata_dispatch();
  donkey::AnalysisOptions previous_options;
  previous_options.user_code_starts = {0x1040, 0x1050};
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);

  donkey::AnalysisOptions options = previous_options;
  options.user_code_starts.push_back(0x1019);
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_TRUE(has_function_at(full, 0x1019));
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, IndirectCallTableRecoveredByUndoMatchesFull) {
  // A call through a bounded table (no JumpTable record): with the second target's bytes
  // data, the previous call's record is incomplete and resolves no edge. Undoing the data
  // range adds an instruction no previous block or edge names, so the caller must still be
  // re-walked.
  std::vector<std::byte> data(0x1020, std::byte{0x90});
  put(data, 0x00, {0x83, 0xff, 0x03});                          // cmp edi, 3
  put(data, 0x03, {0x77, 0x3b});                                // ja 0x1040
  put(data, 0x05, {0x48, 0x8d, 0x05, 0xf4, 0x0f, 0x00, 0x00});  // lea rax, [rip+0xff4]
  put(data, 0x0c, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  put(data, 0x0f, {0xc3});                                      // ret
  put(data, 0x20, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // 0x1020
  put(data, 0x30, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // 0x1030
  put(data, 0x40, {0x31, 0xc0, 0xc3});                          // 0x1040
  const std::uint64_t entries[] = {0x1020, 0x1030, 0x1040, 0x1040};
  for (std::size_t i = 0; i < 4; ++i) {
    for (std::size_t b = 0; b < 8; ++b) {
      data[0x1000 + i * 8 + b] = static_cast<std::byte>((entries[i] >> (8 * b)) & 0xffU);
    }
  }
  donkey::BinaryImage image = rodata_table_image(0x60, 0x20);
  // The table's entries are function starts (G21-T6-S2): a target must be a function.
  for (const std::uint64_t address : {0x1020, 0x1030, 0x1040}) {
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(address);
    symbol.address = address;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  donkey::AnalysisOptions previous_options;
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x1030, 0, 6});
  const auto previous = clean_previous(image, data, previous_options);
  const donkey::IndirectCallTargets* previous_record = previous.cfg.indirect_call_at(0x100c);
  ASSERT_NE(previous_record, nullptr);
  EXPECT_EQ(previous_record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(previous_record->complete());
  EXPECT_EQ(previous_record->targets, (std::vector<std::uint64_t>{0x1020, 0x1040}));

  const donkey::AnalysisResult full = analyze_or_die(image, data, {});
  std::vector<std::uint64_t> full_targets;
  for (const donkey::CfgEdge& edge : full.cfg.edges) {
    if (edge.from == 0x100c && edge.kind == donkey::CfgEdgeKind::Call) {
      full_targets.push_back(edge.to);
    }
  }
  ASSERT_EQ(full_targets, (std::vector<std::uint64_t>{0x1020, 0x1030, 0x1040}))
      << "the fixture must resolve every indirect-call entry in a full analysis";
  expect_matches_full(image, data, previous, previous_options, {});
}

// Defining the constant a `call rax` uses as a function start changes the record's proof
// even though no previous edge or instruction names the new start: the caller's slice must
// be re-walked, not carried.
TEST(Incremental, NewSeedForAConstantCallTargetMatchesFull) {
  std::vector<std::byte> data(0x50, std::byte{0x90});
  put(data, 0x00, {0xb8, 0x40, 0x10, 0x00, 0x00});        // mov eax, 0x1040
  put(data, 0x05, {0xff, 0xd0});                          // call rax
  put(data, 0x07, {0xc3});                                // ret
  put(data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});  // 0x1040, not a start yet
  const donkey::BinaryImage image = text_image(data);
  donkey::AnalysisOptions previous_options;
  previous_options.gap_function_starts = false;
  previous_options.data_pointer_function_starts = false;
  const auto previous = clean_previous(image, data, previous_options);
  const donkey::IndirectCallTargets* previous_record = previous.cfg.indirect_call_at(0x1005);
  ASSERT_NE(previous_record, nullptr);
  EXPECT_FALSE(previous_record->complete());

  donkey::AnalysisOptions options = previous_options;
  options.user_function_starts.push_back(0x1040);
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  const donkey::IndirectCallTargets* full_record = full.cfg.indirect_call_at(0x1005);
  ASSERT_NE(full_record, nullptr);
  ASSERT_EQ(full_record->state, donkey::IndirectCallTargets::State::Single);
  expect_matches_full(image, data, previous, previous_options, options);
}

// Undoing a data range restores a jump in a second function into the first function's
// indirect call, with a different constant: the site becomes shared, which the slice
// assembly cannot carry, so the incremental pass falls back to a full analysis.
TEST(Incremental, ACallBecomingSharedByAFreshWalkFallsBack) {
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0x48, 0x8d, 0x05, 0x39, 0x00, 0x00, 0x00});  // lea rax, X (0x1040)
  put(data, 0x07, {0xe9, 0x24, 0x00, 0x00, 0x00});              // jmp 0x1030
  put(data, 0x10, {0x48, 0x8d, 0x05, 0x39, 0x00, 0x00, 0x00});  // lea rax, Y (0x1050)
  put(data, 0x17, {0xe9, 0x14, 0x00, 0x00, 0x00});              // jmp 0x1030 (data, previously)
  put(data, 0x1c, {0xc3});                                      // ret
  put(data, 0x30, {0xff, 0xd0, 0xc3});                          // 0x1030: call rax; ret
  put(data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // X
  put(data, 0x50, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // Y
  donkey::BinaryImage image = text_image(data);
  for (const std::uint64_t address : {0x1040, 0x1050}) {
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(address);
    symbol.address = address;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  donkey::AnalysisOptions previous_options;
  previous_options.user_function_starts = {0x1010};
  previous_options.gap_function_starts = false;
  previous_options.data_pointer_function_starts = false;
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x1017, 0, 5});
  const auto previous = clean_previous(image, data, previous_options);

  donkey::AnalysisOptions options = previous_options;
  options.user_data_ranges.clear();
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  const donkey::IndirectCallTargets* full_record = full.cfg.indirect_call_at(0x1030);
  ASSERT_NE(full_record, nullptr);
  ASSERT_EQ(full_record->state, donkey::IndirectCallTargets::State::Joined)
      << "the fixture must join both constants in a full analysis";

  auto incremental = donkey::analyze_incremental(image, data, previous, previous_options, options);
  EXPECT_FALSE(incremental.has_value())
      << "a site shared by fresh and retained slices must fall back";
}

// Records assembled from slices in seed order need not be in site order (the entry
// function jumps to a high call, a later seed calls low): the assembled graph sorts them.
TEST(Incremental, AssembledIndirectCallsAreSortedBySite) {
  std::vector<std::byte> data(0x90, std::byte{0x90});
  put(data, 0x00, {0xe9, 0x7b, 0x00, 0x00, 0x00});              // jmp 0x1080
  put(data, 0x10, {0x48, 0x8d, 0x05, 0x29, 0x00, 0x00, 0x00});  // lea rax, X (0x1040)
  put(data, 0x17, {0xff, 0xd0, 0xc3});                          // call rax; ret
  put(data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // X
  put(data, 0x50, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // Y
  put(data, 0x80, {0x48, 0x8d, 0x05, 0xc9, 0xff, 0xff, 0xff});  // lea rax, Y (0x1050)
  put(data, 0x87, {0xff, 0xd0, 0xc3});                          // call rax; ret
  donkey::BinaryImage image = text_image(data);
  for (const std::uint64_t address : {0x1040, 0x1050}) {
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(address);
    symbol.address = address;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  donkey::AnalysisOptions options;
  options.user_function_starts = {0x1010};
  options.gap_function_starts = false;
  options.data_pointer_function_starts = false;
  options.tail_call_function_starts = false;  // the entry's jmp would otherwise seed 0x1080
  const auto previous = clean_previous(image, data, options);

  donkey::IncrementalAnalysis incremental =
      incremental_or_die(image, data, previous, options, options);
  std::vector<std::uint64_t> sites;
  for (const donkey::IndirectCallTargets& record : incremental.result.cfg.indirect_calls) {
    sites.push_back(record.site);
  }
  EXPECT_EQ(sites, (std::vector<std::uint64_t>{0x1017, 0x1087}));
}

TEST(Incremental, GapDispatchWithJumpTableMatchesFull) {
  // The dispatch itself is a gap start (past the entry's ret, opening with push, targeted
  // by nothing): its slice carries both the gap provenance and the jump table, and an
  // unrelated edit must reproduce both after the gap re-walk.
  std::vector<std::byte> data(0x1010, std::byte{0x90});
  put(data, 0x00, {0x55, 0x5d, 0xc3});                          // entry: push rbp; pop rbp; ret
  put(data, 0x10, {0x55});                                      // 0x1010: push rbp
  put(data, 0x11, {0x83, 0xff, 0x01});                          // cmp edi, 1
  put(data, 0x14, {0x77, 0x1a});                                // ja 0x1030
  put(data, 0x16, {0x48, 0x8d, 0x15, 0xe3, 0x0f, 0x00, 0x00});  // lea rdx, [rip+0xfe3]
  put(data, 0x1d, {0xff, 0x24, 0xfa});                          // jmp [rdx+rdi*8]
  put(data, 0x20, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // 0x1020 case 0
  put(data, 0x26, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // 0x1026 case 1
  put(data, 0x30, {0x31, 0xc0, 0xc3});                          // 0x1030 default
  put(data, 0x40, {0xb8, 0x05, 0x00, 0x00, 0x00, 0xc3});        // 0x1040 filler
  const std::uint64_t entries[] = {0x1020, 0x1026};
  for (std::size_t i = 0; i < 2; ++i) {
    for (std::size_t b = 0; b < 8; ++b) {
      data[0x1000 + i * 8 + b] = static_cast<std::byte>((entries[i] >> (8 * b)) & 0xffU);
    }
  }
  const donkey::BinaryImage image = rodata_table_image(0x60);
  donkey::AnalysisOptions previous_options;
  previous_options.user_code_starts = {0x1040};
  const auto previous = gap_previous(image, data, previous_options);
  ASSERT_TRUE(has_gap_at(previous, 0x1010));
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);
  ASSERT_EQ(previous.cfg.jump_tables.front().targets, (std::vector<std::uint64_t>{0x1020, 0x1026}));

  donkey::AnalysisOptions options;
  options.removed_function_starts = {0x1040};
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  ASSERT_TRUE(has_gap_at(full, 0x1010));
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(image, data, previous, previous_options, options);
}

/// An x86-64 two-case switch whose two 8-byte table entries sit in `.text` at 0x1080,
/// between the dispatch (0x1000-0x100e) and the filler at 0x1090: a full pass excludes the
/// entries as data and decodes again without them, so the previous stream has a hole there.
/// Cases at 0x1055 and 0x10b0, default at 0x1070.
struct InTextDispatch {
  donkey::BinaryImage image;
  std::vector<std::byte> data;
};

InTextDispatch in_text_dispatch() {
  InTextDispatch out;
  out.data.assign(0x100, std::byte{0x90});
  put(out.data, 0x00, {0x83, 0xff, 0x01});                          // cmp edi, 1
  put(out.data, 0x03, {0x77, 0x6b});                                // ja 0x1070
  put(out.data, 0x05, {0x48, 0x8d, 0x15, 0x74, 0x00, 0x00, 0x00});  // lea rdx, [rip+0x74]
  put(out.data, 0x0c, {0xff, 0x24, 0xfa});                          // jmp [rdx+rdi*8]
  put(out.data, 0x55, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // 0x1055: mov eax, 1; ret
  put(out.data, 0x70, {0x31, 0xc0, 0xc3});                          // 0x1070: xor eax, eax; ret
  for (std::size_t i = 0; i < 2; ++i) {
    const std::uint64_t entry = i == 0 ? 0x1055 : 0x10b0;
    for (std::size_t b = 0; b < 8; ++b) {
      out.data[0x80 + i * 8 + b] = static_cast<std::byte>((entry >> (8 * b)) & 0xffU);
    }
  }
  put(out.data, 0x90, {0x55, 0x48, 0x89, 0xe5, 0xb8, 0x07, 0x00, 0x00, 0x00, 0x5d, 0xc3});
  put(out.data, 0xb0, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});  // 0x10b0: mov eax, 2; ret
  out.image = text_image(out.data);
  return out;
}

void expect_no_instruction_in(const donkey::AnalysisResult& result, std::uint64_t start,
                              std::uint64_t end) {
  for (const donkey::Instruction& instruction : result.instructions) {
    ASSERT_TRUE(instruction.address >= end || instruction.address + instruction.length <= start)
        << "expected no instruction at " << std::hex << instruction.address << " inside [" << start
        << ", " << end << ")";
  }
}

TEST(Incremental, PreviousJumpTableInTextMatchesFull) {
  // A table whose bytes sit in `.text` after its function. A full pass excludes those bytes
  // and decodes again without them, leaving a hole in the instruction stream. The slice now
  // replays that iteration: it decodes the hole again, the dispatch's walk recaptures the
  // table, and its bytes are excluded and decoded again. The edit (a start at the filler
  // right after the table) is unrelated to the table.
  const InTextDispatch fixture = in_text_dispatch();
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);
  ASSERT_EQ(previous.cfg.jump_tables.front().table_address, 0x1080u);
  expect_no_instruction_in(previous, 0x1080, 0x1090);

  donkey::AnalysisOptions options;
  options.user_code_starts.push_back(0x1090);
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  donkey::IncrementalAnalysis captured;
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options, &captured);
  EXPECT_GE(captured.stats.functions_reanalysed, 1u);
}

TEST(Incremental, InTextJumpTableUnrelatedEditMatchesFull) {
  // The table's bytes are untouched by a data range over nop padding: the dispatch is walked
  // again (its table's bytes are code again in the first round), the table is recaptured and
  // its bytes excluded again.
  const InTextDispatch fixture = in_text_dispatch();
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x20, 0, 4});
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, InTextJumpTableBytesMadeDataMatchesFull) {
  // The edit declares the table's own bytes data. They were a hole before and are user data
  // now, so nothing there is decoded; the table stays recovered (its entries name code).
  const InTextDispatch fixture = in_text_dispatch();
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);

  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1080, 0, 16});
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, InTextJumpTableRecoveredByUndoMatchesFull) {
  // The previous result has no table: the second case's bytes are data, so one entry names
  // no instruction. Undoing the range recovers it, in text, so its bytes are excluded and
  // decoded again after the re-walk that recovers it.
  const InTextDispatch fixture = in_text_dispatch();
  donkey::AnalysisOptions previous_options;
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x10b0, 0, 6});
  const auto previous = gap_previous(fixture.image, fixture.data, previous_options);
  ASSERT_TRUE(previous.cfg.jump_tables.empty());

  donkey::AnalysisOptions options;
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, InTextJumpTableUndoneMatchesFull) {
  // The previous result already excluded the table's bytes as data; undoing the range decodes
  // them again, so the dispatch is walked again, recaptures the table and excludes it again.
  const InTextDispatch fixture = in_text_dispatch();
  donkey::AnalysisOptions previous_options;
  previous_options.user_data_ranges.push_back(donkey::UserDataRange{0x1080, 0, 16});
  const auto previous = clean_previous(fixture.image, fixture.data, previous_options);
  ASSERT_EQ(previous.cfg.jump_tables.size(), 1u);

  donkey::AnalysisOptions options;
  const donkey::AnalysisResult full = analyze_or_die(fixture.image, fixture.data, options);
  ASSERT_EQ(full.cfg.jump_tables.size(), 1u);
  expect_matches_full(fixture.image, fixture.data, previous, previous_options, options);
}

TEST(Incremental, OptionChangeFallsBack) {
  auto data = layout();
  const auto image = text_image(data);
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(image, data, previous_options);

  donkey::AnalysisOptions options;
  options.gap_function_starts = false;
  auto incremental = donkey::analyze_incremental(image, data, previous, previous_options, options);
  EXPECT_FALSE(incremental.has_value());
}

TEST(Incremental, TinyElfDefinedCodeStartMatchesFull) {
  auto loaded = donkey::load_binary(fixture("tiny-elf-x86_64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const donkey::LoadedBinary binary = std::move(loaded.value());
  const std::vector<std::byte> file_bytes(binary.data.span().begin(), binary.data.span().end());
  const donkey::AnalysisOptions previous_options;
  const auto previous = clean_previous(binary.image, file_bytes, previous_options);

  donkey::AnalysisOptions options;
  options.user_code_starts.push_back(0x40010c);
  const donkey::AnalysisResult full = analyze_or_die(binary.image, file_bytes, options);
  auto incremental =
      donkey::analyze_incremental(binary.image, file_bytes, previous, previous_options, options);
  ASSERT_TRUE(incremental.has_value()) << "incremental fell back on the tiny ELF fixture";
  ASSERT_TRUE(incremental->has_value()) << incremental->diagnostic().message;
  expect_analysis_equal(full, incremental->value().result);
}

// An uncalled import stub found as a gap start is named by its import in the CFG's copy of the
// record too, not only in the function list (a review finding on #240).
TEST(Incremental, NewImportThunkGapStartIsNamedInTheCfgToo) {
  // A PE-shaped file: a header the exception-directory reader accepts (PE32+, no data
  // directories), then the code at file offset 0x200, mapped at 0x1000.
  std::vector<std::byte> data(0x400, std::byte{0xcc});
  put(data, 0x3c, {0x40, 0, 0, 0});
  put(data, 0x40, {'P', 'E', 0, 0});
  put(data, 0x58, {0x0b, 0x02});
  put(data, 0xc4, {0, 0, 0, 0});
  constexpr std::size_t kCode = 0x200;
  put(data, kCode, {0x55, 0x5d, 0xc3});
  const auto jump_through = [&](std::size_t at, std::uint64_t slot) {
    const auto rel = static_cast<std::uint32_t>(slot - (0x1000 + at + 6));
    put(data, kCode + at,
        {0xff, 0x25, rel & 0xffU, (rel >> 8) & 0xffU, (rel >> 16) & 0xffU, (rel >> 24) & 0xffU});
  };
  jump_through(0x08, 0x2000);
  jump_through(0x10, 0x2008);
  auto image = text_image(data);
  image.format = donkey::BinaryFormat::Pe;
  image.sections[0].file_offset = kCode;
  image.sections[0].file_size = 0x100;
  image.sections[0].virtual_size = 0x100;
  for (const auto& [name, slot] : {std::pair<const char*, std::uint64_t>{"Foo", 0x2000},
                                   std::pair<const char*, std::uint64_t>{"Bar", 0x2008}}) {
    donkey::Symbol symbol;
    symbol.name = name;
    symbol.address = slot;
    symbol.imported = true;
    image.symbols.push_back(symbol);
  }

  donkey::AnalysisOptions previous_options;
  previous_options.removed_function_starts = {0x1008, 0x1010};
  const auto previous = clean_previous(image, data, previous_options);
  const donkey::AnalysisOptions options;
  const donkey::AnalysisResult full = analyze_or_die(image, data, options);
  const auto named = std::find_if(full.cfg.functions.begin(), full.cfg.functions.end(),
                                  [](const donkey::Function& f) { return f.address == 0x1008; });
  ASSERT_NE(named, full.cfg.functions.end());
  EXPECT_EQ(named->import_name, "Foo");
  expect_matches_full(image, data, previous, previous_options, options);
}
