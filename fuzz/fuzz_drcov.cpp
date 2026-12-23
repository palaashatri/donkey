#include <cstddef>
#include <cstdint>
#include <string_view>

#include "donkey/analysis/coverage.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::DrcovLimits limits;
  limits.max_bytes = 256U * 1024U;
  limits.max_modules = 1024U;
  limits.max_blocks = 16'384U;
  const std::string_view view(reinterpret_cast<const char*>(data), size);
  (void)donkey::parse_drcov(view, limits);
  return 0;
}
