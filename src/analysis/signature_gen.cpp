#include "donkey/analysis/signature_gen.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/binary/archive.h"
#include "donkey/binary/byte_reader.h"
#include "donkey/binary/image.h"

namespace donkey {
namespace {

// Limits. Every table a file sizes is capped, and every read is bounds-checked.
constexpr std::uint64_t kElfSectionHeaderSize = 64;   // Elf64_Shdr
constexpr std::uint64_t kElfSymbolSize = 24;          // Elf64_Sym
constexpr std::uint64_t kElfRelaSize = 24;            // Elf64_Rela
constexpr std::uint64_t kElfRelSize = 16;             // Elf64_Rel
constexpr std::uint64_t kCoffFileHeaderSize = 20;     // IMAGE_FILE_HEADER
constexpr std::uint64_t kCoffSectionHeaderSize = 40;  // IMAGE_SECTION_HEADER
constexpr std::uint64_t kCoffSymbolSize = 18;         // IMAGE_SYMBOL
constexpr std::uint64_t kCoffRelocationSize = 10;     // IMAGE_RELOCATION
constexpr std::uint64_t kMaxSymbols = 1'000'000;
constexpr std::uint64_t kMaxRelocations = 1'000'000;
constexpr std::uint64_t kMaxFunctionBytes = std::uint64_t{16} << 20;  // the signature length limit
constexpr std::uint64_t kMaxNameBytes = 4096;                         // the signature name limit
constexpr std::size_t kMaxSetSignatures = 1'000'000;
constexpr std::size_t kMaxFieldBytes = 256;

// ELF.
constexpr std::uint32_t kElfMagic = 0x464c457fU;
constexpr std::uint16_t kElfTypeRelocatable = 1;   // ET_REL
constexpr std::uint16_t kElfTypeShared = 3;        // ET_DYN
constexpr std::uint16_t kElfMachineX86_64 = 62;    // EM_X86_64
constexpr std::uint16_t kElfMachineAArch64 = 183;  // EM_AARCH64
constexpr std::uint32_t kShtSymtab = 2;
constexpr std::uint32_t kShtRela = 4;
constexpr std::uint32_t kShtNobits = 8;
constexpr std::uint32_t kShtRel = 9;
constexpr std::uint32_t kShtDynsym = 11;
constexpr std::uint64_t kShfExecinstr = 0x4;
constexpr std::uint64_t kShfCompressed = 0x800;
constexpr std::uint8_t kSttFunc = 2;
constexpr std::uint8_t kStbLocal = 0;
constexpr std::uint8_t kStbGlobal = 1;
constexpr std::uint8_t kStbWeak = 2;
constexpr std::uint16_t kShnLoreserve = 0xff00;
constexpr std::uint32_t kRelocNone = 0;

// PE COFF.
constexpr std::uint16_t kCoffMachineAmd64 = 0x8664;
constexpr std::uint16_t kCoffMachineI386 = 0x014c;
constexpr std::uint16_t kCoffMachineArm = 0x01c4;
constexpr std::uint16_t kCoffMachineArm64 = 0xaa64;
constexpr std::uint16_t kDosMagic = 0x5a4d;  // "MZ"
constexpr std::uint32_t kScnMemExecute = 0x20000000;
constexpr std::uint32_t kScnCntUninitializedData = 0x00000080;
constexpr std::uint8_t kSymClassExternal = 2;
constexpr std::uint8_t kSymClassStatic = 3;
constexpr std::uint8_t kSymClassWeakExternal = 105;
constexpr std::uint16_t kSymTypeFunction = 2;  // (Type >> 4)

/// One section of an object, in the shape both formats share. ELF values are the ELF
/// header's; COFF ones are translated, so the rest of the generator is format-agnostic.
struct Section {
  std::uint32_t type = 0;     ///< ELF sh_type; for COFF, kShtNobits for uninitialised data
  std::uint64_t flags = 0;    ///< ELF sh_flags; for COFF, kShfExecinstr when executable
  std::uint64_t address = 0;  ///< ELF sh_addr (a shared object's virtual address); 0 for COFF
  std::uint64_t offset = 0;   ///< file offset of the contents
  std::uint64_t size = 0;     ///< size of the contents in the file
  std::uint64_t used = 0;     ///< COFF: the section aux record's length, else `size`
  std::uint32_t link = 0;
  std::uint32_t info = 0;
  std::uint64_t relocations = 0;       ///< COFF: file offset of the relocation table
  std::uint32_t relocation_count = 0;  ///< COFF: entries in it
  std::string name;                    ///< COFF: the section's name
};

/// One relocation of a section: the offset it patches, and how many bytes it patches. A
/// width of zero marks a relocation type the generator does not know.
struct Relocation {
  std::uint64_t offset = 0;
  std::uint64_t width = 0;
};

/// The bytes an x86-64 ELF relocation type patches, or zero when the type is not one the
/// generator knows. Every known type patches a field of fixed width at the offset.
std::uint64_t x86_64_elf_width(std::uint32_t type) {
  switch (type) {
    case 1:   // R_X86_64_64
    case 24:  // R_X86_64_PC64
    case 25:  // R_X86_64_GOTOFF64
      return 8;
    case 2:   // R_X86_64_PC32
    case 3:   // R_X86_64_GOT32
    case 4:   // R_X86_64_PLT32
    case 9:   // R_X86_64_GOTPCREL
    case 10:  // R_X86_64_32
    case 11:  // R_X86_64_32S
    case 26:  // R_X86_64_GOTPC32
    case 41:  // R_X86_64_GOTPCRELX
    case 42:  // R_X86_64_REX_GOTPCRELX
      return 4;
    case 12:  // R_X86_64_16
    case 13:  // R_X86_64_PC16
      return 2;
    case 14:  // R_X86_64_8
    case 15:  // R_X86_64_PC8
      return 1;
    default:
      return 0;
  }
}

/// The bytes an AArch64 ELF relocation type patches.
std::uint64_t aarch64_elf_width(std::uint32_t type) {
  switch (type) {
    case 257:   // R_AARCH64_ABS64
    case 260:   // R_AARCH64_PREL64
    case 1025:  // R_AARCH64_GLOB_DAT
    case 1026:  // R_AARCH64_JUMP_SLOT
    case 1027:  // R_AARCH64_RELATIVE
      return 8;
    case 259:  // R_AARCH64_ABS16
    case 262:  // R_AARCH64_PREL16
      return 2;
    case 258:  // R_AARCH64_ABS32
    case 261:  // R_AARCH64_PREL32
      return 4;
    default:
      break;
  }
  // Every static relocation from 263 up to the dynamic table at 1024 patches one 32-bit
  // instruction field (ADR/LDST/MOVW/branch/GOT/TLS descriptors alike). The committed
  // fixtures exercise 275, 277, 278, 283, 284, 285, 286, 311 and 312 (readelf). Any other
  // type is left to the caller to skip.
  if (type >= 263 && type < 1024) {
    return 4;
  }
  return 0;
}

std::uint64_t elf_width(Architecture architecture, std::uint32_t type) {
  switch (architecture) {
    case Architecture::X86_64:
      return x86_64_elf_width(type);
    case Architecture::AArch64:
      return aarch64_elf_width(type);
    default:
      return 0;
  }
}

/// The bytes an AMD64 COFF relocation type patches, or zero when it is not one the
/// generator knows.
std::uint64_t amd64_coff_width(std::uint16_t type) {
  switch (type) {
    case 0x0001:  // IMAGE_REL_AMD64_ADDR64
      return 8;
    case 0x0002:  // IMAGE_REL_AMD64_ADDR32
    case 0x0003:  // IMAGE_REL_AMD64_ADDR32NB
    case 0x0004:  // IMAGE_REL_AMD64_REL32
    case 0x0005:  // IMAGE_REL_AMD64_REL32_1
    case 0x0006:  // IMAGE_REL_AMD64_REL32_2
    case 0x0007:  // IMAGE_REL_AMD64_REL32_3
    case 0x0008:  // IMAGE_REL_AMD64_REL32_4
    case 0x0009:  // IMAGE_REL_AMD64_REL32_5
    case 0x000b:  // IMAGE_REL_AMD64_SECREL
    case 0x000d:  // IMAGE_REL_AMD64_TOKEN
    case 0x000e:  // IMAGE_REL_AMD64_SREL32
    case 0x0010:  // IMAGE_REL_AMD64_SSPAN32
      return 4;
    case 0x000a:  // IMAGE_REL_AMD64_SECTION
      return 2;
    case 0x000c:  // IMAGE_REL_AMD64_SECREL7
      return 1;
    default:
      return 0;
  }
}

Architecture elf_architecture(std::uint16_t machine) {
  switch (machine) {
    case kElfMachineX86_64:
      return Architecture::X86_64;
    case kElfMachineAArch64:
      return Architecture::AArch64;
    default:
      return Architecture::Unknown;
  }
}

void add_note(SignatureGenResult& result, std::string note) {
  if (result.notes.size() < kMaxSignatureNotes) {
    result.notes.push_back(std::move(note));
  }
}

/// Adds the results of one object or member to the whole result. Counters add up, notes
/// are kept up to the cap, and signatures are kept up to the set limit.
void merge(SignatureGenResult& result, SignatureGenResult&& scan) {
  result.functions += scan.functions;
  result.skipped += scan.skipped;
  result.partial = result.partial || scan.partial;
  for (std::string& note : scan.notes) {
    add_note(result, std::move(note));
  }
  for (Signature& signature : scan.set.signatures) {
    if (result.set.signatures.size() >= kMaxSetSignatures) {
      result.partial = true;
      break;
    }
    result.set.signatures.push_back(std::move(signature));
  }
}

/// Merges one scanned object, keeping the set's single architecture. An object for
/// another architecture is skipped with a note: a set names one architecture.
void merge_object(SignatureGenResult& result, SignatureGenResult&& scan, const std::string& label) {
  if (!scan.set.architecture.empty()) {
    if (result.set.architecture.empty()) {
      result.set.architecture = scan.set.architecture;
    } else if (result.set.architecture != scan.set.architecture) {
      ++result.skipped;
      add_note(result, label + ": its architecture is " + scan.set.architecture + ", not " +
                           result.set.architecture);
      return;
    }
  }
  merge(result, std::move(scan));
}

/// The wildcards of one function: the relocations that patch bytes inside it, sorted and
/// with any overlap merged. Empty when a relocation has an unknown width or runs past the
/// function's end; the caller then skips the function and says why in `reason`.
std::vector<SignatureWildcard> function_wildcards(const std::vector<Relocation>& relocations,
                                                  std::uint64_t value, std::uint64_t size,
                                                  std::string& reason) {
  std::vector<std::pair<std::uint64_t, std::uint64_t>> spans;
  for (const Relocation& relocation : relocations) {
    if (relocation.offset < value || relocation.offset >= value + size) {
      continue;
    }
    if (relocation.width == 0) {
      reason = "a relocation of a type the generator does not know";
      return {};
    }
    if (relocation.offset - value + relocation.width > size) {
      reason = "a relocation runs past the end of the function";
      return {};
    }
    spans.emplace_back(relocation.offset - value, relocation.width);
  }
  std::sort(spans.begin(), spans.end());
  std::vector<SignatureWildcard> wildcards;
  for (const auto& [offset, length] : spans) {
    if (!wildcards.empty() &&
        offset < static_cast<std::uint64_t>(wildcards.back().offset) + wildcards.back().length) {
      const std::uint64_t end =
          std::max(static_cast<std::uint64_t>(wildcards.back().offset) + wildcards.back().length,
                   offset + length);
      wildcards.back().length = static_cast<std::uint32_t>(end - wildcards.back().offset);
      continue;
    }
    wildcards.push_back(
        SignatureWildcard{static_cast<std::uint32_t>(offset), static_cast<std::uint32_t>(length)});
  }
  return wildcards;
}

/// Adds a signature for one function, or counts it as skipped with the reason as a note.
/// `value` is the function's offset from the start of its section, `size` its length, and
/// `relocations` the patches of that section, in the same coordinates.
void emit_function(SignatureGenResult& scan, std::span<const std::byte> bytes,
                   const std::vector<Section>& sections,
                   const std::map<std::uint32_t, std::vector<Relocation>>& relocations,
                   std::string name, std::uint32_t section_index, std::uint64_t value,
                   std::uint64_t size) {
  std::string reason;
  const Section* code = section_index < sections.size() ? &sections[section_index] : nullptr;
  if (code == nullptr) {
    reason = "its section is outside the file";
  } else if ((code->flags & kShfExecinstr) == 0) {
    reason = "it is not in an executable section";
  } else if (code->type == kShtNobits) {
    reason = "its section has no bytes in the file";
  } else if ((code->flags & kShfCompressed) != 0) {
    reason = "its section is compressed";
  } else if (size > kMaxFunctionBytes) {
    reason = "it is larger than the signature limit";
  } else if (value > code->size || size > code->size - value) {
    reason = "it lies outside its section";
  } else if (code->offset > bytes.size() || value > bytes.size() - code->offset ||
             size > bytes.size() - (code->offset + value)) {
    reason = "its bytes lie outside the file";
  }
  std::vector<SignatureWildcard> wildcards;
  if (reason.empty()) {
    const auto found = relocations.find(section_index);
    if (found != relocations.end()) {
      wildcards = function_wildcards(found->second, value, size, reason);
    }
  }
  if (reason.empty() && name.empty()) {
    reason = "its name is empty";
  }
  if (reason.empty()) {
    const std::span<const std::byte> function = bytes.subspan(
        static_cast<std::size_t>(code->offset + value), static_cast<std::size_t>(size));
    auto signature = make_signature(function, name, wildcards);
    if (!signature) {
      reason = signature.diagnostic().message;
    } else {
      scan.set.signatures.push_back(std::move(signature.value()));
      return;
    }
  }
  ++scan.skipped;
  add_note(scan, name + ": " + reason);
}

/// The signatures of one ELF file: a relocatable object (ET_REL) or a shared object
/// (ET_DYN, including a shared library's stripped form). The file is read as it is, not
/// laid out or relocated. Returns an error, with nothing added, when a header or table is
/// malformed; a single function that cannot be described exactly is skipped with a note.
Result<bool> elf_signatures(std::span<const std::byte> bytes, SignatureGenResult& scan) {
  const ByteReader reader(bytes);
  const auto magic = reader.u32(0, Endian::Little);
  if (!magic || magic.value() != kElfMagic) {
    return make_error<bool>(Status::InvalidInput, "sig.input", "not an ELF file");
  }
  const auto klass = reader.u8(4);
  const auto encoding = reader.u8(5);
  if (!klass || !encoding || klass.value() != 2 || encoding.value() != 1) {
    return make_error<bool>(Status::InvalidInput, "sig.machine",
                            "not a 64-bit little-endian ELF file");
  }
  const auto type = reader.u16(16, Endian::Little);
  const auto machine = reader.u16(18, Endian::Little);
  const auto entry_point = reader.u64(24, Endian::Little);
  const auto shoff = reader.u64(40, Endian::Little);
  const auto shentsize = reader.u16(58, Endian::Little);
  const auto shnum = reader.u16(60, Endian::Little);
  if (!type || !machine || !entry_point || !shoff || !shentsize || !shnum) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated", "the ELF header is cut short");
  }
  if (type.value() != kElfTypeRelocatable && type.value() != kElfTypeShared) {
    return make_error<bool>(Status::InvalidInput, "sig.not_relocatable",
                            "an ELF file that is not a relocatable object or a shared object");
  }
  // A position-independent executable is ET_DYN too, but its entry point is set; a shared
  // object's is zero.
  if (type.value() == kElfTypeShared && entry_point.value() != 0) {
    return make_error<bool>(Status::InvalidInput, "sig.not_relocatable",
                            "a position-independent executable, not a shared object");
  }
  const Architecture architecture = elf_architecture(machine.value());
  if (architecture == Architecture::Unknown) {
    return make_error<bool>(Status::Unsupported, "sig.machine",
                            "the object is not for x86-64 or AArch64");
  }
  scan.set.architecture = architecture_name(architecture);

