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

TEST(TraceLog, FindsMemoryAndRegisterWritesForwardAndBackward) {
  TraceLog empty;
  EXPECT_FALSE(empty.find_next_memory_write(0x2000).has_value());
  EXPECT_FALSE(empty.find_prev_memory_write(0x2000, 0).has_value());
  EXPECT_FALSE(empty.find_next_register_write("rax").has_value());
  EXPECT_FALSE(empty.find_prev_register_write("rax", 0).has_value());

  constexpr std::uint64_t kMaxAddr = std::numeric_limits<std::uint64_t>::max();
  TraceLog log;
  ASSERT_TRUE(log.record_step(0x1000, 1, {{"rax", 10}}, {{0x2000, {0, 0, 0, 0}, {1, 2, 3, 4}}})
                  .has_value());
  ASSERT_TRUE(log.record_step(0x1004, 1, {{"rbx", 20}}, {{kMaxAddr, {0}, {0xff}}}).has_value());
  ASSERT_TRUE(log.record_step(0x1008, 1, {{"rax", 30}}, {{0x2002, {3}, {9}}}).has_value());
  ASSERT_TRUE(log.record_step(0x100c, 1, {}, {{0x3000, {}, {}}}).has_value());

  // Multi-byte write hit at middle byte.
  EXPECT_EQ(log.find_next_memory_write(0x2002, 0), 0u);
  EXPECT_EQ(log.find_next_memory_write(0x2002, 1), 2u);
  EXPECT_EQ(log.find_next_memory_write(0x2002, 3), std::nullopt);
  EXPECT_EQ(log.find_prev_memory_write(0x2002, 999), 2u);
  EXPECT_EQ(log.find_prev_memory_write(0x2002, 1), 0u);
  EXPECT_EQ(log.find_next_memory_write(0x2001, 0), 0u);
  EXPECT_EQ(log.find_next_memory_write(0x2004, 0), std::nullopt);
  EXPECT_EQ(log.find_next_memory_write(kMaxAddr, 0), 1u);
  EXPECT_EQ(log.find_prev_memory_write(kMaxAddr, 3), 1u);
  // Empty write does not match its address.
  EXPECT_EQ(log.find_next_memory_write(0x3000, 0), std::nullopt);

  EXPECT_EQ(log.find_next_register_write("rax", 0), 0u);
  EXPECT_EQ(log.find_next_register_write("rax", 1), 2u);
  EXPECT_EQ(log.find_next_register_write("rax", 3), std::nullopt);
  EXPECT_EQ(log.find_prev_register_write("rax", 999), 2u);
  EXPECT_EQ(log.find_prev_register_write("rax", 1), 0u);
  EXPECT_EQ(log.find_next_register_write("rcx", 0), std::nullopt);
  EXPECT_EQ(log.find_prev_register_write("rcx", 3), std::nullopt);
}

