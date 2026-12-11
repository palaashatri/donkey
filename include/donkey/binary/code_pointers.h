#pragma once

// Code addresses stored in data (G24-T2): pointer-sized values in allocated,
// non-executable sections that name an executable address, and the relocations
// that place one there. A function-pointer table, a vtable, `.init_array` and a
// `.got` slot are all this shape. Relocations are read where the format gives
// them: ELF `.rela.dyn`/`.rel.dyn` (RELATIVE, IRELATIVE and absolute/`GLOB_DAT`
// entries) and PE base relocations in `.reloc` (DIR64 and HIGHLOW). Mach-O
// chained fixups are not read; its data is scanned as raw words only. Reads
// bytes only; nothing is run.

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "donkey/binary/image.h"

namespace donkey {

/// Pointer candidates one scan collects before it stops.
inline constexpr std::size_t kCodePointerMaxEntries = std::size_t{1} << 16;

/// Where a code address stored in data came from, in increasing strength.
enum class CodePointerSource : std::uint8_t {
  /// A pointer-sized word of a data section, with no relocation naming it: a
  /// pointer table in a linked image, or any coincidence.
  Word = 0,
  /// A relocation of a data section names the address (the linker wrote it):
  /// the strongest evidence.
  Relocation,
};

const char* code_pointer_source_name(CodePointerSource source) noexcept;

/// One executable address found in a non-executable section.
struct CodePointer {
  /// The executable address the data names.
  std::uint64_t address = 0;
  /// The address of the pointer or of the relocated place that holds it.
  std::uint64_t place = 0;
  CodePointerSource source = CodePointerSource::Word;
};

struct CodePointerScan {
  /// In scan order: relocations first (in section and entry order), then raw
  /// words (in section and address order). A later entry may repeat an earlier
  /// address, from another place or with another source.
  std::vector<CodePointer> pointers;
  /// A named limit stopped the scan (a relocation table's entries or the
  /// pointer list): the list is a prefix, and addresses it does not hold may be
  /// missing.
  bool capped = false;
  /// A relocation table or a section it covers could not be read in full.
  bool unreadable = false;
};

/// Bounded scan of every allocated, non-executable, file-backed section:
///
/// - relocations that name an executable address (ELF `.rela.dyn`/`.rel.dyn`,
///   PE `.reloc` base relocations), the strongest evidence;
/// - pointer-sized words at pointer-aligned offsets from a section start that
///   hold an executable address (any format).
///
/// A section at address 0 is not scanned as data: in these formats it is a
/// non-allocated section (symbols, debug data, comments), never loaded data.
/// Values are not checked against instruction boundaries or function extents;
/// the analysis decides what is code. `max_entries` bounds the list.
[[nodiscard]] CodePointerScan read_code_pointers(const BinaryImage& image,
                                                 std::span<const std::byte> file,
                                                 std::size_t max_entries = kCodePointerMaxEntries);

}  // namespace donkey
