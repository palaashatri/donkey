#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "donkey/core/checked.h"
#include "parsers.h"

namespace donkey::binary::detail {
namespace {

constexpr std::uint64_t kMaxSections = 65536;
constexpr std::uint64_t kMaxSegments = 4096;
constexpr std::uint64_t kMaxSymbols = 1'000'000;
constexpr std::uint64_t kMaxNameLength = 4096;

Diagnostic elf_error(Status status, std::string code, std::string message, std::uint64_t offset) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

const char* elf_type_name(std::uint16_t type) noexcept {
  switch (type) {
    case 1:
      return "ET_REL";
    case 2:
      return "ET_EXEC";
    case 3:
      return "ET_DYN";
    case 4:
      return "ET_CORE";
    default:
      return "ET_UNKNOWN";
  }
}

Architecture machine_to_architecture(std::uint16_t machine, bool is_64) noexcept {
  switch (machine) {
    case 3:
      return Architecture::X86;
    case 62:
      return Architecture::X86_64;
    case 40:
      return Architecture::Arm;
    case 183:
      return Architecture::AArch64;
    case 243:
      return Architecture::RiscV64;
    case 8:
      return is_64 ? Architecture::Mips64 : Architecture::Mips32;  // EM_MIPS, by class
    case 20:
      return Architecture::Ppc32;  // EM_PPC
    case 21:
      return Architecture::Ppc64;  // EM_PPC64
    default:
      return Architecture::Unknown;
  }
}

struct RawSection {
  std::uint32_t name_offset = 0;
  std::uint32_t type = 0;
  std::uint32_t link = 0;
  std::uint64_t flags = 0;
  std::uint64_t address = 0;
  std::uint64_t offset = 0;
  std::uint64_t size = 0;
  std::uint64_t alignment = 0;
  std::uint64_t entry_size = 0;
};

}  // namespace

Result<void> parse_elf(ByteReader reader, BinaryImage& image) {
  const auto ident = reader.slice(0, 16);
  if (!ident) {
    return ident.diagnostic();
  }
  const auto* bytes = ident.value().data();
  const auto elf_class = static_cast<std::uint8_t>(bytes[4]);
  const auto data_encoding = static_cast<std::uint8_t>(bytes[5]);
  if (elf_class != 1 && elf_class != 2) {
    return elf_error(Status::Unsupported, "elf.unsupported_class",
                     "only 32-bit and 64-bit ELF images are supported", 4);
  }
  const bool is_64 = elf_class == 2;
  Endian endian = Endian::Little;
  if (data_encoding == 1) {
    endian = Endian::Little;
  } else if (data_encoding == 2) {
    endian = Endian::Big;
  } else {
    return elf_error(Status::InvalidInput, "elf.bad_data_encoding", "invalid ELF data encoding", 5);
  }
  if (static_cast<std::uint8_t>(bytes[6]) != 1) {
    return elf_error(Status::InvalidInput, "elf.unsupported_version",
                     "unsupported ELF identification version", 6);
  }

  image.endian = endian;
  image.bits = is_64 ? 64 : 32;

  auto read16 = [&](std::uint64_t offset) { return reader.u16(offset, endian); };
  auto read32 = [&](std::uint64_t offset) { return reader.u32(offset, endian); };
  auto read64 = [&](std::uint64_t offset) { return reader.u64(offset, endian); };
  // ELF32 stores every address/offset in 32 bits; widen into the 64-bit fields.
  auto read_word = [&](std::uint64_t offset) -> Result<std::uint64_t> {
    if (is_64) {
      return read64(offset);
    }
    auto value = read32(offset);
    if (!value) {
      return value.diagnostic();
    }
    return static_cast<std::uint64_t>(value.value());
  };

  // e_entry, e_phoff, e_shoff and the entry-size/count pairs sit at different
  // offsets in the two header layouts (e_phoff/e_shoff in 32-bit are u32).
  const auto header_field = [&](std::uint64_t field_64, std::uint64_t field_32) {
    return is_64 ? field_64 : field_32;
  };

  auto type = read16(16);
  if (!type) return type.diagnostic();
  auto machine = read16(18);
  if (!machine) return machine.diagnostic();
  auto version = read32(20);
  if (!version) return version.diagnostic();
  auto entry = read_word(24);
  if (!entry) return entry.diagnostic();
  auto program_offset = read_word(header_field(32, 28));
  if (!program_offset) return program_offset.diagnostic();
  auto section_offset = read_word(header_field(40, 32));
  if (!section_offset) return section_offset.diagnostic();
  auto program_entry_size = read16(header_field(54, 42));
  if (!program_entry_size) return program_entry_size.diagnostic();
  auto program_count = read16(header_field(56, 44));
  if (!program_count) return program_count.diagnostic();
  auto section_entry_size = read16(header_field(58, 46));
  if (!section_entry_size) return section_entry_size.diagnostic();
  auto section_count = read16(header_field(60, 48));
  if (!section_count) return section_count.diagnostic();
  auto shstr_index = read16(header_field(62, 50));
  if (!shstr_index) return shstr_index.diagnostic();

  if (version.value() != 1) {
    return elf_error(Status::Unsupported, "elf.unsupported_version",
                     "unsupported ELF header version", 20);
  }

  image.architecture = machine_to_architecture(machine.value(), is_64);
  // MIPS16 and microMIPS code is not decoded by the MIPS backend: an image that uses either is left
  // Unknown, and the reason is recorded (G13), instead of being read as MIPS32.
  if (machine.value() == 8) {
    const auto flags = read32(is_64 ? 48 : 36);
    constexpr std::uint32_t kEfMipsArchAseM16 = 0x00000004;
    constexpr std::uint32_t kEfMipsMicroMips = 0x02000000;
    if (flags && (flags.value() & (kEfMipsArchAseM16 | kEfMipsMicroMips)) != 0) {
      image.architecture = Architecture::Unknown;
      image.diagnostics.push_back(Diagnostic::make(Status::Unsupported, "elf.mips_isa_extension",
                                                   "MIPS16 or microMIPS code is not decoded",
                                                   is_64 ? 48 : 36));
    }
  }
  image.entry_point = entry.value();
  image.format_detail = std::string(elf_type_name(type.value())) + (is_64 ? " ELF64" : " ELF32");

  // Program headers: mapped segments.
  std::uint64_t lowest_load = 0;
  bool have_load = false;
  // PT_GNU_RELRO ranges: [start, end) made read-only after relocation (G21-T6-S2).
  std::vector<std::pair<std::uint64_t, std::uint64_t>> relro_ranges;
  const std::uint64_t ph_count = program_count.value();
  if (ph_count != 0) {
    const std::uint64_t program_header_size = is_64 ? 56 : 32;
    if (program_entry_size.value() < program_header_size) {
      return elf_error(Status::InvalidInput, "elf.bad_program_header_size",
                       "program header entry is too small", is_64 ? 54 : 42);
    }
    if (ph_count > kMaxSegments) {
      return elf_error(Status::ResourceLimit, "elf.too_many_segments",
                       "program header count exceeds the limit", is_64 ? 56 : 44);
    }
    for (std::uint64_t i = 0; i < ph_count; ++i) {
      std::uint64_t header_offset = 0;
      if (checked::add_overflow(program_offset.value(), i * program_entry_size.value(),
                                header_offset)) {
        return elf_error(Status::InvalidInput, "elf.program_header_overflow",
                         "program header table overflows", is_64 ? 32 : 28);
      }
      auto header = reader.slice(header_offset, program_header_size);
      if (!header) {
        return header.diagnostic();
      }
      const ByteReader ph(header.value());
      Result<std::uint32_t> p_type = elf_error(Status::InternalError, "elf.program_header_read",
                                               "internal program header read", header_offset);
      Result<std::uint32_t> p_flags = p_type;
      Result<std::uint64_t> p_offset = p_type.diagnostic();
      Result<std::uint64_t> p_vaddr = p_offset;
      Result<std::uint64_t> p_filesz = p_offset;
      Result<std::uint64_t> p_memsz = p_offset;
      if (is_64) {
        p_type = ph.u32(0, endian);
        p_flags = ph.u32(4, endian);
        p_offset = ph.u64(8, endian);
        p_vaddr = ph.u64(16, endian);
        p_filesz = ph.u64(32, endian);
        p_memsz = ph.u64(40, endian);
      } else {
        // Elf32_Phdr: type, offset, vaddr, paddr, filesz, memsz, flags, align.
        p_type = ph.u32(0, endian);
        auto offset32 = ph.u32(4, endian);
        auto vaddr32 = ph.u32(8, endian);
        auto filesz32 = ph.u32(16, endian);
        auto memsz32 = ph.u32(20, endian);
        p_flags = ph.u32(24, endian);
        if (offset32) p_offset = static_cast<std::uint64_t>(offset32.value());
        if (vaddr32) p_vaddr = static_cast<std::uint64_t>(vaddr32.value());
        if (filesz32) p_filesz = static_cast<std::uint64_t>(filesz32.value());
        if (memsz32) p_memsz = static_cast<std::uint64_t>(memsz32.value());
      }
      if (!p_type || !p_flags || !p_offset || !p_vaddr || !p_filesz || !p_memsz) {
        return elf_error(Status::InternalError, "elf.program_header_read",
                         "failed to read a validated program header", header_offset);
      }
      if (p_type.value() == 0x6474e552U) {  // PT_GNU_RELRO
        std::uint64_t relro_end = 0;
        if (!checked::add_overflow(p_vaddr.value(), p_memsz.value(), relro_end)) {
          relro_ranges.emplace_back(p_vaddr.value(), relro_end);
        }
        continue;
      }
      if (p_type.value() != 1) {
        continue;  // PT_LOAD only
      }
      if (!checked::in_range(p_offset.value(), p_filesz.value(), reader.size())) {
        return elf_error(Status::InvalidInput, "elf.segment_out_of_bounds",
                         "loadable segment extends past end of file", p_offset.value());
      }
      Segment segment;
      segment.index = static_cast<std::uint32_t>(image.segments.size());
      segment.name = "LOAD";
      segment.file_offset = p_offset.value();
      segment.file_size = p_filesz.value();
      segment.virtual_address = p_vaddr.value();
      segment.virtual_size = p_memsz.value();
      segment.readable = (p_flags.value() & 4U) != 0;
      segment.writable = (p_flags.value() & 2U) != 0;
      segment.executable = (p_flags.value() & 1U) != 0;
      image.segments.push_back(segment);
      if (!have_load || p_vaddr.value() < lowest_load) {
        lowest_load = p_vaddr.value();
        have_load = true;
      }
    }
  }
  image.image_base = have_load ? lowest_load : 0;

  // Section headers: two passes so names can be resolved after the string
  // table has been validated.
  std::uint64_t sh_count = section_count.value();
  if (sh_count == 0 && section_offset.value() != 0) {
    // ELF reserves sh_size of section 0 for the real count when shnum is 0.
    std::uint64_t extended_offset = 0;
    if (!checked::add_overflow(section_offset.value(), is_64 ? 32 : 20, extended_offset)) {
      return elf_error(Status::InvalidInput, "elf.section_header_overflow",
                       "section header table overflows", section_offset.value());
    }
    auto extended = read_word(extended_offset);
    if (!extended) {
      return extended.diagnostic();
    }
    sh_count = extended.value();
    if (sh_count > kMaxSections) {
      return elf_error(Status::ResourceLimit, "elf.too_many_sections",
                       "extended section count exceeds the limit", is_64 ? 60 : 48);
    }
  }
  std::uint64_t shstr = shstr_index.value();
  if (shstr == 0xFFFFU && section_offset.value() != 0) {
    // sh_link of section 0 holds the real string-table index.
    std::uint64_t extended_offset = 0;
    if (!checked::add_overflow(section_offset.value(), is_64 ? 40 : 24, extended_offset)) {
      return elf_error(Status::InvalidInput, "elf.section_header_overflow",
                       "section header table overflows", section_offset.value());
    }
    auto extended = read32(extended_offset);
    if (!extended) {
      return extended.diagnostic();
    }
    shstr = extended.value();
  }

  std::vector<RawSection> raw_sections;
  if (sh_count != 0) {
    const std::uint64_t section_header_size = is_64 ? 64 : 40;
    if (section_entry_size.value() < section_header_size) {
      return elf_error(Status::InvalidInput, "elf.bad_section_header_size",
                       "section header entry is too small", is_64 ? 58 : 46);
    }
    if (sh_count > kMaxSections) {
      return elf_error(Status::ResourceLimit, "elf.too_many_sections",
                       "section count exceeds the limit", is_64 ? 60 : 48);
    }
    raw_sections.reserve(static_cast<std::size_t>(sh_count));
    for (std::uint64_t i = 0; i < sh_count; ++i) {
      std::uint64_t header_offset = 0;
      if (checked::add_overflow(section_offset.value(), i * section_entry_size.value(),
                                header_offset)) {
        return elf_error(Status::InvalidInput, "elf.section_header_overflow",
                         "section header table overflows", is_64 ? 40 : 32);
      }
      auto header = reader.slice(header_offset, section_header_size);
      if (!header) {
        return header.diagnostic();
      }
      const ByteReader sh(header.value());
      RawSection raw;
      auto name_offset = sh.u32(0, endian);
      auto sh_type = sh.u32(4, endian);
      bool ok = name_offset.has_value() && sh_type.has_value();
      std::uint64_t flags = 0;
      std::uint64_t address = 0;
      std::uint64_t offset = 0;
      std::uint64_t size = 0;
      std::uint32_t link = 0;
      std::uint64_t alignment = 0;
      std::uint64_t entry_size = 0;
      if (is_64) {
        auto f = sh.u64(8, endian);
        auto a = sh.u64(16, endian);
        auto o = sh.u64(24, endian);
        auto s = sh.u64(32, endian);
        auto l = sh.u32(40, endian);
        auto al = sh.u64(48, endian);
        auto es = sh.u64(56, endian);
        ok = ok && f && a && o && s && l && al && es;
        if (ok) {
          flags = f.value();
          address = a.value();
          offset = o.value();
          size = s.value();
          link = l.value();
          alignment = al.value();
          entry_size = es.value();
        }
      } else {
        // Elf32_Shdr: flags and addresses are 32-bit.
        auto f = sh.u32(8, endian);
        auto a = sh.u32(12, endian);
        auto o = sh.u32(16, endian);
        auto s = sh.u32(20, endian);
        auto l = sh.u32(24, endian);
        auto al = sh.u32(32, endian);
        auto es = sh.u32(36, endian);
        ok = ok && f && a && o && s && l && al && es;
        if (ok) {
          flags = f.value();
          address = a.value();
          offset = o.value();
          size = s.value();
          link = l.value();
          alignment = al.value();
          entry_size = es.value();
        }
      }
      if (!ok) {
        return elf_error(Status::InternalError, "elf.section_header_read",
                         "failed to read a validated section header", header_offset);
      }
      raw.name_offset = name_offset.value();
      raw.type = sh_type.value();
      raw.flags = flags;
      raw.address = address;
      raw.offset = offset;
      raw.size = size;
      raw.link = link;
      raw.alignment = alignment;
      raw.entry_size = entry_size;
      if (raw.type != 8 /* SHT_NOBITS */ &&
          !checked::in_range(raw.offset, raw.size, reader.size())) {
        return elf_error(Status::InvalidInput, "elf.section_out_of_bounds",
                         "section extends past end of file", raw.offset);
      }
      raw_sections.push_back(raw);
    }
  }

  std::string_view string_table;
  if (shstr < raw_sections.size() && raw_sections[shstr].type != 8) {
    auto table = reader.slice(raw_sections[shstr].offset, raw_sections[shstr].size);
    if (!table) {
      return table.diagnostic();
    }
    string_table = std::string_view(reinterpret_cast<const char*>(table.value().data()),
                                    static_cast<std::size_t>(table.value().size()));
  }

  for (std::size_t i = 0; i < raw_sections.size(); ++i) {
    const RawSection& raw = raw_sections[i];
    Section section;
    section.id = SectionId{i + 1};
    if (!string_table.empty() && raw.name_offset < string_table.size()) {
      section.name = sanitize_name(string_table.substr(
          raw.name_offset, string_table.find('\0', raw.name_offset) - raw.name_offset));
    } else {
      section.name = "<unnamed>";
    }
    section.type = "elf_section";
    section.file_offset = raw.offset;
    section.file_size = raw.type == 8 ? 0 : raw.size;
    section.address = raw.address;
    section.virtual_size = raw.size;
    section.alignment = raw.alignment;
    section.has_file_data = raw.type != 8;
    section.readable = (raw.flags & 0x2U) != 0;      // SHF_ALLOC
    section.writable = (raw.flags & 0x1U) != 0;      // SHF_WRITE
    section.executable = (raw.flags & 0x4U) != 0;    // SHF_EXECINSTR
    section.compressed = (raw.flags & 0x800U) != 0;  // SHF_COMPRESSED
    image.sections.push_back(std::move(section));
  }

  // A file-backed section wholly inside PT_GNU_RELRO is read-only once the loader has
  // applied relocations (G21-T6-S2). The flag records the segment only: the file bytes are
  // pre-relocation values, so no reader may trust them as runtime values. Ranges are
  // indexed by start with a prefix maximum end, so each section needs one lookup instead
  // of a scan over every range (the prefix maximum is the end of a single range whose
  // start is at or before the section, which is exactly the containment test below).
  std::sort(relro_ranges.begin(), relro_ranges.end());
  std::vector<std::uint64_t> relro_prefix_end;
  relro_prefix_end.reserve(relro_ranges.size());
  std::uint64_t widest_end = 0;
  for (const auto& [begin, end] : relro_ranges) {
    (void)begin;
    widest_end = std::max(widest_end, end);
    relro_prefix_end.push_back(widest_end);
  }
  for (Section& section : image.sections) {
    if (!section.has_file_data || relro_ranges.empty()) {
      continue;
    }
    const std::uint64_t size = section.virtual_size != 0 ? section.virtual_size : section.file_size;
    const auto first_after = std::upper_bound(
        relro_ranges.begin(), relro_ranges.end(), section.address,
        [](std::uint64_t address, const std::pair<std::uint64_t, std::uint64_t>& known) {
          return address < known.first;
        });
    if (first_after == relro_ranges.begin()) {
      continue;
    }
    const std::uint64_t containing_end =
        relro_prefix_end[static_cast<std::size_t>(first_after - relro_ranges.begin()) - 1];
    if (section.address <= containing_end && size <= containing_end - section.address) {
      section.read_only_after_relocation = true;
    }
  }

  // Symbols from .symtab and .dynsym.
  using Key = std::tuple<std::string, std::uint64_t, std::uint8_t, bool>;
  std::set<Key> seen;
  std::size_t symbol_count = 0;
  const std::uint64_t symbol_entry_size = is_64 ? 24 : 16;
  // ARM code-state hints (G13): mapping symbols ($t/$a/$x/$d), Thumb function symbols (low bit
  // of st_value) and the entry point's low bit. Mapping symbols in a section win over the other
  // two there, because they are the linker's own statement about every byte.
  struct ArmMappingMarker {
    std::uint16_t section = 0;
    std::uint64_t address = 0;
    bool thumb = false;
  };
  std::vector<ArmMappingMarker> arm_markers;
  std::vector<std::pair<std::uint16_t, ThumbRange>> arm_function_hints;
  // Every ARM function start (masked), used to bound a hint that has no size of its own.
  std::vector<std::pair<std::uint16_t, std::uint64_t>> arm_function_starts;
  for (const RawSection& raw : raw_sections) {
    if (raw.type != 2 && raw.type != 11) {
      continue;
    }
    if (raw.entry_size < symbol_entry_size || raw.link >= raw_sections.size()) {
      continue;
    }
    const RawSection& strings = raw_sections[raw.link];
    if (strings.type == 8 || strings.size == 0) {
      continue;
    }
    if (!checked::in_range(strings.offset, strings.size, reader.size())) {
      return elf_error(Status::InvalidInput, "elf.symbol_strings_out_of_bounds",
                       "symbol string table extends past end of file", strings.offset);
    }
    auto string_bytes = reader.slice(strings.offset, strings.size);
    if (!string_bytes) {
      return string_bytes.diagnostic();
    }
    const auto* str_data = reinterpret_cast<const char*>(string_bytes.value().data());
    const std::string_view str_view(str_data, static_cast<std::size_t>(strings.size));

    const std::uint64_t count = raw.size / raw.entry_size;
    for (std::uint64_t i = 0; i < count; ++i) {
      if (symbol_count >= kMaxSymbols) {
        return elf_error(Status::ResourceLimit, "elf.too_many_symbols",
                         "symbol count exceeds the limit", raw.offset);
      }
      std::uint64_t entry_offset = 0;
      if (checked::add_overflow(raw.offset, i * raw.entry_size, entry_offset)) {
        return elf_error(Status::InvalidInput, "elf.symbol_overflow", "symbol table overflows",
                         raw.offset);
      }
      auto symbol_entry = reader.slice(entry_offset, symbol_entry_size);
      if (!symbol_entry) {
        return symbol_entry.diagnostic();
      }
      const ByteReader sym(symbol_entry.value());
      auto name_offset = sym.u32(0, endian);
      bool ok = name_offset.has_value();
      std::uint8_t info = 0;
      std::uint16_t section_index = 0;
      std::uint64_t value = 0;
      std::uint64_t size = 0;
      if (is_64) {
        // Elf64_Sym: name, info, other, shndx, value, size.
        auto info_byte = sym.u8(4);
        auto other_byte = sym.u8(5);
        auto shndx = sym.u16(6, endian);
        auto v = sym.u64(8, endian);
        auto s = sym.u64(16, endian);
        ok = ok && info_byte && other_byte && shndx && v && s;
        if (ok) {
          info = info_byte.value();
          section_index = shndx.value();
          value = v.value();
          size = s.value();
        }
      } else {
        // Elf32_Sym: name, value, size, info, other, shndx.
        auto v = sym.u32(4, endian);
        auto s = sym.u32(8, endian);
        auto info_byte = sym.u8(12);
        auto other_byte = sym.u8(13);
        auto shndx = sym.u16(14, endian);
        ok = ok && v && s && info_byte && other_byte && shndx;
        if (ok) {
          info = info_byte.value();
          section_index = shndx.value();
          value = v.value();
          size = s.value();
        }
      }
      if (!ok) {
        return elf_error(Status::InternalError, "elf.symbol_read",
                         "failed to read a validated symbol", entry_offset);
      }
      ++symbol_count;

      const std::uint8_t symbol_type = static_cast<std::uint8_t>(info & 0x0FU);
      if (symbol_type == 3 || symbol_type == 4) {  // STT_SECTION, STT_FILE
        continue;
      }
      if (name_offset.value() == 0 || name_offset.value() >= str_view.size()) {
        continue;
      }
      const std::size_t available = str_view.size() - name_offset.value();
      const std::size_t max_length =
          available < kMaxNameLength ? available : static_cast<std::size_t>(kMaxNameLength);
      const std::string_view raw_name = str_view.substr(name_offset.value(), max_length);
      const std::size_t terminator = raw_name.find('\0');
      if (terminator == std::string_view::npos) {
        return elf_error(Status::InvalidInput, "elf.unterminated_symbol_name",
                         "symbol name is not NUL-terminated", entry_offset);
      }
      if (terminator == 0) {
        continue;
      }
      // ARM/AArch64/RISC-V mapping symbols ($x, $d, $a, $t, optionally
      // ".suffix") mark code/data transitions; they are not names. On ARM the
      // $t/$a ones are kept as code-state hints (G13).
      if (symbol_type == 0 && (info >> 4U) == 0 && terminator >= 2 && raw_name[0] == '$' &&
          (raw_name[1] == 'x' || raw_name[1] == 'd' || raw_name[1] == 'a' || raw_name[1] == 't') &&
          (terminator == 2 || raw_name[2] == '.')) {
        if (image.architecture == Architecture::Arm && section_index < raw_sections.size()) {
          arm_markers.push_back(
              ArmMappingMarker{section_index, value & ~std::uint64_t{1}, raw_name[1] == 't'});
        }
        continue;
      }
      Symbol symbol;
      symbol.name = sanitize_name(raw_name.substr(0, terminator));
      std::uint64_t symbol_address = value;
      if (image.architecture == Architecture::Arm && (symbol_type == 2 || symbol_type == 10) &&
          section_index != 0 && section_index < raw_sections.size()) {
        // On ARM bit 0 of a function's value is the Thumb state, not part of the address.
        arm_function_starts.emplace_back(section_index, value & ~std::uint64_t{1});
        if ((symbol_address & 1U) != 0) {
          symbol_address &= ~std::uint64_t{1};
          arm_function_hints.emplace_back(section_index, ThumbRange{symbol_address, size});
        }
      }
      symbol.address = symbol_address;
      symbol.size = size;
      symbol.imported = section_index == 0;
      const std::uint8_t binding = static_cast<std::uint8_t>(info >> 4U);
      symbol.binding = binding == 0   ? SymbolBinding::Local
                       : binding == 1 ? SymbolBinding::Global
                       : binding == 2 ? SymbolBinding::Weak
                                      : SymbolBinding::Unknown;
      symbol.kind = symbol_type == 2 || symbol_type == 10 ? SymbolKind::Function
                    : symbol_type == 1                    ? SymbolKind::Object
                                                          : SymbolKind::Unknown;
      symbol.exported = !symbol.imported && binding != 0;
      if (symbol.imported) {
        symbol.kind = SymbolKind::Import;
        symbol.exported = false;
      }
      if (symbol.name == "<unnamed>") {
        continue;
      }
      const bool inserted = seen.emplace(symbol.name, symbol.address,
                                         static_cast<std::uint8_t>(symbol.kind), symbol.imported)
                                .second;
      if (inserted) {
        image.symbols.push_back(std::move(symbol));
      }
    }
  }

  if (image.architecture == Architecture::Arm) {
    const auto section_end = [&](std::uint16_t index) {
      const RawSection& section = raw_sections[index];
      return section.address > std::numeric_limits<std::uint64_t>::max() - section.size
                 ? std::numeric_limits<std::uint64_t>::max()
                 : section.address + section.size;
    };
    // The entry point's low bit names the state of the entry function (ARM ELF), not an address.
    const bool entry_thumb = image.entry_point != 0 && (image.entry_point & 1U) != 0;
    if (entry_thumb) {
      image.entry_point &= ~std::uint64_t{1};
    }
    // Mapping symbols are authoritative over a whole section: between $t and the next marker
    // the code is Thumb. The entry point and function symbols only fill a section that has no
    // mapping symbols at all.
    std::stable_sort(arm_markers.begin(), arm_markers.end(),
                     [](const ArmMappingMarker& a, const ArmMappingMarker& b) {
                       return a.section != b.section ? a.section < b.section
                                                     : a.address < b.address;
                     });
    std::set<std::uint16_t> mapped_sections;
    std::vector<ThumbRange> ranges;
    std::size_t i = 0;
    while (i < arm_markers.size()) {
      std::size_t j = i;
      while (j < arm_markers.size() && arm_markers[j].section == arm_markers[i].section) {
        ++j;
      }
      mapped_sections.insert(arm_markers[i].section);
      const RawSection& section = raw_sections[arm_markers[i].section];
      const std::uint64_t end_of_section = section_end(arm_markers[i].section);
      std::uint64_t run_start = 0;
      bool run_thumb = false;
      for (std::size_t k = i; k < j; ++k) {
        const ArmMappingMarker& marker = arm_markers[k];
        if (marker.thumb && !run_thumb) {
          run_start = std::clamp(marker.address, section.address, end_of_section);
          run_thumb = true;
        } else if (!marker.thumb && run_thumb) {
          const std::uint64_t end = std::clamp(marker.address, run_start, end_of_section);
          if (end > run_start) {
            ranges.push_back(ThumbRange{run_start, end - run_start});
          }
          run_thumb = false;
        }
      }
      if (run_thumb && end_of_section > run_start) {
        ranges.push_back(ThumbRange{run_start, end_of_section - run_start});
      }
      i = j;
    }
    // The entry point is a function start even when it is A32: a hint that has no size of its
    // own stops there instead of running to the end of the section.
    std::optional<std::uint16_t> entry_section;
    if (image.entry_point != 0) {
      for (std::size_t index = 0; index < raw_sections.size(); ++index) {
        const RawSection& section = raw_sections[index];
        if ((section.flags & 0x4U) != 0 && image.entry_point >= section.address &&
            image.entry_point - section.address < section.size) {
          entry_section = static_cast<std::uint16_t>(index);
          arm_function_starts.emplace_back(*entry_section, image.entry_point);
          break;
        }
      }
    }
    std::sort(arm_function_starts.begin(), arm_function_starts.end());
    // The next known function start after `address` in `index`, or the section's end.
    const auto next_start = [&](std::uint16_t index, std::uint64_t address) {
      const auto next = std::upper_bound(arm_function_starts.begin(), arm_function_starts.end(),
                                         std::pair<std::uint16_t, std::uint64_t>{index, address});
      return next != arm_function_starts.end() && next->first == index ? next->second
                                                                       : section_end(index);
    };
    if (entry_thumb && entry_section.has_value() && mapped_sections.count(*entry_section) == 0) {
      const std::uint64_t end =
          std::min(next_start(*entry_section, image.entry_point), section_end(*entry_section));
      if (end > image.entry_point) {
        ranges.push_back(ThumbRange{image.entry_point, end - image.entry_point});
      }
    }
    for (const auto& [section_index, hint] : arm_function_hints) {
      if (section_index >= raw_sections.size() || mapped_sections.count(section_index) != 0) {
        continue;
      }
      const std::uint64_t end_of_section = section_end(section_index);
      const std::uint64_t start = std::min(hint.address, end_of_section);
      const std::uint64_t hint_end =
          hint.size == 0 ? next_start(section_index, start)
                         : (hint.address > std::numeric_limits<std::uint64_t>::max() - hint.size
                                ? end_of_section
                                : hint.address + hint.size);
      const std::uint64_t end = std::min(hint_end, end_of_section);
      if (end > start) {
        ranges.push_back(ThumbRange{start, end - start});
      }
    }
    std::sort(ranges.begin(), ranges.end(),
              [](const ThumbRange& a, const ThumbRange& b) { return a.address < b.address; });
    for (const ThumbRange& range : ranges) {
      if (range.size == 0) {
        continue;
      }
      if (!image.thumb_ranges.empty() && range.address <= image.thumb_ranges.back().end()) {
        const std::uint64_t end = std::max(image.thumb_ranges.back().end(), range.end());
        image.thumb_ranges.back().size = end - image.thumb_ranges.back().address;
      } else {
        image.thumb_ranges.push_back(range);
      }
    }
  }

  if (raw_sections.empty()) {
    image.partial = true;
    image.add_diagnostic(Status::Partial, "elf.no_sections",
                         "section headers are unavailable (stripped image)");
  }
  return {};
}

}  // namespace donkey::binary::detail
