#include "names.h"

#include "donkey/binary/demangle.h"

namespace donkey::ui {

std::string readable_name(std::string_view raw) {
  // Rust first: a legacy Rust name is also `_Z`-prefixed, and the Itanium demangler would
  // print its hash element as a name component. A Rust name the Rust demangler refuses
  // stays raw rather than falling through to the Itanium one.
  if (is_rust_name(raw)) {
    auto demangled = demangle_rust(raw);
    return demangled ? demangled.value() : std::string(raw);
  }
  if (is_itanium_name(raw)) {
    auto demangled = demangle_itanium(raw);
    if (demangled) {
      return demangled.value();
    }
  } else if (is_msvc_name(raw)) {
    auto demangled = demangle_msvc(raw);
    if (demangled) {
      return demangled.value();
    }
  }
  // Swift last: its `$s`/`$S` prefix is disjoint from `_Z` and `?`, and a Swift name the
  // Swift demangler refuses stays raw (G25-T4).
  if (is_swift_name(raw)) {
    auto demangled = demangle_swift(raw);
    return demangled ? demangled.value() : std::string(raw);
  }
  return std::string(raw);
}

const std::string& cached_readable_name(std::unordered_map<std::string, std::string>& cache,
                                        const std::string& raw) {
  const auto found = cache.find(raw);
  if (found != cache.end()) {
    return found->second;
  }
  return cache.emplace(raw, readable_name(raw)).first->second;
}

}  // namespace donkey::ui
