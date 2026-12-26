#include "donkey/binary/uefi_fv.h"

#include <cstdio>
#include <limits>
#include <string>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::size_t kMinFvHeaderSize = 0x40;  // Includes at least a {0,0} BlockMap terminator.
constexpr std::size_t kFvSignatureOffset = 0x28;
constexpr std::uint32_t kFvSignature = 0x4856465FU;  // '_FVH' little-endian.
constexpr std::size_t kExtHeaderMinSize = 20;        // EFI_GUID (16) + ExtHeaderSize (4).
constexpr std::size_t kFfsV2HeaderSize = 24;
constexpr std::size_t kFfsV3HeaderSize = 32;
constexpr std::uint8_t kFfsAttribLargeFile = 0x01;

std::uint8_t read_u8(std::span<const std::byte> bytes, std::size_t off) {
  return static_cast<std::uint8_t>(bytes[off]);
}

std::uint16_t read_u16_le(std::span<const std::byte> bytes, std::size_t off) {
  return static_cast<std::uint16_t>(read_u8(bytes, off)) |
         static_cast<std::uint16_t>(static_cast<std::uint16_t>(read_u8(bytes, off + 1)) << 8U);
}

std::uint32_t read_u32_le(std::span<const std::byte> bytes, std::size_t off) {
  std::uint32_t v = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    v |= static_cast<std::uint32_t>(read_u8(bytes, off + i)) << (8U * i);
  }
  return v;
}

std::uint64_t read_u64_le(std::span<const std::byte> bytes, std::size_t off) {
  std::uint64_t v = 0;
  for (std::size_t i = 0; i < 8; ++i) {
    v |= static_cast<std::uint64_t>(read_u8(bytes, off + i)) << (8U * i);
  }
  return v;
}

std::uint64_t read_u24_le(std::span<const std::byte> bytes, std::size_t off) {
  return static_cast<std::uint64_t>(read_u8(bytes, off)) |
         (static_cast<std::uint64_t>(read_u8(bytes, off + 1)) << 8U) |
         (static_cast<std::uint64_t>(read_u8(bytes, off + 2)) << 16U);
}

std::string format_guid(std::span<const std::byte> bytes, std::size_t off) {
  const std::uint32_t d1 = read_u32_le(bytes, off);
  const std::uint16_t d2 = read_u16_le(bytes, off + 4);
  const std::uint16_t d3 = read_u16_le(bytes, off + 6);
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", d1, d2, d3,
                read_u8(bytes, off + 8), read_u8(bytes, off + 9), read_u8(bytes, off + 10),
                read_u8(bytes, off + 11), read_u8(bytes, off + 12), read_u8(bytes, off + 13),
                read_u8(bytes, off + 14), read_u8(bytes, off + 15));
  return buf;
}

bool is_all_byte(std::span<const std::byte> bytes, std::size_t off, std::size_t len,
                 std::uint8_t fill) {
  for (std::size_t i = 0; i < len; ++i) {
    if (read_u8(bytes, off + i) != fill) {
      return false;
    }
  }
  return true;
}

/// Files that may be built over all candidates: four times the accepted limit, without wrapping.
std::size_t file_work_limit(std::size_t max_files) {
  constexpr std::size_t kSlack = 1024;
  constexpr std::size_t kMost = std::numeric_limits<std::size_t>::max();
  return max_files > (kMost - kSlack) / 4U ? kMost : 4U * max_files + kSlack;
}

