#include "donkey/project/bsim_index.h"

#include <gtest/gtest.h>
#include <sqlite3.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <limits>
#include <string>
#include <vector>

namespace donkey {
namespace {

struct ScopedTempFile {
  std::filesystem::path path;
  explicit ScopedTempFile(const char* tag) {
    static std::atomic<std::uint64_t> counter{0};
    const auto stamp = static_cast<unsigned long long>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    path = std::filesystem::temp_directory_path() /
           ("donkey_bsim_" + std::string(tag) + "_" + std::to_string(stamp) + "_" +
            std::to_string(counter.fetch_add(1)) + ".sqlite");
    std::error_code ec;
    std::filesystem::remove(path, ec);
  }
  ~ScopedTempFile() {
    std::error_code ec;
    std::filesystem::remove(path, ec);
  }
};

IrStatement make_stmt(IrOp op, std::uint8_t width = 8, IrCondition cond = IrCondition::None) {
  IrStatement s;
  s.op = op;
  s.width = width;
  s.condition = cond;
  return s;
}

IrFunction make_simple_add(std::uint64_t address, std::string name, const std::string& reg_a,
                           const std::string& reg_b) {
  IrFunction fn;
  fn.address = address;
  fn.name = std::move(name);
  IrParameter p0;
  p0.name = reg_a;
  IrParameter p1;
  p1.name = reg_b;
  fn.parameters.push_back(std::move(p0));
  fn.parameters.push_back(std::move(p1));

  IrBlock b;
  b.address = address;
  b.statements.push_back(make_stmt(IrOp::Add));
  b.statements.push_back(make_stmt(IrOp::Return));
  fn.blocks.push_back(std::move(b));
  return fn;
}

IrFunction make_add_with_store(std::uint64_t address, std::string name) {
  IrFunction fn = make_simple_add(address, std::move(name), "rdi", "rsi");
  fn.blocks[0].statements.insert(fn.blocks[0].statements.begin() + 1, make_stmt(IrOp::Store));
  return fn;
}

TEST(BsimIndex, IngestQueryOverviewAndFilters) {
  auto opened = BsimIndex::open(":memory:");
  ASSERT_TRUE(opened.has_value()) << opened.diagnostic().code;
  BsimIndex index = std::move(opened.value());

  const auto fp_a = fingerprint_ir_function(make_simple_add(0x1000, "add_v1", "rdi", "rsi"));
  const auto fp_b = fingerprint_ir_function(make_simple_add(0x2000, "add_v2", "x0", "x1"));
  const auto fp_c = fingerprint_ir_function(make_add_with_store(0x3000, "add_store"));

  BsimBinaryMeta meta_x64{"libfoo-x64", "aaaa", "x86_64", "libfoo x64", 0};
  BsimBinaryMeta meta_arm{"libfoo-arm64", "bbbb", "aarch64", "libfoo arm64", 0};
  const std::vector<IrFunctionFingerprint> fns_x64{fp_a, fp_c};
  const std::vector<IrFunctionFingerprint> fns_arm{fp_b};

  ASSERT_TRUE(index.ingest_binary(meta_x64, fns_x64).has_value());
  ASSERT_TRUE(index.ingest_binary(meta_arm, fns_arm).has_value());

  auto ov = index.overview();
  ASSERT_TRUE(ov.has_value());
  EXPECT_EQ(ov.value().binary_count, 2u);
  EXPECT_EQ(ov.value().function_count, 3u);
  ASSERT_EQ(ov.value().binaries.size(), 2u);
  EXPECT_EQ(ov.value().binaries[0].binary_id, "libfoo-arm64");
  EXPECT_EQ(ov.value().binaries[1].binary_id, "libfoo-x64");

  BsimQueryOptions opts;
  opts.exclude_binary_id = "libfoo-x64";
  opts.min_score = 0.9;
  auto res = index.query(fp_a, opts);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().code;
  EXPECT_FALSE(res.value().truncated);
  EXPECT_EQ(res.value().scanned_rows, 1u);
  ASSERT_EQ(res.value().matches.size(), 1u);
  EXPECT_EQ(res.value().matches[0].binary_id, "libfoo-arm64");
  EXPECT_EQ(res.value().matches[0].name, "add_v2");
  EXPECT_TRUE(res.value().matches[0].exact_hash_match);
  EXPECT_DOUBLE_EQ(res.value().matches[0].score, 1.0);
  EXPECT_NE(res.value().matches[0].provenance.find("exact-ir-hash"), std::string::npos);

  BsimQueryOptions arch_opts;
  arch_opts.arch_filter = "x86_64";
  arch_opts.min_score = 0.4;
  auto arch_res = index.query(fp_a, arch_opts);
  ASSERT_TRUE(arch_res.has_value());
  ASSERT_EQ(arch_res.value().matches.size(), 2u);
  EXPECT_EQ(arch_res.value().matches[0].name, "add_v1");
  EXPECT_EQ(arch_res.value().matches[1].name, "add_store");
  EXPECT_FALSE(arch_res.value().matches[1].exact_hash_match);

  BsimQueryOptions zero_opts;
  zero_opts.max_results = 0;
  auto zero_res = index.query(fp_a, zero_opts);
  ASSERT_TRUE(zero_res.has_value());
  EXPECT_TRUE(zero_res.value().matches.empty());

  auto removed = index.remove_binary("libfoo-arm64");
  ASSERT_TRUE(removed.has_value());
  EXPECT_TRUE(removed.value());
  auto removed_again = index.remove_binary("libfoo-arm64");
  ASSERT_TRUE(removed_again.has_value());
  EXPECT_FALSE(removed_again.value());
  auto ov2 = index.overview();
  ASSERT_TRUE(ov2.has_value());
  EXPECT_EQ(ov2.value().binary_count, 1u);
  EXPECT_EQ(ov2.value().function_count, 2u);
}

TEST(BsimIndex, PersistsToFileAndRejectsNewerSchema) {
  ScopedTempFile scoped("persist");
  const auto& temp_path = scoped.path;

  IrFunctionFingerprint fp =
      fingerprint_ir_function(make_simple_add(0x8000000000001000ULL, "hi_addr", "rdi", "rsi"));
  fp.exact_hash = 0xFEDCBA9876543210ULL;

  {
    auto opened = BsimIndex::open(temp_path.string());
    ASSERT_TRUE(opened.has_value()) << opened.diagnostic().code;
    BsimBinaryMeta meta{"bin1", "deadbeef", "x86_64", "sample", 0};
    ASSERT_TRUE(opened.value().ingest_binary(meta, std::span(&fp, 1)).has_value());
  }

  {
    auto reopened = BsimIndex::open(temp_path.string());
    ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().code;
    auto res = reopened.value().query(fp);
    ASSERT_TRUE(res.has_value());
    ASSERT_EQ(res.value().matches.size(), 1u);
    EXPECT_EQ(res.value().matches[0].entry, 0x8000000000001000ULL);
    EXPECT_TRUE(res.value().matches[0].exact_hash_match);
  }

  sqlite3* raw = nullptr;
  ASSERT_EQ(sqlite3_open(temp_path.string().c_str(), &raw), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw, "PRAGMA user_version = 99;", nullptr, nullptr, nullptr), SQLITE_OK);
  sqlite3_close(raw);

