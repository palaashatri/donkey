// Mach-O Objective-C metadata (G25-T3): the class-list/method-list/selref reader and the
// seeds analysis takes from it, against the synthetic fixtures in tests/fixtures/objc/
// (hand-built by make_sample_objc.py; no llvm-objdump exists on the generating host, so the
// builder's tables are the ground truth -- see that directory's PROVENANCE.md).

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/objc.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/objc/" + name;
}

constexpr std::uint64_t kBase = 0x100000000ULL;
constexpr std::uint64_t kImpBar = kBase + 0x400;
constexpr std::uint64_t kImpName = kBase + 0x410;
constexpr std::uint64_t kImpMake = kBase + 0x420;
constexpr std::uint64_t kImpBaz = kBase + 0x430;
constexpr std::uint64_t kImpExtraOne = kBase + 0x450;
constexpr std::uint64_t kImpExtraTwo = kBase + 0x460;
constexpr std::uint64_t kImpExtraMake = kBase + 0x470;
constexpr std::uint64_t kImpGhost = kBase + 0x480;
// The msgsend fixtures (make_sample_objc.py): a stub named by an LC_SYMTAB symbol at
// __text+0x90, then five send cases at +0xa0 -- proven, copy, wrongreg, clobbered, nonselref.
constexpr std::uint64_t kMsgSendStub = kBase + 0x490;

bool has_xref(const donkey::AnalysisResult& analysis, std::uint64_t from, std::uint64_t to,
              donkey::XrefKind kind) {
  return std::any_of(analysis.xrefs.begin(), analysis.xrefs.end(), [&](const donkey::Xref& xref) {
    return xref.from == from && xref.to == to && xref.kind == kind;
  });
}

bool has_data_xref_from(const donkey::AnalysisResult& analysis, std::uint64_t from) {
  return std::any_of(analysis.xrefs.begin(), analysis.xrefs.end(), [&](const donkey::Xref& xref) {
    return xref.from == from && xref.kind == donkey::XrefKind::Data;
  });
}

std::uint64_t selref_slot_for(const donkey::AnalysisResult& analysis, const std::string& selector) {
  for (const auto& [slot, name] : analysis.selector_refs) {
    if (name == selector) {
      return slot;
    }
  }
  return 0;
}

const donkey::Section* section_named(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Section& section : image.sections) {
    if (section.name == name) {
      return &section;
    }
  }
  return nullptr;
}

void put64(std::vector<std::byte>& data, std::uint64_t at, std::uint64_t value) {
  for (unsigned byte = 0; byte < 8; ++byte) {
    data[static_cast<std::size_t>(at + byte)] =
        static_cast<std::byte>((value >> (8U * byte)) & 0xffU);
  }
}

void put32(std::vector<std::byte>& data, std::uint64_t at, std::uint32_t value) {
  for (unsigned byte = 0; byte < 4; ++byte) {
    data[static_cast<std::size_t>(at + byte)] =
        static_cast<std::byte>((value >> (8U * byte)) & 0xffU);
  }
}

std::vector<std::byte> file_bytes(const std::string& path) {
  // Read through a sized buffer rather than istreambuf_iterator: GCC 14 at -O3
  // warns about a null stream buffer for the iterator form (a false positive
  // when the file failed to open), and the size is known anyway.
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) {
    return {};
  }
  const std::streamsize size = in.tellg();
  if (size < 0) {
    return {};
  }
  in.seekg(0);
  std::vector<std::byte> bytes(static_cast<std::size_t>(size));
  if (size > 0 && !in.read(reinterpret_cast<char*>(bytes.data()), size)) {
    return {};
  }
  return bytes;
}

struct ExpectedMethod {
  const char* selector;
  std::uint64_t imp;
  const char* types;
  bool is_class_method;
};

std::vector<ExpectedMethod> expected_foo() {
  return {{"bar:", kImpBar, "v24@0:8@16", false},
          {"name", kImpName, "@16@0:8", false},
          {"make", kImpMake, "@16@0:8", true}};
}

std::vector<ExpectedMethod> expected_bar() {
  return {{"baz", kImpBaz, "v16@0:8", false}, {"alias", kImpBar, "v16@0:8", false}};
}

std::vector<ExpectedMethod> expected_extras() {
  return {{"extraOne", kImpExtraOne, "v16@0:8", false},
          {"extraTwo", kImpExtraTwo, "@16@0:8", false},
          {"extraMake", kImpExtraMake, "@16@0:8", true}};
}

void expect_methods(const std::vector<donkey::ObjcMethod>& methods, const std::string& owner,
                    const std::vector<ExpectedMethod>& want) {
  ASSERT_EQ(methods.size(), want.size()) << owner;
  for (std::size_t i = 0; i < want.size(); ++i) {
    EXPECT_EQ(methods[i].selector, want[i].selector) << owner << " " << i;
    EXPECT_EQ(methods[i].imp, want[i].imp) << owner << " " << i;
    EXPECT_EQ(methods[i].types, want[i].types) << owner << " " << i;
    EXPECT_EQ(methods[i].is_class_method, want[i].is_class_method) << owner << " " << i;
  }
}

}  // namespace

