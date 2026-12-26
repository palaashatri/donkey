#include "donkey/binary/container_scan.h"

#include <optional>

#include "donkey/core/checked.h"

namespace donkey {

namespace {

inline std::uint8_t byte_at(std::span<const std::byte> data, std::size_t offset) noexcept {
  return static_cast<std::uint8_t>(data[offset]);
}

inline std::uint32_t read_le32(std::span<const std::byte> data, std::size_t offset) noexcept {
  return static_cast<std::uint32_t>(byte_at(data, offset)) |
         (static_cast<std::uint32_t>(byte_at(data, offset + 1)) << 8U) |
         (static_cast<std::uint32_t>(byte_at(data, offset + 2)) << 16U) |
         (static_cast<std::uint32_t>(byte_at(data, offset + 3)) << 24U);
}

inline std::uint32_t read_be32(std::span<const std::byte> data, std::size_t offset) noexcept {
  return (static_cast<std::uint32_t>(byte_at(data, offset)) << 24U) |
         (static_cast<std::uint32_t>(byte_at(data, offset + 1)) << 16U) |
         (static_cast<std::uint32_t>(byte_at(data, offset + 2)) << 8U) |
         static_cast<std::uint32_t>(byte_at(data, offset + 3));
}

bool looks_like_elf(std::span<const std::byte> data, std::size_t off, std::size_t end) noexcept {
  if (end - off < 16) {
    return false;
  }
  if (byte_at(data, off) != 0x7FU || byte_at(data, off + 1) != 'E' ||
      byte_at(data, off + 2) != 'L' || byte_at(data, off + 3) != 'F') {
    return false;
  }
  const std::uint8_t ei_class = byte_at(data, off + 4);
  const std::uint8_t ei_data = byte_at(data, off + 5);
  const std::uint8_t ei_version = byte_at(data, off + 6);
  return (ei_class == 1 || ei_class == 2) && (ei_data == 1 || ei_data == 2) && ei_version == 1;
}

bool looks_like_pe(std::span<const std::byte> data, std::size_t off, std::size_t end) noexcept {
  if (end - off < 64) {
    return false;
  }
  if (byte_at(data, off) != 'M' || byte_at(data, off + 1) != 'Z') {
    return false;
  }
  const std::uint32_t e_lfanew = read_le32(data, off + 0x3C);
  if (e_lfanew < 0x40 || e_lfanew > 0x100000U) {
    return false;
  }
  std::uint64_t pe_off = 0;
  std::uint64_t pe_end = 0;
  if (checked::add_overflow(static_cast<std::uint64_t>(off), static_cast<std::uint64_t>(e_lfanew),
                            pe_off) ||
      checked::add_overflow(pe_off, std::uint64_t{4}, pe_end) || pe_end > end) {
    return false;
  }
  const auto p = static_cast<std::size_t>(pe_off);
  return byte_at(data, p) == 'P' && byte_at(data, p + 1) == 'E' && byte_at(data, p + 2) == 0 &&
         byte_at(data, p + 3) == 0;
}

}  // namespace

const char* embedded_container_kind_name(EmbeddedContainerKind kind) noexcept {
  switch (kind) {
    case EmbeddedContainerKind::Elf:
      return "elf";
    case EmbeddedContainerKind::Pe:
      return "pe";
    case EmbeddedContainerKind::MachO64Le:
      return "macho64-le";
    case EmbeddedContainerKind::MachO64Be:
      return "macho64-be";
    case EmbeddedContainerKind::MachO32Le:
      return "macho32-le";
    case EmbeddedContainerKind::MachO32Be:
      return "macho32-be";
    case EmbeddedContainerKind::Zip:
      return "zip";
    case EmbeddedContainerKind::Gzip:
      return "gzip";
    case EmbeddedContainerKind::Xz:
      return "xz";
    case EmbeddedContainerKind::SquashFsLe:
      return "squashfs-le";
    case EmbeddedContainerKind::SquashFsBe:
      return "squashfs-be";
  }
  return "unknown";
}

Result<ContainerScanResult> scan_embedded_containers(std::span<const std::byte> data,
                                                     const ContainerScanOptions& options) {
  ContainerScanResult out;
  const std::size_t scan_end =
      data.size() < options.max_scan_bytes ? data.size() : options.max_scan_bytes;
  out.bytes_scanned = scan_end;
  if (scan_end < data.size()) {
    out.truncated = true;
  }

  const std::size_t start = options.skip_offset_zero ? 1 : 0;
  for (std::size_t off = start; off + 4 <= scan_end; ++off) {
    const std::uint8_t b0 = byte_at(data, off);
    std::optional<EmbeddedContainerHit> hit;

    if (b0 == 0x7FU && looks_like_elf(data, off, scan_end)) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::Elf, off, 16};
    } else if (b0 == 'M' && looks_like_pe(data, off, scan_end)) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::Pe, off, 64};
    } else if (b0 == 0xCF || b0 == 0xCE || b0 == 0xFE) {
      const std::uint32_t le = read_le32(data, off);
      const std::uint32_t be = read_be32(data, off);
      if (le == 0xFEEDFACFU && scan_end - off >= 32) {
        hit = EmbeddedContainerHit{EmbeddedContainerKind::MachO64Le, off, 32};
      } else if (be == 0xFEEDFACFU && scan_end - off >= 32) {
        hit = EmbeddedContainerHit{EmbeddedContainerKind::MachO64Be, off, 32};
      } else if (le == 0xFEEDFACEU && scan_end - off >= 28) {
        hit = EmbeddedContainerHit{EmbeddedContainerKind::MachO32Le, off, 28};
      } else if (be == 0xFEEDFACEU && scan_end - off >= 28) {
        hit = EmbeddedContainerHit{EmbeddedContainerKind::MachO32Be, off, 28};
      }
    } else if (b0 == 'P' && byte_at(data, off + 1) == 'K' && byte_at(data, off + 2) == 0x03 &&
               byte_at(data, off + 3) == 0x04 && scan_end - off >= 30) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::Zip, off, 30};
    } else if (b0 == 0x1FU && byte_at(data, off + 1) == 0x8BU && byte_at(data, off + 2) == 0x08 &&
               scan_end - off >= 10) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::Gzip, off, 10};
    } else if (b0 == 0xFDU && scan_end - off >= 6 && byte_at(data, off + 1) == '7' &&
               byte_at(data, off + 2) == 'z' && byte_at(data, off + 3) == 'X' &&
               byte_at(data, off + 4) == 'Z' && byte_at(data, off + 5) == 0x00) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::Xz, off, 6};
    } else if (b0 == 'h' && byte_at(data, off + 1) == 's' && byte_at(data, off + 2) == 'q' &&
               byte_at(data, off + 3) == 's' && scan_end - off >= 96) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::SquashFsLe, off, 96};
    } else if (b0 == 's' && byte_at(data, off + 1) == 'q' && byte_at(data, off + 2) == 's' &&
               byte_at(data, off + 3) == 'h' && scan_end - off >= 96) {
      hit = EmbeddedContainerHit{EmbeddedContainerKind::SquashFsBe, off, 96};
    }

    if (hit.has_value()) {
      if (out.hits.size() >= options.max_hits) {
        out.truncated = true;
        break;
      }
      out.hits.push_back(*hit);
    }
  }

  return out;
}

}  // namespace donkey
