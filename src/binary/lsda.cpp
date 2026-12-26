#include "donkey/binary/lsda.h"

#include <limits>
#include <optional>
#include <string>

namespace donkey {
namespace {

// DW_EH_PE pointer encodings (the Linux Standard Base, "Exception Frames").
constexpr std::uint8_t kPeOmit = 0xff;
constexpr std::uint8_t kPeIndirect = 0x80;
constexpr std::uint8_t kPeFormat = 0x0f;
constexpr std::uint8_t kPeApplication = 0x70;
constexpr std::uint8_t kPeAbsptr = 0x00;
constexpr std::uint8_t kPeUleb128 = 0x01;
constexpr std::uint8_t kPeUdata2 = 0x02;
constexpr std::uint8_t kPeUdata4 = 0x03;
constexpr std::uint8_t kPeUdata8 = 0x04;
constexpr std::uint8_t kPeSleb128 = 0x09;
constexpr std::uint8_t kPeSdata2 = 0x0a;
constexpr std::uint8_t kPeSdata4 = 0x0b;
constexpr std::uint8_t kPeSdata8 = 0x0c;
constexpr std::uint8_t kPeAppPcrel = 0x10;

constexpr std::size_t kMaxLebBytes = 10;  // enough for any 64-bit value

Diagnostic lsda_error(Status status, std::string code, std::string message,
                      std::optional<std::uint64_t> offset = std::nullopt) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

bool is_supported_format(std::uint8_t fmt) noexcept {
  switch (fmt) {
    case kPeAbsptr:
    case kPeUleb128:
    case kPeUdata2:
    case kPeUdata4:
    case kPeUdata8:
    case kPeSleb128:
    case kPeSdata2:
    case kPeSdata4:
    case kPeSdata8:
      return true;
    default:
      return false;
  }
}

/// Checked `base + offset`, for resolving call-site offsets to addresses.
std::optional<std::uint64_t> add_offset(std::uint64_t base, std::uint64_t offset) {
  if (offset > std::numeric_limits<std::uint64_t>::max() - base) {
    return std::nullopt;
  }
  return base + offset;
}

/// A bounds-checked cursor over the LSDA. `base` is the address of the first byte, which
/// pc-relative pointers are relative to. Once a read fails the cursor stays failed.
class Cursor {
 public:
  Cursor(const ByteReader& reader, std::uint64_t pos, std::uint64_t end, std::uint64_t base,
         Endian endian)
      : reader_(reader), pos_(pos), end_(end), base_(base), endian_(endian) {}

  [[nodiscard]] bool ok() const noexcept { return ok_; }
  [[nodiscard]] std::uint64_t pos() const noexcept { return pos_; }
  [[nodiscard]] std::uint64_t end() const noexcept { return end_; }

  std::uint8_t u8() {
    if (!ok_ || pos_ >= end_) {
      ok_ = false;
      return 0;
    }
    const auto value = reader_.u8(pos_);
    if (!value) {
      ok_ = false;
      return 0;
    }
    pos_ += 1;
    return value.value();
  }

  /// An unsigned value of `size` bytes (1, 2, 4 or 8) in the LSDA's byte order.
  std::uint64_t unsigned_of(unsigned size) {
    if (!ok_ || size > end_ - pos_) {
      ok_ = false;
      return 0;
    }
    std::uint64_t value = 0;
    switch (size) {
      case 1:
        value = u8();
        break;
      case 2: {
        const auto v = reader_.u16(pos_, endian_);
        ok_ = ok_ && v.has_value();
        value = ok_ ? v.value() : 0;
        break;
      }
      case 4: {
        const auto v = reader_.u32(pos_, endian_);
        ok_ = ok_ && v.has_value();
        value = ok_ ? v.value() : 0;
        break;
      }
      case 8: {
        const auto v = reader_.u64(pos_, endian_);
        ok_ = ok_ && v.has_value();
        value = ok_ ? v.value() : 0;
        break;
      }
      default:
        ok_ = false;
        return 0;
    }
    if (ok_) {
      pos_ += size;
    }
    return value;
  }

  std::uint64_t uleb() {
    std::uint64_t value = 0;
    unsigned shift = 0;
    for (std::size_t n = 0; ok_; ++n) {
      const std::uint8_t byte = u8();
      if (!ok_) {
        return 0;
      }
      if (n >= kMaxLebBytes) {
        ok_ = false;
        return 0;
      }
      if (n == 9 && ((byte & 0x80U) != 0 || (byte & 0x7EU) != 0)) {
        ok_ = false;
        return 0;
      }
      if (shift < 64) {
        value |= static_cast<std::uint64_t>(byte & 0x7FU) << shift;
      }
      shift += 7;
      if ((byte & 0x80U) == 0) {
        return value;
      }
    }
    return 0;
  }

