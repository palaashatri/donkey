#include "donkey/binary/tar.h"

#include <cstring>
#include <string_view>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::size_t kBlockSize = 512;

bool is_zero_block(std::span<const std::byte> block) noexcept {
  for (std::byte b : block) {
    if (b != std::byte{0}) {
      return false;
    }
  }
  return true;
}

bool parse_octal(std::span<const std::byte> field, std::uint64_t& out) noexcept {
  std::size_t i = 0;
  while (i < field.size() && (field[i] == std::byte{' '} || field[i] == std::byte{0})) {
    ++i;
  }
  if (i == field.size()) {
    out = 0;
    return true;
  }
  std::uint64_t value = 0;
  bool any_digit = false;
  for (; i < field.size(); ++i) {
    const auto ch = static_cast<unsigned char>(field[i]);
    if (ch == ' ' || ch == 0) {
      break;
    }
    if (ch < '0' || ch > '7') {
      return false;
    }
    any_digit = true;
    const std::uint64_t digit = static_cast<std::uint64_t>(ch - '0');
    if (value > (UINT64_MAX - digit) / 8U) {
      return false;
    }
    value = value * 8U + digit;
  }
  for (; i < field.size(); ++i) {
    const auto ch = static_cast<unsigned char>(field[i]);
    if (ch != ' ' && ch != 0) {
      return false;
    }
  }
  if (!any_digit) {
    return false;
  }
  out = value;
  return true;
}

std::string read_fixed_str(std::span<const std::byte> field) {
  std::size_t len = 0;
  while (len < field.size() && field[len] != std::byte{0}) {
    ++len;
  }
  return std::string(reinterpret_cast<const char*>(field.data()), len);
}

bool valid_text(std::string_view text) noexcept {
  for (char ch : text) {
    const auto b = static_cast<unsigned char>(ch);
    if (b < 0x20U || b == 0x7FU) {
      return false;
    }
  }
  return true;
}

bool has_unsafe_path(std::string_view name) noexcept {
  if (name.empty() || name.front() == '/' || name.front() == '\\') {
    return true;
  }
  std::size_t pos = 0;
  for (std::size_t i = 0; i < name.size(); ++i) {
    const char ch = name[i];
    if (ch == '\\' || ch == ':') {
      return true;
    }
    if (ch == '/') {
      if (name.substr(pos, i - pos) == "..") {
        return true;
      }
      pos = i + 1;
    }
  }
  return name.substr(pos) == "..";
}

bool check_magic_and_checksum(std::span<const std::byte> block, bool& is_posix_ustar) noexcept {
  if (block.size() < kBlockSize) {
    return false;
  }
  const bool posix = std::memcmp(block.data() + 257, "ustar\0", 6) == 0;
  const bool gnu = std::memcmp(block.data() + 257, "ustar ", 6) == 0;
  if (!posix && !gnu) {
    return false;
  }
  std::uint64_t expected = 0;
  if (!parse_octal(block.subspan(148, 8), expected)) {
    return false;
  }
  std::uint64_t sum = 0;
  for (std::size_t i = 0; i < kBlockSize; ++i) {
    const unsigned char b = (i >= 148 && i < 156) ? static_cast<unsigned char>(' ')
                                                  : static_cast<unsigned char>(block[i]);
    sum += b;
  }
  if (sum != expected) {
    return false;
  }
  is_posix_ustar = posix;
  return true;
}

bool align512(std::uint64_t value, std::uint64_t& out) noexcept {
  const std::uint64_t rem = value & (kBlockSize - 1U);
  if (rem == 0) {
    out = value;
    return true;
  }
  return !checked::add_overflow(value, kBlockSize - rem, out);
}

TarEntryKind classify_typeflag(std::byte flag) noexcept {
  switch (static_cast<char>(flag)) {
    case '0':
    case '\0':
      return TarEntryKind::Regular;
    case '1':
      return TarEntryKind::HardLink;
    case '2':
      return TarEntryKind::Symlink;
    case '3':
      return TarEntryKind::CharDevice;
    case '4':
      return TarEntryKind::BlockDevice;
    case '5':
      return TarEntryKind::Directory;
    case '6':
      return TarEntryKind::Fifo;
    default:
      return TarEntryKind::Other;
  }
}

}  // namespace

const char* tar_entry_kind_name(TarEntryKind kind) noexcept {
  switch (kind) {
    case TarEntryKind::Regular:
      return "regular";
    case TarEntryKind::HardLink:
      return "hardlink";
    case TarEntryKind::Symlink:
      return "symlink";
    case TarEntryKind::CharDevice:
      return "char";
    case TarEntryKind::BlockDevice:
      return "block";
    case TarEntryKind::Directory:
      return "directory";
    case TarEntryKind::Fifo:
      return "fifo";
    case TarEntryKind::Other:
      return "other";
  }
  return "other";
}

bool is_tar(std::span<const std::byte> data) noexcept {
  bool is_posix = false;
  return check_magic_and_checksum(data, is_posix);
}

