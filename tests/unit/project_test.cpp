#include <gtest/gtest.h>
#include <sqlite3.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "donkey/analysis/analysis.h"
#include "donkey/binary/debug_info.h"
#include "donkey/binary/image.h"
#include "donkey/project/cdecl.h"
#include "donkey/project/project.h"
#include "donkey/project/types.h"
#include "test_io.h"

namespace {

/// What version 9 added, removed again, so a file reads as version 8 wrote it.
constexpr const char* kDowngradeV9ToV8 =
    "DROP TABLE IF EXISTS local_types; ALTER TABLE type_applications DROP COLUMN source; DROP "
    "TABLE type_libraries; "
    "ALTER TABLE types DROP COLUMN complete; ALTER TABLE types DROP COLUMN typedef_named; "
    "ALTER TABLE types DROP COLUMN library; ";

/// The parser's options for System V x86-64, the target whose layouts these tests check.
donkey::CDeclarationOptions sysv_options() {
  donkey::CDeclarationOptions options;
  options.bit_fields = donkey::CBitFieldLayout::SystemV;
  options.long_double_size = 16;
  return options;
}

using donkey::AnalysisResult;
using donkey::LoadedBinary;
using donkey::Project;

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

std::uint64_t current_process_id() {
#if defined(_WIN32)
  return static_cast<std::uint64_t>(GetCurrentProcessId());
#else
  return static_cast<std::uint64_t>(getpid());
#endif
}

/// Unique database path that removes itself and its SQLite sidecars.
class TempPath {
 public:
  explicit TempPath(const std::string& name) {
    // CTest runs each test in its own process, possibly in parallel, so the
    // name must be unique across processes, not only within one.
    static std::uint64_t counter = 0;
    const auto unique = std::to_string(current_process_id()) + "-" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    path_ = std::filesystem::temp_directory_path() /
            ("donkey-" + name + "-" + unique + "-" + std::to_string(++counter) + ".db");
  }
  ~TempPath() { remove(); }
  TempPath(const TempPath&) = delete;
  TempPath& operator=(const TempPath&) = delete;

  [[nodiscard]] std::string str() const { return path_.string(); }

  void remove() const {
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
    std::filesystem::remove(path_.string() + "-wal", ignored);
    std::filesystem::remove(path_.string() + "-shm", ignored);
  }

 private:
  std::filesystem::path path_;
};

LoadedBinary load_elf() {
  auto loaded = donkey::load_binary(fixture_path("tiny-elf-x86_64"));
  EXPECT_TRUE(loaded.has_value());
  return loaded.has_value() ? std::move(loaded.value()) : LoadedBinary{};
}

TEST(Project, CreatesReopensAndPersistsImage) {
  TempPath path("persist");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  {
    auto created = Project::create(path.str());
    ASSERT_TRUE(created.has_value())
        << created.diagnostic().code << ": " << created.diagnostic().message;
    EXPECT_EQ(created.value().schema_version(), donkey::kProjectSchemaVersion);
    auto id = created.value().import(loaded, analysis.value());
    ASSERT_TRUE(id.has_value()) << id.diagnostic().message;
    EXPECT_GT(id.value(), 0);
    auto integrity = created.value().check_integrity();
    ASSERT_TRUE(integrity.has_value());
    EXPECT_TRUE(integrity.value());
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto images = reopened.value().images();
  ASSERT_TRUE(images.has_value()) << images.diagnostic().message;
  ASSERT_EQ(images.value().size(), 1U);

  const auto& image = images.value().front();
  EXPECT_EQ(image.sha256, loaded.image.sha256);
  EXPECT_EQ(image.format, "ELF");
  EXPECT_EQ(image.architecture, "x86_64");
  EXPECT_EQ(image.bits, 64U);
  EXPECT_EQ(image.entry_point, 0x400100U);
  EXPECT_GE(image.sections, 5U);
  EXPECT_EQ(image.functions, 2U);
  EXPECT_FALSE(image.analysis_partial);

  auto integrity = reopened.value().check_integrity();
  ASSERT_TRUE(integrity.has_value());
  EXPECT_TRUE(integrity.value());
}

TEST(Project, ReimportReplacesDerivedRows) {
  TempPath path("reimport");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  ASSERT_TRUE(project.value().import(loaded, analysis.value()).has_value());
  ASSERT_TRUE(project.value().import(loaded, analysis.value()).has_value());

  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  EXPECT_EQ(images.value().front().functions, 2U);
}

TEST(Project, PersistsAnnotationsAcrossReopen) {
  TempPath path("annotations-persist");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  std::int64_t image_id = 0;
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value()) << imported.diagnostic().message;
    image_id = imported.value();

    auto rename = project.value().set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100,
                                                 "entry_point");
    ASSERT_TRUE(rename.has_value()) << rename.diagnostic().message;
    auto comment = project.value().set_annotation(image_id, donkey::AnnotationKind::Comment,
                                                  0x400104, "calls the helper");
    ASSERT_TRUE(comment.has_value()) << comment.diagnostic().message;
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto found = reopened.value().annotations(image_id);
  ASSERT_TRUE(found.has_value()) << found.diagnostic().message;
  ASSERT_EQ(found.value().size(), 2U);
  EXPECT_EQ(found.value()[0].kind, donkey::AnnotationKind::Rename);
  EXPECT_EQ(found.value()[0].address, 0x400100U);
  EXPECT_EQ(found.value()[0].text, "entry_point");
  EXPECT_EQ(found.value()[1].kind, donkey::AnnotationKind::Comment);
  EXPECT_EQ(found.value()[1].text, "calls the helper");

  auto images = reopened.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  EXPECT_EQ(images.value().front().annotations, 2U);
}

TEST(Project, AnnotationsSurviveReimportAndCanBeCleared) {
  TempPath path("annotations-reimport");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  auto imported = project.value().import(loaded, analysis.value());
  ASSERT_TRUE(imported.has_value());
  const std::int64_t image_id = imported.value();

  ASSERT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100, "main")
                  .has_value());
  // Re-import replaces derived rows but must not drop user annotations.
  ASSERT_TRUE(project.value().import(loaded, analysis.value()).has_value());
  auto after = project.value().annotations(image_id);
  ASSERT_TRUE(after.has_value());
  ASSERT_EQ(after.value().size(), 1U);
  EXPECT_EQ(after.value().front().text, "main");

  // Empty text clears through set_annotation.
  ASSERT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100, "")
                  .has_value());
  auto cleared = project.value().annotations(image_id);
  ASSERT_TRUE(cleared.has_value());
  EXPECT_TRUE(cleared.value().empty());

  // Clearing an absent annotation is still success.
  EXPECT_TRUE(project.value()
                  .clear_annotation(image_id, donkey::AnnotationKind::Comment, 0x400100)
                  .has_value());
}

TEST(Project, ReplaceAnnotationsRewritesSnapshotAtomically) {
  TempPath path("annotations-replace");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  auto imported = project.value().import(loaded, analysis.value());
  ASSERT_TRUE(imported.has_value());
  const std::int64_t image_id = imported.value();

  ASSERT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100, "old")
                  .has_value());

  std::vector<donkey::Annotation> rows;
  rows.push_back(donkey::Annotation{donkey::AnnotationKind::Rename, 0x400109, "helper"});
  rows.push_back(donkey::Annotation{donkey::AnnotationKind::Comment, 0x400104, "called once"});
  ASSERT_TRUE(project.value().replace_annotations(image_id, rows).has_value());

  auto after = project.value().annotations(image_id);
  ASSERT_TRUE(after.has_value());
  ASSERT_EQ(after.value().size(), 2U);
  // Ordered by address, so the comment at 0x400104 comes before the rename.
  EXPECT_EQ(after.value()[0].kind, donkey::AnnotationKind::Comment);
  EXPECT_EQ(after.value()[0].address, 0x400104U);
  EXPECT_EQ(after.value()[1].address, 0x400109U);
  EXPECT_EQ(after.value()[1].text, "helper");

  // An empty snapshot clears every annotation.
  ASSERT_TRUE(project.value().replace_annotations(image_id, {}).has_value());
  auto emptied = project.value().annotations(image_id);
  ASSERT_TRUE(emptied.has_value());
  EXPECT_TRUE(emptied.value().empty());
}

TEST(Project, ReplaceAnnotationsRejectsMissingImageAndOverlongText) {
  TempPath path("annotations-replace-invalid");
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());

  std::vector<donkey::Annotation> rows;
  rows.push_back(donkey::Annotation{donkey::AnnotationKind::Rename, 0x1000, "x"});
  auto missing = project.value().replace_annotations(7, rows);
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "project.image_not_found");

  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());
  auto imported = project.value().import(loaded, analysis.value());
  ASSERT_TRUE(imported.has_value());

  std::vector<donkey::Annotation> too_long_rows;
  too_long_rows.push_back(
      donkey::Annotation{donkey::AnnotationKind::Comment, 0x400100, std::string(5000, 'x')});
  auto overlong = project.value().replace_annotations(imported.value(), too_long_rows);
  ASSERT_FALSE(overlong.has_value());
  EXPECT_EQ(overlong.diagnostic().code, "project.annotation_too_long");

  // The rejected call must not have cleared the existing snapshot.
  ASSERT_TRUE(
      project.value()
          .set_annotation(imported.value(), donkey::AnnotationKind::Rename, 0x400100, "entry")
          .has_value());
  auto rejected = project.value().replace_annotations(imported.value(), too_long_rows);
  ASSERT_FALSE(rejected.has_value());
  auto kept = project.value().annotations(imported.value());
  ASSERT_TRUE(kept.has_value());
  ASSERT_EQ(kept.value().size(), 1U);
  EXPECT_EQ(kept.value().front().text, "entry");
}

TEST(Project, RejectsAnnotationsForMissingImageAndOverlongText) {
  TempPath path("annotations-invalid");
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());

  auto missing = project.value().set_annotation(42, donkey::AnnotationKind::Rename, 0x1000, "x");
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "project.image_not_found");

  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());
  auto imported = project.value().import(loaded, analysis.value());
  ASSERT_TRUE(imported.has_value());

  const std::string too_long(5000, 'x');
  auto overlong = project.value().set_annotation(imported.value(), donkey::AnnotationKind::Comment,
                                                 0x400100, too_long);
  ASSERT_FALSE(overlong.has_value());
  EXPECT_EQ(overlong.diagnostic().code, "project.annotation_too_long");
}

// Another connection holding the file's lock for a moment (the desktop app, a second CLI run, a
// closing connection's checkpoint) makes opening wait, not fail with "database is locked".
TEST(Project, OpeningWaitsForAnotherConnectionsLock) {
  TempPath path("busy");
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  }
  sqlite3* other = nullptr;
  ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &other, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
  // In rollback-journal mode an exclusive transaction keeps every other connection out, readers
  // included.
  ASSERT_EQ(sqlite3_exec(other, "PRAGMA journal_mode=DELETE", nullptr, nullptr, nullptr),
            SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(other, "BEGIN EXCLUSIVE", nullptr, nullptr, nullptr), SQLITE_OK);
  // Timed from before the release thread starts: the lock is held for at least 300 ms from here,
  // however late this thread runs.
  const auto started = std::chrono::steady_clock::now();
  std::thread release([other] {
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    sqlite3_exec(other, "COMMIT", nullptr, nullptr, nullptr);
  });
  auto reopened = Project::open(path.str());
  const auto waited = std::chrono::steady_clock::now() - started;
  release.join();
  sqlite3_close(other);
  ASSERT_TRUE(reopened.has_value())
      << reopened.diagnostic().code << ": " << reopened.diagnostic().message;
  EXPECT_GE(waited, std::chrono::milliseconds(200));  // it waited for the lock, not around it
}

TEST(Project, MigratesVersionOneDatabaseForward) {
  TempPath path("migrate-v1");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  std::int64_t image_id = 0;
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value());
    image_id = imported.value();
  }

  // Turn the database back into a v1 project: drop the v2 table and reset the
  // version. Reopening must recreate annotations and keep existing images.
  {
    sqlite3* db = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &db, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db, "DROP TABLE annotations", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(
        sqlite3_exec(
            db,
            "DROP TABLE IF EXISTS type_applications; DROP TABLE IF EXISTS type_enumerators; DROP "
            "TABLE IF EXISTS type_fields; DROP TABLE IF EXISTS types; DROP TABLE IF EXISTS "
            "local_names; DROP TABLE IF EXISTS local_types; PRAGMA user_version=1",
            nullptr, nullptr, nullptr),
        SQLITE_OK);
    sqlite3_close(db);
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  EXPECT_EQ(reopened.value().schema_version(), donkey::kProjectSchemaVersion);
  auto images = reopened.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  EXPECT_EQ(images.value().front().id, image_id);
  EXPECT_TRUE(reopened.value()
                  .set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100, "entry")
                  .has_value());
}

TEST(Project, MigratesVersionTwoDatabaseToVersionThree) {
  TempPath path("migrate-v2-v3");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  std::int64_t image_id = 0;
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value());
    image_id = imported.value();

    auto rename =
        project.value().set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100, "entry");
    ASSERT_TRUE(rename.has_value());
  }

  // Downgrade table to v2 constraint and version:
  {
    sqlite3* db = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &db, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db, "ALTER TABLE annotations RENAME TO annotations_v3_temp", nullptr,
                           nullptr, nullptr),
              SQLITE_OK);
    const char* v2_schema =
        "CREATE TABLE annotations ("
        "  image_id   INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,"
        "  kind       TEXT    NOT NULL CHECK (kind IN ('rename', 'comment')),"
        "  address    INTEGER NOT NULL,"
        "  text       TEXT    NOT NULL,"
        "  updated_at TEXT    NOT NULL DEFAULT (datetime('now')),"
        "  PRIMARY KEY (image_id, kind, address)"
        ");";
    ASSERT_EQ(sqlite3_exec(db, v2_schema, nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db, "INSERT INTO annotations SELECT * FROM annotations_v3_temp", nullptr,
                           nullptr, nullptr),
              SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db, "DROP TABLE annotations_v3_temp", nullptr, nullptr, nullptr),
              SQLITE_OK);
    ASSERT_EQ(
        sqlite3_exec(
            db,
            "DROP TABLE IF EXISTS type_applications; DROP TABLE IF EXISTS type_enumerators; DROP "
            "TABLE IF EXISTS type_fields; DROP TABLE IF EXISTS types; DROP TABLE IF EXISTS "
            "local_names; DROP TABLE IF EXISTS local_types; PRAGMA user_version=2",
            nullptr, nullptr, nullptr),
        SQLITE_OK);
    sqlite3_close(db);
  }

  // Opening must migrate from v2 to v3, preserve existing annotations, and allow Bookmark
  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  EXPECT_EQ(reopened.value().schema_version(), donkey::kProjectSchemaVersion);
  auto annotations = reopened.value().annotations(image_id);
  ASSERT_TRUE(annotations.has_value());
  ASSERT_EQ(annotations.value().size(), 1U);
  EXPECT_EQ(annotations.value()[0].kind, donkey::AnnotationKind::Rename);
  EXPECT_EQ(annotations.value()[0].text, "entry");

  // Adding a bookmark must succeed now in v3:
  auto bookmark = reopened.value().set_annotation(image_id, donkey::AnnotationKind::Bookmark,
                                                  0x400100, "entry_mark");
  ASSERT_TRUE(bookmark.has_value()) << bookmark.diagnostic().message;
  auto annotations_after = reopened.value().annotations(image_id);
  ASSERT_TRUE(annotations_after.has_value());
  ASSERT_EQ(annotations_after.value().size(), 2U);
}

TEST(Project, FailedImportRollsBackEverything) {
  TempPath path("rollback");
  {
    auto loaded = load_elf();
    auto analysis = donkey::analyze(loaded.image, loaded.data);
    ASSERT_TRUE(analysis.has_value());

    // A section address that cannot be represented forces a failure after the
    // transaction has inserted the image row.
    loaded.image.sections.front().address = std::numeric_limits<std::uint64_t>::max();

    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_FALSE(imported.has_value());
    EXPECT_EQ(imported.diagnostic().code, "project.value_out_of_range");

    auto images = project.value().images();
    ASSERT_TRUE(images.has_value());
    EXPECT_TRUE(images.value().empty());

    auto integrity = project.value().check_integrity();
    ASSERT_TRUE(integrity.has_value());
    EXPECT_TRUE(integrity.value());
  }
}

TEST(Project, RejectsCorruptDatabaseFile) {
  TempPath path("corrupt");
  {
    std::ofstream file(path.str(), std::ios::binary);
    file << "this is not a SQLite database";
  }
  auto project = Project::open(path.str());
  ASSERT_FALSE(project.has_value());
  EXPECT_EQ(project.diagnostic().status, donkey::Status::CorruptProject)
      << project.diagnostic().code << ": " << project.diagnostic().message;
}

TEST(Project, RejectsMissingDatabaseFile) {
  TempPath path("missing");
  auto project = Project::open(path.str());
  ASSERT_FALSE(project.has_value());
  EXPECT_EQ(project.diagnostic().code, "project.open_failed");
}

TEST(Project, RejectsNewerSchemaWithoutTouchingIt) {
  TempPath path("newer");
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
  }

  sqlite3* raw = nullptr;
  ASSERT_EQ(sqlite3_open(path.str().c_str(), &raw), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw, "PRAGMA user_version=99", nullptr, nullptr, nullptr), SQLITE_OK);
  sqlite3_close(raw);

  auto project = Project::open(path.str());
  ASSERT_FALSE(project.has_value());
  EXPECT_EQ(project.diagnostic().code, "project.schema_too_new");
  EXPECT_EQ(project.diagnostic().status, donkey::Status::Unsupported);
}

