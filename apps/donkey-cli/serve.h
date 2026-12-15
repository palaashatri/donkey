#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis_cache.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/project/project.h"
#include "donkey/rpc/rpc.h"

namespace donkey::cli {

// The serve session's analysis cache is the library's IncrementalAnalysisCache (G16-T2):
// a boundary write invalidates the current result but keeps it as the incremental baseline,
// so the next read re-analyses with `analyze_incremental` and falls back to a full analysis
// on any doubt.
using ServeAnalysisCache = IncrementalAnalysisCache;

/// The `donkey-cli serve` backend over G31-T2's shared dispatch: one loaded
/// binary, a cached analysis rebuilt from the project's annotations after a
/// boundary write, and the project that reads require and writes (with
/// `--allow-write`) change. This is the session `serve.cpp` always held,
/// now behind `donkey::rpc::Backend` so the desktop runner shares the code.
class CliBackend final : public rpc::Backend {
 public:
  CliBackend(std::string project_path, bool allow_write);

  [[nodiscard]] std::vector<std::string> methods() const override {
    return rpc::cli_method_names();
  }
  [[nodiscard]] bool writes_enabled() const override {
    return allow_write_ && project_.has_value();
  }
  [[nodiscard]] std::string writes_disabled_reason() const override;
  [[nodiscard]] bool has_project() const override { return project_.has_value(); }
  /// Non-empty when `project_path` could not be opened at construction.
  [[nodiscard]] const std::string& open_error() const { return open_error_; }

  std::optional<rpc::RpcError> open(std::string_view path, const CancellationToken& token) override;
  std::optional<rpc::RpcError> ensure_analysis(const CancellationToken& token) override;
  std::optional<rpc::RpcError> reanalyze(const CancellationToken& token) override;
  [[nodiscard]] rpc::Snapshot snapshot() const override;
  [[nodiscard]] bool is_current(const rpc::Snapshot& snapshot) const override {
    return snapshot.generation == generation_;
  }

  std::optional<rpc::RpcError> store_annotation(AnnotationKind kind, std::uint64_t address,
                                                const std::string& text) override;
  std::optional<rpc::RpcError> set_local_name(std::uint64_t function_address,
                                              const std::string& variable,
                                              const std::string& name) override;
  std::optional<rpc::RpcError> types_table(TypeTable& out) const override;
  std::optional<rpc::RpcError> type_applications(std::vector<TypeApplication>& out) const override;
  std::optional<rpc::RpcError> set_type_application(TypeApplicationKind kind, std::uint64_t address,
                                                    TypeId type_id) override;
  std::optional<rpc::RpcError> local_types(std::vector<LocalType>& out) const override;
  std::optional<rpc::RpcError> set_local_type(std::uint64_t function_address,
                                              const std::string& variable, const std::string& type,
                                              std::string& stored_type) override;

 private:
  [[nodiscard]] std::optional<rpc::RpcError> project_image_id(std::int64_t& image_id) const;
  std::optional<rpc::RpcError> analysis_options_for(AnalysisOptions& options) const;

  bool open_ = false;
  LoadedBinary loaded_;
  // The cached analysis and the options that produced it, plus the previous pair retained
  // across a boundary-write invalidation for incremental re-analysis (G16-T2).
  ServeAnalysisCache analysis_cache_;
  std::shared_ptr<const RttiInfo> rtti_;
  std::string project_path_;
  std::optional<Project> project_;
  std::string open_error_;
  bool allow_write_ = false;
  std::uint64_t generation_ = 0;
};

/// A CLI backend for `project_path` (empty: no project) and `allow_write`.
/// Returns null when the project cannot be opened, with `error` set to the
/// project's diagnostic message.
[[nodiscard]] std::unique_ptr<rpc::Backend> make_cli_backend(std::string project_path,
                                                             bool allow_write, std::string& error);

// Runs newline-separated JSON-RPC requests through a fresh session with no project, and returns
// the response lines, each followed by a newline. This is the request handling of
// `donkey-cli serve` without stdin, for fuzz/fuzz_rpc.cpp.
std::string serve_text(std::string_view input);

}  // namespace donkey::cli
