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
// annotations, so a write is observable in the same session.

#include "serve.h"

#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "commands.h"
#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/core/json.h"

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
  analysis_.reset();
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
// requests. A boundary write drops the cache, so the next read lands here
// and re-analyses with the project's edits.
std::optional<rpc::RpcError> CliBackend::ensure_analysis(const CancellationToken& token) {
  if (analysis_.has_value()) {
    return std::nullopt;
  }
  AnalysisOptions options;
  if (auto error = analysis_options_for(options)) {
    return error;
  }
  options.cancellation_token = token;
  auto result = analyze(loaded_.image, loaded_.data, options);
  if (!result) {
    return rpc::RpcError{rpc::kAnalysisFailed, "rpc.analysis_failed",
                         result.diagnostic().code + ": " + result.diagnostic().message};
  }
  analysis_ = std::move(result.value());
  return std::nullopt;
}

std::optional<rpc::RpcError> CliBackend::reanalyze(const CancellationToken& token) {
  analysis_.reset();
  ++generation_;
  return ensure_analysis(token);
}

rpc::Snapshot CliBackend::snapshot() const {
  rpc::Snapshot snapshot;
  snapshot.has_image = open_;
  if (open_) {
    snapshot.loaded = &loaded_;
    if (analysis_.has_value()) {
      snapshot.analysis = &*analysis_;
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
// analysis, so the cached one is dropped here, the same rule as the desktop
// session's `after_annotation_change`; the next read re-analyses with the
// project's annotations applied. Every other kind is display-only.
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
    analysis_.reset();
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
  if (arguments.size() != 1) {
    std::fprintf(stderr,
                 "donkey-cli batch: expected one script file: donkey-cli batch <script.json>\n");
    return 2;
  }
  const std::string path(arguments[0]);
  std::FILE* file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    std::fprintf(stderr, "donkey-cli batch: cannot open %s\n", path.c_str());
    return kExitFailure;
  }
  std::string text;
  char buffer[65536];
  std::size_t count = 0;
  while ((count = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
    if (text.size() + count > rpc::kMaxMessageBytes) {
      std::fclose(file);
      std::fprintf(stderr, "donkey-cli batch: %s is larger than the 16 MiB limit\n", path.c_str());
      return kExitFailure;
    }
    text.append(buffer, count);
  }
  std::fclose(file);

  JsonLimits limits;
  limits.max_bytes = rpc::kMaxMessageBytes;
  auto parsed = parse_json(text, limits);
  if (!parsed) {
    std::fprintf(stderr, "donkey-cli batch: %s: %s: %s\n", path.c_str(),
                 parsed.diagnostic().code.c_str(), parsed.diagnostic().message.c_str());
    return kExitFailure;
  }
  if (!parsed.value().is_array()) {
    std::fprintf(stderr, "donkey-cli batch: %s must hold a JSON array of requests\n", path.c_str());
    return kExitFailure;
  }

  // One session for the whole script, so an `open` early in it serves the requests after it. The
  // responses are printed as one JSON array, in request order; notifications have none.
  CliBackend session("", false);
  std::string out = "[";
  bool first = true;
  for (const JsonValue& request : parsed.value().items) {
    auto response = rpc::handle_request(request, session);
    if (!response.has_value()) {
      continue;
    }
    out += first ? "\n  " : ",\n  ";
    out += *response;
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