TEST(Project, BacksUpAndRestoresAnnotations) {
  TempPath source("backup-source");
  TempPath destination("restore-destination");
  TempPath backup("backup-file");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

  std::int64_t image_id = 0;
  {
    auto project = Project::create(source.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value()) << imported.diagnostic().message;
    image_id = imported.value();
    auto set = project.value().set_annotation(image_id, donkey::AnnotationKind::Rename, 0x400100,
                                              "entry_point");
    ASSERT_TRUE(set.has_value()) << set.diagnostic().message;
  }

  {
    auto project = Project::open(source.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto written = project.value().backup(backup.str());
    ASSERT_TRUE(written.has_value())
        << written.diagnostic().code << ": " << written.diagnostic().message;

    // Without --force an existing destination is preserved.
    auto refused = project.value().backup(backup.str());
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.diagnostic().code, "project.backup_exists");

    auto forced = project.value().backup(backup.str(), true);
    ASSERT_TRUE(forced.has_value()) << forced.diagnostic().message;
  }

  {
    auto project = Project::open(backup.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto integrity = project.value().check_integrity();
    ASSERT_TRUE(integrity.has_value());
    EXPECT_TRUE(integrity.value());
    auto annotations = project.value().annotations(image_id);
    ASSERT_TRUE(annotations.has_value()) << annotations.diagnostic().message;
    ASSERT_EQ(annotations.value().size(), 1U);
    EXPECT_EQ(annotations.value().front().text, "entry_point");
  }

  // A destination with different annotations is overwritten by the backup.
  {
    auto project = Project::create(destination.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value()) << imported.diagnostic().message;
    auto set = project.value().set_annotation(imported.value(), donkey::AnnotationKind::Comment,
                                              0x400100, "stale");
    ASSERT_TRUE(set.has_value()) << set.diagnostic().message;
  }
  auto restored = Project::restore(destination.str(), backup.str());
  ASSERT_TRUE(restored.has_value())
      << restored.diagnostic().code << ": " << restored.diagnostic().message;

  auto project = Project::open(destination.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto integrity = project.value().check_integrity();
  ASSERT_TRUE(integrity.has_value());
  EXPECT_TRUE(integrity.value());
  auto annotations = project.value().annotations(image_id);
  ASSERT_TRUE(annotations.has_value()) << annotations.diagnostic().message;
  ASSERT_EQ(annotations.value().size(), 1U);
  EXPECT_EQ(annotations.value().front().kind, donkey::AnnotationKind::Rename);
  EXPECT_EQ(annotations.value().front().text, "entry_point");
}

TEST(Project, RestoreReplacesCorruptDestinationFile) {
  TempPath source("restore-corrupt-source");
  TempPath destination("restore-corrupt-destination");
  TempPath backup("restore-corrupt-backup");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

  {
    auto project = Project::create(source.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value()) << imported.diagnostic().message;
    auto written = project.value().backup(backup.str());
    ASSERT_TRUE(written.has_value()) << written.diagnostic().message;
  }

  {
    std::ofstream file(destination.str(), std::ios::binary | std::ios::trunc);
    file << "this is not a SQLite database";
  }

  auto restored = Project::restore(destination.str(), backup.str());
  ASSERT_TRUE(restored.has_value())
      << restored.diagnostic().code << ": " << restored.diagnostic().message;

  auto project = Project::open(destination.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value()) << images.diagnostic().message;
  ASSERT_EQ(images.value().size(), 1U);
  EXPECT_EQ(images.value().front().sha256, loaded.image.sha256);
}

TEST(Project, RestoreRejectsInvalidBackups) {
  TempPath database("restore-invalid-db");
  TempPath garbage("restore-invalid-backup");
  TempPath newer("restore-newer-backup");

  auto missing = Project::restore(database.str(), garbage.str() + ".missing");
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "project.backup_missing");

  {
    std::ofstream file(garbage.str(), std::ios::binary | std::ios::trunc);
    file << "this is not a SQLite database";
  }
  auto bad = Project::restore(database.str(), garbage.str());
  ASSERT_FALSE(bad.has_value());
  EXPECT_EQ(bad.diagnostic().status, donkey::Status::CorruptProject)
      << bad.diagnostic().code << ": " << bad.diagnostic().message;

  {
    auto project = Project::create(newer.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  }
  sqlite3* raw = nullptr;
  ASSERT_EQ(sqlite3_open(newer.str().c_str(), &raw), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw, "PRAGMA user_version=99", nullptr, nullptr, nullptr), SQLITE_OK);
  sqlite3_close(raw);

  auto too_new = Project::restore(database.str(), newer.str());
  ASSERT_FALSE(too_new.has_value());
  EXPECT_EQ(too_new.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_EQ(too_new.diagnostic().code, "project.backup_schema");
}

TEST(Project, RestoreHonorsCancellationBeforeReplacingDatabase) {
  TempPath source("restore-cancel-source");
  TempPath destination("restore-cancel-destination");
  TempPath backup("restore-cancel-backup");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  {
    auto project = Project::create(source.str());
    ASSERT_TRUE(project.has_value());
    ASSERT_TRUE(project.value().import(loaded, analysis.value()).has_value());
    ASSERT_TRUE(project.value().backup(backup.str()).has_value());
  }

  {
    std::ofstream file(destination.str(), std::ios::binary | std::ios::trunc);
    file << "original destination content";
  }

  donkey::CancellationToken token;
  token.cancel();

  auto restored = Project::restore(destination.str(), backup.str(), token);
  ASSERT_FALSE(restored.has_value());
  EXPECT_EQ(restored.diagnostic().code, "io.cancelled");

  std::ifstream check(destination.str());
  std::string content;
  std::getline(check, content);
  EXPECT_EQ(content, "original destination content");

  EXPECT_FALSE(std::filesystem::exists(destination.str() + ".restore-tmp"));
}

// Covers only the restore path's cleanup when its commit step fails; the real
// replacement routine is exercised by the Replace* tests below.
TEST(Project, RestoreRemovesTemporaryCopyWhenCommitHookFails) {
  TempPath source("restore-fail-source");
  TempPath destination("restore-fail-destination");
  TempPath backup("restore-fail-backup");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  {
    auto project = Project::create(source.str());
    ASSERT_TRUE(project.has_value());
    ASSERT_TRUE(project.value().import(loaded, analysis.value()).has_value());
    ASSERT_TRUE(project.value().backup(backup.str()).has_value());
  }

  const std::string orig_db_content = "original destination database content";
  const std::string orig_wal_content = "original wal sidecar content";
  const std::string orig_shm_content = "original shm sidecar content";

  {
    std::ofstream db_file(destination.str(), std::ios::binary | std::ios::trunc);
    db_file << orig_db_content;
    std::ofstream wal_file(destination.str() + "-wal", std::ios::binary | std::ios::trunc);
    wal_file << orig_wal_content;
    std::ofstream shm_file(destination.str() + "-shm", std::ios::binary | std::ios::trunc);
    shm_file << orig_shm_content;
  }

  // Inject failure at commit phase
  auto failing_commit = [](const std::string&, const std::string&) -> donkey::Result<void> {
    return donkey::make_error<void>(donkey::Status::InternalError, "injected.commit_failure",
                                    "injected filesystem failure during commit");
  };

  auto restored = Project::restore(destination.str(), backup.str(), {}, failing_commit);
  ASSERT_FALSE(restored.has_value());
  EXPECT_EQ(restored.diagnostic().code, "injected.commit_failure");

  // Verify byte-for-byte preservation of original database and sidecars
  {
    std::ifstream check_db(destination.str());
    std::string content;
    std::getline(check_db, content);
    EXPECT_EQ(content, orig_db_content);

    std::ifstream check_wal(destination.str() + "-wal");
    std::getline(check_wal, content);
    EXPECT_EQ(content, orig_wal_content);

    std::ifstream check_shm(destination.str() + "-shm");
    std::getline(check_shm, content);
    EXPECT_EQ(content, orig_shm_content);
  }

  EXPECT_FALSE(std::filesystem::exists(destination.str() + ".restore-tmp"));

  std::error_code ec;
  std::filesystem::remove(destination.str() + "-wal", ec);
  std::filesystem::remove(destination.str() + "-shm", ec);
}

// ---------------------------------------------------------------------------
// Real replacement routine: exclusivity, sidecars and interruption.
// ---------------------------------------------------------------------------

using donkey::Annotation;
using donkey::AnnotationKind;
using donkey::ReplaceStage;

[[maybe_unused]] std::uintmax_t file_size_or_zero(const std::string& path) {
  std::error_code ec;
  const auto size = std::filesystem::file_size(path, ec);
  return ec ? 0 : size;
}

std::string read_bytes(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  return donkey_test::read_stream<std::string>(in);
}

/// Create a project at `path` holding the ELF fixture and one comment.
std::int64_t make_project(const std::string& path, const std::string& comment) {
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  EXPECT_TRUE(analysis.has_value());
  auto project = Project::create(path);
  EXPECT_TRUE(project.has_value());
  auto id = project.value().import(loaded, analysis.value());
  EXPECT_TRUE(id.has_value());
  EXPECT_TRUE(project.value()
                  .replace_annotations(id.value(), {{AnnotationKind::Comment, 0x10, comment}})
                  .has_value());
  return id.value();
}

/// All annotation texts of the single image, sorted, or {"<unreadable>"}.
std::vector<std::string> annotation_texts(const std::string& path) {
  auto project = Project::open(path);
  if (!project) {
    return {"<unreadable: " + project.diagnostic().code + ">"};
  }
  auto integrity = project.value().check_integrity();
  if (!integrity || !integrity.value()) {
    return {"<integrity failure>"};
  }
  auto images = project.value().images();
  if (!images || images.value().size() != 1) {
    return {"<bad image count>"};
  }
  auto annotations = project.value().annotations(images.value().front().id);
  if (!annotations) {
    return {"<no annotations>"};
  }
  std::vector<std::string> texts;
  for (const Annotation& annotation : annotations.value()) {
    texts.push_back(annotation.text);
  }
  std::sort(texts.begin(), texts.end());
  return texts;
}

#if !defined(_WIN32)
/// Commit one more annotation and kill the process before the connection is
/// closed, so the committed transaction exists only in `path`-wal.
void commit_into_wal_and_die(const std::string& path, std::int64_t image_id,
                             const std::string& comment, const std::string& wal_comment) {
  const pid_t child = fork();
  ASSERT_GE(child, 0);
  if (child == 0) {
    auto project = Project::open(path);
    if (!project) {
      _exit(2);
    }
    const bool ok =
        project.value()
            .replace_annotations(image_id, {{AnnotationKind::Comment, 0x10, comment},
                                            {AnnotationKind::Comment, 0x20, wal_comment}})
            .has_value();
    _exit(ok ? 0 : 3);
  }
  int status = 0;
  ASSERT_EQ(waitpid(child, &status, 0), child);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(WEXITSTATUS(status), 0);
}
#endif

TEST(Project, ReplaceRefusesWhileAnotherConnectionIsOpen) {
  TempPath destination("replace-busy-destination");
  TempPath replacement("replace-busy-replacement");
  make_project(destination.str(), "old");
  make_project(replacement.str(), "new");

  auto holder = Project::open(destination.str());
  ASSERT_TRUE(holder.has_value());
  auto replaced = Project::replace_file_atomically(replacement.str(), destination.str());
  ASSERT_FALSE(replaced.has_value());
  EXPECT_EQ(replaced.diagnostic().code, "project.replace_busy") << replaced.diagnostic().message;
  EXPECT_TRUE(std::filesystem::exists(replacement.str()));
  holder = donkey::make_error<Project>(donkey::Status::InvalidInput, "closed", "closed");

  EXPECT_EQ(annotation_texts(destination.str()), std::vector<std::string>{"old"});
}

TEST(Project, ReplaceKeepsUnreadableDatabaseThatHasAWal) {
  TempPath destination("replace-garbage-destination");
  TempPath replacement("replace-garbage-replacement");
  make_project(replacement.str(), "new");
  {
    std::ofstream db(destination.str(), std::ios::binary | std::ios::trunc);
    db << "not a database";
    std::ofstream wal(destination.str() + "-wal", std::ios::binary | std::ios::trunc);
    wal << "not a wal";
  }
  auto replaced = Project::replace_file_atomically(replacement.str(), destination.str());
  ASSERT_FALSE(replaced.has_value());
  EXPECT_EQ(read_bytes(destination.str()), "not a database");
  EXPECT_EQ(read_bytes(destination.str() + "-wal"), "not a wal");
}

TEST(Project, ReplaceFoldsCommittedWalBeforeSwappingFiles) {
#if defined(_WIN32)
  GTEST_SKIP() << "needs fork() to leave committed frames in a WAL";
#else
  TempPath destination("replace-wal-destination");
  TempPath backup("replace-wal-backup");
  const auto id = make_project(destination.str(), "old");
  make_project(backup.str(), "new");
  commit_into_wal_and_die(destination.str(), id, "old", "old-in-wal");
  ASSERT_GT(file_size_or_zero(destination.str() + "-wal"), 0U);

  auto restored = Project::restore(destination.str(), backup.str());
  ASSERT_TRUE(restored.has_value()) << restored.diagnostic().message;
  EXPECT_FALSE(std::filesystem::exists(destination.str() + "-wal"));
  EXPECT_EQ(annotation_texts(destination.str()), std::vector<std::string>{"new"});
#endif
}

/// Run a restore of `backup` over `destination` that dies at `stage`. On POSIX
/// the restore runs in a forked child that calls _exit() at the boundary, so
/// no destructor or cleanup runs; elsewhere the hook aborts the routine.
void interrupted_restore(const std::string& destination, const std::string& backup,
                         ReplaceStage stage) {
#if !defined(_WIN32)
  const pid_t child = fork();
  ASSERT_GE(child, 0);
  if (child == 0) {
    Project::set_replace_fault_hook_for_testing([stage](ReplaceStage at) {
      if (at == stage) {
        _exit(0);
      }
      return false;
    });
    (void)Project::restore(destination, backup);
    _exit(1);  // The fault point was never reached.
  }
  int status = 0;
  ASSERT_EQ(waitpid(child, &status, 0), child);
  ASSERT_TRUE(WIFEXITED(status));
  ASSERT_EQ(WEXITSTATUS(status), 0) << "fault point not reached";
#else
  Project::set_replace_fault_hook_for_testing([stage](ReplaceStage at) { return at == stage; });
  auto restored = Project::restore(destination, backup);
  Project::set_replace_fault_hook_for_testing({});
  ASSERT_FALSE(restored.has_value());
  EXPECT_EQ(restored.diagnostic().code, "project.replace_interrupted");
#endif
}

class InterruptedReplace : public ::testing::TestWithParam<ReplaceStage> {};

TEST_P(InterruptedReplace, LeavesEitherCompleteOldOrCompleteNewDatabase) {
  const ReplaceStage stage = GetParam();
  TempPath destination("interrupt-destination");
  TempPath backup("interrupt-backup");
  const auto id = make_project(destination.str(), "old");
  make_project(backup.str(), "new");
  const std::string backup_bytes = read_bytes(backup.str());

  std::vector<std::string> expected_old{"old"};
#if !defined(_WIN32)
  // The old database's newest committed transaction lives only in its WAL.
  commit_into_wal_and_die(destination.str(), id, "old", "old-in-wal");
  ASSERT_GT(file_size_or_zero(destination.str() + "-wal"), 0U);
  expected_old = {"old", "old-in-wal"};
#else
  (void)id;
#endif

  interrupted_restore(destination.str(), backup.str(), stage);

  // "Restart": a fresh open must see one complete database.
  const auto texts = annotation_texts(destination.str());
  if (stage == ReplaceStage::Renamed) {
    EXPECT_EQ(texts, std::vector<std::string>{"new"});
  } else {
    EXPECT_EQ(texts, expected_old);
  }
  // The backup itself is never touched, and a retry completes the restore.
  EXPECT_EQ(read_bytes(backup.str()), backup_bytes);
  auto retried = Project::restore(destination.str(), backup.str());
  ASSERT_TRUE(retried.has_value()) << retried.diagnostic().message;
  EXPECT_EQ(annotation_texts(destination.str()), std::vector<std::string>{"new"});
  EXPECT_FALSE(std::filesystem::exists(destination.str() + ".restore-tmp"));
}

INSTANTIATE_TEST_SUITE_P(Stages, InterruptedReplace,
                         ::testing::Values(ReplaceStage::Quiesced, ReplaceStage::Synced,
                                           ReplaceStage::Renamed));

TEST(Project, BackupRefusesToOverwriteItsOwnDatabase) {
  TempPath path("backup-self");
  make_project(path.str(), "keep");
  const std::string before = read_bytes(path.str());
  {
    auto project = Project::open(path.str());
    ASSERT_TRUE(project.has_value());
    for (const bool overwrite : {false, true}) {
      auto same = project.value().backup(path.str(), overwrite);
      ASSERT_FALSE(same.has_value());
      EXPECT_EQ(same.diagnostic().code, "project.backup_is_source");
    }
    const std::filesystem::path p(path.str());
    auto dotted = project.value().backup((p.parent_path() / "." / p.filename()).string(), true);
    ASSERT_FALSE(dotted.has_value());
    EXPECT_EQ(dotted.diagnostic().code, "project.backup_is_source");

    std::error_code ec;
    const std::string hard = path.str() + ".hardlink";
    std::filesystem::create_hard_link(path.str(), hard, ec);
    if (!ec) {
      auto linked = project.value().backup(hard, true);
      ASSERT_FALSE(linked.has_value());
      EXPECT_EQ(linked.diagnostic().code, "project.backup_is_source");
      std::filesystem::remove(hard, ec);
    }
    const std::string sym = path.str() + ".symlink";
    std::filesystem::create_symlink(path.str(), sym, ec);
    if (!ec) {
      auto linked = project.value().backup(sym, true);
      ASSERT_FALSE(linked.has_value());
      EXPECT_EQ(linked.diagnostic().code, "project.backup_is_source");
      std::filesystem::remove(sym, ec);
    }
  }
  EXPECT_EQ(annotation_texts(path.str()), std::vector<std::string>{"keep"});
}

TEST(Project, RestoreChecksCancellationBeforeCreatingTemporaryCopy) {
  TempPath destination("restore-early-cancel");
  TempPath backup("restore-early-cancel-backup");
  make_project(destination.str(), "old");
  make_project(backup.str(), "new");
  donkey::CancellationToken token;
  token.cancel();
  bool hook_called = false;
  auto restored = Project::restore(destination.str(), backup.str(), token,
                                   [&](const std::string&, const std::string&) {
                                     hook_called = true;
                                     return donkey::Result<void>();
                                   });
  ASSERT_FALSE(restored.has_value());
  EXPECT_EQ(restored.diagnostic().code, "io.cancelled");
  EXPECT_FALSE(hook_called);
  EXPECT_FALSE(std::filesystem::exists(destination.str() + ".restore-tmp"));
}

TEST(Project, MigratesSchemaV3AnnotationsToV4AndAcceptsFunctionEdits) {
  TempPath path("migrate-v3");
  const std::int64_t image_id = make_project(path.str(), "kept");
  // Recreate the exact v3 annotations table (narrower CHECK) with a row.
  {
    sqlite3* db = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &db, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(
        sqlite3_exec(
            db,
            "DROP TABLE annotations;"
            "CREATE TABLE annotations ("
            "  image_id INTEGER NOT NULL REFERENCES images(id) ON DELETE CASCADE,"
            "  kind TEXT NOT NULL CHECK (kind IN ('rename', 'comment', 'bookmark')),"
            "  address INTEGER NOT NULL, text TEXT NOT NULL,"
            "  updated_at TEXT NOT NULL DEFAULT (datetime('now')),"
            "  PRIMARY KEY (image_id, kind, address));"
            "INSERT INTO annotations(image_id, kind, address, text) "
            "  VALUES (1, 'comment', 16, 'kept'), (1, 'bookmark', 32, 'mark');"
            "DROP TABLE IF EXISTS type_applications; DROP TABLE IF EXISTS type_enumerators; DROP "
            "TABLE IF EXISTS type_fields; DROP TABLE IF EXISTS types; DROP TABLE IF EXISTS "
            "local_names; DROP TABLE IF EXISTS local_types; PRAGMA user_version=3;",
            nullptr, nullptr, nullptr),
        SQLITE_OK);
    // The old constraint really rejects the new kind.
    EXPECT_NE(sqlite3_exec(db,
                           "INSERT INTO annotations(image_id, kind, address, text) "
                           "VALUES (1, 'function', 48, 'define')",
                           nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(db);
  }
  {
    auto project = Project::open(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    EXPECT_EQ(project.value().schema_version(), donkey::kProjectSchemaVersion);
    auto stored = project.value().annotations(image_id);
    ASSERT_TRUE(stored.has_value());
    ASSERT_EQ(stored.value().size(), 2U);
    ASSERT_TRUE(
        project.value()
            .replace_annotations(image_id, {{AnnotationKind::Comment, 16, "kept"},
                                            {AnnotationKind::FunctionStart, 0x1060, "define"}})
            .has_value());
    auto integrity = project.value().check_integrity();
    ASSERT_TRUE(integrity.has_value());
    EXPECT_TRUE(integrity.value());
  }
  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value());
  auto stored = reopened.value().annotations(image_id);
  ASSERT_TRUE(stored.has_value());
  bool found = false;
  for (const Annotation& annotation : stored.value()) {
    if (annotation.kind == AnnotationKind::FunctionStart) {
      EXPECT_EQ(annotation.address, 0x1060U);
      EXPECT_EQ(annotation.text, "define");
      found = true;
    }
  }
  EXPECT_TRUE(found);
}

// ---- Types (G05-T1) ---------------------------------------------------------

namespace {

donkey::TypeDefinition scalar(donkey::TypeId id, donkey::TypeKind kind, const char* name,
                              std::uint64_t size, bool is_signed = false) {
  donkey::TypeDefinition definition;
  definition.id = id;
  definition.kind = kind;
  definition.name = name;
  definition.size = size;
  definition.is_signed = is_signed;
  return definition;
}

donkey::TypeDefinition record(donkey::TypeId id, donkey::TypeKind kind, const char* name,
                              std::uint64_t size, std::vector<donkey::TypeField> fields) {
  donkey::TypeDefinition definition = scalar(id, kind, name, size);
  definition.fields = std::move(fields);
  return definition;
}

donkey::TypeField member(const char* name, std::uint64_t offset, donkey::TypeId type) {
  donkey::TypeField field;
  field.name = name;
  field.offset = offset;
  field.type = type;
  return field;
}

}  // namespace

TEST(Types, RoundTripThroughTheProject) {
  TempPath path("types-round-trip");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  const donkey::TypeId int32(1);
  const donkey::TypeId point(2);
  const donkey::TypeId point_pointer(3);
  const donkey::TypeId color(4);
  donkey::TypeTable table;
  table.put(scalar(int32, donkey::TypeKind::Integer, "int", 4, true));
  table.put(record(point, donkey::TypeKind::Struct, "point", 8,
                   {member("x", 0, int32), member("y", 4, int32)}));
  donkey::TypeDefinition pointer = scalar(point_pointer, donkey::TypeKind::Pointer, "", 8);
  pointer.target = point;
  table.put(std::move(pointer));
  donkey::TypeDefinition colour = scalar(color, donkey::TypeKind::Enum, "color", 4);
  colour.enumerators = {donkey::TypeEnumerator{"RED", 0}, donkey::TypeEnumerator{"GREEN", 1}};
  table.put(std::move(colour));
  const donkey::TypeId function(5);
  donkey::TypeDefinition signature = scalar(function, donkey::TypeKind::Function, "", 0);
  signature.target = int32;
  table.put(std::move(signature));

  std::int64_t image_id = 0;
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value());
    image_id = imported.value();
    ASSERT_TRUE(project.value().replace_types(table).has_value());
    ASSERT_TRUE(project.value()
                    .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                          0x400100, function)
                    .has_value());
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto stored = reopened.value().types();
  ASSERT_TRUE(stored.has_value()) << stored.diagnostic().message;
  ASSERT_EQ(stored.value().size(), 5U);
  const donkey::TypeDefinition* read_point = stored.value().find(point);
  ASSERT_NE(read_point, nullptr);
  EXPECT_EQ(read_point->name, "point");
  ASSERT_EQ(read_point->fields.size(), 2U);
  EXPECT_EQ(read_point->fields[1].name, "y");
  EXPECT_EQ(read_point->fields[1].offset, 4U);
  EXPECT_EQ(read_point->fields[1].type, int32);
  const donkey::TypeDefinition* read_color = stored.value().find(color);
  ASSERT_NE(read_color, nullptr);
  ASSERT_EQ(read_color->enumerators.size(), 2U);
  EXPECT_EQ(read_color->enumerators[1].name, "GREEN");
  EXPECT_EQ(read_color->enumerators[1].value, 1);
  EXPECT_EQ(stored.value().find(point_pointer)->target, point);
  EXPECT_TRUE(stored.value().validate().has_value());

  auto applications = reopened.value().type_applications(image_id);
  ASSERT_TRUE(applications.has_value());
  ASSERT_EQ(applications.value().size(), 1U);
  EXPECT_EQ(applications.value()[0].address, 0x400100U);
  EXPECT_EQ(applications.value()[0].type_id, function);
  EXPECT_EQ(applications.value()[0].type_id, function);
}

TEST(Types, MigratesFromSchemaV4) {
  TempPath path("types-migrate-v4");
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    EXPECT_EQ(project.value().schema_version(), donkey::kProjectSchemaVersion);
  }
  // A v4 project has no type tables; drop them and set the version back to 4.
  {
    sqlite3* db = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &db, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db,
                           "DROP TABLE type_applications; DROP TABLE type_enumerators; "
                           "DROP TABLE type_fields; DROP TABLE types; DROP TABLE IF EXISTS "
                           "local_names; DROP TABLE IF EXISTS local_types; PRAGMA user_version=4;",
                           nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(db);
  }
  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  EXPECT_EQ(reopened.value().schema_version(), donkey::kProjectSchemaVersion);
  auto empty = reopened.value().types();
  ASSERT_TRUE(empty.has_value());
  EXPECT_EQ(empty.value().size(), 0U);
  // The migrated project accepts type writes.
  donkey::TypeTable table;
  table.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "int", 4, true));
  EXPECT_TRUE(reopened.value().replace_types(table).has_value());
}

