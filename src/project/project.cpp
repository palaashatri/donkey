#include "donkey/project/project.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#endif

#include <sqlite3.h>

#include "donkey/core/version.h"

namespace donkey {

const char* annotation_kind_name(AnnotationKind kind) noexcept {
  switch (kind) {
    case AnnotationKind::Rename:
      return "rename";
    case AnnotationKind::Comment:
      return "comment";
    case AnnotationKind::Bookmark:
      return "bookmark";
    case AnnotationKind::FunctionStart:
      return "function";
    case AnnotationKind::CodeStart:
      return "code";
    case AnnotationKind::DataRange:
      return "data";
  }
  return "unknown";
}

namespace {

/// How long opening a project waits for another connection's lock, in milliseconds.
constexpr int kProjectBusyTimeoutMs = 5000;

/// Plain decimal digits only, with no sign, space or leading zero, so each value has exactly one
/// text. Nineteen digits cannot overflow 64 bits.
bool parse_decimal(const std::string& digits, std::uint64_t& out) noexcept {
  if (digits.empty() || digits.size() > 19 || (digits.size() > 1 && digits[0] == '0')) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : digits) {
    if (c < '0' || c > '9') {
      return false;
    }
    value = value * 10U + static_cast<std::uint64_t>(c - '0');
  }
  out = value;
  return true;
}

}  // namespace

bool parse_data_range_text(const std::string& text, std::uint64_t& element_size,
                           std::uint64_t& count) noexcept {
  const std::size_t colon = text.find(':');
  if (colon == std::string::npos) {
    return false;
  }
  std::uint64_t size = 0;
  std::uint64_t number = 0;
  if (!parse_decimal(text.substr(0, colon), size) ||
      !parse_decimal(text.substr(colon + 1), number)) {
    return false;
  }
  if (size != 0 && size != 1 && size != 2 && size != 4 && size != 8) {
    return false;
  }
  if (number == 0 || number > kMaxDataRangeBytes) {
    return false;
  }
  if (size != 0 && number > kMaxDataRangeBytes / size) {
    return false;
  }
  element_size = size;
  count = number;
  return true;
}

std::string format_data_range_text(std::uint64_t element_size, std::uint64_t count) {
  return std::to_string(element_size) + ":" + std::to_string(count);
}

bool parse_data_extent(const std::string& text, std::uint64_t& element_size, std::uint64_t& count,
                       StringEncoding& encoding) noexcept {
  constexpr std::string_view kStringPrefix = "string:";
  constexpr std::string_view kUtf16Prefix = "string16:";
  if (text.compare(0, kStringPrefix.size(), kStringPrefix) == 0) {
    std::uint64_t bytes = 0;
    if (!parse_decimal(text.substr(kStringPrefix.size()), bytes) || bytes == 0 ||
        bytes > kMaxDataRangeBytes) {
      return false;
    }
    element_size = 1;
    count = bytes;
    encoding = StringEncoding::Bytes;
    return true;
  }
  if (text.compare(0, kUtf16Prefix.size(), kUtf16Prefix) == 0) {
    std::uint64_t bytes = 0;
    if (!parse_decimal(text.substr(kUtf16Prefix.size()), bytes) || bytes < 2 || bytes % 2 != 0 ||
        bytes > kMaxDataRangeBytes) {
      return false;
    }
    element_size = 2;
    count = bytes / 2;
    encoding = StringEncoding::Utf16Le;
    return true;
  }
  encoding = StringEncoding::None;
  return parse_data_range_text(text, element_size, count);
}

std::string format_string_range_text(std::uint64_t bytes) {
  return "string:" + std::to_string(bytes);
}

std::string format_utf16_range_text(std::uint64_t bytes) {
  return "string16:" + std::to_string(bytes);
}

namespace {

/// Whether `text` is an acceptable value for `kind`. A CodeStart must say "code" and a
/// DataRange must parse; the other kinds take any text, as before.
bool annotation_text_valid(AnnotationKind kind, const std::string& text) {
  if (kind == AnnotationKind::CodeStart) {
    return text == "code";
  }
  if (kind == AnnotationKind::DataRange) {
    std::uint64_t element_size = 0;
    std::uint64_t count = 0;
    StringEncoding encoding = StringEncoding::None;
    return parse_data_extent(text, element_size, count, encoding);
  }
  return true;
}

}  // namespace

namespace {

constexpr const char* kSchemaV1 = R"sql(
CREATE TABLE images (
  id            INTEGER PRIMARY KEY,
  path          TEXT    NOT NULL,
  sha256        TEXT    NOT NULL UNIQUE,
  format        TEXT    NOT NULL,
  architecture  TEXT    NOT NULL,
  bits          INTEGER NOT NULL,
  endian        TEXT    NOT NULL,
  image_base    INTEGER NOT NULL,
  entry_point   INTEGER NOT NULL,
  file_size     INTEGER NOT NULL,
  imported_at   TEXT    NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE sections (
  id        INTEGER PRIMARY KEY,
  image_id  INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  ordinal   INTEGER NOT NULL,
  name      TEXT    NOT NULL,
  address   INTEGER NOT NULL,
  size      INTEGER NOT NULL,
  perm      TEXT    NOT NULL,
  UNIQUE (image_id, ordinal)
);

CREATE TABLE functions (
  id           INTEGER PRIMARY KEY,
  image_id     INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  address      INTEGER NOT NULL,
  end_address  INTEGER,
  name         TEXT    NOT NULL,
  exported     INTEGER NOT NULL,
  estimated    INTEGER NOT NULL,
  block_count  INTEGER NOT NULL,
  UNIQUE (image_id, address)
);

CREATE TABLE analysis_runs (
  id            INTEGER PRIMARY KEY,
  image_id      INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  tool_version  TEXT    NOT NULL,
  partial       INTEGER NOT NULL,
  instructions  INTEGER NOT NULL,
  xrefs         INTEGER NOT NULL,
  strings       INTEGER NOT NULL,
  created_at    TEXT    NOT NULL DEFAULT (datetime('now'))
);

CREATE INDEX sections_by_image ON sections(image_id);
CREATE INDEX functions_by_image ON functions(image_id);
CREATE INDEX analysis_runs_by_image ON analysis_runs(image_id);
)sql";

/// v3 adds bookmark annotations.
constexpr const char* kSchemaV3 = R"sql(
CREATE TABLE annotations (
  image_id   INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  kind       TEXT    NOT NULL CHECK (kind IN ('rename', 'comment', 'bookmark')),
  address    INTEGER NOT NULL,
  text       TEXT    NOT NULL,
  updated_at TEXT    NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (image_id, kind, address)
);
)sql";

/// v4 allows user-defined function boundaries ('function': text "define" or
/// "remove") in the annotations table. SQLite cannot change a CHECK
/// constraint in place, so the table is rebuilt and its rows copied.
constexpr const char* kMigrateV3ToV4 = R"sql(
ALTER TABLE annotations RENAME TO annotations_v3_old;
CREATE TABLE annotations (
  image_id   INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  kind       TEXT    NOT NULL CHECK (kind IN ('rename', 'comment', 'bookmark', 'function')),
  address    INTEGER NOT NULL,
  text       TEXT    NOT NULL,
  updated_at TEXT    NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (image_id, kind, address)
);
INSERT INTO annotations (image_id, kind, address, text, updated_at)
  SELECT image_id, kind, address, text, updated_at FROM annotations_v3_old;
DROP TABLE annotations_v3_old;
PRAGMA user_version=4;
)sql";

/// v5 adds the type store (G05-T1): types with their members and enumerators, and the
/// type applications of an image. A type's members and enumerators are rows of their own,
/// so a struct of any size is stored without a column for each member.
constexpr const char* kMigrateV4ToV5 = R"sql(
CREATE TABLE types (
  id          INTEGER PRIMARY KEY CHECK (id > 0),
  kind        INTEGER NOT NULL CHECK (kind BETWEEN 0 AND 9),
  name        TEXT    NOT NULL,
  provenance  INTEGER NOT NULL CHECK (provenance BETWEEN 0 AND 4),
  size        INTEGER NOT NULL CHECK (size >= 0),
  is_signed   INTEGER NOT NULL,
  count       INTEGER NOT NULL CHECK (count >= 0),
  target      INTEGER NOT NULL,
  variadic    INTEGER NOT NULL,
  count_known INTEGER NOT NULL CHECK (count_known IN (0, 1)),
  alignment   INTEGER NOT NULL CHECK (alignment >= 0)
);
CREATE TABLE type_fields (
  type_id     INTEGER NOT NULL REFERENCES types(id) ON DELETE CASCADE,
  ordinal     INTEGER NOT NULL,
  name        TEXT    NOT NULL,
  offset      INTEGER NOT NULL,
  field_type  INTEGER NOT NULL,
  bit_offset  INTEGER NOT NULL,
  bit_size    INTEGER NOT NULL,
  PRIMARY KEY (type_id, ordinal)
);
CREATE TABLE type_enumerators (
  type_id   INTEGER NOT NULL REFERENCES types(id) ON DELETE CASCADE,
  ordinal   INTEGER NOT NULL,
  name      TEXT    NOT NULL,
  value     INTEGER NOT NULL,
  PRIMARY KEY (type_id, ordinal)
);
CREATE TABLE type_applications (
  image_id  INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  address   INTEGER NOT NULL,
  kind      INTEGER NOT NULL CHECK (kind IN (0, 1)),
  type_id   INTEGER NOT NULL REFERENCES types(id) ON DELETE CASCADE,
  PRIMARY KEY (image_id, address, kind)
);
PRAGMA user_version=5;
)sql";

/// v6 adds the code and data annotations (G12-T1). SQLite cannot change a CHECK constraint in
/// place, so the annotations table is rebuilt and its rows copied, as in v3 to v4.
constexpr const char* kMigrateV5ToV6 = R"sql(
ALTER TABLE annotations RENAME TO annotations_v5_old;
CREATE TABLE annotations (
  image_id   INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  kind       TEXT    NOT NULL CHECK (kind IN ('rename', 'comment', 'bookmark', 'function', 'code', 'data')),
  address    INTEGER NOT NULL,
  text       TEXT    NOT NULL,
  updated_at TEXT    NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (image_id, kind, address)
);
INSERT INTO annotations (image_id, kind, address, text, updated_at)
  SELECT image_id, kind, address, text, updated_at FROM annotations_v5_old;
DROP TABLE annotations_v5_old;
PRAGMA user_version=6;
)sql";

/// v7 adds the user names of locals (G12-T3). The table is new, so no rows are copied.
constexpr const char* kMigrateV6ToV7 = R"sql(
CREATE TABLE local_names (
  image_id         INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  function_address INTEGER NOT NULL,
  variable         TEXT    NOT NULL,
  name             TEXT    NOT NULL,
  updated_at       TEXT    NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (image_id, function_address, variable)
);
PRAGMA user_version=7;
)sql";

/// v8 marks the unnamed bit-fields of a struct or union (`TypeField::padding`): layout only, never
/// a member; and the types declared inside a prototype (`TypeDefinition::local`), whose tags and
/// constants are not in scope at file scope. Existing rows are members and file-scope types.
constexpr const char* kMigrateV7ToV8 = R"sql(
ALTER TABLE type_fields ADD COLUMN padding INTEGER NOT NULL DEFAULT 0 CHECK (padding IN (0, 1));
ALTER TABLE types ADD COLUMN local INTEGER NOT NULL DEFAULT 0 CHECK (local IN (0, 1));
PRAGMA user_version=8;
)sql";

/// v9 lists the type libraries loaded into the project, and records where each type application
/// came from (G22-T3): 0 user, 1 DWARF, 2 PDB, 3 inferred, 4 a type library, as TypeProvenance
/// numbers them. Existing rows were made by the user.
constexpr const char* kMigrateV8ToV9 = R"sql(
CREATE TABLE IF NOT EXISTS type_libraries (
  id INTEGER PRIMARY KEY,
  library TEXT NOT NULL,
  library_version TEXT NOT NULL,
  architecture TEXT NOT NULL,
  body_sha256 TEXT NOT NULL,
  added_types INTEGER NOT NULL CHECK (added_types >= 0),
  collisions INTEGER NOT NULL CHECK (collisions >= 0),
  platform TEXT NOT NULL,
  abi TEXT NOT NULL,
  data_model TEXT NOT NULL,
  provides TEXT NOT NULL,
  UNIQUE (library, library_version, architecture)
);
ALTER TABLE types ADD COLUMN complete INTEGER NOT NULL DEFAULT 1 CHECK (complete IN (0, 1));
ALTER TABLE types ADD COLUMN typedef_named INTEGER NOT NULL DEFAULT 0
  CHECK (typedef_named IN (0, 1));
ALTER TABLE types ADD COLUMN library INTEGER NOT NULL DEFAULT 0;
-- A struct or union stored before v9 with no size and no members may have been only declared:
-- it is taken as not complete, so nothing measures it.
UPDATE types SET complete = 0 WHERE kind IN (5, 6) AND size = 0
  AND NOT EXISTS (SELECT 1 FROM type_fields WHERE type_fields.type_id = types.id);
