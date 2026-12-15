// A Rust symbol demangler for the legacy scheme and the v0 scheme of RFC 2603 (G25-T2).
// Written from the public descriptions of the two schemes; no demangler's source was
// consulted. The corpus (tests/fixtures/rust) records rustfilt's output, which is the
// spelling used here. Anything outside the implemented grammar is rejected, never guessed:
// callers keep the raw name when this demangler reports an error.
//
// Legacy names are `_ZN` followed by length-prefixed elements and a final hash element
// (`h` plus 16 hex digits). The elements are joined with `::` after decoding the `$...$`
// escapes and `..`, and the hash element is dropped. V0 names are `_R` followed by a path
// in the RFC 2603 grammar; paths, types, generic and const arguments, binders and lifetimes
// are printed as they are parsed, and a back reference re-parses its target in the current
// context. Every length and offset is checked against the input and the output cap in
// `DemangleOptions` bounds every string built here.

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/binary/demangle.h"

namespace donkey {
namespace {

constexpr std::size_t kPathStart = 2;  // just after "_R" in a v0 spelling
// Parse steps one v0 name may take, counting every recursive entry (including the discarded
// impl paths of the M case and each back-reference re-parse). Depth and output caps do not
// bound the work of a name whose nodes each refer to the one before, so this bounds it.
constexpr std::size_t kMaxRustParseSteps = std::size_t{1} << 18;

bool is_digit(char c) {
  return c >= '0' && c <= '9';
}

bool is_lower_hex(char c) {
  return is_digit(c) || (c >= 'a' && c <= 'f');
}

bool is_hex_digit(char c) {
  return is_lower_hex(c) || (c >= 'A' && c <= 'F');
}

int lower_hex_value(char c) {
  if (is_digit(c)) {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return 10 + (c - 'a');
  }
  return -1;
}

/// The spelling with the one extra Mach-O leading underscore removed, or `name` unchanged.
std::string_view rust_spelling(std::string_view name) noexcept {
  if (name.size() >= 3 && name[0] == '_' && name[1] == '_' && name[2] == 'R') {
    return name.substr(1);
  }
  if (name.size() >= 4 && name[0] == '_' && name[1] == '_' && name[2] == 'Z' && name[3] == 'N') {
    return name.substr(1);
  }
  return name;
}

bool starts_with(std::string_view text, std::string_view prefix) noexcept {
  return text.size() >= prefix.size() && text.substr(0, prefix.size()) == prefix;
}

/// The legacy hash element: `h` followed by exactly 16 hex digits.
bool is_hash_element(std::string_view element) noexcept {
  if (element.size() != 17 || element[0] != 'h') {
    return false;
  }
  for (std::size_t i = 1; i < element.size(); ++i) {
    if (!is_hex_digit(element[i])) {
      return false;
    }
  }
  return true;
}

bool is_v0_path_start(char c) {
  switch (c) {
    case 'C':
    case 'M':
    case 'X':
    case 'Y':
    case 'N':
    case 'I':
    case 'B':
      return true;
    default:
      return false;
  }
}

void append_utf8(std::string& out, std::uint32_t cp) {
  if (cp < 0x80U) {
    out += static_cast<char>(cp);
  } else if (cp < 0x800U) {
    out += static_cast<char>(0xC0U | (cp >> 6U));
    out += static_cast<char>(0x80U | (cp & 0x3FU));
  } else if (cp < 0x10000U) {
    out += static_cast<char>(0xE0U | (cp >> 12U));
    out += static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU));
    out += static_cast<char>(0x80U | (cp & 0x3FU));
  } else {
    out += static_cast<char>(0xF0U | (cp >> 18U));
    out += static_cast<char>(0x80U | ((cp >> 12U) & 0x3FU));
    out += static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU));
    out += static_cast<char>(0x80U | (cp & 0x3FU));
  }
}

bool is_scalar(std::uint32_t cp) {
  return cp <= 0x10FFFFU && !(cp >= 0xD800U && cp <= 0xDFFFU);
}

/// The char-literal spelling rustfilt uses for a const char argument.
std::string char_literal(std::uint32_t cp) {
  std::string text = "'";
  switch (cp) {
    case 0:
      text += "\\0";
      break;
    case '\t':
      text += "\\t";
      break;
    case '\n':
      text += "\\n";
      break;
    case '\r':
      text += "\\r";
      break;
    case '\\':
      text += "\\\\";
      break;
    case '\'':
      text += "\\'";
      break;
    default: {
      const bool escaped =
          cp < 0x20U || (cp >= 0x7FU && cp < 0xA0U) || cp == 0x00ADU || cp == 0x2028U ||
          cp == 0x2029U || (cp >= 0x200BU && cp <= 0x200FU) || (cp >= 0x202AU && cp <= 0x202EU) ||
          (cp >= 0x2060U && cp <= 0x2064U) || cp == 0xFEFFU || (cp >= 0xE000U && cp <= 0xF8FFU) ||
          (cp >= 0xF0000U && cp <= 0xFFFFDU) || (cp >= 0x100000U && cp <= 0x10FFFEU);
      if (escaped) {
        text += "\\u{";
        const char* digits = "0123456789abcdef";
        bool started = false;
        for (int shift = 20; shift >= 0; shift -= 4) {
          const unsigned nibble = (cp >> static_cast<unsigned>(shift)) & 0xFU;
          if (nibble != 0 || started || shift == 0) {
            text += digits[nibble];
            started = true;
          }
        }
        text += "}";
      } else {
        append_utf8(text, cp);
      }
      break;
    }
  }
  text += "'";
  return text;
}