TEST(Types, RejectsCyclesWithoutPointer) {
  // A struct that holds itself by value has no size.
  donkey::TypeTable direct;
  direct.put(record(donkey::TypeId(1), donkey::TypeKind::Struct, "self", 8,
                    {member("next", 0, donkey::TypeId(1))}));
  auto refused = direct.validate();
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "type.contains_itself");

  // Two structs that hold each other by value.
  donkey::TypeTable mutual;
  mutual.put(record(donkey::TypeId(1), donkey::TypeKind::Struct, "a", 8,
                    {member("b", 0, donkey::TypeId(2))}));
  mutual.put(record(donkey::TypeId(2), donkey::TypeKind::Struct, "b", 8,
                    {member("a", 0, donkey::TypeId(1))}));
  EXPECT_EQ(mutual.validate().diagnostic().code, "type.contains_itself");

  // The same shape through a pointer is a list, and is allowed.
  donkey::TypeTable linked;
  linked.put(record(donkey::TypeId(1), donkey::TypeKind::Struct, "node", 16,
                    {member("value", 0, donkey::TypeId(2)), member("next", 8, donkey::TypeId(3))}));
  linked.put(scalar(donkey::TypeId(2), donkey::TypeKind::Integer, "long", 8, true));
  donkey::TypeDefinition next = scalar(donkey::TypeId(3), donkey::TypeKind::Pointer, "", 8);
  next.target = donkey::TypeId(1);
  linked.put(std::move(next));
  EXPECT_TRUE(linked.validate().has_value());
}

TEST(Types, SizeAndAlignmentFollowTheAbi) {
  const donkey::TypeId c_char(1);
  const donkey::TypeId c_int(2);
  donkey::TypeTable table;
  table.put(scalar(c_char, donkey::TypeKind::Integer, "char", 1, true));
  table.put(scalar(c_int, donkey::TypeKind::Integer, "int", 4, true));

  // struct { char c; int i; }: the int sits at 4, so the struct is 8 bytes, aligned to 4.
  table.put(record(donkey::TypeId(3), donkey::TypeKind::Struct, "pair", 8,
                   {member("c", 0, c_char), member("i", 4, c_int)}));
  EXPECT_EQ(table.size_of(donkey::TypeId(3)).value(), 8U);
  EXPECT_EQ(table.alignment_of(donkey::TypeId(3)).value(), 4U);

  // An array of three of them: 24 bytes, still aligned to 4.
  donkey::TypeDefinition array = scalar(donkey::TypeId(4), donkey::TypeKind::Array, "", 0);
  array.target = donkey::TypeId(3);
  array.count = 3;
  table.put(std::move(array));
  EXPECT_EQ(table.size_of(donkey::TypeId(4)).value(), 24U);
  EXPECT_EQ(table.alignment_of(donkey::TypeId(4)).value(), 4U);

  // A union is as large as its largest member, and every member sits at 0.
  donkey::TypeTable unions = table;
  unions.put(record(donkey::TypeId(5), donkey::TypeKind::Union, "either", 4,
                    {member("c", 0, c_char), member("i", 0, c_int)}));
  EXPECT_EQ(unions.size_of(donkey::TypeId(5)).value(), 4U);

  // A stored size that is not the padded end of the members is refused.
  donkey::TypeTable wrong = table;
  wrong.put(record(donkey::TypeId(6), donkey::TypeKind::Struct, "short", 5,
                   {member("c", 0, c_char), member("i", 4, c_int)}));
  EXPECT_EQ(wrong.validate().diagnostic().code, "type.size_mismatch");

  // An int at offset 2 is misaligned.
  donkey::TypeTable misaligned = table;
  misaligned.put(record(donkey::TypeId(7), donkey::TypeKind::Struct, "gap", 8,
                        {member("c", 0, c_char), member("i", 2, c_int)}));
  EXPECT_EQ(misaligned.validate().diagnostic().code, "type.misaligned_field");

  // Integers, pointers and enums have ABI sizes only.
  donkey::TypeTable sizes;
  sizes.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "int24", 3, true));
  EXPECT_EQ(sizes.validate().diagnostic().code, "type.bad_integer_size");
  donkey::TypeTable pointers;
  pointers.put(scalar(donkey::TypeId(1), donkey::TypeKind::Pointer, "", 6));
  EXPECT_EQ(pointers.validate().diagnostic().code, "type.bad_pointer_size");

  // A function has no size by value.
  donkey::TypeTable functions;
  donkey::TypeDefinition function = scalar(donkey::TypeId(1), donkey::TypeKind::Function, "", 0);
  functions.put(std::move(function));
  EXPECT_FALSE(functions.size_of(donkey::TypeId(1)).has_value());
}

namespace {

const donkey::TypeDefinition* named_type(const std::vector<donkey::TypeDefinition>& types,
                                         const std::string& name) {
  for (const donkey::TypeDefinition& type : types) {
    if (type.name == name) {
      return &type;
    }
  }
  return nullptr;
}

const donkey::TypeDefinition* type_by_id(const std::vector<donkey::TypeDefinition>& types,
                                         donkey::TypeId id) {
  for (const donkey::TypeDefinition& type : types) {
    if (type.id == id) {
      return &type;
    }
  }
  return nullptr;
}

/// Parses `text` and checks that it is refused with `code`, and that the message
/// begins with `location` (for example "line 1, column 18: ").
void expect_located_error(std::string_view text, const char* code, std::string_view location) {
  const auto result = donkey::parse_c_declarations(text, donkey::TypeTable{}, sysv_options());
  ASSERT_FALSE(result.has_value()) << text;
  EXPECT_EQ(result.diagnostic().code, code) << text;
  EXPECT_TRUE(std::string_view(result.diagnostic().message).starts_with(location))
      << result.diagnostic().message;
}

}  // namespace

TEST(Types, CDeclarationsListTheNamesTheyDeclareWithTheirNameSpace) {
  // A tag the first time it is named (here by a forward declaration at file scope), then again at
  // its definition, marked as completing it; a prototype that uses it; a typedef that names an
  // untagged struct, a plain typedef, an enum tag and its constant.
  std::vector<donkey::CDeclaredName> names;
  const auto parsed = donkey::parse_c_declarations(
      "struct box;\n"
      "int32_t area(const struct box *b);\n"
      "struct box { int32_t w; int32_t h; };\n"
      "typedef struct { int32_t x; } item;\n"
      "typedef int32_t count_t;\n"
      "enum mode { MODE_A = 1 };\n",
      donkey::TypeTable{}, {}, &names);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(names.size(), 7U);
  EXPECT_EQ(names[0].name, "box");
  EXPECT_EQ(names[0].space, donkey::CNameSpace::Tag);
  EXPECT_EQ(names[0].kind, donkey::TypeKind::Struct);
  EXPECT_FALSE(names[0].completes);
  EXPECT_EQ(names[1].name, "area");
  EXPECT_EQ(names[1].space, donkey::CNameSpace::Ordinary);
  EXPECT_EQ(names[1].kind, donkey::TypeKind::Function);
  EXPECT_EQ(names[2].name, "box");
  EXPECT_EQ(names[2].space, donkey::CNameSpace::Tag);
  EXPECT_TRUE(names[2].completes);
  EXPECT_EQ(names[3].name, "item");
  EXPECT_EQ(names[3].space, donkey::CNameSpace::Ordinary);
  EXPECT_EQ(names[3].kind, donkey::TypeKind::Typedef);
  EXPECT_FALSE(names[3].completes);
  EXPECT_EQ(names[4].name, "count_t");
  EXPECT_EQ(names[4].kind, donkey::TypeKind::Typedef);
  // An enum's constants are listed as its body is read, before the tag it completes.
  EXPECT_EQ(names[5].name, "MODE_A");
  EXPECT_EQ(names[5].space, donkey::CNameSpace::Ordinary);
  EXPECT_EQ(names[5].kind, donkey::TypeKind::Enum);
  EXPECT_EQ(names[6].name, "mode");
  EXPECT_EQ(names[6].space, donkey::CNameSpace::Tag);
  EXPECT_EQ(names[6].kind, donkey::TypeKind::Enum);
  // The prototype's parameter points to the completed struct.
  const auto* area = named_type(parsed.value(), "area");
  const auto* box = named_type(parsed.value(), "box");
  ASSERT_NE(area, nullptr);
  ASSERT_NE(box, nullptr);
  ASSERT_EQ(area->fields.size(), 1U);
  const auto* box_pointer = type_by_id(parsed.value(), area->fields[0].type);
  ASSERT_NE(box_pointer, nullptr);
  EXPECT_EQ(box_pointer->target, box->id);

  // A tag defined without a forward reference is listed once, not as completing anything.
  std::vector<donkey::CDeclaredName> once;
  ASSERT_TRUE(
      donkey::parse_c_declarations("struct p { int32_t x; };\n", donkey::TypeTable{}, {}, &once)
          .has_value());
  ASSERT_EQ(once.size(), 1U);
  EXPECT_FALSE(once[0].completes);
}

TEST(Types, ParsesCDeclarations) {
  const char* text = R"(
typedef unsigned char u8;
struct point { int32_t x; int32_t y; };
struct record { uint8_t tag; struct point at; double weight; char name[5]; };
union value { uint32_t word; float real; };
enum mode { MODE_A, MODE_B = 4, MODE_C };
typedef struct { uint16_t lo, hi; } pair;
struct list { struct list *next; int count; };
int64_t sum(const struct point *points, size_t count, ...);
void reset(void);
)";
  const auto parsed = donkey::parse_c_declarations(text, donkey::TypeTable{});
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const std::vector<donkey::TypeDefinition>& types = parsed.value();

  // Ids start where the empty table left off, one per declared type.
  ASSERT_FALSE(types.empty());
  EXPECT_EQ(types.front().id.value(), 1U);
  EXPECT_EQ(types.front().provenance, donkey::TypeProvenance::User);

  // struct point: two int32_t members.
  const auto* point = named_type(types, "point");
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(point->kind, donkey::TypeKind::Struct);
  EXPECT_EQ(point->size, 8U);
  ASSERT_EQ(point->fields.size(), 2U);
  EXPECT_EQ(point->fields[1].offset, 4U);

  // struct record: tag at 0, the point at 4 (align 4), weight at 16 (align 8), name at
  // 24. The members end at 29, padded to 32 for the 8-byte alignment of the double.
  const auto* record = named_type(types, "record");
  ASSERT_NE(record, nullptr);
  EXPECT_EQ(record->size, 32U);
  ASSERT_EQ(record->fields.size(), 4U);
  EXPECT_EQ(record->fields[1].offset, 4U);
  EXPECT_EQ(record->fields[2].offset, 16U);
  EXPECT_EQ(record->fields[3].offset, 24U);

  const auto* value = named_type(types, "value");
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->kind, donkey::TypeKind::Union);
  EXPECT_EQ(value->size, 4U);
  EXPECT_EQ(value->fields[1].offset, 0U);

  const auto* mode = named_type(types, "mode");
  ASSERT_NE(mode, nullptr);
  EXPECT_EQ(mode->kind, donkey::TypeKind::Enum);
  ASSERT_EQ(mode->enumerators.size(), 3U);
  EXPECT_EQ(mode->enumerators[1].value, 4);
  EXPECT_EQ(mode->enumerators[2].value, 5);

  // An untagged struct takes the typedef's name.
  const auto* pair = named_type(types, "pair");
  ASSERT_NE(pair, nullptr);
  EXPECT_EQ(pair->kind, donkey::TypeKind::Struct);
  EXPECT_EQ(pair->size, 4U);
  ASSERT_EQ(pair->fields.size(), 2U);
  EXPECT_EQ(pair->fields[1].offset, 2U);

  // A pointer to the struct being defined refers back to it.
  const auto* list = named_type(types, "list");
  ASSERT_NE(list, nullptr);
  EXPECT_EQ(list->size, 16U);
  const auto* next = type_by_id(types, list->fields[0].type);
  ASSERT_NE(next, nullptr);
  EXPECT_EQ(next->kind, donkey::TypeKind::Pointer);
  EXPECT_EQ(next->target, list->id);

  // A prototype: a variadic function of a struct pointer and a size_t, returning
  // int64_t. A void return has no target.
  const auto* sum = named_type(types, "sum");
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->kind, donkey::TypeKind::Function);
  EXPECT_TRUE(sum->variadic);
  ASSERT_EQ(sum->fields.size(), 2U);
  const auto* returned = type_by_id(types, sum->target);
  ASSERT_NE(returned, nullptr);
  EXPECT_EQ(returned->name, "int64_t");
  EXPECT_EQ(returned->size, 8U);
  EXPECT_TRUE(returned->is_signed);
  const auto* first_parameter = type_by_id(types, sum->fields[0].type);
  ASSERT_NE(first_parameter, nullptr);
  EXPECT_EQ(first_parameter->kind, donkey::TypeKind::Pointer);
  EXPECT_EQ(first_parameter->target, point->id);
  const auto* reset = named_type(types, "reset");
  ASSERT_NE(reset, nullptr);
  EXPECT_FALSE(reset->variadic);
  EXPECT_TRUE(reset->fields.empty());
  EXPECT_EQ(type_by_id(types, reset->target), nullptr);

  // The whole result passes the type store's checks.
  donkey::TypeTable table;
  for (const donkey::TypeDefinition& type : types) {
    table.put(type);
  }
  EXPECT_TRUE(table.validate().has_value());

  // A second parse sees the first one's types. The int32_t it needs is reused, not
  // declared again.
  donkey::TypeTable known = table;
  const auto second = donkey::parse_c_declarations(
      "typedef struct point point_t; struct pair2 { point_t p; int32_t extra; };", known);
  ASSERT_TRUE(second.has_value()) << second.diagnostic().message;
  const auto* pair2 = named_type(second.value(), "pair2");
  ASSERT_NE(pair2, nullptr);
  EXPECT_EQ(pair2->size, 12U);
  EXPECT_EQ(named_type(second.value(), "int32_t"), nullptr);

  // The ILP32 model: 4-byte pointers and long, and an unsigned plain char.
  donkey::CDeclarationOptions ilp32;
  ilp32.pointer_size = 4;
  ilp32.long_size = 4;
  ilp32.char_is_signed = false;
  const auto narrow = donkey::parse_c_declarations("struct s { long a; char *p; char c; };",
                                                   donkey::TypeTable{}, ilp32);
  ASSERT_TRUE(narrow.has_value()) << narrow.diagnostic().message;
  const auto* s = named_type(narrow.value(), "s");
  ASSERT_NE(s, nullptr);
  EXPECT_EQ(s->size, 12U);
  EXPECT_EQ(s->fields[1].offset, 4U);
  const auto* plain_char = type_by_id(narrow.value(), s->fields[2].type);
  ASSERT_NE(plain_char, nullptr);
  EXPECT_FALSE(plain_char->is_signed);
}

namespace {

struct ExpectedBits {
  const char* name;  ///< "" for an unnamed bit-field, which is padding
  std::uint64_t offset;
  std::uint8_t bit_offset;
  std::uint8_t bit_size;
};

void expect_layout(const std::vector<donkey::TypeDefinition>& types, const char* tag,
                   std::uint64_t size, std::uint64_t alignment,
                   std::initializer_list<ExpectedBits> fields) {
  SCOPED_TRACE(tag);
  const auto* type = named_type(types, tag);
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->size, size);
  donkey::TypeTable table;
  for (const donkey::TypeDefinition& definition : types) {
    table.put(definition);
  }
  ASSERT_TRUE(table.validate().has_value()) << table.validate().diagnostic().message;
  const auto aligned = table.alignment_of(type->id);
  ASSERT_TRUE(aligned.has_value());
  EXPECT_EQ(aligned.value(), alignment);
  ASSERT_EQ(type->fields.size(), fields.size());
  std::size_t index = 0;
  for (const ExpectedBits& expected : fields) {
    SCOPED_TRACE(index);
    const donkey::TypeField& field = type->fields[index++];
    EXPECT_EQ(field.name, expected.name);
    EXPECT_EQ(field.padding, std::string_view(expected.name).empty());
    EXPECT_EQ(field.offset, expected.offset);
    EXPECT_EQ(field.bit_offset, expected.bit_offset);
    EXPECT_EQ(field.bit_size, expected.bit_size);
  }
}

constexpr const char* kBitFieldDeclarations = R"(
struct b1 { unsigned a:3; unsigned b:5; unsigned c:24; char d; };
struct b2 { char a; int b:3; };
struct b3 { char a; int :0; char b; };
struct b4 { char a; int b:30; int c:3; };
struct b5 { long a:40; long b:30; };
typedef long time_t;
struct timespec { time_t tv_sec; int :8*(sizeof(time_t)-sizeof(long))*(1234==4321);
  long tv_nsec; int :8*(sizeof(time_t)-sizeof(long))*(1234!=4321); };
struct b6 { char a; int :3; char b; };
union u1 { int a:3; char b; };
struct b7 { _Bool f:1; unsigned char g:7; unsigned short h:9; };
struct t1 { char c; int :0; };
struct t2 { char c; int :3; };
union u2 { char c; int :3; };
struct t3 { char c; long :0; char d; };
)";

}  // namespace

// The layouts are GCC 13.3's: for System V x86-64 from the host compiler, for AAPCS64 from
// aarch64-linux-gnu-gcc run under qemu-aarch64 (`sizeof`, `_Alignof`, `offsetof`, and the bits each
// bit-field sets), so the parser is checked against the compilers, not against itself. An unnamed
// bit-field is kept as padding, which the type store accounts for.
TEST(Types, BitFieldsAreLaidOutAsTheCompilerLaysThemOut) {
  const auto parsed =
      donkey::parse_c_declarations(kBitFieldDeclarations, donkey::TypeTable{}, sysv_options());
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const auto& types = parsed.value();
  expect_layout(types, "b1", 8, 4,
                {{"a", 0, 0, 3}, {"b", 0, 3, 5}, {"c", 1, 0, 24}, {"d", 4, 0, 0}});
  expect_layout(types, "b2", 4, 4, {{"a", 0, 0, 0}, {"b", 1, 0, 3}});
  // A zero-width bit-field moves the next member to an int boundary, but does not align the
  // struct.
  expect_layout(types, "b3", 5, 1, {{"a", 0, 0, 0}, {"", 4, 0, 0}, {"b", 4, 0, 0}});
  // A bit-field that would cross a unit of its type starts the next unit.
  expect_layout(types, "b4", 12, 4, {{"a", 0, 0, 0}, {"b", 4, 0, 30}, {"c", 8, 0, 3}});
  expect_layout(types, "b5", 16, 8, {{"a", 0, 0, 40}, {"b", 8, 0, 30}});
  // musl's padding for a 32-bit `long`: both widths are zero on LP64.
  expect_layout(types, "timespec", 16, 8,
                {{"tv_sec", 0, 0, 0}, {"", 8, 0, 0}, {"tv_nsec", 8, 0, 0}, {"", 16, 0, 0}});
  // An unnamed bit-field pads, but its type does not align the struct.
  expect_layout(types, "b6", 3, 1, {{"a", 0, 0, 0}, {"", 1, 0, 3}, {"b", 2, 0, 0}});
  expect_layout(types, "u1", 4, 4, {{"a", 0, 0, 3}, {"b", 0, 0, 0}});
  expect_layout(types, "b7", 4, 2, {{"f", 0, 0, 1}, {"g", 0, 1, 7}, {"h", 2, 0, 9}});
  // Trailing unnamed bit-fields: the record's size counts them.
  expect_layout(types, "t1", 4, 1, {{"c", 0, 0, 0}, {"", 4, 0, 0}});
  expect_layout(types, "t2", 2, 1, {{"c", 0, 0, 0}, {"", 1, 0, 3}});
  expect_layout(types, "u2", 1, 1, {{"c", 0, 0, 0}, {"", 0, 0, 3}});
  expect_layout(types, "t3", 9, 1, {{"c", 0, 0, 0}, {"", 8, 0, 0}, {"d", 8, 0, 0}});
}

