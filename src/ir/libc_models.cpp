#include "donkey/ir/libc_models.h"

#include <algorithm>
#include <array>
#include <limits>
#include <string>
#include <vector>

namespace donkey {
namespace {

constexpr std::array<LibcArgument, 1> kP{LibcArgument::Pointer};
constexpr std::array<LibcArgument, 2> kPP{LibcArgument::Pointer, LibcArgument::Pointer};
constexpr std::array<LibcArgument, 2> kPS{LibcArgument::Pointer, LibcArgument::Size};
constexpr std::array<LibcArgument, 2> kPI{LibcArgument::Pointer, LibcArgument::Int};
constexpr std::array<LibcArgument, 3> kPIS{LibcArgument::Pointer, LibcArgument::Int,
                                           LibcArgument::Size};
constexpr std::array<LibcArgument, 3> kPPS{LibcArgument::Pointer, LibcArgument::Pointer,
                                           LibcArgument::Size};

// In name order (find_libc_model searches it in order).
constexpr std::array<LibcModel, 27> kModels{{
    {"memchr", kPIS},        {"memcmp", kPPS, true}, {"memcpy", kPPS}, {"memmove", kPPS},
    {"mempcpy", kPPS},       {"memrchr", kPIS},      {"memset", kPIS}, {"rawmemchr", kPI},
    {"stpcpy", kPP},         {"stpncpy", kPPS},      {"strcat", kPP},  {"strchr", kPI},
    {"strchrnul", kPI},      {"strcmp", kPP, true},  {"strcpy", kPP},  {"strcspn", kPP},
    {"strlcat", kPPS},       {"strlcpy", kPPS},      {"strlen", kP},   {"strncat", kPPS},
    {"strncmp", kPPS, true}, {"strncpy", kPPS},      {"strnlen", kPS}, {"strpbrk", kPP},
    {"strrchr", kPI},        {"strspn", kPP},        {"strstr", kPP},
}};

/// Byte access for one model run: every access is one step, and the first failure is kept.
class Bytes {
 public:
  Bytes(IrEvalMemory& memory, std::size_t& steps, std::size_t max_steps)
      : memory_(memory), steps_(steps), max_steps_(max_steps) {}

  bool read(std::uint64_t address, std::uint8_t& value) {
    if (!step()) {
      return false;
    }
    std::uint64_t v = 0;
    if (!memory_.read(address, 1, v)) {
      return fail("ir.eval_memory", "the C function reads unmapped memory");
    }
    value = static_cast<std::uint8_t>(v);
    return true;
  }

  bool write(std::uint64_t address, std::uint8_t value) {
    if (!step()) {
      return false;
    }
    if (!memory_.write(address, 1, value)) {
      return fail("ir.eval_memory", "the C function writes unmapped or read-only memory");
    }
    return true;
  }

  bool fail(const char* code, std::string message) {
    if (code_ == nullptr) {
      code_ = code;
      message_ = std::move(message);
    }
    return false;
  }

  [[nodiscard]] Result<std::uint64_t> error() const {
    return make_error<std::uint64_t>(Status::Unsupported,
                                     code_ != nullptr ? code_ : "ir.eval_model", message_);
  }

 private:
  bool step() {
    if (steps_ >= max_steps_) {
      return fail("ir.eval_step_limit", "the step limit was reached inside a C function");
    }
    ++steps_;
    return true;
  }

