#include "donkey/binary/symserver.h"

#include <cstdio>
#include <string>
#include <string_view>

namespace donkey {
namespace {

bool is_safe_pdb_name(std::string_view name) {
  if (name.empty() || name.size() > 255 || name == "." || name == "..") {
    return false;
  }
  for (char ch : name) {
    const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-';
    if (!ok) {
      return false;
    }
  }
  return true;
}

Result<std::string> normalize_server_base_url(std::string_view url) {
  std::string_view rest;
  if (url.starts_with("https://")) {
    rest = url.substr(8);
  } else if (url.starts_with("http://")) {
    rest = url.substr(7);
  } else {
    return Diagnostic::make(Status::InvalidInput, "symserver.invalid_server_url",
                            "symbol server URL must start with http:// or https://");
  }
  if (rest.empty() || rest.front() == '/' || rest.front() == '?' || rest.front() == '#') {
    return Diagnostic::make(Status::InvalidInput, "symserver.invalid_server_url",
                            "symbol server URL is missing host");
  }
  for (char ch : url) {
    const auto b = static_cast<unsigned char>(ch);
    if (b <= 0x20U || b == 0x7FU || ch == '?' || ch == '#') {
      return Diagnostic::make(Status::InvalidInput, "symserver.invalid_server_url",
                              "symbol server URL contains forbidden characters");
    }
  }
  // The authority is `[userinfo@]host[:port]`; an http URL needs a host.
  std::string_view host = rest.substr(0, rest.find('/'));
  if (const std::size_t at = host.rfind('@'); at != std::string_view::npos) {
    host.remove_prefix(at + 1U);
  }
  const bool empty_host = host.starts_with('[')
                              ? host.find(']') == std::string_view::npos || host.find(']') < 2U
                              : host.substr(0, host.find(':')).empty();
  if (empty_host) {
    return Diagnostic::make(Status::InvalidInput, "symserver.invalid_server_url",
                            "symbol server URL is missing host");
  }
  std::string out(url);
  while (out.size() > 8 && out.back() == '/') {
    out.pop_back();
  }
  return out;
}

}  // namespace

Result<std::string> format_symsrv_signature(const PdbCodeViewId& id) {
  const auto& g = id.guid;
  const std::uint32_t d1 =
      static_cast<std::uint32_t>(g[0]) | (static_cast<std::uint32_t>(g[1]) << 8U) |
      (static_cast<std::uint32_t>(g[2]) << 16U) | (static_cast<std::uint32_t>(g[3]) << 24U);
  const std::uint16_t d2 = static_cast<std::uint16_t>(static_cast<std::uint16_t>(g[4]) |
                                                      (static_cast<std::uint16_t>(g[5]) << 8U));
  const std::uint16_t d3 = static_cast<std::uint16_t>(static_cast<std::uint16_t>(g[6]) |
                                                      (static_cast<std::uint16_t>(g[7]) << 8U));
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%08X%04X%04X%02X%02X%02X%02X%02X%02X%02X%02X%X", d1, d2, d3,
                g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15], id.age);
  return std::string(buf);
}

Result<std::string> build_symsrv_relative_path(const PdbCodeViewId& id) {
  if (!is_safe_pdb_name(id.pdb_name)) {
    return Diagnostic::make(Status::InvalidInput, "symserver.invalid_filename",
                            "PDB filename is empty, too long, or contains unsafe characters");
  }
  auto sig = format_symsrv_signature(id);
  if (!sig) {
    return sig.diagnostic();
  }
  return id.pdb_name + "/" + sig.value() + "/" + id.pdb_name;
}

Result<std::string> build_symsrv_url(std::string_view server_base_url, const PdbCodeViewId& id) {
  auto base = normalize_server_base_url(server_base_url);
  if (!base) {
    return base.diagnostic();
  }
  auto rel = build_symsrv_relative_path(id);
  if (!rel) {
    return rel.diagnostic();
  }
  return base.value() + "/" + rel.value();
}

Result<std::string> build_debuginfod_url(std::string_view server_base_url,
                                         std::span<const std::byte> build_id,
                                         DebuginfodArtifact artifact) {
  auto base = normalize_server_base_url(server_base_url);
  if (!base) {
    return base.diagnostic();
  }
  if (build_id.empty() || build_id.size() > 64) {
    return Diagnostic::make(Status::InvalidInput, "symserver.invalid_build_id",
                            "ELF build-id length must be between 1 and 64 bytes");
  }
  std::string hex;
  hex.reserve(build_id.size() * 2U);
  for (std::byte b : build_id) {
    char pair[3];
    std::snprintf(pair, sizeof(pair), "%02x", static_cast<unsigned int>(b));
    hex += pair;
  }
  const char* suffix = artifact == DebuginfodArtifact::Executable ? "executable" : "debuginfo";
  return base.value() + "/buildid/" + hex + "/" + suffix;
}

}  // namespace donkey