TEST(Types, Aapcs64BitFieldsAlignTheRecordToUnnamedBitFields) {
  donkey::CDeclarationOptions aapcs64;
  aapcs64.char_is_signed = false;
  aapcs64.bit_fields = donkey::CBitFieldLayout::Aapcs64;
  const auto parsed =
      donkey::parse_c_declarations(kBitFieldDeclarations, donkey::TypeTable{}, aapcs64);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const auto& types = parsed.value();
  // The same places as System V; the records an unnamed bit-field's type aligns differ.
  expect_layout(types, "b1", 8, 4,
                {{"a", 0, 0, 3}, {"b", 0, 3, 5}, {"c", 1, 0, 24}, {"d", 4, 0, 0}});
  expect_layout(types, "b3", 8, 4, {{"a", 0, 0, 0}, {"", 4, 0, 0}, {"b", 4, 0, 0}});
  expect_layout(types, "b4", 12, 4, {{"a", 0, 0, 0}, {"b", 4, 0, 30}, {"c", 8, 0, 3}});
  expect_layout(types, "b5", 16, 8, {{"a", 0, 0, 40}, {"b", 8, 0, 30}});
  expect_layout(types, "timespec", 16, 8,
                {{"tv_sec", 0, 0, 0}, {"", 8, 0, 0}, {"tv_nsec", 8, 0, 0}, {"", 16, 0, 0}});
  expect_layout(types, "b6", 4, 4, {{"a", 0, 0, 0}, {"", 1, 0, 3}, {"b", 2, 0, 0}});
  expect_layout(types, "u1", 4, 4, {{"a", 0, 0, 3}, {"b", 0, 0, 0}});
  expect_layout(types, "b7", 4, 2, {{"f", 0, 0, 1}, {"g", 0, 1, 7}, {"h", 2, 0, 9}});
  expect_layout(types, "t1", 4, 4, {{"c", 0, 0, 0}, {"", 4, 0, 0}});
  expect_layout(types, "t2", 4, 4, {{"c", 0, 0, 0}, {"", 1, 0, 3}});
  expect_layout(types, "u2", 4, 4, {{"c", 0, 0, 0}, {"", 0, 0, 3}});
  expect_layout(types, "t3", 16, 8, {{"c", 0, 0, 0}, {"", 8, 0, 0}, {"d", 8, 0, 0}});

  // Win64 (and any ABI not modelled) refuses a bit-field rather than lay it out as System V does.
  donkey::CDeclarationOptions win64;
  win64.long_size = 4;
  win64.bit_fields = donkey::CBitFieldLayout::Unmodelled;
  const auto refused = donkey::parse_c_declarations(
      "struct w { unsigned char a : 1; unsigned int b : 1; };", donkey::TypeTable{}, win64);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "cdecl.bitfield_abi");
  // A struct without bit-fields is unaffected.
  EXPECT_TRUE(
      donkey::parse_c_declarations("struct w { char a; int b; };", donkey::TypeTable{}, win64)
          .has_value());
}

// The type store checks padding fields and a record's own alignment.
TEST(Types, PaddingFieldsAndRecordAlignmentAreChecked) {
  const auto parsed = donkey::parse_c_declarations("struct t { char c; int :3; };",
                                                   donkey::TypeTable{}, sysv_options());
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  donkey::TypeTable table;
  for (const donkey::TypeDefinition& definition : parsed.value()) {
    table.put(definition);
  }
  const auto* original = named_type(parsed.value(), "t");
  ASSERT_NE(original, nullptr);
  ASSERT_TRUE(table.validate().has_value());

  donkey::TypeDefinition named = *original;
  named.fields[1].name = "x";  // a padding field has no name
  table.put(named);
  EXPECT_EQ(table.validate().diagnostic().code, "type.named_padding");

  donkey::TypeDefinition no_padding = *original;
  no_padding.fields.pop_back();  // without the padding, 2 bytes is more than the members need
  table.put(no_padding);
  EXPECT_EQ(table.validate().diagnostic().code, "type.size_mismatch");

  donkey::TypeDefinition aligned = *original;
  aligned.alignment = 4;  // as AAPCS64 lays it out: 4 bytes, aligned to 4
  aligned.size = 4;
  table.put(aligned);
  EXPECT_TRUE(table.validate().has_value()) << table.validate().diagnostic().message;
  EXPECT_EQ(table.alignment_of(aligned.id).value(), 4U);

  aligned.alignment = 3;
  table.put(aligned);
  EXPECT_EQ(table.validate().diagnostic().code, "type.bad_alignment");

  // An empty record with its own alignment follows one rule: a power of two, and a size of 0 or
  // the alignment.
  donkey::TypeDefinition empty;
  empty.id = donkey::TypeId(500);
  empty.kind = donkey::TypeKind::Struct;
  empty.name = "empty";
  empty.alignment = 8;
  donkey::TypeTable empties;
  empties.put(empty);
  EXPECT_TRUE(empties.validate().has_value()) << empties.validate().diagnostic().message;
  EXPECT_EQ(empties.alignment_of(empty.id).value(), 8U);
  empty.size = 8;
  empties.put(empty);
  EXPECT_TRUE(empties.validate().has_value()) << empties.validate().diagnostic().message;
  empty.size = 4;
  empties.put(empty);
  EXPECT_EQ(empties.validate().diagnostic().code, "type.size_mismatch");
  empty.size = 0;
  empty.alignment = 3;
  empties.put(empty);
  EXPECT_EQ(empties.validate().diagnostic().code, "type.bad_alignment");
}

// Padding fields and a record's own alignment are stored (schema v8), and a v7 project gains the
// column with every existing member read as a member.
TEST(Types, PaddingAndRecordAlignmentSurviveTheProjectAndItsMigration) {
  TempPath path("types-padding");
  donkey::CDeclarationOptions aapcs64;
  aapcs64.bit_fields = donkey::CBitFieldLayout::Aapcs64;
  const auto parsed = donkey::parse_c_declarations(
      "struct t { char c; int :3; }; struct m { char a; int b; };", donkey::TypeTable{}, aapcs64);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  donkey::TypeTable table;
  for (const donkey::TypeDefinition& definition : parsed.value()) {
    table.put(definition);
  }
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    ASSERT_TRUE(project.value().replace_types(table).has_value());
  }
  {
    auto reopened = Project::open(path.str());
    ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
    auto stored = reopened.value().types();
    ASSERT_TRUE(stored.has_value()) << stored.diagnostic().message;
    const std::vector<donkey::TypeDefinition> stored_types = stored.value().list();
    const auto* t = named_type(stored_types, "t");
    ASSERT_NE(t, nullptr);
    EXPECT_EQ(t->size, 4U);
    EXPECT_EQ(t->alignment, 4U);
    ASSERT_EQ(t->fields.size(), 2U);
    EXPECT_FALSE(t->fields[0].padding);
    EXPECT_TRUE(t->fields[1].padding);
    EXPECT_EQ(t->fields[1].bit_size, 3U);
    EXPECT_TRUE(stored.value().validate().has_value());
  }

  // Back to a v7 database: without the column, and without the padding row it would describe.
  {
    sqlite3* raw = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(raw,
                           (std::string(kDowngradeV9ToV8) +
                            "DELETE FROM type_fields WHERE padding = 1; DELETE FROM types WHERE "
                            "name = 't'; ALTER TABLE type_fields DROP COLUMN padding; ALTER TABLE "
                            "types DROP COLUMN local; PRAGMA user_version=7")
                               .c_str(),
                           nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(raw);
  }
  auto migrated = Project::open(path.str());
  ASSERT_TRUE(migrated.has_value()) << migrated.diagnostic().message;
  EXPECT_EQ(migrated.value().schema_version(), donkey::kProjectSchemaVersion);
  auto kept = migrated.value().types();
  ASSERT_TRUE(kept.has_value()) << kept.diagnostic().message;
  const std::vector<donkey::TypeDefinition> kept_types = kept.value().list();
  const auto* m = named_type(kept_types, "m");
  ASSERT_NE(m, nullptr);
  ASSERT_EQ(m->fields.size(), 2U);
  EXPECT_FALSE(m->fields[0].padding);
  EXPECT_FALSE(m->fields[1].padding);
  EXPECT_EQ(m->fields[1].offset, 4U);
}

// A migration that cannot begin its transaction changes nothing: no step runs outside it.
TEST(Types, AMigrationThatCannotBeginChangesNothing) {
  TempPath path("migration-busy");
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  }
  sqlite3* raw = nullptr;
  ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw,
                         (std::string(kDowngradeV9ToV8) +
                          "ALTER TABLE type_fields DROP COLUMN padding; ALTER TABLE types DROP "
                          "COLUMN local; PRAGMA user_version=7")
                             .c_str(),
                         nullptr, nullptr, nullptr),
            SQLITE_OK);
  // Another connection holds the write lock.
  ASSERT_EQ(sqlite3_exec(raw, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK);
  {
    auto blocked = Project::open(path.str());
    ASSERT_FALSE(blocked.has_value());
    EXPECT_EQ(blocked.diagnostic().code, "project.migration_failed");
  }
  ASSERT_EQ(sqlite3_exec(raw, "COMMIT", nullptr, nullptr, nullptr), SQLITE_OK);
  int columns = -1;
  ASSERT_EQ(sqlite3_exec(
                raw, "SELECT COUNT(*) FROM pragma_table_info('type_fields') WHERE name = 'padding'",
                [](void* out, int, char** values, char**) {
                  *static_cast<int*>(out) = std::atoi(values[0]);
                  return 0;
                },
                &columns, nullptr),
            SQLITE_OK);
  EXPECT_EQ(columns, 0);  // the v7 to v8 step did not run
  sqlite3_close(raw);
  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  EXPECT_EQ(reopened.value().schema_version(), donkey::kProjectSchemaVersion);
}

TEST(Types, ConstantExpressionsFollowC) {
  const char* text = R"(
enum e1 { A = 1 << 4, B = A | 3, C, D = ~0 + 10, E = (unsigned char)300, F = -1 < 0u,
          G = sizeof(int[3]) % 5, H = 0x10 >> 2 && 0 || 7 };
typedef int pthread_like[sizeof(long)==8?14:9];
typedef unsigned long sigset_like[128/sizeof(long)];
typedef char hex_wraps[(0xFFFFFFFF + 1) == 0];
typedef char decimal_widens[(4294967295 + 1) == 4294967296];
typedef char short_circuit[1 || 1/0];
typedef char untaken[0 ? 1/0 : 2];
typedef char unevaluated[sizeof(1/0)];
typedef char cast_to_bool[(_Bool)256 + 1];
typedef char enum_bound[C - A];
)";
  const auto parsed = donkey::parse_c_declarations(text, donkey::TypeTable{});
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const auto& types = parsed.value();
  const auto* e1 = named_type(types, "e1");
  ASSERT_NE(e1, nullptr);
  const std::vector<std::int64_t> expected = {16, 19, 20, 9, 44, 0, 2, 1};  // GCC's values
  ASSERT_EQ(e1->enumerators.size(), expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EXPECT_EQ(e1->enumerators[i].value, expected[i]) << e1->enumerators[i].name;
  }
  const auto count_of = [&](const char* name) -> std::uint64_t {
    const auto* typedef_type = named_type(types, name);
    if (typedef_type == nullptr) {
      ADD_FAILURE() << name << " is missing";
      return 0;
    }
    const auto* array = type_by_id(types, typedef_type->target);
    if (array == nullptr || array->kind != donkey::TypeKind::Array) {
      ADD_FAILURE() << name << " is not an array";
      return 0;
    }
    return array->count;
  };
  EXPECT_EQ(count_of("pthread_like"), 14U);
  EXPECT_EQ(count_of("sigset_like"), 16U);
  EXPECT_EQ(count_of("hex_wraps"), 1U);
  EXPECT_EQ(count_of("decimal_widens"), 1U);
  EXPECT_EQ(count_of("short_circuit"), 1U);
  EXPECT_EQ(count_of("untaken"), 2U);
  EXPECT_EQ(count_of("unevaluated"), 4U);
  EXPECT_EQ(count_of("cast_to_bool"), 2U);
  EXPECT_EQ(count_of("enum_bound"), 4U);

  // With a 4-byte long, `sizeof(long)==8?14:9` is 9.
  donkey::CDeclarationOptions ilp32;
  ilp32.pointer_size = 4;
  ilp32.long_size = 4;
  const auto narrow = donkey::parse_c_declarations(
      "typedef int pthread_like[sizeof(long)==8?14:9];", donkey::TypeTable{}, ilp32);
  ASSERT_TRUE(narrow.has_value()) << narrow.diagnostic().message;
  const auto* narrow_typedef = named_type(narrow.value(), "pthread_like");
  ASSERT_NE(narrow_typedef, nullptr);
  const auto* narrow_array = type_by_id(narrow.value(), narrow_typedef->target);
  ASSERT_NE(narrow_array, nullptr);
  EXPECT_EQ(narrow_array->count, 9U);
}

// A parameter list is a scope (C11 6.2.1): what it declares is not visible after it, and hides
// outer names only inside it.
TEST(Types, PrototypesAreScopes) {
  std::vector<donkey::CDeclaredName> names;
  const auto parsed = donkey::parse_c_declarations(
      "enum { N = 2 };\n"
      "void f(enum { N = 3 } x, char (*unused));\n",
      donkey::TypeTable{}, {}, &names);
  // The parenthesised declarator is refused; the scope is checked without it below.
  ASSERT_FALSE(parsed.has_value());

  const auto scoped = donkey::parse_c_declarations(
      "enum { N = 2 };\n"
      "void f(enum { N = 3 } x, char y[N]);\n"
      "typedef char after[N];\n"
      "int32_t g(struct hidden *h);\n"
      "struct hidden { int32_t x; };\n",
      donkey::TypeTable{}, {}, &names);
  ASSERT_TRUE(scoped.has_value()) << scoped.diagnostic().message;
  const auto& types = scoped.value();
  // The file-scope N is 2 again after f's prototype.
  const auto* after = named_type(types, "after");
  ASSERT_NE(after, nullptr);
  const auto* after_array = type_by_id(types, after->target);
  ASSERT_NE(after_array, nullptr);
  EXPECT_EQ(after_array->count, 2U);
  // `struct hidden` in g's prototype is its own, incomplete type, not the later definition.
  const auto* g = named_type(types, "g");
  ASSERT_NE(g, nullptr);
  ASSERT_EQ(g->fields.size(), 1U);
  const auto* pointer = type_by_id(types, g->fields[0].type);
  ASSERT_NE(pointer, nullptr);
  const auto* pointee = type_by_id(types, pointer->target);
  ASSERT_NE(pointee, nullptr);
  EXPECT_TRUE(pointee->fields.empty());
  const donkey::TypeDefinition* defined = nullptr;
  for (const donkey::TypeDefinition& type : types) {
    if (type.name == "hidden" && !type.fields.empty()) {
      defined = &type;
    }
  }
  ASSERT_NE(defined, nullptr);
  EXPECT_NE(defined->id, pointee->id);
  // Names declared inside a prototype are not listed; the file-scope ones are, once each.
  std::vector<std::string> listed;
  for (const donkey::CDeclaredName& name : names) {
    listed.push_back(name.name);
    EXPECT_FALSE(name.completes) << name.name;
  }
  EXPECT_EQ(listed, (std::vector<std::string>{"N", "f", "after", "g", "hidden"}));

  expect_located_error("enum { N = 1 }; enum { N = 2 };", "cdecl.redefinition",
                       "line 1, column 24: ");
  expect_located_error("typedef int N; enum { N };", "cdecl.redefinition", "line 1, column 23: ");
  expect_located_error("enum { N }; typedef int N;", "cdecl.redefinition", "line 1, column 25: ");
  expect_located_error("struct b; void h(struct b { int x; } *p);", "cdecl.prototype_tag",
                       "line 1, column 25: ");
}

// What a prototype declares stays out of scope in a later parse against the same table, as when
// `project type add` runs again: its types are marked local.
TEST(Types, PrototypeScopeLastsAcrossParses) {
  donkey::TypeTable table;
  const auto first =
      donkey::parse_c_declarations("void f(enum { N = 3 } x);\nint g(struct hidden *h);\n", table);
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  std::size_t local = 0;
  for (const donkey::TypeDefinition& type : first.value()) {
    table.put(type);
    local += type.local ? 1U : 0U;
  }
  EXPECT_EQ(local, 2U);  // the enum and struct hidden
  const auto second = donkey::parse_c_declarations("typedef char a[N];", table);
  ASSERT_FALSE(second.has_value());
  EXPECT_EQ(second.diagnostic().code, "cdecl.not_constant");
  const auto defined = donkey::parse_c_declarations("struct hidden { int x; };", table);
  ASSERT_TRUE(defined.has_value()) << defined.diagnostic().message;
  const auto* hidden = named_type(defined.value(), "hidden");
  ASSERT_NE(hidden, nullptr);
  EXPECT_FALSE(hidden->local);
  EXPECT_EQ(hidden->fields.size(), 1U);
}

// A parameter is an ordinary identifier in the declarators after it, and so is a prototype's
// enumeration constant: each hides a typedef or an outer constant there.
TEST(Types, ParameterNamesAndPrototypeConstantsHideOuterNames) {
  const auto hidden_typedef = donkey::parse_c_declarations(
      "typedef int N; void f(enum { N = 3 } x, char a[1][(N)+1]);", donkey::TypeTable{});
  ASSERT_TRUE(hidden_typedef.has_value()) << hidden_typedef.diagnostic().message;
  const auto* f = named_type(hidden_typedef.value(), "f");
  ASSERT_NE(f, nullptr);
  ASSERT_EQ(f->fields.size(), 2U);
  const auto* pointer = type_by_id(hidden_typedef.value(), f->fields[1].type);
  ASSERT_NE(pointer, nullptr);
  const auto* row = type_by_id(hidden_typedef.value(), pointer->target);
  ASSERT_NE(row, nullptr);
  EXPECT_EQ(row->count, 4U);  // (N)+1 with N the constant 3, not a cast of +1

  // A built-in type name is hidden the same way.
  const auto hidden_builtin = donkey::parse_c_declarations(
      "void f(enum { size_t = 3 } x, char a[1][(size_t)+1]);", donkey::TypeTable{});
  ASSERT_TRUE(hidden_builtin.has_value()) << hidden_builtin.diagnostic().message;
  const auto* g = named_type(hidden_builtin.value(), "f");
  ASSERT_NE(g, nullptr);
  ASSERT_EQ(g->fields.size(), 2U);
  const auto* g_pointer = type_by_id(hidden_builtin.value(), g->fields[1].type);
  ASSERT_NE(g_pointer, nullptr);
  const auto* g_row = type_by_id(hidden_builtin.value(), g_pointer->target);
  ASSERT_NE(g_row, nullptr);
  EXPECT_EQ(g_row->count, 4U);
  expect_located_error("void f(int uint8_t, uint8_t x);", "cdecl.unknown_type",
                       "line 1, column 21: ");
  expect_located_error("enum { N = 1 }; void f(int N, char a[1][N]);", "cdecl.not_constant",
                       "line 1, column 41: ");
  expect_located_error("typedef int T; void f(int T, T x);", "cdecl.unknown_type",
                       "line 1, column 30: ");
  expect_located_error("void f(int a, int a);", "cdecl.redefinition", "line 1, column 19: ");
  expect_located_error("enum { g }; int g(void);", "cdecl.type_and_function",
                       "line 1, column 17: ");
  expect_located_error("typedef int h; int h(void);", "cdecl.type_and_function",
                       "line 1, column 20: ");
  // The same in the other order: a typedef after a function of its name.
  expect_located_error("int h(void); typedef int h;", "cdecl.type_and_function",
                       "line 1, column 26: ");
  // Outside the list the outer names are back.
  EXPECT_TRUE(donkey::parse_c_declarations("enum { N = 1 }; void f(int N); typedef char a[N];",
                                           donkey::TypeTable{})
                  .has_value());
}

// A comma operator is a constant expression only where it is not evaluated (C11 6.6p3).
TEST(Types, ACommaOperatorIsAllowedOnlyWhereNotEvaluated) {
  const auto parsed =
      donkey::parse_c_declarations("typedef char t[sizeof((1, 2))];", donkey::TypeTable{});
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const auto* t = named_type(parsed.value(), "t");
  ASSERT_NE(t, nullptr);
  const auto* array = type_by_id(parsed.value(), t->target);
  ASSERT_NE(array, nullptr);
  EXPECT_EQ(array->count, 4U);
  expect_located_error("typedef char t[(1, 2)];", "cdecl.not_constant", "line 1, column 18: ");
}

