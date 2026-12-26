#pragma once

// The live-session backend behind the desktop app's script runner
// (G31-T2): `donkey::rpc`'s dispatch over a `ui::Session`. Reads take the
// session's immutable document/annotation snapshots; writes go through the
// session's own edit operations, so a scripted rename is an undoable,
// dirty-until-save annotation exactly like one typed in the UI -- never a
// second SQLite writer. Navigation and debugger requests are queued as
// pending render-thread actions; a launch request only ever raises the
// debugger's consent modal.

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "donkey/debug/controller.h"
#include "donkey/rpc/rpc.h"
#include "session.h"

namespace donkey::ui {

class LiveRpcBackend final : public rpc::Backend {
 public:
  /// `pending` receives the queued navigation/debugger actions the
  /// workspace drains each frame; when null, the backend creates its own
  /// (reachable through `pending_actions()`). `debug_provider` returns the
  /// workspace's debug controller when one exists, without creating one.
  explicit LiveRpcBackend(
      Session& session, std::shared_ptr<rpc::PendingUiActions> pending = nullptr,
      std::function<std::shared_ptr<debug::DebugController>()> debug_provider = {});

  [[nodiscard]] std::string tool_name() const override { return "donkey"; }
  [[nodiscard]] std::vector<std::string> methods() const override;
  /// Live writes are in-memory session edits: always enabled.
  [[nodiscard]] bool writes_enabled() const override { return true; }
  [[nodiscard]] bool has_project() const override { return session_.has_project(); }

  std::optional<rpc::RpcError> open(std::string_view path, const CancellationToken& token) override;
  std::optional<rpc::RpcError> ensure_analysis(const CancellationToken& token) override;
  std::optional<rpc::RpcError> reanalyze(const CancellationToken& token) override;
  [[nodiscard]] rpc::Snapshot snapshot() const override;
  [[nodiscard]] bool is_current(const rpc::Snapshot& snapshot) const override;

  std::optional<rpc::RpcError> store_annotation(AnnotationKind kind, std::uint64_t address,
                                                const std::string& text) override;
  std::optional<rpc::RpcError> set_local_name(std::uint64_t function_address,
                                              const std::string& variable,
                                              const std::string& name) override;

  // Reads the open project's immutable type-store and type-application
  // snapshots (`Document::types` / `Document::type_applications`); plain
  // binaries without a project type store refuse with `rpc.no_project`.
  // `set_type_application` remains refused live (read-only snapshot), while
  // `local_types.list` and `local_type` go through `Session`'s undoable edits.
  std::optional<rpc::RpcError> types_table(TypeTable& out) const override;
  std::optional<rpc::RpcError> type_applications(std::vector<TypeApplication>& out) const override;
  std::optional<rpc::RpcError> set_type_application(TypeApplicationKind kind, std::uint64_t address,
                                                    TypeId type_id) override;
  std::optional<rpc::RpcError> local_types(std::vector<LocalType>& out) const override;
  std::optional<rpc::RpcError> set_local_type(std::uint64_t function_address,
                                              const std::string& variable, const std::string& type,
                                              std::string& stored_type) override;

  void prepare_patches() override;

  std::optional<rpc::RpcError> ui_navigate(std::uint64_t address,
                                           const CancellationToken& token) override;
  std::optional<rpc::RpcError> ui_back(const CancellationToken& token) override;
  std::optional<rpc::RpcError> ui_forward(const CancellationToken& token) override;
  std::optional<rpc::RpcError> debug_launch(std::vector<std::string> arguments) override;
  std::optional<rpc::RpcError> debug_command(std::string_view command, std::uint64_t address,
                                             std::uint64_t size) override;
  [[nodiscard]] bool has_debug() const override { return true; }
  [[nodiscard]] std::optional<debug::DebugSnapshot> debug_snapshot() const override;

  [[nodiscard]] const std::shared_ptr<rpc::PendingUiActions>& pending_actions() const {
    return pending_;
  }

 private:
  static rpc::RpcError no_image();
  static rpc::RpcError no_type_store(std::string_view method);
  static rpc::RpcError cancelled(std::string_view what);

  Session& session_;
  std::shared_ptr<rpc::PendingUiActions> pending_;
  std::function<std::shared_ptr<debug::DebugController>()> debug_provider_;
  std::string patch_sha_;
};

}  // namespace donkey::ui
