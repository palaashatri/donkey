#include "donkey/ir/text_search.h"

#include <algorithm>
#include <cctype>

namespace donkey {

namespace {

bool char_equal(char a, char b, bool case_sensitive) noexcept {
  if (case_sensitive) {
    return a == b;
  }
  return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
}

std::size_t find_substring(std::string_view haystack, std::string_view needle, std::size_t start,
                           bool case_sensitive) noexcept {
  if (needle.empty() || start > haystack.size() || needle.size() > haystack.size() - start) {
    return std::string_view::npos;
  }
  const std::size_t limit = haystack.size() - needle.size();
  for (std::size_t pos = start; pos <= limit; ++pos) {
    bool match = true;
    for (std::size_t j = 0; j < needle.size(); ++j) {
      if (!char_equal(haystack[pos + j], needle[j], case_sensitive)) {
        match = false;
        break;
      }
    }
    if (match) {
      return pos;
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
      while ((col = find_substring(line, query, col, options.case_sensitive)) !=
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
