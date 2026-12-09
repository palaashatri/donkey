#pragma once

// The arguments a printf-family format string reads (G21-T4). A variadic call
// through an import stub with a library prototype can only be given the
// arguments its caller passes when the count is known: the prototype gives the
// fixed part, and a constant format string gives the rest. This reads the
// format, bounded, and says what it does not understand instead of guessing.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace donkey::internal {

/// What one conversion of a format reads: an integer-class value (an int, a
/// long, a pointer...) passed in an integer register, or a double passed in a
/// floating-point register.
enum class FormatArgumentClass : std::uint8_t { Integer, FloatingPoint };

struct FormatArgument {
  FormatArgumentClass cls = FormatArgumentClass::Integer;
  /// Width of the value the conversion reads, in bytes: 4 for int, 8 for long,
  /// long long, size_t or a pointer.
  std::uint8_t width = 4;
};

struct FormatAnalysis {
  /// Every conversion up to the end of the format was understood.
  bool known = false;
  /// Why reading stopped, when !known. Empty when known.
  std::string reason;
  /// One entry per conversion that reads an argument, in the order the
  /// arguments are passed. A format that stops early lists the arguments
  /// before the stop.
  std::vector<FormatArgument> arguments;
};

/// Read a printf-family format string. Stops at the first conversion it does
/// not model: a positional argument (`%1$d`), a long double (`%Lf`), an
/// unknown conversion. `%%` and `%m` read no argument; a `*` width or
/// precision reads an int each. `known` says whether the whole format was
/// read.
[[nodiscard]] FormatAnalysis analyze_printf_format(std::string_view format);

}  // namespace donkey::internal