/// Punycode decoding (RFC 3492) for a v0 identifier body, where `_` stands in for the `-`
/// delimiter. Returns false on any malformed input.
bool decode_punycode(std::string_view bytes, std::string& out) {
  if (bytes.empty()) {
    return false;
  }
  const std::size_t delimiter = bytes.rfind('_');
  const std::string_view basic =
      delimiter == std::string_view::npos ? std::string_view() : bytes.substr(0, delimiter);
  const std::string_view encoded =
      delimiter == std::string_view::npos ? bytes : bytes.substr(delimiter + 1);
  std::vector<std::uint32_t> points;
  for (const char c : basic) {
    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    if (!letter && !is_digit(c) && c != '_') {
      return false;
    }
    points.push_back(static_cast<unsigned char>(c));
  }
  auto digit_value = [](char c) -> int {
    if (c >= 'a' && c <= 'z') {
      return c - 'a';
    }
    if (c >= 'A' && c <= 'Z') {
      return c - 'A';
    }
    if (is_digit(c)) {
      return 26 + (c - '0');
    }
    return -1;
  };
  auto adapt = [](std::uint64_t delta, std::uint64_t count, bool first) -> std::uint64_t {
    delta = first ? delta / 700 : delta / 2;
    delta += delta / count;
    std::uint64_t k = 0;
    while (delta > ((36 - 1) * 26) / 2) {
      delta /= 36 - 1;
      k += 36;
    }
    return k + (((36 - 1 + 1) * delta) / (delta + 38));
  };
  std::uint64_t n = 128;
  std::uint64_t i = 0;
  std::uint64_t bias = 72;
  std::size_t at = 0;
  while (at < encoded.size()) {
    const std::uint64_t old_i = i;
    std::uint64_t w = 1;
    for (std::uint64_t k = 36;; k += 36) {
      if (at >= encoded.size()) {
        return false;
      }
      const int digit = digit_value(encoded[at++]);
      if (digit < 0) {
        return false;
      }
      // `i` may not run past what a valid scalar could need; the check also caps the loop.
      const std::uint64_t cap = 0x110000ULL * (static_cast<std::uint64_t>(points.size()) + 2);
      if (w != 0 && static_cast<std::uint64_t>(digit) > (cap - (i < cap ? i : cap)) / w) {
        return false;
      }
      i += static_cast<std::uint64_t>(digit) * w;
      const std::uint64_t t = k <= bias ? 1 : (k >= bias + 26 ? 26 : k - bias);
      if (digit < static_cast<int>(t)) {
        break;
      }
      if (w > std::numeric_limits<std::uint64_t>::max() / (36 - t)) {
        return false;
      }
      w *= 36 - t;
    }
    const std::uint64_t count = points.size() + 1;
    bias = adapt(i - old_i, count, old_i == 0);
    const std::uint64_t step = i / count;
    if (step > 0x10FFFFULL - n) {
      return false;
    }
    n += step;
    if (!is_scalar(static_cast<std::uint32_t>(n))) {
      return false;
    }
    i %= count;
    points.insert(points.begin() + static_cast<std::ptrdiff_t>(i), static_cast<std::uint32_t>(n));
    ++i;
  }
  out.clear();
  for (const std::uint32_t cp : points) {
    append_utf8(out, cp);
  }
  return true;
}

// Shared suffix rule, as rustfilt spells it: a `.llvm.` suffix whose tail is all uppercase
// hex digits (or empty) is dropped, any other `.` or `@` suffix is kept verbatim.
bool llvm_suffix_dropped(std::string_view rest) {
  if (!starts_with(rest, ".llvm.")) {
    return false;
  }
  for (std::size_t i = 6; i < rest.size(); ++i) {
    const char c = rest[i];
    if (!is_digit(c) && !(c >= 'A' && c <= 'F')) {
      return false;
    }
  }
  return true;
}

class V0Parser {
 public:
  V0Parser(std::string_view input, const DemangleOptions& options)
      : in_(input), options_(options) {}

  Result<std::string> run() {
    if (in_.size() > options_.max_input_bytes) {
      return make_error<std::string>(Status::InvalidInput, "demangle.too_long",
                                     "the name is longer than the limit");
    }
    if (in_.size() < kPathStart || in_[0] != '_' || in_[1] != 'R') {
      return make_error<std::string>(Status::InvalidInput, "demangle.not_mangled",
                                     "the name does not start with _R");
    }
    pos_ = kPathStart;
    if (at_end()) {
      return make_error<std::string>(Status::InvalidInput, "demangle.syntax",
                                     "the name ends after _R");
    }
    if (is_digit(peek())) {
      return make_error<std::string>(Status::InvalidInput, "demangle.unsupported",
                                     "a versioned v0 name is not supported");
    }
    std::string out;
    if (!parse_path(out, PathCtx::Value, 0, nullptr)) {
      return error_result();
    }
    if (pos_ < in_.size() && is_v0_path_start(peek())) {
      std::string discarded;
      if (!parse_path(discarded, PathCtx::Type, 0, nullptr)) {
        return error_result();
      }
    }
    if (pos_ < in_.size()) {
      if (peek() != '.' && peek() != '@') {
        syntax("the name has text after its path");
        return error_result();
      }
      const std::string_view rest = in_.substr(pos_);
      if (!llvm_suffix_dropped(rest)) {
        if (!emit(out, rest)) {
          return error_result();
        }
      }
      pos_ = in_.size();
    }
    if (!binders_.empty() || binder_total_ != 0) {
      syntax("a binder is not closed");
      return error_result();
    }
    if (out.size() > options_.max_output_bytes) {
      return make_error<std::string>(Status::InvalidInput, "demangle.too_large",
                                     "the demangled name is longer than the limit");
    }
    return out;
  }

