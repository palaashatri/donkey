#pragma once

// Firmware loading (G30-T3): a raw image placed by a user-supplied memory map,
// with an optional Cortex-M vector table and optional CMSIS-SVD names.
//
// The map grammar is one directive per line (`#` comments and blank lines are
// ignored; numbers are decimal or `0x` hex; every error is `InvalidInput` or
// `ResourceLimit` under `fwmap.` naming its 1-based line):
//
//   arch arm
//   bits 32
//   endian little
//   region <name> <address> <size> <perms>   # perms: rwx positions, e.g. r-x
//   file <file-offset> <address> <size>      # a slice of the firmware file
//   vector-table <address>                   # optional, at most one
//   entry <address>                          # optional, at most one
//
// The loader builds one segment+section per file slice (permissions and name
// from its region) plus a zero-file-size segment per region with no slice, so
// RAM the file does not cover is still known (e.g. for the stack check). The
// format stays `Raw` with format_detail "firmware (user memory map)". Entry
// is the `entry` directive, else the vector-table reset handler, else the
// lowest file-slice address. `parse_raw`'s single-segment behaviour is
// unchanged when no map is set.
//
// Vector-table validation is opt-in only: it runs when the map declares
// `vector-table`, never guessed on arbitrary raw bytes. Word 0 is the initial
// stack pointer, word 1 the reset handler, words 2-15 the system exceptions,
// word 16+n IRQ n (ARMv7-M/ARMv8-M architecture references, in own words).
// Strict checks (failure is `fw.bad_vector_table`, naming the word): the first
// 16 words lie inside one file-backed slice; word 0 is nonzero, 8-byte aligned
// and inside a writable region (the region end itself is accepted, as the
// top-of-stack pointer of a down-growing stack); word 1 is odd (Thumb bit)
// and, bit 0 cleared, inside an executable file-backed slice. Later odd words
// pointing into an executable slice become handler symbols (bit cleared,
// `handler_<index>` until an SVD interrupt names the slot); even, zero and
// out-of-range words are unused slots, not errors. Honest limit: Thumb
// decoding/lifting is G13 and is not done, so a firmware image is loadable,
// validated and entry-correct here — its code does not thereby decompile.
//
// SVD names (see svd.h) are labels only: register names become Object symbols
// at base+offset with the peripheral in `Symbol::module`, and interrupt names
// label the handler symbols above. They never change an image's completeness
// claim and `format_detail` records that the names came from the
// user-supplied SVD file.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/svd.h"
#include "donkey/core/result.h"

namespace donkey {

// Defined in image.h (which includes this header for the map types carried
// by LoadOptions; the fixed underlying type makes this forward declaration
// well-formed and gives the member below a known size). Include image.h for
// the enumerators.
enum class Architecture : std::uint8_t;
struct BinaryImage;

struct FirmwareRegion {
  std::string name;
  std::uint64_t address = 0;
  std::uint64_t size = 0;
  bool readable = false;
  bool writable = false;
  bool executable = false;
  std::uint32_t line = 0;  ///< 1-based line in the map text, for diagnostics
};

struct FirmwareFileSlice {
  std::uint64_t file_offset = 0;
  std::uint64_t address = 0;
  std::uint64_t size = 0;
  std::uint32_t line = 0;
  /// Index into `MemoryMap::regions` of the one region holding the slice.
  /// Resolved by `parse_memory_map`; `parse_firmware` re-resolves it so a
  /// hand-built map cannot smuggle a wrong assignment past validation.
  std::size_t region_index = static_cast<std::size_t>(-1);
};

struct MemoryMapOptions {
  std::size_t max_lines = 4096;
  std::size_t max_regions = 256;
  std::size_t max_file_slices = 1024;
  std::size_t max_name_bytes = 128;
  /// Sum of the region sizes (not their address span: flash and RAM are far
  /// apart). No allocation is sized from the map alone beyond this.
  std::uint64_t max_mapped_bytes = 256ULL << 20;
};

struct MemoryMap {
  Architecture architecture = Architecture{0};  ///< Unknown (see image.h)
  bool has_architecture = false;
  unsigned bits = 0;
  bool has_bits = false;
  Endian endian = Endian::Little;
  bool has_endian = false;
  std::vector<FirmwareRegion> regions;
  std::vector<FirmwareFileSlice> file_slices;  ///< in map order
  std::optional<std::uint64_t> vector_table;
  std::optional<std::uint64_t> entry;
};

/// One validated handler slot of a Cortex-M vector table.
struct CortexMHandler {
  std::uint32_t index = 0;    ///< vector word index (reset is word 1)
  std::uint64_t address = 0;  ///< the stored word with the Thumb bit cleared
  std::uint32_t raw = 0;      ///< the stored word as read
};

struct CortexMVectorTable {
  std::uint64_t address = 0;
  std::uint32_t initial_stack_pointer = 0;
  std::uint64_t reset_handler = 0;  ///< word 1 with the Thumb bit cleared
  /// Words 2.. onward (at most the words of the containing slice, capped at
  /// 1024 words) that are odd and point into an executable file-backed slice,
  /// in word order. Several slots may share one handler address; the loader
  /// deduplicates those when it creates symbols.
  std::vector<CortexMHandler> handlers;
};

/// Parses and internally validates a memory map: at most the capped counts,
/// unique sanitised names, no wrapping or zero ranges, non-overlapping
/// regions, each slice inside exactly one region, no overlapping slices
/// (neither in address space nor in the file), singleton directives at most
/// once, unknown directives refused. Whether the slices lie inside a concrete
/// firmware file is checked by `parse_firmware`, not here.
[[nodiscard]] Result<MemoryMap> parse_memory_map(std::string_view text,
                                                 const MemoryMapOptions& options = {});
[[nodiscard]] Result<MemoryMap> parse_memory_map(std::span<const std::byte> text,
                                                 const MemoryMapOptions& options = {});

/// Validates the vector table `map` declares over `data` and reads its words.
/// Refuses (rather than guesses an entry) with `fw.bad_vector_table` naming
/// the offending word on any strict-check failure. Also refuses with
/// `fwmap.` codes when the map itself, or a slice's place in `data`, is bad.
[[nodiscard]] Result<CortexMVectorTable> read_cortex_m_vector_table(std::span<const std::byte> data,
                                                                    const MemoryMap& map);

/// Builds a firmware `BinaryImage` from `data` placed by `map`, re-validating
/// the map and every slice against the file span (a slice past the end of the
/// file is `fwmap.slice_past_end_of_file`). When `svd` is given its names are
/// applied as labels (see `apply_svd_names`). The caller assigns/handles
/// hashing exactly as `parse_binary` does for other formats when it goes
/// through that entry point; this function fills path, size and SHA-256 too.
[[nodiscard]] Result<BinaryImage> parse_firmware(std::span<const std::byte> data, std::string path,
                                                 const MemoryMap& map,
                                                 const SvdIndex* svd = nullptr);

/// Attaches SVD names to `image` as labels only (see the file comment):
/// register Object symbols (deduplicated) and interrupt-named handler symbols
/// for the `handler_<index>` symbols a firmware load created. Appends the
/// user-supplied-SVD provenance to `format_detail` once. Never sets
/// `image.partial`.
void apply_svd_names(BinaryImage& image, const SvdIndex& svd);

}  // namespace donkey
