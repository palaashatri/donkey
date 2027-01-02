#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/navigation.h"
#include "donkey/project/cdecl.h"
#include "donkey/project/project.h"
#include "session.h"
#include "test_io.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

using donkey::Project;
using donkey::ui::Session;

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
            ("donkey-session-" + name + "-" + unique + "-" + std::to_string(++counter) + ".db");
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

donkey::LoadedBinary load_fixture(const std::string& name) {
  auto loaded = donkey::load_binary(fixture_path(name));
  EXPECT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  return loaded.has_value() ? std::move(loaded.value()) : donkey::LoadedBinary{};
}

/// Annotation text, or a marker when the annotation is missing, so a failing
/// expectation reports a value instead of dereferencing null.
std::string text_of(const std::string* text) {
  return text != nullptr ? *text : std::string("<missing>");
}

/// Spins until the session's worker thread reports idle. The worker owns all
/// file and database I/O, so tests must never read its results before it
/// publishes them.
bool wait_idle(Session& session, int timeout_ms = 20000) {
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
  while (session.busy()) {
    if (std::chrono::steady_clock::now() > deadline) {
      return false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  return true;
}

/// Creates a project with the ELF fixture plus a rename and a comment, which is
/// the state the desktop shell would have after a few edits.
void create_project_with_annotations(const std::string& path) {
  auto loaded = load_fixture("tiny-elf-x86_64");
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

  auto project = Project::create(path);
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto image_id = project.value().import(loaded, analysis.value());
  ASSERT_TRUE(image_id.has_value()) << image_id.diagnostic().message;
  ASSERT_TRUE(
      project.value()
          .set_annotation(image_id.value(), donkey::AnnotationKind::Rename, 0x400100, "entry_point")
          .has_value());
  ASSERT_TRUE(project.value()
                  .set_annotation(image_id.value(), donkey::AnnotationKind::Comment, 0x400104,
                                  "calls helper")
                  .has_value());
}

/// Creates a project with the ELF fixture and the types of `header`, as `project type add`
/// stores them (G05-T4).
void create_project_with_types(const std::string& path, const std::string& header) {
  auto loaded = load_fixture("tiny-elf-x86_64");
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;

  auto project = Project::create(path);
  ASSERT_TRUE(project.has_value()) << project.diagnostic().message;
  auto image_id = project.value().import(loaded, analysis.value());
  ASSERT_TRUE(image_id.has_value()) << image_id.diagnostic().message;

  auto parsed = donkey::parse_c_declarations(header, donkey::TypeTable{});
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  donkey::TypeTable table;
  for (const donkey::TypeDefinition& definition : parsed.value()) {
    table.put(definition);
  }
  ASSERT_TRUE(project.value().replace_types(table).has_value());
}

TEST(Session, OpenProjectPublishesDocumentAndAnnotations) {
  TempPath path("open");
  create_project_with_annotations(path.str());

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session)) << "worker did not finish";
  ASSERT_FALSE(session.take_error().has_value()) << "project open failed";

  const auto document = session.document();
  ASSERT_NE(document, nullptr);
  EXPECT_EQ(document->loaded.image.entry_point, 0x400100U);
  EXPECT_FALSE(document->analysis.functions.empty());

  const auto annotations = session.annotations();
  ASSERT_NE(annotations, nullptr);
  ASSERT_NE(annotations->rename_at(0x400100), nullptr);
  EXPECT_EQ(text_of(annotations->rename_at(0x400100)), "entry_point");
  ASSERT_NE(annotations->comment_at(0x400104), nullptr);
  EXPECT_EQ(text_of(annotations->comment_at(0x400104)), "calls helper");

  EXPECT_TRUE(session.has_project());
  EXPECT_EQ(session.project_path(), path.str());
  EXPECT_FALSE(session.dirty());
}

TEST(Session, SaveProjectPersistsInMemoryAnnotationEdits) {
  TempPath path("save");
  create_project_with_annotations(path.str());

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  // Edit through the same API the annotation modal uses.
  session.set_annotation(donkey::AnnotationKind::Comment, 0x400104, "edited in the shell");
  session.set_annotation(donkey::AnnotationKind::Rename, 0x400109, "helper");
  EXPECT_TRUE(session.dirty());
  EXPECT_EQ(text_of(session.annotations()->comment_at(0x400104)), "edited in the shell");

  session.save_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value()) << "project save failed";
  EXPECT_FALSE(session.dirty());

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto images = reopened.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  auto annotations = reopened.value().annotations(images.value().front().id);
  ASSERT_TRUE(annotations.has_value());

  bool saw_comment = false;
  bool saw_rename = false;
  for (const donkey::Annotation& annotation : annotations.value()) {
    if (annotation.kind == donkey::AnnotationKind::Comment) {
      EXPECT_EQ(annotation.address, 0x400104U);
      EXPECT_EQ(annotation.text, "edited in the shell");
      saw_comment = true;
    } else if (annotation.address == 0x400109) {
      EXPECT_EQ(annotation.text, "helper");
      saw_rename = true;
    } else {
      // The original rename must survive a save.
      EXPECT_EQ(annotation.address, 0x400100U);
      EXPECT_EQ(annotation.text, "entry_point");
    }
  }
  EXPECT_TRUE(saw_comment);
  EXPECT_TRUE(saw_rename);
}

TEST(Session, SaveThenReopenSeesTheSameAnnotations) {
  TempPath path("roundtrip");
  create_project_with_annotations(path.str());

  {
    Session session;
    session.open_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    session.set_annotation(donkey::AnnotationKind::Comment, 0x400100, "entry comment");
    session.save_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value());
  }

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  ASSERT_NE(session.annotations()->comment_at(0x400100), nullptr);
  EXPECT_EQ(text_of(session.annotations()->comment_at(0x400100)), "entry comment");
  EXPECT_EQ(text_of(session.annotations()->rename_at(0x400100)), "entry_point");
}

TEST(Session, OpenProjectReportsMissingImageFile) {
  TempPath path("missing-image");
  auto loaded = load_fixture("tiny-elf-x86_64");
  auto analysis = donkey::analyze(loaded.image, loaded.data);
  ASSERT_TRUE(analysis.has_value());
  loaded.image.path = "/definitely/not/here/tiny-elf";

  auto project = Project::create(path.str());
  ASSERT_TRUE(project.has_value());
  ASSERT_TRUE(project.value().import(loaded, analysis.value()).has_value());

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  const auto error = session.take_error();
  ASSERT_TRUE(error.has_value());
  EXPECT_NE(error->find("could not load"), std::string::npos) << *error;
  EXPECT_EQ(session.document(), nullptr);
}

TEST(Session, OpenProjectRejectsMultipleImages) {
  TempPath path("multi-image");
  {
    auto elf = load_fixture("tiny-elf-x86_64");
    auto elf_analysis = donkey::analyze(elf.image, elf.data);
    ASSERT_TRUE(elf_analysis.has_value());
    auto pe = load_fixture("tiny-pe-x86_64.exe");
    auto pe_analysis = donkey::analyze(pe.image, pe.data);
    ASSERT_TRUE(pe_analysis.has_value());

    auto project = Project::create(path.str());
    ASSERT_TRUE(project.has_value());
    ASSERT_TRUE(project.value().import(elf, elf_analysis.value()).has_value());
    ASSERT_TRUE(project.value().import(pe, pe_analysis.value()).has_value());
  }

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  const auto error = session.take_error();
  ASSERT_TRUE(error.has_value());
  EXPECT_NE(error->find("project.multi_image_unsupported"), std::string::npos) << *error;
}

