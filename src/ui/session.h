#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/debug_info.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/core/cancellation.h"
#include "donkey/project/project.h"

namespace donkey::ui {

/// A fully parsed image plus its analysis. Immutable once published, so the
/// render thread can read it without holding the session lock.
struct Document {
  LoadedBinary loaded;
  AnalysisResult analysis;
  /// The options that produced `analysis` (token cleared), the baseline an incremental
  /// re-analysis after an edit compares against (G16-T2).
  AnalysisOptions analysis_options;
  /// DWARF read from the file (null when it has none or it was unreadable;
  /// `debug_info_note` says which). Names from it only fill functions that
  /// have no symbol name, and never replace a user rename.
  std::shared_ptr<const DebugInfo> debug_info;
  std::string debug_info_note;
  /// C++ classes and vtables (G10-T3), read on the worker: Itanium for ELF, MSVC for x86/x64 PE.
  /// Null when the image has none or it could not be read; `rtti_note` says which. Names are
  /// display-only.
  std::shared_ptr<const RttiInfo> rtti;
  std::string rtti_note;
  /// The project's type store (G12-T3), read when a project is opened; types of locals are
  /// resolved to stored templates against it. Null (no types) for a plain binary. Immutable once
  /// published; type-store edits swap in a new Document snapshot (G05-T4).
  std::shared_ptr<const TypeTable> types;
  /// The image's persisted type applications (G05-T4), read when a project is opened so removing
  /// or replacing a referenced type can refuse honestly instead of dropping applications silently.
  std::shared_ptr<const std::vector<TypeApplication>> type_applications;
  /// Monotonic per-Session load identity preserved across type-store and re-analysis snapshots
  /// sharing the same loaded image, so Hex editor patch state survives non-image edits.
  std::uint64_t image_load_id = 0;
};

/// Address-keyed user annotations. Snapshots are immutable and swapped under
/// the session lock, so the render thread never sees a half-applied edit.
struct Annotations {
  std::unordered_map<std::uint64_t, std::string> renames;
  std::unordered_map<std::uint64_t, std::string> comments;
  std::unordered_map<std::uint64_t, std::string> bookmarks;
  /// User function-boundary edits: "define" adds a start, "remove" drops a
  /// discovered one. Changing them re-runs analysis.
  std::unordered_map<std::uint64_t, std::string> functions;
  /// User code starts ("code") and data ranges ("<element size>:<count>", see
  /// parse_data_range_text). Changing either re-runs analysis (G12-T1).
  std::unordered_map<std::uint64_t, std::string> code_starts;
  std::unordered_map<std::uint64_t, std::string> data_ranges;
  /// User names of locals (G12-T3), keyed by (function entry, local key; see LocalName).
  std::map<std::pair<std::uint64_t, std::string>, std::string> local_names;
  /// User types of locals (G12-T3), same key, values are stored declaration templates
  /// (see donkey::LocalType).
  std::map<std::pair<std::uint64_t, std::string>, std::string> local_types;

