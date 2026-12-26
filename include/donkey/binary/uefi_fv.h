#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

/// One block-map entry in a UEFI PI Firmware Volume header.
struct UefiFvBlockMapEntry {
  std::uint32_t num_blocks = 0;
  std::uint32_t length = 0;
};

/// One parsed FFSv2/FFSv3 file entry inside a UEFI Firmware Volume.
struct UefiFfsFile {
  /// Offset from the start of the input span to the FFS header.
  std::uint64_t offset = 0;
  /// Offset from the start of the input span to the file payload (immediately after the header).
  std::uint64_t data_offset = 0;
  /// Payload byte count (excluding the 24- or 32-byte FFS header).
  std::uint64_t data_size = 0;
  /// Total FFS record byte count including header.
  std::uint64_t total_size = 0;
  /// Canonical GUID string (`xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx`).
  std::string guid;
  std::uint8_t type = 0;
  std::uint8_t attributes = 0;
  std::uint8_t state = 0;
  bool is_large_file = false;
};

/// One parsed UEFI PI Firmware Volume header and its sequential FFS entries.
struct UefiFirmwareVolume {
  /// Offset from the start of the input span to the FV header (`ZeroVector`).
  std::uint64_t offset = 0;
  std::uint64_t fv_length = 0;
  std::string filesystem_guid;
  std::uint32_t attributes = 0;
  std::uint16_t header_length = 0;
  std::uint16_t checksum = 0;
  std::uint16_t ext_header_offset = 0;
  std::uint8_t revision = 0;
  std::vector<UefiFvBlockMapEntry> block_map;
  std::vector<UefiFfsFile> files;
};

/// Resource caps enforced while parsing untrusted UEFI firmware volumes.
struct UefiFvLimits {
  std::size_t max_bytes = 64U * 1024U * 1024U;
  std::size_t max_volumes = 256;
  std::size_t max_files = 16'384;
  std::size_t max_block_map_entries = 1024;
  /// Header bytes `scan_uefi_fvs` checksums over all candidates, rejected ones included.
  std::size_t max_checksum_bytes = 128U * 1024U * 1024U;
};

/// Parses a single UEFI PI Firmware Volume starting at byte 0 of `data` (#264 slice 2).
/// Validates the `_FVH` signature, header length, 16-bit header checksum, extended header bounds,
/// and sequential 8-byte-aligned FFSv2/FFSv3 entries.
[[nodiscard]] Result<UefiFirmwareVolume> parse_uefi_fv(std::span<const std::byte> data,
                                                       const UefiFvLimits& limits = {});

/// Scans an untrusted flash/container image for valid 8-byte-aligned UEFI PI Firmware Volumes.
/// Candidates that fail header validation are skipped; `limits` bounds total volumes and files.
[[nodiscard]] Result<std::vector<UefiFirmwareVolume>> scan_uefi_fvs(
    std::span<const std::byte> data, const UefiFvLimits& limits = {});

}  // namespace donkey
