// libFuzzer entry point for the PE x64 exception-data reader (G23-T5). The input is a file. It is
// parsed as a binary; a PE image's UNWIND_INFO records, SEH scope tables and C++ FuncInfo are
// read. The harness asserts that the reader never crashes, that a rejection carries a `pe.` or
// `binary.` code, that every reported range is non-empty, that the counts add up, and that the
// handler targets of a function are unique.
//
// Build: cmake -DDONKEY_BUILD_FUZZERS=ON with clang (see CMakeLists.txt)
// Run:   build/fuzz-clang/fuzz_xdata <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>

#include "donkey/binary/image.h"
#include "donkey/binary/xdata.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  constexpr std::size_t kMaxFuzzInput = 4U * 1024U * 1024U;
  if (size == 0 || size > kMaxFuzzInput) {
    return 0;
  }
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  auto image = donkey::parse_binary(bytes, "<fuzz>");
  if (!image) {
    return 0;
  }
  constexpr std::size_t kLimit = 4096;
  auto read = donkey::read_xdata_of_image(image.value(), bytes, kLimit);
  if (!read) {
    if (read.diagnostic().code.rfind("pe.", 0) != 0 &&
        read.diagnostic().code.rfind("binary.", 0) != 0) {
      std::abort();
    }
    return 0;
  }
  const donkey::XdataReadResult& result = read.value();
  if (result.entries > kLimit || result.functions.size() + result.malformed > result.entries ||
      result.handlers > result.functions.size() || result.exception_data > result.handlers ||
      result.undecoded_handlers > result.handlers + result.exception_data) {
    std::abort();
  }
  for (const donkey::XdataFunction& function : result.functions) {
    if (function.start == 0 || function.size == 0 || function.version == 0 ||
        function.version > 2) {
      std::abort();
    }
    const auto targets = donkey::handler_targets(function);
    for (std::size_t i = 1; i < targets.size(); ++i) {
      for (std::size_t j = 0; j < i; ++j) {
        if (targets[i] == targets[j]) {
          std::abort();
        }
      }
    }
  }
  return 0;
}