Result<UefiFirmwareVolume> parse_one_fv(std::span<const std::byte> data, std::uint64_t base_offset,
                                        std::size_t max_files, const UefiFvLimits& limits,
                                        std::size_t& files_built) {
  if (data.size() < kMinFvHeaderSize) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.truncated",
                            "data is shorter than minimum UEFI firmware volume header",
                            base_offset);
  }
  if (read_u32_le(data, kFvSignatureOffset) != kFvSignature) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_signature",
                            "missing _FVH signature at offset 0x28", base_offset);
  }
  const std::uint64_t fv_length = read_u64_le(data, 0x20);
  const std::uint32_t attributes = read_u32_le(data, 0x2C);
  const std::uint16_t header_length = read_u16_le(data, 0x30);
  const std::uint16_t checksum = read_u16_le(data, 0x32);
  const std::uint16_t ext_header_offset = read_u16_le(data, 0x34);
  const std::uint8_t revision = read_u8(data, 0x37);

  if (header_length < kMinFvHeaderSize || (header_length & 1U) != 0 ||
      header_length > data.size() || header_length > fv_length) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_header_length",
                            "invalid UEFI FV header length", base_offset);
  }
  if (fv_length > data.size()) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.truncated",
                            "UEFI FV length extends past input bounds", base_offset);
  }

  std::uint16_t sum = 0;
  for (std::size_t off = 0; off < header_length; off += 2) {
    sum = static_cast<std::uint16_t>(sum + read_u16_le(data, off));
  }
  if (sum != 0) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_checksum",
                            "UEFI FV header checksum does not sum to zero", base_offset);
  }

  UefiFirmwareVolume fv;
  fv.offset = base_offset;
  fv.fv_length = fv_length;
  fv.filesystem_guid = format_guid(data, 0x10);
  fv.attributes = attributes;
  fv.header_length = header_length;
  fv.checksum = checksum;
  fv.ext_header_offset = ext_header_offset;
  fv.revision = revision;

  // Walk BlockMap entries starting at 0x38 up to header_length.
  bool saw_terminator = false;
  for (std::size_t off = 0x38; off + 8 <= header_length; off += 8) {
    const std::uint32_t num_blocks = read_u32_le(data, off);
    const std::uint32_t block_len = read_u32_le(data, off + 4);
    if (num_blocks == 0 && block_len == 0) {
      saw_terminator = true;
      break;
    }
    if (fv.block_map.size() >= limits.max_block_map_entries) {
      return Diagnostic::make(Status::ResourceLimit, "uefi_fv.limit_exceeded",
                              "UEFI FV block map exceeds limit", base_offset);
    }
    fv.block_map.push_back({num_blocks, block_len});
  }
  if (!saw_terminator) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_header_length",
                            "UEFI FV block map missing {0,0} terminator", base_offset);
  }

  std::uint64_t pos = header_length;
  if (ext_header_offset != 0) {
    if (ext_header_offset < header_length) {
      return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_ext_header",
                              "UEFI FV extended header overlaps main header", base_offset);
    }
    std::uint64_t ext_min_end = 0;
    if (checked::add_overflow(ext_header_offset, kExtHeaderMinSize, ext_min_end) ||
        ext_min_end > fv_length) {
      return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_ext_header",
                              "UEFI FV extended header extends past volume end", base_offset);
    }
    const std::uint32_t ext_size =
        read_u32_le(data, static_cast<std::size_t>(ext_header_offset) + 16);
    std::uint64_t ext_end = 0;
    if (ext_size < kExtHeaderMinSize ||
        checked::add_overflow(ext_header_offset, ext_size, ext_end) || ext_end > fv_length) {
      return Diagnostic::make(Status::InvalidInput, "uefi_fv.bad_ext_header",
                              "UEFI FV extended header size is invalid", base_offset);
    }
    pos = ext_end;
  }

  std::uint64_t aligned_pos = 0;
  if (!checked::align_up(pos, 8, aligned_pos)) {
    return Diagnostic::make(Status::InvalidInput, "uefi_fv.overflow",
                            "overflow aligning FFS start offset", base_offset);
  }
  pos = aligned_pos;

  while (pos + kFfsV2HeaderSize <= fv_length) {
    const auto p = static_cast<std::size_t>(pos);
    // Erased flash space (all 0xFF) or zero-filled padding marks end of sequential FFS entries.
    if (is_all_byte(data, p, kFfsV2HeaderSize, 0xFF) ||
        is_all_byte(data, p, kFfsV2HeaderSize, 0x00)) {
      break;
    }

    // Rejected candidates overlap and build files too, so the work is bounded across them all.
    if (fv.files.size() >= max_files || files_built++ >= file_work_limit(limits.max_files)) {
      return Diagnostic::make(Status::ResourceLimit, "uefi_fv.limit_exceeded",
                              "UEFI FV FFS file count exceeds limit", base_offset + pos);
    }

    const std::uint8_t type = read_u8(data, p + 0x12);
    const std::uint8_t ffs_attrs = read_u8(data, p + 0x13);
    const std::uint64_t size24 = read_u24_le(data, p + 0x14);
    const std::uint8_t state = read_u8(data, p + 0x17);
    const bool large = (ffs_attrs & kFfsAttribLargeFile) != 0;

    std::uint64_t hdr_size = kFfsV2HeaderSize;
    std::uint64_t total_size = size24;
    if (large) {
      hdr_size = kFfsV3HeaderSize;
      std::uint64_t hdr_end = 0;
      if (checked::add_overflow(pos, hdr_size, hdr_end) || hdr_end > fv_length) {
        return Diagnostic::make(Status::InvalidInput, "uefi_fv.file_out_of_bounds",
                                "FFSv3 large file header extends past volume end",
                                base_offset + pos);
      }
      total_size = read_u64_le(data, p + 0x18);
    }

    std::uint64_t file_end = 0;
    if (total_size < hdr_size || checked::add_overflow(pos, total_size, file_end) ||
        file_end > fv_length) {
      return Diagnostic::make(Status::InvalidInput, "uefi_fv.file_out_of_bounds",
                              "FFS file extends past volume end or is shorter than its header",
                              base_offset + pos);
    }

    UefiFfsFile file;
    file.offset = base_offset + pos;
    file.data_offset = base_offset + pos + hdr_size;
    file.data_size = total_size - hdr_size;
    file.total_size = total_size;
    file.guid = format_guid(data, p);
    file.type = type;
    file.attributes = ffs_attrs;
    file.state = state;
    file.is_large_file = large;
    fv.files.push_back(std::move(file));

    std::uint64_t next_pos = 0;
    if (!checked::align_up(file_end, 8, next_pos) || next_pos <= pos) {
      return Diagnostic::make(Status::InvalidInput, "uefi_fv.overflow",
                              "overflow advancing past FFS file", base_offset + pos);
    }
    pos = next_pos;
  }

  return fv;
}

}  // namespace

