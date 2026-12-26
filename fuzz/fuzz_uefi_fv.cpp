#include <cstddef>
#include <cstdint>
#include <span>

#include "donkey/binary/uefi_fv.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::UefiFvLimits limits;
  limits.max_bytes = 256U * 1024U;
  limits.max_volumes = 16;
  limits.max_files = 256;
  limits.max_block_map_entries = 64;
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  (void)donkey::parse_uefi_fv(bytes, limits);
  (void)donkey::scan_uefi_fvs(bytes, limits);
  return 0;
}
