#include "commands.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cinttypes>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <cerrno>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/coverage.h"
#include "donkey/analysis/diff.h"
#include "donkey/analysis/link_calls.h"
#include "donkey/analysis/report_export.h"
#include "donkey/analysis/signature_gen.h"
#include "donkey/analysis/signatures.h"
#include "donkey/binary/archive.h"
#include "donkey/binary/core.h"
#include "donkey/binary/debug_info.h"
#include "donkey/binary/demangle.h"
#include "donkey/binary/dwarf_line.h"
#include "donkey/binary/dyld_cache.h"
#include "donkey/binary/firmware.h"
#include "donkey/binary/gobuildinfo.h"
#include "donkey/binary/image.h"
#include "donkey/binary/link.h"
#include "donkey/binary/minidump.h"
#include "donkey/binary/rtti.h"
#include "donkey/binary/separate_debug.h"
#include "donkey/binary/svd.h"
#include "donkey/core/checked.h"
#include "donkey/core/sha256.h"
#include "donkey/core/status.h"
#include "donkey/core/version.h"
#include "donkey/debug/condition.h"
#include "donkey/debug/debug.h"
#include "donkey/debug/emulate_start.h"
#include "donkey/debug/gdb_remote.h"
#include "donkey/decode/decode.h"
#include "donkey/ir/debug_names.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/local_names.h"
#include "donkey/patch/patch.h"
#include "donkey/plugin/plugin.h"
#include "donkey/project/carry.h"
#include "donkey/project/cdecl.h"
#include "donkey/project/interchange.h"
#include "donkey/project/local_types.h"
#include "donkey/project/project.h"
#include "donkey/project/string_literals.h"
#include "donkey/project/symbol_export.h"
#include "donkey/project/typelib.h"
#include "donkey/project/typelib_apply.h"
#include "donkey/project/typelib_gen.h"
#include "donkey/project/types.h"
#include "json.h"

namespace donkey::cli {
namespace {

constexpr int kExitOk = 0;
constexpr int kExitFailure = 1;
constexpr int kExitUsage = 2;
constexpr std::size_t kMaxDisassemblyCount = 100000;
/// Whole-file caps for the text inputs a load flag reads before loading
/// (G30-T3): the user memory map and the user-supplied CMSIS-SVD file.
constexpr std::uint64_t kMaxMemoryMapBytes = 1ULL << 20;
constexpr std::uint64_t kMaxSvdBytes = 16ULL << 20;

/// A load flag that reads and parses a file before loading (`--memory-map`,
/// `--svd`) reports its library diagnostic through here, so the caller's
/// `flag_error` usage path can still print the `fwmap.`/`svd.` code.
thread_local std::optional<Diagnostic> load_flag_diagnostic;

bool parse_u64(std::string_view text, std::uint64_t& out) {
  int base = 10;
  if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
    text.remove_prefix(2);
  }
  if (text.empty()) {
    return false;
  }
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, out, base);
  return result.ec == std::errc() && result.ptr == end;
}

int fail(const Diagnostic& diagnostic) {
  std::fprintf(stderr, "error [%s]: %s", diagnostic.code.c_str(), diagnostic.message.c_str());
  if (diagnostic.offset.has_value()) {
    std::fprintf(stderr, " (at file offset 0x%" PRIx64 ")", *diagnostic.offset);
  }
  std::fprintf(stderr, "\n");
  return kExitFailure;
}

int usage_error(const char* message) {
  std::fprintf(stderr, "donkey-cli: %s\n", message);
  return kExitUsage;
}

int report_flag_error(const char* message) {
  if (load_flag_diagnostic.has_value()) {
    const Diagnostic diagnostic = load_flag_diagnostic.value();
    load_flag_diagnostic.reset();
    return fail(diagnostic);
  }
  return usage_error(message);
}

/// Reads a whole regular file of at most `cap` bytes. False with `diagnostic`
/// set when the file cannot be opened, sized or read, or exceeds the cap.
bool read_whole_file_capped(const std::string& path, std::uint64_t cap, std::vector<std::byte>& out,
                            Diagnostic& diagnostic, const char* too_large_code,
                            const char* read_code, const char* what) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    diagnostic = Diagnostic::make(Status::InvalidInput, read_code,
                                  std::string("could not open the ") + what + " file");
    return false;
  }
  const std::streampos end = file.tellg();
  if (end < 0) {
    diagnostic = Diagnostic::make(Status::InvalidInput, read_code,
                                  std::string("could not determine the ") + what + " file size");
    return false;
  }
  const auto size = static_cast<std::uint64_t>(end);
  if (size > cap) {
    diagnostic = Diagnostic::make(Status::ResourceLimit, too_large_code,
                                  std::string("the ") + what + " file exceeds the size limit");
    return false;
  }
  out.resize(static_cast<std::size_t>(size));
  if (size == 0) {
    return true;
  }
  file.seekg(0, std::ios::beg);
  file.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(size));
  if (!file || static_cast<std::uint64_t>(file.gcount()) != size) {
    diagnostic = Diagnostic::make(Status::InvalidInput, read_code,
                                  std::string("could not read the whole ") + what + " file");
    return false;
  }
  return true;
}

bool take_value(const std::vector<std::string_view>& arguments, std::size_t& index,
                std::string_view& value) {
  if (index + 1 >= arguments.size()) {
    return false;
  }
  value = arguments[++index];
  return true;
}

std::string permissions(bool readable, bool writable, bool executable) {
  std::string out = "---";
  out[0] = readable ? 'r' : '-';
  out[1] = writable ? 'w' : '-';
  out[2] = executable ? 'x' : '-';
  return out;
}

std::string display_name(const std::string& name) {
  return name.empty() ? "<unnamed>" : name;
}

struct InfoOptions {
  std::string path;
  bool json = false;
  std::size_t max_symbols = 10000;
  LoadOptions load_options;
};

struct DisasmOptions {
  std::string path;
  std::string section;
  bool json = false;
  std::optional<std::uint64_t> address;
  std::size_t count = 64;
  LoadOptions load_options;
};

/// The default cap of `decompile` without --function (see --max-functions).
constexpr std::size_t kDefaultMaxDecompiledFunctions = 1000;

struct AnalysisRequest {
  std::string path;
  bool json = false;
  std::optional<std::uint64_t> address;
  std::size_t max_instructions = 1000000;
  std::size_t max_strings = 100000;
  std::size_t min_string_length = 4;
  std::size_t max_items = 1000;
  /// Whole-binary decompile output is capped at this many functions; --max-functions raises it.
  std::size_t max_functions = kDefaultMaxDecompiledFunctions;
  /// decompile --json --no-pseudocode: each function's status, notes and structure without its
  /// text and source map (G20-T2: the R1 measurement reads only those).
  bool no_pseudocode = false;
  std::vector<std::uint64_t> function_starts;
  /// A project whose saved local names are applied to the decompiled output (G12-T3).
  std::string project_path;
  LoadOptions load_options;
};

/// Where the analysis looks for an ELF image's libraries (--sysroot, --library-path, G24-T3).
/// One command runs per process, so the flags set it once for every analysis that command does.
ElfLibrarySearch& library_search() {
  static ElfLibrarySearch search;
  return search;
}

/// Analysis options with the command line's library search.
AnalysisOptions analysis_options() {
  AnalysisOptions options;
  options.library_search = library_search();
  return options;
}

bool try_parse_load_flag(const std::vector<std::string_view>& arguments, std::size_t& index,
                         LoadOptions& options, const char*& error_message) {
  load_flag_diagnostic.reset();
  const std::string_view argument = arguments[index];
  if (argument == "--isolate") {
    options.isolate = true;
    return true;
  }
  if (argument == "--sysroot" || argument == "--library-path" || argument == "--program") {
    std::string_view value;
    // A directory that starts with `-` is spelled `./-name`, so a following option is never
    // taken for the directory.
    if (index + 1 >= arguments.size() || arguments[index + 1].empty() ||
        arguments[index + 1].front() == '-' || !take_value(arguments, index, value)) {
      error_message = argument == "--sysroot"   ? "--sysroot needs a directory"
                      : argument == "--program" ? "--program needs the program's path"
                                                : "--library-path needs a directory";
      return true;
    }
    if (argument == "--sysroot") {
      library_search().sysroot = std::string(value);
    } else if (argument == "--program") {
      library_search().program = std::string(value);
    } else {
      library_search().paths.emplace_back(value);
    }
    return true;
  }
  if (argument == "--raw") {
    options.force_raw = true;
    return true;
  }
  if (argument == "--dyld-image") {
    std::string_view value;
    if (!take_value(arguments, index, value) || value.empty()) {
      error_message = "--dyld-image needs an image path or #index";
      return true;
    }
    options.dyld_image = std::string(value);
    return true;
  }
  if (argument == "--memory-map" || argument == "--fwmap") {
    std::string_view value;
    if (!take_value(arguments, index, value) || value.empty()) {
      error_message = "--memory-map needs a memory-map file";
      return true;
    }
    if (options.memory_map.has_value()) {
      error_message = "duplicate --memory-map";
      return true;
    }
    // The library API stays span-based: the CLI reads the map whole (1 MiB
    // cap) and parses it before loading (G30-T3).
    std::vector<std::byte> bytes;
    Diagnostic diagnostic;
    if (!read_whole_file_capped(std::string(value), kMaxMemoryMapBytes, bytes, diagnostic,
                                "fwmap.file_too_large", "fwmap.read_failed", "memory map")) {
      load_flag_diagnostic = std::move(diagnostic);
      error_message = "invalid memory map";
      return true;
    }
    auto map = parse_memory_map(bytes);
    if (!map) {
      load_flag_diagnostic = map.diagnostic();
      error_message = "invalid memory map";
      return true;
    }
    options.memory_map = std::move(map.value());
    return true;
  }
  if (argument == "--svd") {
    std::string_view value;
    if (!take_value(arguments, index, value) || value.empty()) {
      error_message = "--svd needs an SVD file";
      return true;
    }
    if (options.svd.has_value()) {
      error_message = "duplicate --svd";
      return true;
    }
    std::vector<std::byte> bytes;
    Diagnostic diagnostic;
    if (!read_whole_file_capped(std::string(value), kMaxSvdBytes, bytes, diagnostic,
                                "svd.file_too_large", "svd.read_failed", "SVD")) {
      load_flag_diagnostic = std::move(diagnostic);
      error_message = "invalid SVD file";
      return true;
    }
    auto svd = read_svd(bytes);
    if (!svd) {
      load_flag_diagnostic = svd.diagnostic();
      error_message = "invalid SVD file";
      return true;
    }
    options.svd = std::move(svd.value());
    return true;
  }
  if (argument == "--arch") {
    std::string_view value;
    if (!take_value(arguments, index, value)) {
      error_message = "--arch needs an architecture name (x86, x86_64, arm, aarch64, riscv64)";
      return true;
    }
    const auto arch = parse_architecture(value);
    if (!arch.has_value()) {
      error_message = "invalid --arch value";
      return true;
    }
    options.preferred_architecture = arch.value();
    return true;
  }
  if (argument == "--base") {
    std::string_view value;
    if (!take_value(arguments, index, value)) {
      error_message = "--base needs an address";
      return true;
    }
    std::uint64_t parsed = 0;
    if (!parse_u64(value, parsed)) {
      error_message = "invalid --base address";
      return true;
    }
    options.raw_base_address = parsed;
    return true;
  }
  if (argument == "--entry") {
    std::string_view value;
    if (!take_value(arguments, index, value)) {
      error_message = "--entry needs an address";
      return true;
    }
    std::uint64_t parsed = 0;
    if (!parse_u64(value, parsed)) {
      error_message = "invalid --entry address";
      return true;
    }
    options.raw_entry_point = parsed;
    options.has_raw_entry_point = true;
    return true;
  }
  if (argument == "--bits") {
    std::string_view value;
    if (!take_value(arguments, index, value)) {
      error_message = "--bits needs 32 or 64";
      return true;
    }
    std::uint64_t parsed = 0;
    if (!parse_u64(value, parsed) || (parsed != 32 && parsed != 64)) {
      error_message = "invalid --bits value (expected 32 or 64)";
      return true;
    }
    options.raw_bits = static_cast<unsigned>(parsed);
    return true;
  }
  if (argument == "--endian") {
    std::string_view value;
    if (!take_value(arguments, index, value)) {
      error_message = "--endian needs little or big";
      return true;
    }
    if (value == "little") {
      options.raw_endian = Endian::Little;
    } else if (value == "big") {
      options.raw_endian = Endian::Big;
    } else {
      error_message = "invalid --endian value (expected little or big)";
    }
    return true;
  }
  return false;
}

/// The demangling of `name` (Rust `_R`/`_ZN`, Itanium `_Z`, MSVC `?` or Swift `$s`/`$S`), or
/// an empty string when `name` is not a mangled name or the demangler does not read it. The
/// raw name is always printed too. Rust is tried before Itanium because a legacy Rust name
/// is also `_Z`-prefixed; a Rust name the Rust demangler refuses yields no demangling rather
/// than an Itanium one. Swift is tried last: its prefix is disjoint from `_Z` and `?`.
std::string demangled_name(const std::string& name) {
  if (is_rust_name(name)) {
    const auto demangled = demangle_rust(name);
    return demangled.has_value() ? demangled.value() : std::string();
  }
  if (is_msvc_name(name)) {
    const auto demangled = demangle_msvc(name);
    return demangled.has_value() ? demangled.value() : std::string();
  }
  if (is_itanium_name(name)) {
    const auto demangled = demangle_itanium(name);
    if (demangled.has_value()) {
      return demangled.value();
    }
  }
  if (is_swift_name(name)) {
    const auto swift = demangle_swift(name);
    return swift.has_value() ? swift.value() : std::string();
  }
  return {};
}

/// A label symbol `info` lists beside imports/exports: an SVD register
/// (Object with its peripheral module) or a firmware handler (Function on a
/// Raw image). Ordinary local symbols of other formats are not listed, as
/// before.
bool is_label_symbol(const BinaryImage& image, const Symbol& symbol) noexcept {
  if (symbol.imported || symbol.exported) {
    return false;
  }
  if (symbol.kind == SymbolKind::Object) {
    return !symbol.module.empty() || image.format == BinaryFormat::Raw;
  }
  return symbol.kind == SymbolKind::Function && image.format == BinaryFormat::Raw;
}

void print_human_info(const BinaryImage& image, std::size_t max_symbols,
                      const GoBuildInfo* go_buildinfo) {
  std::printf("File:      %s\n", image.path.c_str());
  std::printf("Size:      %" PRIu64 " bytes\n", image.file_size);
  std::printf("SHA-256:   %s\n", image.sha256.c_str());
  std::printf("Format:    %s (%s), %s-endian, %u-bit\n", format_name(image.format),
              image.format_detail.c_str(), endian_name(image.endian), image.bits);
  std::printf("Arch:      %s\n", architecture_name(image.architecture));
  if (!image.fat_architectures.empty()) {
    std::printf("Slices:    ");
    for (std::size_t i = 0; i < image.fat_architectures.size(); ++i) {
      std::printf("%s%s", i == 0 ? "" : ", ", architecture_name(image.fat_architectures[i]));
    }
    std::printf("\n");
  }
  if (go_buildinfo != nullptr && go_buildinfo->present) {
    std::printf("Go:        %s\n", go_buildinfo->go_version.c_str());
    if (!go_buildinfo->path.empty()) {
      std::printf("Go path:   %s\n", go_buildinfo->path.c_str());
    }
    if (!go_buildinfo->main_module_path.empty()) {
      std::printf("Go module: %s", go_buildinfo->main_module_path.c_str());
      if (!go_buildinfo->main_module_version.empty()) {
        std::printf(" %s", go_buildinfo->main_module_version.c_str());
      }
      std::printf("\n");
    }
  }
  std::printf("Base:      %s\n", hex(image.image_base).c_str());
  if (image.has_entry_point()) {
    std::printf("Entry:     %s\n", hex(image.entry_point).c_str());
  } else {
    std::printf("Entry:     unavailable\n");
  }
  std::printf("Status:    %s\n", image.partial ? "Partial" : "Complete");

  std::printf("\nSegments (%zu):\n", image.segments.size());
  for (const auto& segment : image.segments) {
    std::printf("  [%u] %-16s va %s size 0x%" PRIx64 " (file 0x%" PRIx64 " size 0x%" PRIx64 ")\n",
                segment.index, segment.name.c_str(), hex(segment.virtual_address).c_str(),
                segment.virtual_size, segment.file_offset, segment.file_size);
  }

  std::printf("\nSections (%zu):\n", image.sections.size());
  for (const auto& section : image.sections) {
    std::printf("  [%2u] %-28s va %-18s file 0x%-8" PRIx64 " size 0x%-8" PRIx64 " %s\n",
                static_cast<unsigned>(section.id.value()), section.name.c_str(),
                hex(section.address).c_str(), section.file_offset, section.virtual_size,
                permissions(section.readable, section.writable, section.executable).c_str());
  }

  std::size_t imports = 0;
  std::size_t exports = 0;
  for (const auto& symbol : image.symbols) {
    imports += symbol.imported ? 1U : 0U;
    exports += symbol.exported ? 1U : 0U;
  }
  std::printf("\nSymbols: %zu total, %zu imports, %zu exports\n", image.symbols.size(), imports,
              exports);
  std::size_t shown = 0;
  bool truncated = false;
  for (const auto& symbol : image.symbols) {
    if (!symbol.imported && !symbol.exported) {
      continue;
    }
    if (shown++ >= max_symbols) {
      std::printf("  ... truncated\n");
      truncated = true;
      break;
    }
    std::printf("  %-8s %-40s %s", symbol.imported ? "import" : "export", symbol.name.c_str(),
                hex(symbol.address).c_str());
    if (!symbol.module.empty()) {
      std::printf(" (%s)", symbol.module.c_str());
    }
    if (const std::string demangled = demangled_name(symbol.name); !demangled.empty()) {
      std::printf("  [%s]", demangled.c_str());
    }
    std::printf("\n");
  }
  // Label symbols (G30-T3): SVD registers and firmware handlers, listed with
  // their kind so a label is never mistaken for an import/export.
  if (!truncated) {
    for (const auto& symbol : image.symbols) {
      if (!is_label_symbol(image, symbol)) {
        continue;
      }
      if (shown++ >= max_symbols) {
        std::printf("  ... truncated\n");
        break;
      }
      std::printf("  %-8s %-40s %s", symbol_kind_name(symbol.kind), symbol.name.c_str(),
                  hex(symbol.address).c_str());
      if (!symbol.module.empty()) {
        std::printf(" (%s)", symbol.module.c_str());
      }
      std::printf("\n");
    }
  }

  if (!image.diagnostics.empty()) {
    std::printf("\nDiagnostics:\n");
    for (const auto& diagnostic : image.diagnostics) {
      std::printf("  [%s] %s: %s\n", status_name(diagnostic.status), diagnostic.code.c_str(),
                  diagnostic.message.c_str());
    }
  }
}

std::string json_info(const BinaryImage& image, std::size_t max_symbols,
                      const GoBuildInfo* go_buildinfo) {
  std::string out;
  out.reserve(4096);
  out += "{\n";
  out += "  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
  out += "  \"tool\": \"donkey-cli\",\n";
  out += "  \"tool_version\": " + quote(version()) + ",\n";
  out += "  \"status\": " + quote(image.partial ? "Partial" : "Complete") + ",\n";
  out += "  \"file\": {\n";
  out += "    \"path\": " + quote(image.path) + ",\n";
  out += "    \"size\": " + std::to_string(image.file_size) + ",\n";
  out += "    \"sha256\": " + quote(image.sha256) + "\n";
  out += "  },\n";
  out += "  \"image\": {\n";
  out += "    \"format\": " + quote(format_name(image.format)) + ",\n";
  out += "    \"format_detail\": " + quote(image.format_detail) + ",\n";
  out += "    \"bits\": " + std::to_string(image.bits) + ",\n";
  out += "    \"endian\": " + quote(endian_name(image.endian)) + ",\n";
  out += "    \"architecture\": " + quote(architecture_name(image.architecture)) + ",\n";
  if (!image.fat_architectures.empty()) {
    out += "    \"fat_architectures\": [";
    for (std::size_t i = 0; i < image.fat_architectures.size(); ++i) {
      out += (i == 0 ? "" : ", ") + quote(architecture_name(image.fat_architectures[i]));
    }
    out += "],\n";
  }
  out += "    \"image_base\": " + quote(hex(image.image_base)) + ",\n";
  out += "    \"entry_point\": " +
         (image.has_entry_point() ? quote(hex(image.entry_point)) : std::string("null")) + "\n";
  out += "  },\n";

  // G25-T1 step 5: the Go build information parsed from the image's named
  // build-info section, or null when the image has none (a refused read adds a
  // gobuildinfo.* diagnostic below and leaves the status Partial).
  if (go_buildinfo == nullptr || !go_buildinfo->present) {
    out += "  \"go_buildinfo\": null,\n";
  } else {
    out += "  \"go_buildinfo\": {\"go_version\": " + quote(go_buildinfo->go_version) +
           ", \"path\": " + quote(go_buildinfo->path) +
           ", \"main_module_path\": " + quote(go_buildinfo->main_module_path) +
           ", \"main_module_version\": " + quote(go_buildinfo->main_module_version) +
           ", \"main_module_sum\": " + quote(go_buildinfo->main_module_sum) + ", \"settings\": [";
    for (std::size_t i = 0; i < go_buildinfo->settings.size(); ++i) {
      const GoBuildSetting& setting = go_buildinfo->settings[i];
      out +=
          i == 0
              ? "{\"key\": " + quote(setting.key) + ", \"value\": " + quote(setting.value) + "}"
              : ", {\"key\": " + quote(setting.key) + ", \"value\": " + quote(setting.value) + "}";
    }
    out += "]},\n";
  }

  out += "  \"segments\": [";
  for (std::size_t i = 0; i < image.segments.size(); ++i) {
    const auto& segment = image.segments[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\"index\": " + std::to_string(segment.index) +
           ", \"name\": " + quote(segment.name) +
           ", \"virtual_address\": " + quote(hex(segment.virtual_address)) +
           ", \"virtual_size\": " + std::to_string(segment.virtual_size) +
           ", \"file_offset\": " + quote(hex(segment.file_offset)) +
           ", \"file_size\": " + std::to_string(segment.file_size) + ", \"permissions\": " +
           quote(permissions(segment.readable, segment.writable, segment.executable)) + "}";
  }
  out += image.segments.empty() ? "],\n" : "\n  ],\n";

  out += "  \"sections\": [";
  for (std::size_t i = 0; i < image.sections.size(); ++i) {
    const auto& section = image.sections[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\"id\": " + std::to_string(section.id.value()) +
           ", \"name\": " + quote(section.name) + ", \"address\": " + quote(hex(section.address)) +
           ", \"virtual_size\": " + std::to_string(section.virtual_size) +
           ", \"file_offset\": " + quote(hex(section.file_offset)) +
           ", \"file_size\": " + std::to_string(section.file_size) + ", \"permissions\": " +
           quote(permissions(section.readable, section.writable, section.executable)) + "}";
  }
  out += image.sections.empty() ? "],\n" : "\n  ],\n";

  std::size_t imports = 0;
  std::size_t exports = 0;
  std::size_t labels = 0;
  for (const auto& symbol : image.symbols) {
    imports += symbol.imported ? 1U : 0U;
    exports += symbol.exported ? 1U : 0U;
    labels += is_label_symbol(image, symbol) ? 1U : 0U;
  }
  out += "  \"symbols\": {\"total\": " + std::to_string(image.symbols.size()) +
         ", \"imports\": " + std::to_string(imports) + ", \"exports\": " + std::to_string(exports) +
         ", \"items\": [";
  std::size_t written = 0;
  for (const auto& symbol : image.symbols) {
    const bool label = is_label_symbol(image, symbol);
    if (!symbol.imported && !symbol.exported && !label) {
      continue;
    }
    if (written >= max_symbols) {
      break;
    }
    out += written == 0 ? "\n" : ",\n";
    out += "    {\"kind\": " +
           quote(label ? symbol_kind_name(symbol.kind) : (symbol.imported ? "import" : "export")) +
           ", \"name\": " + quote(symbol.name) +
           ", \"demangled\": " + quote(demangled_name(symbol.name)) +
           ", \"module\": " + quote(symbol.module) +
           ", \"address\": " + quote(hex(symbol.address)) +
           ", \"size\": " + std::to_string(symbol.size) +
           ", \"binding\": " + quote(symbol_binding_name(symbol.binding)) + "}";
    ++written;
  }
  if (written == 0) {
    out += "], \"truncated\": false},\n";
  } else {
    out += "\n  ], \"truncated\": ";
    out += written < imports + exports + labels ? "true" : "false";
    out += "},\n";
  }

  out += "  \"diagnostics\": [";
  for (std::size_t i = 0; i < image.diagnostics.size(); ++i) {
    const auto& diagnostic = image.diagnostics[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\"status\": " + quote(status_name(diagnostic.status)) +
           ", \"code\": " + quote(diagnostic.code) + ", \"message\": " + quote(diagnostic.message) +
           "}";
  }
  out += image.diagnostics.empty() ? "]\n" : "\n  ]\n";
  out += "}\n";
  return out;
}

bool load(const std::string& path, LoadedBinary& loaded, const LoadOptions& options = {}) {
  auto result = load_binary(path, options);
  if (!result) {
    fail(result.diagnostic());
    return false;
  }
  loaded = std::move(result.value());
  return true;
}

std::string instruction_json(const Instruction& instruction) {
  std::string out =
      "{\"address\": " + quote(hex(instruction.address)) +
      ", \"bytes\": " + quote(instruction_bytes_hex(instruction)) +
      ", \"length\": " + std::to_string(instruction.length) +
      ", \"mnemonic\": " + quote(instruction.mnemonic) +
      ", \"operands\": " + quote(instruction.operands) +
      ", \"class\": " + quote(instruction_class_name(instruction.classification)) +
      ", \"target\": " +
      (instruction.direct_target.has_value() ? quote(hex(instruction.direct_target.value()))
                                             : std::string("null")) +
      "}";
  return out;
}

int command_disasm_run(const DisasmOptions& options) {
  LoadedBinary loaded;
  if (!load(options.path, loaded, options.load_options)) {
    return kExitFailure;
  }
  const BinaryImage& image = loaded.image;

  std::span<const std::byte> bytes;
  std::uint64_t start = 0;
  if (!options.section.empty()) {
    const Section* section = nullptr;
    for (const auto& candidate : image.sections) {
      if (candidate.name == options.section) {
        section = &candidate;
        break;
      }
    }
    if (section == nullptr) {
      std::fprintf(stderr, "donkey-cli: section '%s' not found\n", options.section.c_str());
      return kExitFailure;
    }
    if (!section->has_file_data) {
      std::fprintf(stderr, "donkey-cli: section '%s' has no file data\n", options.section.c_str());
      return kExitFailure;
    }
    start = options.address.value_or(section->address);
    if (!checked::in_range(section->file_offset, section->file_size, loaded.data.size())) {
      return usage_error("section is not backed by the file");
    }
    bytes = std::span<const std::byte>(loaded.data.data() + section->file_offset,
                                       static_cast<std::size_t>(section->file_size));
  } else {
    start = options.address.value_or(
        image.has_entry_point() ? image.entry_point
                                : (image.sections.empty() ? 0 : image.sections[0].address));
    if (start == 0 && !image.has_entry_point()) {
      return usage_error("no disassembly address available; pass --address");
    }
    auto offset = image.va_to_file_offset(start);
    if (!offset) {
      return fail(offset.diagnostic());
    }
    std::uint64_t available = loaded.data.size() - static_cast<std::size_t>(offset.value());
    // Stop at the end of the section that contains the start address so the
    // listing does not run into unrelated data after the code.
    if (const Section* section = image.section_for_va(start); section != nullptr) {
      if (section->has_file_data && section->file_size != 0 && start >= section->address &&
          start - section->address < section->file_size) {
        available = section->file_size - (start - section->address);
      }
    }
    bytes = std::span<const std::byte>(loaded.data.data() + offset.value(),
                                       static_cast<std::size_t>(available));
  }

  auto decoder = Decoder::create(image.architecture, image.endian);
  if (!decoder) {
    return fail(decoder.diagnostic());
  }
  std::optional<Decoder> thumb_decoder;
  if (image.architecture == Architecture::Arm && !image.thumb_ranges.empty()) {
    auto thumb = Decoder::create(Architecture::Arm, image.endian, ArmMode::Thumb);
    if (!thumb) {
      return fail(thumb.diagnostic());
    }
    thumb_decoder.emplace(std::move(thumb.value()));
  }

  // Split the bytes at ARM code-state boundaries, as the analysis does, so that Thumb code is
  // decoded as Thumb and A32 as A32.
  DecodeStream stream;
  std::uint64_t offset = 0;
  while (offset < bytes.size() && stream.instructions.size() < options.count) {
    const std::uint64_t address = start + offset;
    const bool thumb = thumb_decoder.has_value() && image.is_thumb_address(address);
    std::uint64_t piece_end = bytes.size();
    for (const ThumbRange& range : image.thumb_ranges) {
      if (range.address > address) {
        piece_end = std::min(piece_end, range.address - start);
        break;
      }
      if (address < range.end()) {
        piece_end = std::min(piece_end, range.end() - start);
        break;
      }
    }
    auto piece = (thumb ? thumb_decoder.value() : decoder.value())
                     .decode(bytes.subspan(static_cast<std::size_t>(offset),
                                           static_cast<std::size_t>(piece_end - offset)),
                             address, options.count - stream.instructions.size());
    if (!piece) {
      return fail(piece.diagnostic());
    }
    if (stream.invalid_bytes == 0 && piece.value().invalid_bytes != 0) {
      stream.first_invalid_address = piece.value().first_invalid_address;
    }
    stream.invalid_bytes += piece.value().invalid_bytes;
    if (piece.value().truncated) {
      stream.truncated = true;
      stream.stop_reason = piece.value().stop_reason;
    }
    stream.instructions.insert(stream.instructions.end(),
                               std::make_move_iterator(piece.value().instructions.begin()),
                               std::make_move_iterator(piece.value().instructions.end()));
    offset = piece_end;
  }
  if (offset < bytes.size() && stream.instructions.size() >= options.count) {
    stream.truncated = true;
    if (stream.stop_reason.empty()) {
      stream.stop_reason = "decode.instruction_limit";
    }
  }

  if (options.json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"architecture\": " + quote(architecture_name(image.architecture)) + ",\n";
    out += "  \"start\": " + quote(hex(start)) + ",\n";
    out += "  \"instruction_count\": " + std::to_string(stream.instructions.size()) + ",\n";
    out += "  \"truncated\": ";
    out += stream.truncated ? "true" : "false";
    out += ",\n  \"stop_reason\": " + quote(stream.stop_reason) + ",\n";
    out += "  \"instructions\": [";
    for (std::size_t i = 0; i < stream.instructions.size(); ++i) {
      out += i == 0 ? "\n" : ",\n";
      out += "    " + instruction_json(stream.instructions[i]);
    }
    out += stream.instructions.empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    for (const auto& instruction : stream.instructions) {
      std::printf("  %-18s  %-32s  %s", hex(instruction.address).c_str(),
                  instruction_bytes_hex(instruction).c_str(), instruction.mnemonic.c_str());
      if (!instruction.operands.empty()) {
        std::printf(" %s", instruction.operands.c_str());
      }
      if (instruction.direct_target.has_value()) {
        std::printf("   ; -> %s", hex(instruction.direct_target.value()).c_str());
      }
      std::printf("\n");
    }
    if (stream.truncated) {
      std::printf("... stopped: %s\n", stream.stop_reason.c_str());
    }
  }
  return kExitOk;
}

int command_analysis(const AnalysisRequest& request, const std::string& mode) {
  LoadedBinary loaded;
  if (!load(request.path, loaded, request.load_options)) {
    return kExitFailure;
  }
  AnalysisOptions options = analysis_options();
  options.max_instructions = request.max_instructions;
  options.max_strings = request.max_strings;
  options.min_string_length = request.min_string_length;
  options.user_function_starts = request.function_starts;
  auto result = analyze(loaded.image, loaded.data, options);
  if (!result) {
    return fail(result.diagnostic());
  }
  const AnalysisResult& analysis = result.value();

  if (mode == "strings") {
    if (request.json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"count\": " + std::to_string(analysis.strings.size()) + ",\n";
      out += "  \"strings\": [";
      std::size_t written = 0;
      for (const auto& literal : analysis.strings) {
        if (written >= request.max_items) {
          break;
        }
        out += written == 0 ? "\n" : ",\n";
        out += "    {\"address\": " +
               (literal.mapped ? quote(hex(literal.address)) : std::string("null")) +
               ", \"file_offset\": " + quote(hex(literal.file_offset)) +
               ", \"encoding\": " + quote(literal.encoding) + ", \"text\": " + quote(literal.text) +
               "}";
        ++written;
      }
      out += written == 0 ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      for (const auto& literal : analysis.strings) {
        std::printf("%-18s %-10s %s\n",
                    literal.mapped ? hex(literal.address).c_str() : "<unmapped>",
                    literal.encoding.c_str(), literal.text.c_str());
      }
      std::printf("(%zu strings)\n", analysis.strings.size());
    }
    return kExitOk;
  }

  if (mode == "callgraph") {
    auto name_of = [&](std::uint64_t address) {
      for (const Function& function : analysis.functions) {
        if (function.address == address) {
          return function.name;
        }
      }
      return std::string();
    };
    const CallGraph& graph = analysis.call_graph;
    if (request.json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"partial\": " + std::string(analysis.cfg.partial ? "true" : "false") + ",\n";
      out += "  \"edges\": [";
      for (std::size_t i = 0; i < graph.edges.size(); ++i) {
        const CallGraphEdge& edge = graph.edges[i];
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"caller\": " + quote(hex(edge.caller)) +
               ", \"caller_name\": " + quote(name_of(edge.caller)) +
               ", \"callee\": " + quote(hex(edge.callee)) +
               ", \"callee_name\": " + quote(name_of(edge.callee)) +
               ", \"site\": " + quote(hex(edge.site)) + "}";
      }
      out += graph.edges.empty() ? "],\n" : "\n  ],\n";
      out += "  \"unresolved\": [";
      for (std::size_t i = 0; i < graph.unresolved.size(); ++i) {
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"caller\": " + quote(hex(graph.unresolved[i].caller)) +
               ", \"site\": " + quote(hex(graph.unresolved[i].site)) + "}";
      }
      out += graph.unresolved.empty() ? "],\n" : "\n  ],\n";
      out += "  \"orphan_sites\": " + std::to_string(graph.orphan_sites) + "\n}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      for (const CallGraphEdge& edge : graph.edges) {
        std::printf("%-18s %-28s -> %-18s %s (at %s)\n", hex(edge.caller).c_str(),
                    name_of(edge.caller).c_str(), hex(edge.callee).c_str(),
                    name_of(edge.callee).c_str(), hex(edge.site).c_str());
      }
      for (const auto& unresolved : graph.unresolved) {
        std::printf("%-18s %-28s -> <indirect>         (at %s)\n", hex(unresolved.caller).c_str(),
                    name_of(unresolved.caller).c_str(), hex(unresolved.site).c_str());
      }
      std::printf("(%zu direct calls, %zu indirect, %zu outside known functions)\n",
                  graph.edges.size(), graph.unresolved.size(), graph.orphan_sites);
    }
    return kExitOk;
  }

  if (mode == "functions") {
    // The indirect call records of each function (G21-T6-S5): a function whose indirect call
    // was resolved says so, instead of reading like one that has no indirect call at all. An
    // incomplete record is a lower bound and stays marked [estimated] on the function.
    std::map<std::uint64_t, std::vector<const IndirectCallTargets*>> indirect_of_function;
    for (const IndirectCallTargets& record : analysis.cfg.indirect_calls) {
      for (const BasicBlock& block : analysis.cfg.blocks) {
        if (record.site >= block.address && record.site < block.end_address) {
          indirect_of_function[block.function.value()].push_back(&record);
          break;
        }
      }
    }
    const auto indirect_json = [&](const Function& function) {
      std::string out = "[";
      const auto found = indirect_of_function.find(function.id.value());
      if (found != indirect_of_function.end()) {
        for (std::size_t i = 0; i < found->second.size(); ++i) {
          const IndirectCallTargets& record = *found->second[i];
          out += i == 0 ? "" : ", ";
          out += "{\"site\": " + quote(hex(record.site)) +
                 ", \"state\": " + quote(indirect_call_targets_state_name(record.state)) +
                 ", \"complete\": " + (record.complete() ? "true" : "false") + ", \"targets\": [";
          for (std::size_t t = 0; t < record.targets.size(); ++t) {
            out += (t == 0 ? "" : ", ") + quote(hex(record.targets[t]));
          }
          out += "]}";
        }
      }
      out += "]";
      return out;
    };
    if (request.json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"count\": " + std::to_string(analysis.functions.size()) + ",\n";
      out += "  \"functions\": [";
      for (std::size_t i = 0; i < analysis.functions.size(); ++i) {
        const auto& function = analysis.functions[i];
        out += i == 0 ? "\n" : ",\n";
        out +=
            "    {\"id\": " + std::to_string(function.id.value()) +
            ", \"name\": " + quote(display_name(function.name)) +
            ", \"address\": " + quote(hex(function.address)) + ", \"end_address\": " +
            (function.has_extent ? quote(hex(function.end_address)) : std::string("null")) +
            ", \"size\": " +
            (function.has_extent ? std::to_string(function.end_address - function.address)
                                 : std::string("null")) +
            ", \"blocks\": " + std::to_string(function.block_count) +
            ", \"estimated\": " + (function.estimated ? "true" : "false") +
            ", \"exported\": " + (function.exported ? "true" : "false") +
            ", \"from_symbol\": " + (function.from_symbol ? "true" : "false") +
            ", \"from_unwind\": " + (function.from_unwind ? "true" : "false") +
            ", \"from_exception_handler\": " +
            (function.from_exception_handler ? "true" : "false") +
            ", \"from_function_starts\": " + (function.from_function_starts ? "true" : "false") +
            ", \"from_gopclntab\": " + (function.from_gopclntab ? "true" : "false") +
            ", \"from_init_fini\": " + (function.from_init_fini ? "true" : "false") +
            ", \"from_gap\": " + (function.from_gap ? "true" : "false") +
            ", \"from_objc\": " + (function.from_objc ? "true" : "false") +
            ", \"from_data_pointer\": " + (function.from_data_pointer ? "true" : "false") +
            ", \"data_pointer_evidence\": " +
            (function.data_pointer_evidence.empty() ? std::string("null")
                                                    : quote(function.data_pointer_evidence)) +
            ", \"from_tail_call\": " + (function.from_tail_call ? "true" : "false") +
            ", \"tail_call_site\": " +
            (function.from_tail_call ? quote(hex(function.tail_call_site)) : std::string("null")) +
            ", \"import\": " +
            (function.import_name.empty() ? std::string("null") : quote(function.import_name)) +
            ", \"thunk\": " + (function.thunk ? "true" : "false") +
            ", \"no_return\": " + (function.no_return ? "true" : "false") +
            ", \"no_return_reason\": " +
            (function.no_return ? quote(function.no_return_reason) : std::string("null")) +
            ", \"indirect_calls\": " + indirect_json(function) + "}";
      }
      out += analysis.functions.empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      for (const auto& function : analysis.functions) {
        const std::string size =
            function.has_extent ? std::to_string(function.end_address - function.address) + " B"
                                : std::string("? B");
        std::printf("%-18s %-10s %3u blocks  %s%s%s%s\n", hex(function.address).c_str(),
                    size.c_str(), function.block_count, display_name(function.name).c_str(),
                    function.exported ? " [export]" : "", function.estimated ? " [estimated]" : "",
                    function.thunk ? " [thunk]" : "");
        if (function.no_return) {
          std::printf("%-18s   no return: %s\n", "", function.no_return_reason.c_str());
        }
        if (const auto found = indirect_of_function.find(function.id.value());
            found != indirect_of_function.end()) {
          for (const IndirectCallTargets* record : found->second) {
            if (!record->complete()) {
              continue;  // a lower bound: the function already shows [estimated]
            }
            std::printf("%-18s   indirect call %s resolved:", "", hex(record->site).c_str());
            for (const std::uint64_t target : record->targets) {
              std::printf(" %s", hex(target).c_str());
            }
            std::printf("\n");
          }
        }
      }
      std::printf("(%zu functions)\n", analysis.functions.size());
    }
    return kExitOk;
  }

  if (mode == "xrefs") {
    // The name at each xref's target (G24-T4): a function's name (an import stub is `abort@plt`),
    // or for a GOT slot that an import's relocation names, the import, or for an Objective-C
    // selref slot, its selector (G25-T3). Empty otherwise.
    std::unordered_map<std::uint64_t, std::string> target_names;
    for (const Function& function : analysis.functions) {
      target_names.emplace(function.address, function.name);
    }
    for (const auto& [slot, name] : analysis.import_slots) {
      target_names.emplace(slot, name);
    }
    // An Objective-C selref slot (G25-T3): a data reference to the slot names its selector.
    // A data xref from an `objc_msgSend` call site to the slot it provably loads (G25-T3
    // follow-up) names that call's constant selector the same way.
    for (const auto& [slot, name] : analysis.selector_refs) {
      target_names.emplace(slot, name);
    }
    auto target_name = [&](std::uint64_t address) {
      const auto found = target_names.find(address);
      return found == target_names.end() ? std::string() : found->second;
    };
    std::vector<const Xref*> selected;
    for (const auto& xref : analysis.xrefs) {
      if (!request.address.has_value() || xref.to == request.address.value() ||
          xref.from == request.address.value()) {
        selected.push_back(&xref);
      }
    }
    if (request.json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"count\": " + std::to_string(selected.size()) + ",\n";
      out += "  \"xrefs\": [";
      std::size_t written = 0;
      for (const Xref* xref : selected) {
        if (written >= request.max_items) {
          break;
        }
        out += written == 0 ? "\n" : ",\n";
        out += "    {\"from\": " + quote(hex(xref->from)) + ", \"to\": " + quote(hex(xref->to)) +
               ", \"to_name\": " + quote(target_name(xref->to)) +
               ", \"kind\": " + quote(xref_kind_name(xref->kind)) + "}";
        ++written;
      }
      out += written == 0 ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      for (const Xref* xref : selected) {
        const std::string name = target_name(xref->to);
        std::printf("%-18s -> %-18s %s%s%s\n", hex(xref->from).c_str(), hex(xref->to).c_str(),
                    xref_kind_name(xref->kind), name.empty() ? "" : "  ", name.c_str());
      }
      std::printf("(%zu xrefs)\n", selected.size());
    }
    return kExitOk;
  }

  // analyze: summary of the whole deterministic pass.
  if (request.json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"status\": " + quote(analysis.partial ? "Partial" : "Complete") + ",\n";
    out += "  \"architecture\": " + quote(architecture_name(analysis.architecture)) + ",\n";
    out += "  \"counts\": {\"instructions\": " + std::to_string(analysis.instructions.size()) +
           ", \"functions\": " + std::to_string(analysis.functions.size()) +
           ", \"xrefs\": " + std::to_string(analysis.xrefs.size()) +
           ", \"strings\": " + std::to_string(analysis.strings.size()) +
           ", \"blocks\": " + std::to_string(analysis.cfg.blocks.size()) +
           ", \"edges\": " + std::to_string(analysis.cfg.edges.size()) + "},\n";
    out += "  \"functions\": [";
    for (std::size_t i = 0; i < analysis.functions.size(); ++i) {
      const auto& function = analysis.functions[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"name\": " + quote(display_name(function.name)) +
             ", \"address\": " + quote(hex(function.address)) + ", \"end_address\": " +
             (function.has_extent ? quote(hex(function.end_address)) : std::string("null")) +
             ", \"blocks\": " + std::to_string(function.block_count) +
             ", \"estimated\": " + (function.estimated ? "true" : "false") +
             ", \"exported\": " + (function.exported ? "true" : "false") + "}";
    }
    out += analysis.functions.empty() ? "],\n" : "\n  ],\n";
    out += "  \"diagnostics\": [";
    for (std::size_t i = 0; i < analysis.diagnostics.size(); ++i) {
      const auto& diagnostic = analysis.diagnostics[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"status\": " + quote(status_name(diagnostic.status)) +
             ", \"code\": " + quote(diagnostic.code) +
             ", \"message\": " + quote(diagnostic.message) + "}";
    }
    out += analysis.diagnostics.empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("Status:       %s\n", analysis.partial ? "Partial" : "Complete");
    std::printf("Architecture: %s\n", architecture_name(analysis.architecture));
    std::printf("Instructions: %zu\n", analysis.instructions.size());
    std::printf("Functions:    %zu\n", analysis.functions.size());
    std::printf("Blocks:       %zu\n", analysis.cfg.blocks.size());
    std::printf("CFG edges:    %zu\n", analysis.cfg.edges.size());
    std::printf("Xrefs:        %zu\n", analysis.xrefs.size());
    std::printf("Strings:      %zu\n", analysis.strings.size());
    for (const auto& function : analysis.functions) {
      std::printf("  %-18s %s\n", hex(function.address).c_str(),
                  display_name(function.name).c_str());
    }
    if (!analysis.diagnostics.empty()) {
      std::printf("Diagnostics:\n");
      for (const auto& diagnostic : analysis.diagnostics) {
        std::printf("  [%s] %s\n", status_name(diagnostic.status), diagnostic.code.c_str());
      }
    }
  }
  return kExitOk;
}

/// Options of `emulate` (G27-T1): one function, positional arguments, named
/// register presets, extra mapped bytes, and the emulation bounds. The
/// register width of a preset is derived from its name once the image's
/// architecture is known (`eax` is 4 bytes, `rax` 8, `w3` 4, `x3` 8).
/// One `--import-return` spec (G27-T2): a return value for the unresolved
/// import named (or addressed) before the `=`, answered by the CLI's import
/// hook. A spec that matches no call is a usage error before anything runs.
struct EmulateImportReturn {
  bool by_address = false;
  std::uint64_t address = 0;
  std::string name;
  std::uint64_t value = 0;
};

struct EmulateOptions {
  std::string path;
  bool json = false;
  std::optional<std::uint64_t> function_address;
  std::vector<std::uint64_t> arguments;
  std::vector<std::pair<std::string, std::uint64_t>> registers;
  std::vector<std::pair<std::uint64_t, std::vector<std::uint8_t>>> maps;
  std::vector<EmulateImportReturn> import_returns;
  std::optional<std::uint64_t> start_address;
  std::optional<IrFlagBits> initial_flags;
  std::optional<std::uint64_t> canary;
  bool writable_image = false;
  std::size_t max_steps = 1'000'000;
  std::size_t stack_size = 64 * 1024;
  std::size_t heap_size = 1024 * 1024;
  std::size_t max_instructions = 1'000'000;
  LoadOptions load_options;
};

constexpr std::size_t kMaxEmulateSteps = 100'000'000;
constexpr std::size_t kMinEmulateStack = 4 * 1024;
constexpr std::size_t kMaxEmulateStack = 16 * 1024 * 1024;
constexpr std::size_t kMaxEmulateHeap = 64 * 1024 * 1024;
constexpr std::uint64_t kMaxMapBytesTotal = 16ULL * 1024ULL * 1024ULL;
constexpr std::size_t kMaxMapBytesOne = 1024 * 1024;

bool parse_emulate_hex_bytes(std::string_view text, std::vector<std::uint8_t>& out) {
  if (text.empty() || text.size() % 2 != 0 || text.size() / 2 > kMaxMapBytesOne) {
    return false;
  }
  out.clear();
  for (std::size_t i = 0; i < text.size(); i += 2) {
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') {
        return c - '0';
      }
      if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
      }
      if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
      }
      return -1;
    };
    const int hi = digit(text[i]);
    const int lo = digit(text[i + 1]);
    if (hi < 0 || lo < 0) {
      return false;
    }
    out.push_back(static_cast<std::uint8_t>((hi << 4) | lo));
  }
  return true;
}

