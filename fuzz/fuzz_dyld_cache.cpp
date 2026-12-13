// libFuzzer entry point for the dyld shared cache reader (G30-T2). Every input is
// read as a dyld cache index; when the index is accepted, image 0 and the last
// image are opened. The harness asserts that an accepted index stays within the
// reader's caps and names only bytes inside the input, and that every segment,
// section and function-starts range of an opened image lies inside the input.
//
// Build: cmake --preset fuzz-macos
// Run:   build/fuzz-macos/fuzz_dyld_cache tests/fuzz/corpus/dyld_cache -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>

#include "donkey/binary/dyld_cache.h"

namespace {

void check_image(const donkey::BinaryImage& image, std::uint64_t input_size) {
  for (const donkey::Segment& segment : image.segments) {
    if (segment.file_size > input_size || segment.file_offset > input_size - segment.file_size) {
      std::abort();  // a segment must lie inside the cache
    }
  }
  for (const donkey::Section& section : image.sections) {
    if (section.has_file_data &&
        (section.file_size > input_size || section.file_offset > input_size - section.file_size)) {
      std::abort();  // a file-backed section must lie inside the cache
    }
  }
  if (image.function_starts_size > input_size ||
      image.function_starts_offset > input_size - image.function_starts_size) {
    std::abort();
  }
  if (image.file_size != input_size) {
    std::abort();  // an opened cache image reports the cache's size
  }
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  const donkey::DyldCacheOptions options;
  const auto index = donkey::read_dyld_cache_index(bytes, options);
  if (!index) {
    if (index.diagnostic().code.empty()) {
      std::abort();
    }
    return 0;
  }
  if (index.value().mappings.size() > options.max_mappings ||
      index.value().images.size() > options.max_images ||
      index.value().subcaches.size() > options.max_subcaches) {
    std::abort();
  }
  for (const donkey::DyldCacheMapping& mapping : index.value().mappings) {
    if (mapping.file_offset > size || mapping.size > size - mapping.file_offset) {
      std::abort();  // a mapping must lie inside the cache
    }
  }
  std::uint64_t total_path_bytes = 0;
  for (const donkey::DyldCacheImageInfo& image : index.value().images) {
    if (image.file_offset >= size) {
      std::abort();  // an image header offset must lie inside the cache
    }
    total_path_bytes += image.path.size();
    if (total_path_bytes > options.max_total_path_bytes) {
      std::abort();  // retained path bytes stay within the total cap
    }
  }
  if (!index.value().images.empty()) {
    const auto open = [&](std::string selector) {
      const auto image = donkey::parse_dyld_cache_image(bytes, "cache", selector, options);
      if (!image) {
        if (image.diagnostic().code.empty()) {
          std::abort();
        }
        return;
      }
      check_image(image.value(), size);
    };
    open("#0");
    open("#" + std::to_string(index.value().images.size() - 1));
  }
  return 0;
}
