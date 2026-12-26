// An MSVC name-decoration demangler for the 64-bit forms in G10-T2. It is written from the
// public description of the decoration scheme; no demangler's source was consulted. The
// corpus (tests/fixtures/msvc) records llvm-undname's output, which is the spelling used here.
// Anything outside the supported grammar is rejected as `demangle.unsupported`.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/binary/demangle.h"

namespace donkey {
namespace {

constexpr unsigned kConst = 1;
constexpr unsigned kVolatile = 2;
constexpr std::size_t kNameTableSize = 10;

std::string cv_text(unsigned cv) {
  switch (cv) {
    case kConst:
      return "const";
    case kVolatile:
      return "volatile";
    case kConst | kVolatile:
      return "const volatile";
    default:
      return std::string();
  }
}

/// The qualifier letter after a pointer or reference marker: A none, B const, C volatile,
/// D const volatile.
std::optional<unsigned> qualifier_letter(char c) {
  switch (c) {
    case 'A':
      return 0U;
    case 'B':
      return kConst;
    case 'C':
      return kVolatile;
    case 'D':
      return kConst | kVolatile;
    default:
      return std::nullopt;
  }
}

/// A type. A pointer, member pointer or reference has `pointee`; `ptr` is '*', '&' or 'r' (for
/// `&&`), and `member_scope` is non-empty for a pointer to data member. An array node has
/// non-empty `array_dims` and `pointee` as its element type. `cv` qualifies this object: the base
/// type for a base, the pointer itself for a pointer.
struct Ty {
  std::string base;
  unsigned cv = 0;
  char ptr = 0;
  std::string member_scope;
  std::vector<std::uint64_t> array_dims;
  std::shared_ptr<Ty> pointee;
};

void apply_cv(Ty& type, unsigned cv) {
  Ty* current = &type;
  while (!current->array_dims.empty() && current->pointee) {
    current = current->pointee.get();
  }
  current->cv |= cv;
}

std::string render_declarator(const Ty& type, const std::string& inner, bool inner_is_ptr_like) {
  if (!type.pointee) {
    std::string head = type.base;
    if (type.cv != 0) {
      head += " " + cv_text(type.cv);
    }
    return inner.empty() ? head : head + " " + inner;
  }
  if (!type.array_dims.empty()) {
    std::string suffix;
    for (const std::uint64_t dim : type.array_dims) {
      suffix += "[";
      suffix += std::to_string(dim);
      suffix += "]";
    }
    const std::string wrapped =
        (!inner.empty() && inner_is_ptr_like) ? "(" + inner + ")" + suffix : inner + suffix;
    return render_declarator(*type.pointee, wrapped, false);
  }
  std::string token;
  if (!type.member_scope.empty()) {
    token = type.member_scope + "::*";
  } else if (type.ptr == '*') {
    token = "*";
  } else if (type.ptr == 'r') {
    token = "&&";
  } else {
    token = "&";
  }
  if (type.cv != 0) {
    token += cv_text(type.cv);
  }
  std::string combined;
  if (inner.empty()) {
    combined = std::move(token);
  } else if (type.cv == 0 && type.member_scope.empty() && type.ptr == '*' &&
             (inner.front() == '*' || inner.front() == '&' || inner.front() == '(')) {
    combined = token + inner;
  } else {
    combined = token + " " + inner;
  }
  return render_declarator(*type.pointee, combined, true);
}

std::string render(const Ty& type) {
  return render_declarator(type, std::string(), false);
}

void append_hex(std::string& out, std::uint32_t value, std::size_t digits) {
  static constexpr char kHex[] = "0123456789ABCDEF";
  out += "\\x";
  for (std::size_t i = digits; i > 0; --i) {
    out += kHex[(value >> ((i - 1U) * 4U)) & 0xFU];
  }
}

void append_escaped_unit(std::string& out, std::uint32_t unit, bool wide) {
  switch (unit) {
    case '\0':
      out += "\\0";
      return;
    case '\a':
      out += "\\a";
      return;
    case '\b':
      out += "\\b";
      return;
    case '\f':
      out += "\\f";
      return;
    case '\n':
      out += "\\n";
      return;
    case '\r':
      out += "\\r";
      return;
    case '\t':
      out += "\\t";
      return;
    case '\v':
      out += "\\v";
      return;
    case '\\':
      out += "\\\\";
      return;
    case '"':
      out += "\\\"";
      return;
    case '\'':
      out += "\\'";
      return;
    default:
      break;
  }
  if (unit >= 0x20U && unit <= 0x7EU) {
    out += static_cast<char>(unit);
  } else if (!wide || unit <= 0xFFU) {
    append_hex(out, unit, 2U);
  } else {
    append_hex(out, unit, 4U);
  }
}

/// A name: `text` is the entity (`get`, `~Box`, `operator=`) and `scope` holds the enclosing
/// names innermost first. For a constructor or destructor the class is the first scope entry.
struct Name {
  std::string text;
  std::vector<std::string> scope;
  bool is_vtable = false;
};

std::string qualified(const Name& name) {
  std::string out;
  for (auto it = name.scope.rbegin(); it != name.scope.rend(); ++it) {
    out += *it;
    out += "::";
  }
  return out + name.text;
}

enum class Kind : std::uint8_t {
  Operator,
  Constructor,
  Destructor,
  Vftable,
  Vbtable,
  DynamicInit,
  DynamicAtexit,
};

struct OperatorCode {
  std::string_view code;
  std::string_view text;
  Kind kind;
};

constexpr OperatorCode kOperators[] = {
    {"0", "", Kind::Constructor},
    {"1", "", Kind::Destructor},
    {"2", "operator new", Kind::Operator},
    {"3", "operator delete", Kind::Operator},
    {"4", "operator=", Kind::Operator},
    {"5", "operator>>", Kind::Operator},
    {"6", "operator<<", Kind::Operator},
    {"7", "operator!", Kind::Operator},
    {"8", "operator==", Kind::Operator},
    {"9", "operator!=", Kind::Operator},
    {"A", "operator[]", Kind::Operator},
    {"C", "operator->", Kind::Operator},
    {"D", "operator*", Kind::Operator},
    {"E", "operator++", Kind::Operator},
    {"F", "operator--", Kind::Operator},
    {"G", "operator-", Kind::Operator},
    {"H", "operator+", Kind::Operator},
    {"I", "operator&", Kind::Operator},
    {"J", "operator->*", Kind::Operator},
    {"K", "operator/", Kind::Operator},
    {"L", "operator%", Kind::Operator},
    {"M", "operator<", Kind::Operator},
    {"N", "operator<=", Kind::Operator},
    {"O", "operator>", Kind::Operator},
    {"P", "operator>=", Kind::Operator},
    {"Q", "operator,", Kind::Operator},
    {"R", "operator()", Kind::Operator},
    {"S", "operator~", Kind::Operator},
    {"T", "operator^", Kind::Operator},
    {"U", "operator|", Kind::Operator},
    {"V", "operator&&", Kind::Operator},
    {"W", "operator||", Kind::Operator},
    {"X", "operator*=", Kind::Operator},
    {"Y", "operator+=", Kind::Operator},
    {"Z", "operator-=", Kind::Operator},
    {"_0", "operator/=", Kind::Operator},
    {"_1", "operator%=", Kind::Operator},
    {"_2", "operator>>=", Kind::Operator},
    {"_3", "operator<<=", Kind::Operator},
    {"_4", "operator&=", Kind::Operator},
    {"_5", "operator|=", Kind::Operator},
    {"_6", "operator^=", Kind::Operator},
    {"_U", "operator new[]", Kind::Operator},
    {"_V", "operator delete[]", Kind::Operator},
    {"_G", "`scalar deleting dtor'", Kind::Operator},
    {"_E", "`vector deleting dtor'", Kind::Operator},
    {"_D", "`vbase dtor'", Kind::Operator},
    {"_7", "`vftable'", Kind::Vftable},
    {"_8", "`vbtable'", Kind::Vbtable},
    {"__E", "dynamic initializer for ", Kind::DynamicInit},
    {"__F", "dynamic atexit destructor for ", Kind::DynamicAtexit},
};

enum class Access : std::uint8_t { None, Public, Protected, Private };

std::string access_prefix(Access access) {
  switch (access) {
    case Access::Public:
      return "public: ";
    case Access::Protected:
      return "protected: ";
    case Access::Private:
      return "private: ";
    case Access::None:
      break;
  }
  return std::string();
}

bool valid_identifier(std::string_view text) {
  if (text.empty()) {
    return false;
  }
  for (const char c : text) {
    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    const bool digit = c >= '0' && c <= '9';
    if (!letter && !digit && c != '_' && c != '$') {
      return false;
    }
  }
  return true;
}

class MsvcParser {
 public:
  MsvcParser(std::string_view input, const DemangleOptions& options)
      : in_(input), options_(options) {}

