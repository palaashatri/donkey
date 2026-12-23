#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace donkey {

struct StackStringOptions {
  std::size_t min_length = 4;
  std::size_t max_length = 512;
  std::size_t max_results = 256;
  bool scan_utf16le = true;
};

struct RecoveredStackString {
  std::uint64_t address = 0;
  std::string text;
  /// "ascii" or "utf16le".
  std::string encoding;
  std::size_t byte_length = 0;
};

/// Scan a contiguous memory buffer (such as an emulated stack/heap dump or decrypted write range)
/// rooted at `base_address` for printable ASCII and UTF-16LE string runs.
/// Bounded by `options.min_length`, `options.max_length`, and `options.max_results`.
[[nodiscard]] std::vector<RecoveredStackString> recover_stack_strings(
    std::uint64_t base_address, std::span<const std::uint8_t> bytes,
    const StackStringOptions& options = {});

}  // namespace donkey
