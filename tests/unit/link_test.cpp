#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/binary/link.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/link/" + name;
}

const donkey::ImportBinding* binding_named(const donkey::LinkResult& result,
                                           const std::string& name, std::size_t importer) {
  for (const donkey::ImportBinding& binding : result.bindings) {
    if (binding.name == name && binding.importer == importer) {
      return &binding;
    }
  }
  return nullptr;
}

const donkey::Symbol* export_named(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.exported && symbol.name == name) {
      return &symbol;
    }
  }
  return nullptr;
}

}  // namespace

TEST(Link, AnImportIsBoundToTheLibraryTheImporterNeedsNotTheFirstExporter) {
  // libother.so.1 is listed before libprovider.so.1 and exports the same name, but the consumer
  // needs only libprovider.so.1 (its DT_NEEDED entry), so that is the provider.
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto other = donkey::load_binary(fixture("libother.so.1"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && other.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, 2U);
  EXPECT_EQ(bound->library, "libprovider.so.1");
  const donkey::Symbol* exported = export_named(provider.value().image, "provided_fn");
  ASSERT_NE(exported, nullptr);
  EXPECT_NE(bound->address, 0U);
  EXPECT_EQ(bound->address, exported->address);
}

TEST(Link, AnImportNoInputExportsIsUnbound) {
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* missing = binding_named(result, "missing_fn", 0);
  ASSERT_NE(missing, nullptr);
  EXPECT_EQ(missing->provider, donkey::kUnboundImport);
  EXPECT_EQ(missing->address, 0U);
  EXPECT_EQ(missing->library, "");
  // Every unbound binding is counted, and the count matches the bindings that have no provider.
  std::size_t unbound = 0;
  for (const donkey::ImportBinding& binding : result.bindings) {
    if (binding.provider == donkey::kUnboundImport) {
      ++unbound;
    }
  }
  EXPECT_EQ(result.unbound, unbound);
  EXPECT_GE(result.unbound, 1U);
}

TEST(Link, AnImportIsNotBoundToALibraryTheImporterDoesNotNeed) {
  // The only exporter of provided_fn in this set is libother.so.1, which the consumer does not
  // name in DT_NEEDED: the import stays unbound.
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto other = donkey::load_binary(fixture("libother.so.1"));
  ASSERT_TRUE(consumer.has_value() && other.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, donkey::kUnboundImport);
}

TEST(Link, ReadsTheSonameAndTheNeededLibrariesOfAnElfImage) {
  auto consumer = donkey::load_binary(fixture("libconsumer.so"));
  auto provider = donkey::load_binary(fixture("libprovider.so.1"));
  ASSERT_TRUE(consumer.has_value() && provider.has_value());
  const donkey::ElfLibraryNames needs =
      donkey::read_library_names(consumer.value().image, consumer.value().data);
  EXPECT_EQ(needs.soname, "");
  ASSERT_FALSE(needs.needed.empty());
  EXPECT_EQ(needs.needed.front(), "libprovider.so.1");
  const donkey::ElfLibraryNames names =
      donkey::read_library_names(provider.value().image, provider.value().data);
  EXPECT_EQ(names.soname, "libprovider.so.1");
  EXPECT_TRUE(names.needed.empty() || names.needed.front() != "libconsumer.so");
}

TEST(Link, APeImportIsBoundToTheDllThatNamesItNotTheFirstExporter) {
  // other.dll is listed before provider.dll and exports provided_fn too, but the consumer's import
  // descriptor names provider.dll, so that is the provider.
  auto consumer = donkey::load_binary(fixture("pe/consumer.exe"));
  auto other = donkey::load_binary(fixture("pe/other.dll"));
  auto provider = donkey::load_binary(fixture("pe/provider.dll"));
  ASSERT_TRUE(consumer.has_value() && other.has_value() && provider.has_value());
  ASSERT_EQ(consumer.value().image.format, donkey::BinaryFormat::Pe);
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
      {&provider.value().image, provider.value().data},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, 2U);
  EXPECT_EQ(bound->library, "provider.dll");
  const donkey::Symbol* exported = export_named(provider.value().image, "provided_fn");
  ASSERT_NE(exported, nullptr);
  EXPECT_NE(bound->address, 0U);
  EXPECT_EQ(bound->address, exported->address);
}