  if (shnum.value() == 0) {
    return true;  // no sections, so no functions
  }
  if (shentsize.value() != kElfSectionHeaderSize) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the section header size is not 64 bytes");
  }
  // A section count is 16 bits, so it is at most 65535; the table must also fit in the file.
  const std::uint64_t table_size = std::uint64_t{shnum.value()} * kElfSectionHeaderSize;
  if (shoff.value() > bytes.size() || table_size > bytes.size() - shoff.value()) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the section table lies outside the file");
  }
  std::vector<Section> sections;
  sections.reserve(shnum.value());
  for (std::uint64_t i = 0; i < shnum.value(); ++i) {
    const std::uint64_t base = shoff.value() + i * kElfSectionHeaderSize;
    const auto sh_type = reader.u32(base + 4, Endian::Little);
    const auto sh_flags = reader.u64(base + 8, Endian::Little);
    const auto sh_addr = reader.u64(base + 16, Endian::Little);
    const auto sh_offset = reader.u64(base + 24, Endian::Little);
    const auto sh_size = reader.u64(base + 32, Endian::Little);
    const auto sh_link = reader.u32(base + 40, Endian::Little);
    const auto sh_info = reader.u32(base + 44, Endian::Little);
    if (!sh_type || !sh_flags || !sh_addr || !sh_offset || !sh_size || !sh_link || !sh_info) {
      return make_error<bool>(Status::InvalidInput, "sig.truncated",
                              "a section header lies outside the file");
    }
    Section section;
    section.type = sh_type.value();
    section.flags = sh_flags.value();
    section.address = sh_addr.value();
    section.offset = sh_offset.value();
    section.size = sh_size.value();
    section.used = sh_size.value();
    section.link = sh_link.value();
    section.info = sh_info.value();
    sections.push_back(std::move(section));
  }

  // The symbol table: .symtab, or .dynsym when a shared object is stripped.
  std::size_t symtab_index = sections.size();
  for (std::size_t i = 0; i < sections.size(); ++i) {
    if (sections[i].type == kShtSymtab) {
      symtab_index = i;
      break;
    }
  }
  if (symtab_index == sections.size() ||
      (sections[symtab_index].size < kElfSymbolSize && type.value() == kElfTypeShared)) {
    for (std::size_t i = 0; i < sections.size(); ++i) {
      if (sections[i].type == kShtDynsym) {
        symtab_index = i;
        break;
      }
    }
  }
  if (symtab_index == sections.size()) {
    return true;  // no symbol table, so no names
  }
  const Section symtab = sections[symtab_index];
  if (symtab.link >= sections.size()) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the symbol table has no string table");
  }
  const Section strtab = sections[symtab.link];
  if (strtab.offset > bytes.size() || strtab.size > bytes.size() - strtab.offset) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the string table lies outside the file");
  }
  if (symtab.offset > bytes.size() || symtab.size > bytes.size() - symtab.offset) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the symbol table lies outside the file");
  }

  // Relocations, grouped by the section each one patches. In a relocatable object an
  // entry's offset is section-relative and its table names the section; in a shared
  // object the dynamic relocations carry a virtual address instead, which is mapped back
  // to a section-relative offset here.
  std::map<std::uint32_t, std::vector<Relocation>> relocations;
  for (const Section& rela : sections) {
    if (rela.type != kShtRela && rela.type != kShtRel) {
      continue;
    }
    const std::uint64_t entry_size = rela.type == kShtRela ? kElfRelaSize : kElfRelSize;
    if (rela.offset > bytes.size() || rela.size > bytes.size() - rela.offset) {
      return make_error<bool>(Status::InvalidInput, "sig.truncated",
                              "a relocation table lies outside the file");
    }
    const std::uint64_t count = rela.size / entry_size;
    if (count > kMaxRelocations) {
      scan.partial = true;
      add_note(scan, "a relocation table is over the limit and was only read in part");
    }
    for (std::uint64_t i = 0; i < count && i < kMaxRelocations; ++i) {
      const std::uint64_t entry = rela.offset + i * entry_size;
      const auto r_offset = reader.u64(entry, Endian::Little);
      const auto r_info = reader.u64(entry + 8, Endian::Little);
      if (!r_offset || !r_info) {
        return make_error<bool>(Status::InvalidInput, "sig.truncated",
                                "a relocation lies outside the file");
      }
      const auto reloc_type = static_cast<std::uint32_t>(r_info.value() & 0xffffffffU);
      if (reloc_type == kRelocNone) {
        continue;
      }
      std::uint32_t target = rela.info;
      std::uint64_t offset = r_offset.value();
      if (target == 0) {
        bool mapped = false;
        for (std::uint32_t s = 0; s < sections.size(); ++s) {
          const Section& candidate = sections[s];
          if (candidate.address == 0 || candidate.size == 0) {
            continue;
          }
          if (offset >= candidate.address && offset - candidate.address < candidate.size) {
            target = s;
            offset -= candidate.address;
            mapped = true;
            break;
          }
        }
        if (!mapped) {
          continue;  // a relocation outside every section
        }
      }
      if (target >= sections.size()) {
        continue;  // a table for a section the file does not have
      }
      relocations[target].push_back(Relocation{offset, elf_width(architecture, reloc_type)});
    }
  }

  // The functions, each with its bytes and wildcards: global, weak and local (static) ones.
  const std::uint64_t symbol_count = std::min(symtab.size / kElfSymbolSize, kMaxSymbols);
  if (symtab.size / kElfSymbolSize > kMaxSymbols) {
    scan.partial = true;
    add_note(scan, "the symbol table is over the limit and was only read in part");
  }
  for (std::uint64_t i = 1; i < symbol_count; ++i) {  // entry 0 is the null symbol
    const std::uint64_t entry = symtab.offset + i * kElfSymbolSize;
    const auto name_offset = reader.u32(entry, Endian::Little);
    const auto info = reader.u8(entry + 4);
    const auto shndx = reader.u16(entry + 6, Endian::Little);
    const auto value = reader.u64(entry + 8, Endian::Little);
    const auto size = reader.u64(entry + 16, Endian::Little);
    if (!name_offset || !info || !shndx || !value || !size) {
      return make_error<bool>(Status::InvalidInput, "sig.truncated",
                              "a symbol lies outside the file");
    }
    const std::uint8_t kind = info.value() & 0xfU;
    const std::uint8_t binding = info.value() >> 4U;
    if (kind != kSttFunc ||
        (binding != kStbLocal && binding != kStbGlobal && binding != kStbWeak)) {
      continue;
    }
    if (shndx.value() == 0 || shndx.value() >= kShnLoreserve || size.value() == 0) {
      continue;
    }
    ++scan.functions;
    std::string name;
    std::string reason;
    if (name_offset.value() >= strtab.size) {
      reason = "its name is outside the string table";
    } else {
      const std::uint64_t room = std::min(kMaxNameBytes, strtab.size - name_offset.value());
      const auto text = reader.c_string(strtab.offset + name_offset.value(), room);
      if (!text) {
        reason = "its name is longer than the signature limit";
      } else {
        name = std::string(text.value());
      }
    }
    if (reason.empty() && name.empty()) {
      reason = "its name is empty";
    }
    if (!reason.empty()) {
      ++scan.skipped;
      add_note(scan, name + ": " + reason);
      continue;
    }
    if (shndx.value() >= sections.size()) {
      ++scan.skipped;
      add_note(scan, name + ": its section is outside the file");
      continue;
    }
    // In a relocatable object the value is section-relative; in a shared object it is a
    // virtual address.
    const Section& code = sections[shndx.value()];
    if (type.value() == kElfTypeShared && value.value() < code.address) {
      ++scan.skipped;
      add_note(scan, name + ": it lies outside its section");
      continue;
    }
    const std::uint64_t relative =
        type.value() == kElfTypeShared ? value.value() - code.address : value.value();
    emit_function(scan, bytes, sections, relocations, std::move(name),
                  static_cast<std::uint32_t>(shndx.value()), relative, size.value());
  }
  return true;
}

