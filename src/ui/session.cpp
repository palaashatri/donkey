#include "session.h"

#include "donkey/core/thread_priority.h"
#include "donkey/ir/local_names.h"
#include "donkey/project/local_types.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

#include "donkey/project/cdecl.h"

namespace donkey::ui {
namespace {

constexpr std::size_t kMaxInstructions = 200'000;
constexpr std::size_t kMaxStrings = 50'000;

AnalysisOptions analysis_options() {
  AnalysisOptions options;
  options.max_instructions = kMaxInstructions;
  options.max_strings = kMaxStrings;
  return options;
}

std::shared_ptr<Annotations> annotations_from(const std::vector<Annotation>& rows,
                                              const std::vector<LocalName>& local_names,
                                              const std::vector<LocalType>& local_types = {}) {
  auto annotations = std::make_shared<Annotations>();
  for (const LocalName& local : local_names) {
    annotations->local_names[{local.function_address, local.variable}] = local.name;
  }
  for (const LocalType& local : local_types) {
    annotations->local_types[{local.function_address, local.variable}] = local.type;
  }
  for (const Annotation& annotation : rows) {
    switch (annotation.kind) {
      case AnnotationKind::Rename:
        annotations->renames[annotation.address] = annotation.text;
        break;
      case AnnotationKind::Comment:
        annotations->comments[annotation.address] = annotation.text;
        break;
      case AnnotationKind::Bookmark:
        annotations->bookmarks[annotation.address] = annotation.text;
        break;
      case AnnotationKind::FunctionStart:
        annotations->functions[annotation.address] = annotation.text;
        break;
      case AnnotationKind::CodeStart:
        annotations->code_starts[annotation.address] = annotation.text;
        break;
      case AnnotationKind::DataRange:
        annotations->data_ranges[annotation.address] = annotation.text;
        break;
    }
  }
  return annotations;
}

/// The map that holds annotations of `kind`.
std::unordered_map<std::uint64_t, std::string>& annotation_map(Annotations& annotations,
                                                               AnnotationKind kind) {
  switch (kind) {
    case AnnotationKind::Rename:
      return annotations.renames;
    case AnnotationKind::Comment:
      return annotations.comments;
    case AnnotationKind::Bookmark:
      return annotations.bookmarks;
    case AnnotationKind::FunctionStart:
      return annotations.functions;
    case AnnotationKind::CodeStart:
      return annotations.code_starts;
    case AnnotationKind::DataRange:
      return annotations.data_ranges;
  }
  return annotations.renames;
}

/// Whether `text` is acceptable for `kind`: a code start must say "code", and a data range
/// must parse. An invalid edit is ignored, as the project would refuse to store it.
bool text_valid_for(AnnotationKind kind, const std::string& text) {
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

/// A string is searched for only this far, so defining one never scans the whole file.
constexpr std::uint64_t kMaxStringScan = 4096;

/// The byte length of the NUL-terminated string at `address`, terminator included, or nothing when
/// the address is not in file-backed data or no terminator is found within the scan.
std::optional<std::uint64_t> string_bytes_at(const LoadedBinary& loaded, std::uint64_t address) {
  const std::span<const std::byte> file = loaded.data.span();
  const std::optional<FileLocation> location = file_location_of(loaded.image, address);
  if (!location || location->offset >= file.size()) {
    return std::nullopt;
  }
  const std::uint64_t available =
      std::min({kMaxStringScan, location->remaining, file.size() - location->offset});
  for (std::uint64_t i = 0; i < available; ++i) {
    if (std::to_integer<unsigned>(file[location->offset + i]) == 0) {
      return i + 1;
    }
  }
  return std::nullopt;
}

/// The byte length of the UTF-16LE string at `address`, its two-byte terminator included, or
/// nothing when the address is not in file-backed data or no terminator unit is found within the
/// scan. The units are read from the address as they are; the address need not be aligned.
std::optional<std::uint64_t> utf16_bytes_at(const LoadedBinary& loaded, std::uint64_t address) {
  const std::span<const std::byte> file = loaded.data.span();
  const std::optional<FileLocation> location = file_location_of(loaded.image, address);
  if (!location || location->offset >= file.size()) {
    return std::nullopt;
  }
  const std::uint64_t available =
      std::min({kMaxStringScan, location->remaining, file.size() - location->offset});
  for (std::uint64_t i = 0; i + 1 < available; i += 2) {
    if (std::to_integer<unsigned>(file[location->offset + i]) == 0 &&
        std::to_integer<unsigned>(file[location->offset + i + 1]) == 0) {
      return i + 2;
    }
  }
  return std::nullopt;
}

std::vector<Annotation> rows_from(const Annotations& annotations) {
  std::vector<Annotation> rows;
  rows.reserve(annotations.renames.size() + annotations.comments.size() +
               annotations.bookmarks.size() + annotations.functions.size() +
               annotations.code_starts.size() + annotations.data_ranges.size());
  for (const auto& [address, text] : annotations.code_starts) {
    rows.push_back(Annotation{AnnotationKind::CodeStart, address, text});
  }
  for (const auto& [address, text] : annotations.data_ranges) {
    rows.push_back(Annotation{AnnotationKind::DataRange, address, text});
  }
  for (const auto& [address, text] : annotations.renames) {
    rows.push_back(Annotation{AnnotationKind::Rename, address, text});
  }
  for (const auto& [address, text] : annotations.comments) {
    rows.push_back(Annotation{AnnotationKind::Comment, address, text});
  }
  for (const auto& [address, text] : annotations.bookmarks) {
    rows.push_back(Annotation{AnnotationKind::Bookmark, address, text});
  }
  for (const auto& [address, text] : annotations.functions) {
    rows.push_back(Annotation{AnnotationKind::FunctionStart, address, text});
  }
  return rows;
}

std::vector<LocalName> local_names_from(const Annotations& annotations) {
  std::vector<LocalName> rows;
  rows.reserve(annotations.local_names.size());
  for (const auto& [key, name] : annotations.local_names) {
    rows.push_back(LocalName{key.first, key.second, name});
  }
  return rows;
}

std::vector<LocalType> local_types_from(const Annotations& annotations) {
  std::vector<LocalType> rows;
  rows.reserve(annotations.local_types.size());
  for (const auto& [key, type] : annotations.local_types) {
    rows.push_back(LocalType{key.first, key.second, type});
  }
  return rows;
}

/// Analysis options with the user's function-boundary edits applied.
AnalysisOptions analysis_options_for(const Annotations& annotations) {
  AnalysisOptions options = analysis_options();
  for (const auto& [address, text] : annotations.code_starts) {
    if (text == "code") {
      options.user_code_starts.push_back(address);
    }
  }
  for (const auto& [address, text] : annotations.data_ranges) {
    std::uint64_t element_size = 0;
    std::uint64_t count = 0;
    StringEncoding encoding = StringEncoding::None;
    if (parse_data_extent(text, element_size, count, encoding)) {
      options.user_data_ranges.push_back(UserDataRange{address, element_size, count});
    }
  }
  for (const auto& [address, action] : annotations.functions) {
    if (action == "define") {
      options.user_function_starts.push_back(address);
    } else if (action == "remove") {
      options.removed_function_starts.push_back(address);
    }
  }
  return options;
}

/// Read DWARF for a freshly loaded document (on the worker) and name the
/// functions that analysis found without a symbol.
void attach_debug_info(Document& document, const CancellationToken& token) {
  DebugInfoOptions options;
  options.cancellation_token = token;
  auto info = read_debug_info(document.loaded.image, document.loaded.data, options);
  if (!info) {
    document.debug_info_note =
        info.diagnostic().code == "dwarf.not_present"
            ? "No DWARF debug information"
            : info.diagnostic().message + " [" + info.diagnostic().code + "]";
    return;
  }
  document.debug_info_note = "DWARF " + std::to_string(info.value().max_version) + ": " +
                             std::to_string(info.value().functions.size()) + " functions, " +
                             std::to_string(info.value().types.size()) + " types" +
                             (info.value().partial ? " (partial)" : "");
  document.debug_info = std::make_shared<const DebugInfo>(std::move(info.value()));
}

/// C++ RTTI for a freshly loaded document (on the worker): Itanium for ELF, MSVC for x86/x64 PE.
/// The note says why an image has none, so the Classes panel never shows an empty table silently.
void attach_rtti(Document& document) {
  auto info = read_rtti(document.loaded.image, document.loaded.data);
  if (!info) {
    document.rtti_note = info.diagnostic().code == "rtti.unsupported_image"
                             ? "This image has no C++ RTTI (ELF and x86/x64 PE images are read)"
                             : info.diagnostic().message + " [" + info.diagnostic().code + "]";
    return;
  }
  std::size_t vtables = 0;
  for (const RttiClass& cls : info.value().classes) {
    vtables += cls.vtable_address != 0 ? 1 : 0;
  }
  document.rtti_note = std::to_string(info.value().classes.size()) + " classes, " +
                       std::to_string(vtables) + " vtables" +
                       (info.value().partial ? " (partial)" : "");
  document.rtti = std::make_shared<const RttiInfo>(std::move(info.value()));
}

/// Debug-info names for functions without a symbol name (user renames are
/// applied on top by the views, so they always win).
void apply_debug_names(Document& document) {
  if (!document.debug_info) {
    return;
  }
  for (Function& function : document.analysis.functions) {
    if (function.from_symbol) {
      continue;
    }
    if (const DebugFunction* named = document.debug_info->function_at(function.address);
        named != nullptr && !named->name.empty()) {
      function.name = named->name;
    }
  }
}

/// First thing on every Session worker: lowers the thread's priority so
/// loading and analysis never starve the render thread, and marks the
/// worker done however it exits.
struct WorkerDoneGuard {
  explicit WorkerDoneGuard(std::shared_ptr<std::atomic<bool>> done) : flag(std::move(done)) {
    make_current_thread_background();
  }
  WorkerDoneGuard(const WorkerDoneGuard&) = delete;
  WorkerDoneGuard& operator=(const WorkerDoneGuard&) = delete;
  std::shared_ptr<std::atomic<bool>> flag;
  ~WorkerDoneGuard() {
    if (flag) {
      flag->store(true);
    }
  }
};

}  // namespace

Session::~Session() {
  cancel();
  if (worker_.joinable()) {
    worker_.join();
  }
  std::vector<RetiredWorker> retired;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    retired = std::move(retired_workers_);
  }
  for (auto& rw : retired) {
    if (rw.thread.joinable()) {
      rw.thread.join();
    }
  }
}

void Session::reap_retired_workers() {
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto it = retired_workers_.begin(); it != retired_workers_.end();) {
    if (it->done && it->done->load()) {
      if (it->thread.joinable()) {
        it->thread.join();
      }
      it = retired_workers_.erase(it);
    } else {
      ++it;
    }
  }
}

