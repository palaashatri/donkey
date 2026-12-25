#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/dyld_cache.h"
#include "donkey/binary/image.h"

// The cache fixture (tests/fixtures/dyld_cache/make_sample_dyld_cache.py) is
// hand-built; these offsets mirror its documented layout.
namespace {

constexpr std::uint64_t kMappingsOff = 0x200;
constexpr std::uint64_t kImagesOff = 0x240;
constexpr std::uint64_t kImg1Off = 0x2000;
constexpr std::uint64_t kImg2Off = 0x12000;
constexpr std::uint64_t kImg1Base = 0x100001000;
constexpr std::uint64_t kImg2Base = 0x100011000;
constexpr std::uint64_t kKernelBase = 0xFFFFFE0000804000;

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/dyld_cache/" + name;
}

std::vector<std::byte> read_fixture(const std::string& name) {
  std::ifstream file(fixture_path(name), std::ios::binary);
  EXPECT_TRUE(file.good()) << fixture_path(name);
  const std::vector<char> chars{std::istreambuf_iterator<char>(file),
                                std::istreambuf_iterator<char>()};
  std::vector<std::byte> bytes(chars.size());
  if (!chars.empty()) {
    std::memcpy(bytes.data(), chars.data(), chars.size());
  }
  return bytes;
}

