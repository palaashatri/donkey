// G25-T1: the Go pclntab reader and its seeding of analysis.
//
// The four layouts are hand-built byte tables in the style of eh_frame_test.cpp (the layouts
// are Go 1.2, 1.16, 1.18 and 1.20 from Go's runtime/symtab.go, reimplemented here from the
// format description). The current layout is also checked against real stripped Go binaries
// in tests/fixtures/go, whose `go tool nm` output on the unstripped builds is checked in as
// the oracle (PROVENANCE.md there); CI installs no Go toolchain, so nothing here calls one.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/gopclntab.h"
#include "donkey/binary/image.h"

namespace {

using donkey::Endian;

void put_u32(std::vector<std::byte>& out, std::size_t at, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    out[at + static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
  }
}

void put_word(std::vector<std::byte>& out, std::size_t at, std::uint64_t value, unsigned width) {
  for (unsigned i = 0; i < width; ++i) {
    out[at + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
  }
}

void put_bytes(std::vector<std::byte>& out, std::size_t at, const std::string& text) {
  for (std::size_t i = 0; i < text.size(); ++i) {
    out[at + i] = static_cast<std::byte>(static_cast<unsigned char>(text[i]));
  }
}

struct FuncSpec {
  std::uint64_t pc = 0;
  std::string name;
  bool bad_funcoff = false;
  bool bad_nameoff = false;
};

std::uint32_t magic_of(donkey::GoPcLnTabVersion version) {
  switch (version) {
    case donkey::GoPcLnTabVersion::Go12:
      return 0xfffffffbU;
    case donkey::GoPcLnTabVersion::Go116:
      return 0xfffffffaU;
    case donkey::GoPcLnTabVersion::Go118:
      return 0xfffffff0U;
    case donkey::GoPcLnTabVersion::Go120:
      return 0xfffffff1U;
    case donkey::GoPcLnTabVersion::Unknown:
      return 0;
  }
  return 0;
}

/// Builds a little-endian `.gopclntab` of one layout holding `funcs` in order, bounded by
/// the sentinel PC `end_pc`. Each `_func` record is padded to 16 bytes; only the entry and
/// nameoff fields the reader follows are written.
std::vector<std::byte> build_table(donkey::GoPcLnTabVersion version, unsigned pointer_size,
                                   std::uint64_t text_start, const std::vector<FuncSpec>& funcs,
                                   std::uint64_t end_pc) {
  const bool relative =
      version == donkey::GoPcLnTabVersion::Go118 || version == donkey::GoPcLnTabVersion::Go120;
  const unsigned field = relative ? 4U : pointer_size;
  const std::size_t header_words = version == donkey::GoPcLnTabVersion::Go12    ? 1
                                   : version == donkey::GoPcLnTabVersion::Go116 ? 7
                                                                                : 8;
  const std::size_t header_size = 8 + header_words * pointer_size;
  const std::size_t functab_bytes = (2 * funcs.size() + 1) * field;
  constexpr std::size_t kRecordBytes = 16;

  std::string names;
  std::vector<std::uint32_t> name_offsets;
  for (const FuncSpec& func : funcs) {
    name_offsets.push_back(static_cast<std::uint32_t>(names.size()));
    names += func.name;
    names.push_back('\0');
  }

  std::size_t functab_offset = 0;
  std::size_t records_offset = 0;
  std::size_t names_offset = 0;
  std::size_t funcdata_base = 0;
  if (version == donkey::GoPcLnTabVersion::Go12) {
    functab_offset = header_size;
    records_offset = functab_offset + functab_bytes;
    names_offset = records_offset + funcs.size() * kRecordBytes;
  } else {
    names_offset = header_size;
    std::size_t pcln_offset = names_offset + names.size();
    pcln_offset = (pcln_offset + 7) & ~std::size_t{7};
    functab_offset = pcln_offset;
    funcdata_base = pcln_offset;
    records_offset = pcln_offset + functab_bytes;
  }
  const std::size_t total = version == donkey::GoPcLnTabVersion::Go12
                                ? names_offset + names.size()
                                : records_offset + funcs.size() * kRecordBytes;

  std::vector<std::byte> out(total, std::byte{0});
  put_u32(out, 0, magic_of(version));
  out[6] = std::byte{1};  // quantum
  out[7] = static_cast<std::byte>(pointer_size);
  auto header_word = [&](std::size_t index, std::uint64_t value) {
    put_word(out, 8 + index * pointer_size, value, pointer_size);
  };
  header_word(0, funcs.size());
  if (version == donkey::GoPcLnTabVersion::Go116) {
    header_word(2, names_offset);
    header_word(3, names_offset);
    header_word(4, names_offset);
    header_word(5, names_offset);
    header_word(6, functab_offset);
  } else if (relative) {
    header_word(2, text_start);
    header_word(3, names_offset);
    header_word(4, names_offset);
    header_word(5, names_offset);
    header_word(6, names_offset);
    header_word(7, functab_offset);
  }

  auto entry_field = [&](std::uint64_t pc) { return relative ? pc - text_start : pc; };
  for (std::size_t i = 0; i < funcs.size(); ++i) {
    const std::size_t entry_at = functab_offset + i * 2 * field;
    put_word(out, entry_at, entry_field(funcs[i].pc), field);
    const std::uint64_t funcoff =
        funcs[i].bad_funcoff
            ? std::uint64_t{0xfffffff0U}
            : static_cast<std::uint64_t>(records_offset + i * kRecordBytes - funcdata_base);
    put_word(out, entry_at + field, funcoff, field);

    const std::size_t record_at = records_offset + i * kRecordBytes;
    put_word(out, record_at, entry_field(funcs[i].pc), relative ? 4U : pointer_size);
    const std::uint32_t nameoff =
        funcs[i].bad_nameoff ? 0x3fffffffU
                             : name_offsets[i] + (version == donkey::GoPcLnTabVersion::Go12
                                                      ? static_cast<std::uint32_t>(names_offset)
                                                      : 0U);
    put_u32(out, record_at + (relative ? 4 : pointer_size), nameoff);
  }
  put_word(out, functab_offset + funcs.size() * 2 * field, entry_field(end_pc), field);
  put_bytes(out, names_offset, names);
  return out;
}

std::vector<FuncSpec> two_funcs() {
  return {FuncSpec{0x401000, "main.foo"}, FuncSpec{0x401020, "main.bar"}};
}

void expect_two_funcs(const donkey::GoPcLnTabReadResult& result) {
  ASSERT_EQ(result.functions.size(), 2U);
  EXPECT_EQ(result.functions[0].start, 0x401000U);
  EXPECT_EQ(result.functions[0].size, 0x20U);
  EXPECT_EQ(result.functions[0].name, "main.foo");
  EXPECT_EQ(result.functions[1].start, 0x401020U);
  EXPECT_EQ(result.functions[1].size, 0x30U);
  EXPECT_EQ(result.functions[1].name, "main.bar");
  EXPECT_EQ(result.malformed, 0U);
  EXPECT_FALSE(result.truncated);
}

std::map<std::uint64_t, std::string> read_nm_list(const std::string& path) {
  std::ifstream in(path);
  std::map<std::uint64_t, std::string> out;
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream fields(line);
    std::string address;
    std::string type;
    std::string name;
    if (fields >> address >> type && std::getline(fields, name)) {
      // A name may contain spaces (`type:.eq.struct { runtime.gList; ... }`); the
      // separator after the type is the only whitespace not part of it.
      const std::size_t first = name.find_first_not_of(" \t");
      const std::size_t last = name.find_last_not_of(" \t\r");
      name = first == std::string::npos ? std::string() : name.substr(first, last - first + 1);
      if (!name.empty()) {
        out[std::stoull(address, nullptr, 16)] = name;
      }
    }
  }
  return out;
}

const donkey::GoFunction* go_function(const donkey::GoPcLnTabReadResult& result,
                                      std::uint64_t start) {
  for (const donkey::GoFunction& function : result.functions) {
    if (function.start == start) {
      return &function;
    }
  }
  return nullptr;
}

}  // namespace