TEST(TraceLog, DiffDetectsIdenticalAndAllDivergenceKinds) {
  TraceLog a;
  TraceLog b;
  ASSERT_TRUE(a.record_step(0x1000, 1, {{"rax", 1}}, {{0x2000, {0}, {1}}}).has_value());
  ASSERT_TRUE(a.record_step(0x1004, 1, {{"rbx", 2}}, {}).has_value());
  ASSERT_TRUE(b.record_step(0x1000, 1, {{"rax", 1}}, {{0x2000, {0}, {1}}}).has_value());
  ASSERT_TRUE(b.record_step(0x1004, 1, {{"rbx", 2}}, {}).has_value());

  const TraceDiff same = diff_traces(a, b);
  EXPECT_TRUE(same.identical);
  EXPECT_EQ(same.common_prefix_steps, 2u);
  EXPECT_FALSE(same.first_divergence_step.has_value());
  EXPECT_EQ(same.divergence_kind, TraceDivergenceKind::None);
  EXPECT_TRUE(same.pcs_only_in_a.empty());
  EXPECT_TRUE(same.pcs_only_in_b.empty());
  EXPECT_EQ(same.pcs_in_both, (std::vector<std::uint64_t>{0x1000, 0x1004}));

  {
    TraceLog pc_diff;
    ASSERT_TRUE(pc_diff.record_step(0x1000, 1, {{"rax", 1}}, {{0x2000, {0}, {1}}}).has_value());
    ASSERT_TRUE(pc_diff.record_step(0x2008, 1, {{"rbx", 2}}, {}).has_value());
    const TraceDiff d = diff_traces(a, pc_diff);
    EXPECT_FALSE(d.identical);
    EXPECT_EQ(d.common_prefix_steps, 1u);
    EXPECT_EQ(d.first_divergence_step, 1u);
    EXPECT_EQ(d.divergence_kind, TraceDivergenceKind::PcMismatch);
    EXPECT_EQ(d.pc_a, 0x1004u);
    EXPECT_EQ(d.pc_b, 0x2008u);
    EXPECT_EQ(d.pcs_only_in_a, (std::vector<std::uint64_t>{0x1004}));
    EXPECT_EQ(d.pcs_only_in_b, (std::vector<std::uint64_t>{0x2008}));
    EXPECT_EQ(d.pcs_in_both, (std::vector<std::uint64_t>{0x1000}));
  }
  {
    TraceLog tid_diff;
    ASSERT_TRUE(tid_diff.record_step(0x1000, 1, {{"rax", 1}}, {{0x2000, {0}, {1}}}).has_value());
    ASSERT_TRUE(tid_diff.record_step(0x1004, 2, {{"rbx", 2}}, {}).has_value());
    const TraceDiff d = diff_traces(a, tid_diff);
    EXPECT_FALSE(d.identical);
    EXPECT_EQ(d.divergence_kind, TraceDivergenceKind::ThreadMismatch);
    EXPECT_EQ(d.first_divergence_step, 1u);
  }
  {
    TraceLog reg_diff;
    ASSERT_TRUE(reg_diff.record_step(0x1000, 1, {{"rax", 1}}, {{0x2000, {0}, {1}}}).has_value());
    ASSERT_TRUE(reg_diff.record_step(0x1004, 1, {{"rbx", 99}}, {}).has_value());
    const TraceDiff d = diff_traces(a, reg_diff);
    EXPECT_FALSE(d.identical);
    EXPECT_EQ(d.divergence_kind, TraceDivergenceKind::RegisterMismatch);
    EXPECT_EQ(d.first_divergence_step, 1u);
  }
  {
    TraceLog mem_diff;
    ASSERT_TRUE(mem_diff.record_step(0x1000, 1, {{"rax", 1}}, {{0x2000, {0}, {2}}}).has_value());
    ASSERT_TRUE(mem_diff.record_step(0x1004, 1, {{"rbx", 2}}, {}).has_value());
    const TraceDiff d = diff_traces(a, mem_diff);
    EXPECT_FALSE(d.identical);
    EXPECT_EQ(d.divergence_kind, TraceDivergenceKind::MemoryWriteMismatch);
    EXPECT_EQ(d.first_divergence_step, 0u);
  }
  {
    TraceLog len_diff = a;
    ASSERT_TRUE(len_diff.record_step(0x1008, 1).has_value());
    const TraceDiff d = diff_traces(a, len_diff);
    EXPECT_FALSE(d.identical);
    EXPECT_EQ(d.common_prefix_steps, 2u);
    EXPECT_EQ(d.first_divergence_step, 2u);
    EXPECT_EQ(d.divergence_kind, TraceDivergenceKind::LengthMismatch);
    EXPECT_FALSE(d.pc_a.has_value());
    EXPECT_EQ(d.pc_b, 0x1008u);
    EXPECT_EQ(d.pcs_only_in_b, (std::vector<std::uint64_t>{0x1008}));
  }
}

