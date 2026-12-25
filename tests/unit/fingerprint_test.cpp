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

TEST(IrFingerprint, SortsCloselySpacedScoresWithStrictWeakOrdering) {
  IrFunctionFingerprint query;
  query.entry = 0x100;
  query.block_count = 1;
  query.statement_count = 2;
  query.return_count = 1;
  query.op_histogram[static_cast<std::size_t>(IrOp::Add)] = 1;
  query.op_histogram[static_cast<std::size_t>(IrOp::Return)] = 1;
  query.exact_hash = 1;

  auto make_candidate = [](std::uint64_t entry, std::uint32_t adds, std::uint64_t hash) {
    IrFunctionFingerprint fp;
    fp.entry = entry;
    fp.block_count = 1;
    fp.statement_count = adds + 1;
    fp.return_count = 1;
    fp.op_histogram[static_cast<std::size_t>(IrOp::Add)] = adds;
    fp.op_histogram[static_cast<std::size_t>(IrOp::Return)] = 1;
    fp.exact_hash = hash;
    return fp;
  };

  const std::vector<IrFunctionFingerprint> corpus = {
      make_candidate(1, 1000002, 11),
      make_candidate(2, 1000001, 22),
      make_candidate(3, 1000000, 33),
  };

  const auto hits = search_similar_ir_functions(query, corpus, 0.5, 10);
  ASSERT_EQ(hits.size(), 3u);
  EXPECT_EQ(hits[0].entry, 3u);
  EXPECT_EQ(hits[1].entry, 2u);
  EXPECT_EQ(hits[2].entry, 1u);
  EXPECT_GT(hits[0].score, hits[1].score);
  EXPECT_GT(hits[1].score, hits[2].score);
}

}  // namespace
}  // namespace donkey
