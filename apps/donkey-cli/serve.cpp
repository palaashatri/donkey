// `donkey-cli serve`: JSON-RPC 2.0 over stdin and stdout (G11-T1; write coverage in G31-T1).
// Framing is one request per line and one response per line. Requests are read one at a time, so a
// slow analysis delays the responses behind it but never corrupts them. The protocol, its methods
// and its error codes are in docs/RPC.md. Write methods run only with a project and --allow-write;
// an unprivileged server refuses them and says why. Writes go through the project API (the same
// validation the desktop session persists through); a boundary write (code start, data range or
// function start) drops the cached analysis, and the next read re-analyses with options derived
// from the project's annotations, so a write is observable in the same session. Display-only
// writes (rename, comment, type.apply, ...) do not change those options and keep the cache.
// Re-analysis after a boundary write goes through `ServeAnalysisCache` (G16-T2), which retains
// the previous result and its producing options across the invalidation and re-analyses
// incrementally, falling back to the full analysis on any doubt.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "commands.h"
#include "donkey/analysis/analysis.h"
#include "donkey/analysis/search.h"
#include "donkey/binary/debug_info.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/core/json.h"
#include "donkey/core/status.h"
#include "donkey/core/version.h"
#include "donkey/decode/decode.h"
#include "donkey/ir/debug_names.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/local_names.h"
#include "donkey/patch/patch.h"
#include "donkey/project/local_types.h"
#include "donkey/project/project.h"
#include "donkey/project/string_literals.h"
#include "json.h"
#include "serve.h"

namespace donkey::cli {
namespace {

constexpr int kExitOk = 0;
constexpr int kExitFailure = 1;
constexpr std::size_t kMaxMessageBytes = 16U * 1024U * 1024U;
constexpr std::uint64_t kMaxListLimit = 100000;
constexpr std::uint64_t kDefaultListLimit = 1000;
constexpr std::uint64_t kMaxInstructions = 4096;
constexpr std::uint64_t kDefaultInstructions = 64;
constexpr std::uint64_t kMaxSearchLimit = 10000;
constexpr std::uint64_t kDefaultSearchLimit = 1000;
constexpr std::uint64_t kMaxBytesRead = 4096;
constexpr std::uint64_t kDefaultBytesRead = 32;
// The string scans of define_string/define_string16 stop here, as in the desktop session.
constexpr std::uint64_t kMaxStringScan = 4096;

// JSON-RPC 2.0 defines the first five codes; the rest are application codes.
constexpr int kParseError = -32700;
constexpr int kInvalidRequest = -32600;
constexpr int kMethodNotFound = -32601;
constexpr int kInvalidParams = -32602;
constexpr int kOpenFailed = -32000;
constexpr int kNoImage = -32001;
constexpr int kUnknownFunction = -32004;
constexpr int kNoProject = -32008;
constexpr int kProjectFailed = -32009;
constexpr int kImageNotInProject = -32010;
constexpr int kWriteDisabled = -32003;
constexpr int kAnalysisFailed = -32005;
constexpr int kNotFound = -32006;
constexpr int kPatchFailed = -32011;

struct RpcError {
  int code = 0;
  std::string donkey_code;
  std::string message;
};

// A method's outcome: the raw JSON text of its result, or an error.
struct Reply {
  bool ok = true;
  std::string result;
  RpcError error;
};

Reply success(std::string result) {
  Reply reply;
  reply.result = std::move(result);
  return reply;
}

Reply failure(int code, std::string donkey_code, std::string message) {
  Reply reply;
  reply.ok = false;
  reply.error = RpcError{code, std::move(donkey_code), std::move(message)};
  return reply;
}

struct Session {
  bool open = false;
  LoadedBinary loaded;
  // The cached analysis and the options that produced it, plus the previous pair retained
  // across a boundary-write invalidation for incremental re-analysis (G16-T2, serve.h).
  ServeAnalysisCache analysis_cache;
  // G10-T3: the image's C++ RTTI, read when it is opened; null when it has none or the image's
  // format is not read for it. It names virtual calls in `decompile`.
  std::shared_ptr<const RttiInfo> rtti;
  // G11: the project that `annotations.list` reads and, when writes are allowed, that the write
  // methods change. Without `--project` there is no project.
  std::string project_path;
  std::optional<Project> project;
  bool allow_write = false;
  // G31-T1: patches staged in this session. The manager holds no image pointer (the load is
  // replaced on `open`); `patch_bytes` is a mutable copy of the file made on the first stage, so
  // `PatchManager::apply_patch` can check the original bytes and mark the patch applied.
  PatchManager patches;
  std::optional<std::vector<std::uint8_t>> patch_bytes;
};

// Quotes a string as JSON. Names taken from a binary can hold any bytes, so bytes that are not
// valid UTF-8 are written as U+FFFD; every response is valid UTF-8 JSON.
std::string quote_utf8(std::string_view text) {
  std::string out = "\"";
  std::size_t i = 0;
  while (i < text.size()) {
    const auto c = static_cast<unsigned char>(text[i]);
    if (c < 0x80U) {
      switch (c) {
        case '"':
          out += "\\\"";
          break;
        case '\\':
          out += "\\\\";
          break;
        case '\n':
          out += "\\n";
          break;
        case '\r':
          out += "\\r";
          break;
        case '\t':
          out += "\\t";
          break;
        default:
          if (c < 0x20U) {
            char escaped[8];
            std::snprintf(escaped, sizeof(escaped), "\\u%04x", static_cast<unsigned>(c));
            out += escaped;
          } else {
            out.push_back(static_cast<char>(c));
          }
      }
      ++i;
      continue;
    }
    std::size_t length = 0;
    std::uint32_t code_point = 0;
    std::uint32_t minimum = 0;
    if ((c & 0xe0U) == 0xc0U) {
      length = 2;
      code_point = c & 0x1fU;
      minimum = 0x80U;
    } else if ((c & 0xf0U) == 0xe0U) {
      length = 3;
      code_point = c & 0x0fU;
      minimum = 0x800U;
    } else if ((c & 0xf8U) == 0xf0U) {
      length = 4;
      code_point = c & 0x07U;
      minimum = 0x10000U;
    } else {
      out += "\\ufffd";
      ++i;
      continue;
    }
    bool valid = i + length <= text.size();
    for (std::size_t k = 1; valid && k < length; ++k) {
      const auto continuation = static_cast<unsigned char>(text[i + k]);
      if ((continuation & 0xc0U) != 0x80U) {
        valid = false;
      } else {
        code_point = (code_point << 6U) | (continuation & 0x3fU);
      }
    }
    if (valid && (code_point < minimum || code_point > 0x10ffffU ||
                  (code_point >= 0xd800U && code_point <= 0xdfffU))) {
      valid = false;
    }
    if (!valid) {
      out += "\\ufffd";
      ++i;
      continue;
    }
    out.append(text.substr(i, length));
    i += length;
  }
  out += "\"";
  return out;
}

std::string join(const std::vector<std::string>& items, std::string_view open,
                 std::string_view close) {
  std::string out{open};
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }
    out += items[i];
  }
  out += close;
  return out;
}

std::string bytes_hex(const Instruction& instruction) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string out;
  for (std::size_t i = 0; i < instruction.length && i < instruction.bytes.size(); ++i) {
    out.push_back(kDigits[instruction.bytes[i] >> 4U]);
    out.push_back(kDigits[instruction.bytes[i] & 0x0fU]);
  }
  return out;
}

std::string raw_bytes_hex(std::span<const std::uint8_t> bytes) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string out;
  out.reserve(bytes.size() * 2);
  for (const std::uint8_t byte : bytes) {
    out.push_back(kDigits[byte >> 4U]);
    out.push_back(kDigits[byte & 0x0fU]);
  }
  return out;
}

