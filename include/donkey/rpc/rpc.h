#pragma once

// The shared JSON-RPC 2.0 dispatch for `donkey.rpc.v1` (G31-T2).
//
// One protocol, two backends: `donkey-cli serve` runs this dispatch over its
// project-backed session, and the desktop app's script runner runs the same
// code over the live `ui::Session`. A backend supplies immutable snapshots
// for reads and store operations for writes; every method's parameter
// validation and JSON formatting lives here, so the two transports cannot
// drift apart. Backends advertise their own `hello` method list: the live
// backend additionally lists the render-owned `ui.*` navigation methods and
// the enqueue-only `debug.*` methods, which the CLI backend does not have.
//
// Threading (the G31-T0 plan's T2 decision): nothing here runs on the render
// thread. A backend's snapshot is safe to read while the session's worker
// publishes a newer document -- the snapshot keeps the document and
// annotations it points into alive, and `is_current` reports whether a slow
// result (a lift, a search) is still for the current generation before it is
// published. Writes go through the backend's store operations only: the CLI
// backend writes to SQLite through the project API, the live backend through
// `ui::Session`'s snapshot edits (undoable, dirty until the next save,
// never a second SQLite writer).

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/debug_info.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/core/cancellation.h"
#include "donkey/core/json.h"
#include "donkey/debug/controller.h"
#include "donkey/patch/patch.h"
#include "donkey/project/project.h"

namespace donkey::rpc {

// JSON-RPC 2.0 defines the first five codes; the rest are application codes
// (docs/RPC.md). `-32012` is new in G31-T2: a slow method finished for a
// document generation that a newer open or boundary edit superseded, so its
// result was dropped instead of published.
inline constexpr int kParseError = -32700;
inline constexpr int kInvalidRequest = -32600;
inline constexpr int kMethodNotFound = -32601;
inline constexpr int kInvalidParams = -32602;
inline constexpr int kOpenFailed = -32000;
inline constexpr int kNoImage = -32001;
inline constexpr int kWriteDisabled = -32003;
inline constexpr int kUnknownFunction = -32004;
inline constexpr int kAnalysisFailed = -32005;
inline constexpr int kNotFound = -32006;
inline constexpr int kNoProject = -32008;
inline constexpr int kProjectFailed = -32009;
inline constexpr int kImageNotInProject = -32010;
inline constexpr int kPatchFailed = -32011;
inline constexpr int kSuperseded = -32012;

inline constexpr std::size_t kMaxMessageBytes = 16U * 1024U * 1024U;

struct RpcError {
  int code = 0;
  std::string donkey_code;
  std::string message;
};

// One consistent view of a backend for a single request. `loaded` and
// `analysis` point into storage the snapshot keeps alive (`keep_alive` /
// `annotations_keep_alive`); formatting a reply from one snapshot can never
// mix two documents. `analysis` is null until `ensure_analysis` has run.
// `annotations_unavailable` says why there are no annotation rows (no
// project, image not in the project, no binary open); `annotations_error`
// is a hard failure reading them, which even optional reads must report.
struct Snapshot {
  bool has_image = false;
  const LoadedBinary* loaded = nullptr;
  const AnalysisResult* analysis = nullptr;
  std::shared_ptr<const RttiInfo> rtti;
  // Debug information the backend already read (the live session's document
  // carries it). `debug_info_resolved` false means the dispatch reads it
  // from the loaded bytes itself, as `donkey-cli serve` always has.
  std::shared_ptr<const DebugInfo> debug_info;
  bool debug_info_resolved = false;
  bool annotations_available = false;
  std::optional<RpcError> annotations_unavailable;
  std::optional<RpcError> annotations_error;
  std::vector<Annotation> annotations;
  std::vector<LocalName> local_names;
  std::uint64_t generation = 0;
  std::shared_ptr<const void> keep_alive;
  std::shared_ptr<const void> annotations_keep_alive;
};

// A render-thread action a script asked for, queued by the live backend and
// applied by the workspace at the top of a frame. Navigation and debugger
// commands are render-owned state (`UiState`), so a script thread never
// touches them directly. A launch request only ever raises the existing
// consent modal (`DebugLaunchConsent`); confirming it there is what launches.
struct PendingUiAction {
  enum class Kind : std::uint8_t {
    Navigate,
    Back,
    Forward,
    DebugLaunchConsent,
    DebugCommand,
  };
  Kind kind = Kind::Navigate;
  std::uint64_t address = 0;           ///< Navigate target / breakpoint / memory address
  std::string debug_command;           ///< DebugCommand: continue, step_into, ... (see rpc.cpp)
  std::uint64_t size = 0;              ///< DebugCommand read_memory byte count
  std::vector<std::string> arguments;  ///< DebugLaunchConsent: modal argument prefill
};

class PendingUiActions {
 public:
  void push(PendingUiAction action);
  [[nodiscard]] std::vector<PendingUiAction> drain();
  [[nodiscard]] std::size_t size() const;

