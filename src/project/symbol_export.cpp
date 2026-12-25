#include "donkey/project/symbol_export.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace donkey {
namespace {

constexpr std::uint16_t kEtRel = 1;
constexpr std::uint16_t kEm386 = 3;
constexpr std::uint16_t kEmMips = 8;
constexpr std::uint16_t kEmPpc = 20;
constexpr std::uint16_t kEmPpc64 = 21;
constexpr std::uint16_t kEmArm = 40;
constexpr std::uint16_t kEmX86_64 = 62;
constexpr std::uint16_t kEmAArch64 = 183;
constexpr std::uint16_t kEmRiscv = 243;

constexpr std::uint32_t kShtNull = 0;
constexpr std::uint32_t kShtProgbits = 1;
constexpr std::uint32_t kShtSymtab = 2;
constexpr std::uint32_t kShtStrtab = 3;
constexpr std::uint32_t kShtNobits = 8;

constexpr std::uint64_t kShfAlloc = 0x2;
constexpr std::uint64_t kShfExecinstr = 0x4;
constexpr std::uint64_t kShfMerge = 0x10;
constexpr std::uint64_t kShfStrings = 0x20;

constexpr std::uint8_t kStbLocal = 0;
constexpr std::uint8_t kStbGlobal = 1;
constexpr std::uint8_t kSttFunc = 2;
constexpr std::uint8_t kSttSection = 3;

constexpr std::uint16_t kShnText = 1;
constexpr std::size_t kEhdrSize = 64;
constexpr std::size_t kShdrSize = 64;
constexpr std::size_t kSymSize = 24;
constexpr std::size_t kEhdr32Size = 52;
constexpr std::size_t kShdr32Size = 40;
constexpr std::size_t kSym32Size = 16;

void append_u8(std::vector<std::byte>& out, std::uint8_t value) {
  out.push_back(static_cast<std::byte>(value));
}

void append_u16_le(std::vector<std::byte>& out, std::uint16_t value) {
  append_u8(out, static_cast<std::uint8_t>(value & 0xffU));
  append_u8(out, static_cast<std::uint8_t>((value >> 8U) & 0xffU));
}

void append_u32_le(std::vector<std::byte>& out, std::uint32_t value) {
  for (unsigned shift = 0; shift < 32; shift += 8) {
    append_u8(out, static_cast<std::uint8_t>((value >> shift) & 0xffU));
  }
}

void append_u64_le(std::vector<std::byte>& out, std::uint64_t value) {
  for (unsigned shift = 0; shift < 64; shift += 8) {
    append_u8(out, static_cast<std::uint8_t>((value >> shift) & 0xffU));
  }
}

void append_bytes(std::vector<std::byte>& out, std::string_view text) {
  for (char ch : text) {
    append_u8(out, static_cast<std::uint8_t>(ch));
  }
}

void align_to(std::vector<std::byte>& out, std::size_t alignment) {
  if (alignment <= 1) {
    return;
  }
  const std::size_t rem = out.size() % alignment;
  if (rem != 0) {
    out.resize(out.size() + (alignment - rem), std::byte{0});
  }
}

std::optional<std::uint16_t> elf64_machine_for(Architecture arch) {
  switch (arch) {
    case Architecture::X86_64:
      return kEmX86_64;
    case Architecture::AArch64:
      return kEmAArch64;
    case Architecture::RiscV64:
      return kEmRiscv;
    case Architecture::Mips64:
      return kEmMips;
    case Architecture::Ppc64:
      return kEmPpc64;
    case Architecture::X86:
    case Architecture::Arm:
    case Architecture::Mips32:
    case Architecture::Ppc32:
    case Architecture::Unknown:
    default:
      return std::nullopt;
  }
}

std::string sanitize_symbol_name(std::string_view raw, std::size_t max_bytes) {
  std::string out;
  out.reserve(std::min(raw.size(), max_bytes));
  for (char ch : raw) {
    if (out.size() >= max_bytes) {
      break;
    }
    if (ch == '\0' || ch == '\r' || ch == '\n') {
      continue;
    }
    out.push_back(ch);
  }
  return out;
}

std::uint32_t add_string(std::string& table, std::string_view value) {
  const std::uint32_t offset = static_cast<std::uint32_t>(table.size());
  table.append(value);
  table.push_back('\0');
  return offset;
}

std::optional<std::uint16_t> elf32_machine_for(Architecture arch) {
  switch (arch) {
    case Architecture::X86:
      return kEm386;
    case Architecture::Arm:
      return kEmArm;
    case Architecture::Mips32:
      return kEmMips;
    case Architecture::Ppc32:
      return kEmPpc;
    case Architecture::X86_64:
    case Architecture::AArch64:
    case Architecture::RiscV64:
    case Architecture::Mips64:
    case Architecture::Ppc64:
    case Architecture::Unknown:
    default:
      return std::nullopt;
  }
}

void append_sym32(std::vector<std::byte>& out, std::uint32_t st_name, std::uint32_t st_value,
                  std::uint32_t st_size, std::uint8_t st_info, std::uint8_t st_other,
                  std::uint16_t st_shndx) {
  append_u32_le(out, st_name);
  append_u32_le(out, st_value);
  append_u32_le(out, st_size);
  append_u8(out, st_info);
  append_u8(out, st_other);
  append_u16_le(out, st_shndx);
}

void append_shdr32(std::vector<std::byte>& out, std::uint32_t sh_name, std::uint32_t sh_type,
                   std::uint32_t sh_flags, std::uint32_t sh_addr, std::uint32_t sh_offset,
                   std::uint32_t sh_size, std::uint32_t sh_link, std::uint32_t sh_info,
                   std::uint32_t sh_addralign, std::uint32_t sh_entsize) {
  append_u32_le(out, sh_name);
  append_u32_le(out, sh_type);
  append_u32_le(out, sh_flags);
  append_u32_le(out, sh_addr);
  append_u32_le(out, sh_offset);
  append_u32_le(out, sh_size);
  append_u32_le(out, sh_link);
  append_u32_le(out, sh_info);
  append_u32_le(out, sh_addralign);
  append_u32_le(out, sh_entsize);
}

void append_sym(std::vector<std::byte>& out, std::uint32_t st_name, std::uint8_t st_info,
                std::uint8_t st_other, std::uint16_t st_shndx, std::uint64_t st_value,
                std::uint64_t st_size) {
  append_u32_le(out, st_name);
  append_u8(out, st_info);
  append_u8(out, st_other);
  append_u16_le(out, st_shndx);
  append_u64_le(out, st_value);
  append_u64_le(out, st_size);
}

void append_shdr(std::vector<std::byte>& out, std::uint32_t sh_name, std::uint32_t sh_type,
                 std::uint64_t sh_flags, std::uint64_t sh_addr, std::uint64_t sh_offset,
                 std::uint64_t sh_size, std::uint32_t sh_link, std::uint32_t sh_info,
                 std::uint64_t sh_addralign, std::uint64_t sh_entsize) {
  append_u32_le(out, sh_name);
  append_u32_le(out, sh_type);
  append_u64_le(out, sh_flags);
  append_u64_le(out, sh_addr);
  append_u64_le(out, sh_offset);
  append_u64_le(out, sh_size);
  append_u32_le(out, sh_link);
  append_u32_le(out, sh_info);
  append_u64_le(out, sh_addralign);
  append_u64_le(out, sh_entsize);
}

}  // namespace