TEST(Session, OpeningAPlainBinaryClearsTheProjectAssociation) {
  TempPath path("plain-open");
  create_project_with_annotations(path.str());

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_TRUE(session.has_project());

  session.open(fixture_path("tiny-pe-x86_64.exe"));
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  EXPECT_FALSE(session.has_project());
  EXPECT_TRUE(session.annotations()->renames.empty());
  EXPECT_TRUE(session.annotations()->comments.empty());
}

TEST(Session, BackupAndRestoreProjectRoundTripsAnnotationsAndClearsDirtyState) {
  TempPath project_path("backup-source");
  TempPath backup_path("backup-copy");
  create_project_with_annotations(project_path.str());

  Session session;
  session.open_project(project_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  session.backup_project(backup_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value()) << "backup failed";

  // Mutate and save the live project so both disk and memory diverge from the backup.
  session.set_annotation(donkey::AnnotationKind::Rename, 0x400100, "mutated_entry");
  session.set_annotation(donkey::AnnotationKind::Comment, 0x400104, "");
  session.save_project(project_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  ASSERT_NE(session.annotations()->rename_at(0x400100), nullptr);
  EXPECT_EQ(text_of(session.annotations()->rename_at(0x400100)), "mutated_entry");
  EXPECT_EQ(session.annotations()->comment_at(0x400104), nullptr);

  // Also stage an unsaved in-memory edit before restoring.
  session.set_annotation(donkey::AnnotationKind::Comment, 0x400109, "unsaved note");
  EXPECT_TRUE(session.dirty());

  session.restore_project(backup_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value()) << "restore failed";
  EXPECT_FALSE(session.dirty());

  const auto restored = session.annotations();
  ASSERT_NE(restored, nullptr);
  ASSERT_NE(restored->rename_at(0x400100), nullptr);
  EXPECT_EQ(text_of(restored->rename_at(0x400100)), "entry_point");
  ASSERT_NE(restored->comment_at(0x400104), nullptr);
  EXPECT_EQ(text_of(restored->comment_at(0x400104)), "calls helper");
  EXPECT_EQ(restored->comment_at(0x400109), nullptr);
}

TEST(Session, RestoreProjectRejectsCorruptBackupAndPreservesLiveSession) {
  TempPath project_path("restore-live");
  TempPath corrupt_backup("restore-corrupt");
  create_project_with_annotations(project_path.str());
  {
    std::ofstream out(corrupt_backup.str(), std::ios::binary);
    out << "not a sqlite database";
  }

  Session session;
  session.open_project(project_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  session.restore_project(corrupt_backup.str());
  ASSERT_TRUE(wait_idle(session));
  const auto error = session.take_error();
  ASSERT_TRUE(error.has_value());
  EXPECT_NE(error->find("project.schema_read_failed"), std::string::npos) << *error;

  // The live document and annotations must remain intact after a rejected restore.
  ASSERT_NE(session.document(), nullptr);
  ASSERT_NE(session.annotations()->rename_at(0x400100), nullptr);
  EXPECT_EQ(text_of(session.annotations()->rename_at(0x400100)), "entry_point");
}

TEST(Session, BackupAndRestoreRequireOpenProject) {
  TempPath backup_path("no-project-backup");
  Session session;

  session.backup_project(backup_path.str());
  const auto backup_error = session.take_error();
  ASSERT_TRUE(backup_error.has_value());
  EXPECT_NE(backup_error->find("project.not_open"), std::string::npos) << *backup_error;

  session.restore_project(backup_path.str());
  const auto restore_error = session.take_error();
  ASSERT_TRUE(restore_error.has_value());
  EXPECT_NE(restore_error->find("project.not_open"), std::string::npos) << *restore_error;
}

TEST(Session, UndoAndRedoEdits) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));

  EXPECT_FALSE(session.can_undo());
  EXPECT_FALSE(session.can_redo());

  // Set a rename
  session.set_annotation(donkey::AnnotationKind::Rename, 0x400100, "my_main");
  EXPECT_TRUE(session.can_undo());
  EXPECT_FALSE(session.can_redo());
  EXPECT_EQ(text_of(session.annotations()->rename_at(0x400100)), "my_main");

  // Set a comment
  session.set_annotation(donkey::AnnotationKind::Comment, 0x400100, "first line");
  EXPECT_EQ(text_of(session.annotations()->comment_at(0x400100)), "first line");

  // Toggle bookmark
  session.toggle_bookmark(0x400100, "entry");
  EXPECT_TRUE(session.annotations()->has_bookmark(0x400100));
  EXPECT_EQ(text_of(session.annotations()->bookmark_at(0x400100)), "entry");

  // Undo bookmark
  EXPECT_TRUE(session.undo());
  EXPECT_FALSE(session.annotations()->has_bookmark(0x400100));
  EXPECT_TRUE(session.can_redo());

  // Redo bookmark
  EXPECT_TRUE(session.redo());
  EXPECT_TRUE(session.annotations()->has_bookmark(0x400100));

  // Undo bookmark and comment
  EXPECT_TRUE(session.undo());  // undo bookmark
  EXPECT_TRUE(session.undo());  // undo comment
  EXPECT_EQ(session.annotations()->comment_at(0x400100), nullptr);
  EXPECT_EQ(text_of(session.annotations()->rename_at(0x400100)), "my_main");

  // Undo rename
  EXPECT_TRUE(session.undo());
  EXPECT_EQ(session.annotations()->rename_at(0x400100), nullptr);
  EXPECT_FALSE(session.can_undo());

  // Redo all three
  EXPECT_TRUE(session.redo());
  EXPECT_EQ(text_of(session.annotations()->rename_at(0x400100)), "my_main");
  EXPECT_TRUE(session.redo());
  EXPECT_EQ(text_of(session.annotations()->comment_at(0x400100)), "first line");
  EXPECT_TRUE(session.redo());
  EXPECT_TRUE(session.annotations()->has_bookmark(0x400100));
  EXPECT_FALSE(session.can_redo());
}

TEST(Session, NavigationHistory) {
  donkey::NavigationHistory nav;
  EXPECT_FALSE(nav.can_nav_back());
  EXPECT_FALSE(nav.can_nav_forward());

  nav.navigate_to(0x1000);
  EXPECT_EQ(nav.current_address(), 0x1000U);
  EXPECT_FALSE(nav.can_nav_back());

  nav.navigate_to(0x2000);
  EXPECT_EQ(nav.current_address(), 0x2000U);
  EXPECT_TRUE(nav.can_nav_back());
  EXPECT_FALSE(nav.can_nav_forward());

  nav.navigate_to(0x3000);
  EXPECT_EQ(nav.current_address(), 0x3000U);
  EXPECT_TRUE(nav.can_nav_back());

  // Back to 0x2000
  auto back1 = nav.nav_back();
  ASSERT_TRUE(back1.has_value());
  EXPECT_EQ(*back1, 0x2000U);
  EXPECT_TRUE(nav.can_nav_back());
  EXPECT_TRUE(nav.can_nav_forward());

  // Back to 0x1000
  auto back2 = nav.nav_back();
  ASSERT_TRUE(back2.has_value());
  EXPECT_EQ(*back2, 0x1000U);
  EXPECT_FALSE(nav.can_nav_back());
  EXPECT_TRUE(nav.can_nav_forward());

  // Forward to 0x2000
  auto fwd1 = nav.nav_forward();
  ASSERT_TRUE(fwd1.has_value());
  EXPECT_EQ(*fwd1, 0x2000U);

  // New navigation branches off forward history
  nav.navigate_to(0x4000);
  EXPECT_EQ(nav.current_address(), 0x4000U);
  EXPECT_FALSE(nav.can_nav_forward());
  EXPECT_TRUE(nav.can_nav_back());

  auto back3 = nav.nav_back();
  ASSERT_TRUE(back3.has_value());
  EXPECT_EQ(*back3, 0x2000U);
}

