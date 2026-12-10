// G16-T2: the analysis cache shared by the serve and desktop sessions. The incremental
// contract itself (incremental == full, field for field, plus the guards) is carried by
// Incremental.*; these tests prove the cache wiring: which path runs when, that an
// invalidation keeps the baseline across repeated edits, that reset forces a full run, and
// that a doubtful baseline falls back instead of guessing.

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/analysis_cache.h"
#include "donkey/binary/image.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

// A compact equality check for the cache wiring: the full field-for-field contract lives in
// Incremental.*, so this pins the load-bearing shape (status, diagnostics, and the address
// skeletons of every collected list).
void expect_same_analysis(const donkey::AnalysisResult& left, const donkey::AnalysisResult& right) {
  EXPECT_EQ(left.architecture, right.architecture);
  EXPECT_EQ(left.partial, right.partial);
  ASSERT_EQ(left.diagnostics.size(), right.diagnostics.size());
  for (std::size_t i = 0; i < left.diagnostics.size(); ++i) {
    EXPECT_EQ(left.diagnostics[i].code, right.diagnostics[i].code);
  }
  ASSERT_EQ(left.instructions.size(), right.instructions.size());
  for (std::size_t i = 0; i < left.instructions.size(); ++i) {
    EXPECT_EQ(left.instructions[i].address, right.instructions[i].address);
    EXPECT_EQ(left.instructions[i].mnemonic, right.instructions[i].mnemonic);
  }
  ASSERT_EQ(left.functions.size(), right.functions.size());
  for (std::size_t i = 0; i < left.functions.size(); ++i) {
    EXPECT_EQ(left.functions[i].address, right.functions[i].address);
    EXPECT_EQ(left.functions[i].name, right.functions[i].name);
  }
  EXPECT_EQ(left.cfg.blocks.size(), right.cfg.blocks.size());
  EXPECT_EQ(left.cfg.edges.size(), right.cfg.edges.size());
  EXPECT_EQ(left.cfg.jump_tables.size(), right.cfg.jump_tables.size());
  EXPECT_EQ(left.cfg.partial, right.cfg.partial);
  EXPECT_EQ(left.xrefs.size(), right.xrefs.size());
}

struct Subject {
  donkey::BinaryImage image;
  std::vector<std::byte> file;

  explicit Subject(const std::string& name) {
    auto loaded = donkey::load_binary(fixture(name));
    EXPECT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
    image = std::move(loaded.value().image);
    const auto bytes = loaded.value().data.span();
    file.assign(bytes.begin(), bytes.end());
  }
};

donkey::AnalysisResult analyze_or_die(const Subject& subject,
                                      const donkey::AnalysisOptions& options) {
  auto result = donkey::analyze(subject.image, subject.file, options);
  EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
  return std::move(result.value());
}

TEST(AnalysisCache, FirstEnsureRunsFullAnalysis) {
  Subject subject("tiny-elf-x86_64");
  const donkey::AnalysisOptions options;
  donkey::IncrementalAnalysisCache cache;

  EXPECT_FALSE(cache.current());
  EXPECT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  EXPECT_TRUE(cache.current());
  EXPECT_EQ(cache.full_runs, 1u);
  EXPECT_EQ(cache.incremental_runs, 0u);
  expect_same_analysis(analyze_or_die(subject, options), *cache.result);
}

TEST(AnalysisCache, EnsureWhenCurrentIsANoOp) {
  Subject subject("tiny-elf-x86_64");
  const donkey::AnalysisOptions options;
  donkey::IncrementalAnalysisCache cache;
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  EXPECT_EQ(cache.full_runs, 1u);
  EXPECT_EQ(cache.incremental_runs, 0u);
}

TEST(AnalysisCache, InvalidateThenEnsureRunsIncremental) {
  Subject subject("tiny-elf-x86_64");
  const donkey::AnalysisOptions options;
  donkey::IncrementalAnalysisCache cache;
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());

  cache.invalidate();
  EXPECT_FALSE(cache.current());
  ASSERT_TRUE(cache.previous.has_value());
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  EXPECT_EQ(cache.full_runs, 1u);
  EXPECT_EQ(cache.incremental_runs, 1u);
  EXPECT_FALSE(cache.previous.has_value());
  expect_same_analysis(analyze_or_die(subject, options), *cache.result);
}

TEST(AnalysisCache, EditOptionsUseTheRetainedBaseline) {
  Subject subject("tiny-elf-x86_64");
  const donkey::AnalysisOptions options;
  donkey::IncrementalAnalysisCache cache;
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());

  donkey::AnalysisOptions edited = options;
  edited.user_code_starts.push_back(0x40010c);
  cache.invalidate();
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, edited).has_value());
  EXPECT_EQ(cache.incremental_runs, 1u);
  expect_same_analysis(analyze_or_die(subject, edited), *cache.result);
}

TEST(AnalysisCache, RepeatedInvalidationsKeepTheOriginalBaseline) {
  Subject subject("tiny-elf-x86_64");
  const donkey::AnalysisOptions options;
  donkey::IncrementalAnalysisCache cache;
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());

  // Two edits before one read: the second invalidation is a no-op and the baseline stays
  // the result that preceded both edits.
  const donkey::AnalysisResult baseline = *cache.result;
  cache.invalidate();
  cache.invalidate();
  ASSERT_TRUE(cache.previous.has_value());
  EXPECT_EQ(cache.previous->instructions.size(), baseline.instructions.size());
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  EXPECT_EQ(cache.incremental_runs, 1u);
  expect_same_analysis(analyze_or_die(subject, options), *cache.result);
}

TEST(AnalysisCache, ResetForcesAFullRun) {
  Subject subject("tiny-elf-x86_64");
  const donkey::AnalysisOptions options;
  donkey::IncrementalAnalysisCache cache;
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  cache.invalidate();
  cache.reset();
  EXPECT_FALSE(cache.previous.has_value());
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, options).has_value());
  EXPECT_EQ(cache.full_runs, 2u);
  EXPECT_EQ(cache.incremental_runs, 0u);
}

TEST(AnalysisCache, ADoubtfulBaselineFallsBackToFull) {
  Subject subject("tiny-elf-x86_64");
  donkey::AnalysisOptions constrained;
  constrained.max_instructions = 1;  // a Partial previous result: incremental doubts it
  donkey::IncrementalAnalysisCache cache;
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, constrained).has_value());
  ASSERT_TRUE(cache.result->partial);

  cache.invalidate();
  ASSERT_FALSE(cache.ensure(subject.image, subject.file, constrained).has_value());
  EXPECT_EQ(cache.full_runs, 2u);
  EXPECT_EQ(cache.incremental_runs, 0u);
  expect_same_analysis(analyze_or_die(subject, constrained), *cache.result);
}

}  // namespace
