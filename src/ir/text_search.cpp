#include "donkey/ir/text_search.h"

#include <algorithm>
#include <cctype>
#include <vector>

namespace donkey {

namespace {

bool char_equal(char a, char b, bool case_sensitive) noexcept {
  if (case_sensitive) {
    return a == b;
  }
  return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
}

/// The Knuth-Morris-Pratt failure table: for each prefix of `needle`, the length of its
/// longest proper prefix that is also its suffix.
std::vector<std::size_t> failure_table(std::string_view needle, bool case_sensitive) {
  std::vector<std::size_t> table(needle.size(), 0);
  std::size_t k = 0;
  for (std::size_t i = 1; i < needle.size(); ++i) {
    while (k > 0 && !char_equal(needle[i], needle[k], case_sensitive)) {
      k = table[k - 1];
    }
    if (char_equal(needle[i], needle[k], case_sensitive)) {
      ++k;
    }
    table[i] = k;
  }
  return table;
}

/// The first match at or after `start`, in time linear in the text. Sets `cancelled` and gives
/// up when the token is cancelled during the scan.
std::size_t find_substring(std::string_view haystack, std::string_view needle,
                           const std::vector<std::size_t>& table, std::size_t start,
                           bool case_sensitive, const CancellationToken& token, bool& cancelled) {
  constexpr std::size_t kCancelInterval = 4096;
  std::size_t matched = 0;
  for (std::size_t pos = start; pos < haystack.size(); ++pos) {
    if ((pos - start) % kCancelInterval == 0 && token.is_cancelled()) {
      cancelled = true;
      break;
    }
    while (matched > 0 && !char_equal(haystack[pos], needle[matched], case_sensitive)) {
      matched = table[matched - 1];
    }
    if (char_equal(haystack[pos], needle[matched], case_sensitive)) {
      ++matched;
    }
    if (matched == needle.size()) {
      return pos + 1 - needle.size();
    }
  }
  return std::string_view::npos;
}

}  // namespace

Result<DecompiledTextSearchResult> search_decompiled_text(
    std::span<const DecompiledTextDocument> documents, std::string_view query,
    const DecompiledTextSearchOptions& options) {
  if (query.empty()) {
    return Diagnostic::make(Status::InvalidInput, "text_search.empty_query",
                            "search query must not be empty");
  }
  if (options.cancellation_token.is_cancelled()) {
    return Diagnostic::make(Status::Cancelled, "text_search.cancelled",
                            "decompiled-text search was cancelled");
  }

  const std::vector<std::size_t> table = failure_table(query, options.case_sensitive);
  bool cancelled = false;
  DecompiledTextSearchResult out;
  for (const DecompiledTextDocument& doc : documents) {
    if (options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "text_search.cancelled",
                              "decompiled-text search was cancelled");
    }
    ++out.functions_scanned;

    std::size_t line_no = 1;
    std::size_t line_start = 0;
    const std::string_view full{doc.text};
    while (line_start <= full.size()) {
      const std::size_t nl = full.find('\n', line_start);
      const std::size_t line_end = (nl == std::string_view::npos) ? full.size() : nl;
      std::string_view line = full.substr(line_start, line_end - line_start);
      if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
      }

      std::size_t col = 0;
      while ((col = find_substring(line, query, table, col, options.case_sensitive,
                                   options.cancellation_token, cancelled)) !=
             std::string_view::npos) {
        if (out.hits.size() >= options.max_hits) {
          out.truncated = true;
          return out;
        }
        DecompiledTextHit hit;
        hit.function_address = doc.function_address;
        hit.function_name = doc.function_name;
        hit.line = line_no;
        hit.column = col;
        const std::size_t len = std::min(line.size(), options.max_line_length);
        hit.snippet = std::string(line.substr(0, len));
        out.hits.push_back(std::move(hit));
        col += query.size();
      }

      if (cancelled || options.cancellation_token.is_cancelled()) {
        return Diagnostic::make(Status::Cancelled, "text_search.cancelled",
                                "decompiled-text search was cancelled");
      }

      if (nl == std::string_view::npos) {
        break;
      }
      line_start = nl + 1;
      ++line_no;
    }
  }

  return out;
}

}  // namespace donkey