  Result<std::string> run() {
    if (in_.size() > options_.max_input_bytes) {
      return make_error<std::string>(Status::InvalidInput, "demangle.too_long",
                                     "the name is longer than the limit");
    }
    if (!is_msvc_name(in_)) {
      return make_error<std::string>(Status::InvalidInput, "demangle.not_mangled",
                                     "the name does not start with ?");
    }
    pos_ = 1;
    std::string text;
    bool ok = true;
    if (in_.substr(pos_, 4) == "?_C@") {
      pos_ += 4;
      ok = parse_string_literal(text);
    } else {
      Name name;
      ok = parse_name(name, /*allow_special=*/true);
      if (ok && at_end()) {
        ok = syntax("the name ends before its encoding");
      }
      if (ok) {
        if (name.is_vtable) {
          ok = parse_vtable(name, text);
        } else {
          ok = (peek() >= '0' && peek() <= '3') ? parse_variable(name, text)
                                                : parse_function(name, text);
        }
      }
    }
    if (ok && pos_ != in_.size()) {
      ok = syntax("the name has text after its encoding");
    }
    if (!ok) {
      return error_result();
    }
    if (text.size() > options_.max_output_bytes) {
      return make_error<std::string>(Status::InvalidInput, "demangle.too_large",
                                     "the demangled name is longer than the limit");
    }
    return text;
  }

