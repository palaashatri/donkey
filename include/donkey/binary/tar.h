#pragma once

// POSIX ustar / GNU tar archive reader (#264 / #111): lists the entries of
// firmware rootfs tarballs, SDK packages, and embedded archives without
// extracting them. Every 512-byte header, checksum, octal field, long-name
// extension (`L`), and block-aligned payload is bounds-checked with
// overflow-safe arithmetic; no allocation is sized from untrusted input.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

enum class TarEntryKind : std::uint8_t {
  Regular,
  HardLink,
  Symlink,
  CharDevice,
  BlockDevice,
  Directory,
  Fifo,
  Other,
};

const char* tar_entry_kind_name(TarEntryKind kind) noexcept;

struct TarEntry {
  std::string name;
  std::string link_name;
  TarEntryKind kind = TarEntryKind::Regular;
  std::uint32_t mode = 0;
  std::uint32_t uid = 0;
  std::uint32_t gid = 0;
  std::uint64_t size = 0;
  std::uint64_t mtime = 0;
  std::uint64_t data_offset = 0;
  bool unsafe_path = false;  ///< True for leading `/`, `\`, `:`, or `..` components.
};

struct TarIndex {
  std::vector<TarEntry> entries;
  bool partial = false;
  std::string note;
};

struct TarOptions {
  std::size_t max_entries = 100'000;
  std::size_t max_name_bytes = 4096;
};

/// True when `data` begins with a valid 512-byte ustar/GNU tar header and matching checksum.
[[nodiscard]] bool is_tar(std::span<const std::byte> data) noexcept;

/// Lists entries of a POSIX ustar / GNU tar archive. A bad initial header or
/// invalid magic/checksum at offset 0 returns `Status::InvalidInput` with code
/// `tar.bad_header`. Later truncation, corruption, or limit hits keep prior
/// entries and set `partial = true` with a diagnostic `note`.
[[nodiscard]] Result<TarIndex> read_tar(std::span<const std::byte> data,
                                        const TarOptions& options = {});

}  // namespace donkey