/// A COFF symbol's name: its 8 inline bytes, or a string-table offset. Nothing when the
/// name is outside the string table or longer than the signature limit.
std::optional<std::string> coff_name(const ByteReader& reader, std::uint64_t entry,
                                     std::uint64_t string_offset, std::uint64_t string_size) {
  const auto first = reader.u32(entry, Endian::Little);
  const auto second = reader.u32(entry + 4, Endian::Little);
  if (!first || !second) {
    return std::nullopt;
  }
  if (first.value() != 0) {
    std::string name;
    for (const std::uint32_t word : {first.value(), second.value()}) {
      for (int shift = 0; shift < 32; shift += 8) {
        const char c = static_cast<char>((word >> shift) & 0xffU);
        if (c == '\0') {
          return name;
        }
        name.push_back(c);
      }
    }
    return name;  // exactly 8 bytes, with no terminator
  }
  const std::uint32_t offset = second.value();
  if (offset < 4 || offset >= string_size) {
    return std::nullopt;
  }
  const std::uint64_t room = std::min<std::uint64_t>(kMaxNameBytes, string_size - offset);
  const auto text = reader.c_string(string_offset + offset, room);
  if (!text) {
    return std::nullopt;
  }
  return std::string(text.value());
}

/// One COFF symbol record, with its aux-record count. Reading it is checked against the
/// file, though the caller has already checked the table.
struct CoffSymbol {
  std::uint64_t entry = 0;  ///< file offset of the record
  std::uint32_t value = 0;
  std::int16_t section = 0;
  std::uint16_t type = 0;
  std::uint8_t storage = 0;
  std::uint8_t aux = 0;
};