 private:
  enum class PathCtx : std::uint8_t { Value, Type };

  struct Failure {
    std::string code;
    std::string message;
    std::size_t offset = 0;
  };

  bool at_end() const { return pos_ >= in_.size(); }
  char peek() const { return pos_ < in_.size() ? in_[pos_] : '\0'; }
  bool at(char c) const { return !at_end() && in_[pos_] == c; }

  bool fail(std::string code, std::string message) {
    if (!failure_) {
      failure_ = Failure{std::move(code), std::move(message), pos_};
    }
    return false;
  }
  bool syntax(std::string message) { return fail("demangle.syntax", std::move(message)); }
  bool unsupported(std::string message) { return fail("demangle.unsupported", std::move(message)); }
  bool too_deep() { return fail("demangle.too_deep", "the name nests too deeply"); }
  bool too_large() {
    return fail("demangle.too_large", "the demangled name is longer than the limit");
  }

  Result<std::string> error_result() const {
    const Failure& failure = failure_.value_or(Failure{"demangle.syntax", "malformed", 0});
    return make_error<std::string>(Status::InvalidInput, failure.code, failure.message,
                                   static_cast<std::uint64_t>(failure.offset));
  }

  bool check_depth(int depth) { return depth <= options_.max_depth || too_deep(); }
  bool charge() {
    if (++work_ > kMaxRustParseSteps) {
      return fail("demangle.too_large", "the name needs more parse work than the limit");
    }
    return true;
  }

  bool emit(std::string& out, std::string_view piece) {
    if (piece.size() > options_.max_output_bytes ||
        out.size() > options_.max_output_bytes - piece.size()) {
      return too_large();
    }
    out.append(piece);
    return true;
  }

  /// A base-62 number: digits `0-9a-zA-Z` ended by `_`; no digits means 0, any other
  /// value is one more than the number the digits spell.
  bool parse_base62(std::uint64_t& value) {
    std::uint64_t numeric = 0;
    bool any = false;
    while (!at_end() && peek() != '_') {
      const char c = peek();
      std::uint64_t digit = 0;
      if (is_digit(c)) {
        digit = static_cast<std::uint64_t>(c - '0');
      } else if (c >= 'a' && c <= 'z') {
        digit = 10 + static_cast<std::uint64_t>(c - 'a');
      } else if (c >= 'A' && c <= 'Z') {
        digit = 36 + static_cast<std::uint64_t>(c - 'A');
      } else {
        return syntax("a base-62 number has a bad digit");
      }
      any = true;
      if (numeric > (std::numeric_limits<std::uint64_t>::max() - digit) / 62) {
        return syntax("a base-62 number is too large");
      }
      numeric = numeric * 62 + digit;
      ++pos_;
    }
    if (at_end()) {
      return syntax("a base-62 number is not terminated");
    }
    ++pos_;  // the `_`
    if (any && numeric == std::numeric_limits<std::uint64_t>::max()) {
      return syntax("a base-62 number is too large");
    }
    value = any ? numeric + 1 : 0;
    return true;
  }

  bool parse_disambiguator(std::uint64_t& index) {
    index = 0;
    if (!at('s')) {
      return true;
    }
    ++pos_;
    std::uint64_t value = 0;
    if (!parse_base62(value)) {
      return false;
    }
    if (value == std::numeric_limits<std::uint64_t>::max()) {
      return syntax("a disambiguator is too large");
    }
    index = value + 1;
    return true;
  }

  bool parse_decimal(std::size_t& length) {
    if (at_end() || !is_digit(peek())) {
      return syntax("an identifier has no length");
    }
    // A zero length is a single `0`: two empty identifiers in a row spell `00`, and reading
    // the digit run greedily would merge them into one.
    if (peek() == '0') {
      ++pos_;
      length = 0;
      return true;
    }
    std::uint64_t value = 0;
    while (!at_end() && is_digit(peek())) {
      value = value * 10 + static_cast<std::uint64_t>(peek() - '0');
      if (value > in_.size()) {
        return syntax("an identifier length runs past the name");
      }
      ++pos_;
    }
    length = static_cast<std::size_t>(value);
    return true;
  }

  /// An undisambiguated identifier: optional `u` Punycode marker, a decimal length, an
  /// optional `_` separator, then that many bytes.
  bool parse_undisambiguated(std::string& text) {
    bool punycode = false;
    if (at('u')) {
      punycode = true;
      ++pos_;
    }
    std::size_t length = 0;
    if (!parse_decimal(length)) {
      return false;
    }
    if (at('_')) {
      ++pos_;
    }
    if (length > in_.size() - pos_) {
      return syntax("an identifier runs past the name");
    }
    const std::string_view bytes = in_.substr(pos_, length);
    pos_ += length;
    if (punycode) {
      if (!decode_punycode(bytes, text)) {
        return syntax("a Punycode identifier does not decode");
      }
      return true;
    }
    for (const char c : bytes) {
      const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
      if (!letter && !is_digit(c) && c != '_') {
        return syntax("an identifier has a character that is not allowed");
      }
    }
    text = std::string(bytes);
    return true;
  }

  bool parse_identifier(std::string& text, std::uint64_t& disambiguator) {
    if (!parse_disambiguator(disambiguator)) {
      return false;
    }
    return parse_undisambiguated(text);
  }

  std::string lifetime_name(std::uint64_t ordinal) const {
    if (ordinal < 26) {
      std::string name = "'";
      name += static_cast<char>('a' + ordinal);
      return name;
    }
    return "'_" + std::to_string(ordinal);
  }

