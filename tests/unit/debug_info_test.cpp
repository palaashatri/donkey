#include "donkey/binary/debug_info.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/binary/image.h"

namespace {

// The debuggee and the module are compiled with -g by the test suite. Apple
// toolchains keep DWARF out of the executable (in .o files or a .dSYM) and
// MSVC writes PDB, so there the fixture honestly has none.
#define LOAD_WITH_DWARF(var, path)                                                    \
  auto var##_loaded = donkey::load_binary(path);                                      \
  ASSERT_TRUE(var##_loaded.has_value()) << var##_loaded.diagnostic().message;         \
  auto var##_result =                                                                 \
      donkey::read_debug_info(var##_loaded.value().image, var##_loaded.value().data); \
  if (!var##_result && var##_result.diagnostic().code == "dwarf.not_present") {       \
    GTEST_SKIP() << "the toolchain put no DWARF in " << path;                         \
  }                                                                                   \
  ASSERT_TRUE(var##_result.has_value()) << var##_result.diagnostic().code;            \
  const donkey::DebugInfo& var = var##_result.value()

const donkey::DebugFunction* named(const donkey::DebugInfo& info, const std::string& name) {
  for (const auto& f : info.functions) {
    if (f.name == name) {
      return &f;
    }
  }
  return nullptr;
}

std::uint64_t symbol_address(const donkey::BinaryImage& image, const std::string& name) {
  for (const auto& symbol : image.symbols) {
    if (!symbol.imported && (symbol.name == name || symbol.name == "_" + name)) {
      return symbol.address;
    }
  }
  return 0;
}

TEST(DebugInfo, DebuggeeFunctionsVariablesAndTypesWithProvenance) {
  LOAD_WITH_DWARF(info, DONKEY_TEST_DEBUGGEE_PATH);
  EXPECT_FALSE(info.partial);
  EXPECT_GE(info.compile_units, 1U);
  EXPECT_GE(info.min_version, 2U);
  EXPECT_LE(info.max_version, 5U);
  EXPECT_FALSE(info.producers.empty());

  const auto* tick = named(info, "donkey_debuggee_tick");
  ASSERT_NE(tick, nullptr);
  EXPECT_EQ(tick->address, symbol_address(info_loaded.value().image, "donkey_debuggee_tick"))
      << "DWARF and the symbol table must agree on the address";
  EXPECT_GT(tick->size, 0U);
  EXPECT_EQ(info.prototype(*tick), "void donkey_debuggee_tick(void)");
  EXPECT_NE(tick->file.find("debuggee.c"), std::string::npos);
  EXPECT_GT(tick->line, 0U);
  EXPECT_EQ(tick->provenance.format, "DWARF");
  EXPECT_EQ(tick->provenance.label().rfind("DWARF ", 0), 0U);

  const auto* main_fn = named(info, "main");
  ASSERT_NE(main_fn, nullptr);
  EXPECT_EQ(info.prototype(*main_fn), "int main(int argc, char ** argv)");
  ASSERT_EQ(main_fn->parameters.size(), 2U);
  EXPECT_EQ(main_fn->parameters[0].name, "argc");

  const auto* run = named(info, "run_module");
  ASSERT_NE(run, nullptr);
  EXPECT_EQ(info.prototype(*run), "int run_module(const char * path)");

  EXPECT_EQ(info.function_containing(tick->address + 1), tick);
  EXPECT_EQ(info.function_at(tick->address), tick);
  EXPECT_EQ(info.function_at(tick->address + 1), nullptr);

  const auto counter =
      std::find_if(info.variables.begin(), info.variables.end(),
                   [](const auto& v) { return v.name == "donkey_debuggee_counter"; });
  ASSERT_NE(counter, info.variables.end());
  EXPECT_EQ(info.type_name(counter->type), "volatile int");
  EXPECT_EQ(counter->address, symbol_address(info_loaded.value().image, "donkey_debuggee_counter"));
  const auto function_pointer =
      std::find_if(info.variables.begin(), info.variables.end(),
                   [](const auto& v) { return v.name == "donkey_debuggee_module_function"; });
  ASSERT_NE(function_pointer, info.variables.end());
  EXPECT_EQ(info.type_name(function_pointer->type), "volatile uint64_t");
}

TEST(DebugInfo, SharedLibraryPrototype) {
  LOAD_WITH_DWARF(info, DONKEY_TEST_MODULE_PATH);
  const auto* answer = named(info, "donkey_module_answer");
  ASSERT_NE(answer, nullptr);
  EXPECT_EQ(info.prototype(*answer), "int donkey_module_answer(int value)");
}

#if defined(DONKEY_TEST_LOCALS_PATH)
// At -O0 with frame pointers, parameters and locals are DW_OP_fbreg slots. Their offsets are
// from the CFA, which is rbp + 16 in the standard prologue: the disassembly stores `first` at
// -0x14(%rbp), that is CFA - 36.
TEST(DebugInfo, StackSlotsGiveCfaOffsetsOfParametersAndLocals) {
#if defined(_WIN32) || !defined(__x86_64__)
  // The two -O0 layouts below are System V x86-64 frames (Linux and FreeBSD). Windows x64 frames
  // keep the register arguments in their home area, and AArch64 frames put the locals elsewhere;
  // neither is checked by this test yet.
  GTEST_SKIP() << "the -O0 frame layouts checked here are System V x86-64 frames";
#endif
  LOAD_WITH_DWARF(info, DONKEY_TEST_LOCALS_PATH);
  const auto* sum = named(info, "donkey_locals_sum");
  ASSERT_NE(sum, nullptr);
  ASSERT_EQ(sum->stack_slots.size(), 4U);
  const auto slot = [&](const std::string& name) {
    return std::find_if(sum->stack_slots.begin(), sum->stack_slots.end(),
                        [&](const auto& s) { return s.name == name; });
  };
  const auto first = slot("first");
  const auto second = slot("second");
  const auto total = slot("total");
  const auto scaled = slot("scaled");
  ASSERT_NE(first, sum->stack_slots.end());
  ASSERT_NE(second, sum->stack_slots.end());
  ASSERT_NE(total, sum->stack_slots.end());
  ASSERT_NE(scaled, sum->stack_slots.end());
  // The two layouts the compilers emit at -O0, each checked against the disassembly. GCC
  // puts the frame base at the CFA (`first` is stored at -0x14(%rbp), which is CFA - 36).
  // Clang puts it at rbp (`first` is stored at -0x4(%rbp), which is CFA - 20). The reader
  // reports the CFA offset in either case, so exactly one of the two sets must match.
  const bool gcc_layout = first->cfa_offset == -36 && second->cfa_offset == -40 &&
                          total->cfa_offset == -24 && scaled->cfa_offset == -20;
  const bool clang_layout = first->cfa_offset == -20 && second->cfa_offset == -24 &&
                            total->cfa_offset == -28 && scaled->cfa_offset == -32;
  EXPECT_TRUE(gcc_layout || clang_layout)
      << "first " << first->cfa_offset << ", second " << second->cfa_offset << ", total "
      << total->cfa_offset << ", scaled " << scaled->cfa_offset;
  EXPECT_TRUE(first->is_parameter);
  EXPECT_TRUE(second->is_parameter);
  EXPECT_FALSE(total->is_parameter);
  EXPECT_FALSE(scaled->is_parameter);
}
#endif

TEST(DebugInfo, ImagesWithoutDebugInformationSaySo) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64");
  ASSERT_TRUE(loaded.has_value());
  auto info = donkey::read_debug_info(loaded.value().image, loaded.value().data);
  ASSERT_FALSE(info.has_value());
  EXPECT_EQ(info.diagnostic().code, "dwarf.not_present");
  EXPECT_EQ(info.diagnostic().status, donkey::Status::Unsupported);
}

// Malformed DWARF never crashes or reads out of bounds: truncations and
// byte mutations of the real debug sections either parse (possibly
// partially, with diagnostics) or fail with a code, deterministically.
TEST(DebugInfo, MalformedSectionsAreBoundedAndDeterministic) {
  auto loaded = donkey::load_binary(DONKEY_TEST_DEBUGGEE_PATH);
  ASSERT_TRUE(loaded.has_value());
  const donkey::BinaryImage& image = loaded.value().image;
  std::vector<const donkey::Section*> debug_sections;
  for (const auto& section : image.sections) {
    if (section.name == ".debug_info" || section.name == ".debug_abbrev" ||
        section.name == ".debug_str" || section.name == ".debug_line" ||
        section.name == ".debug_str_offsets" || section.name == ".debug_addr" ||
        section.name == ".debug_line_str") {
      debug_sections.push_back(&section);
    }
  }
  if (debug_sections.empty()) {
    GTEST_SKIP() << "no DWARF sections in this build of the debuggee";
  }
  const std::vector<std::byte> original(loaded.value().data.begin(), loaded.value().data.end());
  std::uint64_t state = 0x9E3779B97F4A7C15ULL;
  auto next = [&]() {
    state ^= state << 13U;
    state ^= state >> 7U;
    state ^= state << 17U;
    return state;
  };
  for (int iteration = 0; iteration < 3000; ++iteration) {
    std::vector<std::byte> bytes = original;
    const donkey::Section* section = debug_sections[next() % debug_sections.size()];
    if (section->file_size == 0) {
      continue;
    }
    const int edits = 1 + static_cast<int>(next() % 4);
    for (int e = 0; e < edits; ++e) {
      const std::size_t at =
          static_cast<std::size_t>(section->file_offset + next() % section->file_size);
      bytes[at] = static_cast<std::byte>(next() & 0xFFU);
    }
    donkey::BinaryImage mutated_image = image;
    if (iteration % 7 == 0) {
      // Also shrink a section: its tail now looks truncated.
      for (auto& s : mutated_image.sections) {
        if (s.name == section->name) {
          s.file_size = next() % (s.file_size + 1);
        }
      }
    }
    auto first = donkey::read_debug_info(mutated_image, bytes);
    auto second = donkey::read_debug_info(mutated_image, bytes);
    ASSERT_EQ(first.has_value(), second.has_value()) << "iteration " << iteration;
    if (first) {
      EXPECT_EQ(first.value().functions.size(), second.value().functions.size());
      for (const auto& f : first.value().functions) {
        (void)first.value().prototype(f);
      }
      for (const auto& [offset, type] : first.value().types) {
        (void)first.value().type_name(offset);
      }
    } else {
      EXPECT_FALSE(first.diagnostic().code.empty());
    }
  }
}

// A function whose code is described by DW_AT_ranges (GCC's hot/cold
// split at -O2) is either read or reported: the result is never Complete
// with the function silently missing.
TEST(DebugInfo, FunctionsGivenByRangesAreReadOrReportedPartial) {
#if !defined(DONKEY_RANGES_FIXTURE_PATH)
  GTEST_SKIP() << "the ranges fixture is not built with this compiler";
#else
  auto loaded = donkey::load_binary(DONKEY_RANGES_FIXTURE_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto info = donkey::read_debug_info(loaded.value().image, loaded.value().data);
  if (!info && info.diagnostic().code == "dwarf.not_present") {
    // macOS keeps DWARF in a .dSYM bundle, which is not read.
    GTEST_SKIP() << "no DWARF in the fixture binary on this platform";
  }
  ASSERT_TRUE(info.has_value()) << info.diagnostic().message;
  bool split_read = false;
  std::uint64_t split_addr = 0;
  std::uint64_t split_size = 0;
  for (const auto& f : info.value().functions) {
    if (f.name == "donkey_ranges_split") {
      split_read = true;
      split_addr = f.address;
      split_size = f.size;
    }
  }
  EXPECT_TRUE(split_read) << "donkey_ranges_split was not read from DW_AT_ranges";
  EXPECT_NE(split_addr, 0U);
  EXPECT_GT(split_size, 0U);
#endif
}

namespace {

void dbg_push_u8(std::vector<std::byte>& out, std::uint8_t v) {
  out.push_back(static_cast<std::byte>(v));
}

void dbg_push_u16(std::vector<std::byte>& out, std::uint16_t v) {
  dbg_push_u8(out, static_cast<std::uint8_t>(v & 0xFFU));
  dbg_push_u8(out, static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
}

void dbg_push_u32(std::vector<std::byte>& out, std::uint32_t v) {
  for (int i = 0; i < 4; ++i) {
    dbg_push_u8(out, static_cast<std::uint8_t>((v >> (i * 8)) & 0xFFU));
  }
}

void dbg_push_u64(std::vector<std::byte>& out, std::uint64_t v) {
  for (int i = 0; i < 8; ++i) {
    dbg_push_u8(out, static_cast<std::uint8_t>((v >> (i * 8)) & 0xFFU));
  }
}

void dbg_push_uleb(std::vector<std::byte>& out, std::uint64_t v) {
  do {
    std::uint8_t b = static_cast<std::uint8_t>(v & 0x7FU);
    v >>= 7U;
    if (v != 0) b |= 0x80U;
    dbg_push_u8(out, b);
  } while (v != 0);
}

void dbg_push_cstr(std::vector<std::byte>& out, const char* s) {
  for (; *s != '\0'; ++s) {
    dbg_push_u8(out, static_cast<std::uint8_t>(*s));
  }
  dbg_push_u8(out, 0);
}

donkey::BinaryImage make_dwarf_image(
    std::vector<std::byte>& file,
    const std::vector<std::pair<const char*, std::vector<std::byte>>>& sections) {
  donkey::BinaryImage image;
  image.path = "<synthetic dwarf ranges>";
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.endian = donkey::Endian::Little;
  std::uint32_t next_id = 1;
  for (const auto& [name, bytes] : sections) {
    donkey::Section sec;
    sec.id = donkey::SectionId{next_id++};
    sec.name = name;
    sec.file_offset = file.size();
    sec.file_size = bytes.size();
    sec.virtual_size = bytes.size();
    sec.has_file_data = true;
    file.insert(file.end(), bytes.begin(), bytes.end());
    image.sections.push_back(std::move(sec));
  }
  image.file_size = file.size();
  return image;
}

}  // namespace

// An eleventh ULEB128 byte is past any 64-bit value, even when it adds no bits.
TEST(DebugInfo, RefusesAUlebLongerThanSixtyFourBits) {
  std::vector<std::byte> abbrev;
  dbg_push_uleb(abbrev, 1);
  dbg_push_uleb(abbrev, 0x2e);  // DW_TAG_subprogram
  dbg_push_u8(abbrev, 0);
  dbg_push_uleb(abbrev, 0x03);
  dbg_push_uleb(abbrev, 0x08);  // DW_AT_name, DW_FORM_string
  dbg_push_uleb(abbrev, 0x11);
  dbg_push_uleb(abbrev, 0x01);  // DW_AT_low_pc, DW_FORM_addr
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  const auto read_with_code = [&](const std::vector<int>& code) {
    std::vector<std::byte> body;
    dbg_push_u16(body, 4);  // DWARF 4
    dbg_push_u32(body, 0);  // abbrev offset
    dbg_push_u8(body, 8);   // addr size
    for (const int byte : code) {
      dbg_push_u8(body, static_cast<std::uint8_t>(byte));
    }
    dbg_push_cstr(body, "named");
    dbg_push_u64(body, 0x1000);
    std::vector<std::byte> info;
    dbg_push_u32(info, static_cast<std::uint32_t>(body.size()));
    info.insert(info.end(), body.begin(), body.end());
    std::vector<std::byte> file;
    const auto image = make_dwarf_image(file, {{".debug_info", info}, {".debug_abbrev", abbrev}});
    const auto res = donkey::read_debug_info(image, file);
    return res.has_value() ? res.value().functions.size() : std::size_t{0};
  };
  EXPECT_EQ(read_with_code({0x81, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00}), 1U);
  EXPECT_EQ(read_with_code({0x81, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00}), 0U);
}

TEST(DebugInfo, ReadsDwarf4DebugRangesWithBaseSelectionAndSkipsEmpty) {
  // abbrev: 1 = DW_TAG_compile_unit (children, DW_AT_low_pc addr),
  //         2 = DW_TAG_subprogram (no children, DW_AT_name string, DW_AT_ranges sec_offset).
  std::vector<std::byte> abbrev;
  dbg_push_uleb(abbrev, 1);
  dbg_push_uleb(abbrev, 0x11);
  dbg_push_u8(abbrev, 1);
  dbg_push_uleb(abbrev, 0x11);
  dbg_push_uleb(abbrev, 0x01);  // DW_AT_low_pc, DW_FORM_addr
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 2);
  dbg_push_uleb(abbrev, 0x2e);
  dbg_push_u8(abbrev, 0);
  dbg_push_uleb(abbrev, 0x03);
  dbg_push_uleb(abbrev, 0x08);  // DW_AT_name, DW_FORM_string
  dbg_push_uleb(abbrev, 0x55);
  dbg_push_uleb(abbrev, 0x17);  // DW_AT_ranges, DW_FORM_sec_offset
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);

  // .debug_ranges: base-select 0x4000, range [0x10, 0x30), empty [0x40, 0x40), range [0x100,
  // 0x118), end.
  std::vector<std::byte> ranges;
  dbg_push_u64(ranges, ~std::uint64_t{0});
  dbg_push_u64(ranges, 0x4000);
  dbg_push_u64(ranges, 0x10);
  dbg_push_u64(ranges, 0x30);
  dbg_push_u64(ranges, 0x40);
  dbg_push_u64(ranges, 0x40);
  dbg_push_u64(ranges, 0x100);
  dbg_push_u64(ranges, 0x118);
  dbg_push_u64(ranges, 0);
  dbg_push_u64(ranges, 0);

  std::vector<std::byte> body;
  dbg_push_u16(body, 4);   // DWARF 4
  dbg_push_u32(body, 0);   // abbrev offset
  dbg_push_u8(body, 8);    // addr size
  dbg_push_uleb(body, 1);  // CU
  dbg_push_u64(body, 0x1000);
  dbg_push_uleb(body, 2);  // subprogram
  dbg_push_cstr(body, "split_v4");
  dbg_push_u32(body, 0);   // offset into .debug_ranges
  dbg_push_uleb(body, 0);  // end children

  std::vector<std::byte> info;
  dbg_push_u32(info, static_cast<std::uint32_t>(body.size()));
  info.insert(info.end(), body.begin(), body.end());

  std::vector<std::byte> file;
  const auto image = make_dwarf_image(
      file, {{".debug_info", info}, {".debug_abbrev", abbrev}, {".debug_ranges", ranges}});
  auto res = donkey::read_debug_info(image, file);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_FALSE(res.value().partial);
  ASSERT_EQ(res.value().functions.size(), 1U);
  const auto& fn = res.value().functions[0];
  EXPECT_EQ(fn.name, "split_v4");
  EXPECT_EQ(fn.address, 0x4010U);
  EXPECT_EQ(fn.size, 0x20U);
  ASSERT_EQ(fn.ranges.size(), 2U);
  EXPECT_EQ(fn.ranges[0].start, 0x4010U);
  EXPECT_EQ(fn.ranges[0].end, 0x4030U);
  EXPECT_EQ(fn.ranges[1].start, 0x4100U);
  EXPECT_EQ(fn.ranges[1].end, 0x4118U);
}

TEST(DebugInfo, ReadsDwarf5DebugRnglistsViaRnglistx) {
  // abbrev: 1 = CU (DW_AT_rnglists_base sec_offset),
  //         2 = subprogram (DW_AT_name string, DW_AT_ranges rnglistx).
  std::vector<std::byte> abbrev;
  dbg_push_uleb(abbrev, 1);
  dbg_push_uleb(abbrev, 0x11);
  dbg_push_u8(abbrev, 1);
  dbg_push_uleb(abbrev, 0x74);
  dbg_push_uleb(abbrev, 0x17);  // DW_AT_rnglists_base, DW_FORM_sec_offset
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 2);
  dbg_push_uleb(abbrev, 0x2e);
  dbg_push_u8(abbrev, 0);
  dbg_push_uleb(abbrev, 0x03);
  dbg_push_uleb(abbrev, 0x08);  // DW_AT_name, DW_FORM_string
  dbg_push_uleb(abbrev, 0x55);
  dbg_push_uleb(abbrev, 0x23);  // DW_AT_ranges, DW_FORM_rnglistx
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);

  // .debug_rnglists: 12-byte header, offset table [4], list: base_address + offset_pair +
  // start_length + end.
  std::vector<std::byte> list_bytes;
  dbg_push_u8(list_bytes, 0x05);  // DW_RLE_base_address
  dbg_push_u64(list_bytes, 0x5000);
  dbg_push_u8(list_bytes, 0x04);  // DW_RLE_offset_pair
  dbg_push_uleb(list_bytes, 0x10);
  dbg_push_uleb(list_bytes, 0x28);
  dbg_push_u8(list_bytes, 0x07);  // DW_RLE_start_length
  dbg_push_u64(list_bytes, 0x9000);
  dbg_push_uleb(list_bytes, 0x14);
  dbg_push_u8(list_bytes, 0x00);  // DW_RLE_end_of_list

  std::vector<std::byte> rnglists;
  dbg_push_u32(rnglists, static_cast<std::uint32_t>(8 + 4 + list_bytes.size()));
  dbg_push_u16(rnglists, 5);  // version
  dbg_push_u8(rnglists, 8);   // address_size
  dbg_push_u8(rnglists, 0);   // segment_selector_size
  dbg_push_u32(rnglists, 1);  // offset_entry_count
  dbg_push_u32(rnglists, 4);  // offset[0] relative to base (12) -> 16
  rnglists.insert(rnglists.end(), list_bytes.begin(), list_bytes.end());

  std::vector<std::byte> body;
  dbg_push_u16(body, 5);   // DWARF 5
  dbg_push_u8(body, 1);    // DW_UT_compile
  dbg_push_u8(body, 8);    // addr size
  dbg_push_u32(body, 0);   // abbrev offset
  dbg_push_uleb(body, 1);  // CU
  dbg_push_u32(body, 12);  // DW_AT_rnglists_base
  dbg_push_uleb(body, 2);  // subprogram
  dbg_push_cstr(body, "split_v5");
  dbg_push_uleb(body, 0);  // rnglistx index 0
  dbg_push_uleb(body, 0);  // end children

  std::vector<std::byte> info;
  dbg_push_u32(info, static_cast<std::uint32_t>(body.size()));
  info.insert(info.end(), body.begin(), body.end());

  std::vector<std::byte> file;
  const auto image = make_dwarf_image(
      file, {{".debug_info", info}, {".debug_abbrev", abbrev}, {".debug_rnglists", rnglists}});
  auto res = donkey::read_debug_info(image, file);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_FALSE(res.value().partial);
  ASSERT_EQ(res.value().functions.size(), 1U);
  const auto& fn = res.value().functions[0];
  EXPECT_EQ(fn.name, "split_v5");
  EXPECT_EQ(fn.address, 0x5010U);
  EXPECT_EQ(fn.size, 0x18U);
  ASSERT_EQ(fn.ranges.size(), 2U);
  EXPECT_EQ(fn.ranges[0].start, 0x5010U);
  EXPECT_EQ(fn.ranges[0].end, 0x5028U);
  EXPECT_EQ(fn.ranges[1].start, 0x9000U);
  EXPECT_EQ(fn.ranges[1].end, 0x9014U);

  donkey::DebugInfoOptions tight;
  tight.max_ranges = 1;
  auto bounded = donkey::read_debug_info(image, file, tight);
  ASSERT_TRUE(bounded.has_value());
  EXPECT_TRUE(bounded.value().partial);
  ASSERT_EQ(bounded.value().functions.size(), 1U);
  EXPECT_EQ(bounded.value().functions[0].address, 0x5010U);
  EXPECT_TRUE(bounded.value().functions[0].ranges.empty());

  // An index past the contribution's offset count is refused even with an explicit base.
  rnglists[8] = std::byte{0};
  std::vector<std::byte> none_file;
  const auto none = make_dwarf_image(
      none_file, {{".debug_info", info}, {".debug_abbrev", abbrev}, {".debug_rnglists", rnglists}});
  auto refused = donkey::read_debug_info(none, none_file);
  ASSERT_TRUE(refused.has_value());
  EXPECT_TRUE(refused.value().partial);
  EXPECT_TRUE(refused.value().functions.empty());

  // A contribution whose length does not cover the list, or leaves the section, is refused.
  rnglists[8] = std::byte{1};
  for (const unsigned length : {0U, 12U, 0xff0000U}) {
    for (unsigned i = 0; i < 4; ++i) {
      rnglists[i] = static_cast<std::byte>((length >> (8U * i)) & 0xffU);
    }
    std::vector<std::byte> short_file;
    const auto shortened = make_dwarf_image(
        short_file,
        {{".debug_info", info}, {".debug_abbrev", abbrev}, {".debug_rnglists", rnglists}});
    auto result = donkey::read_debug_info(shortened, short_file);
    ASSERT_TRUE(result.has_value()) << length;
    EXPECT_TRUE(result.value().partial) << length;
    EXPECT_TRUE(result.value().functions.empty()) << length;
  }
}

TEST(DebugInfo, MissingOrTruncatedRangesReportPartialDiagnostic) {
  std::vector<std::byte> abbrev;
  dbg_push_uleb(abbrev, 1);
  dbg_push_uleb(abbrev, 0x11);
  dbg_push_u8(abbrev, 1);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 2);
  dbg_push_uleb(abbrev, 0x2e);
  dbg_push_u8(abbrev, 0);
  dbg_push_uleb(abbrev, 0x03);
  dbg_push_uleb(abbrev, 0x08);
  dbg_push_uleb(abbrev, 0x55);
  dbg_push_uleb(abbrev, 0x17);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);
  dbg_push_uleb(abbrev, 0);

  std::vector<std::byte> body;
  dbg_push_u16(body, 4);
  dbg_push_u32(body, 0);
  dbg_push_u8(body, 8);
  dbg_push_uleb(body, 1);
  dbg_push_uleb(body, 2);
  dbg_push_cstr(body, "broken_ranges");
  dbg_push_u32(body, 0);
  dbg_push_uleb(body, 0);

  std::vector<std::byte> info;
  dbg_push_u32(info, static_cast<std::uint32_t>(body.size()));
  info.insert(info.end(), body.begin(), body.end());

  // Missing .debug_ranges and truncated .debug_ranges both report partial + diagnostic.
  for (const std::vector<std::byte>& ranges :
       {std::vector<std::byte>{}, std::vector<std::byte>(8, std::byte{1})}) {
    std::vector<std::byte> file;
    std::vector<std::pair<const char*, std::vector<std::byte>>> secs = {{".debug_info", info},
                                                                        {".debug_abbrev", abbrev}};
    if (!ranges.empty()) {
      secs.emplace_back(".debug_ranges", ranges);
    }
    const auto image = make_dwarf_image(file, secs);
    auto res = donkey::read_debug_info(image, file);
    ASSERT_TRUE(res.has_value());
    EXPECT_TRUE(res.value().partial);
    EXPECT_TRUE(res.value().functions.empty());
    bool found = false;
    for (const auto& d : res.value().diagnostics) {
      found = found || d.code == "dwarf.ranges_unsupported";
    }
    EXPECT_TRUE(found);
  }
}

TEST(DebugInfo, TypeRenderingIsBoundedOnCycles) {
  donkey::DebugInfo info;
  donkey::DebugType a;
  a.kind = donkey::DebugTypeKind::Pointer;
  a.target = 2;
  donkey::DebugType b;
  b.kind = donkey::DebugTypeKind::Const;
  b.target = 1;  // 1 -> 2 -> 1 ...
  info.types.emplace(1, a);
  info.types.emplace(2, b);
  EXPECT_NE(info.type_name(1).find("<type too deep>"), std::string::npos);
}

}  // namespace