  [[nodiscard]] const std::string* local_name_at(std::uint64_t function_address,
                                                 const std::string& variable) const {
    const auto it = local_names.find({function_address, variable});
    return it == local_names.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* local_type_at(std::uint64_t function_address,
                                                 const std::string& variable) const {
    const auto it = local_types.find({function_address, variable});
    return it == local_types.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* code_start_at(std::uint64_t address) const {
    const auto it = code_starts.find(address);
    return it == code_starts.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* data_range_at(std::uint64_t address) const {
    const auto it = data_ranges.find(address);
    return it == data_ranges.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* rename_at(std::uint64_t address) const {
    const auto it = renames.find(address);
    return it == renames.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* comment_at(std::uint64_t address) const {
    const auto it = comments.find(address);
    return it == comments.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* bookmark_at(std::uint64_t address) const {
    const auto it = bookmarks.find(address);
    return it == bookmarks.end() ? nullptr : &it->second;
  }
  [[nodiscard]] const std::string* function_edit_at(std::uint64_t address) const {
    const auto it = functions.find(address);
    return it == functions.end() ? nullptr : &it->second;
  }
  [[nodiscard]] bool has_bookmark(std::uint64_t address) const {
    return bookmarks.contains(address);
  }
};

/// One undoable edit. For a local name edit (`local` true) or a local type edit (`local_type`
/// true) `address` is the function's entry and `variable` the local key; `kind` is then unused.
/// For a type-store edit (`types` true), `old_types` and `new_types` hold the immutable snapshots.
struct AnnotationEdit {
  AnnotationKind kind = AnnotationKind::Rename;
  std::uint64_t address = 0;
  std::string old_text;
  std::string new_text;
  bool local = false;
  bool local_type = false;
  bool types = false;
  std::string variable;
  std::shared_ptr<const TypeTable> old_types;
  std::shared_ptr<const TypeTable> new_types;
};

/// Loads, analyses and persists files on a worker thread. The render thread
/// never reads a file, runs analysis or writes SQL itself.
class Session {
 public:
  Session() = default;
  ~Session();

  Session(const Session&) = delete;
  Session& operator=(const Session&) = delete;

  /// Start loading `path`. The previous worker (if any) is cancelled and
  /// retired while the new one starts; it may finish asynchronously, and its
  /// results are discarded because its generation is obsolete. The desktop
  /// shell still disables its menu items while `busy()`.
  void open(const std::string& path);

  /// Open a project database, load the single image it references and its
  /// persisted annotations. Projects with zero or several images are rejected
  /// because the workspace shows one document at a time.
  void open_project(const std::string& path);

  /// Import the current document into a project database and replace that
  /// image's annotations with the current in-memory snapshot.
  void save_project(const std::string& path);

  /// Write a self-contained SQLite backup of the currently open project to
  /// `destination` on the worker thread.
  void backup_project(const std::string& destination, bool overwrite = true);

  /// Replace the currently open project database with `backup_path` after
  /// validating the backup, then reload the restored document and annotations
  /// on the worker thread. Cancellation is honoured up to the atomic database
  /// replacement; after it the restore is reported as completed, and a later
  /// cancel only stops the image reload.
  void restore_project(const std::string& backup_path);

  /// Test-only: runs on the restore worker immediately after the database
  /// replacement has committed.
  void set_restore_post_commit_hook_for_testing(std::function<void()> hook);

  /// Test-only: runs on the open() worker before the file is read, so a test
  /// can stand in for slow storage. It receives the operation's token.
  void set_load_hook_for_testing(std::function<void(const CancellationToken&)> hook);

  /// Test-only: runs on the open() and open_project() workers just before
  /// DWARF is read, so a test can cancel at that point.
  void set_debug_info_hook_for_testing(std::function<void()> hook);

  /// Test-only: runs on the restore worker immediately before checking whether
  /// the restore was superseded/cancelled at the commit boundary.
  void set_restore_pre_commit_hook_for_testing(std::function<void()> hook);

  /// Test-only: runs on the restore worker inside the database replacement,
  /// after the session lock is released, so a test can stand in for slow
  /// storage and check the session stays responsive.
  void set_restore_replace_hook_for_testing(std::function<void()> hook);

  /// Request cooperative cancellation of any running worker task.
  void cancel();
  [[nodiscard]] bool is_cancelled() const;

  [[nodiscard]] bool busy() const noexcept { return busy_.load(); }
  /// The worker generation: bumped by every open/save/re-analyse operation,
  /// so a result computed for an older generation can be recognised as
  /// superseded (the script runner's generation check, G31-T2).
  [[nodiscard]] std::uint64_t generation() const noexcept { return generation_.load(); }
  [[nodiscard]] std::optional<std::string> take_error();
  [[nodiscard]] std::shared_ptr<const Document> document() const;
  [[nodiscard]] std::shared_ptr<const Annotations> annotations() const;
  [[nodiscard]] std::string path() const;
  [[nodiscard]] std::string status() const;

  [[nodiscard]] bool has_project() const;
  [[nodiscard]] std::string project_path() const;
  [[nodiscard]] bool dirty() const;

  /// Replace or clear one annotation in memory and mark the project dirty.
  /// Persistence happens on the next explicit save.
  void set_annotation(AnnotationKind kind, std::uint64_t address, const std::string& text);

  /// Define a function starting at `address`, remove the discovered one, or
  /// (with an empty action) drop the edit. Re-runs analysis on the worker.
  void set_function_edit(std::uint64_t address, const std::string& action);
  /// The `U` key (G12-T1): clears a user data range or code start at `address` if there is one;
  /// otherwise declares the bytes of the instruction there undefined, so analysis will not decode
  /// them. One call is one undo step.
  void undefine(std::uint64_t address);
  /// The `A` key (G12-T2): makes the NUL-terminated string at `address` a data range of its bytes,
  /// terminator included. Refused, with an error, when the address is not in file data or no
  /// terminator is found within a bounded scan. One call is one undo step.
  void define_string(std::uint64_t address);
  /// The `W` key (G12-T2): makes the NUL-terminated UTF-16LE string at `address` a data range of
  /// its bytes, the two-byte terminator included (`string16:<bytes>`). Refused like define_string,
  /// with no terminator unit within the scan. One call is one undo step.
  void define_string16(std::uint64_t address);

  /// Name one local of the function at `function_address` (G12-T3). `variable` is a local key
  /// ("arg:<index>", "frame:<base>:<offset>" or "reg:<register>"), `name` a C identifier that
  /// is not a keyword; an
  /// empty name clears the name. An invalid key or name is refused with an error and nothing
  /// changes. Names are display-only, so no analysis re-runs. One call is one undo step.
  void set_local_name(std::uint64_t function_address, const std::string& variable,
                      const std::string& name);

  /// Type one local of the function at `function_address` (G12-T3). `type` is a type-store name
  /// or a declaration snippet (`char *`), resolved against the open document's type store (an
  /// empty store for a plain binary) through resolve_local_type; an empty `type` clears it.
  /// Returns false, with the refusal in take_error(), when the key is malformed or the type is
  /// unknown or not a usable local type, and then nothing changes; types a snippet defines are
  /// not added to the store from here (the template is self-contained). Display-only, so no
  /// analysis re-runs. One call is one undo step.
  bool set_local_type(std::uint64_t function_address, const std::string& variable,
                      const std::string& type);

  /// Type one local by the id of a type in the open document's type store (G05-T4), as the Types
  /// panel does: the exact type, even when two share a name, through resolve_local_type_id. A
  /// zero id clears the type. Returns false, with the refusal in take_error(), when the key is
  /// malformed or the id is unknown or not a usable local type, and then nothing changes.
  /// Display-only, one undo step, like set_local_type.
  bool set_local_type_id(std::uint64_t function_address, const std::string& variable,
                         TypeId type_id);

  /// Add one or more C declarations to the open project's type store (G05-T4). Returns false,
  /// with the located `line L, column C:` parse error or refusal in take_error(), and leaves the
  /// store unchanged when no project type store is open, the session is busy, the text is empty
  /// or invalid, or validation fails. On success, `selected` (when given) receives the primary
  /// added type's id. One call is one undo step; persistence happens on save_project().
  bool add_types(const std::string& declarations, TypeId* selected = nullptr);

  /// Replace one user-defined type in the open project's type store (G05-T4), keeping `id` for
  /// the primary replacement declaration and remapping any newly emitted helper types to fresh
  /// ids. Refuses non-User types (`type.not_user`), missing ids, parse errors, validation errors,
  /// and replacing a type referenced by a function-prototype application with a non-function.
  /// One call is one undo step; persistence happens on save_project().
  bool edit_type(TypeId id, const std::string& declarations);

  /// Remove one user-defined type from the open project's type store (G05-T4). Refuses non-User
  /// types (`type.not_user`), types referenced by other types (`type.in_use`), and types
  /// referenced by project type applications (`type.applied`). Existing local-type annotations
  /// hold self-contained declaration templates and are unaffected. One call is one undo step;
  /// persistence happens on save_project().
  bool remove_type(TypeId id);

  /// True when a function-boundary edit is waiting for the worker to be free.
  [[nodiscard]] bool reanalysis_pending() const;
  /// Re-analyse the open document with the current function edits. Deferred
  /// (see reanalysis_pending) while another operation runs.
  void reanalyze();

  /// Toggle bookmark at address. Clears it if already present.
  void toggle_bookmark(std::uint64_t address, const std::string& note = "Bookmark");

  /// Undo / redo support for annotation edits.
  bool undo();
  bool redo();
  [[nodiscard]] bool can_undo() const;
  [[nodiscard]] bool can_redo() const;

 private:
  struct RetiredWorker {
    std::thread thread;
    std::shared_ptr<std::atomic<bool>> done;
  };

  void retire_worker();
  void reap_retired_workers();
  void after_annotation_change(AnnotationKind kind);
  std::function<void(std::uint64_t, std::uint64_t)> progress_reporter(std::uint64_t generation);
  bool wait_for_retired_workers(const CancellationToken& token);
  void fail(std::uint64_t generation, const std::string& message, const std::string& status);
  void publish_project(std::string path, std::int64_t image_id);
  void apply_annotation_edit_locked(AnnotationKind kind, std::uint64_t address,
                                    const std::string& text, bool record_undo);
  void apply_local_name_edit_locked(std::uint64_t function_address, const std::string& variable,
                                    const std::string& text, bool record_undo);
  void apply_local_type_edit_locked(std::uint64_t function_address, const std::string& variable,
                                    const std::string& text, bool record_undo);
  void apply_type_table_edit_locked(std::shared_ptr<const TypeTable> next_types, bool record_undo);

  mutable std::mutex mutex_;
  std::shared_ptr<const Document> document_;
  std::shared_ptr<const Annotations> annotations_ = std::make_shared<Annotations>();
  std::optional<std::string> error_;
  std::string path_;
  std::string status_ = "No file open";
  std::string project_path_;
  std::int64_t image_id_ = 0;
  bool dirty_ = false;
  bool types_dirty_ = false;
  std::atomic<bool> busy_{false};
  std::thread worker_;
  std::shared_ptr<std::atomic<bool>> current_worker_done_;
  std::vector<RetiredWorker> retired_workers_;
  std::atomic<std::uint64_t> generation_{0};
  std::atomic<std::uint64_t> next_image_load_id_{1};
  std::function<void()> restore_post_commit_hook_;
  std::function<void(const CancellationToken&)> load_hook_;
  std::function<void()> debug_info_hook_;
  std::function<void()> restore_pre_commit_hook_;
  std::function<void()> restore_replace_hook_;
  bool reanalysis_pending_ = false;

  CancellationToken current_cancellation_;
  std::vector<AnnotationEdit> undo_stack_;
  std::vector<AnnotationEdit> redo_stack_;
};

}  // namespace donkey::ui
