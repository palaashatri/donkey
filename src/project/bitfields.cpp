#include "donkey/project/bitfields.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr int kMaxTypedefHops = 64;

Result<std::pair<bool, std::uint64_t>> resolve_bitfield_signedness(const TypeTable& table,
                                                                   TypeId id) {
  for (int hop = 0; hop <= kMaxTypedefHops; ++hop) {
    const TypeDefinition* def = table.find(id);
    if (def == nullptr) {
      return Diagnostic::make(Status::InvalidInput, "bitfields.unknown_type",
                              "bitfield references an unknown type id");
    }
    if (def->kind == TypeKind::Integer) {
      return std::pair<bool, std::uint64_t>{def->is_signed, def->size};
    }
    if (def->kind == TypeKind::Enum) {
      bool enum_signed = def->is_signed;
      for (const TypeEnumerator& en : def->enumerators) {
        if (en.value < 0) {
          enum_signed = true;
          break;
        }
      }
      return std::pair<bool, std::uint64_t>{enum_signed, def->size};
    }
    if (def->kind == TypeKind::Typedef) {
      id = def->target;
      continue;
    }
    return Diagnostic::make(Status::InvalidInput, "bitfields.non_integer_type",
                            "bitfield type must be an integer or enum");
  }
  return Diagnostic::make(Status::InvalidInput, "bitfields.typedef_cycle",
                          "bitfield typedef chain exceeded depth limit");
}

}  // namespace

Result<BitfieldValue> extract_bitfield(std::span<const std::byte> bytes, const TypeTable& table,
                                       const TypeField& field, Endian endian) {
  if (field.padding) {
    return Diagnostic::make(Status::InvalidInput, "bitfields.padding_field",
                            "cannot extract value from an unnamed padding bitfield");
  }
  if (field.bit_size == 0 || field.bit_size > 64) {
    return Diagnostic::make(Status::InvalidInput, "bitfields.invalid_width",
                            "bitfield bit_size must be in 1..64");
  }
  if (field.bit_offset >= 8) {
    return Diagnostic::make(Status::InvalidInput, "bitfields.invalid_offset",
                            "bitfield bit_offset must be in 0..7");
  }
  auto resolved = resolve_bitfield_signedness(table, field.type);
  if (!resolved) {
    return resolved.diagnostic();
  }
  const bool is_signed = resolved.value().first;
  const std::uint64_t container_bytes = resolved.value().second;
  if (container_bytes > 0) {
    std::uint64_t container_bits = 0;
    if (checked::mul_overflow(container_bytes, std::uint64_t{8}, container_bits) ||
        static_cast<std::uint64_t>(field.bit_offset) + field.bit_size > container_bits) {
      return Diagnostic::make(Status::InvalidInput, "bitfields.out_of_bounds",
                              "bitfield extends past its declared container type");
    }
  }

  const std::uint64_t span_bytes =
      (static_cast<std::uint64_t>(field.bit_offset) + field.bit_size + 7ULL) / 8ULL;
  std::uint64_t end_byte = 0;
  if (checked::add_overflow(field.offset, span_bytes, end_byte) || end_byte > bytes.size()) {
    return Diagnostic::make(Status::InvalidInput, "bitfields.out_of_bounds",
                            "bitfield extends past input byte buffer");
  }

  std::uint64_t raw = 0;
  for (std::uint8_t k = 0; k < field.bit_size; ++k) {
    const std::uint64_t total_bit = static_cast<std::uint64_t>(field.bit_offset) + k;
    const auto byte_idx = static_cast<std::size_t>(field.offset + (total_bit / 8ULL));
    const auto byte_val = static_cast<std::uint8_t>(bytes[byte_idx]);
    if (endian == Endian::Little) {
      const unsigned bit_pos = static_cast<unsigned>(total_bit % 8ULL);
      const std::uint64_t bit = (static_cast<std::uint64_t>(byte_val) >> bit_pos) & 1ULL;
      raw |= bit << k;
    } else {
      const unsigned bit_pos = 7U - static_cast<unsigned>(total_bit % 8ULL);
      const std::uint64_t bit = (static_cast<std::uint64_t>(byte_val) >> bit_pos) & 1ULL;
      raw = (raw << 1U) | bit;
    }
  }

  std::int64_t signed_val = static_cast<std::int64_t>(raw);
  if (is_signed && field.bit_size < 64) {
    const std::uint64_t sign_mask = std::uint64_t{1} << (field.bit_size - 1U);
    if ((raw & sign_mask) != 0) {
      const std::uint64_t ext = raw | (~std::uint64_t{0} << field.bit_size);
      signed_val = static_cast<std::int64_t>(ext);
    }
  }

  BitfieldValue out;
  out.name = field.name;
  out.byte_offset = field.offset;
  out.bit_offset = field.bit_offset;
  out.bit_size = field.bit_size;
  out.is_signed = is_signed;
  out.raw_unsigned = raw;
  out.signed_value = signed_val;
  return out;
}

Result<std::vector<BitfieldValue>> extract_struct_bitfields(std::span<const std::byte> bytes,
                                                            const TypeTable& table,
                                                            TypeId struct_id, Endian endian) {
  const TypeDefinition* def = table.find(struct_id);
  if (def == nullptr || def->kind != TypeKind::Struct || !def->complete) {
    return Diagnostic::make(Status::InvalidInput, "bitfields.not_a_struct",
                            "type id does not refer to a complete struct");
  }
  std::vector<BitfieldValue> out;
  for (const TypeField& field : def->fields) {
    if (field.padding || field.bit_size == 0) {
      continue;
    }
    auto decoded = extract_bitfield(bytes, table, field, endian);
    if (!decoded) {
      return decoded.diagnostic();
    }
    out.push_back(std::move(decoded.value()));
  }
  return out;
}

}  // namespace donkey