 private:
  struct Failure {
    std::string code;
    std::string message;
    std::size_t offset = 0;
  };

  bool at_end() const { return pos_ >= in_.size(); }
  char peek(std::size_t ahead = 0) const {
    return pos_ + ahead < in_.size() ? in_[pos_ + ahead] : '\0';
  }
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

  /// A name: an optional special code, then components up to the terminating `@`.
  /// Identifiers join the name table as they are read; digits 0-9 repeat table entries.
  bool parse_name(Name& name, bool allow_special) {
    std::vector<std::string> parts;
    bool is_operator = false;
    bool class_member = false;
    std::string_view operator_text;
    Kind kind = Kind::Operator;
    if (at('?')) {
      if (!allow_special) {
        return syntax("a nested name cannot be a special name");
      }
      ++pos_;
      std::size_t length = 1;
      if (peek() == '_') {
        length = (peek(1) == '_' && pos_ + 3 <= in_.size()) ? 3 : 2;
      }
      const std::string_view code = in_.substr(pos_, length);
      const OperatorCode* found = nullptr;
      for (const OperatorCode& entry : kOperators) {
        if (entry.code == code) {
          found = &entry;
          break;
        }
      }
      if (found == nullptr) {
        return unsupported("this special name is not supported");
      }
      pos_ += length;
      is_operator = true;
      operator_text = found->text;
      kind = found->kind;
      class_member = (kind == Kind::Constructor || kind == Kind::Destructor);
    }
    while (true) {
      if (at_end()) {
        return syntax("a name is not terminated");
      }
      const char c = peek();
      if (c == '@') {
        ++pos_;
        break;
      }
      if (c >= '0' && c <= '9') {
        const std::size_t index = static_cast<std::size_t>(c - '0');
        if (index >= names_.size()) {
          return syntax("a back reference points past the name table");
        }
        parts.push_back(names_[index]);
        ++pos_;
        continue;
      }
      if (c == '?') {
        return unsupported("templates and nested special names are not supported");
      }
      const std::size_t end = in_.find('@', pos_);
      if (end == std::string_view::npos) {
        return syntax("an identifier is not terminated");
      }
      const std::string_view identifier = in_.substr(pos_, end - pos_);
      if (!valid_identifier(identifier)) {
        return syntax("an identifier has a character that is not allowed");
      }
      if (names_.size() < kNameTableSize) {
        names_.emplace_back(identifier);
      }
      parts.emplace_back(identifier);
      pos_ = end + 1;
    }
    if (is_operator) {
      if (class_member) {
        if (parts.empty()) {
          return syntax("a constructor or destructor has no class");
        }
        name.text = kind == Kind::Destructor ? "~" + parts.front() : parts.front();
        name.scope = std::move(parts);
      } else if (kind == Kind::DynamicInit || kind == Kind::DynamicAtexit) {
        if (parts.empty()) {
          return syntax("a dynamic initializer or destructor has no entity name");
        }
        Name entity;
        entity.text = parts.front();
        entity.scope.assign(parts.begin() + 1, parts.end());
        name.text = "`" + std::string(operator_text) + "'" + qualified(entity) + "''";
      } else {
        name.text = std::string(operator_text);
        name.scope = std::move(parts);
        if (kind == Kind::Vftable || kind == Kind::Vbtable) {
          if (name.scope.empty()) {
            return syntax("a vtable or vbtable has no class");
          }
          name.is_vtable = true;
        }
      }
      return true;
    }
    if (parts.empty()) {
      return syntax("a name has no components");
    }
    name.text = parts.front();
    name.scope.assign(parts.begin() + 1, parts.end());
    return true;
  }

