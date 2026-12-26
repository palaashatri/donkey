#include <cstddef>
#include <cstdint>
#include <span>

#include "donkey/binary/pdb_lines.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::PdbLineLimits limits;
  limits.max_bytes = 256U * 1024U;
  limits.max_subsections = 256;
  limits.max_file_checksums = 512;
  limits.max_entries = 16'384;
  limits.max_string_bytes = 64U * 1024U;
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  (void)donkey::parse_codeview_c13_lines(bytes, {}, limits);
  return 0;
}
