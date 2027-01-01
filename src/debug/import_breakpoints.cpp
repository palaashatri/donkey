#include "donkey/debug/import_breakpoints.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <tuple>
#include <utility>

namespace donkey::debug {
namespace {

std::string_view trim_ascii(std::string_view s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front())) != 0) {
    s.remove_prefix(1);
  }
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())) != 0) {
    s.remove_suffix(1);
  }
  return s;
}

std::string to_lower(std::string_view s) {
  std::string out(s);
  for (char& c : out) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

std::string_view basename(std::string_view path) {
  const std::size_t pos = path.find_last_of("/\\");
  return pos == std::string_view::npos ? path : path.substr(pos + 1);
}

std::string_view strip_stub_suffix(std::string_view name) {
  if (name.size() >= 4 && name.substr(name.size() - 4) == "@plt") {
    return name.substr(0, name.size() - 4);
  }
  if (name.size() >= 4 && name.substr(name.size() - 4) == "@got") {
    return name.substr(0, name.size() - 4);
  }
  return name;
}

bool library_matches(const BinaryImage& image, std::string_view wanted, std::string_view actual) {
  if (wanted.empty()) {
    return true;
  }
  if (actual.empty()) {
    return false;
  }
  if (image.format == BinaryFormat::Pe) {
    auto norm = [](std::string_view s) {
      std::string lower = to_lower(basename(s));
      if (lower.size() > 4 && lower.substr(lower.size() - 4) == ".dll") {
        lower.resize(lower.size() - 4);
      }
      return lower;
    };
    return norm(wanted) == norm(actual);
  }
  return actual == wanted || basename(actual) == wanted;
}

std::string lookup_import_library(const BinaryImage& image, std::uint64_t slot_addr,
                                  std::string_view import_name) {
  if (slot_addr != 0) {
    for (const Symbol& sym : image.symbols) {
      if (sym.imported && sym.address == slot_addr && !sym.module.empty()) {
        return sym.module;
      }
    }
  }
  for (const Symbol& sym : image.symbols) {
    if (sym.imported && sym.name == import_name && !sym.module.empty()) {
      return sym.module;
    }
  }
  return {};
}

std::vector<ImportBreakpointMatch> collect_all_imports(const BinaryImage& image,
                                                       const AnalysisResult& analysis) {
  std::vector<ImportBreakpointMatch> matches;
  std::set<std::pair<bool, std::uint64_t>> seen;
  std::set<std::uint64_t> covered_slots;
  std::set<std::string> covered_exec_names;

  auto add_match = [&](ImportBreakpointMatch match) {
    if (match.address == 0 || !seen.emplace(match.executable, match.address).second) {
      return;
    }
    if (match.executable) {
      covered_exec_names.insert(match.import_name);
    }
    matches.push_back(std::move(match));
  };

  for (const Function& fn : analysis.functions) {
    if (!fn.import_name.empty() && image.is_executable_address(fn.address)) {
      ImportBreakpointMatch m;
      m.address = fn.address;
      m.import_name = fn.import_name;
      m.display_name = fn.name.empty() ? fn.import_name : fn.name;
      m.library = lookup_import_library(image, fn.import_slot, fn.import_name);
      m.executable = true;
      if (fn.import_slot != 0) {
        covered_slots.insert(fn.import_slot);
      }
      add_match(std::move(m));
    }
  }

  for (const Function& fn : analysis.functions) {
    if (!fn.thunk || fn.thunk_target == 0 || !fn.import_name.empty() ||
        !image.is_executable_address(fn.address)) {
      continue;
    }
    for (const Function& target : analysis.functions) {
      if (target.address == fn.thunk_target && !target.import_name.empty() &&
          image.is_executable_address(target.address)) {
        if (covered_exec_names.count(target.import_name) == 0) {
          ImportBreakpointMatch m;
          m.address = fn.address;
          m.import_name = target.import_name;
          m.display_name = fn.name.empty() ? target.import_name : fn.name;
          m.library = lookup_import_library(image, target.import_slot, target.import_name);
          m.executable = true;
          add_match(std::move(m));
        }
        break;
      }
    }
  }

  for (const Symbol& sym : image.symbols) {
    if (!sym.imported || sym.address == 0 || sym.name.empty()) {
      continue;
    }
    if (covered_slots.count(sym.address) != 0) {
      continue;
    }
    ImportBreakpointMatch m;
    m.address = sym.address;
    m.import_name = sym.name;
    m.display_name = sym.module.empty() ? sym.name : (sym.module + "!" + sym.name);
    m.library = sym.module;
    // A PE import symbol, and any address the analysis knows as an import slot,
    // is a pointer cell. Execute permission does not make it code: a trap there
    // would overwrite the pointer.
    m.executable = image.format != BinaryFormat::Pe &&
                   analysis.import_slots.count(sym.address) == 0 &&
                   image.is_executable_address(sym.address);
    add_match(std::move(m));
  }

  for (const auto& [slot_addr, slot_name] : analysis.import_slots) {
    if (slot_addr == 0 || slot_name.empty() || covered_slots.count(slot_addr) != 0) {
      continue;
    }
    ImportBreakpointMatch m;
    m.address = slot_addr;
    m.import_name = slot_name;
    m.library = lookup_import_library(image, slot_addr, slot_name);
    m.display_name = m.library.empty() ? slot_name : (m.library + "!" + slot_name);
    m.executable = false;  // a slot holds a pointer, never an instruction
    add_match(std::move(m));
  }

  std::sort(matches.begin(), matches.end(),
            [](const ImportBreakpointMatch& a, const ImportBreakpointMatch& b) {
              return std::make_tuple(!a.executable, a.address, a.import_name) <
                     std::make_tuple(!b.executable, b.address, b.import_name);
            });
  return matches;
}

}  // namespace

