// G25-T1 step 5: the Go buildinfo reader.
//
// The real-fixture cases read the stripped Go 1.23.0 binaries in tests/fixtures/go (the same
// fixtures as gopclntab_test.cpp; PROVENANCE.md there records the section names and hashes).
// The format cases are hand-built synthetic blobs in the style of gopclntab_test.cpp, following
// Go's public debug/buildinfo layout: a 32-byte header (magic, pointer size, flags), then either
// uvarint-prefixed inline strings (1.18+) or pointers to Go string headers (pre-1.18). Synthetic
// blobs are labelled synthetic; nothing here calls a Go toolchain (CI has none).

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/gobuildinfo.h"
#include "donkey/binary/image.h"

namespace {

using donkey::Endian;

void append_bytes(std::vector<std::byte>& out, const std::string& text) {
  for (const char ch : text) {
    out.push_back(static_cast<std::byte>(static_cast<unsigned char>(ch)));
  }
}

void append_uvarint(std::vector<std::byte>& out, std::uint64_t value) {
  while (value >= 0x80U) {
    out.push_back(static_cast<std::byte>((value & 0x7FU) | 0x80U));
    value >>= 7U;
  }
  out.push_back(static_cast<std::byte>(value));
}

void put_word(std::vector<std::byte>& out, std::size_t at, std::uint64_t value, unsigned width,
              Endian endian) {
  for (unsigned i = 0; i < width; ++i) {
    const unsigned shift = endian == Endian::Big ? 8U * (width - 1U - i) : 8U * i;
    out[at + i] = static_cast<std::byte>((value >> shift) & 0xFFU);
  }
}

std::vector<std::byte> buildinfo_header(unsigned pointer_size, std::uint8_t flags) {
  std::vector<std::byte> out;
  append_bytes(out, "\xff Go buildinf:");
  out.push_back(static_cast<std::byte>(pointer_size));
  out.push_back(static_cast<std::byte>(flags));
  out.resize(32, std::byte{0});
  return out;
}

/// Wraps inner module lines in the 16-byte sentinel framing Go strips. The sentinels' bytes are
/// arbitrary in Go (only the framing positions matter), so synthetic ones do here.
std::string framed_modinfo(const std::string& inner) {
  return "0123456789abcdef" + inner + "fedcba9876543210";
}

/// A synthetic inline-form blob (Go 1.18+): the header's pointer words are zero, as the linker
/// writes them, and the version and module strings follow as uvarints.
std::vector<std::byte> inline_blob(const std::string& version, const std::string& modinfo,
                                   unsigned pointer_size = 8, std::uint8_t flags = 2) {
  std::vector<std::byte> out = buildinfo_header(pointer_size, flags);
  append_uvarint(out, version.size());
  append_bytes(out, version);
  append_uvarint(out, modinfo.size());
  append_bytes(out, modinfo);
  return out;
}

const std::string* setting_value(const donkey::GoBuildInfo& info, const std::string& key) {
  for (const donkey::GoBuildSetting& setting : info.settings) {
    if (setting.key == key) {
      return &setting.value;
    }
  }
  return nullptr;
}

void expect_setting(const donkey::GoBuildInfo& info, const std::string& key,
                    const std::string& expected) {
  const std::string* value = setting_value(info, key);
  ASSERT_NE(value, nullptr) << "missing build setting " << key;
  EXPECT_EQ(*value, expected) << "build setting " << key;
}

void check_synthetic_fields(const donkey::GoBuildInfo& info) {
  ASSERT_TRUE(info.present);
  EXPECT_EQ(info.go_version, "go1.22.0");
  EXPECT_EQ(info.path, "example.com/hello");
  EXPECT_EQ(info.main_module_path, "example.com/hello");
  EXPECT_EQ(info.main_module_version, "v1.2.3");
  EXPECT_EQ(info.main_module_sum, "h1:abc=");
  EXPECT_FALSE(info.main_module_replace.has_value());
  ASSERT_EQ(info.dependencies.size(), 1U);
  EXPECT_EQ(info.dependencies[0].path, "example.com/dep");
  EXPECT_EQ(info.dependencies[0].version, "v0.0.1");
  EXPECT_EQ(info.dependencies[0].sum, "");
  EXPECT_FALSE(info.dependencies[0].replace.has_value());
  ASSERT_EQ(info.settings.size(), 5U);
  expect_setting(info, "-buildmode", "exe");
  expect_setting(info, "GOOS", "plan9");
  expect_setting(info, "-ldflags", "-s -w");
  expect_setting(info, "weird key", "raw value");
  expect_setting(info, "-empty", "");
}

const char* kSyntheticInner =
    "path\texample.com/hello\n"
    "mod\texample.com/hello\tv1.2.3\th1:abc=\n"
    "dep\texample.com/dep\tv0.0.1\t\n"
    "build\t-buildmode=exe\n"
    "build\tGOOS=plan9\n"
    "build\t-ldflags=\"-s -w\"\n"
    "build\t`weird key`=`raw value`\n"
    "build\t-empty=\n";

struct PointerImage {
  donkey::BinaryImage image;
  std::vector<std::byte> file;
};

/// A synthetic pre-1.18 pointer-form image: the buildinfo header at VA 0x4000 points at two Go
/// string headers in a `.rodata` section at VA 0x5000, which point back at the strings.
PointerImage pointer_image(bool bad_version_pointer) {
  const std::string version = "go1.17.0";
  const std::string modinfo = framed_modinfo(kSyntheticInner);
  PointerImage out;
  out.file.assign(0x2000, std::byte{0});

  std::vector<std::byte> header = buildinfo_header(8, 0);
  put_word(header, 16, bad_version_pointer ? 0x9000U : 0x5100U, 8, Endian::Little);
  put_word(header, 24, 0x5110U, 8, Endian::Little);
  for (std::size_t i = 0; i < header.size(); ++i) {
    out.file[i] = header[i];
  }
  put_word(out.file, 0x1100, 0x5200U, 8, Endian::Little);  // version string header
  put_word(out.file, 0x1108, version.size(), 8, Endian::Little);
  put_word(out.file, 0x1110, 0x5300U, 8, Endian::Little);  // module string header
  put_word(out.file, 0x1118, modinfo.size(), 8, Endian::Little);
  for (std::size_t i = 0; i < version.size(); ++i) {
    out.file[0x1200 + i] = static_cast<std::byte>(static_cast<unsigned char>(version[i]));
  }
  for (std::size_t i = 0; i < modinfo.size(); ++i) {
    out.file[0x1300 + i] = static_cast<std::byte>(static_cast<unsigned char>(modinfo[i]));
  }

  out.image.format = donkey::BinaryFormat::Elf;
  out.image.bits = 64;
  out.image.endian = Endian::Little;
  donkey::Section buildinfo;
  buildinfo.name = ".go.buildinfo";
  buildinfo.address = 0x4000;
  buildinfo.file_offset = 0;
  buildinfo.file_size = 32;
  buildinfo.has_file_data = true;
  out.image.sections.push_back(buildinfo);
  donkey::Section rodata;
  rodata.name = ".rodata";
  rodata.address = 0x5000;
  rodata.file_offset = 0x1000;
  rodata.file_size = 0x1000;
  rodata.has_file_data = true;
  out.image.sections.push_back(rodata);
  return out;
}

}  // namespace