// The entry point selected at load (on Mach-O that is main itself) and
// clicks in lists set the selection without navigating; Back must still
// return to them.
TEST(Session, NavigationHistoryReturnsToSelectionsMadeOutsideIt) {
  donkey::NavigationHistory nav;
  nav.record_location(0x100);  // entry point selected at load
  nav.navigate_to(0x200);      // "Go to"
  ASSERT_TRUE(nav.can_nav_back());
  EXPECT_EQ(nav.nav_back(), std::optional<std::uint64_t>(0x100));
  EXPECT_EQ(nav.nav_forward(), std::optional<std::uint64_t>(0x200));

  nav.record_location(0x300);  // a click in the Functions list
  nav.navigate_to(0x400);
  EXPECT_EQ(nav.nav_back(), std::optional<std::uint64_t>(0x300));
  EXPECT_EQ(nav.nav_back(), std::optional<std::uint64_t>(0x200));
  // Recording the current entry again changes nothing.
  nav.record_location(0x200);
  EXPECT_EQ(nav.nav_forward(), std::optional<std::uint64_t>(0x300));
}

TEST(Session, CancellationStopsRunningTask) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  // Immediate cancel
  session.cancel();
  ASSERT_TRUE(wait_idle(session));
  // Session must either finish or fail cleanly with Cancelled without crash or hung thread
  EXPECT_FALSE(session.busy());
}

TEST(Session, SupersededWorkerDoesNotPublishFailure) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  session.cancel();
  session.open(fixture_path("tiny-pe-x86_64.exe"));
  ASSERT_TRUE(wait_idle(session));

  EXPECT_FALSE(session.busy());
  EXPECT_FALSE(session.take_error().has_value());
  auto doc = session.document();
  ASSERT_NE(doc, nullptr);
  EXPECT_EQ(doc->loaded.image.path, fixture_path("tiny-pe-x86_64.exe"));
}

TEST(Session, RapidInterleavedOpenCancelOpenMaintainsConsistentState) {
  Session session;
  for (int i = 0; i < 20; ++i) {
    session.open(fixture_path("tiny-elf-x86_64"));
    session.cancel();
    session.open(fixture_path("tiny-pe-x86_64.exe"));
  }
  ASSERT_TRUE(wait_idle(session));

  EXPECT_FALSE(session.busy());
  EXPECT_FALSE(session.take_error().has_value());
  auto doc = session.document();
  ASSERT_NE(doc, nullptr);
  EXPECT_EQ(doc->loaded.image.path, fixture_path("tiny-pe-x86_64.exe"));
}

TEST(Session, SupersededRestoreAtCommitBoundaryDoesNotMutateDatabase) {
  TempPath db_path("session-restore-supersede");
  TempPath backup_path("session-restore-backup");
  TempPath other_source("session-other-source");

  // Project A has ELF
  {
    Session s;
    s.open(fixture_path("tiny-elf-x86_64"));
    ASSERT_TRUE(wait_idle(s));
    s.save_project(db_path.str());
    ASSERT_TRUE(wait_idle(s));
  }

  // Backup has PE
  {
    Session s;
    s.open(fixture_path("tiny-pe-x86_64.exe"));
    ASSERT_TRUE(wait_idle(s));
    s.save_project(other_source.str());
    ASSERT_TRUE(wait_idle(s));
    s.backup_project(backup_path.str());
    ASSERT_TRUE(wait_idle(s));
  }

  std::string orig_db_content;
  {
    std::ifstream in(db_path.str(), std::ios::binary);
    orig_db_content = donkey_test::read_stream<std::string>(in);
  }

  Session session;
  session.open_project(db_path.str());
  ASSERT_TRUE(wait_idle(session));

  // Hold the restore worker deterministically right at the commit boundary so
  // open() always supersedes it before the atomic database replacement runs.
  struct CommitGate {
    std::mutex mutex;
    std::condition_variable cv;
    bool at_commit_boundary = false;
    bool release = false;
  };
  auto gate = std::make_shared<CommitGate>();
  struct ReleaseGuard {
    std::shared_ptr<CommitGate> gate;
    Session* session = nullptr;
    ~ReleaseGuard() {
      {
        std::lock_guard<std::mutex> lock(gate->mutex);
        gate->release = true;
      }
      gate->cv.notify_all();
      if (session != nullptr) {
        session->set_restore_pre_commit_hook_for_testing({});
      }
    }
  } guard{gate, &session};

  session.set_restore_pre_commit_hook_for_testing([gate]() {
    std::unique_lock<std::mutex> lock(gate->mutex);
    gate->at_commit_boundary = true;
    gate->cv.notify_all();
    gate->cv.wait_for(lock, std::chrono::seconds(5), [&]() { return gate->release; });
  });

  session.restore_project(backup_path.str());
  {
    std::unique_lock<std::mutex> lock(gate->mutex);
    ASSERT_TRUE(gate->cv.wait_for(lock, std::chrono::seconds(5),
                                  [&]() { return gate->at_commit_boundary; }));
  }
  session.open(fixture_path("tiny-macho-arm64"));
  {
    std::lock_guard<std::mutex> lock(gate->mutex);
    gate->release = true;
  }
  gate->cv.notify_all();
  ASSERT_TRUE(wait_idle(session));
  session.set_restore_pre_commit_hook_for_testing({});

  EXPECT_FALSE(session.busy());
  EXPECT_FALSE(session.take_error().has_value());
  auto doc = session.document();
  ASSERT_NE(doc, nullptr);
  EXPECT_EQ(doc->loaded.image.path, fixture_path("tiny-macho-arm64"));

  // Verify that on-disk db_path was not mutated by the superseded restore
  {
    std::ifstream in(db_path.str(), std::ios::binary);
    const std::string current_content = donkey_test::read_stream<std::string>(in);
    EXPECT_EQ(current_content, orig_db_content);
  }
}

TEST(Session, ReapsCompletedRetiredWorkersDuringNormalOperation) {
  Session session;
  // Trigger several worker tasks that get retired
  for (int i = 0; i < 5; ++i) {
    session.open(fixture_path("tiny-elf-x86_64"));
  }
  ASSERT_TRUE(wait_idle(session));

  // Starting a new task calls retire_worker() which reaps finished retired workers
  session.open(fixture_path("tiny-pe-x86_64.exe"));
  ASSERT_TRUE(wait_idle(session));

  EXPECT_FALSE(session.busy());
  EXPECT_FALSE(session.take_error().has_value());
  auto doc = session.document();
  ASSERT_NE(doc, nullptr);
  EXPECT_EQ(doc->loaded.image.path, fixture_path("tiny-pe-x86_64.exe"));
}

