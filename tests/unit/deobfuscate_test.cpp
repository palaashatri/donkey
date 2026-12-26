#include "donkey/ir/deobfuscate.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "donkey/ir/eval.h"

namespace donkey {
namespace {

IrStatement bin_op(IrOp op, std::string dst, IrOperand a, IrOperand b, std::uint8_t w) {
  IrStatement s;
  s.op = op;
  s.dest = IrOperand::register_ref(std::move(dst), w);
  s.a = std::move(a);
  s.b = std::move(b);
  s.width = w;
  return s;
}

IrFunction make_fn(std::vector<IrStatement> stmts, std::uint8_t w) {
  IrFunction fn;
  fn.address = 0x1000;
  fn.name = "mba_test";
  IrBlock b0;
  b0.address = 0x1000;
  b0.statements = std::move(stmts);
  IrStatement ret;
  ret.op = IrOp::Return;
  ret.a = IrOperand::register_ref("rax", w);
  ret.width = w;
  b0.statements.push_back(ret);
  fn.blocks.push_back(std::move(b0));
  fn.return_width = w;
  return fn;
}

std::uint64_t eval_pair(const IrFunction& fn, std::uint64_t x, std::uint64_t y) {
  IrEvalMemory mem;
  IrEvalOptions opts;
  opts.architecture = Architecture::X86_64;
  opts.convention = IrCallingConvention::SysV64;
  const std::uint64_t args[] = {x, y};
  const auto res = evaluate_ir(fn, args, mem, opts);
  EXPECT_TRUE(res.has_value()) << (res.has_value() ? "" : res.diagnostic().message);
  return res.has_value() ? res.value().return_value : 0;
}

TEST(Deobfuscate, AllLinearMbaIdentitiesMatchOriginalBitForBit) {
  for (std::uint8_t w : {std::uint8_t{4}, std::uint8_t{8}}) {
    const IrOperand x = IrOperand::register_ref("rdi", w);
    const IrOperand y = IrOperand::register_ref("rsi", w);
    const IrOperand t0 = IrOperand::register_ref("r8", w);
    const IrOperand t1 = IrOperand::register_ref("r9", w);
    const IrOperand t2 = IrOperand::register_ref("r10", w);

    std::vector<std::vector<IrStatement>> cases = {
        // (x ^ y) + ((x & y) << 1) -> x + y
        {bin_op(IrOp::Xor, "r8", x, y, w), bin_op(IrOp::And, "r9", x, y, w),
         bin_op(IrOp::Shl, "r10", t1, IrOperand::constant_value(1, w), w),
         bin_op(IrOp::Add, "rax", t0, t2, w)},
        // (2 * (x & y)) + (x ^ y) -> x + y
        {bin_op(IrOp::And, "r9", x, y, w),
         bin_op(IrOp::Mul, "r10", IrOperand::constant_value(2, w), t1, w),
         bin_op(IrOp::Xor, "r8", x, y, w), bin_op(IrOp::Add, "rax", t2, t0, w)},
        // (x | y) + (x & y) -> x + y
        {bin_op(IrOp::Or, "r8", x, y, w), bin_op(IrOp::And, "r9", x, y, w),
         bin_op(IrOp::Add, "rax", t0, t1, w)},
        // (x | y) - (x & y) -> x ^ y
        {bin_op(IrOp::Or, "r8", x, y, w), bin_op(IrOp::And, "r9", x, y, w),
         bin_op(IrOp::Sub, "rax", t0, t1, w)},
        // (x | y) - (x ^ y) -> x & y
        {bin_op(IrOp::Or, "r8", x, y, w), bin_op(IrOp::Xor, "r9", x, y, w),
         bin_op(IrOp::Sub, "rax", t0, t1, w)},
        // (x + y) - (x | y) -> x & y
        {bin_op(IrOp::Add, "r8", x, y, w), bin_op(IrOp::Or, "r9", x, y, w),
         bin_op(IrOp::Sub, "rax", t0, t1, w)},
        // (x + y) - (x & y) -> x | y
        {bin_op(IrOp::Add, "r8", x, y, w), bin_op(IrOp::And, "r9", x, y, w),
         bin_op(IrOp::Sub, "rax", t0, t1, w)},
    };

    for (std::size_t ci = 0; ci < cases.size(); ++ci) {
      SCOPED_TRACE(ci);
      IrFunction orig = make_fn(cases[ci], w);
      IrFunction simp = orig;
      ASSERT_TRUE(verify_ir(orig).has_value());
      const MbaSimplifyStats stats = simplify_mba_ir(simp);
      EXPECT_GE(stats.mba_rewrites, 1u);
      ASSERT_TRUE(verify_ir(simp).has_value());

      std::uint64_t state = 0x123456789abcdef0ULL;
      auto next_u64 = [&]() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return state;
      };
      const std::uint64_t edges[] = {0, 1, 0xffffffffULL, UINT64_MAX};
      for (std::uint64_t a : edges) {
        for (std::uint64_t b : edges) {
          EXPECT_EQ(eval_pair(orig, a, b), eval_pair(simp, a, b));
        }
      }
      for (int k = 0; k < 48; ++k) {
        const std::uint64_t a = next_u64();
        const std::uint64_t b = next_u64();
        EXPECT_EQ(eval_pair(orig, a, b), eval_pair(simp, a, b));
      }
    }
  }
}

TEST(Deobfuscate, SimplifiesIdentitiesAndRespectsLiveFlags) {
  const IrOperand rdi = IrOperand::register_ref("rdi", 8);
  IrFunction id_fn = make_fn({bin_op(IrOp::Xor, "rax", rdi, rdi, 8)}, 8);
  EXPECT_EQ(simplify_mba_ir(id_fn).identity_rewrites, 1u);
  EXPECT_EQ(id_fn.blocks[0].statements[0].op, IrOp::Assign);
  EXPECT_EQ(id_fn.blocks[0].statements[0].a.constant, 0u);

  // Live flags: CondAssign reads flags from Sub -> must NOT rewrite Sub.
  IrStatement cond;
  cond.op = IrOp::CondAssign;
  cond.condition = IrCondition::Equal;
  cond.dest = IrOperand::register_ref("rax", 8);
  cond.a = IrOperand::constant_value(7, 8);
  cond.width = 8;
  IrFunction flagged = make_fn({bin_op(IrOp::Sub, "rax", rdi, rdi, 8), cond}, 8);
  const MbaSimplifyStats stats = simplify_mba_ir(flagged);
  EXPECT_EQ(stats.rewrites, 0u);
  EXPECT_EQ(flagged.blocks[0].statements[0].op, IrOp::Sub);
}

}  // namespace
}  // namespace donkey