Result<TarIndex> read_tar(std::span<const std::byte> data, const TarOptions& options) {
  bool initial_posix = false;
  if (!check_magic_and_checksum(data, initial_posix)) {
    return Diagnostic::make(Status::InvalidInput, "tar.bad_header",
                            "data does not start with a valid ustar/GNU tar header and checksum",
                            0);
  }

  TarIndex index;
  const std::size_t max_name = options.max_name_bytes == 0 ? 1U : options.max_name_bytes;
  std::uint64_t offset = 0;
  std::string pending_long_name;
  bool has_long_name = false;

  while (offset < data.size()) {
    if (!checked::in_range(offset, kBlockSize, data.size())) {
      index.partial = true;
      index.note = "truncated tar header block";
      return index;
    }
    const auto header = data.subspan(static_cast<std::size_t>(offset), kBlockSize);
    if (is_zero_block(header)) {
      if (checked::in_range(offset + kBlockSize, kBlockSize, data.size()) &&
          is_zero_block(data.subspan(static_cast<std::size_t>(offset + kBlockSize), kBlockSize))) {
        if (has_long_name) {
          index.partial = true;
          index.note = "dangling GNU long name before end of archive";
        }
        return index;
      }
      index.partial = true;
      index.note = "tar archive ended without two zero trailer blocks";
      return index;
    }

    bool is_posix = false;
    if (!check_magic_and_checksum(header, is_posix)) {
      index.partial = true;
      index.note = "invalid tar header magic or checksum";
      return index;
    }

    std::uint64_t mode = 0;
    std::uint64_t uid = 0;
    std::uint64_t gid = 0;
    std::uint64_t size = 0;
    std::uint64_t mtime = 0;
    if (!parse_octal(header.subspan(100, 8), mode) || !parse_octal(header.subspan(108, 8), uid) ||
        !parse_octal(header.subspan(116, 8), gid) || !parse_octal(header.subspan(124, 12), size) ||
        !parse_octal(header.subspan(136, 12), mtime)) {
      if (offset == 0) {
        return Diagnostic::make(Status::InvalidInput, "tar.bad_header",
                                "the first tar header has a malformed octal field", 0);
      }
      index.partial = true;
      index.note = "malformed octal field in tar header";
      return index;
    }

    std::uint64_t data_offset = 0;
    std::uint64_t data_end = 0;
    std::uint64_t next_offset = 0;
    if (checked::add_overflow(offset, kBlockSize, data_offset) ||
        checked::add_overflow(data_offset, size, data_end) || data_end > data.size() ||
        !align512(data_end, next_offset) || next_offset > data.size()) {
      index.partial = true;
      index.note = "tar entry payload or block padding runs past end of input";
      return index;
    }

    const char typeflag = static_cast<char>(header[156]);
    if (typeflag == 'L') {
      if (has_long_name || size == 0 || size > max_name + 1U) {
        index.partial = true;
        index.note = "invalid or repeated GNU long name entry";
        return index;
      }
      const auto payload =
          data.subspan(static_cast<std::size_t>(data_offset), static_cast<std::size_t>(size));
      pending_long_name = read_fixed_str(payload);
      if (pending_long_name.empty() || pending_long_name.size() > max_name ||
          !valid_text(pending_long_name)) {
        index.partial = true;
        index.note = "GNU long name is empty, oversized, or contains control bytes";
        return index;
      }
      has_long_name = true;
      offset = next_offset;
      continue;
    }

    // Metadata extension headers (`K`, `x`, `g`) are not files, and are not applied either:
    // the entry they describe may show a truncated name or link target.
    if (typeflag == 'K' || typeflag == 'x' || typeflag == 'g') {
      index.partial = true;
      if (index.note.empty()) {
        index.note =
            "tar extension headers are not applied; names or link targets may be cut short";
      }
      offset = next_offset;
      continue;
    }

    if (index.entries.size() >= options.max_entries) {
      index.partial = true;
      index.note = "tar entry limit reached";
      return index;
    }

    TarEntry entry;
    if (has_long_name) {
      entry.name = std::move(pending_long_name);
      pending_long_name.clear();
      has_long_name = false;
    } else {
      const std::string base = read_fixed_str(header.subspan(0, 100));
      const std::string prefix =
          is_posix ? read_fixed_str(header.subspan(345, 155)) : std::string();
      if (!prefix.empty()) {
        if (prefix.size() + 1U + base.size() > max_name) {
          index.partial = true;
          index.note = "tar entry name exceeds limit";
          return index;
        }
        entry.name = prefix + "/" + base;
      } else {
        entry.name = base;
      }
    }
    if (entry.name.size() > max_name) {
      index.partial = true;
      index.note = "tar entry name exceeds limit";
      return index;
    }
    if (entry.name.empty() || !valid_text(entry.name)) {
      index.partial = true;
      index.note = "tar entry name is empty or contains control bytes";
      return index;
    }

    entry.link_name = read_fixed_str(header.subspan(157, 100));
    entry.kind = classify_typeflag(header[156]);
    entry.mode = static_cast<std::uint32_t>(mode);
    entry.uid = static_cast<std::uint32_t>(uid);
    entry.gid = static_cast<std::uint32_t>(gid);
    entry.size = size;
    entry.mtime = mtime;
    entry.data_offset = data_offset;
    entry.unsafe_path = has_unsafe_path(entry.name);

    index.entries.push_back(std::move(entry));
    offset = next_offset;
  }

  index.partial = true;
  index.note = "tar archive ended without trailer blocks";
  return index;
}

}  // namespace donkey