  bool binder_name(std::uint64_t value, std::string& name) {
    if (value == 0) {
      name = "'_";
      return true;
    }
    if (value > binder_total_) {
      return syntax("a lifetime refers to a binder that does not enclose it");
    }
    name = lifetime_name(binder_total_ - value);
    return true;
  }

  /// Enters a `G` binder if one is present, printing `for<...> `. The caller must pair a
  /// successful entry with `leave_binder`.
  bool enter_binder(std::string& out, std::uint64_t& count) {
    count = 0;
    if (!at('G')) {
      return true;
    }
    ++pos_;
    std::uint64_t value = 0;
    if (!parse_base62(value)) {
      return false;
    }
    if (value == std::numeric_limits<std::uint64_t>::max()) {
      return syntax("a binder is too large");
    }
    count = value + 1;
    const std::uint64_t old_total = binder_total_;
    if (count > std::numeric_limits<std::uint64_t>::max() - old_total) {
      return syntax("a binder is too large");
    }
    binder_total_ += count;
    binders_.push_back(count);
    if (!emit(out, "for<")) {
      return false;
    }
    for (std::uint64_t i = 0; i < count; ++i) {
      if (i != 0 && !emit(out, ", ")) {
        return false;
      }
      if (!emit(out, lifetime_name(old_total + i))) {
        return false;
      }
    }
    return emit(out, "> ");
  }

  void leave_binder(std::uint64_t count) {
    if (count == 0) {
      return;
    }
    binder_total_ -= count;
    binders_.pop_back();
  }

  bool parse_lifetime_value(std::uint64_t& value) {
    // The caller has checked the `L`.
    ++pos_;
    return parse_base62(value);
  }

  bool backref_target(std::size_t start, std::size_t& target) {
    if (!charge()) {
      return false;
    }
    std::uint64_t offset = 0;
    if (!parse_base62(offset)) {
      return false;
    }
    if (offset > static_cast<std::uint64_t>(in_.size())) {
      return syntax("a back reference runs past the name");
    }
    target = kPathStart + static_cast<std::size_t>(offset);
    if (target >= start) {
      return syntax("a back reference points at or after itself");
    }
    return true;
  }

  bool parse_impl_path(int depth) {
    std::uint64_t ignored = 0;
    if (at('s') && !parse_disambiguator(ignored)) {
      return false;
    }
    std::string discarded;
    return parse_path(discarded, PathCtx::Type, depth, nullptr);
  }

  const char* basic_spelling(char c) {
    switch (c) {
      case 'a':
        return "i8";
      case 'b':
        return "bool";
      case 'c':
        return "char";
      case 'd':
        return "f64";
      case 'e':
        return "str";
      case 'f':
        return "f32";
      case 'h':
        return "u8";
      case 'i':
        return "isize";
      case 'j':
        return "usize";
      case 'l':
        return "i32";
      case 'm':
        return "u32";
      case 'n':
        return "i128";
      case 'o':
        return "u128";
      case 's':
        return "i16";
      case 't':
        return "u16";
      case 'u':
        return "()";
      case 'v':
        return "...";
      case 'x':
        return "i64";
      case 'y':
        return "u64";
      case 'z':
        return "!";
      case 'p':
        return "_";
      default:
        return nullptr;
    }
  }

  bool parse_path(std::string& out, PathCtx ctx, int depth, bool* outermost_generic) {
    if (!charge() || !check_depth(depth)) {
      return false;
    }
    if (outermost_generic != nullptr) {
      *outermost_generic = false;
    }
    if (at_end()) {
      return syntax("a path is missing");
    }
    const std::size_t start = pos_;
    const char tag = peek();
    switch (tag) {
      case 'C': {
        ++pos_;
        std::string text;
        std::uint64_t ignored = 0;
        if (!parse_identifier(text, ignored)) {
          return false;
        }
        return emit(out, text);
      }
      case 'M': {
        ++pos_;
        if (!parse_impl_path(depth + 1)) {
          return false;
        }
        std::string self_type;
        if (!parse_type(self_type, depth + 1)) {
          return false;
        }
        return emit(out, "<") && emit(out, self_type) && emit(out, ">");
      }
      case 'X': {
        ++pos_;
        if (!parse_impl_path(depth + 1)) {
          return false;
        }
        std::string self_type;
        std::string trait;
        if (!parse_type(self_type, depth + 1) ||
            !parse_path(trait, PathCtx::Type, depth + 1, nullptr)) {
          return false;
        }
        return emit(out, "<") && emit(out, self_type) && emit(out, " as ") && emit(out, trait) &&
               emit(out, ">");
      }
      case 'Y': {
        ++pos_;
        std::string self_type;
        std::string trait;
        if (!parse_type(self_type, depth + 1) ||
            !parse_path(trait, PathCtx::Type, depth + 1, nullptr)) {
          return false;
        }
        return emit(out, "<") && emit(out, self_type) && emit(out, " as ") && emit(out, trait) &&
               emit(out, ">");
      }
      case 'N': {
        ++pos_;
        if (at_end()) {
          return syntax("a nested path has no namespace");
        }
        const char ns = peek();
        const bool upper = ns >= 'A' && ns <= 'Z';
        const bool lower = ns >= 'a' && ns <= 'z';
        if (!upper && !lower) {
          return syntax("a nested path has a bad namespace");
        }
        ++pos_;
        if (!parse_path(out, ctx, depth + 1, nullptr)) {
          return false;
        }
        std::string text;
        std::uint64_t disambiguator = 0;
        if (!parse_identifier(text, disambiguator)) {
          return false;
        }
        if (lower && text.empty()) {
          return true;  // an unnamed component in an internal namespace prints nothing
        }
        if (!emit(out, "::")) {
          return false;
        }
        const std::string index = "#" + std::to_string(disambiguator) + "}";
        if (ns == 'C') {
          if (!emit(out, "{closure")) {
            return false;
          }
          if (!text.empty() && (!emit(out, ":") || !emit(out, text))) {
            return false;
          }
          return emit(out, index);
        }
        if (ns == 'S') {
          if (!emit(out, "{shim")) {
            return false;
          }
          if (!text.empty() && (!emit(out, ":") || !emit(out, text))) {
            return false;
          }
          return emit(out, index);
        }
        if (upper) {
          const std::string head = "{" + std::string(1, ns);
          if (!emit(out, head)) {
            return false;
          }
          if (!text.empty() && (!emit(out, ":") || !emit(out, text))) {
            return false;
          }
          return emit(out, index);
        }
        return emit(out, text);
      }
      case 'I': {
        if (outermost_generic != nullptr) {
          *outermost_generic = true;
        }
        ++pos_;
        if (!parse_path(out, ctx, depth + 1, nullptr)) {
          return false;
        }
        if (!emit(out, ctx == PathCtx::Value ? "::<" : "<")) {
          return false;
        }
        bool first = true;
        while (!at('E')) {
          if (at_end()) {
            return syntax("a generic argument list is not terminated");
          }
          if (!first && !emit(out, ", ")) {
            return false;
          }
          first = false;
          if (!parse_generic_arg(out, depth + 1)) {
            return false;
          }
        }
        ++pos_;
        return emit(out, ">");
      }
      case 'B': {
        ++pos_;
        std::size_t target = 0;
        if (!backref_target(start, target)) {
          return false;
        }
        const std::size_t saved = pos_;
        pos_ = target;
        const bool ok = parse_path(out, ctx, depth + 1, outermost_generic);
        pos_ = saved;
        return ok;
      }
      default:
        return syntax("expected a path");
    }
  }