std::vector<ImportBreakpointMatch> list_breakable_imports(const BinaryImage& image,
                                                          const AnalysisResult& analysis) {
  std::vector<ImportBreakpointMatch> out;
  for (ImportBreakpointMatch& match : collect_all_imports(image, analysis)) {
    if (match.executable) {
      out.push_back(std::move(match));
    }
  }
  return out;
}

Result<std::vector<ImportBreakpointMatch>> resolve_import_breakpoints(
    const BinaryImage& image, const AnalysisResult& analysis, std::string_view query) {
  const std::string_view trimmed = trim_ascii(query);
  if (trimmed.empty()) {
    return Diagnostic::make(Status::InvalidInput, "debug.invalid_import",
                            "Import query must not be empty");
  }

  std::string_view lib_filter;
  std::string_view sym_query = trimmed;
  if (const std::size_t bang = trimmed.find('!'); bang != std::string_view::npos) {
    lib_filter = trim_ascii(trimmed.substr(0, bang));
    sym_query = trim_ascii(trimmed.substr(bang + 1));
    if (sym_query.empty()) {
      return Diagnostic::make(Status::InvalidInput, "debug.invalid_import",
                              "Import symbol after '!' must not be empty");
    }
  }
  sym_query = strip_stub_suffix(sym_query);
  if (sym_query.empty()) {
    return Diagnostic::make(Status::InvalidInput, "debug.invalid_import",
                            "Import symbol must not be empty");
  }

  std::vector<ImportBreakpointMatch> matched;
  for (ImportBreakpointMatch& candidate : collect_all_imports(image, analysis)) {
    if (candidate.import_name != sym_query) {
      continue;
    }
    if (!library_matches(image, lib_filter, candidate.library)) {
      continue;
    }
    matched.push_back(std::move(candidate));
  }

  if (matched.empty()) {
    return Diagnostic::make(Status::InvalidInput, "debug.import_not_found",
                            "No import matching '" + std::string(trimmed) + "' was found");
  }
  return matched;
}

Result<std::vector<std::uint64_t>> resolve_executable_import_addresses(
    const BinaryImage& image, const AnalysisResult& analysis, std::string_view query) {
  auto resolved = resolve_import_breakpoints(image, analysis, query);
  if (!resolved) {
    return resolved.diagnostic();
  }
  std::vector<std::uint64_t> addresses;
  for (const ImportBreakpointMatch& match : resolved.value()) {
    if (match.executable) {
      addresses.push_back(match.address);
    }
  }
  std::sort(addresses.begin(), addresses.end());
  addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
  if (addresses.empty()) {
    return Diagnostic::make(
        Status::Unsupported, "debug.import_not_executable",
        "Import '" + std::string(trim_ascii(query)) +
            "' only exists as a non-executable IAT/GOT slot and cannot take a software breakpoint "
            "directly");
  }
  return addresses;
}

}  // namespace donkey::debug
