// libFuzzer entry point for the Mach-O Objective-C metadata reader (G25-T3). The input is a
// file. It is parsed as a binary; a Mach-O image's class lists, category lists, method lists
// and selector references are read. The harness asserts that the reader never crashes, that a
// rejection carries an `objc.` code, and that the caps hold (classes, categories, total
// methods, selector refs).
//
// Build: cmake --preset fuzz-macos with clang (see CMakeLists.txt), or -DDONKEY_BUILD_FUZZERS=ON
// Run:   build/fuzz/fuzz_objc <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

#include "donkey/binary/image.h"
#include "donkey/binary/objc.h"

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
  auto read = donkey::read_objc_of_image(image.value(), bytes);
  if (!read) {
    if (read.diagnostic().code.rfind("objc.", 0) != 0) {
      std::abort();
    }
    return 0;
  }
  const donkey::ObjcMetadata& result = read.value();
  if (result.classes.size() > donkey::kObjcMaxClasses ||
      result.categories.size() > donkey::kObjcMaxCategories ||
      result.selector_refs.size() > donkey::kObjcMaxSelectorRefs) {
    std::abort();
  }
  std::size_t total_methods = 0;
  for (const donkey::ObjcClass& cls : result.classes) {
    if (cls.name.empty() || cls.methods.size() > donkey::kObjcMaxMethodsPerClass * 2) {
      std::abort();
    }
    total_methods += cls.methods.size();
    for (const donkey::ObjcMethod& method : cls.methods) {
      if (method.selector.empty()) {
        std::abort();
      }
    }
  }
  for (const donkey::ObjcCategory& category : result.categories) {
    if (category.name.empty() || category.class_name.empty() ||
        category.methods.size() > donkey::kObjcMaxMethodsPerClass * 2) {
      std::abort();
    }
    total_methods += category.methods.size();
    for (const donkey::ObjcMethod& method : category.methods) {
      if (method.selector.empty()) {
        std::abort();
      }
    }
  }
  if (total_methods > donkey::kObjcMaxTotalMethods) {
    std::abort();
  }
  for (const auto& [slot, selector] : result.selector_refs) {
    if (slot == 0 || selector.empty()) {
      std::abort();
    }
  }
  return 0;
}
