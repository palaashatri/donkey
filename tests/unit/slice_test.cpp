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
}  // namespace donkey