  auto refused = BsimIndex::open(temp_path.string());
  EXPECT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "bsim.unsupported_schema");

  std::filesystem::remove(temp_path);
}

TEST(BsimIndex, ReingestReplacesAtomicallyAndRollsBackOnError) {
  BsimLimits limits;
  limits.max_functions_per_binary = 2;
  limits.max_name_bytes = 16;

  auto opened = BsimIndex::open(":memory:", limits);
  ASSERT_TRUE(opened.has_value());
  BsimIndex index = std::move(opened.value());

  const auto fp1 = fingerprint_ir_function(make_simple_add(0x100, "fn_one", "rdi", "rsi"));
  BsimBinaryMeta meta{"b1", "1111", "x86_64", "v1", 0};
  ASSERT_TRUE(index.ingest_binary(meta, std::span(&fp1, 1)).has_value());

  // Failed re-ingest (name exceeds max_name_bytes) leaves original row intact.
  IrFunctionFingerprint bad_name = fp1;
  bad_name.name = "this_name_is_far_too_long";
  auto bad_res = index.ingest_binary(meta, std::span(&bad_name, 1));
  EXPECT_FALSE(bad_res.has_value());
  EXPECT_EQ(bad_res.diagnostic().code, "bsim.invalid_name");

  // Duplicate entry rolls back transaction cleanly, preserving prior data.
  const std::vector<IrFunctionFingerprint> dup{fp1, fp1};
  auto dup_res = index.ingest_binary(meta, dup);
  EXPECT_FALSE(dup_res.has_value());
  EXPECT_EQ(dup_res.diagnostic().code, "bsim.duplicate_entry");

  auto ov = index.overview();
  ASSERT_TRUE(ov.has_value());
  EXPECT_EQ(ov.value().function_count, 1u);

  // Valid re-ingest replaces old row with new row.
  const auto fp2 = fingerprint_ir_function(make_simple_add(0x200, "fn_two", "rdi", "rsi"));
  ASSERT_TRUE(index.ingest_binary(meta, std::span(&fp2, 1)).has_value());
  auto q = index.query(fp2);
  ASSERT_TRUE(q.has_value());
  ASSERT_EQ(q.value().matches.size(), 1u);
  EXPECT_EQ(q.value().matches[0].entry, 0x200u);
  EXPECT_EQ(q.value().matches[0].name, "fn_two");
}

