#include "donkey/project/bsim_index.h"

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace donkey {
namespace {

constexpr int kBusyTimeoutMs = 5000;
constexpr std::size_t kHistogramEntryBytes = 5;  // uint8_t bucket + little-endian uint32_t count
constexpr std::size_t kMaxHistogramBytes = IrFunctionFingerprint::kOpBuckets * kHistogramEntryBytes;

struct StmtDeleter {
  void operator()(sqlite3_stmt* stmt) const noexcept {
    if (stmt != nullptr) {
      sqlite3_finalize(stmt);
    }
  }
};

using StmtPtr = std::unique_ptr<sqlite3_stmt, StmtDeleter>;

Diagnostic sqlite_error(Status status, const char* code, sqlite3* db, std::string_view context) {
  std::string message(context);
  if (db != nullptr) {
    const char* err = sqlite3_errmsg(db);
    if (err != nullptr && err[0] != '\0') {
      message += ": ";
      message += err;
    }
  }
  return Diagnostic::make(status, code, std::move(message));
}

Result<StmtPtr> prepare(sqlite3* db, const char* sql) {
  sqlite3_stmt* raw = nullptr;
  const int rc = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
  if (rc != SQLITE_OK || raw == nullptr) {
    return sqlite_error(Status::InternalError, "bsim.sql_prepare_failed", db,
                        "failed to prepare SQLite statement");
  }
  return StmtPtr(raw);
}

bool exec_sql(sqlite3* db, const char* sql, std::string& error_out) {
  char* errmsg = nullptr;
  const int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errmsg);
  if (rc != SQLITE_OK) {
    error_out = errmsg != nullptr ? errmsg : sqlite3_errstr(rc);
    if (errmsg != nullptr) {
      sqlite3_free(errmsg);
    }
    return false;
  }
  return true;
}

bool read_text_column_checked(sqlite3_stmt* stmt, int col, std::size_t max_bytes,
                              std::string& out) {
  if (sqlite3_column_type(stmt, col) != SQLITE_TEXT) {
    return false;
  }
  const unsigned char* text = sqlite3_column_text(stmt, col);
  const int bytes = sqlite3_column_bytes(stmt, col);
  if (bytes < 0 || static_cast<std::size_t>(bytes) > max_bytes || (bytes > 0 && text == nullptr)) {
    return false;
  }
  out.assign(reinterpret_cast<const char*>(
                 text == nullptr ? reinterpret_cast<const unsigned char*>("") : text),
             static_cast<std::size_t>(bytes));
  return true;
}

bool read_u64_nonneg_checked(sqlite3_stmt* stmt, int col, std::uint64_t& out) noexcept {
  if (sqlite3_column_type(stmt, col) != SQLITE_INTEGER) {
    return false;
  }
  const sqlite3_int64 raw = sqlite3_column_int64(stmt, col);
  if (raw < 0) {
    return false;
  }
  out = static_cast<std::uint64_t>(raw);
  return true;
}

bool read_u64_bits_checked(sqlite3_stmt* stmt, int col, std::uint64_t& out) noexcept {
  if (sqlite3_column_type(stmt, col) != SQLITE_INTEGER) {
    return false;
  }
  out = static_cast<std::uint64_t>(sqlite3_column_int64(stmt, col));
  return true;
}

bool read_u32_checked(sqlite3_stmt* stmt, int col, std::uint32_t& out) noexcept {
  if (sqlite3_column_type(stmt, col) != SQLITE_INTEGER) {
    return false;
  }
  const sqlite3_int64 raw = sqlite3_column_int64(stmt, col);
  if (raw < 0 || raw > static_cast<sqlite3_int64>(std::numeric_limits<std::uint32_t>::max())) {
    return false;
  }
  out = static_cast<std::uint32_t>(raw);
  return true;
}

bool fits_sqlite_int(std::size_t len) noexcept {
  return len <= static_cast<std::size_t>(std::numeric_limits<int>::max());
}

std::vector<std::uint8_t> encode_histogram(const IrFunctionFingerprint& fp) {
  std::vector<std::uint8_t> out;
  for (std::size_t i = 0; i < IrFunctionFingerprint::kOpBuckets; ++i) {
    const std::uint32_t count = fp.op_histogram[i];
    if (count == 0) {
      continue;
    }
    out.push_back(static_cast<std::uint8_t>(i));
    for (int shift = 0; shift < 32; shift += 8) {
      out.push_back(static_cast<std::uint8_t>((count >> shift) & 0xFFU));
    }
  }
  return out;
}

bool decode_histogram(const void* data, int byte_len,
                      std::array<std::uint32_t, IrFunctionFingerprint::kOpBuckets>& out) noexcept {
  out.fill(0);
  if (byte_len == 0) {
    return true;
  }
  if (data == nullptr || byte_len < 0) {
    return false;
  }
  const auto size = static_cast<std::size_t>(byte_len);
  if (size > kMaxHistogramBytes || (size % kHistogramEntryBytes) != 0) {
    return false;
  }
  const auto* bytes = static_cast<const std::uint8_t*>(data);
  std::array<bool, IrFunctionFingerprint::kOpBuckets> seen{};
  for (std::size_t off = 0; off < size; off += kHistogramEntryBytes) {
    const std::size_t bucket = bytes[off];
    if (seen[bucket]) {
      return false;
    }
    seen[bucket] = true;
    std::uint32_t count = 0;
    for (int i = 0; i < 4; ++i) {
      count |= static_cast<std::uint32_t>(bytes[off + 1 + static_cast<std::size_t>(i)]) << (i * 8);
    }
    if (count == 0) {
      return false;
    }
    out[bucket] = count;
  }
  return true;
}

Result<bool> initialize_schema(sqlite3* db) {
  std::string err;
  if (!exec_sql(db, "PRAGMA foreign_keys = ON;", err)) {
    return Diagnostic::make(Status::InvalidInput, "bsim.open_failed",
                            "failed to enable foreign keys: " + err);
  }
  sqlite3_busy_timeout(db, kBusyTimeoutMs);

  static constexpr const char* kSchemaSql =
      "CREATE TABLE IF NOT EXISTS bsim_binaries ("
      "  id TEXT PRIMARY KEY,"
      "  sha256 TEXT NOT NULL,"
      "  arch TEXT NOT NULL,"
      "  label TEXT NOT NULL,"
      "  function_count INTEGER NOT NULL"
      ");"
      "CREATE TABLE IF NOT EXISTS bsim_functions ("
      "  binary_id TEXT NOT NULL REFERENCES bsim_binaries(id) ON DELETE CASCADE,"
      "  entry INTEGER NOT NULL,"
      "  name TEXT NOT NULL,"
      "  block_count INTEGER NOT NULL,"
      "  statement_count INTEGER NOT NULL,"
      "  call_count INTEGER NOT NULL,"
      "  branch_count INTEGER NOT NULL,"
      "  cond_branch_count INTEGER NOT NULL,"
      "  switch_count INTEGER NOT NULL,"
      "  load_count INTEGER NOT NULL,"
      "  store_count INTEGER NOT NULL,"
      "  return_count INTEGER NOT NULL,"
      "  parameter_count INTEGER NOT NULL,"
      "  exact_hash INTEGER NOT NULL,"
      "  op_histogram BLOB NOT NULL,"
      "  PRIMARY KEY (binary_id, entry)"
      ");"
      "CREATE INDEX IF NOT EXISTS idx_bsim_exact_hash ON bsim_functions(exact_hash);"
      "CREATE INDEX IF NOT EXISTS idx_bsim_scan_order"
      "  ON bsim_functions(binary_id ASC, (entry < 0) ASC, entry ASC);"
      "PRAGMA user_version = 1;";

  if (!exec_sql(db, "BEGIN IMMEDIATE;", err)) {
    return Diagnostic::make(Status::InvalidInput, "bsim.open_failed",
                            "failed to begin BSim schema transaction: " + err);
  }
  auto rollback_init = [&]() {
    std::string ignore_err;
    exec_sql(db, "ROLLBACK;", ignore_err);
  };
  auto ver_stmt = prepare(db, "PRAGMA user_version;");
  if (!ver_stmt.has_value()) {
    rollback_init();
    return ver_stmt.diagnostic();
  }
  int version = 0;
  if (sqlite3_step(ver_stmt.value().get()) != SQLITE_ROW) {
    Diagnostic diag = sqlite_error(Status::InvalidInput, "bsim.open_failed", db,
                                   "failed to read BSim schema version");
    rollback_init();
    return diag;
  }
  version = sqlite3_column_int(ver_stmt.value().get(), 0);
  ver_stmt.value().reset();

  if (version > BsimIndex::kSchemaVersion) {
    rollback_init();
    return Diagnostic::make(Status::Unsupported, "bsim.unsupported_schema",
                            "BSim index schema version " + std::to_string(version) +
                                " is newer than supported version " +
                                std::to_string(BsimIndex::kSchemaVersion));
  }
  if (version < 0) {
    rollback_init();
    return Diagnostic::make(Status::InvalidInput, "bsim.unsupported_schema",
                            "BSim index schema version is negative");
  }

  if (version == 0) {
    if (!exec_sql(db, kSchemaSql, err) || !exec_sql(db, "COMMIT;", err)) {
      rollback_init();
      return Diagnostic::make(Status::InvalidInput, "bsim.open_failed",
                              "failed to initialize BSim schema: " + err);
    }
  } else {
    rollback_init();
    // Verify required tables and columns exist for an already-versioned database.
    auto check = prepare(db,
                         "SELECT b.id, b.sha256, b.arch, b.label, b.function_count,"
                         "       f.binary_id, f.entry, f.name, f.block_count, f.statement_count,"
                         "       f.call_count, f.branch_count, f.cond_branch_count, f.switch_count,"
                         "       f.load_count, f.store_count, f.return_count, f.parameter_count,"
                         "       f.exact_hash, f.op_histogram"
                         " FROM bsim_binaries b"
                         " JOIN bsim_functions f ON f.binary_id = b.id"
                         " LIMIT 0;");
    if (!check.has_value()) {
      return Diagnostic::make(Status::InvalidInput, "bsim.corrupt_schema",
                              "BSim index schema version 1 is missing required tables or columns");
    }
    const int check_rc = sqlite3_step(check.value().get());
    if (check_rc != SQLITE_DONE && check_rc != SQLITE_ROW) {
      return sqlite_error(Status::InvalidInput, "bsim.corrupt_schema", db,
                          "failed to validate BSim index schema");
    }
    auto fk_stmt = prepare(db, "PRAGMA foreign_key_list(bsim_functions);");
    if (!fk_stmt.has_value()) {
      return fk_stmt.diagnostic();
    }
    bool has_cascade_fk = false;
    while (true) {
      const int fk_rc = sqlite3_step(fk_stmt.value().get());
      if (fk_rc == SQLITE_DONE) {
        break;
      }
      if (fk_rc != SQLITE_ROW) {
        return sqlite_error(Status::InvalidInput, "bsim.corrupt_schema", db,
                            "failed to inspect BSim foreign keys");
      }
      std::string table;
      std::string from;
      std::string to;
      std::string on_delete;
      if (!read_text_column_checked(fk_stmt.value().get(), 2, 256, table) ||
          !read_text_column_checked(fk_stmt.value().get(), 3, 256, from) ||
          !read_text_column_checked(fk_stmt.value().get(), 6, 64, on_delete)) {
        continue;
      }
      const bool to_ok =
          sqlite3_column_type(fk_stmt.value().get(), 4) == SQLITE_NULL ||
          (read_text_column_checked(fk_stmt.value().get(), 4, 256, to) && to == "id");
      if (table == "bsim_binaries" && from == "binary_id" && to_ok && on_delete == "CASCADE") {
        has_cascade_fk = true;
        break;
      }
    }
    if (!has_cascade_fk) {
      return Diagnostic::make(
          Status::InvalidInput, "bsim.corrupt_schema",
          "BSim index schema version 1 is missing ON DELETE CASCADE foreign key on bsim_functions");
    }
  }

  return true;
}

std::string build_provenance(const std::string& binary_id, const std::string& arch,
                             bool exact_hash_match) {
  std::string out = "bsim ";
  out += binary_id;
  if (!arch.empty()) {
    out += " (";
    out += arch;
    out += ')';
  }
  out += exact_hash_match ? " exact-ir-hash" : " behavioral-ir";
  return out;
}

}  // namespace