TEST(Session, CancelAfterRestoreCommitReportsCompletedRestore) {
  TempPath db_path("session-post-commit");
  TempPath backup_path("session-post-commit-backup");

  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  const auto document = session.document();
  ASSERT_NE(document, nullptr);
  const std::uint64_t address = document->loaded.image.entry_point;
  session.set_annotation(donkey::AnnotationKind::Rename, address, "from_backup");
  session.save_project(db_path.str());
  ASSERT_TRUE(wait_idle(session));
  session.backup_project(backup_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  session.set_annotation(donkey::AnnotationKind::Rename, address, "after_backup");
  session.save_project(db_path.str());
  ASSERT_TRUE(wait_idle(session));

  // Cancel deterministically in the window after the database replacement
  // has committed but before the image is reloaded.
  bool hook_ran = false;
  session.set_restore_post_commit_hook_for_testing([&]() {
    hook_ran = true;
    session.cancel();
  });
  session.restore_project(backup_path.str());
  ASSERT_TRUE(wait_idle(session));
  session.set_restore_post_commit_hook_for_testing({});

  ASSERT_TRUE(hook_ran);
  const auto error = session.take_error();
  EXPECT_FALSE(error.has_value()) << *error;
  EXPECT_NE(session.status().find("Restored project from"), std::string::npos) << session.status();
  EXPECT_EQ(session.status().find("Operation cancelled"), std::string::npos);
  EXPECT_TRUE(session.has_project());
  EXPECT_FALSE(session.dirty());
  const auto annotations = session.annotations();
  ASSERT_NE(annotations->rename_at(address), nullptr);
  EXPECT_EQ(text_of(annotations->rename_at(address)), "from_backup");
  // The open document is the restored project's image, so it stays.
  ASSERT_NE(session.document(), nullptr);
  EXPECT_EQ(session.path(), fixture_path("tiny-elf-x86_64"));

  // And the database on disk really holds the backup.
  auto project = Project::open(db_path.str());
  ASSERT_TRUE(project.has_value());
  auto images = project.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  auto stored = project.value().annotations(images.value().front().id);
  ASSERT_TRUE(stored.has_value());
  ASSERT_EQ(stored.value().size(), 1U);
  EXPECT_EQ(stored.value().front().text, "from_backup");
}

TEST(Session, BackupOverOpenProjectIsRejected) {
  TempPath db_path("session-backup-self");
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  session.save_project(db_path.str());
  ASSERT_TRUE(wait_idle(session));
  session.backup_project(db_path.str(), true);
  ASSERT_TRUE(wait_idle(session));
  const auto error = session.take_error();
  ASSERT_TRUE(error.has_value());
  EXPECT_NE(error->find("project.backup_is_source"), std::string::npos) << *error;
  EXPECT_TRUE(Project::open(db_path.str()).has_value());
}

bool has_function(const Session& session, std::uint64_t address) {
  const auto document = session.document();
  if (document == nullptr) {
    return false;
  }
  for (const auto& function : document->analysis.functions) {
    if (function.address == address) {
      return true;
    }
  }
  return false;
}

TEST(Session, FunctionBoundaryEditsReanalyseUndoAndPersist) {
  TempPath db_path("session-function-edits");
  Session session;
  session.open(DONKEY_TEST_DEBUGGEE_PATH);
  ASSERT_TRUE(wait_idle(session));
  const auto document = session.document();
  ASSERT_NE(document, nullptr);

  // An instruction inside main that is not a function start, and a
  // discovered function to remove.
  std::uint64_t main_address = 0;
  std::uint64_t tick_address = 0;
  for (const auto& function : document->analysis.functions) {
    // Mach-O symbols carry a leading underscore.
    if (function.name == "main" || function.name == "_main") {
      main_address = function.address;
    } else if (function.name == "donkey_debuggee_tick" ||
               function.name == "_donkey_debuggee_tick") {
      tick_address = function.address;
    }
  }
  ASSERT_NE(main_address, 0U);
  ASSERT_NE(tick_address, 0U);
  std::uint64_t inside = 0;
  for (const auto& instruction : document->analysis.instructions) {
    if (instruction.address > main_address + 4 && !has_function(session, instruction.address)) {
      inside = instruction.address;
      break;
    }
  }
  ASSERT_NE(inside, 0U);

  session.set_function_edit(inside, "define");
  ASSERT_TRUE(wait_idle(session));
  EXPECT_TRUE(has_function(session, inside));
  EXPECT_NE(session.document(), document) << "analysis must be recomputed, not reused";
  EXPECT_TRUE(session.dirty());

  session.set_function_edit(tick_address, "remove");
  ASSERT_TRUE(wait_idle(session));
  // A user removal wins over discovery, even for a call target.
  EXPECT_FALSE(has_function(session, tick_address));
  ASSERT_NE(session.annotations()->function_edit_at(tick_address), nullptr);

  ASSERT_TRUE(session.undo());  // undo the removal
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->function_edit_at(tick_address), nullptr);
  EXPECT_TRUE(has_function(session, tick_address));
  ASSERT_TRUE(session.undo());  // undo the definition
  ASSERT_TRUE(wait_idle(session));
  EXPECT_FALSE(has_function(session, inside));
  ASSERT_TRUE(session.redo());
  ASSERT_TRUE(wait_idle(session));
  EXPECT_TRUE(has_function(session, inside));

  session.save_project(db_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  Session reopened;
  reopened.open_project(db_path.str());
  ASSERT_TRUE(wait_idle(reopened));
  ASSERT_FALSE(reopened.take_error().has_value());
  EXPECT_TRUE(has_function(reopened, inside)) << "the edit must survive save and reopen";
  ASSERT_NE(reopened.annotations()->function_edit_at(inside), nullptr);
  EXPECT_EQ(*reopened.annotations()->function_edit_at(inside), "define");
}

// M1: with an intentionally slow import, every call the render thread makes
// returns promptly, cancellation ends the import, and the next open works.
TEST(Session, SlowImportNeverBlocksTheCallerAndCancelsCleanly) {
  Session session;
  std::atomic<bool> hook_running{false};
  session.set_load_hook_for_testing([&](const donkey::CancellationToken& token) {
    hook_running.store(true);
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!token.is_cancelled() && std::chrono::steady_clock::now() < until) {
      std::this_thread::sleep_for(std::chrono::milliseconds(5));  // "slow disk"
    }
  });
  session.open(DONKEY_TEST_DEBUGGEE_PATH);
  using Clock = std::chrono::steady_clock;
  const auto started = Clock::now();
  while (!hook_running.load() && Clock::now() - started < std::chrono::seconds(5)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  ASSERT_TRUE(hook_running.load());

  // Simulate 120 frames of what the workspace reads each frame.
  std::chrono::nanoseconds worst{0};
  for (int frame = 0; frame < 120; ++frame) {
    const auto t0 = Clock::now();
    EXPECT_TRUE(session.busy());
    (void)session.status();
    EXPECT_EQ(session.document(), nullptr);
    (void)session.annotations();
    (void)session.take_error();
    (void)session.can_undo();
    worst =
        std::max(worst, std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0));
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_LT(worst, std::chrono::milliseconds(25)) << "a render-thread call waited on the import";

  const auto cancel_at = Clock::now();
  session.cancel();
  ASSERT_TRUE(wait_idle(session));
  EXPECT_LT(Clock::now() - cancel_at, std::chrono::seconds(2));
  EXPECT_EQ(session.document(), nullptr);
  EXPECT_EQ(session.status(), "Cancelled");

  session.set_load_hook_for_testing({});
  session.open(DONKEY_TEST_DEBUGGEE_PATH);
  ASSERT_TRUE(wait_idle(session));
  EXPECT_NE(session.document(), nullptr) << "a cancelled import must not wedge the session";
}

// M7: imported DWARF names carry provenance and never replace a user
// edit; the edit survives save and reopen next to the imported data.
TEST(Session, DebugInfoNamesNeverReplaceUserRenames) {
  TempPath db_path("session-dwarf-rename");
  Session session;
  session.open(DONKEY_TEST_DEBUGGEE_PATH);
  ASSERT_TRUE(wait_idle(session));
  auto document = session.document();
  ASSERT_NE(document, nullptr);
  if (!document->debug_info) {
    GTEST_SKIP() << "no DWARF in this build of the debuggee: " << document->debug_info_note;
  }
  EXPECT_NE(document->debug_info_note.find("DWARF"), std::string::npos);
  const donkey::DebugFunction* tick = nullptr;
  for (const auto& f : document->debug_info->functions) {
    if (f.name == "donkey_debuggee_tick") {
      tick = &f;
    }
  }
  ASSERT_NE(tick, nullptr);
  const std::uint64_t address = tick->address;
  EXPECT_EQ(tick->provenance.format, "DWARF");

  session.set_annotation(donkey::AnnotationKind::Rename, address, "user_tick");
  session.save_project(db_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  Session reopened;
  reopened.open_project(db_path.str());
  ASSERT_TRUE(wait_idle(reopened));
  ASSERT_FALSE(reopened.take_error().has_value());
  ASSERT_NE(reopened.annotations()->rename_at(address), nullptr);
  EXPECT_EQ(*reopened.annotations()->rename_at(address), "user_tick")
      << "the user's name must win over the imported one";
  auto again = reopened.document();
  ASSERT_NE(again, nullptr);
  ASSERT_TRUE(again->debug_info) << "debug info must be read again on reopen";
  const auto* imported = again->debug_info->function_at(address);
  ASSERT_NE(imported, nullptr);
  EXPECT_EQ(imported->name, "donkey_debuggee_tick") << "the imported name is kept, labelled";
  EXPECT_EQ(again->debug_info->prototype(*imported), "void donkey_debuggee_tick(void)");
}

// A cancel while DWARF is being read must cancel the open: read_debug_info
// returns what it read so far, and that must not be published as the
// document.
TEST(Session, CancelDuringDebugInfoCancelsTheOpen) {
  Session session;
  session.set_debug_info_hook_for_testing([&session]() { session.cancel(); });
  session.open(DONKEY_TEST_DEBUGGEE_PATH);
  ASSERT_TRUE(wait_idle(session));
  session.set_debug_info_hook_for_testing({});
  EXPECT_EQ(session.document(), nullptr);
  EXPECT_NE(session.status().find("Cancelled"), std::string::npos) << session.status();
}

// The database replacement at the end of a restore can be slow on slow
// storage; it must not hold the lock the render thread's accessors take.
TEST(Session, SlowRestoreReplacementDoesNotBlockTheSession) {
  TempPath project_path("slow-replace-source");
  TempPath backup_path("slow-replace-backup");
  create_project_with_annotations(project_path.str());

  Session session;
  session.open_project(project_path.str());
  ASSERT_TRUE(wait_idle(session));
  session.backup_project(backup_path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  std::atomic<bool> entered{false};
  session.set_restore_replace_hook_for_testing([&entered]() {
    entered.store(true);
    std::this_thread::sleep_for(std::chrono::milliseconds(800));
  });
  session.restore_project(backup_path.str());
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
  while (!entered.load() && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  ASSERT_TRUE(entered.load()) << "the restore never reached the replacement";

  // While the replacement is in progress, what the render thread calls
  // returns at once.
  const auto start = std::chrono::steady_clock::now();
  (void)session.status();
  (void)session.is_cancelled();
  (void)session.document();
  const auto waited = std::chrono::steady_clock::now() - start;
  EXPECT_LT(waited, std::chrono::milliseconds(200));

  ASSERT_TRUE(wait_idle(session));
  session.set_restore_replace_hook_for_testing({});
  EXPECT_FALSE(session.take_error().has_value());
  EXPECT_NE(session.status().find("Restored project from"), std::string::npos) << session.status();
}

}  // namespace

namespace {

bool session_has_instruction(const Session& session, std::uint64_t address) {
  const auto document = session.document();
  if (document == nullptr) {
    return false;
  }
  return std::any_of(
      document->analysis.instructions.begin(), document->analysis.instructions.end(),
      [&](const donkey::Instruction& instruction) { return instruction.address == address; });
}

}  // namespace

// G12-T1: declaring the callee's bytes as data removes its instructions from the re-analysed
// document, and undo puts them back.
TEST(Session, DataRangeRemovesCodeAndUndoRestoresIt) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  ASSERT_TRUE(session_has_instruction(session, 0x400109));
  ASSERT_TRUE(has_function(session, 0x400109));

  session.set_annotation(donkey::AnnotationKind::DataRange, 0x400109, "0:1");
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(text_of(session.annotations()->data_range_at(0x400109)), "0:1");
  EXPECT_FALSE(session_has_instruction(session, 0x400109));
  EXPECT_TRUE(session_has_instruction(session, 0x40010a));
  EXPECT_FALSE(has_function(session, 0x400109));

  ASSERT_TRUE(session.undo());
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x400109), nullptr);
  EXPECT_TRUE(session_has_instruction(session, 0x400109));
  EXPECT_TRUE(has_function(session, 0x400109));
}