void Session::retire_worker() {
  cancel();
  if (worker_.joinable()) {
    std::lock_guard<std::mutex> lock(mutex_);
    retired_workers_.push_back({std::move(worker_), current_worker_done_});
  }
  reap_retired_workers();
}

void Session::fail(std::uint64_t generation, const std::string& message,
                   const std::string& status) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (generation != generation_.load()) {
    return;
  }
  error_ = message;
  status_ = status;
  busy_.store(false);
}

std::function<void(std::uint64_t, std::uint64_t)> Session::progress_reporter(
    std::uint64_t generation) {
  // Updates the status line at most once per whole percent.
  auto last = std::make_shared<int>(-1);
  return [this, generation, last](std::uint64_t done, std::uint64_t total) {
    if (total == 0) {
      return;
    }
    const int percent = static_cast<int>((done * 100) / total);
    if (percent == *last) {
      return;
    }
    *last = percent;
    std::lock_guard<std::mutex> lock(mutex_);
    if (generation != generation_.load()) {
      return;
    }
    const auto paren = status_.rfind(" (");
    const std::string base =
        paren != std::string::npos && status_.back() == ')' ? status_.substr(0, paren) : status_;
    status_ = base + " (" + std::to_string(percent) + "%)";
  };
}

void Session::publish_project(std::string path, std::int64_t image_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  project_path_ = std::move(path);
  image_id_ = image_id;
  dirty_ = false;
  types_dirty_ = false;
}

void Session::open(const std::string& path) {
  retire_worker();
  const std::uint64_t generation = generation_.fetch_add(1) + 1;
  CancellationToken token;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_cancellation_ = token;
    undo_stack_.clear();
    redo_stack_.clear();
    path_ = path;
    status_ = "Loading " + path;
    error_.reset();
  }
  busy_.store(true);
  auto done = std::make_shared<std::atomic<bool>>(false);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_worker_done_ = done;
  }
  std::function<void(const CancellationToken&)> load_hook;
  std::function<void()> debug_info_hook;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    load_hook = load_hook_;
    debug_info_hook = debug_info_hook_;
  }
  worker_ = std::thread([this, path, generation, token, done, load_hook, debug_info_hook]() {
    WorkerDoneGuard done_guard{done};
    if (load_hook) {
      load_hook(token);
    }
    LoadOptions load_opts;
    load_opts.cancellation_token = token;
    load_opts.progress = progress_reporter(generation);
    auto loaded = load_binary(path, load_opts);
    if (generation_.load() != generation) {
      return;
    }
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    if (!loaded) {
      fail(generation, loaded.diagnostic().message + " [" + loaded.diagnostic().code + "]",
           "Failed to load " + path);
      return;
    }

    AnalysisOptions options = analysis_options();
    options.cancellation_token = token;
    auto analysis = analyze(loaded.value().image, loaded.value().data, options);
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    if (!analysis) {
      fail(generation, analysis.diagnostic().message + " [" + analysis.diagnostic().code + "]",
           "Failed to analyse " + path);
      return;
    }

    auto document = std::make_shared<Document>();
    document->image_load_id = next_image_load_id_.fetch_add(1, std::memory_order_relaxed);
    document->loaded = std::move(loaded.value());
    document->analysis = std::move(analysis.value());
    document->analysis_options = options;
    document->analysis_options.cancellation_token = CancellationToken::none();
    if (debug_info_hook) {
      debug_info_hook();
    }
    attach_debug_info(*document, token);
    attach_rtti(*document);
    // A cancel during the DWARF parse returns what was read so far; the open
    // is still cancelled, not published with partial debug info.
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    apply_debug_names(*document);

    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_.load() == generation) {
      document_ = std::move(document);
      // A plain binary is no longer attached to the previously open project.
      project_path_.clear();
      image_id_ = 0;
      dirty_ = false;
      types_dirty_ = false;
      annotations_ = std::make_shared<Annotations>();
      status_ = "Loaded " + path;
      busy_.store(false);
    }
  });
}

