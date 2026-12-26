#include "donkey/ir/stack_strings.h"

namespace donkey {

namespace {

bool is_printable_ascii(std::uint8_t b) noexcept {
  return (b >= 0x20U && b <= 0x7EU) || b == '\t';
}

}  // namespace

std::vector<RecoveredStackString> recover_stack_strings(std::uint64_t base_address,
                                                        std::span<const std::uint8_t> bytes,
                                                        const StackStringOptions& options) {
  std::vector<RecoveredStackString> out;
  if (options.min_length == 0 || options.max_results == 0 || options.max_length == 0) {
    return out;
  }

  std::size_t i = 0;
  while (i < bytes.size() && out.size() < options.max_results) {
    // Check UTF-16LE printable ASCII run first when enabled (e.g. 'H', 0, 'i', 0, ...).
    if (options.scan_utf16le && i + 1 < bytes.size() && is_printable_ascii(bytes[i]) &&
        bytes[i + 1] == 0x00U) {
      std::size_t j = i;
      std::string text;
      while (j + 1 < bytes.size() && is_printable_ascii(bytes[j]) && bytes[j + 1] == 0x00U &&
             text.size() < options.max_length) {
        text.push_back(static_cast<char>(bytes[j]));
        j += 2;
      }
      if (text.size() >= options.min_length) {
        out.push_back(RecoveredStackString{base_address + i, std::move(text), "utf16le", j - i});
        i = j;
        continue;
      }
    }

    if (is_printable_ascii(bytes[i])) {
      std::size_t j = i;
      std::string text;
      while (j < bytes.size() && is_printable_ascii(bytes[j]) && text.size() < options.max_length) {
        text.push_back(static_cast<char>(bytes[j]));
        ++j;
      }
      if (text.size() >= options.min_length) {
        out.push_back(RecoveredStackString{base_address + i, std::move(text), "ascii", j - i});
        i = j;
        continue;
      }
      i = j;
      continue;
    }

    ++i;
  }

  return out;
}

}  // namespace donkey