TEST(GoPcLnTab, DispatchesTheFourLayouts) {
  for (const auto version : {donkey::GoPcLnTabVersion::Go12, donkey::GoPcLnTabVersion::Go116,
                             donkey::GoPcLnTabVersion::Go118, donkey::GoPcLnTabVersion::Go120}) {
    SCOPED_TRACE(donkey::go_pclntab_version_name(version));
    const auto table = build_table(version, 8, 0x401000, two_funcs(), 0x401050);
    auto result = donkey::read_gopclntab(table, 8, Endian::Little);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    EXPECT_EQ(result.value().version, version);
    expect_two_funcs(result.value());
  }
}

TEST(GoPcLnTab, DispatchesA32BitPointerSize) {
  const auto table =
      build_table(donkey::GoPcLnTabVersion::Go116, 4, 0x401000, two_funcs(), 0x401050);
  auto result = donkey::read_gopclntab(table, 4, Endian::Little);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().version, donkey::GoPcLnTabVersion::Go116);
  expect_two_funcs(result.value());
}

TEST(GoPcLnTab, UnknownVersionIsRefused) {
  auto table = build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x401000, two_funcs(), 0x401050);
  put_u32(table, 0, 0xdeadbeefU);
  auto result = donkey::read_gopclntab(table, 8, Endian::Little);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.status(), donkey::Status::Unsupported);
  EXPECT_EQ(result.diagnostic().code, "gopclntab.unknown_version");
}

