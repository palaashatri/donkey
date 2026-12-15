#pragma once

#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/binary/byte_buffer.h"
#include "donkey/binary/byte_reader.h"
#include "donkey/binary/firmware.h"
#include "donkey/binary/svd.h"
#include "donkey/core/cancellation.h"
#include "donkey/core/ids.h"
#include "donkey/core/result.h"
#include "donkey/core/status.h"

namespace donkey {

enum class BinaryFormat : std::uint8_t { Unknown = 0, Raw, Elf, Pe, MachO };
enum class Architecture : std::uint8_t {
  Unknown = 0,
  X86,
  X86_64,
  Arm,
  AArch64,
  RiscV64,
  Mips32,
  Ppc32,
  Mips64,
  Ppc64
};

/// The ARM instruction set state (G13). ARM code is A32 by default; Thumb code is
/// 16- or 32-bit and is decoded with Capstone's Thumb mode.
enum class ArmMode : std::uint8_t { Arm = 0, Thumb };

/// A half-open address range of ARM code in the Thumb state, from an ELF mapping
/// symbol (`$t`), a Thumb function symbol or the entry point's low bit. Every
/// address outside these ranges is A32.
struct ThumbRange {
  std::uint64_t address = 0;
  std::uint64_t size = 0;

  /// The end of the range, clamped to the top of the address space.
  [[nodiscard]] std::uint64_t end() const noexcept {
    return address > std::numeric_limits<std::uint64_t>::max() - size
               ? std::numeric_limits<std::uint64_t>::max()
               : address + size;
  }
};

enum class SymbolKind : std::uint8_t {
  Unknown = 0,
  Function,
  Object,
  Section,
  File,
  Import,
  Export,
};

enum class SymbolBinding : std::uint8_t { Unknown = 0, Local, Global, Weak };

const char* format_name(BinaryFormat format) noexcept;

const char* architecture_name(Architecture architecture) noexcept;
std::optional<Architecture> parse_architecture(std::string_view name) noexcept;
const char* symbol_kind_name(SymbolKind kind) noexcept;
const char* symbol_binding_name(SymbolBinding binding) noexcept;

struct Segment {
  std::uint32_t index = 0;
  std::string name;
  std::uint64_t file_offset = 0;
  std::uint64_t file_size = 0;
  std::uint64_t virtual_address = 0;
  std::uint64_t virtual_size = 0;
  bool readable = false;
  bool writable = false;
  bool executable = false;
};

struct Section {
  SectionId id;
  std::string name;
  std::string type;
  std::uint64_t file_offset = 0;
  std::uint64_t file_size = 0;
  std::uint64_t address = 0;
  std::uint64_t virtual_size = 0;
  std::uint64_t alignment = 0;
  bool readable = false;
  bool writable = false;
  bool executable = false;
  bool has_file_data = true;
  /// ELF (G21-T6-S2): the section lies in PT_GNU_RELRO, so the loader makes it read-only after
  /// applying relocations. The flag records the segment only: the file bytes are still the
  /// pre-relocation values, so they prove nothing about a runtime table entry.
  bool read_only_after_relocation = false;
  /// ELF SHF_COMPRESSED: the bytes are a compression header plus zlib/zstd
  /// data, not the section contents.
  bool compressed = false;
};

struct Symbol {
  SymbolId id;
  std::string name;
  std::string module;
  std::uint64_t address = 0;
  std::uint64_t size = 0;
  SymbolKind kind = SymbolKind::Unknown;
  SymbolBinding binding = SymbolBinding::Unknown;
  bool imported = false;
  bool exported = false;
  /// PE: an import by ordinal, not by name (its `name` is then `ordinal_N`).
  bool by_ordinal = false;
};

/// A parsed immutable view of one binary file. Offsets in this type follow the
/// AddressSpace rules: file offsets point into the container file, virtual
/// addresses are preferred addresses before runtime relocation.
struct BinaryImage {
  std::string path;
  BinaryFormat format = BinaryFormat::Unknown;
  Architecture architecture = Architecture::Unknown;
  Endian endian = Endian::Little;
  unsigned bits = 0;
  std::uint64_t image_base = 0;
  std::uint64_t entry_point = 0;
  std::uint64_t file_size = 0;
  std::string sha256;
  std::string format_detail;
  /// The Mach-O LC_UUID as 32 lowercase hex digits, which a .dSYM file must share. Empty when the
  /// image has none (every other format).
  std::string uuid;
  /// The Mach-O LC_FUNCTION_STARTS table's place in the file (G23-T3), checked to lie inside it.
  /// Zero size when the image has none (every other format too).
  std::uint64_t function_starts_offset = 0;
  std::uint64_t function_starts_size = 0;
  /// The Mach-O LC_DYLD_CHAINED_FIXUPS table's place in the file (G25-T3), checked to lie inside
  /// it. Zero size when the image has none (every other format too). Its presence means the
  /// image's pointers are dyld-encoded fixups, not plain virtual addresses, until decoded.
  std::uint64_t chained_fixups_offset = 0;
  std::uint64_t chained_fixups_size = 0;
  /// The Mach-O header filetype (MH_EXECUTE=2, MH_OBJECT=1, ...); 0 for every other format.
  std::uint32_t macho_filetype = 0;

