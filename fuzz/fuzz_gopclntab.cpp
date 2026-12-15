// libFuzzer entry point for the Go pclntab reader (G25-T1). The input is the bytes of one
// `.gopclntab` section. The harness asserts that the reader never crashes, that a rejection
// carries a `gopclntab.` code, and that every function it reports has a nonzero start and
// size, starts strictly increase, names stay printable within the cap, and the counts stay
// within the function cap.
//
// Build: cmake -DDONKEY_BUILD_FUZZERS=ON with clang (see CMakeLists.txt)
// Run:   build/fuzz-clang/fuzz_gopclntab <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

#include "donkey/binary/gopclntab.h"

namespace {

void check(const donkey::Result<donkey::GoPcLnTabReadResult>& result) {
  if (!result) {
    if (result.diagnostic().code.rfind("gopclntab.", 0) != 0) {
      std::abort();
    }
    return;
  }
  const donkey::GoPcLnTabReadResult& read = result.value();
  if (read.version == donkey::GoPcLnTabVersion::Unknown ||
      read.functions.size() > donkey::kGoPcLnTabMaxFunctions ||
      read.malformed > donkey::kGoPcLnTabMaxFunctions) {
    std::abort();
  }
  std::uint64_t previous = 0;
  for (const donkey::GoFunction& function : read.functions) {
    if (function.start == 0 || function.size == 0 || function.start <= previous ||
        function.name.size() > donkey::kGoPcLnTabMaxNameLength) {
      std::abort();
    }
    for (const char c : function.name) {
      const auto byte = static_cast<unsigned char>(c);
      if (byte < 0x20U || byte > 0x7EU) {
        std::abort();
      }
    }
    previous = function.start;
  }
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  constexpr std::size_t kMaxFuzzInput = 1U << 20;
  if (size == 0 || size > kMaxFuzzInput) {
    return 0;
  }
  const std::span<const std::byte> section(reinterpret_cast<const std::byte*>(data), size);
  // Both pointer sizes are tried, so a table of either width is reached.
  check(donkey::read_gopclntab(section, 8, donkey::Endian::Little));
  check(donkey::read_gopclntab(section, 4, donkey::Endian::Little));
  return 0;
}