// Hex text as `patch.stage` takes it: pairs of hex digits, whitespace allowed between pairs
// ("90 90" or "9090"). Empty or odd-length text and any other character refuse.
bool parse_hex_bytes(std::string_view text, std::vector<std::uint8_t>& out) {
  out.clear();
  std::string digits;
  for (const char c : text) {
    if (c == ' ' || c == '\t') {
      continue;
    }
    const bool hex_digit =
        (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    if (!hex_digit) {
      return false;
    }
    digits.push_back(c);
  }
  if (digits.empty() || digits.size() % 2 != 0) {
    return false;
  }
  const auto digit_value = [](char c) -> unsigned {
    if (c >= '0' && c <= '9') {
      return static_cast<unsigned>(c - '0');
    }
    if (c >= 'a' && c <= 'f') {
      return static_cast<unsigned>(c - 'a') + 10U;
    }
    return static_cast<unsigned>(c - 'A') + 10U;
  };
  for (std::size_t i = 0; i < digits.size(); i += 2) {
    out.push_back(
        static_cast<std::uint8_t>((digit_value(digits[i]) << 4U) | digit_value(digits[i + 1])));
  }
  return true;
}

// Parses "0x..." (hex) or decimal digits into a 64-bit value; false on any other text or overflow.
bool parse_address_text(std::string_view text, std::uint64_t& out) {
  unsigned base = 10;
  std::size_t start = 0;
  if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    start = 2;
  }
  if (start >= text.size()) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text.substr(start)) {
    unsigned digit = 0;
    if (c >= '0' && c <= '9') {
      digit = static_cast<unsigned>(c - '0');
    } else if (base == 16 && c >= 'a' && c <= 'f') {
      digit = static_cast<unsigned>(c - 'a') + 10U;
    } else if (base == 16 && c >= 'A' && c <= 'F') {
      digit = static_cast<unsigned>(c - 'A') + 10U;
    } else {
      return false;
    }
    if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / base) {
      return false;
    }
    value = value * base + digit;
  }
  out = value;
  return true;
}

// An address given as a JSON number, or as a string ("0x401000" or decimal).
bool read_address(const JsonValue& value, std::uint64_t& out) {
  if (value.is_number()) {
    constexpr double kExactLimit = 9007199254740992.0;  // 2^53: every smaller integer is exact
    if (value.number < 0.0 || value.number > kExactLimit ||
        std::floor(value.number) != value.number) {
      return false;
    }
    out = static_cast<std::uint64_t>(value.number);
    return true;
  }
  if (value.is_string()) {
    return parse_address_text(value.text, out);
  }
  return false;
}

// An optional integer parameter in [1, maximum]. A missing parameter yields `fallback`.
std::optional<RpcError> bounded_param(const JsonValue& params, std::string_view key,
                                      std::uint64_t fallback, std::uint64_t maximum,
                                      std::uint64_t& out) {
  out = fallback;
  const JsonValue* value = params.find(key);
  if (value == nullptr) {
    return std::nullopt;
  }
  std::uint64_t parsed = 0;
  if (!read_address(*value, parsed) || parsed == 0 || parsed > maximum) {
    return RpcError{kInvalidParams, "rpc.invalid_params",
                    std::string(key) + " must be an integer from 1 to " + std::to_string(maximum)};
  }
  out = parsed;
  return std::nullopt;
}

std::string diagnostics_json(const std::vector<Diagnostic>& diagnostics) {
  std::vector<std::string> items;
  items.reserve(diagnostics.size());
  for (const Diagnostic& diagnostic : diagnostics) {
    items.push_back("{\"status\": " + quote(status_name(diagnostic.status)) +
                    ", \"code\": " + quote_utf8(diagnostic.code) +
                    ", \"message\": " + quote_utf8(diagnostic.message) + "}");
  }
  return join(items, "[", "]");
}

std::optional<RpcError> require_image(const Session& session) {
  if (!session.open) {
    return RpcError{kNoImage, "rpc.no_image", "no binary is open; call open first"};
  }
  return std::nullopt;
}

// A required address parameter, named in the error after the key the caller used.
std::optional<RpcError> address_param(const JsonValue& params, std::string_view key,
                                      std::uint64_t& out) {
  const JsonValue* member = params.find(key);
  if (member == nullptr || !read_address(*member, out)) {
    return RpcError{kInvalidParams, "rpc.invalid_params",
                    std::string(key) + " is required and must be a number or a string"};
  }
  return std::nullopt;
}

// The project image that holds the open binary, matched by SHA-256 (defined below, after the
// read methods that share it). Declared here so the analysis options can be built from the
// project's annotations before the first analysis runs.
std::optional<RpcError> project_image(Session& session, std::int64_t& image_id);

