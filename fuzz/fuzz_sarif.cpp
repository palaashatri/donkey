// libFuzzer entry point for the SARIF 2.1.0 reader (#257 slice 2).
// Exercises JSON decoding, SARIF numeric normalization, artifact-index resolution,
// resolved-URI storage bounding, and deterministic export round-tripping.

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

#include "donkey/project/sarif.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  donkey::SarifLimits limits;
  limits.max_bytes = 64U * 1024U;
  limits.max_runs = 8;
  limits.max_results = 1024;
  limits.max_resolved_uri_bytes = 256U * 1024U;

  const std::string_view text(reinterpret_cast<const char*>(data), size);
  const auto parsed = donkey::import_sarif(text, limits);
  if (!parsed) {
    if (parsed.diagnostic().code.rfind("sarif.", 0) != 0) {
      std::abort();
    }
    return 0;
  }
  if (parsed.value().results.size() > limits.max_results) {
    std::abort();
  }
  std::size_t uri_bytes = 0;
  for (const donkey::SarifResult& r : parsed.value().results) {
    uri_bytes += r.artifact_uri.size();
  }
  if (uri_bytes > limits.max_resolved_uri_bytes) {
    std::abort();
  }
  (void)donkey::export_sarif(parsed.value(), limits);
  return 0;
}