// G12-T1: a code start makes a function where there was none, and text that does not fit the kind
// is ignored, so no annotation and no re-analysis result.
TEST(Session, CodeStartSeedsAFunctionAndInvalidTextIsIgnored) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(has_function(session, 0x40010c));

  session.set_annotation(donkey::AnnotationKind::CodeStart, 0x40010c, "code");
  ASSERT_TRUE(wait_idle(session));
  EXPECT_TRUE(has_function(session, 0x40010c));

  session.set_annotation(donkey::AnnotationKind::CodeStart, 0x40010d, "go");
  session.set_annotation(donkey::AnnotationKind::DataRange, 0x40010e, "3:2");
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->code_start_at(0x40010d), nullptr);
  EXPECT_EQ(session.annotations()->data_range_at(0x40010e), nullptr);
  EXPECT_FALSE(has_function(session, 0x40010d));

  ASSERT_TRUE(session.undo());
  ASSERT_TRUE(wait_idle(session));
  EXPECT_FALSE(has_function(session, 0x40010c));
}

// G12-T1 (U): undefining an instruction declares its bytes undefined, so analysis drops it, and
// a second undefine clears the declaration. The range covers the whole instruction.
// G12-T2: A defines the NUL-terminated string at the address as data, terminator included, and is
// one undo step. An address that is not in file data is refused with an error, and nothing changes.
// tiny-elf's .rodata holds "hello world" with its terminator at 0x40018b (12 bytes).
TEST(Session, DefineStringDefinesTheTerminatedBytesAndRefusesOthers) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));

  session.define_string(0x400180);
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(text_of(session.annotations()->data_range_at(0x400180)), "string:12");
  EXPECT_TRUE(session.undo());
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x400180), nullptr);

  session.define_string(0x123456);  // not in any file-backed section
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x123456), nullptr);
  EXPECT_TRUE(session.take_error().has_value());
}

// G12-T2 (W): the UTF-16LE string at an address is data of its bytes, two-byte terminator included.
// tests/fixtures/utf16 holds "Donkey" at 0x2001a8 (14 bytes) and "café 中" at 0x2001b6
// (14 bytes). An address outside the file is refused with an error, and nothing changes.
TEST(Session, DefineString16DefinesTheTerminatedBytesAndRefusesOthers) {
  Session session;
  session.open(std::string(DONKEY_FIXTURE_DIR) + "/utf16/utf16");
  ASSERT_TRUE(wait_idle(session));

  session.define_string16(0x2001a8);
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(text_of(session.annotations()->data_range_at(0x2001a8)), "string16:14");
  EXPECT_TRUE(session.undo());
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x2001a8), nullptr);

  session.define_string16(0x2001b6);
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(text_of(session.annotations()->data_range_at(0x2001b6)), "string16:14");
  EXPECT_TRUE(session.undo());
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x2001b6), nullptr);

  session.define_string16(0x123456);  // not in any file-backed section
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x123456), nullptr);
  EXPECT_TRUE(session.take_error().has_value());
}