void write_u32(std::vector<std::byte>& bytes, std::uint64_t offset, std::uint32_t value) {
  for (unsigned i = 0; i < 4; ++i) {
    bytes[static_cast<std::size_t>(offset) + i] =
        static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

void write_u64(std::vector<std::byte>& bytes, std::uint64_t offset, std::uint64_t value) {
  for (unsigned i = 0; i < 8; ++i) {
    bytes[static_cast<std::size_t>(offset) + i] =
        static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

const donkey::Symbol* find_symbol(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.name == name) {
      return &symbol;
    }
  }
  return nullptr;
}

bool has_diagnostic(const donkey::BinaryImage& image, const std::string& code) {
  for (const donkey::Diagnostic& diagnostic : image.diagnostics) {
    if (diagnostic.code == code) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(DyldCache, ListsBothImagesWithPathsAndAddresses) {
  const auto cache = read_fixture("dyld_shared_cache");
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_FALSE(index.value().partial) << index.value().note;
  ASSERT_EQ(index.value().mappings.size(), 2U);
  EXPECT_EQ(index.value().dyld_base_address, 0x100000000ULL);
  ASSERT_EQ(index.value().images.size(), 2U);
  EXPECT_EQ(index.value().images[0].path, "/usr/lib/libAlpha.dylib");
  EXPECT_EQ(index.value().images[0].address, kImg1Base);
  EXPECT_EQ(index.value().images[0].file_offset, kImg1Off);
  EXPECT_EQ(index.value().images[0].mod_time, 1700000000ULL);
  EXPECT_EQ(index.value().images[0].inode, 111ULL);
  EXPECT_EQ(index.value().images[1].path, "/usr/lib/libBeta.dylib");
  EXPECT_EQ(index.value().images[1].address, kImg2Base);
  EXPECT_EQ(index.value().images[1].file_offset, kImg2Off);
  EXPECT_EQ(index.value().images[1].mod_time, 1700000100ULL);
  EXPECT_EQ(index.value().images[1].inode, 222ULL);
  EXPECT_TRUE(index.value().slide_info_present);
  EXPECT_TRUE(index.value().code_signature_present);
  EXPECT_FALSE(index.value().local_symbols_present);
}

TEST(DyldCache, OpensOneImageIdenticalToTheStandaloneOne) {
  const auto cache = read_fixture("dyld_shared_cache");
  const auto opened =
      donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "/usr/lib/libAlpha.dylib");
  ASSERT_TRUE(opened.has_value()) << opened.diagnostic().message;
  const auto standalone = donkey::parse_binary(read_fixture("libalpha.dylib"));
  ASSERT_TRUE(standalone.has_value()) << standalone.diagnostic().message;

  const donkey::BinaryImage& from_cache = opened.value();
  const donkey::BinaryImage& alone = standalone.value();
  EXPECT_EQ(from_cache.format, donkey::BinaryFormat::MachO);
  EXPECT_EQ(from_cache.architecture, donkey::Architecture::X86_64);
  EXPECT_EQ(from_cache.path, "dyld_shared_cache");  // the cache's identity, not the image's
  EXPECT_EQ(from_cache.file_size, cache.size());
  EXPECT_NE(from_cache.format_detail.find("/usr/lib/libAlpha.dylib"), std::string::npos)
      << from_cache.format_detail;

  // Ground truth: same segments, sections and symbols as the standalone file.
  // The standalone file declares image-relative offsets (__TEXT fileoff 0); the
  // cache copy declares cache-absolute offsets (__TEXT fileoff == its header's
  // cache offset, the mapping translation, as a real cache builder writes
  // them). Stored offsets therefore differ by exactly the header's cache
  // offset; file_size, path and format_detail are the cache's, everything
  // else must match.
  ASSERT_EQ(from_cache.segments.size(), alone.segments.size());
  for (std::size_t i = 0; i < alone.segments.size(); ++i) {
    const auto& upto = alone.segments[i];
    const auto& got = from_cache.segments[i];
    EXPECT_EQ(got.name, upto.name);
    EXPECT_EQ(got.virtual_address, upto.virtual_address);
    EXPECT_EQ(got.virtual_size, upto.virtual_size);
    EXPECT_EQ(got.file_size, upto.file_size);
    EXPECT_EQ(got.readable, upto.readable);
    EXPECT_EQ(got.writable, upto.writable);
    EXPECT_EQ(got.executable, upto.executable);
    EXPECT_EQ(got.file_offset, upto.file_offset + kImg1Off);
  }
  ASSERT_EQ(from_cache.sections.size(), alone.sections.size());
  for (std::size_t i = 0; i < alone.sections.size(); ++i) {
    const auto& upto = alone.sections[i];
    const auto& got = from_cache.sections[i];
    EXPECT_EQ(got.name, upto.name);
    EXPECT_EQ(got.address, upto.address);
    EXPECT_EQ(got.virtual_size, upto.virtual_size);
    EXPECT_EQ(got.file_size, upto.file_size);
    if (upto.has_file_data && upto.file_size != 0) {
      EXPECT_EQ(got.file_offset, upto.file_offset + kImg1Off);
    }
  }
  ASSERT_EQ(from_cache.symbols.size(), alone.symbols.size());
  for (std::size_t i = 0; i < alone.symbols.size(); ++i) {
    EXPECT_EQ(from_cache.symbols[i].name, alone.symbols[i].name);
    EXPECT_EQ(from_cache.symbols[i].address, alone.symbols[i].address);
    EXPECT_EQ(from_cache.symbols[i].kind, alone.symbols[i].kind);
  }
  // The opened image must address its own bytes inside the cache.
  const auto offset = from_cache.va_to_file_offset(kImg1Base + 0x200);
  ASSERT_TRUE(offset.has_value()) << offset.diagnostic().message;
  EXPECT_EQ(offset.value(), kImg1Off + 0x200);
}

TEST(DyldCache, OpensTheSecondImageByIndexSelector) {
  const auto cache = read_fixture("dyld_shared_cache");
  const auto second = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#1");
  ASSERT_TRUE(second.has_value()) << second.diagnostic().message;
  EXPECT_EQ(second.value().architecture, donkey::Architecture::AArch64);
  ASSERT_NE(find_symbol(second.value(), "_beta_func"), nullptr);
  EXPECT_EQ(find_symbol(second.value(), "_beta_func")->address, kImg2Base + 0x200);
  EXPECT_EQ(find_symbol(second.value(), "_alpha_func"), nullptr);

  const auto first = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#0");
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  ASSERT_NE(find_symbol(first.value(), "_alpha_func"), nullptr);
  EXPECT_EQ(find_symbol(first.value(), "_beta_func"), nullptr);
  EXPECT_NE(first.value().uuid, second.value().uuid);
  EXPECT_NE(first.value().image_base, second.value().image_base);

  // The path selector and the index selector name the same second image.
  const auto by_path =
      donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "/usr/lib/libBeta.dylib");
  ASSERT_TRUE(by_path.has_value()) << by_path.diagnostic().message;
  EXPECT_EQ(by_path.value().segments.size(), second.value().segments.size());
  EXPECT_EQ(by_path.value().symbols.size(), second.value().symbols.size());
  EXPECT_EQ(by_path.value().symbols.front().address, second.value().symbols.front().address);
}

TEST(DyldCache, UnknownSelectorIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  const auto index_miss = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#9");
  ASSERT_FALSE(index_miss.has_value());
  EXPECT_EQ(index_miss.diagnostic().code, "dyld_cache.image_not_found");
  const auto bad_index = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#x");
  ASSERT_FALSE(bad_index.has_value());
  EXPECT_EQ(bad_index.diagnostic().code, "dyld_cache.image_not_found");

  // Without a subcache array, an unknown path is simply not found.
  write_u32(cache, 396, 0);  // subCacheArrayCount
  const auto path_miss =
      donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "/usr/lib/libNope.dylib");
  ASSERT_FALSE(path_miss.has_value());
  EXPECT_EQ(path_miss.diagnostic().code, "dyld_cache.image_not_found");
}

TEST(DyldCache, ACacheWithoutASelectorIsNeverRaw) {
  const auto cache = read_fixture("dyld_shared_cache");
  const auto no_selector = donkey::parse_binary(cache);
  ASSERT_FALSE(no_selector.has_value());
  EXPECT_EQ(no_selector.diagnostic().code, "dyld_cache.needs_image");

  const auto from_disk = donkey::load_binary_file(fixture_path("dyld_shared_cache"));
  ASSERT_FALSE(from_disk.has_value());
  EXPECT_EQ(from_disk.diagnostic().code, "dyld_cache.needs_image");

  donkey::LoadOptions options;
  options.dyld_image = "#0";
  const auto loaded = donkey::load_binary_file(fixture_path("dyld_shared_cache"), options);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  EXPECT_EQ(loaded.value().format, donkey::BinaryFormat::MachO);
  ASSERT_NE(find_symbol(loaded.value(), "_alpha_func"), nullptr);

  // A selector on a file that is not a cache is refused, not ignored.
  const auto wrong_file =
      donkey::parse_binary(read_fixture("libalpha.dylib"), "libalpha.dylib", options);
  ASSERT_FALSE(wrong_file.has_value());
  EXPECT_EQ(wrong_file.diagnostic().code, "dyld_cache.bad_magic");
}

TEST(DyldCache, TruncatedHeaderIsRefused) {
  const auto cache = read_fixture("dyld_shared_cache");
  const std::span<const std::byte> head(cache.data(), 20);
  const auto index = donkey::read_dyld_cache_index(head);
  ASSERT_FALSE(index.has_value());
  EXPECT_EQ(index.diagnostic().code, "dyld_cache.truncated_header");

  auto bad_magic = cache;
  bad_magic[0] = static_cast<std::byte>('X');
  const auto refused = donkey::read_dyld_cache_index(bad_magic);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "dyld_cache.bad_magic");

  auto huge_header = cache;
  write_u32(huge_header, 16, 0xFFFFFFF0U);  // mappingOffset past end of file
  const auto truncated = donkey::read_dyld_cache_index(huge_header);
  ASSERT_FALSE(truncated.has_value());
  EXPECT_EQ(truncated.diagnostic().code, "dyld_cache.truncated_header");
}

