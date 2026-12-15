// `donkey-cli serve`: JSON-RPC 2.0 over stdin and stdout (G11-T1; write
// coverage in G31-T1; shared dispatch in G31-T2). Framing is one request per
// line and one response per line. Requests are read one at a time, so a slow
// analysis delays the responses behind it but never corrupts them. The
// protocol, its methods and its error codes are in docs/RPC.md. The dispatch
// itself is `donkey_rpc` (src/rpc/rpc.cpp); this file is the CLI backend
// behind it plus the stdin/stdout transport and the batch runner.
//
// Write methods run only with a project and --allow-write; an unprivileged
// server refuses them and says why. Writes go through the project API (the
// same validation the desktop session persists through); a boundary write
// (code start, data range or function start) drops the cached analysis, and
// the next read re-analyses with options derived from the project's
// annotations, so a write is observable in the same session. Display-only
// writes (rename, comment, type.apply, ...) do not change those options and
// keep the cache. Re-analysis after a boundary write goes through
// `ServeAnalysisCache` (G16-T2), which retains the previous result and its
// producing options across the invalidation and re-analyses incrementally,
// falling back to the full analysis on any doubt.

#include "serve.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "commands.h"
#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/core/json.h"
#include "donkey/project/local_types.h"

namespace donkey::cli {
namespace {

constexpr int kExitOk = 0;
constexpr int kExitFailure = 1;

std::string too_large_line() {
  return "{\"jsonrpc\": \"2.0\", \"id\": null, \"error\": {\"code\": -32600, \"message\": "
         "\"a request is larger than the 16 MiB limit\", \"data\": {\"donkey_code\": "
         "\"rpc.too_large\"}}}";
}

enum class ReadStatus { Line, TooLarge, End };

// Reads one line from stdin without holding more than the message limit. A line over the limit
// is consumed to its end and reported, so the next request still parses.
ReadStatus read_line(std::string& line) {
  line.clear();
  bool too_large = false;
  bool any = false;
  int ch = 0;
  while ((ch = std::getc(stdin)) != EOF) {
    any = true;
    if (ch == '\n') {
      break;
    }
    if (too_large) {
      continue;
    }
    if (line.size() >= rpc::kMaxMessageBytes) {
      too_large = true;
      line.clear();
      continue;
    }
    line.push_back(static_cast<char>(ch));
  }
  if (too_large) {
    return ReadStatus::TooLarge;
  }
  if (ch == EOF && !any) {
    return ReadStatus::End;
  }
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
  return ReadStatus::Line;
}

void write_line(const std::string& text) {
  std::fwrite(text.data(), 1, text.size(), stdout);
  std::fputc('\n', stdout);
  std::fflush(stdout);
}

// One batch failure, as the per-file `error` object in the directory form's
// output: a stable `code` (an RPC `donkey_code`, or a `batch.*` code for a
// file the batch itself skipped) and a human message.
struct BatchError {
  std::string code;
  std::string message;
};

BatchError batch_error(const rpc::RpcError& error) {
  return BatchError{error.donkey_code, error.message};
}

std::string batch_error_json(const BatchError& error) {
  return "{\"code\": " + json_quote_utf8(error.code) +
         ", \"message\": " + json_quote_utf8(error.message) + "}";
}

// Reads one batch script file: a JSON array of requests, capped at the RPC
// message limit per script file, as single-file batch has always done. On
// failure `error` holds the diagnostic after the "donkey-cli batch: " prefix.
bool read_batch_script(const std::string& path, JsonValue& script, std::string& error) {
  std::FILE* file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    error = "cannot open " + path;
    return false;
  }
  std::string text;
  char buffer[65536];
  std::size_t count = 0;
  while ((count = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
    if (text.size() + count > rpc::kMaxMessageBytes) {
      std::fclose(file);
      error = path + " is larger than the 16 MiB limit";
      return false;
    }
    text.append(buffer, count);
  }
  std::fclose(file);

  JsonLimits limits;
  limits.max_bytes = rpc::kMaxMessageBytes;
  auto parsed = parse_json(text, limits);
  if (!parsed) {
    error = path + ": " + parsed.diagnostic().code + ": " + parsed.diagnostic().message;
    return false;
  }
  if (!parsed.value().is_array()) {
    error = path + " must hold a JSON array of requests";
    return false;
  }
  script = std::move(parsed.value());
  return true;
}

// Runs one script's requests in order through the shared dispatch, collecting
// the responses (notifications have none) and the first error response, if
// any. A request that errors does not stop the requests after it.
void run_batch_requests(const JsonValue& script, rpc::Backend& backend,
                        std::vector<std::string>& responses,
                        std::optional<BatchError>& first_error) {
  for (const JsonValue& request : script.items) {
    auto response = rpc::handle_request(request, backend);
    if (!response.has_value()) {
      continue;
    }
    if (!first_error.has_value()) {
      JsonLimits limits;
      limits.max_bytes = rpc::kMaxMessageBytes;
      if (auto parsed = parse_json(*response, limits); parsed) {
        if (const JsonValue* error = parsed.value().find("error");
            error != nullptr && error->is_object()) {
          BatchError batch{"rpc.error", ""};
          if (const JsonValue* data = error->find("data"); data != nullptr && data->is_object()) {
            if (const JsonValue* code = data->find("donkey_code");
                code != nullptr && code->is_string() && !code->text.empty()) {
              batch.code = code->text;
            }
          }
          if (const JsonValue* message = error->find("message");
              message != nullptr && message->is_string()) {
            batch.message = message->text;
          }
          first_error = std::move(batch);
        }
      }
    }
    responses.push_back(std::move(*response));
  }
}

// Directory batch bounds: at most this many candidate files per run, and no
// file larger than the loader's default limit (`LoadOptions.max_file_bytes`,
// 2 GiB) is opened. Both are reported, never silently worked around.
constexpr std::size_t kMaxBatchFiles = 10000;
constexpr std::uint64_t kMaxBatchFileBytes = 1ULL << 31;

struct BatchFile {
  std::filesystem::path path;
  bool regular = false;
  bool size_known = false;
  std::uint64_t size = 0;
  std::string stat_error;
};

std::string normalized_batch_path(const std::filesystem::path& path) {
  std::error_code ec;
  auto absolute = std::filesystem::absolute(path, ec);
  if (ec) {
    absolute = path;
  }
  auto normalized = std::filesystem::weakly_canonical(absolute, ec);
  if (ec) {
    normalized = absolute.lexically_normal();
  }
  return normalized.generic_string();
}

// Collects the batch's candidate files under `directory`, recursively and in
// sorted path order (deterministic output). Directory symlinks are not
// followed; other non-regular entries are collected so the caller can record
// a per-file diagnostic for them. `excluded` holds normalized paths (the
// before/after scripts) that must never be analysed as inputs.
bool gather_batch_files(const std::filesystem::path& directory,
                        const std::vector<std::string>& excluded, std::vector<BatchFile>& files,
                        std::string& error) {
  std::error_code ec;
  std::filesystem::recursive_directory_iterator it(
      directory, std::filesystem::directory_options::skip_permission_denied, ec);
  if (ec) {
    error = "cannot read directory " + directory.generic_string() + ": " + ec.message();
    return false;
  }
  const std::filesystem::recursive_directory_iterator end;
  while (it != end) {
    const std::filesystem::directory_entry entry = *it;
    std::error_code link_ec;
    const auto link_status = entry.symlink_status(link_ec);
    std::error_code dir_ec;
    const bool follows_to_directory =
        link_status.type() == std::filesystem::file_type::symlink && entry.is_directory(dir_ec);
    const bool is_directory =
        link_status.type() == std::filesystem::file_type::directory || follows_to_directory;
    if (!is_directory) {
      const std::string key = normalized_batch_path(entry.path());
      const bool is_excluded = std::find(excluded.begin(), excluded.end(), key) != excluded.end();
      if (!is_excluded) {
        if (files.size() >= kMaxBatchFiles) {
          error = directory.generic_string() + " holds more than " +
                  std::to_string(kMaxBatchFiles) + " files";
          return false;
        }
        BatchFile file;
        file.path = entry.path();
        if (link_ec) {
          file.stat_error = link_ec.message();
        }
        std::error_code type_ec;
        file.regular = entry.is_regular_file(type_ec);
        if (type_ec && file.stat_error.empty()) {
          file.stat_error = type_ec.message();
        }
        if (file.regular) {
          std::error_code size_ec;
          file.size = entry.file_size(size_ec);
          if (!size_ec) {
            file.size_known = true;
          } else if (file.stat_error.empty()) {
            file.stat_error = size_ec.message();
          }
        }
        files.push_back(std::move(file));
      }
    }
    it.increment(ec);
    if (ec) {
      error = "cannot read directory " + directory.generic_string() + ": " + ec.message();
      return false;
    }
  }
  std::sort(files.begin(), files.end(), [](const BatchFile& left, const BatchFile& right) {
    return left.path.generic_string() < right.path.generic_string();
  });
  return true;
}

std::string batch_file_json(const std::filesystem::path& path, const std::string& sha256,
                            const std::vector<std::string>& before,
                            const std::vector<std::string>& after,
                            const std::optional<BatchError>& error) {
  auto join_responses = [](const std::vector<std::string>& responses) {
    std::string joined;
    bool first = true;
    for (const std::string& response : responses) {
      joined += first ? "" : ", ";
      joined += response;
      first = false;
    }
    return joined;
  };
  return "{\"path\": " + json_quote_utf8(path.generic_string()) +
         ", \"sha256\": " + json_quote_utf8(sha256) + ", \"before\": [" + join_responses(before) +
         "], \"after\": [" + join_responses(after) +
         "], \"error\": " + (error.has_value() ? batch_error_json(*error) : std::string("null")) +
         "}";
}

// One directory-batch file: a fresh session, `open` the file, run the before
// script, force the analysis, then run the after script. The first failure
// (a skipped file, a failed open, a script error response, a failed analysis)
// is the file's `error`; the file is then done and the batch moves on.
std::string run_batch_file(const BatchFile& file, const JsonValue& before_script,
                           const JsonValue& after_script, const std::string& project_path,
                           bool allow_write, bool& file_error) {
  std::string sha256;
  std::vector<std::string> before;
  std::vector<std::string> after;
  std::optional<BatchError> error;
  auto record = [&error](BatchError failure) {
    if (!error.has_value()) {
      error = std::move(failure);
    }
  };

  if (!file.regular) {
    std::string message = "not a regular file; skipped: " + file.path.generic_string();
    if (!file.stat_error.empty()) {
      message += ": " + file.stat_error;
    }
    record(BatchError{"batch.not_regular_file", std::move(message)});
  } else if (!file.size_known) {
    record(BatchError{
        "batch.stat_failed",
        "cannot stat file; skipped: " + file.path.generic_string() + ": " + file.stat_error});
  } else if (file.size > kMaxBatchFileBytes) {
    record(BatchError{"batch.file_too_large", file.path.generic_string() + " is " +
                                                  std::to_string(file.size) + " bytes, over the " +
                                                  std::to_string(kMaxBatchFileBytes) +
                                                  " byte loader limit; skipped"});
  } else {
    std::string project_error;
    auto backend = make_cli_backend(project_path, allow_write, project_error);
    if (!backend) {
      record(BatchError{"batch.project_failed", std::move(project_error)});
    } else if (auto open_error = backend->open(file.path.string(), CancellationToken{})) {
      record(batch_error(*open_error));
    } else {
      if (const rpc::Snapshot snapshot = backend->snapshot(); snapshot.loaded != nullptr) {
        sha256 = snapshot.loaded->image.sha256;
      }
      std::optional<BatchError> script_error;
      run_batch_requests(before_script, *backend, before, script_error);
      if (script_error.has_value()) {
        record(*script_error);
      }
      if (auto analysis_error = backend->ensure_analysis(CancellationToken{})) {
        record(batch_error(*analysis_error));
      } else {
        std::optional<BatchError> after_error;
        run_batch_requests(after_script, *backend, after, after_error);
        if (after_error.has_value()) {
          record(*after_error);
        }
      }
    }
  }

  file_error = error.has_value();
  return batch_file_json(file.path, sha256, before, after, error);
}

}  // namespace

CliBackend::CliBackend(std::string project_path, bool allow_write)
    : project_path_(std::move(project_path)), allow_write_(allow_write) {
  if (!project_path_.empty()) {
    auto project = Project::open(project_path_);
    if (!project) {
      open_error_ = project.diagnostic().message;
    } else {
      project_.emplace(std::move(project.value()));
    }
  }
}

std::string CliBackend::writes_disabled_reason() const {
  return !project_.has_value() ? "no project: start serve with --project <database> --allow-write"
                               : "--allow-write was not given";
}

// The project image that holds the open binary, matched by SHA-256. The
// project must have saved this binary (`donkey-cli project save`) before its
// annotations can be read or changed.
std::optional<rpc::RpcError> CliBackend::project_image_id(std::int64_t& image_id) const {
  if (!project_.has_value()) {
    return rpc::RpcError{rpc::kNoProject, "rpc.no_project",
                         "this method needs a project: start serve with --project <database>"};
  }
  if (!open_) {
    return rpc::RpcError{rpc::kNoImage, "rpc.no_image", "no binary is open; call open first"};
  }
  auto images = project_->images();
  if (!images) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         images.diagnostic().code + ": " + images.diagnostic().message};
  }
  for (const ProjectImage& image : images.value()) {
    if (image.sha256 == loaded_.image.sha256) {
      image_id = image.id;
      return std::nullopt;
    }
  }
  return rpc::RpcError{rpc::kImageNotInProject, "rpc.image_not_in_project",
                       "the open binary is not in the project; save it with donkey-cli project "
                       "save"};
}