TEST(Types, ACastKeepsItsTypeUntilAnOperatorPromotesIt) {
  const auto parsed = donkey::parse_c_declarations(
      "typedef char plain[sizeof((unsigned char)1)];\n"
      "typedef char promoted[sizeof(+(unsigned char)1)];\n"
      "typedef char boolean[sizeof((_Bool)5)];\n"
      "typedef char wide[sizeof((short)1 + (short)1)];\n"
      "typedef char narrowed[(unsigned char)-1];\n",
      donkey::TypeTable{});
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  const auto count = [&](const char* name) -> std::uint64_t {
    const auto* typedef_type = named_type(parsed.value(), name);
    const auto* array =
        typedef_type == nullptr ? nullptr : type_by_id(parsed.value(), typedef_type->target);
    return array == nullptr ? 0 : array->count;
  };
  EXPECT_EQ(count("plain"), 1U);
  EXPECT_EQ(count("promoted"), 4U);
  EXPECT_EQ(count("boolean"), 1U);
  EXPECT_EQ(count("wide"), 4U);
  EXPECT_EQ(count("narrowed"), 255U);
}

TEST(Types, ParserErrorsAreLocated) {
  expect_located_error("struct s { int x }", "cdecl.unexpected_token", "line 1, column 18: ");
  expect_located_error("typedef int T;\n  #define X 1\n", "cdecl.preprocessor",
                       "line 2, column 3: ");
  expect_located_error("/* abc\n  def", "cdecl.unterminated_comment", "line 1, column 1: ");
  expect_located_error("/* a\nb */ #pragma", "cdecl.preprocessor", "line 2, column 6: ");
  expect_located_error("int x; /* a\nb */ #pragma", "cdecl.bad_character", "line 2, column 6: ");
  expect_located_error("int x; /* a\nb */\n#pragma", "cdecl.preprocessor", "line 3, column 1: ");
  expect_located_error("typedef int T $;", "cdecl.bad_character", "line 1, column 15: ");
  expect_located_error("foo x;", "cdecl.unknown_type", "line 1, column 1: ");
  expect_located_error("struct s { int a[]; };", "cdecl.array_size_required",
                       "line 1, column 17: ");
  expect_located_error("struct s { int a : 0; };", "cdecl.bitfield_width", "line 1, column 20: ");
  expect_located_error("struct s { int a : 33; };", "cdecl.bitfield_width", "line 1, column 20: ");
  expect_located_error("struct s { int a : -1; };", "cdecl.bitfield_width", "line 1, column 20: ");
  expect_located_error("struct s { float f : 3; };", "cdecl.bitfield_type", "line 1, column 18: ");
  expect_located_error("typedef int a[1/0];", "cdecl.division_by_zero", "line 1, column 16: ");
  expect_located_error("typedef int a[1%0];", "cdecl.division_by_zero", "line 1, column 16: ");
  expect_located_error("typedef int a[x];", "cdecl.not_constant", "line 1, column 15: ");
  expect_located_error("typedef int a[-1];", "cdecl.array_size_required", "line 1, column 15: ");
  expect_located_error("typedef int a[1 << 40];", "cdecl.bad_shift", "line 1, column 17: ");
  expect_located_error("typedef int a[1 << -1];", "cdecl.bad_shift", "line 1, column 17: ");
  expect_located_error("enum e { A = 2147483647 + 1 };", "cdecl.constant_overflow",
                       "line 1, column 25: ");
  expect_located_error("enum e { A = -(-2147483647 - 1) };", "cdecl.constant_overflow",
                       "line 1, column 14: ");
  expect_located_error("typedef int a[(-2147483647 - 1) / -1];", "cdecl.constant_overflow",
                       "line 1, column 33: ");
  expect_located_error("typedef int a[sizeof(struct nope)];", "cdecl.incomplete_type",
                       "line 1, column 22: ");
  expect_located_error("typedef int a[(int *)1];", "cdecl.not_integer", "line 1, column 16: ");
  expect_located_error("typedef int a[1uu];", "cdecl.bad_number", "line 1, column 15: ");
  expect_located_error("struct s { int a; }; struct s { int b; };", "cdecl.redefinition",
                       "line 1, column 29: ");
  expect_located_error("struct s {", "cdecl.unexpected_token", "line 1, column 11: ");
  expect_located_error("struct list2 { struct nope n; };", "cdecl.incomplete_type",
                       "line 1, column 28: ");
  expect_located_error("enum e { A = 3000000000 };", "cdecl.enum_value_range",
                       "line 1, column 14: ");
  expect_located_error("typedef char c[99999999999999999999];", "cdecl.number_too_large",
                       "line 1, column 16: ");
  expect_located_error(std::string("typedef int ") + std::string(65, '*') + "p;", "cdecl.nesting",
                       "line 1, column 77: ");
  // Expression nesting is bounded for the whole parse, also through structs inside `sizeof`.
  std::string nested_sizeof = "typedef char t[";
  for (int i = 0; i < 40; ++i) {
    nested_sizeof += "sizeof(struct { char a[";
  }
  nested_sizeof += "1";
  for (int i = 0; i < 40; ++i) {
    nested_sizeof += "]; })";
  }
  nested_sizeof += "];";
  const auto nested = donkey::parse_c_declarations(nested_sizeof, donkey::TypeTable{});
  ASSERT_FALSE(nested.has_value());
  EXPECT_EQ(nested.diagnostic().code, "cdecl.nesting");
  expect_located_error(
      "typedef char t[" + std::string(100, '(') + "1" + std::string(100, ')') + "];",
      "cdecl.nesting", "line 1, column ");
  std::string minuses;
  for (int i = 0; i < 100; ++i) {
    minuses += "- ";
  }
  expect_located_error("typedef char t[" + minuses + "1];", "cdecl.nesting", "line 1, column ");
  // `++` and `--` are C operators the subset does not have, not two signs.
  expect_located_error("typedef char t[1++1];", "cdecl.unexpected_token", "line 1, column 17: ");
  expect_located_error("typedef char t[1--1];", "cdecl.unexpected_token", "line 1, column 17: ");
  expect_located_error("typedef _Bool flag; struct s { flag f : 2; };", "cdecl.bitfield_width",
                       "line 1, column 41: ");
  // An array of arrays whose total size does not fit in 64 bits is refused by the
  // type store's whole-table check.
  expect_located_error("typedef long long huge[9223372036854775807][4];", "cdecl.invalid_type", "");

  const std::string huge(donkey::kMaxCDeclarationBytes + 1, ' ');
  const auto too_large = donkey::parse_c_declarations(huge, donkey::TypeTable{});
  ASSERT_FALSE(too_large.has_value());
  EXPECT_EQ(too_large.diagnostic().status, donkey::Status::ResourceLimit);
  EXPECT_EQ(too_large.diagnostic().code, "cdecl.too_large");

  donkey::CDeclarationOptions bad;
  bad.pointer_size = 3;
  const auto refused = donkey::parse_c_declarations("int x;", donkey::TypeTable{}, bad);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "cdecl.bad_options");
}

TEST(Types, DwarfStructsMatchTheirByteSize) {
  auto loaded = donkey::load_binary(DONKEY_TEST_DEBUGGEE_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto info = donkey::read_debug_info(loaded.value().image, loaded.value().data);
  if (!info && info.diagnostic().code == "dwarf.not_present") {
    GTEST_SKIP() << "the toolchain put no DWARF in the debuggee";
  }
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  const donkey::TypeTable table = donkey::types_from_debug_info(info.value());
  const auto valid = table.validate();
  std::size_t checked = 0;
  // Every struct and union the reader found, with its size, so that a failure says what was read.
  std::string seen;
  for (const auto& [offset, source] : info.value().types) {
    if (source.kind != donkey::DebugTypeKind::Struct &&
        source.kind != donkey::DebugTypeKind::Union) {
      continue;
    }
    seen += " " + source.name + "(" + std::to_string(source.byte_size) + ")";
    if (source.byte_size == 0) {
      continue;  // a declaration only: no size to compare
    }
    const donkey::TypeId id(offset + 1);
    auto size = table.size_of(id);
    ASSERT_TRUE(size.has_value()) << source.name << ": " << size.diagnostic().message;
    EXPECT_EQ(size.value(), source.byte_size) << source.name;
    ++checked;
  }
  EXPECT_GT(checked, 0U) << "the debuggee has structs to check; " << info.value().types.size()
                         << " debug types were read; struct and union sizes seen:" << seen;
}

}  // namespace

// The DataRange text is "<element size>:<count>", canonical and bounded: no signs, no leading
// zeros, sizes 0, 1, 2, 4 or 8, and at most 16 MiB covered.
TEST(Project, DataRangeTextIsCanonicalAndBounded) {
  std::uint64_t element_size = 0;
  std::uint64_t count = 0;
  EXPECT_TRUE(donkey::parse_data_range_text("0:1", element_size, count));
  EXPECT_EQ(element_size, 0U);
  EXPECT_EQ(count, 1U);
  EXPECT_TRUE(donkey::parse_data_range_text("8:2097152", element_size, count));
  EXPECT_EQ(element_size, 8U);
  EXPECT_EQ(count, 2097152U);
  EXPECT_EQ(donkey::format_data_range_text(8, 2097152), "8:2097152");
  EXPECT_EQ(donkey::format_data_range_text(0, 5), "0:5");
  for (const char* bad : {"", "3:2", "1:0", "1:", ":4", "01:4", "+1:4", "1:-4", "1 :4", "1:4:5",
                          "8:2097153", "0:16777217", "16:1", "1:99999999999999999999"}) {
    EXPECT_FALSE(donkey::parse_data_range_text(bad, element_size, count)) << bad;
  }
}

// G12-T1: a code start and data ranges are stored, come back in order after a reopen, and text
// that does not fit the kind is refused with a code, never stored.
// G12-T2: a string is a DataRange whose text is "string:<bytes>", the terminator included. It is
// read as an array of one-byte elements, and it is stored and read back like any other range.
// A string of zero bytes, a bad number, or a size past the limit is refused.
TEST(Project, ParsesAndStoresStringRangesAndRefusesBadStringText) {
  std::uint64_t element_size = 9;
  std::uint64_t count = 9;
  donkey::StringEncoding encoding = donkey::StringEncoding::None;
  EXPECT_TRUE(donkey::parse_data_extent("string:12", element_size, count, encoding));
  EXPECT_EQ(encoding, donkey::StringEncoding::Bytes);
  EXPECT_EQ(element_size, 1U);
  EXPECT_EQ(count, 12U);
  EXPECT_TRUE(donkey::parse_data_extent("4:16", element_size, count, encoding));
  EXPECT_EQ(encoding, donkey::StringEncoding::None);
  EXPECT_EQ(element_size, 4U);
  EXPECT_EQ(count, 16U);
  EXPECT_EQ(donkey::format_string_range_text(12), "string:12");
  for (const char* bad : {"string:0", "string:", "string:01", "string:-1", "string:17000000",
                          "string:1x", "string"}) {
    EXPECT_FALSE(donkey::parse_data_extent(bad, element_size, count, encoding)) << bad;
  }

  // G12-T2: "string16:<bytes>" is UTF-16LE with its two-byte terminator. It reads as 2-byte
  // elements, so analysis treats it as an array of code units. The byte count must be even and
  // at least 2, and within the same bound as every data range.
  EXPECT_TRUE(donkey::parse_data_extent("string16:14", element_size, count, encoding));
  EXPECT_EQ(encoding, donkey::StringEncoding::Utf16Le);
  EXPECT_EQ(element_size, 2U);
  EXPECT_EQ(count, 7U);
  EXPECT_TRUE(donkey::parse_data_extent("string16:2", element_size, count, encoding));
  EXPECT_EQ(count, 1U);
  EXPECT_TRUE(donkey::parse_data_extent("string16:16777216", element_size, count, encoding));
  EXPECT_EQ(donkey::format_utf16_range_text(14), "string16:14");
  for (const char* bad : {"string16:0", "string16:", "string16:3", "string16:15", "string16:x",
                          "string16:16777218", "string16:-2"}) {
    EXPECT_FALSE(donkey::parse_data_extent(bad, element_size, count, encoding)) << bad;
  }

  TempPath path("string-kind");
  const std::int64_t image_id = make_project(path.str(), "kept");
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  EXPECT_TRUE(
      project.value()
          .set_annotation(image_id, donkey::AnnotationKind::DataRange, 0x400180, "string:12")
          .has_value());
  EXPECT_FALSE(
      project.value()
          .set_annotation(image_id, donkey::AnnotationKind::DataRange, 0x400190, "string:0")
          .has_value());
  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto rows = reopened.value().annotations(image_id);
  ASSERT_TRUE(rows.has_value()) << rows.diagnostic().message;
  EXPECT_NE(std::find_if(rows.value().begin(), rows.value().end(),
                         [](const donkey::Annotation& row) {
                           return row.address == 0x400180 && row.text == "string:12";
                         }),
            rows.value().end());
}

TEST(Project, StoresCodeStartsAndDataRangesAndRefusesOtherText) {
  TempPath path("code-data-kinds");
  const std::int64_t image_id = make_project(path.str(), "kept");
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;

  EXPECT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::CodeStart, 0x400109, "code")
                  .has_value());
  EXPECT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::DataRange, 0x40010c, "1:4")
                  .has_value());
  EXPECT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::DataRange, 0x400200, "0:8")
                  .has_value());

  const std::pair<donkey::AnnotationKind, const char*> refused[] = {
      {donkey::AnnotationKind::CodeStart, "yes"},
      {donkey::AnnotationKind::DataRange, "3:2"},
      {donkey::AnnotationKind::DataRange, "8:2097153"},
  };
  for (const auto& [kind, text] : refused) {
    auto result = project.value().set_annotation(image_id, kind, 0x400300, text);
    ASSERT_FALSE(result.has_value()) << text;
    EXPECT_EQ(result.diagnostic().code, "project.annotation_text_invalid") << text;
  }

  // A batch with one bad row is refused as a whole, so the good row is not written either.
  const std::vector<donkey::Annotation> batch{
      {donkey::AnnotationKind::CodeStart, 0x400500, "code"},
      {donkey::AnnotationKind::DataRange, 0x400504, "4:0"},
  };
  auto replaced = project.value().replace_annotations(image_id, batch);
  ASSERT_FALSE(replaced.has_value());
  EXPECT_EQ(replaced.diagnostic().code, "project.annotation_text_invalid");

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto rows = reopened.value().annotations(image_id);
  ASSERT_TRUE(rows.has_value()) << rows.diagnostic().message;
  std::vector<std::string> seen;
  for (const donkey::Annotation& row : rows.value()) {
    seen.push_back(std::string(donkey::annotation_kind_name(row.kind)) + "@" +
                   std::to_string(row.address) + "=" + row.text);
  }
  // The helper stores its own comment at 0x10; the three below are the ones this test added.
  EXPECT_EQ(seen.size(), 4U);
  EXPECT_NE(std::find(seen.begin(), seen.end(), "comment@16=kept"), seen.end());
  EXPECT_NE(std::find(seen.begin(), seen.end(), "code@4194569=code"), seen.end());
  EXPECT_NE(std::find(seen.begin(), seen.end(), "data@4194572=1:4"), seen.end());
  EXPECT_NE(std::find(seen.begin(), seen.end(), "data@4194816=0:8"), seen.end());
}

// A flexible array member is the last member of a struct and adds no size: its element sets the
// alignment, and the struct ends where the members before it end. Anywhere else it is refused.
TEST(Types, FlexibleArrayMembersAddNoSize) {
  donkey::TypeTable table;
  table.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "char", 1, true));
  table.put(scalar(donkey::TypeId(2), donkey::TypeKind::Integer, "int", 4, true));
  donkey::TypeDefinition open = scalar(donkey::TypeId(3), donkey::TypeKind::Array, "", 0);
  open.target = donkey::TypeId(2);
  open.count_known = false;
  table.put(std::move(open));

  // struct { int n; int data[]; }: 4 bytes, aligned to 4.
  donkey::TypeTable counted = table;
  counted.put(record(donkey::TypeId(4), donkey::TypeKind::Struct, "counted", 4,
                     {member("n", 0, donkey::TypeId(2)), member("data", 4, donkey::TypeId(3))}));
  EXPECT_TRUE(counted.validate().has_value());
  EXPECT_EQ(counted.size_of(donkey::TypeId(4)).value(), 4U);
  EXPECT_EQ(counted.alignment_of(donkey::TypeId(4)).value(), 4U);

  // struct { char c; int data[]; } with the array at 2 is misaligned for its int elements.
  donkey::TypeTable misaligned = table;
  misaligned.put(record(donkey::TypeId(5), donkey::TypeKind::Struct, "gap", 4,
                        {member("c", 0, donkey::TypeId(1)), member("data", 2, donkey::TypeId(3))}));
  EXPECT_EQ(misaligned.validate().diagnostic().code, "type.misaligned_field");

  // The flexible array must be the last member.
  donkey::TypeTable middle = table;
  middle.put(record(donkey::TypeId(6), donkey::TypeKind::Struct, "middle", 8,
                    {member("data", 0, donkey::TypeId(3)), member("n", 4, donkey::TypeId(2))}));
  EXPECT_EQ(middle.validate().diagnostic().code, "type.flexible_member_not_last");

  // Alone, the array of unknown bound is not a type with a size; it validates, and asking for its
  // size fails. As the element of a complete array it is refused by value.
  EXPECT_TRUE(table.validate().has_value());
  const auto size = table.size_of(donkey::TypeId(3));
  ASSERT_FALSE(size.has_value());
  EXPECT_EQ(size.diagnostic().code, "type.incomplete_array");
  donkey::TypeTable nested = table;
  donkey::TypeDefinition outer = scalar(donkey::TypeId(7), donkey::TypeKind::Array, "", 0);
  outer.target = donkey::TypeId(3);
  outer.count = 2;
  nested.put(std::move(outer));
  EXPECT_EQ(nested.validate().diagnostic().code, "type.incomplete_array");
}

// A scalar may be aligned to less than its size, as an eight-byte integer is in a 32-bit unit. The
// alignment must be a power of two, and no larger than the size.
TEST(Types, ScalarAlignmentIsAtMostItsSize) {
  donkey::TypeTable table;
  table.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "char", 1, true));
  donkey::TypeDefinition wide =
      scalar(donkey::TypeId(2), donkey::TypeKind::Integer, "long long", 8, true);
  wide.alignment = 4;
  table.put(std::move(wide));
  // struct { char c; long long x; } with x at 4: 12 bytes, aligned to 4.
  table.put(record(donkey::TypeId(3), donkey::TypeKind::Struct, "pair", 12,
                   {member("c", 0, donkey::TypeId(1)), member("x", 4, donkey::TypeId(2))}));
  EXPECT_TRUE(table.validate().has_value());
  EXPECT_EQ(table.alignment_of(donkey::TypeId(2)).value(), 4U);
  EXPECT_EQ(table.size_of(donkey::TypeId(3)).value(), 12U);
  EXPECT_EQ(table.alignment_of(donkey::TypeId(3)).value(), 4U);

  donkey::TypeTable above = table;
  donkey::TypeDefinition too_aligned =
      scalar(donkey::TypeId(4), donkey::TypeKind::Integer, "int", 4, true);
  too_aligned.alignment = 8;
  above.put(std::move(too_aligned));
  EXPECT_EQ(above.validate().diagnostic().code, "type.bad_alignment");

  donkey::TypeTable odd = table;
  donkey::TypeDefinition three =
      scalar(donkey::TypeId(4), donkey::TypeKind::Integer, "int", 4, true);
  three.alignment = 3;
  odd.put(std::move(three));
  EXPECT_EQ(odd.validate().diagnostic().code, "type.bad_alignment");
}

// DWARF gives an array with no bound the flag that makes it a flexible array member, and a zero
// bound stays a complete array of no elements. An eight-byte base type keeps its alignment of four.
TEST(Types, DwarfUnboundedArraysAndAlignmentsCarryThrough) {
  donkey::DebugInfo info;
  donkey::DebugType int_type;
  int_type.kind = donkey::DebugTypeKind::Base;
  int_type.name = "int";
  int_type.byte_size = 4;
  int_type.encoding = 5;
  info.types[0x10] = int_type;
  donkey::DebugType wide;
  wide.kind = donkey::DebugTypeKind::Base;
  wide.name = "long long";
  wide.byte_size = 8;
  wide.encoding = 5;
  wide.alignment = 4;
  info.types[0x18] = wide;
  donkey::DebugType open;
  open.kind = donkey::DebugTypeKind::Array;
  open.target = 0x10;
  open.bound_known = false;
  info.types[0x20] = open;
  donkey::DebugType empty;
  empty.kind = donkey::DebugTypeKind::Array;
  empty.target = 0x10;
  info.types[0x28] = empty;

  const donkey::TypeTable table = donkey::types_from_debug_info(info);
  const donkey::TypeDefinition* flexible = table.find(donkey::TypeId(0x21));
  ASSERT_NE(flexible, nullptr);
  EXPECT_FALSE(flexible->count_known);
  const donkey::TypeDefinition* zero_length = table.find(donkey::TypeId(0x29));
  ASSERT_NE(zero_length, nullptr);
  EXPECT_TRUE(zero_length->count_known);
  EXPECT_EQ(zero_length->count, 0U);
  ASSERT_NE(table.find(donkey::TypeId(0x19)), nullptr);
  EXPECT_EQ(table.find(donkey::TypeId(0x19))->alignment, 4U);
  EXPECT_TRUE(table.validate().has_value());
}