std::string bytes_hex(const std::vector<std::uint8_t>& bytes) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string out;
  out.reserve(bytes.size() * 2);
  for (const std::uint8_t byte : bytes) {
    out.push_back(kDigits[byte >> 4U]);
    out.push_back(kDigits[byte & 0xFU]);
  }
  return out;
}

/// The calling convention the lifter derives for this image (G27-T1): AArch64
/// is AAPCS64, a PE x86-64 image Win64, x86-32 cdecl, everything else SysV64.
IrCallingConvention emulate_convention(const BinaryImage& image) {
  if (image.architecture == Architecture::AArch64) {
    return IrCallingConvention::Aapcs64;
  }
  if (image.architecture == Architecture::X86) {
    return IrCallingConvention::Cdecl32;
  }
  if (image.architecture == Architecture::X86_64 && image.format == BinaryFormat::Pe) {
    return IrCallingConvention::Win64;
  }
  return IrCallingConvention::SysV64;
}

/// The callee IR for a resolved direct call, lifted on demand from this image
/// (the corpus tests' resolver, for the CLI): a callee that does not lift or
/// does not verify is no callee, and the call stops as `ir.eval_call`.
class EmulateCallees {
 public:
  EmulateCallees(const BinaryImage& image, const AnalysisResult& analysis,
                 std::shared_ptr<CallSummaryCache> summaries, std::span<const std::byte> file_bytes)
      : image_(image),
        analysis_(analysis),
        resolve_([this](std::uint64_t a) { return lookup(a); }) {
    options_.call_summaries = std::move(summaries);
    options_.file_bytes = file_bytes;
  }
  EmulateCallees(const EmulateCallees&) = delete;
  EmulateCallees& operator=(const EmulateCallees&) = delete;

  [[nodiscard]] const std::function<const IrFunction*(std::uint64_t)>* get() const {
    return &resolve_;
  }

 private:
  const IrFunction* lookup(std::uint64_t address) {
    if (const auto known = lifted_.find(address); known != lifted_.end()) {
      return &known->second;
    }
    for (const Function& candidate : analysis_.functions) {
      if (candidate.address == address) {
        auto callee = lift_function(image_, analysis_, candidate, options_);
        if (!callee || !verify_ir(callee.value())) {
          return nullptr;
        }
        return &(lifted_[address] = std::move(callee.value()));
      }
    }
    return nullptr;
  }

  const BinaryImage& image_;
  const AnalysisResult& analysis_;
  LiftOptions options_;
  std::map<std::uint64_t, IrFunction> lifted_;
  std::function<const IrFunction*(std::uint64_t)> resolve_;
};

/// Half-open ranges `[base, end)`, end saturated at the top of the address
/// space so a hostile section size cannot wrap the overlap check.
bool ranges_overlap(std::uint64_t a_base, std::uint64_t a_size, std::uint64_t b_base,
                    std::uint64_t b_size) {
  const auto end_of = [](std::uint64_t base, std::uint64_t size) {
    return size > std::numeric_limits<std::uint64_t>::max() - base
               ? std::numeric_limits<std::uint64_t>::max()
               : base + size;
  };
  return a_base < end_of(b_base, b_size) && b_base < end_of(a_base, a_size);
}

}  // namespace

void print_usage(std::FILE* out) {
  std::fprintf(
      out,
      "donkey-cli %s - headless binary analysis\n"
      "\n"
      "Usage:\n"
      "  donkey-cli --version\n"
      "  donkey-cli --help\n"
      "  donkey-cli info <binary> [--json] [--max-symbols N]\n"
      "  donkey-cli disasm <binary> [--json] [--address A] [--count N]"
      " [--section NAME]\n"
      "  donkey-cli strings <binary> [--json] [--min-length N]"
      " [--max-strings N]\n"
      "  donkey-cli functions <binary> [--json] [--max-instructions N] [--function A]...\n"
      "  donkey-cli callgraph <binary> [--json] [--max-instructions N] [--function A]...\n"
      "  donkey-cli core <file> [--json]\n"
      "  donkey-cli debuginfo <binary> [--json] [--max-items N] [--debug-file PATH]\n"
      "  donkey-cli lines <binary> [--address A] [--debug-file PATH] [--max-items N] [--json]\n"
      "  donkey-cli cfg <binary> [--json] [--function A] [--max-instructions N]\n"
      "  donkey-cli decompile <binary> [--json] [--function A] [--max-instructions N] "
      "[--max-functions N] [--project DB] [--no-pseudocode]\n"
      "  donkey-cli export c <binary> --out PATH [--project DB] [--split] [--skip-stubs] "
      "[--max-instructions N] [--max-functions N] [--json]\n"
      "  donkey-cli export asm|html <binary> --out PATH [--project DB] [--no-bytes] [--no-xrefs] "
      "[--max-instructions N] [--json]\n"
      "  donkey-cli emulate <binary> --function A [--arg N]... [--register NAME=VALUE]... "
      "[--map ADDRESS=HEX]... [--start ADDRESS] [--flags SPEC] [--canary VALUE] "
      "[--max-steps N] [--stack-size N] [--writable-image] [--heap-size N]\n"
      "      [--import-return NAME_OR_ADDRESS=VALUE]... [--max-instructions N] [--json]\n"
      "  donkey-cli xrefs <binary> [--json] [--address A]\n"
      "  donkey-cli sig make <object.o|archive.a|library.so|library.lib> --lib NAME --version V "
      "--license L --out FILE [--json]\n"
      "  donkey-cli sig match <binary> <sigfile> [--json] [--help]\n"
      "  donkey-cli dyld list <cache> [--json]\n"
      "  donkey-cli typelib make <preprocessed.i> --out FILE --library NAME ... (tools/typelib)\n"
      "  donkey-cli typelib show <library.dtl>\n"
      "  donkey-cli link <executable> <library>... [--sysroot <dir>] [--library-path <dir>]... "
      "[--program <path>] [--json]\n"
      "  donkey-cli diff <old> <new> [--json]\n"
      "  donkey-cli project link <database> [--json]\n"
      "  donkey-cli project carry <database> <old-image-id> <new-image-id> [--apply] [--json]\n"
      "  donkey-cli project string <database> <image-id> <address> [--json]\n"
      "  donkey-cli analyze <binary> [--json] [--max-instructions N]\n"
      "  donkey-cli coverage <binary> <trace.drcov> [--diff <trace2.drcov>] [--image-name NAME] "
      "[--max-instructions N] [--json]\n"
      "  donkey-cli project save <database> <binary> [--json]\n"
      "  donkey-cli project info <database> [--json]\n"
      "  donkey-cli project rename <database> <image-id> <address> <text>|--clear\n"
      "  donkey-cli project comment <database> <image-id> <address> <text>|--clear\n"
      "  donkey-cli project bookmark <database> <image-id> <address> [<text>]|--clear\n"
      "  donkey-cli project annotations <database> <image-id> [--json]\n"
      "  donkey-cli project export-annotations <database> <image-id> <out.json> [--json]\n"
      "  donkey-cli project export-symbols <database> <image-id> <out.elf> [--base HEX] [--json]\n"
      "  donkey-cli project import-annotations <database> <image-id> <in.json> [--apply] "
      "[--json]\n"
      "  donkey-cli project local-name <database> <image-id> <function> <variable> <name>|--clear\n"
      "  donkey-cli project local-names <database> <image-id> [--json]\n"
      "  donkey-cli project local-type <database> <image-id> <function> <variable> <type>|--clear\n"
      "  donkey-cli project local-types <database> <image-id> [--json]\n"
      "  donkey-cli project backup <database> <backup> [--force] [--json]\n"
      "  donkey-cli project restore <database> <backup> [--json]\n"
      "  donkey-cli project type library add <database> <library.dtl> [--json]\n"
      "  donkey-cli project type library list <database> [--json]\n"
      "  donkey-cli project type library apply <database> <image-id> [--json]\n"
      "  donkey-cli project type applications <database> <image-id> [--json]\n"
      "  donkey-cli debug launch <binary> [--arg A]... [--break SYMBOL|ADDR]... [--break-if "
      "SYMBOL|ADDR CONDITION]... [--watch "
      "SYMBOL|ADDR[:LEN][:rw]]... [--watch-if SYMBOL|ADDR[:LEN][:rw] CONDITION]... [--run]"
      " [--emulate-at-stop] [--emulate-capture ADDRESS:SIZE]... [--emulate-writable-image]"
      " [--emulate-heap-size N] [--mock] [--json]\n"
      "  donkey-cli debug remote <host:port> [--binary PATH] [--timeout-ms N] [--json]\n"
      "  donkey-cli patch apply <binary> --offset <hex> --replacement <hex> [--original "
      "<hex>] --output <out> [--force] [--json]\n"
      "  donkey-cli patch diff <original> <patched> [--format text|json] [--max-diffs N] "
      "[--json]\n"
      "  donkey-cli plugin info <plugin-lib> [--json]\n"
      "  donkey-cli plugin run <plugin-lib> [--input <json>] [--isolate] [--caps "
      "<mask|name>] [--json]\n"
      "  donkey-cli serve [--project <db>] [--allow-write]\n"
      "                                   JSON-RPC 2.0 on stdin/stdout (see docs/RPC.md)\n"
      "  donkey-cli batch <script.json> [--project <db>] [--allow-write]\n"
      "                                   run a JSON array of RPC requests, print the responses\n"
      "  donkey-cli batch <directory> --before <requests.json> --after <requests.json>\n"
      "                                   [--project <db>] [--allow-write]\n"
      "                                   run both scripts around each file's analysis, in\n"
      "                                   sorted order; print one JSON object per file\n"
      "\n"
      "Analysis commands take --sysroot DIR and --library-path DIR (repeatable): where an ELF\n"
      "image's libraries are, to show which library each import binds to (default: this host).\n"
      "An ELF shared library's imports bind first in the program that loads it: --program PATH\n"
      "names that program (without it, a library's bindings are unknown). `link` analyses each\n"
      "input with its executable as that program unless --program names another; its import\n"
      "bindings and call providers come from the inputs it is given, not from the program.\n"
      "\n"
      "Open one image out of a dyld shared cache with --dyld-image <path|#index> on any load\n"
      "command (`dyld list` names them); a cache given without it is refused, never read raw.\n"
      "\n"
      "Every command except `debug launch` only reads files and never executes them.\n"
      "`emulate` interprets lifted IR over a copy of the image's bytes; it never executes the\n"
      "file's native code, and anything it cannot model stops the run with a diagnostic.\n"
      "`debug launch` runs the program under the native debugger (it stops at the\n"
      "entry point; --run continues through breakpoints and terminates the target\n"
      "when done). --emulate-at-stop additionally emulates, over the lifted IR and a\n"
      "copy of the stopped target's registers and stack, from the first stop at a\n"
      "statement boundary; it reads the target while stopped and never resumes it.\n",
      std::string(version()).c_str());
}

int command_info(const std::vector<std::string_view>& arguments) {
  InfoOptions options;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      options.json = true;
    } else if (argument == "--max-symbols") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-symbols needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --max-symbols value");
      }
      options.max_symbols = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, options.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for info");
    } else if (options.path.empty()) {
      options.path = std::string(argument);
    } else {
      return usage_error("info accepts exactly one file");
    }
  }
  if (options.path.empty()) {
    return usage_error("info needs a file path");
  }
  LoadedBinary loaded;
  if (!load(options.path, loaded, options.load_options)) {
    return kExitFailure;
  }
  GoBuildInfo go_buildinfo;
  if (auto info = read_gobuildinfo_of_image(loaded.image, loaded.data); info) {
    go_buildinfo = std::move(info.value());
  } else {
    // A named build-info section that does not parse is reported, never
    // guessed at; the rest of the image still describes the file.
    loaded.image.diagnostics.push_back(info.diagnostic());
    loaded.image.partial = true;
  }
  if (options.json) {
    const std::string output = json_info(loaded.image, options.max_symbols, &go_buildinfo);
    std::fwrite(output.data(), 1, output.size(), stdout);
  } else {
    print_human_info(loaded.image, options.max_symbols, &go_buildinfo);
  }
  return kExitOk;
}

int command_disasm(const std::vector<std::string_view>& arguments) {
  DisasmOptions options;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      options.json = true;
    } else if (argument == "--address") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--address needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --address value");
      }
      options.address = parsed;
    } else if (argument == "--count") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--count needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0 || parsed > kMaxDisassemblyCount) {
        return usage_error("invalid --count value");
      }
      options.count = static_cast<std::size_t>(parsed);
    } else if (argument == "--section") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--section needs a value");
      }
      options.section = std::string(value);
    } else if (try_parse_load_flag(arguments, i, options.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for disasm");
    } else if (options.path.empty()) {
      options.path = std::string(argument);
    } else {
      return usage_error("disasm accepts exactly one file");
    }
  }
  if (options.path.empty()) {
    return usage_error("disasm needs a file path");
  }
  return command_disasm_run(options);
}

int command_strings(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--min-length") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--min-length needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --min-length value");
      }
      request.min_string_length = static_cast<std::size_t>(parsed);
    } else if (argument == "--max-strings") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-strings needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-strings value");
      }
      request.max_strings = static_cast<std::size_t>(parsed);
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for strings");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("strings accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("strings needs a file path");
  }
  return command_analysis(request, "strings");
}

int command_functions(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (argument == "--function") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed)) {
        return usage_error("--function needs an address");
      }
      request.function_starts.push_back(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for functions");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("functions accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("functions needs a file path");
  }
  return command_analysis(request, "functions");
}

int command_callgraph(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (argument == "--function") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed)) {
        return usage_error("--function needs an address");
      }
      request.function_starts.push_back(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for callgraph");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("callgraph accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("callgraph needs a file path");
  }
  return command_analysis(request, "callgraph");
}

/// A Windows minidump (G15-T3): its architecture, exception, threads, modules and memory ranges.
int print_minidump(const LoadedBinary& loaded, bool json) {
  auto result = read_minidump(loaded.data.span());
  if (!result) {
    return fail(result.diagnostic());
  }
  const MinidumpInfo& dump = result.value();
  if (json) {
    std::string out = "{\n  \"format\": \"minidump\",\n";
    out += "  \"architecture\": " + quote(dump.architecture_name()) + ",\n";
    out += "  \"partial\": " + std::string(dump.partial ? "true" : "false") + ",\n";
    out += "  \"exception\": " +
           std::string(dump.has_exception
                           ? "{\"thread\": " + std::to_string(dump.exception.thread_id) +
                                 ", \"code\": " + quote(hex(dump.exception.code)) +
                                 ", \"address\": " + quote(hex(dump.exception.address)) + "}"
                           : "null") +
           ",\n";
    out += "  \"threads\": [";
    for (std::size_t i = 0; i < dump.threads.size(); ++i) {
      const MinidumpThread& thread = dump.threads[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"id\": " + std::to_string(thread.id) + ", \"pc\": " + quote(hex(thread.pc)) +
             ", \"sp\": " + quote(hex(thread.sp)) + "}";
    }
    out += "\n  ],\n  \"modules\": [";
    for (std::size_t i = 0; i < dump.modules.size(); ++i) {
      const MinidumpModule& module = dump.modules[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"base\": " + quote(hex(module.base)) +
             ", \"size\": " + std::to_string(module.size) + ", \"name\": " + quote(module.name) +
             "}";
    }
    out += "\n  ],\n  \"memory_ranges\": " + std::to_string(dump.memory.size()) + "\n}\n";
    std::fputs(out.c_str(), stdout);
    return kExitOk;
  }
  std::printf("minidump: %s, Windows %u.%u build %u%s\n", dump.architecture_name().c_str(),
              static_cast<unsigned>(dump.major_version), static_cast<unsigned>(dump.minor_version),
              static_cast<unsigned>(dump.build_number), dump.partial ? " (partial)" : "");
  if (dump.has_exception) {
    std::printf("exception %s in thread %u at %s\n", hex(dump.exception.code).c_str(),
                static_cast<unsigned>(dump.exception.thread_id),
                hex(dump.exception.address).c_str());
  }
  for (const MinidumpThread& thread : dump.threads) {
    std::printf("thread %u  pc %s  sp %s\n", static_cast<unsigned>(thread.id),
                hex(thread.pc).c_str(), hex(thread.sp).c_str());
  }
  for (const MinidumpModule& module : dump.modules) {
    std::printf("module %s %s %s\n", hex(module.base).c_str(), hex(module.size).c_str(),
                module.name.c_str());
  }
  std::printf("memory ranges: %zu\n", dump.memory.size());
  for (const Diagnostic& diagnostic : dump.diagnostics) {
    std::printf("note [%s]: %s\n", diagnostic.code.c_str(), diagnostic.message.c_str());
  }
  return kExitOk;
}

int command_core(const std::vector<std::string_view>& arguments) {
  std::string path;
  bool json = false;
  LoadOptions load_options;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      json = true;
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for core");
    } else if (path.empty()) {
      path = std::string(argument);
    } else {
      return usage_error("core accepts exactly one file");
    }
  }
  if (path.empty()) {
    return usage_error("core needs a file path");
  }
  LoadedBinary loaded;
  if (!load(path, loaded, load_options)) {
    return kExitFailure;
  }
  if (is_minidump(loaded.data.span())) {
    return print_minidump(loaded, json);
  }
  auto result = read_elf_core(loaded.image, loaded.data);
  if (!result) {
    return fail(result.diagnostic());
  }
  const CoreInfo& info = result.value();
  if (json) {
    std::string out = "{\n  \"process\": " + quote(info.process_name) + ",\n";
    out += "  \"partial\": " + std::string(info.partial ? "true" : "false") + ",\n";
    out += "  \"threads\": [";
    for (std::size_t i = 0; i < info.threads.size(); ++i) {
      const CoreThread& thread = info.threads[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"pid\": " + std::to_string(thread.pid) +
             ", \"signal\": " + std::to_string(thread.signal) +
             ", \"pc\": " + quote(hex(thread.pc)) + ", \"sp\": " + quote(hex(thread.sp)) + "}";
    }
    out += "\n  ],\n  \"mappings\": [";
    for (std::size_t i = 0; i < info.mappings.size(); ++i) {
      const CoreMapping& mapping = info.mappings[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"start\": " + quote(hex(mapping.start)) +
             ", \"end\": " + quote(hex(mapping.end)) +
             ", \"file_offset\": " + quote(hex(mapping.file_offset)) +
             ", \"path\": " + quote(mapping.path) + "}";
    }
    out += "\n  ]\n}\n";
    std::fputs(out.c_str(), stdout);
    return kExitOk;
  }
  std::printf("core of %s: %zu thread%s, %zu mapping%s%s\n", info.process_name.c_str(),
              info.threads.size(), info.threads.size() == 1 ? "" : "s", info.mappings.size(),
              info.mappings.size() == 1 ? "" : "s", info.partial ? " (partial)" : "");
  for (const CoreThread& thread : info.threads) {
    std::printf("thread %u  signal %d  pc %s  sp %s\n", static_cast<unsigned>(thread.pid),
                static_cast<int>(thread.signal), hex(thread.pc).c_str(), hex(thread.sp).c_str());
  }
  for (const CoreMapping& mapping : info.mappings) {
    std::printf("%s-%s  offset %s  %s\n", hex(mapping.start).c_str(), hex(mapping.end).c_str(),
                hex(mapping.file_offset).c_str(), mapping.path.c_str());
  }
  return kExitOk;
}

int command_debuginfo(const std::vector<std::string_view>& arguments) {
  std::string path;
  std::string debug_file;
  bool json = false;
  std::size_t max_items = 1000;
  LoadOptions load_options;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      json = true;
    } else if (argument == "--max-items") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed) || parsed == 0) {
        return usage_error("--max-items needs a positive value");
      }
      max_items = static_cast<std::size_t>(parsed);
    } else if (argument == "--debug-file") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--debug-file needs a path");
      }
      debug_file = std::string(value);
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for debuginfo");
    } else if (path.empty()) {
      path = std::string(argument);
    } else {
      return usage_error("debuginfo accepts exactly one file");
    }
  }
  if (path.empty()) {
    return usage_error("debuginfo needs a file path");
  }
  LoadedBinary loaded;
  if (!load(path, loaded, load_options)) {
    return kExitFailure;
  }
  auto result = read_debug_info(loaded.image, loaded.data);
  // A stripped binary keeps its debug information in a separate file, found by its build-id or
  // its debuglink (G07). That file is read in place of the binary's own sections.
  std::optional<LoadedBinary> separate;
  std::string separate_path;
  if (!debug_file.empty()) {
    // A file the user names is checked against the binary, and a mismatch is an error: it is
    // never used silently in place of the binary's own debug information.
    auto checked = check_separate_debug_file(loaded.image, loaded.data, debug_file);
    if (!checked) {
      return fail(checked.diagnostic());
    }
    auto opened = donkey::load_binary(checked.value());
    if (!opened) {
      return fail(opened.diagnostic());
    }
    separate_path = checked.value();
    separate = std::move(opened.value());
    result = read_debug_info(separate->image, separate->data);
  } else if (!result && result.diagnostic().code == "dwarf.not_present") {
    if (auto found = find_separate_debug_file(loaded.image, loaded.data, path)) {
      if (auto opened = donkey::load_binary(found.value())) {
        separate_path = found.value();
        separate = std::move(opened.value());
        result = read_debug_info(separate->image, separate->data);
      }
    }
  }
  if (!result) {
    return fail(result.diagnostic());
  }
  const DebugInfo& info = result.value();
  if (!separate_path.empty() && !json) {
    std::printf("separate debug file: %s\n", separate_path.c_str());
  }
  if (!json) {
    std::printf("DWARF %u-%u, %zu compile units, %zu functions, %zu variables, %zu types%s\n",
                static_cast<unsigned>(info.min_version), static_cast<unsigned>(info.max_version),
                info.compile_units, info.functions.size(), info.variables.size(), info.types.size(),
                info.partial ? " (partial)" : "");
    for (const std::string& producer : info.producers) {
      std::printf("producer: %s\n", producer.c_str());
    }
    std::size_t shown = 0;
    for (const DebugFunction& f : info.functions) {
      if (shown++ >= max_items) {
        break;
      }
      std::printf("%-18s %6llu B  %s", hex(f.address).c_str(),
                  static_cast<unsigned long long>(f.size), info.prototype(f).c_str());
      if (!f.file.empty()) {
        std::printf("  [%s:%u]", f.file.c_str(), f.line);
      }
      std::printf("  {%s}\n", f.provenance.label().c_str());
    }
    for (const DebugVariable& v : info.variables) {
      if (shown++ >= max_items) {
        break;
      }
      std::printf("%-18s var      %s %s  {%s}\n", hex(v.address).c_str(),
                  info.type_name(v.type).c_str(), v.name.c_str(), v.provenance.label().c_str());
    }
    for (const Diagnostic& d : info.diagnostics) {
      std::printf("diagnostic %s: %s\n", d.code.c_str(), d.message.c_str());
    }
    return kExitOk;
  }
  std::string out;
  out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
  out += "  \"tool\": \"donkey-cli\",\n";
  out += "  \"tool_version\": " + quote(version()) + ",\n";
  out += "  \"status\": " + quote(info.partial ? "Partial" : "Complete") + ",\n";
  out += "  \"format\": " + quote(info.format) + ",\n";
  out += "  \"versions\": [" + std::to_string(info.min_version) + ", " +
         std::to_string(info.max_version) + "],\n";
  out += "  \"compile_units\": " + std::to_string(info.compile_units) + ",\n";
  out += "  \"producers\": [";
  for (std::size_t i = 0; i < info.producers.size(); ++i) {
    out += (i == 0 ? "" : ", ") + quote(info.producers[i]);
  }
  out += "],\n  \"functions\": [";
  std::size_t written = 0;
  for (const DebugFunction& f : info.functions) {
    if (written >= max_items) {
      break;
    }
    out += written == 0 ? "\n" : ",\n";
    out += "    {\"address\": " + quote(hex(f.address)) + ", \"size\": " + std::to_string(f.size) +
           ", \"name\": " + quote(f.name) + ", \"prototype\": " + quote(info.prototype(f)) +
           ", \"return_type\": " + quote(info.type_name(f.return_type)) + ", \"parameters\": [";
    for (std::size_t p = 0; p < f.parameters.size(); ++p) {
      out += (p == 0 ? "" : ", ") + std::string("{\"name\": ") + quote(f.parameters[p].name) +
             ", \"type\": " + quote(info.type_name(f.parameters[p].type)) + "}";
    }
    out += "], \"file\": " + quote(f.file) + ", \"line\": " + std::to_string(f.line) +
           ", \"provenance\": " + quote(f.provenance.label()) + "}";
    ++written;
  }
  out += written == 0 ? "],\n" : "\n  ],\n";
  out += "  \"variables\": [";
  written = 0;
  for (const DebugVariable& v : info.variables) {
    if (written >= max_items) {
      break;
    }
    out += written == 0 ? "\n" : ",\n";
    out += "    {\"address\": " + quote(hex(v.address)) + ", \"name\": " + quote(v.name) +
           ", \"type\": " + quote(info.type_name(v.type)) +
           ", \"provenance\": " + quote(v.provenance.label()) + "}";
    ++written;
  }
  out += written == 0 ? "],\n" : "\n  ],\n";
  out += "  \"counts\": {\"functions\": " + std::to_string(info.functions.size()) +
         ", \"variables\": " + std::to_string(info.variables.size()) +
         ", \"types\": " + std::to_string(info.types.size()) + "},\n";
  out += "  \"diagnostics\": [";
  for (std::size_t i = 0; i < info.diagnostics.size(); ++i) {
    out += (i == 0 ? "" : ", ") + std::string("{\"code\": ") + quote(info.diagnostics[i].code) +
           ", \"message\": " + quote(info.diagnostics[i].message) + "}";
  }
  out += "]\n}\n";
  std::fwrite(out.data(), 1, out.size(), stdout);
  return kExitOk;
}

int command_xrefs(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--address") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--address needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --address value");
      }
      request.address = parsed;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for xrefs");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("xrefs accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("xrefs needs a file path");
  }
  return command_analysis(request, "xrefs");
}

int command_analyze(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for analyze");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("analyze accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("analyze needs a file path");
  }
  return command_analysis(request, "analyze");
}

int command_cfg(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--function") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--function needs an address");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --function address");
      }
      request.address = parsed;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for cfg");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("cfg accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("cfg needs a file path");
  }

  LoadedBinary loaded;
  if (!load(request.path, loaded, request.load_options)) {
    return kExitFailure;
  }
  AnalysisOptions options = analysis_options();
  options.max_instructions = request.max_instructions;
  auto result = analyze(loaded.image, loaded.data, options);
  if (!result) {
    return fail(result.diagnostic());
  }
  const AnalysisResult& analysis = result.value();

  const Function* function = nullptr;
  if (request.address.has_value()) {
    for (const Function& candidate : analysis.functions) {
      if (candidate.address == request.address.value()) {
        function = &candidate;
        break;
      }
    }
    if (function == nullptr) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.unknown_function",
                                   "no function starts at the requested address",
                                   request.address.value()));
    }
  }

  auto function_of_block = [&](const BasicBlock& block) -> const Function* {
    for (const Function& candidate : analysis.functions) {
      if (candidate.id == block.function) {
        return &candidate;
      }
    }
    return nullptr;
  };

  // Whether any block of `function_id` contains `address`. A shared tail block can belong
  // to two functions, so ownership is tested within the selected function's blocks, not
  // by the first block in the graph that holds the address.
  auto function_contains = [&](FunctionId function_id, std::uint64_t address) {
    for (const BasicBlock& block : analysis.cfg.blocks) {
      if (block.function == function_id && address >= block.address &&
          address < block.end_address) {
        return true;
      }
    }
    return false;
  };

  if (request.json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"status\": " + quote(analysis.cfg.partial ? "Partial" : "Complete") + ",\n";
    out += "  \"blocks\": [";
    std::size_t written = 0;
    for (const BasicBlock& block : analysis.cfg.blocks) {
      if (function != nullptr && block.function != function->id) {
        continue;
      }
      const Function* owner = function_of_block(block);
      out += written == 0 ? "\n" : ",\n";
      out += "    {\"address\": " + quote(hex(block.address)) +
             ", \"end_address\": " + quote(hex(block.end_address)) +
             ", \"function\": " + quote(hex(owner != nullptr ? owner->address : 0)) +
             ", \"instructions\": " + std::to_string(block.instruction_count) + "}";
      ++written;
    }
    out += written == 0 ? "],\n" : "\n  ],\n";
    out += "  \"edges\": [";
    written = 0;
    for (const CfgEdge& edge : analysis.cfg.edges) {
      if (function != nullptr) {
        const BasicBlock* owner = nullptr;
        for (const BasicBlock& block : analysis.cfg.blocks) {
          if (edge.from >= block.address && edge.from < block.end_address) {
            owner = &block;
            break;
          }
        }
        if (owner == nullptr || owner->function != function->id) {
          continue;
        }
      }
      out += written == 0 ? "\n" : ",\n";
      out += "    {\"from\": " + quote(hex(edge.from)) +
             ", \"to\": " + (edge.to == 0 ? std::string("null") : quote(hex(edge.to))) +
             ", \"kind\": " + quote(cfg_edge_kind_name(edge.kind)) + "}";
      ++written;
    }
    out += written == 0 ? "],\n" : "\n  ],\n";
    // The joined target record of each indirect call (G21-T6-S2): its state says whether the
    // targets are the whole set, and only a complete record resolved edges.
    out += "  \"indirect_calls\": [";
    written = 0;
    for (const IndirectCallTargets& record : analysis.cfg.indirect_calls) {
      if (function != nullptr && !function_contains(function->id, record.site)) {
        continue;
      }
      out += written == 0 ? "\n" : ",\n";
      out += "    {\"site\": " + quote(hex(record.site)) +
             ", \"state\": " + quote(indirect_call_targets_state_name(record.state)) +
             ", \"complete\": " + (record.complete() ? "true" : "false") + ", \"targets\": [";
      for (std::size_t i = 0; i < record.targets.size(); ++i) {
        out += (i == 0 ? "" : ", ") + quote(hex(record.targets[i]));
      }
      out += "]}";
      ++written;
    }
    out += written == 0 ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  for (const Function& candidate : analysis.functions) {
    if (function != nullptr && candidate.id != function->id) {
      continue;
    }
    std::printf("%s  %s  blocks=%u  %s\n", hex(candidate.address).c_str(),
                display_name(candidate.name).c_str(), candidate.block_count,
                candidate.estimated ? "[estimated]" : "[complete]");
    for (const BasicBlock& block : analysis.cfg.blocks) {
      if (block.function != candidate.id) {
        continue;
      }
      std::printf("  block %s..%s (%u instructions)\n", hex(block.address).c_str(),
                  hex(block.end_address).c_str(), block.instruction_count);
    }
    for (const CfgEdge& edge : analysis.cfg.edges) {
      bool owned = false;
      for (const BasicBlock& block : analysis.cfg.blocks) {
        if (block.function == candidate.id && edge.from >= block.address &&
            edge.from < block.end_address) {
          owned = true;
          break;
        }
      }
      if (!owned) {
        continue;
      }
      std::printf("  %s -> %s  %s\n", hex(edge.from).c_str(),
                  edge.to == 0 ? "<indirect>" : hex(edge.to).c_str(),
                  cfg_edge_kind_name(edge.kind));
    }
    for (const IndirectCallTargets& record : analysis.cfg.indirect_calls) {
      if (!function_contains(candidate.id, record.site)) {
        continue;
      }
      std::printf("  indirect %s  %s  %s", hex(record.site).c_str(),
                  indirect_call_targets_state_name(record.state),
                  record.complete() ? "complete" : "incomplete");
      for (const std::uint64_t target : record.targets) {
        std::printf(" %s", hex(target).c_str());
      }
      std::printf("\n");
    }
  }
  return kExitOk;
}