void Session::open_project(const std::string& path) {
  retire_worker();
  const std::uint64_t generation = generation_.fetch_add(1) + 1;
  CancellationToken token;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_cancellation_ = token;
    undo_stack_.clear();
    redo_stack_.clear();
    status_ = "Opening project " + path;
    error_.reset();
  }
  busy_.store(true);
  auto done = std::make_shared<std::atomic<bool>>(false);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_worker_done_ = done;
  }
  std::function<void()> debug_info_hook;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    debug_info_hook = debug_info_hook_;
  }
  worker_ = std::thread([this, path, generation, token, done, debug_info_hook]() {
    WorkerDoneGuard done_guard{done};
    // Read everything the project owns first, then close the database before
    // the (slower) binary load and analysis. busy_ is only cleared after the
    // connection is released, so an observer that sees "idle" knows the
    // database is no longer held.
    std::string image_path;
    std::int64_t image_id = 0;
    std::vector<Annotation> stored;
    std::vector<LocalName> stored_local_names;
    std::vector<LocalType> stored_local_types;
    std::shared_ptr<const TypeTable> stored_types;
    std::shared_ptr<const std::vector<TypeApplication>> stored_type_apps;
    std::string failure;
    std::string failure_status;
    {
      auto project = Project::open(path);
      if (token.is_cancelled()) {
        fail(generation, "Operation cancelled", "Cancelled");
        return;
      }
      if (!project) {
        failure = project.diagnostic().message + " [" + project.diagnostic().code + "]";
        failure_status = "Failed to open project " + path;
      } else {
        auto images = project.value().images();
        if (!images) {
          failure = images.diagnostic().message + " [" + images.diagnostic().code + "]";
          failure_status = "Failed to read project " + path;
        } else if (images.value().size() != 1) {
          failure =
              "project.multi_image_unsupported: the workspace shows one image at a time, "
              "this project has " +
              std::to_string(images.value().size());
          failure_status = "Failed to open project " + path;
        } else {
          image_path = images.value().front().path;
          image_id = images.value().front().id;
          auto annotations = project.value().annotations(image_id);
          if (!annotations) {
            failure = annotations.diagnostic().message + " [" + annotations.diagnostic().code + "]";
            failure_status = "Failed to read annotations";
          } else {
            stored = std::move(annotations.value());
            auto local_names = project.value().local_names(image_id);
            if (!local_names) {
              failure =
                  local_names.diagnostic().message + " [" + local_names.diagnostic().code + "]";
              failure_status = "Failed to read local names";
            } else {
              stored_local_names = std::move(local_names.value());
              auto local_types = project.value().local_types(image_id);
              auto types = project.value().types();
              auto type_apps = project.value().type_applications(image_id);
              if (!local_types) {
                failure =
                    local_types.diagnostic().message + " [" + local_types.diagnostic().code + "]";
                failure_status = "Failed to read local types";
              } else if (!types) {
                failure = types.diagnostic().message + " [" + types.diagnostic().code + "]";
                failure_status = "Failed to read types";
              } else if (!type_apps) {
                failure = type_apps.diagnostic().message + " [" + type_apps.diagnostic().code + "]";
                failure_status = "Failed to read type applications";
              } else {
                stored_local_types = std::move(local_types.value());
                stored_types = std::make_shared<const TypeTable>(std::move(types.value()));
                stored_type_apps = std::make_shared<const std::vector<TypeApplication>>(
                    std::move(type_apps.value()));
              }
            }
          }
        }
      }
    }
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    if (!failure.empty()) {
      fail(generation, failure, failure_status);
      return;
    }

    LoadOptions load_opts;
    load_opts.cancellation_token = token;
    load_opts.progress = progress_reporter(generation);
    auto loaded = load_binary(image_path, load_opts);
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    if (!loaded) {
      fail(generation,
           "could not load '" + image_path + "': " + loaded.diagnostic().message + " [" +
               loaded.diagnostic().code + "]",
           "Failed to load project image");
      return;
    }
    auto annotations = annotations_from(stored, stored_local_names, stored_local_types);
    AnalysisOptions options = analysis_options_for(*annotations);
    options.cancellation_token = token;
    auto analysis = analyze(loaded.value().image, loaded.value().data, options);
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    if (!analysis) {
      fail(generation, analysis.diagnostic().message + " [" + analysis.diagnostic().code + "]",
           "Failed to analyse project image");
      return;
    }

    auto document = std::make_shared<Document>();
    document->image_load_id = next_image_load_id_.fetch_add(1, std::memory_order_relaxed);
    document->types = stored_types;
    document->type_applications = stored_type_apps;
    document->loaded = std::move(loaded.value());
    document->analysis = std::move(analysis.value());
    document->analysis_options = options;
    document->analysis_options.cancellation_token = CancellationToken::none();
    if (debug_info_hook) {
      debug_info_hook();
    }
    attach_debug_info(*document, token);
    attach_rtti(*document);
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    apply_debug_names(*document);

    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_.load() == generation) {
      document_ = std::move(document);
      annotations_ = std::move(annotations);
      path_ = image_path;
      project_path_ = path;
      image_id_ = image_id;
      dirty_ = false;
      types_dirty_ = false;
      status_ = "Opened project " + path;
      busy_.store(false);
    }
  });
}

void Session::save_project(const std::string& path) {
  retire_worker();
  std::shared_ptr<const Document> document;
  std::shared_ptr<const Annotations> annotations;
  bool write_types = false;
  bool skip_dwarf_attach = false;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    document = document_;
    annotations = annotations_;
    if (document && document->types != nullptr && (types_dirty_ || path != project_path_)) {
      write_types = true;
      skip_dwarf_attach = true;
    }
  }
  if (!document) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "no document to save";
    status_ = "Nothing to save";
    return;
  }

  const std::uint64_t generation = generation_.fetch_add(1) + 1;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    status_ = "Saving project " + path;
    error_.reset();
  }
  busy_.store(true);
  auto done = std::make_shared<std::atomic<bool>>(false);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_worker_done_ = done;
  }
  worker_ = std::thread([this, path, document, annotations, write_types, skip_dwarf_attach,
                         generation, done]() {
    WorkerDoneGuard done_guard{done};
    // Everything that touches the database happens in this scope so the
    // connection (and its WAL checkpoint) is released before busy_ is cleared.
    std::string failure;
    std::int64_t saved_image_id = 0;
    std::size_t skipped_types = 0;
    {
      auto project = Project::create(path);
      if (generation_.load() != generation) {
        return;
      }
      if (!project) {
        failure = project.diagnostic().message + " [" + project.diagnostic().code + "]";
      } else {
        // The document's DWARF types (G05-T1) go into the project's type store with the image,
        // unless the session is writing its edited/authoritative project type table below (which
        // prevents re-attaching a DWARF type or clobbering user type-store edits).
        ImportOptions import_options;
        DebugTypeAttach attached_types;
        if (document->debug_info && !skip_dwarf_attach) {
          import_options.debug_info = document->debug_info.get();
          import_options.types = &attached_types;
        }
        auto image_id =
            project.value().import(document->loaded, document->analysis, import_options);
        skipped_types = attached_types.skipped;
        if (!image_id) {
          failure = image_id.diagnostic().message + " [" + image_id.diagnostic().code + "]";
        } else {
          const std::vector<Annotation> rows = rows_from(*annotations);
          const std::vector<LocalName> names = local_names_from(*annotations);
          const std::vector<LocalType> types = local_types_from(*annotations);
          auto replaced = project.value().replace_annotations(image_id.value(), rows);
          if (replaced) {
            replaced = project.value().replace_local_names(image_id.value(), names);
          }
          if (replaced) {
            replaced = project.value().replace_local_types(image_id.value(), types);
          }
          if (replaced && write_types && document->types != nullptr) {
            replaced = project.value().replace_types(*document->types);
          }
          if (replaced && write_types && document->type_applications != nullptr) {
            for (const TypeApplication& app : *document->type_applications) {
              replaced = project.value().set_type_application(image_id.value(), app.kind,
                                                              app.address, app.type_id, app.source);
              if (!replaced) {
                break;
              }
            }
          }
          if (!replaced) {
            failure = replaced.diagnostic().message + " [" + replaced.diagnostic().code + "]";
          } else {
            auto integrity = project.value().check_integrity();
            if (!integrity) {
              failure = integrity.diagnostic().message + " [" + integrity.diagnostic().code + "]";
            } else if (!integrity.value()) {
              failure = "integrity check failed";
            } else {
              saved_image_id = image_id.value();
            }
          }
        }
      }
    }
    if (!failure.empty()) {
      fail(generation, failure, "Failed to save project " + path);
      return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_.load() == generation) {
      project_path_ = path;
      image_id_ = saved_image_id;
      dirty_ = false;
      types_dirty_ = false;
      status_ = "Saved project " + path;
      if (skipped_types != 0) {
        status_ += " (" + std::to_string(skipped_types) + " DWARF types skipped)";
      }
      busy_.store(false);
    }
  });
}

