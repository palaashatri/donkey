#include "donkey/binary/code_pointers.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <set>
#include <tuple>

#include "donkey/binary/byte_reader.h"
#include "donkey/core/checked.h"

#include "elf_dynamic.h"

namespace donkey {

namespace {

using binary::detail::kMaxRelocationEntries;
using binary::detail::kSymbolEntrySize;

/// A pointer-sized read from the file at a file offset.
std::optional<std::uint64_t> word_at_file(const BinaryImage& image, std::span<const std::byte> file,
                                          std::uint64_t offset, unsigned width) {
  const ByteReader reader(file);
  if (width == 8) {
    auto value = reader.u64(offset, image.endian);
    return value ? std::optional<std::uint64_t>(value.value()) : std::nullopt;
  }
  if (width == 4) {
    auto value = reader.u32(offset, image.endian);
    return value ? std::optional<std::uint64_t>(value.value()) : std::nullopt;
  }
  return std::nullopt;
}

/// The pointer at `address`, or nothing unless every one of its bytes is file data,
/// mapped contiguously (a pointer across a gap between two mappings would read
/// unrelated bytes).
std::optional<std::uint64_t> pointer_at(const BinaryImage& image, std::span<const std::byte> file,
                                        std::uint64_t address, unsigned width) {
  if (width != 4 && width != 8) {
    return std::nullopt;
  }
  if (address > std::numeric_limits<std::uint64_t>::max() - (width - 1U)) {
    return std::nullopt;
  }
  auto offset = image.va_to_file_offset(address);
  if (!offset) {
    return std::nullopt;
  }
  for (unsigned byte = 1; byte < width; ++byte) {
    auto mapped = image.va_to_file_offset(address + byte);
    if (!mapped || mapped.value() != offset.value() + byte) {
      return std::nullopt;
    }
  }
  return word_at_file(image, file, offset.value(), width);
}

/// The section a relocated place lies in, if it is data: file-backed and not
/// executable. A place in code is not evidence of a function stored in data.
const Section* data_section_at(const BinaryImage& image, std::uint64_t address) {
  const Section* section = image.section_for_va(address);
  if (section == nullptr || section->executable || !section->has_file_data) {
    return nullptr;
  }
  return section;
}

/// A dynamic symbol a relocation names: its value and whether it is defined in
/// this image.
struct SymbolValue {
  std::uint64_t value = 0;
  bool defined = false;
};

SymbolValue symbol_value(const BinaryImage& image, std::span<const std::byte> file,
                         std::uint64_t index, unsigned pointer) {
  SymbolValue out;
  const Section* symbols = nullptr;
  for (const Section& section : image.sections) {
    if (section.name == ".dynsym") {
      symbols = &section;
      break;
    }
  }
  if (symbols == nullptr || !symbols->has_file_data ||
      !checked::in_range(symbols->file_offset, symbols->file_size, file.size())) {
    return out;
  }
  const std::uint64_t entry_size = pointer == 8 ? kSymbolEntrySize : 16;
  if (index >= symbols->file_size / entry_size) {
    return out;
  }
  const std::uint64_t at = symbols->file_offset + index * entry_size;
  // Elf64_Sym: st_name (4), st_info (1), st_other (1), st_shndx (2), st_value (8).
  // Elf32_Sym: st_name (4), st_value (4), st_size (4), st_info (1), st_other (1),
  // st_shndx (2).
  const ByteReader reader(file);
  auto section_index = reader.u16(at + (pointer == 8 ? 6U : 14U), image.endian);
  auto value = word_at_file(image, file, at + (pointer == 8 ? 8U : 4U), pointer);
  if (!section_index || !value) {
    return out;
  }
  out.value = value.value();
  out.defined = section_index.value() != 0;
  return out;
}

class Collector {
 public:
  Collector(const BinaryImage& image, std::size_t max_entries)
      : image_(image), max_entries_(max_entries), pointer_(image.bits == 32 ? 4U : 8U) {}

  /// Records the address when it is executable. Returns false when the cap is
  /// reached (the entry is not added and the scan should stop).
  bool add(std::uint64_t address, std::uint64_t place, CodePointerSource source) {
    if (capped_) {
      return false;
    }
    if (!image_.is_executable_address(address)) {
      return true;
    }
    const std::tuple key{address, place, static_cast<std::uint8_t>(source)};
    if (!seen_.insert(key).second) {
      return true;
    }
    if (out_.pointers.size() >= max_entries_) {
      capped_ = true;
      return false;
    }
    out_.pointers.push_back(CodePointer{address, place, source});
    return true;
  }

  void mark_capped() { capped_ = true; }
  void mark_unreadable() { unreadable_ = true; }

  CodePointerScan finish() {
    out_.capped = capped_;
    out_.unreadable = unreadable_;
    return std::move(out_);
  }

  [[nodiscard]] unsigned pointer_size() const { return pointer_; }
  [[nodiscard]] bool capped() const { return capped_; }