TEST(BsimIndex, ValidatesQueryOptionsAndReportsScanTruncation) {
  BsimLimits limits;
  limits.max_scan_rows = 1;
  limits.max_results = 5;
  auto opened = BsimIndex::open(":memory:", limits);
  ASSERT_TRUE(opened.has_value());
  BsimIndex index = std::move(opened.value());

  const auto fp1 = fingerprint_ir_function(make_simple_add(0x100, "f1", "rdi", "rsi"));
  const auto fp2 = fingerprint_ir_function(make_simple_add(0x200, "f2", "rdi", "rsi"));
  const std::vector<IrFunctionFingerprint> both{fp1, fp2};
  ASSERT_TRUE(index.ingest_binary({"b", "", "x86_64", "", 0}, both).has_value());

  BsimQueryOptions bad_score;
  bad_score.min_score = std::numeric_limits<double>::quiet_NaN();
  EXPECT_EQ(index.query(fp1, bad_score).diagnostic().code, "bsim.invalid_min_score");

  BsimQueryOptions too_many;
  too_many.max_results = 6;
  EXPECT_EQ(index.query(fp1, too_many).diagnostic().code, "bsim.limit_exceeded");

  BsimQueryOptions valid_opts;
  valid_opts.max_results = 5;
  auto trunc = index.query(fp1, valid_opts);
  ASSERT_TRUE(trunc.has_value()) << trunc.diagnostic().code;
  EXPECT_TRUE(trunc.value().truncated);
  EXPECT_EQ(trunc.value().scanned_rows, 1u);
}

TEST(BsimIndex, RejectsCorruptHistogramBlob) {
  ScopedTempFile scoped("corrupt");
  const auto& temp_path = scoped.path;

  const auto fp = fingerprint_ir_function(make_simple_add(0x100, "f1", "rdi", "rsi"));
  {
    auto opened = BsimIndex::open(temp_path.string());
    ASSERT_TRUE(opened.has_value());
    ASSERT_TRUE(
        opened.value().ingest_binary({"b", "", "x86_64", "", 0}, std::span(&fp, 1)).has_value());
  }

  sqlite3* raw = nullptr;
  ASSERT_EQ(sqlite3_open(temp_path.string().c_str(), &raw), SQLITE_OK);
  // 3-byte blob is not a multiple of 5.
  ASSERT_EQ(sqlite3_exec(raw, "UPDATE bsim_functions SET op_histogram = X'010203';", nullptr,
                         nullptr, nullptr),
            SQLITE_OK);
  sqlite3_close(raw);

  {
    auto reopened = BsimIndex::open(temp_path.string());
    ASSERT_TRUE(reopened.has_value());
    auto bad = reopened.value().query(fp);
    EXPECT_FALSE(bad.has_value());
    EXPECT_EQ(bad.diagnostic().code, "bsim.corrupt_row");
  }

  // Duplicate bucket entry (bucket 1 repeated twice).
  ASSERT_EQ(sqlite3_open(temp_path.string().c_str(), &raw), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw, "UPDATE bsim_functions SET op_histogram = X'01010000000102000000';",
                         nullptr, nullptr, nullptr),
            SQLITE_OK);
  sqlite3_close(raw);

  {
    auto reopened = BsimIndex::open(temp_path.string());
    ASSERT_TRUE(reopened.has_value());
    auto bad = reopened.value().query(fp);
    EXPECT_FALSE(bad.has_value());
    EXPECT_EQ(bad.diagnostic().code, "bsim.corrupt_row");
  }

  // Zero-count bucket entry.
  ASSERT_EQ(sqlite3_open(temp_path.string().c_str(), &raw), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw, "UPDATE bsim_functions SET op_histogram = X'0100000000';", nullptr,
                         nullptr, nullptr),
            SQLITE_OK);
  sqlite3_close(raw);

  {
    auto reopened = BsimIndex::open(temp_path.string());
    ASSERT_TRUE(reopened.has_value());
    auto bad = reopened.value().query(fp);
    EXPECT_FALSE(bad.has_value());
    EXPECT_EQ(bad.diagnostic().code, "bsim.corrupt_row");
  }

  std::filesystem::remove(temp_path);
}