BsimIndex::BsimIndex(sqlite3* db, BsimLimits limits) noexcept : db_(db), limits_(limits) {}

BsimIndex::BsimIndex(BsimIndex&& other) noexcept
    : db_(std::exchange(other.db_, nullptr)), limits_(other.limits_) {}

BsimIndex& BsimIndex::operator=(BsimIndex&& other) noexcept {
  if (this != &other) {
    close();
    db_ = std::exchange(other.db_, nullptr);
    limits_ = other.limits_;
  }
  return *this;
}

BsimIndex::~BsimIndex() {
  close();
}

void BsimIndex::close() noexcept {
  if (db_ != nullptr) {
    sqlite3_close(db_);
    db_ = nullptr;
  }
}

Result<BsimIndex> BsimIndex::open(const std::string& path, BsimLimits limits) {
  if (path.empty()) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_path",
                            "BSim index path must not be empty");
  }
  sqlite3* db = nullptr;
  const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
  const int rc = sqlite3_open_v2(path.c_str(), &db, flags, nullptr);
  if (rc != SQLITE_OK || db == nullptr) {
    Diagnostic diag = sqlite_error(Status::InvalidInput, "bsim.open_failed", db,
                                   "failed to open BSim index database");
    if (db != nullptr) {
      sqlite3_close(db);
    }
    return diag;
  }
  auto init = initialize_schema(db);
  if (!init.has_value()) {
    sqlite3_close(db);
    return init.diagnostic();
  }
  return BsimIndex(db, limits);
}