 private:
  const BinaryImage& image_;
  std::size_t max_entries_;
  unsigned pointer_;
  bool capped_ = false;
  bool unreadable_ = false;
  std::set<std::tuple<std::uint64_t, std::uint64_t, std::uint8_t>> seen_;
  CodePointerScan out_;
};

/// ELF dynamic relocations that name a code address in data: RELATIVE and IRELATIVE
/// entries (their addend or place is an address of this image), and absolute or
/// GLOB_DAT entries against a defined symbol.
void read_elf_relocations(Collector& collector, const BinaryImage& image,
                          std::span<const std::byte> file) {
  const unsigned pointer = collector.pointer_size();
  const std::uint32_t relative = binary::detail::relative_relocation_type(image.architecture);
  const std::uint32_t irelative = binary::detail::irelative_relocation_type(image.architecture);
  std::uint32_t absolute = 0;
  std::uint32_t glob_dat = 0;
  switch (image.architecture) {
    case Architecture::X86_64:
      absolute = 1;  // R_X86_64_64
      glob_dat = 6;  // R_X86_64_GLOB_DAT
      break;
    case Architecture::X86:
      absolute = 1;  // R_386_32
      glob_dat = 6;  // R_386_GLOB_DAT
      break;
    case Architecture::AArch64:
      absolute = 257;   // R_AARCH64_ABS64
      glob_dat = 1025;  // R_AARCH64_GLOB_DAT
      break;
    case Architecture::Arm:
      absolute = 2;   // R_ARM_ABS32
      glob_dat = 21;  // R_ARM_GLOB_DAT
      break;
    default:
      break;
  }
  std::uint64_t processed = 0;
  for (const Section& section : image.sections) {
    const bool rela = section.name == ".rela.dyn";
    const bool rel = section.name == ".rel.dyn";
    if ((!rela && !rel) || !section.has_file_data) {
      continue;
    }
    if (collector.capped()) {
      return;
    }
    if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
      collector.mark_unreadable();
      return;
    }
    const std::uint64_t entry_size = pointer * (rela ? 3U : 2U);
    const std::uint64_t count = section.file_size / entry_size;
    for (std::uint64_t i = 0; i < count; ++i) {
      if (processed >= kMaxRelocationEntries) {
        collector.mark_capped();
        return;
      }
      ++processed;
      const std::uint64_t at = section.file_offset + i * entry_size;
      const auto place = word_at_file(image, file, at, pointer);
      const auto info = word_at_file(image, file, at + pointer, pointer);
      if (!place || !info) {
        collector.mark_unreadable();
        return;
      }
      const std::uint32_t type =
          static_cast<std::uint32_t>(pointer == 8 ? (*info & 0xffffffffU) : (*info & 0xffU));
      const std::uint64_t symbol_index = pointer == 8 ? (*info >> 32U) : (*info >> 8U);
      if (type == 0 || data_section_at(image, *place) == nullptr) {
        continue;
      }
      std::optional<std::uint64_t> target;
      if (type == relative || type == irelative) {
        target = rela ? word_at_file(image, file, at + 2U * pointer, pointer)
                      : pointer_at(image, file, *place, pointer);
      } else if ((type == absolute || type == glob_dat) && symbol_index != 0) {
        const SymbolValue symbol = symbol_value(image, file, symbol_index, pointer);
        const auto addend = rela ? word_at_file(image, file, at + 2U * pointer, pointer)
                                 : pointer_at(image, file, *place, pointer);
        if (symbol.defined && addend.has_value() &&
            symbol.value <= std::numeric_limits<std::uint64_t>::max() - *addend) {
          target = symbol.value + *addend;
        }
      }
      if (target.has_value() && !collector.add(*target, *place, CodePointerSource::Relocation)) {
        return;
      }
    }
  }
}

/// PE base relocations (`.reloc`): each DIR64 or HIGHLOW entry names a place whose
/// stored pointer is fixed up when the image loads. The stored value is the
/// preferred VA, which is what BinaryImage addresses are.
void read_pe_base_relocations(Collector& collector, const BinaryImage& image,
                              std::span<const std::byte> file) {
  const Section* table = nullptr;
  for (const Section& section : image.sections) {
    if (section.name == ".reloc") {
      table = &section;
      break;
    }
  }
  if (table == nullptr || !table->has_file_data || table->file_size == 0) {
    return;
  }
  if (!checked::in_range(table->file_offset, table->file_size, file.size())) {
    collector.mark_unreadable();
    return;
  }
  const ByteReader reader(file);
  std::uint64_t processed = 0;
  std::uint64_t cursor = 0;
  while (table->file_size - cursor >= 8) {
    auto page = reader.u32(table->file_offset + cursor, Endian::Little);
    auto block = reader.u32(table->file_offset + cursor + 4, Endian::Little);
    if (!page || !block || block.value() < 8 || block.value() > table->file_size - cursor) {
      collector.mark_unreadable();
      return;
    }
    const std::uint64_t block_end = cursor + block.value();
    for (std::uint64_t entry = cursor + 8; block_end - entry >= 2; entry += 2) {
      if (processed >= kMaxRelocationEntries) {
        collector.mark_capped();
        return;
      }
      ++processed;
      auto raw = reader.u16(table->file_offset + entry, Endian::Little);
      if (!raw) {
        collector.mark_unreadable();
        return;
      }
      const std::uint16_t type = raw.value() >> 12U;
      const std::uint16_t offset = raw.value() & 0xfffU;
      // DIR64 (10) and HIGHLOW (3) fix up a full pointer. Other types patch part of
      // one (HIGH, LOW, HIGHADJ) or an instruction, and name no address.
      const unsigned width = type == 10 ? 8U : type == 3 ? 4U : 0U;
      if (width == 0) {
        continue;
      }
      std::uint64_t place = 0;
      if (checked::add_overflow(image.image_base, page.value(), place) ||
          checked::add_overflow(place, offset, place)) {
        continue;
      }
      if (data_section_at(image, place) == nullptr) {
        continue;
      }
      const auto value = pointer_at(image, file, place, width);
      if (value.has_value() && !collector.add(*value, place, CodePointerSource::Relocation)) {
        return;
      }
    }
    cursor += block.value();
  }
}

/// True for a section that holds format metadata, not program data: relocation
/// tables, symbol and string tables, the dynamic table, versioning, notes,
/// debug data and exception/unwind tables. Scanning them as pointer tables
/// would read the linker's own bookkeeping (a relocation's addend, a symbol's
/// value) as data pointers and could fill the entry cap. A name this list does
/// not know is scanned; the boundary and function-coverage checks of the
/// analysis still decide what becomes a function.
bool metadata_section(std::string_view name) {
  const auto starts = [&](std::string_view prefix) { return name.rfind(prefix, 0) == 0; };
  return starts(".rel") || starts(".dyn") || starts(".gnu.") || starts(".hash") ||
         starts(".symtab") || starts(".strtab") || starts(".shstrtab") || starts(".note") ||
         starts(".debug") || starts(".comment") || starts(".eh_frame") ||
         starts(".gcc_except_table") || starts(".ARM.exidx") || starts(".ARM.extab") ||
         name == ".interp" || name == ".reloc" || name == ".idata" || name == ".edata" ||
         name == ".pdata" || name == ".xdata" || name == ".rsrc" || starts("__unwind") ||
         starts("__eh_frame") || starts("__gcc_except_tab");
}

/// Pointer-sized words at pointer-aligned offsets of each data section. A section
/// at address 0 is a non-allocated one (symbols, debug data), never loaded data.
void read_data_words(Collector& collector, const BinaryImage& image,
                     std::span<const std::byte> file) {
  const unsigned pointer = collector.pointer_size();
  const ByteReader reader(file);
  for (const Section& section : image.sections) {
    if (collector.capped()) {
      return;
    }
    if (!section.readable || section.executable || !section.has_file_data || section.address == 0 ||
        section.file_size == 0 || metadata_section(section.name)) {
      continue;
    }
    if (!checked::in_range(section.file_offset, section.file_size, file.size())) {
      continue;
    }
    const std::uint64_t count = section.file_size / pointer;
    for (std::uint64_t i = 0; i < count; ++i) {
      const std::uint64_t offset = section.file_offset + i * pointer;
      std::optional<std::uint64_t> word;
      if (pointer == 8) {
        auto value = reader.u64(offset, image.endian);
        if (value) {
          word = value.value();
        }
      } else {
        auto value = reader.u32(offset, image.endian);
        if (value) {
          word = value.value();
        }
      }
      if (!word) {
        break;
      }
      if (*word == 0) {
        continue;
      }
      std::uint64_t place = 0;
      if (checked::add_overflow(section.address, i * pointer, place)) {
        break;
      }
      if (!collector.add(*word, place, CodePointerSource::Word)) {
        return;
      }
    }
  }
}

}  // namespace

const char* code_pointer_source_name(CodePointerSource source) noexcept {
  switch (source) {
    case CodePointerSource::Word:
      return "word";
    case CodePointerSource::Relocation:
      return "relocation";
  }
  return "unknown";
}

CodePointerScan read_code_pointers(const BinaryImage& image, std::span<const std::byte> file,
                                   std::size_t max_entries) {
  Collector collector(image, max_entries);
  // Relocations first: the strongest evidence survives the cap.
  if (image.format == BinaryFormat::Elf) {
    read_elf_relocations(collector, image, file);
  } else if (image.format == BinaryFormat::Pe) {
    read_pe_base_relocations(collector, image, file);
  }
  read_data_words(collector, image, file);
  return collector.finish();
}

}  // namespace donkey
