#pragma once

// Demanglers for the Itanium C++ ABI (G10-T1), MSVC decoration (G10-T2), Rust legacy and
// v0 mangling (G25-T2) and Swift `$s`/`$S` mangling (G25-T4). Each is written from the public
// grammar of its scheme; no demangler's source was used. The output follows the reference
// tool's spelling (GNU c++filt, llvm-undname, rustfilt, swift demangle). The Itanium, MSVC
// and Rust corpus tests record those tools' output; the Swift corpus is derived from the
// mangling documentation and has not been checked against `swift demangle` (no Swift
// toolchain on the generating host).

#include <cstddef>
#include <string>
#include <string_view>

#include "donkey/core/result.h"

namespace donkey {

struct DemangleOptions {
  std::size_t max_input_bytes = 4096;
  int max_depth = 256;
  std::size_t max_output_bytes = 16 * 1024;
};

/// True when `name` begins with the Itanium `_Z` prefix, or the Mach-O spelling that adds one
/// extra leading underscore (`__Z`).
[[nodiscard]] bool is_itanium_name(std::string_view name) noexcept;

/// Demangles an Itanium-ABI name, for example `_ZN3foo3barEi` to `foo::bar(int)`. The extra
/// leading underscore of a Mach-O symbol (`__ZN...`) is accepted. Errors are `InvalidInput` with a
/// code under `demangle.`: `not_mangled` for a name without the `_Z` prefix, `syntax` for a
/// malformed or unsupported name, and `too_long`, `too_deep` and `too_large` for the limits in
/// `DemangleOptions`.
[[nodiscard]] Result<std::string> demangle_itanium(std::string_view name,
                                                   const DemangleOptions& options = {});

/// True when `name` begins with the MSVC `?` prefix.
[[nodiscard]] bool is_msvc_name(std::string_view name) noexcept;

/// Demangles an MSVC-decorated name (G10-T2) for the 64-bit forms the corpus covers: functions
/// and data with `__cdecl`, member access, `static` and `virtual`, constructors, destructors,
/// the common operators, builtin and class types, pointers and references, back references
/// and `...`. Output follows `llvm-undname`'s spelling, which the corpus records. Names outside
/// that grammar (templates, arrays, string literals, vftables, `__thiscall`) are `Unsupported`
/// (`demangle.unsupported`), never guessed; malformed names are `demangle.syntax`.
[[nodiscard]] Result<std::string> demangle_msvc(std::string_view name,
                                                const DemangleOptions& options = {});

/// True when `name` is a Rust symbol in either mangling scheme (G25-T2): a v0 name (`_R`
/// followed by a path tag, RFC 2603), or a legacy name (`_ZN` length-prefixed elements ending
/// in the hash element `h` followed by 16 hex digits, optionally followed by a `.` or `@`
/// suffix). The one extra underscore of a Mach-O spelling (`__R`, `__ZN`) is accepted.
/// A legacy Rust name also satisfies `is_itanium_name`, so callers that offer both schemes
/// must ask this first.
[[nodiscard]] bool is_rust_name(std::string_view name) noexcept;

/// Demangles a Rust name in the legacy or the v0 (RFC 2603) scheme. The output follows
/// `rustfilt`'s spelling, which the corpus (tests/fixtures/rust/rust-pairs.txt) records:
/// legacy `$...$` escapes are decoded and the hash element is dropped; v0 paths print with
/// their generic arguments, const arguments, binders and lifetimes, back references are
/// expanded, and Punycode identifiers are decoded. The extra leading underscore of a Mach-O
/// spelling is accepted. Errors are `InvalidInput` with a code under `demangle.`:
/// `not_mangled` for a name in neither scheme, `syntax` for a malformed name (a bad length,
/// a bad Punycode identifier, a back reference to before the path, a malformed legacy hash
/// element), `unsupported` for a name outside the implemented grammar, and `too_long`,
/// `too_deep` and `too_large` for the limits in `DemangleOptions`. A rejected name is never
/// returned as a best-effort demangling; the caller keeps the raw name.
[[nodiscard]] Result<std::string> demangle_rust(std::string_view name,
                                                const DemangleOptions& options = {});

/// True when `name` is a Swift symbol in the stable mangling scheme (G25-T4): `$s` or `$S`
/// followed by a mangled global. The one extra underscore of a Mach-O spelling (`_$s`,
/// `_$S`) is accepted. The pre-4.2 `_T` mangling is not a Swift name for dispatch purposes;
/// `demangle_swift` reports it as `demangle.unsupported` when asked directly.
[[nodiscard]] bool is_swift_name(std::string_view name) noexcept;

/// Demangles a Swift `$s`/`$S` name (G25-T4): a subset of the public mangling grammar
/// (modules and nominal and protocol types, standard substitutions, bound-generic types
/// with the Array, Dictionary and Optional spellings, tuple and function types, generic
/// parameters and signatures with protocol requirements, and the function, variable,
/// subscript and constructor entities). The output intends to follow `swift demangle`'s
/// spelling; the corpus (tests/fixtures/swift/swift-pairs.txt) is derived from the mangling
/// documentation and has not been verified against `swift demangle` (no Swift toolchain on
/// the generating host). The extra leading
/// underscore of a Mach-O spelling is accepted. Errors are `InvalidInput` with a code
/// under `demangle.`: `not_mangled` for a name without the `$s`/`$S` prefix, `syntax` for
/// a malformed name (a truncated identifier, a substitution index out of range, a list
/// with no separator), `unsupported` for a name outside the implemented grammar (including
/// the `_T` mangling by decision), and `too_long`, `too_deep` and `too_large` for the
/// limits in `DemangleOptions`. A rejected name is never returned as a best-effort
/// demangling; the caller keeps the raw name.
[[nodiscard]] Result<std::string> demangle_swift(std::string_view name,
                                                 const DemangleOptions& options = {});

}  // namespace donkey
