#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/ir/ir.h"

namespace donkey::ui {

enum class StackSlotKind : std::uint8_t {
  LocalVariable = 0,
  SavedFramePointer,
  ReturnAddress,
  StackArgument,
  PaddingGap,
};

[[nodiscard]] const char* stack_slot_kind_name(StackSlotKind kind) noexcept;

[[nodiscard]] std::string format_signed_hex_offset(std::int64_t offset);

struct StackFrameRow {
  StackSlotKind kind = StackSlotKind::LocalVariable;
  std::string base_reg;
  std::int64_t offset = 0;
  std::uint64_t size = 0;
  std::string variable_key;
  std::string name;
  std::string type;
  bool editable = false;
};

struct StackFrameLayout {
  std::string primary_base;
  std::uint8_t pointer_size = 8;
  std::vector<StackFrameRow> rows;
  std::size_t local_count = 0;
  std::size_t arg_count = 0;
  std::uint64_t local_area_bytes = 0;
};

[[nodiscard]] StackFrameLayout build_stack_frame_layout(const IrFunction& function,
                                                        Architecture architecture);

}  // namespace donkey::ui