/// The structure class and reasons of a lifted function, as a JSON object (G8 and G04-T5 audit).
std::string structure_json(const IrFunction& function) {
  const StructureVerdict verdict = classify_structure(function);
  const char* name = verdict.cls == StructureClass::Structured       ? "structured"
                     : verdict.cls == StructureClass::GotoStructured ? "goto_structured"
                                                                     : "other";
  return "{\"class\": " + quote(name) + ", \"reason\": " + quote(verdict.reason) +
         ", \"irreducible\": " + (verdict.irreducible ? "true" : "false") +
         ", \"gotos\": " + std::to_string(verdict.gotos) +
         ", \"oracle_rejections\": " + std::to_string(verdict.oracle_rejections) +
         ", \"oracle_detail\": " + quote(verdict.oracle_detail) + "}";
}

/// The calls of a lifted function that carry a proven indirect target set (G21-T6-S5), as JSON:
/// the call's address, its sorted targets and that its signature was inferred from their
/// agreement. A call the analysis did not resolve is not listed: it keeps its indirect operand
/// and no signature, exactly as before.
std::string indirect_calls_json(const IrFunction& function) {
  std::string out = "[";
  bool first = true;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op != IrOp::Call || statement.indirect_targets.empty()) {
        continue;
      }
      out += first ? "" : ", ";
      first = false;
      out += "{\"address\": " + quote(hex(statement.source_address)) + ", \"targets\": [";
      for (std::size_t i = 0; i < statement.indirect_targets.size(); ++i) {
        out += (i == 0 ? "" : ", ") + quote(hex(statement.indirect_targets[i]));
      }
      out += "], \"signature_inferred\": " +
             std::string(statement.signature_inferred ? "true" : "false") + "}";
    }
  }
  out += "]";
  return out;
}

/// A library prototype as the lifter takes it (G22-T4), or nothing when a parameter or the result
/// is not an integer, enum or pointer (donkey::register_prototype).
std::optional<donkey::CallPrototype> call_prototype_of(const donkey::TypeTable& table,
                                                       const donkey::TypeDefinition& function,
                                                       const std::string& source) {
  auto form = donkey::register_prototype(table, function);
  if (!form) {
    return std::nullopt;
  }
  donkey::CallPrototype out;
  out.parameter_widths = std::move(form->parameter_widths);
  out.return_width = form->return_width;
  out.variadic = form->variadic;
  out.source = source;
  return out;
}

int command_decompile(const std::vector<std::string_view>& arguments) {
  AnalysisRequest request;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--function") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--function needs an address");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --function address");
      }
      request.address = parsed;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (argument == "--max-functions") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed) || parsed == 0) {
        return usage_error("--max-functions needs a positive value");
      }
      request.max_functions = static_cast<std::size_t>(parsed);
    } else if (argument == "--project") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--project needs a database path");
      }
      request.project_path = std::string(value);
    } else if (argument == "--no-pseudocode") {
      request.no_pseudocode = true;
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for decompile");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("decompile accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("decompile needs a file path");
  }
  if (request.no_pseudocode && !request.json) {
    return usage_error("--no-pseudocode needs --json");
  }

  LoadedBinary loaded;
  if (!load(request.path, loaded, request.load_options)) {
    return kExitFailure;
  }
  AnalysisOptions options = analysis_options();
  options.max_instructions = request.max_instructions;
  auto analysis = analyze(loaded.image, loaded.data, options);
  if (!analysis) {
    return fail(analysis.diagnostic());
  }

  std::vector<const Function*> selected;
  if (request.address.has_value()) {
    for (const Function& function : analysis.value().functions) {
      if (function.address == request.address.value()) {
        selected.push_back(&function);
        break;
      }
    }
    if (selected.empty()) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.unknown_function",
                                   "no function starts at the requested address",
                                   request.address.value()));
    }
  } else {
    for (const Function& function : analysis.value().functions) {
      selected.push_back(&function);
    }
  }

  // The local names the project saved for this binary (G12-T3). They are applied after the debug
  // names, so a user name wins.
  std::map<std::uint64_t, std::vector<UserLocalName>> user_names;
  // The local types saved with them (G12-T3), applied after the names so the printed declaration
  // carries the final name. Display only: no statement or width changes.
  std::map<std::uint64_t, std::vector<UserLocalType>> user_types;
  std::map<std::uint64_t, std::string> library_prototype_notes;
  std::map<std::uint64_t, donkey::CallPrototype> call_prototypes;
  // The strings the project defines, as the literals the pseudocode prints (G12-T2).
  PseudocodeOptions pseudo_options;
  // The function starts of the image, for the verifier that guards the printer (G21-T6-S5): a
  // proven indirect call target must be one of them. Sorted and unique for its binary search.
  std::vector<std::uint64_t> function_starts;
  function_starts.reserve(analysis.value().functions.size());
  for (const Function& function : analysis.value().functions) {
    function_starts.push_back(function.address);
  }
  std::sort(function_starts.begin(), function_starts.end());
  function_starts.erase(std::unique(function_starts.begin(), function_starts.end()),
                        function_starts.end());
  pseudo_options.function_starts = &function_starts;
  if (!request.project_path.empty()) {
    auto project = Project::open(request.project_path);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto images = project.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    std::optional<std::int64_t> image_id;
    for (const ProjectImage& image : images.value()) {
      if (image.sha256 == loaded.image.sha256) {
        image_id = image.id;
        break;
      }
    }
    if (!image_id) {
      return fail(Diagnostic::make(
          Status::InvalidInput, "cli.project_image_missing",
          "the project has no image of this binary; save it with project save first"));
    }
    auto names = project.value().local_names(*image_id);
    if (!names) {
      return fail(names.diagnostic());
    }
    for (const LocalName& entry : names.value()) {
      user_names[entry.function_address].push_back(UserLocalName{entry.variable, entry.name});
    }
    auto types = project.value().local_types(*image_id);
    if (!types) {
      return fail(types.diagnostic());
    }
    for (const LocalType& entry : types.value()) {
      user_types[entry.function_address].push_back(UserLocalType{entry.variable, entry.type});
    }
    auto rows = project.value().annotations(*image_id);
    if (!rows) {
      return fail(rows.diagnostic());
    }
    pseudo_options.string_literals = string_literals(rows.value(), loaded.image, loaded.data);
    // Library prototypes (G22-T3) are noted on the stub they apply to, with the library that
    // brought each, and calls through the stub take their arguments from them (G22-T4).
    auto applications = project.value().type_applications(*image_id);
    if (!applications) {
      return fail(applications.diagnostic());
    }
    auto table = project.value().types();
    if (!table) {
      return fail(table.diagnostic());
    }
    auto libraries = project.value().type_libraries();
    if (!libraries) {
      return fail(libraries.diagnostic());
    }
    // Each prototype names the library that brought it (its type's `library`).
    std::map<std::int64_t, std::string> library_names;
    for (const donkey::TypeLibraryRecord& library : libraries.value()) {
      library_names[library.id] = library.library + " " + library.library_version;
    }
    for (const donkey::TypeApplication& application : applications.value()) {
      const donkey::TypeDefinition* type = table.value().find(application.type_id);
      if (application.kind != donkey::TypeApplicationKind::FunctionPrototype ||
          application.source != donkey::TypeProvenance::Library || type == nullptr) {
        continue;
      }
      const auto library = library_names.find(type->library);
      library_prototype_notes[application.address] =
          (library == library_names.end() ? std::string("library prototype")
                                          : "library prototype (" + library->second + ")") +
          ": " + donkey::c_declaration(table.value(), application.type_id, type->name);
      if (type->kind == donkey::TypeKind::Function && library != library_names.end()) {
        if (auto prototype = call_prototype_of(table.value(), *type, library->second)) {
          call_prototypes[application.address] = std::move(*prototype);
        }
      }
    }
  }

  // The DWARF of the binary, when it has any, names the parameters and the frame slots of
  // each function (G04-T4). Naming is display-only and changes no statement.
  std::optional<DebugInfo> debug;
  if (auto read = read_debug_info(loaded.image, loaded.data); read.has_value()) {
    debug = std::move(read.value());
  }
  // One cache of callee summaries for the whole image (G21-T2): each callee is summarised once,
  // whichever function calls it first.
  LiftOptions lift_options;
  lift_options.call_summaries = std::make_shared<CallSummaryCache>();
  lift_options.file_bytes = loaded.data;
  lift_options.call_prototypes =
      std::make_shared<const std::map<std::uint64_t, donkey::CallPrototype>>(
          std::move(call_prototypes));
  // The image's C++ RTTI (G10-T3) names virtual calls through a vtable slot the IR proves. An
  // image without it (or with an unsupported one) simply has no named virtual call.
  if (auto rtti = read_rtti(loaded.image, loaded.data); rtti.has_value()) {
    lift_options.rtti = std::make_shared<const donkey::RttiInfo>(std::move(rtti.value()));
  }
  auto lift_named = [&](const Function& function) {
    auto lifted = lift_function(loaded.image, analysis.value(), function, lift_options);
    if (lifted && debug) {
      if (const DebugFunction* named = debug->function_at(function.address)) {
        (void)apply_debug_parameter_names(lifted.value(), *named, *debug);
        (void)apply_debug_stack_names(lifted.value(), *named, *debug, loaded.image.architecture);
      }
    }
    if (lifted) {
      if (const auto note = library_prototype_notes.find(function.address);
          note != library_prototype_notes.end()) {
        lifted.value().add_note("library_prototype", note->second);
      }
      if (const auto found = user_names.find(function.address); found != user_names.end()) {
        auto applied = apply_user_local_names(lifted.value(), found->second);
        if (!applied) {
          return make_error<IrFunction>(applied.diagnostic().status, applied.diagnostic().code,
                                        applied.diagnostic().message);
        }
      }
      if (const auto found = user_types.find(function.address); found != user_types.end()) {
        auto applied = apply_user_local_types(lifted.value(), found->second);
        if (!applied) {
          return make_error<IrFunction>(applied.diagnostic().status, applied.diagnostic().code,
                                        applied.diagnostic().message);
        }
      }
    }
    return lifted;
  };
  // A name or type the decompiler refuses fails the command before any output, instead of
  // showing up as an unsupported function.
  for (const Function* function : selected) {
    if (user_names.count(function->address) == 0 && user_types.count(function->address) == 0) {
      continue;
    }
    auto checked = lift_named(*function);
    if (!checked && checked.diagnostic().code.rfind("ir.local_", 0) == 0) {
      return fail(checked.diagnostic());
    }
  }
  if (request.json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    // The cap is stated, never silent: total_functions counts every function of the binary that
    // this run selected, shown_functions the ones printed below.
    const std::size_t shown = std::min(selected.size(), request.max_functions);
    out += "  \"total_functions\": " + std::to_string(selected.size()) + ",\n";
    out += "  \"shown_functions\": " + std::to_string(shown) + ",\n";
    out += "  \"max_functions\": " + std::to_string(request.max_functions) + ",\n";
    out += std::string("  \"truncated\": ") + (shown < selected.size() ? "true" : "false") + ",\n";
    // The analysis's own state: a resource limit (`analysis.instruction_limit`, ...) means it
    // stopped early, so functions may be missing from the list, not only cut by --max-functions.
    out += std::string("  \"analysis_partial\": ") + (analysis.value().partial ? "true" : "false") +
           ",\n";
    {
      std::set<std::string> codes;
      for (const Diagnostic& diagnostic : analysis.value().diagnostics) {
        codes.insert(diagnostic.code);
      }
      out += "  \"analysis_diagnostics\": [";
      bool first_code = true;
      for (const std::string& code : codes) {
        out += (first_code ? "" : ", ") + quote(code);
        first_code = false;
      }
      out += "],\n";
    }
    out += "  \"functions\": [";
    std::size_t written = 0;
    for (const Function* function : selected) {
      if (written >= request.max_functions) {
        break;
      }
      auto lifted = lift_named(*function);
      out += written == 0 ? "\n" : ",\n";
      if (!lifted) {
        out += "    {\"address\": " + quote(hex(function->address)) +
               ", \"name\": " + quote(display_name(function->name)) +
               ", \"status\": \"Unsupported\", \"code\": " + quote(lifted.diagnostic().code) +
               (request.no_pseudocode ? std::string("}") : std::string(", \"pseudocode\": null}"));
        ++written;
        continue;
      }
      auto pseudo_res = format_pseudocode_lines(lifted.value(), pseudo_options);
      if (!pseudo_res) {
        out += "    {\"address\": " + quote(hex(function->address)) +
               ", \"name\": " + quote(display_name(function->name)) +
               ", \"status\": \"InvalidIR\", \"code\": " + quote(pseudo_res.diagnostic().code) +
               (request.no_pseudocode ? std::string("}") : std::string(", \"pseudocode\": null}"));
        ++written;
        continue;
      }
      const Pseudocode& pc = pseudo_res.value();
      // The lifter's notes, in order: why a function is Partial, and what its result assumes.
      std::string notes = "[";
      for (std::size_t n = 0; n < lifted.value().notes.size(); ++n) {
        notes += (n == 0 ? "" : ", ") + quote(lifted.value().notes[n]);
      }
      notes += "]";
      std::string structured_notes = "[";
      std::set<std::string> structured_texts;
      std::size_t structured_count = 0;
      for (const IrNote& sn : lifted.value().structured_notes) {
        structured_texts.insert(sn.text);
        structured_notes += (structured_count++ == 0 ? "" : ", ") + std::string("{\"code\": ") +
                            quote(sn.code) + ", \"text\": " + quote(sn.text);
        if (sn.address.has_value()) {
          structured_notes += ", \"address\": " + quote(hex(*sn.address));
        }
        structured_notes += "}";
      }
      for (const std::string& note : lifted.value().notes) {
        if (!structured_texts.contains(note)) {
          structured_notes += (structured_count++ == 0 ? "" : ", ") +
                              std::string("{\"code\": \"note\", \"text\": ") + quote(note) + "}";
        }
      }
      structured_notes += "]";
      // The text of each distinct Unsupported statement ("rol rdx, cl", "syscall"): an
      // instruction that is not lifted makes the function Partial without a note of its own.
      std::string unsupported = "[";
      std::set<std::string> unsupported_seen;
      for (const IrBlock& block : lifted.value().blocks) {
        for (const IrStatement& statement : block.statements) {
          if (statement.op == IrOp::Unsupported && unsupported_seen.insert(statement.text).second) {
            unsupported += (unsupported_seen.size() == 1 ? "" : ", ") + quote(statement.text);
          }
        }
      }
      unsupported += "]";
      // Each call left without arguments and a result, and what kind of target it has (G21 call
      // census): the measurement counts which kind keeps how many functions Partial. A call
      // through a register or memory also has its operand class (G21-T6-S1), and the targets the
      // analysis proved for a bounded table.
      std::string unresolved = "[";
      for (std::size_t n = 0; n < lifted.value().unresolved_calls.size(); ++n) {
        const IrUnresolvedCall& call = lifted.value().unresolved_calls[n];
        const std::string operand_class =
            call.operand_class == IrUnresolvedCall::OperandClass::None
                ? std::string()
                : ", \"class\": " + quote(unresolved_call_class_name(call.operand_class));
        const std::string target =
            call.target == 0 ? std::string() : ", \"target\": " + quote(hex(call.target));
        std::string targets;
        if (!call.targets.empty()) {
          targets = ", \"targets\": [";
          for (std::size_t t = 0; t < call.targets.size(); ++t) {
            targets += (t == 0 ? "" : ", ") + quote(hex(call.targets[t]));
          }
          targets += "]";
        }
        const std::string dropped =
            call.dropped_targets == 0
                ? std::string()
                : ", \"dropped_targets\": " + std::to_string(call.dropped_targets);
        const std::string name =
            call.name.empty() ? std::string() : ", \"name\": " + quote(call.name);
        unresolved += (n == 0 ? "" : ", ") + std::string("{\"address\": ") +
                      quote(hex(call.address)) +
                      ", \"kind\": " + quote(unresolved_call_kind_name(call.kind)) + operand_class +
                      target + targets + dropped + name + "}";
      }
      unresolved += "]";
      out += "    {\"address\": " + quote(hex(function->address)) +
             ", \"name\": " + quote(display_name(function->name)) +
             ", \"status\": " + quote(lifted.value().partial ? "Partial" : "Complete") +
             ", \"signature_inferred\": " + (lifted.value().signature_inferred ? "true" : "false") +
             ", \"indirect_calls\": " + indirect_calls_json(lifted.value()) +
             ", \"blocks\": " + std::to_string(lifted.value().blocks.size()) +
             ", \"structure\": " + structure_json(lifted.value()) +
             ", \"structured_notes\": " + structured_notes + ", \"notes\": " + notes +
             ", \"unsupported\": " + unsupported + ", \"unresolved_calls\": " + unresolved;
      if (request.no_pseudocode) {
        out += "}";
        ++written;
        continue;
      }
      out += ", \"pseudocode\": " + quote(pc.full_text) + ", \"source_map\": [";
      for (std::size_t li = 0; li < pc.lines.size(); ++li) {
        out += li == 0 ? "\n" : ",\n";
        out +=
            "        {\"line\": " + std::to_string(li + 1) +
            ", \"text\": " + quote(pc.lines[li].text) + ", \"source_address\": " +
            (pc.lines[li].has_source_address ? quote(hex(pc.lines[li].source_address)) : "null") +
            "}";
      }
      out += pc.lines.empty() ? "]}" : "\n      ]}";
      ++written;
    }
    out += written == 0 ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  const std::size_t text_shown = std::min(selected.size(), request.max_functions);
  bool first = true;
  for (std::size_t index = 0; index < text_shown; ++index) {
    const Function* function = selected[index];
    if (!first) {
      std::printf("\n");
    }
    first = false;
    auto lifted = lift_named(*function);
    if (!lifted) {
      std::printf("// %s: unsupported (%s)\n", display_name(function->name).c_str(),
                  lifted.diagnostic().code.c_str());
      continue;
    }
    auto text = format_pseudocode(lifted.value(), pseudo_options);
    if (!text) {
      std::printf("// %s: rejected IR (%s: %s)\n", display_name(function->name).c_str(),
                  text.diagnostic().code.c_str(), text.diagnostic().message.c_str());
      continue;
    }
    std::fwrite(text.value().data(), 1, text.value().size(), stdout);
  }
  if (text_shown < selected.size()) {
    std::printf(
        "\n// truncated: showing %zu of %zu functions; raise the limit with "
        "--max-functions N\n",
        text_shown, selected.size());
  }
  return kExitOk;
}

int command_emulate(const std::vector<std::string_view>& arguments) {
  EmulateOptions request;
  std::uint64_t map_bytes_total = 0;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--function") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--function needs an address");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --function address");
      }
      if (request.function_address.has_value()) {
        return usage_error("--function is given twice");
      }
      request.function_address = parsed;
    } else if (argument == "--arg") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--arg needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --arg value");
      }
      request.arguments.push_back(parsed);
    } else if (argument == "--register") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--register needs NAME=VALUE");
      }
      const std::size_t equal = value.find('=');
      std::uint64_t parsed = 0;
      if (equal == std::string_view::npos || equal == 0 ||
          !parse_u64(value.substr(equal + 1), parsed)) {
        return usage_error("invalid --register value (expected NAME=VALUE)");
      }
      request.registers.emplace_back(std::string(value.substr(0, equal)), parsed);
    } else if (argument == "--map") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--map needs ADDRESS=HEXBYTES");
      }
      const std::size_t equal = value.find('=');
      std::uint64_t parsed = 0;
      std::vector<std::uint8_t> bytes;
      if (equal == std::string_view::npos || !parse_u64(value.substr(0, equal), parsed) ||
          !parse_emulate_hex_bytes(value.substr(equal + 1), bytes)) {
        return usage_error("invalid --map value (expected ADDRESS=HEXBYTES)");
      }
      if (parsed > std::numeric_limits<std::uint64_t>::max() - bytes.size()) {
        // Refused here: a range that runs past the top of the address space
        // has no end, and saturating it would hide an overlap.
        return usage_error("--map region runs past the top of the address space");
      }
      map_bytes_total += bytes.size();
      if (map_bytes_total > kMaxMapBytesTotal) {
        return usage_error("--map regions total more than 16 MiB");
      }
      request.maps.emplace_back(parsed, std::move(bytes));
    } else if (argument == "--max-steps") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-steps needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0 || parsed > kMaxEmulateSteps) {
        return usage_error("invalid --max-steps value (expected 1 to 100000000)");
      }
      request.max_steps = static_cast<std::size_t>(parsed);
    } else if (argument == "--stack-size") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--stack-size needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed < kMinEmulateStack || parsed > kMaxEmulateStack) {
        return usage_error("invalid --stack-size value (expected 4096 to 16777216)");
      }
      request.stack_size = static_cast<std::size_t>(parsed);
    } else if (argument == "--writable-image") {
      request.writable_image = true;
    } else if (argument == "--heap-size") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--heap-size needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed > kMaxEmulateHeap) {
        return usage_error("invalid --heap-size value (expected 0 to 67108864)");
      }
      request.heap_size = static_cast<std::size_t>(parsed);
    } else if (argument == "--import-return") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--import-return needs NAME_OR_ADDRESS=VALUE");
      }
      const std::size_t equal = value.find('=');
      std::uint64_t parsed = 0;
      if (equal == std::string_view::npos || equal == 0 ||
          !parse_u64(value.substr(equal + 1), parsed)) {
        return usage_error("invalid --import-return value (expected NAME_OR_ADDRESS=VALUE)");
      }
      EmulateImportReturn spec;
      spec.value = parsed;
      const std::string_view key = value.substr(0, equal);
      std::uint64_t address = 0;
      if (parse_u64(key, address)) {
        spec.by_address = true;
        spec.address = address;
      } else {
        spec.name = std::string(key);
      }
      request.import_returns.push_back(std::move(spec));
    } else if (argument == "--start") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--start needs an address");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --start address");
      }
      if (request.start_address.has_value()) {
        return usage_error("--start is given twice");
      }
      request.start_address = parsed;
    } else if (argument == "--flags") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--flags needs a flag specification");
      }
      if (request.initial_flags.has_value()) {
        return usage_error("--flags is given twice");
      }
      IrFlagBits parsed_flags;
      const auto parse_flag_spec = [&](std::string_view spec, IrFlagBits& out) -> bool {
        if (spec.empty()) {
          return false;
        }
        bool saw_whole = false;
        bool saw_bit = false;
        std::set<std::string> seen;
        std::size_t pos = 0;
        while (pos <= spec.size()) {
          const std::size_t comma = spec.find(',', pos);
          const std::string_view token =
              comma == std::string_view::npos ? spec.substr(pos) : spec.substr(pos, comma - pos);
          if (token.empty()) {
            return false;
          }
          const std::size_t eq = token.find('=');
          if (eq == std::string_view::npos || eq == 0 || eq + 1 == token.size()) {
            return false;
          }
          std::string key(token.substr(0, eq));
          for (char& ch : key) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
          }
          const std::string_view val_text = token.substr(eq + 1);
          if (!seen.insert(key).second) {
            return false;
          }
          std::uint64_t parsed = 0;
          if (!parse_u64(val_text, parsed)) {
            return false;
          }
          if (key == "rflags" || key == "nzcv" || key == "pstate") {
            if (saw_bit || saw_whole) {
              return false;
            }
            saw_whole = true;
            if (key == "rflags") {
              out.cf = (parsed & 0x1ULL) != 0;
              out.pf = (parsed & 0x4ULL) != 0;
              out.zf = (parsed & 0x40ULL) != 0;
              out.sf = (parsed & 0x80ULL) != 0;
              out.of = (parsed & 0x800ULL) != 0;
              out.nzcv = static_cast<std::uint8_t>((out.sf ? 8U : 0U) | (out.zf ? 4U : 0U) |
                                                   (out.cf ? 2U : 0U) | (out.of ? 1U : 0U));
            } else if (key == "nzcv") {
              if (parsed > 0xFU) {
                return false;
              }
              out.nzcv = static_cast<std::uint8_t>(parsed);
              out.sf = (out.nzcv & 8U) != 0;
              out.zf = (out.nzcv & 4U) != 0;
              out.cf = (out.nzcv & 2U) != 0;
              out.of = (out.nzcv & 1U) != 0;
              out.pf = false;
            } else {
              out.nzcv = static_cast<std::uint8_t>((parsed >> 28U) & 0xFU);
              out.sf = (out.nzcv & 8U) != 0;
              out.zf = (out.nzcv & 4U) != 0;
              out.cf = (out.nzcv & 2U) != 0;
              out.of = (out.nzcv & 1U) != 0;
              out.pf = false;
            }
          } else if (key == "cf" || key == "zf" || key == "sf" || key == "of" || key == "pf") {
            if (saw_whole || parsed > 1ULL) {
              return false;
            }
            saw_bit = true;
            const bool bit = parsed != 0;
            if (key == "cf") {
              out.cf = bit;
            } else if (key == "zf") {
              out.zf = bit;
            } else if (key == "sf") {
              out.sf = bit;
            } else if (key == "of") {
              out.of = bit;
            } else {
              out.pf = bit;
            }
          } else {
            return false;
          }
          if (comma == std::string_view::npos) {
            break;
          }
          pos = comma + 1;
        }
        if (saw_bit) {
          out.nzcv = static_cast<std::uint8_t>((out.sf ? 8U : 0U) | (out.zf ? 4U : 0U) |
                                               (out.cf ? 2U : 0U) | (out.of ? 1U : 0U));
        }
        return saw_whole || saw_bit;
      };
      if (!parse_flag_spec(value, parsed_flags)) {
        return usage_error(
            "invalid --flags value (expected rflags=V, pstate=V, nzcv=0..15, or "
            "cf/zf/sf/of/pf=0|1)");
      }
      request.initial_flags = parsed_flags;
    } else if (argument == "--canary") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--canary needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed)) {
        return usage_error("invalid --canary value");
      }
      if (request.canary.has_value()) {
        return usage_error("--canary is given twice");
      }
      request.canary = parsed;
    } else if (argument == "--max-instructions") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--max-instructions needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for emulate");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("emulate accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("emulate needs a file path");
  }
  if (!request.function_address.has_value()) {
    return usage_error("emulate needs --function ADDRESS");
  }

  LoadedBinary loaded;
  if (!load(request.path, loaded, request.load_options)) {
    return kExitFailure;
  }
  AnalysisOptions options = analysis_options();
  options.max_instructions = request.max_instructions;
  auto analysis = analyze(loaded.image, loaded.data, options);
  if (!analysis) {
    return fail(analysis.diagnostic());
  }
  const Function* function = nullptr;
  for (const Function& candidate : analysis.value().functions) {
    if (candidate.address == request.function_address.value()) {
      function = &candidate;
      break;
    }
  }
  if (function == nullptr) {
    return fail(Diagnostic::make(Status::InvalidInput, "cli.unknown_function",
                                 "no function starts at the requested address",
                                 request.function_address.value()));
  }

  // The stack top: a 32-bit x86 image's stack lies below 2^32, where its
  // 32-bit addresses reach it; the other architectures use the 64-bit default.
  const std::uint64_t stack_top =
      loaded.image.architecture == Architecture::X86 ? 0x7fff'f000ULL : 0x7fff'f000'0000ULL;
  // The emulation memory bounds, computed before anything is copied.
  if (const auto bounds =
          emulation_memory_bounds(loaded.image, request.stack_size,
                                  static_cast<std::size_t>(map_bytes_total), request.heap_size);
      !bounds) {
    return fail(bounds.diagnostic());
  }
  // A --map region that overlaps another map, an image section or the stack
  // is a usage error, never a partial map.
  for (std::size_t a = 0; a < request.maps.size(); ++a) {
    const auto& [a_base, a_bytes] = request.maps[a];
    for (std::size_t b = a + 1; b < request.maps.size(); ++b) {
      const auto& [b_base, b_bytes] = request.maps[b];
      if (ranges_overlap(a_base, a_bytes.size(), b_base, b_bytes.size())) {
        return usage_error("--map regions overlap");
      }
    }
    for (const Section& section : loaded.image.sections) {
      if (section.virtual_size != 0 &&
          ranges_overlap(a_base, a_bytes.size(), section.address, section.virtual_size)) {
        return usage_error("--map region overlaps an image section");
      }
    }
    if (ranges_overlap(a_base, a_bytes.size(), stack_top - request.stack_size,
                       request.stack_size)) {
      return usage_error("--map region overlaps the emulation stack");
    }
  }

  auto summaries = std::make_shared<CallSummaryCache>();
  LiftOptions lift_options;
  lift_options.call_summaries = summaries;
  lift_options.file_bytes = loaded.data;
  auto lifted = lift_function(loaded.image, analysis.value(), *function, lift_options);
  if (!lifted) {
    return fail(lifted.diagnostic());
  }
  if (const auto verified = verify_ir(lifted.value()); !verified) {
    return fail(
        Diagnostic::make(verified.diagnostic().status, "emulation.invalid_ir",
                         "the lifted IR does not verify: " + verified.diagnostic().message));
  }

  // `--import-return` specs are matched against the lifted function's
  // `call_names` (and its unresolved calls) and the analysis's import names
  // and addresses, before anything runs: an unmatched or duplicated spec is
  // a usage error listing the offenders, never a silently unused answer.
  if (!request.import_returns.empty()) {
    std::set<std::string> known_names;
    std::set<std::uint64_t> known_addresses;
    for (const auto& [address, name] : lifted.value().call_names) {
      known_addresses.insert(address);
      known_names.insert(name);
    }
    for (const IrUnresolvedCall& call : lifted.value().unresolved_calls) {
      if (!call.name.empty()) {
        known_names.insert(call.name);
      }
      if (call.target != 0) {
        known_addresses.insert(call.target);
      }
    }
    for (const Function& candidate : analysis.value().functions) {
      if (!candidate.import_name.empty()) {
        known_names.insert(candidate.import_name);
        known_addresses.insert(candidate.address);
      }
      if (!candidate.stub_target.empty()) {
        known_names.insert(candidate.stub_target);
        known_addresses.insert(candidate.address);
      }
    }
    for (const auto& [slot, name] : analysis.value().import_slots) {
      known_addresses.insert(slot);
      known_names.insert(name);
    }
    for (const auto& [address, bound] : analysis.value().c_library_imports) {
      known_addresses.insert(address);
      if (!bound.name.empty()) {
        known_names.insert(bound.name);
      }
    }
    std::set<std::string> seen;
    std::string offenders;
    for (const EmulateImportReturn& spec : request.import_returns) {
      const std::string label = spec.by_address ? hex(spec.address) : spec.name;
      const std::string seen_key =
          spec.by_address ? "a:" + std::to_string(spec.address) : "n:" + spec.name;
      const bool matched = spec.by_address ? known_addresses.count(spec.address) != 0
                                           : known_names.count(spec.name) != 0;
      if (!matched || seen.count(seen_key) != 0) {
        if (!offenders.empty()) {
          offenders += ", ";
        }
        offenders +=
            label + (seen.count(seen_key) != 0 ? " (given twice)" : " (matches no import call)");
      }
      seen.insert(seen_key);
    }
    if (!offenders.empty()) {
      std::fprintf(stderr, "donkey-cli: --import-return %s\n", offenders.c_str());
      return kExitUsage;
    }
  }

  IrEvalMemory memory(loaded.image, loaded.data, request.writable_image);
  for (const auto& [base, bytes] : request.maps) {
    if (!memory.add_region(base, bytes)) {
      return usage_error("--map region overlaps existing memory");
    }
  }
  EmulateCallees callees(loaded.image, analysis.value(), summaries, loaded.data);
  IrEmulationOptions emulate_options;
  emulate_options.eval.architecture = loaded.image.architecture;
  emulate_options.eval.convention = emulate_convention(loaded.image);
  emulate_options.eval.max_steps = request.max_steps;
  emulate_options.eval.stack_size = request.stack_size;
  emulate_options.eval.stack_top = stack_top;
  emulate_options.eval.heap_size = request.heap_size;
  emulate_options.eval.thread_canary = request.canary;
  emulate_options.start_source_address = request.start_address;
  emulate_options.initial_flags = request.initial_flags;
  emulate_options.eval.callees = callees.get();
  // The CLI's import hook (G27-T2): `--import-return` answers a call the
  // library models and the callee IR did not, by name or by called/slot
  // address. It invents nothing else: an unlisted import still stops the
  // run with `ir.eval_call`.
  IrImportHook import_return_hook;
  if (!request.import_returns.empty()) {
    import_return_hook = [&request](const IrImportHookContext& context) {
      for (const EmulateImportReturn& spec : request.import_returns) {
        const bool matches =
            spec.by_address ? context.target == spec.address : context.name == spec.name;
        if (matches) {
          return std::optional<IrImportHookResult>(IrImportHookResult{spec.value, {}, 0});
        }
      }
      return std::optional<IrImportHookResult>(std::nullopt);
    };
    emulate_options.eval.import_hook = &import_return_hook;
  }
  for (const auto& [name, value] : request.registers) {
    emulate_options.initial_registers.push_back(
        IrRegisterValue{name, value, ir_preset_width(name, loaded.image.architecture)});
  }
  auto outcome = emulate_ir(lifted.value(), std::span(request.arguments), memory, emulate_options);
  if (!outcome) {
    return fail(outcome.diagnostic());
  }
  const IrEmulationOutcome& result = outcome.value();
  const bool returned = result.return_value.has_value();

  if (request.json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += std::string("  \"lift\": ") + quote(lifted.value().partial ? "Partial" : "Complete") +
           ",\n";
    out += "  \"function\": {\"address\": " + quote(hex(function->address)) +
           ", \"name\": " + quote(display_name(function->name)) + "},\n";
    out += std::string("  \"outcome\": ") + quote(returned ? "returned" : "stopped") + ",\n";
    if (returned) {
      out += "  \"stop\": null,\n";
    } else {
      out +=
          "  \"stop\": {\"code\": " + quote(result.code) +
          ", \"message\": " + quote(result.message) + ", \"source_address\": " +
          (result.source_address != 0 ? quote(hex(result.source_address)) : std::string("null")) +
          ", \"block\": " + std::to_string(result.block) +
          ", \"statement\": " + std::to_string(result.statement) + "},\n";
    }
    out += "  \"return_value\": " +
           (returned ? quote(hex(*result.return_value)) : std::string("null")) + ",\n";
    out += "  \"steps\": " + std::to_string(result.steps) +
           ", \"max_steps\": " + std::to_string(request.max_steps) + ",\n";
    out += "  \"registers\": [";
    for (std::size_t i = 0; i < result.registers.size(); ++i) {
      out += i == 0 ? "" : ", ";
      out += "{\"name\": " + quote(result.registers[i].name) +
             ", \"value\": " + quote(hex(result.registers[i].value)) + "}";
    }
    out += "],\n";
    out += "  \"memory_writes\": [";
    for (std::size_t i = 0; i < result.memory_writes.size(); ++i) {
      out += i == 0 ? "" : ", ";
      out += "{\"address\": " + quote(hex(result.memory_writes[i].address)) +
             ", \"bytes\": " + quote(bytes_hex(result.memory_writes[i].bytes)) + "}";
    }
    out += "],\n";
    out += std::string("  \"memory_writes_truncated\": ") +
           (result.memory_writes_truncated ? "true" : "false") + ",\n";
    const auto boolean = [](bool value) { return value ? "true" : "false"; };
    out += "  \"flags\": {\"cf\": " + std::string(boolean(result.flags.cf)) +
           ", \"zf\": " + std::string(boolean(result.flags.zf)) +
           ", \"sf\": " + std::string(boolean(result.flags.sf)) +
           ", \"of\": " + std::string(boolean(result.flags.of)) +
           ", \"pf\": " + std::string(boolean(result.flags.pf)) +
           ", \"nzcv\": " + std::to_string(result.flags.nzcv) + "},\n";
    out += "  \"inputs\": {\"arguments\": [";
    for (std::size_t i = 0; i < request.arguments.size(); ++i) {
      out += i == 0 ? "" : ", ";
      out += quote(hex(request.arguments[i]));
    }
    out += "], \"registers\": [";
    for (std::size_t i = 0; i < request.registers.size(); ++i) {
      out += i == 0 ? "" : ", ";
      out += quote(request.registers[i].first + "=" + hex(request.registers[i].second));
    }
    out += "], \"maps\": [";
    for (std::size_t i = 0; i < request.maps.size(); ++i) {
      out += i == 0 ? "" : ", ";
      out += "{\"address\": " + quote(hex(request.maps[i].first)) +
             ", \"size\": " + std::to_string(request.maps[i].second.size()) + "}";
    }
    out += "], \"stack_size\": " + std::to_string(request.stack_size) +
           ", \"writable_image\": " + std::string(request.writable_image ? "true" : "false") +
           ", \"heap_base\": " +
           (result.heap_size != 0 ? quote(hex(result.heap_base)) : std::string("null")) +
           ", \"heap_size\": " + std::to_string(result.heap_size) + ", \"import_returns\": [";
    for (std::size_t i = 0; i < request.import_returns.size(); ++i) {
      const EmulateImportReturn& spec = request.import_returns[i];
      out += i == 0 ? "" : ", ";
      out += quote((spec.by_address ? hex(spec.address) : spec.name) + "=" + hex(spec.value));
    }
    out += "], \"start_address\": " +
           (request.start_address ? quote(hex(*request.start_address)) : std::string("null")) +
           ", \"canary\": " + (request.canary ? quote(hex(*request.canary)) : std::string("null")) +
           "}\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("Function:  %s (%s)\n", display_name(function->name).c_str(),
                hex(function->address).c_str());
    std::printf("Lift:      %s\n", lifted.value().partial ? "Partial" : "Complete");
    if (returned) {
      std::printf("Outcome:   returned\n");
      std::printf("Return:    %s\n", hex(*result.return_value).c_str());
    } else {
      std::printf("Outcome:   stopped (%s)\n", result.code.c_str());
      std::printf("Stop:      %s", result.message.c_str());
      if (result.source_address != 0) {
        std::printf(" at %s", hex(result.source_address).c_str());
      }
      std::printf(" (block %zu, statement %zu)\n", result.block, result.statement);
    }
    std::printf("Steps:     %zu of %zu\n", result.steps, request.max_steps);
    std::printf("Flags:     cf=%u zf=%u sf=%u of=%u pf=%u nzcv=0x%x\n", result.flags.cf ? 1U : 0U,
                result.flags.zf ? 1U : 0U, result.flags.sf ? 1U : 0U, result.flags.of ? 1U : 0U,
                result.flags.pf ? 1U : 0U, static_cast<unsigned>(result.flags.nzcv));
    if (request.writable_image) {
      std::printf("Writable:  image copy (the file is unchanged)\n");
    }
    if (result.heap_size != 0) {
      std::printf("Heap:      %s (%zu bytes, %zu used)\n", hex(result.heap_base).c_str(),
                  result.heap_size, result.heap_used);
    }
    if (!result.registers.empty()) {
      std::printf("Registers:\n");
      for (const IrRegisterValue& reg : result.registers) {
        std::printf("  %s = %s\n", reg.name.c_str(), hex(reg.value).c_str());
      }
    }
    if (!result.memory_writes.empty()) {
      std::printf("Memory writes:\n");
      for (const IrMemoryWrite& write : result.memory_writes) {
        std::printf("  %s: %s\n", hex(write.address).c_str(), bytes_hex(write.bytes).c_str());
      }
      if (result.memory_writes_truncated) {
        std::printf("  ... (truncated at 64 KiB)\n");
      }
    }
  }
  return returned ? kExitOk : kExitFailure;
}