  bool parse_vtable(const Name& name, std::string& out) {
    if (at_end() || (peek() != '6' && peek() != '7')) {
      return syntax("a vtable or vbtable needs storage class 6 or 7");
    }
    ++pos_;
    unsigned cv = 0;
    switch (peek()) {
      case 'A':
        cv = 0;
        break;
      case 'B':
        cv = kConst;
        break;
      case 'C':
        cv = kVolatile;
        break;
      case 'D':
        cv = kConst | kVolatile;
        break;
      default:
        return syntax("a vtable or vbtable needs a valid cv-qualifier");
    }
    ++pos_;
    std::vector<std::string> for_scopes;
    while (!at_end() && !at('@')) {
      Name base;
      if (!parse_name(base, /*allow_special=*/false)) {
        return false;
      }
      for_scopes.push_back(qualified(base));
    }
    if (!at('@')) {
      return syntax("a vtable or vbtable is not terminated");
    }
    ++pos_;
    if (cv != 0) {
      out = cv_text(cv) + " ";
    }
    out += qualified(name);
    if (!for_scopes.empty()) {
      out += "{for ";
      for (std::size_t i = 0; i < for_scopes.size(); ++i) {
        if (i != 0) {
          out += "s ";
        }
        out += "`" + for_scopes[i] + "'";
      }
      out += "}";
    }
    return true;
  }

  /// An MSVC encoded unsigned integer: digits `0`-`9` encode 1-10 directly; otherwise base-16
  /// nibbles `A`-`P` terminated by `@` (empty before `@` is 0).
  bool parse_number(std::uint64_t& out, bool* consumed_terminator = nullptr) {
    if (consumed_terminator != nullptr) {
      *consumed_terminator = false;
    }
    if (at_end()) {
      return syntax("an encoded number is missing");
    }
    const char first = peek();
    if (first >= '0' && first <= '9') {
      out = static_cast<std::uint64_t>(first - '0') + 1U;
      ++pos_;
      return true;
    }
    if (first == '@') {
      out = 0;
      ++pos_;
      if (consumed_terminator != nullptr) {
        *consumed_terminator = true;
      }
      return true;
    }
    if (first < 'A' || first > 'P') {
      return syntax("expected an encoded number");
    }
    std::uint64_t value = 0;
    while (true) {
      if (at_end()) {
        return syntax("an encoded number is not terminated");
      }
      const char c = peek();
      if (c == '@') {
        ++pos_;
        out = value;
        if (consumed_terminator != nullptr) {
          *consumed_terminator = true;
        }
        return true;
      }
      if (c < 'A' || c > 'P') {
        return syntax("an encoded number has an invalid digit");
      }
      if (value > (std::numeric_limits<std::uint64_t>::max() >> 4U)) {
        return syntax("an encoded number overflows");
      }
      value = (value << 4U) | static_cast<std::uint64_t>(c - 'A');
      ++pos_;
    }
  }