TEST(GoPcLnTab, TruncatedTableIsRefused) {
  const auto table =
      build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x401000, two_funcs(), 0x401050);
  // A header cut short, and a header whose table offsets run past the section.
  for (const std::size_t cut : {std::size_t{10}, std::size_t{80}}) {
    const std::vector<std::byte> short_table(table.begin(),
                                             table.begin() + static_cast<std::ptrdiff_t>(cut));
    auto result = donkey::read_gopclntab(short_table, 8, Endian::Little);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.diagnostic().code, "gopclntab.truncated");
  }
}

TEST(GoPcLnTab, HeaderPointerSizeMismatchIsRefused) {
  const auto table =
      build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x401000, two_funcs(), 0x401050);
  auto result = donkey::read_gopclntab(table, 4, Endian::Little);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "gopclntab.bad_header");
}

TEST(GoPcLnTab, MalformedEntriesAreSkippedAndCounted) {
  const std::vector<FuncSpec> specs = {FuncSpec{0x401000, "main.foo"},
                                       FuncSpec{0x401020, "main.bad", true},
                                       FuncSpec{0x401040, "main.baz"}};
  for (const bool bad_nameoff : {false, true}) {
    std::vector<FuncSpec> variant = specs;
    variant[1] = FuncSpec{0x401020, "main.bad", false, bad_nameoff};
    if (!bad_nameoff) {
      variant[1].bad_funcoff = true;
    }
    const auto table = build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x401000, variant, 0x401080);
    auto result = donkey::read_gopclntab(table, 8, Endian::Little);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    EXPECT_EQ(result.value().malformed, 1U);
    ASSERT_EQ(result.value().functions.size(), 2U);
    EXPECT_EQ(result.value().functions[0].name, "main.foo");
    EXPECT_EQ(result.value().functions[0].size, 0x20U);
    EXPECT_EQ(result.value().functions[1].name, "main.baz");
    EXPECT_EQ(result.value().functions[1].start, 0x401040U);
    EXPECT_EQ(result.value().functions[1].size, 0x40U);
  }
}

TEST(GoPcLnTab, InvalidNameKeepsTheStartAndLosesTheName) {
  const std::vector<FuncSpec> specs = {FuncSpec{0x401000, std::string("main.bad\x01name")},
                                       FuncSpec{0x401020, "main.bar"}};
  const auto table = build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x401000, specs, 0x401050);
  auto result = donkey::read_gopclntab(table, 8, Endian::Little);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().malformed, 1U);
  ASSERT_EQ(result.value().functions.size(), 2U);
  EXPECT_TRUE(result.value().functions[0].name.empty());
  EXPECT_EQ(result.value().functions[0].start, 0x401000U);
  EXPECT_EQ(result.value().functions[1].name, "main.bar");
}

TEST(GoPcLnTab, AnImageWithoutATableYieldsNothing) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.bits = 64;
  auto result = donkey::read_gopclntab_of_image(image, {});
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().version, donkey::GoPcLnTabVersion::Unknown);
  EXPECT_TRUE(result.value().functions.empty());
}

TEST(GoPcLnTab, MachOSectionIsFoundByItsComponentAndPeYieldsNothing) {
  const auto table =
      build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x401000, two_funcs(), 0x401050);
  donkey::Section section;
  section.name = "__DATA_CONST,__gopclntab";
  section.file_offset = 0;
  section.file_size = table.size();
  section.has_file_data = true;

  donkey::BinaryImage macho;
  macho.format = donkey::BinaryFormat::MachO;
  macho.bits = 64;
  macho.sections.push_back(section);
  auto found = donkey::read_gopclntab_of_image(macho, table);
  ASSERT_TRUE(found.has_value()) << found.diagnostic().message;
  expect_two_funcs(found.value());

  donkey::BinaryImage pe;
  pe.format = donkey::BinaryFormat::Pe;
  pe.bits = 64;
  donkey::Section pe_section = section;
  pe_section.name = ".gopclntab";
  pe.sections.push_back(pe_section);
  auto skipped = donkey::read_gopclntab_of_image(pe, table);
  ASSERT_TRUE(skipped.has_value()) << skipped.diagnostic().message;
  EXPECT_TRUE(skipped.value().functions.empty());
}