void Session::backup_project(const std::string& destination, bool overwrite) {
  retire_worker();
  std::string source_path;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    source_path = project_path_;
  }
  if (source_path.empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "no open project to back up [project.not_open]";
    status_ = "No open project";
    return;
  }
  if (destination.empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "backup destination path is empty [project.backup_failed]";
    status_ = "Failed to back up project";
    return;
  }

  const std::uint64_t generation = generation_.fetch_add(1) + 1;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    status_ = "Backing up project to " + destination;
    error_.reset();
  }
  busy_.store(true);
  auto done = std::make_shared<std::atomic<bool>>(false);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_worker_done_ = done;
  }
  worker_ = std::thread([this, source_path, destination, overwrite, generation, done]() {
    WorkerDoneGuard done_guard{done};
    std::string failure;
    {
      auto project = Project::open(source_path);
      if (generation_.load() != generation) {
        return;
      }
      if (!project) {
        failure = project.diagnostic().message + " [" + project.diagnostic().code + "]";
      } else {
        auto backed_up = project.value().backup(destination, overwrite);
        if (!backed_up) {
          failure = backed_up.diagnostic().message + " [" + backed_up.diagnostic().code + "]";
        }
      }
    }
    if (!failure.empty()) {
      fail(generation, failure, "Failed to back up project to " + destination);
      return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_.load() == generation) {
      status_ = "Backed up project to " + destination;
      busy_.store(false);
    }
  });
}

void Session::restore_project(const std::string& backup_path) {
  retire_worker();
  std::string target_path;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    target_path = project_path_;
  }
  if (target_path.empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "no open project to restore into [project.not_open]";
    status_ = "No open project";
    return;
  }
  if (backup_path.empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "backup path is empty [project.backup_missing]";
    status_ = "Failed to restore project";
    return;
  }

  const std::uint64_t generation = generation_.fetch_add(1) + 1;
  CancellationToken token;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_cancellation_ = token;
    status_ = "Restoring project from " + backup_path;
    error_.reset();
  }
  busy_.store(true);
  auto done = std::make_shared<std::atomic<bool>>(false);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_worker_done_ = done;
  }
  worker_ = std::thread([this, target_path, backup_path, generation, token, done]() {
    WorkerDoneGuard done_guard{done};
    if (generation_.load() != generation) {
      return;
    }
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    // Earlier workers were cancelled but may still hold the project open; the
    // replacement needs exclusive access, so wait for them to finish.
    if (!wait_for_retired_workers(token)) {
      if (token.is_cancelled()) {
        fail(generation, "Operation cancelled", "Cancelled");
      } else {
        fail(generation, "a previous project operation is still running [project.replace_busy]",
             "Failed to restore project from " + backup_path);
      }
      return;
    }

    std::function<void()> pre_commit_hook;
    std::function<void()> replace_hook;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      pre_commit_hook = restore_pre_commit_hook_;
      replace_hook = restore_replace_hook_;
    }
    auto commit_hook = [this, generation, pre_commit_hook, replace_hook](
                           const std::string& temp, const std::string& dest) -> Result<void> {
      if (pre_commit_hook) {
        pre_commit_hook();
      }
      {
        std::lock_guard<std::mutex> lock(mutex_);
        if (generation != generation_.load() || current_cancellation_.is_cancelled()) {
          return make_error<void>(Status::Cancelled, "io.cancelled",
                                  "restore was superseded or cancelled before commit");
        }
      }
      // The replacement (quiescing the destination database, writing and
      // flushing the file) runs without the session lock, so slow storage
      // never stalls the render thread. A cancel that arrives during it is
      // too late: the restore is then reported as completed, below.
      if (replace_hook) {
        replace_hook();
      }
      return Project::replace_file_atomically(temp, dest);
    };

    auto restored = Project::restore(target_path, backup_path, token, commit_hook);
    if (!restored) {
      if (restored.diagnostic().status == Status::Cancelled) {
        fail(generation, "Operation cancelled", "Cancelled");
      } else {
        fail(generation, restored.diagnostic().message + " [" + restored.diagnostic().code + "]",
             "Failed to restore project from " + backup_path);
      }
      return;
    }

    // Point of no return: the database on disk now holds the backup. From here
    // on the outcome is reported as a completed restore, whatever happens to
    // the cancellation token. Only the image reload below is cancellable.
    if (restore_post_commit_hook_) {
      restore_post_commit_hook_();
    }
    const std::string restored_status = "Restored project from " + backup_path;

    std::string image_path;
    std::int64_t image_id = 0;
    std::vector<Annotation> stored;
    std::vector<LocalName> stored_local_names;
    std::vector<LocalType> stored_local_types;
    std::shared_ptr<const TypeTable> stored_types;
    std::shared_ptr<const std::vector<TypeApplication>> stored_type_apps;
    std::string failure;
    {
      auto project = Project::open(target_path);
      if (!project) {
        failure = project.diagnostic().message + " [" + project.diagnostic().code + "]";
      } else {
        auto images = project.value().images();
        if (!images) {
          failure = images.diagnostic().message + " [" + images.diagnostic().code + "]";
        } else if (images.value().size() != 1) {
          failure = "the workspace shows one image at a time, this project has " +
                    std::to_string(images.value().size()) + " [project.multi_image_unsupported]";
        } else {
          image_path = images.value().front().path;
          image_id = images.value().front().id;
          auto annotations = project.value().annotations(image_id);
          if (!annotations) {
            failure = annotations.diagnostic().message + " [" + annotations.diagnostic().code + "]";
          } else {
            stored = std::move(annotations.value());
            auto local_names = project.value().local_names(image_id);
            if (!local_names) {
              failure =
                  local_names.diagnostic().message + " [" + local_names.diagnostic().code + "]";
            } else {
              stored_local_names = std::move(local_names.value());
              auto local_types = project.value().local_types(image_id);
              auto types = project.value().types();
              auto type_apps = project.value().type_applications(image_id);
              if (!local_types) {
                failure =
                    local_types.diagnostic().message + " [" + local_types.diagnostic().code + "]";
              } else if (!types) {
                failure = types.diagnostic().message + " [" + types.diagnostic().code + "]";
              } else if (!type_apps) {
                failure = type_apps.diagnostic().message + " [" + type_apps.diagnostic().code + "]";
              } else {
                stored_local_types = std::move(local_types.value());
                stored_types = std::make_shared<const TypeTable>(std::move(types.value()));
                stored_type_apps = std::make_shared<const std::vector<TypeApplication>>(
                    std::move(type_apps.value()));
              }
            }
          }
        }
      }
    }

    auto annotations = annotations_from(stored, stored_local_names, stored_local_types);

    {
      // A newer operation started after the commit owns the workspace; it
      // decides what is shown. The restore itself is complete on disk.
      std::lock_guard<std::mutex> lock(mutex_);
      if (generation_.load() != generation) {
        return;
      }
      project_path_ = target_path;
      dirty_ = false;
      types_dirty_ = false;
      undo_stack_.clear();
      redo_stack_.clear();
      if (!failure.empty()) {
        // The in-memory annotations belong to the replaced database; showing
        // them as the restored project's would be wrong.
        annotations_ = std::make_shared<Annotations>();
        if (document_ != nullptr) {
          auto cleared = std::make_shared<Document>(*document_);
          cleared->types.reset();
          cleared->type_applications.reset();
          document_ = std::move(cleared);
        }
        image_id_ = 0;
        error_ = "the project was restored, but reading it back failed: " + failure;
        status_ = restored_status + "; reading it back failed";
        busy_.store(false);
        return;
      }
      annotations_ = annotations;
      image_id_ = image_id;
      status_ = restored_status + "; reloading " + image_path;
    }

    LoadOptions load_opts;
    load_opts.cancellation_token = token;
    load_opts.progress = progress_reporter(generation);
    auto loaded = load_binary(image_path, load_opts);
    std::optional<AnalysisResult> analysis;
    AnalysisOptions document_options;
    std::string load_failure;
    if (!token.is_cancelled()) {
      if (!loaded) {
        load_failure = "could not load '" + image_path + "': " + loaded.diagnostic().message +
                       " [" + loaded.diagnostic().code + "]";
      } else {
        AnalysisOptions options = analysis_options_for(*annotations);
        options.cancellation_token = token;
        auto analysed = analyze(loaded.value().image, loaded.value().data, options);
        if (analysed) {
          document_options = analysis_options_for(*annotations);
          analysis = std::move(analysed.value());
        } else if (!token.is_cancelled()) {
          load_failure = analysed.diagnostic().message + " [" + analysed.diagnostic().code + "]";
        }
      }
    }

    // DWARF is parsed here, without the session lock, so the render thread
    // never waits on it. A cancel during the parse cancels the reload; the
    // restore itself is already complete on disk.
    std::shared_ptr<Document> document;
    if (analysis.has_value()) {
      document = std::make_shared<Document>();
      document->image_load_id = next_image_load_id_.fetch_add(1, std::memory_order_relaxed);
      document->types = stored_types;
      document->type_applications = stored_type_apps;
      document->loaded = std::move(loaded.value());
      document->analysis = std::move(*analysis);
      document->analysis_options = document_options;
      attach_debug_info(*document, token);
      attach_rtti(*document);
      if (token.is_cancelled()) {
        document.reset();
      } else {
        apply_debug_names(*document);
      }
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_.load() != generation) {
      return;
    }
    if (document) {
      document_ = std::move(document);
      path_ = image_path;
      status_ = restored_status;
    } else {
      // Keep the open document only if it is the restored project's image.
      if (path_ != image_path) {
        document_.reset();
        path_ = image_path;
      } else if (document_ != nullptr) {
        // Install the restored project's type snapshots so pre-restore types
        // and applications are never retained or written back over the backup.
        auto refreshed = std::make_shared<Document>(*document_);
        refreshed->types = stored_types;
        refreshed->type_applications = stored_type_apps;
        document_ = std::move(refreshed);
      }
      if (load_failure.empty()) {
        status_ = restored_status + "; image reload cancelled";
      } else {
        error_ = "the project was restored, but its image could not be reloaded: " + load_failure;
        status_ = restored_status + "; image reload failed";
      }
    }
    busy_.store(false);
  });
}

