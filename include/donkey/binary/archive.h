#pragma once

// Static archives (`ar` format, G15-T1): the members of a `.a` file, listed without
// extracting them. Reads the System V and GNU name table (`//`, and `/<offset>` names),
// the BSD `#1/<length>` names, and the symbol tables. Bounded: the member count, the
// name length and every offset and size are checked, and no allocation is sized from
// the file.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

enum class ArchiveMemberKind : std::uint8_t {
  Object,       ///< an ordinary member: an object file, or any other file
  SymbolTable,  ///< `/` (System V and GNU) or `/SYM64/`
  LongNames,    ///< `//`, the table that holds the long names of the other members
};

const char* archive_member_kind_name(ArchiveMemberKind kind) noexcept;

struct ArchiveMember {
  std::string name;  ///< sanitized; an unresolved GNU long name stays as `/<offset>`
  ArchiveMemberKind kind = ArchiveMemberKind::Object;
  std::uint64_t offset = 0;    ///< where the member's data starts, within the archive
  std::uint64_t size = 0;      ///< the data's size in bytes (BSD names are not counted)
  std::uint64_t modified = 0;  ///< seconds since the epoch, 0 when the field is blank
  std::uint32_t mode = 0;      ///< the octal mode field
};

struct ArchiveIndex {
  std::vector<ArchiveMember> members;
  /// Reading stopped early at a malformed or truncated header, or at the member limit.
  /// The members before that point are kept, and `note` says why.
  bool partial = false;
  std::string note;
};

struct ArchiveOptions {
  std::size_t max_members = 100'000;
};

/// The longest member name the reader accepts, in bytes (BSD names are read from the
/// member data, so this is also the longest of those).
inline constexpr std::uint64_t kMaxArchiveNameBytes = 4096;

/// Default upper bound for `extract_archive_member`.
inline constexpr std::uint64_t kDefaultMaxArchiveMemberBytes = 256ULL << 20;

/// Lists the members of the archive in `data`. A file that does not start with the
/// `!<arch>` magic is `InvalidInput` with the code `archive.bad_magic`. Any later
/// problem gives a partial index rather than an error.
[[nodiscard]] Result<ArchiveIndex> read_archive(std::span<const std::byte> data,
                                                const ArchiveOptions& options = {});

/// Returns a bounded view of one member's payload inside `archive_data`.
/// Refuses oversized members (`archive.member_too_large`) and out-of-bounds or wrapping
/// `(offset, size)` ranges (`archive.member_out_of_bounds`).
[[nodiscard]] Result<std::span<const std::byte>> extract_archive_member(
    std::span<const std::byte> archive_data, const ArchiveMember& member,
    std::uint64_t max_bytes = kDefaultMaxArchiveMemberBytes);

/// Selects one `ArchiveMemberKind::Object` member by 0-based `#<index>` or exact name.
/// Refuses empty/malformed selectors (`archive.invalid_selector`), missing entries
/// (`archive.member_not_found`), non-object members (`archive.not_an_object`), and
/// duplicate object names (`archive.ambiguous_member`). A partial index refuses names
/// (`archive.incomplete_index`); `#<index>` still works.
[[nodiscard]] Result<const ArchiveMember*> find_archive_member(const ArchiveIndex& index,
                                                               std::string_view selector);

}  // namespace donkey
