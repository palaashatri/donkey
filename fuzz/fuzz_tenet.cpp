#include <cstddef>
#include <cstdint>
#include <string_view>

#include "donkey/debug/trace.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::debug::TraceLimits limits;
  limits.max_bytes = 256U * 1024U;
  limits.max_steps = 4096U;
  const std::string_view view(reinterpret_cast<const char*>(data), size);
  (void)donkey::debug::parse_tenet_trace(view, limits, {});
  return 0;
}