bool Session::wait_for_retired_workers(const CancellationToken& token) {
  using namespace std::chrono_literals;
  const auto deadline = std::chrono::steady_clock::now() + 10s;
  while (std::chrono::steady_clock::now() < deadline) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      bool all_done = true;
      for (const RetiredWorker& retired : retired_workers_) {
        if (retired.done && !retired.done->load()) {
          all_done = false;
          break;
        }
      }
      if (all_done) {
        return true;
      }
    }
    if (token.is_cancelled()) {
      return false;
    }
    std::this_thread::sleep_for(5ms);
  }
  return false;
}

void Session::set_load_hook_for_testing(std::function<void(const CancellationToken&)> hook) {
  std::lock_guard<std::mutex> lock(mutex_);
  load_hook_ = std::move(hook);
}

void Session::set_debug_info_hook_for_testing(std::function<void()> hook) {
  std::lock_guard<std::mutex> lock(mutex_);
  debug_info_hook_ = std::move(hook);
}

void Session::set_restore_pre_commit_hook_for_testing(std::function<void()> hook) {
  std::lock_guard<std::mutex> lock(mutex_);
  restore_pre_commit_hook_ = std::move(hook);
}

void Session::set_restore_replace_hook_for_testing(std::function<void()> hook) {
  std::lock_guard<std::mutex> lock(mutex_);
  restore_replace_hook_ = std::move(hook);
}

void Session::set_restore_post_commit_hook_for_testing(std::function<void()> hook) {
  restore_post_commit_hook_ = std::move(hook);
}

std::optional<std::string> Session::take_error() {
  std::lock_guard<std::mutex> lock(mutex_);
  auto error = std::move(error_);
  error_.reset();
  return error;
}

std::shared_ptr<const Document> Session::document() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return document_;
}

std::shared_ptr<const Annotations> Session::annotations() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return annotations_;
}

std::string Session::path() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return path_;
}

std::string Session::status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return status_;
}

bool Session::has_project() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return !project_path_.empty();
}

std::string Session::project_path() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return project_path_;
}

bool Session::dirty() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return dirty_;
}

void Session::cancel() {
  std::lock_guard<std::mutex> lock(mutex_);
  current_cancellation_.cancel();
}

bool Session::is_cancelled() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return current_cancellation_.is_cancelled();
}

void Session::apply_annotation_edit_locked(AnnotationKind kind, std::uint64_t address,
                                           const std::string& text, bool record_undo) {
  std::string old_text;
  if (kind == AnnotationKind::Rename) {
    if (const auto* s = annotations_->rename_at(address)) {
      old_text = *s;
    }
  } else if (kind == AnnotationKind::Comment) {
    if (const auto* s = annotations_->comment_at(address)) {
      old_text = *s;
    }
  } else if (kind == AnnotationKind::Bookmark) {
    if (const auto* s = annotations_->bookmark_at(address)) {
      old_text = *s;
    }
  } else if (kind == AnnotationKind::FunctionStart) {
    if (const auto* s = annotations_->function_edit_at(address)) {
      old_text = *s;
    }
  } else if (kind == AnnotationKind::CodeStart) {
    if (const auto* s = annotations_->code_start_at(address)) {
      old_text = *s;
    }
  } else if (kind == AnnotationKind::DataRange) {
    if (const auto* s = annotations_->data_range_at(address)) {
      old_text = *s;
    }
  }

  if (!text.empty() && !text_valid_for(kind, text)) {
    return;
  }
  if (old_text == text) {
    return;
  }

  if (record_undo) {
    AnnotationEdit edit;
    edit.kind = kind;
    edit.address = address;
    edit.old_text = old_text;
    edit.new_text = text;
    undo_stack_.push_back(std::move(edit));
    redo_stack_.clear();
  }

  auto next = std::make_shared<Annotations>(*annotations_);
  auto& target = annotation_map(*next, kind);
  if (text.empty()) {
    target.erase(address);
  } else {
    target[address] = text;
  }
  annotations_ = std::move(next);
  dirty_ = true;
}