// Analysis options with the project's boundary annotations applied: the same
// construction as the desktop session's `analysis_options_for` (code starts;
// data ranges parsed by `parse_data_extent`, capped by the project; function
// starts the user defined or removed), over the server's default options.
// Without a project image of the open binary the defaults stand.
std::optional<rpc::RpcError> CliBackend::analysis_options_for(AnalysisOptions& options) const {
  options = AnalysisOptions{};
  if (!project_.has_value() || !open_) {
    return std::nullopt;
  }
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    if (error->code == rpc::kNoProject || error->code == rpc::kImageNotInProject) {
      return std::nullopt;
    }
    return error;
  }
  auto rows = project_->annotations(image_id);
  if (!rows) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         rows.diagnostic().code + ": " + rows.diagnostic().message};
  }
  for (const Annotation& row : rows.value()) {
    if (row.kind == AnnotationKind::CodeStart && row.text == "code") {
      options.user_code_starts.push_back(row.address);
    } else if (row.kind == AnnotationKind::DataRange) {
      std::uint64_t element_size = 0;
      std::uint64_t count = 0;
      StringEncoding encoding = StringEncoding::None;
      if (parse_data_extent(row.text, element_size, count, encoding)) {
        options.user_data_ranges.push_back(UserDataRange{row.address, element_size, count});
      }
    } else if (row.kind == AnnotationKind::FunctionStart) {
      if (row.text == "define") {
        options.user_function_starts.push_back(row.address);
      } else if (row.text == "remove") {
        options.removed_function_starts.push_back(row.address);
      }
    }
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::open(std::string_view path,
                                              const CancellationToken& token) {
  LoadOptions options;
  options.cancellation_token = token;
  auto loaded = load_binary(std::string(path), options);
  if (!loaded) {
    return rpc::RpcError{rpc::kOpenFailed, "rpc.open_failed",
                         loaded.diagnostic().code + ": " + loaded.diagnostic().message};
  }
  loaded_ = std::move(loaded.value());
  // A new binary: neither the cached result nor the previous pair carries over.
  analysis_cache_.reset();
  rtti_.reset();
  if (auto rtti = read_rtti(loaded_.image, loaded_.data); rtti.has_value()) {
    rtti_ = std::make_shared<const RttiInfo>(std::move(rtti.value()));
  }
  reset_patches();
  open_ = true;
  ++generation_;
  return std::nullopt;
}

// Runs the analysis once per opened binary and keeps it for the following
// requests. A boundary write invalidates the cache (keeping the previous
// result and its options, G16-T2), so the next read lands here and re-analyses
// with the project's edits: incrementally from the retained previous result
// when `analyze_incremental` allows it, in full on any doubt.
std::optional<rpc::RpcError> CliBackend::ensure_analysis(const CancellationToken& token) {
  if (analysis_cache_.current()) {
    return std::nullopt;
  }
  AnalysisOptions options;
  if (auto error = analysis_options_for(options)) {
    return error;
  }
  options.cancellation_token = token;
  if (auto diagnostic =
          analysis_cache_.ensure(loaded_.image, loaded_.data.span(), options)) {
    return rpc::RpcError{rpc::kAnalysisFailed, "rpc.analysis_failed",
                         diagnostic->code + ": " + diagnostic->message};
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::reanalyze(const CancellationToken& token) {
  analysis_cache_.reset();
  ++generation_;
  return ensure_analysis(token);
}

rpc::Snapshot CliBackend::snapshot() const {
  rpc::Snapshot snapshot;
  snapshot.has_image = open_;
  if (open_) {
    snapshot.loaded = &loaded_;
    if (analysis_cache_.result.has_value()) {
      snapshot.analysis = &*analysis_cache_.result;
    }
  }
  snapshot.rtti = rtti_;
  snapshot.debug_info_resolved = false;
  snapshot.generation = generation_;

  // The open binary's project annotations, when a project holds it.
  // Unavailable (no project, or the binary was never saved in it) is not an
  // error: read methods then answer from the binary alone. A failed project
  // read is an error every method reports.
  if (!project_.has_value()) {
    snapshot.annotations_unavailable =
        rpc::RpcError{rpc::kNoProject, "rpc.no_project",
                      "this method needs a project: start serve with --project <database>"};
    return snapshot;
  }
  if (!open_) {
    snapshot.annotations_unavailable =
        rpc::RpcError{rpc::kNoImage, "rpc.no_image", "no binary is open; call open first"};
    return snapshot;
  }
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    if (error->code == rpc::kImageNotInProject) {
      snapshot.annotations_unavailable = *error;
    } else {
      snapshot.annotations_error = *error;
    }
    return snapshot;
  }
  auto rows = project_->annotations(image_id);
  if (!rows) {
    snapshot.annotations_error =
        rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                      rows.diagnostic().code + ": " + rows.diagnostic().message};
    return snapshot;
  }
  auto names = project_->local_names(image_id);
  if (!names) {
    snapshot.annotations_error =
        rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                      names.diagnostic().code + ": " + names.diagnostic().message};
    return snapshot;
  }
  snapshot.annotations_available = true;
  snapshot.annotations = std::move(rows.value());
  snapshot.local_names = std::move(names.value());
  return snapshot;
}

