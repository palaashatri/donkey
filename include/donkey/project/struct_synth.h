#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "donkey/core/result.h"
#include "donkey/project/types.h"

namespace donkey {

/// One observed field access at a byte offset from a pointer base (#260 slice 3).
/// Kept independent of `donkey_ir` to preserve module boundaries.
struct ObservedFieldAccess {
  std::int64_t offset = 0;
  /// Access width in bytes: 1, 2, 4, or 8.
  std::uint8_t width = 0;
  /// Optional member name; when empty, defaults to `field_0x<hex>`.
  std::string name;
};

/// Options controlling synthesized struct layout.
struct StructSynthOptions {
  bool insert_gap_padding = true;
  std::size_t max_fields = 4096;
  std::uint64_t max_struct_size = 1U * 1024U * 1024U;
};

/// Outcome of synthesizing a struct type into a `TypeTable`.
struct StructSynthResult {
  TypeId struct_id{};
  std::uint64_t size = 0;
  std::size_t field_count = 0;
  std::size_t padding_count = 0;
};

/// Synthesizes an ABI-valid `TypeKind::Struct` with `TypeProvenance::Inferred` from observed
/// pointer+offset accesses and inserts it into `table` transactionally (rollback-safe: `table`
/// is untouched if validation fails).
/// - Rejects negative offsets, widths outside `{1, 2, 4, 8}`, invalid names, conflicting visible
///   tag names, overlapping spans, or gaps that cannot be represented in C layout when
///   `insert_gap_padding` is false.
/// - Coalesces exact duplicate `(offset, width)` accesses.
/// - Uses byte arrays (`uint8_t[width]`, alignment 1) for unaligned accesses so `validate()`
///   holds without fabricating alignment.
[[nodiscard]] Result<StructSynthResult> synthesize_struct_type(
    TypeTable& table, std::string_view struct_name, std::span<const ObservedFieldAccess> accesses,
    const StructSynthOptions& options = {});

}  // namespace donkey