void Session::apply_local_name_edit_locked(std::uint64_t function_address,
                                           const std::string& variable, const std::string& text,
                                           bool record_undo) {
  const std::string* current = annotations_->local_name_at(function_address, variable);
  const std::string old_text = current != nullptr ? *current : std::string();
  if (old_text == text) {
    return;
  }

  if (record_undo) {
    AnnotationEdit edit;
    edit.address = function_address;
    edit.old_text = old_text;
    edit.new_text = text;
    edit.local = true;
    edit.variable = variable;
    undo_stack_.push_back(std::move(edit));
    redo_stack_.clear();
  }

  auto next = std::make_shared<Annotations>(*annotations_);
  const auto key = std::make_pair(function_address, variable);
  if (text.empty()) {
    next->local_names.erase(key);
  } else {
    next->local_names[key] = text;
  }
  annotations_ = std::move(next);
  dirty_ = true;
}

void Session::apply_local_type_edit_locked(std::uint64_t function_address,
                                           const std::string& variable, const std::string& text,
                                           bool record_undo) {
  const std::string* current = annotations_->local_type_at(function_address, variable);
  const std::string old_text = current != nullptr ? *current : std::string();
  if (old_text == text) {
    return;
  }

  if (record_undo) {
    AnnotationEdit edit;
    edit.address = function_address;
    edit.old_text = old_text;
    edit.new_text = text;
    edit.local_type = true;
    edit.variable = variable;
    undo_stack_.push_back(std::move(edit));
    redo_stack_.clear();
  }

  auto next = std::make_shared<Annotations>(*annotations_);
  const auto key = std::make_pair(function_address, variable);
  if (text.empty()) {
    next->local_types.erase(key);
  } else {
    next->local_types[key] = text;
  }
  annotations_ = std::move(next);
  dirty_ = true;
}

void Session::apply_type_table_edit_locked(std::shared_ptr<const TypeTable> next_types,
                                           bool record_undo) {
  if (!document_) {
    return;
  }
  auto previous = document_->types;
  if (record_undo) {
    AnnotationEdit edit;
    edit.types = true;
    edit.old_types = previous;
    edit.new_types = next_types;
    undo_stack_.push_back(std::move(edit));
    redo_stack_.clear();
  }
  auto next_document = std::make_shared<Document>(*document_);
  next_document->types = std::move(next_types);
  document_ = std::move(next_document);
  dirty_ = true;
  types_dirty_ = true;
}

namespace {

std::string type_label(const TypeDefinition& def) {
  return def.name.empty() ? ("#" + std::to_string(def.id.value())) : def.name;
}

}  // namespace

bool Session::add_types(const std::string& declarations, TypeId* selected) {
  if (busy_.load()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "wait for the current operation to finish before editing types";
    return false;
  }
  const auto document_snapshot = document();
  if (!document_snapshot || !document_snapshot->types) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "open a project to edit its type store [type.no_project]";
    return false;
  }
  const CDeclarationOptions options =
      cdecl_options_for_image(format_name(document_snapshot->loaded.image.format),
                              architecture_name(document_snapshot->loaded.image.architecture),
                              document_snapshot->loaded.image.bits);
  auto declared = parse_c_declarations(declarations, *document_snapshot->types, options);
  if (!declared) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = declared.diagnostic().message + " [" + declared.diagnostic().code + "]";
    return false;
  }
  if (declared.value().empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "enter at least one C declaration [cdecl.empty]";
    return false;
  }
  auto next = std::make_shared<TypeTable>(*document_snapshot->types);
  TypeId primary{};
  bool primary_is_decl = false;
  for (const TypeDefinition& definition : declared.value()) {
    next->put(definition);
    const bool is_decl = !definition.name.empty() && definition.kind != TypeKind::Integer &&
                         definition.kind != TypeKind::Float &&
                         definition.kind != TypeKind::Pointer &&
                         definition.kind != TypeKind::Array && definition.kind != TypeKind::Void;
    if (is_decl) {
      primary = definition.id;
      primary_is_decl = true;
    } else if (!primary_is_decl && (!definition.name.empty() || !primary.valid())) {
      primary = definition.id;
    }
  }
  if (auto valid = next->validate(); !valid) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = valid.diagnostic().message + " [" + valid.diagnostic().code + "]";
    return false;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (busy_.load() || document_ != document_snapshot) {
    error_ = "the document changed while editing types; try again";
    return false;
  }
  apply_type_table_edit_locked(std::move(next), true);
  if (selected != nullptr) {
    *selected = primary;
  }
  return true;
}

bool Session::edit_type(TypeId id, const std::string& declarations) {
  if (busy_.load()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "wait for the current operation to finish before editing types";
    return false;
  }
  if (!id.valid()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "select a type to edit [type.bad_id]";
    return false;
  }
  const auto document_snapshot = document();
  if (!document_snapshot || !document_snapshot->types) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "open a project to edit its type store [type.no_project]";
    return false;
  }
  const TypeTable& known = *document_snapshot->types;
  const TypeDefinition* old_def = known.find(id);
  if (old_def == nullptr) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "type id " + std::to_string(id.value()) + " is not in the store [type.unknown_id]";
    return false;
  }
  if (old_def->provenance != TypeProvenance::User) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "only user-defined types can be edited [type.not_user]";
    return false;
  }
  // Keep `id` present in `parse_env` with its names and enumerators cleared so types referencing
  // `id` (for instance a self-referential pointer) remain valid during parse_c_declarations's
  // final table validation, while the edited tag/typedef/enumerators can be redeclared freely.
  TypeTable parse_env = known;
  TypeDefinition placeholder = *old_def;
  placeholder.name.clear();
  placeholder.typedef_named = false;
  placeholder.enumerators.clear();
  parse_env.put(std::move(placeholder));
  const CDeclarationOptions options =
      cdecl_options_for_image(format_name(document_snapshot->loaded.image.format),
                              architecture_name(document_snapshot->loaded.image.architecture),
                              document_snapshot->loaded.image.bits);
  auto declared = parse_c_declarations(declarations, parse_env, options);
  if (!declared) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = declared.diagnostic().message + " [" + declared.diagnostic().code + "]";
    return false;
  }
  if (declared.value().empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "enter a C declaration [cdecl.empty]";
    return false;
  }
  const auto& defs = declared.value();
  std::size_t primary_index = defs.size() - 1;
  bool found_exact = false;
  bool found_name = false;
  bool found_decl = false;
  for (std::size_t i = 0; i < defs.size(); ++i) {
    const bool is_decl = !defs[i].name.empty() && defs[i].kind != TypeKind::Integer &&
                         defs[i].kind != TypeKind::Float && defs[i].kind != TypeKind::Pointer &&
                         defs[i].kind != TypeKind::Array && defs[i].kind != TypeKind::Void;
    if (!old_def->name.empty() && defs[i].name == old_def->name && defs[i].kind == old_def->kind) {
      primary_index = i;
      found_exact = true;
    } else if (!found_exact && !old_def->name.empty() && defs[i].name == old_def->name) {
      primary_index = i;
      found_name = true;
    } else if (!found_exact && !found_name) {
      if (is_decl) {
        primary_index = i;
        found_decl = true;
      } else if (!found_decl && !defs[i].name.empty()) {
        primary_index = i;
      }
    }
  }
  // Map newly emitted definitions without colliding with any id in `known`: the primary
  // replacement keeps `id`, while any extra helper definitions take ids above `known.next_id()`.
  std::unordered_map<std::uint64_t, TypeId> id_map;
  std::uint64_t next_fresh = known.next_id().value();
  for (std::size_t i = 0; i < defs.size(); ++i) {
    if (i == primary_index) {
      id_map[defs[i].id.value()] = id;
    } else {
      if (next_fresh == 0 || next_fresh == std::numeric_limits<std::uint64_t>::max()) {
        std::lock_guard<std::mutex> lock(mutex_);
        error_ = "type id range exhausted [type.bad_id]";
        return false;
      }
      id_map[defs[i].id.value()] = TypeId{next_fresh++};
    }
  }
  const auto remap = [&id_map](TypeId& value) {
    if (const auto it = id_map.find(value.value()); it != id_map.end()) {
      value = it->second;
    }
  };
  auto next = std::make_shared<TypeTable>(known);
  next->remove(id);
  for (TypeDefinition def : defs) {
    remap(def.id);
    if (def.target.valid()) {
      remap(def.target);
    }
    for (TypeField& field : def.fields) {
      if (field.type.valid()) {
        remap(field.type);
      }
    }
    next->put(std::move(def));
  }
  if (auto valid = next->validate(); !valid) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = valid.diagnostic().message + " [" + valid.diagnostic().code + "]";
    return false;
  }
  if (document_snapshot->type_applications != nullptr) {
    for (const TypeApplication& app : *document_snapshot->type_applications) {
      if (app.kind == TypeApplicationKind::FunctionPrototype &&
          !next->names_function(app.type_id)) {
        std::lock_guard<std::mutex> lock(mutex_);
        error_ = "cannot replace '" + type_label(*old_def) +
                 "': a project function prototype references it [type.in_use]";
        return false;
      }
    }
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (busy_.load() || document_ != document_snapshot) {
    error_ = "the document changed while editing types; try again";
    return false;
  }
  apply_type_table_edit_locked(std::move(next), true);
  return true;
}