TEST(GoBuildInfo, ReadsTheStrippedLinuxFixture) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/go/go-linux-amd64-stripped";
  auto loaded = donkey::load_binary(path);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_gobuildinfo_of_image(loaded.value().image, loaded.value().data.span());
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::GoBuildInfo& info = read.value();
  ASSERT_TRUE(info.present);
  EXPECT_EQ(info.go_version, "go1.23.0");
  EXPECT_EQ(info.path, "donkeyfixture");
  EXPECT_EQ(info.main_module_path, "donkeyfixture");
  EXPECT_EQ(info.main_module_version, "(devel)");
  EXPECT_EQ(info.main_module_sum, "");
  ASSERT_EQ(info.settings.size(), 7U);
  expect_setting(info, "-buildmode", "exe");
  expect_setting(info, "-compiler", "gc");
  expect_setting(info, "-ldflags", "-s -w");
  expect_setting(info, "CGO_ENABLED", "0");
  expect_setting(info, "GOARCH", "amd64");
  expect_setting(info, "GOOS", "linux");
  expect_setting(info, "GOAMD64", "v1");
}

TEST(GoBuildInfo, ReadsTheStrippedDarwinFixture) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/go/go-darwin-arm64-stripped";
  auto loaded = donkey::load_binary(path);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto read = donkey::read_gobuildinfo_of_image(loaded.value().image, loaded.value().data.span());
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::GoBuildInfo& info = read.value();
  ASSERT_TRUE(info.present);
  EXPECT_EQ(info.go_version, "go1.23.0");
  EXPECT_EQ(info.path, "donkeyfixture");
  EXPECT_EQ(info.main_module_path, "donkeyfixture");
  EXPECT_EQ(info.main_module_version, "(devel)");
  ASSERT_EQ(info.settings.size(), 7U);
  expect_setting(info, "GOARCH", "arm64");
  expect_setting(info, "GOOS", "darwin");
  expect_setting(info, "GOARM64", "v8.0");
}

TEST(GoBuildInfo, ParsesASyntheticInlineBlob) {
  const auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner));
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  check_synthetic_fields(read.value());
}