  bool parse_generic_arg(std::string& out, int depth) {
    if (!charge() || !check_depth(depth)) {
      return false;
    }
    if (at('L')) {
      std::uint64_t value = 0;
      if (!parse_lifetime_value(value)) {
        return false;
      }
      std::string name;
      if (!binder_name(value, name)) {
        return false;
      }
      return emit(out, name);
    }
    if (at('K')) {
      ++pos_;
      return parse_const(out, depth + 1);
    }
    return parse_type(out, depth + 1);
  }

  bool parse_type(std::string& out, int depth) {
    if (!charge() || !check_depth(depth)) {
      return false;
    }
    if (at_end()) {
      return syntax("a type is missing");
    }
    const std::size_t start = pos_;
    const char tag = peek();
    if (const char* spelling = basic_spelling(tag)) {
      ++pos_;
      return emit(out, spelling);
    }
    switch (tag) {
      case 'A': {
        ++pos_;
        std::string element;
        std::string length;
        if (!parse_type(element, depth + 1) || !parse_const(length, depth + 1)) {
          return false;
        }
        return emit(out, "[") && emit(out, element) && emit(out, "; ") && emit(out, length) &&
               emit(out, "]");
      }
      case 'S': {
        ++pos_;
        std::string element;
        if (!parse_type(element, depth + 1)) {
          return false;
        }
        return emit(out, "[") && emit(out, element) && emit(out, "]");
      }
      case 'T': {
        ++pos_;
        if (!emit(out, "(")) {
          return false;
        }
        bool first = true;
        std::size_t count = 0;
        while (!at('E')) {
          if (at_end()) {
            return syntax("a tuple type is not terminated");
          }
          if (!first && !emit(out, ", ")) {
            return false;
          }
          first = false;
          ++count;
          if (!parse_type(out, depth + 1)) {
            return false;
          }
        }
        ++pos_;
        if (count == 1 && !emit(out, ",")) {
          return false;
        }
        return emit(out, ")");
      }
      case 'R': {
        ++pos_;
        if (!emit(out, "&")) {
          return false;
        }
        std::string name;
        if (!reference_lifetime(name)) {
          return false;
        }
        if (!name.empty() && (!emit(out, name) || !emit(out, " "))) {
          return false;
        }
        return parse_type(out, depth + 1);
      }
      case 'Q': {
        ++pos_;
        if (!emit(out, "&")) {
          return false;
        }
        std::string name;
        if (!reference_lifetime(name)) {
          return false;
        }
        if (!name.empty() && (!emit(out, name) || !emit(out, " "))) {
          return false;
        }
        return emit(out, "mut ") && parse_type(out, depth + 1);
      }
      case 'P':
        ++pos_;
        return emit(out, "*const ") && parse_type(out, depth + 1);
      case 'O':
        ++pos_;
        return emit(out, "*mut ") && parse_type(out, depth + 1);
      case 'F':
        ++pos_;
        return parse_fn_sig(out, depth + 1);
      case 'D':
        ++pos_;
        return parse_dyn(out, depth + 1);
      case 'B': {
        ++pos_;
        std::size_t target = 0;
        if (!backref_target(start, target)) {
          return false;
        }
        const std::size_t saved = pos_;
        pos_ = target;
        const bool ok = parse_type(out, depth + 1);
        pos_ = saved;
        return ok;
      }
      case 'C':
      case 'M':
      case 'X':
      case 'Y':
      case 'N':
      case 'I':
        return parse_path(out, PathCtx::Type, depth + 1, nullptr);
      default:
        return syntax("expected a type");
    }
  }

