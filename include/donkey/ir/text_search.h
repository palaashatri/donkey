#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/cancellation.h"
#include "donkey/core/result.h"

namespace donkey {

struct DecompiledTextDocument {
  std::uint64_t function_address = 0;
  std::string function_name;
  std::string text;
};

struct DecompiledTextSearchOptions {
  bool case_sensitive = false;
  std::size_t max_hits = 10'000;
  std::size_t max_line_length = 256;
  CancellationToken cancellation_token = CancellationToken::none();
};

struct DecompiledTextHit {
  std::uint64_t function_address = 0;
  std::string function_name;
  /// 1-based line number within `text`.
  std::size_t line = 0;
  /// 0-based byte offset of the match within that line.
  std::size_t column = 0;
  /// Matched line trimmed to `max_line_length`.
  std::string snippet;
};

struct DecompiledTextSearchResult {
  std::vector<DecompiledTextHit> hits;
  std::size_t functions_scanned = 0;
  bool truncated = false;
};

/// Bounded, cooperative-cancellation literal search across decompiled pseudocode texts (#266).
/// Empty queries are rejected with `Status::InvalidInput`.
[[nodiscard]] Result<DecompiledTextSearchResult> search_decompiled_text(
    std::span<const DecompiledTextDocument> documents, std::string_view query,
    const DecompiledTextSearchOptions& options = {});

}  // namespace donkey
