#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"
#include "donkey/core/status.h"

namespace donkey {

struct SarifLimits {
  std::size_t max_bytes = 16U * 1024U * 1024U;
  std::size_t max_runs = 64;
  std::size_t max_results = 100'000;
  /// Aggregate byte cap across all results' resolved `artifact_uri` strings during import.
  /// When 0, defaults to `min(max_bytes, max(1 MiB, 4 * input_bytes))`.
  std::size_t max_resolved_uri_bytes = 0;
};

struct SarifResult {
  std::string rule_id;
  /// One of "error", "warning", "note", "none".
  std::string level = "note";
  std::string message;
  std::string artifact_uri;
  std::optional<std::uint64_t> address;
  std::optional<std::uint64_t> file_offset;
};

struct SarifDocument {
  std::string tool_name = "donkey";
  std::string tool_version;
  std::string artifact_uri;
  std::string image_sha256;
  std::vector<SarifResult> results;
};

/// Convert a Donkey `Status` to an OASIS SARIF 2.1.0 result level string.
[[nodiscard]] const char* sarif_level_for_status(Status status) noexcept;

/// Build a `SarifResult` from a `Diagnostic` (carrying its code, message and optional offset).
[[nodiscard]] SarifResult sarif_result_from_diagnostic(const Diagnostic& diagnostic,
                                                       std::string_view artifact_uri = {});

/// Serialize `document` as deterministic OASIS SARIF 2.1.0 JSON (`$schema` + `version: "2.1.0"`).
[[nodiscard]] Result<std::string> export_sarif(const SarifDocument& document,
                                               const SarifLimits& limits = {});

/// Parse and validate a bounded OASIS SARIF 2.1.0 JSON document (first run's results and tool
/// metadata). Enforces size, run-count and result-count bounds.
[[nodiscard]] Result<SarifDocument> import_sarif(std::string_view json_text,
                                                 const SarifLimits& limits = {});

}  // namespace donkey