namespace {

/// The stripped-fixture comparison: every `go tool nm` text symbol of the unstripped build
/// except the `runtime.etext` end marker is a table entry at the same address, every table
/// entry is one of those symbols, and names agree except for the spellings `nm` adds (a
/// leading underscore on Mach-O, a `.abi0` suffix on assembly wrappers, the `runtime.text`
/// symbol aliasing the first entry) and the one name containing a non-ASCII byte, which the
/// reader's printable-ASCII rule leaves unnamed.
void check_fixture(const char* binary, const char* nm_list) {
  const std::string binary_path = std::string(DONKEY_FIXTURE_DIR) + "/go/" + binary;
  const std::string nm_path = std::string(DONKEY_FIXTURE_DIR) + "/go/" + nm_list;
  auto loaded = donkey::load_binary(binary_path);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_gopclntab_of_image(loaded.value().image, loaded.value().data.span());
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_EQ(read.value().version, donkey::GoPcLnTabVersion::Go120);
  ASSERT_FALSE(read.value().functions.empty());

  const std::map<std::uint64_t, std::string> expected = read_nm_list(nm_path);
  ASSERT_FALSE(expected.empty());

  std::size_t missing = 0;
  std::size_t wrongly_named = 0;
  std::size_t unnamed = 0;
  for (const auto& [address, name] : expected) {
    if (name == "runtime.etext") {
      continue;
    }
    const donkey::GoFunction* function = go_function(read.value(), address);
    if (function == nullptr) {
      ++missing;
      continue;
    }
    if (function->name.empty()) {
      ++unnamed;
    } else if (function->name != name && name != function->name + ".abi0" &&
               name != "_" + function->name && name != "runtime.text") {
      ++wrongly_named;
      ADD_FAILURE() << "0x" << std::hex << address << " reader='" << function->name << "' nm='"
                    << name << "'";
    }
  }
  EXPECT_EQ(missing, 0U);
  EXPECT_EQ(wrongly_named, 0U);
  // Exactly one fixture function per binary has a non-ASCII byte in its pclntab name
  // (`type:.eq.runtime.untracedG` + U+00B7 + `4`); the reader keeps its start unnamed.
  EXPECT_EQ(unnamed, 1U);
  EXPECT_EQ(read.value().malformed, 1U);

  for (const donkey::GoFunction& function : read.value().functions) {
    EXPECT_EQ(expected.count(function.start), 1U) << "0x" << std::hex << function.start;
    EXPECT_NE(function.size, 0U);
  }

  for (const char* user_name : {"main.leaf", "main.helper", "main.add", "main.main"}) {
    bool found = false;
    for (const auto& [address, name] : expected) {
      if (name == user_name) {
        const donkey::GoFunction* function = go_function(read.value(), address);
        ASSERT_NE(function, nullptr) << user_name;
        EXPECT_EQ(function->name, user_name);
        found = true;
      }
    }
    EXPECT_TRUE(found) << user_name << " missing from the nm list";
  }
}

}  // namespace

TEST(GoPcLnTab, ReadsTheStrippedLinuxFixtureAgainstTheUnstrippedBuild) {
  check_fixture("go-linux-amd64-stripped", "nm-linux-amd64.txt");
}

TEST(GoPcLnTab, ReadsTheStrippedDarwinFixtureAgainstTheUnstrippedBuild) {
  check_fixture("go-darwin-arm64-stripped", "nm-darwin-arm64.txt");
}