TEST(Session, UndefineDeclaresInstructionBytesUndefinedAndClearsThem) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  ASSERT_TRUE(session_has_instruction(session, 0x40010b));  // ret, one byte
  ASSERT_TRUE(session_has_instruction(session, 0x400104));  // call, five bytes

  session.undefine(0x40010b);
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(text_of(session.annotations()->data_range_at(0x40010b)), "0:1");
  EXPECT_FALSE(session_has_instruction(session, 0x40010b));

  session.undefine(0x400104);
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(text_of(session.annotations()->data_range_at(0x400104)), "0:5");
  EXPECT_FALSE(session_has_instruction(session, 0x400104));
  EXPECT_TRUE(session_has_instruction(session, 0x400109)) << "the range ends where the call does";

  session.undefine(0x40010b);  // clears the one-byte range
  ASSERT_TRUE(wait_idle(session));
  EXPECT_EQ(session.annotations()->data_range_at(0x40010b), nullptr);
  EXPECT_TRUE(session_has_instruction(session, 0x40010b));
}

// G12-T3: a local name is display-only and undoable. A keyword, a non-identifier or a malformed
// key is refused with an error, and the names stay as they were.
TEST(Session, LocalNamesSetUndoRedoAndRefuseBadEdits) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  const auto document_before = session.document();

  session.set_local_name(0x400100, "arg:0", "count");
  EXPECT_TRUE(session.dirty());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "arg:0")), "count");
  // A name is display-only, so the analysis is not re-run and the document is the same object.
  EXPECT_TRUE(session.document() == document_before);

  session.set_local_name(0x400100, "arg:0", "int");
  EXPECT_TRUE(session.take_error().has_value());
  session.set_local_name(0x400100, "arg:0", "1count");
  EXPECT_TRUE(session.take_error().has_value());
  session.set_local_name(0x400100, "local:1", "x");
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "arg:0")), "count");
  EXPECT_EQ(session.annotations()->local_names.size(), 1U);

  ASSERT_TRUE(session.undo());
  EXPECT_EQ(session.annotations()->local_name_at(0x400100, "arg:0"), nullptr);
  ASSERT_TRUE(session.redo());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "arg:0")), "count");
  EXPECT_FALSE(session.redo());

  // An empty name clears the name, and undo brings it back.
  session.set_local_name(0x400100, "arg:0", "");
  EXPECT_EQ(session.annotations()->local_name_at(0x400100, "arg:0"), nullptr);
  ASSERT_TRUE(session.undo());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "arg:0")), "count");
}

// G12-T3 register locals: a reg:<register> name is one undo step like any local name, a
// var_N key is refused, and a register local cannot be typed yet.
TEST(Session, RegisterLocalNameSetUndoRedoAndRefuseBadEdits) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));

  session.set_local_name(0x400100, "reg:rbx", "acc");
  ASSERT_FALSE(session.take_error().has_value());
  EXPECT_TRUE(session.dirty());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "reg:rbx")), "acc");

  session.set_local_name(0x400100, "reg:var_0", "temp");
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_EQ(session.annotations()->local_name_at(0x400100, "reg:var_0"), nullptr);
  EXPECT_FALSE(session.set_local_type(0x400100, "reg:rbx", "u64"));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_EQ(session.annotations()->local_types.size(), 0U);

  ASSERT_TRUE(session.undo());
  EXPECT_EQ(session.annotations()->local_name_at(0x400100, "reg:rbx"), nullptr);
  ASSERT_TRUE(session.redo());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "reg:rbx")), "acc");
  EXPECT_FALSE(session.redo());
}

// G12-T3 register locals: the name is saved with the project and read back when it is opened.
TEST(Session, RegisterLocalNameSaveAndReopenWithTheProject) {
  TempPath path("register-local-names");
  create_project_with_annotations(path.str());

  {
    Session session;
    session.open_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value());
    session.set_local_name(0x400100, "reg:rbx", "acc");
    session.save_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value()) << "project save failed";
    EXPECT_FALSE(session.dirty());
  }

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "reg:rbx")), "acc");
}

// G12-T3: local names are saved with the project and read back when it is opened.
TEST(Session, LocalNamesSaveAndReopenWithTheProject) {
  TempPath path("local-names");
  create_project_with_annotations(path.str());

  {
    Session session;
    session.open_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value());
    session.set_local_name(0x400100, "arg:0", "count");
    session.set_local_name(0x400100, "frame:rbp:-8", "total");
    session.save_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value()) << "project save failed";
    EXPECT_FALSE(session.dirty());
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto images = reopened.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  auto names = reopened.value().local_names(images.value().front().id);
  ASSERT_TRUE(names.has_value());
  EXPECT_EQ(names.value().size(), 2U);

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "arg:0")), "count");
  EXPECT_EQ(text_of(session.annotations()->local_name_at(0x400100, "frame:rbp:-8")), "total");
}

// G12-T3: a local type is resolved against the document's type store, stored as a declaration
// template, and undoable. An unknown type or a malformed key is refused and changes nothing.
TEST(Session, LocalTypesSetUndoRedoAndRefuseBadEdits) {
  Session session;
  session.open(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(wait_idle(session));
  const auto document_before = session.document();

  ASSERT_TRUE(session.set_local_type(0x400100, "arg:0", "char *"));
  EXPECT_TRUE(session.dirty());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "char *__donkey_local_type__");
  // A type is display-only, so the analysis is not re-run and the document is the same object.
  EXPECT_TRUE(session.document() == document_before);

  EXPECT_FALSE(session.set_local_type(0x400100, "arg:0", "nosuchtype *"));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_FALSE(session.set_local_type(0x400100, "arg:0", "void"));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_FALSE(session.set_local_type(0x400100, "local:1", "int"));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "char *__donkey_local_type__");
  EXPECT_EQ(session.annotations()->local_types.size(), 1U);

  ASSERT_TRUE(session.undo());
  EXPECT_EQ(session.annotations()->local_type_at(0x400100, "arg:0"), nullptr);
  ASSERT_TRUE(session.redo());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "char *__donkey_local_type__");
  EXPECT_FALSE(session.redo());

  // An empty type clears it, and undo brings it back.
  ASSERT_TRUE(session.set_local_type(0x400100, "arg:0", ""));
  EXPECT_EQ(session.annotations()->local_type_at(0x400100, "arg:0"), nullptr);
  ASSERT_TRUE(session.undo());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "char *__donkey_local_type__");
}

// G05-T4: a type chosen from the type store is applied by id (the Types panel's Set type),
// with the same undo/redo history, and an unusable type or a bad key is refused unchanged.
TEST(Session, LocalTypeByIdSetsUndoRedoAndRefusesBadIds) {
  TempPath path("local-type-id");
  create_project_with_types(path.str(),
                            "struct point { int x; int y; };\nlong long point_sum();\n");

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value()) << "project open failed";
  const auto document = session.document();
  ASSERT_NE(document, nullptr);
  ASSERT_NE(document->types, nullptr);

  donkey::TypeId point{};
  donkey::TypeId function{};
  for (const donkey::TypeDefinition& type : document->types->list()) {
    if (type.name == "point") {
      point = type.id;
    }
    if (type.name == "point_sum") {
      function = type.id;
    }
  }
  ASSERT_TRUE(point.valid());
  ASSERT_TRUE(function.valid());

  ASSERT_TRUE(session.set_local_type_id(0x400100, "arg:0", point));
  EXPECT_TRUE(session.dirty());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "struct point __donkey_local_type__");

  ASSERT_TRUE(session.undo());
  EXPECT_EQ(session.annotations()->local_type_at(0x400100, "arg:0"), nullptr);
  ASSERT_TRUE(session.redo());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "struct point __donkey_local_type__");
  EXPECT_FALSE(session.redo());

  // A malformed key, an unknown id and a function type are refused, and nothing changes.
  EXPECT_FALSE(session.set_local_type_id(0x400100, "local:1", point));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_FALSE(session.set_local_type_id(0x400100, "arg:0", donkey::TypeId{9999}));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_FALSE(session.set_local_type_id(0x400100, "arg:0", function));
  EXPECT_TRUE(session.take_error().has_value());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "struct point __donkey_local_type__");

  // A zero id clears it, and undo brings it back.
  ASSERT_TRUE(session.set_local_type_id(0x400100, "arg:0", donkey::TypeId{}));
  EXPECT_EQ(session.annotations()->local_type_at(0x400100, "arg:0"), nullptr);
  ASSERT_TRUE(session.undo());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "struct point __donkey_local_type__");
}