TEST(GoBuildInfo, ParsesInlineBlobsOfEitherPointerSizeAndEndian) {
  const auto blob32 = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner), 4, 2);
  auto read32 = donkey::read_gobuildinfo(blob32, 4, Endian::Little);
  ASSERT_TRUE(read32.has_value()) << read32.diagnostic().message;
  check_synthetic_fields(read32.value());

  const auto blob_be = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner), 8, 3);
  auto read_be = donkey::read_gobuildinfo(blob_be, 8, Endian::Big);
  ASSERT_TRUE(read_be.has_value()) << read_be.diagnostic().message;
  check_synthetic_fields(read_be.value());
}

TEST(GoBuildInfo, BadMagicIsRefused) {
  auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner));
  blob[0] = std::byte{0x7f};
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.status(), donkey::Status::Unsupported);
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.bad_magic");
}

TEST(GoBuildInfo, UnknownFlagsAreRefused) {
  const auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner), 8, 0x82);
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.status(), donkey::Status::Unsupported);
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.unknown_flags");
}

TEST(GoBuildInfo, HeaderMismatchesAreRefused) {
  const auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner), 4, 2);
  auto wrong_pointer = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_FALSE(wrong_pointer.has_value());
  EXPECT_EQ(wrong_pointer.diagnostic().code, "gobuildinfo.bad_header");

  const auto blob_be = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner), 8, 3);
  auto wrong_endian = donkey::read_gobuildinfo(blob_be, 8, Endian::Little);
  ASSERT_FALSE(wrong_endian.has_value());
  EXPECT_EQ(wrong_endian.diagnostic().code, "gobuildinfo.bad_header");
}

TEST(GoBuildInfo, TruncatedBlobsAreRefused) {
  const auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner));
  for (const std::size_t cut : {std::size_t{20}, std::size_t{34}, std::size_t{60}}) {
    const std::vector<std::byte> short_blob(blob.begin(),
                                            blob.begin() + static_cast<std::ptrdiff_t>(cut));
    auto read = donkey::read_gobuildinfo(short_blob, 8, Endian::Little);
    ASSERT_FALSE(read.has_value()) << "cut " << cut;
    EXPECT_EQ(read.diagnostic().code, "gobuildinfo.truncated") << "cut " << cut;
  }
  // A varint that overflows 64 bits is a bad header, not a huge allocation.
  std::vector<std::byte> overflow = buildinfo_header(8, 2);
  overflow.insert(overflow.end(), 9, std::byte{0xff});
  overflow.push_back(std::byte{0x7f});
  auto read = donkey::read_gobuildinfo(overflow, 8, Endian::Little);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.bad_header");
}

TEST(GoBuildInfo, EmptyVersionIsRefused) {
  const auto blob = inline_blob("", framed_modinfo(kSyntheticInner));
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.bad_header");
}

TEST(GoBuildInfo, PointerFormIsRefusedFromASectionAlone) {
  std::vector<std::byte> blob = buildinfo_header(8, 0);
  put_word(blob, 16, 0x5100, 8, Endian::Little);
  put_word(blob, 24, 0x5110, 8, Endian::Little);
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.status(), donkey::Status::Unsupported);
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.pointer_mode");
}

TEST(GoBuildInfo, PointerFormResolvesThroughTheImage) {
  PointerImage synthetic = pointer_image(false);
  auto read = donkey::read_gobuildinfo_of_image(synthetic.image, synthetic.file);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  donkey::GoBuildInfo info = read.value();
  EXPECT_EQ(info.go_version, "go1.17.0");
  // The module fields are the synthetic inline ones; only the version differs.
  info.go_version = "go1.22.0";
  check_synthetic_fields(info);
}

TEST(GoBuildInfo, PointerFormOutsideTheSectionsIsRefused) {
  PointerImage synthetic = pointer_image(true);
  auto read = donkey::read_gobuildinfo_of_image(synthetic.image, synthetic.file);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.bad_pointer");
}

TEST(GoBuildInfo, MachOSectionIsFoundByItsComponent) {
  const auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner));
  donkey::BinaryImage macho;
  macho.format = donkey::BinaryFormat::MachO;
  macho.bits = 64;
  donkey::Section section;
  section.name = "__DATA,__go_buildinfo";
  section.address = 0x4000;
  section.file_offset = 0;
  section.file_size = blob.size();
  section.has_file_data = true;
  macho.sections.push_back(section);
  auto read = donkey::read_gobuildinfo_of_image(macho, blob);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  check_synthetic_fields(read.value());
}