namespace {

/// The image `image_id` of an open project, loaded from its recorded path and checked against its
/// recorded hash. A changed file is refused (`project.image_changed`).
Result<donkey::LoadedBinary> load_project_image(const Project& project, std::int64_t image_id,
                                                ProjectImage* record) {
  auto images = project.images();
  if (!images) {
    return images.diagnostic();
  }
  for (const ProjectImage& image : images.value()) {
    if (image.id != image_id) {
      continue;
    }
    // The architecture the project recorded is asked for: a universal Mach-O otherwise loads its
    // default slice, which the whole-file hash does not tell apart.
    LoadOptions options;
    if (const auto architecture = parse_architecture(image.architecture)) {
      options.preferred_architecture = *architecture;
    }
    auto loaded = donkey::load_binary(image.path, options);
    if (!loaded) {
      return loaded.diagnostic();
    }
    if (loaded.value().image.sha256 != image.sha256) {
      return Diagnostic::make(Status::InvalidInput, "project.image_changed",
                              image.path + " no longer matches the hash the project recorded");
    }
    const std::string architecture = architecture_name(loaded.value().image.architecture);
    if (architecture != image.architecture) {
      return Diagnostic::make(Status::InvalidInput, "project.image_changed",
                              image.path + " loads as " + architecture +
                                  ", and the project recorded " + image.architecture);
    }
    if (record != nullptr) {
      *record = image;
    }
    return std::move(loaded.value());
  }
  return Diagnostic::make(Status::InvalidInput, "project.image_missing",
                          "no image with that id in the project");
}

/// `project type library apply`: the library prototypes of the project, applied to the image's
/// import stubs and thunks (G22-T3).
int command_project_type_library_apply(const std::string& database, std::string_view id_text,
                                       bool json) {
  std::uint64_t image_id = 0;
  if (!parse_u64(id_text, image_id) || image_id == 0 ||
      image_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
    return usage_error("invalid image id");
  }
  auto project = Project::open(database);
  if (!project) {
    return fail(project.diagnostic());
  }
  auto libraries = project.value().type_libraries();
  if (!libraries) {
    return fail(libraries.diagnostic());
  }
  if (libraries.value().empty()) {
    return fail(Diagnostic::make(Status::InvalidInput, "project.no_type_library",
                                 "the project has no type library; load one with "
                                 "'project type library add' first"));
  }
  ProjectImage record;
  auto loaded = load_project_image(project.value(), static_cast<std::int64_t>(image_id), &record);
  if (!loaded) {
    return fail(loaded.diagnostic());
  }
  const BinaryImage& image = loaded.value().image;
  if (image.format != BinaryFormat::Elf && image.format != BinaryFormat::Pe) {
    // Mach-O stubs are not bound to their imports by the analysis yet: nothing could apply.
    return fail(Diagnostic::make(Status::Unsupported, "project.type_library_format",
                                 std::string("applying a type library to a ") +
                                     format_name(image.format) +
                                     " image is not supported: its import stubs are not bound to "
                                     "the libraries that define them"));
  }
  const donkey::ImageAbi abi = donkey::image_abi(format_name(image.format),
                                                 architecture_name(image.architecture), image.bits);
  auto analysis = analyze(image, loaded.value().data, analysis_options());
  if (!analysis) {
    return fail(analysis.diagnostic());
  }
  // Where each import binds, by the loader's own search (--sysroot, --library-path, --program).
  const std::vector<donkey::ImportSite> sites =
      donkey::import_sites(image, loaded.value().data, analysis.value(), library_search());
  auto applied = donkey::apply_library_prototypes(project.value(),
                                                  static_cast<std::int64_t>(image_id), sites, abi);
  const bool partial = analysis.value().partial;
  if (!applied) {
    return fail(applied.diagnostic());
  }
  auto table = project.value().types();
  if (!table) {
    return fail(table.diagnostic());
  }
  std::size_t count = 0;
  for (const donkey::LibraryPrototypeApplication& entry : applied.value()) {
    count += entry.prototype.valid() ? 1U : 0U;
  }
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"database\": " + quote(database) + ",\n";
    out += "  \"image_id\": " + std::to_string(image_id) + ",\n";
    out += "  \"applied\": " + std::to_string(count) + ",\n";
    // A partial analysis may have stopped before an import stub: the list may not be every import.
    out += std::string("  \"analysis_partial\": ") + (partial ? "true" : "false") + ",\n";
    out += "  \"imports\": [";
    for (std::size_t i = 0; i < applied.value().size(); ++i) {
      const donkey::LibraryPrototypeApplication& entry = applied.value()[i];
      out += i == 0 ? "\n" : ",\n";
      out +=
          "    {\"import\": " + quote(entry.import) + ", \"address\": " + quote(hex(entry.address));
      if (!entry.library.empty()) {
        out += ", \"library\": " + quote(entry.library);
      }
      if (entry.prototype.valid()) {
        out += ", \"prototype\": " +
               quote(donkey::c_declaration(table.value(), entry.prototype,
                                           donkey::import_match_name(entry.import))) +
               ", \"source\": \"library\"}";
      } else {
        out += ", \"not_applied\": " + quote(entry.reason) + "}";
      }
    }
    out += applied.value().empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("Applied %zu library prototypes to %zu imports of image %llu\n", count,
                applied.value().size(), static_cast<unsigned long long>(image_id));
    for (const donkey::LibraryPrototypeApplication& entry : applied.value()) {
      if (entry.prototype.valid()) {
        std::printf("  %s  %s;\n", hex(entry.address).c_str(),
                    donkey::c_declaration(table.value(), entry.prototype,
                                          donkey::import_match_name(entry.import))
                        .c_str());
      } else {
        std::printf("  %s  %s: %s\n", hex(entry.address).c_str(), entry.import.c_str(),
                    entry.reason.c_str());
      }
    }
    if (partial) {
      std::printf(
          "note: the image was only partly analysed, so some import stubs may be missing\n");
    }
  }
  return kExitOk;
}

/// `project type applications`: the types applied to one image, with who applied each.
int command_project_type_applications(const std::string& database, std::string_view id_text,
                                      bool json) {
  std::uint64_t image_id = 0;
  if (!parse_u64(id_text, image_id) || image_id == 0 ||
      image_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
    return usage_error("invalid image id");
  }
  auto project = Project::open(database);
  if (!project) {
    return fail(project.diagnostic());
  }
  auto table = project.value().types();
  if (!table) {
    return fail(table.diagnostic());
  }
  // An image the project does not have is an error, not an image without applications.
  auto images = project.value().images();
  if (!images) {
    return fail(images.diagnostic());
  }
  if (std::none_of(images.value().begin(), images.value().end(), [&](const ProjectImage& image) {
        return image.id == static_cast<std::int64_t>(image_id);
      })) {
    return fail(
        Diagnostic::make(Status::InvalidInput, "project.image_missing",
                         "no image with id " + std::to_string(image_id) + " in the project"));
  }
  auto applications = project.value().type_applications(static_cast<std::int64_t>(image_id));
  if (!applications) {
    return fail(applications.diagnostic());
  }
  const auto declared = [&](const donkey::TypeApplication& application) {
    const donkey::TypeDefinition* type = table.value().find(application.type_id);
    const std::string name =
        type != nullptr && type->kind == donkey::TypeKind::Function ? type->name : std::string();
    return donkey::c_declaration(table.value(), application.type_id, name);
  };
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"database\": " + quote(database) + ",\n";
    out += "  \"image_id\": " + std::to_string(image_id) + ",\n";
    out += "  \"applications\": [";
    for (std::size_t i = 0; i < applications.value().size(); ++i) {
      const donkey::TypeApplication& application = applications.value()[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"address\": " + quote(hex(application.address)) + ", \"kind\": " +
             quote(application.kind == donkey::TypeApplicationKind::FunctionPrototype ? "prototype"
                                                                                      : "data") +
             ", \"type_id\": " + std::to_string(application.type_id.value()) +
             ", \"type\": " + quote(declared(application)) +
             ", \"source\": " + quote(donkey::type_provenance_name(application.source)) + "}";
    }
    out += applications.value().empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("%zu type applications\n", applications.value().size());
    for (const donkey::TypeApplication& application : applications.value()) {
      std::printf(
          "  %s  %-9s %-8s %s\n", hex(application.address).c_str(),
          application.kind == donkey::TypeApplicationKind::FunctionPrototype ? "prototype" : "data",
          donkey::type_provenance_name(application.source), declared(application).c_str());
    }
  }
  return kExitOk;
}

/// `project type add|list|apply|library`: the C types a project holds, and which address each
/// applies to (G05-T4). The declarations are read from a C header of the supported subset.
int command_project_type(const std::vector<std::string_view>& positional, bool json) {
  if (positional.empty()) {
    return usage_error(
        "project type needs a subcommand: add, list, apply, applications or library");
  }
  const std::string_view action = positional[0];
  const std::vector<std::string_view> rest(positional.begin() + 1, positional.end());

  if (action == "add") {
    if (rest.size() != 2) {
      return usage_error("project type add needs a database and a C declarations file");
    }
    const std::string database(rest[0]);
    const std::string path(rest[1]);
    std::ifstream file(path, std::ios::binary);
    if (!file) {
      return usage_error("cannot open the declarations file");
    }
    // Read at most one byte past the limit, so an oversized file is reported as such.
    std::string text;
    char buffer[4096];
    while (file && text.size() <= donkey::kMaxCDeclarationBytes) {
      file.read(buffer, sizeof(buffer));
      text.append(buffer, static_cast<std::size_t>(file.gcount()));
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    // Layouts that depend on the target (bit-fields, long double) follow the project's images when
    // they all follow one ABI; otherwise they are not known, and the parser refuses them.
    auto images = project.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    const donkey::CDeclarationOptions parse_options =
        donkey::cdecl_options_for_images(images.value());
    // Parsed against the types as they are under the write lock, and stored in the same
    // transaction, so a library loaded meanwhile is neither lost nor overwritten.
    std::size_t added = 0;
    auto saved = project.value().update_types(
        [&](const donkey::TypeTable& known) -> Result<donkey::TypeTable> {
          auto declared = donkey::parse_c_declarations(text, known, parse_options);
          if (!declared) {
            return declared.diagnostic();
          }
          donkey::TypeTable table = known;
          for (const donkey::TypeDefinition& definition : declared.value()) {
            table.put(definition);
          }
          added = declared.value().size();
          return table;
        });
    if (!saved) {
      return fail(saved.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"declarations\": " + quote(path) + ",\n";
      out += "  \"added\": " + std::to_string(added) + "\n}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Added %zu types from %s\n", added, path.c_str());
    }
    return kExitOk;
  }

  if (action == "list") {
    if (rest.size() != 1) {
      return usage_error("project type list needs a database");
    }
    const std::string database(rest[0]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto table = project.value().types();
    if (!table) {
      return fail(table.diagnostic());
    }
    const std::vector<donkey::TypeDefinition> types = table.value().list();
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"types\": [";
      for (std::size_t i = 0; i < types.size(); ++i) {
        const donkey::TypeDefinition& type = types[i];
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"id\": " + std::to_string(type.id.value()) +
               ", \"kind\": " + quote(donkey::type_kind_name(type.kind)) +
               ", \"name\": " + quote(type.name) + ", \"size\": " + std::to_string(type.size) +
               ", \"provenance\": " + quote(donkey::type_provenance_name(type.provenance)) + "}";
      }
      out += types.empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("%zu types\n", types.size());
      for (const donkey::TypeDefinition& type : types) {
        std::printf("  #%-5llu %-9s %-20s %llu bytes\n",
                    static_cast<unsigned long long>(type.id.value()),
                    donkey::type_kind_name(type.kind), type.name.c_str(),
                    static_cast<unsigned long long>(type.size));
      }
    }
    return kExitOk;
  }

  if (action == "apply") {
    if (rest.size() != 4) {
      return usage_error(
          "project type apply needs a database, an image id, an address and a type name");
    }
    const std::string database(rest[0]);
    std::uint64_t image_id = 0;
    if (!parse_u64(rest[1], image_id) || image_id == 0 ||
        image_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    std::uint64_t address = 0;
    if (!parse_u64(rest[2], address)) {
      return usage_error("invalid address");
    }
    const std::string name(rest[3]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto table = project.value().types();
    if (!table) {
      return fail(table.diagnostic());
    }
    // The first type with that name. A function type applies as a prototype; any other
    // type applies to a data slot.
    const std::vector<donkey::TypeDefinition> types = table.value().list();
    const donkey::TypeDefinition* chosen = nullptr;
    for (const donkey::TypeDefinition& type : types) {
      if (type.name == name) {
        chosen = &type;
        break;
      }
    }
    if (chosen == nullptr) {
      return usage_error("no type with that name in the project");
    }
    const donkey::TypeApplicationKind kind = chosen->kind == donkey::TypeKind::Function
                                                 ? donkey::TypeApplicationKind::FunctionPrototype
                                                 : donkey::TypeApplicationKind::DataSlot;
    auto applied = project.value().set_type_application(static_cast<std::int64_t>(image_id), kind,
                                                        address, chosen->id);
    if (!applied) {
      return fail(applied.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(image_id) + ",\n";
      out += "  \"address\": " + quote(hex(address)) + ",\n";
      out += "  \"type\": " + quote(name) + ",\n";
      out += "  \"applied_as\": " +
             quote(kind == donkey::TypeApplicationKind::FunctionPrototype ? "prototype" : "data") +
             "\n}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Applied %s to %s in image %llu\n", name.c_str(), hex(address).c_str(),
                  static_cast<unsigned long long>(image_id));
    }
    return kExitOk;
  }

  if (action == "applications") {
    if (rest.size() != 2) {
      return usage_error("project type applications needs a database and an image id");
    }
    return command_project_type_applications(std::string(rest[0]), rest[1], json);
  }

  if (action == "library") {
    // project type library add <db> <library.dtl> | list <db> | apply <db> <image-id>
    if (rest.size() == 3 && rest[0] == "apply") {
      return command_project_type_library_apply(std::string(rest[1]), rest[2], json);
    }
    if (rest.size() == 2 && rest[0] == "list") {
      const std::string database(rest[1]);
      auto project = Project::open(database);
      if (!project) {
        return fail(project.diagnostic());
      }
      auto loaded = project.value().type_libraries();
      if (!loaded) {
        return fail(loaded.diagnostic());
      }
      if (json) {
        std::string out;
        out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
        out += "  \"tool\": \"donkey-cli\",\n";
        out += "  \"tool_version\": " + quote(version()) + ",\n";
        out += "  \"database\": " + quote(database) + ",\n";
        out += "  \"libraries\": [";
        for (std::size_t i = 0; i < loaded.value().size(); ++i) {
          const donkey::TypeLibraryRecord& record = loaded.value()[i];
          out += i == 0 ? "\n" : ",\n";
          out += "    {\"library\": " + quote(record.library) +
                 ", \"library_version\": " + quote(record.library_version) +
                 ", \"architecture\": " + quote(record.architecture) +
                 ", \"platform\": " + quote(record.platform) + ", \"abi\": " + quote(record.abi) +
                 ", \"data_model\": " + quote(record.data_model) + ", \"provides\": [" +
                 [&] {
                   std::string list;
                   for (const std::string& file : record.provides) {
                     list += (list.empty() ? "" : ", ") + quote(file);
                   }
                   return list;
                 }() +
                 "], \"body_sha256\": " + quote(record.body_sha256) +
                 ", \"added_types\": " + std::to_string(record.added_types) +
                 ", \"collisions\": " + std::to_string(record.collisions) + "}";
        }
        out += loaded.value().empty() ? "]\n" : "\n  ]\n";
        out += "}\n";
        std::fwrite(out.data(), 1, out.size(), stdout);
      } else {
        std::printf("%zu type libraries\n", loaded.value().size());
        for (const donkey::TypeLibraryRecord& record : loaded.value()) {
          std::printf("  %s %s (%s): %llu types added, %llu collisions\n", record.library.c_str(),
                      record.library_version.c_str(), record.architecture.c_str(),
                      static_cast<unsigned long long>(record.added_types),
                      static_cast<unsigned long long>(record.collisions));
        }
      }
      return kExitOk;
    }
    if (rest.size() != 3 || rest[0] != "add") {
      return usage_error(
          "project type library needs 'add <database> <library.dtl>', 'list <database>' or "
          "'apply <database> <image-id>'");
    }
    const std::string database(rest[1]);
    const std::string path(rest[2]);
    auto library = donkey::load_type_library(path);
    if (!library) {
      return fail(library.diagnostic());
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    donkey::TypeLibraryRecord record;
    record.library = library.value().library;
    record.library_version = library.value().library_version;
    record.architecture = library.value().architecture;
    record.platform = library.value().platform;
    record.abi = library.value().abi;
    record.data_model = library.value().data_model;
    record.provides = library.value().provides;
    record.body_sha256 = library.value().body_sha256;
    // The merge reads the stored types inside the load's write transaction, so a load running at
    // the same time cannot merge from the same types; the types and the record land together.
    std::optional<donkey::TypeLibraryMerge> merge;
    auto recorded = project.value().load_type_library(
        record,
        [&](const donkey::TypeTable& stored,
            std::int64_t library_id) -> Result<donkey::TypeLibraryLoad> {
          auto merged = donkey::merge_type_library(stored, library.value(), library_id);
          if (!merged) {
            return merged.diagnostic();
          }
          merge = std::move(merged.value());
          return donkey::TypeLibraryLoad{merge->table, merge->added, merge->collisions.size()};
        });
    if (!recorded) {
      return fail(recorded.diagnostic());
    }
    record.added_types = merge->added;
    record.collisions = merge->collisions.size();
    const donkey::TypeLibraryMerge& merged = *merge;
    std::size_t differing = 0;
    for (const donkey::TypeLibraryCollision& collision : merged.collisions) {
      differing += collision.differs ? 1 : 0;
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"library\": " + quote(record.library) + ",\n";
      out += "  \"library_version\": " + quote(record.library_version) + ",\n";
      out += "  \"added_types\": " + std::to_string(record.added_types) + ",\n";
      out += "  \"collisions\": [";
      const auto& collisions = merged.collisions;
      for (std::size_t i = 0; i < collisions.size(); ++i) {
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"name\": " + quote(collisions[i].name) +
               ", \"kept\": " + std::to_string(collisions[i].existing.value()) +
               ", \"differs\": " + (collisions[i].differs ? "true" : "false") + "}";
      }
      out += collisions.empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Loaded %s %s: %llu types added, %zu names kept from the project (%zu differ)\n",
                  record.library.c_str(), record.library_version.c_str(),
                  static_cast<unsigned long long>(record.added_types), merged.collisions.size(),
                  differing);
    }
    return kExitOk;
  }

  return usage_error("project type needs a subcommand: add, list, apply, applications or library");
}

}  // namespace

namespace {

/// A member mode in the octal form that `ar tv` and `ls` use, such as "644".
std::string octal_mode(std::uint32_t mode) {
  char buffer[16];
  std::snprintf(buffer, sizeof(buffer), "%o", static_cast<unsigned>(mode));
  return buffer;
}

/// Whole-file cap for a signature set JSON file, matching JsonLimits::max_bytes.
constexpr std::uint64_t kMaxSignatureBytes = 16ULL << 20;
/// Cap on candidate start addresses searched by `sig match` (function starts plus 16-byte slots).
constexpr std::size_t kMaxSignatureCandidateStarts = 1'000'000;

void print_sig_make_usage(std::FILE* out) {
  std::fprintf(
      out,
      "Usage:\n"
      "  donkey-cli sig make <object.o|archive.a|library.so|library.lib> --lib NAME --version V "
      "--license L --out FILE [--json]\n");
}

void print_sig_match_usage(std::FILE* out) {
  std::fprintf(
      out,
      "Usage:\n"
      "  donkey-cli sig match <binary> <sigfile> [--json] [--help]\n"
      "\n"
      "Matches a donkey.signatures.v1 JSON set against every analyzed function start and every\n"
      "16-byte boundary inside executable sections that have file data.\n");
}

void print_sig_usage(std::FILE* out) {
  std::fprintf(
      out,
      "Usage:\n"
      "  donkey-cli sig make <object.o|archive.a|library.so|library.lib> --lib NAME --version V "
      "--license L --out FILE [--json]\n"
      "  donkey-cli sig match <binary> <sigfile> [--json] [--help]\n");
}

int command_sig_match(const std::vector<std::string_view>& arguments) {
  bool json = false;
  LoadOptions load_options;
  std::vector<std::string_view> positional;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    const char* flag_error = nullptr;
    if (arg == "--help" || arg == "-h") {
      print_sig_match_usage(stdout);
      return kExitOk;
    }
    if (arg == "--json") {
      json = true;
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!arg.empty() && arg.front() == '-') {
      return usage_error("unknown option for sig match");
    } else {
      positional.push_back(arg);
    }
  }
  if (positional.size() != 2) {
    return usage_error("sig match needs a binary and a signature file");
  }
  const std::string binary_path(positional[0]);
  const std::string sig_path(positional[1]);

  std::error_code status_error;
  const std::filesystem::file_status sig_status = std::filesystem::status(sig_path, status_error);
  if (!status_error) {
    if (std::filesystem::is_directory(sig_status)) {
      return fail(
          Diagnostic::make(Status::InvalidInput, "sig.read", "the signature path is a directory"));
    }
    if (!std::filesystem::is_regular_file(sig_status)) {
      return fail(Diagnostic::make(Status::InvalidInput, "sig.read",
                                   "the signature path is not a regular file"));
    }
  }
  std::vector<std::byte> sig_bytes;
  Diagnostic read_diagnostic;
  if (!read_whole_file_capped(sig_path, kMaxSignatureBytes, sig_bytes, read_diagnostic,
                              "sig.file_too_large", "sig.read", "signature")) {
    return fail(read_diagnostic);
  }
  const std::string_view sig_text(
      sig_bytes.empty() ? "" : reinterpret_cast<const char*>(sig_bytes.data()), sig_bytes.size());
  auto parsed = donkey::parse_signature_set(sig_text);
  if (!parsed) {
    return fail(parsed.diagnostic());
  }
  const donkey::SignatureSet& set = parsed.value();

  LoadedBinary loaded;
  if (!load(binary_path, loaded, load_options)) {
    return kExitFailure;
  }
  // Refuse an architecture mismatch before spending time analysing the binary.
  if (set.architecture != architecture_name(loaded.image.architecture)) {
    return fail(Diagnostic::make(Status::Unsupported, "sig.architecture",
                                 "the signature set is for " + set.architecture +
                                     " and the image is " +
                                     architecture_name(loaded.image.architecture)));
  }
  auto analysis = donkey::analyze(loaded.image, loaded.data, analysis_options());
  if (!analysis) {
    return fail(analysis.diagnostic());
  }
  const donkey::AnalysisResult& analyzed = analysis.value();

  // Match the start-mode rule used by Signatures.IdentifyMuslFunctionsInAStaticBinary:
  // every analyzed function start plus every 16-byte boundary inside executable sections
  // backed by file bytes, with overflow-safe bounds and a hard cap on unique candidates.
  std::set<std::uint64_t> candidate_set;
  auto add_candidate = [&](std::uint64_t addr) -> bool {
    if (candidate_set.contains(addr)) {
      return true;
    }
    if (candidate_set.size() >= kMaxSignatureCandidateStarts) {
      return false;
    }
    candidate_set.insert(addr);
    return true;
  };
  for (const donkey::Function& function : analyzed.functions) {
    if (!add_candidate(function.address)) {
      return fail(Diagnostic::make(Status::ResourceLimit, "sig.limit",
                                   "the binary exceeds the candidate start limit"));
    }
  }
  const std::uint64_t file_size = loaded.data.size();
  for (const donkey::Section& section : loaded.image.sections) {
    if (!section.executable || !section.has_file_data || section.file_size == 0 ||
        section.file_offset > file_size) {
      continue;
    }
    const std::uint64_t available = file_size - section.file_offset;
    const std::uint64_t max_span = std::numeric_limits<std::uint64_t>::max() - section.address;
    const std::uint64_t readable =
        std::min({section.virtual_size, section.file_size, available, max_span});
    const std::uint64_t end = section.address + readable;
    std::uint64_t address = section.address;
    const std::uint64_t remainder = address & 15U;
    if (remainder != 0) {
      const std::uint64_t pad = 16U - remainder;
      if (pad > end - address) {
        continue;
      }
      address += pad;
    }
    while (address < end) {
      if (!add_candidate(address)) {
        return fail(Diagnostic::make(Status::ResourceLimit, "sig.limit",
                                     "the binary exceeds the candidate start limit"));
      }
      if (end - address <= 16U) {
        break;
      }
      address += 16U;
    }
  }
  const std::vector<std::uint64_t> candidates(candidate_set.begin(), candidate_set.end());

  auto matched = donkey::identify_at_starts(set, loaded.image, loaded.data, candidates, {});
  if (!matched) {
    return fail(matched.diagnostic());
  }
  const std::vector<donkey::SignatureMatch>& matches = matched.value();
  std::size_t named_count = 0;
  std::size_t ambiguous_count = 0;
  std::set<std::uint64_t> matched_addresses;
  for (const donkey::SignatureMatch& match : matches) {
    matched_addresses.insert(match.address);
    if (match.ambiguous) {
      ++ambiguous_count;
    } else {
      ++named_count;
    }
  }
  std::size_t matched_functions = 0;
  for (const donkey::Function& function : analyzed.functions) {
    if (matched_addresses.contains(function.address)) {
      ++matched_functions;
    }
  }
  const std::size_t unmatched_functions = analyzed.functions.size() - matched_functions;
  const bool partial = loaded.image.partial || analyzed.partial;

  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"binary\": {\"path\": " + quote(binary_path) +
           ", \"sha256\": " + quote(loaded.image.sha256) +
           ", \"format\": " + quote(donkey::format_name(loaded.image.format)) +
           ", \"architecture\": " + quote(donkey::architecture_name(loaded.image.architecture)) +
           ", \"bits\": " + std::to_string(loaded.image.bits) + "},\n";
    out += "  \"signatures\": {\"path\": " + quote(sig_path) +
           ", \"format\": " + quote(donkey::kSignatureFormat) +
           ", \"library\": " + quote(set.library) + ", \"version\": " + quote(set.version) +
           ", \"license\": " + quote(set.license) +
           ", \"architecture\": " + quote(set.architecture) +
           ", \"count\": " + std::to_string(set.signatures.size()) + "},\n";
    out += "  \"mode\": \"starts\",\n";
    out += std::string("  \"partial\": ") + (partial ? "true" : "false") + ",\n";
    out += "  \"summary\": {\"functions\": " + std::to_string(analyzed.functions.size()) +
           ", \"candidate_starts\": " + std::to_string(candidates.size()) +
           ", \"named\": " + std::to_string(named_count) +
           ", \"ambiguous\": " + std::to_string(ambiguous_count) +
           ", \"matched_functions\": " + std::to_string(matched_functions) +
           ", \"unmatched\": " + std::to_string(unmatched_functions) +
           ", \"matches\": " + std::to_string(matches.size()) + "},\n";
    out += "  \"matches\": [";
    for (std::size_t i = 0; i < matches.size(); ++i) {
      const donkey::SignatureMatch& match = matches[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"address\": " + quote(hex(match.address)) +
             ", \"length\": " + std::to_string(match.length) +
             ", \"status\": " + quote(match.ambiguous ? "ambiguous" : "named") +
             ", \"name\": " + quote(match.name) + ", \"provenance\": " + quote(match.provenance) +
             ", \"candidates\": " + std::to_string(match.candidates) + "}";
    }
    out += matches.empty() ? "]\n}\n" : "\n  ]\n}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  std::printf(
      "matched %s %s (%s, %s) against %s: %zu named, %zu ambiguous, %zu unmatched "
      "(%zu analyzed functions, %zu matched; %zu candidate starts)\n",
      set.library.c_str(), set.version.c_str(), set.license.c_str(), set.architecture.c_str(),
      binary_path.c_str(), named_count, ambiguous_count, unmatched_functions,
      analyzed.functions.size(), matched_functions, candidates.size());
  for (const donkey::SignatureMatch& match : matches) {
    if (match.ambiguous) {
      std::printf("  %s  len=%u  ambiguous  <%zu matching signatures>\n",
                  hex(match.address).c_str(), static_cast<unsigned>(match.length),
                  match.candidates);
    } else {
      std::printf("  %s  len=%u  named      %s  (%s)\n", hex(match.address).c_str(),
                  static_cast<unsigned>(match.length), match.name.c_str(),
                  match.provenance.c_str());
    }
  }
  if (partial) {
    std::printf("note: the binary or its analysis is partial; results may be incomplete\n");
  }
  return kExitOk;
}

}  // namespace

int command_sig(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("sig needs a subcommand: make or match");
  }
  if (arguments[0] == "--help" || arguments[0] == "-h") {
    print_sig_usage(stdout);
    return kExitOk;
  }
  if (arguments[0] == "match") {
    return command_sig_match(arguments);
  }
  if (arguments[0] != "make") {
    return usage_error("sig needs a subcommand: make or match");
  }
  std::string path;
  std::string out;
  donkey::SignatureGenOptions options;
  bool json = false;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    if (arg == "--help" || arg == "-h") {
      print_sig_make_usage(stdout);
      return kExitOk;
    }
    if (arg == "--json") {
      json = true;
    } else if (arg == "--lib" || arg == "--version" || arg == "--license" || arg == "--out") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("sig make: each of --lib, --version, --license and --out needs a value");
      }
      if (arg == "--lib") {
        options.library = std::string(value);
      } else if (arg == "--version") {
        options.version = std::string(value);
      } else if (arg == "--license") {
        options.license = std::string(value);
      } else {
        out = std::string(value);
      }
    } else if (!arg.empty() && arg.front() == '-') {
      return usage_error("unknown option for sig make");
    } else if (path.empty()) {
      path = std::string(arg);
    } else {
      return usage_error("sig make takes one object or archive file");
    }
  }
  if (path.empty() || out.empty()) {
    return usage_error("sig make needs an object or archive file and --out FILE");
  }
  // Objects and archives are read whole; the limit keeps a huge file from exhausting memory.
  constexpr std::uintmax_t kMaxInputBytes = std::uintmax_t{1} << 30;
  std::error_code size_error;
  const std::uintmax_t size = std::filesystem::file_size(path, size_error);
  if (size_error) {
    return usage_error("cannot open the object or archive file");
  }
  if (size > kMaxInputBytes) {
    return usage_error("the object or archive file is larger than 1 GiB");
  }
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return usage_error("cannot open the object or archive file");
  }
  std::vector<std::byte> bytes;
  bytes.reserve(static_cast<std::size_t>(size));
  std::vector<char> buffer(1 << 20);
  while (file) {
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const auto count = static_cast<std::size_t>(file.gcount());
    for (std::size_t i = 0; i < count; ++i) {
      bytes.push_back(static_cast<std::byte>(buffer[i]));
    }
  }

  auto generated = donkey::generate_signatures(bytes, options);
  if (!generated) {
    return fail(generated.diagnostic());
  }
  const donkey::SignatureGenResult& result = generated.value();
  std::ofstream written(out, std::ios::binary | std::ios::trunc);
  if (!written) {
    return fail(Diagnostic{Status::InvalidInput, "sig.write", "cannot write the signature file",
                           std::nullopt});
  }
  written << donkey::write_signature_set(result.set) << '\n';
  if (!written) {
    return fail(Diagnostic{Status::InvalidInput, "sig.write", "cannot write the signature file",
                           std::nullopt});
  }
  if (json) {
    std::string text = "{\n";
    text += "  \"library\": " + quote(result.set.library) + ",\n";
    text += "  \"version\": " + quote(result.set.version) + ",\n";
    text += "  \"signatures\": " + std::to_string(result.set.signatures.size()) + ",\n";
    text += "  \"functions\": " + std::to_string(result.functions) + ",\n";
    text += "  \"skipped\": " + std::to_string(result.skipped) + ",\n";
    text += std::string("  \"partial\": ") + (result.partial ? "true" : "false") + ",\n";
    text += "  \"out\": " + quote(out) + "\n}\n";
    std::fwrite(text.data(), 1, text.size(), stdout);
    return kExitOk;
  }
  std::printf("wrote %zu signatures for %s %s to %s (%zu functions, %zu skipped)\n",
              result.set.signatures.size(), result.set.library.c_str(), result.set.version.c_str(),
              out.c_str(), result.functions, result.skipped);
  for (const std::string& note : result.notes) {
    std::printf("  note: %s\n", note.c_str());
  }
  if (result.partial) {
    std::printf("  note: reading stopped early, so the set may be incomplete\n");
  }
  return kExitOk;
}

/// Writes `text` to a file beside `destination` that this call creates itself (exclusively, with a
/// random name) and returns its path, or an empty string when it cannot. The file is removed on
/// failure.
static std::string write_new_file_beside(const std::string& destination, const std::string& text) {
  std::random_device random;
  for (int attempt = 0; attempt < 16; ++attempt) {
    char suffix[24];
    std::snprintf(suffix, sizeof(suffix), ".%08x.tmp", static_cast<unsigned>(random()));
    const std::string path = destination + suffix;
#ifdef _WIN32
    const int fd =
        _open(path.c_str(), _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
#endif
    if (fd < 0) {
      if (errno == EEXIST) {
        continue;  // another run's file: try another name
      }
      return {};
    }
    bool ok = true;
    for (std::size_t at = 0; ok && at < text.size();) {
      const std::size_t chunk = std::min<std::size_t>(text.size() - at, 1U << 20);
#ifdef _WIN32
      const int wrote = _write(fd, text.data() + at, static_cast<unsigned>(chunk));
#else
      const ssize_t wrote = ::write(fd, text.data() + at, chunk);
#endif
      ok = wrote > 0;
      at += ok ? static_cast<std::size_t>(wrote) : 0;
    }
#ifdef _WIN32
    ok = _close(fd) == 0 && ok;
#else
    ok = ::close(fd) == 0 && ok;
#endif
    if (!ok) {
      std::error_code ignored;
      std::filesystem::remove(path, ignored);
      return {};
    }
    return path;
  }
  return {};
}

int command_typelib(const std::vector<std::string_view>& arguments) {
  if (arguments.empty() || (arguments[0] != "make" && arguments[0] != "show")) {
    return usage_error("typelib needs a subcommand: make or show");
  }
  if (arguments[0] == "show") {
    if (arguments.size() != 2) {
      return usage_error("typelib show takes one library file");
    }
    auto library = donkey::load_type_library(std::filesystem::path(std::string(arguments[1])));
    if (!library) {
      return fail(library.diagnostic());
    }
    const donkey::TypeLibrary& lib = library.value();
    std::printf("%s %s (%s %s %s %s)\n", lib.library.c_str(), lib.library_version.c_str(),
                lib.platform.c_str(), lib.architecture.c_str(), lib.abi.c_str(),
                lib.data_model.c_str());
    std::printf("source: %s\nlicence: %s\ngenerator: %s\n", lib.source.c_str(), lib.licence.c_str(),
                lib.generator.c_str());
    std::printf("%zu types, %zu source files, %zu skipped declarations\n", lib.types.size(),
                lib.source_files.size(), lib.skipped.size());
    return kExitOk;
  }
  // typelib make <preprocessed.i> --out FILE, and one --<key> VALUE per header value.
  std::string input;
  std::string out;
  donkey::TypeLibraryMakeOptions options;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    if (arg.empty() || arg.front() != '-') {
      if (!input.empty()) {
        return usage_error("typelib make takes one preprocessed C file");
      }
      input = std::string(arg);
      continue;
    }
    std::string_view value_view;
    if (!take_value(arguments, i, value_view)) {
      return usage_error("typelib make: every option needs a value");
    }
    const std::string value(value_view);
    if (arg == "--out") {
      out = value;
    } else if (arg == "--library") {
      options.library = value;
    } else if (arg == "--library-version") {
      options.library_version = value;
    } else if (arg == "--platform") {
      options.platform = value;
    } else if (arg == "--architecture") {
      options.architecture = value;
    } else if (arg == "--abi") {
      options.abi = value;
    } else if (arg == "--data-model") {
      options.data_model = value;
      options.long_size = value == "LLP64" ? 4 : 8;
    } else if (arg == "--char-signed") {
      if (value != "true" && value != "false") {
        return usage_error("typelib make: --char-signed takes true or false");
      }
      options.char_is_signed = value == "true";
    } else if (arg == "--source") {
      options.source = value;
    } else if (arg == "--source-sha256") {
      options.source_sha256 = value;
    } else if (arg == "--licence") {
      options.licence = value;
    } else if (arg == "--licence-file") {
      options.licence_file = value;
    } else if (arg == "--licence-sha256") {
      options.licence_sha256 = value;
    } else if (arg == "--command") {
      options.generator_command = value;
    } else if (arg == "--preprocessor") {
      options.preprocessor = value;
    } else if (arg == "--created") {
      options.created = value;
    } else if (arg == "--provides") {
      options.provides.push_back(value);
    } else if (arg == "--source-file") {
      const std::size_t space = value.rfind(' ');
      if (space == std::string::npos) {
        return usage_error("typelib make: --source-file takes 'PATH SHA256'");
      }
      options.source_files.push_back({value.substr(0, space), value.substr(space + 1)});
    } else if (arg == "--macro") {
      const std::size_t equals = value.find('=');
      options.macros.push_back({value.substr(0, equals), equals == std::string::npos
                                                             ? std::string()
                                                             : value.substr(equals + 1)});
    } else if (arg == "--note") {
      options.notes.push_back(value);
    } else {
      return usage_error("unknown option for typelib make");
    }
  }
  if (input.empty() || out.empty()) {
    return usage_error("typelib make needs a preprocessed C file and --out FILE");
  }
  constexpr std::size_t kMaxInputBytes = std::size_t{16} << 20;
  std::ifstream file(input, std::ios::binary);
  if (!file) {
    return usage_error("cannot read the preprocessed C file");
  }
  // Read to the end, one byte past the bound: a file that grows while it is read is still read in
  // full or refused, never cut to a prefix.
  std::string text;
  std::array<char, 65536> chunk{};
  while (file) {
    file.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
    text.append(chunk.data(), static_cast<std::size_t>(file.gcount()));
    if (text.size() > kMaxInputBytes) {
      return usage_error("the preprocessed C file is over 16 MiB");
    }
  }
  if (!file.eof()) {
    return fail(Diagnostic{Status::InvalidInput, "typelib_make.read",
                           "cannot read the whole preprocessed C file", std::nullopt});
  }
  auto made = donkey::make_type_library(text, options);
  if (!made) {
    return fail(made.diagnostic());
  }
  // Written to a new file beside the destination, which this run alone creates, and renamed over
  // it: a failed write leaves the old library as it was, and two runs never share the file.
  const std::string temporary = write_new_file_beside(out, made.value().text);
  if (temporary.empty()) {
    return fail(Diagnostic{Status::InvalidInput, "typelib_make.write",
                           "cannot write the library file", std::nullopt});
  }
  std::error_code renamed;
  std::filesystem::rename(temporary, out, renamed);
  if (renamed) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return fail(Diagnostic{Status::InvalidInput, "typelib_make.write",
                           "cannot replace the library file: " + renamed.message(), std::nullopt});
  }
  std::printf("wrote %s: %zu declarations kept, %zu skipped\n", out.c_str(), made.value().kept,
              made.value().skipped.size());
  return kExitOk;
}