bool Session::remove_type(TypeId id) {
  if (busy_.load()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "wait for the current operation to finish before editing types";
    return false;
  }
  if (!id.valid()) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "select a type to remove [type.bad_id]";
    return false;
  }
  const auto document_snapshot = document();
  if (!document_snapshot || !document_snapshot->types) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "open a project to edit its type store [type.no_project]";
    return false;
  }
  const TypeTable& known = *document_snapshot->types;
  const TypeDefinition* target = known.find(id);
  if (target == nullptr) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "type id " + std::to_string(id.value()) + " is not in the store [type.unknown_id]";
    return false;
  }
  if (target->provenance != TypeProvenance::User) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "only user-defined types can be removed [type.not_user]";
    return false;
  }
  for (const TypeDefinition& other : known.list()) {
    if (other.id == id) {
      continue;
    }
    bool references = other.target == id;
    for (const TypeField& field : other.fields) {
      if (field.type == id) {
        references = true;
        break;
      }
    }
    if (references) {
      std::lock_guard<std::mutex> lock(mutex_);
      error_ = "cannot remove '" + type_label(*target) + "': referenced by '" + type_label(other) +
               "' [type.in_use]";
      return false;
    }
  }
  if (document_snapshot->type_applications != nullptr) {
    std::size_t applied_count = 0;
    for (const TypeApplication& app : *document_snapshot->type_applications) {
      if (app.type_id == id) {
        ++applied_count;
      }
    }
    if (applied_count != 0) {
      std::lock_guard<std::mutex> lock(mutex_);
      error_ = "cannot remove '" + type_label(*target) + "': referenced by " +
               std::to_string(applied_count) + " project type application(s) [type.applied]";
      return false;
    }
  }
  auto next = std::make_shared<TypeTable>(known);
  next->remove(id);
  if (auto valid = next->validate(); !valid) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = valid.diagnostic().message + " [" + valid.diagnostic().code + "]";
    return false;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (busy_.load() || document_ != document_snapshot) {
    error_ = "the document changed while editing types; try again";
    return false;
  }
  apply_type_table_edit_locked(std::move(next), true);
  return true;
}

bool Session::set_local_type(std::uint64_t function_address, const std::string& variable,
                             const std::string& type) {
  if (!local_variable_key_valid(variable)) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "a local type's key must be arg:<index> or frame:<base register>:<offset>";
    return false;
  }
  if (!type.empty() && variable.rfind("reg:", 0) == 0) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "a register local (reg:<register>) can be named but not typed yet";
    return false;
  }
  if (type.empty()) {
    std::lock_guard<std::mutex> lock(mutex_);
    apply_local_type_edit_locked(function_address, variable, "", true);
    return true;
  }
  // Resolve against the document's type-store snapshot outside the lock: the snippet parse is
  // bounded and the snapshot is immutable, so no lock is held while it runs.
  const auto document_snapshot = document();
  const TypeTable known = document_snapshot != nullptr && document_snapshot->types != nullptr
                              ? *document_snapshot->types
                              : TypeTable{};
  const CDeclarationOptions options =
      document_snapshot != nullptr
          ? cdecl_options_for_image(format_name(document_snapshot->loaded.image.format),
                                    architecture_name(document_snapshot->loaded.image.architecture),
                                    document_snapshot->loaded.image.bits)
          : CDeclarationOptions{};
  auto resolved = resolve_local_type(type, known, options);
  std::lock_guard<std::mutex> lock(mutex_);
  if (!resolved) {
    error_ = resolved.diagnostic().message + " [" + resolved.diagnostic().code + "]";
    return false;
  }
  apply_local_type_edit_locked(function_address, variable, resolved.value().declaration_template,
                               true);
  return true;
}

bool Session::set_local_type_id(std::uint64_t function_address, const std::string& variable,
                                TypeId type_id) {
  if (!local_variable_key_valid(variable)) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "a local type's key must be arg:<index> or frame:<base register>:<offset>";
    return false;
  }
  if (!type_id.valid()) {
    std::lock_guard<std::mutex> lock(mutex_);
    apply_local_type_edit_locked(function_address, variable, "", true);
    return true;
  }
  // Resolve against the document's type-store snapshot outside the lock, as set_local_type does.
  const auto document_snapshot = document();
  const TypeTable known = document_snapshot != nullptr && document_snapshot->types != nullptr
                              ? *document_snapshot->types
                              : TypeTable{};
  auto resolved = resolve_local_type_id(type_id, known);
  std::lock_guard<std::mutex> lock(mutex_);
  if (!resolved) {
    error_ = resolved.diagnostic().message + " [" + resolved.diagnostic().code + "]";
    return false;
  }
  apply_local_type_edit_locked(function_address, variable, resolved.value().declaration_template,
                               true);
  return true;
}

void Session::set_local_name(std::uint64_t function_address, const std::string& variable,
                             const std::string& name) {
  const bool key_ok = local_variable_key_valid(variable);
  const bool name_ok = name.empty() || user_local_name_usable(name);
  std::lock_guard<std::mutex> lock(mutex_);
  if (!key_ok || !name_ok) {
    error_ =
        "a local name must be a C identifier that is not a keyword, at most 128 bytes, and "
        "its key must be arg:<index>, frame:<base register>:<offset> or reg:<register>";
    return;
  }
  apply_local_name_edit_locked(function_address, variable, name, true);
}

void Session::set_annotation(AnnotationKind kind, std::uint64_t address, const std::string& text) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    apply_annotation_edit_locked(kind, address, text, true);
  }
  after_annotation_change(kind);
}