  /// An MSVC decorated string literal: `??_C@_<width><byte_length><checksum>@<chars>@`.
  bool parse_string_literal(std::string& out) {
    if (!at('_')) {
      return syntax("a string literal is missing its leading underscore");
    }
    ++pos_;
    if (at_end()) {
      return syntax("a string literal is missing its character width");
    }
    const char width = peek();
    if (width != '0' && width != '1') {
      return unsupported("this string literal character width is not supported");
    }
    const bool wide = width == '1';
    ++pos_;
    std::uint64_t byte_length = 0;
    if (!parse_number(byte_length)) {
      return false;
    }
    if (wide ? (byte_length < 2U || (byte_length % 2U) != 0U) : (byte_length < 1U)) {
      return syntax("a string literal has an invalid byte length");
    }
    const std::size_t checksum_start = pos_;
    while (!at_end() && !at('@')) {
      const char ch = peek();
      const bool ok_char =
          (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9');
      if (!ok_char) {
        return syntax("a string literal checksum has an invalid character");
      }
      ++pos_;
    }
    if (pos_ == checksum_start || !at('@')) {
      return syntax("a string literal checksum is missing or not terminated");
    }
    ++pos_;
    const std::size_t max_bytes = std::min<std::size_t>(options_.max_input_bytes, 4096U);
    std::vector<std::uint8_t> bytes;
    while (true) {
      if (at_end()) {
        return syntax("a string literal is not terminated");
      }
      const char c = peek();
      if (c == '@') {
        ++pos_;
        break;
      }
      if (bytes.size() >= max_bytes) {
        return fail("demangle.too_large", "the string literal is longer than the limit");
      }
      if (c == '?') {
        ++pos_;
        if (at_end()) {
          return syntax("a string literal escape is truncated");
        }
        const char esc = peek();
        if (esc == '$') {
          ++pos_;
          if (pos_ + 1 >= in_.size()) {
            return syntax("a string literal hex escape is truncated");
          }
          const char hi = peek(0);
          const char lo = peek(1);
          if (hi < 'A' || hi > 'P' || lo < 'A' || lo > 'P') {
            return syntax("a string literal hex escape has an invalid digit");
          }
          bytes.push_back(static_cast<std::uint8_t>(((hi - 'A') << 4U) | (lo - 'A')));
          pos_ += 2;
          continue;
        }
        std::uint8_t decoded = 0;
        switch (esc) {
          case '0':
            decoded = ',';
            break;
          case '1':
            decoded = '/';
            break;
          case '2':
            decoded = '\\';
            break;
          case '3':
            decoded = ':';
            break;
          case '4':
            decoded = '.';
            break;
          case '5':
            decoded = ' ';
            break;
          case '6':
            decoded = '\n';
            break;
          case '7':
            decoded = '\t';
            break;
          case '8':
            decoded = '\'';
            break;
          case '9':
            decoded = '-';
            break;
          default:
            if ((esc >= 'a' && esc <= 'z') || (esc >= 'A' && esc <= 'Z')) {
              decoded = static_cast<std::uint8_t>(static_cast<unsigned char>(esc) | 0x80U);
            } else {
              return syntax("a string literal has an unknown escape");
            }
            break;
        }
        bytes.push_back(decoded);
        ++pos_;
        continue;
      }
      bytes.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(c)));
      ++pos_;
    }
    if (bytes.size() > byte_length) {
      return syntax("a string literal is longer than its declared length");
    }
    const bool truncated = bytes.size() < byte_length;
    out.clear();
    if (wide) {
      if ((bytes.size() % 2U) != 0U) {
        return syntax("a wide string literal has an odd number of bytes");
      }
      std::vector<std::uint16_t> units;
      units.reserve(bytes.size() / 2U);
      for (std::size_t i = 0; i < bytes.size(); i += 2U) {
        units.push_back(static_cast<std::uint16_t>((static_cast<unsigned>(bytes[i]) << 8U) |
                                                   static_cast<unsigned>(bytes[i + 1U])));
      }
      if (!truncated && !units.empty() && units.back() == 0U) {
        units.pop_back();
      }
      out = "L\"";
      for (const std::uint16_t unit : units) {
        append_escaped_unit(out, unit, /*wide=*/true);
      }
    } else {
      // char16_t and char32_t literals share the `_0` form. Zero code units in an even-length
      // string mean the width is not known to be one byte. A truncated wide literal whose first
      // 32 bytes hold no zero cannot be told from a narrow one, and reads as narrow.
      const bool maybe_wide =
          byte_length > 32U
              ? std::find(bytes.begin(), bytes.end(), 0U) != bytes.end()
              : bytes.size() >= 2U && bytes.back() == 0U && bytes[bytes.size() - 2U] == 0U;
      if (byte_length % 2U == 0U && maybe_wide) {
        return fail("demangle.unsupported", "UTF-16 and UTF-32 string literals are not decoded");
      }
      if (!truncated && !bytes.empty() && bytes.back() == 0U) {
        bytes.pop_back();
      }
      out = "\"";
      for (const std::uint8_t byte : bytes) {
        append_escaped_unit(out, byte, /*wide=*/false);
      }
    }
    out += '"';
    if (truncated) {
      out += "...";
    }
    return true;
  }

