#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// One function symbol to export into an open debugger symbol file (#280).
struct DebugSymbolInput {
  std::uint64_t address = 0;
  std::uint64_t size = 0;
  std::string name;
  /// Origin of the name, e.g. "rename", "symbol", "analysis".
  std::string provenance;
};

/// Provenance record describing one symbol actually written into the ELF64 object.
struct ExportedSymbolRecord {
  std::uint64_t address = 0;
  /// Offset relative to `SymbolExportOptions::base_address` (stored as ELF `st_value`).
  std::uint64_t offset = 0;
  std::uint64_t size = 0;
  std::string name;
  std::string provenance;
};

struct SymbolExportOptions {
  /// Virtual base address subtracted from each symbol's address so the emitted `ET_REL` object
  /// can be loaded with `add-symbol-file <out.elf> <runtime_base>` even under ASLR.
  std::uint64_t base_address = 0;
  /// Target CPU architecture recorded in `e_machine`.
  Architecture architecture = Architecture::X86_64;
  /// Optional tool/build note stored in `.comment`.
  std::string producer = "donkey";
  /// Hard cap on exported symbols to bound output size on untrusted inputs.
  std::size_t max_symbols = 1U << 18;
  /// Hard cap on a single symbol name length (bytes, excluding NUL terminator).
  std::size_t max_name_bytes = 512;
};

struct SymbolExportResult {
  /// Complete little-endian ELF64 `ET_REL` byte buffer containing `.text` (`SHT_NOBITS`),
  /// `.symtab`, `.strtab`, `.shstrtab`, and `.comment`.
  std::vector<std::byte> elf_bytes;
  /// Deterministically ordered provenance records matching the emitted `STT_FUNC` entries.
  std::vector<ExportedSymbolRecord> exported;
  /// Entries skipped because their address was below `base_address`, their name was empty,
  /// or `size` would overflow 64-bit offsets.
  std::size_t skipped = 0;
};

/// Builds a minimal, deterministic, zero-dependency ELF64 relocatable symbol object (#280)
/// loadable by GDB and LLDB via `add-symbol-file <file> <runtime_text_base>`.
[[nodiscard]] Result<SymbolExportResult> export_elf64_symbols(
    const std::vector<DebugSymbolInput>& symbols, const SymbolExportOptions& options = {});

/// Builds a minimal, deterministic, zero-dependency ELF32 relocatable symbol object (#280)
/// loadable by GDB and LLDB via `add-symbol-file <file> <runtime_text_base>`. Callers must pass
/// `options` explicitly with a 32-bit `architecture` (X86, Arm, Mips32, Ppc32); entries whose
/// relative offset or size does not fit in 32 bits are skipped.
[[nodiscard]] Result<SymbolExportResult> export_elf32_symbols(
    const std::vector<DebugSymbolInput>& symbols, const SymbolExportOptions& options);

}  // namespace donkey
