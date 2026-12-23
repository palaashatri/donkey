#include <cstddef>
#include <cstdint>
#include <span>

#include "donkey/binary/dwarf_line.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::DwarfLineLimits limits;
  limits.max_bytes = 256U * 1024U;
  limits.max_units = 256U;
  limits.max_directories = 512U;
  limits.max_files = 512U;
  limits.max_entries = 16'384U;
  limits.max_program_steps = 65'536U;
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  (void)donkey::parse_dwarf_line_tables(bytes, {}, limits);
  return 0;
}