TEST(TraceLog, JsonRoundTripPreservesStateAndEnforcesBounds) {
  TraceLog orig;
  ASSERT_TRUE(orig.record_step(0x1000, 7, {{"rax", 0xdeadbeefULL}, {"rsp", 0x7fff0000ULL}},
                               {{0x2000, {0x00, 0x11}, {0xaa, 0xbb}}})
                  .has_value());
  ASSERT_TRUE(orig.record_step(0x1004, 7, {{"rax", 0x0ULL}}, {}).has_value());
  const std::string json = serialize_trace_json(orig);

  auto round = parse_trace_json(json);
  ASSERT_TRUE(round.has_value()) << round.diagnostic().message;
  const TraceLog& restored = round.value();
  EXPECT_EQ(restored.size(), 2u);
  EXPECT_EQ(restored.cursor(), 0u);
  EXPECT_TRUE(diff_traces(orig, restored).identical);
  EXPECT_EQ(restored.registers_at(1).at("rax"), 0x0ULL);
  EXPECT_EQ(restored.registers_at(0).at("rax"), 0xdeadbeefULL);
  EXPECT_EQ(restored.memory_at(1).at(0x2001), 0xbbu);

  // Empty trace round-trip.
  TraceLog empty;
  auto empty_round = parse_trace_json(serialize_trace_json(empty));
  ASSERT_TRUE(empty_round.has_value());
  EXPECT_TRUE(empty_round.value().empty());
  EXPECT_EQ(empty_round.value().cursor(), 0u);

  // Unsupported format.
  auto bad_fmt = parse_trace_json(R"({"format":"other.v1","steps":[]})");
  ASSERT_FALSE(bad_fmt.has_value());
  EXPECT_EQ(bad_fmt.status(), Status::Unsupported);
  EXPECT_EQ(bad_fmt.diagnostic().code, "trace.unsupported_format");

  // Missing format.
  auto missing_fmt = parse_trace_json(R"({"steps":[]})");
  ASSERT_FALSE(missing_fmt.has_value());
  EXPECT_EQ(missing_fmt.status(), Status::Unsupported);

  // Non-sequential index.
  auto bad_idx = parse_trace_json(
      R"({"format":"donkey.trace.v1","steps":[{"index":1,"pc":"0x1000","thread_id":0,"reg_deltas":[],"mem_writes":[]}]})");
  ASSERT_FALSE(bad_idx.has_value());
  EXPECT_EQ(bad_idx.diagnostic().code, "trace.malformed");

  // Bad 0x hex (uppercase / leading zero).
  auto bad_hex = parse_trace_json(
      R"({"format":"donkey.trace.v1","steps":[{"index":0,"pc":"0x0100","thread_id":0,"reg_deltas":[],"mem_writes":[]}]})");
  ASSERT_FALSE(bad_hex.has_value());
  EXPECT_EQ(bad_hex.diagnostic().code, "trace.malformed");

  // Odd-length hex byte string.
  auto odd_hex = parse_trace_json(
      R"({"format":"donkey.trace.v1","steps":[{"index":0,"pc":"0x1000","thread_id":0,"reg_deltas":[],"mem_writes":[{"address":"0x2000","old":"a","new":"b"}]}]})");
  ASSERT_FALSE(odd_hex.has_value());
  EXPECT_EQ(odd_hex.diagnostic().code, "trace.malformed");

  // Mismatched old/new lengths.
  auto mismatch = parse_trace_json(
      R"({"format":"donkey.trace.v1","steps":[{"index":0,"pc":"0x1000","thread_id":0,"reg_deltas":[],"mem_writes":[{"address":"0x2000","old":"00","new":"0102"}]}]})");
  ASSERT_FALSE(mismatch.has_value());
  EXPECT_EQ(mismatch.diagnostic().code, "trace.mem_write_size_mismatch");

  // Wrapping address at UINT64_MAX.
  auto wrap = parse_trace_json(
      R"({"format":"donkey.trace.v1","steps":[{"index":0,"pc":"0x1000","thread_id":0,"reg_deltas":[],"mem_writes":[{"address":"0xffffffffffffffff","old":"0000","new":"0102"}]}]})");
  ASSERT_FALSE(wrap.has_value());
  EXPECT_EQ(wrap.diagnostic().code, "trace.mem_write_address_overflow");

  // TraceLimits enforced.
  TraceLimits step_lim;
  step_lim.max_steps = 1;
  auto over_steps = parse_trace_json(json, step_lim);
  ASSERT_FALSE(over_steps.has_value());
  EXPECT_EQ(over_steps.status(), Status::ResourceLimit);
  EXPECT_EQ(over_steps.diagnostic().code, "trace.step_limit");

  TraceLimits byte_lim;
  byte_lim.max_mem_write_bytes = 1;
  auto over_bytes = parse_trace_json(json, byte_lim);
  ASSERT_FALSE(over_bytes.has_value());
  EXPECT_EQ(over_bytes.status(), Status::ResourceLimit);
  EXPECT_EQ(over_bytes.diagnostic().code, "trace.mem_write_bytes_limit");
}