// Analysis options with the project's boundary annotations applied: the same construction as the
// desktop session's `analysis_options_for` (code starts; data ranges parsed by `parse_data_extent`,
// capped by the project; function starts the user defined or removed), over the server's default
// options. Without a project image of the open binary the defaults stand, as before G31-T1.
std::optional<RpcError> analysis_options_for(Session& session, AnalysisOptions& options) {
  options = AnalysisOptions{};
  if (!session.project.has_value() || !session.open) {
    return std::nullopt;
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    if (error->code == kNoProject || error->code == kImageNotInProject) {
      return std::nullopt;
    }
    return error;
  }
  auto rows = session.project->annotations(image_id);
  if (!rows) {
    return RpcError{kProjectFailed, "rpc.project_failed",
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

struct ProjectAnnotations {
  bool available = false;
  std::int64_t image_id = 0;
  std::vector<Annotation> rows;
};

// The open binary's project annotations, when a project holds it. Unavailable (no project, or the
// binary was never saved in it) is not an error: read methods then answer from the binary alone,
// as they did before G31-T1. A failed project read is.
std::optional<RpcError> project_annotations(Session& session, ProjectAnnotations& out) {
  out = ProjectAnnotations{};
  if (!session.project.has_value()) {
    return std::nullopt;
  }
  if (auto error = project_image(session, out.image_id)) {
    if (error->code == kNoProject || error->code == kImageNotInProject) {
      return std::nullopt;
    }
    return error;
  }
  auto rows = session.project->annotations(out.image_id);
  if (!rows) {
    return RpcError{kProjectFailed, "rpc.project_failed",
                    rows.diagnostic().code + ": " + rows.diagnostic().message};
  }
  out.available = true;
  out.rows = std::move(rows.value());
  return std::nullopt;
}

// Runs the analysis once per opened binary and keeps it for the following requests. A boundary
// write invalidates the cache (keeping the previous result and its options, G16-T2), so the
// next read lands here and re-analyses with the project's edits: incrementally from the
// retained previous result when `analyze_incremental` allows it, in full on any doubt.
std::optional<RpcError> ensure_analysis(Session& session) {
  if (session.analysis_cache.current()) {
    return std::nullopt;
  }
  AnalysisOptions options;
  if (auto error = analysis_options_for(session, options)) {
    return error;
  }
  if (auto diagnostic = session.analysis_cache.ensure(session.loaded.image,
                                                      session.loaded.data.span(), options)) {
    return RpcError{kAnalysisFailed, "rpc.analysis_failed",
                    diagnostic->code + ": " + diagnostic->message};
  }
  return std::nullopt;
}

// The byte length of the NUL-terminated string at `address`, terminator included, or nothing when
// the address is not in file-backed data or no terminator is found within the scan. The same
// bounded scan the desktop session's define_string uses.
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

// The UTF-16LE counterpart: the terminator is two zero bytes at an even offset from `address`.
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

Reply hello_method(const Session& session) {
  const bool writes = session.project.has_value() && session.allow_write;
  return success(
      "{\"protocol\": \"donkey.rpc.v1\", \"tool\": \"donkey-cli\", \"tool_version\": " +
      quote(version()) +
      ", \"methods\": [\"hello\", \"open\", \"info\", \"functions\", \"strings\", \"xrefs\", "
      "\"disasm\", \"callgraph\", \"decompile\", \"annotations.list\", \"local_types.list\", "
      "\"rename\", \"comment\", "
      "\"type.apply\", \"make_code\", \"make_data\", \"define_string\", \"define_string16\", "
      "\"undefine\", \"function_edit\", \"local_rename\", \"bookmark\", \"bytes\", "
      "\"patch.stage\", "
      "\"patch.list\", \"patch.export\", \"search.bytes\", \"search.immediate\", \"search.text\", "
      "\"types.list\", \"type.applications\", \"local_type\", \"analyze\"], \"not_implemented\": "
      "[], "
      "\"writes\": " +
      std::string(writes ? "\"enabled\"" : "\"disabled\"") + "}");
}

Reply open_method(const JsonValue& params, Session& session) {
  const JsonValue* path = params.find("path");
  if (path == nullptr || !path->is_string() || path->text.empty()) {
    return failure(kInvalidParams, "rpc.invalid_params", "path must be a non-empty string");
  }
  auto loaded = load_binary(path->text);
  if (!loaded) {
    return failure(kOpenFailed, "rpc.open_failed",
                   loaded.diagnostic().code + ": " + loaded.diagnostic().message);
  }
  session.loaded = std::move(loaded.value());
  // A new binary: neither the cached result nor the previous pair carries over.
  session.analysis_cache.reset();
  session.rtti.reset();
  if (auto rtti = read_rtti(session.loaded.image, session.loaded.data); rtti.has_value()) {
    session.rtti = std::make_shared<const RttiInfo>(std::move(rtti.value()));
  }
  session.patches = PatchManager{};
  session.patch_bytes.reset();
  session.open = true;
  const BinaryImage& image = session.loaded.image;
  return success("{\"path\": " + quote_utf8(image.path) +
                 ", \"format\": " + quote(format_name(image.format)) +
                 ", \"architecture\": " + quote(architecture_name(image.architecture)) +
                 ", \"bits\": " + std::to_string(image.bits) +
                 ", \"endian\": " + quote(endian_name(image.endian)) + ", \"file_size\": " +
                 std::to_string(image.file_size) + ", \"sha256\": " + quote(image.sha256) +
                 ", \"sections\": " + std::to_string(image.sections.size()) +
                 ", \"symbols\": " + std::to_string(image.symbols.size()) +
                 ", \"partial\": " + (image.partial ? "true" : "false") + "}");
}

Reply info_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const BinaryImage& image = session.loaded.image;
  std::vector<std::string> sections;
  for (const Section& section : image.sections) {
    sections.push_back("{\"name\": " + quote_utf8(section.name) + ", \"type\": " +
                       quote_utf8(section.type) + ", \"address\": " + quote(hex(section.address)) +
                       ", \"file_offset\": " + std::to_string(section.file_offset) +
                       ", \"file_size\": " + std::to_string(section.file_size) +
                       ", \"virtual_size\": " + std::to_string(section.virtual_size) +
                       ", \"readable\": " + (section.readable ? "true" : "false") +
                       ", \"writable\": " + (section.writable ? "true" : "false") +
                       ", \"executable\": " + (section.executable ? "true" : "false") + "}");
  }
  std::vector<std::string> symbols;
  for (const Symbol& symbol : image.symbols) {
    if (symbols.size() >= limit) {
      break;
    }
    symbols.push_back("{\"name\": " + quote_utf8(symbol.name) + ", \"address\": " +
                      quote(hex(symbol.address)) + ", \"size\": " + std::to_string(symbol.size) +
                      ", \"kind\": " + quote(symbol_kind_name(symbol.kind)) +
                      ", \"binding\": " + quote(symbol_binding_name(symbol.binding)) +
                      ", \"imported\": " + (symbol.imported ? "true" : "false") +
                      ", \"exported\": " + (symbol.exported ? "true" : "false") + "}");
  }
  return success("{\"format\": " + quote(format_name(image.format)) +
                 ", \"architecture\": " + quote(architecture_name(image.architecture)) +
                 ", \"bits\": " + std::to_string(image.bits) +
                 ", \"endian\": " + quote(endian_name(image.endian)) +
                 ", \"image_base\": " + quote(hex(image.image_base)) + ", \"entry_point\": " +
                 (image.has_entry_point() ? quote(hex(image.entry_point)) : std::string("null")) +
                 ", \"sha256\": " + quote(image.sha256) +
                 ", \"partial\": " + (image.partial ? "true" : "false") +
                 ", \"sections\": " + join(sections, "[", "]") +
                 ", \"symbols_total\": " + std::to_string(image.symbols.size()) +
                 ", \"symbols\": " + join(symbols, "[", "]") +
                 ", \"diagnostics\": " + diagnostics_json(image.diagnostics) + "}");
}

Reply functions_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  // Project renames name the functions here, as they do in the desktop (G31-T1): a rename made
  // through `rename` is visible in the same session, not only after a restart.
  ProjectAnnotations project_rows;
  if (auto error = project_annotations(session, project_rows)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::map<std::uint64_t, std::string> renames;
  if (project_rows.available) {
    for (const Annotation& row : project_rows.rows) {
      if (row.kind == AnnotationKind::Rename) {
        renames[row.address] = row.text;
      }
    }
  }
  const AnalysisResult& analysis = *session.analysis_cache.result;
  std::vector<std::string> items;
  for (const Function& function : analysis.functions) {
    if (items.size() >= limit) {
      break;
    }
    const auto renamed = renames.find(function.address);
    const std::string& shown_name = renamed != renames.end() ? renamed->second : function.name;
    items.push_back("{\"name\": " + quote_utf8(shown_name.empty() ? "<unnamed>" : shown_name) +
                    ", \"address\": " + quote(hex(function.address)) + ", \"end_address\": " +
                    (function.has_extent ? quote(hex(function.end_address)) : std::string("null")) +
                    ", \"blocks\": " + std::to_string(function.block_count) +
                    ", \"estimated\": " + (function.estimated ? "true" : "false") +
                    ", \"exported\": " + (function.exported ? "true" : "false") + "}");
  }
  return success("{\"status\": " + quote(analysis.partial ? "Partial" : "Complete") +
                 ", \"count\": " + std::to_string(analysis.functions.size()) +
                 ", \"functions\": " + join(items, "[", "]") +
                 ", \"diagnostics\": " + diagnostics_json(analysis.diagnostics) + "}");
}

Reply strings_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const AnalysisResult& analysis = *session.analysis_cache.result;
  std::vector<std::string> items;
  for (const StringLiteral& literal : analysis.strings) {
    if (items.size() >= limit) {
      break;
    }
    items.push_back("{\"address\": " + quote(hex(literal.address)) +
                    ", \"file_offset\": " + std::to_string(literal.file_offset) +
                    ", \"mapped\": " + (literal.mapped ? "true" : "false") + ", \"encoding\": " +
                    quote(literal.encoding) + ", \"text\": " + quote_utf8(literal.text) + "}");
  }
  return success("{\"count\": " + std::to_string(analysis.strings.size()) +
                 ", \"strings\": " + join(items, "[", "]") + "}");
}

Reply xrefs_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::optional<std::uint64_t> target;
  if (const JsonValue* address = params.find("address")) {
    std::uint64_t parsed = 0;
    if (!read_address(*address, parsed)) {
      return failure(kInvalidParams, "rpc.invalid_params", "address must be a number or a string");
    }
    target = parsed;
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::vector<std::string> items;
  std::size_t matching = 0;
  for (const Xref& xref : session.analysis_cache.result->xrefs) {
    if (target.has_value() && xref.to != *target) {
      continue;
    }
    ++matching;
    if (items.size() >= limit) {
      continue;
    }
    items.push_back("{\"from\": " + quote(hex(xref.from)) + ", \"to\": " + quote(hex(xref.to)) +
                    ", \"kind\": " + quote(xref_kind_name(xref.kind)) + "}");
  }
  return success("{\"count\": " + std::to_string(matching) +
                 ", \"xrefs\": " + join(items, "[", "]") + "}");
}

Reply disasm_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* address_member = params.find("address");
  std::uint64_t address = 0;
  if (address_member == nullptr || !read_address(*address_member, address)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "address is required and must be a number or a string");
  }
  std::uint64_t count = 0;
  if (auto error = bounded_param(params, "count", kDefaultInstructions, kMaxInstructions, count)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const std::vector<Instruction>& instructions = session.analysis_cache.result->instructions;
  const auto first = std::find_if(
      instructions.begin(), instructions.end(),
      [address](const Instruction& instruction) { return instruction.address == address; });
  if (first == instructions.end()) {
    return failure(kNotFound, "rpc.not_found", "no decoded instruction starts at " + hex(address));
  }
  std::vector<std::string> items;
  for (auto it = first; it != instructions.end() && items.size() < count; ++it) {
    items.push_back(
        "{\"address\": " + quote(hex(it->address)) + ", \"bytes\": " + quote(bytes_hex(*it)) +
        ", \"length\": " + std::to_string(it->length) + ", \"mnemonic\": " +
        quote_utf8(it->mnemonic) + ", \"operands\": " + quote_utf8(it->operands) +
        ", \"class\": " + quote(instruction_class_name(it->classification)) + ", \"target\": " +
        (it->direct_target.has_value() ? quote(hex(*it->direct_target)) : std::string("null")) +
        "}");
  }
  return success("{\"address\": " + quote(hex(address)) +
                 ", \"instructions\": " + join(items, "[", "]") + "}");
}