TEST(BsimIndex, SortsCloselySpacedScoresDeterministically) {
  auto opened = BsimIndex::open(":memory:");
  ASSERT_TRUE(opened.has_value());
  BsimIndex index = std::move(opened.value());

  IrFunctionFingerprint query;
  query.op_histogram[static_cast<std::size_t>(IrOp::Add)] = 1000;
  query.op_histogram[static_cast<std::size_t>(IrOp::Sub)] = 1000;
  query.block_count = 1;
  query.statement_count = 2000;
  query.exact_hash = 1;

  IrFunctionFingerprint c1 = query;
  c1.entry = 0x300;
  c1.exact_hash = 2;
  c1.op_histogram[static_cast<std::size_t>(IrOp::Add)] = 1001;
  c1.statement_count = 2001;

  IrFunctionFingerprint c2 = query;
  c2.entry = 0x200;
  c2.exact_hash = 3;
  c2.op_histogram[static_cast<std::size_t>(IrOp::Add)] = 1002;
  c2.statement_count = 2002;

  IrFunctionFingerprint c3 = query;
  c3.entry = 0x100;
  c3.exact_hash = 4;
  c3.op_histogram[static_cast<std::size_t>(IrOp::Add)] = 1000;
  c3.op_histogram[static_cast<std::size_t>(IrOp::Xor)] = 1;
  c3.statement_count = 2001;

  const std::vector<IrFunctionFingerprint> fns{c1, c2, c3};
  ASSERT_TRUE(index.ingest_binary({"b", "", "x86_64", "", 0}, fns).has_value());
  auto res = index.query(query);
  ASSERT_TRUE(res.has_value());
  ASSERT_EQ(res.value().matches.size(), 3u);
  for (std::size_t i = 1; i < res.value().matches.size(); ++i) {
    EXPECT_GE(res.value().matches[i - 1].score, res.value().matches[i].score);
  }
}

