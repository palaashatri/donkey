#pragma once

// SVR4 portable ASCII CPIO reader (`070701` newc and `070702` crc, #264 / #111):
// lists the entries of Linux initramfs, firmware, and ramdisk archives without
// extracting them. Every header field, name length, file size, and 4-byte
// alignment padding is checked with overflow-safe arithmetic; no allocation is
// sized from untrusted input.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

enum class CpioFormat : std::uint8_t {
  Newc,
  Crc,
};

const char* cpio_format_name(CpioFormat format) noexcept;

struct CpioEntry {
  std::string name;
  std::uint32_t ino = 0;
  std::uint32_t mode = 0;
  std::uint32_t uid = 0;
  std::uint32_t gid = 0;
  std::uint32_t nlink = 0;
  std::uint32_t mtime = 0;
  std::uint64_t filesize = 0;
  std::uint32_t devmajor = 0;
  std::uint32_t devminor = 0;
  std::uint32_t rdevmajor = 0;
  std::uint32_t rdevminor = 0;
  std::uint32_t check = 0;
  std::uint64_t data_offset = 0;
  bool checksum_valid = true;  ///< Always true for `Newc`; byte-sum check for `Crc` regular files.
  bool unsafe_path = false;    ///< True for leading `/`, `\`, `:`, or `..` path components.

  [[nodiscard]] bool is_directory() const noexcept { return (mode & 0170000U) == 0040000U; }
  [[nodiscard]] bool is_regular_file() const noexcept { return (mode & 0170000U) == 0100000U; }
  [[nodiscard]] bool is_symlink() const noexcept { return (mode & 0170000U) == 0120000U; }
};

struct CpioIndex {
  CpioFormat format = CpioFormat::Newc;
  std::vector<CpioEntry> entries;
  bool partial = false;
  std::string note;
};

struct CpioOptions {
  std::size_t max_entries = 100'000;
  std::size_t max_name_bytes = 4096;
};

/// True when `data` begins with the 6-byte `070701` or `070702` CPIO magic.
[[nodiscard]] bool is_cpio(std::span<const std::byte> data) noexcept;

/// Lists entries of a SVR4 ASCII CPIO archive. If offset 0 does not carry a
/// `070701` or `070702` header magic, returns `Status::InvalidInput` with code
/// `cpio.bad_magic`. Later truncation, bad headers, or limit hits keep prior
/// entries and set `partial = true` with a diagnostic `note`.
[[nodiscard]] Result<CpioIndex> read_cpio(std::span<const std::byte> data,
                                          const CpioOptions& options = {});

}  // namespace donkey