Reply callgraph_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const CallGraph& graph = session.analysis_cache.result->call_graph;
  std::vector<std::string> items;
  for (const CallGraphEdge& edge : graph.edges) {
    if (items.size() >= limit) {
      break;
    }
    items.push_back("{\"caller\": " + quote(hex(edge.caller)) + ", \"callee\": " +
                    quote(hex(edge.callee)) + ", \"site\": " + quote(hex(edge.site)) + "}");
  }
  return success("{\"edge_count\": " + std::to_string(graph.edges.size()) +
                 ", \"edges\": " + join(items, "[", "]") +
                 ", \"unresolved\": " + std::to_string(graph.unresolved.size()) +
                 ", \"orphan_sites\": " + std::to_string(graph.orphan_sites) + "}");
}

// The project image that holds the open binary, matched by SHA-256. The project must have saved
// this binary (`donkey-cli project save`) before its annotations can be read or changed.
std::optional<RpcError> project_image(Session& session, std::int64_t& image_id) {
  if (!session.project.has_value()) {
    return RpcError{kNoProject, "rpc.no_project",
                    "this method needs a project: start serve with --project <database>"};
  }
  if (auto error = require_image(session)) {
    return error;
  }
  auto images = session.project->images();
  if (!images) {
    return RpcError{kProjectFailed, "rpc.project_failed",
                    images.diagnostic().code + ": " + images.diagnostic().message};
  }
  for (const ProjectImage& image : images.value()) {
    if (image.sha256 == session.loaded.image.sha256) {
      image_id = image.id;
      return std::nullopt;
    }
  }
  return RpcError{kImageNotInProject, "rpc.image_not_in_project",
                  "the open binary is not in the project; save it with donkey-cli project save"};
}

// G11: one function's pseudocode, lifted and named the way `donkey-cli decompile` names it.
Reply decompile_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* address_member = params.find("address");
  std::uint64_t address = 0;
  if (address_member == nullptr || !read_address(*address_member, address)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "address is required and must be a number or a string");
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const Function* function = nullptr;
  for (const Function& candidate : session.analysis_cache.result->functions) {
    if (candidate.address == address) {
      function = &candidate;
      break;
    }
  }
  if (function == nullptr) {
    return failure(kUnknownFunction, "rpc.unknown_function",
                   "no function starts at " + hex(address));
  }
  LiftOptions lift_options;
  lift_options.file_bytes = session.loaded.data;
  lift_options.rtti = session.rtti;  // names vtable call sites when the image has RTTI (G10-T3)
  auto lifted =
      lift_function(session.loaded.image, *session.analysis_cache.result, *function, lift_options);
  if (!lifted) {
    return failure(kAnalysisFailed, "rpc.lift_failed",
                   lifted.diagnostic().code + ": " + lifted.diagnostic().message);
  }
  if (auto read = read_debug_info(session.loaded.image, session.loaded.data); read.has_value()) {
    if (const DebugFunction* named = read.value().function_at(function->address)) {
      (void)apply_debug_parameter_names(lifted.value(), *named, read.value());
      (void)apply_debug_stack_names(lifted.value(), *named, read.value(),
                                    session.loaded.image.architecture);
    }
  }
  // The strings the project defines for this binary print as literals (G12-T2). Without a project
  // that holds this binary there are none. The project's renames name this function in the
  // pseudocode (G31-T1), and its local names are applied after the debug names, so a user name
  // wins, as in `donkey-cli decompile`; its local types are then applied after the names, so a
  // typed declaration carries the final name (G12-T3).
  PseudocodeOptions pseudo_options;
  std::string display_name = function->name;
  ProjectAnnotations project_rows;
  if (auto error = project_annotations(session, project_rows)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (project_rows.available) {
    pseudo_options.string_literals =
        string_literals(project_rows.rows, session.loaded.image, session.loaded.data);
    for (const Annotation& row : project_rows.rows) {
      if (row.kind == AnnotationKind::Rename && row.address == function->address) {
        display_name = row.text;
        lifted.value().name = row.text;
        break;
      }
    }
    if (auto names = session.project->local_names(project_rows.image_id); names.has_value()) {
      std::vector<UserLocalName> user_names;
      for (const LocalName& entry : names.value()) {
        if (entry.function_address == function->address) {
          user_names.push_back(UserLocalName{entry.variable, entry.name});
        }
      }
      if (!user_names.empty()) {
        auto applied = apply_user_local_names(lifted.value(), user_names);
        if (!applied) {
          return failure(kAnalysisFailed, "rpc.analysis_failed",
                         applied.diagnostic().code + ": " + applied.diagnostic().message);
        }
      }
    } else {
      return failure(kProjectFailed, "rpc.project_failed",
                     names.diagnostic().code + ": " + names.diagnostic().message);
    }
    if (auto types = session.project->local_types(project_rows.image_id); types.has_value()) {
      std::vector<UserLocalType> user_types;
      for (const LocalType& entry : types.value()) {
        if (entry.function_address == function->address) {
          user_types.push_back(UserLocalType{entry.variable, entry.type});
        }
      }
      if (!user_types.empty()) {
        auto applied = apply_user_local_types(lifted.value(), user_types);
        if (!applied) {
          return failure(kAnalysisFailed, "rpc.analysis_failed",
                         applied.diagnostic().code + ": " + applied.diagnostic().message);
        }
      }
    } else {
      return failure(kProjectFailed, "rpc.project_failed",
                     types.diagnostic().code + ": " + types.diagnostic().message);
    }
  }
  auto text = format_pseudocode(lifted.value(), pseudo_options);
  if (!text) {
    return failure(kAnalysisFailed, "rpc.format_failed",
                   text.diagnostic().code + ": " + text.diagnostic().message);
  }
  std::vector<std::string> notes;
  for (const std::string& note : lifted.value().notes) {
    notes.push_back(quote_utf8(note));
  }
  return success("{\"address\": " + quote(hex(function->address)) +
                 ", \"name\": " + quote_utf8(display_name) +
                 ", \"partial\": " + (lifted.value().partial ? "true" : "false") + ", \"notes\": " +
                 join(notes, "[", "]") + ", \"pseudocode\": " + quote_utf8(text.value()) + "}");
}

// G11: the annotations the project holds for the open binary.
Reply annotations_list_method(const JsonValue&, Session& session) {
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  auto rows = session.project->annotations(image_id);
  if (!rows) {
    return failure(kProjectFailed, "rpc.project_failed",
                   rows.diagnostic().code + ": " + rows.diagnostic().message);
  }
  std::vector<std::string> items;
  for (const Annotation& row : rows.value()) {
    items.push_back("{\"kind\": " + quote(annotation_kind_name(row.kind)) + ", \"address\": " +
                    quote(hex(row.address)) + ", \"text\": " + quote_utf8(row.text) + "}");
  }
  return success("{\"count\": " + std::to_string(items.size()) +
                 ", \"annotations\": " + join(items, "[", "]") + "}");
}

// A write method is refused unless the server was started with a project and --allow-write.
Reply write_refused(std::string_view method, const Session& session) {
  const std::string reason = !session.project.has_value()
                                 ? "no project: start serve with --project <database> --allow-write"
                                 : "--allow-write was not given";
  return failure(kWriteDisabled, "rpc.write_disabled",
                 std::string(method) + " is a write method; writes are disabled (" + reason + ")");
}

bool writes_enabled(const Session& session) {
  return session.allow_write && session.project.has_value();
}

// Stores one annotation through the project API (empty text clears it). A boundary edit (function
// start, code start or data range) changes the analysis options, so the cached result is
// invalidated here, the same rule as the desktop session's `after_annotation_change`; the next
// read re-analyses with the project's annotations applied, incrementally from the retained
// previous result when that is sound (G16-T2). Every other kind is display-only, does not
// change the options, and keeps the cache.
std::optional<RpcError> store_annotation(Session& session, std::int64_t image_id,
                                         AnnotationKind kind, std::uint64_t address,
                                         const std::string& text) {
  auto written = session.project->set_annotation(image_id, kind, address, text);
  if (!written) {
    return RpcError{kProjectFailed, "rpc.project_failed",
                    written.diagnostic().code + ": " + written.diagnostic().message};
  }
  if (kind == AnnotationKind::FunctionStart || kind == AnnotationKind::CodeStart ||
      kind == AnnotationKind::DataRange) {
    session.analysis_cache.invalidate();
  }
  return std::nullopt;
}