void Session::define_string(std::uint64_t address) {
  const auto doc = document();
  const std::optional<std::uint64_t> bytes =
      doc ? string_bytes_at(doc->loaded, address) : std::nullopt;
  if (!bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "no NUL-terminated string within 4096 bytes of file data at this address";
    return;
  }
  set_annotation(AnnotationKind::DataRange, address, format_string_range_text(*bytes));
}

void Session::define_string16(std::uint64_t address) {
  const auto doc = document();
  const std::optional<std::uint64_t> bytes =
      doc ? utf16_bytes_at(doc->loaded, address) : std::nullopt;
  if (!bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = "no NUL-terminated UTF-16 string within 4096 bytes of file data at this address";
    return;
  }
  set_annotation(AnnotationKind::DataRange, address, format_utf16_range_text(*bytes));
}

void Session::undefine(std::uint64_t address) {
  const auto current = annotations();
  if (current != nullptr && current->data_range_at(address) != nullptr) {
    set_annotation(AnnotationKind::DataRange, address, "");
    return;
  }
  if (current != nullptr && current->code_start_at(address) != nullptr) {
    set_annotation(AnnotationKind::CodeStart, address, "");
    return;
  }
  std::uint64_t length = 1;
  if (const auto analyzed = document()) {
    for (const Instruction& instruction : analyzed->analysis.instructions) {
      if (instruction.address == address) {
        length = std::max<std::uint64_t>(1, instruction.length);
        break;
      }
    }
  }
  set_annotation(AnnotationKind::DataRange, address, format_data_range_text(0, length));
}

void Session::set_function_edit(std::uint64_t address, const std::string& action) {
  set_annotation(AnnotationKind::FunctionStart, address, action);
}

void Session::after_annotation_change(AnnotationKind kind) {
  // Function boundaries, code starts and data ranges change the analysis; every
  // other annotation is display-only.
  if (kind == AnnotationKind::FunctionStart || kind == AnnotationKind::CodeStart ||
      kind == AnnotationKind::DataRange) {
    reanalyze();
  }
}

bool Session::reanalysis_pending() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return reanalysis_pending_;
}

void Session::reanalyze() {
  std::shared_ptr<const Document> current;
  std::shared_ptr<const Annotations> annotations;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (busy_.load()) {
      // Never cancel a load or save for this; the workspace retries when
      // the worker is free.
      reanalysis_pending_ = true;
      return;
    }
    reanalysis_pending_ = false;
    current = document_;
    annotations = annotations_;
  }
  if (current == nullptr) {
    return;
  }
  retire_worker();
  const std::uint64_t generation = generation_.fetch_add(1) + 1;
  CancellationToken token;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_cancellation_ = token;
    status_ =
        "Re-analysing with " + std::to_string(annotations->functions.size()) + " function edit(s)";
    error_.reset();
  }
  busy_.store(true);
  auto done = std::make_shared<std::atomic<bool>>(false);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    current_worker_done_ = done;
  }
  worker_ = std::thread([this, current, annotations, generation, token, done]() {
    WorkerDoneGuard done_guard{done};
    AnalysisOptions options = analysis_options_for(*annotations);
    options.cancellation_token = token;
    // G16-T2: re-analyse only the affected functions when the previous result and the edit
    // allow it; any doubt falls back to the full analysis below, unchanged.
    std::optional<AnalysisResult> analysed;
    std::optional<Diagnostic> failure;
    if (auto incremental =
            analyze_incremental(current->loaded.image, current->loaded.data, current->analysis,
                                current->analysis_options, options);
        incremental.has_value()) {
      if (incremental->has_value()) {
        analysed = std::move(incremental->value().result);
      } else {
        failure = incremental->diagnostic();
      }
    } else {
      auto analysis = analyze(current->loaded.image, current->loaded.data, options);
      if (analysis) {
        analysed = std::move(analysis.value());
      } else {
        failure = analysis.diagnostic();
      }
    }
    if (generation_.load() != generation) {
      return;
    }
    if (token.is_cancelled()) {
      fail(generation, "Operation cancelled", "Cancelled");
      return;
    }
    if (failure) {
      fail(generation, failure->message + " [" + failure->code + "]", "Failed to re-analyse");
      return;
    }
    // The loaded bytes are shared, not copied (ByteBuffer storage).
    auto document = std::make_shared<Document>();
    document->image_load_id = current->image_load_id;
    document->types = current->types;
    document->type_applications = current->type_applications;
    document->loaded = current->loaded;
    document->analysis = std::move(*analysed);
    document->analysis_options = analysis_options_for(*annotations);
    document->debug_info = current->debug_info;
    document->debug_info_note = current->debug_info_note;
    apply_debug_names(*document);
    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_.load() == generation) {
      document_ = std::move(document);
      status_ =
          "Re-analysed (" + std::to_string(document_->analysis.functions.size()) + " functions)";
      busy_.store(false);
    }
  });
}

void Session::toggle_bookmark(std::uint64_t address, const std::string& note) {
  std::lock_guard<std::mutex> lock(mutex_);
  const bool exists = annotations_->has_bookmark(address);
  apply_annotation_edit_locked(AnnotationKind::Bookmark, address, exists ? "" : note, true);
}

bool Session::undo() {
  std::unique_lock<std::mutex> lock(mutex_);
  if (undo_stack_.empty()) {
    return false;
  }
  if (undo_stack_.back().types && busy_.load()) {
    error_ = "wait for the current operation to finish before editing types";
    return false;
  }
  AnnotationEdit edit = std::move(undo_stack_.back());
  undo_stack_.pop_back();
  if (edit.local) {
    apply_local_name_edit_locked(edit.address, edit.variable, edit.old_text, false);
    redo_stack_.push_back(std::move(edit));
    return true;
  }
  if (edit.local_type) {
    apply_local_type_edit_locked(edit.address, edit.variable, edit.old_text, false);
    redo_stack_.push_back(std::move(edit));
    return true;
  }
  if (edit.types) {
    apply_type_table_edit_locked(edit.old_types, false);
    redo_stack_.push_back(std::move(edit));
    return true;
  }
  apply_annotation_edit_locked(edit.kind, edit.address, edit.old_text, false);
  const AnnotationKind kind = edit.kind;
  redo_stack_.push_back(std::move(edit));
  lock.unlock();
  after_annotation_change(kind);
  return true;
}

bool Session::redo() {
  std::unique_lock<std::mutex> lock(mutex_);
  if (redo_stack_.empty()) {
    return false;
  }
  if (redo_stack_.back().types && busy_.load()) {
    error_ = "wait for the current operation to finish before editing types";
    return false;
  }
  AnnotationEdit edit = std::move(redo_stack_.back());
  redo_stack_.pop_back();
  if (edit.local) {
    apply_local_name_edit_locked(edit.address, edit.variable, edit.new_text, false);
    undo_stack_.push_back(std::move(edit));
    return true;
  }
  if (edit.local_type) {
    apply_local_type_edit_locked(edit.address, edit.variable, edit.new_text, false);
    undo_stack_.push_back(std::move(edit));
    return true;
  }
  if (edit.types) {
    apply_type_table_edit_locked(edit.new_types, false);
    undo_stack_.push_back(std::move(edit));
    return true;
  }
  apply_annotation_edit_locked(edit.kind, edit.address, edit.new_text, false);
  const AnnotationKind kind = edit.kind;
  undo_stack_.push_back(std::move(edit));
  lock.unlock();
  after_annotation_change(kind);
  return true;
}

bool Session::can_undo() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return !undo_stack_.empty();
}

bool Session::can_redo() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return !redo_stack_.empty();
}

}  // namespace donkey::ui
