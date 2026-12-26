#include "rpc_live_session.h"

#include <algorithm>
#include <chrono>
#include <thread>
#include <utility>

namespace donkey::ui {
namespace {

void sleep_poll() {
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
}

}  // namespace

LiveRpcBackend::LiveRpcBackend(Session& session, std::shared_ptr<rpc::PendingUiActions> pending,
                               std::function<std::shared_ptr<debug::DebugController>()> provider)
    : session_(session),
      pending_(pending != nullptr ? std::move(pending) : std::make_shared<rpc::PendingUiActions>()),
      debug_provider_(std::move(provider)) {}

std::vector<std::string> LiveRpcBackend::methods() const {
  std::vector<std::string> names = rpc::cli_method_names();
  for (const char* name :
       {"ui.navigate", "ui.back", "ui.forward", "debug.status", "debug.launch", "debug.continue",
        "debug.step_into", "debug.step_over", "debug.step_out", "debug.pause", "debug.terminate",
        "debug.detach", "debug.breakpoint", "debug.memory"}) {
    names.emplace_back(name);
  }
  return names;
}

rpc::RpcError LiveRpcBackend::no_image() {
  return rpc::RpcError{rpc::kNoImage, "rpc.no_image", "no binary is open; call open first"};
}

rpc::RpcError LiveRpcBackend::no_type_store(std::string_view method) {
  return rpc::RpcError{
      rpc::kNoProject, "rpc.no_project",
      std::string(method) +
          " needs a project type store (open a project first; plain binaries have no type store)"};
}

rpc::RpcError LiveRpcBackend::cancelled(std::string_view what) {
  return rpc::RpcError{rpc::kAnalysisFailed, "rpc.analysis_failed",
                       std::string(what) + " was cancelled; its result was dropped"};
}

std::optional<rpc::RpcError> LiveRpcBackend::open(std::string_view path,
                                                  const CancellationToken& token) {
  const std::shared_ptr<const Document> before = session_.document();
  session_.open(std::string(path));
  while (session_.busy()) {
    if (token.is_cancelled()) {
      session_.cancel();
      return rpc::RpcError{rpc::kOpenFailed, "rpc.open_failed",
                           "io.cancelled: the open was cancelled"};
    }
    sleep_poll();
  }
  if (token.is_cancelled()) {
    return rpc::RpcError{rpc::kOpenFailed, "rpc.open_failed",
                         "io.cancelled: the open was cancelled"};
  }
  const auto document = session_.document();
  if (document && document != before && document->loaded.image.path == path) {
    return std::nullopt;
  }
  if (document && document->loaded.image.path == path &&
      session_.status() == "Loaded " + std::string(path)) {
    return std::nullopt;
  }
  return rpc::RpcError{rpc::kOpenFailed, "rpc.open_failed", "loader.failed: " + session_.status()};
}

std::optional<rpc::RpcError> LiveRpcBackend::ensure_analysis(const CancellationToken& token) {
  // The workspace retries a deferred re-analysis each frame; a script
  // thread cannot wait for frames, so it runs the same retry here. Waiting
  // is polling the session's own busy flag -- the script thread is never
  // the render thread, and the session lock is only ever held briefly by
  // its worker.
  while (true) {
    if (token.is_cancelled()) {
      return cancelled("the analysis wait");
    }
    if (session_.reanalysis_pending() && !session_.busy()) {
      session_.reanalyze();
      continue;
    }
    if (!session_.busy()) {
      break;
    }
    sleep_poll();
  }
  if (!session_.document()) {
    return no_image();
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::reanalyze(const CancellationToken& token) {
  session_.reanalyze();
  return ensure_analysis(token);
}

rpc::Snapshot LiveRpcBackend::snapshot() const {
  rpc::Snapshot snapshot;
  const auto document = session_.document();
  const auto annotations = session_.annotations();
  snapshot.generation = session_.generation();
  snapshot.keep_alive = document;
  snapshot.annotations_keep_alive = annotations;
  if (!document) {
    snapshot.annotations_unavailable = no_image();
    return snapshot;
  }
  snapshot.has_image = true;
  snapshot.loaded = &document->loaded;
  snapshot.analysis = &document->analysis;
  snapshot.rtti = document->rtti;
  snapshot.debug_info = document->debug_info;
  snapshot.debug_info_resolved = true;
  if (annotations) {
    snapshot.annotations_available = true;
    const auto collect = [&snapshot](const std::unordered_map<std::uint64_t, std::string>& map,
                                     AnnotationKind kind) {
      for (const auto& [address, text] : map) {
        snapshot.annotations.push_back(Annotation{kind, address, text});
      }
    };
    collect(annotations->renames, AnnotationKind::Rename);
    collect(annotations->comments, AnnotationKind::Comment);
    collect(annotations->bookmarks, AnnotationKind::Bookmark);
    collect(annotations->functions, AnnotationKind::FunctionStart);
    collect(annotations->code_starts, AnnotationKind::CodeStart);
    collect(annotations->data_ranges, AnnotationKind::DataRange);
    // The project lists annotations by address then kind; match that order
    // so the live and CLI `annotations.list` shapes agree.
    std::sort(snapshot.annotations.begin(), snapshot.annotations.end(),
              [](const Annotation& a, const Annotation& b) {
                if (a.address != b.address) {
                  return a.address < b.address;
                }
                return static_cast<unsigned>(a.kind) < static_cast<unsigned>(b.kind);
              });
    for (const auto& [key, name] : annotations->local_names) {
      snapshot.local_names.push_back(LocalName{key.first, key.second, name});
    }
  }
  return snapshot;
}

bool LiveRpcBackend::is_current(const rpc::Snapshot& snapshot) const {
  if (snapshot.generation != session_.generation()) {
    return false;
  }
  const auto document = session_.document();
  if (document.get() != snapshot.keep_alive.get()) {
    return false;
  }
  const auto annotations = session_.annotations();
  return annotations.get() == snapshot.annotations_keep_alive.get();
}

std::optional<rpc::RpcError> LiveRpcBackend::store_annotation(AnnotationKind kind,
                                                              std::uint64_t address,
                                                              const std::string& text) {
  if (!session_.document()) {
    return no_image();
  }
  // The dispatch already validated the text for its kind. The session
  // snapshots the edit, records undo and marks the project dirty; boundary
  // kinds re-analyse on its worker (deferred while busy, as the UI does).
  session_.set_annotation(kind, address, text);
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::set_local_name(std::uint64_t function_address,
                                                            const std::string& variable,
                                                            const std::string& name) {
  if (!session_.document()) {
    return no_image();
  }
  session_.set_local_name(function_address, variable, name);
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::types_table(TypeTable& out) const {
  const auto document = session_.document();
  if (!document) {
    return no_image();
  }
  if (!document->types) {
    return no_type_store("types.list");
  }
  out = *document->types;
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::type_applications(
    std::vector<TypeApplication>& out) const {
  const auto document = session_.document();
  if (!document) {
    return no_image();
  }
  if (!document->type_applications) {
    return no_type_store("type.applications");
  }
  out = *document->type_applications;
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::set_type_application(TypeApplicationKind /*kind*/,
                                                                  std::uint64_t /*address*/,
                                                                  TypeId /*type_id*/) {
  return rpc::RpcError{
      rpc::kNoProject, "rpc.no_project",
      "type.apply is not wired for the live session (type_applications snapshot is read-only)"};
}

std::optional<rpc::RpcError> LiveRpcBackend::local_types(std::vector<LocalType>& out) const {
  if (!session_.document()) {
    return no_image();
  }
  out.clear();
  if (const auto annotations = session_.annotations()) {
    out.reserve(annotations->local_types.size());
    for (const auto& [key, type] : annotations->local_types) {
      out.push_back(LocalType{key.first, key.second, type});
    }
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::set_local_type(std::uint64_t function_address,
                                                            const std::string& variable,
                                                            const std::string& type,
                                                            std::string& stored_type) {
  if (!session_.document()) {
    return no_image();
  }
  if (!session_.set_local_type(function_address, variable, type)) {
    return rpc::RpcError{rpc::kInvalidParams, "rpc.invalid_params",
                         session_.take_error().value_or("local type refused")};
  }
  stored_type.clear();
  if (const auto annotations = session_.annotations()) {
    if (const std::string* stored = annotations->local_type_at(function_address, variable)) {
      stored_type = *stored;
    }
  }
  return std::nullopt;
}

void LiveRpcBackend::prepare_patches() {
  const auto document = session_.document();
  const std::string sha = document ? document->loaded.image.sha256 : std::string();
  if (sha != patch_sha_) {
    patch_sha_ = sha;
    reset_patches();
  }
}

std::optional<rpc::RpcError> LiveRpcBackend::ui_navigate(std::uint64_t address,
                                                         const CancellationToken& token) {
  if (token.is_cancelled()) {
    return cancelled("the navigation");
  }
  rpc::PendingUiAction action;
  action.kind = rpc::PendingUiAction::Kind::Navigate;
  action.address = address;
  pending_->push(std::move(action));
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::ui_back(const CancellationToken& token) {
  if (token.is_cancelled()) {
    return cancelled("the navigation");
  }
  rpc::PendingUiAction action;
  action.kind = rpc::PendingUiAction::Kind::Back;
  pending_->push(std::move(action));
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::ui_forward(const CancellationToken& token) {
  if (token.is_cancelled()) {
    return cancelled("the navigation");
  }
  rpc::PendingUiAction action;
  action.kind = rpc::PendingUiAction::Kind::Forward;
  pending_->push(std::move(action));
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::debug_launch(std::vector<std::string> arguments) {
  // Consent is a UI act: queue the request and let the render thread raise
  // the existing launch modal. Nothing here launches a program, and no
  // script path reaches the controller's launch.
  rpc::PendingUiAction action;
  action.kind = rpc::PendingUiAction::Kind::DebugLaunchConsent;
  action.arguments = std::move(arguments);
  pending_->push(std::move(action));
  return std::nullopt;
}

std::optional<rpc::RpcError> LiveRpcBackend::debug_command(std::string_view command,
                                                           std::uint64_t address,
                                                           std::uint64_t size) {
  rpc::PendingUiAction action;
  action.kind = rpc::PendingUiAction::Kind::DebugCommand;
  action.debug_command = std::string(command);
  action.address = address;
  action.size = size;
  pending_->push(std::move(action));
  return std::nullopt;
}

std::optional<debug::DebugSnapshot> LiveRpcBackend::debug_snapshot() const {
  if (!debug_provider_) {
    return std::nullopt;
  }
  const auto controller = debug_provider_();
  if (!controller) {
    return std::nullopt;
  }
  return controller->snapshot();
}

}  // namespace donkey::ui