PRAGMA user_version=9;
)sql";

/// v10 adds the user types of locals (G12-T3), stored like the local names of v7: the type column
/// holds the declaration template (see LocalType), never a type id, so no rows of other tables
/// change. The table is new, so no rows are copied.
constexpr const char* kMigrateV9ToV10 = R"sql(
CREATE TABLE local_types (
  image_id         INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,
  function_address INTEGER NOT NULL,
  variable         TEXT    NOT NULL,
  type             TEXT    NOT NULL,
  updated_at       TEXT    NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (image_id, function_address, variable)
);
PRAGMA user_version=10;
)sql";

/// The column of v9 that records the source of a type application. It is added only when missing.
constexpr const char* kAddApplicationSource = R"sql(
ALTER TABLE type_applications ADD COLUMN source INTEGER NOT NULL DEFAULT 0
  CHECK (source BETWEEN 0 AND 4);
)sql";

/// The two columns version 5 gained in place (see the v8 to v9 step of Project::open).
constexpr const char* kRepairV5TypeColumns = R"sql(
ALTER TABLE types ADD COLUMN count_known INTEGER NOT NULL DEFAULT 1 CHECK (count_known IN (0, 1));
ALTER TABLE types ADD COLUMN alignment INTEGER NOT NULL DEFAULT 0 CHECK (alignment >= 0);
)sql";

/// Whether `table` has a column named `column`.
bool table_has_column(sqlite3* db, const char* table, const char* column) {
  sqlite3_stmt* statement = nullptr;
  const std::string query =
      std::string("SELECT 1 FROM pragma_table_info('") + table + "') WHERE name = ?1";
  if (sqlite3_prepare_v2(db, query.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_text(statement, 1, column, -1, SQLITE_STATIC);
  const bool found = sqlite3_step(statement) == SQLITE_ROW;
  sqlite3_finalize(statement);
  return found;
}

Diagnostic storage_error(sqlite3* db, std::string code, const std::string& context) {
  const char* message = db != nullptr ? sqlite3_errmsg(db) : "no database";
  return Diagnostic::make(Status::InternalError, std::move(code),
                          context + ": " + (message != nullptr ? message : "unknown error"));
}

/// Thin RAII wrapper. Callers check `ok()` after construction and `done()`
/// after stepping; no exception is ever thrown across the storage boundary.
class Statement {
 public:
  Statement(sqlite3* db, const char* sql) {
    ok_ = sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) == SQLITE_OK;
  }
  ~Statement() {
    if (stmt_ != nullptr) {
      sqlite3_finalize(stmt_);
    }
  }
  Statement(const Statement&) = delete;
  Statement& operator=(const Statement&) = delete;

  [[nodiscard]] bool ok() const noexcept { return ok_; }

  void bind(int index, std::int64_t value) {
    if (ok_) {
      ok_ = sqlite3_bind_int64(stmt_, index, value) == SQLITE_OK;
    }
  }
  void bind(int index, const std::string& value) {
    if (ok_) {
      ok_ = sqlite3_bind_text(stmt_, index, value.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK;
    }
  }
  void bind_null(int index) {
    if (ok_) {
      ok_ = sqlite3_bind_null(stmt_, index) == SQLITE_OK;
    }
  }

  /// True when a row is available. Returns false on SQLITE_DONE or error.
  bool step() {
    if (!ok_) {
      return false;
    }
    const int code = sqlite3_step(stmt_);
    if (code == SQLITE_ROW) {
      return true;
    }
    ok_ = code == SQLITE_DONE;
    return false;
  }
  /// Runs a statement that returns no rows. Returns true only when it reaches
  /// SQLITE_DONE; a SELECT would report failure here.
  bool execute_statement() {
    if (!ok_) {
      return false;
    }
    ok_ = sqlite3_step(stmt_) == SQLITE_DONE;
    return ok_;
  }
  [[nodiscard]] bool done() const noexcept { return ok_; }
  [[nodiscard]] std::int64_t integer(int column) const {
    return sqlite3_column_int64(stmt_, column);
  }
  [[nodiscard]] std::string text(int column) const {
    const unsigned char* value = sqlite3_column_text(stmt_, column);
    return value != nullptr ? reinterpret_cast<const char*>(value) : std::string();
  }

 private:
  sqlite3_stmt* stmt_ = nullptr;
  bool ok_ = false;
};

bool execute(sqlite3* db, const char* sql) {
  return sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK;
}

/// A write transaction that rolls back when it leaves scope uncommitted: by an error return, or by
/// an exception from a callback run inside it.
class WriteTransaction {
 public:
  explicit WriteTransaction(sqlite3* db) : db_(db) {}
  WriteTransaction(const WriteTransaction&) = delete;
  WriteTransaction& operator=(const WriteTransaction&) = delete;
  ~WriteTransaction() {
    if (open_) {
      sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
    }
  }
  /// Commits; on failure the transaction stays open and the destructor rolls it back.
  [[nodiscard]] bool commit() {
    if (sqlite3_exec(db_, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK) {
      return false;
    }
    open_ = false;
    return true;
  }

 private:
  sqlite3* db_;
  bool open_ = true;
};

std::function<void(int)>& migration_lock_hook_slot() {
  static std::function<void(int)> hook;
  return hook;
}

/// Test-only (set_migration_lock_hook_for_testing): runs before a migration step asks for the lock.
void migration_lock_hook(int version) {
  if (const auto& hook = migration_lock_hook_slot(); hook) {
    hook(version);
  }
}

/// The schema version as committed now, or -1 when it cannot be read.
int schema_version_now(sqlite3* db) {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2(db, "PRAGMA user_version", -1, &statement, nullptr) != SQLITE_OK) {
    return -1;
  }
  const int version = sqlite3_step(statement) == SQLITE_ROW ? sqlite3_column_int(statement, 0) : -1;
  sqlite3_finalize(statement);
  return version;
}

Result<int> read_schema_version(sqlite3* db) {
  Statement statement(db, "PRAGMA user_version");
  if (!statement.ok() || !statement.step()) {
    return make_error<int>(Status::CorruptProject, "project.schema_read_failed",
                           "could not read PRAGMA user_version");
  }
  const std::int64_t version = statement.integer(0);
  if (version < 0 || version > std::numeric_limits<int>::max()) {
    return make_error<int>(Status::CorruptProject, "project.schema_version_invalid",
                           "project schema version is out of range");
  }
  return static_cast<int>(version);
}

bool fits_storage(std::uint64_t value) {
  return value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
}

std::string permissions(const Section& section) {
  std::string out = "---";
  out[0] = section.readable ? 'r' : '-';
  out[1] = section.writable ? 'w' : '-';
  out[2] = section.executable ? 'x' : '-';
  return out;
}

}  // namespace

struct Project::Impl {
  sqlite3* db = nullptr;
  std::string path;
  int schema_version = 0;

  ~Impl() {
    if (db != nullptr) {
      // Fold the WAL back into the main database so a project can be copied
      // without carrying sidecar files.
      sqlite3_wal_checkpoint_v2(db, nullptr, SQLITE_CHECKPOINT_TRUNCATE, nullptr, nullptr);
      sqlite3_close(db);
      db = nullptr;
    }
  }
};

Project::~Project() = default;
Project::Project(Project&& other) noexcept = default;
Project& Project::operator=(Project&& other) noexcept = default;

Result<Project> Project::open(const std::string& path) {
  {
    Project project;
    project.impl_ = std::make_unique<Impl>();
    project.impl_->path = path;

    sqlite3* db = nullptr;
    const int open_result = sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READWRITE, nullptr);
    if (open_result != SQLITE_OK) {
      const std::string message = db != nullptr ? sqlite3_errmsg(db) : "unknown error";
      if (db != nullptr) {
        sqlite3_close(db);
      }
      return make_error<Project>(Status::CorruptProject, "project.open_failed",
                                 "could not open project '" + path + "': " + message);
    }
    project.impl_->db = db;
    // Another connection (the desktop app, a second CLI run) may hold the file's lock for a moment:
    // wait for it instead of failing at once with "database is locked".
    sqlite3_busy_timeout(db, kProjectBusyTimeoutMs);

    if (!execute(db, "PRAGMA foreign_keys=ON") || !execute(db, "PRAGMA synchronous=FULL")) {
      // A file that is not a SQLite database must be reported as corrupt input,
      // not as an internal failure of the storage layer.
      const int code = sqlite3_extended_errcode(db) & 0xFF;
      const Status status = (code == SQLITE_NOTADB || code == SQLITE_CORRUPT)
                                ? Status::CorruptProject
                                : Status::InternalError;
      return make_error<Project>(
          status, "project.pragma_failed",
          storage_error(db, "project.pragma_failed", "could not set pragmas").message);
    }
    // WAL is best-effort: filesystems that refuse it still work in rollback
    // journal mode. The statement must be finalized before any transaction
    // begins, otherwise its read lock keeps BEGIN IMMEDIATE from running.
    {
      Statement journal(db, "PRAGMA journal_mode=WAL");
      if (journal.ok()) {
        journal.step();
      }
    }

    auto version = read_schema_version(db);
    if (!version) {
      return make_error<Project>(version.diagnostic().status, version.diagnostic().code,
                                 version.diagnostic().message);
    }
    int schema = version.value();
    if (schema > kProjectSchemaVersion) {
      return make_error<Project>(Status::Unsupported, "project.schema_too_new",
                                 "project schema " + std::to_string(schema) +
                                     " is newer than supported schema " +
                                     std::to_string(kProjectSchemaVersion));
    }
    if (schema == 0) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 0) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_schema = sqlite3_exec(db, kSchemaV1, nullptr, nullptr, nullptr);
        const int rc_schema3 = sqlite3_exec(db, kSchemaV3, nullptr, nullptr, nullptr);
        const int rc_version = sqlite3_exec(db, "PRAGMA user_version=3", nullptr, nullptr, nullptr);
        const int rc_commit = sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
        if (rc_begin != SQLITE_OK || rc_schema != SQLITE_OK || rc_schema3 != SQLITE_OK ||
            rc_version != SQLITE_OK || rc_commit != SQLITE_OK) {
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate: " + std::string(sqlite3_errstr(rc_begin)) + "/" +
                                         std::string(sqlite3_errstr(rc_schema)) + "/" +
                                         std::string(sqlite3_errstr(rc_schema3)) + "/" +
                                         std::string(sqlite3_errstr(rc_version)) + "/" +
                                         std::string(sqlite3_errstr(rc_commit)) +
                                         " msg=" + sqlite3_errmsg(db));
        }
        schema = 3;
      }
    } else if (schema == 1) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 1) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_schema = sqlite3_exec(db, kSchemaV3, nullptr, nullptr, nullptr);
        const int rc_version = sqlite3_exec(db, "PRAGMA user_version=3", nullptr, nullptr, nullptr);
        const int rc_commit = sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
        if (rc_begin != SQLITE_OK || rc_schema != SQLITE_OK || rc_version != SQLITE_OK ||
            rc_commit != SQLITE_OK) {
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v1->v3: " + std::string(sqlite3_errstr(rc_begin)) +
                                         "/" + std::string(sqlite3_errstr(rc_schema)) + "/" +
                                         std::string(sqlite3_errstr(rc_version)) + "/" +
                                         std::string(sqlite3_errstr(rc_commit)) +
                                         " msg=" + sqlite3_errmsg(db));
        }
        schema = 3;
      }
    } else if (schema == 2) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 2) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_rename = sqlite3_exec(
            db, "ALTER TABLE annotations RENAME TO annotations_v2_old", nullptr, nullptr, nullptr);
        const int rc_schema = sqlite3_exec(db, kSchemaV3, nullptr, nullptr, nullptr);
        const int rc_copy =
            sqlite3_exec(db,
                         "INSERT INTO annotations (image_id, kind, address, text, updated_at) "
                         "SELECT image_id, kind, address, text, updated_at FROM annotations_v2_old",
                         nullptr, nullptr, nullptr);
        const int rc_drop =
            sqlite3_exec(db, "DROP TABLE annotations_v2_old", nullptr, nullptr, nullptr);
        const int rc_version = sqlite3_exec(db, "PRAGMA user_version=3", nullptr, nullptr, nullptr);
        const int rc_commit = sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
        if (rc_begin != SQLITE_OK || rc_rename != SQLITE_OK || rc_schema != SQLITE_OK ||
            rc_copy != SQLITE_OK || rc_drop != SQLITE_OK || rc_version != SQLITE_OK ||
            rc_commit != SQLITE_OK) {
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v2->v3: " + std::string(sqlite3_errstr(rc_begin)) +
                                         "/" + std::string(sqlite3_errstr(rc_rename)) + "/" +
                                         std::string(sqlite3_errstr(rc_schema)) + "/" +
                                         std::string(sqlite3_errstr(rc_copy)) + "/" +
                                         std::string(sqlite3_errstr(rc_drop)) + "/" +
                                         std::string(sqlite3_errstr(rc_version)) + "/" +
                                         std::string(sqlite3_errstr(rc_commit)) +
                                         " msg=" + sqlite3_errmsg(db));
        }
        schema = 3;
      }
    }
    if (schema == 3) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 3) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_migrate = sqlite3_exec(db, kMigrateV3ToV4, nullptr, nullptr, nullptr);
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v3->v4: " + message);
        }
        schema = 4;
      }
    }
    if (schema == 4) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 4) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_migrate = sqlite3_exec(db, kMigrateV4ToV5, nullptr, nullptr, nullptr);
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v4->v5: " + message);
        }
        schema = 5;
      }
    }
    if (schema == 5) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 5) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_migrate = sqlite3_exec(db, kMigrateV5ToV6, nullptr, nullptr, nullptr);
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v5->v6: " + message);
        }
        schema = 6;
      }
    }
    if (schema == 6) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 6) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_migrate = sqlite3_exec(db, kMigrateV6ToV7, nullptr, nullptr, nullptr);
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v6->v7: " + message);
        }
        schema = 7;
      }
    }
    if (schema == 7) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet. Without the transaction a step could commit part of its change in
        // an implicit transaction of its own and leave the schema between versions.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 7) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_migrate = sqlite3_exec(db, kMigrateV7ToV8, nullptr, nullptr, nullptr);
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v7->v8: " + message);
        }
        schema = 8;
      }
    }
    if (schema == 8) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        // Nothing has run yet: without the transaction the repair could be skipped while a later
        // statement still commits, leaving a v9 file without the repaired columns.
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 8) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        // Version 5 gained the types table's count_known and alignment columns after some files
        // had been written with it, so such a file reaches here without them. They are added with
        // the values every type had before the change: a known count and the natural alignment.
        int rc_repair = SQLITE_OK;
        if (!table_has_column(db, "types", "count_known")) {
          rc_repair = sqlite3_exec(db, kRepairV5TypeColumns, nullptr, nullptr, nullptr);
        }
        if (rc_repair == SQLITE_OK && !table_has_column(db, "type_applications", "source")) {
          rc_repair = sqlite3_exec(db, kAddApplicationSource, nullptr, nullptr, nullptr);
        }
        const int rc_migrate = rc_repair == SQLITE_OK
                                   ? sqlite3_exec(db, kMigrateV8ToV9, nullptr, nullptr, nullptr)
                                   : rc_repair;
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v8->v9: " + message);
        }
        schema = 9;
      }
    }
    if (schema == 9) {
      migration_lock_hook(schema);
      const int rc_begin = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);
      if (rc_begin != SQLITE_OK) {
        return make_error<Project>(
            Status::InternalError, "project.migration_failed",
            "could not begin a schema migration: " + std::string(sqlite3_errmsg(db)));
      }
      // Another connection may have run this step while this one waited for the lock.
      if (const int now = schema_version_now(db); now != 9) {
        execute(db, "ROLLBACK");
        if (now < 0) {
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "could not read the schema version under the migration lock");
        }
        schema = now;
      } else {
        const int rc_migrate = sqlite3_exec(db, kMigrateV9ToV10, nullptr, nullptr, nullptr);
        const int rc_commit = rc_migrate == SQLITE_OK
                                  ? sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr)
                                  : rc_migrate;
        if (rc_begin != SQLITE_OK || rc_migrate != SQLITE_OK || rc_commit != SQLITE_OK) {
          const std::string message = sqlite3_errmsg(db);
          execute(db, "ROLLBACK");
          return make_error<Project>(Status::InternalError, "project.migration_failed",
                                     "migrate v9->v10: " + message);
        }
        schema = 10;
      }
    }
    if (schema > kProjectSchemaVersion) {
      // Another connection migrated the file past this version while this one waited.
      return make_error<Project>(Status::Unsupported, "project.schema_too_new",
                                 "project schema " + std::to_string(schema) +
                                     " is newer than supported schema " +
                                     std::to_string(kProjectSchemaVersion));
    }
    project.impl_->schema_version = schema;
    return project;
  }
}

