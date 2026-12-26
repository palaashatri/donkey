#include "donkey/ir/slice.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey {
namespace {

IrStatement make_assign(std::string dest, std::uint64_t val) {
  IrStatement s;
  s.op = IrOp::Assign;
  s.dest = IrOperand::register_ref(std::move(dest), 8);
  s.a = IrOperand::constant_value(val, 8);
  return s;
}

IrStatement make_add(std::string dest, std::string a, std::string b) {
  IrStatement s;
  s.op = IrOp::Add;
  s.dest = IrOperand::register_ref(std::move(dest), 8);
  s.a = IrOperand::register_ref(std::move(a), 8);
  s.b = IrOperand::register_ref(std::move(b), 8);
  return s;
}

IrStatement make_return(std::string a) {
  IrStatement s;
  s.op = IrOp::Return;
  s.a = IrOperand::register_ref(std::move(a), 8);
  return s;
}

IrStatement make_branch(std::uint32_t target) {
  IrStatement s;
  s.op = IrOp::Branch;
  s.a = IrOperand::block_ref(target);
  return s;
}

TEST(IrSlice, BackwardAndForwardSingleBlock) {
  IrFunction fn;
  IrBlock b0;
  b0.statements.push_back(make_assign("rax", 1));          // 0: rax = 1
  b0.statements.push_back(make_assign("rbx", 2));          // 1: rbx = 2 (unrelated)
  b0.statements.push_back(make_add("rcx", "rax", "rdi"));  // 2: rcx = rax + rdi
  b0.statements.push_back(make_return("rcx"));             // 3: return rcx
  fn.blocks.push_back(std::move(b0));

  auto back = backward_slice(fn, {0, 3});
  ASSERT_TRUE(back.has_value());
  EXPECT_FALSE(back.value().truncated);
  EXPECT_EQ(back.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 2}, {0, 3}}));

  auto fwd = forward_slice(fn, {0, 0});
  ASSERT_TRUE(fwd.has_value());
  EXPECT_FALSE(fwd.value().truncated);
  EXPECT_EQ(fwd.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 2}, {0, 3}}));
}

TEST(IrSlice, CrossBlockAndKillStopsPropagation) {
  IrFunction fn;
  IrBlock b0;
  b0.statements.push_back(make_assign("rax", 10));  // 0: rax = 10
  b0.statements.push_back(make_branch(1));          // 1: goto b1
  IrBlock b1;
  b1.statements.push_back(make_add("rcx", "rax", "rdi"));  // 0: rcx = rax + rdi
  b1.statements.push_back(make_assign("rax", 99));         // 1: rax = 99 (kill)
  b1.statements.push_back(make_return("rax"));             // 2: return rax
  fn.blocks.push_back(std::move(b0));
  fn.blocks.push_back(std::move(b1));

  auto fwd = forward_slice(fn, {0, 0});
  ASSERT_TRUE(fwd.has_value());
  EXPECT_EQ(fwd.value().statements, (std::vector<IrStmtRef>{{0, 0}, {1, 0}}));

  auto back = backward_slice(fn, {1, 2});
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back.value().statements, (std::vector<IrStmtRef>{{1, 1}, {1, 2}}));
}

TEST(IrSlice, InvalidSeedAndBounds) {
  IrFunction fn;
  auto bad = backward_slice(fn, {0, 0});
  EXPECT_FALSE(bad.has_value());

  IrBlock b0;
  b0.statements.push_back(make_assign("rax", 1));
  b0.statements.push_back(make_add("rax", "rax", "rax"));
  b0.statements.push_back(make_return("rax"));
  fn.blocks.push_back(std::move(b0));

  IrSliceOptions tiny;
  tiny.max_results = 2;
  auto trunc = backward_slice(fn, {0, 2}, {}, tiny);
  ASSERT_TRUE(trunc.has_value());
  EXPECT_TRUE(trunc.value().truncated);
}

}  // namespace
IrFunction one_block(std::vector<IrStatement> statements) {
  IrFunction fn;
  IrBlock block;
  block.statements = std::move(statements);
  fn.blocks.push_back(std::move(block));
  return fn;
}

