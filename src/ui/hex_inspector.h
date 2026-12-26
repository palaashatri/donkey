#pragma once

// Pure, ImGui-free typed data inspector for the Hex view (#126).
// Kept in `donkey_session` so unit tests verify endianness, IEEE-754 decoding,
// bounded LEB128 decoding, and string previews without SDL or Dear ImGui.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"

namespace donkey::ui {

struct HexInspectorRow {
  std::string type_name;
  std::string value;
  bool available = false;
};

struct HexInspectorSnapshot {
  Endian endian = Endian::Little;
  std::size_t bytes_available = 0;
  std::vector<HexInspectorRow> rows;
};

[[nodiscard]] HexInspectorSnapshot inspect_hex_bytes(std::span<const std::uint8_t> bytes,
                                                     Endian endian);

}  // namespace donkey::ui
