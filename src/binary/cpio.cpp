#include "donkey/binary/cpio.h"

#include <cstring>
#include <string_view>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::size_t kHeaderSize = 110;
constexpr std::string_view kMagicNewc = "070701";
constexpr std::string_view kMagicCrc = "070702";
constexpr std::string_view kTrailerName = "TRAILER!!!";

bool parse_hex8(std::span<const std::byte> bytes, std::size_t offset, std::uint32_t& out) {
  if (!checked::in_range(offset, 8, bytes.size())) {
    return false;
  }
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < 8; ++i) {
    const unsigned char ch = static_cast<unsigned char>(bytes[offset + i]);
    std::uint32_t digit = 0;
    if (ch >= '0' && ch <= '9') {
      digit = static_cast<std::uint32_t>(ch - '0');
    } else if (ch >= 'a' && ch <= 'f') {
      digit = static_cast<std::uint32_t>(ch - 'a' + 10);
    } else if (ch >= 'A' && ch <= 'F') {
      digit = static_cast<std::uint32_t>(ch - 'A' + 10);
    } else {
      return false;
    }
    value = (value << 4U) | digit;
  }
  out = value;
  return true;
}

bool align4(std::uint64_t value, std::uint64_t& out) {
  const std::uint64_t rem = value & 3U;
  if (rem == 0) {
    out = value;
    return true;
  }
  return !checked::add_overflow(value, 4U - rem, out);
}

bool has_unsafe_path(std::string_view name) {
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

bool match_magic(std::span<const std::byte> data, std::uint64_t offset, CpioFormat& format) {
  if (!checked::in_range(offset, 6, data.size())) {
    return false;
  }
  if (std::memcmp(data.data() + offset, kMagicNewc.data(), 6) == 0) {
    format = CpioFormat::Newc;
    return true;
  }
  if (std::memcmp(data.data() + offset, kMagicCrc.data(), 6) == 0) {
    format = CpioFormat::Crc;
    return true;
  }
  return false;
}

}  // namespace

const char* cpio_format_name(CpioFormat format) noexcept {
  switch (format) {
    case CpioFormat::Newc:
      return "newc";
    case CpioFormat::Crc:
      return "crc";
  }
  return "newc";
}

bool is_cpio(std::span<const std::byte> data) noexcept {
  CpioFormat format = CpioFormat::Newc;
  return match_magic(data, 0, format);
}

Result<CpioIndex> read_cpio(std::span<const std::byte> data, const CpioOptions& options) {
  CpioFormat first_format = CpioFormat::Newc;
  if (!match_magic(data, 0, first_format)) {
    return Diagnostic::make(Status::InvalidInput, "cpio.bad_magic",
                            "data does not start with SVR4 CPIO magic 070701 or 070702", 0);
  }

  CpioIndex index;
  index.format = first_format;
  const std::size_t max_name = options.max_name_bytes == 0 ? 1U : options.max_name_bytes;
  std::uint64_t offset = 0;

  while (offset < data.size()) {
    CpioFormat entry_format = CpioFormat::Newc;
    if (!checked::in_range(offset, kHeaderSize, data.size())) {
      index.partial = true;
      index.note = "truncated CPIO header";
      return index;
    }
    if (!match_magic(data, offset, entry_format)) {
      index.partial = true;
      index.note = "invalid CPIO entry magic";
      return index;
    }

    const auto off = static_cast<std::size_t>(offset);
    CpioEntry entry;
    std::uint32_t filesize32 = 0;
    std::uint32_t namesize = 0;
    if (!parse_hex8(data, off + 6, entry.ino) || !parse_hex8(data, off + 14, entry.mode) ||
        !parse_hex8(data, off + 22, entry.uid) || !parse_hex8(data, off + 30, entry.gid) ||
        !parse_hex8(data, off + 38, entry.nlink) || !parse_hex8(data, off + 46, entry.mtime) ||
        !parse_hex8(data, off + 54, filesize32) || !parse_hex8(data, off + 62, entry.devmajor) ||
        !parse_hex8(data, off + 70, entry.devminor) ||
        !parse_hex8(data, off + 78, entry.rdevmajor) ||
        !parse_hex8(data, off + 86, entry.rdevminor) || !parse_hex8(data, off + 94, namesize) ||
        !parse_hex8(data, off + 102, entry.check)) {
      index.partial = true;
      index.note = "malformed hexadecimal field in CPIO header";
      return index;
    }
    entry.filesize = filesize32;

    if (namesize == 0 || namesize > max_name) {
      index.partial = true;
      index.note = "CPIO entry name length is zero or exceeds limit";
      return index;
    }
    std::uint64_t name_end = 0;
    std::uint64_t data_offset = 0;
    if (checked::add_overflow(offset, static_cast<std::uint64_t>(kHeaderSize) + namesize,
                              name_end) ||
        name_end > data.size() || !align4(name_end, data_offset) || data_offset > data.size()) {
      index.partial = true;
      index.note = "CPIO entry name or alignment padding runs past end of input";
      return index;
    }

    const auto name_bytes = data.subspan(static_cast<std::size_t>(offset + kHeaderSize), namesize);
    if (name_bytes.back() != std::byte{0}) {
      index.partial = true;
      index.note = "CPIO entry name is not NUL-terminated";
      return index;
    }
    entry.name.reserve(namesize - 1);
    for (std::size_t i = 0; i + 1 < name_bytes.size(); ++i) {
      const auto b = static_cast<unsigned char>(name_bytes[i]);
      if (b < 0x20U || b == 0x7FU) {
        index.partial = true;
        index.note = "CPIO entry name contains embedded NUL or control byte";
        return index;
      }
      entry.name.push_back(static_cast<char>(b));
    }

    std::uint64_t data_end = 0;
    std::uint64_t next_offset = 0;
    if (checked::add_overflow(data_offset, entry.filesize, data_end) || data_end > data.size() ||
        !align4(data_end, next_offset) || next_offset > data.size()) {
      index.partial = true;
      index.note = "CPIO entry payload or alignment padding runs past end of input";
      return index;
    }

    if (entry.name == kTrailerName) {
      if (entry.filesize != 0) {
        index.partial = true;
        index.note = "CPIO TRAILER!!! entry carries non-zero payload";
      }
      return index;
    }

    if (index.entries.size() >= options.max_entries) {
      index.partial = true;
      index.note = "CPIO entry limit reached";
      return index;
    }

    entry.data_offset = data_offset;
    entry.unsafe_path = has_unsafe_path(entry.name);
    if (entry_format == CpioFormat::Crc && entry.is_regular_file()) {
      std::uint32_t sum = 0;
      const auto payload = data.subspan(static_cast<std::size_t>(data_offset),
                                        static_cast<std::size_t>(entry.filesize));
      for (std::byte b : payload) {
        sum += static_cast<std::uint32_t>(static_cast<unsigned char>(b));
      }
      entry.checksum_valid = (sum == entry.check);
    }

    index.entries.push_back(std::move(entry));
    offset = next_offset;
  }

  index.partial = true;
  index.note = "CPIO archive ended without TRAILER!!! entry";
  return index;
}

}  // namespace donkey