TEST(Objc, ReadsClassesAndMethodsOfTheFixtures) {
  for (const std::string name : {"objc_x86_64", "objc_arm64"}) {
    auto loaded = donkey::load_binary(fixture(name));
    ASSERT_TRUE(loaded.has_value()) << name << ": " << loaded.diagnostic().message;
    auto read = donkey::read_objc_of_image(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(read.has_value()) << name << ": " << read.diagnostic().message;
    // One entry is unreadable by design: the Orphan category's class (Ghost) is not in
    // __objc_classlist, so the category is skipped and counted, never attached by guess.
    EXPECT_EQ(read.value().malformed, 1U) << name;
    EXPECT_FALSE(read.value().truncated) << name;
    const auto& classes = read.value().classes;
    ASSERT_EQ(classes.size(), 2U) << name;
    const donkey::Section* data = section_named(loaded.value().image, "__DATA_CONST,__objc_data");
    ASSERT_NE(data, nullptr) << name;
    EXPECT_EQ(classes[0].name, "Foo") << name;
    EXPECT_EQ(classes[0].address, data->address) << name;
    expect_methods(classes[0].methods, classes[0].name, expected_foo());
    EXPECT_EQ(classes[1].name, "Bar") << name;
    EXPECT_EQ(classes[1].address, data->address + 80) << name;
    expect_methods(classes[1].methods, classes[1].name, expected_bar());
    const auto& categories = read.value().categories;
    ASSERT_EQ(categories.size(), 1U) << name;
    EXPECT_EQ(categories[0].name, "Extras") << name;
    EXPECT_EQ(categories[0].class_name, "Foo") << name;
    EXPECT_EQ(categories[0].class_address, data->address) << name;
    expect_methods(categories[0].methods, "Foo(Extras)", expected_extras());
  }
}

TEST(Objc, SelectorRefsResolveToStrings) {
  const std::vector<const char*> want = {"bar:",      "name",       "baz",      "make",
                                         "alias",     "selOnly",    "extraOne", "extraTwo",
                                         "extraMake", "ghostMethod"};
  for (const std::string name : {"objc_x86_64", "objc_arm64"}) {
    auto loaded = donkey::load_binary(fixture(name));
    ASSERT_TRUE(loaded.has_value()) << name;
    auto read = donkey::read_objc_of_image(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(read.has_value()) << name;
    const donkey::Section* selrefs =
        section_named(loaded.value().image, "__DATA_CONST,__objc_selrefs");
    ASSERT_NE(selrefs, nullptr) << name;
    ASSERT_EQ(read.value().selector_refs.size(), want.size()) << name;
    for (std::size_t i = 0; i < want.size(); ++i) {
      const auto found = read.value().selector_refs.find(selrefs->address + i * 8);
      ASSERT_NE(found, read.value().selector_refs.end()) << name << " " << i;
      EXPECT_EQ(found->second, want[i]) << name << " " << i;
    }
  }
}

TEST(Analysis, ObjcMethodsSeedAStrippedBinary) {
  const std::vector<std::pair<std::uint64_t, const char*>> want = {
      {kImpBar, "-[Foo bar:]"},
      {kImpName, "-[Foo name]"},
      {kImpMake, "+[Foo make]"},
      {kImpBaz, "-[Bar baz]"},
      {kImpExtraOne, "-[Foo(Extras) extraOne]"},
      {kImpExtraTwo, "-[Foo(Extras) extraTwo]"},
      {kImpExtraMake, "+[Foo(Extras) extraMake]"}};
  for (const std::string name : {"objc_x86_64", "objc_arm64"}) {
    auto loaded = donkey::load_binary(fixture(name));
    ASSERT_TRUE(loaded.has_value()) << name;
    EXPECT_TRUE(loaded.value().image.symbols.empty()) << name;  // stripped: no LC_SYMTAB
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(analysis.has_value()) << name << ": " << analysis.diagnostic().message;
    // Partial because the fixture's Orphan category is skipped and counted.
    EXPECT_TRUE(analysis.value().partial) << name;
    ASSERT_EQ(analysis.value().selector_refs.size(), 10U) << name;
    for (const auto& [address, expected_name] : want) {
      const auto found =
          std::find_if(analysis.value().functions.begin(), analysis.value().functions.end(),
                       [&](const donkey::Function& f) { return f.address == address; });
      ASSERT_NE(found, analysis.value().functions.end()) << name << " " << std::hex << address;
      EXPECT_EQ(found->name, expected_name) << name << " " << std::hex << address;
      EXPECT_TRUE(found->from_objc) << name << " " << std::hex << address;
      EXPECT_FALSE(found->from_symbol) << name;
    }
    // Bar's alias shares Foo's bar: imp; the first class in class-list order wins the name
    // (asserted by the -[Foo bar:] expectation above).
  }
}

TEST(Analysis, ObjcCategoryMethodsSeedAStrippedBinary) {
  for (const std::string name : {"objc_x86_64", "objc_arm64"}) {
    auto loaded = donkey::load_binary(fixture(name));
    ASSERT_TRUE(loaded.has_value()) << name;
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(analysis.has_value()) << name << ": " << analysis.diagnostic().message;
    const donkey::AnalysisResult& result = analysis.value();
    // The Orphan category extends Ghost, which is not in __objc_classlist: the reader skips
    // it, counts it, and the analysis says so -- its ghostMethod imp is never seeded.
    EXPECT_TRUE(result.partial) << name;
    EXPECT_NE(std::find_if(
                  result.diagnostics.begin(), result.diagnostics.end(),
                  [](const donkey::Diagnostic& d) { return d.code == "analysis.objc_incomplete"; }),
              result.diagnostics.end())
        << name;
    // Another discovery source of main (a data pointer or a tail-call target) may
    // still start a function at the address; the Objective-C reader must not claim it.
    const auto ghost =
        std::find_if(result.functions.begin(), result.functions.end(),
                     [](const donkey::Function& f) { return f.address == kImpGhost; });
    if (ghost != result.functions.end()) {
      EXPECT_FALSE(ghost->from_objc) << name;
    }
    // Foo(Extras) is attached to the listed class Foo: its methods are named with the
    // category in parentheses and seeded from the category.
    const std::vector<std::pair<std::uint64_t, const char*>> want = {
        {kImpExtraOne, "-[Foo(Extras) extraOne]"},
        {kImpExtraTwo, "-[Foo(Extras) extraTwo]"},
        {kImpExtraMake, "+[Foo(Extras) extraMake]"}};
    for (const auto& [address, expected_name] : want) {
      const auto found =
          std::find_if(result.functions.begin(), result.functions.end(),
                       [&](const donkey::Function& f) { return f.address == address; });
      ASSERT_NE(found, result.functions.end()) << name << " " << std::hex << address;
      EXPECT_EQ(found->name, expected_name) << name << " " << std::hex << address;
      EXPECT_TRUE(found->from_objc) << name << " " << std::hex << address;
    }
  }
}

TEST(Analysis, ObjcNameLosesToASymbolName) {
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  donkey::BinaryImage image = loaded.value().image;
  donkey::Symbol symbol;
  symbol.name = "_bar_impl";
  symbol.address = kImpBar;
  symbol.kind = donkey::SymbolKind::Function;
  image.symbols.push_back(symbol);
  auto analysis = donkey::analyze(image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const auto found =
      std::find_if(analysis.value().functions.begin(), analysis.value().functions.end(),
                   [](const donkey::Function& f) { return f.address == kImpBar; });
  ASSERT_NE(found, analysis.value().functions.end());
  EXPECT_EQ(found->name, "_bar_impl");
  EXPECT_TRUE(found->from_objc);
  EXPECT_TRUE(found->from_symbol);
}

TEST(Objc, ChainedFixupsAreRefusedNotGuessed) {
  auto loaded = donkey::load_binary(fixture("objc_chained_x86_64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  EXPECT_EQ(loaded.value().image.chained_fixups_size, 16U);
  EXPECT_NE(loaded.value().image.chained_fixups_offset, 0U);
  auto read = donkey::read_objc_of_image(loaded.value().image, loaded.value().data);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "objc.chained_fixups");
  // The same refusal by construction on a plain image (the plan's route).
  auto plain = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(plain.has_value());
  plain.value().image.chained_fixups_offset = 0x1200;
  plain.value().image.chained_fixups_size = 16;
  auto refused = donkey::read_objc_of_image(plain.value().image, plain.value().data);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "objc.chained_fixups");
  // And the analysis is Partial with that diagnostic, seeding no ObjC names from the file.
  auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_TRUE(analysis.value().partial);
  EXPECT_NE(
      std::find_if(analysis.value().diagnostics.begin(), analysis.value().diagnostics.end(),
                   [](const donkey::Diagnostic& d) { return d.code == "objc.chained_fixups"; }),
      analysis.value().diagnostics.end());
  for (const donkey::Function& function : analysis.value().functions) {
    EXPECT_FALSE(function.from_objc);
  }
}

TEST(Objc, ObjectFileIsRefused) {
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  loaded.value().image.macho_filetype = 1;  // MH_OBJECT
  auto read = donkey::read_objc_of_image(loaded.value().image, loaded.value().data);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "objc.object_file");
}

TEST(Objc, MalformedClassPointerIsSkippedAndCounted) {
  auto bytes = file_bytes(fixture("objc_x86_64"));
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  const donkey::Section* classlist =
      section_named(loaded.value().image, "__DATA_CONST,__objc_classlist");
  ASSERT_NE(classlist, nullptr);
  put64(bytes, classlist->file_offset, 0x100099000ULL);  // aligned, unmapped
  auto image = donkey::parse_binary(bytes, "<corrupt>");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  auto read = donkey::read_objc_of_image(image.value(), bytes);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().classes.size(), 1U);
  EXPECT_EQ(read.value().classes[0].name, "Bar");
  EXPECT_GE(read.value().malformed, 1U);
}

TEST(Objc, CorruptMetadataIsSkippedAndCounted) {
  for (const std::string name : {"objc_x86_64", "objc_arm64"}) {
    auto loaded = donkey::load_binary(fixture(name));
    ASSERT_TRUE(loaded.has_value()) << name;
    const donkey::Section* objc_const =
        section_named(loaded.value().image, "__DATA_CONST,__objc_const");
    ASSERT_NE(objc_const, nullptr) << name;
    const std::uint64_t first_list = objc_const->file_offset + 6 * 72;

    // A method count that runs past its section: Foo's instance list is skipped and counted,
    // its class method and Bar stand.
    {
      auto bytes = file_bytes(fixture(name));
      put32(bytes, first_list + 4, 0xffffffffU);
      auto image = donkey::parse_binary(bytes, "<corrupt>");
      ASSERT_TRUE(image.has_value()) << name << ": " << image.diagnostic().message;
      auto read = donkey::read_objc_of_image(image.value(), bytes);
      ASSERT_TRUE(read.has_value()) << name << ": " << read.diagnostic().message;
      ASSERT_EQ(read.value().classes.size(), 2U) << name;
      EXPECT_EQ(read.value().classes[0].name, "Foo") << name;
      ASSERT_EQ(read.value().classes[0].methods.size(), 1U) << name;
      EXPECT_EQ(read.value().classes[0].methods[0].selector, "make") << name;
      EXPECT_GE(read.value().malformed, 1U) << name;
    }
    // A ro name pointer that does not map: the class is lost, the other stands.
    {
      auto bytes = file_bytes(fixture(name));
      put64(bytes, objc_const->file_offset + 24, 0x100099000ULL);
      auto image = donkey::parse_binary(bytes, "<corrupt>");
      ASSERT_TRUE(image.has_value()) << name << ": " << image.diagnostic().message;
      auto read = donkey::read_objc_of_image(image.value(), bytes);
      ASSERT_TRUE(read.has_value()) << name << ": " << read.diagnostic().message;
      ASSERT_EQ(read.value().classes.size(), 1U) << name;
      EXPECT_EQ(read.value().classes[0].name, "Bar") << name;
      EXPECT_GE(read.value().malformed, 1U) << name;
    }
    // A bad entry size in the list header: the list is skipped and counted.
    {
      auto bytes = file_bytes(fixture(name));
      put32(bytes, first_list, 0x0000beefU);
      auto image = donkey::parse_binary(bytes, "<corrupt>");
      ASSERT_TRUE(image.has_value()) << name << ": " << image.diagnostic().message;
      auto read = donkey::read_objc_of_image(image.value(), bytes);
      ASSERT_TRUE(read.has_value()) << name << ": " << read.diagnostic().message;
      ASSERT_EQ(read.value().classes.size(), 2U) << name;
      EXPECT_EQ(read.value().classes[0].methods.size(), 1U) << name;  // only +make stands
      EXPECT_GE(read.value().malformed, 1U) << name;
    }
  }
}

TEST(Objc, MethodWithImpOutsideCodeIsKeptButSeedsNothing) {
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  const donkey::Section* objc_const =
      section_named(loaded.value().image, "__DATA_CONST,__objc_const");
  ASSERT_NE(objc_const, nullptr);
  auto bytes = file_bytes(fixture("objc_x86_64"));
  // Foo's "name" is the second absolute entry: header 8, entry 24, imp field at +16.
  const std::uint64_t imp_field = objc_const->file_offset + 6 * 72 + 8 + 24 + 16;
  put64(bytes, imp_field, kBase + 0x1000);  // __objc_const: mapped, not executable
  auto image = donkey::parse_binary(bytes, "<corrupt>");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  auto read = donkey::read_objc_of_image(image.value(), bytes);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().classes.size(), 2U);
  ASSERT_EQ(read.value().classes[0].methods.size(), 3U);
  EXPECT_EQ(read.value().classes[0].methods[1].selector, "name");
  EXPECT_EQ(read.value().classes[0].methods[1].imp, kBase + 0x1000);
  auto analysis = donkey::analyze(image.value(), bytes);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_EQ(std::find_if(analysis.value().functions.begin(), analysis.value().functions.end(),
                         [](const donkey::Function& f) { return f.address == kImpName; }),
            analysis.value().functions.end());
}