namespace {

struct SyntheticImage {
  donkey::BinaryImage image;
  std::vector<std::byte> file;
};

/// A 0x60-byte x86-64 `.text` at 0x1000 (ret blocks at 0x1000 and 0x1010) followed by the
/// given `.gopclntab` recognizably after it. No symbols unless the caller adds one.
SyntheticImage synthetic_image(const std::vector<std::byte>& go_table) {
  SyntheticImage out;
  out.file.assign(0x60, std::byte{0xcc});
  out.file[0x00] = std::byte{0x55};
  out.file[0x01] = std::byte{0x5d};
  out.file[0x02] = std::byte{0xc3};
  out.file[0x10] = std::byte{0x55};
  out.file[0x11] = std::byte{0x5d};
  out.file[0x12] = std::byte{0xc3};
  const std::size_t go_offset = out.file.size();
  out.file.insert(out.file.end(), go_table.begin(), go_table.end());

  out.image.format = donkey::BinaryFormat::Elf;
  out.image.architecture = donkey::Architecture::X86_64;
  out.image.bits = 64;
  out.image.entry_point = 0x1000;
  out.image.file_size = out.file.size();

  donkey::Section text;
  text.name = ".text";
  text.address = 0x1000;
  text.file_offset = 0;
  text.file_size = 0x60;
  text.virtual_size = 0x60;
  text.executable = true;
  text.readable = true;
  out.image.sections.push_back(text);

  donkey::Section go;
  go.name = ".gopclntab";
  go.address = 0x1060;
  go.file_offset = go_offset;
  go.file_size = go_table.size();
  go.virtual_size = go_table.size();
  go.readable = true;
  out.image.sections.push_back(go);
  return out;
}

std::vector<std::byte> go_table_at_0x1000(const std::vector<FuncSpec>& specs,
                                          std::uint64_t end_pc) {
  return build_table(donkey::GoPcLnTabVersion::Go120, 8, 0x1000, specs, end_pc);
}

const donkey::Function* analysis_function(const donkey::AnalysisResult& result,
                                          std::uint64_t address) {
  for (const donkey::Function& function : result.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  return nullptr;
}

bool has_diagnostic(const donkey::AnalysisResult& result, const char* code) {
  for (const donkey::Diagnostic& diagnostic : result.diagnostics) {
    if (diagnostic.code == code) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(Analysis, GoTableSeedsAStrippedBinary) {
  SyntheticImage synthetic = synthetic_image(
      go_table_at_0x1000({FuncSpec{0x1000, "main.main"}, FuncSpec{0x1010, "main.helper"}}, 0x1030));
  auto analysis = donkey::analyze(synthetic.image, synthetic.file);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

  const donkey::Function* helper = analysis_function(analysis.value(), 0x1010);
  ASSERT_NE(helper, nullptr);
  EXPECT_TRUE(helper->from_gopclntab);
  EXPECT_FALSE(helper->from_symbol);
  EXPECT_EQ(helper->name, "main.helper");

  const donkey::Function* main_function = analysis_function(analysis.value(), 0x1000);
  ASSERT_NE(main_function, nullptr);
  EXPECT_TRUE(main_function->from_gopclntab);
  EXPECT_EQ(main_function->name, "main.main");
}

TEST(Analysis, GoNameLosesToASymbolName) {
  SyntheticImage synthetic = synthetic_image(
      go_table_at_0x1000({FuncSpec{0x1000, "main.main"}, FuncSpec{0x1010, "main.helper"}}, 0x1030));
  donkey::Symbol symbol;
  symbol.name = "symbol_helper";
  symbol.address = 0x1010;
  symbol.kind = donkey::SymbolKind::Function;
  synthetic.image.symbols.push_back(symbol);

  auto analysis = donkey::analyze(synthetic.image, synthetic.file);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::Function* helper = analysis_function(analysis.value(), 0x1010);
  ASSERT_NE(helper, nullptr);
  EXPECT_TRUE(helper->from_symbol);
  EXPECT_TRUE(helper->from_gopclntab);
  EXPECT_EQ(helper->name, "symbol_helper");
}

TEST(Analysis, UnknownGoVersionIsPartialAndSeedsNothingFromGo) {
  auto table = go_table_at_0x1000({FuncSpec{0x1000, "main.main"}}, 0x1030);
  put_u32(table, 0, 0xdeadbeefU);
  SyntheticImage synthetic = synthetic_image(table);
  auto analysis = donkey::analyze(synthetic.image, synthetic.file);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_TRUE(analysis.value().partial);
  EXPECT_TRUE(has_diagnostic(analysis.value(), "analysis.gopclntab_incomplete"));
  // The entry-point seed stands; nothing is named from the refused table.
  const donkey::Function* entry = analysis_function(analysis.value(), 0x1000);
  ASSERT_NE(entry, nullptr);
  EXPECT_FALSE(entry->from_gopclntab);
  EXPECT_EQ(entry->name, "sub_1000");
}

TEST(Analysis, MalformedGoEntriesArePartialButTheRestSeed) {
  SyntheticImage synthetic = synthetic_image(
      go_table_at_0x1000({FuncSpec{0x1000, "main.main"}, FuncSpec{0x1010, "main.bad", true},
                          FuncSpec{0x1020, "main.helper"}},
                         0x1030));
  auto analysis = donkey::analyze(synthetic.image, synthetic.file);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_TRUE(has_diagnostic(analysis.value(), "analysis.gopclntab_incomplete"));
  const donkey::Function* helper = analysis_function(analysis.value(), 0x1020);
  ASSERT_NE(helper, nullptr);
  EXPECT_TRUE(helper->from_gopclntab);
  EXPECT_EQ(helper->name, "main.helper");
}
