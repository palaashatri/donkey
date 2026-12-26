#include <cstddef>
#include <cstdint>
#include <span>

#include "donkey/binary/cpio.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  donkey::CpioOptions options;
  options.max_entries = 1024;
  (void)donkey::is_cpio(bytes);
  (void)donkey::read_cpio(bytes, options);
  return 0;
}