TEST(Objc, TruncatedInputIsDiagnosed) {
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  // The image keeps its sections; the bytes cut them short.
  const std::span<const std::byte> short_file(loaded.value().data.data(), 0x900);
  auto read = donkey::read_objc_of_image(loaded.value().image, short_file);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "objc.outside_file");
  // A truncated file does not parse at all, and says so instead of crashing.
  const std::span<const std::byte> tiny(loaded.value().data.data(), 64);
  auto image = donkey::parse_binary(tiny, "<truncated>");
  ASSERT_FALSE(image.has_value());
}

TEST(Objc, LimitsAreEnforced) {
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  donkey::ObjcReadLimits limits;
  limits.max_classes = 1;
  auto refused = donkey::read_objc_of_image(loaded.value().image, loaded.value().data, limits);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "objc.too_many_classes");

  limits = {};
  limits.max_categories = 1;
  auto refused_categories =
      donkey::read_objc_of_image(loaded.value().image, loaded.value().data, limits);
  ASSERT_FALSE(refused_categories.has_value());
  EXPECT_EQ(refused_categories.diagnostic().code, "objc.too_many_categories");

  limits = {};
  limits.max_total_methods = 1;
  auto truncated = donkey::read_objc_of_image(loaded.value().image, loaded.value().data, limits);
  ASSERT_TRUE(truncated.has_value()) << truncated.diagnostic().message;
  EXPECT_TRUE(truncated.value().truncated);
  std::size_t total = 0;
  for (const donkey::ObjcClass& cls : truncated.value().classes) {
    total += cls.methods.size();
  }
  for (const donkey::ObjcCategory& category : truncated.value().categories) {
    total += category.methods.size();
  }
  EXPECT_LE(total, 1U);
}