TEST(TraceLog, RejectsInvalidRegisterNamesAndRoundTripsValidUtf8) {
  TraceLog log;
  const std::string bad_names[] = {
      "",
      std::string("a\0b", 3),
      std::string("\xff", 1),
      std::string("\xc0\xaf", 2),
      std::string("\xed\xa0\x80", 3),
      std::string("\xe2\x82", 2),
      std::string("\xf4\x90\x80\x80", 4),
  };
  for (const std::string& bad : bad_names) {
    const auto res = log.record_step(0x1000, 1, {{bad, 1}}, {});
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.status(), Status::InvalidInput);
    EXPECT_EQ(res.diagnostic().code, "trace.invalid_reg_name");
  }
  EXPECT_TRUE(log.empty());

  const std::string utf8_2 = "r_\xc3\xa9";
  const std::string utf8_4 = "r_\xf0\x9f\x94\xa5";
  ASSERT_TRUE(
      log.record_step(0x1000, 1, {{utf8_2, 0x1234ULL}, {utf8_4, 0x5678ULL}}, {}).has_value());
  const std::string json = serialize_trace_json(log);
  auto round = parse_trace_json(json);
  ASSERT_TRUE(round.has_value()) << round.diagnostic().message;
  EXPECT_TRUE(diff_traces(log, round.value()).identical);
  EXPECT_EQ(round.value().registers_at(0).at(utf8_2), 0x1234ULL);
  EXPECT_EQ(round.value().registers_at(0).at(utf8_4), 0x5678ULL);
  EXPECT_EQ(round.value().find_next_register_write(utf8_4, 0), 0u);
}

TEST(TraceReplayRegisters, BelongToTheThreadOfTheCurrentStep) {
  TraceLog log;
  ASSERT_TRUE(log.record_step(0x1000, 1, {{"rax", 1}}, {}).has_value());
  ASSERT_TRUE(log.record_step(0x2000, 2, {{"rax", 9}}, {}).has_value());
  ASSERT_TRUE(log.record_step(0x1004, 1, {{"rbx", 2}}, {}).has_value());
  EXPECT_EQ(log.registers_at(2).at("rax"), 1U);
  EXPECT_EQ(log.registers_at(2).at("rbx"), 2U);
  EXPECT_EQ(log.registers_at(1).at("rax"), 9U);
}

TEST(TraceTenet, FoldsTheCaseOfRegisterNames) {
  auto parsed = parse_tenet_trace("rip=1000,rax=1\nRIP=1004,RAX=2\n");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const auto registers = parsed.value().registers_at(1);
  EXPECT_EQ(registers.size(), 2U);
  EXPECT_EQ(registers.at("rip"), 0x1004U);
  EXPECT_EQ(registers.at("rax"), 2U);
}

TEST(TraceReplayRegisters, Reports32BitRegisterWidths) {
  auto parsed = parse_tenet_trace("eip=1000,eax=1,rax=2\n");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  TraceReplayAdapter adapter(std::move(parsed.value()));
  auto regs = adapter.read_registers();
  ASSERT_TRUE(regs.has_value());
  for (const RegisterValue& r : regs.value()) {
    if (r.name == "eip" || r.name == "eax") {
      EXPECT_EQ(r.size, 4U) << r.name;
    } else if (r.name == "rax") {
      EXPECT_EQ(r.size, 8U);
    }
  }
}

