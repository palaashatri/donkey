// libFuzzer entry point for the demanglers: Itanium (G10-T1), MSVC (G10-T2), Rust legacy
// and v0 (G25-T2) and Swift `$s`/`$S` (G25-T4). The input is the name text. The harness
// asserts that the demanglers never crash, that every rejection carries a `demangle.` code,
// and that an accepted name stays within the output limit.
//
// Build: cmake --preset fuzz-macos
// Run:   build/fuzz-macos/fuzz_demangle tests/fuzz/corpus/demangle -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

#include "donkey/binary/demangle.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::string_view name(reinterpret_cast<const char*>(data), size);
  const donkey::DemangleOptions options;
  // All schemes share the contract: a rejection carries a `demangle.` code, and an accepted
  // name stays within the output limit. Rust is tried before Itanium because a legacy Rust
  // name is also `_Z`-prefixed (G25-T2); Swift is tried last, after Itanium and MSVC, as in
  // the display paths (its prefix is disjoint from `_Z` and `?`). A name in no scheme falls
  // back to the Itanium demangler, which reports `demangle.not_mangled`.
  const auto demangled = donkey::is_rust_name(name)      ? donkey::demangle_rust(name, options)
                         : donkey::is_itanium_name(name) ? donkey::demangle_itanium(name, options)
                         : donkey::is_msvc_name(name)    ? donkey::demangle_msvc(name, options)
                         : donkey::is_swift_name(name)   ? donkey::demangle_swift(name, options)
                                                         : donkey::demangle_itanium(name, options);
  if (!demangled) {
    // A rejection must carry a code in the demangler's namespace, so it can be reported.
    if (demangled.diagnostic().code.rfind("demangle.", 0) != 0) {
      std::abort();
    }
    return 0;
  }
  if (demangled.value().size() > options.max_output_bytes) {
    std::abort();  // the output limit is part of the contract
  }
  return 0;
}
