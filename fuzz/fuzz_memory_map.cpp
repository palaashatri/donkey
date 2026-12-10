// libFuzzer entry point for the firmware memory-map reader (G30-T3). Every
// input is read as a memory map over a fixed tiny firmware image (a valid
// vector table, so accepted maps exercise the whole loader); the harness
// asserts an accepted image's segments never wrap or overlap, stay within
// the caps, and keep every file-backed range inside the image.
//
// Build: cmake --preset fuzz-macos
// Run:   build/fuzz-macos/fuzz_memory_map tests/fuzz/corpus/memory_map -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <vector>

#include "donkey/binary/firmware.h"
#include "donkey/binary/image.h"

namespace {

std::vector<std::byte> fixed_image() {
  std::vector<std::byte> bytes(0x2000, std::byte{0});
  const auto put = [&bytes](std::size_t offset, std::uint32_t value) {
    for (unsigned b = 0; b < 4; ++b) {
      bytes[offset + b] = static_cast<std::byte>((value >> (8U * b)) & 0xFFU);
    }
  };
  put(0, 0x20008000);  // initial SP inside the seed map's RAM
  put(4, 0x08001001);  // reset handler into the seed code slice
  put(8, 0x08001101);  // one further handler
  return bytes;
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::byte> text(reinterpret_cast<const std::byte*>(data), size);
  const donkey::MemoryMapOptions options;
  const auto map = donkey::parse_memory_map(text, options);
  if (!map) {
    if (map.diagnostic().code.empty()) {
      std::abort();
    }
    return 0;
  }
  if (map.value().regions.size() > options.max_regions ||
      map.value().file_slices.size() > options.max_file_slices) {
    std::abort();
  }

  const std::vector<std::byte> bytes = fixed_image();
  donkey::LoadOptions load_options;
  load_options.memory_map = map.value();
  const auto image = donkey::parse_binary(bytes, "fuzz.bin", load_options);
  if (!image) {
    // A map the parser accepted can still refuse this particular file span
    // or vector table (fwmap.slice_past_end_of_file, fw.bad_vector_table).
    if (image.diagnostic().code.empty()) {
      std::abort();
    }
    return 0;
  }

  std::uint64_t previous_end = 0;
  bool first = true;
  for (const donkey::Segment& segment : image.value().segments) {
    if (segment.virtual_size > UINT64_MAX - segment.virtual_address) {
      std::abort();  // a segment range must not wrap
    }
    if (!first && segment.virtual_address < previous_end) {
      std::abort();  // segments are sorted and non-overlapping
    }
    if (segment.file_size > bytes.size() ||
        segment.file_offset > bytes.size() - segment.file_size) {
      std::abort();  // a file-backed segment must lie inside the image
    }
    previous_end = segment.virtual_address + segment.virtual_size;
    first = false;
  }
  for (const donkey::Section& section : image.value().sections) {
    if (!section.has_file_data) {
      continue;
    }
    if (section.file_size > bytes.size() ||
        section.file_offset > bytes.size() - section.file_size) {
      std::abort();
    }
    if (section.virtual_size > UINT64_MAX - section.address) {
      std::abort();
    }
  }
  return 0;
}