  /// The lifetime of a reference, if one is coded: the printed name, or empty for an
  /// erased lifetime or no lifetime at all.
  bool reference_lifetime(std::string& name) {
    name.clear();
    if (!at('L')) {
      return true;
    }
    std::uint64_t value = 0;
    if (!parse_lifetime_value(value)) {
      return false;
    }
    if (value == 0) {
      return true;
    }
    return binder_name(value, name);
  }

  bool parse_fn_sig(std::string& out, int depth) {
    std::uint64_t binder = 0;
    if (!enter_binder(out, binder)) {
      return false;
    }
    bool ok = parse_fn_sig_body(out, depth);
    leave_binder(binder);
    return ok;
  }

  bool parse_fn_sig_body(std::string& out, int depth) {
    if (at('U')) {
      ++pos_;
      if (!emit(out, "unsafe ")) {
        return false;
      }
    }
    if (at('K')) {
      ++pos_;
      if (!emit(out, "extern ")) {
        return false;
      }
      if (at('C')) {
        ++pos_;
        if (!emit(out, "\"C\" ")) {
          return false;
        }
      } else {
        std::string abi;
        if (!parse_undisambiguated(abi)) {
          return false;
        }
        // An identifier cannot hold `-`, so v0 spells an ABI such as `C-unwind` as `C_unwind`.
        for (char& c : abi) {
          if (c == '_') {
            c = '-';
          }
        }
        if (!emit(out, "\"") || !emit(out, abi) || !emit(out, "\" ")) {
          return false;
        }
      }
    }
    if (!emit(out, "fn(")) {
      return false;
    }
    bool first = true;
    while (!at('E')) {
      if (at_end()) {
        return syntax("a function type is not terminated");
      }
      if (!first && !emit(out, ", ")) {
        return false;
      }
      first = false;
      if (!parse_type(out, depth + 1)) {
        return false;
      }
    }
    ++pos_;
    if (!emit(out, ")")) {
      return false;
    }
    if (at('u')) {
      ++pos_;  // a unit return type is not printed
      return true;
    }
    return emit(out, " -> ") && parse_type(out, depth + 1);
  }

  bool parse_dyn(std::string& out, int depth) {
    if (!emit(out, "dyn ")) {
      return false;
    }
    std::uint64_t binder = 0;
    if (!enter_binder(out, binder)) {
      return false;
    }
    bool ok = parse_dyn_traits(out, depth);
    leave_binder(binder);
    if (!ok) {
      return false;
    }
    if (!at('L')) {
      return syntax("a dyn type has no lifetime bound");
    }
    std::uint64_t value = 0;
    if (!parse_lifetime_value(value)) {
      return false;
    }
    if (value == 0) {
      return true;
    }
    std::string name;
    if (!binder_name(value, name)) {
      return false;
    }
    return emit(out, " + ") && emit(out, name);
  }

  bool parse_dyn_traits(std::string& out, int depth) {
    bool first = true;
    while (!at('E')) {
      if (at_end()) {
        return syntax("a dyn type is not terminated");
      }
      if (!first && !emit(out, " + ")) {
        return false;
      }
      first = false;
      if (!parse_dyn_trait(out, depth + 1)) {
        return false;
      }
    }
    ++pos_;
    return true;
  }

  bool parse_dyn_trait(std::string& out, int depth) {
    std::string trait;
    bool generic = false;
    if (!parse_path(trait, PathCtx::Type, depth, &generic)) {
      return false;
    }
    std::vector<std::string> bindings;
    while (at('p')) {
      ++pos_;
      std::string name;
      if (!parse_undisambiguated(name)) {
        return false;
      }
      std::string value;
      if (!parse_type(value, depth + 1)) {
        return false;
      }
      std::string binding = name + " = ";
      binding += value;
      bindings.push_back(std::move(binding));
    }
    if (bindings.empty()) {
      return emit(out, trait);
    }
    if (generic) {
      if (trait.empty() || trait.back() != '>') {
        return syntax("a dyn trait path is not generic");
      }
      const bool empty_args = trait.size() >= 2 && trait[trait.size() - 2] == '<';
      if (!emit(out, std::string_view(trait).substr(0, trait.size() - 1))) {
        return false;
      }
      if (!empty_args && !emit(out, ", ")) {
        return false;
      }
    } else {
      if (!emit(out, trait) || !emit(out, "<")) {
        return false;
      }
    }
    for (std::size_t i = 0; i < bindings.size(); ++i) {
      if (i != 0 && !emit(out, ", ")) {
        return false;
      }
      if (!emit(out, bindings[i])) {
        return false;
      }
    }
    return emit(out, ">");
  }

