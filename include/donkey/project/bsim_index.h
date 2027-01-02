#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"
#include "donkey/ir/fingerprint.h"

struct sqlite3;

namespace donkey {

/// Safety caps enforced by `BsimIndex` on ingestion and similarity queries.
struct BsimLimits {
  std::size_t max_functions_per_binary = 100000;
  std::size_t max_binary_id_bytes = 256;
  std::size_t max_sha256_bytes = 64;
  std::size_t max_arch_bytes = 32;
  std::size_t max_label_bytes = 512;
  std::size_t max_name_bytes = 4096;
  std::size_t max_scan_rows = 200000;
  std::size_t max_results = 200;
};

/// Metadata describing one binary stored in a local BSim corpus index.
struct BsimBinaryMeta {
  std::string binary_id;
  std::string sha256;
  std::string arch;
  std::string label;
  std::uint64_t function_count = 0;
};

/// Summary returned by `BsimIndex::overview()`.
struct BsimOverview {
  std::uint64_t binary_count = 0;
  std::uint64_t function_count = 0;
  std::vector<BsimBinaryMeta> binaries;
};

/// Filtering and ranking controls for `BsimIndex::query()`.
struct BsimQueryOptions {
  /// Optional binary ID to skip (for example, the query binary itself).
  std::string exclude_binary_id;
  /// Optional architecture filter (for example, "x86_64" or "aarch64").
  std::string arch_filter;
  /// Minimum combined behavioral score in `[0.0, 1.0]`.
  double min_score = 0.5;
  /// Maximum number of ranked matches to return (`0` returns an empty list).
  std::size_t max_results = 20;
};

/// One ranked match returned from the local BSim index, carrying provenance.
struct BsimMatch {
  std::string binary_id;
  std::string binary_label;
  std::string sha256;
  std::string arch;
  std::uint64_t entry = 0;
  std::string name;
  double op_cosine = 0.0;
  double score = 0.0;
  bool exact_hash_match = false;
  std::string provenance;
};

struct BsimQueryResult {
  std::vector<BsimMatch> matches;
  std::size_t scanned_rows = 0;
  bool truncated = false;
};

/// Zero-server, SQLite-backed local behavioral similarity index over `IrFunctionFingerprint`
/// entries (#265 slice 2). Does not auto-rename project symbols; callers review ranked matches
/// together with provenance.
class BsimIndex {
 public:
  static constexpr int kSchemaVersion = 1;

  /// Open (or create) a BSim index database at `path` (supports `:memory:`).
  [[nodiscard]] static Result<BsimIndex> open(const std::string& path, BsimLimits limits = {});

  BsimIndex(BsimIndex&& other) noexcept;
  BsimIndex& operator=(BsimIndex&& other) noexcept;
  BsimIndex(const BsimIndex&) = delete;
  BsimIndex& operator=(const BsimIndex&) = delete;
  ~BsimIndex();

  /// Atomically store or replace all fingerprints for `meta.binary_id`.
  /// If validation fails partway through, the transaction rolls back and prior rows stay intact.
  [[nodiscard]] Result<bool> ingest_binary(const BsimBinaryMeta& meta,
                                           std::span<const IrFunctionFingerprint> functions);

  /// Remove a binary and all its indexed functions. Returns `true` if a row was deleted.
  [[nodiscard]] Result<bool> remove_binary(std::string_view binary_id);

  /// Return deterministic index statistics and binary metadata ordered by `binary_id`.
  [[nodiscard]] Result<BsimOverview> overview() const;

  /// Search indexed functions similar to `query_fp`.
  /// Ordering is strictly deterministic: descending score, exact-hash tie-break, ascending
  /// `binary_id`, ascending `entry`.
  [[nodiscard]] Result<BsimQueryResult> query(const IrFunctionFingerprint& query_fp,
                                              const BsimQueryOptions& options = {}) const;

 private:
  BsimIndex(sqlite3* db, BsimLimits limits) noexcept;
  void close() noexcept;

  sqlite3* db_ = nullptr;
  BsimLimits limits_;
};

}  // namespace donkey