Result<CoffSymbol> read_coff_symbol(const ByteReader& reader, std::uint64_t entry) {
  const auto value = reader.u32(entry + 8, Endian::Little);
  const auto section = reader.u16(entry + 12, Endian::Little);
  const auto type = reader.u16(entry + 14, Endian::Little);
  const auto storage = reader.u8(entry + 16);
  const auto aux = reader.u8(entry + 17);
  if (!value || !section || !type || !storage || !aux) {
    return make_error<CoffSymbol>(Status::InvalidInput, "sig.truncated",
                                  "a symbol lies outside the file");
  }
  return CoffSymbol{entry,        value.value(),   static_cast<std::int16_t>(section.value()),
                    type.value(), storage.value(), aux.value()};
}

/// The signatures of one x86-64 COFF object, relocatable or an import stub. COFF records
/// no size for a symbol, so a function's extent is taken from its aux record when the
/// compiler wrote one, else from the next function in its section, else from the
/// section's own length.
Result<bool> coff_signatures(std::span<const std::byte> bytes, SignatureGenResult& scan) {
  const ByteReader reader(bytes);
  const auto machine = reader.u16(0, Endian::Little);
  if (!machine) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated", "the COFF header is cut short");
  }
  if (machine.value() != kCoffMachineAmd64) {
    return make_error<bool>(Status::Unsupported, "sig.machine",
                            "the COFF object is not for x86-64, the only COFF architecture read");
  }
  scan.set.architecture = architecture_name(Architecture::X86_64);
  const auto section_count = reader.u16(2, Endian::Little);
  const auto symbol_table = reader.u32(8, Endian::Little);
  const auto symbol_count = reader.u32(12, Endian::Little);
  const auto optional_size = reader.u16(16, Endian::Little);
  if (!section_count || !symbol_table || !symbol_count || !optional_size) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated", "the COFF header is cut short");
  }
  const std::uint64_t section_table = kCoffFileHeaderSize + optional_size.value();
  const std::uint64_t section_table_size =
      std::uint64_t{section_count.value()} * kCoffSectionHeaderSize;
  if (section_table > bytes.size() || section_table_size > bytes.size() - section_table) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the section table lies outside the file");
  }
  std::vector<Section> sections;
  sections.reserve(section_count.value());
  for (std::uint64_t i = 0; i < section_count.value(); ++i) {
    const std::uint64_t base = section_table + i * kCoffSectionHeaderSize;
    const auto raw_size = reader.u32(base + 16, Endian::Little);
    const auto raw_offset = reader.u32(base + 20, Endian::Little);
    const auto relocation_offset = reader.u32(base + 24, Endian::Little);
    const auto relocation_count = reader.u16(base + 32, Endian::Little);
    const auto characteristics = reader.u32(base + 36, Endian::Little);
    if (!raw_size || !raw_offset || !relocation_offset || !relocation_count || !characteristics) {
      return make_error<bool>(Status::InvalidInput, "sig.truncated",
                              "a section header lies outside the file");
    }
    const auto raw_name = reader.slice(base, 8);
    if (!raw_name) {
      return make_error<bool>(Status::InvalidInput, "sig.truncated",
                              "a section header lies outside the file");
    }
    Section section;
    const char* name_bytes = reinterpret_cast<const char*>(raw_name.value().data());
    std::size_t name_length = 0;
    while (name_length < 8 && name_bytes[name_length] != '\0') {
      ++name_length;
    }
    section.name.assign(name_bytes, name_length);
    section.flags = (characteristics.value() & kScnMemExecute) != 0 ? kShfExecinstr : 0;
    section.type = (characteristics.value() & kScnCntUninitializedData) != 0 ? kShtNobits : 0;
    section.offset = raw_offset.value();
    // A section with no file offset (uninitialised data) has no bytes to read.
    section.size = raw_offset.value() == 0 ? 0 : raw_size.value();
    section.used = section.size;
    section.relocations = relocation_offset.value();
    section.relocation_count = relocation_count.value();
    sections.push_back(std::move(section));
  }

  // Relocations, grouped by the section each patches; a COFF entry's offset is
  // section-relative.
  std::map<std::uint32_t, std::vector<Relocation>> relocations;
  for (std::uint32_t i = 0; i < sections.size(); ++i) {
    const Section& section = sections[i];
    if (section.relocation_count == 0) {
      continue;
    }
    const std::uint64_t table_size = std::uint64_t{section.relocation_count} * kCoffRelocationSize;
    if (section.relocations == 0 || section.relocations > bytes.size() ||
        table_size > bytes.size() - section.relocations) {
      return make_error<bool>(Status::InvalidInput, "sig.truncated",
                              "a relocation table lies outside the file");
    }
    std::vector<Relocation>& patches = relocations[i];
    for (std::uint32_t j = 0; j < section.relocation_count; ++j) {
      const std::uint64_t entry = section.relocations + j * kCoffRelocationSize;
      const auto address = reader.u32(entry, Endian::Little);
      const auto type = reader.u16(entry + 8, Endian::Little);
      if (!address || !type) {
        return make_error<bool>(Status::InvalidInput, "sig.truncated",
                                "a relocation lies outside the file");
      }
      if (type.value() == 0) {
        continue;  // IMAGE_REL_AMD64_ABSOLUTE patches no field
      }
      patches.push_back(Relocation{address.value(), amd64_coff_width(type.value())});
    }
  }

  if (symbol_table.value() == 0 || symbol_count.value() == 0) {
    return true;  // no names
  }
  const std::uint64_t table_bytes = std::uint64_t{symbol_count.value()} * kCoffSymbolSize;
  if (symbol_table.value() > bytes.size() || table_bytes > bytes.size() - symbol_table.value()) {
    return make_error<bool>(Status::InvalidInput, "sig.truncated",
                            "the symbol table lies outside the file");
  }
  const std::uint64_t table_end = symbol_table.value() + table_bytes;
  const std::uint64_t string_offset = table_end;
  std::uint64_t string_size = 0;
  const auto declared_string_size = reader.u32(table_end, Endian::Little);
  if (declared_string_size) {
    if (declared_string_size.value() > 4) {
      if (declared_string_size.value() > bytes.size() - table_end) {
        return make_error<bool>(Status::InvalidInput, "sig.truncated",
                                "the string table lies outside the file");
      }
      string_size = declared_string_size.value();
    }
  }

  const std::uint64_t count = std::min<std::uint64_t>(symbol_count.value(), kMaxSymbols);
  if (symbol_count.value() > kMaxSymbols) {
    scan.partial = true;
    add_note(scan, "the symbol table is over the limit and was only read in part");
  }

  // First pass: a section symbol's aux record holds the section's used length, which is
  // shorter than the header's padded size (MinGW writes it).
  for (std::uint64_t i = 0; i < count;) {
    const auto symbol = read_coff_symbol(reader, symbol_table.value() + i * kCoffSymbolSize);
    if (!symbol) {
      return Result<bool>(symbol.diagnostic());
    }
    const CoffSymbol& entry = symbol.value();
    if (entry.storage == kSymClassStatic && entry.section > 0 &&
        static_cast<std::size_t>(entry.section) <= sections.size() && entry.aux >= 1 &&
        i + 1 < count) {
      const auto length = reader.u32(entry.entry + kCoffSymbolSize, Endian::Little);
      if (length && length.value() > 0 && length.value() <= sections[entry.section - 1].size) {
        sections[entry.section - 1].used = length.value();
      }
    }
    i += 1 + entry.aux;
  }

  struct CoffFunction {
    std::string name;
    std::uint32_t section = 0;
    std::uint64_t value = 0;
    std::uint64_t aux_size = 0;  ///< the aux record's TotalSize, 0 when absent
    bool import_stub = false;    ///< an import library's jump through its IAT slot
  };
  bool import_object = false;
  for (const Section& section : sections) {
    if (section.name.rfind(".idata$", 0) == 0) {
      import_object = true;
    }
  }
  std::vector<CoffFunction> functions;
  for (std::uint64_t i = 0; i < count;) {
    const auto symbol = read_coff_symbol(reader, symbol_table.value() + i * kCoffSymbolSize);
    if (!symbol) {
      return Result<bool>(symbol.diagnostic());
    }
    const CoffSymbol& record = symbol.value();
    const std::uint64_t next = i + 1 + record.aux;
    if (record.section <= 0 || static_cast<std::size_t>(record.section) > sections.size() ||
        (record.storage != kSymClassExternal && record.storage != kSymClassStatic &&
         record.storage != kSymClassWeakExternal)) {
      i = next;
      continue;
    }
    const Section& section = sections[record.section - 1];
    const bool function_type = (record.type >> 4U) == kSymTypeFunction;
    // An import library defines its stubs as NOTYPE external symbols in an executable
    // section: the stub is a function even without the function type.
    const bool import_stub = import_object && record.type == 0 &&
                             record.storage == kSymClassExternal &&
                             (section.flags & kShfExecinstr) != 0;
    if (!function_type && !import_stub) {
      i = next;
      continue;
    }
    ++scan.functions;
    auto name = coff_name(reader, record.entry, string_offset, string_size);
    if (!name) {
      ++scan.skipped;
      add_note(scan, "a symbol: its name is outside the string table");
      i = next;
      continue;
    }
    std::uint64_t aux_size = 0;
    if (function_type && record.aux >= 1 && i + 1 < count) {
      const auto total = reader.u32(record.entry + kCoffSymbolSize + 4, Endian::Little);
      if (total) {
        aux_size = total.value();
      }
    }
    functions.push_back(CoffFunction{std::move(name.value()),
                                     static_cast<std::uint32_t>(record.section - 1), record.value,
                                     aux_size, import_stub});
    i = next;
  }

  // The extent of each function. The next function in the section ends it; the last one
  // ends at the section's used length.
  std::vector<std::size_t> order(functions.size());
  for (std::size_t i = 0; i < order.size(); ++i) {
    order[i] = i;
  }
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    if (functions[a].section != functions[b].section) {
      return functions[a].section < functions[b].section;
    }
    if (functions[a].value != functions[b].value) {
      return functions[a].value < functions[b].value;
    }
    return a < b;
  });
  std::vector<std::uint64_t> next_value(functions.size(), 0);
  for (std::size_t p = order.size(); p-- > 0;) {
    const std::size_t index = order[p];
    if (p + 1 >= order.size() || functions[order[p + 1]].section != functions[index].section) {
      continue;
    }
    const std::uint64_t next = functions[order[p + 1]].value;
    next_value[index] = next > functions[index].value ? next : next_value[order[p + 1]];
  }
  for (std::size_t i = 0; i < functions.size(); ++i) {
    const CoffFunction& function = functions[i];
    if (function.import_stub) {
      // A stub is `jmp [rip + disp32]`; only the displacement differs between imports, and
      // it is wildcarded, so a signature would name whichever import happened to match.
      ++scan.skipped;
      add_note(scan, function.name +
                         ": an import stub: it jumps through its IAT slot, which every link "
                         "fills in, so it has no body to sign");
      continue;
    }
    const Section& section = sections[function.section];
    std::uint64_t size = function.aux_size;
    if (size == 0) {
      const std::uint64_t end = section.used > function.value ? section.used : section.size;
      const std::uint64_t boundary = next_value[i] > function.value ? next_value[i] : end;
      if (boundary > function.value) {
        size = boundary - function.value;
      }
    }
    if (size == 0) {
      ++scan.skipped;
      add_note(scan, function.name + ": it has no extent in its section");
      continue;
    }
    emit_function(scan, bytes, sections, relocations, function.name, function.section,
                  function.value, size);
  }
  return true;
}

