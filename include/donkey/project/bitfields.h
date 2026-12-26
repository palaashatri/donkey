#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/byte_reader.h"
#include "donkey/core/result.h"
#include "donkey/project/types.h"

namespace donkey {

/// Decoded value of a single struct/union bit-field member (#263 slice 2).
struct BitfieldValue {
  std::string name;
  std::uint64_t byte_offset = 0;
  std::uint8_t bit_offset = 0;
  std::uint8_t bit_size = 0;
  bool is_signed = false;
  std::uint64_t raw_unsigned = 0;
  std::int64_t signed_value = 0;
};

/// Extracts and decodes a single non-padding bit-field `field` from `bytes` using `table` to
/// determine signedness across typedef chains.
[[nodiscard]] Result<BitfieldValue> extract_bitfield(std::span<const std::byte> bytes,
                                                     const TypeTable& table, const TypeField& field,
                                                     Endian endian = Endian::Little);

/// Extracts all non-padding bit-field members (`bit_size > 0`) of complete struct `struct_id`
/// from `bytes` in declaration order.
[[nodiscard]] Result<std::vector<BitfieldValue>> extract_struct_bitfields(
    std::span<const std::byte> bytes, const TypeTable& table, TypeId struct_id,
    Endian endian = Endian::Little);

}  // namespace donkey
