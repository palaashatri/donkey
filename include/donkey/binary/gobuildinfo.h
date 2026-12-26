#pragma once

// The Go build information blob (`.go.buildinfo` on ELF, the `__go_buildinfo`
// section on Mach-O), G25-T1 step 5. The layout is the one Go's
// `debug/buildinfo` package reads: a 14-byte magic (`\xff Go buildinf:`), a
// pointer-size byte and a flags byte (bit 0: big-endian, bit 1: inline), then
// a 32-byte header. Since Go 1.18 the bit-1 (inline) form follows: the toolchain
// version and the module information as two uvarint-prefixed strings. Before
// 1.18 the header instead holds two pointers to Go string headers (pointer and
// length) for the same two strings; the image reader resolves those pointers
// through file-backed sections only. The module string is framed by 16-byte
// sentinels (stripped exactly as Go strips them) around lines of the form
// `path\t...`, `mod\t<path>\t<version>[\t<sum>]`, `dep\t<path>\t<version>[\t<sum>]`,
// `=>\t<path>\t<version>[\t<sum>]` (attached to the preceding `mod` or `dep`),
// and `build\t<key>=<value>` (keys and values may be Go-quoted). The blob is read
// only from its named section, at offset 0; the file is never searched for the
// magic. Reads bytes only; nothing runs.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

struct GoBuildSetting {
  std::string key;
  std::string value;
};

/// A replacement target attached by a `=>` line to the preceding `mod` or `dep`.
struct GoModuleReplacement {
  std::string path;
  std::string version;
  std::string sum;
};

/// A `dep` module entry from Go build information, with optional `=>` replacement.
struct GoModule {
  std::string path;
  std::string version;
  std::string sum;
  std::optional<GoModuleReplacement> replace;
};

/// The parsed Go build information. `present` is false when the image carries
/// no build-info section (every non-Go image and every PE image, which has no
/// named section for the blob); the strings are then empty and the read is not
/// an error. `path` is the package path of the main package, and the
/// `main_module_*` fields are the module that contains it.
struct GoBuildInfo {
  bool present = false;
  std::string go_version;
  std::string path;
  std::string main_module_path;
  std::string main_module_version;
  std::string main_module_sum;
  std::optional<GoModuleReplacement> main_module_replace;
  std::vector<GoModule> dependencies;
  std::vector<GoBuildSetting> settings;
};

inline constexpr std::size_t kGoBuildInfoHeaderSize = 32;
inline constexpr std::size_t kGoBuildInfoMaxVersionLength = 1024;
inline constexpr std::size_t kGoBuildInfoMaxModinfoLength = std::size_t{1} << 22;
inline constexpr std::size_t kGoBuildInfoMaxSettings = 4096;
inline constexpr std::size_t kGoBuildInfoMaxDeps = 4096;

/// Reads the inline (Go 1.18+) form from one build-info section. `pointer_size`
/// is the image's (4 or 8) and must equal the header's; `endian` is the image's
/// byte order and must equal the header flags' endian bit. The pre-1.18
/// pointer form is refused here (`gobuildinfo.pointer_mode`,
/// `Status::Unsupported`): a section alone cannot resolve its pointers — use
/// `read_gobuildinfo_of_image` for that form.
///
/// Refused with a stable code:
/// - `gobuildinfo.bad_magic` (`Status::Unsupported`): the magic is not
///   `\xff Go buildinf:` at offset 0.
/// - `gobuildinfo.unknown_flags` (`Status::Unsupported`): a flags bit outside
///   the endian and inline bits.
/// - `gobuildinfo.bad_header`: a pointer size other than the image's, an endian
///   bit that disagrees with the image, an over-cap or empty version string, or
///   a varint that overflows 64 bits.
/// - `gobuildinfo.truncated`: the header, a varint or a string runs past the
///   section.
/// - `gobuildinfo.bad_modinfo`: a `mod` or `build` line of the module string
///   does not parse, or a field carries a control byte.
[[nodiscard]] Result<GoBuildInfo> read_gobuildinfo(std::span<const std::byte> section,
                                                   unsigned pointer_size, Endian endian);

/// Reads the build-info section of an image (`.go.buildinfo` on ELF,
/// `__go_buildinfo` on Mach-O, matched by section component in whatever segment
/// the linker placed it). An image without the section — every PE image, which
/// has no named section for the blob — yields an empty result (`present` false),
/// not an error, and the file is never magic-scanned. Both the inline form and
/// the pre-1.18 pointer form are read; pointer-form string headers and strings
/// are resolved only inside file-backed sections (`gobuildinfo.bad_pointer`
/// when one lies outside them). A section outside the file is refused
/// (`gobuildinfo.outside_file`).
[[nodiscard]] Result<GoBuildInfo> read_gobuildinfo_of_image(const BinaryImage& image,
                                                            std::span<const std::byte> file);

}  // namespace donkey