Result<Project> Project::create(const std::string& path) {
  {
    sqlite3* probe = nullptr;
    const int result =
        sqlite3_open_v2(path.c_str(), &probe, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (result != SQLITE_OK) {
      const std::string message = probe != nullptr ? sqlite3_errmsg(probe) : "unknown error";
      if (probe != nullptr) {
        sqlite3_close(probe);
      }
      return make_error<Project>(Status::CorruptProject, "project.create_failed",
                                 "could not create project '" + path + "': " + message);
    }
    sqlite3_close(probe);
  }
  return open(path);
}

bool Project::is_open() const noexcept {
  return impl_ != nullptr && impl_->db != nullptr;
}

const std::string& Project::path() const noexcept {
  static const std::string empty;
  return impl_ != nullptr ? impl_->path : empty;
}

int Project::schema_version() const noexcept {
  return impl_ != nullptr ? impl_->schema_version : 0;
}

namespace {
// Defined below; an import with debug information writes the attached types in its transaction.
Result<void> write_type_rows(sqlite3* db, const TypeTable& table);
}  // namespace

Result<std::int64_t> Project::import(const LoadedBinary& loaded, const AnalysisResult& analysis,
                                     const ImportOptions& options) {
  if (!is_open()) {
    return make_error<std::int64_t>(Status::InvalidInput, "project.not_open",
                                    "no project database is open");
  }
  sqlite3* db = impl_->db;
  const BinaryImage& image = loaded.image;
  if (image.sha256.empty()) {
    return make_error<std::int64_t>(Status::InvalidInput, "project.missing_hash",
                                    "image has no SHA-256; refusing to import");
  }
  const std::uint64_t addresses[] = {image.image_base, image.entry_point, image.file_size};
  for (const std::uint64_t value : addresses) {
    if (!fits_storage(value)) {
      return make_error<std::int64_t>(Status::InvalidInput, "project.value_out_of_range",
                                      "image metadata does not fit the storage integer range",
                                      value);
    }
  }
  for (const Function& function : analysis.functions) {
    if (!fits_storage(function.address) ||
        (function.has_extent && !fits_storage(function.end_address))) {
      return make_error<std::int64_t>(Status::InvalidInput, "project.value_out_of_range",
                                      "function address does not fit the storage integer range",
                                      function.address);
    }
  }

  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_error<std::int64_t>(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin").message);
  }
  auto fail = [&](Status status, std::string code, std::string message,
                  std::optional<std::uint64_t> offset = std::nullopt) {
    execute(db, "ROLLBACK");
    return make_error<std::int64_t>(status, std::move(code), std::move(message), offset);
  };

  std::int64_t image_id = 0;
  {
    Statement query(db, "SELECT id FROM images WHERE sha256 = ?1");
    query.bind(1, image.sha256);
    if (!query.ok() || !query.step()) {
      if (!query.done()) {
        return fail(Status::InternalError, "project.query_failed",
                    storage_error(db, "project.query_failed", "lookup image").message);
      }
    } else {
      image_id = query.integer(0);
    }
  }

  if (image_id != 0) {
    // Re-import replaces derived rows so stale analysis never survives.
    for (const char* table : {"sections", "functions", "analysis_runs"}) {
      Statement remove(db, (std::string("DELETE FROM ") + table + " WHERE image_id = ?1").c_str());
      remove.bind(1, image_id);
      if (!remove.execute_statement()) {
        return fail(Status::InternalError, "project.delete_failed",
                    storage_error(db, "project.delete_failed", table).message);
      }
    }
    Statement update(db,
                     "UPDATE images SET path=?2, format=?3, architecture=?4, bits=?5, endian=?6, "
                     "image_base=?7, entry_point=?8, file_size=?9, imported_at=datetime('now') "
                     "WHERE id=?1");
    update.bind(1, image_id);
    update.bind(2, image.path);
    update.bind(3, format_name(image.format));
    update.bind(4, architecture_name(image.architecture));
    update.bind(5, static_cast<std::int64_t>(image.bits));
    update.bind(6, endian_name(image.endian));
    update.bind(7, static_cast<std::int64_t>(image.image_base));
    update.bind(8, static_cast<std::int64_t>(image.entry_point));
    update.bind(9, static_cast<std::int64_t>(image.file_size));
    if (!update.execute_statement()) {
      return fail(Status::InternalError, "project.update_failed",
                  storage_error(db, "project.update_failed", "image").message);
    }
  } else {
    Statement insert(
        db,
        "INSERT INTO images(path, sha256, format, architecture, bits, endian, image_base, "
        "entry_point, file_size) VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9)");
    insert.bind(1, image.path);
    insert.bind(2, image.sha256);
    insert.bind(3, format_name(image.format));
    insert.bind(4, architecture_name(image.architecture));
    insert.bind(5, static_cast<std::int64_t>(image.bits));
    insert.bind(6, endian_name(image.endian));
    insert.bind(7, static_cast<std::int64_t>(image.image_base));
    insert.bind(8, static_cast<std::int64_t>(image.entry_point));
    insert.bind(9, static_cast<std::int64_t>(image.file_size));
    if (!insert.execute_statement()) {
      return fail(Status::InternalError, "project.insert_failed",
                  storage_error(db, "project.insert_failed", "image").message);
    }
    image_id = sqlite3_last_insert_rowid(db);
  }

  for (std::size_t ordinal = 0; ordinal < image.sections.size(); ++ordinal) {
    const Section& section = image.sections[ordinal];
    if (!fits_storage(section.address)) {
      return fail(Status::InvalidInput, "project.value_out_of_range",
                  "section address does not fit the storage integer range", section.address);
    }
    const std::uint64_t size = section.virtual_size != 0 ? section.virtual_size : section.file_size;
    if (!fits_storage(size)) {
      return fail(Status::InvalidInput, "project.value_out_of_range",
                  "section size does not fit the storage integer range", size);
    }
    Statement insert(db,
                     "INSERT INTO sections(image_id, ordinal, name, address, size, perm) "
                     "VALUES(?1, ?2, ?3, ?4, ?5, ?6)");
    insert.bind(1, image_id);
    insert.bind(2, static_cast<std::int64_t>(ordinal));
    insert.bind(3, section.name);
    insert.bind(4, static_cast<std::int64_t>(section.address));
    insert.bind(5, static_cast<std::int64_t>(size));
    insert.bind(6, permissions(section));
    if (!insert.execute_statement()) {
      return fail(Status::InternalError, "project.insert_failed",
                  storage_error(db, "project.insert_failed", "section").message);
    }
  }

  for (const Function& function : analysis.functions) {
    Statement insert(
        db,
        "INSERT INTO functions(image_id, address, end_address, name, exported, estimated, "
        "block_count) VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7)");
    insert.bind(1, image_id);
    insert.bind(2, static_cast<std::int64_t>(function.address));
    if (function.has_extent) {
      insert.bind(3, static_cast<std::int64_t>(function.end_address));
    } else {
      insert.bind_null(3);
    }
    insert.bind(4, function.name);
    insert.bind(5, static_cast<std::int64_t>(function.exported ? 1 : 0));
    insert.bind(6, static_cast<std::int64_t>(function.estimated ? 1 : 0));
    insert.bind(7, static_cast<std::int64_t>(function.block_count));
    if (!insert.execute_statement()) {
      return fail(Status::InternalError, "project.insert_failed",
                  storage_error(db, "project.insert_failed", "function").message);
    }
  }

  {
    Statement insert(
        db,
        "INSERT INTO analysis_runs(image_id, tool_version, partial, instructions, xrefs, strings) "
        "VALUES(?1, ?2, ?3, ?4, ?5, ?6)");
    insert.bind(1, image_id);
    insert.bind(2, std::string(version()));
    insert.bind(3, static_cast<std::int64_t>(analysis.partial ? 1 : 0));
    insert.bind(4, static_cast<std::int64_t>(analysis.instructions.size()));
    insert.bind(5, static_cast<std::int64_t>(analysis.xrefs.size()));
    insert.bind(6, static_cast<std::int64_t>(analysis.strings.size()));
    if (!insert.execute_statement()) {
      return fail(Status::InternalError, "project.insert_failed",
                  storage_error(db, "project.insert_failed", "analysis").message);
    }
  }

  // The image's DWARF types join the project's type store in the same transaction (G05-T1). A
  // type that cannot be represented is skipped and reported by attach_debug_types; only a
  // storage failure fails the import.
  // The caller's counts describe this import only: a reused ImportOptions starts at zero, whether
  // or not this image has any types to attach.
  if (options.types != nullptr) {
    *options.types = DebugTypeAttach{};
  }
  if (options.debug_info != nullptr && !options.debug_info->types.empty()) {
    auto stored = types();
    if (!stored) {
      // A stored table that cannot be read or validated is reported, not a reason to fail the
      // import: the image rows do not depend on the types.
      if (options.type_diagnostics != nullptr) {
        options.type_diagnostics->push_back(
            Diagnostic::make(stored.diagnostic().status, "type.dwarf_existing_invalid",
                             "no DWARF types attached: the stored type table is not usable: " +
                                 stored.diagnostic().message));
      }
    } else {
      DebugTypeAttach attached;
      const TypeTable merged = attach_debug_types(stored.value(), *options.debug_info, &attached,
                                                  options.type_diagnostics);
      if (options.types != nullptr) {
        *options.types = attached;
      }
      if (auto written = write_type_rows(db, merged); !written) {
        return fail(written.diagnostic().status, written.diagnostic().code,
                    written.diagnostic().message);
      }
    }
  }

  if (!execute(db, "COMMIT")) {
    const std::string message = storage_error(db, "project.commit_failed", "commit").message;
    execute(db, "ROLLBACK");
    return make_error<std::int64_t>(Status::InternalError, "project.commit_failed", message);
  }
  return image_id;
}

Result<std::vector<ProjectImage>> Project::images() const {
  if (!is_open()) {
    return make_error<std::vector<ProjectImage>>(Status::InvalidInput, "project.not_open",
                                                 "no project database is open");
  }
  Statement query(impl_->db,
                  "SELECT i.id, i.path, i.sha256, i.format, i.architecture, i.bits, i.endian, "
                  "i.image_base, i.entry_point, i.file_size, "
                  "(SELECT COUNT(*) FROM sections s WHERE s.image_id = i.id), "
                  "(SELECT COUNT(*) FROM functions f WHERE f.image_id = i.id), "
                  "(SELECT COUNT(*) FROM annotations a WHERE a.image_id = i.id), "
                  "COALESCE((SELECT r.partial FROM analysis_runs r WHERE r.image_id = i.id "
                  "ORDER BY r.id DESC LIMIT 1), 0) "
                  "FROM images i ORDER BY i.id");
  if (!query.ok()) {
    return make_error<std::vector<ProjectImage>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "list images").message);
  }
  std::vector<ProjectImage> out;
  while (query.step()) {
    ProjectImage image;
    image.id = query.integer(0);
    image.path = query.text(1);
    image.sha256 = query.text(2);
    image.format = query.text(3);
    image.architecture = query.text(4);
    image.bits = static_cast<unsigned>(query.integer(5));
    image.endian = query.text(6);
    image.image_base = static_cast<std::uint64_t>(query.integer(7));
    image.entry_point = static_cast<std::uint64_t>(query.integer(8));
    image.file_size = static_cast<std::uint64_t>(query.integer(9));
    image.sections = static_cast<std::size_t>(query.integer(10));
    image.functions = static_cast<std::size_t>(query.integer(11));
    image.annotations = static_cast<std::size_t>(query.integer(12));
    image.analysis_partial = query.integer(13) != 0;
    out.push_back(std::move(image));
  }
  if (!query.done()) {
    return make_error<std::vector<ProjectImage>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "read images").message);
  }
  return out;
}