// Stores one annotation through the project API (empty text clears it). A
// boundary edit (function start, code start or data range) changes the
// analysis options, so the cached result is invalidated here, the same rule
// as the desktop session's `after_annotation_change`; the next read
// re-analyses with the project's annotations applied, incrementally from the
// retained previous result when that is sound (G16-T2). Every other kind is
// display-only, does not change the options, and keeps the cache.
std::optional<rpc::RpcError> CliBackend::store_annotation(AnnotationKind kind,
                                                          std::uint64_t address,
                                                          const std::string& text) {
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    return error;
  }
  auto written = project_->set_annotation(image_id, kind, address, text);
  if (!written) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         written.diagnostic().code + ": " + written.diagnostic().message};
  }
  if (kind == AnnotationKind::FunctionStart || kind == AnnotationKind::CodeStart ||
      kind == AnnotationKind::DataRange) {
    analysis_cache_.invalidate();
    ++generation_;
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::set_local_name(std::uint64_t function_address,
                                                        const std::string& variable,
                                                        const std::string& name) {
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    return error;
  }
  auto written = project_->set_local_name(image_id, function_address, variable, name);
  if (!written) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         written.diagnostic().code + ": " + written.diagnostic().message};
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::types_table(TypeTable& out) const {
  if (!project_.has_value()) {
    return rpc::RpcError{rpc::kNoProject, "rpc.no_project",
                         "types.list needs a project: start serve with --project <database>"};
  }
  auto table = project_->types();
  if (!table) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         table.diagnostic().code + ": " + table.diagnostic().message};
  }
  out = std::move(table.value());
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::type_applications(
    std::vector<TypeApplication>& out) const {
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    return error;
  }
  auto applications = project_->type_applications(image_id);
  if (!applications) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         applications.diagnostic().code + ": " + applications.diagnostic().message};
  }
  out = std::move(applications.value());
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::set_type_application(TypeApplicationKind kind,
                                                              std::uint64_t address,
                                                              TypeId type_id) {
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    return error;
  }
  auto applied = project_->set_type_application(image_id, kind, address, type_id);
  if (!applied) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         applied.diagnostic().code + ": " + applied.diagnostic().message};
  }
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::local_types(std::vector<LocalType>& out) const {
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    return error;
  }
  auto rows = project_->local_types(image_id);
  if (!rows) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         rows.diagnostic().code + ": " + rows.diagnostic().message};
  }
  out = std::move(rows.value());
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::set_local_type(std::uint64_t function_address,
                                                        const std::string& variable,
                                                        const std::string& type,
                                                        std::string& stored_type) {
  std::int64_t image_id = 0;
  if (auto error = project_image_id(image_id)) {
    return error;
  }
  stored_type.clear();
  if (!type.empty()) {
    auto images = project_->images();
    if (!images) {
      return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                           images.diagnostic().code + ": " + images.diagnostic().message};
    }
    const CDeclarationOptions parse_options = cdecl_options_for_images(images.value());
    auto saved = project_->update_types([&](const TypeTable& known) -> Result<TypeTable> {
      auto resolved = resolve_local_type(type, known, parse_options);
      if (!resolved) {
        return resolved.diagnostic();
      }
      stored_type = resolved.value().declaration_template;
      TypeTable table = known;
      for (const TypeDefinition& definition : resolved.value().added) {
        table.put(definition);
      }
      auto valid = table.validate();
      if (!valid) {
        return valid.diagnostic();
      }
      return table;
    });
    if (!saved) {
      return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                           saved.diagnostic().code + ": " + saved.diagnostic().message};
    }
  }
  auto written = project_->set_local_type(image_id, function_address, variable, stored_type);
  if (!written) {
    return rpc::RpcError{rpc::kProjectFailed, "rpc.project_failed",
                         written.diagnostic().code + ": " + written.diagnostic().message};
  }
  return std::nullopt;
}

