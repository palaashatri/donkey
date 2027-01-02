// The shared `donkey.rpc.v1` dispatch (G31-T2). This is the code that used
// to live inside `apps/donkey-cli/serve.cpp`, generalised over a Backend so
// the CLI transport and the desktop app's in-app script runner execute the
// identical methods against different sessions. Parameter validation and
// JSON formatting are here; session state and storage are the backend's.
//
// Slow methods (the decompile lift and the searches) check the caller's
// cancellation token and the snapshot's generation before publishing: a
// result for a superseded document, or for a stopped script, is dropped
// with `rpc.superseded` / `rpc.analysis_failed` instead of being answered
// from stale state.

#include "donkey/rpc/rpc.h"

#include <algorithm>
#include <cinttypes>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/analysis/search.h"
#include "donkey/binary/debug_info.h"
#include "donkey/core/status.h"
#include "donkey/core/version.h"
#include "donkey/ir/abi.h"
#include "donkey/ir/debug_names.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/ir_json.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/local_names.h"
#include "donkey/project/string_literals.h"

namespace donkey::rpc {
namespace {

constexpr std::uint64_t kMaxListLimit = 100000;
constexpr std::uint64_t kDefaultListLimit = 1000;
constexpr std::uint64_t kMaxInstructions = 4096;
constexpr std::uint64_t kDefaultInstructions = 64;
constexpr std::uint64_t kMaxSearchLimit = 10000;
constexpr std::uint64_t kDefaultSearchLimit = 1000;
constexpr std::uint64_t kMaxBytesRead = 4096;
constexpr std::uint64_t kDefaultBytesRead = 32;
constexpr std::uint64_t kMaxDebugMemoryRead = 4096;
constexpr std::uint64_t kDefaultDebugMemoryRead = 256;
// The string scans of define_string/define_string16 stop here, as in the desktop session.
constexpr std::uint64_t kMaxStringScan = 4096;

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

Reply failure(const RpcError& error) {
  return failure(error.code, error.donkey_code, error.message);
}

std::string hex(std::uint64_t value) {
  char buffer[24];
  std::snprintf(buffer, sizeof(buffer), "0x%" PRIx64, value);
  return buffer;
}

std::string quote(std::string_view input) {
  std::string out = "\"";
  for (const char ch : input) {
    const auto byte = static_cast<unsigned char>(ch);
    switch (ch) {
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
        if (byte < 0x20U) {
          char escaped[8];
          std::snprintf(escaped, sizeof(escaped), "\\u%04x", byte);
          out += escaped;
        } else {
          out.push_back(ch);
        }
    }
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
    if (c >= 'A' && c <= 'F') {
      return static_cast<unsigned>(c - 'A') + 10U;
    }
    return 0;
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
                    ", \"code\": " + json_quote_utf8(diagnostic.code) +
                    ", \"message\": " + json_quote_utf8(diagnostic.message) + "}");
  }
  return join(items, "[", "]");
}

std::optional<RpcError> require_image(const Snapshot& snapshot) {
  if (!snapshot.has_image) {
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

// Runs the backend's analysis, then refreshes `snapshot` from the backend so
// the reply is formatted from the post-analysis generation.
std::optional<RpcError> ensure_analysis(Backend& backend, Snapshot& snapshot,
                                        const CancellationToken& token) {
  if (auto error = backend.ensure_analysis(token)) {
    return error;
  }
  snapshot = backend.snapshot();
  return require_image(snapshot);
}

// The publish check for slow methods: a cancelled token or a superseded
// generation drops the result rather than answering from stale state.
std::optional<RpcError> check_current(const Backend& backend, const Snapshot& snapshot,
                                      const CancellationToken& token) {
  if (token.is_cancelled()) {
    return RpcError{kAnalysisFailed, "rpc.analysis_failed",
                    "the request was cancelled; its result was dropped"};
  }
  if (!backend.is_current(snapshot)) {
    return RpcError{kSuperseded, "rpc.superseded",
                    "the document changed while the request ran; its result was dropped, "
                    "retry the request"};
  }
  return std::nullopt;
}

// A write method is refused unless the backend allows writes. The CLI
// backend's reason names the missing project or flag, as it always has.
Reply write_refused(std::string_view method, const Backend& backend) {
  return failure(kWriteDisabled, "rpc.write_disabled",
                 std::string(method) + " is a write method; writes are disabled (" +
                     backend.writes_disabled_reason() + ")");
}

// The write gate shared by every write method: writes enabled, then the
// backend's annotation source available (the CLI's project image check; the
// live backend's open-document check). On success `snapshot` holds the
// pre-write view.
std::optional<Reply> write_gate(std::string_view method, Backend& backend, Snapshot& snapshot) {
  if (!backend.writes_enabled()) {
    return write_refused(method, backend);
  }
  snapshot = backend.snapshot();
  if (snapshot.annotations_error) {
    return failure(*snapshot.annotations_error);
  }
  if (!snapshot.annotations_available) {
    return failure(snapshot.annotations_unavailable.value_or(
        RpcError{kNoProject, "rpc.no_project", "this method needs a project"}));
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

Reply hello_method(const Backend& backend) {
  std::vector<std::string> names;
  for (const std::string& name : backend.methods()) {
    names.push_back(quote(name));
  }
  return success("{\"protocol\": \"donkey.rpc.v1\", \"tool\": " + quote(backend.tool_name()) +
                 ", \"tool_version\": " + quote(version()) + ", \"methods\": " +
                 join(names, "[", "]") + ", \"not_implemented\": [], \"writes\": " +
                 std::string(backend.writes_enabled() ? "\"enabled\"" : "\"disabled\"") + "}");
}

Reply open_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  const JsonValue* path = params.find("path");
  if (path == nullptr || !path->is_string() || path->text.empty()) {
    return failure(kInvalidParams, "rpc.invalid_params", "path must be a non-empty string");
  }
  if (auto error = backend.open(path->text, token)) {
    return failure(*error);
  }
  const Snapshot snapshot = backend.snapshot();
  if (!snapshot.has_image || snapshot.loaded == nullptr) {
    return failure(kOpenFailed, "rpc.open_failed", "the file could not be loaded");
  }
  const BinaryImage& image = snapshot.loaded->image;
  return success("{\"path\": " + json_quote_utf8(image.path) +
                 ", \"format\": " + quote(format_name(image.format)) +
                 ", \"architecture\": " + quote(architecture_name(image.architecture)) +
                 ", \"bits\": " + std::to_string(image.bits) +
                 ", \"endian\": " + quote(endian_name(image.endian)) + ", \"file_size\": " +
                 std::to_string(image.file_size) + ", \"sha256\": " + quote(image.sha256) +
                 ", \"sections\": " + std::to_string(image.sections.size()) +
                 ", \"symbols\": " + std::to_string(image.symbols.size()) +
                 ", \"partial\": " + (image.partial ? "true" : "false") + "}");
}

Reply info_method(const JsonValue& params, Backend& backend) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  const BinaryImage& image = snapshot.loaded->image;
  std::vector<std::string> sections;
  for (const Section& section : image.sections) {
    sections.push_back("{\"name\": " + json_quote_utf8(section.name) +
                       ", \"type\": " + json_quote_utf8(section.type) +
                       ", \"address\": " + quote(hex(section.address)) +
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
    symbols.push_back("{\"name\": " + json_quote_utf8(symbol.name) + ", \"address\": " +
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

Reply functions_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  if (snapshot.annotations_error) {
    return failure(*snapshot.annotations_error);
  }
  // Project (or live session) renames name the functions here, as they do in
  // the desktop: a rename made through `rename` is visible in the same
  // session, not only after a restart or a save.
  std::map<std::uint64_t, std::string> renames;
  if (snapshot.annotations_available) {
    for (const Annotation& row : snapshot.annotations) {
      if (row.kind == AnnotationKind::Rename) {
        renames[row.address] = row.text;
      }
    }
  }
  const AnalysisResult& analysis = *snapshot.analysis;
  std::vector<std::string> items;
  for (const Function& function : analysis.functions) {
    if (items.size() >= limit) {
      break;
    }
    const auto renamed = renames.find(function.address);
    const std::string& shown_name = renamed != renames.end() ? renamed->second : function.name;
    items.push_back("{\"name\": " + json_quote_utf8(shown_name.empty() ? "<unnamed>" : shown_name) +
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

Reply strings_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  const AnalysisResult& analysis = *snapshot.analysis;
  std::vector<std::string> items;
  for (const StringLiteral& literal : analysis.strings) {
    if (items.size() >= limit) {
      break;
    }
    items.push_back("{\"address\": " + quote(hex(literal.address)) +
                    ", \"file_offset\": " + std::to_string(literal.file_offset) +
                    ", \"mapped\": " + (literal.mapped ? "true" : "false") + ", \"encoding\": " +
                    quote(literal.encoding) + ", \"text\": " + json_quote_utf8(literal.text) + "}");
  }
  return success("{\"count\": " + std::to_string(analysis.strings.size()) +
                 ", \"strings\": " + join(items, "[", "]") + "}");
}

Reply xrefs_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  std::optional<std::uint64_t> target;
  if (const JsonValue* address = params.find("address")) {
    std::uint64_t parsed = 0;
    if (!read_address(*address, parsed)) {
      return failure(kInvalidParams, "rpc.invalid_params", "address must be a number or a string");
    }
    target = parsed;
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  std::vector<std::string> items;
  std::size_t matching = 0;
  for (const Xref& xref : snapshot.analysis->xrefs) {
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

Reply disasm_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  std::uint64_t count = 0;
  if (auto error = bounded_param(params, "count", kDefaultInstructions, kMaxInstructions, count)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  const std::vector<Instruction>& instructions = snapshot.analysis->instructions;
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
        json_quote_utf8(it->mnemonic) + ", \"operands\": " + json_quote_utf8(it->operands) +
        ", \"class\": " + quote(instruction_class_name(it->classification)) + ", \"target\": " +
        (it->direct_target.has_value() ? quote(hex(*it->direct_target)) : std::string("null")) +
        "}");
  }
  return success("{\"address\": " + quote(hex(address)) +
                 ", \"instructions\": " + join(items, "[", "]") + "}");
}

Reply callgraph_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  const CallGraph& graph = snapshot.analysis->call_graph;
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

// The one lift `decompile` and `ir` share (G31-T3): find the function, lift it, and name it
// the way `donkey-cli decompile` names it -- debug names, then the user's rename and local
// names, so a user name wins. `decompile` then formats pseudocode from it (the string
// literals it prints are a formatter option, not IR); `ir` serializes it as `donkey.ir.v1`
// JSON. The lift runs on the caller's thread (never the render thread in the desktop);
// callers publish the result only if the snapshot is still current and the token was not
// cancelled while it ran.
struct NamedLift {
  Snapshot snapshot;
  IrFunction function;
  std::string display_name;
  PseudocodeOptions pseudo_options;
  std::uint64_t address = 0;
};

std::optional<Reply> lift_for_method(const JsonValue& params, Backend& backend,
                                     const CancellationToken& token, NamedLift& out) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  const Function* function = nullptr;
  for (const Function& candidate : snapshot.analysis->functions) {
    if (candidate.address == address) {
      function = &candidate;
      break;
    }
  }
  if (function == nullptr) {
    return failure(kUnknownFunction, "rpc.unknown_function",
                   "no function starts at " + hex(address));
  }
  const LoadedBinary& loaded = *snapshot.loaded;
  LiftOptions lift_options;
  lift_options.file_bytes = loaded.data;
  lift_options.rtti = snapshot.rtti;  // names vtable call sites when the image has RTTI (G10-T3)
  auto lifted = lift_function(loaded.image, *snapshot.analysis, *function, lift_options);
  if (!lifted) {
    return failure(kAnalysisFailed, "rpc.lift_failed",
                   lifted.diagnostic().code + ": " + lifted.diagnostic().message);
  }
  // Debug names: the live session's document already carries its DWARF; the
  // CLI backend's snapshot leaves `debug_info_resolved` false and the bytes
  // are read here, as `serve` always did.
  std::optional<DebugInfo> read_info;
  const DebugInfo* debug_info = snapshot.debug_info.get();
  if (!snapshot.debug_info_resolved) {
    if (auto read = read_debug_info(loaded.image, loaded.data); read.has_value()) {
      read_info = std::move(read.value());
      debug_info = &*read_info;
    }
  }
  if (debug_info != nullptr) {
    if (const DebugFunction* named = debug_info->function_at(function->address)) {
      (void)apply_debug_parameter_names(lifted.value(), *named, *debug_info);
      (void)apply_debug_stack_names(lifted.value(), *named, *debug_info, loaded.image.architecture);
    }
  }
  // The strings the user defines for this binary print as literals (G12-T2).
  // User renames name this function in the pseudocode (G31-T1, live in
  // G31-T2), and local names are applied after the debug names, so a user
  // name wins, as in `donkey-cli decompile`.
  PseudocodeOptions pseudo_options;
  std::string display_name = function->name;
  if (snapshot.annotations_error) {
    return failure(*snapshot.annotations_error);
  }
  if (snapshot.annotations_available) {
    pseudo_options.string_literals =
        string_literals(snapshot.annotations, loaded.image, loaded.data);
    for (const Annotation& row : snapshot.annotations) {
      if (row.kind == AnnotationKind::Rename && row.address == function->address) {
        display_name = row.text;
        lifted.value().name = row.text;
        break;
      }
    }
    std::vector<UserLocalName> user_names;
    for (const LocalName& entry : snapshot.local_names) {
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
    // Stored local types (G12-T3) print after the names. A backend with no
    // project has none to apply, exactly as `donkey-cli decompile` without
    // --project skips them; any other failure is reported.
    std::vector<LocalType> stored_types;
    if (auto error = backend.local_types(stored_types)) {
      if (error->code != kNoProject) {
        return failure(*error);
      }
    } else {
      std::vector<UserLocalType> user_types;
      for (const LocalType& entry : stored_types) {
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
    }
  }
  out.snapshot = std::move(snapshot);
  out.function = std::move(lifted.value());
  out.display_name = std::move(display_name);
  out.pseudo_options = std::move(pseudo_options);
  out.address = address;
  return std::nullopt;
}

// One function's pseudocode, from the shared lift.
Reply decompile_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  NamedLift lift;
  if (auto reply = lift_for_method(params, backend, token, lift)) {
    return *reply;
  }
  if (auto error = check_current(backend, lift.snapshot, token)) {
    return failure(*error);
  }
  auto text = format_pseudocode(lift.function, lift.pseudo_options);
  if (!text) {
    return failure(kAnalysisFailed, "rpc.format_failed",
                   text.diagnostic().code + ": " + text.diagnostic().message);
  }
  std::vector<std::string> notes;
  for (const std::string& note : lift.function.notes) {
    notes.push_back(json_quote_utf8(note));
  }
  std::vector<std::string> structured_notes;
  std::set<std::string> structured_texts;
  for (const IrNote& note : lift.function.structured_notes) {
    structured_texts.insert(note.text);
    std::string item =
        "{\"code\": " + json_quote_utf8(note.code) + ", \"text\": " + json_quote_utf8(note.text);
    if (note.address.has_value()) {
      item += ", \"address\": " + quote(hex(*note.address));
    }
    item += "}";
    structured_notes.push_back(std::move(item));
  }
  for (const std::string& note : lift.function.notes) {
    if (!structured_texts.contains(note)) {
      structured_notes.push_back("{\"code\": \"note\", \"text\": " + json_quote_utf8(note) + "}");
    }
  }
  return success("{\"address\": " + quote(hex(lift.address)) +
                 ", \"name\": " + json_quote_utf8(lift.display_name) +
                 ", \"partial\": " + (lift.function.partial ? "true" : "false") +
                 ", \"notes\": " + join(notes, "[", "]") +
                 ", \"structured_notes\": " + join(structured_notes, "[", "]") +
                 ", \"pseudocode\": " + json_quote_utf8(text.value()) + "}");
}

// One function's verified IR as `donkey.ir.v1` JSON (G31-T3), from the same lift as
// `decompile`. An unknown function is `rpc.unknown_function`; a verifier failure is
// `rpc.analysis_failed` and emits nothing. A Partial function still yields its IR, with
// `partial` and `notes` verbatim.
Reply ir_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  NamedLift lift;
  if (auto reply = lift_for_method(params, backend, token, lift)) {
    return *reply;
  }
  if (auto error = check_current(backend, lift.snapshot, token)) {
    return failure(*error);
  }
  auto json = ir_to_json(lift.function);
  if (!json) {
    return failure(kAnalysisFailed, "rpc.analysis_failed",
                   json.diagnostic().code + ": " + json.diagnostic().message);
  }
  return success(std::move(json.value()));
}

// Bounded read-only IR emulation over a copy of the loaded image bytes (#259/#119).
// Never executes native code and never modifies the file or project database.
Reply emulate_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  constexpr std::size_t kMaxArgs = 16;
  constexpr std::size_t kMaxRegs = 32;
  constexpr std::uint64_t kMaxSteps = 1'000'000;
  constexpr std::uint64_t kDefaultSteps = 100'000;
  constexpr std::uint64_t kMaxHeapBytes = 16ULL * 1024ULL * 1024ULL;

  std::vector<std::uint64_t> args;
  if (const JsonValue* args_val = params.find("args")) {
    if (!args_val->is_array() || args_val->items.size() > kMaxArgs) {
      return failure(kInvalidParams, "rpc.invalid_params",
                     "args must be an array of at most 16 unsigned integers or hex strings");
    }
    args.reserve(args_val->items.size());
    for (const JsonValue& item : args_val->items) {
      std::uint64_t v = 0;
      if (!read_address(item, v)) {
        return failure(kInvalidParams, "rpc.invalid_params",
                       "each element of args must be an unsigned integer or hex string");
      }
      args.push_back(v);
    }
  }

  std::vector<IrRegisterValue> reg_presets;
  if (const JsonValue* regs_val = params.find("registers")) {
    if (!regs_val->is_object() || regs_val->keys.size() > kMaxRegs) {
      return failure(kInvalidParams, "rpc.invalid_params",
                     "registers must be an object with at most 32 register entries");
    }
    reg_presets.reserve(regs_val->keys.size());
    for (std::size_t i = 0; i < regs_val->keys.size(); ++i) {
      std::uint64_t v = 0;
      if (!read_address(regs_val->items[i], v)) {
        return failure(kInvalidParams, "rpc.invalid_params",
                       "register preset value for '" + regs_val->keys[i] +
                           "' must be an unsigned integer or hex string");
      }
      reg_presets.push_back(IrRegisterValue{regs_val->keys[i], v, 8});  // width set after the lift
    }
  }

  std::uint64_t max_steps = kDefaultSteps;
  if (auto error = bounded_param(params, "max_steps", kDefaultSteps, kMaxSteps, max_steps)) {
    return failure(*error);
  }

  bool writable_image = false;
  if (const JsonValue* wi = params.find("writable_image")) {
    if (!wi->is_bool()) {
      return failure(kInvalidParams, "rpc.invalid_params", "writable_image must be a boolean");
    }
    writable_image = wi->boolean;
  }

  std::uint64_t heap_size = 0;
  if (const JsonValue* hs = params.find("heap_size")) {
    if (!read_address(*hs, heap_size) || heap_size > kMaxHeapBytes) {
      return failure(kInvalidParams, "rpc.invalid_params",
                     "heap_size must be an integer from 0 to 16777216");
    }
  }

  NamedLift lift;
  if (auto reply = lift_for_method(params, backend, token, lift)) {
    return *reply;
  }
  if (auto error = check_current(backend, lift.snapshot, token)) {
    return failure(*error);
  }
  auto verified = verify_ir(lift.function);
  if (!verified) {
    return failure(kAnalysisFailed, "rpc.analysis_failed",
                   verified.diagnostic().code + ": " + verified.diagnostic().message);
  }

  const BinaryImage& image = lift.snapshot.loaded->image;
  IrEmulationOptions emu_opts;
  emu_opts.eval.architecture = image.architecture;
  for (IrRegisterValue& preset : reg_presets) {
    preset.width = ir_preset_width(preset.name, image.architecture);
  }
  if (image.architecture == Architecture::X86) {
    emu_opts.eval.stack_top = 0x7fff'f000ULL;  // 32-bit addresses reach only below 2^32
  }
  if (image.architecture == Architecture::AArch64) {
    emu_opts.eval.convention = IrCallingConvention::Aapcs64;
  } else if (image.architecture == Architecture::X86) {
    emu_opts.eval.convention = IrCallingConvention::Cdecl32;
  } else if (image.format == BinaryFormat::Pe) {
    emu_opts.eval.convention = IrCallingConvention::Win64;
  } else {
    emu_opts.eval.convention = IrCallingConvention::SysV64;
  }
  emu_opts.eval.max_steps = static_cast<std::size_t>(max_steps);
  emu_opts.eval.heap_size = static_cast<std::size_t>(heap_size);
  emu_opts.initial_registers = std::move(reg_presets);

  if (auto bounds =
          emulation_memory_bounds(image, emu_opts.eval.stack_size, 0, emu_opts.eval.heap_size);
      !bounds) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   bounds.diagnostic().code + ": " + bounds.diagnostic().message);
  }
  IrEvalMemory memory(image, lift.snapshot.loaded->data, writable_image);

  auto emulated = emulate_ir(lift.function, args, memory, emu_opts);
  if (!emulated) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   emulated.diagnostic().code + ": " + emulated.diagnostic().message);
  }
  if (auto error = check_current(backend, lift.snapshot, token)) {
    return failure(*error);
  }

  const IrEmulationOutcome& outcome = emulated.value();
  std::vector<std::string> regs_json;
  regs_json.reserve(outcome.registers.size());
  for (const IrRegisterValue& r : outcome.registers) {
    regs_json.push_back("{\"name\": " + json_quote_utf8(r.name) + ", \"value\": " +
                        quote(hex(r.value)) + ", \"width\": " + std::to_string(r.width) + "}");
  }
  std::vector<std::string> writes_json;
  writes_json.reserve(outcome.memory_writes.size());
  for (const IrMemoryWrite& mw : outcome.memory_writes) {
    writes_json.push_back("{\"address\": " + quote(hex(mw.address)) +
                          ", \"bytes_hex\": " + quote(raw_bytes_hex(mw.bytes)) + "}");
  }
  std::vector<std::string> notes;
  for (const std::string& note : lift.function.notes) {
    notes.push_back(json_quote_utf8(note));
  }
  std::vector<std::string> structured_notes;
  std::set<std::string> structured_texts;
  for (const IrNote& note : lift.function.structured_notes) {
    structured_texts.insert(note.text);
    std::string item =
        "{\"code\": " + json_quote_utf8(note.code) + ", \"text\": " + json_quote_utf8(note.text);
    if (note.address.has_value()) {
      item += ", \"address\": " + quote(hex(*note.address));
    }
    item += "}";
    structured_notes.push_back(std::move(item));
  }
  for (const std::string& note : lift.function.notes) {
    if (!structured_texts.contains(note)) {
      structured_notes.push_back("{\"code\": \"note\", \"text\": " + json_quote_utf8(note) + "}");
    }
  }
  const std::string ret_json =
      outcome.return_value.has_value() ? quote(hex(*outcome.return_value)) : "null";
  return success(
      "{\"address\": " + quote(hex(lift.address)) +
      ", \"name\": " + json_quote_utf8(lift.display_name) + ", \"stop\": " +
      quote(ir_emulation_stop_name(outcome.stop)) + ", \"code\": " + json_quote_utf8(outcome.code) +
      ", \"message\": " + json_quote_utf8(outcome.message) +
      ", \"steps\": " + std::to_string(outcome.steps) + ", \"return_value\": " + ret_json +
      ", \"registers\": " + join(regs_json, "[", "]") +
      ", \"memory_writes\": " + join(writes_json, "[", "]") +
      ", \"memory_writes_truncated\": " + (outcome.memory_writes_truncated ? "true" : "false") +
      ", \"partial\": " + (lift.function.partial ? "true" : "false") + ", \"notes\": " +
      join(notes, "[", "]") + ", \"structured_notes\": " + join(structured_notes, "[", "]") + "}");
}

// The annotations the backend holds for the open binary.
Reply annotations_list_method(Backend& backend) {
  const Snapshot snapshot = backend.snapshot();
  if (snapshot.annotations_error) {
    return failure(*snapshot.annotations_error);
  }
  if (!snapshot.annotations_available) {
    return failure(snapshot.annotations_unavailable.value_or(
        RpcError{kNoProject, "rpc.no_project", "this method needs a project"}));
  }
  std::vector<std::string> items;
  for (const Annotation& row : snapshot.annotations) {
    items.push_back("{\"kind\": " + quote(annotation_kind_name(row.kind)) + ", \"address\": " +
                    quote(hex(row.address)) + ", \"text\": " + json_quote_utf8(row.text) + "}");
  }
  return success("{\"count\": " + std::to_string(items.size()) +
                 ", \"annotations\": " + join(items, "[", "]") + "}");
}

Reply annotation_reply(std::string_view method, std::uint64_t address, const std::string& text) {
  return success("{\"method\": " + quote(method) + ", \"address\": " + quote(hex(address)) +
                 ", \"text\": " + json_quote_utf8(text) + "}");
}

// rename, comment and bookmark (an explicit set or clear, never the
// desktop's toggle: a script says which of the two it means).
Reply annotation_write_method(const JsonValue& params, Backend& backend, AnnotationKind kind,
                              std::string_view method) {
  Snapshot snapshot;
  if (auto refused = write_gate(method, backend, snapshot)) {
    return *refused;
  }
  (void)snapshot;
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  const JsonValue* text = params.find("text");
  if (text == nullptr || !text->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "text must be a string");
  }
  if (auto error = backend.store_annotation(kind, address, text->text)) {
    return failure(*error);
  }
  return annotation_reply(method, address, text->text);
}

// Make the address a code start (the desktop's `C`). The stored text is
// "code", the only text either backend accepts for a code start; clearing
// one is `undefine`'s job.
Reply make_code_method(const JsonValue& params, Backend& backend) {
  Snapshot snapshot;
  if (auto refused = write_gate("make_code", backend, snapshot)) {
    return *refused;
  }
  (void)snapshot;
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  if (auto error = backend.store_annotation(AnnotationKind::CodeStart, address, "code")) {
    return failure(*error);
  }
  return annotation_reply("make_code", address, "code");
}

// Make the bytes at the address data. `text` is a data-range form ("<element
// size>:<count>", "string:<bytes>" or "string16:<bytes>"), validated here by
// `parse_data_extent` and again by the backend.
Reply make_data_method(const JsonValue& params, Backend& backend) {
  Snapshot snapshot;
  if (auto refused = write_gate("make_data", backend, snapshot)) {
    return *refused;
  }
  (void)snapshot;
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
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
  if (auto error = backend.store_annotation(AnnotationKind::DataRange, address, text->text)) {
    return failure(*error);
  }
  return annotation_reply("make_data", address, text->text);
}

// Define the NUL-terminated (or UTF-16LE) string at the address as a data
// range, the desktop's `A`/`W`. The scan is the session's bounded one; no
// terminator there refuses.
Reply define_string_method(const JsonValue& params, Backend& backend, bool utf16) {
  const std::string_view method = utf16 ? "define_string16" : "define_string";
  Snapshot snapshot;
  if (auto refused = write_gate(method, backend, snapshot)) {
    return *refused;
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  const LoadedBinary& loaded = *snapshot.loaded;
  const std::optional<std::uint64_t> bytes =
      utf16 ? utf16_bytes_at(loaded, address) : string_bytes_at(loaded, address);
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
  if (auto error = backend.store_annotation(AnnotationKind::DataRange, address, text)) {
    return failure(*error);
  }
  return annotation_reply(method, address, text);
}

// Undefine at the address (the desktop's `U`), in its order: a data range
// there is cleared, else a code start there is cleared, else the decoded
// instruction there becomes that many undefined bytes (one byte when
// nothing is decoded there).
Reply undefine_method(const JsonValue& params, Backend& backend, const CancellationToken& token) {
  Snapshot snapshot;
  if (auto refused = write_gate("undefine", backend, snapshot)) {
    return *refused;
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  bool has_data_range = false;
  bool has_code_start = false;
  for (const Annotation& row : snapshot.annotations) {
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
    if (auto error = ensure_analysis(backend, snapshot, token)) {
      return failure(*error);
    }
    std::uint64_t length = 1;
    for (const Instruction& instruction : snapshot.analysis->instructions) {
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
  if (auto error = backend.store_annotation(kind, address, text)) {
    return failure(*error);
  }
  return success("{\"method\": \"undefine\", \"address\": " + quote(hex(address)) +
                 ", \"kind\": " + quote(kind_name) + ", \"text\": " + json_quote_utf8(text) + "}");
}

// Define (`define`), remove (`remove`) or clear (`clear`) a function start
// at the address.
Reply function_edit_method(const JsonValue& params, Backend& backend) {
  Snapshot snapshot;
  if (auto refused = write_gate("function_edit", backend, snapshot)) {
    return *refused;
  }
  (void)snapshot;
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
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
  if (auto error = backend.store_annotation(AnnotationKind::FunctionStart, address, text)) {
    return failure(*error);
  }
  return success("{\"method\": \"function_edit\", \"address\": " + quote(hex(address)) +
                 ", \"action\": " + json_quote_utf8(action->text) +
                 ", \"text\": " + json_quote_utf8(text) + "}");
}

// Rename one local of one function. The function is `function` (the
// `address` spelling is accepted too); `variable` is the local's key; an
// empty `name` clears it. The key and the name are checked as the desktop
// session checks them, so a keyword refuses here, at the write.
Reply local_rename_method(const JsonValue& params, Backend& backend) {
  Snapshot snapshot;
  if (auto refused = write_gate("local_rename", backend, snapshot)) {
    return *refused;
  }
  (void)snapshot;
  std::uint64_t function_address = 0;
  if (params.find("function") != nullptr) {
    if (auto error = address_param(params, "function", function_address)) {
      return failure(*error);
    }
  } else if (auto error = address_param(params, "address", function_address)) {
    return failure(*error);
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
    return failure(
        kInvalidParams, "rpc.invalid_params",
        "variable must be arg:<index>, frame:<base register>:<offset> or reg:<register>");
  }
  if (!name->text.empty() && !user_local_name_usable(name->text)) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "name must be a C identifier that is not a keyword, at most 128 bytes");
  }
  if (auto error = backend.set_local_name(function_address, variable->text, name->text)) {
    return failure(*error);
  }
  return success("{\"method\": \"local_rename\", \"function\": " + quote(hex(function_address)) +
                 ", \"variable\": " + json_quote_utf8(variable->text) +
                 ", \"name\": " + json_quote_utf8(name->text) + "}");
}

// Applies a stored type to an address as a function prototype or as a data
// slot (CLI backend; the live backend has no type store -- see Backend).
Reply type_apply_method(const JsonValue& params, Backend& backend) {
  if (!backend.writes_enabled()) {
    return write_refused("type.apply", backend);
  }
  Snapshot snapshot = backend.snapshot();
  if (snapshot.annotations_error) {
    return failure(*snapshot.annotations_error);
  }
  if (!snapshot.annotations_available) {
    return failure(snapshot.annotations_unavailable.value_or(
        RpcError{kNoProject, "rpc.no_project", "this method needs a project"}));
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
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
  if (auto error = backend.set_type_application(kind, address, TypeId(type_id))) {
    return failure(*error);
  }
  return success("{\"method\": \"type.apply\", \"address\": " + quote(hex(address)) +
                 ", \"type_id\": " + std::to_string(type_id) + ", \"kind\": " +
                 quote(kind == TypeApplicationKind::DataSlot ? "data" : "prototype") + "}");
}

// The user local types the project holds for the open binary, as stored
// templates (G12-T3).
Reply local_types_list_method(Backend& backend) {
  std::vector<LocalType> rows;
  if (auto error = backend.local_types(rows)) {
    return failure(*error);
  }
  std::vector<std::string> items;
  for (const LocalType& row : rows) {
    items.push_back("{\"function\": " + quote(hex(row.function_address)) +
                    ", \"variable\": " + json_quote_utf8(row.variable) +
                    ", \"type\": " + json_quote_utf8(row.type) + "}");
  }
  return success("{\"count\": " + std::to_string(items.size()) +
                 ", \"local_types\": " + join(items, "[", "]") + "}");
}

// Set or clear one local's type (G12-T3). `type` is a type-store name or a
// declaration snippet, resolved by the backend as `project local-type`
// resolves it; an empty type clears. Needs a writable backend.
Reply local_type_method(const JsonValue& params, Backend& backend) {
  Snapshot snapshot;
  if (auto refused = write_gate("local_type", backend, snapshot)) {
    return *refused;
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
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
  if (auto error =
          backend.set_local_type(address, variable_member->text, type_member->text, stored_type)) {
    return failure(*error);
  }
  return success("{\"method\": \"local_type\", \"address\": " + quote(hex(address)) +
                 ", \"variable\": " + json_quote_utf8(variable_member->text) + ", \"type\": " +
                 (stored_type.empty() ? std::string("null") : json_quote_utf8(stored_type)) + "}");
}

// The file bytes at an address (the read `patch.stage` checks its originals against).
Reply bytes_method(const JsonValue& params, Backend& backend) {
  const Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  std::uint64_t count = 0;
  if (auto error = bounded_param(params, "count", kDefaultBytesRead, kMaxBytesRead, count)) {
    return failure(*error);
  }
  const LoadedBinary& loaded = *snapshot.loaded;
  const std::optional<FileLocation> location = file_location_of(loaded.image, address);
  if (!location) {
    return failure(kNotFound, "rpc.not_found", "no file-backed byte at " + hex(address));
  }
  const std::span<const std::byte> file = loaded.data.span();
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

// Stage one patch on the backend's PatchManager and apply it to the
// backend's copy of the file, so the original bytes are checked here and
// only an applied patch reaches `patch.export`. A wrong `original` refuses
// with `rpc.patch_failed` and stages nothing.
Reply patch_stage_method(const JsonValue& params, Backend& backend) {
  if (!backend.writes_enabled()) {
    return write_refused("patch.stage", backend);
  }
  const Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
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
  const LoadedBinary& loaded = *snapshot.loaded;
  const std::optional<FileLocation> location = file_location_of(loaded.image, address);
  if (!location) {
    return failure(kNotFound, "rpc.not_found", "no file-backed byte at " + hex(address));
  }
  if (replacement.size() > location->remaining) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   "replacement extends past the mapped bytes at " + hex(address));
  }
  const std::span<const std::byte> file = loaded.data.span();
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
  backend.prepare_patches();
  PatchManager& patches = backend.patches();
  std::optional<std::vector<std::uint8_t>>& patch_bytes = backend.patch_bytes();
  if (!patch_bytes.has_value()) {
    std::vector<std::uint8_t> copy;
    copy.reserve(file.size());
    for (const std::byte byte : file) {
      copy.push_back(std::to_integer<std::uint8_t>(byte));
    }
    patch_bytes = std::move(copy);
  }
  auto staged = patches.stage_patch(location->offset, actual, replacement, comment, "", address);
  if (!staged) {
    return failure(kPatchFailed, "rpc.patch_failed",
                   staged.diagnostic().code + ": " + staged.diagnostic().message);
  }
  auto applied = patches.apply_patch(staged.value(), *patch_bytes);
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

// Every patch staged in this backend session, applied or not.
Reply patch_list_method(Backend& backend) {
  const Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  backend.prepare_patches();
  std::vector<std::string> items;
  for (const PatchEntry& entry : backend.patches().history()) {
    items.push_back(
        "{\"id\": " + std::to_string(entry.id) +
        ", \"file_offset\": " + std::to_string(entry.file_offset) + ", \"virtual_address\": " +
        (entry.virtual_address ? quote(hex(*entry.virtual_address)) : std::string("null")) +
        ", \"original\": " + quote(raw_bytes_hex(entry.original_bytes)) +
        ", \"replacement\": " + quote(raw_bytes_hex(entry.replacement_bytes)) + ", \"comment\": " +
        json_quote_utf8(entry.comment) + ", \"applied\": " + (entry.applied ? "true" : "false") +
        ", \"reverted\": " + (entry.reverted ? "true" : "false") + "}");
  }
  return success("{\"count\": " + std::to_string(items.size()) +
                 ", \"patches\": " + join(items, "[", "]") + "}");
}

// Write the patched binary to a new file. The PatchManager refuses to
// overwrite the open binary unless `force` is true, and checks each applied
// patch's original bytes against the source it reads; only the new file is
// written.
Reply patch_export_method(const JsonValue& params, Backend& backend) {
  if (!backend.writes_enabled()) {
    return write_refused("patch.export", backend);
  }
  const Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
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
  backend.prepare_patches();
  auto exported =
      backend.patches().export_patched_binary(snapshot.loaded->image.path, path->text, force);
  if (!exported) {
    return failure(kPatchFailed, "rpc.patch_failed",
                   exported.diagnostic().code + ": " + exported.diagnostic().message);
  }
  std::vector<std::string> warnings;
  for (const std::string& warning : exported.value().warnings) {
    warnings.push_back(json_quote_utf8(warning));
  }
  return success(
      "{\"method\": \"patch.export\", \"path\": " + json_quote_utf8(exported.value().path) +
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

// The core searches, bounded by `limit` (at most 10000 hits, as in the
// desktop), run on the caller's thread with its token and published only if
// the snapshot is still current.
Reply search_bytes_method(const JsonValue& params, Backend& backend,
                          const CancellationToken& token) {
  const Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  const JsonValue* pattern = params.find("pattern");
  if (pattern == nullptr || !pattern->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "pattern must be a string");
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultSearchLimit, kMaxSearchLimit, limit)) {
    return failure(*error);
  }
  SearchOptions options;
  options.max_hits = static_cast<std::size_t>(limit);
  auto hits = search_bytes(snapshot.loaded->image, snapshot.loaded->data.span(), pattern->text,
                           options, token);
  if (!hits) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   hits.diagnostic().code + ": " + hits.diagnostic().message);
  }
  if (hits.value().cancelled) {
    return failure(kAnalysisFailed, "rpc.analysis_failed",
                   "the search was cancelled; its result was dropped");
  }
  if (auto error = check_current(backend, snapshot, token)) {
    return failure(*error);
  }
  return search_reply(hits.value());
}

Reply search_immediate_method(const JsonValue& params, Backend& backend,
                              const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  std::uint64_t value = 0;
  if (auto error = address_param(params, "value", value)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultSearchLimit, kMaxSearchLimit, limit)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  SearchOptions options;
  options.max_hits = static_cast<std::size_t>(limit);
  auto hits = search_immediate(snapshot.analysis->instructions, value, options, token);
  if (!hits) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   hits.diagnostic().code + ": " + hits.diagnostic().message);
  }
  if (hits.value().cancelled) {
    return failure(kAnalysisFailed, "rpc.analysis_failed",
                   "the search was cancelled; its result was dropped");
  }
  if (auto error = check_current(backend, snapshot, token)) {
    return failure(*error);
  }
  return search_reply(hits.value());
}

Reply search_text_method(const JsonValue& params, Backend& backend,
                         const CancellationToken& token) {
  Snapshot snapshot = backend.snapshot();
  if (auto error = require_image(snapshot)) {
    return failure(*error);
  }
  const JsonValue* pattern = params.find("pattern");
  if (pattern == nullptr || !pattern->is_string()) {
    return failure(kInvalidParams, "rpc.invalid_params", "pattern must be a string");
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultSearchLimit, kMaxSearchLimit, limit)) {
    return failure(*error);
  }
  if (auto error = ensure_analysis(backend, snapshot, token)) {
    return failure(*error);
  }
  SearchOptions options;
  options.max_hits = static_cast<std::size_t>(limit);
  auto hits = search_text(snapshot.analysis->instructions, pattern->text, options, token);
  if (!hits) {
    return failure(kInvalidParams, "rpc.invalid_params",
                   hits.diagnostic().code + ": " + hits.diagnostic().message);
  }
  if (hits.value().cancelled) {
    return failure(kAnalysisFailed, "rpc.analysis_failed",
                   "the search was cancelled; its result was dropped");
  }
  if (auto error = check_current(backend, snapshot, token)) {
    return failure(*error);
  }
  return search_reply(hits.value());
}