TEST(Objc, TruncatedCatlistIsSkippedAndCounted) {
  auto bytes = file_bytes(fixture("objc_x86_64"));
  const std::string raw(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  const std::size_t header = raw.find("__objc_catlist");
  ASSERT_NE(header, std::string::npos);
  // section_64: sectname[16] segname[16] addr(8) size(8) ... -- cut the declared size from
  // two pointers to one and a half, so the second slot is unreadable.
  put64(bytes, header + 40, 12);
  auto image = donkey::parse_binary(bytes, "<corrupt>");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  auto read = donkey::read_objc_of_image(image.value(), bytes);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().categories.size(), 1U);
  EXPECT_EQ(read.value().categories[0].name, "Extras");
  EXPECT_GE(read.value().malformed, 1U);
  auto analysis = donkey::analyze(image.value(), bytes);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_TRUE(analysis.value().partial);
  EXPECT_NE(std::find_if(
                analysis.value().diagnostics.begin(), analysis.value().diagnostics.end(),
                [](const donkey::Diagnostic& d) { return d.code == "analysis.objc_incomplete"; }),
            analysis.value().diagnostics.end());
}

TEST(Analysis, ObjcMsgSendCallsGetSelectorXrefs) {
  // One row per send case in the generator: the call site, and the selector it provably
  // sends (empty when the load is in the wrong register, clobbered before the call, or not
  // from a selref slot -- those cases must get no selector xref).
  struct Cases {
    const char* fixture;
    std::vector<std::pair<std::uint64_t, const char*>> calls;
  };
  const std::vector<Cases> fixtures = {
      {"objc_msgsend_x86_64",
       {{kBase + 0x4a7, "name"},
        {kBase + 0x4b7, "bar:"},
        {kBase + 0x4c4, ""},
        {kBase + 0x4d3, ""},
        {kBase + 0x4e0, ""}}},
      {"objc_msgsend_arm64",
       {{kBase + 0x4a8, "name"},
        {kBase + 0x4bc, "bar:"},
        {kBase + 0x4cc, ""},
        {kBase + 0x4e0, ""},
        {kBase + 0x4f0, ""}}},
  };
  for (const Cases& fixture : fixtures) {
    auto loaded = donkey::load_binary(::fixture(fixture.fixture));
    ASSERT_TRUE(loaded.has_value()) << fixture.fixture;
    auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(analysis.has_value()) << fixture.fixture << ": " << analysis.diagnostic().message;
    const donkey::AnalysisResult& result = analysis.value();
    ASSERT_EQ(result.selector_refs.size(), 10U) << fixture.fixture;
    // The stub is named by its symbol, as a PLT stub or PE thunk would be by its import.
    const auto stub =
        std::find_if(result.functions.begin(), result.functions.end(),
                     [](const donkey::Function& f) { return f.address == kMsgSendStub; });
    ASSERT_NE(stub, result.functions.end()) << fixture.fixture;
    EXPECT_EQ(stub->name, "_objc_msgSend") << fixture.fixture;
    std::size_t selector_xrefs = 0;
    for (const auto& [site, selector] : fixture.calls) {
      // The case decoded as a direct call to the stub (so a missing selector xref below is
      // the association refusing, not the call not being there).
      const auto instruction =
          std::find_if(result.instructions.begin(), result.instructions.end(),
                       [&](const donkey::Instruction& i) { return i.address == site; });
      ASSERT_NE(instruction, result.instructions.end()) << fixture.fixture << std::hex << site;
      EXPECT_EQ(instruction->classification, donkey::InstructionClass::Call) << fixture.fixture;
      ASSERT_TRUE(instruction->direct_target.has_value()) << fixture.fixture;
      EXPECT_EQ(*instruction->direct_target, kMsgSendStub) << fixture.fixture;
      EXPECT_TRUE(has_xref(result, site, kMsgSendStub, donkey::XrefKind::Call))
          << fixture.fixture << std::hex << site;
      if (selector[0] != '\0') {
        const std::uint64_t slot = selref_slot_for(result, selector);
        ASSERT_NE(slot, 0U) << fixture.fixture << " " << selector;
        EXPECT_EQ(result.selector_refs.at(slot), selector) << fixture.fixture;
        EXPECT_TRUE(has_xref(result, site, slot, donkey::XrefKind::Data))
            << fixture.fixture << " call at " << std::hex << site << " sends " << selector;
        ++selector_xrefs;
      } else {
        EXPECT_FALSE(has_data_xref_from(result, site))
            << fixture.fixture << " unproven call at " << std::hex << site << " got a data xref";
      }
    }
    EXPECT_EQ(selector_xrefs, 2U) << fixture.fixture;
  }
}