TEST(GoBuildInfo, AnImageWithoutABuildinfoSectionYieldsNothing) {
  donkey::BinaryImage elf;
  elf.format = donkey::BinaryFormat::Elf;
  elf.bits = 64;
  auto read = donkey::read_gobuildinfo_of_image(elf, {});
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  EXPECT_FALSE(read.value().present);
  EXPECT_TRUE(read.value().go_version.empty());

  // A PE image has no named section for the blob, so even a section with the
  // ELF name in it yields nothing: the reader never looks inside a PE.
  const auto blob = inline_blob("go1.22.0", framed_modinfo(kSyntheticInner));
  donkey::BinaryImage pe;
  pe.format = donkey::BinaryFormat::Pe;
  pe.bits = 64;
  donkey::Section section;
  section.name = ".go.buildinfo";
  section.address = 0x4000;
  section.file_offset = 0;
  section.file_size = blob.size();
  section.has_file_data = true;
  pe.sections.push_back(section);
  auto pe_read = donkey::read_gobuildinfo_of_image(pe, blob);
  ASSERT_TRUE(pe_read.has_value()) << pe_read.diagnostic().message;
  EXPECT_FALSE(pe_read.value().present);
}

TEST(GoBuildInfo, ParsesDependenciesAndReplacements) {
  const std::string inner =
      "path\texample.com/app\n"
      "mod\texample.com/app\tv1.0.0\th1:main=\n"
      "=>\texample.com/app-fork\tv1.0.1\th1:fork=\n"
      "dep\texample.com/a\tv0.2.0\th1:aaa=\n"
      "=>\t../local-a\t\n"
      "dep\texample.com/b\tv0.3.0\n";
  const auto blob = inline_blob("go1.22.0", framed_modinfo(inner));
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
  const donkey::GoBuildInfo& info = read.value();
  ASSERT_TRUE(info.main_module_replace.has_value());
  EXPECT_EQ(info.main_module_replace->path, "example.com/app-fork");
  EXPECT_EQ(info.main_module_replace->version, "v1.0.1");
  EXPECT_EQ(info.main_module_replace->sum, "h1:fork=");
  ASSERT_EQ(info.dependencies.size(), 2U);
  EXPECT_EQ(info.dependencies[0].path, "example.com/a");
  EXPECT_EQ(info.dependencies[0].version, "v0.2.0");
  EXPECT_EQ(info.dependencies[0].sum, "h1:aaa=");
  ASSERT_TRUE(info.dependencies[0].replace.has_value());
  EXPECT_EQ(info.dependencies[0].replace->path, "../local-a");
  EXPECT_EQ(info.dependencies[0].replace->version, "");
  EXPECT_EQ(info.dependencies[0].replace->sum, "");
  EXPECT_EQ(info.dependencies[1].path, "example.com/b");
  EXPECT_EQ(info.dependencies[1].version, "v0.3.0");
  EXPECT_EQ(info.dependencies[1].sum, "");
  EXPECT_FALSE(info.dependencies[1].replace.has_value());
}

TEST(GoBuildInfo, MalformedModuleLinesAreRefused) {
  for (const char* inner : {
           "mod\tonlyonefield\n",
           "mod\ta\tb\tc\td\n",
           "dep\tonlyonefield\n",
           "dep\ta\tb\tc\td\n",
           "dep\t\tv1.0.0\n",
           "=>\texample.com/orphan\tv1.0.0\n",
           "dep\texample.com/a\tv1.0.0\n=>\texample.com/r1\tv1.0.1\n=>\texample.com/r2\tv1.0.2\n",
           "mod\texample.com/m\tv1.0.0\n=>\texample.com/r1\tv1.0.1\n=>\texample.com/r2\tv1.0.2\n",
           "dep\texample.com/a\tv1.0.0\n=>\tonlyonefield\n",
           "build\tNOEQUALS\n",
           "build\t=v\n",
       }) {
    const auto blob = inline_blob("go1.22.0", framed_modinfo(inner));
    auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
    ASSERT_FALSE(read.has_value()) << inner;
    EXPECT_EQ(read.diagnostic().code, "gobuildinfo.bad_modinfo") << inner;
  }

  std::string too_many;
  for (std::size_t i = 0; i <= donkey::kGoBuildInfoMaxDeps; ++i) {
    too_many += "dep\texample.com/d\tv0.0.1\n";
  }
  const auto blob = inline_blob("go1.22.0", framed_modinfo(too_many));
  auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
  ASSERT_FALSE(read.has_value());
  EXPECT_EQ(read.diagnostic().code, "gobuildinfo.bad_modinfo");
}

TEST(GoBuildInfo, NoModuleInformationStillCarriesTheVersion) {
  for (const std::string& modinfo : {std::string(), std::string("unframed module words")}) {
    const auto blob = inline_blob("go1.22.0", modinfo);
    auto read = donkey::read_gobuildinfo(blob, 8, Endian::Little);
    ASSERT_TRUE(read.has_value()) << read.diagnostic().message;
    EXPECT_TRUE(read.value().present);
    EXPECT_EQ(read.value().go_version, "go1.22.0");
    EXPECT_TRUE(read.value().path.empty());
    EXPECT_TRUE(read.value().settings.empty());
  }
}