TEST(IrSlice, FollowsFlagsIntoACarry) {
  IrStatement compare;
  compare.op = IrOp::Compare;
  compare.a = IrOperand::register_ref("rdi", 8);
  compare.b = IrOperand::constant_value(2, 8);
  IrStatement adc = make_add("rax", "rsi", "rsi");
  adc.op = IrOp::AddCarry;
  const IrFunction fn = one_block({make_assign("rdi", 1), compare, adc, make_return("rax")});
  auto back = backward_slice(fn, {0, 3});
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 1}, {0, 2}, {0, 3}}));
  auto fwd = forward_slice(fn, {0, 0});
  ASSERT_TRUE(fwd.has_value());
  EXPECT_EQ(fwd.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 1}, {0, 2}, {0, 3}}));
}

TEST(IrSlice, KeptValuesAndReadModifyWritesStayInTheSlice) {
  IrStatement cmov = make_assign("rax", 0);
  cmov.op = IrOp::CondAssign;
  cmov.condition = IrCondition::Equal;
  cmov.a = IrOperand::register_ref("rbx", 8);
  const IrFunction kept = one_block({make_assign("rax", 7), cmov, make_return("rax")});
  auto back = backward_slice(kept, {0, 2});
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 1}, {0, 2}}));

  const IrFunction update =
      one_block({make_assign("rax", 1), make_add("rax", "rax", "rdi"), make_return("eax")});
  auto fwd = forward_slice(update, {0, 0});
  ASSERT_TRUE(fwd.has_value());
  EXPECT_EQ(fwd.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 1}, {0, 2}}));
}

TEST(IrSlice, MatchesVectorViewsCallWritesAndAZeroCap) {
  IrStatement wide = make_assign("ymm0", 0);
  wide.dest.width = 32;
  wide.a = IrOperand::register_ref("ymm1", 32);
  IrStatement narrow = make_assign("xmm2", 0);
  narrow.dest.width = 16;
  narrow.a = IrOperand::register_ref("xmm0", 16);
  const IrFunction views = one_block({wide, narrow, make_return("xmm2")});
  auto back = backward_slice(views, {0, 2});
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 1}, {0, 2}}));

  IrStatement call;
  call.op = IrOp::Call;
  call.a = IrOperand::constant_value(0x1000, 8);
  call.call_writes = {"r10"};
  const IrFunction across = one_block({make_assign("r10", 1), call, make_return("r10")});
  auto through = backward_slice(across, {0, 2});
  ASSERT_TRUE(through.has_value());
  EXPECT_EQ(through.value().statements, (std::vector<IrStmtRef>{{0, 0}, {0, 1}, {0, 2}}));
  EXPECT_FALSE(through.value().partial);

  IrSliceOptions none;
  none.max_results = 0;
  auto capped = backward_slice(across, {0, 2}, {}, none);
  ASSERT_TRUE(capped.has_value());
  EXPECT_TRUE(capped.value().statements.empty());
  EXPECT_TRUE(capped.value().truncated);
}

TEST(IrSlice, AnUnsupportedSeedIsPartialAndPartialWritesStayLinear) {
  IrStatement unknown;
  unknown.op = IrOp::Unsupported;
  const IrFunction lone = one_block({unknown});
  auto back = backward_slice(lone, {0, 0});
  auto fwd = forward_slice(lone, {0, 0});
  ASSERT_TRUE(back.has_value() && fwd.has_value());
  EXPECT_TRUE(back.value().partial);
  EXPECT_TRUE(fwd.value().partial);

  std::vector<IrStatement> statements = {make_assign("rax", 0)};
  for (int i = 0; i < 32; ++i) {
    IrStatement byte = make_assign("al", 1);
    byte.dest.width = 1;
    statements.push_back(byte);
  }
  statements.push_back(make_return("rax"));
  auto many = backward_slice(one_block(std::move(statements)), {0, 33});
  ASSERT_TRUE(many.has_value());
  EXPECT_FALSE(many.value().truncated);
  EXPECT_EQ(many.value().statements.size(), 34U);
}

}  // namespace donkey