TEST(Analysis, ObjcLoadIntoItsOwnBaseRegisterKeepsTheSelectorProof) {
  // arm64 "wrongreg" case: adrp x2, selref(baz); ldr x2, [x2, #off]; bl stub. The load
  // overwrites its own base register, which is the path that erased the base's map entry
  // while an iterator into it was still in use (heap-use-after-free under ASan). The slot is
  // still a selref, but the call sends x1, not x2, so the call must get no selector xref.
  auto loaded = donkey::load_binary(fixture("objc_msgsend_arm64"));
  ASSERT_TRUE(loaded.has_value());
  auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::AnalysisResult& result = analysis.value();
  const std::uint64_t site = kBase + 0x4cc;
  const auto instruction =
      std::find_if(result.instructions.begin(), result.instructions.end(),
                   [&](const donkey::Instruction& i) { return i.address == site; });
  ASSERT_NE(instruction, result.instructions.end());
  EXPECT_EQ(instruction->classification, donkey::InstructionClass::Call);
  EXPECT_FALSE(has_data_xref_from(result, site));
  EXPECT_NE(selref_slot_for(result, "baz"), 0U);
}

TEST(Analysis, ObjcMsgSendAssociationNeedsObjcMetadata) {
  // The plain ObjC fixture has selrefs but no objc_msgSend stub and no sender: the lea in
  // -[Foo bar:] keeps its data xref to the slot, and no call site gains one.
  auto loaded = donkey::load_binary(fixture("objc_x86_64"));
  ASSERT_TRUE(loaded.has_value());
  auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_TRUE(has_xref(analysis.value(), kImpBar, selref_slot_for(analysis.value(), "bar:"),
                       donkey::XrefKind::Data));
  for (const donkey::Instruction& instruction : analysis.value().instructions) {
    if (instruction.classification == donkey::InstructionClass::Call ||
        instruction.classification == donkey::InstructionClass::Jump) {
      EXPECT_FALSE(has_data_xref_from(analysis.value(), instruction.address))
          << "call at " << std::hex << instruction.address;
    }
  }
  // A non-Mach-O image reads no selrefs, so there is nothing to associate.
  auto elf = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64");
  ASSERT_TRUE(elf.has_value()) << elf.diagnostic().message;
  auto elf_analysis = donkey::analyze(elf.value().image, elf.value().data);
  ASSERT_TRUE(elf_analysis.has_value()) << elf_analysis.diagnostic().message;
  EXPECT_TRUE(elf_analysis.value().selector_refs.empty());
}