TEST(TraceTenet, ParsesDeltasCommentsAndShadowMemoryAndRejectsBadInputs) {
  const std::string_view input =
      "# Tenet sample trace\r\n"
      "\n"
      "rip=0x401000,rax=1,mr=0x2000:aabb,mw=0x3000:1122\n"
      "rbx=0xbeef,mw=0x3001:99\r\n"
      "RIP=401008,mw=0x3000:ff\n";
  const std::map<std::uint64_t, std::uint8_t> initial = {{0x3000, 0xaa}, {0x3001, 0xbb}};
  auto parsed = parse_tenet_trace(input, TraceLimits{}, initial);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const TraceLog& log = parsed.value();
  ASSERT_EQ(log.size(), 3u);
  EXPECT_EQ(log.cursor(), 0u);
  EXPECT_EQ(log.at(0)->pc, 0x401000u);
  EXPECT_EQ(log.at(1)->pc, 0x401000u);  // inherited PC
  EXPECT_EQ(log.at(2)->pc, 0x401008u);

  // Check tracked old_bytes from initial memory and prior writes.
  ASSERT_EQ(log.at(0)->mem_writes.size(), 1u);
  EXPECT_EQ(log.at(0)->mem_writes[0].old_bytes, (std::vector<std::uint8_t>{0xaa, 0xbb}));
  EXPECT_EQ(log.at(0)->mem_writes[0].new_bytes, (std::vector<std::uint8_t>{0x11, 0x22}));
  ASSERT_EQ(log.at(1)->mem_writes.size(), 1u);
  EXPECT_EQ(log.at(1)->mem_writes[0].old_bytes, (std::vector<std::uint8_t>{0x22}));
  EXPECT_EQ(log.at(1)->mem_writes[0].new_bytes, (std::vector<std::uint8_t>{0x99}));
  ASSERT_EQ(log.at(2)->mem_writes.size(), 1u);
  EXPECT_EQ(log.at(2)->mem_writes[0].old_bytes, (std::vector<std::uint8_t>{0x11}));
  EXPECT_EQ(log.at(2)->mem_writes[0].new_bytes, (std::vector<std::uint8_t>{0xff}));

  // First step missing PC is rejected.
  auto no_pc = parse_tenet_trace("rax=0x1\n");
  ASSERT_FALSE(no_pc.has_value());
  EXPECT_EQ(no_pc.diagnostic().code, "trace.invalid_tenet");

  // Wrapping mr= is rejected even though mr= is not stored.
  auto wrap_mr = parse_tenet_trace("rip=0x1000,mr=0xffffffffffffffff:0102\n");
  ASSERT_FALSE(wrap_mr.has_value());
  EXPECT_EQ(wrap_mr.diagnostic().code, "trace.mem_write_address_overflow");

  // Odd hex, empty memory bytes, malformed token, control/space in register name, and limits.
  EXPECT_FALSE(parse_tenet_trace("rip=0x1000,mw=0x2000:a\n").has_value());
  EXPECT_FALSE(parse_tenet_trace("rip=0x1000,mw=0x2000:\n").has_value());
  EXPECT_FALSE(parse_tenet_trace("rip=0x1000,not_kv\n").has_value());
  auto bad_space = parse_tenet_trace("rip=0x1000,r ax=1\n");
  ASSERT_FALSE(bad_space.has_value());
  EXPECT_EQ(bad_space.diagnostic().code, "trace.invalid_reg_name");
  auto bad_ctrl = parse_tenet_trace("rip=0x1000,r\x01x=1\n");
  ASSERT_FALSE(bad_ctrl.has_value());
  EXPECT_EQ(bad_ctrl.diagnostic().code, "trace.invalid_reg_name");

  TraceLimits lim;
  lim.max_tenet_bytes = 5;
  auto too_big = parse_tenet_trace("rip=0x1000\n", lim);
  ASSERT_FALSE(too_big.has_value());
  EXPECT_EQ(too_big.diagnostic().code, "trace.too_large");

  TraceLimits line_lim;
  line_lim.max_tenet_line_bytes = 8;
  auto long_line = parse_tenet_trace("rip=0x1000\n", line_lim);
  ASSERT_FALSE(long_line.has_value());
  EXPECT_EQ(long_line.diagnostic().code, "trace.line_too_long");
}