TEST(DyldCache, MappingPastEndOfFileIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  write_u64(cache, kMappingsOff + 16, cache.size() - 0x10);
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_FALSE(index.has_value());
  EXPECT_EQ(index.diagnostic().code, "dyld_cache.bad_mapping");
}

TEST(DyldCache, UnterminatedImagePathIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  // Point the second image at four 'A' bytes with no terminator to end of file.
  for (std::size_t i = cache.size() - 4; i < cache.size(); ++i) {
    cache[i] = static_cast<std::byte>('A');
  }
  write_u32(cache, kImagesOff + 32 + 24, static_cast<std::uint32_t>(cache.size() - 4));
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  ASSERT_EQ(index.value().images.size(), 1U);  // the valid prefix is kept
  EXPECT_EQ(index.value().images.front().path, "/usr/lib/libAlpha.dylib");

  const auto opened = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#1");
  ASSERT_FALSE(opened.has_value());
  EXPECT_EQ(opened.diagnostic().code, "dyld_cache.image_not_found");
}

TEST(DyldCache, WrappingMappingAddressIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  write_u64(cache, kMappingsOff, 0xFFFFFFFFFFFFF000ULL);
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_FALSE(index.has_value());
  EXPECT_EQ(index.diagnostic().code, "dyld_cache.bad_mapping");
}