namespace {

constexpr std::size_t kMaxLocalKeyBytes = 64;
constexpr std::size_t kMaxLocalNameBytes = 128;
constexpr std::uint64_t kMaxLocalIndex = 1023;
constexpr std::uint64_t kMaxFrameOffset = 1ULL << 40;

bool is_identifier_char(char c, bool first) noexcept {
  const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
  const bool digit = c >= '0' && c <= '9';
  return letter || (digit && !first);
}

/// A C identifier of at most kMaxLocalNameBytes bytes.
bool local_name_valid(const std::string& name) noexcept {
  if (name.empty() || name.size() > kMaxLocalNameBytes) {
    return false;
  }
  for (std::size_t i = 0; i < name.size(); ++i) {
    if (!is_identifier_char(name[i], i == 0)) {
      return false;
    }
  }
  return true;
}

/// The declarator a stored local type is written around; the same text as kLocalTypeDeclarator
/// in donkey/ir/local_names.h, repeated here as the local key rules above are: the project
/// layer does not depend on the IR library to check a stored shape.
constexpr std::string_view kLocalTypeDeclaratorText = "__donkey_local_type__";
constexpr std::size_t kMaxLocalTypeBytes = 65536;

/// A stored local type template (see LocalType): non-empty, at most kMaxLocalTypeBytes bytes,
/// printable ASCII with no line break, and containing the declarator exactly once.
bool local_type_valid(const std::string& type) noexcept {
  if (type.empty() || type.size() > kMaxLocalTypeBytes) {
    return false;
  }
  std::size_t declarators = 0;
  for (std::size_t i = 0; i < type.size(); ++i) {
    const auto byte = static_cast<unsigned char>(type[i]);
    if (byte < 0x20U || byte >= 0x7fU) {
      return false;
    }
    if (i + kLocalTypeDeclaratorText.size() <= type.size() &&
        std::string_view(type).substr(i, kLocalTypeDeclaratorText.size()) ==
            kLocalTypeDeclaratorText) {
      ++declarators;
      i += kLocalTypeDeclaratorText.size() - 1;
    }
  }
  return declarators == 1;
}

}  // namespace

bool local_variable_key_valid(const std::string& variable) noexcept {
  if (variable.size() > kMaxLocalKeyBytes) {
    return false;
  }
  if (variable.rfind("arg:", 0) == 0) {
    std::uint64_t index = 0;
    return parse_decimal(variable.substr(4), index) && index <= kMaxLocalIndex;
  }
  if (variable.rfind("frame:", 0) == 0) {
    const std::string rest = variable.substr(6);
    const std::size_t colon = rest.find(':');
    if (colon == std::string::npos || colon == 0 || colon > 16) {
      return false;
    }
    for (std::size_t i = 0; i < colon; ++i) {
      const char c = rest[i];
      const bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
      if (!alnum) {
        return false;
      }
    }
    std::string digits = rest.substr(colon + 1);
    const bool negative = !digits.empty() && digits[0] == '-';
    if (negative) {
      digits.erase(0, 1);
    }
    std::uint64_t magnitude = 0;
    if (!parse_decimal(digits, magnitude) || magnitude > kMaxFrameOffset) {
      return false;
    }
    // "-0" is not a canonical offset, so each offset has exactly one text.
    return !(negative && magnitude == 0);
  }
  if (variable.rfind("reg:", 0) == 0) {
    // A register name (G12-T3): 1 to 16 letters or digits. The underscore is not allowed, so
    // a var_N temporary can never be a key: its number is lifter allocation order.
    const std::string rest = variable.substr(4);
    if (rest.empty() || rest.size() > 16) {
      return false;
    }
    for (const char c : rest) {
      const bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
      if (!alnum) {
        return false;
      }
    }
    return true;
  }
  return false;
}

Result<void> Project::set_local_name(std::int64_t image_id, std::uint64_t function_address,
                                     const std::string& variable, const std::string& name) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  if (!fits_storage(function_address)) {
    return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                           "local function address does not fit the storage integer range",
                           function_address);
  }
  if (!local_variable_key_valid(variable)) {
    return make_void_error(
        Status::InvalidInput, "project.local_key_invalid",
        "local key must be arg:<index>, frame:<base register>:<offset> or reg:<register>");
  }
  if (!name.empty() && !local_name_valid(name)) {
    return make_void_error(Status::InvalidInput, "project.local_name_invalid",
                           "local name must be a C identifier of at most 128 bytes");
  }

  sqlite3* db = impl_->db;
  if (name.empty()) {
    Statement remove(db,
                     "DELETE FROM local_names WHERE image_id = ?1 AND function_address = ?2 "
                     "AND variable = ?3");
    remove.bind(1, image_id);
    remove.bind(2, static_cast<std::int64_t>(function_address));
    remove.bind(3, variable);
    if (!remove.execute_statement()) {
      return make_void_error(
          Status::InternalError, "project.local_name_delete_failed",
          storage_error(db, "project.local_name_delete_failed", "delete local name").message);
    }
    return Result<void>();
  }

  {
    Statement check(db, "SELECT 1 FROM images WHERE id = ?1");
    check.bind(1, image_id);
    if (!check.ok() || !check.step()) {
      if (!check.done()) {
        return make_void_error(
            Status::InternalError, "project.query_failed",
            storage_error(db, "project.query_failed", "lookup image for local name").message);
      }
      return make_void_error(Status::InvalidInput, "project.image_not_found",
                             "no image with id " + std::to_string(image_id));
    }
  }

  Statement upsert(db,
                   "INSERT INTO local_names(image_id, function_address, variable, name) "
                   "VALUES(?1, ?2, ?3, ?4) ON CONFLICT(image_id, function_address, variable) "
                   "DO UPDATE SET name = excluded.name, updated_at = datetime('now')");
  upsert.bind(1, image_id);
  upsert.bind(2, static_cast<std::int64_t>(function_address));
  upsert.bind(3, variable);
  upsert.bind(4, name);
  if (!upsert.execute_statement()) {
    return make_void_error(
        Status::InternalError, "project.local_name_write_failed",
        storage_error(db, "project.local_name_write_failed", "write local name").message);
  }
  return Result<void>();
}

Result<std::vector<LocalName>> Project::local_names(std::int64_t image_id) const {
  if (!is_open()) {
    return make_error<std::vector<LocalName>>(Status::InvalidInput, "project.not_open",
                                              "no project database is open");
  }
  Statement query(impl_->db,
                  "SELECT function_address, variable, name FROM local_names WHERE image_id = ?1 "
                  "ORDER BY function_address, variable");
  query.bind(1, image_id);
  if (!query.ok()) {
    return make_error<std::vector<LocalName>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "list local names").message);
  }
  std::vector<LocalName> out;
  while (query.step()) {
    LocalName entry;
    entry.function_address = static_cast<std::uint64_t>(query.integer(0));
    entry.variable = query.text(1);
    entry.name = query.text(2);
    if (!local_variable_key_valid(entry.variable) || !local_name_valid(entry.name)) {
      return make_error<std::vector<LocalName>>(Status::CorruptProject,
                                                "project.local_name_invalid",
                                                "local name row has an invalid key or name");
    }
    out.push_back(std::move(entry));
  }
  if (!query.done()) {
    return make_error<std::vector<LocalName>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "read local names").message);
  }
  return out;
}

Result<void> Project::set_local_type(std::int64_t image_id, std::uint64_t function_address,
                                     const std::string& variable, const std::string& type) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  if (!fits_storage(function_address)) {
    return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                           "local function address does not fit the storage integer range",
                           function_address);
  }
  if (!local_variable_key_valid(variable)) {
    return make_void_error(
        Status::InvalidInput, "project.local_key_invalid",
        "local key must be arg:<index>, frame:<base register>:<offset> or reg:<register>");
  }
  if (!type.empty() && variable.rfind("reg:", 0) == 0) {
    return make_void_error(Status::InvalidInput, "project.local_type_unsupported",
                           "a register local (reg:<register>) can be named but not typed yet");
  }
  if (!type.empty() && !local_type_valid(type)) {
    return make_void_error(
        Status::InvalidInput, "project.local_type_invalid",
        "local type must be a declaration around " + std::string(kLocalTypeDeclaratorText));
  }

  sqlite3* db = impl_->db;
  if (type.empty()) {
    Statement remove(db,
                     "DELETE FROM local_types WHERE image_id = ?1 AND function_address = ?2 "
                     "AND variable = ?3");
    remove.bind(1, image_id);
    remove.bind(2, static_cast<std::int64_t>(function_address));
    remove.bind(3, variable);
    if (!remove.execute_statement()) {
      return make_void_error(
          Status::InternalError, "project.local_type_delete_failed",
          storage_error(db, "project.local_type_delete_failed", "delete local type").message);
    }
    return Result<void>();
  }

  {
    Statement check(db, "SELECT 1 FROM images WHERE id = ?1");
    check.bind(1, image_id);
    if (!check.ok() || !check.step()) {
      if (!check.done()) {
        return make_void_error(
            Status::InternalError, "project.query_failed",
            storage_error(db, "project.query_failed", "lookup image for local type").message);
      }
      return make_void_error(Status::InvalidInput, "project.image_not_found",
                             "no image with id " + std::to_string(image_id));
    }
  }

  Statement upsert(db,
                   "INSERT INTO local_types(image_id, function_address, variable, type) "
                   "VALUES(?1, ?2, ?3, ?4) ON CONFLICT(image_id, function_address, variable) "
                   "DO UPDATE SET type = excluded.type, updated_at = datetime('now')");
  upsert.bind(1, image_id);
  upsert.bind(2, static_cast<std::int64_t>(function_address));
  upsert.bind(3, variable);
  upsert.bind(4, type);
  if (!upsert.execute_statement()) {
    return make_void_error(
        Status::InternalError, "project.local_type_write_failed",
        storage_error(db, "project.local_type_write_failed", "write local type").message);
  }
  return Result<void>();
}

