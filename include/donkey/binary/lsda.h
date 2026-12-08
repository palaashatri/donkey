#pragma once

// The Itanium C++ ABI language-specific data area (LSDA), held in `.gcc_except_table`
// (G23-T4). An FDE of `.eh_frame` names its function's LSDA when the CIE augmentation has
// `L`; the LSDA has a header (LPStart and TType encodings, the call-site encoding), a table of
// call sites (start, length, landing pad, action) and, after it, the action and type tables.
// The call-site table is what Donkey uses: each entry's calls may unwind to its landing pad.
// The action and type tables are bounded and skipped, not interpreted. Reads bytes only.

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// The call-site limit of one LSDA. A table with more entries is refused.
inline constexpr std::size_t kLsdaMaxCallSites = std::size_t{1} << 16;

/// One entry of an LSDA call-site table, resolved to addresses.
struct LsdaCallSite {
  /// First protected byte: the LPStart (or the function start when the header omits it) plus
  /// the entry's start offset.
  std::uint64_t start = 0;
  /// Length of the protected range; 0 when the entry names none.
  std::uint64_t length = 0;
  /// The landing pad the range's calls may unwind to, or 0 when the entry has none. The ABI's
  /// cleanup-only marker (the raw value 1) gives 0: it names no code address of its own.
  std::uint64_t landing_pad = 0;
  /// 1 plus the entry's index into the action table, or 0 for none. Kept, not interpreted.
  std::uint64_t action = 0;
};

struct LsdaHeader {
  /// The header gave an LPStart; `lpstart` is then its decoded address. When it did not, the
  /// function's own start is the base of every call-site offset.
  bool has_lpstart = false;
  std::uint64_t lpstart = 0;
  /// The encoding of the type-table entries (0xff when omitted). The table itself is not read.
  std::uint8_t ttype_encoding = 0xff;
  /// Address of the type table, or 0 when the header omits it.
  std::uint64_t ttype = 0;
  /// The encoding of the call-site table's fields (a plain offset encoding).
  std::uint8_t call_site_encoding = 0;
};

struct Lsda {
  LsdaHeader header;
  /// Every call-site entry, in table order, with the terminator entry (start 0) left out.
  std::vector<LsdaCallSite> call_sites;
};

/// Reads the LSDA at the start of `bytes`. `address` is the virtual address of `bytes[0]`
/// (pc-relative header pointers are relative to it) and `function_start` is the start of the
/// function the LSDA belongs to (the base of the call-site offsets when LPStart is omitted).
/// `pointer_size` is 4 or 8. Every read is bounds-checked; a malformed table is refused with a
/// stable code, never a crash:
/// - `lsda.bad_pointer_size`: `pointer_size` is not 4 or 8;
/// - `lsda.bad_encoding`: an encoding this reader cannot follow (indirect, or an application
///   other than absolute or pc-relative);
/// - `lsda.bad_range`: a call-site start or landing pad that would wrap past the top of the
///   address space;
/// - `lsda.truncated`: the header or a call-site entry runs past the bytes;
/// - `lsda.too_many`: more call sites than `max_call_sites`.
[[nodiscard]] Result<Lsda> read_lsda(std::span<const std::byte> bytes, std::uint64_t address,
                                    std::uint64_t function_start, unsigned pointer_size,
                                    Endian endian,
                                    std::size_t max_call_sites = kLsdaMaxCallSites);

/// Reads the LSDA of a function from an image: `lsda_address` (from the FDE's augmentation
/// data) is mapped through the image's file-backed sections. An address no file-backed section
/// holds is `lsda.outside_file`; an image with no LSDA at all is `lsda.missing` (the caller
/// never asks with 0, but the reader refuses it rather than reading address 0).
[[nodiscard]] Result<Lsda> read_lsda_of_image(const BinaryImage& image,
                                             std::span<const std::byte> file,
                                             std::uint64_t lsda_address,
                                             std::uint64_t function_start,
                                             std::size_t max_call_sites = kLsdaMaxCallSites);

}  // namespace donkey