TEST(DyldCache, ImageOutsideEveryMappingIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  write_u64(cache, kImagesOff + 32, 0x7FFF00000000ULL);  // second image address
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  ASSERT_EQ(index.value().images.size(), 1U);
  EXPECT_EQ(index.value().images.front().path, "/usr/lib/libAlpha.dylib");
}

TEST(DyldCache, InconsistentSegmentConventionIsRefused) {
  // __TEXT's LC_SEGMENT_64.fileoff (header + 32-byte mach_header + 40) declares
  // the cache-absolute 0x2000 in the fixture (the mapping translation of its
  // vmaddr, as a real cache builder writes it). Both the standalone
  // image-relative 0 and any other value disagree with the translation and
  // must be refused, never guess-shifted.
  for (const std::uint64_t wrong_fileoff : {0ULL, 0x1000ULL}) {
    auto cache = read_fixture("dyld_shared_cache");
    write_u64(cache, kImg1Off + 32 + 40, wrong_fileoff);
    const auto opened =
        donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "/usr/lib/libAlpha.dylib");
    ASSERT_FALSE(opened.has_value()) << "fileoff " << wrong_fileoff;
    EXPECT_EQ(opened.diagnostic().code, "dyld_cache.image_inconsistent");

    // The other image is untouched and still opens.
    const auto beta = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#1");
    ASSERT_TRUE(beta.has_value()) << beta.diagnostic().message;
  }
}

TEST(DyldCache, SegmentCoveringAnotherImageHeaderIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  // Repoint libAlpha's __DATA segment (second LC_SEGMENT_64: header + 32 +
  // 72-byte segment + 80-byte section) at libBeta's header, with vmaddr and
  // cache-absolute fileoff kept translation-consistent so the mapping check
  // alone passes. The open must still be refused: alpha's segment would
  // attribute beta's bytes (its header, in both virtual and file space) to
  // alpha, and image-info entries carry no size to bound alpha by.
  constexpr std::uint64_t kDataSegment = kImg1Off + 32 + 152;
  write_u64(cache, kDataSegment + 24, kImg2Base);  // vmaddr
  write_u64(cache, kDataSegment + 40, kImg2Off);   // fileoff (translation of kImg2Base)
  const auto opened =
      donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "/usr/lib/libAlpha.dylib");
  ASSERT_FALSE(opened.has_value());
  EXPECT_EQ(opened.diagnostic().code, "dyld_cache.image_inconsistent");

  // libBeta's own segments cover no other header and still open.
  const auto beta = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#1");
  ASSERT_TRUE(beta.has_value()) << beta.diagnostic().message;
}

TEST(DyldCache, DuplicateImageAddressStopsTheList) {
  auto cache = read_fixture("dyld_shared_cache");
  write_u64(cache, kImagesOff + 32, kImg1Base);  // second entry claims alpha's address
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  ASSERT_EQ(index.value().images.size(), 1U);
  EXPECT_EQ(index.value().images.front().path, "/usr/lib/libAlpha.dylib");
}