// Every type in the project's store. Types belong to the project, not to one
// image, so no binary need be open; a project is still required.
Reply types_list_method(const JsonValue& params, Backend& backend) {
  TypeTable table;
  if (auto error = backend.types_table(table)) {
    return failure(*error);
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  const std::vector<TypeDefinition> types = table.list();
  std::vector<std::string> items;
  for (const TypeDefinition& type : types) {
    if (items.size() >= limit) {
      break;
    }
    items.push_back("{\"id\": " + std::to_string(type.id.value()) + ", \"name\": " +
                    json_quote_utf8(type.name) + ", \"kind\": " + quote(type_kind_name(type.kind)) +
                    ", \"provenance\": " + quote(type_provenance_name(type.provenance)) +
                    ", \"size\": " + std::to_string(type.size) +
                    ", \"signed\": " + (type.is_signed ? "true" : "false") +
                    ", \"count\": " + std::to_string(type.count) +
                    ", \"target\": " + std::to_string(type.target.value()) +
                    ", \"variadic\": " + (type.variadic ? "true" : "false") +
                    ", \"library\": " + std::to_string(type.library) + ", \"declaration\": " +
                    json_quote_utf8(c_declaration(table, type.id, "")) + "}");
  }
  return success("{\"count\": " + std::to_string(types.size()) +
                 ", \"types\": " + join(items, "[", "]") + "}");
}

// The type applications the project holds for the open binary, optionally
// filtered to one address. This is the read-back of `type.apply`; applying
// `type_id` 0 clears an application.
Reply type_applications_method(const JsonValue& params, Backend& backend) {
  const Snapshot snapshot = backend.snapshot();
  if (snapshot.annotations_error) {
    return failure(*snapshot.annotations_error);
  }
  if (!snapshot.annotations_available) {
    return failure(snapshot.annotations_unavailable.value_or(
        RpcError{kNoProject, "rpc.no_project", "this method needs a project"}));
  }
  std::uint64_t limit = 0;
  if (auto error = bounded_param(params, "limit", kDefaultListLimit, kMaxListLimit, limit)) {
    return failure(*error);
  }
  std::optional<std::uint64_t> target;
  if (const JsonValue* address = params.find("address")) {
    std::uint64_t parsed = 0;
    if (!read_address(*address, parsed)) {
      return failure(kInvalidParams, "rpc.invalid_params", "address must be a number or a string");
    }
    target = parsed;
  }
  std::vector<TypeApplication> applications;
  if (auto error = backend.type_applications(applications)) {
    return failure(*error);
  }
  std::vector<std::string> items;
  std::size_t matching = 0;
  for (const TypeApplication& application : applications) {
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

// Drop the cached analysis and rebuild it from the current annotations,
// reporting the outcome. Boundary writes already invalidate on their own;
// this forces the same rebuild on demand.
Reply analyze_method(Backend& backend, const CancellationToken& token) {
  const Snapshot before = backend.snapshot();
  if (auto error = require_image(before)) {
    return failure(*error);
  }
  if (auto error = backend.reanalyze(token)) {
    return failure(*error);
  }
  const Snapshot snapshot = backend.snapshot();
  if (!snapshot.analysis) {
    return failure(kAnalysisFailed, "rpc.analysis_failed", "the analysis produced no result");
  }
  const AnalysisResult& analysis = *snapshot.analysis;
  return success("{\"status\": " + quote(analysis.partial ? "Partial" : "Complete") +
                 ", \"partial\": " + (analysis.partial ? "true" : "false") +
                 ", \"functions\": " + std::to_string(analysis.functions.size()) +
                 ", \"instructions\": " + std::to_string(analysis.instructions.size()) +
                 ", \"diagnostics\": " + diagnostics_json(analysis.diagnostics) + "}");
}

// --- Live-only namespaces (G31-T2). The CLI backend answers every one of
// these with `rpc.method_not_found` through the Backend defaults; the live
// backend queues them for the render thread. ---

Reply ui_navigate_method(const JsonValue& params, Backend& backend,
                         const CancellationToken& token) {
  std::uint64_t address = 0;
  if (auto error = address_param(params, "address", address)) {
    return failure(*error);
  }
  if (auto error = backend.ui_navigate(address, token)) {
    return failure(*error);
  }
  return success("{\"method\": \"ui.navigate\", \"address\": " + quote(hex(address)) +
                 ", \"queued\": true}");
}

Reply ui_back_method(Backend& backend, const CancellationToken& token) {
  if (auto error = backend.ui_back(token)) {
    return failure(*error);
  }
  return success("{\"method\": \"ui.back\", \"queued\": true}");
}

Reply ui_forward_method(Backend& backend, const CancellationToken& token) {
  if (auto error = backend.ui_forward(token)) {
    return failure(*error);
  }
  return success("{\"method\": \"ui.forward\", \"queued\": true}");
}

std::string debug_state_fields(const Backend& backend) {
  const std::optional<debug::DebugSnapshot> snapshot = backend.debug_snapshot();
  if (!snapshot.has_value()) {
    return "";
  }
  return ", \"state\": " + quote(debug::session_state_name(snapshot->state)) +
         ", \"revision\": " + std::to_string(snapshot->revision) +
         ", \"busy\": " + std::string(snapshot->busy ? "true" : "false");
}

Reply debug_status_method(Backend& backend) {
  if (!backend.has_debug()) {
    return failure(Backend::method_not_found("debug.status"));
  }
  const debug::DebugSnapshot snapshot = backend.debug_snapshot().value_or(debug::DebugSnapshot{});
  std::vector<std::string> breakpoints;
  for (const std::uint64_t address : snapshot.breakpoints) {
    breakpoints.push_back(quote(hex(address)));
  }
  return success(
      "{\"method\": \"debug.status\", \"state\": " +
      quote(debug::session_state_name(snapshot.state)) +
      ", \"revision\": " + std::to_string(snapshot.revision) +
      ", \"busy\": " + std::string(snapshot.busy ? "true" : "false") + ", \"static_pc\": " +
      quote(hex(snapshot.static_pc)) + ", \"message\": " + json_quote_utf8(snapshot.message) +
      ", \"breakpoints\": " + join(breakpoints, "[", "]") +
      ", \"capabilities\": {\"can_launch\": " +
      std::string(snapshot.capabilities.can_launch ? "true" : "false") +
      ", \"can_attach\": " + std::string(snapshot.capabilities.can_attach ? "true" : "false") +
      ", \"can_step\": " + std::string(snapshot.capabilities.can_step ? "true" : "false") +
      ", \"can_read_memory\": " +
      std::string(snapshot.capabilities.can_read_memory ? "true" : "false") + "}}");
}

Reply debug_launch_method(const JsonValue& params, Backend& backend) {
  std::vector<std::string> arguments;
  if (const JsonValue* member = params.find("arguments")) {
    if (member->is_string()) {
      // A space-separated string, split as the debugger modal's field is.
      std::string word;
      for (const char c : member->text) {
        if (c == ' ' || c == '\t') {
          if (!word.empty()) {
            arguments.push_back(word);
            word.clear();
          }
        } else {
          word.push_back(c);
        }
      }
      if (!word.empty()) {
        arguments.push_back(word);
      }
    } else if (member->is_array()) {
      for (const JsonValue& item : member->items) {
        if (!item.is_string()) {
          return failure(kInvalidParams, "rpc.invalid_params",
                         "arguments must be a string or an array of strings");
        }
        arguments.push_back(item.text);
      }
    } else {
      return failure(kInvalidParams, "rpc.invalid_params",
                     "arguments must be a string or an array of strings");
    }
  }
  if (auto error = backend.debug_launch(arguments)) {
    return failure(*error);
  }
  // Queued only: the launch itself happens when the user confirms the
  // existing consent modal on the render thread. A script can never launch
  // a program under the debugger by itself.
  return success("{\"method\": \"debug.launch\", \"queued\": true, \"consent\": \"required\"" +
                 debug_state_fields(backend) + "}");
}

Reply debug_command_method(std::string_view method, Backend& backend, std::string_view command,
                           std::uint64_t address, std::uint64_t size) {
  if (auto error = backend.debug_command(command, address, size)) {
    return failure(*error);
  }
  return success("{\"method\": " + quote(method) + ", \"queued\": true" +
                 debug_state_fields(backend) + "}");
}

Reply dispatch(std::string_view method, const JsonValue& params, Backend& backend,
               const CancellationToken& token) {
  if (method == "hello") {
    return hello_method(backend);
  }
  if (method == "open") {
    return open_method(params, backend, token);
  }
  if (method == "info") {
    return info_method(params, backend);
  }
  if (method == "functions") {
    return functions_method(params, backend, token);
  }
  if (method == "strings") {
    return strings_method(params, backend, token);
  }
  if (method == "xrefs") {
    return xrefs_method(params, backend, token);
  }
  if (method == "disasm") {
    return disasm_method(params, backend, token);
  }
  if (method == "callgraph") {
    return callgraph_method(params, backend, token);
  }
  if (method == "decompile") {
    return decompile_method(params, backend, token);
  }
  if (method == "ir") {
    return ir_method(params, backend, token);
  }
  if (method == "emulate") {
    return emulate_method(params, backend, token);
  }
  if (method == "annotations.list") {
    return annotations_list_method(backend);
  }
  if (method == "rename") {
    return annotation_write_method(params, backend, AnnotationKind::Rename, method);
  }
  if (method == "comment") {
    return annotation_write_method(params, backend, AnnotationKind::Comment, method);
  }
  if (method == "type.apply") {
    return type_apply_method(params, backend);
  }
  if (method == "local_types.list") {
    return local_types_list_method(backend);
  }
  if (method == "local_type") {
    return local_type_method(params, backend);
  }
  if (method == "make_code") {
    return make_code_method(params, backend);
  }
  if (method == "make_data") {
    return make_data_method(params, backend);
  }
  if (method == "define_string") {
    return define_string_method(params, backend, false);
  }
  if (method == "define_string16") {
    return define_string_method(params, backend, true);
  }
  if (method == "undefine") {
    return undefine_method(params, backend, token);
  }
  if (method == "function_edit") {
    return function_edit_method(params, backend);
  }
  if (method == "local_rename") {
    return local_rename_method(params, backend);
  }
  if (method == "bookmark") {
    return annotation_write_method(params, backend, AnnotationKind::Bookmark, method);
  }
  if (method == "bytes") {
    return bytes_method(params, backend);
  }
  if (method == "patch.stage") {
    return patch_stage_method(params, backend);
  }
  if (method == "patch.list") {
    return patch_list_method(backend);
  }
  if (method == "patch.export") {
    return patch_export_method(params, backend);
  }
  if (method == "search.bytes") {
    return search_bytes_method(params, backend, token);
  }
  if (method == "search.immediate") {
    return search_immediate_method(params, backend, token);
  }
  if (method == "search.text") {
    return search_text_method(params, backend, token);
  }
  if (method == "types.list") {
    return types_list_method(params, backend);
  }
  if (method == "type.applications") {
    return type_applications_method(params, backend);
  }
  if (method == "analyze") {
    return analyze_method(backend, token);
  }
  if (method == "ui.navigate") {
    return ui_navigate_method(params, backend, token);
  }
  if (method == "ui.back") {
    return ui_back_method(backend, token);
  }
  if (method == "ui.forward") {
    return ui_forward_method(backend, token);
  }
  if (method == "debug.status") {
    return debug_status_method(backend);
  }
  if (method == "debug.launch") {
    return debug_launch_method(params, backend);
  }
  if (method == "debug.continue") {
    return debug_command_method(method, backend, "continue", 0, 0);
  }
  if (method == "debug.step_into") {
    return debug_command_method(method, backend, "step_into", 0, 0);
  }
  if (method == "debug.step_over") {
    return debug_command_method(method, backend, "step_over", 0, 0);
  }
  if (method == "debug.step_out") {
    return debug_command_method(method, backend, "step_out", 0, 0);
  }
  if (method == "debug.pause") {
    return debug_command_method(method, backend, "pause", 0, 0);
  }
  if (method == "debug.terminate") {
    return debug_command_method(method, backend, "terminate", 0, 0);
  }
  if (method == "debug.detach") {
    return debug_command_method(method, backend, "detach", 0, 0);
  }
  if (method == "debug.breakpoint") {
    std::uint64_t address = 0;
    if (auto error = address_param(params, "address", address)) {
      return failure(*error);
    }
    return debug_command_method(method, backend, "breakpoint", address, 0);
  }
  if (method == "debug.memory") {
    std::uint64_t address = 0;
    if (auto error = address_param(params, "address", address)) {
      return failure(*error);
    }
    std::uint64_t count = 0;
    if (auto error =
            bounded_param(params, "count", kDefaultDebugMemoryRead, kMaxDebugMemoryRead, count)) {
      return failure(*error);
    }
    return debug_command_method(method, backend, "read_memory", address, count);
  }
  return failure(Backend::method_not_found(method));
}

// The id as it is echoed back: null when absent, a string, or the number's exact spelling.
std::string id_json(const JsonValue* id) {
  if (id == nullptr || id->is_null()) {
    return "null";
  }
  if (id->is_string()) {
    return json_quote_utf8(id->text);
  }
  return id->text;
}

std::string error_line(const std::string& id, const RpcError& error) {
  return "{\"jsonrpc\": \"2.0\", \"id\": " + id +
         ", \"error\": {\"code\": " + std::to_string(error.code) +
         ", \"message\": " + json_quote_utf8(error.message) +
         ", \"data\": {\"donkey_code\": " + quote(error.donkey_code) + "}}}";
}

}  // namespace

const std::vector<std::string>& cli_method_names() {
  static const std::vector<std::string> kNames = {
      "hello",
      "open",
      "info",
      "functions",
      "strings",
      "xrefs",
      "disasm",
      "callgraph",
      "decompile",
      "ir",
      "emulate",
      "annotations.list",
      "local_types.list",
      "rename",
      "comment",
      "type.apply",
      "make_code",
      "make_data",
      "define_string",
      "define_string16",
      "undefine",
      "function_edit",
      "local_rename",
      "bookmark",
      "bytes",
      "patch.stage",
      "patch.list",
      "patch.export",
      "search.bytes",
      "search.immediate",
      "search.text",
      "types.list",
      "type.applications",
      "local_type",
      "analyze",
  };
  return kNames;
}

void PendingUiActions::push(PendingUiAction action) {
  std::lock_guard<std::mutex> lock(mutex_);
  queue_.push_back(std::move(action));
}

std::vector<PendingUiAction> PendingUiActions::drain() {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<PendingUiAction> drained(queue_.begin(), queue_.end());
  queue_.clear();
  return drained;
}

std::size_t PendingUiActions::size() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return queue_.size();
}

// One request line in, at most one response line out. Notifications (no id) get no response.
std::optional<std::string> handle_line(std::string_view line, Backend& backend,
                                       const CancellationToken& token) {
  JsonLimits limits;
  limits.max_bytes = kMaxMessageBytes;
  auto parsed = parse_json(line, limits);
  if (!parsed) {
    return error_line("null",
                      RpcError{kParseError, "rpc.parse",
                               parsed.diagnostic().code + ": " + parsed.diagnostic().message});
  }
  return handle_request(parsed.value(), backend, token);
}

// One parsed request in, at most one response out. Shared by every transport.
std::optional<std::string> handle_request(const JsonValue& request, Backend& backend,
                                          const CancellationToken& token) {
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

  Reply reply = dispatch(method->text, params, backend, token);
  if (notification) {
    return std::nullopt;
  }
  if (!reply.ok) {
    return error_line(id_text, reply.error);
  }
  return "{\"jsonrpc\": \"2.0\", \"id\": " + id_text + ", \"result\": " + reply.result + "}";
}

}  // namespace donkey::rpc