  bool parse_const(std::string& out, int depth) {
    if (!charge() || !check_depth(depth)) {
      return false;
    }
    if (at('p')) {
      ++pos_;
      return emit(out, "_");
    }
    const std::size_t start = pos_;
    if (at('B')) {
      ++pos_;
      std::size_t target = 0;
      if (!backref_target(start, target)) {
        return false;
      }
      const std::size_t saved = pos_;
      pos_ = target;
      const bool ok = parse_const(out, depth + 1);
      pos_ = saved;
      return ok;
    }
    if (at_end()) {
      return syntax("a const argument is missing");
    }
    const char type = peek();
    const bool signed_int =
        type == 'a' || type == 's' || type == 'l' || type == 'x' || type == 'n' || type == 'i';
    const bool unsigned_int =
        type == 'h' || type == 't' || type == 'm' || type == 'y' || type == 'o' || type == 'j';
    const bool boolean = type == 'b';
    const bool character = type == 'c';
    if (!signed_int && !unsigned_int && !boolean && !character) {
      if (basic_spelling(type) != nullptr) {
        return unsupported("a const argument of this type is not supported");
      }
      return unsupported("a const argument of a non-basic type is not supported");
    }
    ++pos_;
    bool negative = false;
    if (at('n')) {
      negative = true;
      ++pos_;
    }
    const std::size_t digits_start = pos_;
    while (!at_end() && is_lower_hex(peek())) {
      ++pos_;
    }
    if (!at('_')) {
      return syntax("a const argument is not terminated");
    }
    const std::string_view digits = in_.substr(digits_start, pos_ - digits_start);
    ++pos_;
    if (negative && !signed_int) {
      return syntax("a const argument is negative for an unsigned type");
    }
    std::uint64_t magnitude = 0;
    bool overflow = false;
    for (const char c : digits) {
      const std::uint64_t digit = static_cast<std::uint64_t>(lower_hex_value(c));
      if (!overflow && magnitude > (std::numeric_limits<std::uint64_t>::max() - digit) / 16) {
        overflow = true;
      }
      if (!overflow) {
        magnitude = magnitude * 16 + digit;
      }
    }
    if (boolean) {
      if (overflow || magnitude > 1) {
        return syntax("a bool const argument is neither 0 nor 1");
      }
      return emit(out, magnitude != 0 ? "true" : "false");
    }
    if (character) {
      if (overflow || magnitude > 0x10FFFFULL ||
          !is_scalar(static_cast<std::uint32_t>(magnitude))) {
        return syntax("a char const argument is not a Unicode scalar");
      }
      return emit(out, char_literal(static_cast<std::uint32_t>(magnitude)));
    }
    if (overflow) {
      if (negative && !emit(out, "-")) {
        return false;
      }
      return emit(out, "0x") && emit(out, digits);
    }
    std::string text;
    if (negative) {
      text += "-";
    }
    text += std::to_string(magnitude);
    return emit(out, text);
  }

  std::string_view in_;
  DemangleOptions options_;
  std::size_t pos_ = 0;
  std::vector<std::uint64_t> binders_;
  std::uint64_t binder_total_ = 0;
  std::optional<Failure> failure_;
  std::size_t work_ = 0;
};

class LegacyParser {
 public:
  LegacyParser(std::string_view input, const DemangleOptions& options)
      : in_(input), options_(options) {}

  Result<std::string> run() {
    if (in_.size() > options_.max_input_bytes) {
      return make_error<std::string>(Status::InvalidInput, "demangle.too_long",
                                     "the name is longer than the limit");
    }
    if (in_.size() < 3 || in_.substr(0, 3) != "_ZN") {
      return make_error<std::string>(Status::InvalidInput, "demangle.not_mangled",
                                     "the name does not start with _ZN");
    }
    pos_ = 3;
    std::vector<std::string_view> elements;
    while (true) {
      if (at_end()) {
        syntax("a legacy name is not terminated");
        return error_result();
      }
      if (at('E')) {
        ++pos_;
        break;
      }
      std::size_t length = 0;
      if (!parse_length(length)) {
        return error_result();
      }
      if (length > in_.size() - pos_) {
        syntax("a legacy element runs past the name");
        return error_result();
      }
      elements.push_back(in_.substr(pos_, length));
      pos_ += length;
    }
    if (elements.empty()) {
      syntax("a legacy name has no elements");
      return error_result();
    }
    if (!is_hash_element(elements.back())) {
      if (elements.back().size() == 17 && elements.back()[0] == 'h') {
        syntax("a legacy hash element is malformed");
        return error_result();
      }
      unsupported("a legacy name has no hash element");
      return error_result();
    }
    if (elements.size() < 2) {
      syntax("a legacy name has no path elements");
      return error_result();
    }
    std::string out;
    for (std::size_t i = 0; i + 1 < elements.size(); ++i) {
      if (i != 0 && !emit(out, "::")) {
        return error_result();
      }
      if (!decode_element(elements[i], out)) {
        return error_result();
      }
    }
    if (pos_ < in_.size()) {
      if (peek() != '.' && peek() != '@') {
        syntax("the name has text after its encoding");
        return error_result();
      }
      const std::string_view rest = in_.substr(pos_);
      if (!llvm_suffix_dropped(rest) && !emit(out, rest)) {
        return error_result();
      }
      pos_ = in_.size();
    }
    if (out.size() > options_.max_output_bytes) {
      return make_error<std::string>(Status::InvalidInput, "demangle.too_large",
                                     "the demangled name is longer than the limit");
    }
    return out;
  }

 private:
  struct Failure {
    std::string code;
    std::string message;
    std::size_t offset = 0;
  };

  bool at_end() const { return pos_ >= in_.size(); }
  char peek() const { return pos_ < in_.size() ? in_[pos_] : '\0'; }
  bool at(char c) const { return !at_end() && in_[pos_] == c; }

  bool fail(std::string code, std::string message) {
    if (!failure_) {
      failure_ = Failure{std::move(code), std::move(message), pos_};
    }
    return false;
  }
  bool syntax(std::string message) { return fail("demangle.syntax", std::move(message)); }
  bool unsupported(std::string message) { return fail("demangle.unsupported", std::move(message)); }

  Result<std::string> error_result() const {
    const Failure& failure = failure_.value_or(Failure{"demangle.syntax", "malformed", 0});
    return make_error<std::string>(Status::InvalidInput, failure.code, failure.message,
                                   static_cast<std::uint64_t>(failure.offset));
  }

  bool emit(std::string& out, std::string_view piece) {
    if (piece.size() > options_.max_output_bytes ||
        out.size() > options_.max_output_bytes - piece.size()) {
      return fail("demangle.too_large", "the demangled name is longer than the limit");
    }
    out.append(piece);
    return true;
  }