  /// A type, nested up to `options_.max_depth` levels.
  bool parse_type(Ty& out, int depth) {
    if (depth > options_.max_depth) {
      return fail("demangle.too_deep", "the type nests too deeply");
    }
    if (at_end()) {
      return syntax("a type is missing");
    }
    const char c = peek();
    if (c == '$' && peek(1) == '$' && peek(2) == 'C') {
      pos_ += 3;
      const std::optional<unsigned> letter = qualifier_letter(peek());
      if (!letter) {
        return syntax("a qualified type has no qualifier letter");
      }
      ++pos_;
      if (!parse_type(out, depth + 1)) {
        return false;
      }
      apply_cv(out, *letter);
      return true;
    }
    if (c == 'Y') {
      ++pos_;
      std::uint64_t dim_count = 0;
      if (!parse_number(dim_count)) {
        return false;
      }
      if (dim_count == 0U) {
        return syntax("an array type must have at least one dimension");
      }
      if (dim_count > 32U) {
        return fail("demangle.too_deep", "the array has too many dimensions");
      }
      out.array_dims.reserve(static_cast<std::size_t>(dim_count));
      for (std::uint64_t i = 0; i < dim_count; ++i) {
        std::uint64_t dim = 0;
        if (!parse_number(dim)) {
          return false;
        }
        out.array_dims.push_back(dim);
      }
      out.pointee = std::make_shared<Ty>();
      return parse_type(*out.pointee, depth + 1);
    }
    if (c == 'P' || c == 'Q' || c == 'R' || c == 'S') {
      ++pos_;
      if (at('E')) {
        ++pos_;  // the 64-bit pointer marker
      }
      const unsigned ptr_cv = c == 'Q'   ? kConst
                              : c == 'R' ? kVolatile
                              : c == 'S' ? (kConst | kVolatile)
                                         : 0U;
      const std::optional<unsigned> letter = qualifier_letter(peek());
      if (letter) {
        ++pos_;
        out.ptr = '*';
        out.cv = ptr_cv;
        return parse_pointee(out, depth, *letter);
      }
      const char next = peek();
      if (next == 'Q' || next == 'R' || next == 'S' || next == 'T') {
        const unsigned pointee_cv = next == 'R'   ? kConst
                                    : next == 'S' ? kVolatile
                                    : next == 'T' ? (kConst | kVolatile)
                                                  : 0U;
        ++pos_;
        Name scope;
        if (!parse_name(scope, /*allow_special=*/false)) {
          return false;
        }
        out.ptr = '*';
        out.cv = ptr_cv;
        out.member_scope = qualified(scope);
        return parse_pointee(out, depth, pointee_cv);
      }
      // `6` is a function type and `8` a pointer to a member function: neither is in the grammar.
      if (next == '6' || next == '8') {
        return unsupported("pointers to functions and member functions are not supported");
      }
      return syntax("a pointer has no qualifier letter");
    }
    if (c == 'A' || (c == '$' && peek(1) == '$' && peek(2) == 'Q')) {
      const bool rvalue = c == '$';
      pos_ += rvalue ? 3 : 1;
      if (at('E')) {
        ++pos_;
      }
      const std::optional<unsigned> letter = qualifier_letter(peek());
      if (!letter) {
        return syntax("a reference has no qualifier letter");
      }
      ++pos_;
      out.ptr = rvalue ? 'r' : '&';
      return parse_pointee(out, depth, *letter);
    }
    if (c == 'U' || c == 'V' || c == 'T') {
      ++pos_;
      Name name;
      if (!parse_name(name, /*allow_special=*/false)) {
        return false;
      }
      out.base = (c == 'U' ? "struct " : c == 'V' ? "class " : "union ") + qualified(name);
      return true;
    }
    if (c == 'W') {
      if (peek(1) != '4') {
        return unsupported("this enumeration form is not supported");
      }
      pos_ += 2;
      Name name;
      if (!parse_name(name, /*allow_special=*/false)) {
        return false;
      }
      out.base = "enum " + qualified(name);
      return true;
    }
    if (c == '_') {
      static const std::pair<std::string_view, std::string_view> kTwoLetter[] = {
          {"_N", "bool"},    {"_J", "__int64"},  {"_K", "unsigned __int64"},
          {"_W", "wchar_t"}, {"_S", "char16_t"}, {"_U", "char32_t"},
      };
      const std::string_view code = in_.substr(pos_, 2);
      for (const auto& [key, spelling] : kTwoLetter) {
        if (code == key) {
          pos_ += 2;
          out.base = std::string(spelling);
          return true;
        }
      }
      return unsupported("this builtin type is not supported");
    }
    static const std::pair<char, std::string_view> kOneLetter[] = {
        {'X', "void"},        {'C', "signed char"},    {'D', "char"},  {'E', "unsigned char"},
        {'F', "short"},       {'G', "unsigned short"}, {'H', "int"},   {'I', "unsigned int"},
        {'J', "long"},        {'K', "unsigned long"},  {'M', "float"}, {'N', "double"},
        {'O', "long double"},
    };
    for (const auto& [key, spelling] : kOneLetter) {
      if (c == key) {
        ++pos_;
        out.base = std::string(spelling);
        return true;
      }
    }
    return unsupported("this type code is not supported");
  }

