#include <cstddef>
#include <cstdint>
#include <string_view>

#include "donkey/project/ghidra_xml.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::GhidraXmlLimits limits;
  limits.max_bytes = 64U * 1024U;
  limits.max_depth = 16;
  limits.max_elements = 4096;
  limits.max_annotations = 4096;
  const std::string_view text(reinterpret_cast<const char*>(data), size);
  (void)donkey::parse_ghidra_xml(text, limits);
  return 0;
}