TEST(BsimIndex, ValidatesPathsNonSqliteFilesCorruptSchemaAndCorruptRows) {
  auto empty_path = BsimIndex::open("");
  EXPECT_FALSE(empty_path.has_value());
  EXPECT_EQ(empty_path.diagnostic().code, "bsim.invalid_path");

  ScopedTempFile scoped_garbage("garbage");
  const auto& garbage_path = scoped_garbage.path;
  {
    std::FILE* f = std::fopen(garbage_path.string().c_str(), "wb");
    ASSERT_NE(f, nullptr);
    static constexpr char kGarbage[] = "not a sqlite database file at all!!";
    ASSERT_EQ(std::fwrite(kGarbage, 1, sizeof(kGarbage) - 1, f), sizeof(kGarbage) - 1);
    std::fclose(f);
  }
  auto garbage = BsimIndex::open(garbage_path.string());
  EXPECT_FALSE(garbage.has_value());
  EXPECT_EQ(garbage.diagnostic().code, "bsim.open_failed");
  std::filesystem::remove(garbage_path);

  ScopedTempFile scoped_bad_schema("bad_schema");
  const auto& bad_schema_path = scoped_bad_schema.path;
  {
    sqlite3* raw = nullptr;
    ASSERT_EQ(sqlite3_open(bad_schema_path.string().c_str(), &raw), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(
                  raw, "CREATE TABLE bsim_binaries (id TEXT PRIMARY KEY); PRAGMA user_version = 1;",
                  nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(raw);
  }
  auto bad_schema = BsimIndex::open(bad_schema_path.string());
  EXPECT_FALSE(bad_schema.has_value());
  EXPECT_EQ(bad_schema.diagnostic().code, "bsim.corrupt_schema");
  std::filesystem::remove(bad_schema_path);

  ScopedTempFile scoped_corrupt_rows("bad_rows");
  const auto& corrupt_rows_path = scoped_corrupt_rows.path;
  const auto fp = fingerprint_ir_function(make_simple_add(0x100, "f1", "rdi", "rsi"));
  {
    auto opened = BsimIndex::open(corrupt_rows_path.string());
    ASSERT_TRUE(opened.has_value());
    ASSERT_TRUE(
        opened.value().ingest_binary({"b", "", "x86_64", "", 0}, std::span(&fp, 1)).has_value());
  }
  {
    sqlite3* raw = nullptr;
    ASSERT_EQ(sqlite3_open(corrupt_rows_path.string().c_str(), &raw), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(raw,
                           "UPDATE bsim_binaries SET function_count = -5;"
                           "UPDATE bsim_functions SET op_histogram = 'not-a-blob';",
                           nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(raw);
  }
  {
    auto reopened = BsimIndex::open(corrupt_rows_path.string());
    ASSERT_TRUE(reopened.has_value());
    auto ov = reopened.value().overview();
    EXPECT_FALSE(ov.has_value());
    EXPECT_EQ(ov.diagnostic().code, "bsim.corrupt_row");
    auto q = reopened.value().query(fp);
    EXPECT_FALSE(q.has_value());
    EXPECT_EQ(q.diagnostic().code, "bsim.corrupt_row");
  }
  std::filesystem::remove(corrupt_rows_path);

  // Reject v1 schema lacking ON DELETE CASCADE on bsim_functions.binary_id.
  ScopedTempFile scoped_no_cascade("no_cascade");
  {
    sqlite3* raw = nullptr;
    ASSERT_EQ(sqlite3_open(scoped_no_cascade.path.string().c_str(), &raw), SQLITE_OK);
    static constexpr const char* kNoCascadeSql =
        "CREATE TABLE bsim_binaries (id TEXT PRIMARY KEY, sha256 TEXT NOT NULL,"
        " arch TEXT NOT NULL, label TEXT NOT NULL, function_count INTEGER NOT NULL);"
        "CREATE TABLE bsim_functions (binary_id TEXT NOT NULL REFERENCES bsim_binaries(id),"
        " entry INTEGER NOT NULL, name TEXT NOT NULL, block_count INTEGER NOT NULL,"
        " statement_count INTEGER NOT NULL, call_count INTEGER NOT NULL,"
        " branch_count INTEGER NOT NULL, cond_branch_count INTEGER NOT NULL,"
        " switch_count INTEGER NOT NULL, load_count INTEGER NOT NULL,"
        " store_count INTEGER NOT NULL, return_count INTEGER NOT NULL,"
        " parameter_count INTEGER NOT NULL, exact_hash INTEGER NOT NULL,"
        " op_histogram BLOB NOT NULL, PRIMARY KEY (binary_id, entry));"
        "PRAGMA user_version = 1;";
    ASSERT_EQ(sqlite3_exec(raw, kNoCascadeSql, nullptr, nullptr, nullptr), SQLITE_OK);
    sqlite3_close(raw);
  }
  auto no_cascade = BsimIndex::open(scoped_no_cascade.path.string());
  EXPECT_FALSE(no_cascade.has_value());
  EXPECT_EQ(no_cascade.diagnostic().code, "bsim.corrupt_schema");

  // Enforce configured name cap on query() reads after reopening with a smaller limit.
  ScopedTempFile scoped_cap("name_cap");
  {
    auto opened = BsimIndex::open(scoped_cap.path.string());
    ASSERT_TRUE(opened.has_value());
    IrFunctionFingerprint long_fp = fp;
    long_fp.name = std::string(17, 'x');
    ASSERT_TRUE(opened.value()
                    .ingest_binary({"b", "", "x86_64", "", 0}, std::span(&long_fp, 1))
                    .has_value());
  }
  {
    BsimLimits tight;
    tight.max_name_bytes = 16;
    auto reopened = BsimIndex::open(scoped_cap.path.string(), tight);
    ASSERT_TRUE(reopened.has_value());
    auto q = reopened.value().query(fp);
    EXPECT_FALSE(q.has_value());
    EXPECT_EQ(q.diagnostic().code, "bsim.corrupt_row");
  }
}

}  // namespace
}  // namespace donkey