Result<std::vector<LocalType>> Project::local_types(std::int64_t image_id) const {
  if (!is_open()) {
    return make_error<std::vector<LocalType>>(Status::InvalidInput, "project.not_open",
                                              "no project database is open");
  }
  Statement query(impl_->db,
                  "SELECT function_address, variable, type FROM local_types WHERE image_id = ?1 "
                  "ORDER BY function_address, variable");
  query.bind(1, image_id);
  if (!query.ok()) {
    return make_error<std::vector<LocalType>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "list local types").message);
  }
  std::vector<LocalType> out;
  while (query.step()) {
    LocalType entry;
    entry.function_address = static_cast<std::uint64_t>(query.integer(0));
    entry.variable = query.text(1);
    entry.type = query.text(2);
    if (!local_variable_key_valid(entry.variable) || !local_type_valid(entry.type)) {
      return make_error<std::vector<LocalType>>(Status::CorruptProject,
                                                "project.local_type_invalid",
                                                "local type row has an invalid key or type");
    }
    out.push_back(std::move(entry));
  }
  if (!query.done()) {
    return make_error<std::vector<LocalType>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "read local types").message);
  }
  return out;
}

Result<void> Project::set_annotation(std::int64_t image_id, AnnotationKind kind,
                                     std::uint64_t address, const std::string& text) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  if (!fits_storage(address)) {
    return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                           "annotation address does not fit the storage integer range", address);
  }
  constexpr std::size_t kMaxAnnotationLength = 4096;
  if (text.size() > kMaxAnnotationLength) {
    return make_void_error(Status::InvalidInput, "project.annotation_too_long",
                           "annotation text exceeds 4096 bytes");
  }
  if (!text.empty() && !annotation_text_valid(kind, text)) {
    return make_void_error(Status::InvalidInput, "project.annotation_text_invalid",
                           "annotation text is not valid for this annotation kind");
  }
  if (text.empty()) {
    return clear_annotation(image_id, kind, address);
  }

  sqlite3* db = impl_->db;
  {
    Statement check(db, "SELECT 1 FROM images WHERE id = ?1");
    check.bind(1, image_id);
    if (!check.ok() || !check.step()) {
      if (!check.done()) {
        return make_void_error(
            Status::InternalError, "project.query_failed",
            storage_error(db, "project.query_failed", "lookup image for annotation").message);
      }
      return make_void_error(Status::InvalidInput, "project.image_not_found",
                             "no image with id " + std::to_string(image_id));
    }
  }

  Statement upsert(db,
                   "INSERT INTO annotations(image_id, kind, address, text) VALUES(?1, ?2, ?3, ?4) "
                   "ON CONFLICT(image_id, kind, address) DO UPDATE SET text = excluded.text, "
                   "updated_at = datetime('now')");
  upsert.bind(1, image_id);
  upsert.bind(2, std::string(annotation_kind_name(kind)));
  upsert.bind(3, static_cast<std::int64_t>(address));
  upsert.bind(4, text);
  if (!upsert.execute_statement()) {
    return make_void_error(
        Status::InternalError, "project.annotation_write_failed",
        storage_error(db, "project.annotation_write_failed", "write annotation").message);
  }
  return Result<void>();
}

Result<void> Project::clear_annotation(std::int64_t image_id, AnnotationKind kind,
                                       std::uint64_t address) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  if (!fits_storage(address)) {
    return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                           "annotation address does not fit the storage integer range", address);
  }
  Statement remove(impl_->db,
                   "DELETE FROM annotations WHERE image_id = ?1 AND kind = ?2 AND address = ?3");
  remove.bind(1, image_id);
  remove.bind(2, std::string(annotation_kind_name(kind)));
  remove.bind(3, static_cast<std::int64_t>(address));
  if (!remove.execute_statement()) {
    return make_void_error(
        Status::InternalError, "project.annotation_delete_failed",
        storage_error(impl_->db, "project.annotation_delete_failed", "delete annotation").message);
  }
  return Result<void>();
}

Result<std::vector<Annotation>> Project::annotations(std::int64_t image_id) const {
  if (!is_open()) {
    return make_error<std::vector<Annotation>>(Status::InvalidInput, "project.not_open",
                                               "no project database is open");
  }
  Statement query(impl_->db,
                  "SELECT kind, address, text FROM annotations WHERE image_id = ?1 "
                  "ORDER BY address, kind");
  query.bind(1, image_id);
  if (!query.ok()) {
    return make_error<std::vector<Annotation>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "list annotations").message);
  }
  std::vector<Annotation> out;
  while (query.step()) {
    const std::string kind = query.text(0);
    Annotation annotation;
    if (kind == "rename") {
      annotation.kind = AnnotationKind::Rename;
    } else if (kind == "comment") {
      annotation.kind = AnnotationKind::Comment;
    } else if (kind == "function") {
      annotation.kind = AnnotationKind::FunctionStart;
    } else if (kind == "bookmark") {
      annotation.kind = AnnotationKind::Bookmark;
    } else if (kind == "code") {
      annotation.kind = AnnotationKind::CodeStart;
    } else if (kind == "data") {
      annotation.kind = AnnotationKind::DataRange;
    } else {
      return make_error<std::vector<Annotation>>(
          Status::CorruptProject, "project.annotation_kind_invalid",
          "annotation row has an unknown kind '" + kind + "'");
    }
    annotation.address = static_cast<std::uint64_t>(query.integer(1));
    annotation.text = query.text(2);
    out.push_back(std::move(annotation));
  }
  if (!query.done()) {
    return make_error<std::vector<Annotation>>(
        Status::InternalError, "project.query_failed",
        storage_error(impl_->db, "project.query_failed", "read annotations").message);
  }
  return out;
}

Result<TypeTable> Project::types() const {
  if (!is_open()) {
    return make_error<TypeTable>(Status::InvalidInput, "project.not_open",
                                 "no project database is open");
  }
  sqlite3* db = impl_->db;
  Statement rows(db,
                 "SELECT id, kind, name, provenance, size, is_signed, count, target, variadic, "
                 "count_known, alignment, local, complete, typedef_named, library "
                 "FROM types ORDER BY id");
  if (!rows.ok()) {
    return make_error<TypeTable>(Status::InternalError, "project.query_failed",
                                 storage_error(db, "project.query_failed", "read types").message);
  }
  std::vector<TypeDefinition> definitions;
  while (rows.step()) {
    const std::int64_t kind = rows.integer(1);
    const std::int64_t provenance = rows.integer(3);
    if (kind < 0 || kind > 9 || provenance < 0 || provenance > 4) {
      return make_error<TypeTable>(Status::CorruptProject, "project.type_corrupt",
                                   "a stored type has an unknown kind or provenance");
    }
    TypeDefinition definition;
    definition.id = TypeId(static_cast<std::uint64_t>(rows.integer(0)));
    definition.kind = static_cast<TypeKind>(kind);
    definition.name = rows.text(2);
    definition.provenance = static_cast<TypeProvenance>(provenance);
    definition.size = static_cast<std::uint64_t>(rows.integer(4));
    definition.is_signed = rows.integer(5) != 0;
    definition.count = static_cast<std::uint64_t>(rows.integer(6));
    definition.target = TypeId(static_cast<std::uint64_t>(rows.integer(7)));
    definition.variadic = rows.integer(8) != 0;
    definition.count_known = rows.integer(9) != 0;
    definition.alignment = static_cast<std::uint64_t>(rows.integer(10));
    definition.local = rows.integer(11) != 0;
    definition.complete = rows.integer(12) != 0;
    definition.typedef_named = rows.integer(13) != 0;
    definition.library = rows.integer(14);
    definitions.push_back(std::move(definition));
  }
  if (!rows.done()) {
    return make_error<TypeTable>(Status::InternalError, "project.query_failed",
                                 storage_error(db, "project.query_failed", "read types").message);
  }

  TypeTable table;
  for (TypeDefinition& definition : definitions) {
    Statement fields(db,
                     "SELECT name, offset, field_type, bit_offset, bit_size, padding FROM "
                     "type_fields "
                     "WHERE type_id = ?1 ORDER BY ordinal");
    fields.bind(1, static_cast<std::int64_t>(definition.id.value()));
    while (fields.ok() && fields.step()) {
      TypeField field;
      field.name = fields.text(0);
      field.offset = static_cast<std::uint64_t>(fields.integer(1));
      field.type = TypeId(static_cast<std::uint64_t>(fields.integer(2)));
      field.bit_offset = static_cast<std::uint8_t>(fields.integer(3));
      field.bit_size = static_cast<std::uint8_t>(fields.integer(4));
      field.padding = fields.integer(5) != 0;
      definition.fields.push_back(std::move(field));
    }
    if (!fields.ok() || !fields.done()) {
      return make_error<TypeTable>(
          Status::InternalError, "project.query_failed",
          storage_error(db, "project.query_failed", "read type fields").message);
    }
    Statement enumerators(db,
                          "SELECT name, value FROM type_enumerators WHERE type_id = ?1 "
                          "ORDER BY ordinal");
    enumerators.bind(1, static_cast<std::int64_t>(definition.id.value()));
    while (enumerators.ok() && enumerators.step()) {
      definition.enumerators.push_back(TypeEnumerator{enumerators.text(0), enumerators.integer(1)});
    }
    if (!enumerators.ok() || !enumerators.done()) {
      return make_error<TypeTable>(
          Status::InternalError, "project.query_failed",
          storage_error(db, "project.query_failed", "read type enumerators").message);
    }
    table.put(std::move(definition));
  }
  return table;
}

namespace {

/// Checks `table` and writes it over the stored types, inside a transaction the caller holds.
/// Types that are no longer in the table go, with their members and applications.
Result<void> write_type_rows(sqlite3* db, const TypeTable& table) {
  if (auto valid = table.validate(); !valid) {
    return make_void_error(valid.diagnostic().status, valid.diagnostic().code,
                           valid.diagnostic().message);
  }
  const std::vector<TypeDefinition> definitions = table.list();
  for (const TypeDefinition& definition : definitions) {
    if (!fits_storage(definition.id.value()) || !definition.id.valid() ||
        !fits_storage(definition.size) || !fits_storage(definition.count) ||
        !fits_storage(definition.alignment)) {
      return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                             "a type's id or size does not fit the storage integer range");
    }
  }
  auto fail = [&](std::string code, const std::string& context) {
    return make_void_error(Status::InternalError, std::move(code),
                           storage_error(db, code, context).message);
  };

  // Types that are no longer in the table go; their members and applications go with them.
  std::vector<std::int64_t> stored;
  {
    Statement ids(db, "SELECT id FROM types");
    while (ids.ok() && ids.step()) {
      stored.push_back(ids.integer(0));
    }
    if (!ids.ok() || !ids.done()) {
      return fail("project.query_failed", "read stored type ids");
    }
  }
  for (const std::int64_t id : stored) {
    if (table.find(TypeId(static_cast<std::uint64_t>(id))) != nullptr) {
      continue;
    }
    Statement remove(db, "DELETE FROM types WHERE id = ?1");
    remove.bind(1, id);
    if (!remove.execute_statement()) {
      return fail("project.type_delete_failed", "remove a type");
    }
  }

  // Upsert, not replace: REPLACE would delete the row and cascade its applications away.
  for (const TypeDefinition& definition : definitions) {
    {
      Statement upsert(db,
                       "INSERT INTO types(id, kind, name, provenance, size, is_signed, count, "
                       "target, variadic, count_known, alignment, local, complete, typedef_named, "
                       "library) "
                       "VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14, ?15) "
                       "ON CONFLICT(id) DO UPDATE SET kind = excluded.kind, name = excluded.name, "
                       "provenance = excluded.provenance, size = excluded.size, "
                       "is_signed = excluded.is_signed, count = excluded.count, "
                       "target = excluded.target, variadic = excluded.variadic, "
                       "count_known = excluded.count_known, alignment = excluded.alignment, "
                       "local = excluded.local, complete = excluded.complete, "
                       "typedef_named = excluded.typedef_named, library = excluded.library");
      upsert.bind(1, static_cast<std::int64_t>(definition.id.value()));
      upsert.bind(2, static_cast<std::int64_t>(definition.kind));
      upsert.bind(3, definition.name);
      upsert.bind(4, static_cast<std::int64_t>(definition.provenance));
      upsert.bind(5, static_cast<std::int64_t>(definition.size));
      upsert.bind(6, static_cast<std::int64_t>(definition.is_signed ? 1 : 0));
      upsert.bind(7, static_cast<std::int64_t>(definition.count));
      upsert.bind(8, static_cast<std::int64_t>(definition.target.value()));
      upsert.bind(9, static_cast<std::int64_t>(definition.variadic ? 1 : 0));
      upsert.bind(10, static_cast<std::int64_t>(definition.count_known ? 1 : 0));
      upsert.bind(11, static_cast<std::int64_t>(definition.alignment));
      upsert.bind(12, static_cast<std::int64_t>(definition.local ? 1 : 0));
      upsert.bind(13, static_cast<std::int64_t>(definition.complete ? 1 : 0));
      upsert.bind(14, static_cast<std::int64_t>(definition.typedef_named ? 1 : 0));
      upsert.bind(15, definition.library);
      if (!upsert.execute_statement()) {
        return fail("project.type_write_failed", "write a type");
      }
    }
    {
      Statement clear_fields(db, "DELETE FROM type_fields WHERE type_id = ?1");
      clear_fields.bind(1, static_cast<std::int64_t>(definition.id.value()));
      if (!clear_fields.execute_statement()) {
        return fail("project.type_write_failed", "clear type members");
      }
      Statement clear_enumerators(db, "DELETE FROM type_enumerators WHERE type_id = ?1");
      clear_enumerators.bind(1, static_cast<std::int64_t>(definition.id.value()));
      if (!clear_enumerators.execute_statement()) {
        return fail("project.type_write_failed", "clear type enumerators");
      }
    }
    for (std::size_t ordinal = 0; ordinal < definition.fields.size(); ++ordinal) {
      const TypeField& field = definition.fields[ordinal];
      Statement insert(db,
                       "INSERT INTO type_fields(type_id, ordinal, name, offset, field_type, "
                       "bit_offset, bit_size, padding) VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)");
      insert.bind(1, static_cast<std::int64_t>(definition.id.value()));
      insert.bind(2, static_cast<std::int64_t>(ordinal));
      insert.bind(3, field.name);
      insert.bind(4, static_cast<std::int64_t>(field.offset));
      insert.bind(5, static_cast<std::int64_t>(field.type.value()));
      insert.bind(6, static_cast<std::int64_t>(field.bit_offset));
      insert.bind(7, static_cast<std::int64_t>(field.bit_size));
      insert.bind(8, static_cast<std::int64_t>(field.padding ? 1 : 0));
      if (!insert.execute_statement()) {
        return fail("project.type_write_failed", "write a type member");
      }
    }
    for (std::size_t ordinal = 0; ordinal < definition.enumerators.size(); ++ordinal) {
      const TypeEnumerator& enumerator = definition.enumerators[ordinal];
      Statement insert(db,
                       "INSERT INTO type_enumerators(type_id, ordinal, name, value) "
                       "VALUES(?1, ?2, ?3, ?4)");
      insert.bind(1, static_cast<std::int64_t>(definition.id.value()));
      insert.bind(2, static_cast<std::int64_t>(ordinal));
      insert.bind(3, enumerator.name);
      insert.bind(4, enumerator.value);
      if (!insert.execute_statement()) {
        return fail("project.type_write_failed", "write a type enumerator");
      }
    }
  }
  return Result<void>();
}

}  // namespace