  std::vector<Segment> segments;
  std::vector<Section> sections;
  std::vector<Symbol> symbols;
  std::vector<Architecture> fat_architectures;
  /// ARM Thumb code ranges (G13), sorted and disjoint. Empty for every other
  /// architecture, and for an ARM image with only A32 code.
  std::vector<ThumbRange> thumb_ranges;

  /// True when `address` lies in a Thumb range.
  [[nodiscard]] bool is_thumb_address(std::uint64_t address) const noexcept;

  /// True when the loader understood the structure but some metadata (for
  /// example a missing entry point) is unavailable. Never set for fatal errors.
  bool partial = false;
  std::vector<Diagnostic> diagnostics;

  [[nodiscard]] bool has_entry_point() const noexcept { return entry_point != 0; }
  [[nodiscard]] bool is_64_bit() const noexcept { return bits == 64; }

  [[nodiscard]] Result<std::uint64_t> va_to_file_offset(std::uint64_t va) const;
  [[nodiscard]] Result<std::uint64_t> file_offset_to_va(std::uint64_t file_offset) const;
  [[nodiscard]] const Section* section_for_va(std::uint64_t va) const noexcept;
  [[nodiscard]] const Segment* segment_for_va(std::uint64_t va) const noexcept;
  [[nodiscard]] const Symbol* symbol_at(std::uint64_t va) const noexcept;

  /// True when `address` lies in executable code: an executable section, or, for an image
  /// without sections, an executable segment. An address in an executable segment but in no
  /// section is not code when the image has sections: it is a header or padding.
  [[nodiscard]] bool is_executable_address(std::uint64_t address) const noexcept;

  void add_diagnostic(Status status, std::string code, std::string message,
                      std::optional<std::uint64_t> offset = std::nullopt);
};

/// Where the byte at virtual `address` is in the file: its offset, and how many bytes of the same
/// file-backed section follow it. Nothing when no file-backed section holds the address.
struct FileLocation {
  std::uint64_t offset = 0;
  std::uint64_t remaining = 0;
};
[[nodiscard]] std::optional<FileLocation> file_location_of(const BinaryImage& image,
                                                           std::uint64_t address) noexcept;

struct LoadOptions {
  /// Guard against accidental multi-gigabyte allocations on hostile input.
  std::uint64_t max_file_bytes = 1ULL << 31;
  /// Preferred architecture for fat Mach-O slice selection or raw binary import.
  Architecture preferred_architecture = Architecture::Unknown;
  /// Treat the file as raw bytes with explicit mapping metadata instead of
  /// auto-detecting container headers.
  bool force_raw = false;
  unsigned raw_bits = 0;
  Endian raw_endian = Endian::Little;
  std::uint64_t raw_base_address = 0;
  std::uint64_t raw_entry_point = 0;
  bool has_raw_entry_point = false;
  /// Treat the file as untrusted and parse within an isolated OS process boundary.
  bool isolate = false;
  /// Open one image out of a dyld shared cache: an exact stored image path or
  /// `#<index>` (G30-T2, CLI `--dyld-image`). Without it a cache file is refused
  /// (`dyld_cache.needs_image`), never loaded as raw bytes or as its first image.
  /// Carried to the isolated worker by fork on POSIX like every other option here;
  /// process isolation itself is unavailable off POSIX and fails closed there.
  std::optional<std::string> dyld_image;
  /// Place the file's bytes by this user memory map instead of detecting a
  /// container (G30-T3, CLI `--memory-map`/`--fwmap`): the file stays raw with
  /// one segment per map slice. Cannot be combined with `dyld_image`.
  /// Carried to the isolated worker by fork on POSIX like every other option
  /// here; process isolation itself is unavailable off POSIX and fails closed.
  std::optional<MemoryMap> memory_map;
  /// Names from a user-supplied CMSIS-SVD file (G30-T3, CLI `--svd`), parsed
  /// by the caller from a span before loading. Attached as register/handler
  /// labels only; it never changes a completeness claim. Cannot be combined
  /// with `dyld_image`.
  std::optional<SvdIndex> svd;
  /// Token used to observe cancellation during file loading.
  CancellationToken cancellation_token;
  /// Files at least this large are memory-mapped read-only instead of copied
  /// (see ByteBuffer). 0 maps every non-empty file.
  std::uint64_t map_threshold_bytes = 64ULL << 20;
  /// Optional progress report while reading and hashing: (bytes done, total).
  /// Called on the loading thread.
  std::function<void(std::uint64_t, std::uint64_t)> progress;
};

/// A parsed image together with the bytes it was parsed from. Callers that
/// decode or display hex keep one copy; the image never owns mutable state.
struct LoadedBinary {
  BinaryImage image;
  ByteBuffer data;
};

/// Read and parse a file from disk. Opening a binary never executes it.
[[nodiscard]] Result<LoadedBinary> load_binary(const std::string& path,
                                               const LoadOptions& options = {});

/// Parse-only convenience wrapper for callers that do not need the bytes.
[[nodiscard]] Result<BinaryImage> load_binary_file(const std::string& path,
                                                   const LoadOptions& options = {});

/// Parse an in-memory image. Used by tests, fuzzing and embedded callers.
[[nodiscard]] Result<BinaryImage> parse_binary(std::span<const std::byte> data,
                                               std::string path = {},
                                               const LoadOptions& options = {});

}  // namespace donkey