Reply annotation_reply(std::string_view method, std::uint64_t address, const std::string& text) {
  return success("{\"method\": " + quote(method) + ", \"address\": " + quote(hex(address)) +
                 ", \"text\": " + quote_utf8(text) + "}");
}

// G11: rename, comment (and bookmark, G31-T1, through the same helper with an explicit set or
// clear, never the desktop's toggle: a script says which of the two it means).
Reply annotation_write_method(const JsonValue& params, Session& session, AnnotationKind kind,
                              std::string_view method) {
  if (!writes_enabled(session)) {
    return write_refused(method, session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* text = params.find("text");
  if (text == nullptr || !text->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "text must be a string");
  }
  if (auto error = store_annotation(session, image_id, kind, address, text->text)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  return annotation_reply(method, address, text->text);
}

// G31-T1: make the address a code start (the desktop's `C`). The stored text is "code", the only
// text the project accepts for a code start; clearing one is `undefine`'s job.
Reply make_code_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("make_code", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error =
          store_annotation(session, image_id, AnnotationKind::CodeStart, address, "code")) {
    return failure(error->code, error->donkey_code, error->message);
  }
  return annotation_reply("make_code", address, "code");
}

// G31-T1: make the bytes at the address data. `text` is a data-range form ("<element
// size>:<count>", "string:<bytes>" or "string16:<bytes>"), validated here by `parse_data_extent`
// and again by the project.
Reply make_data_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("make_data", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* text = params.find("text");
  if (text == nullptr || !text->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "text must be a string");
  }
  std::uint64_t element_size = 0;
  std::uint64_t count = 0;
  StringEncoding encoding = StringEncoding::None;
  if (!parse_data_extent(text->text, element_size, count, encoding)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "text must be '<element size>:<count>', 'string:<bytes>' or "
                   "'string16:<bytes>'");
  }
  if (auto error =
          store_annotation(session, image_id, AnnotationKind::DataRange, address, text->text)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  return annotation_reply("make_data", address, text->text);
}

// G31-T1: define the NUL-terminated (or UTF-16LE) string at the address as a data range, the
// desktop's `A`/`W`. The scan is the session's bounded one; no terminator there refuses.
Reply define_string_method(const JsonValue& params, Session& session, bool utf16) {
  const std::string_view method = utf16 ? "define_string16" : "define_string";
  if (!writes_enabled(session)) {
    return write_refused(method, session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const std::optional<std::uint64_t> bytes =
      utf16 ? utf16_bytes_at(session.loaded, address) : string_bytes_at(session.loaded, address);
  if (!bytes) {
    return failure(
        kNotFound, "rpc.not_found",
        std::string(utf16 ? "no NUL-terminated UTF-16 string within 4096 bytes of file "
                            "data at "
                          : "no NUL-terminated string within 4096 bytes of file data at ") +
            hex(address));
  }
  const std::string text =
      utf16 ? format_utf16_range_text(*bytes) : format_string_range_text(*bytes);
  if (auto error = store_annotation(session, image_id, AnnotationKind::DataRange, address, text)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  return annotation_reply(method, address, text);
}

// G31-T1: undefine at the address (the desktop's `U`), in its order: a data range there is
// cleared, else a code start there is cleared, else the decoded instruction there becomes that
// many undefined bytes (one byte when nothing is decoded there).
Reply undefine_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("undefine", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  auto rows = session.project->annotations(image_id);
  if (!rows) {
    return failure(kProjectFailed, "rpc.project_failed",
                   rows.diagnostic().code + ": " + rows.diagnostic().message);
  }
  bool has_data_range = false;
  bool has_code_start = false;
  for (const Annotation& row : rows.value()) {
    if (row.address != address) {
      continue;
    }
    has_data_range = has_data_range || row.kind == AnnotationKind::DataRange;
    has_code_start = has_code_start || row.kind == AnnotationKind::CodeStart;
  }
  std::string text;
  std::string kind_name;
  if (has_data_range) {
    kind_name = "data";
  } else if (has_code_start) {
    kind_name = "code";
  } else {
    if (auto error = ensure_analysis(session)) {
      return failure(error->code, error->donkey_code, error->message);
    }
    std::uint64_t length = 1;
    for (const Instruction& instruction : session.analysis_cache.result->instructions) {
      if (instruction.address == address) {
        length = std::max<std::uint64_t>(1, instruction.length);
        break;
      }
    }
    text = format_data_range_text(0, length);
    kind_name = "data";
  }
  const AnnotationKind kind =
      kind_name == "code" ? AnnotationKind::CodeStart : AnnotationKind::DataRange;
  if (auto error = store_annotation(session, image_id, kind, address, text)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  return success("{\"method\": \"undefine\", \"address\": " + quote(hex(address)) +
                 ", \"kind\": " + quote(kind_name) + ", \"text\": " + quote_utf8(text) + "}");
}

// G31-T1: define (`define`), remove (`remove`) or clear (`clear`) a function start at the address.
Reply function_edit_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("function_edit", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* action = params.find("action");
  if (action == nullptr || !action->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "action must be define, remove or clear");
  }
  std::string text;
  if (action->text == "define") {
    text = "define";
  } else if (action->text == "remove") {
    text = "remove";
  } else if (action->text != "clear") {
    return failure(kInvalidParams, "rpc.invalid_params", "action must be define, remove or clear");
  }
  if (auto error =
          store_annotation(session, image_id, AnnotationKind::FunctionStart, address, text)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  return success("{\"method\": \"function_edit\", \"address\": " + quote(hex(address)) +
                 ", \"action\": " + quote_utf8(action->text) + ", \"text\": " + quote_utf8(text) +
                 "}");
}

// G31-T1: rename one local of one function. The function is `function` (the `address` spelling is
// accepted too); `variable` is the local's key; an empty `name` clears it. The key and the name
// are checked as the desktop session checks them, so a keyword refuses here, at the write.
Reply local_rename_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("local_rename", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t function_address = 0;
  if (params.find("function") != nullptr) {
    if (auto error = address_param(params, "function", function_address)) {
      return failure(error->code, error->donkey_code, error->message);
    }
  } else if (auto error = address_param(params, "address", function_address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* variable = params.find("variable");
  if (variable == nullptr || !variable->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "variable must be a string");
  }
  const JsonValue* name = params.find("name");
  if (name == nullptr || !name->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "name must be a string");
  }
  if (!local_variable_key_valid(variable->text)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "variable must be arg:<index>, frame:<base register>:<offset> or reg:<register>");
  }
  if (!name->text.empty() && !user_local_name_usable(name->text)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "name must be a C identifier that is not a keyword, at most 128 bytes");
  }
  auto written =
      session.project->set_local_name(image_id, function_address, variable->text, name->text);
  if (!written) {
    return failure(kProjectFailed, "rpc.project_failed",
                   written.diagnostic().code + ": " + written.diagnostic().message);
  }
  return success("{\"method\": \"local_rename\", \"function\": " + quote(hex(function_address)) +
                 ", \"variable\": " + quote_utf8(variable->text) +
                 ", \"name\": " + quote_utf8(name->text) + "}");
}

// G11: applies a stored type to an address as a function prototype or as a data slot.
Reply type_apply_method(const JsonValue& params, Session& session) {
  if (!session.allow_write || !session.project.has_value()) {
    return write_refused("type.apply", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* address_member = params.find("address");
  std::uint64_t address = 0;
  if (address_member == nullptr || !read_address(*address_member, address)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "address is required and must be a number or a string");
  }
  const JsonValue* type_member = params.find("type_id");
  if (type_member == nullptr || !type_member->is_number() || type_member->number < 0 ||
      type_member->number != static_cast<double>(static_cast<std::uint64_t>(type_member->number))) {
    return failure(kInvalidParams, "rpc.invalid_params", "type_id must be a whole number");
  }
  TypeApplicationKind kind = TypeApplicationKind::FunctionPrototype;
  if (const JsonValue* kind_member = params.find("kind"); kind_member != nullptr) {
    if (!kind_member->is_string()) {
      return failure(kInvalidParams, "rpc.invalid_params", "kind must be prototype or data");
    }
    if (kind_member->text == "data") {
      kind = TypeApplicationKind::DataSlot;
    } else if (kind_member->text != "prototype") {
      return failure(kInvalidParams, "rpc.invalid_params", "kind must be prototype or data");
    }
  }
  const auto type_id = static_cast<std::uint64_t>(type_member->number);
  auto applied = session.project->set_type_application(image_id, kind, address, TypeId(type_id));
  if (!applied) {
    return failure(kProjectFailed, "rpc.project_failed",
                   applied.diagnostic().code + ": " + applied.diagnostic().message);
  }
  return success("{\"method\": \"type.apply\", \"address\": " + quote(hex(address)) +
                 ", \"type_id\": " + std::to_string(type_id) + ", \"kind\": " +
                 quote(kind == TypeApplicationKind::DataSlot ? "data" : "prototype") + "}");
}

// G31-T1: the file bytes at an address (the read `patch.stage` checks its originals against).
Reply bytes_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t count = 0;
  if (auto error = bounded_param(params, "count", kDefaultBytesRead, kMaxBytesRead, count)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const std::optional<FileLocation> location = file_location_of(session.loaded.image, address);
  if (!location) {
    return failure(kNotFound, "rpc.not_found", "no file-backed byte at " + hex(address));
  }
  const std::span<const std::byte> file = session.loaded.data.span();
  const std::uint64_t available =
      std::min({count, location->remaining,
                static_cast<std::uint64_t>(
                    file.size() > location->offset ? file.size() - location->offset : 0)});
  std::vector<std::uint8_t> bytes;
  bytes.reserve(static_cast<std::size_t>(available));
  for (std::uint64_t i = 0; i < available; ++i) {
    bytes.push_back(std::to_integer<std::uint8_t>(file[location->offset + i]));
  }
  return success("{\"address\": " + quote(hex(address)) + ", \"file_offset\": " +
                 std::to_string(location->offset) + ", \"count\": " + std::to_string(available) +
                 ", \"hex\": " + quote(raw_bytes_hex(bytes)) + "}");
}

// G31-T1: stage one patch on the session's PatchManager and apply it to the session's copy of the
// file, so the original bytes are checked here and only an applied patch reaches `patch.export`.
// A wrong `original` refuses with `rpc.patch_failed` and stages nothing.
Reply patch_stage_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("patch.stage", session);
  }
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* replacement_member = params.find("replacement");
  if (replacement_member == nullptr || !replacement_member->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "replacement must be a hex string");
  }
  std::vector<std::uint8_t> replacement;
  if (!parse_hex_bytes(replacement_member->text, replacement)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "replacement must be hex bytes (e.g. '90 90' or '9090')");
  }
  std::string comment;
  if (const JsonValue* comment_member = params.find("comment")) {
    if (!comment_member->is_string()) {
      return failure(kInvalidParams, "rpc.invalid_params", "comment must be a string");
    }
    comment = comment_member->text;
  }
  const std::optional<FileLocation> location = file_location_of(session.loaded.image, address);
  if (!location) {
    return failure(kNotFound, "rpc.not_found", "no file-backed byte at " + hex(address));
  }
  if (replacement.size() > location->remaining) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "replacement extends past the mapped bytes at " + hex(address));
  }
  const std::span<const std::byte> file = session.loaded.data.span();
  if (location->offset + replacement.size() > file.size()) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "replacement extends past the end of the file at " + hex(address));
  }
  std::vector<std::uint8_t> actual(replacement.size());
  for (std::size_t i = 0; i < actual.size(); ++i) {
    actual[i] = std::to_integer<std::uint8_t>(file[location->offset + i]);
  }
  if (const JsonValue* original_member = params.find("original")) {
    if (!original_member->is_string()) {
      return failure(kInvalidParams, "rpc.invalid_params", "original must be a hex string");
    }
    std::vector<std::uint8_t> original;
    if (!parse_hex_bytes(original_member->text, original)) {
      return failure(kInvalidParams, "rpc.invalid_params",
                     "original must be hex bytes (e.g. '55' or '554889e5')");
    }
    if (original != actual) {
      return failure(kPatchFailed, "rpc.patch_failed",
                     "patch.original_bytes_mismatch: expected " + raw_bytes_hex(original) +
                         ", the file has " + raw_bytes_hex(actual));
    }
  }
  if (!session.patch_bytes.has_value()) {
    std::vector<std::uint8_t> copy;
    copy.reserve(file.size());
    for (const std::byte byte : file) {
      copy.push_back(std::to_integer<std::uint8_t>(byte));
    }
    session.patch_bytes = std::move(copy);
  }
  auto staged =
      session.patches.stage_patch(location->offset, actual, replacement, comment, "", address);
  if (!staged) {
    return failure(kPatchFailed, "rpc.patch_failed",
                   staged.diagnostic().code + ": " + staged.diagnostic().message);
  }
  auto applied = session.patches.apply_patch(staged.value(), *session.patch_bytes);
  if (!applied) {
    return failure(kPatchFailed, "rpc.patch_failed",
                   applied.diagnostic().code + ": " + applied.diagnostic().message);
  }
  return success("{\"method\": \"patch.stage\", \"id\": " + std::to_string(staged.value()) +
                 ", \"address\": " + quote(hex(address)) +
                 ", \"file_offset\": " + std::to_string(location->offset) +
                 ", \"original\": " + quote(raw_bytes_hex(actual)) + ", \"replacement\": " +
                 quote(raw_bytes_hex(replacement)) + ", \"applied\": true}");
}