Result<SymbolExportResult> export_elf64_symbols(const std::vector<DebugSymbolInput>& symbols,
                                                const SymbolExportOptions& options) {
  if (symbols.size() > options.max_symbols) {
    return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.too_many_symbols",
                                          "symbol count exceeds max_symbols limit");
  }
  if (options.max_name_bytes == 0) {
    return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.bad_name_limit",
                                          "max_name_bytes must be positive");
  }
  const auto elf_machine = elf64_machine_for(options.architecture);
  if (!elf_machine.has_value()) {
    return make_error<SymbolExportResult>(Status::Unsupported,
                                          "symbol_export.unsupported_architecture",
                                          "ELF64 symbol export supports 64-bit architectures only");
  }

  SymbolExportResult result;
  result.exported.reserve(symbols.size());
  for (const DebugSymbolInput& entry : symbols) {
    if (entry.address < options.base_address) {
      ++result.skipped;
      continue;
    }
    const std::string clean_name = sanitize_symbol_name(entry.name, options.max_name_bytes);
    if (clean_name.empty()) {
      ++result.skipped;
      continue;
    }
    const std::uint64_t offset = entry.address - options.base_address;
    const std::uint64_t effective_size = entry.size == 0 ? 1ULL : entry.size;
    if (offset > std::numeric_limits<std::uint64_t>::max() - effective_size) {
      ++result.skipped;
      continue;
    }
    ExportedSymbolRecord record;
    record.address = entry.address;
    record.offset = offset;
    record.size = entry.size;
    record.name = clean_name;
    record.provenance = entry.provenance.empty() ? std::string("unknown") : entry.provenance;
    result.exported.push_back(std::move(record));
  }

  std::sort(result.exported.begin(), result.exported.end(),
            [](const ExportedSymbolRecord& a, const ExportedSymbolRecord& b) {
              if (a.offset != b.offset) {
                return a.offset < b.offset;
              }
              if (a.name != b.name) {
                return a.name < b.name;
              }
              if (a.provenance != b.provenance) {
                return a.provenance < b.provenance;
              }
              return a.size < b.size;
            });

  std::uint64_t text_extent = 1;
  for (const ExportedSymbolRecord& rec : result.exported) {
    const std::uint64_t end = rec.offset + (rec.size == 0 ? 1ULL : rec.size);
    if (end > text_extent) {
      text_extent = end;
    }
  }
  if (text_extent <= std::numeric_limits<std::uint64_t>::max() - 15ULL) {
    text_extent = (text_extent + 15ULL) & ~15ULL;
  }

  // String tables.
  std::string strtab;
  strtab.push_back('\0');
  std::string shstrtab;
  shstrtab.push_back('\0');
  const std::uint32_t sh_name_text = add_string(shstrtab, ".text");
  const std::uint32_t sh_name_symtab = add_string(shstrtab, ".symtab");
  const std::uint32_t sh_name_strtab = add_string(shstrtab, ".strtab");
  const std::uint32_t sh_name_shstrtab = add_string(shstrtab, ".shstrtab");
  const std::uint32_t sh_name_comment = add_string(shstrtab, ".comment");

  // Symbol table: [0] NULL, [1] local STT_SECTION (.text), [2..] global STT_FUNC.
  std::vector<std::byte> symtab;
  symtab.reserve((result.exported.size() + 2U) * kSymSize);
  append_sym(symtab, 0, 0, 0, 0, 0, 0);
  append_sym(symtab, 0, static_cast<std::uint8_t>((kStbLocal << 4U) | kSttSection), 0, kShnText, 0,
             0);
  for (const ExportedSymbolRecord& rec : result.exported) {
    if (strtab.size() + rec.name.size() + 1U > std::numeric_limits<std::uint32_t>::max()) {
      return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.strtab_overflow",
                                            "string table exceeds 32-bit ELF offset range");
    }
    const std::uint32_t name_off = add_string(strtab, rec.name);
    append_sym(symtab, name_off, static_cast<std::uint8_t>((kStbGlobal << 4U) | kSttFunc), 0,
               kShnText, rec.offset, rec.size);
  }

  std::string comment = options.producer.empty() ? std::string("donkey") : options.producer;
  comment.push_back('\0');

  // Lay out file bytes: ELF header, .symtab, .strtab, .shstrtab, .comment, section headers.
  std::vector<std::byte> elf;
  elf.resize(kEhdrSize, std::byte{0});

  align_to(elf, 8);
  const std::uint64_t symtab_off = elf.size();
  elf.insert(elf.end(), symtab.begin(), symtab.end());

  const std::uint64_t strtab_off = elf.size();
  append_bytes(elf, strtab);

  const std::uint64_t shstrtab_off = elf.size();
  append_bytes(elf, shstrtab);

  const std::uint64_t comment_off = elf.size();
  append_bytes(elf, comment);

  align_to(elf, 8);
  const std::uint64_t shoff = elf.size();

  // [0] SHT_NULL
  append_shdr(elf, 0, kShtNull, 0, 0, 0, 0, 0, 0, 0, 0);
  // [1] .text (SHT_NOBITS)
  append_shdr(elf, sh_name_text, kShtNobits, kShfAlloc | kShfExecinstr, 0, kEhdrSize, text_extent,
              0, 0, 16, 0);
  // [2] .symtab
  append_shdr(elf, sh_name_symtab, kShtSymtab, 0, 0, symtab_off, symtab.size(),
              /*sh_link=*/3, /*sh_info=*/2, 8, kSymSize);
  // [3] .strtab
  append_shdr(elf, sh_name_strtab, kShtStrtab, 0, 0, strtab_off, strtab.size(), 0, 0, 1, 0);
  // [4] .shstrtab
  append_shdr(elf, sh_name_shstrtab, kShtStrtab, 0, 0, shstrtab_off, shstrtab.size(), 0, 0, 1, 0);
  // [5] .comment
  append_shdr(elf, sh_name_comment, kShtProgbits, kShfMerge | kShfStrings, 0, comment_off,
              comment.size(), 0, 0, 1, 1);

  // Patch ELF64 header at offset 0.
  std::vector<std::byte> ehdr;
  ehdr.reserve(kEhdrSize);
  append_u8(ehdr, 0x7f);
  append_u8(ehdr, 'E');
  append_u8(ehdr, 'L');
  append_u8(ehdr, 'F');
  append_u8(ehdr, 2);  // ELFCLASS64
  append_u8(ehdr, 1);  // ELFDATA2LSB
  append_u8(ehdr, 1);  // EV_CURRENT
  for (int i = 0; i < 9; ++i) {
    append_u8(ehdr, 0);
  }
  append_u16_le(ehdr, kEtRel);
  append_u16_le(ehdr, *elf_machine);
  append_u32_le(ehdr, 1);  // EV_CURRENT
  append_u64_le(ehdr, 0);  // e_entry
  append_u64_le(ehdr, 0);  // e_phoff
  append_u64_le(ehdr, shoff);
  append_u32_le(ehdr, 0);  // e_flags
  append_u16_le(ehdr, static_cast<std::uint16_t>(kEhdrSize));
  append_u16_le(ehdr, 0);  // e_phentsize
  append_u16_le(ehdr, 0);  // e_phnum
  append_u16_le(ehdr, static_cast<std::uint16_t>(kShdrSize));
  append_u16_le(ehdr, 6);  // e_shnum
  append_u16_le(ehdr, 4);  // e_shstrndx (.shstrtab)
  std::copy(ehdr.begin(), ehdr.end(), elf.begin());

  result.elf_bytes = std::move(elf);
  return result;
}

