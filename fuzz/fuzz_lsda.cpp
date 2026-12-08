// libFuzzer entry point for the Itanium LSDA reader (G23-T4). The input is the bytes from one
// LSDA to the end of its section. The harness asserts that the reader never crashes, that a
// rejection carries an `lsda.` code, that the call-site count stays within the limit, and that
// no returned entry is the table terminator (a start of 0).
//
// Build: cmake -DDONKEY_BUILD_FUZZERS=ON with clang (see CMakeLists.txt)
// Run:   build/fuzz-clang/fuzz_lsda <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

#include "donkey/binary/lsda.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  constexpr std::size_t kMaxFuzzInput = 1U << 20;
  if (size == 0 || size > kMaxFuzzInput) {
    return 0;
  }
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  // The first byte picks the pointer size, as in fuzz_eh_frame, so both forms are reached.
  const unsigned pointer_size = (data[0] & 1U) != 0 ? 8U : 4U;
  constexpr std::size_t kLimit = 4096;
  const auto result = donkey::read_lsda(bytes, 0x400000, 0x401000, pointer_size,
                                       donkey::Endian::Little, kLimit);
  if (!result) {
    if (result.diagnostic().code.rfind("lsda.", 0) != 0) {
      std::abort();
    }
    return 0;
  }
  const donkey::Lsda& lsda = result.value();
  if (lsda.call_sites.size() > kLimit) {
    std::abort();
  }
  for (const donkey::LsdaCallSite& site : lsda.call_sites) {
    if (site.start == 0) {
      std::abort();  // the terminator entry is never returned
    }
  }
  return 0;
}