TEST(DyldCache, TotalPathBytesAreCapped) {
  const auto cache = read_fixture("dyld_shared_cache");
  // "/usr/lib/libAlpha.dylib" is 23 bytes, "/usr/lib/libBeta.dylib" 22: a
  // 23-byte total cap (in addition to the per-path cap) keeps the first image
  // and stops the list at the second; a 45-byte cap keeps both.
  donkey::DyldCacheOptions tight;
  tight.max_total_path_bytes = 23;
  const auto stopped = donkey::read_dyld_cache_index(cache, tight);
  ASSERT_TRUE(stopped.has_value()) << stopped.diagnostic().message;
  EXPECT_TRUE(stopped.value().partial);
  ASSERT_EQ(stopped.value().images.size(), 1U);
  EXPECT_EQ(stopped.value().images.front().path, "/usr/lib/libAlpha.dylib");

  donkey::DyldCacheOptions roomy;
  roomy.max_total_path_bytes = 45;
  const auto both = donkey::read_dyld_cache_index(cache, roomy);
  ASSERT_TRUE(both.has_value()) << both.diagnostic().message;
  EXPECT_FALSE(both.value().partial) << both.value().note;
  EXPECT_EQ(both.value().images.size(), 2U);
}

TEST(DyldCache, SubcacheEntriesAreListedAndTheirImagesUnavailable) {
  const auto cache = read_fixture("dyld_shared_cache");
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  ASSERT_EQ(index.value().subcaches.size(), 1U);
  EXPECT_EQ(index.value().subcaches.front().extension, ".test.data");
  EXPECT_EQ(index.value().subcaches.front().uuid.size(), 32U);
  EXPECT_TRUE(index.value().subcaches.front().uuid.starts_with("a0"));
  EXPECT_EQ(index.value().subcaches.front().cache_vm_offset, 0x20000ULL);

  const auto opened =
      donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "/usr/lib/libGamma.dylib");
  ASSERT_FALSE(opened.has_value());
  EXPECT_EQ(opened.diagnostic().code, "dyld_cache.subcache_unavailable");
}

TEST(DyldCache, SubcacheSuffixWithBackslashIsRefused) {
  auto cache = read_fixture("dyld_shared_cache");
  ASSERT_GT(cache.size(), 396U);
  std::uint32_t subcache_offset = 0;
  for (unsigned i = 0; i < 4; ++i) {
    subcache_offset |= static_cast<std::uint32_t>(std::to_integer<unsigned char>(cache.at(392 + i)))
                       << (8U * i);
  }
  ASSERT_NE(subcache_offset, 0U);
  ASSERT_GT(cache.size(), static_cast<std::size_t>(subcache_offset) + 24U);
  cache.at(static_cast<std::size_t>(subcache_offset) + 24U) = static_cast<std::byte>('\\');
  const auto index = donkey::read_dyld_cache_index(cache);
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  EXPECT_TRUE(index.value().partial);
  EXPECT_TRUE(index.value().subcaches.empty());
  EXPECT_NE(index.value().note.find("subcache 0:"), std::string::npos);
}

TEST(DyldCache, SlideInfoIsReportedNotApplied) {
  const auto cache = read_fixture("dyld_shared_cache");
  const auto opened = donkey::parse_dyld_cache_image(cache, "dyld_shared_cache", "#0");
  ASSERT_TRUE(opened.has_value()) << opened.diagnostic().message;
  EXPECT_TRUE(opened.value().partial);
  EXPECT_TRUE(has_diagnostic(opened.value(), "dyld_cache.slide_not_applied"));
  // Addresses stay the stored (unslid) cache addresses.
  EXPECT_EQ(opened.value().image_base, kImg1Base);
  ASSERT_FALSE(opened.value().segments.empty());
  EXPECT_EQ(opened.value().segments.front().virtual_address, kImg1Base);
}

TEST(DyldCache, KernelCollectionOpensAsOneMachOImage) {
  const auto kernel = donkey::parse_binary(read_fixture("kernelcache"), "kernelcache");
  ASSERT_TRUE(kernel.has_value()) << kernel.diagnostic().message;
  EXPECT_EQ(kernel.value().format, donkey::BinaryFormat::MachO);
  EXPECT_EQ(kernel.value().architecture, donkey::Architecture::AArch64);
  EXPECT_EQ(kernel.value().entry_point, kKernelBase + 0x200);  // LC_MAIN, unmodified
  ASSERT_GE(kernel.value().segments.size(), 3U);
  EXPECT_EQ(kernel.value().segments.front().name, "__TEXT");
  ASSERT_NE(find_symbol(kernel.value(), "_km_start"), nullptr);
  EXPECT_EQ(find_symbol(kernel.value(), "_km_start")->address, kKernelBase + 0x200);
}