Result<bool> BsimIndex::ingest_binary(const BsimBinaryMeta& meta,
                                      std::span<const IrFunctionFingerprint> functions) {
  if (db_ == nullptr) {
    return Diagnostic::make(Status::InvalidInput, "bsim.closed", "BSim index is closed");
  }
  if (meta.binary_id.empty() || meta.binary_id.size() > limits_.max_binary_id_bytes ||
      !fits_sqlite_int(meta.binary_id.size())) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_binary_id",
                            "binary_id must be non-empty and within configured length limit");
  }
  if (meta.sha256.size() > limits_.max_sha256_bytes || !fits_sqlite_int(meta.sha256.size())) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_metadata",
                            "sha256 exceeds configured length limit");
  }
  if (meta.arch.size() > limits_.max_arch_bytes || !fits_sqlite_int(meta.arch.size())) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_metadata",
                            "arch exceeds configured length limit");
  }
  if (meta.label.size() > limits_.max_label_bytes || !fits_sqlite_int(meta.label.size())) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_metadata",
                            "label exceeds configured length limit");
  }
  if (functions.size() > limits_.max_functions_per_binary) {
    return Diagnostic::make(Status::ResourceLimit, "bsim.too_many_functions",
                            "function count exceeds configured max_functions_per_binary limit");
  }
  for (const IrFunctionFingerprint& fp : functions) {
    if (fp.name.size() > limits_.max_name_bytes || !fits_sqlite_int(fp.name.size())) {
      return Diagnostic::make(Status::InvalidInput, "bsim.invalid_name",
                              "function name exceeds configured max_name_bytes limit");
    }
  }

  std::string err;
  if (!exec_sql(db_, "BEGIN IMMEDIATE;", err)) {
    return Diagnostic::make(Status::InternalError, "bsim.tx_failed",
                            "failed to begin BSim ingest transaction: " + err);
  }
  auto rollback = [this]() {
    std::string ignore_err;
    exec_sql(db_, "ROLLBACK;", ignore_err);
  };

  auto del_stmt = prepare(db_, "DELETE FROM bsim_binaries WHERE id = ?1;");
  if (!del_stmt.has_value()) {
    rollback();
    return del_stmt.diagnostic();
  }
  if (sqlite3_bind_text(del_stmt.value().get(), 1, meta.binary_id.data(),
                        static_cast<int>(meta.binary_id.size()), SQLITE_TRANSIENT) != SQLITE_OK) {
    Diagnostic diag =
        sqlite_error(Status::InternalError, "bsim.bind_failed", db_, "failed to bind binary id");
    rollback();
    return diag;
  }
  if (sqlite3_step(del_stmt.value().get()) != SQLITE_DONE) {
    Diagnostic diag = sqlite_error(Status::InternalError, "bsim.delete_failed", db_,
                                   "failed to replace existing BSim binary row");
    rollback();
    return diag;
  }

  auto bin_stmt = prepare(db_,
                          "INSERT INTO bsim_binaries (id, sha256, arch, label, function_count)"
                          " VALUES (?1, ?2, ?3, ?4, ?5);");
  if (!bin_stmt.has_value()) {
    rollback();
    return bin_stmt.diagnostic();
  }
  if (sqlite3_bind_text(bin_stmt.value().get(), 1, meta.binary_id.data(),
                        static_cast<int>(meta.binary_id.size()), SQLITE_TRANSIENT) != SQLITE_OK ||
      sqlite3_bind_text(bin_stmt.value().get(), 2, meta.sha256.data(),
                        static_cast<int>(meta.sha256.size()), SQLITE_TRANSIENT) != SQLITE_OK ||
      sqlite3_bind_text(bin_stmt.value().get(), 3, meta.arch.data(),
                        static_cast<int>(meta.arch.size()), SQLITE_TRANSIENT) != SQLITE_OK ||
      sqlite3_bind_text(bin_stmt.value().get(), 4, meta.label.data(),
                        static_cast<int>(meta.label.size()), SQLITE_TRANSIENT) != SQLITE_OK ||
      sqlite3_bind_int64(bin_stmt.value().get(), 5, static_cast<sqlite3_int64>(functions.size())) !=
          SQLITE_OK) {
    Diagnostic diag = sqlite_error(Status::InternalError, "bsim.bind_failed", db_,
                                   "failed to bind BSim binary row");
    rollback();
    return diag;
  }
  if (sqlite3_step(bin_stmt.value().get()) != SQLITE_DONE) {
    Diagnostic diag = sqlite_error(Status::InternalError, "bsim.insert_failed", db_,
                                   "failed to insert BSim binary row");
    rollback();
    return diag;
  }

  auto fn_stmt = prepare(db_,
                         "INSERT INTO bsim_functions ("
                         "  binary_id, entry, name, block_count, statement_count, call_count,"
                         "  branch_count, cond_branch_count, switch_count, load_count,"
                         "  store_count, return_count, parameter_count, exact_hash, op_histogram"
                         ") VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14, "
                         "?15);");
  if (!fn_stmt.has_value()) {
    rollback();
    return fn_stmt.diagnostic();
  }

  for (const IrFunctionFingerprint& fp : functions) {
    sqlite3_stmt* s = fn_stmt.value().get();
    sqlite3_reset(s);
    sqlite3_clear_bindings(s);

    const std::vector<std::uint8_t> hist = encode_histogram(fp);
    const bool bound =
        sqlite3_bind_text(s, 1, meta.binary_id.data(), static_cast<int>(meta.binary_id.size()),
                          SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_int64(s, 2, static_cast<sqlite3_int64>(fp.entry)) == SQLITE_OK &&
        sqlite3_bind_text(s, 3, fp.name.data(), static_cast<int>(fp.name.size()),
                          SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_int64(s, 4, static_cast<sqlite3_int64>(fp.block_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 5, static_cast<sqlite3_int64>(fp.statement_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 6, static_cast<sqlite3_int64>(fp.call_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 7, static_cast<sqlite3_int64>(fp.branch_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 8, static_cast<sqlite3_int64>(fp.cond_branch_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 9, static_cast<sqlite3_int64>(fp.switch_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 10, static_cast<sqlite3_int64>(fp.load_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 11, static_cast<sqlite3_int64>(fp.store_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 12, static_cast<sqlite3_int64>(fp.return_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 13, static_cast<sqlite3_int64>(fp.parameter_count)) == SQLITE_OK &&
        sqlite3_bind_int64(s, 14, static_cast<sqlite3_int64>(fp.exact_hash)) == SQLITE_OK &&
        sqlite3_bind_blob(s, 15, hist.empty() ? "" : reinterpret_cast<const void*>(hist.data()),
                          static_cast<int>(hist.size()), SQLITE_TRANSIENT) == SQLITE_OK;
    if (!bound) {
      Diagnostic diag = sqlite_error(Status::InternalError, "bsim.bind_failed", db_,
                                     "failed to bind BSim function row");
      rollback();
      return diag;
    }

    const int rc = sqlite3_step(s);
    if (rc != SQLITE_DONE) {
      const Status status = rc == SQLITE_CONSTRAINT ? Status::InvalidInput : Status::InternalError;
      const char* code = rc == SQLITE_CONSTRAINT ? "bsim.duplicate_entry" : "bsim.insert_failed";
      Diagnostic diag = sqlite_error(status, code, db_, "failed to insert BSim function row");
      rollback();
      return diag;
    }
  }

  if (!exec_sql(db_, "COMMIT;", err)) {
    rollback();
    return Diagnostic::make(Status::InternalError, "bsim.tx_failed",
                            "failed to commit BSim ingest transaction: " + err);
  }
  return true;
}

Result<bool> BsimIndex::remove_binary(std::string_view binary_id) {
  if (db_ == nullptr) {
    return Diagnostic::make(Status::InvalidInput, "bsim.closed", "BSim index is closed");
  }
  if (binary_id.empty() || binary_id.size() > limits_.max_binary_id_bytes ||
      !fits_sqlite_int(binary_id.size())) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_binary_id",
                            "binary_id must be non-empty and within configured length limit");
  }
  auto stmt = prepare(db_, "DELETE FROM bsim_binaries WHERE id = ?1;");
  if (!stmt.has_value()) {
    return stmt.diagnostic();
  }
  if (sqlite3_bind_text(stmt.value().get(), 1, binary_id.data(), static_cast<int>(binary_id.size()),
                        SQLITE_TRANSIENT) != SQLITE_OK) {
    return sqlite_error(Status::InternalError, "bsim.bind_failed", db_,
                        "failed to bind binary id for removal");
  }
  if (sqlite3_step(stmt.value().get()) != SQLITE_DONE) {
    return sqlite_error(Status::InternalError, "bsim.delete_failed", db_,
                        "failed to remove binary from BSim index");
  }
  return sqlite3_changes(db_) > 0;
}

Result<BsimOverview> BsimIndex::overview() const {
  if (db_ == nullptr) {
    return Diagnostic::make(Status::InvalidInput, "bsim.closed", "BSim index is closed");
  }
  auto stmt = prepare(db_,
                      "SELECT id, sha256, arch, label, function_count"
                      " FROM bsim_binaries ORDER BY id ASC;");
  if (!stmt.has_value()) {
    return stmt.diagnostic();
  }
  BsimOverview out;
  sqlite3_stmt* s = stmt.value().get();
  while (true) {
    const int rc = sqlite3_step(s);
    if (rc == SQLITE_DONE) {
      break;
    }
    if (rc != SQLITE_ROW) {
      return sqlite_error(Status::InternalError, "bsim.query_failed", db_,
                          "failed to read BSim overview");
    }
    BsimBinaryMeta meta;
    if (!read_text_column_checked(s, 0, limits_.max_binary_id_bytes, meta.binary_id) ||
        !read_text_column_checked(s, 1, limits_.max_sha256_bytes, meta.sha256) ||
        !read_text_column_checked(s, 2, limits_.max_arch_bytes, meta.arch) ||
        !read_text_column_checked(s, 3, limits_.max_label_bytes, meta.label) ||
        !read_u64_nonneg_checked(s, 4, meta.function_count) ||
        meta.function_count > std::numeric_limits<std::uint64_t>::max() - out.function_count) {
      return Diagnostic::make(Status::InvalidInput, "bsim.corrupt_row",
                              "corrupt row in bsim_binaries");
    }
    out.function_count += meta.function_count;
    out.binaries.push_back(std::move(meta));
  }
  out.binary_count = static_cast<std::uint64_t>(out.binaries.size());
  return out;
}

Result<BsimQueryResult> BsimIndex::query(const IrFunctionFingerprint& query_fp,
                                         const BsimQueryOptions& options) const {
  if (db_ == nullptr) {
    return Diagnostic::make(Status::InvalidInput, "bsim.closed", "BSim index is closed");
  }
  if (!std::isfinite(options.min_score) || options.min_score < 0.0 || options.min_score > 1.0) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_min_score",
                            "min_score must be finite and within [0.0, 1.0]");
  }
  if (options.max_results > limits_.max_results) {
    return Diagnostic::make(Status::ResourceLimit, "bsim.limit_exceeded",
                            "max_results exceeds configured BSimLimits::max_results");
  }
  BsimQueryResult result;
  if (options.max_results == 0) {
    return result;
  }

  if (!fits_sqlite_int(options.exclude_binary_id.size()) ||
      !fits_sqlite_int(options.arch_filter.size())) {
    return Diagnostic::make(Status::InvalidInput, "bsim.invalid_metadata",
                            "query filter string exceeds SQLite bind length limit");
  }

  std::string sql =
      "SELECT f.binary_id, b.label, b.sha256, b.arch, f.entry, f.name,"
      "       f.block_count, f.statement_count, f.call_count, f.branch_count,"
      "       f.cond_branch_count, f.switch_count, f.load_count, f.store_count,"
      "       f.return_count, f.parameter_count, f.exact_hash, f.op_histogram"
      " FROM bsim_functions f"
      " JOIN bsim_binaries b ON b.id = f.binary_id"
      " WHERE 1 = 1";
  int next_param = 1;
  int exclude_param = 0;
  int arch_param = 0;
  if (!options.exclude_binary_id.empty()) {
    exclude_param = next_param++;
    sql += " AND f.binary_id != ?" + std::to_string(exclude_param);
  }
  if (!options.arch_filter.empty()) {
    arch_param = next_param++;
    sql += " AND b.arch = ?" + std::to_string(arch_param);
  }
  sql += " ORDER BY f.binary_id ASC, (f.entry < 0) ASC, f.entry ASC;";

  auto stmt = prepare(db_, sql.c_str());
  if (!stmt.has_value()) {
    return stmt.diagnostic();
  }
  sqlite3_stmt* s = stmt.value().get();
  if (exclude_param != 0 && sqlite3_bind_text(s, exclude_param, options.exclude_binary_id.data(),
                                              static_cast<int>(options.exclude_binary_id.size()),
                                              SQLITE_TRANSIENT) != SQLITE_OK) {
    return sqlite_error(Status::InternalError, "bsim.bind_failed", db_,
                        "failed to bind exclude_binary_id");
  }
  if (arch_param != 0 && sqlite3_bind_text(s, arch_param, options.arch_filter.data(),
                                           static_cast<int>(options.arch_filter.size()),
                                           SQLITE_TRANSIENT) != SQLITE_OK) {
    return sqlite_error(Status::InternalError, "bsim.bind_failed", db_,
                        "failed to bind arch_filter");
  }

  auto match_better = [](const BsimMatch& lhs, const BsimMatch& rhs) {
    if (lhs.score != rhs.score) {
      return lhs.score > rhs.score;
    }
    if (lhs.exact_hash_match != rhs.exact_hash_match) {
      return lhs.exact_hash_match;
    }
    if (lhs.binary_id != rhs.binary_id) {
      return lhs.binary_id < rhs.binary_id;
    }
    return lhs.entry < rhs.entry;
  };

  while (true) {
    const int rc = sqlite3_step(s);
    if (rc == SQLITE_DONE) {
      break;
    }
    if (rc != SQLITE_ROW) {
      return sqlite_error(Status::InternalError, "bsim.query_failed", db_,
                          "failed while scanning BSim index");
    }
    if (result.scanned_rows >= limits_.max_scan_rows) {
      result.truncated = true;
      break;
    }
    ++result.scanned_rows;

    IrFunctionFingerprint candidate;
    std::string binary_id;
    std::string label;
    std::string sha256;
    std::string arch;
    bool text_ok = read_text_column_checked(s, 0, limits_.max_binary_id_bytes, binary_id) &&
                   read_text_column_checked(s, 1, limits_.max_label_bytes, label) &&
                   read_text_column_checked(s, 2, limits_.max_sha256_bytes, sha256) &&
                   read_text_column_checked(s, 3, limits_.max_arch_bytes, arch);
    const bool entry_ok = read_u64_bits_checked(s, 4, candidate.entry);
    text_ok = text_ok && read_text_column_checked(s, 5, limits_.max_name_bytes, candidate.name);
    bool counts_ok = text_ok && entry_ok && read_u32_checked(s, 6, candidate.block_count) &&
                     read_u32_checked(s, 7, candidate.statement_count) &&
                     read_u32_checked(s, 8, candidate.call_count) &&
                     read_u32_checked(s, 9, candidate.branch_count) &&
                     read_u32_checked(s, 10, candidate.cond_branch_count) &&
                     read_u32_checked(s, 11, candidate.switch_count) &&
                     read_u32_checked(s, 12, candidate.load_count) &&
                     read_u32_checked(s, 13, candidate.store_count) &&
                     read_u32_checked(s, 14, candidate.return_count) &&
                     read_u32_checked(s, 15, candidate.parameter_count) &&
                     read_u64_bits_checked(s, 16, candidate.exact_hash);
    if (!counts_ok || sqlite3_column_type(s, 17) != SQLITE_BLOB) {
      return Diagnostic::make(Status::InvalidInput, "bsim.corrupt_row",
                              "corrupt structural count or op_histogram type in BSim index");
    }
    const void* blob = sqlite3_column_blob(s, 17);
    const int blob_len = sqlite3_column_bytes(s, 17);
    if (!decode_histogram(blob, blob_len, candidate.op_histogram)) {
      return Diagnostic::make(Status::InvalidInput, "bsim.corrupt_row",
                              "corrupt structural count or op_histogram blob in BSim index");
    }

    const double op_cos = ir_op_cosine_similarity(query_fp, candidate);
    const double score = ir_fingerprint_similarity(query_fp, candidate);
    if (!std::isfinite(score) || score + 1e-12 < options.min_score) {
      continue;
    }
    const bool exact_match = (query_fp.exact_hash == candidate.exact_hash &&
                              query_fp.statement_count == candidate.statement_count &&
                              query_fp.block_count == candidate.block_count &&
                              query_fp.parameter_count == candidate.parameter_count &&
                              query_fp.op_histogram == candidate.op_histogram);

    BsimMatch match;
    match.binary_id = std::move(binary_id);
    match.binary_label = std::move(label);
    match.sha256 = std::move(sha256);
    match.arch = std::move(arch);
    match.entry = candidate.entry;
    match.name = std::move(candidate.name);
    match.op_cosine = op_cos;
    match.score = score;
    match.exact_hash_match = exact_match;
    match.provenance = build_provenance(match.binary_id, match.arch, exact_match);
    if (result.matches.size() < options.max_results) {
      result.matches.push_back(std::move(match));
      if (result.matches.size() == options.max_results) {
        std::make_heap(result.matches.begin(), result.matches.end(), match_better);
      }
    } else if (match_better(match, result.matches.front())) {
      std::pop_heap(result.matches.begin(), result.matches.end(), match_better);
      result.matches.back() = std::move(match);
      std::push_heap(result.matches.begin(), result.matches.end(), match_better);
    }
  }

  std::sort(result.matches.begin(), result.matches.end(), match_better);
  return result;
}

}  // namespace donkey
