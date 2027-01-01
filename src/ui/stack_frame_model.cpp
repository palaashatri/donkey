#include "stack_frame_model.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <map>
#include <utility>

namespace donkey::ui {
namespace {

bool is_frame_base_reg(const std::string& reg) {
  return reg == "rbp" || reg == "ebp" || reg == "bp" || reg == "x29" || reg == "rsp" ||
         reg == "esp" || reg == "sp";
}

bool is_fp_register(const std::string& reg) {
  return reg == "rbp" || reg == "ebp" || reg == "bp" || reg == "x29";
}

std::uint8_t pointer_size_for(Architecture architecture) noexcept {
  switch (architecture) {
    case Architecture::X86:
    case Architecture::Arm:
    case Architecture::Mips32:
    case Architecture::Ppc32:
      return 4;
    default:
      return 8;
  }
}

struct SlotInfo {
  std::uint64_t size = 0;
  std::string name;
  std::string type;
};

}  // namespace

const char* stack_slot_kind_name(StackSlotKind kind) noexcept {
  switch (kind) {
    case StackSlotKind::LocalVariable:
      return "local";
    case StackSlotKind::SavedFramePointer:
      return "saved fp";
    case StackSlotKind::ReturnAddress:
      return "return addr";
    case StackSlotKind::StackArgument:
      return "stack arg";
    case StackSlotKind::PaddingGap:
      return "gap";
  }
  return "unknown";
}

std::string format_signed_hex_offset(std::int64_t offset) {
  char buf[32];
  if (offset == 0) {
    return "0x0";
  }
  if (offset > 0) {
    std::snprintf(buf, sizeof(buf), "+0x%llx", static_cast<unsigned long long>(offset));
    return buf;
  }
  const std::uint64_t mag = 0ULL - static_cast<std::uint64_t>(offset);
  std::snprintf(buf, sizeof(buf), "-0x%llx", static_cast<unsigned long long>(mag));
  return buf;
}

StackFrameLayout build_stack_frame_layout(const IrFunction& function, Architecture architecture) {
  StackFrameLayout layout;
  layout.pointer_size = pointer_size_for(architecture);
  const std::uint64_t ptr = layout.pointer_size;

  std::map<std::string, std::map<std::int64_t, SlotInfo>> by_base;
  auto record_slot = [&](const std::string& base, std::int64_t offset, std::uint64_t width,
                         const std::string& name, const std::string& type) {
    if (!is_frame_base_reg(base)) {
      return;
    }
    SlotInfo& slot = by_base[base][offset];
    slot.size = std::max(slot.size, width == 0 ? ptr : width);
    if (slot.name.empty() && !name.empty()) {
      slot.name = name;
    }
    if (slot.type.empty() && !type.empty()) {
      slot.type = type;
    }
  };

  for (const IrLocalVariable& local : function.local_variables) {
    record_slot(local.base_reg, local.offset, local.width, local.name, local.user_declaration);
  }
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (operand->kind != IrOperandKind::Memory || !operand->index.empty()) {
          continue;
        }
        record_slot(operand->reg, static_cast<std::int64_t>(operand->constant), operand->width,
                    operand->name, "");
      }
    }
  }

  if (by_base.empty()) {
    return layout;
  }

  static constexpr std::array<const char*, 7> kPreference = {"rbp", "ebp", "bp", "x29",
                                                             "rsp", "esp", "sp"};
  for (const char* candidate : kPreference) {
    if (by_base.count(candidate) != 0) {
      layout.primary_base = candidate;
      break;
    }
  }
  if (layout.primary_base.empty()) {
    layout.primary_base = by_base.begin()->first;
  }

  const bool fp_based = is_fp_register(layout.primary_base);
  const auto& primary_slots = by_base.at(layout.primary_base);
  const std::int64_t ptr_s = static_cast<std::int64_t>(ptr);

  auto classify = [&](std::int64_t offset) {
    if (offset < 0) {
      return StackSlotKind::LocalVariable;
    }
    if (fp_based) {
      if (offset == 0) {
        return StackSlotKind::SavedFramePointer;
      }
      if (offset == ptr_s) {
        return StackSlotKind::ReturnAddress;
      }
      return StackSlotKind::StackArgument;
    }
    // Without a frame pointer, offsets move with SP adjustments across the function,
    // so do not classify positive SP offsets as stack arguments.
    return StackSlotKind::LocalVariable;
  };

  std::vector<StackFrameRow> primary_rows;
  std::int64_t min_local_offset = 0;
  bool have_local = false;
  for (const auto& [offset, info] : primary_slots) {
    StackFrameRow row;
    row.kind = classify(offset);
    row.base_reg = layout.primary_base;
    row.offset = offset;
    row.size = info.size;
    row.variable_key = "frame:" + layout.primary_base + ":" + std::to_string(offset);
    row.name = info.name;
    row.type = info.type;
    row.editable = true;
    if (row.kind == StackSlotKind::LocalVariable) {
      ++layout.local_count;
      if (offset < 0 && (!have_local || offset < min_local_offset)) {
        min_local_offset = offset;
        have_local = true;
      }
    } else if (row.kind == StackSlotKind::StackArgument) {
      ++layout.arg_count;
    }
    primary_rows.push_back(std::move(row));
  }

  if (fp_based) {
    if (primary_slots.count(0) == 0) {
      StackFrameRow saved;
      saved.kind = StackSlotKind::SavedFramePointer;
      saved.base_reg = layout.primary_base;
      saved.offset = 0;
      saved.size = ptr;
      saved.name = "[saved " + layout.primary_base + "]";
      saved.editable = false;
      primary_rows.push_back(std::move(saved));
    }
    if (primary_slots.count(ptr_s) == 0) {
      StackFrameRow ret;
      ret.kind = StackSlotKind::ReturnAddress;
      ret.base_reg = layout.primary_base;
      ret.offset = ptr_s;
      ret.size = ptr;
      ret.name = architecture == Architecture::AArch64 ? "[saved lr]" : "[return address]";
      ret.editable = false;
      primary_rows.push_back(std::move(ret));
    }
  }

  std::sort(primary_rows.begin(), primary_rows.end(),
            [](const StackFrameRow& a, const StackFrameRow& b) { return a.offset < b.offset; });

  if (have_local) {
    layout.local_area_bytes = 0ULL - static_cast<std::uint64_t>(min_local_offset);
  }

  constexpr std::uint64_t kMaxGapBytes = 4096;
  for (std::size_t i = 0; i < primary_rows.size(); ++i) {
    if (i > 0) {
      const StackFrameRow& prev = primary_rows[i - 1];
      const StackFrameRow& cur = primary_rows[i];
      if (prev.size <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) &&
          prev.offset <=
              std::numeric_limits<std::int64_t>::max() - static_cast<std::int64_t>(prev.size)) {
        const std::int64_t prev_end = prev.offset + static_cast<std::int64_t>(prev.size);
        if (prev_end < cur.offset) {
          const std::uint64_t gap =
              static_cast<std::uint64_t>(cur.offset) - static_cast<std::uint64_t>(prev_end);
          if (gap > 0 && gap <= kMaxGapBytes) {
            StackFrameRow gap_row;
            gap_row.kind = StackSlotKind::PaddingGap;
            gap_row.base_reg = layout.primary_base;
            gap_row.offset = prev_end;
            gap_row.size = gap;
            gap_row.name = "<gap>";
            gap_row.type = std::to_string(gap) + " B";
            gap_row.editable = false;
            layout.rows.push_back(std::move(gap_row));
          }
        }
      }
    }
    layout.rows.push_back(primary_rows[i]);
  }

  for (const auto& [base, slots] : by_base) {
    if (base == layout.primary_base) {
      continue;
    }
    for (const auto& [offset, info] : slots) {
      StackFrameRow row;
      row.kind = offset < 0 ? StackSlotKind::LocalVariable : StackSlotKind::StackArgument;
      row.base_reg = base;
      row.offset = offset;
      row.size = info.size;
      row.variable_key = "frame:" + base + ":" + std::to_string(offset);
      row.name = info.name;
      row.type = info.type;
      row.editable = true;
      if (row.kind == StackSlotKind::LocalVariable) {
        ++layout.local_count;
      } else {
        ++layout.arg_count;
      }
      layout.rows.push_back(std::move(row));
    }
  }

  return layout;
}

}  // namespace donkey::ui