  bool parse_length(std::size_t& length) {
    if (at_end() || !is_digit(peek())) {
      return syntax("a legacy element has no length");
    }
    std::uint64_t value = 0;
    while (!at_end() && is_digit(peek())) {
      value = value * 10 + static_cast<std::uint64_t>(peek() - '0');
      if (value > in_.size()) {
        return syntax("a legacy element length runs past the name");
      }
      ++pos_;
    }
    length = static_cast<std::size_t>(value);
    return true;
  }

  /// One legacy element with its escapes decoded. An escape this scheme does not know is
  /// kept as written, which is how the reference spelling treats it; the hash element
  /// (already checked by the caller) is the only part whose shape is enforced.
  bool decode_element(std::string_view element, std::string& out) {
    std::size_t i = 0;
    if (element.size() >= 2 && element[0] == '_' && element[1] == '$') {
      i = 1;  // the escape marker in front of a leading `$...$`
    }
    char single = 0;
    while (i < element.size()) {
      const char c = element[i];
      if (c == '$') {
        const std::size_t close = element.find('$', i + 1);
        if (close == std::string_view::npos) {
          if (!emit(out, "$")) {
            return false;
          }
          ++i;
          continue;
        }
        const std::string_view token = element.substr(i + 1, close - (i + 1));
        bool known = true;
        if (token == "SP") {
          single = '@';
        } else if (token == "BP") {
          single = '*';
        } else if (token == "RF") {
          single = '&';
        } else if (token == "LT") {
          single = '<';
        } else if (token == "GT") {
          single = '>';
        } else if (token == "LP") {
          single = '(';
        } else if (token == "RP") {
          single = ')';
        } else if (token == "C") {
          single = ',';
        } else if (token.size() > 1 && token[0] == 'u') {
          std::uint32_t cp = 0;
          bool valid = true;
          for (std::size_t k = 1; k < token.size(); ++k) {
            const int digit = lower_hex_value(token[k]);
            if (digit < 0 || cp > (0x10FFFFU - static_cast<std::uint32_t>(digit)) / 16U) {
              valid = false;
              break;
            }
            cp = cp * 16U + static_cast<std::uint32_t>(digit);
          }
          if (valid && is_scalar(cp)) {
            std::string text;
            append_utf8(text, cp);
            if (!emit(out, text)) {
              return false;
            }
          } else if (!emit(out, element.substr(i, close - i + 1))) {
            return false;
          }
          i = close + 1;
          continue;
        } else {
          known = false;
        }
        if (known) {
          if (!emit(out, std::string_view(&single, 1))) {
            return false;
          }
        } else if (!emit(out, element.substr(i, close - i + 1))) {
          return false;
        }
        i = close + 1;
        continue;
      }
      if (c == '.' && i + 1 < element.size() && element[i + 1] == '.') {
        if (!emit(out, "::")) {
          return false;
        }
        i += 2;
        continue;
      }
      if (!emit(out, std::string_view(&c, 1))) {
        return false;
      }
      ++i;
    }
    return true;
  }

  std::string_view in_;
  DemangleOptions options_;
  std::size_t pos_ = 0;
  std::optional<Failure> failure_;
};

/// Scans a legacy name without building anything: true when it is a well-formed element
/// sequence whose last element is the hash element, with nothing after the `E` but a `.`
/// or `@` suffix.
bool scan_legacy_hash(std::string_view spelling) noexcept {
  std::size_t pos = 3;
  std::string_view last;
  bool any = false;
  while (true) {
    if (pos >= spelling.size()) {
      return false;
    }
    if (spelling[pos] == 'E') {
      ++pos;
      break;
    }
    if (!is_digit(spelling[pos])) {
      return false;
    }
    std::uint64_t length = 0;
    while (pos < spelling.size() && is_digit(spelling[pos])) {
      length = length * 10 + static_cast<std::uint64_t>(spelling[pos] - '0');
      if (length > spelling.size()) {
        return false;
      }
      ++pos;
    }
    if (length > spelling.size() - pos) {
      return false;
    }
    last = spelling.substr(pos, static_cast<std::size_t>(length));
    any = true;
    pos += static_cast<std::size_t>(length);
  }
  if (!any || !is_hash_element(last)) {
    return false;
  }
  return pos == spelling.size() || spelling[pos] == '.' || spelling[pos] == '@';
}

}  // namespace

bool is_rust_name(std::string_view name) noexcept {
  const std::string_view spelling = rust_spelling(name);
  if (spelling.size() >= 3 && spelling[0] == '_' && spelling[1] == 'R') {
    const char next = spelling[2];
    return is_v0_path_start(next) || is_digit(next);
  }
  if (spelling.size() >= 3 && spelling.substr(0, 3) == "_ZN") {
    return scan_legacy_hash(spelling);
  }
  return false;
}

Result<std::string> demangle_rust(std::string_view name, const DemangleOptions& options) {
  if (name.size() > options.max_input_bytes) {
    return make_error<std::string>(Status::InvalidInput, "demangle.too_long",
                                   "the name is longer than the limit");
  }
  const std::string_view spelling = rust_spelling(name);
  if (spelling.size() >= 2 && spelling[0] == '_' && spelling[1] == 'R') {
    V0Parser parser(spelling, options);
    return parser.run();
  }
  if (spelling.size() >= 3 && spelling.substr(0, 3) == "_ZN") {
    LegacyParser parser(spelling, options);
    return parser.run();
  }
  return make_error<std::string>(Status::InvalidInput, "demangle.not_mangled",
                                 "the name is neither a v0 nor a legacy Rust name");
}

}  // namespace donkey
