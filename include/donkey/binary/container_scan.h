#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

enum class EmbeddedContainerKind : std::uint8_t {
  Elf = 0,
  Pe,
  MachO64Le,
  MachO64Be,
  MachO32Le,
  MachO32Be,
  Zip,
  Gzip,
  Xz,
  SquashFsLe,
  SquashFsBe,
};

[[nodiscard]] const char* embedded_container_kind_name(EmbeddedContainerKind kind) noexcept;

struct ContainerScanOptions {
  /// Maximum input bytes inspected from the start of `data`.
  std::size_t max_scan_bytes = 64U * 1024U * 1024U;
  /// Maximum number of embedded container candidates returned.
  std::size_t max_hits = 1024;
  /// Skip offset 0 (the outer container itself) when scanning inside an already-loaded image.
  bool skip_offset_zero = false;
};

struct EmbeddedContainerHit {
  EmbeddedContainerKind kind = EmbeddedContainerKind::Elf;
  std::uint64_t offset = 0;
  /// Minimum validated header length checked at `offset`.
  std::uint32_t header_bytes = 0;
};

struct ContainerScanResult {
  std::vector<EmbeddedContainerHit> hits;
  std::size_t bytes_scanned = 0;
  bool truncated = false;
};

/// Bounded, read-only scanner for embedded executable/archive/firmware container signatures
/// (ELF, PE/MZ+PE, Mach-O 32/64, ZIP, gzip, XZ, SquashFS). Performs header sanity checks to cut
/// false positives and never extracts or executes untrusted bytes.
[[nodiscard]] Result<ContainerScanResult> scan_embedded_containers(
    std::span<const std::byte> data, const ContainerScanOptions& options = {});

}  // namespace donkey