TEST(Link, APeImportIsNotBoundToADllTheImporterDoesNotImport) {
  // The only exporter of provided_fn in this set is other.dll, which the consumer does not import
  // from: the import stays unbound.
  auto consumer = donkey::load_binary(fixture("pe/consumer.exe"));
  auto other = donkey::load_binary(fixture("pe/other.dll"));
  ASSERT_TRUE(consumer.has_value() && other.has_value());
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.value().image, consumer.value().data},
      {&other.value().image, other.value().data},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, donkey::kUnboundImport);
  EXPECT_EQ(bound->address, 0U);
  EXPECT_EQ(bound->library, "");
}

TEST(Link, NullInputsAreSkipped) {
  const std::vector<donkey::LinkInput> inputs{{nullptr, {}}};
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  EXPECT_TRUE(result.bindings.empty());
  EXPECT_EQ(result.unbound, 0U);
}

namespace {

void append_u32_le(std::vector<std::byte>& buf, std::uint32_t v) {
  for (int i = 0; i < 4; ++i) {
    buf.push_back(static_cast<std::byte>((v >> (8 * i)) & 0xFFU));
  }
}

void append_u64_le(std::vector<std::byte>& buf, std::uint64_t v) {
  for (int i = 0; i < 8; ++i) {
    buf.push_back(static_cast<std::byte>((v >> (8 * i)) & 0xFFU));
  }
}

void append_fixed_str(std::vector<std::byte>& buf, const std::string& text, std::size_t width) {
  for (std::size_t i = 0; i < width; ++i) {
    buf.push_back(static_cast<std::byte>(i < text.size() ? text[i] : '\0'));
  }
}

void append_dylib_cmd(std::vector<std::byte>& cmds, std::uint32_t lc, const std::string& name) {
  const std::size_t raw = 24U + name.size() + 1U;
  const std::uint32_t padded = static_cast<std::uint32_t>((raw + 7U) & ~std::size_t{7U});
  append_u32_le(cmds, lc);
  append_u32_le(cmds, padded);
  append_u32_le(cmds, 24U);
  append_u32_le(cmds, 0U);
  append_u32_le(cmds, 0x00010000U);
  append_u32_le(cmds, 0x00010000U);
  for (const char ch : name) {
    cmds.push_back(static_cast<std::byte>(ch));
  }
  cmds.push_back(std::byte{0});
  while ((cmds.size() % 8U) != 0U) {
    cmds.push_back(std::byte{0});
  }
}

struct SyntheticMacho {
  std::vector<std::byte> bytes;
  donkey::BinaryImage image;
};

SyntheticMacho make_macho_64(const std::string& path, bool is_dylib,
                             const std::string& install_name,
                             const std::vector<std::string>& needed,
                             const std::vector<std::string>& imports,
                             const std::vector<std::pair<std::string, std::uint64_t>>& exports) {
  std::vector<std::byte> cmds;
  std::uint32_t ncmds = 0;

  if (!install_name.empty()) {
    append_dylib_cmd(cmds, 0x0DU, install_name);  // LC_ID_DYLIB
    ++ncmds;
  }
  for (const std::string& dep : needed) {
    append_dylib_cmd(cmds, 0x0CU, dep);  // LC_LOAD_DYLIB
    ++ncmds;
  }

  constexpr std::uint64_t kTextBase = 0x100000000ULL;
  constexpr std::uint32_t kTextOff = 0x400U;
  constexpr std::uint32_t kTextSize = 0x100U;

  append_u32_le(cmds, 0x19U);  // LC_SEGMENT_64
  append_u32_le(cmds, 72U + 80U);
  append_fixed_str(cmds, "__TEXT", 16U);
  append_u64_le(cmds, kTextBase);
  append_u64_le(cmds, 0x1000U);
  append_u64_le(cmds, 0U);
  append_u64_le(cmds, kTextOff + kTextSize);
  append_u32_le(cmds, 5U);
  append_u32_le(cmds, 5U);
  append_u32_le(cmds, 1U);
  append_u32_le(cmds, 0U);
  append_fixed_str(cmds, "__text", 16U);
  append_fixed_str(cmds, "__TEXT", 16U);
  append_u64_le(cmds, kTextBase + kTextOff);
  append_u64_le(cmds, kTextSize);
  append_u32_le(cmds, kTextOff);
  append_u32_le(cmds, 4U);
  append_u32_le(cmds, 0U);
  append_u32_le(cmds, 0U);
  append_u32_le(cmds, 0x80000400U);
  append_u32_le(cmds, 0U);
  append_u32_le(cmds, 0U);
  append_u32_le(cmds, 0U);
  ++ncmds;

  std::vector<std::byte> strtab{std::byte{0}};
  std::vector<std::byte> symtab;
  std::uint32_t nsyms = 0;

  auto push_str = [&](const std::string& s) -> std::uint32_t {
    const std::uint32_t off = static_cast<std::uint32_t>(strtab.size());
    for (const char ch : s) {
      strtab.push_back(static_cast<std::byte>(ch));
    }
    strtab.push_back(std::byte{0});
    return off;
  };
  auto push_nlist = [&](std::uint32_t strx, std::uint8_t type, std::uint8_t sect,
                        std::uint64_t val) {
    append_u32_le(symtab, strx);
    symtab.push_back(static_cast<std::byte>(type));
    symtab.push_back(static_cast<std::byte>(sect));
    symtab.push_back(std::byte{0});
    symtab.push_back(std::byte{0});
    append_u64_le(symtab, val);
    ++nsyms;
  };
  for (const std::string& imp : imports) {
    push_nlist(push_str(imp), 0x01U, 0U, 0U);  // N_UNDF | N_EXT
  }
  for (const auto& [name, addr] : exports) {
    push_nlist(push_str(name), 0x0FU, 1U, addr);  // N_SECT | N_EXT
  }

  const std::uint32_t symoff = kTextOff + kTextSize;
  const std::uint32_t stroff = symoff + static_cast<std::uint32_t>(symtab.size());
  append_u32_le(cmds, 0x02U);  // LC_SYMTAB
  append_u32_le(cmds, 24U);
  append_u32_le(cmds, symoff);
  append_u32_le(cmds, nsyms);
  append_u32_le(cmds, stroff);
  append_u32_le(cmds, static_cast<std::uint32_t>(strtab.size()));
  ++ncmds;

  SyntheticMacho out;
  append_u32_le(out.bytes, 0xFEEDFACFU);  // MH_MAGIC_64
  append_u32_le(out.bytes, 0x01000007U);  // CPU_TYPE_X86_64
  append_u32_le(out.bytes, 3U);
  append_u32_le(out.bytes, is_dylib ? 6U : 2U);  // MH_DYLIB / MH_EXECUTE
  append_u32_le(out.bytes, ncmds);
  append_u32_le(out.bytes, static_cast<std::uint32_t>(cmds.size()));
  append_u32_le(out.bytes, 0x85U);
  append_u32_le(out.bytes, 0U);
  out.bytes.insert(out.bytes.end(), cmds.begin(), cmds.end());
  out.bytes.resize(kTextOff + kTextSize, std::byte{0x90});
  out.bytes.insert(out.bytes.end(), symtab.begin(), symtab.end());
  out.bytes.insert(out.bytes.end(), strtab.begin(), strtab.end());

  auto parsed = donkey::parse_binary(out.bytes, path);
  EXPECT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  if (parsed.has_value()) {
    out.image = std::move(parsed.value());
  }
  return out;
}

}  // namespace