/// The signatures of one object file, in whichever of the two formats it is: ELF (a
/// relocatable object or a shared object) or PE COFF (an object, or an import stub).
Result<bool> object_signatures(std::span<const std::byte> bytes, SignatureGenResult& scan) {
  const ByteReader reader(bytes);
  const auto first = reader.u16(0, Endian::Little);
  if (first && first.value() == kDosMagic) {
    return make_error<bool>(Status::InvalidInput, "sig.not_relocatable",
                            "a PE image that is not a relocatable object");
  }
  const auto magic = reader.u32(0, Endian::Little);
  if (magic && magic.value() == kElfMagic) {
    return elf_signatures(bytes, scan);
  }
  if (first) {
    switch (first.value()) {
      case kCoffMachineAmd64:
        return coff_signatures(bytes, scan);
      case kCoffMachineI386:
      case kCoffMachineArm:
      case kCoffMachineArm64:
        return make_error<bool>(Status::Unsupported, "sig.machine",
                                "a COFF object that is not for x86-64");
      default:
        break;
    }
  }
  return make_error<bool>(Status::InvalidInput, "sig.input", "not an object file");
}

}  // namespace

Result<SignatureGenResult> generate_signatures(std::span<const std::byte> file,
                                               const SignatureGenOptions& options) {
  if (options.library.empty() || options.version.empty() || options.license.empty() ||
      options.library.size() > kMaxFieldBytes || options.version.size() > kMaxFieldBytes ||
      options.license.size() > kMaxFieldBytes) {
    return make_error<SignatureGenResult>(
        Status::InvalidInput, "sig.options",
        "the library, version and licence are required, and each is at most 256 bytes");
  }
  SignatureGenResult result;
  result.set.library = options.library;
  result.set.version = options.version;
  result.set.license = options.license;

  constexpr std::string_view kArchiveMagic = "!<arch>\n";
  const bool archive =
      file.size() >= kArchiveMagic.size() && std::equal(kArchiveMagic.begin(), kArchiveMagic.end(),
                                                        reinterpret_cast<const char*>(file.data()));
  if (!archive) {
    SignatureGenResult scan;
    auto scanned = object_signatures(file, scan);
    if (!scanned) {
      return Result<SignatureGenResult>(scanned.diagnostic());
    }
    merge_object(result, std::move(scan), "the file");
  } else {
    auto index = read_archive(file);
    if (!index) {
      return Result<SignatureGenResult>(index.diagnostic());
    }
    result.partial = index.value().partial;
    if (!index.value().note.empty()) {
      add_note(result, "archive: " + index.value().note);
    }
    for (const ArchiveMember& member : index.value().members) {
      if (member.kind != ArchiveMemberKind::Object) {
        continue;
      }
      if (member.offset > file.size() || member.size > file.size() - member.offset) {
        result.partial = true;
        ++result.skipped;
        add_note(result, member.name + ": its data lies outside the archive");
        continue;
      }
      SignatureGenResult scan;
      auto scanned = object_signatures(file.subspan(static_cast<std::size_t>(member.offset),
                                                    static_cast<std::size_t>(member.size)),
                                       scan);
      if (!scanned) {
        ++result.skipped;
        add_note(result, member.name + ": " + scanned.diagnostic().message);
        continue;
      }
      merge_object(result, std::move(scan), member.name);
    }
  }
  if (result.set.architecture.empty()) {
    return make_error<SignatureGenResult>(Status::InvalidInput, "sig.input",
                                          "no object of a supported architecture was read");
  }
  return result;
}

}  // namespace donkey