TEST(TraceReplayAdapter, StepsForwardBackwardReverseContinuesAndProtectsState) {
  TraceLog log;
  ASSERT_TRUE(log.record_step(0x1000, 3, {{"rax", 1}}, {{0x2000, {0x10}, {0x20}}}).has_value());
  ASSERT_TRUE(log.record_step(0x1004, 3, {{"rax", 2}}, {{0x2000, {0x20}, {0x30}}}).has_value());
  ASSERT_TRUE(log.record_step(0x1008, 3, {{"rbx", 9}}, {}).has_value());
  ASSERT_TRUE(log.record_step(0x1004, 3, {{"rax", 4}}, {{0x2000, {0x30}, {0x40}}}).has_value());

  TraceReplayAdapter adapter(log, {{0x2001, 0x77}}, AddressTranslator{0x1000, 0x4000, 0x100});
  EXPECT_EQ(adapter.state(), SessionState::Stopped);
  EXPECT_FALSE(adapter.capabilities().can_write_memory);
  EXPECT_FALSE(adapter.capabilities().can_launch);
  EXPECT_EQ(adapter.cursor(), 0u);
  EXPECT_FALSE(adapter.step_backward().has_value());
  EXPECT_EQ(adapter.launch(LaunchConfig{}).status(), Status::Unsupported);
  EXPECT_EQ(adapter.attach(1).status(), Status::Unsupported);
  EXPECT_EQ(adapter.write_register("rax", 0).status(), Status::Unsupported);
  EXPECT_EQ(adapter.step_out().status(), Status::Unsupported);

  const std::byte one[1] = {std::byte{0xaa}};
  EXPECT_EQ(adapter.write_memory(0x2000, one).status(), Status::Unsupported);

  // Read recorded bytes at step 0; unrecorded byte refuses cleanly.
  auto mem0 = adapter.read_memory(0x2000, 2);
  ASSERT_TRUE(mem0.has_value());
  EXPECT_EQ(mem0.value()[0], std::byte{0x20});
  EXPECT_EQ(mem0.value()[1], std::byte{0x77});
  auto missing = adapter.read_memory(0x2000, 3);
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "trace.memory_unrecorded");

  // Forward stepping and breakpoint continue.
  auto bp = adapter.set_breakpoint(0x1004);
  ASSERT_TRUE(bp.has_value());
  auto hit1 = adapter.resume();
  ASSERT_TRUE(hit1.has_value());
  EXPECT_EQ(adapter.cursor(), 1u);
  EXPECT_EQ(adapter.poll_events().value().reason, StopReason::Breakpoint);
  EXPECT_EQ(adapter.read_memory(0x2000, 1).value()[0], std::byte{0x30});

  ASSERT_TRUE(adapter.resume().has_value());
  EXPECT_EQ(adapter.cursor(), 3u);
  EXPECT_EQ(adapter.read_memory(0x2000, 1).value()[0], std::byte{0x40});
  EXPECT_EQ(adapter.call_stack().value()[0].static_address, 0x4004u);

  // Resume past end lands at final step with Exited reason while remaining scrubbable.
  ASSERT_TRUE(adapter.resume().has_value());
  EXPECT_EQ(adapter.cursor(), 3u);
  EXPECT_EQ(adapter.poll_events().value().reason, StopReason::Exited);
  EXPECT_EQ(adapter.state(), SessionState::Stopped);

  // Reverse continue hits step 1 breakpoint, then stops at step 0.
  auto rev1 = adapter.reverse_continue();
  ASSERT_TRUE(rev1.has_value());
  EXPECT_TRUE(rev1.value());
  EXPECT_EQ(adapter.cursor(), 1u);
  EXPECT_EQ(adapter.poll_events().value().reason, StopReason::Breakpoint);

  auto rev0 = adapter.reverse_continue();
  ASSERT_TRUE(rev0.has_value());
  EXPECT_FALSE(rev0.value());
  EXPECT_EQ(adapter.cursor(), 0u);
  EXPECT_EQ(adapter.poll_events().value().reason, StopReason::Entrypoint);

  // Jump, remove breakpoint, and read registers.
  ASSERT_TRUE(adapter.jump_to(2).has_value());
  EXPECT_EQ(adapter.cursor(), 2u);
  const auto regs = adapter.read_registers().value();
  ASSERT_EQ(regs.size(), 2u);
  EXPECT_EQ(regs[0].name, "rax");
  EXPECT_EQ(regs[0].value, 2u);
  EXPECT_EQ(regs[1].name, "rbx");
  EXPECT_EQ(regs[1].value, 9u);

  ASSERT_TRUE(adapter.remove_breakpoint(bp.value().id).has_value());
  EXPECT_FALSE(adapter.remove_breakpoint(bp.value().id).has_value());

  // Forward single-step reaches step 3 then refuses past end; backward returns to step 2.
  ASSERT_TRUE(adapter.step_into().has_value());
  EXPECT_EQ(adapter.cursor(), 3u);
  EXPECT_EQ(adapter.step_into().diagnostic().code, "trace.end_of_trace");
  ASSERT_TRUE(adapter.step_backward().has_value());
  EXPECT_EQ(adapter.cursor(), 2u);
  ASSERT_TRUE(adapter.jump_to(999).has_value());
  EXPECT_EQ(adapter.cursor(), 3u);
}

}  // namespace
}  // namespace donkey::debug