static std::string sanitize_comment_text(std::string_view text) {
  std::string out;
  out.reserve(text.size());
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (ch == '\r' || ch == '\n') {
      out.push_back(' ');
    } else if (ch == '*' && i + 1 < text.size() && text[i + 1] == '/') {
      out += "* /";
      ++i;
    } else {
      out.push_back(ch);
    }
  }
  return out;
}

static std::string sanitize_export_filename(std::string_view name) {
  std::string out;
  out.reserve(std::min<std::size_t>(name.size(), 64));
  for (char ch : name) {
    if (out.size() >= 64) {
      break;
    }
    if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
        ch == '_') {
      out.push_back(ch);
    } else {
      out.push_back('_');
    }
  }
  return out.empty() ? std::string("fn") : out;
}

static bool write_file_atomic(const std::string& destination, const std::string& text,
                              std::string& error_out) {
  const std::string temporary = write_new_file_beside(destination, text);
  if (temporary.empty()) {
    error_out = "cannot create temporary file beside " + destination;
    return false;
  }
  std::error_code renamed;
  std::filesystem::rename(temporary, destination, renamed);
  if (renamed) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    error_out = "cannot replace " + destination + ": " + renamed.message();
    return false;
  }
  return true;
}

int command_export(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("export needs a format subcommand (c, asm or html)");
  }
  const std::string_view format = arguments[0];
  if (format == "asm" || format == "html") {
    AnalysisRequest request;
    std::string out_path;
    bool include_bytes = true;
    bool include_xrefs = true;
    for (std::size_t i = 1; i < arguments.size(); ++i) {
      const std::string_view argument = arguments[i];
      const char* flag_error = nullptr;
      if (argument == "--json") {
        request.json = true;
      } else if (argument == "--no-bytes") {
        include_bytes = false;
      } else if (argument == "--no-xrefs") {
        include_xrefs = false;
      } else if (argument == "--out") {
        std::string_view value;
        if (!take_value(arguments, i, value) || value.empty()) {
          return usage_error("--out needs a path");
        }
        out_path = std::string(value);
      } else if (argument == "--project") {
        std::string_view value;
        if (!take_value(arguments, i, value)) {
          return usage_error("--project needs a database path");
        }
        request.project_path = std::string(value);
      } else if (argument == "--max-instructions") {
        std::string_view value;
        std::uint64_t parsed = 0;
        if (!take_value(arguments, i, value) || !parse_u64(value, parsed) || parsed == 0) {
          return usage_error("invalid --max-instructions value");
        }
        request.max_instructions = static_cast<std::size_t>(parsed);
      } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
        if (flag_error != nullptr) {
          return report_flag_error(flag_error);
        }
      } else if (!argument.empty() && argument.front() == '-') {
        return usage_error("unknown option for export asm|html");
      } else if (request.path.empty()) {
        request.path = std::string(argument);
      } else {
        return usage_error("export asm|html accepts exactly one file");
      }
    }
    if (request.path.empty()) {
      return usage_error("export asm|html needs a binary path");
    }
    if (out_path.empty()) {
      return usage_error("export asm|html needs --out <path>");
    }
    auto same_or_alias = [](const std::filesystem::path& a, const std::filesystem::path& b) {
      std::error_code ec;
      const bool both_exist = std::filesystem::exists(a, ec) && std::filesystem::exists(b, ec);
      if (both_exist && std::filesystem::equivalent(a, b, ec) && !ec) {
        return true;
      }
      std::error_code wc_ec;
      const auto ca = std::filesystem::weakly_canonical(a, wc_ec);
      const auto cb = std::filesystem::weakly_canonical(b, wc_ec);
      return !wc_ec && ca == cb;
    };
    const std::filesystem::path out_fs{out_path};
    if (same_or_alias(out_fs, std::filesystem::path{request.path})) {
      return usage_error("--out must not overwrite the input binary");
    }
    if (!request.project_path.empty()) {
      for (const char* suffix : {"", "-wal", "-shm", "-journal"}) {
        if (same_or_alias(out_fs, std::filesystem::path{request.project_path + suffix})) {
          return usage_error("--out must not overwrite the project database or its sidecar files");
        }
      }
    }

    LoadedBinary loaded;
    if (!load(request.path, loaded, request.load_options)) {
      return kExitFailure;
    }
    AnalysisOptions options = analysis_options();
    options.max_instructions = request.max_instructions;
    auto analysis = analyze(loaded.image, loaded.data, options);
    if (!analysis) {
      return fail(analysis.diagnostic());
    }

    ListingExportOptions list_opts;
    list_opts.format = (format == "html") ? ListingFormat::Html : ListingFormat::Text;
    list_opts.include_bytes = include_bytes;
    list_opts.include_xrefs = include_xrefs;
    list_opts.max_instructions = request.max_instructions;
    if (!request.project_path.empty()) {
      auto project = Project::open(request.project_path);
      if (!project) {
        return fail(project.diagnostic());
      }
      auto images = project.value().images();
      if (!images) {
        return fail(images.diagnostic());
      }
      std::optional<std::int64_t> image_id;
      for (const ProjectImage& img : images.value()) {
        if (img.sha256 == loaded.image.sha256) {
          image_id = img.id;
          break;
        }
      }
      if (!image_id.has_value()) {
        return fail(Diagnostic::make(Status::InvalidInput, "project.image_not_found",
                                     "binary SHA-256 is not present in the specified project"));
      }
      auto anns = project.value().annotations(*image_id);
      if (!anns) {
        return fail(anns.diagnostic());
      }
      for (const Annotation& ann : anns.value()) {
        if (ann.kind == AnnotationKind::Rename) {
          list_opts.renames[ann.address] = ann.text;
        } else if (ann.kind == AnnotationKind::Comment) {
          list_opts.comments[ann.address] = ann.text;
        }
      }
    }

    auto rendered = export_annotated_listing(loaded.image, analysis.value(), list_opts);
    if (!rendered) {
      return fail(rendered.diagnostic());
    }
    std::string write_err;
    if (!write_file_atomic(out_path, rendered.value(), write_err)) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.export_write", write_err));
    }
    if (request.json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"format\": " + quote(format) + ",\n";
      out += "  \"out\": " + quote(out_path) + ",\n";
      out += "  \"bytes\": " + std::to_string(rendered.value().size()) + ",\n";
      out += "  \"partial\": " +
             std::string((loaded.image.partial || analysis.value().partial) ? "true" : "false") +
             ",\n";
      out += "  \"instructions\": " + std::to_string(analysis.value().instructions.size()) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("exported %s listing to %s (%zu bytes)\n", format == "html" ? "HTML" : "ASM",
                  out_path.c_str(), rendered.value().size());
    }
    return kExitOk;
  }
  if (format != "c") {
    return usage_error("unsupported export format (expected c, asm or html)");
  }

  AnalysisRequest request;
  std::string out_path;
  bool split = false;
  bool skip_stubs = false;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      request.json = true;
    } else if (argument == "--split") {
      split = true;
    } else if (argument == "--skip-stubs") {
      skip_stubs = true;
    } else if (argument == "--out") {
      std::string_view value;
      if (!take_value(arguments, i, value) || value.empty()) {
        return usage_error("--out needs a path");
      }
      out_path = std::string(value);
    } else if (argument == "--project") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--project needs a database path");
      }
      request.project_path = std::string(value);
    } else if (argument == "--max-instructions") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed) || parsed == 0) {
        return usage_error("invalid --max-instructions value");
      }
      request.max_instructions = static_cast<std::size_t>(parsed);
    } else if (argument == "--max-functions") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed) || parsed == 0) {
        return usage_error("--max-functions needs a positive value");
      }
      request.max_functions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, request.load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for export c");
    } else if (request.path.empty()) {
      request.path = std::string(argument);
    } else {
      return usage_error("export c accepts exactly one file");
    }
  }
  if (request.path.empty()) {
    return usage_error("export c needs a binary path");
  }
  if (out_path.empty()) {
    return usage_error("export c needs --out <path>");
  }
  auto same_or_alias = [](const std::filesystem::path& a, const std::filesystem::path& b) {
    std::error_code ec;
    const bool both_exist = std::filesystem::exists(a, ec) && std::filesystem::exists(b, ec);
    if (both_exist && std::filesystem::equivalent(a, b, ec) && !ec) {
      return true;
    }
    std::error_code wc_ec;
    const auto ca = std::filesystem::weakly_canonical(a, wc_ec);
    const auto cb = std::filesystem::weakly_canonical(b, wc_ec);
    return !wc_ec && ca == cb;
  };
  const std::filesystem::path out_fs{out_path};
  if (same_or_alias(out_fs, std::filesystem::path{request.path})) {
    return usage_error("--out must not overwrite the input binary");
  }
  if (!request.project_path.empty()) {
    for (const char* suffix : {"", "-wal", "-shm", "-journal"}) {
      if (same_or_alias(out_fs, std::filesystem::path{request.project_path + suffix})) {
        return usage_error("--out must not overwrite the project database or its sidecar files");
      }
    }
  }
  if (split) {
    std::error_code dir_ec;
    if (std::filesystem::exists(out_fs, dir_ec) && std::filesystem::is_directory(out_fs, dir_ec) &&
        !std::filesystem::is_empty(out_fs, dir_ec)) {
      return usage_error(
          "--split destination directory must be empty to avoid leaving stale generated files");
    }
  }

  LoadedBinary loaded;
  if (!load(request.path, loaded, request.load_options)) {
    return kExitFailure;
  }
  AnalysisOptions options = analysis_options();
  options.max_instructions = request.max_instructions;
  auto analysis = analyze(loaded.image, loaded.data, options);
  if (!analysis) {
    return fail(analysis.diagnostic());
  }

  std::vector<const Function*> ordered;
  ordered.reserve(analysis.value().functions.size());
  for (const Function& function : analysis.value().functions) {
    ordered.push_back(&function);
  }
  std::sort(ordered.begin(), ordered.end(),
            [](const Function* a, const Function* b) { return a->address < b->address; });

  std::vector<std::uint64_t> function_starts;
  function_starts.reserve(ordered.size());
  for (const Function* function : ordered) {
    function_starts.push_back(function->address);
  }
  function_starts.erase(std::unique(function_starts.begin(), function_starts.end()),
                        function_starts.end());

  std::vector<const Function*> selected;
  selected.reserve(ordered.size());
  std::size_t skipped_stubs = 0;
  for (const Function* function : ordered) {
    const bool is_stub =
        !function->import_name.empty() || !function->stub_target.empty() || function->thunk;
    if (skip_stubs && is_stub) {
      ++skipped_stubs;
      continue;
    }
    selected.push_back(function);
  }

  std::map<std::uint64_t, std::string> renamed_functions;
  std::map<std::uint64_t, std::vector<UserLocalName>> user_names;
  std::map<std::uint64_t, std::vector<UserLocalType>> user_types;
  std::map<std::uint64_t, std::string> library_prototype_notes;
  std::map<std::uint64_t, donkey::CallPrototype> call_prototypes;
  PseudocodeOptions pseudo_options;
  pseudo_options.function_starts = &function_starts;

  if (!request.project_path.empty()) {
    auto project = Project::open(request.project_path);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto images = project.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    std::optional<std::int64_t> image_id;
    for (const ProjectImage& image : images.value()) {
      if (image.sha256 == loaded.image.sha256) {
        image_id = image.id;
        break;
      }
    }
    if (!image_id) {
      return fail(Diagnostic::make(
          Status::InvalidInput, "cli.project_image_missing",
          "the project has no image of this binary; save it with project save first"));
    }
    auto names = project.value().local_names(*image_id);
    if (!names) {
      return fail(names.diagnostic());
    }
    for (const LocalName& entry : names.value()) {
      user_names[entry.function_address].push_back(UserLocalName{entry.variable, entry.name});
    }
    auto types = project.value().local_types(*image_id);
    if (!types) {
      return fail(types.diagnostic());
    }
    for (const LocalType& entry : types.value()) {
      user_types[entry.function_address].push_back(UserLocalType{entry.variable, entry.type});
    }
    auto rows = project.value().annotations(*image_id);
    if (!rows) {
      return fail(rows.diagnostic());
    }
    for (const Annotation& row : rows.value()) {
      if (row.kind == AnnotationKind::Rename && !row.text.empty()) {
        renamed_functions[row.address] = row.text;
      }
    }
    pseudo_options.string_literals = string_literals(rows.value(), loaded.image, loaded.data);
    auto applications = project.value().type_applications(*image_id);
    if (!applications) {
      return fail(applications.diagnostic());
    }
    auto table = project.value().types();
    if (!table) {
      return fail(table.diagnostic());
    }
    auto libraries = project.value().type_libraries();
    if (!libraries) {
      return fail(libraries.diagnostic());
    }
    std::map<std::int64_t, std::string> library_names;
    for (const donkey::TypeLibraryRecord& library : libraries.value()) {
      library_names[library.id] = library.library + " " + library.library_version;
    }
    for (const donkey::TypeApplication& application : applications.value()) {
      const donkey::TypeDefinition* type = table.value().find(application.type_id);
      if (application.kind != donkey::TypeApplicationKind::FunctionPrototype ||
          application.source != donkey::TypeProvenance::Library || type == nullptr) {
        continue;
      }
      const auto library = library_names.find(type->library);
      library_prototype_notes[application.address] =
          (library == library_names.end() ? std::string("library prototype")
                                          : "library prototype (" + library->second + ")") +
          ": " + donkey::c_declaration(table.value(), application.type_id, type->name);
      if (type->kind == donkey::TypeKind::Function && library != library_names.end()) {
        if (auto prototype = call_prototype_of(table.value(), *type, library->second)) {
          call_prototypes[application.address] = std::move(*prototype);
        }
      }
    }
  }

  std::optional<DebugInfo> debug;
  if (auto read = read_debug_info(loaded.image, loaded.data); read.has_value()) {
    debug = std::move(read.value());
  }
  LiftOptions lift_options;
  lift_options.call_summaries = std::make_shared<CallSummaryCache>();
  lift_options.file_bytes = loaded.data;
  lift_options.call_prototypes =
      std::make_shared<const std::map<std::uint64_t, donkey::CallPrototype>>(
          std::move(call_prototypes));
  if (auto rtti = read_rtti(loaded.image, loaded.data); rtti.has_value()) {
    lift_options.rtti = std::make_shared<const donkey::RttiInfo>(std::move(rtti.value()));
  }

  if (split) {
    std::error_code mk_ec;
    std::filesystem::create_directories(out_path, mk_ec);
    if (mk_ec) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.export_mkdir",
                                   "cannot create output directory: " + mk_ec.message()));
    }
  } else {
    const std::filesystem::path parent = std::filesystem::path(out_path).parent_path();
    if (!parent.empty()) {
      std::error_code mk_ec;
      std::filesystem::create_directories(parent, mk_ec);
      if (mk_ec) {
        return fail(Diagnostic::make(Status::InvalidInput, "cli.export_mkdir",
                                     "cannot create parent directory: " + mk_ec.message()));
      }
    }
  }

  const std::string source_name =
      sanitize_comment_text(std::filesystem::path(request.path).filename().string());
  std::string file_header;
  const std::size_t export_limit = std::min(selected.size(), request.max_functions);
  const bool truncated = export_limit < selected.size();

  file_header += "/* Generated by donkey-cli " + sanitize_comment_text(version()) + "\n";
  file_header += " * Source: " + source_name + "\n";
  file_header += " * SHA-256: " + sanitize_comment_text(loaded.image.sha256) + "\n";
  file_header +=
      " * Architecture: " + sanitize_comment_text(architecture_name(loaded.image.architecture)) +
      "\n";
  if (analysis.value().partial) {
    file_header += " * Analysis: Partial (resource limit reached; functions may be missing)\n";
  }
  if (truncated) {
    file_header += " * Truncated: exported " + std::to_string(export_limit) + " of " +
                   std::to_string(selected.size()) + " selected functions (--max-functions)\n";
  }
  file_header += " * Note: Only functions marked Complete were lifted without unmodelled forms.\n";
  file_header += " */\n\n";

  std::size_t exported = 0;
  std::size_t complete = 0;
  std::size_t partial = 0;
  std::size_t unsupported = 0;
  std::size_t invalid_ir = 0;

  std::string combined = file_header;
  std::string header_index = file_header;
  header_index += "#pragma once\n\n";

  for (std::size_t idx = 0; idx < export_limit; ++idx) {
    const Function* function = selected[idx];
    const auto renamed = renamed_functions.find(function->address);
    const std::string fn_name =
        renamed != renamed_functions.end() ? renamed->second : display_name(function->name);

    auto lifted = lift_function(loaded.image, analysis.value(), *function, lift_options);
    if (lifted) {
      if (renamed != renamed_functions.end() && is_c_identifier(renamed->second)) {
        lifted.value().name = renamed->second;
      }
      for (const auto& [addr, rname] : renamed_functions) {
        if (is_c_identifier(rname)) {
          lifted.value().call_names[addr] = rname;
        }
      }
    }
    if (lifted && debug) {
      if (const DebugFunction* named = debug->function_at(function->address)) {
        (void)apply_debug_parameter_names(lifted.value(), *named, *debug);
        (void)apply_debug_stack_names(lifted.value(), *named, *debug, loaded.image.architecture);
      }
    }
    if (lifted) {
      if (const auto note = library_prototype_notes.find(function->address);
          note != library_prototype_notes.end()) {
        lifted.value().add_note("library_prototype", note->second);
      }
      if (const auto found = user_names.find(function->address); found != user_names.end()) {
        auto applied = apply_user_local_names(lifted.value(), found->second);
        if (!applied) {
          return fail(applied.diagnostic());
        }
      }
      if (const auto found = user_types.find(function->address); found != user_types.end()) {
        auto applied = apply_user_local_types(lifted.value(), found->second);
        if (!applied) {
          return fail(applied.diagnostic());
        }
      }
    }

    std::string status;
    std::string body;
    std::string banner_notes;
    if (!lifted) {
      status = "Unsupported";
      ++unsupported;
      banner_notes += " * Diagnostic: " + sanitize_comment_text(lifted.diagnostic().code) + "\n";
      body =
          "/* decompilation failed: " + sanitize_comment_text(lifted.diagnostic().code) + " */\n";
    } else {
      auto pseudo_res = format_pseudocode_lines(lifted.value(), pseudo_options);
      if (!pseudo_res) {
        status = "InvalidIR";
        ++invalid_ir;
        banner_notes +=
            " * Diagnostic: " + sanitize_comment_text(pseudo_res.diagnostic().code) + "\n";
        body = "/* invalid IR: " + sanitize_comment_text(pseudo_res.diagnostic().code) + " */\n";
      } else {
        if (lifted.value().partial) {
          status = "Partial";
          ++partial;
        } else {
          status = "Complete";
          ++complete;
        }
        for (const std::string& note : lifted.value().notes) {
          banner_notes += " * Note: " + sanitize_comment_text(note) + "\n";
        }
        std::set<std::string> unsupported_seen;
        for (const IrBlock& block : lifted.value().blocks) {
          for (const IrStatement& statement : block.statements) {
            if (statement.op == IrOp::Unsupported &&
                unsupported_seen.insert(statement.text).second) {
              banner_notes += " * Unsupported: " + sanitize_comment_text(statement.text) + "\n";
            }
          }
        }
        body = pseudo_res.value().full_text;
        if (body.empty() || body.back() != '\n') {
          body.push_back('\n');
        }
      }
    }

    std::string chunk;
    chunk += "/* --------------------------------------------------------------------------\n";
    chunk += " * Function: " + sanitize_comment_text(fn_name) + "\n";
    chunk += " * Address:  " + hex(function->address) + "\n";
    chunk += " * Status:   " + status + "\n";
    chunk += banner_notes;
    chunk += " * -------------------------------------------------------------------------- */\n";
    chunk += body;
    chunk += "\n";

    ++exported;
    if (split) {
      const std::string leaf =
          hex(function->address) + "_" + sanitize_export_filename(fn_name) + ".c";
      const std::string dest = (std::filesystem::path(out_path) / leaf).string();
      std::string write_err;
      if (!write_file_atomic(dest, file_header + "#include \"functions.h\"\n\n" + chunk,
                             write_err)) {
        return fail(Diagnostic::make(Status::InvalidInput, "cli.export_write", write_err));
      }
      header_index += "/* " + hex(function->address) + " [" + status + "] " +
                      sanitize_comment_text(fn_name) + " -> " + leaf + " */\n";
    } else {
      combined += chunk;
    }
  }

  if (split) {
    const std::string header_path = (std::filesystem::path(out_path) / "functions.h").string();
    std::string write_err;
    if (!write_file_atomic(header_path, header_index, write_err)) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.export_write", write_err));
    }
  } else {
    std::string write_err;
    if (!write_file_atomic(out_path, combined, write_err)) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.export_write", write_err));
    }
  }

  if (request.json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"format\": \"c\",\n";
    out += "  \"out\": " + quote(out_path) + ",\n";
    out += std::string("  \"split\": ") + (split ? "true" : "false") + ",\n";
    out += "  \"total_functions\": " + std::to_string(ordered.size()) + ",\n";
    out += "  \"exported\": " + std::to_string(exported) + ",\n";
    out += "  \"skipped_stubs\": " + std::to_string(skipped_stubs) + ",\n";
    out += "  \"complete\": " + std::to_string(complete) + ",\n";
    out += "  \"partial\": " + std::to_string(partial) + ",\n";
    out += "  \"unsupported\": " + std::to_string(unsupported) + ",\n";
    out += "  \"invalid_ir\": " + std::to_string(invalid_ir) + ",\n";
    out += std::string("  \"truncated\": ") + (truncated ? "true" : "false") + ",\n";
    out += std::string("  \"analysis_partial\": ") + (analysis.value().partial ? "true" : "false") +
           "\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf(
        "exported %zu functions to %s (%zu complete, %zu partial, %zu unsupported, %zu invalid IR, "
        "%zu stubs skipped)\n",
        exported, out_path.c_str(), complete, partial, unsupported, invalid_ir, skipped_stubs);
    if (truncated) {
      std::printf("warning: truncated to %zu of %zu selected functions (--max-functions)\n",
                  export_limit, selected.size());
    }
  }
  return kExitOk;
}

int command_archive(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("archive needs a subcommand: list");
  }
  if (arguments[0] != "list") {
    return usage_error("unknown archive subcommand (expected list)");
  }
  bool json = false;
  std::vector<std::string_view> positional;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    if (arguments[i] == "--json") {
      json = true;
    } else if (!arguments[i].empty() && arguments[i].front() == '-') {
      return usage_error("unknown option for archive list");
    } else {
      positional.push_back(arguments[i]);
    }
  }
  if (positional.size() != 1) {
    return usage_error("archive list needs one archive file");
  }
  const std::string path(positional[0]);
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return usage_error("cannot open the archive file");
  }
  // Archives are read whole here; the limit keeps a huge file from exhausting memory.
  constexpr std::uintmax_t kMaxArchiveFileBytes = std::uintmax_t{1} << 30;
  std::vector<std::byte> bytes;
  std::vector<char> buffer(1 << 20);
  while (file) {
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const auto count = static_cast<std::size_t>(file.gcount());
    bytes.insert(bytes.end(), reinterpret_cast<const std::byte*>(buffer.data()),
                 reinterpret_cast<const std::byte*>(buffer.data()) + count);
    if (bytes.size() > kMaxArchiveFileBytes) {
      std::fprintf(stderr, "error [archive.too_large]: the file is larger than 1 GiB\n");
      return kExitFailure;
    }
  }
  auto index = donkey::read_archive(bytes);
  if (!index) {
    return fail(index.diagnostic());
  }
  const std::vector<donkey::ArchiveMember>& members = index.value().members;
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"file\": " + quote(path) + ",\n";
    out += "  \"partial\": " + std::string(index.value().partial ? "true" : "false") + ",\n";
    out += "  \"note\": " + quote(index.value().note) + ",\n";
    out += "  \"members\": [";
    for (std::size_t i = 0; i < members.size(); ++i) {
      const donkey::ArchiveMember& member = members[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"name\": " + quote(member.name) +
             ", \"kind\": " + quote(donkey::archive_member_kind_name(member.kind)) +
             ", \"offset\": " + quote(hex(member.offset)) +
             ", \"size\": " + std::to_string(member.size) +
             ", \"modified\": " + std::to_string(member.modified) +
             ", \"mode\": " + quote(octal_mode(member.mode)) + "}";
    }
    out += members.empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("%zu members%s\n", members.size(),
                index.value().partial ? (" (partial: " + index.value().note + ")").c_str() : "");
    for (const donkey::ArchiveMember& member : members) {
      std::printf("  %-18s %10llu  %-12s %s\n", hex(member.offset).c_str(),
                  static_cast<unsigned long long>(member.size),
                  donkey::archive_member_kind_name(member.kind), member.name.c_str());
    }
  }
  return kExitOk;
}

int command_dyld(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("dyld needs a subcommand: list");
  }
  if (arguments[0] != "list") {
    return usage_error("unknown dyld subcommand (expected list)");
  }
  bool json = false;
  std::vector<std::string_view> positional;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    if (arguments[i] == "--json") {
      json = true;
    } else if (!arguments[i].empty() && arguments[i].front() == '-') {
      return usage_error("unknown option for dyld list");
    } else {
      positional.push_back(arguments[i]);
    }
  }
  if (positional.size() != 1) {
    return usage_error("dyld list needs one dyld cache file");
  }
  const std::string path(positional[0]);
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    return usage_error("cannot open the dyld cache file");
  }
  const std::streampos end = file.tellg();
  if (end < 0) {
    return usage_error("cannot determine the dyld cache size");
  }
  const auto size = static_cast<std::uint64_t>(end);
  // Caches are multi-gigabyte in practice, so at the usual threshold the file is
  // mapped instead of copied (unlike `archive list`, whose inputs are small).
  donkey::ByteBuffer data;
  constexpr std::uint64_t kMapThreshold = 64ULL << 20;
  if (size >= kMapThreshold) {
    file.close();
    auto mapped = donkey::ByteBuffer::map_file(path, size);
    if (!mapped) {
      return fail(mapped.diagnostic());
    }
    data = std::move(mapped.value());
  } else {
    std::vector<std::byte> bytes;
    bytes.resize(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (size > 0) {
      file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size));
      if (!file || static_cast<std::uint64_t>(file.gcount()) != size) {
        return usage_error("cannot read the whole dyld cache file");
      }
    }
    data = donkey::ByteBuffer(std::move(bytes));
  }
  auto index = donkey::read_dyld_cache_index(data.span());
  if (!index) {
    return fail(index.diagnostic());
  }
  const donkey::DyldCacheIndex& cache = index.value();
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"file\": " + quote(path) + ",\n";
    out += "  \"partial\": " + std::string(cache.partial ? "true" : "false") + ",\n";
    out += "  \"note\": " + quote(cache.note) + ",\n";
    out += "  \"dyld_base_address\": " + quote(hex(cache.dyld_base_address)) + ",\n";
    out += "  \"slide_info_present\": " + std::string(cache.slide_info_present ? "true" : "false") +
           ",\n";
    out += "  \"code_signature_present\": " +
           std::string(cache.code_signature_present ? "true" : "false") + ",\n";
    out += "  \"local_symbols_present\": " +
           std::string(cache.local_symbols_present ? "true" : "false") + ",\n";
    out += "  \"mappings\": [";
    for (std::size_t i = 0; i < cache.mappings.size(); ++i) {
      const donkey::DyldCacheMapping& mapping = cache.mappings[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"address\": " + quote(hex(mapping.address)) +
             ", \"size\": " + std::to_string(mapping.size) +
             ", \"file_offset\": " + quote(hex(mapping.file_offset)) +
             ", \"max_prot\": " + std::to_string(mapping.max_prot) +
             ", \"init_prot\": " + std::to_string(mapping.init_prot) + "}";
    }
    out += cache.mappings.empty() ? "],\n" : "\n  ],\n";
    out += "  \"images\": [";
    for (std::size_t i = 0; i < cache.images.size(); ++i) {
      const donkey::DyldCacheImageInfo& image = cache.images[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"index\": " + std::to_string(i) + ", \"path\": " + quote(image.path) +
             ", \"address\": " + quote(hex(image.address)) +
             ", \"file_offset\": " + quote(hex(image.file_offset)) + "}";
    }
    out += cache.images.empty() ? "],\n" : "\n  ],\n";
    out += "  \"subcaches\": [";
    for (std::size_t i = 0; i < cache.subcaches.size(); ++i) {
      const donkey::DyldCacheSubcache& subcache = cache.subcaches[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"extension\": " + quote(subcache.extension) +
             ", \"uuid\": " + quote(subcache.uuid) +
             ", \"cache_vm_offset\": " + quote(hex(subcache.cache_vm_offset)) + "}";
    }
    out += cache.subcaches.empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("%zu images, %zu mappings in %s (dyld base %s%s)%s\n", cache.images.size(),
                cache.mappings.size(), path.c_str(), hex(cache.dyld_base_address).c_str(),
                cache.slide_info_present ? ", slide info present (not applied)" : "",
                cache.partial ? (" (partial: " + cache.note + ")").c_str() : "");
    for (std::size_t i = 0; i < cache.images.size(); ++i) {
      const donkey::DyldCacheImageInfo& image = cache.images[i];
      std::printf("  #%zu %s %s %s\n", i, hex(image.address).c_str(),
                  hex(image.file_offset).c_str(), image.path.c_str());
    }
    if (!cache.subcaches.empty()) {
      std::printf("subcaches (images in them are not opened from this file):\n");
      for (const donkey::DyldCacheSubcache& subcache : cache.subcaches) {
        std::printf("  %s uuid %s vm-offset %s\n", subcache.extension.c_str(),
                    subcache.uuid.c_str(), hex(subcache.cache_vm_offset).c_str());
      }
    }
  }
  return kExitOk;
}

namespace {

/// The link report of `loaded` images in link order, each labelled by `labels`. Imports are bound
/// by name and library. Each image is analysed, so a call through an import stub or slot is bound
/// to the export the link chose for that import (G15-T2).
int report_link(const std::vector<std::string>& labels,
                const std::vector<donkey::LoadedBinary>& loaded, bool json) {
  std::vector<donkey::LinkInput> inputs;
  inputs.reserve(loaded.size());
  for (const donkey::LoadedBinary& item : loaded) {
    inputs.push_back({&item.image, item.data});
  }
  const donkey::LinkResult result = donkey::resolve_imports(inputs);
  // Each image is analysed for its call sites, so a call through a PLT stub can be bound to the
  // export the link chose for that import.
  std::vector<donkey::AnalysisResult> analyses;
  analyses.reserve(loaded.size());
  bool partial = false;
  for (const donkey::LoadedBinary& item : loaded) {
    // The libraries of a link are loaded by its executable (the first input), unless --program
    // names another program. The executable is the image already loaded (and, for `project link`,
    // already checked against the project), not the file read again.
    AnalysisOptions options = analysis_options();
    if (options.library_search.program.empty() && !loaded.empty()) {
      options.library_search.program = loaded.front().image.path;
      options.library_search.program_image = &loaded.front().image;
      options.library_search.program_data = loaded.front().data;
    }
    auto analysis = donkey::analyze(item.image, item.data, options);
    if (!analysis) {
      return fail(analysis.diagnostic());
    }
    partial = partial || analysis.value().partial;
    analyses.push_back(std::move(analysis.value()));
  }
  auto resolved = donkey::resolve_import_calls(inputs, result, analyses);
  if (!resolved) {
    return fail(resolved.diagnostic());
  }
  const std::vector<donkey::ImportCall>& calls = resolved.value();
  std::size_t unbound_calls = 0;
  for (const donkey::ImportCall& call : calls) {
    if (call.provider == donkey::kUnboundImport) {
      ++unbound_calls;
    }
  }
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"inputs\": [";
    for (std::size_t i = 0; i < labels.size(); ++i) {
      out += (i == 0 ? "" : ", ") + quote(std::string(labels[i]));
    }
    out += "],\n";
    out += "  \"unbound\": " + std::to_string(result.unbound) + ",\n";
    out += "  \"bindings\": [";
    for (std::size_t i = 0; i < result.bindings.size(); ++i) {
      const donkey::ImportBinding& binding = result.bindings[i];
      const bool bound = binding.provider != donkey::kUnboundImport;
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"importer\": " + quote(labels[binding.importer]) +
             ", \"name\": " + quote(binding.name) +
             ", \"provider\": " + (bound ? quote(labels[binding.provider]) : std::string("null")) +
             ", \"library\": " + quote(binding.library) +
             ", \"address\": " + (bound ? quote(hex(binding.address)) : std::string("null")) + "}";
    }
    out += result.bindings.empty() ? "],\n" : "\n  ],\n";
    out += "  \"partial\": " + std::string(partial ? "true" : "false") + ",\n";
    out += "  \"unbound_calls\": " + std::to_string(unbound_calls) + ",\n";
    out += "  \"calls\": [";
    for (std::size_t i = 0; i < calls.size(); ++i) {
      const donkey::ImportCall& call = calls[i];
      const bool bound = call.provider != donkey::kUnboundImport;
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"importer\": " + quote(labels[call.importer]) +
             ", \"from\": " + quote(hex(call.from)) +
             ", \"kind\": " + quote(donkey::xref_kind_name(call.kind)) +
             ", \"stub\": " + quote(hex(call.stub)) + ", \"name\": " + quote(call.name) +
             ", \"provider\": " + (bound ? quote(labels[call.provider]) : std::string("null")) +
             ", \"to\": " + (bound ? quote(hex(call.to)) : std::string("null")) + "}";
    }
    out += calls.empty() ? "]\n" : "\n  ]\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf("%zu imports, %zu unbound\n", result.bindings.size(), result.unbound);
    for (const donkey::ImportBinding& binding : result.bindings) {
      const std::string& importer = labels[binding.importer];
      if (binding.provider == donkey::kUnboundImport) {
        std::printf("  %s: %s is not exported by any input\n", importer.c_str(),
                    binding.name.c_str());
      } else {
        std::printf("  %s: %s from %s at %s\n", importer.c_str(), binding.name.c_str(),
                    binding.library.c_str(), hex(binding.address).c_str());
      }
    }
    std::printf("%zu calls through import stubs or slots, %zu to imports no input exports\n",
                calls.size(), unbound_calls);
    for (const donkey::ImportCall& call : calls) {
      const std::string& importer = labels[call.importer];
      if (call.provider == donkey::kUnboundImport) {
        std::printf("  %s: %s %s calls %s, which no input exports\n", importer.c_str(),
                    donkey::xref_kind_name(call.kind), hex(call.from).c_str(), call.name.c_str());
      } else {
        std::printf("  %s: %s %s calls %s in %s at %s\n", importer.c_str(),
                    donkey::xref_kind_name(call.kind), hex(call.from).c_str(), call.name.c_str(),
                    labels[call.provider].c_str(), hex(call.to).c_str());
      }
    }
    if (partial) {
      std::printf("note: an image was only partly analysed, so some call sites may be missing\n");
    }
  }
  return kExitOk;
}

}  // namespace

int command_link(const std::vector<std::string_view>& arguments) {
  bool json = false;
  std::vector<std::string_view> positional;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    if (argument == "--json") {
      json = true;
    } else if (argument == "--sysroot" || argument == "--library-path" || argument == "--program") {
      // Where each image's libraries are found when its no-return imports are bound.
      LoadOptions unused;
      const char* flag_error = nullptr;
      try_parse_load_flag(arguments, i, unused, flag_error);
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for link");
    } else {
      positional.push_back(argument);
    }
  }
  if (positional.size() < 2) {
    return usage_error("link needs the executable and at least one library, in link order");
  }
  // The link inputs point into these buffers, so they are all loaded before any input is built.
  std::vector<std::string> labels;
  std::vector<donkey::LoadedBinary> loaded;
  labels.reserve(positional.size());
  loaded.reserve(positional.size());
  for (const std::string_view path : positional) {
    auto result = donkey::load_binary(std::string(path));
    if (!result) {
      return fail(result.diagnostic());
    }
    labels.emplace_back(path);
    loaded.push_back(std::move(result.value()));
  }
  return report_link(labels, loaded, json);
}