// The unknown bound and the alignment are stored, so a reopened project gives the same layout.
TEST(Types, FlexibleArraysAndScalarAlignmentsSurviveTheProject) {
  TempPath path("types-flexible");
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());

  const donkey::TypeId int32(1);
  const donkey::TypeId wide(2);
  const donkey::TypeId flexible(3);
  const donkey::TypeId counted(4);
  donkey::TypeTable table;
  table.put(scalar(int32, donkey::TypeKind::Integer, "int", 4, true));
  donkey::TypeDefinition eight = scalar(wide, donkey::TypeKind::Integer, "long long", 8, true);
  eight.alignment = 4;
  table.put(std::move(eight));
  donkey::TypeDefinition open = scalar(flexible, donkey::TypeKind::Array, "", 0);
  open.target = int32;
  open.count_known = false;
  table.put(std::move(open));
  table.put(record(counted, donkey::TypeKind::Struct, "counted", 4,
                   {member("n", 0, int32), member("data", 4, flexible)}));

  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value());
    ASSERT_TRUE(project.value().replace_types(table).has_value());
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto stored = reopened.value().types();
  ASSERT_TRUE(stored.has_value()) << stored.diagnostic().message;
  const donkey::TypeDefinition* read_open = stored.value().find(flexible);
  ASSERT_NE(read_open, nullptr);
  EXPECT_FALSE(read_open->count_known);
  ASSERT_NE(stored.value().find(wide), nullptr);
  EXPECT_EQ(stored.value().find(wide)->alignment, 4U);
  EXPECT_EQ(stored.value().alignment_of(counted).value(), 4U);
  EXPECT_TRUE(stored.value().validate().has_value());
}

// The formal parameters of a DWARF subroutine type come through as the function's fields, with
// their types, so a prototype read from DWARF keeps its signature.
TEST(Types, DwarfSubroutineTypesKeepTheirParameters) {
  donkey::DebugInfo info;
  donkey::DebugType int_type;
  int_type.kind = donkey::DebugTypeKind::Base;
  int_type.name = "int";
  int_type.byte_size = 4;
  int_type.encoding = 5;
  info.types[0x10] = int_type;
  donkey::DebugType signature;
  signature.kind = donkey::DebugTypeKind::Function;
  signature.target = 0x10;
  signature.members = {donkey::DebugMember{"a", 0x10, 0}, donkey::DebugMember{"b", 0x10, 0}};
  info.types[0x20] = signature;
  const donkey::TypeTable table = donkey::types_from_debug_info(info);
  const donkey::TypeDefinition* function = table.find(donkey::TypeId(0x21));
  ASSERT_NE(function, nullptr);
  ASSERT_EQ(function->fields.size(), 2U);
  EXPECT_EQ(function->fields[1].name, "b");
  EXPECT_EQ(function->fields[1].type, donkey::TypeId(0x11));
  EXPECT_TRUE(table.names_function(donkey::TypeId(0x21)));
  EXPECT_FALSE(table.names_function(donkey::TypeId(0x11)));
}

// G05-T1: a type that refers to a DIE the reader did not record is skipped with a diagnostic,
// and everything that depends on it goes too; the rest is merged into the existing table, with a
// second unit's copy of a type kept once.
TEST(Types, AttachSkipsTypesThatCannotBeRepresented) {
  donkey::DebugInfo info;
  donkey::DebugType int_type;
  int_type.kind = donkey::DebugTypeKind::Base;
  int_type.name = "int";
  int_type.byte_size = 4;
  int_type.encoding = 5;
  info.types[0x10] = int_type;
  donkey::DebugType good;
  good.kind = donkey::DebugTypeKind::Struct;
  good.name = "good";
  good.byte_size = 4;
  good.members = {donkey::DebugMember{"n", 0x10, 0}};
  info.types[0x20] = good;
  donkey::DebugType broken;
  broken.kind = donkey::DebugTypeKind::Struct;
  broken.name = "broken";
  broken.byte_size = 4;
  broken.members = {donkey::DebugMember{"absent", 0x99, 0}};  // 0x99 was not recorded
  info.types[0x30] = broken;
  donkey::DebugType holds_broken;
  holds_broken.kind = donkey::DebugTypeKind::Struct;
  holds_broken.name = "holds_broken";
  holds_broken.byte_size = 4;
  holds_broken.members = {donkey::DebugMember{"b", 0x30, 0}};
  info.types[0x38] = holds_broken;
  donkey::DebugType mis_sized;
  mis_sized.kind = donkey::DebugTypeKind::Struct;
  mis_sized.name = "mis_sized";
  mis_sized.byte_size = 5;  // an int member needs 4, padded to 4
  mis_sized.members = {donkey::DebugMember{"n", 0x10, 0}};
  info.types[0x48] = mis_sized;
  info.types[0x50] = good;  // the second unit describes `good` again

  donkey::TypeTable existing;
  existing.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "int", 4, true));
  donkey::DebugTypeAttach attached;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable merged =
      donkey::attach_debug_types(existing, info, &attached, &diagnostics);

  EXPECT_TRUE(merged.validate().has_value());
  EXPECT_EQ(attached.added, 1U);
  EXPECT_EQ(attached.reused, 2U);   // the base type and the second `good`
  EXPECT_EQ(attached.skipped, 3U);  // broken, holds_broken and mis_sized
  EXPECT_EQ(diagnostics.size(), 3U);
  EXPECT_NE(merged.find(donkey::TypeId(1)), nullptr);
  std::size_t named_good = 0;
  for (const donkey::TypeDefinition& type : merged.list()) {
    named_good += type.name == "good" ? 1U : 0U;
    EXPECT_NE(type.name, "broken");
    EXPECT_NE(type.name, "holds_broken");
    EXPECT_NE(type.name, "mis_sized");
  }
  EXPECT_EQ(named_good, 1U);
}

// G05-T1: a type is merged only with one that is structurally equal, not merely of the same
// name, size and kind. Two local `struct S` with different members stay apart, the same struct
// from two units keeps one entry, a recursive struct compares equal to its copy, and enumerators
// and typedef targets take part in the comparison.
TEST(Types, AttachMergesOnlyStructurallyEqualTypes) {
  donkey::DebugInfo info;
  const auto base = [&info](std::uint64_t offset, const char* name, std::uint64_t size,
                            bool is_signed) {
    donkey::DebugType type;
    type.kind = donkey::DebugTypeKind::Base;
    type.name = name;
    type.byte_size = size;
    type.encoding = is_signed ? 5 : 7;
    info.types[offset] = type;
  };
  base(0x10, "int", 4, true);
  base(0x18, "char", 1, true);
  base(0x20, "unsigned int", 4, false);

  // struct S { int a; int b; } and struct S { char c[4]; int b; }: same name, size and kind.
  donkey::DebugType first_s;
  first_s.kind = donkey::DebugTypeKind::Struct;
  first_s.name = "S";
  first_s.byte_size = 8;
  first_s.members = {donkey::DebugMember{"a", 0x10, 0}, donkey::DebugMember{"b", 0x10, 4}};
  info.types[0x30] = first_s;
  donkey::DebugType chars;
  chars.kind = donkey::DebugTypeKind::Array;
  chars.target = 0x18;
  chars.element_count = 4;
  info.types[0x40] = chars;
  donkey::DebugType other_s = first_s;
  other_s.members = {donkey::DebugMember{"c", 0x40, 0}, donkey::DebugMember{"b", 0x10, 4}};
  info.types[0x48] = other_s;
  info.types[0x50] = first_s;  // the second unit describes the first S again

  // An enum the DWARF describes without enumerators (the reader records none).
  donkey::DebugType colour;
  colour.kind = donkey::DebugTypeKind::Enum;
  colour.name = "E";
  colour.byte_size = 4;
  info.types[0x58] = colour;

  // typedef T int; and typedef T unsigned int;
  donkey::DebugType word;
  word.kind = donkey::DebugTypeKind::Typedef;
  word.name = "T";
  word.target = 0x10;
  info.types[0x60] = word;
  donkey::DebugType other_word = word;
  other_word.target = 0x20;
  info.types[0x68] = other_word;

  // struct node { int v; struct node *next; }, described twice.
  const auto node = [&info](std::uint64_t offset, std::uint64_t pointer_offset) {
    donkey::DebugType pointer;
    pointer.kind = donkey::DebugTypeKind::Pointer;
    pointer.byte_size = 8;
    pointer.target = offset;
    info.types[pointer_offset] = pointer;
    donkey::DebugType type;
    type.kind = donkey::DebugTypeKind::Struct;
    type.name = "node";
    type.byte_size = 16;
    type.members = {donkey::DebugMember{"v", 0x10, 0},
                    donkey::DebugMember{"next", pointer_offset, 8}};
    info.types[offset] = type;
  };
  node(0x70, 0x78);
  node(0x80, 0x88);

  donkey::TypeTable existing;
  existing.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "int", 4, true));
  donkey::TypeDefinition stored_enum = scalar(donkey::TypeId(2), donkey::TypeKind::Enum, "E", 4);
  stored_enum.enumerators = {donkey::TypeEnumerator{"A", 1}};
  existing.put(std::move(stored_enum));

  donkey::DebugTypeAttach attached;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable merged =
      donkey::attach_debug_types(existing, info, &attached, &diagnostics);

  EXPECT_TRUE(merged.validate().has_value());
  EXPECT_TRUE(diagnostics.empty());
  const auto named_count = [&merged](const char* name, donkey::TypeKind kind) {
    std::size_t count = 0;
    for (const donkey::TypeDefinition& type : merged.list()) {
      count += type.kind == kind && type.name == name ? 1U : 0U;
    }
    return count;
  };
  EXPECT_EQ(named_count("S", donkey::TypeKind::Struct), 2U);
  EXPECT_EQ(named_count("T", donkey::TypeKind::Typedef), 2U);
  EXPECT_EQ(named_count("node", donkey::TypeKind::Struct), 1U);
  // The stored enum has an enumerator; the DWARF one has none, so they are not the same type.
  EXPECT_EQ(named_count("E", donkey::TypeKind::Enum), 2U);
  // Both S shapes survive: the first unit's {a, b} and the other's {c, b}.
  bool saw_a = false;
  bool saw_c = false;
  for (const donkey::TypeDefinition& type : merged.list()) {
    if (type.kind == donkey::TypeKind::Struct && type.name == "S" && !type.fields.empty()) {
      saw_a = saw_a || type.fields.front().name == "a";
      saw_c = saw_c || type.fields.front().name == "c";
    }
  }
  EXPECT_TRUE(saw_a);
  EXPECT_TRUE(saw_c);
}

// G05-T1: importing an image with DWARF attaches its struct, union, enum, typedef and base types
// to the project's type store. The fixture (tests/fixtures/dwarf/types_*.c) has two compilation
// units describing the same types, one entry each, and a struct with a bit-field, whose bit
// placement the reader does not record: it is skipped with a diagnostic while the import succeeds.
#if defined(DONKEY_TEST_DWARF_TYPES_PATH)
TEST(Types, ImportAttachesDwarfTypesDeduplicatedAcrossUnits) {
  auto loaded = donkey::load_binary(DONKEY_TEST_DWARF_TYPES_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto info = donkey::read_debug_info(loaded.value().image, loaded.value().data);
  if (!info && info.diagnostic().code == "dwarf.not_present") {
    GTEST_SKIP() << "the toolchain put no DWARF in the fixture";
  }
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value());

  TempPath path("dwarf-attach");
  donkey::DebugTypeAttach attached;
  std::vector<donkey::Diagnostic> diagnostics;
  donkey::ImportOptions options;
  options.debug_info = &info.value();
  options.types = &attached;
  options.type_diagnostics = &diagnostics;
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto imported = project.value().import(loaded.value(), analysis.value(), options);
    ASSERT_TRUE(imported.has_value()) << imported.diagnostic().message;
    // The malformed type is reported, never a reason to fail the import.
    EXPECT_GT(attached.added, 0U);
    EXPECT_GT(attached.reused, 0U);
    EXPECT_GT(attached.skipped, 0U);
    EXPECT_FALSE(diagnostics.empty());
    // A reused options struct whose image has no types reports zero, not the earlier counts.
    donkey::DebugInfo no_types;
    options.debug_info = &no_types;
    auto second = project.value().import(loaded.value(), analysis.value(), options);
    ASSERT_TRUE(second.has_value()) << second.diagnostic().message;
    EXPECT_EQ(attached.added, 0U);
    EXPECT_EQ(attached.reused, 0U);
    EXPECT_EQ(attached.skipped, 0U);
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto stored = reopened.value().types();
  ASSERT_TRUE(stored.has_value()) << stored.diagnostic().message;
  EXPECT_TRUE(stored.value().validate().has_value());

  const auto named = [&stored](const char* name,
                               donkey::TypeKind kind) -> const donkey::TypeDefinition* {
    for (const donkey::TypeDefinition& type : stored.value().list()) {
      if (type.kind == kind && type.name == name) {
        return stored.value().find(type.id);
      }
    }
    return nullptr;
  };
  const auto named_count = [&stored](const char* name, donkey::TypeKind kind) {
    std::size_t count = 0;
    for (const donkey::TypeDefinition& type : stored.value().list()) {
      count += type.kind == kind && type.name == name ? 1U : 0U;
    }
    return count;
  };

  // A struct with its members, and the nested struct behind one of them.
  const donkey::TypeDefinition* nested = named("fixture_nested", donkey::TypeKind::Struct);
  ASSERT_NE(nested, nullptr);
  ASSERT_EQ(nested->fields.size(), 2U);
  EXPECT_EQ(nested->fields[0].name, "number");
  EXPECT_EQ(nested->fields[1].name, "inner");
  const donkey::TypeDefinition* inner = stored.value().find(nested->fields[1].type);
  ASSERT_NE(inner, nullptr);
  EXPECT_EQ(inner->kind, donkey::TypeKind::Struct);
  ASSERT_EQ(inner->fields.size(), 2U);
  EXPECT_EQ(inner->fields[0].name, "letter");
  EXPECT_EQ(inner->fields[1].name, "count");

  // The enum, the union, and the typedef resolving to its underlying unsigned integer.
  const donkey::TypeDefinition* color = named("fixture_color", donkey::TypeKind::Enum);
  ASSERT_NE(color, nullptr);
  EXPECT_TRUE(color->size == 1 || color->size == 2 || color->size == 4 || color->size == 8);
  EXPECT_NE(named("fixture_numbers", donkey::TypeKind::Union), nullptr);
  EXPECT_NE(named("int", donkey::TypeKind::Integer), nullptr);
  const donkey::TypeDefinition* word = named("fixture_word", donkey::TypeKind::Typedef);
  ASSERT_NE(word, nullptr);
  const donkey::TypeDefinition* underlying = stored.value().find(word->target);
  ASSERT_NE(underlying, nullptr);
  EXPECT_EQ(underlying->kind, donkey::TypeKind::Integer);
  EXPECT_FALSE(underlying->is_signed);

  // Described by both compilation units: one entry each.
  EXPECT_EQ(named_count("fixture_shared", donkey::TypeKind::Struct), 1U);
  EXPECT_EQ(named_count("fixture_color", donkey::TypeKind::Enum), 1U);
  EXPECT_EQ(named_count("fixture_word", donkey::TypeKind::Typedef), 1U);

  // The struct with the bit-field is skipped, and the diagnostic says which one.
  EXPECT_EQ(named("fixture_malformed", donkey::TypeKind::Struct), nullptr);
  bool reported = false;
  for (const donkey::Diagnostic& diagnostic : diagnostics) {
    if (diagnostic.code == "type.dwarf_skipped" &&
        diagnostic.message.find("fixture_malformed") != std::string::npos) {
      reported = true;
    }
  }
  EXPECT_TRUE(reported);
}
#endif

// G05-T1 review findings. Each rule runs on a DWARF graph built by hand, so it is exercised on
// every host without a compiler. Keys of DebugInfo::types are DIE offsets and must be non-zero.
namespace {

donkey::DebugType debug_type(donkey::DebugTypeKind kind, const char* name, std::uint64_t size) {
  donkey::DebugType type;
  type.kind = kind;
  type.name = name;
  type.byte_size = size;
  return type;
}

donkey::DebugType debug_int(const char* name, std::uint64_t size) {
  donkey::DebugType type = debug_type(donkey::DebugTypeKind::Base, name, size);
  type.encoding = 5;  // DW_ATE_signed
  return type;
}

donkey::DebugType debug_record(donkey::DebugTypeKind kind, const char* name, std::uint64_t size,
                               std::vector<donkey::DebugMember> members) {
  donkey::DebugType type = debug_type(kind, name, size);
  type.members = std::move(members);
  return type;
}

bool table_has(const donkey::TypeTable& table, const char* name, donkey::TypeKind kind) {
  for (const donkey::TypeDefinition& type : table.list()) {
    if (type.kind == kind && type.name == name) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(Types, DwarfBitFieldTypeIsSkippedWithItsDependentsAndNothingElse) {
  donkey::DebugInfo info;
  info.types[1] = debug_int("int", 4);
  info.types[2] = debug_record(donkey::DebugTypeKind::Struct, "flagged", 4,
                               {donkey::DebugMember{"flag", 1, 0, true}});
  donkey::DebugType alias = debug_type(donkey::DebugTypeKind::Typedef, "flagged_t", 0);
  alias.target = 2;
  info.types[3] = alias;
  info.types[4] = debug_record(donkey::DebugTypeKind::Struct, "plain", 4,
                               {donkey::DebugMember{"value", 1, 0, false}});

  donkey::DebugTypeAttach summary;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable table =
      donkey::attach_debug_types(donkey::TypeTable{}, info, &summary, &diagnostics);
  EXPECT_EQ(summary.skipped, 2U);  // the struct, and the typedef that names it
  EXPECT_TRUE(table.validate().has_value());
  EXPECT_FALSE(table_has(table, "flagged", donkey::TypeKind::Struct));
  EXPECT_TRUE(table_has(table, "plain", donkey::TypeKind::Struct));
  EXPECT_FALSE(diagnostics.empty());
}

TEST(Types, DwarfFunctionWithAnUnknownParameterDoesNotHideItsNeighbours) {
  donkey::DebugInfo info;
  info.types[1] = debug_int("int", 4);
  donkey::DebugType function = debug_type(donkey::DebugTypeKind::Function, "", 0);
  function.target = 1;
  // The first parameter's type was not recorded: key 0 means unknown.
  function.members = {donkey::DebugMember{"x", 0, 0, false}, donkey::DebugMember{"y", 1, 0, false}};
  info.types[2] = function;
  info.types[3] =
      debug_record(donkey::DebugTypeKind::Struct, "point", 8,
                   {donkey::DebugMember{"x", 1, 0, false}, donkey::DebugMember{"y", 1, 4, false}});

  donkey::DebugTypeAttach summary;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable table =
      donkey::attach_debug_types(donkey::TypeTable{}, info, &summary, &diagnostics);
  EXPECT_EQ(summary.skipped, 1U);
  EXPECT_TRUE(table.validate().has_value());
  EXPECT_TRUE(table_has(table, "point", donkey::TypeKind::Struct));
}

TEST(Types, DwarfArrayCountThatStorageCannotHoldIsSkippedAlone) {
  donkey::DebugInfo info;
  info.types[1] = debug_int("char", 1);
  donkey::DebugType huge = debug_type(donkey::DebugTypeKind::Array, "", 0);
  huge.target = 1;
  huge.element_count = std::uint64_t{1} << 63;  // fits 64 bits of layout, not the storage integer
  info.types[2] = huge;
  donkey::DebugType small = debug_type(donkey::DebugTypeKind::Array, "", 0);
  small.target = 1;
  small.element_count = 3;
  info.types[3] = small;

  donkey::DebugTypeAttach summary;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable table =
      donkey::attach_debug_types(donkey::TypeTable{}, info, &summary, &diagnostics);
  EXPECT_EQ(summary.skipped, 1U);
  EXPECT_TRUE(table.validate().has_value());
  bool kept_small = false;
  for (const donkey::TypeDefinition& type : table.list()) {
    EXPECT_FALSE(type.kind == donkey::TypeKind::Array && type.count == (std::uint64_t{1} << 63));
    kept_small = kept_small || (type.kind == donkey::TypeKind::Array && type.count == 3);
  }
  EXPECT_TRUE(kept_small);
}

TEST(Types, DwarfSharedNestedLayoutsAreLaidOutOnce) {
  // U0 is a union of one int. Each Ui is a union of two members of U(i-1), all four bytes, so a
  // layout that expands both members again visits 2^32 leaves. Each type is laid out once, so
  // this finishes at once and every union is attached.
  donkey::DebugInfo info;
  info.types[1] = debug_int("int", 4);
  info.types[100] =
      debug_record(donkey::DebugTypeKind::Union, "U0", 4, {donkey::DebugMember{"x", 1, 0, false}});
  constexpr std::uint64_t kLevels = 32;
  for (std::uint64_t level = 1; level <= kLevels; ++level) {
    const std::uint64_t below = 100 + level - 1;
    donkey::DebugType union_type = debug_record(
        donkey::DebugTypeKind::Union, "", 4,
        {donkey::DebugMember{"a", below, 0, false}, donkey::DebugMember{"b", below, 0, false}});
    union_type.name = "U" + std::to_string(level);
    info.types[100 + level] = union_type;
  }

  donkey::DebugTypeAttach summary;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable table =
      donkey::attach_debug_types(donkey::TypeTable{}, info, &summary, &diagnostics);
  EXPECT_EQ(summary.skipped, 0U);
  EXPECT_TRUE(table.validate().has_value());
  EXPECT_TRUE(table_has(table, "U32", donkey::TypeKind::Union));
}

TEST(Types, DwarfTypedefWithAnotherTargetIsNotMergedIntoAnExistingOne) {
  // The stored typedef T names an int; the image's T names a long. The name, size and kind
  // agree, so only the target tells them apart: both must stay, and the holder must see a long.
  donkey::TypeTable existing;
  existing.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "int", 4, true));
  donkey::TypeDefinition stored_alias =
      scalar(donkey::TypeId(2), donkey::TypeKind::Typedef, "T", 0);
  stored_alias.target = donkey::TypeId(1);
  existing.put(stored_alias);

  donkey::DebugInfo info;
  info.types[1] = debug_int("int", 4);
  donkey::DebugType alias = debug_type(donkey::DebugTypeKind::Typedef, "T", 0);
  alias.target = 3;
  info.types[2] = alias;
  info.types[3] = debug_int("long", 8);
  info.types[4] = debug_record(donkey::DebugTypeKind::Struct, "holder", 8,
                               {donkey::DebugMember{"v", 2, 0, false}});

  donkey::DebugTypeAttach summary;
  std::vector<donkey::Diagnostic> diagnostics;
  const donkey::TypeTable merged =
      donkey::attach_debug_types(existing, info, &summary, &diagnostics);
  EXPECT_TRUE(merged.validate().has_value());
  EXPECT_EQ(summary.skipped, 0U);
  EXPECT_EQ(summary.reused, 1U);  // only the int is the same type on both sides
  std::size_t typedefs_named_t = 0;
  for (const donkey::TypeDefinition& type : merged.list()) {
    if (type.kind == donkey::TypeKind::Typedef && type.name == "T") {
      ++typedefs_named_t;
    }
    if (type.kind == donkey::TypeKind::Struct && type.name == "holder") {
      auto size = merged.size_of(type.id);
      ASSERT_TRUE(size.has_value()) << size.diagnostic().message;
      EXPECT_EQ(size.value(), 8U);
    }
  }
  EXPECT_EQ(typedefs_named_t, 2U);
}

// The v5 fixture was saved by the v5 build (tests/fixtures/projects/PROVENANCE.md): one image with
// a rename, a comment and a bookmark at 0x400109. Opening it must migrate to v6, keep all three,
// and accept the new kinds.
TEST(Project, MigratesSchemaV5AnnotationsToV6AndKeepsThem) {
  TempPath path("migrate-v5");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();

  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  EXPECT_EQ(project.value().schema_version(), donkey::kProjectSchemaVersion);
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  const std::int64_t image_id = images.value()[0].id;

  auto kept = project.value().annotations(image_id);
  ASSERT_TRUE(kept.has_value()) << kept.diagnostic().message;
  ASSERT_EQ(kept.value().size(), 3U);
  bool rename = false;
  bool comment = false;
  bool bookmark = false;
  for (const donkey::Annotation& row : kept.value()) {
    rename = rename || (row.kind == donkey::AnnotationKind::Rename && row.text == "entry_main");
    comment =
        comment || (row.kind == donkey::AnnotationKind::Comment && row.text == "reviewed in v5");
    bookmark = bookmark || (row.kind == donkey::AnnotationKind::Bookmark && row.text == "keep");
  }
  EXPECT_TRUE(rename && comment && bookmark);

  // The rebuilt table accepts the new kinds, and they survive a reopen.
  ASSERT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::CodeStart, 0x400109, "code")
                  .has_value());
  ASSERT_TRUE(project.value()
                  .set_annotation(image_id, donkey::AnnotationKind::DataRange, 0x40010c, "1:4")
                  .has_value());
  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  EXPECT_EQ(reopened.value().schema_version(), donkey::kProjectSchemaVersion);
  auto rows = reopened.value().annotations(image_id);
  ASSERT_TRUE(rows.has_value());
  EXPECT_EQ(rows.value().size(), 5U);
}