  /// The pointee of a pointer or reference. The qualifier letter describes the pointee.
  bool parse_pointee(Ty& out, int depth, unsigned pointee_cv) {
    out.pointee = std::make_shared<Ty>();
    if (!parse_type(*out.pointee, depth + 1)) {
      return false;
    }
    apply_cv(*out.pointee, pointee_cv);
    return true;
  }

  /// A global (`3`) or static member (`0`-`2`). The storage letter follows the type.
  bool parse_variable(const Name& name, std::string& out) {
    const char storage = peek();
    ++pos_;
    Ty type;
    if (!parse_type(type, 0)) {
      return false;
    }
    if (type.ptr != 0 && at('E')) {
      ++pos_;
    }
    const std::optional<unsigned> letter = qualifier_letter(peek());
    if (!letter) {
      return syntax("a variable has no storage qualifier");
    }
    ++pos_;
    if (type.ptr == 0) {
      type.cv |= *letter;
    }
    out.clear();
    if (storage != '3') {
      out += storage == '2' ? "public: " : storage == '1' ? "protected: " : "private: ";
      out += "static ";
    }
    if (!type.array_dims.empty()) {
      out += render_declarator(type, qualified(name), false);
      return true;
    }
    const std::string spelled = render(type);
    // A pointer or reference to an array takes the name inside its parentheses: `int (*i)[20]`.
    if (const std::size_t group = spelled.find(")["); group != std::string::npos) {
      std::string declared = spelled;
      const char before = declared[group - 1U];
      declared.insert(group, (before == '*' || before == '&' ? "" : " ") + qualified(name));
      out += declared;
      return true;
    }
    out += spelled;
    if (spelled.empty() || (spelled.back() != '*' && spelled.back() != '&')) {
      out += " ";
    }
    out += qualified(name);
    return true;
  }