Result<void> Project::replace_types(const TypeTable& table) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  if (sqlite3_get_autocommit(db) == 0) {
    return write_type_rows(db, table);
  }
  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_void_error(Status::InternalError, "project.transaction_failed",
                           storage_error(db, "project.transaction_failed", "begin types").message);
  }
  if (auto written = write_type_rows(db, table); !written) {
    execute(db, "ROLLBACK");
    return written;
  }
  if (!execute(db, "COMMIT")) {
    const Diagnostic failed = storage_error(db, "project.transaction_failed", "commit types");
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, "project.transaction_failed", failed.message);
  }
  return Result<void>();
}

Result<std::vector<TypeApplication>> Project::type_applications(std::int64_t image_id) const {
  if (!is_open()) {
    return make_error<std::vector<TypeApplication>>(Status::InvalidInput, "project.not_open",
                                                    "no project database is open");
  }
  sqlite3* db = impl_->db;
  Statement rows(db,
                 "SELECT kind, address, type_id, source FROM type_applications WHERE image_id = ?1 "
                 "ORDER BY address, kind");
  rows.bind(1, image_id);
  if (!rows.ok()) {
    return make_error<std::vector<TypeApplication>>(
        Status::InternalError, "project.query_failed",
        storage_error(db, "project.query_failed", "read type applications").message);
  }
  std::vector<TypeApplication> out;
  while (rows.step()) {
    TypeApplication application;
    application.kind = static_cast<TypeApplicationKind>(rows.integer(0));
    application.address = static_cast<std::uint64_t>(rows.integer(1));
    application.type_id = TypeId(static_cast<std::uint64_t>(rows.integer(2)));
    const std::int64_t source = rows.integer(3);
    application.source =
        source >= 0 && source <= 4 ? static_cast<TypeProvenance>(source) : TypeProvenance::User;
    out.push_back(application);
  }
  if (!rows.done()) {
    return make_error<std::vector<TypeApplication>>(
        Status::InternalError, "project.query_failed",
        storage_error(db, "project.query_failed", "read type applications").message);
  }
  return out;
}

Result<void> Project::set_type_application(std::int64_t image_id, TypeApplicationKind kind,
                                           std::uint64_t address, TypeId type_id,
                                           TypeProvenance source,
                                           std::optional<TypeProvenance>* kept) {
  if (kept != nullptr) {
    kept->reset();
  }
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  if (sqlite3_get_autocommit(impl_->db) != 0) {
    // The checks below (the type, the source already stored) and the write are one transaction,
    // so another connection cannot change what was checked before the write.
    return write_transaction(
        [&] { return set_type_application(image_id, kind, address, type_id, source, kept); });
  }
  if (!fits_storage(address)) {
    return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                           "address does not fit the storage integer range", address);
  }
  sqlite3* db = impl_->db;
  if (!type_id.valid()) {
    Statement remove(
        db, "DELETE FROM type_applications WHERE image_id = ?1 AND address = ?2 AND kind = ?3");
    remove.bind(1, image_id);
    remove.bind(2, static_cast<std::int64_t>(address));
    remove.bind(3, static_cast<std::int64_t>(kind));
    if (!remove.execute_statement()) {
      return make_void_error(
          Status::InternalError, "project.type_application_failed",
          storage_error(db, "project.type_application_failed", "remove a type application")
              .message);
    }
    return Result<void>();
  }
  {
    Statement type_check(db, "SELECT 1 FROM types WHERE id = ?1");
    type_check.bind(1, static_cast<std::int64_t>(type_id.value()));
    if (!type_check.ok() || !type_check.step()) {
      if (!type_check.done()) {
        return make_void_error(Status::InternalError, "project.query_failed",
                               "look up the type for an application");
      }
      return make_void_error(Status::InvalidInput, "project.type_not_found",
                             "no type with id " + std::to_string(type_id.value()));
    }
  }
  if (kind == TypeApplicationKind::FunctionPrototype) {
    auto table = types();
    if (!table) {
      return make_void_error(table.diagnostic().status, table.diagnostic().code,
                             table.diagnostic().message);
    }
    if (!table.value().names_function(type_id)) {
      return make_void_error(Status::InvalidInput, "project.type_not_function",
                             "type " + std::to_string(type_id.value()) +
                                 " is not a function type, so it cannot be a prototype");
    }
  }
  Statement image_check(db, "SELECT 1 FROM images WHERE id = ?1");
  image_check.bind(1, image_id);
  if (!image_check.ok() || !image_check.step()) {
    if (!image_check.done()) {
      return make_void_error(Status::InternalError, "project.query_failed",
                             "look up the image for an application");
    }
    return make_void_error(Status::InvalidInput, "project.image_not_found",
                           "no image with id " + std::to_string(image_id));
  }
  // A library application never replaces one the user, DWARF or a PDB made (G22-T3); any other
  // source replaces a library one.
  if (source == TypeProvenance::Library) {
    Statement current(db,
                      "SELECT source FROM type_applications WHERE image_id = ?1 AND address = ?2 "
                      "AND kind = ?3");
    current.bind(1, image_id);
    current.bind(2, static_cast<std::int64_t>(address));
    current.bind(3, static_cast<std::int64_t>(kind));
    if (!current.ok()) {
      return make_void_error(Status::InternalError, "project.query_failed",
                             "read the existing type application");
    }
    if (current.step()) {
      if (current.integer(0) != static_cast<std::int64_t>(TypeProvenance::Library)) {
        if (kept != nullptr) {
          const std::int64_t stored = current.integer(0);
          *kept = stored >= 0 && stored <= 4 ? static_cast<TypeProvenance>(stored)
                                             : TypeProvenance::User;
        }
        return Result<void>();  // kept: another source's application
      }
    } else if (!current.done()) {
      return make_void_error(Status::InternalError, "project.query_failed",
                             "read the existing type application");
    }
  }
  Statement insert(db,
                   "INSERT OR REPLACE INTO type_applications(image_id, address, kind, type_id, "
                   "source) VALUES(?1, ?2, ?3, ?4, ?5)");
  insert.bind(1, image_id);
  insert.bind(2, static_cast<std::int64_t>(address));
  insert.bind(3, static_cast<std::int64_t>(kind));
  insert.bind(4, static_cast<std::int64_t>(type_id.value()));
  insert.bind(5, static_cast<std::int64_t>(source));
  if (!insert.execute_statement()) {
    return make_void_error(
        Status::InternalError, "project.type_application_failed",
        storage_error(db, "project.type_application_failed", "write a type application").message);
  }
  return Result<void>();
}

Result<void> Project::replace_local_names(std::int64_t image_id,
                                          const std::vector<LocalName>& names) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  for (const LocalName& entry : names) {
    if (!fits_storage(entry.function_address)) {
      return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                             "local function address does not fit the storage integer range",
                             entry.function_address);
    }
    if (!local_variable_key_valid(entry.variable)) {
      return make_void_error(
          Status::InvalidInput, "project.local_key_invalid",
          "local key must be arg:<index>, frame:<base register>:<offset> or reg:<register>");
    }
    if (!local_name_valid(entry.name)) {
      return make_void_error(Status::InvalidInput, "project.local_name_invalid",
                             "local name must be a C identifier of at most 128 bytes");
    }
  }
  {
    Statement check(db, "SELECT 1 FROM images WHERE id = ?1");
    check.bind(1, image_id);
    if (!check.ok() || !check.step()) {
      if (!check.done()) {
        return make_void_error(
            Status::InternalError, "project.query_failed",
            storage_error(db, "project.query_failed", "lookup image for local names").message);
      }
      return make_void_error(Status::InvalidInput, "project.image_not_found",
                             "no image with id " + std::to_string(image_id));
    }
  }

  // The names are replaced in one transaction. A repeated (function, key) pair is refused by the
  // primary key, and the rollback leaves the previous names in place.
  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin local names").message);
  }
  auto fail = [&](std::string code, const std::string& context) {
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, std::move(code),
                           storage_error(db, code, context).message);
  };
  {
    Statement remove(db, "DELETE FROM local_names WHERE image_id = ?1");
    remove.bind(1, image_id);
    if (!remove.execute_statement()) {
      return fail("project.local_name_delete_failed", "clear local names");
    }
  }
  for (const LocalName& entry : names) {
    Statement insert(db,
                     "INSERT INTO local_names(image_id, function_address, variable, name) "
                     "VALUES(?1, ?2, ?3, ?4)");
    insert.bind(1, image_id);
    insert.bind(2, static_cast<std::int64_t>(entry.function_address));
    insert.bind(3, entry.variable);
    insert.bind(4, entry.name);
    if (!insert.execute_statement()) {
      return fail("project.local_name_write_failed", "insert local name");
    }
  }
  if (!execute(db, "COMMIT")) {
    const std::string message =
        storage_error(db, "project.commit_failed", "commit local names").message;
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, "project.commit_failed", message);
  }
  return Result<void>();
}

Result<void> Project::replace_local_types(std::int64_t image_id,
                                          const std::vector<LocalType>& types) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  for (const LocalType& entry : types) {
    if (!fits_storage(entry.function_address)) {
      return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                             "local function address does not fit the storage integer range",
                             entry.function_address);
    }
    if (!local_variable_key_valid(entry.variable)) {
      return make_void_error(
          Status::InvalidInput, "project.local_key_invalid",
          "local key must be arg:<index>, frame:<base register>:<offset> or reg:<register>");
    }
    if (!local_type_valid(entry.type)) {
      return make_void_error(
          Status::InvalidInput, "project.local_type_invalid",
          "local type must be a declaration around " + std::string(kLocalTypeDeclaratorText));
    }
    if (entry.variable.rfind("reg:", 0) == 0) {
      return make_void_error(Status::InvalidInput, "project.local_type_unsupported",
                             "a register local (reg:<register>) can be named but not typed yet");
    }
  }
  {
    Statement check(db, "SELECT 1 FROM images WHERE id = ?1");
    check.bind(1, image_id);
    if (!check.ok() || !check.step()) {
      if (!check.done()) {
        return make_void_error(
            Status::InternalError, "project.query_failed",
            storage_error(db, "project.query_failed", "lookup image for local types").message);
      }
      return make_void_error(Status::InvalidInput, "project.image_not_found",
                             "no image with id " + std::to_string(image_id));
    }
  }

  // The types are replaced in one transaction, as the local names are: a repeated
  // (function, key) pair is refused by the primary key and the rollback keeps the previous set.
  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin local types").message);
  }
  auto fail = [&](std::string code, const std::string& context) {
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, std::move(code),
                           storage_error(db, code, context).message);
  };
  {
    Statement remove(db, "DELETE FROM local_types WHERE image_id = ?1");
    remove.bind(1, image_id);
    if (!remove.execute_statement()) {
      return fail("project.local_type_delete_failed", "clear local types");
    }
  }
  for (const LocalType& entry : types) {
    Statement insert(db,
                     "INSERT INTO local_types(image_id, function_address, variable, type) "
                     "VALUES(?1, ?2, ?3, ?4)");
    insert.bind(1, image_id);
    insert.bind(2, static_cast<std::int64_t>(entry.function_address));
    insert.bind(3, entry.variable);
    insert.bind(4, entry.type);
    if (!insert.execute_statement()) {
      return fail("project.local_type_write_failed", "insert local type");
    }
  }
  if (!execute(db, "COMMIT")) {
    const std::string message =
        storage_error(db, "project.commit_failed", "commit local types").message;
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, "project.commit_failed", message);
  }
  return Result<void>();
}

