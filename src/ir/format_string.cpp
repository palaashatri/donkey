#include "format_string.h"

#include <cstddef>
#include <cstdio>
#include <utility>

namespace donkey::internal {
namespace {

bool is_digit(char c) {
  return c >= '0' && c <= '9';
}

bool is_flag(char c) {
  return c == '-' || c == '+' || c == ' ' || c == '#' || c == '0' || c == '\'' || c == 'I';
}

/// The length modifier of a conversion, which says what an integer argument is.
enum class Length { None, HalfHalf, Half, Long, LongLong, IntMax, Size, PtrDiff, LongDouble, Quad };

/// True for the length modifiers that make an integer argument 8 bytes wide.
bool is_wide_integer(Length length) {
  return length == Length::Long || length == Length::LongLong || length == Length::IntMax ||
         length == Length::Size || length == Length::PtrDiff || length == Length::Quad;
}

/// Consume the length modifier at `at`, if any. Both families use the same ones; for scanf they
/// only say what the pointer points to, never how wide the argument is.
Length read_length(std::string_view format, std::size_t& at) {
  Length length = Length::None;
  if (at >= format.size()) {
    return length;
  }
  switch (format[at]) {
    case 'h':
      if (at + 1 < format.size() && format[at + 1] == 'h') {
        length = Length::HalfHalf;
        at += 2;
      } else {
        length = Length::Half;
        ++at;
      }
      break;
    case 'l':
      if (at + 1 < format.size() && format[at + 1] == 'l') {
        length = Length::LongLong;
        at += 2;
      } else {
        length = Length::Long;
        ++at;
      }
      break;
    case 'j':
      length = Length::IntMax;
      ++at;
      break;
    case 'z':
      length = Length::Size;
      ++at;
      break;
    case 't':
      length = Length::PtrDiff;
      ++at;
      break;
    case 'L':
      length = Length::LongDouble;
      ++at;
      break;
    case 'q':
      length = Length::Quad;
      ++at;
      break;
    default:
      break;
  }
  return length;
}

/// A conversion character as a reason prints it: itself when printable, else its hex code.
std::string conversion_text(char c) {
  const unsigned char value = static_cast<unsigned char>(c);
  if (value >= 0x20 && value < 0x7f) {
    return std::string(1, c);
  }
  char buffer[8];
  std::snprintf(buffer, sizeof(buffer), "\\x%02x", value);
  return std::string(buffer);
}

}  // namespace

FormatAnalysis analyze_printf_format(std::string_view format) {
  FormatAnalysis out;
  std::size_t at = 0;
  auto stop = [&out](std::string reason) {
    out.known = false;
    out.reason = std::move(reason);
    return out;
  };
  // A width or precision that is positional (`%*3$d`, `%.3$d`) reads the
  // argument at a position, not the next one: not modelled.
  auto positional = [&](std::size_t digits_start) {
    return at < format.size() && format[at] == '$' && at != digits_start;
  };
  while (at < format.size()) {
    if (format[at] != '%') {
      ++at;
      continue;
    }
    ++at;
    if (at >= format.size()) {
      return stop("the format ends with %");
    }
    while (at < format.size() && is_flag(format[at])) {
      ++at;
    }
    if (at < format.size() && format[at] == '*') {
      ++at;
      const std::size_t digits = at;
      while (at < format.size() && is_digit(format[at])) {
        ++at;
      }
      if (positional(digits)) {
        return stop("a positional argument is not modelled");
      }
      out.arguments.push_back(FormatArgument{FormatArgumentClass::Integer, 4});
    } else {
      const std::size_t digits = at;
      while (at < format.size() && is_digit(format[at])) {
        ++at;
      }
      if (positional(digits)) {
        return stop("a positional argument is not modelled");
      }
    }
    if (at < format.size() && format[at] == '.') {
      ++at;
      if (at < format.size() && format[at] == '*') {
        ++at;
        const std::size_t digits = at;
        while (at < format.size() && is_digit(format[at])) {
          ++at;
        }
        if (positional(digits)) {
          return stop("a positional argument is not modelled");
        }
        out.arguments.push_back(FormatArgument{FormatArgumentClass::Integer, 4});
      } else {
        const std::size_t digits = at;
        while (at < format.size() && is_digit(format[at])) {
          ++at;
        }
        if (positional(digits)) {
          return stop("a positional argument is not modelled");
        }
      }
    }
    const Length length = read_length(format, at);
    if (at >= format.size()) {
      return stop("the format ends before a conversion");
    }
    const char conversion = format[at++];
    switch (conversion) {
      case '%':  // a literal percent: no argument
      case 'm':  // strerror(errno), a GNU and BSD extension: no argument
        break;
      case 'd':
      case 'i':
      case 'o':
      case 'u':
      case 'x':
      case 'X':
        if (length == Length::LongDouble) {
          return stop("the conversion %" + conversion_text(conversion) + " takes no long double");
        }
        out.arguments.push_back(
            FormatArgument{FormatArgumentClass::Integer,
                           is_wide_integer(length) ? std::uint8_t{8} : std::uint8_t{4}});
        break;
      case 'c':  // int, or wint_t for %lc, both 4 bytes
        out.arguments.push_back(FormatArgument{FormatArgumentClass::Integer, 4});
        break;
      case 's':  // a pointer to char or wchar_t
      case 'p':  // a pointer
      case 'n':  // a pointer to int
        out.arguments.push_back(FormatArgument{FormatArgumentClass::Integer, 8});
        break;
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G':
      case 'a':
      case 'A':
        if (length == Length::LongDouble) {
          return stop("a long double argument is not passed in a register");
        }
        out.arguments.push_back(FormatArgument{FormatArgumentClass::FloatingPoint, 8});
        break;
      default:
        return stop("the conversion %" + conversion_text(conversion) + " is not modelled");
    }
  }
  out.known = true;
  return out;
}

FormatAnalysis analyze_scanf_format(std::string_view format) {
  FormatAnalysis out;
  std::size_t at = 0;
  auto stop = [&out](std::string reason) {
    out.known = false;
    out.reason = std::move(reason);
    return out;
  };
  while (at < format.size()) {
    if (format[at] != '%') {
      ++at;
      continue;
    }
    ++at;
    if (at >= format.size()) {
      return stop("the format ends with %");
    }
    // `*` suppresses the store, so the conversion reads no argument. `'` (grouping) and `m`
    // (allocate the string, a GNU extension) are flags of the destination, not arguments.
    bool suppressed = false;
    while (at < format.size() && (format[at] == '*' || format[at] == '\'' || format[at] == 'm')) {
      suppressed = suppressed || format[at] == '*';
      ++at;
    }
    // A field width is the maximum number of characters read: never an argument (unlike
    // printf's `*`).
    const std::size_t digits = at;
    while (at < format.size() && is_digit(format[at])) {
      ++at;
    }
    // POSIX positional form: `%2$d`.
    if (at < format.size() && format[at] == '$' && at != digits) {
      return stop("a positional argument is not modelled");
    }
    // glibc also takes the allocation flag after the width: `%5ms`.
    if (at < format.size() && format[at] == 'm') {
      ++at;
    }
    read_length(format, at);
    if (at >= format.size()) {
      return stop("the format ends before a conversion");
    }
    const char conversion = format[at++];
    switch (conversion) {
      case '%':  // a literal percent: no argument
        break;
      case '[': {  // a scanset: an optional ^, and a ] first is part of the set
        if (at < format.size() && format[at] == '^') {
          ++at;
        }
        if (at < format.size() && format[at] == ']') {
          ++at;
        }
        while (at < format.size() && format[at] != ']') {
          ++at;
        }
        if (at >= format.size()) {
          return stop("a scanset is not closed");
        }
        ++at;
        if (!suppressed) {
          out.arguments.push_back(FormatArgument{FormatArgumentClass::Integer, 8});
        }
        break;
      }
      case 'd':
      case 'i':
      case 'o':
      case 'u':
      case 'x':
      case 'X':
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G':
      case 'a':
      case 'A':
      case 'c':
      case 's':
      case 'p':
      case 'n':
        // Every scanf conversion stores its result through a pointer, whatever the length
        // modifier says the pointed-to type is: `%d` an `int *`, `%hhd` a `signed char *`,
        // `%lf` a `double *`, `%s` a `char *`, `%n` an `int *`.
        if (!suppressed) {
          out.arguments.push_back(FormatArgument{FormatArgumentClass::Integer, 8});
        }
        break;
      default:
        return stop("the conversion %" + conversion_text(conversion) + " is not modelled");
    }
  }
  out.known = true;
  return out;
}

}  // namespace donkey::internal
