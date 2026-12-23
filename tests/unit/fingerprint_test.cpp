#include "donkey/ir/fingerprint.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey {
namespace {

IrStatement make_stmt(IrOp op, std::uint8_t width = 8, IrCondition cond = IrCondition::None) {
  IrStatement s;
  s.op = op;
  s.width = width;
  s.condition = cond;
  return s;
}

IrFunction make_add_loop(std::uint64_t addr, std::string name, bool extra_xor = false) {
  IrFunction fn;
  fn.address = addr;
  fn.name = std::move(name);
  IrParameter p0;
  p0.name = "a0";
  fn.parameters.push_back(std::move(p0));

  IrBlock b0;
  b0.address = addr;
  b0.statements.push_back(make_stmt(IrOp::Load));
  b0.statements.push_back(make_stmt(IrOp::Add));
  if (extra_xor) {
    b0.statements.push_back(make_stmt(IrOp::Xor));
  }
  b0.statements.push_back(make_stmt(IrOp::Compare, 8, IrCondition::UnsignedLess));
  b0.statements.push_back(make_stmt(IrOp::CondBranch, 8, IrCondition::UnsignedLess));
  b0.statements.push_back(make_stmt(IrOp::Return));
  fn.blocks.push_back(std::move(b0));
  return fn;
}

IrFunction make_call_stub(std::uint64_t addr, std::string name) {
  IrFunction fn;
  fn.address = addr;
  fn.name = std::move(name);
  IrBlock b0;
  b0.address = addr;
  b0.statements.push_back(make_stmt(IrOp::Call));
  b0.statements.push_back(make_stmt(IrOp::Call));
  b0.statements.push_back(make_stmt(IrOp::Store));
  b0.statements.push_back(make_stmt(IrOp::Return));
  fn.blocks.push_back(std::move(b0));
  return fn;
}

TEST(IrFingerprint, IdenticalBehaviorMatchesExactlyAcrossAddressesAndNames) {
  const IrFunction a = make_add_loop(0x1000, "foo");
  const IrFunction b = make_add_loop(0x9000, "renamed_foo");
  const IrFunctionFingerprint fa = fingerprint_ir_function(a);
  const IrFunctionFingerprint fb = fingerprint_ir_function(b);

  EXPECT_EQ(fa.exact_hash, fb.exact_hash);
  EXPECT_DOUBLE_EQ(ir_op_cosine_similarity(fa, fb), 1.0);
  EXPECT_DOUBLE_EQ(ir_fingerprint_similarity(fa, fb), 1.0);
}

TEST(IrFingerprint, RanksNearMatchAboveUnrelatedFunction) {
  const IrFunctionFingerprint query = fingerprint_ir_function(make_add_loop(0x1000, "query"));
  const std::vector<IrFunctionFingerprint> corpus = {
      fingerprint_ir_function(make_call_stub(0x2000, "stub")),
      fingerprint_ir_function(make_add_loop(0x3000, "near", true)),
      fingerprint_ir_function(make_add_loop(0x4000, "exact")),
  };

  const auto hits = search_similar_ir_functions(query, corpus, 0.5, 10);
  ASSERT_GE(hits.size(), 2u);
  EXPECT_EQ(hits[0].entry, 0x4000u);
  EXPECT_TRUE(hits[0].exact_hash_match);
  EXPECT_EQ(hits[1].entry, 0x3000u);
  EXPECT_FALSE(hits[1].exact_hash_match);
  EXPECT_GT(hits[1].score, 0.7);
}

}  // namespace
}  // namespace donkey