// G31-T1: every patch staged in this session, applied or not.
Reply patch_list_method(const JsonValue&, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::vector<std::string> items;
  for (const PatchEntry& entry : session.patches.history()) {
    items.push_back(
        "{\"id\": " + std::to_string(entry.id) +
        ", \"file_offset\": " + std::to_string(entry.file_offset) + ", \"virtual_address\": " +
        (entry.virtual_address ? quote(hex(*entry.virtual_address)) : std::string("null")) +
        ", \"original\": " + quote(raw_bytes_hex(entry.original_bytes)) +
        ", \"replacement\": " + quote(raw_bytes_hex(entry.replacement_bytes)) + ", \"comment\": " +
        quote_utf8(entry.comment) + ", \"applied\": " + (entry.applied ? "true" : "false") +
        ", \"reverted\": " + (entry.reverted ? "true" : "false") + "}");
  }
  return success("{\"count\": " + std::to_string(items.size()) +
                 ", \"patches\": " + join(items, "[", "]") + "}");
}

// G31-T1: write the patched binary to a new file. The PatchManager refuses to overwrite the open
// binary unless `force` is true, and checks each applied patch's original bytes against the
// source it reads; only the new file is written.
Reply patch_export_method(const JsonValue& params, Session& session) {
  if (!writes_enabled(session)) {
    return write_refused("patch.export", session);
  }
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* path = params.find("path");
  if (path == nullptr || !path->is_string() || path->text.empty()) {
    return failure(kInvalidParams, "rpc.invalid_params", "path must be a non-empty string");
  }
  bool force = false;
  if (const JsonValue* force_member = params.find("force")) {
    if (!force_member->is_bool()) {
      return failure(kInvalidParams, "rpc.invalid_params", "force must be a boolean");
    }
    force = force_member->boolean;
  }
  auto exported =
      session.patches.export_patched_binary(session.loaded.image.path, path->text, force);
  if (!exported) {
    return failure(kPatchFailed, "rpc.patch_failed",
                   exported.diagnostic().code + ": " + exported.diagnostic().message);
  }
  std::vector<std::string> warnings;
  for (const std::string& warning : exported.value().warnings) {
    warnings.push_back(quote_utf8(warning));
  }
  return success("{\"method\": \"patch.export\", \"path\": " + quote_utf8(exported.value().path) +
                 ", \"sha256\": " + quote(exported.value().sha256) + ", \"bytes_written\": " +
                 std::to_string(exported.value().bytes_written) + ", \"signature_invalidated\": " +
                 (exported.value().signature_invalidated ? "true" : "false") +
                 ", \"warnings\": " + join(warnings, "[", "]") + "}");
}

std::string addresses_json(const SearchHits& hits) {
  std::vector<std::string> items;
  items.reserve(hits.addresses.size());
  for (const std::uint64_t address : hits.addresses) {
    items.push_back(quote(hex(address)));
  }
  return join(items, "[", "]");
}

Reply search_reply(const SearchHits& hits) {
  return success("{\"count\": " + std::to_string(hits.addresses.size()) +
                 ", \"truncated\": " + (hits.truncated ? "true" : "false") +
                 ", \"addresses\": " + addresses_json(hits) + "}");
}