TEST(Link, AMachoImportIsBoundToTheDylibTheImporterLoadsNotTheFirstExporter) {
  const SyntheticMacho consumer = make_macho_64("consumer", false, "", {"@rpath/libprovider.dylib"},
                                                {"_provided_fn", "_missing_fn"}, {});
  const SyntheticMacho other = make_macho_64("libother.dylib", true, "@rpath/libother.dylib", {},
                                             {}, {{"_provided_fn", 0x100000410ULL}});
  const SyntheticMacho provider =
      make_macho_64("libprovider.dylib", true, "@rpath/libprovider.dylib", {}, {},
                    {{"_provided_fn", 0x100000420ULL}});

  const std::vector<donkey::LinkInput> inputs{
      {&consumer.image, consumer.bytes},
      {&other.image, other.bytes},
      {&provider.image, provider.bytes},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "_provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, 2U);
  EXPECT_EQ(bound->address, 0x100000420ULL);
  EXPECT_EQ(bound->library, "@rpath/libprovider.dylib");

  const donkey::ImportBinding* missing = binding_named(result, "_missing_fn", 0);
  ASSERT_NE(missing, nullptr);
  EXPECT_EQ(missing->provider, donkey::kUnboundImport);
}

TEST(Link, AMachoImportIsNotBoundToADylibTheImporterDoesNotLoad) {
  const SyntheticMacho consumer =
      make_macho_64("consumer", false, "", {"@rpath/libprovider.dylib"}, {"_provided_fn"}, {});
  const SyntheticMacho other = make_macho_64("libother.dylib", true, "@rpath/libother.dylib", {},
                                             {}, {{"_provided_fn", 0x100000410ULL}});

  const std::vector<donkey::LinkInput> inputs{
      {&consumer.image, consumer.bytes},
      {&other.image, other.bytes},
  };
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "_provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, donkey::kUnboundImport);
  EXPECT_EQ(bound->address, 0U);
}

// The dylib ordinal is not kept, so two loaded libraries exporting one name are ambiguous.
TEST(Link, AMachoImportTwoLoadedDylibsExportIsUnbound) {
  const SyntheticMacho consumer =
      make_macho_64("consumer", false, "", {"@rpath/liba.dylib", "@rpath/libb.dylib"},
                    {"_provided_fn"}, {});
  const SyntheticMacho a = make_macho_64("liba.dylib", true, "@rpath/liba.dylib", {}, {},
                                         {{"_provided_fn", 0x100000410ULL}});
  const SyntheticMacho b = make_macho_64("libb.dylib", true, "@rpath/libb.dylib", {}, {},
                                         {{"_provided_fn", 0x100000420ULL}});
  const std::vector<donkey::LinkInput> inputs{
      {&consumer.image, consumer.bytes}, {&a.image, a.bytes}, {&b.image, b.bytes}};
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  const donkey::ImportBinding* bound = binding_named(result, "_provided_fn", 0);
  ASSERT_NE(bound, nullptr);
  EXPECT_EQ(bound->provider, donkey::kUnboundImport);
  EXPECT_EQ(result.unbound, 1U);
}

// The names are read from the slice the loader took, not from the universal header.
TEST(Link, ReadsMachoLibraryNamesFromTheLoadedSliceOfAUniversalFile) {
  const SyntheticMacho dylib = make_macho_64("liba.dylib", true, "@rpath/liba.dylib", {}, {}, {});
  std::vector<std::byte> fat;
  const auto append_be = [&](std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) {
      fat.push_back(static_cast<std::byte>(value >> shift));
    }
  };
  constexpr std::uint32_t kSliceOffset = 0x1000;
  append_be(0xCAFEBABEU);
  append_be(1U);
  append_be(0x01000007U);  // CPU_TYPE_X86_64
  append_be(3U);
  append_be(kSliceOffset);
  append_be(static_cast<std::uint32_t>(dylib.bytes.size()));
  append_be(12U);
  fat.resize(kSliceOffset);
  fat.insert(fat.end(), dylib.bytes.begin(), dylib.bytes.end());

  const auto image = donkey::parse_binary(fat, "liba.dylib");
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  const donkey::MachoLibraryNames names = donkey::read_macho_library_names(image.value(), fat);
  EXPECT_TRUE(names.has_header);
  EXPECT_EQ(names.install_name, "@rpath/liba.dylib");
}

TEST(Link, ReadsMachoInstallNameAndLoadedDylibsAndFlagsTruncatedCommands) {
  const SyntheticMacho dylib =
      make_macho_64("libprovider.dylib", true, "@rpath/libprovider.dylib",
                    {"/usr/lib/libSystem.B.dylib", "@rpath/libhelper.dylib"}, {}, {});
  const donkey::MachoLibraryNames names =
      donkey::read_macho_library_names(dylib.image, dylib.bytes);
  EXPECT_TRUE(names.has_header);
  EXPECT_TRUE(names.complete);
  EXPECT_EQ(names.install_name, "@rpath/libprovider.dylib");
  ASSERT_EQ(names.needed.size(), 2U);
  EXPECT_EQ(names.needed[0], "/usr/lib/libSystem.B.dylib");
  EXPECT_EQ(names.needed[1], "@rpath/libhelper.dylib");

  // Truncating inside the load commands sets complete = false safely.
  const std::span<const std::byte> truncated(dylib.bytes.data(), 40U);
  const donkey::MachoLibraryNames bad = donkey::read_macho_library_names(dylib.image, truncated);
  EXPECT_TRUE(bad.has_header);
  EXPECT_FALSE(bad.complete);
}