  /// A function. The class letter gives access, `static` and `virtual`; member functions
  /// carry the 64-bit `E` marker and a `this` qualifier. Only `__cdecl` is accepted.
  bool parse_function(const Name& name, std::string& out) {
    const char code = peek();
    ++pos_;
    Access access = Access::None;
    bool is_static = false;
    bool is_virtual = false;
    bool has_this = false;
    switch (code) {
      case 'Y':
        break;
      case 'A':
        access = Access::Private;
        has_this = true;
        break;
      case 'C':
        access = Access::Private;
        is_static = true;
        break;
      case 'E':
        access = Access::Private;
        is_virtual = true;
        has_this = true;
        break;
      case 'I':
        access = Access::Protected;
        has_this = true;
        break;
      case 'K':
        access = Access::Protected;
        is_static = true;
        break;
      case 'M':
        access = Access::Protected;
        is_virtual = true;
        has_this = true;
        break;
      case 'Q':
        access = Access::Public;
        has_this = true;
        break;
      case 'S':
        access = Access::Public;
        is_static = true;
        break;
      case 'U':
        access = Access::Public;
        is_virtual = true;
        has_this = true;
        break;
      default:
        return unsupported("this function class is not supported");
    }
    std::optional<unsigned> this_cv;
    if (has_this) {
      if (!at('E')) {
        return unsupported("a 32-bit member function is not supported");
      }
      ++pos_;
      const std::optional<unsigned> letter = qualifier_letter(peek());
      if (!letter) {
        return syntax("a member function has no this qualifier");
      }
      ++pos_;
      this_cv = *letter;
    }
    if (!at('A')) {
      return unsupported("only the __cdecl calling convention is supported");
    }
    ++pos_;

    bool has_return = true;
    std::string return_text;
    if (at('?') && peek(1) == 'A') {
      pos_ += 2;  // the result is returned through a hidden pointer
    } else if (at('@')) {
      ++pos_;  // constructors and destructors have no result type
      has_return = false;
    }
    if (has_return) {
      Ty result;
      if (!parse_type(result, 0)) {
        return false;
      }
      return_text = render(result);
    }

    std::vector<std::string> params;
    bool varargs = false;
    if (at('X') && peek(1) == 'Z') {
      ++pos_;
      params.emplace_back("void");
    } else {
      while (true) {
        if (at_end()) {
          return syntax("the parameter list is not terminated");
        }
        if (at('@')) {
          ++pos_;
          break;
        }
        if (at('Z')) {
          ++pos_;
          varargs = true;
          break;
        }
        Ty param;
        if (!parse_type(param, 0)) {
          return false;
        }
        params.push_back(render(param));
      }
    }
    if (varargs) {
      params.emplace_back("...");
    }
    if (!at('Z')) {
      return syntax("the parameter list is not followed by Z");
    }
    ++pos_;

    out = access_prefix(access);
    if (is_static) {
      out += "static ";
    }
    if (is_virtual) {
      out += "virtual ";
    }
    // A pointer to an array is returned around the name: `int (*__cdecl f(void))[20]`.
    const std::size_t group = has_return ? return_text.find(")[") : std::string::npos;
    if (group != std::string::npos) {
      out += return_text.substr(0, group);
    } else if (has_return) {
      out += return_text + " ";
    }
    out += "__cdecl " + qualified(name) + "(";
    for (std::size_t i = 0; i < params.size(); ++i) {
      if (i != 0) {
        out += ", ";
      }
      out += params[i];
    }
    out += ")";
    if (this_cv && *this_cv != 0) {
      out += " " + cv_text(*this_cv);
    }
    if (group != std::string::npos) {
      out += return_text.substr(group);
    }
    return true;
  }

  std::string_view in_;
  DemangleOptions options_;
  std::size_t pos_ = 0;
  std::vector<std::string> names_;
  std::optional<Failure> failure_;
};

}  // namespace

bool is_msvc_name(std::string_view name) noexcept {
  return !name.empty() && name[0] == '?';
}

Result<std::string> demangle_msvc(std::string_view name, const DemangleOptions& options) {
  MsvcParser parser(name, options);
  return parser.run();
}

}  // namespace donkey