// G31-T1: the core searches, bounded by `limit` (at most 10000 hits, as in the desktop).
Reply search_bytes_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* pattern = params.find("pattern");
  if (pattern == nullptr || !pattern->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "pattern must be a string");
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultSearchLimit, kMaxSearchLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  SearchOptions options;
  options.max_hits = static_cast<std::size_t>(limit);
  auto hits =
      search_bytes(session.loaded.image, session.loaded.data.span(), pattern->text, options);
  if (!hits) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   hits.diagnostic().code + ": " + hits.diagnostic().message);
  }
  return search_reply(hits.value());
}

Reply search_immediate_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t value = 0;
  if (auto error = address_param(params, "value", value)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultSearchLimit, kMaxSearchLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  SearchOptions options;
  options.max_hits = static_cast<std::size_t>(limit);
  auto hits = search_immediate(session.analysis_cache.result->instructions, value, options);
  if (!hits) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   hits.diagnostic().code + ": " + hits.diagnostic().message);
  }
  return search_reply(hits.value());
}

Reply search_text_method(const JsonValue& params, Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* pattern = params.find("pattern");
  if (pattern == nullptr || !pattern->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "pattern must be a string");
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultSearchLimit, kMaxSearchLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  SearchOptions options;
  options.max_hits = static_cast<std::size_t>(limit);
  auto hits = search_text(session.analysis_cache.result->instructions, pattern->text, options);
  if (!hits) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   hits.diagnostic().code + ": " + hits.diagnostic().message);
  }
  return search_reply(hits.value());
}

