#include "donkey/debug/trace.h"

#include <gtest/gtest.h>

#include <limits>

namespace donkey::debug {
namespace {

TEST(TraceLog, ReplaysRegistersMemoryAndSupportsReverseNavigation) {
  TraceLog log;
  ASSERT_TRUE(log.record_step(0x1000, 1, {{"rax", 10}, {"rbx", 20}}, {}).has_value());
  ASSERT_TRUE(log.record_step(0x1004, 1, {{"rax", 42}}, {{0x2000, {0x00, 0x00}, {0xAA, 0xBB}}})
                  .has_value());
  ASSERT_TRUE(log.record_step(0x1000, 1, {{"rcx", 99}}, {{0x2001, {0xBB}, {0xCC}}}).has_value());

  EXPECT_EQ(log.size(), 3u);
  EXPECT_EQ(log.cursor(), 2u);

  const auto regs0 = log.registers_at(0);
  EXPECT_EQ(regs0.at("rax"), 10u);
  EXPECT_EQ(regs0.at("rbx"), 20u);
  EXPECT_EQ(regs0.count("rcx"), 0u);

  const auto regs2 = log.registers_at(2);
  EXPECT_EQ(regs2.at("rax"), 42u);
  EXPECT_EQ(regs2.at("rbx"), 20u);
  EXPECT_EQ(regs2.at("rcx"), 99u);

  const auto mem1 = log.memory_at(1);
  EXPECT_EQ(mem1.at(0x2000), 0xAAu);
  EXPECT_EQ(mem1.at(0x2001), 0xBBu);
  const auto mem2 = log.memory_at(2);
  EXPECT_EQ(mem2.at(0x2000), 0xAAu);
  EXPECT_EQ(mem2.at(0x2001), 0xCCu);

  EXPECT_EQ(log.find_prev_pc(0x1000, 2), 2u);
  EXPECT_EQ(log.find_prev_pc(0x1000, 1), 0u);
  EXPECT_EQ(log.find_next_pc(0x1004, 0), 1u);

  EXPECT_TRUE(log.step_backward());
  EXPECT_EQ(log.cursor(), 1u);
  EXPECT_TRUE(log.step_forward());
  EXPECT_EQ(log.cursor(), 2u);
  EXPECT_FALSE(log.step_forward());
}

TEST(TraceLog, EnforcesLimitsAndRejectsMismatchedWriteSizes) {
  TraceLimits limits;
  limits.max_steps = 1;
  TraceLog log(limits);

  const auto bad = log.record_step(0x1000, 1, {}, {{0x2000, {0x00}, {0x01, 0x02}}});
  EXPECT_FALSE(bad.has_value());
  EXPECT_EQ(bad.status(), Status::InvalidInput);

  ASSERT_TRUE(log.record_step(0x1000, 1).has_value());
  const auto overflow = log.record_step(0x1004, 1);
  EXPECT_FALSE(overflow.has_value());
  EXPECT_EQ(overflow.status(), Status::ResourceLimit);
}

TEST(TraceLog, RejectsWrappingWritesAndClampsNonEmptySeeks) {
  TraceLog log;
  EXPECT_FALSE(log.seek(0));

  constexpr std::uint64_t kMaxAddr = std::numeric_limits<std::uint64_t>::max();
  const auto wrap = log.record_step(0x1000, 1, {}, {{kMaxAddr, {0x00, 0x00}, {0x01, 0x02}}});
  EXPECT_FALSE(wrap.has_value());
  EXPECT_EQ(wrap.status(), Status::InvalidInput);
  EXPECT_EQ(wrap.diagnostic().code, "trace.mem_write_address_overflow");

  // Empty writes and a single-byte write at UINT64_MAX remain valid.
  ASSERT_TRUE(log.record_step(0x1000, 1, {}, {{kMaxAddr, {}, {}}}).has_value());
  ASSERT_TRUE(log.record_step(0x1004, 1, {}, {{kMaxAddr, {0x00}, {0x7F}}}).has_value());
  const auto mem = log.memory_at(1);
  ASSERT_EQ(mem.size(), 1u);
  EXPECT_EQ(mem.at(kMaxAddr), 0x7Fu);

  EXPECT_TRUE(log.seek(0));
  EXPECT_EQ(log.cursor(), 0u);
  EXPECT_TRUE(log.seek(2));
  EXPECT_EQ(log.cursor(), 1u);
  EXPECT_TRUE(log.seek(999));
  EXPECT_EQ(log.cursor(), 1u);
}

TEST(TraceLog, EnforcesRegDeltaWriteCountAndWriteByteLimits) {
  {
    TraceLimits limits;
    limits.max_reg_deltas_per_step = 0;
    TraceLog log(limits);
    EXPECT_TRUE(log.record_step(0x1000, 1).has_value());
    const auto rejected = log.record_step(0x1004, 1, {{"rax", 1}}, {});
    EXPECT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.status(), Status::ResourceLimit);
    EXPECT_EQ(rejected.diagnostic().code, "trace.reg_delta_limit");
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
  }
  {
    TraceLimits limits;
    limits.max_reg_deltas_per_step = 2;
    TraceLog log(limits);
    ASSERT_TRUE(log.record_step(0x1000, 1, {{"rax", 1}, {"rbx", 2}}, {}).has_value());
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
    const auto rejected = log.record_step(0x1004, 1, {{"rax", 1}, {"rbx", 2}, {"rcx", 3}}, {});
    EXPECT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.diagnostic().code, "trace.reg_delta_limit");
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
  }
  {
    TraceLimits limits;
    limits.max_mem_writes_per_step = 0;
    TraceLog log(limits);
    ASSERT_TRUE(log.record_step(0x1000, 1).has_value());
    const auto rejected = log.record_step(0x1004, 1, {}, {{0x2000, {0x00}, {0x01}}});
    EXPECT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.diagnostic().code, "trace.mem_write_limit");
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
  }
  {
    TraceLimits limits;
    limits.max_mem_writes_per_step = 2;
    TraceLog log(limits);
    ASSERT_TRUE(log.record_step(0x1000, 1, {}, {{0x2000, {0x00}, {0x01}}, {0x2001, {0x00}, {0x02}}})
                    .has_value());
    const auto rejected = log.record_step(
        0x1004, 1, {},
        {{0x2000, {0x00}, {0x01}}, {0x2001, {0x00}, {0x02}}, {0x2002, {0x00}, {0x03}}});
    EXPECT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.diagnostic().code, "trace.mem_write_limit");
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
  }
  {
    TraceLimits limits;
    limits.max_mem_write_bytes = 0;
    TraceLog log(limits);
    ASSERT_TRUE(log.record_step(0x1000, 1, {}, {{0x2000, {}, {}}}).has_value());
    const auto rejected = log.record_step(0x1004, 1, {}, {{0x2000, {0x00}, {0x01}}});
    EXPECT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.diagnostic().code, "trace.mem_write_bytes_limit");
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
  }
  {
    TraceLimits limits;
    limits.max_mem_write_bytes = 2;
    TraceLog log(limits);
    ASSERT_TRUE(log.record_step(0x1000, 1, {}, {{0x2000, {0x00, 0x00}, {0x01, 0x02}}}).has_value());
    const auto rejected =
        log.record_step(0x1004, 1, {}, {{0x2000, {0x00, 0x00, 0x00}, {0x01, 0x02, 0x03}}});
    EXPECT_FALSE(rejected.has_value());
    EXPECT_EQ(rejected.diagnostic().code, "trace.mem_write_bytes_limit");
    EXPECT_EQ(log.size(), 1u);
    EXPECT_EQ(log.cursor(), 0u);
  }
}

}  // namespace
}  // namespace donkey::debug