int command_diff(const std::vector<std::string_view>& arguments) {
  bool json = false;
  LoadOptions load_options;
  std::vector<std::string_view> positional;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      json = true;
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for diff");
    } else {
      positional.push_back(argument);
    }
  }
  if (positional.size() != 2) {
    return usage_error("diff needs an old and a new binary");
  }
  std::vector<donkey::LoadedBinary> loaded;
  loaded.reserve(2);
  for (const std::string_view path : positional) {
    auto result = donkey::load_binary(std::string(path), load_options);
    if (!result) {
      return fail(result.diagnostic());
    }
    loaded.push_back(std::move(result.value()));
  }
  std::vector<donkey::AnalysisResult> analyses;
  analyses.reserve(2);
  for (const donkey::LoadedBinary& item : loaded) {
    auto analysis = donkey::analyze(item.image, item.data, analysis_options());
    if (!analysis) {
      return fail(analysis.diagnostic());
    }
    analyses.push_back(std::move(analysis.value()));
  }
  auto diff = donkey::diff_images(loaded[0].image, loaded[0].data, analyses[0], loaded[1].image,
                                  loaded[1].data, analyses[1]);
  if (!diff) {
    return fail(diff.diagnostic());
  }
  const donkey::DiffResult& outcome = diff.value();
  const auto image_object = [&analyses](const std::string_view path, std::size_t index,
                                        const donkey::LoadedBinary& item) {
    const donkey::BinaryImage& image = item.image;
    const bool partial = image.partial || analyses[index].partial;
    std::string out =
        "{\"path\": " + quote(std::string(path)) + ", \"sha256\": " + quote(image.sha256) +
        ", \"format\": " + quote(donkey::format_name(image.format)) +
        ", \"architecture\": " + quote(donkey::architecture_name(image.architecture)) +
        ", \"bits\": " + std::to_string(image.bits) + ", \"entry_point\": " +
        (image.has_entry_point() ? quote(hex(image.entry_point)) : std::string("null")) +
        ", \"functions\": " + std::to_string(analyses[index].functions.size()) +
        ", \"partial\": " + (partial ? "true" : "false") + "}";
    return out;
  };
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"old\": " + image_object(positional[0], 0, loaded[0]) + ",\n";
    out += "  \"new\": " + image_object(positional[1], 1, loaded[1]) + ",\n";
    out += "  \"partial\": " + std::string(outcome.partial ? "true" : "false") + ",\n";
    out += "  \"summary\": {\"old_functions\": " + std::to_string(outcome.old_functions) +
           ", \"new_functions\": " + std::to_string(outcome.new_functions) +
           ", \"identical\": " + std::to_string(outcome.count(donkey::DiffStatus::Identical)) +
           ", \"matched\": " + std::to_string(outcome.count(donkey::DiffStatus::Matched)) +
           ", \"changed\": " + std::to_string(outcome.count(donkey::DiffStatus::Changed)) +
           ", \"ambiguous\": " + std::to_string(outcome.ambiguous_count()) +
           ", \"added\": " + std::to_string(outcome.added.size()) +
           ", \"removed\": " + std::to_string(outcome.removed.size()) +
           ", \"excluded_stubs\": " + std::to_string(outcome.excluded_stubs) +
           ", \"excluded_no_extent\": " + std::to_string(outcome.excluded_no_extent) + "},\n";
    out += "  \"matches\": [";
    for (std::size_t i = 0; i < outcome.matches.size(); ++i) {
      const donkey::DiffPair& pair = outcome.matches[i];
      out += i == 0 ? "\n" : ",\n";
      out += "    {\"old_address\": " + quote(hex(pair.old_address)) +
             ", \"new_address\": " + quote(hex(pair.new_address)) +
             ", \"status\": " + quote(donkey::diff_status_name(pair.status)) +
             ", \"evidence\": " + quote(pair.evidence) + ", \"old_name\": " + quote(pair.old_name) +
             ", \"new_name\": " + quote(pair.new_name) +
             ", \"old_size\": " + std::to_string(pair.old_size) +
             ", \"new_size\": " + std::to_string(pair.new_size) +
             ", \"masked_equal\": " + (pair.masked_equal ? "true" : "false") +
             ", \"extent_estimated\": " + (pair.extent_estimated ? "true" : "false") + "}";
    }
    out += outcome.matches.empty() ? "],\n" : "\n  ],\n";
    out += "  \"ambiguous\": [";
    for (std::size_t i = 0; i < outcome.ambiguous.size(); ++i) {
      const donkey::DiffAmbiguous& group = outcome.ambiguous[i];
      out += i == 0 ? "\n" : ",\n";
      const auto addresses = [](const std::vector<std::uint64_t>& values) {
        std::string list = "[";
        for (std::size_t j = 0; j < values.size(); ++j) {
          list += (j == 0 ? "" : ", ") + quote(hex(values[j]));
        }
        list += "]";
        return list;
      };
      out += "    {\"stage\": " + quote(group.stage) +
             ", \"old_candidates\": " + addresses(group.old_candidates) +
             ", \"new_candidates\": " + addresses(group.new_candidates) + "}";
    }
    out += outcome.ambiguous.empty() ? "],\n" : "\n  ],\n";
    const auto append_refs = [&out](const char* field,
                                    const std::vector<donkey::DiffFunctionRef>& refs, bool last) {
      out += "  \"";
      out += field;
      out += "\": [";
      for (std::size_t i = 0; i < refs.size(); ++i) {
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"address\": " + quote(hex(refs[i].address)) +
               ", \"name\": " + quote(refs[i].name) +
               ", \"size\": " + std::to_string(refs[i].size) + "}";
      }
      out += refs.empty() ? (last ? "]\n" : "],\n") : (last ? "\n  ]\n" : "\n  ],\n");
    };
    append_refs("added", outcome.added, false);
    append_refs("removed", outcome.removed, true);
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
  } else {
    std::printf(
        "%zu old functions, %zu new functions: %zu identical, %zu matched, %zu changed, "
        "%zu ambiguous, %zu added, %zu removed\n",
        outcome.old_functions, outcome.new_functions, outcome.count(donkey::DiffStatus::Identical),
        outcome.count(donkey::DiffStatus::Matched), outcome.count(donkey::DiffStatus::Changed),
        outcome.ambiguous_count(), outcome.added.size(), outcome.removed.size());
    for (const donkey::DiffPair& pair : outcome.matches) {
      std::printf("  %s %s -> %s %s %s (%s)\n", hex(pair.old_address).c_str(),
                  display_name(pair.old_name).c_str(), hex(pair.new_address).c_str(),
                  display_name(pair.new_name).c_str(), donkey::diff_status_name(pair.status),
                  pair.evidence.c_str());
    }
    for (const donkey::DiffAmbiguous& group : outcome.ambiguous) {
      std::printf("  ambiguous at %s:", group.stage.c_str());
      for (const std::uint64_t address : group.old_candidates) {
        std::printf(" %s", hex(address).c_str());
      }
      std::printf(" ->");
      for (const std::uint64_t address : group.new_candidates) {
        std::printf(" %s", hex(address).c_str());
      }
      std::printf("\n");
    }
    for (const donkey::DiffFunctionRef& ref : outcome.added) {
      std::printf("  added %s %s\n", hex(ref.address).c_str(), display_name(ref.name).c_str());
    }
    for (const donkey::DiffFunctionRef& ref : outcome.removed) {
      std::printf("  removed %s %s\n", hex(ref.address).c_str(), display_name(ref.name).c_str());
    }
    if (outcome.partial) {
      std::printf("note: an image was only partly analysed, so extents are lower bounds\n");
    }
  }
  return kExitOk;
}