Result<SymbolExportResult> export_elf32_symbols(const std::vector<DebugSymbolInput>& symbols,
                                                const SymbolExportOptions& options) {
  if (symbols.size() > options.max_symbols) {
    return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.too_many_symbols",
                                          "symbol count exceeds max_symbols limit");
  }
  if (options.max_name_bytes == 0) {
    return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.bad_name_limit",
                                          "max_name_bytes must be positive");
  }
  const auto elf_machine = elf32_machine_for(options.architecture);
  if (!elf_machine.has_value()) {
    return make_error<SymbolExportResult>(Status::Unsupported,
                                          "symbol_export.unsupported_architecture",
                                          "ELF32 symbol export supports 32-bit architectures only");
  }

  constexpr std::uint64_t kMaxU32 = std::numeric_limits<std::uint32_t>::max();
  SymbolExportResult result;
  result.exported.reserve(symbols.size());
  for (const DebugSymbolInput& entry : symbols) {
    if (entry.address < options.base_address) {
      ++result.skipped;
      continue;
    }
    const std::string clean_name = sanitize_symbol_name(entry.name, options.max_name_bytes);
    if (clean_name.empty()) {
      ++result.skipped;
      continue;
    }
    const std::uint64_t offset = entry.address - options.base_address;
    const std::uint64_t effective_size = entry.size == 0 ? 1ULL : entry.size;
    if (offset > kMaxU32 || entry.size > kMaxU32 || offset > kMaxU32 - effective_size) {
      ++result.skipped;
      continue;
    }
    ExportedSymbolRecord record;
    record.address = entry.address;
    record.offset = offset;
    record.size = entry.size;
    record.name = clean_name;
    record.provenance = entry.provenance.empty() ? std::string("unknown") : entry.provenance;
    result.exported.push_back(std::move(record));
  }

  std::sort(result.exported.begin(), result.exported.end(),
            [](const ExportedSymbolRecord& a, const ExportedSymbolRecord& b) {
              if (a.offset != b.offset) {
                return a.offset < b.offset;
              }
              if (a.name != b.name) {
                return a.name < b.name;
              }
              if (a.provenance != b.provenance) {
                return a.provenance < b.provenance;
              }
              return a.size < b.size;
            });

  std::uint64_t text_extent = 1;
  for (const ExportedSymbolRecord& rec : result.exported) {
    const std::uint64_t end = rec.offset + (rec.size == 0 ? 1ULL : rec.size);
    if (end > text_extent) {
      text_extent = end;
    }
  }
  if (text_extent <= kMaxU32 - 15ULL) {
    text_extent = (text_extent + 15ULL) & ~15ULL;
  }

  std::string strtab;
  strtab.push_back('\0');
  std::string shstrtab;
  shstrtab.push_back('\0');
  const std::uint32_t sh_name_text = add_string(shstrtab, ".text");
  const std::uint32_t sh_name_symtab = add_string(shstrtab, ".symtab");
  const std::uint32_t sh_name_strtab = add_string(shstrtab, ".strtab");
  const std::uint32_t sh_name_shstrtab = add_string(shstrtab, ".shstrtab");
  const std::uint32_t sh_name_comment = add_string(shstrtab, ".comment");

  // Symbol table: [0] NULL, [1] local STT_SECTION (.text), [2..] global STT_FUNC.
  std::vector<std::byte> symtab;
  symtab.reserve((result.exported.size() + 2U) * kSym32Size);
  append_sym32(symtab, 0, 0, 0, 0, 0, 0);
  append_sym32(symtab, 0, 0, 0, static_cast<std::uint8_t>((kStbLocal << 4U) | kSttSection), 0,
               kShnText);
  for (const ExportedSymbolRecord& rec : result.exported) {
    if (strtab.size() + rec.name.size() + 1U > kMaxU32) {
      return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.strtab_overflow",
                                            "string table exceeds 32-bit ELF offset range");
    }
    const std::uint32_t name_off = add_string(strtab, rec.name);
    append_sym32(symtab, name_off, static_cast<std::uint32_t>(rec.offset),
                 static_cast<std::uint32_t>(rec.size),
                 static_cast<std::uint8_t>((kStbGlobal << 4U) | kSttFunc), 0, kShnText);
  }

  std::string comment = options.producer.empty() ? std::string("donkey") : options.producer;
  comment.push_back('\0');

  std::vector<std::byte> elf;
  elf.resize(kEhdr32Size, std::byte{0});

  align_to(elf, 4);
  const std::uint64_t symtab_off = elf.size();
  elf.insert(elf.end(), symtab.begin(), symtab.end());

  const std::uint64_t strtab_off = elf.size();
  append_bytes(elf, strtab);

  const std::uint64_t shstrtab_off = elf.size();
  append_bytes(elf, shstrtab);

  const std::uint64_t comment_off = elf.size();
  append_bytes(elf, comment);

  align_to(elf, 4);
  const std::uint64_t shoff = elf.size();
  if (shoff + 6ULL * kShdr32Size > kMaxU32) {
    return make_error<SymbolExportResult>(Status::InvalidInput, "symbol_export.file_too_large",
                                          "ELF32 symbol object exceeds 32-bit offset range");
  }

  // [0] SHT_NULL
  append_shdr32(elf, 0, kShtNull, 0, 0, 0, 0, 0, 0, 0, 0);
  // [1] .text (SHT_NOBITS)
  append_shdr32(elf, sh_name_text, kShtNobits,
                static_cast<std::uint32_t>(kShfAlloc | kShfExecinstr), 0,
                static_cast<std::uint32_t>(kEhdr32Size), static_cast<std::uint32_t>(text_extent), 0,
                0, 16, 0);
  // [2] .symtab
  append_shdr32(elf, sh_name_symtab, kShtSymtab, 0, 0, static_cast<std::uint32_t>(symtab_off),
                static_cast<std::uint32_t>(symtab.size()),
                /*sh_link=*/3, /*sh_info=*/2, 4, static_cast<std::uint32_t>(kSym32Size));
  // [3] .strtab
  append_shdr32(elf, sh_name_strtab, kShtStrtab, 0, 0, static_cast<std::uint32_t>(strtab_off),
                static_cast<std::uint32_t>(strtab.size()), 0, 0, 1, 0);
  // [4] .shstrtab
  append_shdr32(elf, sh_name_shstrtab, kShtStrtab, 0, 0, static_cast<std::uint32_t>(shstrtab_off),
                static_cast<std::uint32_t>(shstrtab.size()), 0, 0, 1, 0);
  // [5] .comment
  append_shdr32(elf, sh_name_comment, kShtProgbits,
                static_cast<std::uint32_t>(kShfMerge | kShfStrings), 0,
                static_cast<std::uint32_t>(comment_off), static_cast<std::uint32_t>(comment.size()),
                0, 0, 1, 1);

  std::vector<std::byte> ehdr;
  ehdr.reserve(kEhdr32Size);
  append_u8(ehdr, 0x7f);
  append_u8(ehdr, 'E');
  append_u8(ehdr, 'L');
  append_u8(ehdr, 'F');
  append_u8(ehdr, 1);  // ELFCLASS32
  append_u8(ehdr, 1);  // ELFDATA2LSB
  append_u8(ehdr, 1);  // EV_CURRENT
  for (int i = 0; i < 9; ++i) {
    append_u8(ehdr, 0);
  }
  append_u16_le(ehdr, kEtRel);
  append_u16_le(ehdr, *elf_machine);
  append_u32_le(ehdr, 1);  // EV_CURRENT
  append_u32_le(ehdr, 0);  // e_entry
  append_u32_le(ehdr, 0);  // e_phoff
  append_u32_le(ehdr, static_cast<std::uint32_t>(shoff));
  append_u32_le(ehdr, 0);  // e_flags
  append_u16_le(ehdr, static_cast<std::uint16_t>(kEhdr32Size));
  append_u16_le(ehdr, 0);  // e_phentsize
  append_u16_le(ehdr, 0);  // e_phnum
  append_u16_le(ehdr, static_cast<std::uint16_t>(kShdr32Size));
  append_u16_le(ehdr, 6);  // e_shnum
  append_u16_le(ehdr, 4);  // e_shstrndx (.shstrtab)
  std::copy(ehdr.begin(), ehdr.end(), elf.begin());

  result.elf_bytes = std::move(elf);
  return result;
}

}  // namespace donkey