  std::int64_t sleb() {
    std::uint64_t value = 0;
    unsigned shift = 0;
    std::uint8_t byte = 0;
    for (std::size_t n = 0; ok_; ++n) {
      byte = u8();
      if (!ok_) {
        return 0;
      }
      if (n >= kMaxLebBytes) {
        ok_ = false;
        return 0;
      }
      if (n == 9 && ((byte & 0x80U) != 0 || ((byte & 0x7FU) != 0x00U && (byte & 0x7FU) != 0x7FU))) {
        ok_ = false;
        return 0;
      }
      if (shift < 64) {
        value |= static_cast<std::uint64_t>(byte & 0x7FU) << shift;
      }
      shift += 7;
      if ((byte & 0x80U) == 0) {
        break;
      }
    }
    if (ok_ && shift < 64 && (byte & 0x40U) != 0) {
      value |= ~std::uint64_t{0} << shift;  // sign-extend
    }
    return static_cast<std::int64_t>(value);
  }

  /// One encoded value. `apply_application` is true for header pointers (absolute or
  /// pc-relative); call-site fields are offsets from a base, so their application is ignored.
  std::optional<std::uint64_t> encoded(std::uint8_t encoding, unsigned pointer_size,
                                       bool apply_application) {
    if (encoding == kPeOmit || (encoding & kPeIndirect) != 0) {
      ok_ = false;
      return std::nullopt;
    }
    const auto field_address = add_offset(base_, pos_);
    if (!field_address) {
      ok_ = false;
      return std::nullopt;
    }
    std::uint64_t value = 0;
    switch (encoding & kPeFormat) {
      case kPeAbsptr:
        if (pointer_size != 4 && pointer_size != 8) {
          ok_ = false;
          return std::nullopt;
        }
        value = unsigned_of(pointer_size);
        break;
      case kPeUleb128:
        value = uleb();
        break;
      case kPeSleb128:
        value = static_cast<std::uint64_t>(sleb());
        break;
      case kPeUdata2:
        value = unsigned_of(2);
        break;
      case kPeUdata4:
        value = unsigned_of(4);
        break;
      case kPeUdata8:
        value = unsigned_of(8);
        break;
      case kPeSdata2:
        value = static_cast<std::uint64_t>(static_cast<std::int16_t>(unsigned_of(2)));
        break;
      case kPeSdata4:
        value = static_cast<std::uint64_t>(static_cast<std::int32_t>(unsigned_of(4)));
        break;
      case kPeSdata8:
        value = unsigned_of(8);
        break;
      default:
        ok_ = false;
        return std::nullopt;
    }
    if (!ok_) {
      return std::nullopt;
    }
    if (apply_application) {
      switch (encoding & kPeApplication) {
        case 0:
          break;
        case kPeAppPcrel:
          value += *field_address;
          break;
        default:  // textrel, datarel, funcrel and aligned need state this reader does not have
          ok_ = false;
          return std::nullopt;
      }
    }
    return value;
  }