// G31-T1: every type in the project's store. Types belong to the project, not to one image, so
// no binary need be open; a project is still required.
Reply types_list_method(const JsonValue& params, Session& session) {
  if (!session.project.has_value()) {
    return failure(kNoProject, "rpc.no_project",
                   "types.list needs a project: start serve with --project <database>");
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  auto table = session.project->types();
  if (!table) {
    return failure(kProjectFailed, "rpc.project_failed",
                   table.diagnostic().code + ": " + table.diagnostic().message);
  }
  const std::vector<TypeDefinition> types = table.value().list();
  std::vector<std::string> items;
  for (const TypeDefinition& type : types) {
    if (items.size() >= limit) {
      break;
    }
    items.push_back(
        "{\"id\": " + std::to_string(type.id.value()) + ", \"name\": " + quote_utf8(type.name) +
        ", \"kind\": " + quote(type_kind_name(type.kind)) + ", \"provenance\": " +
        quote(type_provenance_name(type.provenance)) + ", \"size\": " + std::to_string(type.size) +
        ", \"signed\": " + (type.is_signed ? "true" : "false") + ", \"count\": " +
        std::to_string(type.count) + ", \"target\": " + std::to_string(type.target.value()) +
        ", \"variadic\": " + (type.variadic ? "true" : "false") +
        ", \"library\": " + std::to_string(type.library) +
        ", \"declaration\": " + quote_utf8(c_declaration(table.value(), type.id, "")) + "}");
  }
  return success("{\"count\": " + std::to_string(types.size()) +
                 ", \"types\": " + join(items, "[", "]") + "}");
}

// G31-T1: the type applications the project holds for the open binary, optionally filtered to one
// address. This is the read-back of `type.apply`; applying `type_id` 0 clears an application.
Reply type_applications_method(const JsonValue& params, Session& session) {
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  std::optional<std::uint64_t> target;
  if (const JsonValue* address = params.find("address")) {
    std::uint64_t parsed = 0;
    if (!read_address(*address, parsed)) {
      return failure(kInvalidParams, "rpc.invalid_params", "address must be a number or a string");
    }
    target = parsed;
  }
  auto applications = session.project->type_applications(image_id);
  if (!applications) {
    return failure(kProjectFailed, "rpc.project_failed",
                   applications.diagnostic().code + ": " + applications.diagnostic().message);
  }
  std::vector<std::string> items;
  std::size_t matching = 0;
  for (const TypeApplication& application : applications.value()) {
    if (target.has_value() && application.address != *target) {
      continue;
    }
    ++matching;
    if (items.size() >= limit) {
      continue;
    }
    items.push_back(
        "{\"address\": " + quote(hex(application.address)) + ", \"kind\": " +
        quote(application.kind == TypeApplicationKind::DataSlot ? "data" : "prototype") +
        ", \"type_id\": " + std::to_string(application.type_id.value()) +
        ", \"source\": " + quote(type_provenance_name(application.source)) + "}");
  }
  return success("{\"count\": " + std::to_string(matching) +
                 ", \"applications\": " + join(items, "[", "]") + "}");
}

// G31-T1: drop the cached analysis and rebuild it from the project's annotations, reporting the
// outcome. Boundary writes already invalidate on their own; this forces the same rebuild on
// demand (for example after the project was edited by another process).
Reply analyze_method(Session& session) {
  if (auto error = require_image(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  session.analysis_cache.reset();
  if (auto error = ensure_analysis(session)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const AnalysisResult& analysis = *session.analysis_cache.result;
  return success("{\"status\": " + quote(analysis.partial ? "Partial" : "Complete") +
                 ", \"partial\": " + (analysis.partial ? "true" : "false") +
                 ", \"functions\": " + std::to_string(analysis.functions.size()) +
                 ", \"instructions\": " + std::to_string(analysis.instructions.size()) +
                 ", \"diagnostics\": " + diagnostics_json(analysis.diagnostics) + "}");
}

// G12-T3: the user local types the project holds for the open binary, as stored templates.
Reply local_types_list_method(const JsonValue&, Session& session) {
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  auto rows = session.project->local_types(image_id);
  if (!rows) {
    return failure(kProjectFailed, "rpc.project_failed",
                   rows.diagnostic().code + ": " + rows.diagnostic().message);
  }
  std::vector<std::string> items;
  for (const LocalType& row : rows.value()) {
    items.push_back("{\"function\": " + quote(hex(row.function_address)) + ", \"variable\": " +
                    quote_utf8(row.variable) + ", \"type\": " + quote_utf8(row.type) + "}");
  }
  return success("{\"count\": " + std::to_string(items.size()) +
                 ", \"local_types\": " + join(items, "[", "]") + "}");
}

// G12-T3: set or clear one local's type. `type` is a type-store name or a declaration snippet,
// resolved as `project local-type` resolves it; an empty type clears. Needs --allow-write.
Reply local_type_method(const JsonValue& params, Session& session) {
  if (!session.allow_write || !session.project.has_value()) {
    return write_refused("local_type", session);
  }
  std::int64_t image_id = 0;
  if (auto error = project_image(session, image_id)) {
    return failure(error->code, error->donkey_code, error->message);
  }
  const JsonValue* address_member = params.find("address");
  std::uint64_t address = 0;
  if (address_member == nullptr || !read_address(*address_member, address)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "address (the function's start) is required and must be a number or a string");
  }
  const JsonValue* variable_member = params.find("variable");
  if (variable_member == nullptr || !variable_member->is_string() ||
      variable_member->text.empty()) {
    return failure(kInvalidParams, "rpc.invalid_params", "variable must be a non-empty string");
  }
  const JsonValue* type_member = params.find("type");
  if (type_member == nullptr || !type_member->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "type must be a string: a type-store name or a declaration snippet");
  }
  std::string stored_type;
  if (!type_member->text.empty()) {
    auto images = session.project->images();
    if (!images) {
      return failure(kProjectFailed, "rpc.project_failed",
                     images.diagnostic().code + ": " + images.diagnostic().message);
    }
    const CDeclarationOptions parse_options = cdecl_options_for_images(images.value());
    auto saved = session.project->update_types([&](const TypeTable& known) -> Result<TypeTable> {
      auto resolved = resolve_local_type(type_member->text, known, parse_options);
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
      return failure(kProjectFailed, "rpc.project_failed",
                     saved.diagnostic().code + ": " + saved.diagnostic().message);
    }
  }
  auto written =
      session.project->set_local_type(image_id, address, variable_member->text, stored_type);
  if (!written) {
    return failure(kProjectFailed, "rpc.project_failed",
                   written.diagnostic().code + ": " + written.diagnostic().message);
  }
  return success("{\"method\": \"local_type\", \"address\": " + quote(hex(address)) +
                 ", \"variable\": " + quote_utf8(variable_member->text) + ", \"type\": " +
                 (stored_type.empty() ? std::string("null") : quote_utf8(stored_type)) + "}");
}

Reply dispatch(std::string_view method, const JsonValue& params, Session& session) {
  if (method == "hello") {
    return hello_method(session);
  }
  if (method == "open") {
    return open_method(params, session);
  }
  if (method == "info") {
    return info_method(params, session);
  }
  if (method == "functions") {
    return functions_method(params, session);
  }
  if (method == "strings") {
    return strings_method(params, session);
  }
  if (method == "xrefs") {
    return xrefs_method(params, session);
  }
  if (method == "disasm") {
    return disasm_method(params, session);
  }
  if (method == "callgraph") {
    return callgraph_method(params, session);
  }
  if (method == "decompile") {
    return decompile_method(params, session);
  }
  if (method == "annotations.list") {
    return annotations_list_method(params, session);
  }
  if (method == "rename") {
    return annotation_write_method(params, session, AnnotationKind::Rename, method);
  }
  if (method == "comment") {
    return annotation_write_method(params, session, AnnotationKind::Comment, method);
  }
  if (method == "type.apply") {
    return type_apply_method(params, session);
  }
  if (method == "make_code") {
    return make_code_method(params, session);
  }
  if (method == "make_data") {
    return make_data_method(params, session);
  }
  if (method == "define_string") {
    return define_string_method(params, session, false);
  }
  if (method == "define_string16") {
    return define_string_method(params, session, true);
  }
  if (method == "undefine") {
    return undefine_method(params, session);
  }
  if (method == "function_edit") {
    return function_edit_method(params, session);
  }
  if (method == "local_rename") {
    return local_rename_method(params, session);
  }
  if (method == "bookmark") {
    return annotation_write_method(params, session, AnnotationKind::Bookmark, method);
  }
  if (method == "bytes") {
    return bytes_method(params, session);
  }
  if (method == "patch.stage") {
    return patch_stage_method(params, session);
  }
  if (method == "patch.list") {
    return patch_list_method(params, session);
  }
  if (method == "patch.export") {
    return patch_export_method(params, session);
  }
  if (method == "search.bytes") {
    return search_bytes_method(params, session);
  }
  if (method == "search.immediate") {
    return search_immediate_method(params, session);
  }
  if (method == "search.text") {
    return search_text_method(params, session);
  }
  if (method == "types.list") {
    return types_list_method(params, session);
  }
  if (method == "type.applications") {
    return type_applications_method(params, session);
  }
  if (method == "analyze") {
    return analyze_method(session);
  }
  if (method == "local_types.list") {
    return local_types_list_method(params, session);
  }
  if (method == "local_type") {
    return local_type_method(params, session);
  }
  return failure(kMethodNotFound, "rpc.method_not_found", "unknown method " + quote_utf8(method));
}

// The id as it is echoed back: null when absent, a string, or the number's exact spelling.
std::string id_json(const JsonValue* id) {
  if (id == nullptr || id->is_null()) {
    return "null";
  }
  if (id->is_string()) {
    return quote_utf8(id->text);
  }
  return id->text;
}

std::string error_line(const std::string& id, const RpcError& error) {
  return "{\"jsonrpc\": \"2.0\", \"id\": " + id +
         ", \"error\": {\"code\": " + std::to_string(error.code) +
         ", \"message\": " + quote_utf8(error.message) +
         ", \"data\": {\"donkey_code\": " + quote(error.donkey_code) + "}}}";
}

std::optional<std::string> handle_request(const JsonValue& request, Session& session);

// One request line in, at most one response line out. Notifications (no id) get no response.
std::optional<std::string> handle_line(std::string_view line, Session& session) {
  JsonLimits limits;
  limits.max_bytes = kMaxMessageBytes;
  auto parsed = parse_json(line, limits);
  if (!parsed) {
    return error_line("null",
                      RpcError{kParseError, "rpc.parse",
                               parsed.diagnostic().code + ": " + parsed.diagnostic().message});
  }
  return handle_request(parsed.value(), session);
}

// One parsed request in, at most one response out. Shared by `serve` and `batch`.
std::optional<std::string> handle_request(const JsonValue& request, Session& session) {
  if (!request.is_object()) {
    return error_line(
        "null", RpcError{kInvalidRequest, "rpc.invalid_request", "a request is a JSON object"});
  }
  const JsonValue* id = request.find("id");
  const std::string id_text = id_json(id);
  const bool notification = id == nullptr;
  const JsonValue* version_member = request.find("jsonrpc");
  if (version_member == nullptr || !version_member->is_string() || version_member->text != "2.0") {
    return error_line(id_text, RpcError{kInvalidRequest, "rpc.invalid_request",
                                        "jsonrpc must be the string \"2.0\""});
  }
  const JsonValue* method = request.find("method");
  if (method == nullptr || !method->is_string()) {
    return error_line(id_text,
                      RpcError{kInvalidRequest, "rpc.invalid_request", "method must be a string"});
  }
  if (id != nullptr && !id->is_string() && !id->is_number() && !id->is_null()) {
    return error_line("null", RpcError{kInvalidRequest, "rpc.invalid_request",
                                       "id must be a string, a number or null"});
  }
  JsonValue no_params;
  no_params.kind = JsonValue::Kind::Object;
  const JsonValue* params_member = request.find("params");
  const JsonValue& params = params_member != nullptr ? *params_member : no_params;
  if (!params.is_object()) {
    if (notification) {
      return std::nullopt;
    }
    return error_line(id_text,
                      RpcError{kInvalidParams, "rpc.invalid_params", "params must be an object"});
  }

  Reply reply = dispatch(method->text, params, session);
  if (notification) {
    return std::nullopt;
  }
  if (!reply.ok) {
    return error_line(id_text, reply.error);
  }
  return "{\"jsonrpc\": \"2.0\", \"id\": " + id_text + ", \"result\": " + reply.result + "}";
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
    if (line.size() >= kMaxMessageBytes) {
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

int command_serve(const std::vector<std::string_view>& arguments) {
  Session session;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    if (argument == "--project") {
      if (i + 1 >= arguments.size()) {
        std::fprintf(stderr, "donkey-cli serve: --project needs a database path\n");
        return 2;
      }
      session.project_path = std::string(arguments[++i]);
    } else if (argument == "--allow-write") {
      session.allow_write = true;
    } else {
      std::fprintf(stderr,
                   "donkey-cli serve: unknown argument %s; requests are read from stdin, and "
                   "the options are --project <database> and --allow-write\n",
                   std::string(argument).c_str());
      return 2;
    }
  }
  if (session.allow_write && session.project_path.empty()) {
    std::fprintf(stderr, "donkey-cli serve: --allow-write needs --project <database>\n");
    return 2;
  }
  if (!session.project_path.empty()) {
    auto project = Project::open(session.project_path);
    if (!project) {
      std::fprintf(stderr, "donkey-cli serve: cannot open project %s: %s\n",
                   session.project_path.c_str(), project.diagnostic().message.c_str());
      return kExitFailure;
    }
    session.project.emplace(std::move(project.value()));
  }
  std::string line;
  while (true) {
    const ReadStatus status = read_line(line);
    if (status == ReadStatus::End) {
      break;
    }
    if (status == ReadStatus::TooLarge) {
      write_line(error_line("null", RpcError{kInvalidRequest, "rpc.too_large",
                                             "a request is larger than the 16 MiB limit"}));
      continue;
    }
    if (line.empty()) {
      continue;
    }
    if (auto response = handle_line(line, session)) {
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
    if (text.size() + count > kMaxMessageBytes) {
      std::fclose(file);
      std::fprintf(stderr, "donkey-cli batch: %s is larger than the 16 MiB limit\n", path.c_str());
      return kExitFailure;
    }
    text.append(buffer, count);
  }
  std::fclose(file);

  JsonLimits limits;
  limits.max_bytes = kMaxMessageBytes;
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
  Session session;
  std::string out = "[";
  bool first = true;
  for (const JsonValue& request : parsed.value().items) {
    auto response = handle_request(request, session);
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

}  // namespace donkey::cli

namespace donkey::cli {

std::string serve_text(std::string_view input) {
  Session session;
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
    if (line.size() > kMaxMessageBytes) {
      output += error_line("null", RpcError{kInvalidRequest, "rpc.too_large",
                                            "a request is larger than the 16 MiB limit"});
      output += '\n';
    } else if (!line.empty()) {
      if (auto response = handle_line(line, session)) {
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
