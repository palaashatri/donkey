#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"
#include "donkey/plugin/plugin_abi.h"

namespace donkey {

/// Extension point categories supported by the headless plugin registry (#269 slice 1).
enum class ExtensionKind : std::uint8_t {
  Loader = 0,
  Analyzer = 1,
  Exporter = 2,
  UiAction = 3,
};

/// Stable name for an extension kind: "loader", "analyzer", "exporter", or "ui_action".
[[nodiscard]] const char* extension_kind_name(ExtensionKind kind) noexcept;

/// Declarative metadata for one plugin-supplied extension point.
struct ExtensionDescriptor {
  /// Unique identifier (`[A-Za-z_][A-Za-z0-9._-]{0,127}`).
  std::string id;
  /// Owning plugin identifier (`[A-Za-z_][A-Za-z0-9._-]{0,127}`).
  std::string plugin_id;
  /// Human-readable label (1..128 bytes, no ASCII control characters).
  std::string display_name;
  ExtensionKind kind = ExtensionKind::Analyzer;
  /// Higher priority executes or renders first; ties break by `id` ascending.
  std::int32_t priority = 0;
  /// Bitmask of `DONKEY_CAP_*` permissions required by this extension.
  std::uint64_t required_capabilities = DONKEY_CAP_NONE;
  /// Optional format tag (loader/exporter) or menu path (UI action), <= 128 bytes.
  std::string format_or_menu_path;
};

/// Capability-gated, bounded registry of declarative plugin extensions.
/// Keeps headless ownership clear without linking any UI or executing untrusted code.
class ExtensionRegistry {
 public:
  static constexpr std::size_t kMaxExtensions = 1024;

  /// Validates and registers `desc`, refusing unknown capability bits, missing grants,
  /// duplicate IDs, invalid names, or registry overflow.
  [[nodiscard]] Result<bool> register_extension(ExtensionDescriptor desc,
                                                std::uint64_t granted_capabilities);

  /// Removes a single extension by ID. Returns true if an entry was removed.
  bool unregister_extension(std::string_view id);

  /// Removes all extensions owned by `plugin_id`. Returns the count removed.
  std::size_t unregister_plugin(std::string_view plugin_id);

  /// Returns a pointer to the registered extension with `id`, or nullptr.
  [[nodiscard]] const ExtensionDescriptor* find(std::string_view id) const;

  /// Lists registered extensions (optionally filtered by `kind`), sorted by
  /// `(priority desc, id asc)`.
  [[nodiscard]] std::vector<ExtensionDescriptor> list(
      std::optional<ExtensionKind> kind = std::nullopt) const;

  [[nodiscard]] std::size_t size() const noexcept { return extensions_.size(); }

 private:
  std::map<std::string, ExtensionDescriptor, std::less<>> extensions_;
};

}  // namespace donkey