std::unique_ptr<rpc::Backend> make_cli_backend(std::string project_path, bool allow_write,
                                               std::string& error) {
  auto backend = std::make_unique<CliBackend>(std::move(project_path), allow_write);
  if (!backend->open_error().empty()) {
    error = backend->open_error();
    return nullptr;
  }
  return backend;
}

int command_serve(const std::vector<std::string_view>& arguments) {
  std::string project_path;
  bool allow_write = false;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    if (argument == "--project") {
      if (i + 1 >= arguments.size()) {
        std::fprintf(stderr, "donkey-cli serve: --project needs a database path\n");
        return 2;
      }
      project_path = std::string(arguments[++i]);
    } else if (argument == "--allow-write") {
      allow_write = true;
    } else {
      std::fprintf(stderr,
                   "donkey-cli serve: unknown argument %s; requests are read from stdin, and "
                   "the options are --project <database> and --allow-write\n",
                   std::string(argument).c_str());
      return 2;
    }
  }
  if (allow_write && project_path.empty()) {
    std::fprintf(stderr, "donkey-cli serve: --allow-write needs --project <database>\n");
    return 2;
  }
  std::string error;
  auto backend = make_cli_backend(project_path, allow_write, error);
  if (!backend) {
    std::fprintf(stderr, "donkey-cli serve: cannot open project %s: %s\n", project_path.c_str(),
                 error.c_str());
    return kExitFailure;
  }
  std::string line;
  while (true) {
    const ReadStatus status = read_line(line);
    if (status == ReadStatus::End) {
      break;
    }
    if (status == ReadStatus::TooLarge) {
      write_line(too_large_line());
      continue;
    }
    if (line.empty()) {
      continue;
    }
    if (auto response = rpc::handle_line(line, *backend)) {
      write_line(*response);
    }
  }
  return kExitOk;
}

