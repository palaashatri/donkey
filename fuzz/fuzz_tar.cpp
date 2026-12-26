#include <cstddef>
#include <cstdint>
#include <span>

#include "donkey/binary/tar.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  donkey::TarOptions options;
  options.max_entries = 1024;
  (void)donkey::is_tar(bytes);
  (void)donkey::read_tar(bytes, options);
  return 0;
}