// Version 7 adds the local_names table and nothing else. A version 6 database is therefore one
// without that table, and opening it must add the table and keep every annotation.
TEST(Project, MigratesVersionSixDatabaseToVersionSevenAndKeepsItsAnnotations) {
  TempPath path("migrate-v6-v7");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();

  std::int64_t image_id = 0;
  {
    auto project = Project::open(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    EXPECT_EQ(project.value().schema_version(), donkey::kProjectSchemaVersion);
    auto images = project.value().images();
    ASSERT_TRUE(images.has_value());
    ASSERT_EQ(images.value().size(), 1U);
    image_id = images.value()[0].id;
  }

  // Make the file a version 6 database again.
  {
    sqlite3* raw = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    // Version 8's and 9's columns go too, so the file is what version 6 wrote.
    ASSERT_EQ(sqlite3_exec(raw,
                           (std::string(kDowngradeV9ToV8) +
                            "DROP TABLE local_names; DROP TABLE IF EXISTS local_types; ALTER TABLE "
                            "type_fields DROP "
                            "COLUMN padding; ALTER TABLE types DROP COLUMN local; PRAGMA "
                            "user_version=6")
                               .c_str(),
                           nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(raw);
  }

  auto migrated = Project::open(path.str());
  ASSERT_TRUE(migrated.has_value()) << migrated.diagnostic().message;
  EXPECT_EQ(migrated.value().schema_version(), donkey::kProjectSchemaVersion);
  auto rows = migrated.value().annotations(image_id);
  ASSERT_TRUE(rows.has_value());
  EXPECT_EQ(rows.value().size(), 3U);
  auto names = migrated.value().local_names(image_id);
  ASSERT_TRUE(names.has_value()) << names.diagnostic().message;
  EXPECT_TRUE(names.value().empty());
  EXPECT_TRUE(
      migrated.value().set_local_name(image_id, 0x400100, "frame:rbp:-8", "total").has_value());
}

TEST(Project, StoresLocalNamesAndRefusesBadKeysAndNames) {
  TempPath path("local-names");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  const std::int64_t image_id = images.value()[0].id;

  ASSERT_TRUE(
      project.value().set_local_name(image_id, 0x400100, "frame:rbp:-8", "total").has_value());
  ASSERT_TRUE(project.value().set_local_name(image_id, 0x400100, "arg:0", "count").has_value());
  // A later name for the same key replaces the first.
  ASSERT_TRUE(project.value().set_local_name(image_id, 0x400100, "arg:0", "items").has_value());

  for (const char* variable :
       {"arg:", "arg:x", "arg:1024", "frame:rbp", "frame:rbp:08", "frame:rbp:-0", "frame::8",
        "frame:r-p:8", "local:1", "reg:", "reg:var_0", "reg:r-p"}) {
    EXPECT_FALSE(project.value().set_local_name(image_id, 0x400100, variable, "name").has_value())
        << variable;
    EXPECT_FALSE(donkey::local_variable_key_valid(variable)) << variable;
  }
  for (const char* name : {"1x", "a b", "a-b"}) {
    const auto refused = project.value().set_local_name(image_id, 0x400100, "arg:0", name);
    ASSERT_FALSE(refused.has_value()) << name;
    EXPECT_EQ(refused.diagnostic().code, "project.local_name_invalid");
  }
  const std::string too_long(129, 'a');
  EXPECT_FALSE(project.value().set_local_name(image_id, 0x400100, "arg:0", too_long).has_value());
  EXPECT_TRUE(donkey::local_variable_key_valid("frame:rsp:-1048576"));
  EXPECT_TRUE(donkey::local_variable_key_valid("arg:0"));

  const auto unknown_image = project.value().set_local_name(999, 0x400100, "arg:0", "x");
  ASSERT_FALSE(unknown_image.has_value());
  EXPECT_EQ(unknown_image.diagnostic().code, "project.image_not_found");
  EXPECT_FALSE(project.value().set_local_name(image_id, ~0ULL, "arg:0", "x").has_value());

  auto listed = project.value().local_names(image_id);
  ASSERT_TRUE(listed.has_value()) << listed.diagnostic().message;
  ASSERT_EQ(listed.value().size(), 2U);
  EXPECT_EQ(listed.value()[0].variable, "arg:0");
  EXPECT_EQ(listed.value()[0].name, "items");
  EXPECT_EQ(listed.value()[1].variable, "frame:rbp:-8");
  EXPECT_EQ(listed.value()[1].name, "total");

  // An empty name clears the entry; clearing an absent one succeeds.
  ASSERT_TRUE(project.value().set_local_name(image_id, 0x400100, "arg:0", "").has_value());
  ASSERT_TRUE(project.value().set_local_name(image_id, 0x400100, "arg:0", "").has_value());

  // The names survive a reopen.
  project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto reopened = project.value().local_names(image_id);
  ASSERT_TRUE(reopened.has_value());
  ASSERT_EQ(reopened.value().size(), 1U);
  EXPECT_EQ(reopened.value()[0].variable, "frame:rbp:-8");
  EXPECT_EQ(reopened.value()[0].function_address, 0x400100U);
}

// G12-T3: the session saves its whole set of local names at once. The replacement is complete and
// atomic: a repeated (function, key) pair is refused, and the names already stored stay.
TEST(Project, ReplacesEveryLocalNameAtOnceAndKeepsThePreviousSetWhenRefused) {
  TempPath path("replace-local-names");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  const std::int64_t image_id = images.value()[0].id;

  ASSERT_TRUE(
      project.value()
          .replace_local_names(image_id, {donkey::LocalName{0x400100, "arg:0", "count"},
                                          donkey::LocalName{0x400100, "frame:rbp:-8", "total"}})
          .has_value());
  auto first = project.value().local_names(image_id);
  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(first.value().size(), 2U);

  // A second set replaces the first entirely: the entry not repeated is gone.
  ASSERT_TRUE(project.value()
                  .replace_local_names(image_id, {donkey::LocalName{0x400100, "arg:0", "items"}})
                  .has_value());
  auto second = project.value().local_names(image_id);
  ASSERT_TRUE(second.has_value());
  ASSERT_EQ(second.value().size(), 1U);
  EXPECT_EQ(second.value()[0].name, "items");

  // A repeated pair is refused, and the set stored before the call is kept as it was.
  const auto refused = project.value().replace_local_names(
      image_id,
      {donkey::LocalName{0x400100, "arg:0", "a"}, donkey::LocalName{0x400100, "arg:0", "b"}});
  EXPECT_FALSE(refused.has_value());
  auto kept = project.value().local_names(image_id);
  ASSERT_TRUE(kept.has_value());
  ASSERT_EQ(kept.value().size(), 1U);
  EXPECT_EQ(kept.value()[0].name, "items");

  // A malformed key is refused before anything is written.
  EXPECT_FALSE(project.value()
                   .replace_local_names(image_id, {donkey::LocalName{0x400100, "local:1", "x"}})
                   .has_value());
  EXPECT_FALSE(project.value()
                   .replace_local_names(image_id + 99, {donkey::LocalName{0x400100, "arg:0", "x"}})
                   .has_value());

  // Empty set clears everything.
  ASSERT_TRUE(project.value().replace_local_names(image_id, {}).has_value());
  auto cleared = project.value().local_names(image_id);
  ASSERT_TRUE(cleared.has_value());
  EXPECT_TRUE(cleared.value().empty());
}

// G12-T3 register locals: a reg:<register> name is stored like any other local key and
// survives a reopen, but a type for a register local is refused (it can be named, not typed).
TEST(Project, StoresRegisterLocalNamesAndRefusesRegisterTypes) {
  TempPath path("register-local-names");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  const std::int64_t image_id = images.value()[0].id;

  EXPECT_TRUE(donkey::local_variable_key_valid("reg:rbx"));
  EXPECT_TRUE(donkey::local_variable_key_valid("reg:r12"));
  ASSERT_TRUE(project.value().set_local_name(image_id, 0x400100, "reg:rbx", "acc").has_value());

  project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto reopened = project.value().local_names(image_id);
  ASSERT_TRUE(reopened.has_value());
  ASSERT_EQ(reopened.value().size(), 1U);
  EXPECT_EQ(reopened.value()[0].variable, "reg:rbx");
  EXPECT_EQ(reopened.value()[0].name, "acc");

  const auto refused_type =
      project.value().set_local_type(image_id, 0x400100, "reg:rbx", "u64 __donkey_local_type__");
  ASSERT_FALSE(refused_type.has_value());
  EXPECT_EQ(refused_type.diagnostic().code, "project.local_type_unsupported");
  EXPECT_FALSE(project.value()
                   .replace_local_types(image_id, {donkey::LocalType{0x400100, "reg:rbx",
                                                                     "u64 __donkey_local_type__"}})
                   .has_value());
  // Clearing a register type that was never stored still succeeds.
  ASSERT_TRUE(project.value().set_local_type(image_id, 0x400100, "reg:rbx", "").has_value());
}

// G12-T3: local types are stored beside the local names (schema v10), as declaration templates.
TEST(Project, StoresLocalTypesAndRefusesBadKeysAndTypes) {
  TempPath path("local-types");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  const std::int64_t image_id = images.value()[0].id;

  ASSERT_TRUE(project.value()
                  .set_local_type(image_id, 0x400100, "frame:rbp:-8", "int __donkey_local_type__")
                  .has_value());
  ASSERT_TRUE(project.value()
                  .set_local_type(image_id, 0x400100, "arg:0", "char *__donkey_local_type__")
                  .has_value());
  // A later type for the same key replaces the first.
  ASSERT_TRUE(project.value()
                  .set_local_type(image_id, 0x400100, "arg:0", "long __donkey_local_type__")
                  .has_value());

  for (const char* variable : {"arg:", "arg:x", "frame:rbp", "local:1"}) {
    EXPECT_FALSE(project.value()
                     .set_local_type(image_id, 0x400100, variable, "int __donkey_local_type__")
                     .has_value())
        << variable;
  }
  for (const char* type : {"int x", "int __donkey_local_type__ __donkey_local_type__"}) {
    const auto refused = project.value().set_local_type(image_id, 0x400100, "arg:0", type);
    ASSERT_FALSE(refused.has_value()) << type;
    EXPECT_EQ(refused.diagnostic().code, "project.local_type_invalid") << type;
  }
  const std::string too_long = "int " + std::string(70000, 'x') + " __donkey_local_type__";
  EXPECT_FALSE(project.value().set_local_type(image_id, 0x400100, "arg:0", too_long).has_value());

  const auto unknown_image =
      project.value().set_local_type(999, 0x400100, "arg:0", "int __donkey_local_type__");
  ASSERT_FALSE(unknown_image.has_value());
  EXPECT_EQ(unknown_image.diagnostic().code, "project.image_not_found");
  EXPECT_FALSE(project.value()
                   .set_local_type(image_id, ~0ULL, "arg:0", "int __donkey_local_type__")
                   .has_value());

  auto listed = project.value().local_types(image_id);
  ASSERT_TRUE(listed.has_value()) << listed.diagnostic().message;
  ASSERT_EQ(listed.value().size(), 2U);
  EXPECT_EQ(listed.value()[0].variable, "arg:0");
  EXPECT_EQ(listed.value()[0].type, "long __donkey_local_type__");
  EXPECT_EQ(listed.value()[1].variable, "frame:rbp:-8");

  // An empty type clears the entry; clearing an absent one succeeds.
  ASSERT_TRUE(project.value().set_local_type(image_id, 0x400100, "arg:0", "").has_value());
  ASSERT_TRUE(project.value().set_local_type(image_id, 0x400100, "arg:0", "").has_value());

  // The types survive a reopen, and the names table is unaffected.
  project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto reopened = project.value().local_types(image_id);
  ASSERT_TRUE(reopened.has_value());
  ASSERT_EQ(reopened.value().size(), 1U);
  EXPECT_EQ(reopened.value()[0].variable, "frame:rbp:-8");
  EXPECT_EQ(reopened.value()[0].function_address, 0x400100U);
}

// G12-T3: the session saves its whole set of local types at once, atomically like the names.
TEST(Project, ReplacesEveryLocalTypeAtOnceAndKeepsThePreviousSetWhenRefused) {
  TempPath path("replace-local-types");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  const std::int64_t image_id = images.value()[0].id;

  ASSERT_TRUE(
      project.value()
          .replace_local_types(
              image_id, {donkey::LocalType{0x400100, "arg:0", "int __donkey_local_type__"},
                         donkey::LocalType{0x400100, "frame:rbp:-8", "long __donkey_local_type__"}})
          .has_value());
  ASSERT_TRUE(project.value()
                  .replace_local_types(image_id, {donkey::LocalType{0x400100, "arg:0",
                                                                    "char *__donkey_local_type__"}})
                  .has_value());
  auto second = project.value().local_types(image_id);
  ASSERT_TRUE(second.has_value());
  ASSERT_EQ(second.value().size(), 1U);
  EXPECT_EQ(second.value()[0].type, "char *__donkey_local_type__");

  const auto refused = project.value().replace_local_types(
      image_id, {donkey::LocalType{0x400100, "arg:0", "int __donkey_local_type__"},
                 donkey::LocalType{0x400100, "arg:0", "long __donkey_local_type__"}});
  EXPECT_FALSE(refused.has_value());
  auto kept = project.value().local_types(image_id);
  ASSERT_TRUE(kept.has_value());
  ASSERT_EQ(kept.value().size(), 1U);
  EXPECT_EQ(kept.value()[0].type, "char *__donkey_local_type__");

  EXPECT_FALSE(project.value()
                   .replace_local_types(image_id, {donkey::LocalType{0x400100, "arg:0", "int x"}})
                   .has_value());
  EXPECT_FALSE(
      project.value()
          .replace_local_types(image_id + 99,
                               {donkey::LocalType{0x400100, "arg:0", "int __donkey_local_type__"}})
          .has_value());

  ASSERT_TRUE(project.value().replace_local_types(image_id, {}).has_value());
  auto cleared = project.value().local_types(image_id);
  ASSERT_TRUE(cleared.has_value());
  EXPECT_TRUE(cleared.value().empty());
}

// Version 10 adds the local_types table and nothing else. A version 9 database is therefore one
// without that table, and opening it must add the table and keep its annotations and names.
TEST(Project, MigratesVersionNineDatabaseToVersionTenAndKeepsItsRows) {
  TempPath path("migrate-v9-v10");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  std::int64_t image_id = 0;
  {
    auto project = Project::open(path.str());
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto images = project.value().images();
    ASSERT_TRUE(images.has_value());
    ASSERT_EQ(images.value().size(), 1U);
    image_id = images.value()[0].id;
    ASSERT_TRUE(project.value().set_local_name(image_id, 0x400100, "arg:0", "count").has_value());
    ASSERT_TRUE(project.value()
                    .set_local_type(image_id, 0x400100, "arg:0", "int __donkey_local_type__")
                    .has_value());
  }

  // Make the file a version 9 database again.
  {
    sqlite3* raw = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(raw, "DROP TABLE local_types; PRAGMA user_version=9", nullptr, nullptr,
                           nullptr),
              SQLITE_OK);
    sqlite3_close(raw);
  }

  auto migrated = Project::open(path.str());
  ASSERT_TRUE(migrated.has_value()) << migrated.diagnostic().message;
  EXPECT_EQ(migrated.value().schema_version(), donkey::kProjectSchemaVersion);
  auto names = migrated.value().local_names(image_id);
  ASSERT_TRUE(names.has_value()) << names.diagnostic().message;
  ASSERT_EQ(names.value().size(), 1U);
  EXPECT_EQ(names.value()[0].name, "count");
  auto types = migrated.value().local_types(image_id);
  ASSERT_TRUE(types.has_value()) << types.diagnostic().message;
  EXPECT_TRUE(types.value().empty());
  EXPECT_TRUE(migrated.value()
                  .set_local_type(image_id, 0x400100, "arg:0", "int __donkey_local_type__")
                  .has_value());
}

// G22-T3: schema v9 records the source of each type application. A v8 project opens, and its
// applications are the user's; a library application does not replace a user one, and a user
// application replaces a library one.
TEST(Types, MigratesFromSchemaV8) {
  TempPath temp("types-v7");
  const std::string path = temp.str();
  auto loaded = load_elf();
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());
  std::int64_t image_id = 0;
  donkey::TypeId function_id{};
  {
    auto project = Project::create(path);
    ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
    auto imported = project.value().import(loaded, analysis.value());
    ASSERT_TRUE(imported.has_value()) << imported.diagnostic().message;
    image_id = imported.value();
    donkey::TypeTable table;
    auto declared = donkey::parse_c_declarations("int f(int);\nint g(int);\n", table);
    ASSERT_TRUE(declared.has_value());
    for (const auto& type : declared.value()) {
      table.put(type);
      if (type.name == "f") {
        function_id = type.id;
      }
    }
    ASSERT_TRUE(project.value().replace_types(table).has_value());
    ASSERT_TRUE(project.value()
                    .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                          0x1000, function_id)
                    .has_value());
  }
  {
    // Back to v8: the table without its `source` column.
    sqlite3* db = nullptr;
    ASSERT_EQ(sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db, (std::string(kDowngradeV9ToV8) + "PRAGMA user_version=8;").c_str(),
                           nullptr, nullptr, nullptr),
              SQLITE_OK);
    sqlite3_close(db);
  }
  auto project = Project::open(path);
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  EXPECT_EQ(project.value().schema_version(), donkey::kProjectSchemaVersion);
  auto applications = project.value().type_applications(image_id);
  ASSERT_TRUE(applications.has_value());
  ASSERT_EQ(applications.value().size(), 1U);
  EXPECT_EQ(applications.value()[0].source, donkey::TypeProvenance::User);
  // A library application at the same address leaves the user's in place.
  auto types = project.value().types();
  ASSERT_TRUE(types.has_value());
  donkey::TypeId other{};
  for (const auto& type : types.value().list()) {
    if (type.name == "g") {
      other = type.id;
    }
  }
  ASSERT_TRUE(project.value()
                  .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                        0x1000, other, donkey::TypeProvenance::Library)
                  .has_value());
  applications = project.value().type_applications(image_id);
  ASSERT_TRUE(applications.has_value());
  EXPECT_EQ(applications.value()[0].type_id, function_id);
  // At a new address the library's applies; then a user edit replaces it.
  ASSERT_TRUE(project.value()
                  .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                        0x2000, other, donkey::TypeProvenance::Library)
                  .has_value());
  applications = project.value().type_applications(image_id);
  ASSERT_TRUE(applications.has_value());
  ASSERT_EQ(applications.value().size(), 2U);
  EXPECT_EQ(applications.value()[1].address, 0x2000U);
  EXPECT_EQ(applications.value()[1].type_id, other);
  EXPECT_EQ(applications.value()[1].source, donkey::TypeProvenance::Library);
  // The migration made the library registry: it reads, empty.
  auto registry = project.value().type_libraries();
  ASSERT_TRUE(registry.has_value()) << registry.diagnostic().message;
  EXPECT_TRUE(registry.value().empty());
  ASSERT_TRUE(project.value()
                  .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                        0x2000, function_id)
                  .has_value());
  applications = project.value().type_applications(image_id);
  ASSERT_TRUE(applications.has_value());
  ASSERT_EQ(applications.value().size(), 2U);
  EXPECT_EQ(applications.value()[1].type_id, function_id);
  EXPECT_EQ(applications.value()[1].source, donkey::TypeProvenance::User);
}