TEST(Objc, NonMachOYieldsNothing) {
  for (const std::string& path : {std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64",
                                  std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-macho-arm64"}) {
    auto loaded = donkey::load_binary(path);
    ASSERT_TRUE(loaded.has_value()) << path;
    auto read = donkey::read_objc_of_image(loaded.value().image, loaded.value().data);
    ASSERT_TRUE(read.has_value()) << path << ": " << read.diagnostic().message;
    EXPECT_TRUE(read.value().classes.empty()) << path;
    EXPECT_TRUE(read.value().categories.empty()) << path;
    EXPECT_TRUE(read.value().selector_refs.empty()) << path;
    EXPECT_EQ(read.value().malformed, 0U) << path;
    EXPECT_FALSE(read.value().truncated) << path;
  }
}

namespace {

struct SyntheticObjc64 {
  donkey::BinaryImage image;
  std::vector<std::byte> file;
  std::uint64_t data_base = kBase + 0x1000;
  std::uint64_t str_base = kBase + 0x2000;
  std::uint64_t next_data = 0x1000;
  std::uint64_t next_str = 0x2000;

  SyntheticObjc64() : file(0x2800, std::byte{0}) {
    image.format = donkey::BinaryFormat::MachO;
    image.architecture = donkey::Architecture::X86_64;
    image.endian = donkey::Endian::Little;
    image.bits = 64;
    image.file_size = file.size();

    donkey::Segment seg;
    seg.name = "__DATA_CONST";
    seg.virtual_address = data_base;
    seg.virtual_size = 0x1000;
    seg.file_offset = 0x1000;
    seg.file_size = 0x1000;
    seg.readable = true;
    image.segments.push_back(seg);

    donkey::Segment str_seg;
    str_seg.name = "__TEXT";
    str_seg.virtual_address = str_base;
    str_seg.virtual_size = 0x800;
    str_seg.file_offset = 0x2000;
    str_seg.file_size = 0x800;
    str_seg.readable = true;
    image.segments.push_back(str_seg);

    add_section("__TEXT,__objc_classname", str_base, 0x800);
  }

  std::uint64_t add_cstr(const std::string& text) {
    const std::uint64_t va = kBase + next_str;
    for (const char ch : text) {
      file[static_cast<std::size_t>(next_str++)] = static_cast<std::byte>(ch);
    }
    file[static_cast<std::size_t>(next_str++)] = std::byte{0};
    return va;
  }

  std::uint64_t alloc(std::size_t size) {
    const std::uint64_t off = next_data;
    next_data = (next_data + size + 7U) & ~std::uint64_t{7U};
    return kBase + off;
  }

  void add_section(const char* name, std::uint64_t va, std::uint64_t size) {
    donkey::Section sec;
    sec.name = name;
    sec.address = va;
    sec.virtual_size = size;
    sec.file_offset = va - kBase;
    sec.file_size = size;
    sec.has_file_data = true;
    sec.readable = true;
    image.sections.push_back(sec);
  }
};

}  // namespace

TEST(Objc, ReadsSuperclassProtocolsIvarsAndProperties) {
  SyntheticObjc64 syn;
  const std::uint64_t name_base = syn.add_cstr("Base");
  const std::uint64_t name_sub = syn.add_cstr("Sub");
  const std::uint64_t name_proto_a = syn.add_cstr("NSCopying");
  const std::uint64_t name_proto_cat = syn.add_cstr("Printable");
  const std::uint64_t name_cat = syn.add_cstr("Debug");
  const std::uint64_t name_ivar = syn.add_cstr("_count");
  const std::uint64_t type_ivar = syn.add_cstr("i");
  const std::uint64_t name_prop = syn.add_cstr("count");
  const std::uint64_t attr_prop = syn.add_cstr("Ti,N,V_count");

  // protocol_t { isa, mangledName }
  const std::uint64_t proto_a = syn.alloc(16);
  put64(syn.file, proto_a - kBase + 8, name_proto_a);
  const std::uint64_t proto_cat = syn.alloc(16);
  put64(syn.file, proto_cat - kBase + 8, name_proto_cat);

  // protocol_list_t for Base and Debug category
  const std::uint64_t proto_list_base = syn.alloc(16);
  put64(syn.file, proto_list_base - kBase, 1);
  put64(syn.file, proto_list_base - kBase + 8, proto_a);
  const std::uint64_t proto_list_cat = syn.alloc(16);
  put64(syn.file, proto_list_cat - kBase, 1);
  put64(syn.file, proto_list_cat - kBase + 8, proto_cat);

  // ivar offset variable (int32_t = 12) and ivar_list_t (entsize = 32, count = 1)
  const std::uint64_t ivar_off_va = syn.alloc(8);
  put32(syn.file, ivar_off_va - kBase, 12);
  const std::uint64_t ivar_list = syn.alloc(8 + 32);
  put32(syn.file, ivar_list - kBase, 32);
  put32(syn.file, ivar_list - kBase + 4, 1);
  put64(syn.file, ivar_list - kBase + 8, ivar_off_va);
  put64(syn.file, ivar_list - kBase + 16, name_ivar);
  put64(syn.file, ivar_list - kBase + 24, type_ivar);
  put32(syn.file, ivar_list - kBase + 32, 2);  // log2(4)
  put32(syn.file, ivar_list - kBase + 36, 4);  // sizeof(int)

  // property_list_t (entsize = 16, count = 1)
  const std::uint64_t prop_list = syn.alloc(8 + 16);
  put32(syn.file, prop_list - kBase, 16);
  put32(syn.file, prop_list - kBase + 4, 1);
  put64(syn.file, prop_list - kBase + 8, name_prop);
  put64(syn.file, prop_list - kBase + 16, attr_prop);

  // class_ro_t for Base (72 bytes) and Sub (72 bytes)
  const std::uint64_t ro_base = syn.alloc(72);
  put32(syn.file, ro_base - kBase + 4, 8);   // instanceStart
  put32(syn.file, ro_base - kBase + 8, 16);  // instanceSize
  put64(syn.file, ro_base - kBase + 24, name_base);
  put64(syn.file, ro_base - kBase + 40, proto_list_base);
  put64(syn.file, ro_base - kBase + 48, ivar_list);
  put64(syn.file, ro_base - kBase + 64, prop_list);

  const std::uint64_t ro_sub = syn.alloc(72);
  put32(syn.file, ro_sub - kBase + 4, 16);
  put32(syn.file, ro_sub - kBase + 8, 24);
  put64(syn.file, ro_sub - kBase + 24, name_sub);

  // class_t for Sub (listed first to verify second-pass superclass resolution) and Base
  const std::uint64_t cls_base = syn.alloc(40);
  const std::uint64_t cls_sub = syn.alloc(40);
  put64(syn.file, cls_base - kBase + 32, ro_base);
  put64(syn.file, cls_sub - kBase + 8, cls_base);  // Sub : Base
  put64(syn.file, cls_sub - kBase + 32, ro_sub);
  // External superclass on Base must stay empty and not count malformed.
  put64(syn.file, cls_base - kBase + 8, kBase + 0x90000);

  // category_t for Base(Debug)
  const std::uint64_t cat_debug = syn.alloc(40);
  put64(syn.file, cat_debug - kBase, name_cat);
  put64(syn.file, cat_debug - kBase + 8, cls_base);
  put64(syn.file, cat_debug - kBase + 32, proto_list_cat);

  const std::uint64_t classlist = syn.alloc(16);
  put64(syn.file, classlist - kBase, cls_sub);
  put64(syn.file, classlist - kBase + 8, cls_base);
  const std::uint64_t catlist = syn.alloc(8);
  put64(syn.file, catlist - kBase, cat_debug);

  syn.add_section("__DATA_CONST,__objc_const", syn.data_base, syn.next_data - 0x1000);
  syn.add_section("__DATA_CONST,__objc_classlist", classlist, 16);
  syn.add_section("__DATA_CONST,__objc_catlist", catlist, 8);

  auto read = donkey::read_objc_of_image(syn.image, syn.file);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_EQ(read.value().malformed, 0U);
  ASSERT_EQ(read.value().classes.size(), 2U);

  const donkey::ObjcClass& sub = read.value().classes[0];
  EXPECT_EQ(sub.name, "Sub");
  EXPECT_EQ(sub.superclass_address, cls_base);
  EXPECT_EQ(sub.superclass_name, "Base");
  EXPECT_EQ(sub.instance_start, 16U);
  EXPECT_EQ(sub.instance_size, 24U);

  const donkey::ObjcClass& base = read.value().classes[1];
  EXPECT_EQ(base.name, "Base");
  EXPECT_EQ(base.superclass_address, kBase + 0x90000);
  EXPECT_TRUE(base.superclass_name.empty());
  EXPECT_EQ(base.instance_start, 8U);
  EXPECT_EQ(base.instance_size, 16U);
  EXPECT_EQ(base.protocols, (std::vector<std::string>{"NSCopying"}));
  ASSERT_EQ(base.ivars.size(), 1U);
  EXPECT_EQ(base.ivars[0].name, "_count");
  EXPECT_EQ(base.ivars[0].type, "i");
  EXPECT_EQ(base.ivars[0].alignment_log2, 2U);
  EXPECT_EQ(base.ivars[0].size, 4U);
  EXPECT_EQ(base.ivars[0].offset_var_address, ivar_off_va);
  ASSERT_TRUE(base.ivars[0].offset.has_value());
  EXPECT_EQ(*base.ivars[0].offset, 12);
  ASSERT_EQ(base.properties.size(), 1U);
  EXPECT_EQ(base.properties[0].name, "count");
  EXPECT_EQ(base.properties[0].attributes, "Ti,N,V_count");

  ASSERT_EQ(read.value().categories.size(), 1U);
  EXPECT_EQ(read.value().categories[0].protocols, (std::vector<std::string>{"Printable"}));
}

TEST(Objc, ListEntriesAndTheirStringsShareOneBudget) {
  SyntheticObjc64 syn;
  const std::uint64_t name_class = syn.add_cstr("Box");
  const std::uint64_t name_prop = syn.add_cstr("count");
  const std::uint64_t attr_prop = syn.add_cstr("Ti");
  // property_list_t: entsize 16, two entries.
  const std::uint64_t props = syn.alloc(40);
  put32(syn.file, props - kBase, 16);
  put32(syn.file, props - kBase + 4, 2);
  for (int i = 0; i < 2; ++i) {
    put64(syn.file, props - kBase + 8 + 16 * i, name_prop);
    put64(syn.file, props - kBase + 16 + 16 * i, attr_prop);
  }
  const std::uint64_t ro = syn.alloc(72);
  put64(syn.file, ro - kBase + 24, name_class);
  put64(syn.file, ro - kBase + 64, props);
  const std::uint64_t cls = syn.alloc(40);
  put64(syn.file, cls - kBase + 32, ro);
  const std::uint64_t list = syn.alloc(8);
  put64(syn.file, list - kBase, cls);
  syn.add_section("__DATA_CONST,__objc_const", syn.data_base, syn.next_data - 0x1000);
  syn.add_section("__DATA_CONST,__objc_classlist", list, 8);

  donkey::ObjcReadLimits limits;
  limits.max_total_metadata = 1;
  auto one = donkey::read_objc_of_image(syn.image, syn.file, limits);
  ASSERT_TRUE(one.has_value()) << one.diagnostic().message;
  ASSERT_EQ(one.value().classes.size(), 1U);
  EXPECT_EQ(one.value().classes[0].properties.size(), 1U);
  EXPECT_TRUE(one.value().truncated);

  limits = {};
  limits.max_total_metadata_bytes = 6;  // less than one "count" + "Ti"
  auto none = donkey::read_objc_of_image(syn.image, syn.file, limits);
  ASSERT_TRUE(none.has_value()) << none.diagnostic().message;
  ASSERT_EQ(none.value().classes.size(), 1U);
  EXPECT_TRUE(none.value().classes[0].properties.empty());
  EXPECT_TRUE(none.value().truncated);
}

TEST(Objc, MalformedProtocolIvarAndPropertyListsAreCountedAndSkipped) {
  SyntheticObjc64 syn;
  const std::uint64_t name_cls = syn.add_cstr("Broken");
  const std::uint64_t name_ok_proto = syn.add_cstr("OkProto");

  const std::uint64_t proto_ok = syn.alloc(16);
  put64(syn.file, proto_ok - kBase + 8, name_ok_proto);
  const std::uint64_t proto_list = syn.alloc(24);
  put64(syn.file, proto_list - kBase, 2);
  put64(syn.file, proto_list - kBase + 8, kBase + 0x99000);  // unmapped protocol_t
  put64(syn.file, proto_list - kBase + 16, proto_ok);

  const std::uint64_t bad_ivars = syn.alloc(8);
  put32(syn.file, bad_ivars - kBase, 16);  // wrong entsize (expects 32 on 64-bit)
  put32(syn.file, bad_ivars - kBase + 4, 1);

  const std::uint64_t bad_props = syn.alloc(8);
  put32(syn.file, bad_props - kBase, 16);
  put32(syn.file, bad_props - kBase + 4, 999);  // runs past section

  const std::uint64_t ro = syn.alloc(72);
  put64(syn.file, ro - kBase + 24, name_cls);
  put64(syn.file, ro - kBase + 40, proto_list);
  put64(syn.file, ro - kBase + 48, bad_ivars);
  put64(syn.file, ro - kBase + 64, bad_props);

  const std::uint64_t cls = syn.alloc(40);
  put64(syn.file, cls - kBase + 32, ro);
  const std::uint64_t classlist = syn.alloc(8);
  put64(syn.file, classlist - kBase, cls);

  syn.add_section("__DATA_CONST,__objc_const", syn.data_base, syn.next_data - 0x1000);
  syn.add_section("__DATA_CONST,__objc_classlist", classlist, 8);

  auto read = donkey::read_objc_of_image(syn.image, syn.file);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  ASSERT_EQ(read.value().classes.size(), 1U);
  EXPECT_EQ(read.value().classes[0].protocols, (std::vector<std::string>{"OkProto"}));
  EXPECT_TRUE(read.value().classes[0].ivars.empty());
  EXPECT_TRUE(read.value().classes[0].properties.empty());
  EXPECT_EQ(read.value().malformed, 3U);

  donkey::ObjcReadLimits limits;
  limits.max_protocols_per_owner = 1;
  auto capped = donkey::read_objc_of_image(syn.image, syn.file, limits);
  ASSERT_TRUE(capped.has_value()) << capped.diagnostic().message;
  EXPECT_TRUE(capped.value().classes[0].protocols.empty());
  EXPECT_EQ(capped.value().malformed, 3U);
}