 private:
  mutable std::mutex mutex_;
  std::deque<PendingUiAction> queue_;
};

class Backend {
 public:
  Backend() = default;
  virtual ~Backend() = default;

  Backend(const Backend&) = delete;
  Backend& operator=(const Backend&) = delete;

  /// The `hello` identifiers: protocol tool name and method list. Only the
  /// live backend lists `ui.*`/`debug.*`.
  [[nodiscard]] virtual std::string tool_name() const { return "donkey-cli"; }
  [[nodiscard]] virtual std::vector<std::string> methods() const = 0;

  /// Whether write methods may change the backend. The CLI backend needs a
  /// project and `--allow-write`; the live backend writes in-memory session
  /// edits, so it is always enabled and `writes_disabled_reason` is unused.
  [[nodiscard]] virtual bool writes_enabled() const = 0;
  [[nodiscard]] virtual std::string writes_disabled_reason() const { return "writes are disabled"; }
  [[nodiscard]] virtual bool has_project() const { return false; }

  /// Open `path`, replacing any open binary. The live backend returns once
  /// its session worker has published the document (or the token is
  /// cancelled, which also cancels that load).
  virtual std::optional<RpcError> open(std::string_view path, const CancellationToken& token) = 0;
  /// Make the analysis available through `snapshot()`: the CLI backend
  /// computes and caches it; the live backend waits for the session worker
  /// (running a deferred re-analysis first), polling `token`.
  virtual std::optional<RpcError> ensure_analysis(const CancellationToken& token) = 0;
  /// Drop any cached analysis and rebuild it from the current annotations.
  virtual std::optional<RpcError> reanalyze(const CancellationToken& token) = 0;
  [[nodiscard]] virtual Snapshot snapshot() const = 0;
  /// Whether `snapshot` is still the backend's current generation (no newer
  /// open, and no boundary edit, happened since it was taken). Checked
  /// before a slow result is published.
  [[nodiscard]] virtual bool is_current(const Snapshot& snapshot) const = 0;

  /// Store one annotation (empty text clears it). Boundary kinds invalidate
  /// the analysis inside the backend, as they do in each session.
  virtual std::optional<RpcError> store_annotation(AnnotationKind kind, std::uint64_t address,
                                                   const std::string& text) = 0;
  virtual std::optional<RpcError> set_local_name(std::uint64_t function_address,
                                                 const std::string& variable,
                                                 const std::string& name) = 0;

  /// The project type store (CLI backend). The live session holds no type
  /// store in memory -- types are saved with the project on an explicit
  /// save -- so the default backend refuses with `rpc.no_project`, as a
  /// server without `--project` does.
  virtual std::optional<RpcError> types_table(TypeTable& /*out*/) const {
    return RpcError{kNoProject, "rpc.no_project",
                    "types.list needs a project: start serve with --project <database>"};
  }
  virtual std::optional<RpcError> type_applications(std::vector<TypeApplication>& /*out*/) const {
    return RpcError{kNoProject, "rpc.no_project",
                    "type.applications needs a project: start serve with --project <database>"};
  }
  virtual std::optional<RpcError> set_type_application(TypeApplicationKind /*kind*/,
                                                       std::uint64_t /*address*/,
                                                       TypeId /*type_id*/) {
    return RpcError{kNoProject, "rpc.no_project",
                    "type.apply needs a project: start serve with --project <database>"};
  }