// Version 5 gained two columns of the types table in place, after files had been written with
// the first form (the committed fixture is one). Opening such a file adds them, and its types read.
TEST(Types, OpensAVersionFiveFileWrittenBeforeItsTypeColumns) {
  TempPath path("types-v5-early");
  std::error_code copy_error;
  std::filesystem::copy_file(std::string(DONKEY_FIXTURE_DIR) + "/projects/schema-v5.db", path.str(),
                             std::filesystem::copy_options::overwrite_existing, copy_error);
  ASSERT_FALSE(copy_error) << copy_error.message();
  auto project = Project::open(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto types = project.value().types();
  ASSERT_TRUE(types.has_value()) << types.diagnostic().message;
  donkey::TypeTable table = types.value();
  auto declared = donkey::parse_c_declarations("struct pair { int a; short b; };\n", table);
  ASSERT_TRUE(declared.has_value()) << declared.diagnostic().message;
  for (const auto& type : declared.value()) {
    table.put(type);
  }
  ASSERT_TRUE(project.value().replace_types(table).has_value());
  auto reread = project.value().types();
  ASSERT_TRUE(reread.has_value()) << reread.diagnostic().message;
  bool found = false;
  for (const auto& type : reread.value().list()) {
    found = found || (type.kind == donkey::TypeKind::Struct && type.name == "pair" &&
                      type.size == 8 && type.count_known && type.alignment == 0);
  }
  EXPECT_TRUE(found);
}

TEST(Types, RecordsALoadedTypeLibraryOnce) {
  TempPath path("types-libraries");
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto empty = project.value().type_libraries();
  ASSERT_TRUE(empty.has_value()) << empty.diagnostic().message;
  EXPECT_TRUE(empty.value().empty());
  donkey::TypeLibraryRecord record;
  record.library = "musl-libc";
  record.library_version = "1.2.4";
  record.architecture = "x86_64";
  record.platform = "linux";
  record.abi = "sysv";
  record.data_model = "LP64";
  record.provides = {"ld-musl-x86_64.so.1"};
  record.body_sha256 = std::string(64, 'a');
  // The merge here changes no type; it only reports the counts the record keeps.
  const auto counts = [](const donkey::TypeTable& types,
                         std::int64_t) -> donkey::Result<donkey::TypeLibraryLoad> {
    return donkey::TypeLibraryLoad{types, 10, 2};
  };
  ASSERT_TRUE(project.value().load_type_library(record, counts).has_value());
  const auto again = project.value().load_type_library(record, counts);
  ASSERT_FALSE(again.has_value());
  EXPECT_EQ(again.diagnostic().code, "project.type_library_loaded");
  record.architecture = "aarch64";
  record.abi = "aapcs64";
  ASSERT_TRUE(project.value().load_type_library(record, counts).has_value());
  auto listed = project.value().type_libraries();
  ASSERT_TRUE(listed.has_value());
  ASSERT_EQ(listed.value().size(), 2U);
  EXPECT_EQ(listed.value()[0].architecture, "x86_64");
  EXPECT_EQ(listed.value()[0].added_types, 10U);
  EXPECT_EQ(listed.value()[0].collisions, 2U);
  EXPECT_EQ(listed.value()[1].architecture, "aarch64");
  EXPECT_EQ(listed.value()[1].abi, "aapcs64");
  EXPECT_EQ(listed.value()[0].provides, std::vector<std::string>{"ld-musl-x86_64.so.1"});
}

// Text is stored up to its first NUL, so a record field with one is refused rather than stored as
// another value (a provider list would lose every name after it).
TEST(Types, ATypeLibraryFieldWithANulIsRefused) {
  TempPath path("types-library-nul");
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  const auto counts = [](const donkey::TypeTable& types,
                         std::int64_t) -> donkey::Result<donkey::TypeLibraryLoad> {
    return donkey::TypeLibraryLoad{types, 0, 0};
  };
  donkey::TypeLibraryRecord record;
  record.library = "lib";
  record.library_version = "1";
  record.architecture = "x86_64";
  record.abi = "sysv";
  record.data_model = "LP64";
  record.body_sha256 = std::string(64, 'a');
  record.provides = {std::string("libc.so\0x", 9), "libm.so"};
  auto refused = project.value().load_type_library(record, counts);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "project.type_library_failed");
  record.provides = {"libc.so"};
  record.library = std::string("lib\0x", 5);
  refused = project.value().load_type_library(record, counts);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "project.type_library_failed");
  auto listed = project.value().type_libraries();
  ASSERT_TRUE(listed.has_value());
  EXPECT_TRUE(listed.value().empty());
}

// A tag only declared has no size, also in a later parse: `sizeof`, an array of it and a member
// of it are refused, while a pointer to it is fine.
TEST(Types, ATagOnlyDeclaredStaysIncompleteAcrossParses) {
  donkey::TypeTable table;
  auto first = donkey::parse_c_declarations("struct opaque;\nstruct opaque *make(void);\n", table);
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  for (const auto& type : first.value()) {
    table.put(type);
    if (type.kind == donkey::TypeKind::Struct) {
      EXPECT_FALSE(type.complete);
    }
  }
  for (const char* text :
       {"typedef char bytes[sizeof(struct opaque) + 1];", "struct holder { struct opaque o; };",
        "typedef struct opaque many[2];"}) {
    SCOPED_TRACE(text);
    const auto refused = donkey::parse_c_declarations(text, table);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.diagnostic().code, "cdecl.incomplete_type");
  }
  EXPECT_TRUE(donkey::parse_c_declarations("void use(struct opaque *p);", table).has_value());
  // The type store keeps it valid, but gives it no size.
  EXPECT_TRUE(table.validate().has_value());
  for (const auto& type : table.list()) {
    if (type.kind == donkey::TypeKind::Struct && type.name == "opaque") {
      const auto size = table.size_of(type.id);
      ASSERT_FALSE(size.has_value());
      EXPECT_EQ(size.diagnostic().code, "type.incomplete");
    }
  }
  // An empty struct that is defined is complete.
  auto empty = donkey::parse_c_declarations(
      "struct none {};\ntypedef char z[sizeof(struct none) + 1];", donkey::TypeTable{});
  ASSERT_TRUE(empty.has_value()) << empty.diagnostic().message;
}

// `long double` has the target's size, and is refused when the target is not known.
TEST(Types, LongDoubleFollowsTheTarget) {
  const auto unknown = donkey::parse_c_declarations("typedef long double ld;", donkey::TypeTable{});
  ASSERT_FALSE(unknown.has_value());
  EXPECT_EQ(unknown.diagnostic().code, "cdecl.long_double");
  donkey::CDeclarationOptions apple;
  apple.long_double_size = 8;
  const auto eight = donkey::parse_c_declarations("typedef char buf[sizeof(long double)];",
                                                  donkey::TypeTable{}, apple);
  ASSERT_TRUE(eight.has_value()) << eight.diagnostic().message;
  bool found = false;
  for (const auto& type : eight.value()) {
    if (type.kind == donkey::TypeKind::Array) {
      EXPECT_EQ(type.count, 8U);
      found = true;
    }
  }
  EXPECT_TRUE(found);
}

// An enumeration constant from the project (a PDB enum can hold any 64-bit value) is not
// narrowed to int: one outside int's range is refused where a constant is needed.
TEST(Types, AWideEnumConstantIsNotNarrowed) {
  donkey::TypeTable table;
  donkey::TypeDefinition wide;
  wide.id = table.next_id();
  wide.kind = donkey::TypeKind::Enum;
  wide.name = "wide";
  wide.size = 8;
  wide.provenance = donkey::TypeProvenance::Pdb;
  wide.enumerators = {{"N", 4294967297LL}, {"SMALL", 3}};
  table.put(wide);
  const auto refused = donkey::parse_c_declarations("typedef char a[N];", table);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "cdecl.enum_range");
  EXPECT_TRUE(donkey::parse_c_declarations("typedef char b[SMALL];", table).has_value());
}

// Struct, union and enum tags share one name space, in a prototype as at file scope.
TEST(Types, TagsOfDifferentKindsShareOneNameSpace) {
  for (const char* text :
       {"void f(struct T *p, union T *q);", "struct T; union T *p(void);",
        "struct T { int a; }; enum T { A };", "enum E { X }; struct E *g(void);"}) {
    SCOPED_TRACE(text);
    const auto refused = donkey::parse_c_declarations(text, donkey::TypeTable{});
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.diagnostic().code, "cdecl.tag_kind");
  }
  // Two prototypes each declare their own tag.
  EXPECT_TRUE(
      donkey::parse_c_declarations("void f(struct T *p);\nvoid g(union T *q);", donkey::TypeTable{})
          .has_value());
}

// A bit-field's type is an integer or an enum, through typedefs; the type store refuses another.
TEST(Types, ABitFieldNeedsAnIntegerType) {
  donkey::TypeTable table;
  donkey::TypeDefinition real;
  real.id = donkey::TypeId{1};
  real.kind = donkey::TypeKind::Float;
  real.name = "float";
  real.size = 4;
  table.put(real);
  donkey::TypeDefinition record;
  record.id = donkey::TypeId{2};
  record.kind = donkey::TypeKind::Struct;
  record.name = "s";
  record.size = 1;
  donkey::TypeField padding;
  padding.type = donkey::TypeId{1};
  padding.bit_size = 1;
  padding.padding = true;
  record.fields.push_back(padding);
  table.put(record);
  const auto refused = table.validate();
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "type.bad_bit_field");
}

// One printed declaration spends a shared budget, so a callback whose parameters are callbacks,
// nested deeply, does not grow the text exponentially: past the budget, `...` stands for the rest.
TEST(Types, APrintedDeclarationIsBounded) {
  donkey::TypeTable bare;
  donkey::TypeDefinition integer;
  integer.id = donkey::TypeId{1};
  integer.kind = donkey::TypeKind::Integer;
  integer.name = "int";
  integer.size = 4;
  integer.is_signed = true;
  bare.put(integer);
  std::uint64_t next = 2;
  donkey::TypeId previous{1};
  for (int level = 0; level < 30; ++level) {
    donkey::TypeDefinition function;
    function.id = donkey::TypeId{next++};
    function.kind = donkey::TypeKind::Function;
    for (const char* name : {"a", "b"}) {
      donkey::TypeField parameter;
      parameter.name = name;
      parameter.type = previous;
      function.fields.push_back(parameter);
    }
    bare.put(function);
    donkey::TypeDefinition pointer;
    pointer.id = donkey::TypeId{next++};
    pointer.kind = donkey::TypeKind::Pointer;
    pointer.size = 8;
    pointer.target = function.id;
    bare.put(pointer);
    previous = pointer.id;
  }
  const std::string bounded = donkey::c_declaration(bare, previous, "x");
  EXPECT_LT(bounded.size(), 1U << 20);
  EXPECT_NE(bounded.find("..."), std::string::npos);
}

// A library application that meets another source's is kept, and the store says which source it
// kept, so a caller does not count a write that did not happen.
TEST(Types, AKeptApplicationIsReportedAsKept) {
  TempPath path("types-kept");
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/stubs/stubs_x86_64");
  ASSERT_TRUE(loaded.has_value());
  auto analysis = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analysis.has_value());
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  auto image = project.value().import(loaded.value(), analysis.value());
  ASSERT_TRUE(image.has_value());
  donkey::TypeTable table;
  auto declared = donkey::parse_c_declarations("int f(int);\nint g(int);\n", table);
  ASSERT_TRUE(declared.has_value());
  donkey::TypeId f{};
  donkey::TypeId g{};
  for (const auto& type : declared.value()) {
    table.put(type);
    f = type.name == "f" ? type.id : f;
    g = type.name == "g" ? type.id : g;
  }
  ASSERT_TRUE(project.value().replace_types(table).has_value());
  std::optional<donkey::TypeProvenance> kept;
  ASSERT_TRUE(project.value()
                  .set_type_application(image.value(),
                                        donkey::TypeApplicationKind::FunctionPrototype, 0x1000, f,
                                        donkey::TypeProvenance::Library, &kept)
                  .has_value());
  EXPECT_FALSE(kept.has_value());  // written
  ASSERT_TRUE(project.value()
                  .set_type_application(image.value(),
                                        donkey::TypeApplicationKind::FunctionPrototype, 0x1000, g)
                  .has_value());
  ASSERT_TRUE(project.value()
                  .set_type_application(image.value(),
                                        donkey::TypeApplicationKind::FunctionPrototype, 0x1000, f,
                                        donkey::TypeProvenance::Library, &kept)
                  .has_value());
  ASSERT_TRUE(kept.has_value());
  EXPECT_EQ(*kept, donkey::TypeProvenance::User);
}

// A load whose merge throws leaves no transaction open: the next load on the same connection works,
// and nothing of the failed one is stored.
TEST(Types, ALoadWhoseMergeThrowsLeavesNothing) {
  TempPath path("types-throw");
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  donkey::TypeLibraryRecord record;
  record.library = "throws";
  record.library_version = "1";
  record.architecture = "x86_64";
  record.platform = "linux";
  record.abi = "sysv";
  record.data_model = "LP64";
  record.body_sha256 = std::string(64, 'c');
  EXPECT_THROW(
      {
        auto ignored = project.value().load_type_library(
            record,
            [](const donkey::TypeTable&, std::int64_t) -> donkey::Result<donkey::TypeLibraryLoad> {
              throw std::runtime_error("merge failed");
            });
        (void)ignored;
      },
      std::runtime_error);
  auto none = project.value().type_libraries();
  ASSERT_TRUE(none.has_value()) << none.diagnostic().message;
  EXPECT_TRUE(none.value().empty());
  auto again =
      project.value().load_type_library(record, [](const donkey::TypeTable& types, std::int64_t) {
        return donkey::Result<donkey::TypeLibraryLoad>(donkey::TypeLibraryLoad{types, 0, 0});
      });
  EXPECT_TRUE(again.has_value()) << again.diagnostic().message;
}

// `update_types` reads and writes under one lock: what it stores is built from the types as
// committed, and a refusal stores nothing.
TEST(Types, UpdateTypesBuildsOnTheStoredTypes) {
  TempPath path("types-update");
  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  const auto add = [](const char* text) {
    return [text](const donkey::TypeTable& known) -> donkey::Result<donkey::TypeTable> {
      auto declared = donkey::parse_c_declarations(text, known);
      if (!declared) {
        return declared.diagnostic();
      }
      donkey::TypeTable table = known;
      for (const auto& type : declared.value()) {
        table.put(type);
      }
      return table;
    };
  };
  ASSERT_TRUE(project.value().update_types(add("struct a { int x; };")).has_value());
  ASSERT_TRUE(project.value().update_types(add("struct b { struct a inner; };")).has_value());
  const auto refused = project.value().update_types(add("struct c { struct missing m; };"));
  EXPECT_FALSE(refused.has_value());
  auto stored = project.value().types();
  ASSERT_TRUE(stored.has_value());
  std::set<std::string> names;
  for (const auto& type : stored.value().list()) {
    if (type.kind == donkey::TypeKind::Struct) {
      names.insert(type.name);
    }
  }
  EXPECT_EQ(names, (std::set<std::string>{"a", "b"}));
}

// Two connections open a v8 file at once: the one that waits for the migration lock finds the
// other's migration done, and opens the file instead of running the step again.
TEST(Project, AMigrationAnotherConnectionFinishedIsNotRunAgain) {
  TempPath path("migrate-race");
  {
    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
  }
  sqlite3* other = nullptr;
  ASSERT_EQ(sqlite3_open_v2(path.str().c_str(), &other, SQLITE_OPEN_READWRITE, nullptr), SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(other, (std::string(kDowngradeV9ToV8) + "PRAGMA user_version=8;").c_str(),
                         nullptr, nullptr, nullptr),
            SQLITE_OK);
  // Once the opening connection has read version 8 and is about to ask for the migration lock,
  // the other connection runs version 9 itself, the way the v8 step does, and commits it. The
  // opener then holds the lock on a file that is already at v9: without its reread under the lock
  // it would run the step again and fail.
  int raced = SQLITE_ERROR;
  bool hooked = false;
  Project::set_migration_lock_hook_for_testing([&](int version) {
    if (version != 8 || hooked) {
      return;
    }
    hooked = true;
    raced =
        sqlite3_exec(other,
                     "BEGIN IMMEDIATE; "
                     "ALTER TABLE type_applications ADD COLUMN source INTEGER NOT NULL DEFAULT 0 "
                     "CHECK (source BETWEEN 0 AND 4); "
                     "CREATE TABLE type_libraries (id INTEGER PRIMARY KEY, library TEXT NOT "
                     "NULL, library_version TEXT NOT NULL, architecture TEXT NOT NULL, "
                     "body_sha256 TEXT NOT NULL, added_types INTEGER NOT NULL, collisions "
                     "INTEGER NOT NULL, platform TEXT NOT NULL, abi TEXT NOT NULL, data_model "
                     "TEXT NOT NULL, provides TEXT NOT NULL, UNIQUE (library, "
                     "library_version, architecture)); "
                     "ALTER TABLE types ADD COLUMN complete INTEGER NOT NULL DEFAULT 1; "
                     "ALTER TABLE types ADD COLUMN typedef_named INTEGER NOT NULL DEFAULT 0; "
                     "ALTER TABLE types ADD COLUMN library INTEGER NOT NULL DEFAULT 0; "
                     "PRAGMA user_version=9; COMMIT",
                     nullptr, nullptr, nullptr);
    if (raced != SQLITE_OK) {
      sqlite3_exec(other, "ROLLBACK", nullptr, nullptr, nullptr);
    }
  });
  std::optional<donkey::Result<Project>> opened;
  opened.emplace(Project::open(path.str()));
  Project::set_migration_lock_hook_for_testing({});
  sqlite3_close(other);
  ASSERT_EQ(raced, SQLITE_OK);
  ASSERT_TRUE(hooked);
  ASSERT_TRUE(opened.has_value());
  ASSERT_TRUE(opened->has_value()) << opened->diagnostic().message;
  EXPECT_EQ(opened->value().schema_version(), donkey::kProjectSchemaVersion);
}