 private:
  const ByteReader& reader_;
  std::uint64_t pos_;
  std::uint64_t end_;
  std::uint64_t base_;
  Endian endian_;
  bool ok_ = true;
};

/// The failure of a cursor read, as a diagnostic: a bad encoding when the encoding is what the
/// reader cannot follow, a truncation otherwise.
Diagnostic cursor_error(const Cursor& cursor, std::uint8_t encoding) {
  const bool bad_encoding =
      encoding == kPeOmit || (encoding & kPeIndirect) != 0 ||
      !is_supported_format(encoding & kPeFormat) ||
      ((encoding & kPeApplication) != 0 && (encoding & kPeApplication) != kPeAppPcrel);
  if (bad_encoding) {
    return lsda_error(Status::Unsupported, "lsda.bad_encoding",
                      "the LSDA uses a pointer encoding this reader does not follow", cursor.pos());
  }
  return lsda_error(Status::InvalidInput, "lsda.truncated",
                    "an LSDA field runs past the bytes of its section", cursor.pos());
}

}  // namespace

Result<Lsda> read_lsda(std::span<const std::byte> bytes, std::uint64_t address,
                       std::uint64_t function_start, unsigned pointer_size, Endian endian,
                       std::size_t max_call_sites) {
  if (pointer_size != 4 && pointer_size != 8) {
    return lsda_error(Status::InvalidInput, "lsda.bad_pointer_size",
                      "an LSDA pointer is 4 or 8 bytes");
  }
  const ByteReader reader(bytes);
  Cursor cursor(reader, 0, reader.size(), address, endian);
  Lsda out;

  // Header: LPStart, then TType, then the call-site encoding (the Itanium C++ ABI, LSDA layout).
  const std::uint8_t lpstart_encoding = cursor.u8();
  if (!cursor.ok()) {
    return cursor_error(cursor, lpstart_encoding);
  }
  if (lpstart_encoding != kPeOmit) {
    const auto value = cursor.encoded(lpstart_encoding, pointer_size, /*apply_application=*/true);
    if (!value) {
      return cursor_error(cursor, lpstart_encoding);
    }
    out.header.has_lpstart = true;
    out.header.lpstart = *value;
  }
  const std::uint8_t ttype_encoding = cursor.u8();
  if (!cursor.ok()) {
    return cursor_error(cursor, ttype_encoding);
  }
  out.header.ttype_encoding = ttype_encoding;
  if (ttype_encoding != kPeOmit) {
    const std::uint64_t offset = cursor.uleb();
    if (!cursor.ok()) {
      return cursor_error(cursor, ttype_encoding);
    }
    // The type table is at the position after the offset plus the offset (GCC's
    // parse_lsda_header); it lies in the same section.
    if (offset > reader.size() - cursor.pos()) {
      return lsda_error(Status::InvalidInput, "lsda.truncated",
                        "the LSDA type table lies past the bytes of its section", cursor.pos());
    }
    const auto table = add_offset(address, cursor.pos() + offset);
    if (!table) {
      return lsda_error(Status::InvalidInput, "lsda.bad_range",
                        "the LSDA type table address wraps past the top of the address space",
                        cursor.pos());
    }
    out.header.ttype = *table;
  }
  const std::uint8_t call_site_encoding = cursor.u8();
  if (!cursor.ok()) {
    return cursor_error(cursor, call_site_encoding);
  }
  if (call_site_encoding == kPeOmit || (call_site_encoding & kPeIndirect) != 0 ||
      !is_supported_format(call_site_encoding & kPeFormat)) {
    return cursor_error(cursor, call_site_encoding);
  }
  out.header.call_site_encoding = call_site_encoding;
  const std::uint64_t table_length = cursor.uleb();
  if (!cursor.ok()) {
    return cursor_error(cursor, call_site_encoding);
  }
  if (table_length > cursor.end() - cursor.pos()) {
    return lsda_error(Status::InvalidInput, "lsda.truncated",
                      "the LSDA call-site table runs past the bytes of its section", cursor.pos());
  }
  const std::uint64_t table_end = cursor.pos() + table_length;
  const std::uint64_t base = out.header.has_lpstart ? out.header.lpstart : function_start;
  // The call-site fields are bounded by the table, not by the section: an entry that claims more
  // bytes than the table has is malformed, even when the action table follows it.
  Cursor sites(reader, cursor.pos(), table_end, address, endian);

  while (sites.pos() < sites.end()) {
    if (out.call_sites.size() >= max_call_sites) {
      return lsda_error(Status::ResourceLimit, "lsda.too_many",
                        "the LSDA lists more call sites than the limit", sites.pos());
    }
    const auto start_offset =
        sites.encoded(call_site_encoding, pointer_size, /*apply_application=*/false);
    if (!start_offset) {
      return cursor_error(sites, call_site_encoding);
    }
    if (*start_offset == 0) {
      break;  // the terminator entry
    }
    const auto length =
        sites.encoded(call_site_encoding, pointer_size, /*apply_application=*/false);
    const auto landing =
        sites.encoded(call_site_encoding, pointer_size, /*apply_application=*/false);
    if (!length || !landing) {
      return cursor_error(sites, call_site_encoding);
    }
    // The action is a ULEB128 whatever the call sites are encoded with.
    const std::uint64_t action = sites.uleb();
    if (!sites.ok()) {
      return cursor_error(sites, call_site_encoding);
    }
    const auto start = add_offset(base, *start_offset);
    if (!start) {
      return lsda_error(Status::InvalidInput, "lsda.bad_range",
                        "an LSDA call-site start wraps past the top of the address space",
                        sites.pos());
    }
    LsdaCallSite site;
    site.start = *start;
    site.length = *length;
    site.action = action;
    // The ABI's cleanup-only marker is 1: it names no code address of its own, so no pad.
    if (*landing > 1) {
      const auto pad = add_offset(base, *landing);
      if (!pad) {
        return lsda_error(Status::InvalidInput, "lsda.bad_range",
                          "an LSDA landing pad wraps past the top of the address space",
                          sites.pos());
      }
      site.landing_pad = *pad;
    }
    out.call_sites.push_back(site);
  }
  return out;
}

Result<Lsda> read_lsda_of_image(const BinaryImage& image, std::span<const std::byte> file,
                                std::uint64_t lsda_address, std::uint64_t function_start,
                                std::size_t max_call_sites) {
  if (lsda_address == 0) {
    return lsda_error(Status::InvalidInput, "lsda.missing",
                      "the FDE names no language-specific data area");
  }
  const auto location = file_location_of(image, lsda_address);
  if (!location) {
    return lsda_error(Status::InvalidInput, "lsda.outside_file",
                      "the language-specific data area lies outside every file-backed section",
                      lsda_address);
  }
  const auto bytes = file.subspan(static_cast<std::size_t>(location->offset),
                                  static_cast<std::size_t>(location->remaining));
  return read_lsda(bytes, lsda_address, function_start, image.bits == 32 ? 4U : 8U, image.endian,
                   max_call_sites);
}

}  // namespace donkey