Result<UefiFirmwareVolume> parse_uefi_fv(std::span<const std::byte> data,
                                         const UefiFvLimits& limits) {
  if (data.size() > limits.max_bytes) {
    return Diagnostic::make(Status::ResourceLimit, "uefi_fv.too_large",
                            "UEFI FV input exceeds max_bytes limit");
  }
  std::size_t files_built = 0;
  return parse_one_fv(data, 0, limits.max_files, limits, files_built);
}

Result<std::vector<UefiFirmwareVolume>> scan_uefi_fvs(std::span<const std::byte> data,
                                                      const UefiFvLimits& limits) {
  if (data.size() > limits.max_bytes) {
    return Diagnostic::make(Status::ResourceLimit, "uefi_fv.too_large",
                            "UEFI FV scan input exceeds max_bytes limit");
  }
  std::vector<UefiFirmwareVolume> volumes;
  std::size_t total_files = 0;
  std::size_t checksum_bytes = 0;
  std::size_t files_built = 0;
  std::size_t off = 0;
  while (off + kMinFvHeaderSize <= data.size()) {
    if (read_u32_le(data, off + kFvSignatureOffset) == kFvSignature) {
      // Every candidate may sum its whole header before it is rejected, and candidates overlap.
      checksum_bytes += read_u16_le(data, off + 0x30);
      if (checksum_bytes > limits.max_checksum_bytes) {
        return Diagnostic::make(Status::ResourceLimit, "uefi_fv.limit_exceeded",
                                "UEFI FV scan exceeded its header checksum budget", off);
      }
      const std::size_t remaining_files =
          total_files < limits.max_files ? (limits.max_files - total_files) : 0;
      auto parsed = parse_one_fv(data.subspan(off), off, remaining_files, limits, files_built);
      if (parsed.has_value()) {
        if (volumes.size() >= limits.max_volumes) {
          return Diagnostic::make(Status::ResourceLimit, "uefi_fv.limit_exceeded",
                                  "UEFI FV scan exceeded max_volumes limit", off);
        }
        const std::uint64_t advance = parsed.value().fv_length;
        total_files += parsed.value().files.size();
        volumes.push_back(std::move(parsed.value()));
        std::uint64_t next_off = 0;
        if (advance == 0 || checked::add_overflow(off, advance, next_off) ||
            !checked::align_up(next_off, 8, next_off) || next_off <= off) {
          break;
        }
        off = static_cast<std::size_t>(next_off);
        continue;
      }
      if (parsed.diagnostic().status == Status::ResourceLimit) {
        return parsed.diagnostic();
      }
    }
    off += 8;
  }
  return volumes;
}

}  // namespace donkey