int command_batch(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    std::fprintf(stderr,
                 "donkey-cli batch: expected a script file or a directory: donkey-cli batch "
                 "<script.json> [--project <db>] [--allow-write], or donkey-cli batch "
                 "<directory> --before <requests.json> --after <requests.json> "
                 "[--project <db>] [--allow-write]\n");
    return 2;
  }
  const std::string target(arguments[0]);
  std::string before_path;
  std::string after_path;
  std::string project_path;
  bool has_before = false;
  bool has_after = false;
  bool allow_write = false;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    auto take_value = [&arguments, &i](const char* flag, std::string& value) {
      if (i + 1 >= arguments.size()) {
        std::fprintf(stderr, "donkey-cli batch: %s needs a path\n", flag);
        return false;
      }
      value = std::string(arguments[++i]);
      return true;
    };
    if (argument == "--before") {
      if (!take_value("--before", before_path)) {
        return 2;
      }
      has_before = true;
    } else if (argument == "--after") {
      if (!take_value("--after", after_path)) {
        return 2;
      }
      has_after = true;
    } else if (argument == "--project") {
      if (!take_value("--project", project_path)) {
        return 2;
      }
    } else if (argument == "--allow-write") {
      allow_write = true;
    } else {
      std::fprintf(stderr,
                   "donkey-cli batch: unknown argument %s; the options are --before "
                   "<requests.json>, --after <requests.json>, --project <database> and "
                   "--allow-write\n",
                   std::string(argument).c_str());
      return 2;
    }
  }
  if (allow_write && project_path.empty()) {
    std::fprintf(stderr, "donkey-cli batch: --allow-write needs --project <database>\n");
    return 2;
  }

  if (has_before || has_after) {
    // Directory form (G31-T4): both scripts are required. Per file, in sorted
    // path order: a fresh session opens the file, runs the before script,
    // forces the analysis, then runs the after script. One JSON array of
    // per-file objects goes to stdout; a file that fails is recorded and the
    // run continues. Exit 0 only if every file ran clean, 1 if any errored.
    if (!has_before || !has_after) {
      std::fprintf(stderr,
                   "donkey-cli batch: a directory batch needs both --before <requests.json> "
                   "and --after <requests.json>\n");
      return 2;
    }
    std::error_code ec;
    if (!std::filesystem::is_directory(target, ec)) {
      std::fprintf(stderr, "donkey-cli batch: %s is not a directory\n", target.c_str());
      return kExitFailure;
    }
    JsonValue before_script;
    JsonValue after_script;
    std::string script_error;
    if (!read_batch_script(before_path, before_script, script_error) ||
        !read_batch_script(after_path, after_script, script_error)) {
      std::fprintf(stderr, "donkey-cli batch: %s\n", script_error.c_str());
      return kExitFailure;
    }
    if (!project_path.empty()) {
      std::string project_error;
      auto probe = make_cli_backend(project_path, allow_write, project_error);
      if (!probe) {
        std::fprintf(stderr, "donkey-cli batch: cannot open project %s: %s\n", project_path.c_str(),
                     project_error.c_str());
        return kExitFailure;
      }
    }
    const std::vector<std::string> excluded{normalized_batch_path(before_path),
                                            normalized_batch_path(after_path)};
    std::vector<BatchFile> files;
    std::string gather_error;
    if (!gather_batch_files(target, excluded, files, gather_error)) {
      std::fprintf(stderr, "donkey-cli batch: %s\n", gather_error.c_str());
      return kExitFailure;
    }

    std::fwrite("[", 1, 1, stdout);
    bool first = true;
    bool any_error = false;
    for (const BatchFile& file : files) {
      bool file_error = false;
      const std::string entry =
          run_batch_file(file, before_script, after_script, project_path, allow_write, file_error);
      const char* separator = first ? "\n  " : ",\n  ";
      std::fwrite(separator, 1, std::strlen(separator), stdout);
      std::fwrite(entry.data(), 1, entry.size(), stdout);
      first = false;
      any_error = any_error || file_error;
    }
    const char* closing = first ? "]\n" : "\n]\n";
    std::fwrite(closing, 1, std::strlen(closing), stdout);
    std::fflush(stdout);
    return any_error ? kExitFailure : kExitOk;
  }

  // Single-file form, as before: one session for the whole script, so an
  // `open` early in it serves the requests after it. The responses are printed
  // as one JSON array, in request order; notifications have none. Exit is 0
  // when the script was read and run, even if some requests failed.
  JsonValue script;
  std::string script_error;
  if (!read_batch_script(target, script, script_error)) {
    std::fprintf(stderr, "donkey-cli batch: %s\n", script_error.c_str());
    return kExitFailure;
  }
  std::string project_error;
  auto session = make_cli_backend(project_path, allow_write, project_error);
  if (!session) {
    std::fprintf(stderr, "donkey-cli batch: cannot open project %s: %s\n", project_path.c_str(),
                 project_error.c_str());
    return kExitFailure;
  }
  std::vector<std::string> responses;
  std::optional<BatchError> ignored_error;
  run_batch_requests(script, *session, responses, ignored_error);
  std::string out = "[";
  bool first = true;
  for (const std::string& response : responses) {
    out += first ? "\n  " : ",\n  ";
    out += response;
    first = false;
  }
  out += first ? "]\n" : "\n]\n";
  std::fwrite(out.data(), 1, out.size(), stdout);
  std::fflush(stdout);
  return kExitOk;
}

std::string serve_text(std::string_view input) {
  CliBackend session("", false);
  std::string output;
  std::size_t begin = 0;
  while (true) {
    std::size_t end = input.find('\n', begin);
    if (end == std::string_view::npos) {
      end = input.size();
    }
    std::string_view line = input.substr(begin, end - begin);
    if (!line.empty() && line.back() == '\r') {
      line.remove_suffix(1);
    }
    if (line.size() > rpc::kMaxMessageBytes) {
      output += too_large_line();
      output += '\n';
    } else if (!line.empty()) {
      if (auto response = rpc::handle_line(line, session)) {
        output += *response;
        output += '\n';
      }
    }
    if (end == input.size()) {
      break;
    }
    begin = end + 1;
  }
  return output;
}

}  // namespace donkey::cli
