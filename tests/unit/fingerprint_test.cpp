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

TEST(IrFingerprint, DifferentParameterCountOrHistogramIsNotExactMatch) {
  IrFunction fn_one_param = make_add_loop(0x1000, "one_param");
  IrFunction fn_two_params = make_add_loop(0x2000, "two_params");
  IrParameter p1;
  p1.name = "a1";
  fn_two_params.parameters.push_back(std::move(p1));

  const IrFunctionFingerprint fp_one = fingerprint_ir_function(fn_one_param);
  const IrFunctionFingerprint fp_two = fingerprint_ir_function(fn_two_params);
  EXPECT_NE(fp_one.exact_hash, fp_two.exact_hash);
  EXPECT_LT(ir_fingerprint_similarity(fp_one, fp_two), 1.0);

  const std::vector<IrFunctionFingerprint> param_corpus = {fp_two};
  const auto param_hits = search_similar_ir_functions(fp_one, param_corpus, 0.0, 10);
  ASSERT_EQ(param_hits.size(), 1u);
  EXPECT_FALSE(param_hits[0].exact_hash_match);
  EXPECT_LT(param_hits[0].score, 1.0);

  // Even on a synthetic hash collision, mismatched parameter count or op histogram must not
  // produce an exact match.
  IrFunctionFingerprint colliding_param = fp_one;
  colliding_param.entry = 0x3000;
  colliding_param.parameter_count = fp_one.parameter_count + 1;
  EXPECT_LT(ir_fingerprint_similarity(fp_one, colliding_param), 1.0);

  IrFunctionFingerprint colliding_hist = fp_one;
  colliding_hist.entry = 0x4000;
  colliding_hist.op_histogram[static_cast<std::size_t>(IrOp::Add)] = 0;
  colliding_hist.op_histogram[static_cast<std::size_t>(IrOp::Xor)] = 1;
  EXPECT_LT(ir_fingerprint_similarity(fp_one, colliding_hist), 1.0);

  const std::vector<IrFunctionFingerprint> collision_corpus = {colliding_param, colliding_hist};
  const auto collision_hits = search_similar_ir_functions(fp_one, collision_corpus, 0.0, 10);
  ASSERT_EQ(collision_hits.size(), 2u);
  EXPECT_FALSE(collision_hits[0].exact_hash_match);
  EXPECT_FALSE(collision_hits[1].exact_hash_match);
}

}  // namespace
}  // namespace donkey
