#include "donkey/plugin/extensions.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace donkey {
namespace {

constexpr std::uint64_t kKnownCapabilities =
    DONKEY_CAP_READ_BINARY | DONKEY_CAP_PROJECT_READ | DONKEY_CAP_PROJECT_WRITE |
    DONKEY_CAP_ANALYSIS | DONKEY_CAP_PATCHING | DONKEY_CAP_SUBPROCESS | DONKEY_CAP_NETWORK;

constexpr std::size_t kMaxFieldLength = 128;

bool is_valid_id(std::string_view value) {
  if (value.empty() || value.size() > kMaxFieldLength) {
    return false;
  }
  const char first = value.front();
  const bool first_ok =
      (first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') || first == '_';
  if (!first_ok) {
    return false;
  }
  for (char ch : value) {
    const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '_' || ch == '.' || ch == '-';
    if (!ok) {
      return false;
    }
  }
  return true;
}

bool has_control_chars(std::string_view value) {
  for (char ch : value) {
    const auto b = static_cast<unsigned char>(ch);
    if (b < 0x20U || b == 0x7FU) {
      return true;
    }
  }
  return false;
}

bool is_valid_kind(ExtensionKind kind) {
  return kind == ExtensionKind::Loader || kind == ExtensionKind::Analyzer ||
         kind == ExtensionKind::Exporter || kind == ExtensionKind::UiAction;
}

}  // namespace

const char* extension_kind_name(ExtensionKind kind) noexcept {
  switch (kind) {
    case ExtensionKind::Loader:
      return "loader";
    case ExtensionKind::Analyzer:
      return "analyzer";
    case ExtensionKind::Exporter:
      return "exporter";
    case ExtensionKind::UiAction:
      return "ui_action";
  }
  return "unknown";
}

Result<bool> ExtensionRegistry::register_extension(ExtensionDescriptor desc,
                                                   std::uint64_t granted_capabilities) {
  if (!is_valid_kind(desc.kind)) {
    return Diagnostic::make(Status::InvalidInput, "extensions.invalid_kind",
                            "unknown extension kind");
  }
  if (!is_valid_id(desc.id)) {
    return Diagnostic::make(Status::InvalidInput, "extensions.invalid_id",
                            "extension id is invalid");
  }
  if (!is_valid_id(desc.plugin_id)) {
    return Diagnostic::make(Status::InvalidInput, "extensions.invalid_plugin_id",
                            "extension plugin_id is invalid");
  }
  if (desc.display_name.empty() || desc.display_name.size() > kMaxFieldLength ||
      has_control_chars(desc.display_name)) {
    return Diagnostic::make(Status::InvalidInput, "extensions.invalid_display_name",
                            "extension display_name must be 1..128 printable bytes");
  }
  if (desc.format_or_menu_path.size() > kMaxFieldLength ||
      has_control_chars(desc.format_or_menu_path)) {
    return Diagnostic::make(Status::InvalidInput, "extensions.invalid_metadata",
                            "extension format_or_menu_path must be <= 128 printable bytes");
  }
  if ((desc.required_capabilities & ~kKnownCapabilities) != 0) {
    return Diagnostic::make(Status::InvalidInput, "extensions.unknown_capability",
                            "extension requests unknown capability bit");
  }
  if ((desc.required_capabilities & ~granted_capabilities) != 0) {
    return Diagnostic::make(Status::PermissionDenied, "extensions.capability_denied",
                            "plugin lacks capabilities required by extension '" + desc.id + "'");
  }
  if (extensions_.find(desc.id) != extensions_.end()) {
    return Diagnostic::make(Status::InvalidInput, "extensions.duplicate_id",
                            "extension id '" + desc.id + "' is already registered");
  }
  if (extensions_.size() >= kMaxExtensions) {
    return Diagnostic::make(Status::ResourceLimit, "extensions.limit_exceeded",
                            "extension registry exceeds maximum capacity");
  }
  std::string key = desc.id;
  extensions_.emplace(std::move(key), std::move(desc));
  return true;
}

bool ExtensionRegistry::unregister_extension(std::string_view id) {
  const auto it = extensions_.find(id);
  if (it == extensions_.end()) {
    return false;
  }
  extensions_.erase(it);
  return true;
}

std::size_t ExtensionRegistry::unregister_plugin(std::string_view plugin_id) {
  std::size_t removed = 0;
  for (auto it = extensions_.begin(); it != extensions_.end();) {
    if (it->second.plugin_id == plugin_id) {
      it = extensions_.erase(it);
      ++removed;
    } else {
      ++it;
    }
  }
  return removed;
}

const ExtensionDescriptor* ExtensionRegistry::find(std::string_view id) const {
  const auto it = extensions_.find(id);
  return it == extensions_.end() ? nullptr : &it->second;
}

std::vector<ExtensionDescriptor> ExtensionRegistry::list(std::optional<ExtensionKind> kind) const {
  std::vector<ExtensionDescriptor> out;
  out.reserve(extensions_.size());
  for (const auto& [_, desc] : extensions_) {
    if (!kind.has_value() || desc.kind == *kind) {
      out.push_back(desc);
    }
  }
  std::sort(out.begin(), out.end(), [](const ExtensionDescriptor& a, const ExtensionDescriptor& b) {
    if (a.priority != b.priority) {
      return a.priority > b.priority;
    }
    return a.id < b.id;
  });
  return out;
}

}  // namespace donkey