// G12-T3: local types are saved with the project and read back when it is opened.
TEST(Session, LocalTypesSaveAndReopenWithTheProject) {
  TempPath path("local-types");
  create_project_with_annotations(path.str());

  {
    Session session;
    session.open_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value());
    ASSERT_TRUE(session.set_local_type(0x400100, "arg:0", "char *"));
    ASSERT_TRUE(session.set_local_type(0x400100, "frame:rbp:-8", "int"));
    session.save_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value()) << "project save failed";
    EXPECT_FALSE(session.dirty());
  }

  auto reopened = Project::open(path.str());
  ASSERT_TRUE(reopened.has_value()) << reopened.diagnostic().message;
  auto images = reopened.value().images();
  ASSERT_TRUE(images.has_value());
  ASSERT_EQ(images.value().size(), 1U);
  auto types = reopened.value().local_types(images.value().front().id);
  ASSERT_TRUE(types.has_value());
  EXPECT_EQ(types.value().size(), 2U);

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "arg:0")),
            "char *__donkey_local_type__");
  EXPECT_EQ(text_of(session.annotations()->local_type_at(0x400100, "frame:rbp:-8")),
            "int __donkey_local_type__");
}

namespace {

donkey::TypeId find_type_id(const donkey::TypeTable& table, const std::string& name) {
  for (const donkey::TypeDefinition& type : table.list()) {
    if (type.name == name) {
      return type.id;
    }
  }
  return donkey::TypeId{};
}

}  // namespace

// G05-T4: adding, editing and removing types in Session updates the immutable document snapshot,
// records located parse errors without changing the store, supports undo/redo, and persists via
// save_project().
TEST(Session, TypeStoreAddEditRemoveUndoRedoAndPersist) {
  TempPath path("type-store-edit");
  create_project_with_types(path.str(), "struct point { int x; int y; };\n");

  {
    Session session;
    session.open_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value());

    // Empty and invalid C declarations fail with located messages and leave the store unchanged.
    EXPECT_FALSE(session.add_types("   \n"));
    auto empty_err = session.take_error();
    ASSERT_TRUE(empty_err.has_value());
    EXPECT_NE(empty_err->find("cdecl.empty"), std::string::npos) << *empty_err;

    const auto before_bad = session.document()->types;
    EXPECT_FALSE(session.add_types("struct broken {\n  int ;\n};\n"));
    auto parse_err = session.take_error();
    ASSERT_TRUE(parse_err.has_value());
    EXPECT_NE(parse_err->find("line 2, column"), std::string::npos) << *parse_err;
    EXPECT_EQ(session.document()->types, before_bad);
    EXPECT_FALSE(session.dirty());

    // Add a new struct, then undo and redo.
    donkey::TypeId pair_id{};
    ASSERT_TRUE(session.add_types("struct pair { int a; int b; int c; };", &pair_id));
    ASSERT_TRUE(pair_id.valid());
    EXPECT_TRUE(session.dirty());
    ASSERT_EQ(session.document()->types->size_of(pair_id).value(), 12U);

    ASSERT_TRUE(session.undo());
    EXPECT_FALSE(find_type_id(*session.document()->types, "pair").valid());
    ASSERT_TRUE(session.redo());
    pair_id = find_type_id(*session.document()->types, "pair");
    ASSERT_TRUE(pair_id.valid());

    // Edit in place (keeping id), refusing a parse error unchanged and supporting undo/redo.
    EXPECT_FALSE(session.edit_type(pair_id, "struct pair { int ; };"));
    auto edit_err = session.take_error();
    ASSERT_TRUE(edit_err.has_value());
    EXPECT_NE(edit_err->find("line 1, column"), std::string::npos) << *edit_err;
    ASSERT_EQ(session.document()->types->size_of(pair_id).value(), 12U);

    ASSERT_TRUE(session.edit_type(pair_id, "struct pair { int a; long long b; };"));
    EXPECT_TRUE(session.document()->types->find(pair_id) != nullptr);
    ASSERT_EQ(session.document()->types->size_of(pair_id).value(), 16U);
    ASSERT_EQ(session.document()->types->alignment_of(pair_id).value(), 8U);

    ASSERT_TRUE(session.undo());
    ASSERT_EQ(session.document()->types->size_of(pair_id).value(), 12U);
    ASSERT_TRUE(session.redo());
    ASSERT_EQ(session.document()->types->size_of(pair_id).value(), 16U);

    // Self-referential struct editing remaps the pointer target back to the same id.
    donkey::TypeId node_id{};
    ASSERT_TRUE(session.add_types("struct node { struct node *next; int value; };", &node_id));
    ASSERT_TRUE(node_id.valid());
    ASSERT_EQ(session.document()->types->find(node_id)->name, "node");
    // Adding a struct that also introduces a new scalar (`long long`) still selects the struct.
    donkey::TypeId with_ll_id{};
    ASSERT_TRUE(session.add_types("struct with_ll { int a; long long b; };", &with_ll_id));
    ASSERT_TRUE(with_ll_id.valid());
    ASSERT_EQ(session.document()->types->find(with_ll_id)->name, "with_ll");
    ASSERT_TRUE(session.remove_type(with_ll_id));
    ASSERT_TRUE(session.edit_type(node_id, "struct node { struct node *next; long long value; };"))
        << session.take_error().value_or("");
    const donkey::TypeDefinition* edited_node = session.document()->types->find(node_id);
    ASSERT_NE(edited_node, nullptr);
    EXPECT_EQ(session.document()->types->size_of(node_id).value(), 16U);
    ASSERT_EQ(edited_node->fields.size(), 2U);
    const donkey::TypeDefinition* next_ptr =
        session.document()->types->find(edited_node->fields[0].type);
    ASSERT_NE(next_ptr, nullptr);
    EXPECT_EQ(next_ptr->target, node_id);

    // Removing a type referenced by another type is refused honestly (`type.in_use`).
    const donkey::TypeId int_id = find_type_id(*session.document()->types, "int");
    ASSERT_TRUE(int_id.valid());
    EXPECT_FALSE(session.remove_type(int_id));
    auto in_use_err = session.take_error();
    ASSERT_TRUE(in_use_err.has_value());
    EXPECT_NE(in_use_err->find("type.in_use"), std::string::npos) << *in_use_err;

    // Removing an unused user type works, and undo/redo restore/remove it.
    ASSERT_TRUE(session.remove_type(pair_id));
    EXPECT_FALSE(find_type_id(*session.document()->types, "pair").valid());
    ASSERT_TRUE(session.undo());
    EXPECT_TRUE(find_type_id(*session.document()->types, "pair").valid());
    ASSERT_TRUE(session.redo());
    EXPECT_FALSE(find_type_id(*session.document()->types, "pair").valid());

    // Persist edits via save_project().
    session.save_project(path.str());
    ASSERT_TRUE(wait_idle(session));
    ASSERT_FALSE(session.take_error().has_value());
    EXPECT_FALSE(session.dirty());
  }

  // Reopening sees the saved edits (point kept, node updated, pair removed).
  Session reopened;
  reopened.open_project(path.str());
  ASSERT_TRUE(wait_idle(reopened));
  ASSERT_FALSE(reopened.take_error().has_value());
  EXPECT_TRUE(find_type_id(*reopened.document()->types, "point").valid());
  EXPECT_FALSE(find_type_id(*reopened.document()->types, "pair").valid());
  const donkey::TypeId node_id = find_type_id(*reopened.document()->types, "node");
  ASSERT_TRUE(node_id.valid());
  EXPECT_EQ(reopened.document()->types->size_of(node_id).value(), 16U);
}