  /// The project's stored local types for the open binary (CLI backend).
  /// The live session keeps no type store in memory, so it refuses like the
  /// type-store methods above.
  virtual std::optional<RpcError> local_types(std::vector<LocalType>& /*out*/) const {
    return RpcError{kNoProject, "rpc.no_project",
                    "local_types.list needs a project: start serve with --project <database>"};
  }
  /// Set (or, with an empty `type`, clear) one local's stored type. On
  /// success `stored_type` is the template saved in the project.
  virtual std::optional<RpcError> set_local_type(std::uint64_t /*function_address*/,
                                                 const std::string& /*variable*/,
                                                 const std::string& /*type*/,
                                                 std::string& /*stored_type*/) {
    return RpcError{kNoProject, "rpc.no_project",
                    "local_type needs a project: start serve with --project <database>"};
  }

  /// Patches staged in this backend session, shared by both transports'
  /// `patch.*` methods. A backend resets them when its binary changes
  /// (`prepare_patches` runs before every patch method).
  [[nodiscard]] PatchManager& patches() noexcept { return patches_; }
  [[nodiscard]] std::optional<std::vector<std::uint8_t>>& patch_bytes() noexcept {
    return patch_bytes_;
  }
  void reset_patches() {
    patches_ = PatchManager{};
    patch_bytes_.reset();
  }
  virtual void prepare_patches() {}

  /// Live-only methods. The default backend has no render thread and no
  /// debuggee, so these are unknown methods -- exactly what `donkey-cli
  /// serve` has always answered for `ui.*`/`debug.*`.
  virtual std::optional<RpcError> ui_navigate(std::uint64_t /*address*/,
                                              const CancellationToken& /*token*/) {
    return method_not_found("ui.navigate");
  }
  virtual std::optional<RpcError> ui_back(const CancellationToken& /*token*/) {
    return method_not_found("ui.back");
  }
  virtual std::optional<RpcError> ui_forward(const CancellationToken& /*token*/) {
    return method_not_found("ui.forward");
  }
  /// Queue a launch-consent request. Never launches by itself.
  virtual std::optional<RpcError> debug_launch(std::vector<std::string> /*arguments*/) {
    return method_not_found("debug.launch");
  }
  /// Queue one enqueue-only debugger command (`continue`, `step_into`,
  /// `step_over`, `step_out`, `pause`, `terminate`, `detach`, `breakpoint`,
  /// `read_memory`); `address`/`size` serve the last two.
  virtual std::optional<RpcError> debug_command(std::string_view /*command*/,
                                                std::uint64_t /*address*/, std::uint64_t /*size*/) {
    return method_not_found("debug.status");
  }
  /// Whether this backend has a debugger at all (the live backend only).
  /// `debug.status` is `rpc.method_not_found` where it does not.
  [[nodiscard]] virtual bool has_debug() const { return false; }
  /// The debugger snapshot a `debug.status` read reports, when this backend
  /// has a controller. Nullopt means no controller exists yet.
  [[nodiscard]] virtual std::optional<debug::DebugSnapshot> debug_snapshot() const {
    return std::nullopt;
  }

  static RpcError method_not_found(std::string_view method) {
    return RpcError{kMethodNotFound, "rpc.method_not_found",
                    "unknown method \"" + std::string(method) + "\""};
  }

 private:
  PatchManager patches_;
  std::optional<std::vector<std::uint8_t>> patch_bytes_;
};

/// The methods `donkey-cli serve` advertises, in `hello` order (the G31-T1
/// set, plus `ir` from G31-T3). The live backend appends its own
/// `ui.*`/`debug.*` names to these.
[[nodiscard]] const std::vector<std::string>& cli_method_names();

/// One request line in, at most one response line out (nullopt for a
/// notification). A line over the message limit is the caller's to refuse
/// before this point, as the transports have always done.
[[nodiscard]] std::optional<std::string> handle_line(std::string_view line, Backend& backend,
                                                     const CancellationToken& token = {});

/// One parsed request in, at most one response out. Shared by the transports
/// and the batch runner.
[[nodiscard]] std::optional<std::string> handle_request(const JsonValue& request, Backend& backend,
                                                        const CancellationToken& token = {});

}  // namespace donkey::rpc