Result<void> Project::replace_annotations(std::int64_t image_id,
                                          const std::vector<Annotation>& annotations) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  for (const Annotation& annotation : annotations) {
    if (!fits_storage(annotation.address)) {
      return make_void_error(Status::InvalidInput, "project.value_out_of_range",
                             "annotation address does not fit the storage integer range",
                             annotation.address);
    }
    constexpr std::size_t kMaxAnnotationLength = 4096;
    if (annotation.text.size() > kMaxAnnotationLength) {
      return make_void_error(Status::InvalidInput, "project.annotation_too_long",
                             "annotation text exceeds 4096 bytes");
    }
    if (!annotation_text_valid(annotation.kind, annotation.text)) {
      return make_void_error(Status::InvalidInput, "project.annotation_text_invalid",
                             "annotation text is not valid for this annotation kind");
    }
  }
  {
    Statement check(db, "SELECT 1 FROM images WHERE id = ?1");
    check.bind(1, image_id);
    if (!check.ok() || !check.step()) {
      if (!check.done()) {
        return make_void_error(
            Status::InternalError, "project.query_failed",
            storage_error(db, "project.query_failed", "lookup image for annotations").message);
      }
      return make_void_error(Status::InvalidInput, "project.image_not_found",
                             "no image with id " + std::to_string(image_id));
    }
  }

  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin annotations").message);
  }
  auto fail = [&](std::string code, const std::string& context) {
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, std::move(code),
                           storage_error(db, code, context).message);
  };

  {
    Statement remove(db, "DELETE FROM annotations WHERE image_id = ?1");
    remove.bind(1, image_id);
    if (!remove.execute_statement()) {
      return fail("project.annotation_delete_failed", "clear annotations");
    }
  }
  for (const Annotation& annotation : annotations) {
    Statement insert(db,
                     "INSERT INTO annotations(image_id, kind, address, text) "
                     "VALUES(?1, ?2, ?3, ?4)");
    insert.bind(1, image_id);
    insert.bind(2, std::string(annotation_kind_name(annotation.kind)));
    insert.bind(3, static_cast<std::int64_t>(annotation.address));
    insert.bind(4, annotation.text);
    if (!insert.execute_statement()) {
      return fail("project.annotation_write_failed", "insert annotation");
    }
  }
  if (!execute(db, "COMMIT")) {
    const std::string message =
        storage_error(db, "project.commit_failed", "commit annotations").message;
    execute(db, "ROLLBACK");
    return make_void_error(Status::InternalError, "project.commit_failed", message);
  }
  return Result<void>();
}

Result<bool> Project::check_integrity() const {
  if (!is_open()) {
    return make_error<bool>(Status::InvalidInput, "project.not_open",
                            "no project database is open");
  }
  {
    Statement check(impl_->db, "PRAGMA integrity_check");
    if (!check.ok() || !check.step()) {
      return make_error<bool>(Status::CorruptProject, "project.integrity_failed",
                              "integrity_check did not return a result");
    }
    if (check.text(0) != "ok") {
      return false;
    }
  }
  Statement foreign_keys(impl_->db, "PRAGMA foreign_key_check");
  if (!foreign_keys.ok()) {
    return make_error<bool>(
        Status::CorruptProject, "project.integrity_failed",
        storage_error(impl_->db, "project.integrity_failed", "foreign keys").message);
  }
  return !foreign_keys.step();
}

namespace {

/// Copy the whole of `source` into `target` with SQLite's online backup API.
/// Retries briefly on SQLITE_BUSY/LOCKED; every other failure is returned.
Result<void> copy_database(sqlite3* source, sqlite3* target, const std::string& context) {
  sqlite3_backup* handle = sqlite3_backup_init(target, "main", source, "main");
  if (handle == nullptr) {
    return make_error<void>(Status::InternalError, "project.backup_failed",
                            storage_error(target, "project.backup_failed", context).message);
  }
  int code = SQLITE_OK;
  for (int attempt = 0; attempt < 1000; ++attempt) {
    code = sqlite3_backup_step(handle, -1);
    if (code != SQLITE_BUSY && code != SQLITE_LOCKED) {
      break;
    }
    sqlite3_sleep(10);
  }
  const int finish = sqlite3_backup_finish(handle);
  if (code != SQLITE_DONE || finish != SQLITE_OK) {
    return make_error<void>(Status::InternalError, "project.backup_failed",
                            context + ": " + std::string(sqlite3_errstr(code)) + " / " +
                                std::string(sqlite3_errstr(finish)));
  }
  return {};
}

}  // namespace

namespace {

ReplaceFaultHook& replace_fault_hook() {
  static ReplaceFaultHook hook;
  return hook;
}

/// True when the test fault hook asks the replacement to stop at `stage`,
/// simulating a process that dies there: nothing after the stage runs and no
/// cleanup happens.
bool fault_at(ReplaceStage stage) {
  const ReplaceFaultHook& hook = replace_fault_hook();
  return hook && hook(stage);
}

Result<void> replace_error(const std::string& code, const std::string& message) {
  return make_error<void>(Status::InternalError, code, message);
}

bool has_sqlite_header(const std::string& path) {
  static constexpr char kMagic[16] = {'S', 'Q', 'L', 'i', 't', 'e', ' ', 'f',
                                      'o', 'r', 'm', 'a', 't', ' ', '3', '\0'};
  std::ifstream in(path, std::ios::binary);
  char header[16] = {};
  in.read(header, sizeof(header));
  return in.gcount() == static_cast<std::streamsize>(sizeof(header)) &&
         std::memcmp(header, kMagic, sizeof(header)) == 0;
}

/// Make `path` self-contained before it is replaced: fold any committed WAL
/// frames into the main file and drop the WAL. Switching the journal mode
/// away from WAL needs exclusive access, so this also proves that no other
/// connection (in this or another process) still has the database open; if
/// one does, replacing the file would let that connection keep writing into a
/// WAL that SQLite would later replay onto the new file.
Result<void> quiesce_database(const std::string& path) {
  const std::string wal = path + "-wal";
  const std::string shm = path + "-shm";
  std::error_code ec;
  const bool had_wal = std::filesystem::exists(wal, ec);

  // Do not let SQLite open (and possibly rewrite the sidecars of) a file
  // that is not a database at all.
  if (!has_sqlite_header(path)) {
    if (had_wal) {
      return make_error<void>(Status::InvalidInput, "project.replace_failed",
                              "'" + path +
                                  "' is not a SQLite database but has a write-ahead log; "
                                  "refusing to replace it");
    }
    return {};  // An arbitrary file the caller chose to overwrite.
  }

  sqlite3* db = nullptr;
  if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READWRITE, nullptr) != SQLITE_OK) {
    if (db != nullptr) {
      sqlite3_close(db);
    }
    if (had_wal) {
      return replace_error("project.replace_failed",
                           "could not open '" + path + "' to fold its write-ahead log");
    }
    return {};  // Not a database we can open and no WAL to lose.
  }
  std::string mode;
  int code = SQLITE_OK;
  {
    Statement journal(db, "PRAGMA journal_mode=DELETE");
    if (journal.ok() && journal.step()) {
      mode = journal.text(0);
    }
    code = sqlite3_extended_errcode(db) & 0xFF;
  }
  sqlite3_close(db);

  if (mode != "delete") {
    if (code == SQLITE_NOTADB && !had_wal) {
      return {};
    }
    return make_error<void>(Status::InvalidInput, "project.replace_busy",
                            "'" + path +
                                "' is still open by another connection; close it before "
                                "replacing the database");
  }
  if (std::filesystem::exists(wal, ec)) {
    return make_error<void>(Status::InvalidInput, "project.replace_busy",
                            "'" + wal + "' remained after folding the write-ahead log");
  }
  // With the WAL gone the shared-memory index describes nothing; a stale one
  // must not be paired with the replacement file.
  std::filesystem::remove(shm, ec);
  return {};
}

#if !defined(_WIN32)
bool fsync_path(const std::string& path, bool directory) {
  const int fd = ::open(path.c_str(), directory ? O_RDONLY | O_DIRECTORY : O_RDWR);
  if (fd < 0) {
    return false;
  }
  const bool ok = ::fsync(fd) == 0;
  ::close(fd);
  return ok;
}
#endif

}  // namespace

void Project::set_migration_lock_hook_for_testing(std::function<void(int version)> hook) {
  migration_lock_hook_slot() = std::move(hook);
}

void Project::set_replace_fault_hook_for_testing(ReplaceFaultHook hook) {
  replace_fault_hook() = std::move(hook);
}