// G05-T4: non-User types and types referenced by project type applications refuse edit/remove
// honestly instead of silently altering provenance or cascading applications away.
TEST(Session, TypeStoreRefusesNonUserAndAppliedTypesAndNoProject) {
  // Plain binary has no type store, so type-store edits refuse cleanly.
  {
    Session plain;
    plain.open(fixture_path("tiny-elf-x86_64"));
    ASSERT_TRUE(wait_idle(plain));
    ASSERT_FALSE(plain.take_error().has_value());
    ASSERT_NE(plain.document(), nullptr);
    EXPECT_FALSE(plain.add_types("struct plain_t { int x; };"));
    auto err = plain.take_error();
    ASSERT_TRUE(err.has_value());
    EXPECT_NE(err->find("type.no_project"), std::string::npos) << *err;
  }

  TempPath path("type-store-refusals");
  create_project_with_types(path.str(),
                            "struct applied_pt { int x; int y; };\n"
                            "long long applied_fn(int a);\n");
  donkey::TypeId dwarf_id{};
  donkey::TypeId applied_pt_id{};
  donkey::TypeId applied_fn_id{};
  {
    auto project = Project::open(path.str());
    ASSERT_TRUE(project.has_value());
    auto images = project.value().images();
    ASSERT_TRUE(images.has_value());
    ASSERT_EQ(images.value().size(), 1U);
    const std::int64_t image_id = images.value().front().id;
    auto table = project.value().types();
    ASSERT_TRUE(table.has_value());
    applied_pt_id = find_type_id(table.value(), "applied_pt");
    applied_fn_id = find_type_id(table.value(), "applied_fn");
    ASSERT_TRUE(applied_pt_id.valid());
    ASSERT_TRUE(applied_fn_id.valid());
    // Seed one non-User (Dwarf) type and two project type applications.
    dwarf_id = table.value().next_id();
    donkey::TypeDefinition dwarf_type;
    dwarf_type.id = dwarf_id;
    dwarf_type.kind = donkey::TypeKind::Integer;
    dwarf_type.name = "dwarf_i32";
    dwarf_type.provenance = donkey::TypeProvenance::Dwarf;
    dwarf_type.size = 4;
    dwarf_type.is_signed = true;
    table.value().put(dwarf_type);
    ASSERT_TRUE(project.value().replace_types(table.value()).has_value());
    ASSERT_TRUE(project.value()
                    .set_type_application(image_id, donkey::TypeApplicationKind::DataSlot, 0x400100,
                                          applied_pt_id)
                    .has_value());
    ASSERT_TRUE(project.value()
                    .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                          0x400100, applied_fn_id)
                    .has_value());
  }

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  EXPECT_FALSE(session.edit_type(dwarf_id, "typedef int dwarf_i32;"));
  auto non_user_edit = session.take_error();
  ASSERT_TRUE(non_user_edit.has_value());
  EXPECT_NE(non_user_edit->find("type.not_user"), std::string::npos) << *non_user_edit;

  EXPECT_FALSE(session.remove_type(dwarf_id));
  auto non_user_rm = session.take_error();
  ASSERT_TRUE(non_user_rm.has_value());
  EXPECT_NE(non_user_rm->find("type.not_user"), std::string::npos) << *non_user_rm;

  EXPECT_FALSE(session.remove_type(applied_pt_id));
  auto applied_rm = session.take_error();
  ASSERT_TRUE(applied_rm.has_value());
  EXPECT_NE(applied_rm->find("type.applied"), std::string::npos) << *applied_rm;

  EXPECT_FALSE(session.edit_type(applied_fn_id, "struct applied_fn { int x; };"));
  auto proto_edit = session.take_error();
  ASSERT_TRUE(proto_edit.has_value());
  EXPECT_NE(proto_edit->find("type.in_use"), std::string::npos) << *proto_edit;

  // Editing an applied struct whose layout stays valid succeeds, preserving applications.
  ASSERT_TRUE(session.edit_type(applied_pt_id, "struct applied_pt { int a; int b; };"));
  EXPECT_TRUE(session.document()->types->find(applied_pt_id) != nullptr);
}

TEST(Session, TypeStoreEditPreservesIdOverScalarHelperAndChecksTypedefChain) {
  TempPath path("type-store-edit-regressions");
  create_project_with_types(path.str(),
                            "struct box_old { int x; };\n"
                            "typedef int cb_fn(int a);\n"
                            "typedef cb_fn cb_alias;\n");
  donkey::TypeId box_id{};
  donkey::TypeId cb_fn_id{};
  donkey::TypeId cb_alias_id{};
  {
    auto project = Project::open(path.str());
    ASSERT_TRUE(project.has_value());
    auto images = project.value().images();
    ASSERT_TRUE(images.has_value());
    ASSERT_EQ(images.value().size(), 1U);
    const std::int64_t image_id = images.value().front().id;
    auto table = project.value().types();
    ASSERT_TRUE(table.has_value());
    box_id = find_type_id(table.value(), "box_old");
    cb_fn_id = find_type_id(table.value(), "cb_fn");
    cb_alias_id = find_type_id(table.value(), "cb_alias");
    ASSERT_TRUE(box_id.valid());
    ASSERT_TRUE(cb_fn_id.valid());
    ASSERT_TRUE(cb_alias_id.valid());
    ASSERT_TRUE(project.value()
                    .set_type_application(image_id, donkey::TypeApplicationKind::FunctionPrototype,
                                          0x400200, cb_alias_id)
                    .has_value());
  }

  Session session;
  session.open_project(path.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());

  // Renaming a struct while introducing a new scalar helper must keep the struct's old TypeId.
  ASSERT_TRUE(session.edit_type(box_id, "struct box_new { long long x; };"))
      << session.take_error().value_or("");
  const donkey::TypeDefinition* renamed = session.document()->types->find(box_id);
  ASSERT_NE(renamed, nullptr);
  EXPECT_EQ(renamed->kind, donkey::TypeKind::Struct);
  EXPECT_EQ(renamed->name, "box_new");

  // Editing an underlying typedef referenced through a typedef chain by a FunctionPrototype
  // application must be rejected when the alias would stop naming a function.
  EXPECT_FALSE(session.edit_type(cb_fn_id, "typedef int cb_fn;"));
  auto err = session.take_error();
  ASSERT_TRUE(err.has_value());
  EXPECT_NE(err->find("type.in_use"), std::string::npos) << *err;

  // Save As must persist type applications as well as the type table.
  TempPath saved_as("type-store-save-as");
  session.save_project(saved_as.str());
  ASSERT_TRUE(wait_idle(session));
  ASSERT_FALSE(session.take_error().has_value());
  auto reloaded = Project::open(saved_as.str());
  ASSERT_TRUE(reloaded.has_value());
  auto imgs = reloaded.value().images();
  ASSERT_TRUE(imgs.has_value());
  ASSERT_EQ(imgs.value().size(), 1U);
  auto apps = reloaded.value().type_applications(imgs.value().front().id);
  ASSERT_TRUE(apps.has_value());
  EXPECT_EQ(apps.value().size(), 1U);
  if (!apps.value().empty()) {
    EXPECT_EQ(apps.value().front().type_id, cb_alias_id);
  }
}
