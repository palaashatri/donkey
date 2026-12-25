#include "stack_frame_model.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace donkey::ui {
namespace {

IrOperand make_mem(const char* base, std::int64_t offset, std::uint8_t width) {
  IrOperand op;
  op.kind = IrOperandKind::Memory;
  op.reg = base;
  op.constant = static_cast<std::uint64_t>(offset);
  op.width = width;
  return op;
}

TEST(StackFrameModel, FormatsSignedHexOffsetsIncludingInt64Min) {
  EXPECT_EQ(format_signed_hex_offset(0), "0x0");
  EXPECT_EQ(format_signed_hex_offset(-8), "-0x8");
  EXPECT_EQ(format_signed_hex_offset(16), "+0x10");
  EXPECT_EQ(format_signed_hex_offset(std::numeric_limits<std::int64_t>::min()),
            "-0x8000000000000000");
}

TEST(StackFrameModel, EmptyFunctionProducesEmptyLayout) {
  IrFunction fn;
  const StackFrameLayout layout = build_stack_frame_layout(fn, Architecture::X86_64);
  EXPECT_TRUE(layout.primary_base.empty());
  EXPECT_TRUE(layout.rows.empty());
  EXPECT_EQ(layout.local_count, 0u);
  EXPECT_EQ(layout.arg_count, 0u);
  EXPECT_EQ(layout.local_area_bytes, 0u);
}

TEST(StackFrameModel, BuildsRbpFrameWithGapsSavedSlotsArgAndSecondaryBase) {
  IrFunction fn;
  IrLocalVariable local_a;
  local_a.base_reg = "rbp";
  local_a.offset = -24;
  local_a.width = 4;
  local_a.name = "count";
  local_a.user_declaration = "int";
  fn.local_variables.push_back(local_a);

  IrLocalVariable local_b;
  local_b.base_reg = "rbp";
  local_b.offset = -8;
  local_b.width = 8;
  local_b.name = "ptr";
  fn.local_variables.push_back(local_b);

  IrBlock block;
  IrStatement load_arg;
  load_arg.op = IrOp::Load;
  load_arg.a = make_mem("rbp", 16, 8);
  block.statements.push_back(load_arg);

  IrStatement rsp_slot;
  rsp_slot.op = IrOp::Store;
  rsp_slot.a = make_mem("rsp", -16, 8);
  block.statements.push_back(rsp_slot);
  fn.blocks.push_back(block);

  const StackFrameLayout layout = build_stack_frame_layout(fn, Architecture::X86_64);
  EXPECT_EQ(layout.primary_base, "rbp");
  EXPECT_EQ(layout.pointer_size, 8u);
  EXPECT_EQ(layout.local_count, 3u);  // rbp-24, rbp-8, plus secondary rsp-16
  EXPECT_EQ(layout.arg_count, 1u);    // rbp+16
  EXPECT_EQ(layout.local_area_bytes, 24u);

  // Expected order: rbp-24 (4B), gap (-20, 12B), rbp-8 (8B), saved rbp (0, 8B),
  // return address (+8, 8B), rbp+16 (8B), secondary rsp-16 (8B).
  ASSERT_EQ(layout.rows.size(), 7u);
  EXPECT_EQ(layout.rows[0].offset, -24);
  EXPECT_EQ(layout.rows[0].name, "count");
  EXPECT_EQ(layout.rows[0].type, "int");
  EXPECT_TRUE(layout.rows[0].editable);
  EXPECT_EQ(layout.rows[0].kind, StackSlotKind::LocalVariable);

  EXPECT_EQ(layout.rows[1].kind, StackSlotKind::PaddingGap);
  EXPECT_EQ(layout.rows[1].offset, -20);
  EXPECT_EQ(layout.rows[1].size, 12u);
  EXPECT_FALSE(layout.rows[1].editable);

  EXPECT_EQ(layout.rows[2].offset, -8);
  EXPECT_EQ(layout.rows[2].name, "ptr");

  EXPECT_EQ(layout.rows[3].kind, StackSlotKind::SavedFramePointer);
  EXPECT_EQ(layout.rows[3].name, "[saved rbp]");
  EXPECT_FALSE(layout.rows[3].editable);

  EXPECT_EQ(layout.rows[4].kind, StackSlotKind::ReturnAddress);
  EXPECT_EQ(layout.rows[4].name, "[return address]");
  EXPECT_FALSE(layout.rows[4].editable);

  EXPECT_EQ(layout.rows[5].kind, StackSlotKind::StackArgument);
  EXPECT_EQ(layout.rows[5].offset, 16);
  EXPECT_TRUE(layout.rows[5].editable);

  EXPECT_EQ(layout.rows[6].base_reg, "rsp");
  EXPECT_EQ(layout.rows[6].offset, -16);
  EXPECT_TRUE(layout.rows[6].editable);
}

TEST(StackFrameModel, FramelessRspAndAArch64X29Frames) {
  IrFunction rsp_fn;
  IrBlock b1;
  IrStatement s1;
  s1.op = IrOp::Load;
  s1.a = make_mem("rsp", 8, 8);
  b1.statements.push_back(s1);
  rsp_fn.blocks.push_back(b1);

  const StackFrameLayout rsp_layout = build_stack_frame_layout(rsp_fn, Architecture::X86_64);
  EXPECT_EQ(rsp_layout.primary_base, "rsp");
  ASSERT_EQ(rsp_layout.rows.size(), 1u);
  EXPECT_EQ(rsp_layout.rows[0].kind, StackSlotKind::StackArgument);
  EXPECT_TRUE(rsp_layout.rows[0].editable);

  IrFunction arm_fn;
  IrBlock b2;
  IrStatement s2;
  s2.op = IrOp::Store;
  s2.a = make_mem("x29", -8, 8);
  b2.statements.push_back(s2);
  arm_fn.blocks.push_back(b2);

  const StackFrameLayout arm_layout = build_stack_frame_layout(arm_fn, Architecture::AArch64);
  EXPECT_EQ(arm_layout.primary_base, "x29");
  ASSERT_EQ(arm_layout.rows.size(), 3u);
  EXPECT_EQ(arm_layout.rows[1].kind, StackSlotKind::SavedFramePointer);
  EXPECT_EQ(arm_layout.rows[1].name, "[saved x29]");
  EXPECT_EQ(arm_layout.rows[2].kind, StackSlotKind::ReturnAddress);
  EXPECT_EQ(arm_layout.rows[2].name, "[saved lr]");
}

}  // namespace
}  // namespace donkey::ui
