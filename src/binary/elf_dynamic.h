#pragma once

// ELF helpers shared by the readers that follow relocations and the dynamic symbol table (rtti.cpp,
// plt.cpp). Internal to donkey_binary: nothing outside src/binary includes this header.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"

namespace donkey::binary::detail {

constexpr std::uint64_t kRelaEntrySize = 24;    // Elf64_Rela
constexpr std::uint64_t kSymbolEntrySize = 24;  // Elf64_Sym

/// Entries read from one table before the reader stops, so a hostile table cannot allocate
/// without bound.
constexpr std::size_t kMaxRelocationEntries = 1'000'000;

/// R_*_RELATIVE for the image's machine, or 0 when it has none this reader knows.
[[nodiscard]] std::uint32_t relative_relocation_type(Architecture architecture) noexcept;

/// R_*_IRELATIVE for the image's machine, or 0 when it has none this reader knows. Its addend is
/// the code address of an IFUNC resolver, so it names code like a RELATIVE entry does.
[[nodiscard]] std::uint32_t irelative_relocation_type(Architecture architecture) noexcept;

/// The names of the dynamic symbols, by index, as relocations refer to them. Reads `.dynsym` and
/// `.dynstr`. An unreadable entry ends the list, and `unreadable_at` (when given) receives the file
/// offset of the symbol table. Empty when either section is missing.
[[nodiscard]] std::vector<std::string> dynamic_symbol_names(
    const BinaryImage& image, std::span<const std::byte> data,
    std::optional<std::uint64_t>* unreadable_at = nullptr);

/// Whether each dynamic symbol, by the same index, is undefined in this image (`st_shndx` is
/// SHN_UNDEF): an import. Index 0, the null symbol, is false. Entries past an unreadable one are
/// missing, as in dynamic_symbol_names.
[[nodiscard]] std::vector<bool> dynamic_symbol_undefined(const BinaryImage& image,
                                                         std::span<const std::byte> data);

}  // namespace donkey::binary::detail