Result<void> Project::replace_file_atomically(const std::string& from, const std::string& to) {
  // Protocol, chosen so that an interruption at any point leaves either the
  // complete old database or the complete new one at `to`:
  //   1. quiesce `to` (fold and remove its WAL, prove exclusive access);
  //   2. flush `from` to stable storage;
  //   3. one atomic same-volume rename of `from` over `to`;
  //   4. flush the directory entry.
  // There is deliberately no two-step rename fallback and no staging of
  // sidecar files: either would open a window in which `to` is missing or is
  // separated from committed WAL content.
  std::error_code ec;
  if (std::filesystem::exists(to, ec)) {
    auto quiesced = quiesce_database(to);
    if (!quiesced) {
      return quiesced;
    }
  }
  if (fault_at(ReplaceStage::Quiesced)) {
    return replace_error("project.replace_interrupted", "fault injected after quiesce");
  }

#if defined(_WIN32)
  {
    const int from_len = MultiByteToWideChar(CP_UTF8, 0, from.c_str(), -1, nullptr, 0);
    const int to_len = MultiByteToWideChar(CP_UTF8, 0, to.c_str(), -1, nullptr, 0);
    if (from_len <= 0 || to_len <= 0) {
      return replace_error("project.replace_failed", "path is not valid UTF-8");
    }
    std::wstring from_w(static_cast<size_t>(from_len), L'\0');
    std::wstring to_w(static_cast<size_t>(to_len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, from.c_str(), -1, from_w.data(), from_len);
    MultiByteToWideChar(CP_UTF8, 0, to.c_str(), -1, to_w.data(), to_len);
    HANDLE handle = CreateFileW(from_w.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
      return replace_error("project.replace_failed", "could not open '" + from + "' to flush");
    }
    const BOOL flushed = FlushFileBuffers(handle);
    CloseHandle(handle);
    if (!flushed) {
      return replace_error("project.replace_failed", "could not flush '" + from + "'");
    }
    if (fault_at(ReplaceStage::Synced)) {
      return replace_error("project.replace_interrupted", "fault injected before rename");
    }
    if (!MoveFileExW(from_w.c_str(), to_w.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
      return replace_error("project.replace_failed", "could not replace '" + to + "' (error " +
                                                         std::to_string(GetLastError()) +
                                                         "); it was left unchanged");
    }
    if (fault_at(ReplaceStage::Renamed)) {
      return replace_error("project.replace_interrupted", "fault injected after rename");
    }
  }
#else
  if (!fsync_path(from, false)) {
    return replace_error("project.replace_failed", "could not flush '" + from + "'");
  }
  if (fault_at(ReplaceStage::Synced)) {
    return replace_error("project.replace_interrupted", "fault injected before rename");
  }
  if (::rename(from.c_str(), to.c_str()) != 0) {
    return replace_error(
        "project.replace_failed",
        "could not replace '" + to + "': " + std::strerror(errno) + "; it was left unchanged");
  }
  if (fault_at(ReplaceStage::Renamed)) {
    return replace_error("project.replace_interrupted", "fault injected after rename");
  }
  std::filesystem::path parent = std::filesystem::path(to).parent_path();
  if (parent.empty()) {
    parent = ".";
  }
  // The rename itself is complete; a failed directory flush only weakens
  // durability across power loss, so it is not reported as a failed replace.
  (void)fsync_path(parent.string(), true);
#endif
  return {};
}

namespace {

/// True when `a` and `b` name the same file, including through symlinks,
/// hard links and `..` components. A path that does not exist cannot alias.
bool same_file(const std::string& a, const std::string& b) {
  std::error_code ec;
  if (!std::filesystem::exists(a, ec) || !std::filesystem::exists(b, ec)) {
    return false;
  }
  const bool equivalent = std::filesystem::equivalent(a, b, ec);
  return !ec && equivalent;
}

}  // namespace

Result<void> Project::backup(const std::string& destination, bool overwrite) const {
  if (!is_open()) {
    return make_error<void>(Status::InvalidInput, "project.not_open",
                            "no project database is open");
  }
  std::error_code error;
  // Never back a project up over itself or its sidecars: the destination is
  // replaced while the source connection is open, regardless of `overwrite`.
  for (const char* suffix : {"", "-wal", "-shm", "-journal"}) {
    if (same_file(destination, impl_->path + suffix)) {
      return make_error<void>(
          Status::InvalidInput, "project.backup_is_source",
          "backup destination '" + destination + "' is the open project database");
    }
  }
  if (!overwrite && std::filesystem::exists(destination, error)) {
    return make_error<void>(Status::InvalidInput, "project.backup_exists",
                            "backup destination already exists: '" + destination + "'");
  }

  const std::string temporary = destination + ".backup-tmp";
  std::filesystem::remove(temporary, error);
  sqlite3* target = nullptr;
  const int opened = sqlite3_open_v2(temporary.c_str(), &target,
                                     SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
  if (opened != SQLITE_OK) {
    const std::string message = target != nullptr ? sqlite3_errmsg(target) : "unknown error";
    if (target != nullptr) {
      sqlite3_close(target);
    }
    std::filesystem::remove(temporary, error);
    return make_error<void>(Status::InternalError, "project.backup_failed",
                            "could not create backup '" + temporary + "': " + message);
  }

  const auto copied = copy_database(impl_->db, target, "could not copy project");
  sqlite3_close(target);
  if (!copied) {
    std::filesystem::remove(temporary, error);
    return copied;
  }

  auto replaced = replace_file_atomically(temporary, destination);
  if (!replaced) {
    std::filesystem::remove(temporary, error);
    return replaced;
  }
  return {};
}

Result<void> Project::restore(const std::string& database_path, const std::string& backup_path,
                              const CancellationToken& cancellation_token,
                              RestoreCommitHook commit_hook) {
  std::error_code error;
  if (!std::filesystem::exists(backup_path, error)) {
    return make_error<void>(Status::InvalidInput, "project.backup_missing",
                            "backup does not exist: '" + backup_path + "'");
  }

  sqlite3* source = nullptr;
  if (sqlite3_open_v2(backup_path.c_str(), &source, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
    const std::string message = source != nullptr ? sqlite3_errmsg(source) : "unknown error";
    if (source != nullptr) {
      sqlite3_close(source);
    }
    return make_error<void>(Status::CorruptProject, "project.backup_unreadable",
                            "could not read backup '" + backup_path + "': " + message);
  }

  auto close_source = [&]() {
    sqlite3_close(source);
    source = nullptr;
  };

  auto version = read_schema_version(source);
  if (!version) {
    close_source();
    return make_error<void>(version.diagnostic().status, version.diagnostic().code,
                            version.diagnostic().message);
  }
  if (version.value() <= 0 || version.value() > kProjectSchemaVersion) {
    close_source();
    return make_error<void>(
        version.value() > kProjectSchemaVersion ? Status::Unsupported : Status::CorruptProject,
        "project.backup_schema",
        "backup schema " + std::to_string(version.value()) + " is not a supported project schema");
  }
  {
    Statement tables(source,
                     "SELECT count(*) FROM sqlite_master WHERE type='table' AND name='images'");
    if (!tables.ok() || !tables.step() || tables.integer(0) != 1) {
      close_source();
      return make_error<void>(
          Status::CorruptProject, "project.backup_invalid",
          "backup is a database but not a Donkey project: '" + backup_path + "'");
    }
  }
  {
    Statement integrity(source, "PRAGMA integrity_check");
    if (!integrity.ok() || !integrity.step() || integrity.text(0) != "ok") {
      close_source();
      return make_error<void>(Status::CorruptProject, "project.backup_integrity",
                              "backup failed integrity_check: '" + backup_path + "'");
    }
  }

  if (cancellation_token.is_cancelled()) {
    close_source();
    return make_error<void>(Status::Cancelled, "io.cancelled",
                            "restore was cancelled before replacing database");
  }

  const std::string temporary = database_path + ".restore-tmp";
  std::filesystem::remove(temporary, error);
  sqlite3* target = nullptr;
  const int opened = sqlite3_open_v2(temporary.c_str(), &target,
                                     SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
  if (opened != SQLITE_OK) {
    const std::string message = target != nullptr ? sqlite3_errmsg(target) : "unknown error";
    if (target != nullptr) {
      sqlite3_close(target);
    }
    close_source();
    std::filesystem::remove(temporary, error);
    return make_error<void>(Status::InternalError, "project.restore_failed",
                            "could not create restore target '" + temporary + "': " + message);
  }

  const auto copied = copy_database(source, target, "could not copy backup");
  sqlite3_close(target);
  close_source();
  if (!copied) {
    std::filesystem::remove(temporary, error);
    return copied;
  }

  if (cancellation_token.is_cancelled()) {
    std::filesystem::remove(temporary, error);
    return make_error<void>(Status::Cancelled, "io.cancelled",
                            "restore was cancelled before replacing database");
  }

  Result<void> replaced;
  if (commit_hook) {
    replaced = commit_hook(temporary, database_path);
  } else {
    replaced = replace_file_atomically(temporary, database_path);
  }

  if (!replaced) {
    std::filesystem::remove(temporary, error);
    return replaced;
  }
  return {};
}

Result<std::vector<TypeLibraryRecord>> Project::type_libraries() const {
  if (!is_open()) {
    return make_error<std::vector<TypeLibraryRecord>>(Status::InvalidInput, "project.not_open",
                                                      "no project database is open");
  }
  sqlite3* db = impl_->db;
  Statement rows(db,
                 "SELECT id, library, library_version, architecture, platform, abi, data_model, "
                 "provides, body_sha256, added_types, collisions FROM type_libraries ORDER BY id");
  if (!rows.ok()) {
    return make_error<std::vector<TypeLibraryRecord>>(
        Status::InternalError, "project.query_failed",
        storage_error(db, "project.query_failed", "list type libraries").message);
  }
  std::vector<TypeLibraryRecord> out;
  while (rows.step()) {
    TypeLibraryRecord record;
    record.id = rows.integer(0);
    record.library = rows.text(1);
    record.library_version = rows.text(2);
    record.architecture = rows.text(3);
    record.platform = rows.text(4);
    record.abi = rows.text(5);
    record.data_model = rows.text(6);
    const std::string provides = rows.text(7);
    for (std::size_t at = 0; at < provides.size();) {
      const std::size_t end = std::min(provides.find('\n', at), provides.size());
      if (end > at) {
        record.provides.push_back(provides.substr(at, end - at));
      }
      at = end + 1;
    }
    record.body_sha256 = rows.text(8);
    record.added_types = static_cast<std::uint64_t>(rows.integer(9));
    record.collisions = static_cast<std::uint64_t>(rows.integer(10));
    out.push_back(std::move(record));
  }
  if (!rows.done()) {
    return make_error<std::vector<TypeLibraryRecord>>(
        Status::InternalError, "project.query_failed",
        storage_error(db, "project.query_failed", "list type libraries").message);
  }
  return out;
}

Result<std::int64_t> Project::load_type_library(
    const TypeLibraryRecord& record,
    const std::function<Result<TypeLibraryLoad>(const TypeTable& types, std::int64_t library_id)>&
        merge) {
  if (!is_open()) {
    return make_error<std::int64_t>(Status::InvalidInput, "project.not_open",
                                    "no project database is open");
  }
  for (const std::string& provider : record.provides) {
    if (provider.empty() ||
        provider.find_first_of(std::string_view("\n\0", 2)) != std::string::npos) {
      return make_error<std::int64_t>(
          Status::InvalidInput, "project.type_library_failed",
          "a provided library name is empty or has a line break or NUL");
    }
  }
  // Text is stored up to its first NUL, so a field with one would be stored as another value.
  for (const std::string* field :
       {&record.library, &record.library_version, &record.architecture, &record.platform,
        &record.abi, &record.data_model, &record.body_sha256}) {
    if (field->find('\0') != std::string::npos) {
      return make_error<std::int64_t>(Status::InvalidInput, "project.type_library_failed",
                                      "a type library field has a NUL byte");
    }
  }
  sqlite3* db = impl_->db;
  // The write lock is taken before anything is read: the stored types the merge starts from are
  // the ones the write replaces.
  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_error<std::int64_t>(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin a type library load").message);
  }
  // Rolled back on every way out but a commit, an exception from `merge` included.
  WriteTransaction transaction(db);
  const auto rollback = [&](Diagnostic diagnostic) {
    return Result<std::int64_t>(std::move(diagnostic));
  };
  const auto storage = [&](const char* code, const char* context) {
    return rollback(Diagnostic{Status::InternalError, code,
                               storage_error(db, code, context).message, std::nullopt});
  };
  std::string provides;
  for (const std::string& provider : record.provides) {
    provides += (provides.empty() ? "" : "\n") + provider;
  }
  std::int64_t id = 0;
  {
    Statement insert(db,
                     "INSERT INTO type_libraries(library, library_version, architecture, platform, "
                     "abi, data_model, provides, body_sha256, added_types, collisions) "
                     "VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, 0, 0)");
    insert.bind(1, record.library);
    insert.bind(2, record.library_version);
    insert.bind(3, record.architecture);
    insert.bind(4, record.platform);
    insert.bind(5, record.abi);
    insert.bind(6, record.data_model);
    insert.bind(7, provides);
    insert.bind(8, record.body_sha256);
    if (!insert.execute_statement()) {
      if (sqlite3_extended_errcode(db) == SQLITE_CONSTRAINT_UNIQUE) {
        return rollback(Diagnostic{Status::InvalidInput, "project.type_library_loaded",
                                   "this type library is already loaded into the project",
                                   std::nullopt});
      }
      return storage("project.type_library_failed", "record a type library");
    }
    id = sqlite3_last_insert_rowid(db);
  }
  auto stored = types();
  if (!stored) {
    return rollback(stored.diagnostic());
  }
  auto merged = merge(stored.value(), id);
  if (!merged) {
    return rollback(merged.diagnostic());
  }
  if (!fits_storage(merged.value().added_types) || !fits_storage(merged.value().collisions)) {
    return rollback(Diagnostic{Status::InvalidInput, "project.value_out_of_range",
                               "a type library count does not fit the storage integer range",
                               std::nullopt});
  }
  if (auto written = write_type_rows(db, merged.value().table); !written) {
    return rollback(written.diagnostic());
  }
  {
    Statement counts(db,
                     "UPDATE type_libraries SET added_types = ?1, collisions = ?2 WHERE id = ?3");
    counts.bind(1, static_cast<std::int64_t>(merged.value().added_types));
    counts.bind(2, static_cast<std::int64_t>(merged.value().collisions));
    counts.bind(3, id);
    if (!counts.execute_statement()) {
      return storage("project.type_library_failed", "record a type library's counts");
    }
  }
  if (!transaction.commit()) {
    return storage("project.transaction_failed", "commit a type library load");
  }
  return id;
}

Result<void> Project::write_transaction(const std::function<Result<void>()>& work) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  if (sqlite3_get_autocommit(db) == 0) {
    return work();  // inside this connection's open transaction
  }
  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin a write transaction").message);
  }
  WriteTransaction transaction(db);
  if (auto done = work(); !done) {
    return done;
  }
  if (!transaction.commit()) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "commit a write transaction").message);
  }
  return Result<void>();
}

Result<void> Project::read_transaction(const std::function<Result<void>()>& work) const {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  if (sqlite3_get_autocommit(db) == 0) {
    return work();
  }
  if (!execute(db, "BEGIN DEFERRED")) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "begin a read transaction").message);
  }
  WriteTransaction transaction(db);
  if (auto done = work(); !done) {
    return done;
  }
  if (!transaction.commit()) {
    return make_void_error(
        Status::InternalError, "project.transaction_failed",
        storage_error(db, "project.transaction_failed", "finish a read transaction").message);
  }
  return Result<void>();
}

Result<void> Project::update_types(
    const std::function<Result<TypeTable>(const TypeTable& types)>& update) {
  if (!is_open()) {
    return make_void_error(Status::InvalidInput, "project.not_open", "no project database is open");
  }
  sqlite3* db = impl_->db;
  // The write lock is taken before the types are read, so the table `update` starts from is the
  // one the write replaces: a library loaded meanwhile is not lost.
  if (!execute(db, "BEGIN IMMEDIATE")) {
    return make_void_error(Status::InternalError, "project.transaction_failed",
                           storage_error(db, "project.transaction_failed", "begin types").message);
  }
  WriteTransaction transaction(db);
  auto stored = types();
  if (!stored) {
    return make_void_error(stored.diagnostic().status, stored.diagnostic().code,
                           stored.diagnostic().message);
  }
  auto updated = update(stored.value());
  if (!updated) {
    return make_void_error(updated.diagnostic().status, updated.diagnostic().code,
                           updated.diagnostic().message);
  }
  if (auto written = write_type_rows(db, updated.value()); !written) {
    return written;
  }
  if (!transaction.commit()) {
    return make_void_error(Status::InternalError, "project.transaction_failed",
                           storage_error(db, "project.transaction_failed", "commit types").message);
  }
  return Result<void>();
}

}  // namespace donkey
