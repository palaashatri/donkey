#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "donkey/core/result.h"

namespace donkey {

/// CodeView RSDS PDB identity fields used for Microsoft Symbol Server lookup (#267 slice 4).
struct PdbCodeViewId {
  std::string pdb_name;
  /// Raw 16-byte little-endian GUID bytes as stored in the RSDS debug directory entry.
  std::array<std::uint8_t, 16> guid{};
  std::uint32_t age = 0;
};

/// Artifact type requested from a debuginfod server.
enum class DebuginfodArtifact : std::uint8_t {
  DebugInfo = 0,
  Executable = 1,
};

/// Formats the Microsoft Symbol Server directory key (`<GUID_UPPER><AGE_HEX>`).
[[nodiscard]] Result<std::string> format_symsrv_signature(const PdbCodeViewId& id);

/// Builds the traversal-safe relative path `<pdb_name>/<sig>/<pdb_name>` for symbol caches.
[[nodiscard]] Result<std::string> build_symsrv_relative_path(const PdbCodeViewId& id);

/// Builds a validated `http://` or `https://` symbol-server URL with zero network I/O.
[[nodiscard]] Result<std::string> build_symsrv_url(std::string_view server_base_url,
                                                   const PdbCodeViewId& id);

/// Builds a validated `http://` or `https://` debuginfod URL for an ELF build-id.
[[nodiscard]] Result<std::string> build_debuginfod_url(
    std::string_view server_base_url, std::span<const std::byte> build_id,
    DebuginfodArtifact artifact = DebuginfodArtifact::DebugInfo);

}  // namespace donkey
