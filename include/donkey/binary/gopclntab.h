#pragma once

// The Go PC-to-line table (`.gopclntab` on ELF, the `__gopclntab` section on Mach-O), G25-T1.
// The layouts are those of Go's `runtime/symtab.go` pcHeader at the releases that introduced
// each magic: 1.2 (0xfffffffb), 1.16 (0xfffffffa), 1.18 (0xfffffff0) and 1.20 (0xfffffff1).
// Only offsets inside the section are followed: the functab names each function and the next
// entry's PC bounds it, and each `_func` record names its function through the funcname table.
// The `moduledata` struct is not parsed, and a PE image (which has no such section) yields an
// empty result; the table is never searched for by magic scan. Reads bytes only; nothing runs.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

enum class GoPcLnTabVersion : std::uint8_t {
  Unknown = 0,
  Go12,
  Go116,
  Go118,
  Go120,
};

const char* go_pclntab_version_name(GoPcLnTabVersion version) noexcept;

/// One function the table names: its code range and, when a valid name was read, its name.
/// The name is empty when the name bytes were present but not printable ASCII within the
/// length cap; the start is kept either way.
struct GoFunction {
  std::uint64_t start = 0;
  std::uint64_t size = 0;
  std::string name;
};

struct GoPcLnTabReadResult {
  GoPcLnTabVersion version = GoPcLnTabVersion::Unknown;
  /// Every function with a non-empty, strictly increasing range, in table order.
  std::vector<GoFunction> functions;
  /// Entries skipped (a bad `_func` offset, a name offset outside the funcname table, a name
  /// with no NUL inside the section, an empty or decreasing range) or kept without a name
  /// (name bytes not printable ASCII, empty, or over the length cap).
  std::size_t malformed = 0;
  /// Kept for the read-result shape the plan specifies. A table that runs past its section
  /// refuses the whole read instead (see `read_gopclntab`), so this is false on a result.
  bool truncated = false;
};

/// The function cap of one table, the other readers' cap. A header naming more refuses the
/// whole read before anything is sized from it.
inline constexpr std::size_t kGoPcLnTabMaxFunctions = std::size_t{1} << 20;
/// The longest function name kept. A longer name loses the name, not the function.
inline constexpr std::size_t kGoPcLnTabMaxNameLength = 4096;

/// Reads the functions of one `.gopclntab` section. `pointer_size` is the image's (4 or 8)
/// and must equal the header's; `endian` is the image's byte order. Every read is checked
/// against `section` with checked arithmetic, and no offset leaves the section.
///
/// Refused with a stable code, seeding nothing:
/// - `gopclntab.unknown_version` (`Status::Unsupported`): a magic outside the four layouts.
/// - `gopclntab.bad_header`: nonzero pad bytes, a quantum other than 1, 2 or 4, a pointer
///   size other than the image's, or a function count over `max_functions`.
/// - `gopclntab.truncated`: the header, a table offset, or the functab runs past the section.
///
/// A fault in one entry skips or unnamed-keeps that entry and counts it in `malformed`.
[[nodiscard]] Result<GoPcLnTabReadResult> read_gopclntab(
    std::span<const std::byte> section, unsigned pointer_size, Endian endian,
    std::size_t max_functions = kGoPcLnTabMaxFunctions);

/// Reads the `.gopclntab` (ELF) or `__gopclntab` (Mach-O, in whatever segment the linker
/// placed it) section of an image. An
/// image without the section — every PE image, which has no named section for the table —
/// yields an empty result, not an error. A section outside the file is refused
/// (`gopclntab.outside_file`).
[[nodiscard]] Result<GoPcLnTabReadResult> read_gopclntab_of_image(
    const BinaryImage& image, std::span<const std::byte> file,
    std::size_t max_functions = kGoPcLnTabMaxFunctions);

}  // namespace donkey