int command_project(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error(
        "project needs a subcommand: save, info, link, carry, string, export-annotations, "
        "import-annotations or type");
  }
  const std::string_view subcommand = arguments[0];
  bool json = false;
  bool clear = false;
  bool force = false;
  bool apply = false;
  std::string base_override;
  LoadOptions load_options;
  std::vector<std::string_view> positional;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      json = true;
    } else if (argument == "--clear") {
      clear = true;
    } else if (argument == "--force") {
      force = true;
    } else if (argument == "--apply") {
      apply = true;
    } else if (subcommand == "export-symbols" && argument == "--base") {
      std::string_view value;
      if (!take_value(arguments, i, value) || value.empty()) {
        return usage_error("--base needs a hex address");
      }
      base_override = std::string(value);
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for project");
    } else {
      positional.push_back(argument);
    }
  }

  if (subcommand == "type") {
    return command_project_type(positional, json);
  }

  if (subcommand == "save") {
    if (positional.size() != 2) {
      return usage_error("project save needs a database path and a binary path");
    }
    const std::string database(positional[0]);
    std::string binary(positional[1]);
    {
      std::error_code abs_ec;
      const std::filesystem::path abs_bin =
          std::filesystem::absolute(std::filesystem::path(binary), abs_ec);
      if (!abs_ec && !abs_bin.empty()) {
        binary = abs_bin.string();
      }
    }
    LoadedBinary loaded;
    if (!load(binary, loaded, load_options)) {
      return kExitFailure;
    }
    auto analysis = analyze(loaded.image, loaded.data, analysis_options());
    if (!analysis) {
      return fail(analysis.diagnostic());
    }
    auto project = Project::create(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    // The image's DWARF types (G05-T1) are attached to the project's type store with the image.
    // A binary without debug information imports as before; a type that cannot be represented
    // is skipped and reported, never guessed.
    ImportOptions import_options;
    DebugTypeAttach attached_types;
    std::vector<Diagnostic> type_diagnostics;
    std::optional<DebugInfo> debug_info;
    auto read = read_debug_info(loaded.image, loaded.data);
    if (read.has_value()) {
      debug_info = std::move(read.value());
      import_options.debug_info = &*debug_info;
      import_options.types = &attached_types;
      import_options.type_diagnostics = &type_diagnostics;
    } else if (read.diagnostic().code != "dwarf.not_present") {
      std::fprintf(stderr, "donkey-cli: no DWARF types attached: %s [%s]\n",
                   read.diagnostic().message.c_str(), read.diagnostic().code.c_str());
    }
    auto image_id = project.value().import(loaded, analysis.value(), import_options);
    if (!image_id) {
      return fail(image_id.diagnostic());
    }
    auto integrity = project.value().check_integrity();
    if (!integrity) {
      return fail(integrity.diagnostic());
    }
    for (const Diagnostic& diagnostic : type_diagnostics) {
      std::fprintf(stderr, "donkey-cli: %s: %s\n", diagnostic.code.c_str(),
                   diagnostic.message.c_str());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"schema\": " + std::to_string(project.value().schema_version()) + ",\n";
      out += "  \"image_id\": " + std::to_string(image_id.value()) + ",\n";
      out += "  \"types_added\": " + std::to_string(attached_types.added) + ",\n";
      out += "  \"types_reused\": " + std::to_string(attached_types.reused) + ",\n";
      out += "  \"types_skipped\": " + std::to_string(attached_types.skipped) + ",\n";
      out += "  \"integrity\": " + std::string(integrity.value() ? "true" : "false") + ",\n";
      out += "  \"sha256\": " + quote(loaded.image.sha256) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Database:  %s\n", database.c_str());
      std::printf("Schema:    %d\n", project.value().schema_version());
      std::printf("Image ID:  %lld\n", static_cast<long long>(image_id.value()));
      if (debug_info) {
        std::printf("Types:     %zu added, %zu already present, %zu skipped\n",
                    attached_types.added, attached_types.reused, attached_types.skipped);
      }
      std::printf("Integrity: %s\n", integrity.value() ? "ok" : "failed");
      std::printf("SHA-256:   %s\n", loaded.image.sha256.c_str());
    }
    return kExitOk;
  }

  if (subcommand == "link") {
    if (positional.size() != 1) {
      return usage_error("project link needs a database path");
    }
    const std::string database(positional[0]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto images = project.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    if (images.value().size() < 2) {
      return usage_error("project link needs at least two images in the project");
    }
    // The project lists its images in the order they were saved, which is the link order: the
    // first image saved is the executable. Each file must still match the hash the project
    // recorded.
    std::vector<std::string> labels;
    std::vector<donkey::LoadedBinary> loaded;
    for (const ProjectImage& image : images.value()) {
      auto result = donkey::load_binary(image.path);
      if (!result) {
        return fail(result.diagnostic());
      }
      if (result.value().image.sha256 != image.sha256) {
        std::fprintf(stderr,
                     "error [project.image_changed]: %s no longer matches the hash the project "
                     "recorded\n",
                     image.path.c_str());
        return kExitFailure;
      }
      labels.push_back(image.path);
      loaded.push_back(std::move(result.value()));
    }
    return report_link(labels, loaded, json);
  }

  if (subcommand == "carry") {
    // project carry <db> <old-image-id> <new-image-id> [--apply] [--json] (G28-T2): a dry
    // run by default; --apply writes every carried item in one transaction. Existing work
    // on the new image is never overwritten (it is listed under conflicts).
    if (positional.size() != 3) {
      return usage_error("project carry needs a database, an old image id and a new image id");
    }
    const std::string database(positional[0]);
    const auto parse_image_id = [](std::string_view text, std::int64_t& out) {
      std::uint64_t parsed = 0;
      if (!parse_u64(text, parsed) || parsed == 0 ||
          parsed > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        return false;
      }
      out = static_cast<std::int64_t>(parsed);
      return true;
    };
    std::int64_t old_image_id = 0;
    std::int64_t new_image_id = 0;
    if (!parse_image_id(positional[1], old_image_id) ||
        !parse_image_id(positional[2], new_image_id)) {
      return usage_error("invalid image id");
    }
    if (old_image_id == new_image_id) {
      return fail(Diagnostic::make(Status::InvalidInput, "diff.same_image",
                                   "the old and new image ids are the same"));
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    ProjectImage old_record;
    ProjectImage new_record;
    auto old_loaded = load_project_image(project.value(), old_image_id, &old_record);
    if (!old_loaded) {
      return fail(old_loaded.diagnostic());
    }
    auto new_loaded = load_project_image(project.value(), new_image_id, &new_record);
    if (!new_loaded) {
      return fail(new_loaded.diagnostic());
    }
    auto old_analysis =
        analyze(old_loaded.value().image, old_loaded.value().data, analysis_options());
    if (!old_analysis) {
      return fail(old_analysis.diagnostic());
    }
    auto new_analysis =
        analyze(new_loaded.value().image, new_loaded.value().data, analysis_options());
    if (!new_analysis) {
      return fail(new_analysis.diagnostic());
    }
    auto diff =
        diff_images(old_loaded.value().image, old_loaded.value().data, old_analysis.value(),
                    new_loaded.value().image, new_loaded.value().data, new_analysis.value());
    if (!diff) {
      return fail(diff.diagnostic());
    }
    auto carried = carry_annotations(project.value(), old_image_id, new_image_id, diff.value(),
                                     old_analysis.value(), apply);
    if (!carried) {
      return fail(carried.diagnostic());
    }
    const donkey::CarryReport& report = carried.value();
    if (json) {
      const auto item_json = [](const donkey::CarryItem& item) {
        std::string out =
            "{\"kind\": " + quote(item.kind) +
            ", \"old_address\": " + quote(hex(item.old_address)) + ", \"new_address\": " +
            (item.new_address.has_value() ? quote(hex(*item.new_address)) : std::string("null")) +
            ", \"match_status\": " +
            (item.match_status.has_value() ? quote(donkey::diff_status_name(*item.match_status))
                                           : std::string("null")) +
            ", \"match_evidence\": " +
            (item.match_evidence.empty() ? std::string("null") : quote(item.match_evidence)) +
            ", \"reason\": " + (item.reason.empty() ? std::string("null") : quote(item.reason)) +
            ", \"text\": " +
            (item.kind == "type_application" ? std::string("null") : quote(item.text)) +
            ", \"variable\": " +
            (item.kind == "local_name" ? quote(item.variable) : std::string("null")) +
            ", \"type_kind\": " +
            (item.type_kind.has_value()
                 ? quote(*item.type_kind == donkey::TypeApplicationKind::FunctionPrototype
                             ? "prototype"
                             : "data")
                 : std::string("null")) +
            ", \"type_id\": " +
            (item.kind == "type_application" ? std::to_string(item.type_id.value())
                                             : std::string("null")) +
            "}";
        return out;
      };
      const auto items_json = [&item_json](const std::vector<donkey::CarryItem>& items) {
        std::string out = "[";
        for (std::size_t i = 0; i < items.size(); ++i) {
          out += i == 0 ? "\n" : ",\n";
          out += "    " + item_json(items[i]);
        }
        out += items.empty() ? "]" : "\n  ]";
        return out;
      };
      const std::vector<std::string> kinds = {
          "rename", "comment", "bookmark",   "function",
          "code",   "data",    "local_name", "type_application"};
      const auto count_for = [&report](const std::string& kind, donkey::CarryOutcome outcome) {
        const std::vector<donkey::CarryItem>& items =
            outcome == donkey::CarryOutcome::Carried   ? report.carried
            : outcome == donkey::CarryOutcome::Skipped ? report.skipped
                                                       : report.conflicts;
        std::size_t count = 0;
        for (const donkey::CarryItem& item : items) {
          count += item.kind == kind ? 1 : 0;
        }
        return count;
      };
      std::string per_kind;
      for (std::size_t i = 0; i < kinds.size(); ++i) {
        per_kind += i == 0 ? "" : ", ";
        per_kind +=
            "\"" + kinds[i] + "\": {\"carried\": " +
            std::to_string(count_for(kinds[i], donkey::CarryOutcome::Carried)) +
            ", \"skipped\": " + std::to_string(count_for(kinds[i], donkey::CarryOutcome::Skipped)) +
            ", \"conflicts\": " +
            std::to_string(count_for(kinds[i], donkey::CarryOutcome::Conflict)) + "}";
      }
      const donkey::DiffResult& outcome = diff.value();
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"applied\": " + std::string(report.applied ? "true" : "false") + ",\n";
      out += "  \"old_image\": {\"id\": " + std::to_string(old_record.id) +
             ", \"path\": " + quote(old_record.path) + ", \"sha256\": " + quote(old_record.sha256) +
             "},\n";
      out += "  \"new_image\": {\"id\": " + std::to_string(new_record.id) +
             ", \"path\": " + quote(new_record.path) + ", \"sha256\": " + quote(new_record.sha256) +
             "},\n";
      out += "  \"partial\": " + std::string(report.partial ? "true" : "false") + ",\n";
      out += "  \"diff_summary\": {\"identical\": " +
             std::to_string(outcome.count(donkey::DiffStatus::Identical)) +
             ", \"matched\": " + std::to_string(outcome.count(donkey::DiffStatus::Matched)) +
             ", \"changed\": " + std::to_string(outcome.count(donkey::DiffStatus::Changed)) +
             ", \"ambiguous\": " + std::to_string(outcome.ambiguous_count()) +
             ", \"added\": " + std::to_string(outcome.added.size()) +
             ", \"removed\": " + std::to_string(outcome.removed.size()) + "},\n";
      out += "  \"summary\": {\"carried\": " + std::to_string(report.carried.size()) +
             ", \"skipped\": " + std::to_string(report.skipped.size()) +
             ", \"conflicts\": " + std::to_string(report.conflicts.size()) + ", \"per_kind\": {" +
             per_kind + "}},\n";
      out += "  \"carried\": " + items_json(report.carried) + ",\n";
      out += "  \"skipped\": " + items_json(report.skipped) + ",\n";
      out += "  \"conflicts\": " + items_json(report.conflicts) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("%s: %zu carried, %zu skipped, %zu conflicts\n",
                  report.applied ? "Applied carry" : "Dry run (add --apply to write)",
                  report.carried.size(), report.skipped.size(), report.conflicts.size());
      const auto print_items = [](const char* heading,
                                  const std::vector<donkey::CarryItem>& items) {
        if (items.empty()) {
          return;
        }
        std::printf("%s:\n", heading);
        for (const donkey::CarryItem& item : items) {
          std::printf("  %s %s", item.kind.c_str(), hex(item.old_address).c_str());
          if (item.new_address.has_value()) {
            std::printf(" -> %s", hex(*item.new_address).c_str());
          }
          if (item.match_status.has_value()) {
            std::printf(" (%s, %s)", donkey::diff_status_name(*item.match_status),
                        item.match_evidence.c_str());
          }
          if (!item.variable.empty()) {
            std::printf(" %s", item.variable.c_str());
          }
          if (item.kind == "type_application") {
            std::printf(" type %llu", static_cast<unsigned long long>(item.type_id.value()));
          } else if (!item.text.empty()) {
            std::printf(" %s", item.text.c_str());
          }
          if (!item.reason.empty()) {
            std::printf(" [%s]", item.reason.c_str());
          }
          std::printf("\n");
        }
      };
      print_items("Carried", report.carried);
      print_items("Skipped", report.skipped);
      print_items("Conflicts", report.conflicts);
      if (report.partial) {
        std::printf("note: an image was only partly analysed, so extents are lower bounds\n");
      }
    }
    return kExitOk;
  }

  if (subcommand == "info") {
    if (positional.size() != 1) {
      return usage_error("project info needs a database path");
    }
    const std::string database(positional[0]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto images = project.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    auto integrity = project.value().check_integrity();
    if (!integrity) {
      return fail(integrity.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"project_schema\": " + std::to_string(project.value().schema_version()) + ",\n";
      out += "  \"integrity\": " + std::string(integrity.value() ? "true" : "false") + ",\n";
      out += "  \"images\": [";
      for (std::size_t i = 0; i < images.value().size(); ++i) {
        const ProjectImage& image = images.value()[i];
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"id\": " + std::to_string(image.id) + ", \"path\": " + quote(image.path) +
               ", \"sha256\": " + quote(image.sha256) + ", \"format\": " + quote(image.format) +
               ", \"architecture\": " + quote(image.architecture) +
               ", \"bits\": " + std::to_string(image.bits) +
               ", \"entry_point\": " + quote(hex(image.entry_point)) +
               ", \"file_size\": " + std::to_string(image.file_size) +
               ", \"sections\": " + std::to_string(image.sections) +
               ", \"functions\": " + std::to_string(image.functions) +
               ", \"annotations\": " + std::to_string(image.annotations) +
               ", \"partial\": " + (image.analysis_partial ? "true" : "false") + "}";
      }
      out += images.value().empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Database:  %s\n", database.c_str());
      std::printf("Schema:    %d\n", project.value().schema_version());
      std::printf("Integrity: %s\n", integrity.value() ? "ok" : "failed");
      std::printf("Images:    %zu\n", images.value().size());
      for (const ProjectImage& image : images.value()) {
        std::printf("  [%lld] %s %s-%u entry %s, %zu sections, %zu functions%s\n",
                    static_cast<long long>(image.id), image.format.c_str(),
                    image.architecture.c_str(), image.bits, hex(image.entry_point).c_str(),
                    image.sections, image.functions, image.analysis_partial ? " (partial)" : "");
      }
    }
    return kExitOk;
  }

  if (subcommand == "string") {
    // project string <db> <image-id> <address>: the NUL-terminated string at that address becomes a
    // string range of the project (G12-T2). The bytes come from the saved binary, and only when its
    // SHA-256 still matches the project's record.
    if (positional.size() != 3) {
      return usage_error("project string needs a database, image id and address");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    std::uint64_t address = 0;
    if (!parse_u64(positional[2], address)) {
      return usage_error("invalid address");
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto images = project.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    const ProjectImage* found = nullptr;
    for (const ProjectImage& image : images.value()) {
      if (image.id == static_cast<std::int64_t>(parsed_id)) {
        found = &image;
        break;
      }
    }
    if (found == nullptr) {
      return usage_error("no image with that id in the project");
    }
    auto loaded = donkey::load_binary(found->path);
    if (!loaded) {
      return fail(loaded.diagnostic());
    }
    if (loaded.value().image.sha256 != found->sha256) {
      std::fprintf(stderr,
                   "error [project.image_changed]: %s no longer matches the hash the project "
                   "recorded\n",
                   found->path.c_str());
      return kExitFailure;
    }
    auto offset = loaded.value().image.va_to_file_offset(address);
    if (!offset) {
      return fail(Diagnostic::make(
          Status::InvalidInput, "cli.unmapped_address",
          "the address " + hex(address) + " is not in a section of the image", std::nullopt));
    }
    const std::span<const std::byte> file = loaded.value().data;
    const std::uint64_t available =
        file.size() - std::min<std::uint64_t>(file.size(), offset.value());
    const std::uint64_t limit = std::min<std::uint64_t>(available, donkey::kMaxDataRangeBytes);
    std::uint64_t length = 0;
    while (length < limit &&
           file[static_cast<std::size_t>(offset.value() + length)] != std::byte{0}) {
      ++length;
    }
    if (length == limit) {
      return fail(Diagnostic::make(Status::InvalidInput, "cli.no_terminator",
                                   "no NUL terminator within the range the image holds at that "
                                   "address",
                                   address));
    }
    const std::string text = donkey::format_string_range_text(length + 1);
    auto written = project.value().set_annotation(static_cast<std::int64_t>(parsed_id),
                                                  AnnotationKind::DataRange, address, text);
    if (!written) {
      return fail(written.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"address\": " + quote(hex(address)) + ",\n";
      out += "  \"text\": " + quote(text) + ",\n";
      out += "  \"bytes\": " + std::to_string(length + 1) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Set string at %s in image %llu: %llu bytes with the terminator\n",
                  hex(address).c_str(), static_cast<unsigned long long>(parsed_id),
                  static_cast<unsigned long long>(length + 1));
    }
    return kExitOk;
  }

  if (subcommand == "rename" || subcommand == "comment" || subcommand == "bookmark") {
    const bool is_bookmark = subcommand == "bookmark";
    const std::string sub_str(subcommand);
    if (clear) {
      if (positional.size() != 3) {
        return usage_error(
            ("project " + sub_str + " --clear needs a database, image id and address").c_str());
      }
    } else if (positional.size() != 4 && !(is_bookmark && positional.size() == 3)) {
      return usage_error(("project " + sub_str + " needs a database, image id and address" +
                          (is_bookmark ? " (and optional text)" : " and text"))
                             .c_str());
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    std::uint64_t address = 0;
    if (!parse_u64(positional[2], address)) {
      return usage_error("invalid address");
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    AnnotationKind kind = AnnotationKind::Rename;
    if (subcommand == "comment") {
      kind = AnnotationKind::Comment;
    } else if (subcommand == "bookmark") {
      kind = AnnotationKind::Bookmark;
    }
    const std::string text = positional.size() >= 4 ? std::string(positional[3])
                             : is_bookmark          ? "bookmark"
                                                    : "";
    Result<void> written = clear ? project.value().clear_annotation(
                                       static_cast<std::int64_t>(parsed_id), kind, address)
                                 : project.value().set_annotation(
                                       static_cast<std::int64_t>(parsed_id), kind, address, text);
    if (!written) {
      return fail(written.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"kind\": " + quote(annotation_kind_name(kind)) + ",\n";
      out += "  \"address\": " + quote(hex(address)) + ",\n";
      out += "  \"cleared\": " + std::string(clear ? "true" : "false") + ",\n";
      out += "  \"text\": " + quote(clear ? std::string() : std::string(positional[3])) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else if (clear) {
      std::printf("Cleared %s at %s in image %llu\n", annotation_kind_name(kind),
                  hex(address).c_str(), static_cast<unsigned long long>(parsed_id));
    } else {
      std::printf("Set %s at %s in image %llu: %s\n", annotation_kind_name(kind),
                  hex(address).c_str(), static_cast<unsigned long long>(parsed_id),
                  std::string(positional[3]).c_str());
    }
    return kExitOk;
  }

  if (subcommand == "local-name") {
    // project local-name <db> <image-id> <function> <variable> <name>, or ... --clear without name.
    if (clear ? positional.size() != 4 : positional.size() != 5) {
      return usage_error(
          "project local-name needs a database, image id, function address, variable key and "
          "name (or --clear without the name)");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    std::uint64_t function_address = 0;
    if (!parse_u64(positional[2], function_address)) {
      return usage_error("invalid function address");
    }
    const std::string variable(positional[3]);
    const std::string name = clear ? std::string() : std::string(positional[4]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto written = project.value().set_local_name(static_cast<std::int64_t>(parsed_id),
                                                  function_address, variable, name);
    if (!written) {
      return fail(written.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"function\": " + quote(hex(function_address)) + ",\n";
      out += "  \"variable\": " + quote(variable) + ",\n";
      out += "  \"name\": " + (clear ? std::string("null") : quote(name)) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else if (clear) {
      std::printf("Cleared the local name of %s in %s\n", variable.c_str(),
                  hex(function_address).c_str());
    } else {
      std::printf("Named %s in %s as %s\n", variable.c_str(), hex(function_address).c_str(),
                  name.c_str());
    }
    return kExitOk;
  }

  if (subcommand == "local-names") {
    if (positional.size() != 2) {
      return usage_error("project local-names needs a database and an image id");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto found = project.value().local_names(static_cast<std::int64_t>(parsed_id));
    if (!found) {
      return fail(found.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"local_names\": [";
      for (std::size_t i = 0; i < found.value().size(); ++i) {
        const LocalName& entry = found.value()[i];
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"function\": " + quote(hex(entry.function_address)) +
               ", \"variable\": " + quote(entry.variable) + ", \"name\": " + quote(entry.name) +
               "}";
      }
      out += found.value().empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Image %llu: %zu local names\n", static_cast<unsigned long long>(parsed_id),
                  found.value().size());
      for (const LocalName& entry : found.value()) {
        std::printf("  %-18s %-24s %s\n", hex(entry.function_address).c_str(),
                    entry.variable.c_str(), entry.name.c_str());
      }
    }
    return kExitOk;
  }

  if (subcommand == "local-type") {
    // project local-type <db> <image-id> <function> <variable> <type>, or ... --clear.
    // <type> is a type-store name or a quoted declaration snippet, as resolve_local_type
    // accepts; it is resolved against the project's types and stored as a declaration
    // template, so the decompiler prints it once the local's name is known.
    if (clear ? positional.size() != 4 : positional.size() != 5) {
      return usage_error(
          "project local-type needs a database, image id, function address, variable key and a "
          "type (a type-store name or a quoted snippet such as 'char *'), or --clear without "
          "the type");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    std::uint64_t function_address = 0;
    if (!parse_u64(positional[2], function_address)) {
      return usage_error("invalid function address");
    }
    const std::string variable(positional[3]);
    const std::string type_text = clear ? std::string() : std::string(positional[4]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    std::string stored_type;
    if (!clear) {
      auto images = project.value().images();
      if (!images) {
        return fail(images.diagnostic());
      }
      const bool image_known = std::any_of(
          images.value().begin(), images.value().end(), [parsed_id](const ProjectImage& image) {
            return image.id == static_cast<std::int64_t>(parsed_id);
          });
      if (!image_known) {
        return fail(Diagnostic::make(Status::InvalidInput, "project.image_not_found",
                                     "no image with id " + std::to_string(parsed_id)));
      }
      const donkey::CDeclarationOptions parse_options =
          donkey::cdecl_options_for_images(images.value());
      // Resolved and stored against the types as they are under the write lock, so a type a
      // snippet declares (a struct definition) is kept with the annotation that uses it.
      auto saved = project.value().update_types(
          [&](const donkey::TypeTable& known) -> Result<donkey::TypeTable> {
            auto resolved = donkey::resolve_local_type(type_text, known, parse_options);
            if (!resolved) {
              return resolved.diagnostic();
            }
            stored_type = resolved.value().declaration_template;
            donkey::TypeTable table = known;
            for (const donkey::TypeDefinition& definition : resolved.value().added) {
              table.put(definition);
            }
            auto valid = table.validate();
            if (!valid) {
              return valid.diagnostic();
            }
            return table;
          });
      if (!saved) {
        return fail(saved.diagnostic());
      }
    }
    auto written = project.value().set_local_type(static_cast<std::int64_t>(parsed_id),
                                                  function_address, variable, stored_type);
    if (!written) {
      return fail(written.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"function\": " + quote(hex(function_address)) + ",\n";
      out += "  \"variable\": " + quote(variable) + ",\n";
      out +=
          std::string("  \"type\": ") + (clear ? std::string("null") : quote(stored_type)) + ",\n";
      out += std::string("  \"given\": ") + (clear ? std::string("null") : quote(type_text)) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else if (clear) {
      std::printf("Cleared the local type of %s in %s\n", variable.c_str(),
                  hex(function_address).c_str());
    } else {
      std::printf("Typed %s in %s as %s\n", variable.c_str(), hex(function_address).c_str(),
                  type_text.c_str());
    }
    return kExitOk;
  }

  if (subcommand == "local-types") {
    if (positional.size() != 2) {
      return usage_error("project local-types needs a database and an image id");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto found = project.value().local_types(static_cast<std::int64_t>(parsed_id));
    if (!found) {
      return fail(found.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"local_types\": [";
      for (std::size_t i = 0; i < found.value().size(); ++i) {
        const LocalType& entry = found.value()[i];
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"function\": " + quote(hex(entry.function_address)) +
               ", \"variable\": " + quote(entry.variable) + ", \"type\": " + quote(entry.type) +
               "}";
      }
      out += found.value().empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Image %llu: %zu local types\n", static_cast<unsigned long long>(parsed_id),
                  found.value().size());
      for (const LocalType& entry : found.value()) {
        std::printf("  %-18s %-24s %s\n", hex(entry.function_address).c_str(),
                    entry.variable.c_str(), entry.type.c_str());
      }
    }
    return kExitOk;
  }

  if (subcommand == "annotations") {
    if (positional.size() != 2) {
      return usage_error("project annotations needs a database and an image id");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto found = project.value().annotations(static_cast<std::int64_t>(parsed_id));
    if (!found) {
      return fail(found.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"annotations\": [";
      for (std::size_t i = 0; i < found.value().size(); ++i) {
        const Annotation& annotation = found.value()[i];
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"kind\": " + quote(annotation_kind_name(annotation.kind)) +
               ", \"address\": " + quote(hex(annotation.address)) +
               ", \"text\": " + quote(annotation.text) + "}";
      }
      out += found.value().empty() ? "]\n" : "\n  ]\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Image %llu: %zu annotations\n", static_cast<unsigned long long>(parsed_id),
                  found.value().size());
      for (const Annotation& annotation : found.value()) {
        std::printf("  %-18s %-7s %s\n", hex(annotation.address).c_str(),
                    annotation_kind_name(annotation.kind), annotation.text.c_str());
      }
    }
    return kExitOk;
  }

  if (subcommand == "export-annotations") {
    if (positional.size() != 3) {
      return usage_error(
          "project export-annotations needs a database, an image id and an output path");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    const std::filesystem::path output_path{std::string(positional[2])};
    std::error_code ec;
    if (output_path.empty() || std::filesystem::is_directory(output_path, ec)) {
      return usage_error("output path must be a file path");
    }
    // Never overwrite the project database or its SQLite sidecars (including symlinks/hardlinks).
    for (const char* suffix : {"", "-wal", "-shm", "-journal"}) {
      const std::filesystem::path db_candidate{database + suffix};
      std::error_code eq_ec;
      const bool both_exist = std::filesystem::exists(output_path, eq_ec) &&
                              std::filesystem::exists(db_candidate, eq_ec);
      if (both_exist && std::filesystem::equivalent(output_path, db_candidate, eq_ec) && !eq_ec) {
        return fail(Diagnostic::make(Status::InvalidInput, "interchange.output_is_database",
                                     "export destination must not be the project database or its "
                                     "sidecar files"));
      }
      std::error_code wc_ec;
      const auto out_canon = std::filesystem::weakly_canonical(output_path, wc_ec);
      const auto db_canon = std::filesystem::weakly_canonical(db_candidate, wc_ec);
      if (!wc_ec && out_canon == db_canon) {
        return fail(Diagnostic::make(Status::InvalidInput, "interchange.output_is_database",
                                     "export destination must not be the project database or its "
                                     "sidecar files"));
      }
    }
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto exported = export_annotations_json(project.value(), static_cast<std::int64_t>(parsed_id));
    if (!exported) {
      return fail(exported.diagnostic());
    }
    const std::string temp_path = write_new_file_beside(output_path.string(), exported.value());
    if (temp_path.empty()) {
      return fail(Diagnostic::make(Status::InternalError, "interchange.write_failed",
                                   "could not write temporary exported annotations file"));
    }
    std::filesystem::rename(temp_path, output_path, ec);
    if (ec) {
      std::error_code cleanup_ec;
      std::filesystem::remove(temp_path, cleanup_ec);
      return fail(
          Diagnostic::make(Status::InternalError, "interchange.write_failed",
                           "could not move exported annotations file into place: " + ec.message()));
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema\": " + quote(kAnnotationInterchangeSchema) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"output\": " + quote(output_path.string()) + ",\n";
      out += "  \"bytes\": " + std::to_string(exported.value().size()) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Exported image %llu annotations to %s (%zu bytes)\n",
                  static_cast<unsigned long long>(parsed_id), output_path.string().c_str(),
                  exported.value().size());
    }
    return kExitOk;
  }

  if (subcommand == "import-annotations") {
    if (positional.size() != 3) {
      return usage_error(
          "project import-annotations needs a database, an image id and an input path");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    const std::string input_path(positional[2]);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(input_path, ec)) {
      return fail(Diagnostic::make(Status::InvalidInput, "interchange.read_failed",
                                   "annotations input path is not a readable regular file"));
    }
    std::vector<std::byte> bytes;
    Diagnostic read_diag;
    const AnnotationImportLimits limits;
    if (!read_whole_file_capped(input_path, limits.max_bytes, bytes, read_diag,
                                "interchange.too_large", "interchange.read_failed",
                                "annotations")) {
      return fail(read_diag);
    }
    const std::string_view text =
        bytes.empty() ? std::string_view{}
                      : std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    AnnotationImportOptions options;
    options.apply = apply;
    auto imported = import_annotations_json(project.value(), static_cast<std::int64_t>(parsed_id),
                                            text, options, limits);
    if (!imported) {
      return fail(imported.diagnostic());
    }
    const AnnotationImportReport& report = imported.value();
    if (json) {
      const std::string out = format_annotation_import_report_json(report, database, input_path);
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Image %llu (%s): added=%zu skipped_identical=%zu conflicts=%zu rejected=%zu\n",
                  static_cast<unsigned long long>(parsed_id),
                  report.applied ? "applied" : "dry-run", report.added.size(),
                  report.skipped_identical.size(), report.conflicts.size(), report.rejected.size());
    }
    return kExitOk;
  }

  if (subcommand == "backup") {
    if (positional.size() != 2) {
      return usage_error("project backup needs a database path and a backup path");
    }
    const std::string database(positional[0]);
    const std::string backup(positional[1]);
    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    auto written = project.value().backup(backup, force);
    if (!written) {
      return fail(written.diagnostic());
    }
    auto restore_check = Project::open(backup);
    if (!restore_check) {
      return fail(restore_check.diagnostic());
    }
    auto integrity = restore_check.value().check_integrity();
    if (!integrity) {
      return fail(integrity.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"backup\": " + quote(backup) + ",\n";
      out +=
          "  \"project_schema\": " + std::to_string(restore_check.value().schema_version()) + ",\n";
      out += "  \"integrity\": " + std::string(integrity.value() ? "true" : "false") + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Database:  %s\n", database.c_str());
      std::printf("Backup:    %s\n", backup.c_str());
      std::printf("Schema:    %d\n", restore_check.value().schema_version());
      std::printf("Integrity: %s\n", integrity.value() ? "ok" : "failed");
    }
    return kExitOk;
  }

  if (subcommand == "restore") {
    if (positional.size() != 2) {
      return usage_error("project restore needs a database path and a backup path");
    }
    const std::string database(positional[0]);
    const std::string backup(positional[1]);
    auto written = Project::restore(database, backup);
    if (!written) {
      return fail(written.diagnostic());
    }
    auto restored = Project::open(database);
    if (!restored) {
      return fail(restored.diagnostic());
    }
    auto integrity = restored.value().check_integrity();
    if (!integrity) {
      return fail(integrity.diagnostic());
    }
    auto images = restored.value().images();
    if (!images) {
      return fail(images.diagnostic());
    }
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"backup\": " + quote(backup) + ",\n";
      out += "  \"project_schema\": " + std::to_string(restored.value().schema_version()) + ",\n";
      out += "  \"integrity\": " + std::string(integrity.value() ? "true" : "false") + ",\n";
      out += "  \"images\": " + std::to_string(images.value().size()) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Database:  %s\n", database.c_str());
      std::printf("Restored:  %s\n", backup.c_str());
      std::printf("Schema:    %d\n", restored.value().schema_version());
      std::printf("Integrity: %s\n", integrity.value() ? "ok" : "failed");
      std::printf("Images:    %zu\n", images.value().size());
    }
    return kExitOk;
  }

  if (subcommand == "export-symbols") {
    if (positional.size() != 3) {
      return usage_error("project export-symbols needs a database, an image id and an output path");
    }
    const std::string database(positional[0]);
    std::uint64_t parsed_id = 0;
    if (!parse_u64(positional[1], parsed_id) || parsed_id == 0 ||
        parsed_id > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return usage_error("invalid image id");
    }
    const std::string out_path(positional[2]);
    const bool json_out = json;
    if (out_path.empty()) {
      return usage_error("output path must not be empty");
    }
    const std::filesystem::path out_fs{out_path};
    std::vector<std::string> db_bases;
    db_bases.push_back(database);
    {
      std::error_code res_ec;
      std::filesystem::path resolved =
          std::filesystem::canonical(std::filesystem::path(database), res_ec);
      if (res_ec || resolved.empty()) {
        res_ec.clear();
        resolved = std::filesystem::weakly_canonical(std::filesystem::path(database), res_ec);
      }
      if (!res_ec && !resolved.empty()) {
        const std::string resolved_str = resolved.string();
        if (resolved_str != database) {
          db_bases.push_back(resolved_str);
        }
      }
    }
    for (const std::string& base : db_bases) {
      for (const char* suffix : {"", "-wal", "-shm", "-journal"}) {
        const std::filesystem::path db_cand{base + suffix};
        std::error_code ec;
        const bool both_exist =
            std::filesystem::exists(out_fs, ec) && std::filesystem::exists(db_cand, ec);
        if (both_exist && std::filesystem::equivalent(out_fs, db_cand, ec) && !ec) {
          return usage_error("output path must not overwrite the project database or its sidecars");
        }
        std::error_code wc_ec;
        const auto ca = std::filesystem::weakly_canonical(out_fs, wc_ec);
        const auto cb = std::filesystem::weakly_canonical(db_cand, wc_ec);
        if (!wc_ec && ca == cb) {
          return usage_error("output path must not overwrite the project database or its sidecars");
        }
      }
    }

    auto project = Project::open(database);
    if (!project) {
      return fail(project.diagnostic());
    }
    ProjectImage target_image;
    bool found_image = false;
    std::vector<Annotation> anns;
    auto tx = project.value().read_transaction([&]() -> Result<void> {
      auto images = project.value().images();
      if (!images) {
        return Result<void>(images.diagnostic());
      }
      for (const ProjectImage& img : images.value()) {
        if (img.id == static_cast<std::int64_t>(parsed_id)) {
          target_image = img;
          found_image = true;
          break;
        }
      }
      if (!found_image) {
        return Diagnostic::make(Status::InvalidInput, "project.image_not_found",
                                "no image with that id in the project");
      }
      auto found_anns = project.value().annotations(static_cast<std::int64_t>(parsed_id));
      if (!found_anns) {
        return Result<void>(found_anns.diagnostic());
      }
      anns = std::move(found_anns.value());
      return Result<void>();
    });
    if (!tx) {
      return fail(tx.diagnostic());
    }

    SymbolExportOptions opts;
    opts.producer = std::string("donkey ") + std::string(version());
    opts.architecture =
        parse_architecture(target_image.architecture).value_or(Architecture::Unknown);
    opts.base_address = target_image.image_base;
    if (!base_override.empty()) {
      std::string_view hex_text = base_override;
      if (hex_text.size() > 2 && hex_text[0] == '0' && (hex_text[1] == 'x' || hex_text[1] == 'X')) {
        hex_text.remove_prefix(2);
      }
      std::uint64_t parsed_base = 0;
      const auto res =
          std::from_chars(hex_text.data(), hex_text.data() + hex_text.size(), parsed_base, 16);
      if (hex_text.empty() || res.ec != std::errc{} ||
          res.ptr != hex_text.data() + hex_text.size()) {
        return usage_error("invalid --base hex address");
      }
      opts.base_address = parsed_base;
    }

    std::vector<DebugSymbolInput> symbols;
    for (const Annotation& ann : anns) {
      if (ann.kind == AnnotationKind::Rename && !ann.text.empty()) {
        symbols.push_back(DebugSymbolInput{ann.address, 0, ann.text, "rename"});
      }
    }
    auto matches_recorded_path = [&](const std::filesystem::path& candidate) -> bool {
      std::error_code ec;
      const bool both_exist =
          std::filesystem::exists(out_fs, ec) && std::filesystem::exists(candidate, ec);
      if (both_exist && std::filesystem::equivalent(out_fs, candidate, ec) && !ec) {
        return true;
      }
      std::error_code wc_ec;
      const auto ca = std::filesystem::weakly_canonical(out_fs, wc_ec);
      const auto cb = std::filesystem::weakly_canonical(candidate, wc_ec);
      return !wc_ec && ca == cb;
    };
    if (!target_image.path.empty()) {
      const std::filesystem::path src_fs{target_image.path};
      bool same = matches_recorded_path(src_fs);
      if (!same && src_fs.is_relative()) {
        const std::filesystem::path db_dir = std::filesystem::path(database).parent_path();
        if (!db_dir.empty()) {
          same = matches_recorded_path(db_dir / src_fs);
        }
      }
      if (same) {
        return usage_error("output path must not overwrite the recorded binary");
      }
    }
    if (!target_image.sha256.empty()) {
      std::error_code ex_ec;
      if (std::filesystem::is_regular_file(out_fs, ex_ec) && !ex_ec) {
        std::error_code sz_ec;
        const std::uint64_t existing_size = std::filesystem::file_size(out_fs, sz_ec);
        if (sz_ec || target_image.file_size == 0 || existing_size == target_image.file_size) {
          std::ifstream existing_in(out_fs, std::ios::binary);
          if (!existing_in) {
            return usage_error(
                "cannot read existing output path to verify against recorded binary");
          }
          Sha256 hasher;
          std::array<char, 65536> buf{};
          while (existing_in) {
            existing_in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
            const std::streamsize n = existing_in.gcount();
            if (n > 0) {
              hasher.update(
                  std::as_bytes(std::span<const char>(buf.data(), static_cast<std::size_t>(n))));
            }
          }
          if (!existing_in.eof()) {
            return usage_error(
                "cannot read existing output path to verify against recorded binary");
          }
          if (Sha256::hex(hasher.finish()) == target_image.sha256) {
            return usage_error("output path must not overwrite the recorded binary");
          }
        }
      }
    }
    const bool is_bi_endian =
        opts.architecture == Architecture::Arm || opts.architecture == Architecture::AArch64 ||
        opts.architecture == Architecture::Mips32 || opts.architecture == Architecture::Mips64 ||
        opts.architecture == Architecture::Ppc32 || opts.architecture == Architecture::Ppc64;
    std::optional<Endian> verified_endian;
    if (!target_image.path.empty()) {
      std::filesystem::path src_fs{target_image.path};
      std::error_code ec;
      if (!std::filesystem::is_regular_file(src_fs, ec) && src_fs.is_relative()) {
        const std::filesystem::path db_dir = std::filesystem::path(database).parent_path();
        if (!db_dir.empty()) {
          const std::filesystem::path beside = db_dir / src_fs;
          if (std::filesystem::is_regular_file(beside, ec)) {
            src_fs = beside;
          }
        }
      }
      if (target_image.format != "raw" && std::filesystem::is_regular_file(src_fs, ec)) {
        auto loaded = load_binary(src_fs.string(), LoadOptions{});
        if (loaded && loaded.value().image.format != BinaryFormat::Raw &&
            (target_image.sha256.empty() || loaded.value().image.sha256 == target_image.sha256)) {
          verified_endian = loaded.value().image.endian;
        }
      }
    }
    if (verified_endian.has_value() && *verified_endian == Endian::Big) {
      return fail(Diagnostic::make(Status::Unsupported, "symbol_export.unsupported_endianness",
                                   "big-endian ELF symbol export is not supported yet"));
    }
    if (is_bi_endian && verified_endian != Endian::Little) {
      return fail(Diagnostic::make(
          Status::InvalidInput, "symbol_export.endianness_unknown",
          "cannot verify little-endian target byte order for bi-endian architecture "
          "(recorded binary is missing, unreadable, or modified)"));
    }
    const bool is_elf32 =
        opts.architecture == Architecture::X86 || opts.architecture == Architecture::Arm ||
        opts.architecture == Architecture::Mips32 || opts.architecture == Architecture::Ppc32;
    auto exported =
        is_elf32 ? export_elf32_symbols(symbols, opts) : export_elf64_symbols(symbols, opts);
    if (!exported) {
      return fail(exported.diagnostic());
    }
    std::string raw(reinterpret_cast<const char*>(exported.value().elf_bytes.data()),
                    exported.value().elf_bytes.size());
    std::string write_err;
    if (!write_file_atomic(out_path, raw, write_err)) {
      return fail(Diagnostic::make(Status::InvalidInput, "symbol_export.write_failed", write_err));
    }
    if (json_out) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"database\": " + quote(database) + ",\n";
      out += "  \"image_id\": " + std::to_string(parsed_id) + ",\n";
      out += "  \"out\": " + quote(out_path) + ",\n";
      out += "  \"elf_class\": " + std::to_string(is_elf32 ? 32 : 64) + ",\n";
      out += "  \"exported\": " + std::to_string(exported.value().exported.size()) + ",\n";
      out += "  \"skipped\": " + std::to_string(exported.value().skipped) + ",\n";
      out += "  \"bytes\": " + std::to_string(raw.size()) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
      std::printf("Exported %zu ELF%d symbols to %s (%zu skipped, %zu bytes)\n",
                  exported.value().exported.size(), is_elf32 ? 32 : 64, out_path.c_str(),
                  exported.value().skipped, raw.size());
    }
    return kExitOk;
  }

  return usage_error(
      "unknown project subcommand (expected save, info, link, carry, rename, comment, bookmark, "
      "annotations, export-annotations, export-symbols, import-annotations, "
      "local-name, local-names, local-type, local-types, backup, restore or type)");
}

namespace {

/// One stop observed while running under `debug launch --run`.
struct DebugStopRecord {
  debug::StopInfo info;
  std::uint64_t static_address = 0;
  std::string function;
};

std::string json_stop(const DebugStopRecord& stop) {
  return "{\"reason\": " + quote(debug::stop_reason_name(stop.info.reason)) +
         ", \"address\": " + quote(hex(stop.info.address)) +
         ", \"static_address\": " + quote(hex(stop.static_address)) +
         ", \"function\": " + quote(stop.function) +
         ", \"description\": " + quote(stop.info.description) + "}";
}

/// The `--emulate-at-stop` outcome of `debug launch` (G27-T4): decided once a
/// stop whose static PC is a statement boundary of a lifted function has
/// been emulated (or terminally refused there); until then each stop is
/// tried in order and the last one's addresses are kept for the report.
struct DebugEmulationReport {
  bool decided = false;
  bool refused = false;
  std::string code;
  std::string message;
  std::uint64_t runtime_pc = 0;
  std::uint64_t static_pc = 0;
  std::uint64_t function_address = 0;
  std::string function_name;
  bool partial = false;
  debug::StopEmulationCapture capture;
  std::optional<IrEmulationOutcome> outcome;
  bool ran_in_runtime_space = false;
};

std::string json_emulation(const DebugEmulationReport& report) {
  std::string out = "{\"runtime_pc\": " + quote(hex(report.runtime_pc)) +
                    ", \"static_pc\": " + quote(hex(report.static_pc));
  if (!report.decided) {
    return out +
           ", \"outcome\": \"no_boundary_stop\", \"code\": null, \"message\": "
           "\"no stopped PC was a statement boundary of a lifted function\"}";
  }
  out += ", \"function\": {\"address\": " + quote(hex(report.function_address)) +
         ", \"name\": " + quote(report.function_name) + "}";
  if (report.refused) {
    return out + ", \"outcome\": \"refused\", \"code\": " + quote(report.code) +
           ", \"message\": " + quote(report.message) +
           ", \"return_value\": null, \"steps\": 0, \"registers\": [], \"memory_writes\": [], "
           "\"memory_writes_truncated\": false}";
  }
  const IrEmulationOutcome& outcome = *report.outcome;
  const bool returned = outcome.return_value.has_value();
  out += std::string(", \"lift\": ") + quote(report.partial ? "Partial" : "Complete") +
         ", \"outcome\": " + quote(returned ? "returned" : "stopped") +
         ", \"code\": " + (returned ? std::string("null") : quote(outcome.code)) +
         ", \"message\": " + (returned ? std::string("null") : quote(outcome.message)) +
         ", \"ran_in_runtime_space\": " + (report.ran_in_runtime_space ? "true" : "false") +
         ", \"refused_registers\": [";
  for (std::size_t i = 0; i < report.capture.refused_registers.size(); ++i) {
    out += (i == 0 ? "" : ", ") + quote(report.capture.refused_registers[i]);
  }
  out += "], \"stack_base\": " +
         std::string(report.capture.has_stack ? quote(hex(report.capture.stack_base)) : "null") +
         ", \"stack_size\": " + std::to_string(report.capture.stack_bytes.size()) +
         ", \"extra_memory\": [";
  for (std::size_t i = 0; i < report.capture.extra_memory.size(); ++i) {
    out += i == 0 ? "" : ", ";
    out += "{\"address\": " + quote(hex(report.capture.extra_memory[i].address)) +
           ", \"size\": " + std::to_string(report.capture.extra_memory[i].bytes.size()) + "}";
  }
  out += "]";
  out += ", \"stop\": ";
  if (returned) {
    out += "null";
  } else {
    out += std::string("{\"code\": ") + quote(outcome.code) +
           ", \"message\": " + quote(outcome.message) + ", \"source_address\": " +
           (outcome.source_address != 0 ? quote(hex(outcome.source_address)) : "null") +
           ", \"block\": " + std::to_string(outcome.block) +
           ", \"statement\": " + std::to_string(outcome.statement) + "}";
  }
  out +=
      ", \"return_value\": " + std::string(returned ? quote(hex(*outcome.return_value)) : "null") +
      ", \"steps\": " + std::to_string(outcome.steps) + ", \"registers\": [";
  for (std::size_t i = 0; i < outcome.registers.size(); ++i) {
    out += i == 0 ? "" : ", ";
    out += "{\"name\": " + quote(outcome.registers[i].name) +
           ", \"value\": " + quote(hex(outcome.registers[i].value)) + "}";
  }
  out += "], \"memory_writes\": [";
  for (std::size_t i = 0; i < outcome.memory_writes.size(); ++i) {
    out += i == 0 ? "" : ", ";
    out += "{\"address\": " + quote(hex(outcome.memory_writes[i].address)) +
           ", \"bytes\": " + quote(bytes_hex(outcome.memory_writes[i].bytes)) + "}";
  }
  const auto boolean = [](bool value) { return value ? "true" : "false"; };
  out += std::string("], \"memory_writes_truncated\": ") +
         (outcome.memory_writes_truncated ? "true" : "false") +
         ", \"flags\": {\"cf\": " + boolean(outcome.flags.cf) +
         ", \"zf\": " + boolean(outcome.flags.zf) + ", \"sf\": " + boolean(outcome.flags.sf) +
         ", \"of\": " + boolean(outcome.flags.of) + ", \"pf\": " + boolean(outcome.flags.pf) +
         ", \"nzcv\": " + std::to_string(outcome.flags.nzcv) + "}}";
  return out;
}

/// Resolve a breakpoint spec: a hex/decimal static address or a symbol name.
bool resolve_breakpoint(const BinaryImage* image, std::string_view spec, std::uint64_t& out);

/// A condition with each `*SYMBOL` operand replaced by the symbol's static address, so a condition
/// can name a data symbol the way --break names a function. Other text is left as it is.
Result<std::string> resolve_condition_symbols(const BinaryImage* image, std::string_view text) {
  std::string out;
  std::size_t i = 0;
  while (i < text.size()) {
    if (text[i] != '*') {
      out.push_back(text[i]);
      ++i;
      continue;
    }
    std::size_t start = i + 1;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
      ++start;
    }
    const bool identifier =
        start < text.size() &&
        (std::isalpha(static_cast<unsigned char>(text[start])) != 0 || text[start] == '_');
    if (!identifier) {
      out.push_back('*');
      ++i;
      continue;
    }
    std::size_t end = start;
    while (end < text.size() &&
           (std::isalnum(static_cast<unsigned char>(text[end])) != 0 || text[end] == '_')) {
      ++end;
    }
    const std::string_view name = text.substr(start, end - start);
    std::uint64_t address = 0;
    if (!resolve_breakpoint(image, name, address)) {
      return make_error<std::string>(
          Status::InvalidInput, "debug.unknown_symbol",
          "no symbol named `" + std::string(name) + "` for a condition operand");
    }
    out += "*" + hex(address);
    i = end;
  }
  return out;
}

/// A condition as the adapter takes it: the operand, the operator and the value. A memory operand
/// is written at `memory_address`, the runtime address.
std::string condition_text(const debug::BreakCondition& condition, std::uint64_t memory_address) {
  const std::string operand =
      condition.memory ? "*" + hex(memory_address) : condition.register_name;
  return operand + " " + debug::condition_op_text(condition.op) + " " + hex(condition.value);
}

/// A watch as the command line gives it: TARGET[:LENGTH][:rw]. The target's address is the part
/// before the first colon, its size in bytes is 1, 2, 4 or 8 (default 4), and the access is write
/// (default), or read-or-write with `rw`. Returns the problem, or an empty string when the spec is
/// well formed.
std::string split_watch_spec(std::string_view spec, std::string& target, std::uint64_t& length,
                             debug::WatchKind& kind) {
  const std::string text(spec);
  const auto first = text.find(':');
  target = text.substr(0, first);
  length = 4;
  kind = debug::WatchKind::Write;
  if (first == std::string::npos) {
    return {};
  }
  const std::string rest = text.substr(first + 1);
  const auto second = rest.find(':');
  std::uint64_t parsed = 0;
  if (!parse_u64(rest.substr(0, second), parsed) ||
      (parsed != 1 && parsed != 2 && parsed != 4 && parsed != 8)) {
    return "a watch's length must be 1, 2, 4 or 8 bytes";
  }
  length = parsed;
  if (second != std::string::npos) {
    if (rest.substr(second + 1) != "rw") {
      return "a watch's access must be rw (the default is write)";
    }
    kind = debug::WatchKind::ReadWrite;
  }
  return {};
}

bool resolve_breakpoint(const BinaryImage* image, std::string_view spec, std::uint64_t& out) {
  if (parse_u64(spec, out)) {
    return true;
  }
  if (image == nullptr) {
    return false;
  }
  for (const Symbol& symbol : image->symbols) {
    if (!symbol.imported && symbol.address != 0 &&
        (symbol.name == spec || symbol.name == "_" + std::string(spec))) {
      out = symbol.address;
      return true;
    }
  }
  return false;
}

}  // namespace

namespace {

bool parse_host_port(std::string_view spec, std::string& host, std::uint16_t& port) {
  std::string_view host_part;
  std::string_view port_part;
  if (!spec.empty() && spec.front() == '[') {
    const std::size_t close = spec.find(']');
    if (close == std::string_view::npos || close == 1 || close + 2 >= spec.size() ||
        spec[close + 1] != ':') {
      return false;
    }
    host_part = spec.substr(1, close - 1);
    port_part = spec.substr(close + 2);
  } else {
    const std::size_t colon = spec.rfind(':');
    if (colon == std::string_view::npos || colon == 0 || colon + 1 >= spec.size()) {
      return false;
    }
    host_part = spec.substr(0, colon);
    if (host_part.find(':') != std::string_view::npos) {
      return false;
    }
    port_part = spec.substr(colon + 1);
  }
  if (host_part.empty() || port_part.empty()) {
    return false;
  }
  std::uint64_t parsed = 0;
  for (char ch : port_part) {
    if (ch < '0' || ch > '9') {
      return false;
    }
    parsed = parsed * 10 + static_cast<std::uint64_t>(ch - '0');
    if (parsed > 65535) {
      return false;
    }
  }
  if (parsed == 0) {
    return false;
  }
  host = std::string(host_part);
  port = static_cast<std::uint16_t>(parsed);
  return true;
}

int command_debug_remote(const std::vector<std::string_view>& arguments) {
  constexpr std::uint64_t kMaxTimeoutMs = 60'000;

  std::string endpoint_spec;
  std::string binary_path;
  int timeout_ms = 5000;
  bool json = false;

  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    if (arg == "--json") {
      json = true;
    } else if (arg == "--binary") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--binary needs a path");
      }
      binary_path = std::string(val);
    } else if (arg == "--timeout-ms") {
      std::string_view val;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, val) || !parse_u64(val, parsed) || parsed == 0 ||
          parsed > kMaxTimeoutMs) {
        return usage_error("--timeout-ms must be between 1 and 60000");
      }
      timeout_ms = static_cast<int>(parsed);
    } else if (!arg.empty() && arg.front() == '-') {
      return usage_error("unknown option for debug remote");
    } else if (endpoint_spec.empty()) {
      endpoint_spec = std::string(arg);
    } else {
      return usage_error("debug remote accepts exactly one <host:port>");
    }
  }

  if (endpoint_spec.empty()) {
    return usage_error("debug remote needs a <host:port> endpoint");
  }
  debug::GdbRemoteEndpoint endpoint;
  if (!parse_host_port(endpoint_spec, endpoint.host, endpoint.port)) {
    return usage_error("invalid <host:port> endpoint (expected host:port with port 1..65535)");
  }
  endpoint.timeout_ms = timeout_ms;

  std::optional<BinaryImage> static_image;
  if (!binary_path.empty()) {
    auto loaded = load_binary_file(binary_path);
    if (!loaded) {
      return fail(loaded.diagnostic());
    }
    static_image = std::move(loaded.value());
  }

  auto adapter = debug::create_gdb_remote_adapter(endpoint);
  auto conn = adapter->connect(endpoint);
  if (!conn) {
    return fail(conn.diagnostic());
  }

  const debug::SessionState state = adapter->state();
  auto regs_res = adapter->read_registers();
  auto threads_res = adapter->threads();
  auto frames_res = adapter->call_stack();
  // An unconfirmed release is a failure: the server may still hold the target.
  if (auto detached = adapter->detach(); !detached) {
    return fail(detached.diagnostic());
  }

  const std::string host_port_display =
      endpoint.host.find(':') != std::string::npos
          ? ("[" + endpoint.host + "]:" + std::to_string(endpoint.port))
          : (endpoint.host + ":" + std::to_string(endpoint.port));
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"endpoint\": " + quote(host_port_display) + ",\n";
    out += "  \"state\": " + quote(debug::session_state_name(state)) + ",\n";
    if (static_image.has_value()) {
      out += "  \"binary\": " + quote(binary_path) + ",\n";
    }
    out += "  \"registers\": [";
    if (regs_res) {
      const auto& regs = regs_res.value();
      for (std::size_t i = 0; i < regs.size(); ++i) {
        if (i > 0) {
          out += ", ";
        }
        out += "{\"name\": " + quote(regs[i].name) + ", \"value\": " + quote(hex(regs[i].value)) +
               ", \"size\": " + std::to_string(regs[i].size) + "}";
      }
    }
    out += "],\n  \"threads\": [";
    if (threads_res) {
      const auto& threads = threads_res.value();
      for (std::size_t i = 0; i < threads.size(); ++i) {
        if (i > 0) {
          out += ", ";
        }
        out += "{\"id\": " + std::to_string(threads[i].id) +
               ", \"name\": " + quote(threads[i].name) +
               ", \"current\": " + (threads[i].is_current ? "true" : "false") +
               ", \"stop_reason\": " + quote(debug::stop_reason_name(threads[i].stop_reason)) + "}";
      }
    }
    out += "],\n  \"frames\": [";
    if (frames_res) {
      const auto& frames = frames_res.value();
      for (std::size_t i = 0; i < frames.size(); ++i) {
        if (i > 0) {
          out += ", ";
        }
        out += "{\"index\": " + std::to_string(frames[i].index) +
               ", \"pc\": " + quote(hex(frames[i].instruction_pointer)) +
               ", \"sp\": " + quote(hex(frames[i].stack_pointer)) +
               ", \"function\": " + quote(frames[i].function_name) + "}";
      }
    }
    out += "]\n}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  std::printf("Connected to %s (state: %s)\n", host_port_display.c_str(),
              debug::session_state_name(state));
  if (regs_res) {
    std::printf("Registers: %zu\n", regs_res.value().size());
    for (const auto& r : regs_res.value()) {
      std::printf("  %-8s = %s\n", r.name.c_str(), hex(r.value).c_str());
    }
  } else {
    std::printf("Registers unavailable [%s]: %s\n", regs_res.diagnostic().code.c_str(),
                regs_res.diagnostic().message.c_str());
  }
  if (threads_res) {
    std::printf("Threads: %zu\n", threads_res.value().size());
    for (const auto& t : threads_res.value()) {
      std::printf("  %" PRIu64 " %s%s (%s)\n", t.id, t.name.c_str(), t.is_current ? " *" : "",
                  debug::stop_reason_name(t.stop_reason));
    }
  }
  if (frames_res) {
    std::printf("Frames: %zu\n", frames_res.value().size());
    for (const auto& f : frames_res.value()) {
      std::printf("  #%u %s %s\n", f.index, hex(f.instruction_pointer).c_str(),
                  f.function_name.c_str());
    }
  }
  return kExitOk;
}

}  // namespace

int command_debug(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("debug needs a subcommand: launch, remote");
  }
  const std::string_view subcommand = arguments[0];
  if (subcommand == "remote") {
    return command_debug_remote(
        std::vector<std::string_view>(arguments.begin() + 1, arguments.end()));
  }
  if (subcommand != "launch") {
    return usage_error("unknown debug subcommand; supported: launch, remote");
  }

  bool json = false;
  bool mock = false;
  bool run = false;
  bool emulate_at_stop = false;
  bool emulate_writable_image = false;
  std::size_t emulate_heap_size = 0;
  std::vector<debug::StopMemoryCaptureRequest> emulate_captures;
  std::string binary_path;
  std::vector<std::string> args;
  std::vector<std::string> break_specs;
  std::vector<std::string> watch_specs;
  std::vector<std::pair<std::string, std::string>> conditional_specs;        // location, condition
  std::vector<std::pair<std::string, std::string>> conditional_watch_specs;  // watch, condition

  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    if (arg == "--json") {
      json = true;
    } else if (arg == "--mock") {
      mock = true;
    } else if (arg == "--run") {
      run = true;
    } else if (arg == "--emulate-at-stop") {
      emulate_at_stop = true;
    } else if (arg == "--emulate-writable-image") {
      emulate_writable_image = true;
    } else if (arg == "--emulate-heap-size") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--emulate-heap-size needs a value");
      }
      std::uint64_t parsed = 0;
      if (!parse_u64(value, parsed) || parsed > kMaxEmulateHeap) {
        return usage_error("invalid --emulate-heap-size value (expected 0 to 67108864)");
      }
      emulate_heap_size = static_cast<std::size_t>(parsed);
    } else if (arg == "--emulate-capture") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--emulate-capture needs ADDRESS:SIZE");
      }
      const std::size_t colon = value.find(':');
      std::uint64_t addr = 0;
      std::uint64_t size = 0;
      if (colon == std::string_view::npos || colon == 0 || colon + 1 == value.size() ||
          !parse_u64(value.substr(0, colon), addr) || !parse_u64(value.substr(colon + 1), size) ||
          size == 0 || size > debug::kMaxStopExtraCaptureBytes ||
          size > std::numeric_limits<std::uint64_t>::max() - addr) {
        return usage_error("invalid --emulate-capture value (expected ADDRESS:SIZE within 16 MiB)");
      }
      emulate_captures.push_back(
          debug::StopMemoryCaptureRequest{addr, static_cast<std::size_t>(size)});
    } else if (arg == "--break-if") {
      std::string_view spec;
      std::string_view condition;
      if (!take_value(arguments, i, spec) || !take_value(arguments, i, condition)) {
        return usage_error("--break-if needs a location and a condition");
      }
      conditional_specs.emplace_back(std::string(spec), std::string(condition));
    } else if (arg == "--watch-if") {
      std::string_view spec;
      std::string_view condition;
      if (!take_value(arguments, i, spec) || !take_value(arguments, i, condition)) {
        return usage_error("--watch-if needs a watch and a condition");
      }
      conditional_watch_specs.emplace_back(std::string(spec), std::string(condition));
    } else if (arg == "--arg" || arg == "--break" || arg == "--watch") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error(arg == "--arg"     ? "--arg needs a value"
                           : arg == "--watch" ? "--watch needs a value"
                                              : "--break needs a value");
      }
      if (arg == "--watch") {
        watch_specs.emplace_back(val);
      } else {
        (arg == "--arg" ? args : break_specs).emplace_back(val);
      }
    } else if (!arg.empty() && arg.front() == '-') {
      return usage_error("unknown option for debug launch");
    } else if (binary_path.empty()) {
      binary_path = std::string(arg);
    } else {
      return usage_error("debug launch accepts exactly one binary file");
    }
  }

  if (binary_path.empty()) {
    return usage_error("debug launch needs a binary file path");
  }
  if (!emulate_at_stop &&
      (emulate_writable_image || emulate_heap_size != 0 || !emulate_captures.empty())) {
    return usage_error(
        "--emulate-capture, --emulate-writable-image and --emulate-heap-size require "
        "--emulate-at-stop");
  }

  auto adapter = debug::create_debug_adapter(mock);
  if (!mock && !adapter->capabilities().can_launch) {
    return fail(Diagnostic{Status::Unsupported, "debug.unsupported_platform",
                           "native debugging is not implemented on this host; use --mock for "
                           "the simulation adapter",
                           std::nullopt});
  }
  auto static_image = load_binary_file(binary_path);
  const BinaryImage* image = static_image ? &static_image.value() : nullptr;

  std::vector<std::uint64_t> static_breaks;
  for (const std::string& spec : break_specs) {
    std::uint64_t address = 0;
    if (!resolve_breakpoint(image, spec, address)) {
      return fail(Diagnostic{Status::InvalidInput, "debug.unknown_breakpoint",
                             "no symbol or address '" + spec + "' in " + binary_path,
                             std::nullopt});
    }
    static_breaks.push_back(address);
  }

  // A conditional breakpoint's condition is checked here, before anything runs, so a malformed one
  // or an unknown symbol is refused before the target is started.
  struct PendingCondition {
    std::uint64_t static_address = 0;
    debug::BreakCondition condition;
  };
  std::vector<PendingCondition> pending_conditions;
  for (const auto& [spec, text] : conditional_specs) {
    std::uint64_t address = 0;
    if (!resolve_breakpoint(image, spec, address)) {
      return fail(Diagnostic{Status::InvalidInput, "debug.unknown_breakpoint",
                             "no symbol or address '" + spec + "' in " + binary_path,
                             std::nullopt});
    }
    auto resolved = resolve_condition_symbols(image, text);
    if (!resolved) {
      return fail(resolved.diagnostic());
    }
    auto parsed = debug::parse_break_condition(resolved.value());
    if (!parsed) {
      return fail(parsed.diagnostic());
    }
    pending_conditions.push_back(PendingCondition{address, parsed.value()});
  }
  // A conditional watch is checked here, before the launch, like a conditional breakpoint.
  struct PendingWatchCondition {
    std::uint64_t static_address = 0;
    std::uint64_t length = 4;
    debug::WatchKind kind = debug::WatchKind::Write;
    debug::BreakCondition condition;
  };
  std::vector<PendingWatchCondition> pending_watch_conditions;
  for (const auto& [spec, text] : conditional_watch_specs) {
    std::string target;
    std::uint64_t length = 4;
    auto kind = debug::WatchKind::Write;
    const std::string problem = split_watch_spec(spec, target, length, kind);
    if (!problem.empty()) {
      return usage_error(problem.c_str());
    }
    std::uint64_t address = 0;
    if (!resolve_breakpoint(image, target, address)) {
      return fail(Diagnostic{Status::InvalidInput, "debug.unknown_watch",
                             "no symbol or address '" + target + "' in " + binary_path,
                             std::nullopt});
    }
    auto resolved = resolve_condition_symbols(image, text);
    if (!resolved) {
      return fail(resolved.diagnostic());
    }
    auto parsed = debug::parse_break_condition(resolved.value());
    if (!parsed) {
      return fail(parsed.diagnostic());
    }
    pending_watch_conditions.push_back(
        PendingWatchCondition{address, length, kind, parsed.value()});
  }

  debug::LaunchConfig config;
  config.binary_path = binary_path;
  config.arguments = args;
  config.stop_at_entry = true;
  auto res = adapter->launch(config);
  if (!res) {
    return fail(res.diagnostic());
  }

  const auto& translator = adapter->address_translator();
  auto function_at = [&](std::uint64_t static_address) {
    if (image == nullptr) {
      return std::string();
    }
    const Symbol* symbol = image->symbol_at(static_address);
    return symbol != nullptr ? symbol->name : std::string();
  };
  auto record = [&](const debug::StopInfo& info) {
    DebugStopRecord stop;
    stop.info = info;
    stop.static_address = info.address != 0 ? translator.runtime_to_static(info.address) : 0;
    stop.function = function_at(stop.static_address);
    return stop;
  };

  // `--emulate-at-stop` (G27-T4): at the entry stop and at each recorded
  // breakpoint stop, while the target is still stopped there, the first stop
  // whose static PC is a statement boundary of a lifted function is
  // emulated from that stop's registers and stack. The emulation only reads
  // the target; it never resumes it, and the run loop below then continues
  // exactly as it would without the flag. A stop in no function, or at no
  // statement boundary, is passed over for the next stop.
  DebugEmulationReport emulation;
  std::optional<LoadedBinary> emulate_loaded;
  std::optional<AnalysisResult> emulate_analysis;
  auto emulate_summaries = std::make_shared<CallSummaryCache>();
  auto try_emulate_at_stop = [&](std::uint64_t static_pc, std::uint64_t runtime_pc) {
    if (!emulate_at_stop || emulation.decided) {
      return;
    }
    emulation.runtime_pc = runtime_pc;
    emulation.static_pc = static_pc;
    const auto refuse = [&](const std::string& code, const std::string& message) {
      emulation.decided = true;
      emulation.refused = true;
      emulation.code = code;
      emulation.message = message;
    };
    if (!emulate_loaded.has_value()) {
      auto loaded = load_binary(binary_path);
      if (!loaded) {
        refuse(loaded.diagnostic().code, loaded.diagnostic().message);
        return;
      }
      emulate_loaded = std::move(loaded.value());
    }
    if (!emulate_analysis.has_value()) {
      auto analyzed = analyze(emulate_loaded->image, emulate_loaded->data);
      if (!analyzed) {
        refuse(analyzed.diagnostic().code, analyzed.diagnostic().message);
        return;
      }
      emulate_analysis = std::move(analyzed.value());
    }
    const Function* containing = nullptr;
    for (const Function& candidate : emulate_analysis->functions) {
      if (candidate.address <= static_pc && candidate.address != 0 &&
          (containing == nullptr || candidate.address >= containing->address) &&
          !(candidate.has_extent && static_pc >= candidate.end_address)) {
        containing = &candidate;
      }
    }
    if (containing == nullptr) {
      return;
    }
    LiftOptions lift_options;
    lift_options.call_summaries = emulate_summaries;
    lift_options.file_bytes = emulate_loaded->data;
    auto lifted =
        lift_function(emulate_loaded->image, *emulate_analysis, *containing, lift_options);
    if (!lifted) {
      return;  // no lifted statements to be at a boundary of; try the next stop
    }
    // A stop at the function's entry is a boundary: a folded prologue can leave
    // no statement at the entry address itself (resolve_start starts at the
    // entry block's first statement then).
    bool boundary = static_pc == containing->address;
    for (const IrBlock& block : lifted.value().blocks) {
      for (const IrStatement& statement : block.statements) {
        if (static_pc != 0 && statement.source_address == static_pc) {
          boundary = true;
        }
      }
    }
    if (!boundary) {
      return;
    }
    emulation.function_address = containing->address;
    emulation.function_name = containing->name;
    emulation.partial = lifted.value().partial;
    if (const auto verified = verify_ir(lifted.value()); !verified) {
      refuse("emulation.invalid_ir",
             "the lifted IR does not verify: " + verified.diagnostic().message);
      return;
    }
    EmulateCallees callees(emulate_loaded->image, *emulate_analysis, emulate_summaries,
                           emulate_loaded->data);
    debug::EmulateFromStopOptions options;
    options.convention = emulate_convention(emulate_loaded->image);
    options.callees = callees.get();
    options.writable_image = emulate_writable_image;
    options.heap_size = emulate_heap_size;
    options.extra_memory_captures = emulate_captures;
    auto ran = debug::emulate_from_stop(*adapter, emulate_loaded->image, emulate_loaded->data,
                                        lifted.value(), options);
    emulation.decided = true;
    if (!ran) {
      emulation.refused = true;
      emulation.code = ran.diagnostic().code;
      emulation.message = ran.diagnostic().message;
      return;
    }
    emulation.capture = std::move(ran.value().capture);
    emulation.outcome = std::move(ran.value().outcome);
    emulation.ran_in_runtime_space = ran.value().ran_in_runtime_space;
  };

  auto entry_event = adapter->poll_events();
  const DebugStopRecord entry =
      record(entry_event.has_value() ? entry_event.value() : debug::StopInfo{});
  auto frames = adapter->call_stack();
  auto threads = adapter->threads();
  auto registers = adapter->read_registers();
  try_emulate_at_stop(entry.static_address, entry.info.address);

  for (std::uint64_t address : static_breaks) {
    auto bp = adapter->set_breakpoint(translator.static_to_runtime(address));
    if (!bp) {
      (void)adapter->terminate();
      return fail(bp.diagnostic());
    }
  }
  for (const PendingCondition& pending : pending_conditions) {
    // A memory operand's address is a file address in the condition, and the target sees it at
    // its runtime address.
    const std::uint64_t memory =
        pending.condition.memory ? translator.static_to_runtime(pending.condition.address) : 0;
    auto bp =
        adapter->set_conditional_breakpoint(translator.static_to_runtime(pending.static_address),
                                            condition_text(pending.condition, memory));
    if (!bp) {
      (void)adapter->terminate();
      return fail(bp.diagnostic());
    }
  }
  // A watch is TARGET[:LENGTH][:rw]: the target's address, its size in bytes (default 4), and the
  // access (default write; rw traps on reads and writes too). The debug registers take it only
  // while the target is stopped, which it is here.
  for (const std::string& spec : watch_specs) {
    std::string target;
    std::uint64_t length = 4;
    auto kind = debug::WatchKind::Write;
    const std::string problem = split_watch_spec(spec, target, length, kind);
    if (!problem.empty()) {
      (void)adapter->terminate();
      return usage_error(problem.c_str());
    }
    std::uint64_t address = 0;
    if (!resolve_breakpoint(image, target, address)) {
      (void)adapter->terminate();
      return fail(Diagnostic{Status::InvalidInput, "debug.unknown_watch",
                             "no symbol or address '" + target + "' in " + binary_path,
                             std::nullopt});
    }
    auto watch = adapter->set_watchpoint(translator.static_to_runtime(address),
                                         static_cast<std::uint8_t>(length), kind);
    if (!watch) {
      (void)adapter->terminate();
      return fail(watch.diagnostic());
    }
  }
  // A conditional watch was checked before the launch and is set now that the target is stopped.
  // A memory operand's address is a file address in the condition, and the target sees it at its
  // runtime address.
  for (const PendingWatchCondition& pending : pending_watch_conditions) {
    const std::uint64_t memory =
        pending.condition.memory ? translator.static_to_runtime(pending.condition.address) : 0;
    auto watch =
        adapter->set_conditional_watchpoint(translator.static_to_runtime(pending.static_address),
                                            static_cast<std::uint8_t>(pending.length), pending.kind,
                                            condition_text(pending.condition, memory));
    if (!watch) {
      (void)adapter->terminate();
      return fail(watch.diagnostic());
    }
  }

  // Run to completion, recording each stop. Bounded so a breakpoint in a hot
  // loop cannot make the command run forever.
  constexpr std::size_t kMaxStops = 1000;
  std::vector<DebugStopRecord> stops;
  std::optional<int> exit_code;
  if (run) {
    while (stops.size() < kMaxStops) {
      if (!adapter->resume()) {
        break;
      }
      auto event = adapter->wait_for_event(30000);
      if (!event || event.value().reason == debug::StopReason::None) {
        break;  // timed out: still running
      }
      if (event.value().reason == debug::StopReason::Exited) {
        exit_code = event.value().exit_code;
        break;
      }
      const DebugStopRecord stop_record = record(event.value());
      stops.push_back(stop_record);
      try_emulate_at_stop(stop_record.static_address, stop_record.info.address);
    }
  }
  const std::string final_state = debug::session_state_name(adapter->state());
  if (adapter->state() != debug::SessionState::Exited) {
    (void)adapter->terminate();
  }

  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"adapter\": " + quote(mock ? "mock" : "native") + ",\n";
    out += "  \"state\": " + quote(final_state) + ",\n";
    out += "  \"stop_reason\": " + quote(debug::stop_reason_name(entry.info.reason)) + ",\n";
    out += "  \"entry_address\": " + quote(hex(entry.info.address)) + ",\n";
    out += "  \"entry_static_address\": " + quote(hex(entry.static_address)) + ",\n";
    out += "  \"runtime_base\": " + quote(hex(translator.runtime_base)) + ",\n";
    out += "  \"static_base\": " + quote(hex(translator.static_base)) + ",\n";
    out += "  \"registers\": [";
    if (registers.has_value()) {
      for (std::size_t i = 0; i < registers.value().size(); ++i) {
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"name\": " + quote(registers.value()[i].name) +
               ", \"value\": " + quote(hex(registers.value()[i].value)) + "}";
      }
    }
    out += (registers.has_value() && !registers.value().empty()) ? "\n  ],\n" : "],\n";
    out += "  \"threads\": [";
    if (threads.has_value()) {
      for (std::size_t i = 0; i < threads.value().size(); ++i) {
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"id\": " + std::to_string(threads.value()[i].id) +
               ", \"name\": " + quote(threads.value()[i].name) +
               ", \"current\": " + (threads.value()[i].is_current ? "true" : "false") + "}";
      }
    }
    out += (threads.has_value() && !threads.value().empty()) ? "\n  ],\n" : "],\n";
    out += "  \"frames\": [";
    if (frames.has_value()) {
      for (std::size_t i = 0; i < frames.value().size(); ++i) {
        out += i == 0 ? "\n" : ",\n";
        out += "    {\"index\": " + std::to_string(frames.value()[i].index) +
               ", \"ip\": " + quote(hex(frames.value()[i].instruction_pointer)) +
               ", \"sp\": " + quote(hex(frames.value()[i].stack_pointer)) +
               ", \"function\": " + quote(frames.value()[i].function_name) +
               ", \"static_address\": " + quote(hex(frames.value()[i].static_address)) + "}";
      }
    }
    out += (frames.has_value() && !frames.value().empty()) ? "\n  ],\n" : "],\n";
    out += "  \"stops\": [";
    for (std::size_t i = 0; i < stops.size(); ++i) {
      out += (i == 0 ? "\n    " : ",\n    ") + json_stop(stops[i]);
    }
    out += stops.empty() ? "],\n" : "\n  ],\n";
    out += "  \"emulation\": " + std::string(emulate_at_stop ? json_emulation(emulation) : "null") +
           ",\n";
    out += "  \"exit_code\": " + (exit_code ? std::to_string(*exit_code) : std::string("null")) +
           "\n}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  std::printf("Debugger (%s adapter): stopped at %s %s (static %s%s%s)\n", mock ? "mock" : "native",
              debug::stop_reason_name(entry.info.reason), hex(entry.info.address).c_str(),
              hex(entry.static_address).c_str(), entry.function.empty() ? "" : ", ",
              entry.function.c_str());
  if (registers.has_value()) {
    std::printf("Registers:\n");
    for (const auto& reg : registers.value()) {
      std::printf("  %-8s %s\n", reg.name.c_str(), hex(reg.value).c_str());
    }
  }
  if (frames.has_value()) {
    std::printf("Call stack:\n");
    for (const auto& f : frames.value()) {
      std::printf("  #%u  %s  %s (static %s)\n", f.index, hex(f.instruction_pointer).c_str(),
                  f.function_name.c_str(), hex(f.static_address).c_str());
    }
  }
  for (const auto& stop : stops) {
    std::printf("Stop: %s at %s (static %s) %s\n", debug::stop_reason_name(stop.info.reason),
                hex(stop.info.address).c_str(), hex(stop.static_address).c_str(),
                stop.function.c_str());
  }
  if (emulate_at_stop) {
    if (!emulation.decided) {
      std::printf("Emulation: no stopped PC was a statement boundary\n");
    } else if (emulation.refused) {
      std::printf("Emulation: refused (%s: %s)\n", emulation.code.c_str(),
                  emulation.message.c_str());
    } else if (emulation.outcome.has_value() && emulation.outcome->return_value.has_value()) {
      std::printf("Emulation: returned %s (%zu steps)\n",
                  hex(*emulation.outcome->return_value).c_str(), emulation.outcome->steps);
    } else if (emulation.outcome.has_value()) {
      std::printf("Emulation: stopped (%s: %s, %zu steps)\n", emulation.outcome->code.c_str(),
                  emulation.outcome->message.c_str(), emulation.outcome->steps);
    }
  }
  if (exit_code) {
    std::printf("Exited with code %d\n", *exit_code);
  } else if (run) {
    std::printf("Target did not exit; it was terminated (state was %s)\n", final_state.c_str());
  }
  return kExitOk;
}

static bool parse_hex_bytes(std::string_view text, std::vector<uint8_t>& out) {
  out.clear();
  std::string cleaned;
  for (char c : text) {
    if (std::isxdigit(static_cast<unsigned char>(c))) {
      cleaned.push_back(c);
    } else if (c == ' ' || c == ',' || c == '\t' || c == 'x' || c == 'X') {
      continue;
    } else {
      return false;
    }
  }
  if (cleaned.empty() || cleaned.size() % 2 != 0) return false;
  for (size_t i = 0; i < cleaned.size(); i += 2) {
    unsigned int val = 0;
    if (std::sscanf(cleaned.substr(i, 2).c_str(), "%x", &val) != 1) return false;
    out.push_back(static_cast<uint8_t>(val));
  }
  return true;
}

int command_patch_diff(const std::vector<std::string_view>& arguments) {
  constexpr std::uint64_t kMaxDiffFileBytes = 64ULL * 1024ULL * 1024ULL;
  constexpr std::size_t kMaxDiffLimit = 65'536;

  std::string orig_path;
  std::string patched_path;
  PatchDiffFormat format = PatchDiffFormat::Text;
  std::size_t max_diffs = 4096;

  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    if (arg == "--json") {
      format = PatchDiffFormat::Json;
    } else if (arg == "--format") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--format needs text or json");
      }
      if (val == "text") {
        format = PatchDiffFormat::Text;
      } else if (val == "json") {
        format = PatchDiffFormat::Json;
      } else {
        return usage_error("--format must be text or json");
      }
    } else if (arg == "--max-diffs") {
      std::string_view val;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, val) || !parse_u64(val, parsed) || parsed == 0 ||
          parsed > kMaxDiffLimit) {
        return usage_error("--max-diffs must be between 1 and 65536");
      }
      max_diffs = static_cast<std::size_t>(parsed);
    } else if (arg.starts_with("-")) {
      return usage_error("unknown option for patch diff");
    } else if (orig_path.empty()) {
      orig_path = std::string(arg);
    } else if (patched_path.empty()) {
      patched_path = std::string(arg);
    } else {
      return usage_error("patch diff accepts exactly two files");
    }
  }

  if (orig_path.empty() || patched_path.empty()) {
    return usage_error("patch diff needs <original> and <patched> file paths");
  }

  auto read_bounded = [&](const std::string& path, std::vector<std::byte>& out) -> Result<bool> {
    std::error_code ec;
    const std::uint64_t size = std::filesystem::file_size(path, ec);
    if (ec) {
      return Diagnostic::make(Status::InvalidInput, "patch.diff_open_failed",
                              "failed to inspect file '" + path + "': " + ec.message());
    }
    if (size > kMaxDiffFileBytes) {
      return Diagnostic::make(Status::ResourceLimit, "patch.diff_too_large",
                              "file '" + path + "' exceeds 64 MiB diff limit");
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) {
      return Diagnostic::make(Status::InvalidInput, "patch.diff_open_failed",
                              "failed to open file '" + path + "'");
    }
    out.resize(static_cast<std::size_t>(size));
    if (size > 0) {
      in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(size));
      if (static_cast<std::uint64_t>(in.gcount()) != size) {
        return Diagnostic::make(Status::InvalidInput, "patch.diff_read_failed",
                                "short read from file '" + path + "'");
      }
    }
    return true;
  };

  std::vector<std::byte> orig_bytes;
  auto r1 = read_bounded(orig_path, orig_bytes);
  if (!r1) {
    return fail(r1.diagnostic());
  }
  std::vector<std::byte> patched_bytes;
  auto r2 = read_bounded(patched_path, patched_bytes);
  if (!r2) {
    return fail(r2.diagnostic());
  }
  if (orig_bytes.size() != patched_bytes.size()) {
    return fail(Diagnostic::make(Status::InvalidInput, "patch.diff_size_mismatch",
                                 "file sizes differ (original " +
                                     std::to_string(orig_bytes.size()) + " bytes, patched " +
                                     std::to_string(patched_bytes.size()) + " bytes)"));
  }

  std::vector<PatchDiffEntry> entries;
  const std::size_t n = orig_bytes.size();
  std::size_t pos = 0;
  while (pos < n) {
    if (orig_bytes[pos] == patched_bytes[pos]) {
      ++pos;
      continue;
    }
    if (entries.size() >= max_diffs) {
      return fail(Diagnostic::make(Status::ResourceLimit, "patch.diff_too_many_hunks",
                                   "patch diff exceeded --max-diffs limit"));
    }
    const std::size_t start = pos;
    while (pos < n && orig_bytes[pos] != patched_bytes[pos]) {
      ++pos;
    }
    PatchDiffEntry entry;
    entry.address = static_cast<std::uint64_t>(start);
    entry.file_offset = static_cast<std::uint64_t>(start);
    entry.original_bytes.assign(orig_bytes.begin() + static_cast<std::ptrdiff_t>(start),
                                orig_bytes.begin() + static_cast<std::ptrdiff_t>(pos));
    entry.replacement_bytes.assign(patched_bytes.begin() + static_cast<std::ptrdiff_t>(start),
                                   patched_bytes.begin() + static_cast<std::ptrdiff_t>(pos));
    entries.push_back(std::move(entry));
  }

  const std::string rendered = format_patch_diff(entries, format);
  std::fwrite(rendered.data(), 1, rendered.size(), stdout);
  return kExitOk;
}

