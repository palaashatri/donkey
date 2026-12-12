// libFuzzer entry point for the Go buildinfo reader (G25-T1 step 5). The input is the bytes of
// one `.go.buildinfo` / `__go_buildinfo` section. The harness asserts that the reader never
// crashes, that a rejection carries a `gobuildinfo.` code, and that every field it reports stays
// within its cap and free of control bytes (a tab is allowed only in a setting value). The image
// reader is also driven with the input as the section of a synthetic ELF image, so the pre-1.18
// pointer form's resolution is fuzzed too.
//
// Build: cmake -DDONKEY_BUILD_FUZZERS=ON with clang (see CMakeLists.txt)
// Run:   build/fuzz-clang/fuzz_gobuildinfo <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

#include "donkey/binary/gobuildinfo.h"

namespace {

bool field_ok(const std::string& text, bool allow_tab, std::size_t cap) {
  if (text.size() > cap) {
    return false;
  }
  for (const char ch : text) {
    const auto byte = static_cast<unsigned char>(ch);
    if (byte == 0x7FU || (byte < 0x20U && !(allow_tab && byte == '\t'))) {
      return false;
    }
  }
  return true;
}

void check(const donkey::Result<donkey::GoBuildInfo>& result) {
  if (!result) {
    if (result.diagnostic().code.rfind("gobuildinfo.", 0) != 0) {
      std::abort();
    }
    return;
  }
  const donkey::GoBuildInfo& info = result.value();
  if (!info.present || info.go_version.empty() ||
      !field_ok(info.go_version, false, donkey::kGoBuildInfoMaxVersionLength) ||
      !field_ok(info.path, false, donkey::kGoBuildInfoMaxModinfoLength) ||
      !field_ok(info.main_module_path, false, donkey::kGoBuildInfoMaxModinfoLength) ||
      !field_ok(info.main_module_version, false, donkey::kGoBuildInfoMaxModinfoLength) ||
      !field_ok(info.main_module_sum, false, donkey::kGoBuildInfoMaxModinfoLength) ||
      info.settings.size() > donkey::kGoBuildInfoMaxSettings) {
    std::abort();
  }
  for (const donkey::GoBuildSetting& setting : info.settings) {
    if (setting.key.empty() ||
        !field_ok(setting.key, false, donkey::kGoBuildInfoMaxModinfoLength) ||
        !field_ok(setting.value, true, donkey::kGoBuildInfoMaxModinfoLength)) {
      std::abort();
    }
  }
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  constexpr std::size_t kMaxFuzzInput = 1U << 20;
  if (size == 0 || size > kMaxFuzzInput) {
    return 0;
  }
  const std::span<const std::byte> section(reinterpret_cast<const std::byte*>(data), size);
  // Both pointer sizes and both byte orders are tried, so a blob of either shape is reached.
  check(donkey::read_gobuildinfo(section, 8, donkey::Endian::Little));
  check(donkey::read_gobuildinfo(section, 4, donkey::Endian::Little));
  check(donkey::read_gobuildinfo(section, 8, donkey::Endian::Big));

  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.bits = 64;
  donkey::Section buildinfo;
  buildinfo.name = ".go.buildinfo";
  buildinfo.address = 0x1000;
  buildinfo.file_offset = 0;
  buildinfo.file_size = size;
  buildinfo.has_file_data = true;
  image.sections.push_back(buildinfo);
  check(donkey::read_gobuildinfo_of_image(image, section));
  return 0;
}
