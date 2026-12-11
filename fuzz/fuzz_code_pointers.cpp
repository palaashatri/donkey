// libFuzzer entry point for the code pointers stored in data (G24-T2,
// donkey/binary/code_pointers.h). The input is both the file bytes and the layout: it is cut into
// a .text, a .data and a relocation table (ELF `.rela.dyn` or PE `.reloc`, by the first byte), and
// a `.dynsym` for symbolic ELF relocations. The harness asserts that the reader never crashes and
// that every entry it returns names executable code from a non-executable place, within the
// entry cap.
//
// Build: cmake -DDONKEY_BUILD_FUZZERS=ON with clang (see CMakeLists.txt)
// Run:   build/fuzz-clang/fuzz_code_pointers <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <vector>

#include "donkey/binary/code_pointers.h"
#include "donkey/binary/image.h"

namespace {

donkey::Section section(const char* name, std::uint64_t address, std::uint64_t offset,
                        std::uint64_t size, bool executable) {
  donkey::Section out;
  out.name = name;
  out.address = address;
  out.file_offset = offset;
  out.file_size = size;
  out.virtual_size = size;
  out.executable = executable;
  out.readable = true;
  out.has_file_data = true;
  return out;
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  constexpr std::size_t kMaxFuzzInput = 1U << 16;
  constexpr std::size_t kMaxEntries = 4096;
  if (size < 0x40 || size > kMaxFuzzInput) {
    return 0;
  }
  const std::span<const std::byte> file(reinterpret_cast<const std::byte*>(data), size);
  const std::size_t third = size / 3;
  donkey::BinaryImage image;
  image.format = (data[0] & 1U) != 0 ? donkey::BinaryFormat::Elf : donkey::BinaryFormat::Pe;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = (data[0] & 2U) != 0 ? 64 : 32;
  image.endian = (data[0] & 4U) != 0 ? donkey::Endian::Big : donkey::Endian::Little;
  image.image_base = 0x400000;
  image.entry_point = 0x1000 + image.image_base;
  image.file_size = size;
  image.sections.push_back(section(".text", image.image_base + 0x1000, 0, third, true));
  image.sections.push_back(section(".data", image.image_base + 0x10000, third, third, false));
  if (image.format == donkey::BinaryFormat::Elf) {
    image.sections.push_back(
        section(".rela.dyn", image.image_base + 0x20000, 2 * third, size - 2 * third, false));
    // Symbolic relocations read .dynsym: the first bytes of the input, as an alias.
    image.sections.push_back(section(".dynsym", image.image_base + 0x30000, 0, third, false));
  } else {
    image.sections.push_back(
        section(".reloc", image.image_base + 0x20000, 2 * third, size - 2 * third, false));
  }
  const donkey::CodePointerScan scan = donkey::read_code_pointers(image, file, kMaxEntries);
  if (scan.pointers.size() > kMaxEntries) {
    std::abort();
  }
  for (const donkey::CodePointer& pointer : scan.pointers) {
    if (!image.is_executable_address(pointer.address) ||
        image.is_executable_address(pointer.place)) {
      std::abort();
    }
    if (pointer.source != donkey::CodePointerSource::Word &&
        pointer.source != donkey::CodePointerSource::Relocation) {
      std::abort();
    }
  }
  return 0;
}