  IrEvalMemory& memory_;
  std::size_t& steps_;
  std::size_t max_steps_;
  const char* code_ = nullptr;
  std::string message_;
};

/// Whether [a, a + na) and [b, b + nb) share a byte, counting a range that wraps around the
/// address space as overlapping conservatively.
bool overlap_ranges(std::uint64_t a, std::uint64_t na, std::uint64_t b, std::uint64_t nb) {
  if (na == 0 || nb == 0) {
    return false;
  }
  constexpr std::uint64_t kMax = std::numeric_limits<std::uint64_t>::max();
  if (a > kMax - (na - 1) || b > kMax - (nb - 1)) {
    return true;
  }
  return a < b ? (b - a < na) : (a - b < nb);
}

/// Whether [a, a + n) and [b, b + n) share a byte (n > 0).
bool overlap(std::uint64_t a, std::uint64_t b, std::uint64_t n) {
  return overlap_ranges(a, n, b, n);
}

/// The bytes of the NUL-terminated set at `set`, as a membership table.
bool read_set(Bytes& bytes, std::uint64_t set, std::array<bool, 256>& in) {
  in.fill(false);
  for (std::uint64_t i = 0;; ++i) {
    std::uint8_t c = 0;
    if (!bytes.read(set + i, c)) {
      return false;
    }
    if (c == 0) {
      return true;
    }
    in[c] = true;
  }
}

}  // namespace

const LibcModel* find_libc_model(std::string_view name) noexcept {
  for (const LibcModel& model : kModels) {
    if (model.name == name) {
      return &model;
    }
  }
  return nullptr;
}

std::span<const LibcModel> libc_models() noexcept {
  return kModels;
}

Result<std::uint64_t> run_libc_model(const LibcModel& model,
                                     std::span<const std::uint64_t> arguments, IrEvalMemory& memory,
                                     std::size_t& steps, std::size_t max_steps) {
  if (arguments.size() != model.arguments.size()) {
    return make_error<std::uint64_t>(
        Status::InvalidInput, "ir.eval_model",
        "the call passes another number of arguments than " + std::string(model.name) + " takes");
  }
  Bytes bytes(memory, steps, max_steps);
  const std::string_view name = model.name;
  const std::uint64_t a = arguments[0];
  const std::uint64_t b = arguments.size() > 1 ? arguments[1] : 0;
  const std::uint64_t n = arguments.size() > 2 ? arguments[2] : 0;
  std::uint8_t c = 0;

  if (name == "strlen" || name == "strnlen") {
    const bool bounded = name == "strnlen";
    std::uint64_t length = 0;
    while (!bounded || length < b) {
      if (!bytes.read(a + length, c)) {
        return bytes.error();
      }
      if (c == 0) {
        break;
      }
      ++length;
    }
    return length;
  }
  // The character memchr, strchr and strrchr search for. ISO C converts the int to (unsigned)
  // char, but C libraries differ outside ASCII: Microsoft's strrchr does not find a character whose
  // int has bits above the low byte, where glibc's does (both measured by
  // LibcModels.AgreeWithTheHostCLibrary). Such a call is refused, not guessed.
  const auto ascii = [&](std::uint64_t value) {
    if (value > 0x7f) {
      bytes.fail("ir.eval_model",
                 std::string(name) + " of a character outside ASCII: C libraries differ there");
      return false;
    }
    return true;
  };
  const auto safe_addr = [&](std::uint64_t base, std::uint64_t offset, std::uint64_t& out) {
    if (offset > std::numeric_limits<std::uint64_t>::max() - base) {
      bytes.fail("ir.eval_memory", std::string(name) + " address wraps past 64-bit address space");
      return false;
    }
    out = base + offset;
    return true;
  };
  if (name == "memchr") {
    if (!ascii(b)) {
      return bytes.error();
    }
    const auto wanted = static_cast<std::uint8_t>(b);
    for (std::uint64_t i = 0; i < n; ++i) {
      if (!bytes.read(a + i, c)) {
        return bytes.error();
      }
      if (c == wanted) {
        return a + i;
      }
    }
    return std::uint64_t{0};
  }
  if (name == "memrchr") {
    if (!ascii(b)) {
      return bytes.error();
    }
    if (n == 0) {
      return std::uint64_t{0};
    }
    std::uint64_t last_addr = 0;
    if (!safe_addr(a, n - 1, last_addr)) {
      return bytes.error();
    }
    const auto wanted = static_cast<std::uint8_t>(b);
    for (std::uint64_t i = n; i > 0; --i) {
      const std::uint64_t addr = a + (i - 1);
      if (!bytes.read(addr, c)) {
        return bytes.error();
      }
      if (c == wanted) {
        return addr;
      }
    }
    return std::uint64_t{0};
  }
  if (name == "rawmemchr") {
    if (!ascii(b)) {
      return bytes.error();
    }
    const auto wanted = static_cast<std::uint8_t>(b);
    for (std::uint64_t i = 0;; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      if (c == wanted) {
        return addr;
      }
    }
  }
  if (name == "strchrnul") {
    if (!ascii(b)) {
      return bytes.error();
    }
    const auto wanted = static_cast<std::uint8_t>(b);
    for (std::uint64_t i = 0;; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      if (c == wanted || c == 0) {
        return addr;
      }
    }
  }
  if (name == "strchr" || name == "strrchr") {
    if (!ascii(b)) {
      return bytes.error();
    }
    const auto wanted = static_cast<std::uint8_t>(b);
    const bool last = name == "strrchr";
    std::uint64_t found = 0;
    for (std::uint64_t i = 0;; ++i) {
      if (!bytes.read(a + i, c)) {
        return bytes.error();
      }
      if (c == wanted) {
        found = a + i;
        if (!last) {
          return found;
        }
      }
      if (c == 0) {
        return found;  // the terminator is part of the string: strchr(s, 0) finds it
      }
    }
  }
  if (name == "strcmp" || name == "strncmp" || name == "memcmp") {
    // The sign of the first difference, as unsigned bytes: the int -1, 0 or 1 (a sign-only model).
    const bool bounded = name != "strcmp";
    const bool strings = name != "memcmp";
    constexpr std::uint64_t kMinusOne = 0xffff'ffffU;  // the int -1, as its 32 bits
    for (std::uint64_t i = 0; !bounded || i < n; ++i) {
      std::uint8_t d = 0;
      if (!bytes.read(a + i, c) || !bytes.read(b + i, d)) {
        return bytes.error();
      }
      if (c != d) {
        return c < d ? kMinusOne : std::uint64_t{1};
      }
      if (strings && c == 0) {
        break;
      }
    }
    return std::uint64_t{0};
  }
  if (name == "strspn" || name == "strcspn") {
    std::array<bool, 256> in{};
    if (!read_set(bytes, b, in)) {
      return bytes.error();
    }
    const bool accept = name == "strspn";
    for (std::uint64_t i = 0;; ++i) {
      if (!bytes.read(a + i, c)) {
        return bytes.error();
      }
      if (c == 0 || in[c] != accept) {
        return i;
      }
    }
  }
  if (name == "strpbrk") {
    std::array<bool, 256> in{};
    if (!read_set(bytes, b, in)) {
      return bytes.error();
    }
    for (std::uint64_t i = 0;; ++i) {
      if (!bytes.read(a + i, c)) {
        return bytes.error();
      }
      if (c == 0) {
        return std::uint64_t{0};
      }
      if (in[c]) {
        return a + i;
      }
    }
  }
  if (name == "strstr") {
    std::vector<std::uint8_t> needle;
    for (std::uint64_t i = 0;; ++i) {
      if (!bytes.read(b + i, c)) {
        return bytes.error();
      }
      if (c == 0) {
        break;
      }
      needle.push_back(c);
    }
    if (needle.empty()) {
      return a;
    }
    std::vector<std::size_t> lps(needle.size(), 0);
    for (std::size_t i = 1, j = 0; i < needle.size(); ++i) {
      while (j > 0 && needle[i] != needle[j]) {
        j = lps[j - 1];
      }
      if (needle[i] == needle[j]) {
        ++j;
      }
      lps[i] = j;
    }
    std::size_t j = 0;
    for (std::uint64_t i = 0;; ++i) {
      if (!bytes.read(a + i, c)) {
        return bytes.error();
      }
      if (c == 0) {
        return std::uint64_t{0};
      }
      while (j > 0 && c != needle[j]) {
        j = lps[j - 1];
      }
      if (c == needle[j]) {
        ++j;
        if (j == needle.size()) {
          return a + i + 1 - needle.size();
        }
      }
    }
  }
  if (name == "strcpy" || name == "stpcpy") {
    std::vector<std::uint8_t> buffer;
    for (std::uint64_t i = 0;; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(b, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      buffer.push_back(c);
      if (c == 0) {
        break;
      }
    }
    if (overlap_ranges(a, buffer.size(), b, buffer.size())) {
      bytes.fail("ir.eval_model", std::string(name) + " of overlapping bytes is undefined");
      return bytes.error();
    }
    for (std::uint64_t i = 0; i < buffer.size(); ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.write(addr, buffer[i])) {
        return bytes.error();
      }
    }
    return name == "stpcpy" ? a + (buffer.size() - 1) : a;
  }
  if (name == "strncpy" || name == "stpncpy") {
    std::vector<std::uint8_t> buffer;
    bool saw_nul = false;
    for (std::uint64_t i = 0; i < n; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(b, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      buffer.push_back(c);
      if (c == 0) {
        saw_nul = true;
        break;
      }
    }
    if (overlap_ranges(a, n, b, buffer.size())) {
      bytes.fail("ir.eval_model", std::string(name) + " of overlapping bytes is undefined");
      return bytes.error();
    }
    std::uint64_t stpncpy_ret = 0;
    if (name == "stpncpy") {
      const std::uint64_t copied = saw_nul ? buffer.size() - 1 : buffer.size();
      if (!safe_addr(a, copied, stpncpy_ret)) {
        return bytes.error();
      }
    }
    for (std::uint64_t i = 0; i < buffer.size(); ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.write(addr, buffer[i])) {
        return bytes.error();
      }
    }
    for (std::uint64_t i = buffer.size(); i < n; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.write(addr, 0)) {
        return bytes.error();
      }
    }
    return name == "stpncpy" ? stpncpy_ret : a;
  }
  if (name == "strlcpy") {
    std::vector<std::uint8_t> buffer;
    for (std::uint64_t i = 0;; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(b, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      buffer.push_back(c);
      if (c == 0) {
        break;
      }
    }
    const std::uint64_t src_len = buffer.size() - 1;
    if (n == 0) {
      return src_len;
    }
    const std::uint64_t copy_len = std::min<std::uint64_t>(src_len, n - 1);
    if (overlap_ranges(a, copy_len + 1, b, buffer.size())) {
      bytes.fail("ir.eval_model", "strlcpy of overlapping bytes is undefined");
      return bytes.error();
    }
    for (std::uint64_t i = 0; i < copy_len; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.write(addr, buffer[i])) {
        return bytes.error();
      }
    }
    std::uint64_t nul_addr = 0;
    if (!safe_addr(a, copy_len, nul_addr) || !bytes.write(nul_addr, 0)) {
      return bytes.error();
    }
    return src_len;
  }
  if (name == "strlcat") {
    std::uint64_t dlen = 0;
    while (dlen < n) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, dlen, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      if (c == 0) {
        break;
      }
      ++dlen;
    }
    std::vector<std::uint8_t> buffer;
    for (std::uint64_t i = 0;; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(b, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      buffer.push_back(c);
      if (c == 0) {
        break;
      }
    }
    const std::uint64_t src_len = buffer.size() - 1;
    if (dlen > std::numeric_limits<std::uint64_t>::max() - src_len) {
      bytes.fail("ir.eval_model", "strlcat return length overflows 64-bit size_t");
      return bytes.error();
    }
    if (dlen == n) {
      return dlen + src_len;
    }
    const std::uint64_t copy_len = std::min<std::uint64_t>(src_len, n - dlen - 1);
    if (overlap_ranges(a, dlen + copy_len + 1, b, buffer.size())) {
      bytes.fail("ir.eval_model", "strlcat of overlapping bytes is undefined");
      return bytes.error();
    }
    for (std::uint64_t i = 0; i < copy_len; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, dlen + i, addr) || !bytes.write(addr, buffer[i])) {
        return bytes.error();
      }
    }
    std::uint64_t nul_addr = 0;
    if (!safe_addr(a, dlen + copy_len, nul_addr) || !bytes.write(nul_addr, 0)) {
      return bytes.error();
    }
    return dlen + src_len;
  }
  if (name == "strcat") {
    std::uint64_t dlen = 0;
    for (;; ++dlen) {
      if (!bytes.read(a + dlen, c)) {
        return bytes.error();
      }
      if (c == 0) {
        break;
      }
    }
    std::vector<std::uint8_t> buffer;
    for (std::uint64_t i = 0;; ++i) {
      if (!bytes.read(b + i, c)) {
        return bytes.error();
      }
      buffer.push_back(c);
      if (c == 0) {
        break;
      }
    }
    if (overlap_ranges(a, dlen + buffer.size(), b, buffer.size())) {
      bytes.fail("ir.eval_model", "strcat of overlapping bytes is undefined");
      return bytes.error();
    }
    for (std::uint64_t i = 0; i < buffer.size(); ++i) {
      if (!bytes.write(a + dlen + i, buffer[i])) {
        return bytes.error();
      }
    }
    return a;
  }
  if (name == "strncat") {
    std::uint64_t dlen = 0;
    for (;; ++dlen) {
      if (!bytes.read(a + dlen, c)) {
        return bytes.error();
      }
      if (c == 0) {
        break;
      }
    }
    std::vector<std::uint8_t> buffer;
    std::uint64_t src_read = 0;
    for (std::uint64_t i = 0; i < n; ++i) {
      if (!bytes.read(b + i, c)) {
        return bytes.error();
      }
      ++src_read;
      if (c == 0) {
        break;
      }
      buffer.push_back(c);
    }
    if (overlap_ranges(a, dlen + buffer.size() + 1, b, src_read)) {
      bytes.fail("ir.eval_model", "strncat of overlapping bytes is undefined");
      return bytes.error();
    }
    for (std::uint64_t i = 0; i < buffer.size(); ++i) {
      if (!bytes.write(a + dlen + i, buffer[i])) {
        return bytes.error();
      }
    }
    if (!bytes.write(a + dlen + buffer.size(), 0)) {
      return bytes.error();
    }
    return a;
  }
  if (name == "memcpy" || name == "mempcpy" || name == "memmove") {
    if ((name == "memcpy" || name == "mempcpy") && overlap(a, b, n)) {
      bytes.fail("ir.eval_model", std::string(name) + " of overlapping bytes is undefined");
      return bytes.error();
    }
    if (name == "mempcpy" && n > std::numeric_limits<std::uint64_t>::max() - a) {
      bytes.fail("ir.eval_model", "mempcpy return pointer overflows 64-bit address space");
      return bytes.error();
    }
    // Read every byte before writing any: for memmove the copy is as if through a buffer.
    std::vector<std::uint8_t> buffer;
    for (std::uint64_t i = 0; i < n; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(b, i, addr) || !bytes.read(addr, c)) {
        return bytes.error();
      }
      buffer.push_back(c);
    }
    for (std::uint64_t i = 0; i < n; ++i) {
      std::uint64_t addr = 0;
      if (!safe_addr(a, i, addr) || !bytes.write(addr, buffer[i])) {
        return bytes.error();
      }
    }
    return name == "mempcpy" ? a + n : a;
  }
  if (name == "memset") {
    for (std::uint64_t i = 0; i < n; ++i) {
      if (!bytes.write(a + i, static_cast<std::uint8_t>(b))) {
        return bytes.error();
      }
    }
    return a;
  }
  return make_error<std::uint64_t>(Status::InternalError, "ir.eval_model",
                                   "no model runs " + std::string(name));
}

}  // namespace donkey