int command_patch(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("patch needs a subcommand ('apply' or 'diff')");
  }

  const std::string_view subcommand = arguments[0];
  if (subcommand == "diff") {
    return command_patch_diff(
        std::vector<std::string_view>(arguments.begin() + 1, arguments.end()));
  }
  if (subcommand != "apply") {
    return usage_error("unknown patch subcommand (expected 'apply' or 'diff')");
  }

  std::string source_path;
  std::string dest_path;
  uint64_t offset = 0;
  bool has_offset = false;
  std::vector<uint8_t> original_bytes;
  std::vector<uint8_t> replacement_bytes;
  bool force = false;
  bool json = false;

  for (size_t i = 1; i < arguments.size(); ++i) {
    std::string_view arg = arguments[i];
    if (arg == "--json") {
      json = true;
    } else if (arg == "--force") {
      force = true;
    } else if (arg == "--offset") {
      std::string_view val;
      if (!take_value(arguments, i, val) || !parse_u64(val, offset)) {
        return usage_error("--offset needs a valid address or offset (e.g. 0x1000)");
      }
      has_offset = true;
    } else if (arg == "--output" || arg == "-o") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--output needs a file path");
      }
      dest_path = std::string(val);
    } else if (arg == "--replacement") {
      std::string_view val;
      if (!take_value(arguments, i, val) || !parse_hex_bytes(val, replacement_bytes)) {
        return usage_error("--replacement needs hex bytes (e.g. '90 90' or '9090')");
      }
    } else if (arg == "--original") {
      std::string_view val;
      if (!take_value(arguments, i, val) || !parse_hex_bytes(val, original_bytes)) {
        return usage_error("--original needs hex bytes (e.g. '55' or '554889e5')");
      }
    } else if (arg.starts_with("-")) {
      return usage_error("unknown patch option");
    } else if (source_path.empty()) {
      source_path = std::string(arg);
    } else {
      return usage_error("unexpected positional argument to patch apply");
    }
  }

  if (source_path.empty()) {
    return usage_error("patch apply needs a source binary path");
  }
  if (!has_offset) {
    return usage_error("patch apply needs --offset");
  }
  if (replacement_bytes.empty()) {
    return usage_error("patch apply needs --replacement bytes");
  }
  if (dest_path.empty()) {
    return usage_error("patch apply needs --output <destination>");
  }

  if (original_bytes.empty()) {
    std::ifstream src_file(source_path, std::ios::binary);
    if (src_file) {
      src_file.seekg(static_cast<std::streamoff>(offset));
      original_bytes.resize(replacement_bytes.size());
      src_file.read(reinterpret_cast<char*>(original_bytes.data()),
                    static_cast<std::streamsize>(replacement_bytes.size()));
      if (src_file.gcount() != static_cast<std::streamsize>(replacement_bytes.size())) {
        original_bytes.clear();
      }
    }
  }

  PatchManager manager;
  auto stage_res = manager.stage_patch(offset, original_bytes, replacement_bytes);
  if (!stage_res) {
    return fail(stage_res.diagnostic());
  }

  auto* patch_entry = const_cast<PatchEntry*>(manager.find_patch(stage_res.value()));
  if (patch_entry) {
    patch_entry->applied = true;
  }

  auto export_res = manager.export_patched_binary(source_path, dest_path, force);
  if (!export_res) {
    return fail(export_res.diagnostic());
  }

  const auto& exp = export_res.value();
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"status\": \"ok\",\n";
    out += "  \"source\": " + quote(source_path) + ",\n";
    out += "  \"destination\": " + quote(exp.path) + ",\n";
    out += "  \"offset\": " + quote(hex(offset)) + ",\n";
    out += "  \"bytes_written\": " + std::to_string(exp.bytes_written) + ",\n";
    out += "  \"sha256\": " + quote(exp.sha256) + ",\n";
    out += "  \"signature_invalidated\": " +
           std::string(exp.signature_invalidated ? "true" : "false") + ",\n";
    out += "  \"warnings\": [";
    for (size_t i = 0; i < exp.warnings.size(); ++i) {
      out += (i == 0 ? "" : ", ") + quote(exp.warnings[i]);
    }
    out += "]\n}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  std::printf("Exported patched binary to: %s\n", exp.path.c_str());
  std::printf("  Size:     %llu bytes\n", static_cast<unsigned long long>(exp.bytes_written));
  std::printf("  SHA-256:  %s\n", exp.sha256.c_str());
  if (exp.signature_invalidated) {
    std::printf("  Warning:  Binary code signature or certificate invalidated.\n");
  }
  for (const auto& w : exp.warnings) {
    std::printf("  Note:     %s\n", w.c_str());
  }
  return kExitOk;
}

int command_plugin(const std::vector<std::string_view>& arguments) {
  if (arguments.empty()) {
    return usage_error("plugin needs a subcommand ('info' or 'run')");
  }

  const std::string_view subcommand = arguments[0];
  if (subcommand != "info" && subcommand != "run") {
    return usage_error("unknown plugin subcommand (expected 'info' or 'run')");
  }

  std::string lib_path;
  std::string input_json = "{}";
  bool isolate = false;
  bool json = false;
  std::optional<uint64_t> explicit_caps;

  for (size_t i = 1; i < arguments.size(); ++i) {
    std::string_view arg = arguments[i];
    if (arg == "--json") {
      json = true;
    } else if (arg == "--isolate") {
      isolate = true;
    } else if (arg == "--allow-all-caps") {
      explicit_caps = 0xFFFFFFFFFFFFFFFFULL;
    } else if (arg == "--caps") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--caps needs a value ('all', 'none', 'analysis', or hex integer)");
      }
      if (val == "all") {
        explicit_caps = 0xFFFFFFFFFFFFFFFFULL;
      } else if (val == "none") {
        explicit_caps = 0;
      } else if (val == "analysis") {
        explicit_caps = DONKEY_CAP_ANALYSIS;
      } else {
        uint64_t parsed = 0;
        if (!parse_u64(val, parsed)) {
          return usage_error(("--caps invalid number: " + std::string(val)).c_str());
        }
        explicit_caps = parsed;
      }
    } else if (arg == "--input") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--input needs a JSON string");
      }
      input_json = std::string(val);
    } else if (arg.starts_with("-")) {
      return usage_error("unknown plugin option");
    } else if (lib_path.empty()) {
      lib_path = std::string(arg);
    } else {
      return usage_error("unexpected positional argument to plugin");
    }
  }

  if (lib_path.empty()) {
    return usage_error("plugin needs a shared library path");
  }

  if (subcommand == "info") {
    // Safely inspect manifest in isolated process so hostile constructors never run in host
    // process. Fails closed on platforms lacking process isolation (Windows) to prevent unvetted
    // static init.
    auto manifest_res = PluginHost::inspect_manifest_isolated(lib_path);
    if (!manifest_res) {
      return fail(manifest_res.diagnostic());
    }
    const auto& m = manifest_res.value();
    if (json) {
      std::string out;
      out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
      out += "  \"tool\": \"donkey-cli\",\n";
      out += "  \"tool_version\": " + quote(version()) + ",\n";
      out += "  \"id\": " + quote(m.id) + ",\n";
      out += "  \"name\": " + quote(m.name) + ",\n";
      out += "  \"version\": " + quote(m.version) + ",\n";
      out += "  \"author\": " + quote(m.author) + ",\n";
      out += "  \"description\": " + quote(m.description) + ",\n";
      out += "  \"abi_version\": {\"major\": " + std::to_string(m.abi_version_major) +
             ", \"minor\": " + std::to_string(m.abi_version_minor) + "},\n";
      out += "  \"requested_capabilities\": " + std::to_string(m.requested_capabilities) + "\n";
      out += "}\n";
      std::fwrite(out.data(), 1, out.size(), stdout);
      return kExitOk;
    }

    std::printf("Plugin: %s (%s)\n", m.name.c_str(), m.id.c_str());
    std::printf("  Version:      %s\n", m.version.c_str());
    std::printf("  Author:       %s\n", m.author.c_str());
    std::printf("  Description:  %s\n", m.description.c_str());
    std::printf("  ABI Version:  %u.%u\n", m.abi_version_major, m.abi_version_minor);
    std::printf("  Capabilities: 0x%llx\n",
                static_cast<unsigned long long>(m.requested_capabilities));
    return kExitOk;
  }

  uint64_t granted_caps = explicit_caps.value_or(DONKEY_CAP_ANALYSIS);
  auto exec_res = isolate ? PluginHost::execute_isolated(lib_path, input_json, granted_caps)
                          : [&]() -> Result<PluginExecutionResult> {
    auto manifest_res = PluginHost::inspect_manifest(lib_path);
    if (!manifest_res) {
      return manifest_res.diagnostic();
    }
    return PluginHost::execute_trusted(lib_path, input_json, granted_caps);
  }();

  if (!exec_res) {
    return fail(exec_res.diagnostic());
  }

  const auto& res = exec_res.value();
  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"tool\": \"donkey-cli\",\n";
    out += "  \"tool_version\": " + quote(version()) + ",\n";
    out += "  \"success\": " + std::string(res.success ? "true" : "false") + ",\n";
    out += "  \"crashed\": " + std::string(res.crashed ? "true" : "false") + ",\n";
    out += "  \"timed_out\": " + std::string(res.timed_out ? "true" : "false") + ",\n";
    out += "  \"exit_code\": " + std::to_string(res.exit_code) + ",\n";
    out += "  \"output\": " + quote(res.output_json) + ",\n";
    out += "  \"error_code\": " + quote(res.error_code) + ",\n";
    out += "  \"error_message\": " + quote(res.error_message) + "\n";
    out += "}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return res.success ? kExitOk : kExitFailure;
  }

  if (res.crashed) {
    std::fprintf(stderr, "Plugin crashed with signal %d (%s)\n", res.termination_signal,
                 res.error_message.c_str());
    return kExitFailure;
  }
  if (res.timed_out) {
    std::fprintf(stderr, "Plugin timed out (%s)\n", res.error_message.c_str());
    return kExitFailure;
  }
  if (!res.success) {
    std::fprintf(stderr, "Plugin execution failed [%s]: %s\n", res.error_code.c_str(),
                 res.error_message.c_str());
    return kExitFailure;
  }

  std::printf("%s\n", res.output_json.c_str());
  return kExitOk;
}

namespace {

Result<std::string> read_bounded_text_file(const std::string& path, std::size_t max_bytes,
                                           std::string_view code_prefix) {
  std::error_code ec;
  const std::uint64_t size = std::filesystem::file_size(path, ec);
  if (ec) {
    return Diagnostic::make(Status::InvalidInput, std::string(code_prefix) + ".open_failed",
                            "failed to inspect '" + path + "': " + ec.message());
  }
  if (size > max_bytes) {
    return Diagnostic::make(Status::ResourceLimit, std::string(code_prefix) + ".too_large",
                            "file '" + path + "' exceeds size limit");
  }
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return Diagnostic::make(Status::InvalidInput, std::string(code_prefix) + ".open_failed",
                            "failed to open '" + path + "'");
  }
  std::string out(static_cast<std::size_t>(size), '\0');
  if (size > 0) {
    in.read(out.data(), static_cast<std::streamsize>(size));
    if (static_cast<std::uint64_t>(in.gcount()) != size) {
      return Diagnostic::make(Status::InvalidInput, std::string(code_prefix) + ".read_failed",
                              "short read from '" + path + "'");
    }
  }
  return out;
}

void print_u64_hex_array(std::string& out, const std::vector<std::uint64_t>& vals) {
  out += "[";
  for (std::size_t i = 0; i < vals.size(); ++i) {
    if (i > 0) {
      out += ", ";
    }
    out += quote(hex(vals[i]));
  }
  out += "]";
}

const Section* find_debug_line_section(const BinaryImage& image, std::string_view elf_name,
                                       std::string_view macho_name) {
  for (const Section& section : image.sections) {
    if (section.name == elf_name || section.name == macho_name) {
      return &section;
    }
    const std::size_t comma = section.name.find(',');
    if (comma != std::string::npos &&
        std::string_view(section.name).substr(comma + 1) == macho_name) {
      return &section;
    }
  }
  return nullptr;
}

Result<std::span<const std::byte>> slice_debug_section(const Section& section,
                                                       std::span<const std::byte> data,
                                                       std::string_view label) {
  if (section.compressed) {
    return Diagnostic::make(Status::Unsupported, "dwarf_line.compressed_section",
                            "compressed " + std::string(label) + " section is not supported");
  }
  if (!section.has_file_data || section.file_offset > data.size() ||
      section.file_size > data.size() - section.file_offset) {
    return Diagnostic::make(Status::InvalidInput, "dwarf_line.section_bounds",
                            std::string(label) + " section lies outside file bounds");
  }
  return data.subspan(static_cast<std::size_t>(section.file_offset),
                      static_cast<std::size_t>(section.file_size));
}

void print_line_entry_json(const DwarfLineEntry& entry) {
  std::printf("{\"address\":%s,\"line\":%" PRId64 ",\"column\":%" PRIu64
              ",\"directory\":%s,\"file\":%s,\"is_stmt\":%s,\"end_sequence\":%s}",
              quote(hex(entry.address)).c_str(), entry.line, entry.column,
              quote(entry.directory).c_str(), quote(entry.file_name).c_str(),
              entry.is_stmt ? "true" : "false", entry.end_sequence ? "true" : "false");
}

}  // namespace

int command_lines(const std::vector<std::string_view>& arguments) {
  std::string path;
  std::string debug_file;
  std::optional<std::uint64_t> query_address;
  bool json = false;
  std::size_t max_items = 1000;
  LoadOptions load_options;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view argument = arguments[i];
    const char* flag_error = nullptr;
    if (argument == "--json") {
      json = true;
    } else if (argument == "--address") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed)) {
        return usage_error("--address needs a valid integer or hex address");
      }
      query_address = parsed;
    } else if (argument == "--max-items") {
      std::string_view value;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, value) || !parse_u64(value, parsed) || parsed == 0) {
        return usage_error("--max-items needs a positive value");
      }
      max_items = static_cast<std::size_t>(parsed);
    } else if (argument == "--debug-file") {
      std::string_view value;
      if (!take_value(arguments, i, value)) {
        return usage_error("--debug-file needs a path");
      }
      debug_file = std::string(value);
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!argument.empty() && argument.front() == '-') {
      return usage_error("unknown option for lines");
    } else if (path.empty()) {
      path = std::string(argument);
    } else {
      return usage_error("lines accepts exactly one file");
    }
  }
  if (path.empty()) {
    return usage_error("lines needs a file path");
  }
  LoadedBinary loaded;
  if (!load(path, loaded, load_options)) {
    return kExitFailure;
  }

  const BinaryImage* target_image = &loaded.image;
  std::span<const std::byte> target_data = loaded.data;
  std::optional<LoadedBinary> separate;
  std::string separate_path;
  if (!debug_file.empty()) {
    auto checked = check_separate_debug_file(loaded.image, loaded.data, debug_file);
    if (!checked) {
      return fail(checked.diagnostic());
    }
    auto opened = donkey::load_binary(checked.value());
    if (!opened) {
      return fail(opened.diagnostic());
    }
    separate_path = checked.value();
    separate = std::move(opened.value());
    target_image = &separate->image;
    target_data = separate->data;
  } else if (find_debug_line_section(*target_image, ".debug_line", "__debug_line") == nullptr) {
    if (auto found = find_separate_debug_file(loaded.image, loaded.data, path)) {
      if (auto opened = donkey::load_binary(found.value())) {
        separate_path = found.value();
        separate = std::move(opened.value());
        target_image = &separate->image;
        target_data = separate->data;
      }
    }
  }

  const Section* line_section =
      find_debug_line_section(*target_image, ".debug_line", "__debug_line");
  if (line_section == nullptr) {
    return fail(Diagnostic::make(Status::Unsupported, "dwarf_line.not_present",
                                 "no .debug_line section present"));
  }
  auto line_bytes = slice_debug_section(*line_section, target_data, ".debug_line");
  if (!line_bytes) {
    return fail(line_bytes.diagnostic());
  }
  std::span<const std::byte> line_str_bytes;
  if (const Section* line_str_section =
          find_debug_line_section(*target_image, ".debug_line_str", "__debug_line_str")) {
    auto sliced = slice_debug_section(*line_str_section, target_data, ".debug_line_str");
    if (!sliced) {
      return fail(sliced.diagnostic());
    }
    line_str_bytes = sliced.value();
  }

  std::span<const std::byte> str_bytes;
  if (const Section* str_section =
          find_debug_line_section(*target_image, ".debug_str", "__debug_str")) {
    auto sliced = slice_debug_section(*str_section, target_data, ".debug_str");
    if (!sliced) {
      return fail(sliced.diagnostic());
    }
    str_bytes = sliced.value();
  }

  auto tables = parse_dwarf_line_tables(line_bytes.value(), line_str_bytes, {}, str_bytes);
  if (!tables) {
    return fail(tables.diagnostic());
  }

  if (query_address.has_value()) {
    const DwarfLineEntry* match = find_dwarf_line(tables.value(), *query_address);
    if (match == nullptr) {
      if (json) {
        std::printf("{\"address\":%s,\"found\":false}\n", quote(hex(*query_address)).c_str());
      } else {
        std::fprintf(stderr, "no source line covers %s\n", hex(*query_address).c_str());
      }
      return kExitFailure;
    }
    if (json) {
      std::printf("{\"address\":%s,\"found\":true,\"entry\":", quote(hex(*query_address)).c_str());
      print_line_entry_json(*match);
      std::printf("}\n");
    } else {
      const std::string full =
          match->directory.empty() ? match->file_name : (match->directory + "/" + match->file_name);
      std::printf("%s -> %s:%" PRId64 ":%" PRIu64 "\n", hex(*query_address).c_str(), full.c_str(),
                  match->line, match->column);
    }
    return kExitOk;
  }

  std::size_t total = 0;
  for (const DwarfLineTable& table : tables.value()) {
    total += table.entries.size();
  }
  const std::size_t emit_limit = std::min(total, max_items);
  const bool truncated = total > max_items;

  if (json) {
    std::printf("{\"tables\":%zu,\"total_entries\":%zu,\"truncated\":%s", tables.value().size(),
                total, truncated ? "true" : "false");
    if (!separate_path.empty()) {
      std::printf(",\"separate_debug_file\":%s", quote(separate_path).c_str());
    }
    std::printf(",\"entries\":[");
    std::size_t emitted = 0;
    for (const DwarfLineTable& table : tables.value()) {
      for (const DwarfLineEntry& entry : table.entries) {
        if (emitted >= emit_limit) {
          break;
        }
        if (emitted > 0) {
          std::printf(",");
        }
        print_line_entry_json(entry);
        ++emitted;
      }
      if (emitted >= emit_limit) {
        break;
      }
    }
    std::printf("]}\n");
  } else {
    if (!separate_path.empty()) {
      std::printf("separate debug file: %s\n", separate_path.c_str());
    }
    std::printf("%zu line tables, %zu entries%s\n", tables.value().size(), total,
                truncated ? " (truncated)" : "");
    std::size_t emitted = 0;
    for (const DwarfLineTable& table : tables.value()) {
      for (const DwarfLineEntry& entry : table.entries) {
        if (emitted >= emit_limit) {
          break;
        }
        const std::string full =
            entry.directory.empty() ? entry.file_name : (entry.directory + "/" + entry.file_name);
        std::printf("  %s  %s:%" PRId64 ":%" PRIu64 "%s\n", hex(entry.address).c_str(),
                    full.c_str(), entry.line, entry.column, entry.end_sequence ? " [end]" : "");
        ++emitted;
      }
      if (emitted >= emit_limit) {
        break;
      }
    }
  }
  return kExitOk;
}

int command_coverage(const std::vector<std::string_view>& arguments) {
  std::string binary_path;
  std::string trace_path;
  std::string diff_path;
  std::string image_name;
  std::size_t max_instructions = 1'000'000;
  bool json = false;
  LoadOptions load_options;

  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string_view arg = arguments[i];
    const char* flag_error = nullptr;
    if (arg == "--json") {
      json = true;
    } else if (arg == "--diff") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--diff needs a trace file path");
      }
      diff_path = std::string(val);
    } else if (arg == "--image-name") {
      std::string_view val;
      if (!take_value(arguments, i, val)) {
        return usage_error("--image-name needs a value");
      }
      image_name = std::string(val);
    } else if (arg == "--max-instructions") {
      std::string_view val;
      std::uint64_t parsed = 0;
      if (!take_value(arguments, i, val) || !parse_u64(val, parsed) || parsed == 0) {
        return usage_error("--max-instructions needs a positive value");
      }
      max_instructions = static_cast<std::size_t>(parsed);
    } else if (try_parse_load_flag(arguments, i, load_options, flag_error)) {
      if (flag_error != nullptr) {
        return report_flag_error(flag_error);
      }
    } else if (!arg.empty() && arg.front() == '-') {
      return usage_error("unknown option for coverage");
    } else if (binary_path.empty()) {
      binary_path = std::string(arg);
    } else if (trace_path.empty()) {
      trace_path = std::string(arg);
    } else {
      return usage_error("coverage accepts <binary> <trace.drcov>");
    }
  }

  if (binary_path.empty() || trace_path.empty()) {
    return usage_error("coverage needs <binary> and <trace.drcov>");
  }

  const DrcovLimits limits;
  auto bytes1 = read_bounded_text_file(trace_path, limits.max_bytes, "drcov");
  if (!bytes1) {
    return fail(bytes1.diagnostic());
  }
  auto trace1 = parse_drcov(bytes1.value(), limits);
  if (!trace1) {
    return fail(trace1.diagnostic());
  }

  std::optional<DrcovTrace> trace2;
  if (!diff_path.empty()) {
    auto bytes2 = read_bounded_text_file(diff_path, limits.max_bytes, "drcov");
    if (!bytes2) {
      return fail(bytes2.diagnostic());
    }
    auto parsed2 = parse_drcov(bytes2.value(), limits);
    if (!parsed2) {
      return fail(parsed2.diagnostic());
    }
    trace2 = std::move(parsed2.value());
  }

  LoadedBinary loaded;
  if (!load(binary_path, loaded, load_options)) {
    return kExitFailure;
  }
  AnalysisOptions options = analysis_options();
  options.max_instructions = max_instructions;
  auto analysis = analyze(loaded.image, loaded.data, options);
  if (!analysis) {
    return fail(analysis.diagnostic());
  }

  CoverageMatchOptions match_opts;
  match_opts.image_name = image_name;
  const ImageCoverage cov1 =
      map_drcov_to_analysis(trace1.value(), loaded.image, analysis.value(), match_opts);
  std::optional<CoverageDiff> diff;
  bool diff_matched = false;
  std::string diff_matched_by;
  if (trace2.has_value()) {
    const ImageCoverage cov2 =
        map_drcov_to_analysis(*trace2, loaded.image, analysis.value(), match_opts);
    diff_matched = cov2.matched;
    diff_matched_by = cov2.matched_by;
    diff = diff_coverage(cov1, cov2);
  }

  if (json) {
    std::string out;
    out += "{\n  \"schema_version\": " + std::to_string(kJsonSchemaVersion) + ",\n";
    out += "  \"matched\": " + std::string(cov1.matched ? "true" : "false") + ",\n";
    out += "  \"matched_by\": " + quote(cov1.matched_by) + ",\n";
    out += "  \"rebased_from\": " + quote(hex(cov1.rebased_from)) + ",\n";
    out += "  \"rebased_to\": " + quote(hex(cov1.rebased_to)) + ",\n";
    out += "  \"hit_blocks\": " + std::to_string(cov1.hit_blocks) + ",\n";
    out += "  \"total_blocks\": " + std::to_string(cov1.total_blocks) + ",\n";
    out += "  \"hit_instructions\": " + std::to_string(cov1.hit_instructions) + ",\n";
    out += "  \"total_instructions\": " + std::to_string(cov1.total_instructions) + ",\n";
    const bool is_partial = loaded.image.partial || analysis.value().partial;
    out += "  \"partial\": " + std::string(is_partial ? "true" : "false") + ",\n";
    if (is_partial) {
      out += "  \"diagnostics\": [";
      bool first_diag = true;
      for (const Diagnostic& diag : analysis.value().diagnostics) {
        if (diag.code == "analysis.instruction_limit" || diag.status == Status::Partial) {
          if (!first_diag) {
            out += ", ";
          }
          first_diag = false;
          out += "{\"code\": " + quote(diag.code) + ", \"message\": " + quote(diag.message) + "}";
        }
      }
      out += "],\n";
    }
    out += "  \"unmatched_modules\": [";
    for (std::size_t i = 0; i < cov1.unmatched_modules.size(); ++i) {
      if (i > 0) {
        out += ", ";
      }
      out += quote(cov1.unmatched_modules[i].path);
    }
    out += "],\n  \"functions\": [";
    for (std::size_t i = 0; i < cov1.functions.size(); ++i) {
      const auto& fn = cov1.functions[i];
      if (i > 0) {
        out += ", ";
      }
      out += "{\"address\": " + quote(hex(fn.address)) + ", \"name\": " + quote(fn.name) +
             ", \"hit_blocks\": " + std::to_string(fn.hit_blocks) +
             ", \"total_blocks\": " + std::to_string(fn.total_blocks) +
             ", \"hit_instructions\": " + std::to_string(fn.hit_instructions) +
             ", \"total_instructions\": " + std::to_string(fn.total_instructions) + "}";
    }
    out += "]";
    if (diff.has_value()) {
      out += ",\n  \"diff\": {\n";
      out += "    \"matched\": " + std::string(diff_matched ? "true" : "false") + ",\n";
      out += "    \"matched_by\": " + quote(diff_matched_by) + ",\n";
      out += "    \"blocks_only_in_a\": ";
      print_u64_hex_array(out, diff->blocks_only_in_a);
      out += ",\n    \"blocks_only_in_b\": ";
      print_u64_hex_array(out, diff->blocks_only_in_b);
      out += ",\n    \"blocks_in_both\": ";
      print_u64_hex_array(out, diff->blocks_in_both);
      out += ",\n    \"changed_functions\": [";
      for (std::size_t i = 0; i < diff->changed_functions.size(); ++i) {
        const auto& cf = diff->changed_functions[i];
        if (i > 0) {
          out += ", ";
        }
        out += "{\"address\": " + quote(hex(cf.address)) + ", \"name\": " + quote(cf.name) +
               ", \"hit_blocks_a\": " + std::to_string(cf.hit_blocks_a) +
               ", \"hit_blocks_b\": " + std::to_string(cf.hit_blocks_b) +
               ", \"hit_instructions_a\": " + std::to_string(cf.hit_instructions_a) +
               ", \"hit_instructions_b\": " + std::to_string(cf.hit_instructions_b) + "}";
      }
      out += "]\n  }";
    }
    out += "\n}\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    return kExitOk;
  }

  std::printf("Matched: %s (%s)\n", cov1.matched ? "yes" : "no", cov1.matched_by.c_str());
  std::printf("Rebased: %s -> %s\n", hex(cov1.rebased_from).c_str(), hex(cov1.rebased_to).c_str());
  std::printf("Blocks: %zu / %zu, Instructions: %zu / %zu\n", cov1.hit_blocks, cov1.total_blocks,
              cov1.hit_instructions, cov1.total_instructions);
  if (loaded.image.partial || analysis.value().partial) {
    std::printf("Partial: yes (analysis or image metadata is incomplete)\n");
  }
  if (!cov1.unmatched_modules.empty()) {
    std::printf("Unmatched modules: %zu\n", cov1.unmatched_modules.size());
  }
  if (diff.has_value()) {
    std::printf("Diff matched: %s (%s)\n", diff_matched ? "yes" : "no", diff_matched_by.c_str());
    std::printf("Diff: only_a=%zu only_b=%zu both=%zu changed_functions=%zu\n",
                diff->blocks_only_in_a.size(), diff->blocks_only_in_b.size(),
                diff->blocks_in_both.size(), diff->changed_functions.size());
  }
  return kExitOk;
}

}  // namespace donkey::cli
