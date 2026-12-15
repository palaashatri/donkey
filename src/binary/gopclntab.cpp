#include "donkey/binary/gopclntab.h"

#include <limits>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::uint32_t kMagicGo12 = 0xfffffffbU;
constexpr std::uint32_t kMagicGo116 = 0xfffffffaU;
constexpr std::uint32_t kMagicGo118 = 0xfffffff0U;
constexpr std::uint32_t kMagicGo120 = 0xfffffff1U;

Diagnostic go_error(Status status, std::string code, std::string message, std::uint64_t offset) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

Diagnostic bad_header(std::string message, std::uint64_t offset) {
  return go_error(Status::InvalidInput, "gopclntab.bad_header", std::move(message), offset);
}

Diagnostic truncated_table(std::string message, std::uint64_t offset) {
  return go_error(Status::InvalidInput, "gopclntab.truncated", std::move(message), offset);
}

/// True when `count` items of `item_size` bytes from `offset` lie inside `limit`.
bool array_fits(std::uint64_t offset, std::uint64_t count, std::uint64_t item_size,
                std::uint64_t limit) {
  std::uint64_t bytes = 0;
  return !checked::mul_overflow(count, item_size, bytes) && checked::in_range(offset, bytes, limit);
}

/// The pointer-sized word at `offset`. Callers check the range first; a failed read is 0.
std::uint64_t word_at(const ByteReader& reader, std::uint64_t offset, unsigned pointer_size,
                      Endian endian) {
  if (pointer_size == 4) {
    const auto value = reader.u32(offset, endian);
    return value ? value.value() : 0;
  }
  const auto value = reader.u64(offset, endian);
  return value ? value.value() : 0;
}

std::uint32_t u32_at(const ByteReader& reader, std::uint64_t offset, Endian endian) {
  const auto value = reader.u32(offset, endian);
  return value ? value.value() : 0;
}

std::uint8_t u8_at(const ByteReader& reader, std::uint64_t offset) {
  const auto value = reader.u8(offset);
  return value ? value.value() : 0;
}

/// The layout of one version, in the fields the read needs. Header words are the
/// pointer-sized words after the 8-byte common prefix (magic, pads, quantum, pointer size).
struct Layout {
  GoPcLnTabVersion version = GoPcLnTabVersion::Unknown;
  /// Bytes of one functab field: the pointer size before 1.18, four bytes from 1.18.
  std::uint64_t field_size = 0;
  /// Header words the header must hold, `nfunc` included.
  std::size_t header_words = 0;
  /// Offset of the `nameoff` field inside an `_func` record, and the record's minimum size.
  std::uint64_t nameoff_at = 0;
  std::uint64_t func_min_size = 0;
  /// Whether entry offsets are relative to the header's `textStart` word (1.18 and 1.20).
  bool relative_entry = false;
};

Layout layout_of(GoPcLnTabVersion version, unsigned pointer_size) {
  Layout layout;
  layout.version = version;
  switch (version) {
    case GoPcLnTabVersion::Go12:
      layout.field_size = pointer_size;
      layout.header_words = 1;  // nfunc; the functab follows it directly
      layout.nameoff_at = pointer_size;
      layout.func_min_size = pointer_size + 4;
      break;
    case GoPcLnTabVersion::Go116:
      layout.field_size = pointer_size;
      layout.header_words = 7;  // nfunc, nfiles, funcname, cu, filetab, pctab, pcln offsets
      layout.nameoff_at = pointer_size;
      layout.func_min_size = pointer_size + 4;
      break;
    case GoPcLnTabVersion::Go118:
    case GoPcLnTabVersion::Go120:
      layout.field_size = 4;
      layout.header_words = 8;  // as 1.16 with textStart before the funcname offset
      layout.nameoff_at = 4;
      layout.func_min_size = 8;
      layout.relative_entry = true;
      break;
    case GoPcLnTabVersion::Unknown:
      break;
  }
  return layout;
}

bool printable_name(std::span<const std::byte> bytes) {
  if (bytes.empty()) {
    return false;
  }
  for (const std::byte byte : bytes) {
    const auto value = static_cast<unsigned char>(byte);
    if (value < 0x20U || value > 0x7EU) {
      return false;
    }
  }
  return true;
}

}  // namespace

const char* go_pclntab_version_name(GoPcLnTabVersion version) noexcept {
  switch (version) {
    case GoPcLnTabVersion::Go12:
      return "go1.2";
    case GoPcLnTabVersion::Go116:
      return "go1.16";
    case GoPcLnTabVersion::Go118:
      return "go1.18";
    case GoPcLnTabVersion::Go120:
      return "go1.20";
    case GoPcLnTabVersion::Unknown:
      return "unknown";
  }
  return "unknown";
}

Result<GoPcLnTabReadResult> read_gopclntab(std::span<const std::byte> section,
                                           unsigned pointer_size, Endian endian,
                                           std::size_t max_functions) {
  if (pointer_size != 4 && pointer_size != 8) {
    return bad_header("a .gopclntab pointer size is 4 or 8 bytes", 7);
  }
  const ByteReader reader(section);
  const std::uint64_t size = reader.size();
  if (size < 8) {
    return truncated_table(".gopclntab is shorter than its common header", 0);
  }
  GoPcLnTabVersion version = GoPcLnTabVersion::Unknown;
  switch (u32_at(reader, 0, endian)) {
    case kMagicGo12:
      version = GoPcLnTabVersion::Go12;
      break;
    case kMagicGo116:
      version = GoPcLnTabVersion::Go116;
      break;
    case kMagicGo118:
      version = GoPcLnTabVersion::Go118;
      break;
    case kMagicGo120:
      version = GoPcLnTabVersion::Go120;
      break;
    default:
      return go_error(Status::Unsupported, "gopclntab.unknown_version",
                      "the .gopclntab magic is not a Go 1.2, 1.16, 1.18 or 1.20 layout", 0);
  }
  if (u8_at(reader, 4) != 0 || u8_at(reader, 5) != 0) {
    return bad_header("the .gopclntab header pad bytes are not zero", 4);
  }
  const std::uint8_t quantum = u8_at(reader, 6);
  if (quantum != 1 && quantum != 2 && quantum != 4) {
    return bad_header("the .gopclntab quantum is not 1, 2 or 4", 6);
  }
  if (u8_at(reader, 7) != pointer_size) {
    return bad_header("the .gopclntab pointer size does not match the image", 7);
  }

  const Layout layout = layout_of(version, pointer_size);
  // The header holds its words after the common prefix; the functab follows in 1.2 and is
  // named by the pclnOffset word from 1.16.
  std::uint64_t header_bytes = 0;
  if (checked::mul_overflow(layout.header_words, pointer_size, header_bytes)) {
    return bad_header("the .gopclntab header size overflows", 8);
  }
  const std::uint64_t header_end = 8 + header_bytes;  // header_words is small; cannot overflow
  if (header_end > size) {
    return truncated_table("the .gopclntab header runs past its section", 8);
  }
  auto header_word = [&](std::size_t index) {
    return word_at(reader, 8 + index * pointer_size, pointer_size, endian);
  };
  const std::uint64_t nfunc = header_word(0);
  if (nfunc > max_functions) {
    return bad_header("the .gopclntab names more functions than the limit", 8);
  }

  std::uint64_t functab_offset = 0;
  std::uint64_t funcdata_base = 0;
  std::uint64_t funcname_base = 0;
  std::uint64_t text_start = 0;
  if (version == GoPcLnTabVersion::Go12) {
    // Before 1.16 the functab follows `nfunc`, and `_func` records and names are offsets
    // into the whole section.
    functab_offset = header_end;
  } else {
    // Words 2.. are the table offsets (1.16) or textStart then the table offsets (1.18+).
    // cu, filetab and pctab offsets are checked to lie inside the section even though only
    // the funcname and pcln offsets are followed.
    const std::size_t first_offset_word = layout.relative_entry ? 3 : 2;
    if (layout.relative_entry) {
      text_start = header_word(2);
    }
    funcname_base = header_word(first_offset_word);
    const std::uint64_t pcln_offset = header_word(first_offset_word + 4);
    for (std::size_t index = first_offset_word; index < layout.header_words; ++index) {
      const std::uint64_t offset = header_word(index);
      if (offset > size) {
        return truncated_table("a .gopclntab table offset lies outside its section",
                               8 + index * pointer_size);
      }
    }
    functab_offset = pcln_offset;
    funcdata_base = pcln_offset;
  }

  // The functab holds nfunc (pc, funcoff) pairs and the end sentinel's pc.
  std::uint64_t fields = 0;
  if (checked::mul_overflow(nfunc, 2, fields) || checked::add_overflow(fields, 1, fields) ||
      !array_fits(functab_offset, fields, layout.field_size, size)) {
    return truncated_table("the .gopclntab functab runs past its section", functab_offset);
  }

  auto functab_pc = [&](std::uint64_t index, std::uint64_t& pc) {
    const std::uint64_t at = functab_offset + index * 2 * layout.field_size;
    if (layout.relative_entry) {
      return !checked::add_overflow(text_start, u32_at(reader, at, endian), pc);
    }
    pc = word_at(reader, at, pointer_size, endian);
    return true;
  };
  auto functab_funcoff = [&](std::uint64_t index) {
    const std::uint64_t at = functab_offset + index * 2 * layout.field_size + layout.field_size;
    return layout.relative_entry ? static_cast<std::uint64_t>(u32_at(reader, at, endian))
                                 : word_at(reader, at, pointer_size, endian);
  };

  GoPcLnTabReadResult result;
  result.version = version;
  std::uint64_t previous_start = 0;
  bool have_previous = false;
  for (std::uint64_t i = 0; i < nfunc; ++i) {
    std::uint64_t start = 0;
    std::uint64_t end = 0;
    if (!functab_pc(i, start) || !functab_pc(i + 1, end) || start == 0 || end <= start ||
        (have_previous && start <= previous_start)) {
      ++result.malformed;
      continue;
    }
    std::uint64_t func_at = 0;
    if (checked::add_overflow(funcdata_base, functab_funcoff(i), func_at) ||
        !checked::in_range(func_at, layout.func_min_size, size)) {
      ++result.malformed;
      continue;
    }
    const auto nameoff =
        static_cast<std::int32_t>(u32_at(reader, func_at + layout.nameoff_at, endian));
    if (nameoff < 0) {
      ++result.malformed;
      continue;
    }
    std::uint64_t name_at = 0;
    if (checked::add_overflow(funcname_base, static_cast<std::uint32_t>(nameoff), name_at) ||
        name_at >= size) {
      ++result.malformed;
      continue;
    }
    // The name is the NUL-terminated string at the name offset. No NUL inside the section
    // (within the name cap, past which the name is only known to be too long) loses the
    // entry; a terminator found with unprintable, empty or over-cap bytes loses the name.
    const std::uint64_t scan_end =
        size - name_at < kGoPcLnTabMaxNameLength + 1 ? size : name_at + kGoPcLnTabMaxNameLength + 1;
    const auto remaining = section.subspan(static_cast<std::size_t>(name_at),
                                           static_cast<std::size_t>(scan_end - name_at));
    std::uint64_t nul = scan_end;
    for (std::size_t k = 0; k < remaining.size(); ++k) {
      if (remaining[k] == std::byte{0}) {
        nul = name_at + k;
        break;
      }
    }
    std::string name;
    if (nul == scan_end) {
      if (scan_end < size) {
        ++result.malformed;  // over the name cap: keep the start, lose the name
      } else {
        ++result.malformed;  // no NUL inside the section: the entry is malformed
        continue;
      }
    } else {
      const auto bytes = section.subspan(static_cast<std::size_t>(name_at),
                                         static_cast<std::size_t>(nul - name_at));
      if (printable_name(bytes)) {
        name.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
      } else {
        ++result.malformed;  // keep the start, lose the name
      }
    }
    result.functions.push_back(GoFunction{start, end - start, std::move(name)});
    previous_start = start;
    have_previous = true;
  }
  return result;
}

Result<GoPcLnTabReadResult> read_gopclntab_of_image(const BinaryImage& image,
                                                    std::span<const std::byte> file,
                                                    std::size_t max_functions) {
  if (image.format == BinaryFormat::Pe) {
    return GoPcLnTabReadResult{};  // a PE image has no named section for the table
  }
  const Section* found = nullptr;
  for (const Section& section : image.sections) {
    if (!section.has_file_data) {
      continue;
    }
    // The loader names Mach-O sections "<segment>,<section>". Go's linker puts
    // __gopclntab in __DATA_CONST (the G25-T1 darwin/arm64 fixture, Go 1.23), not
    // __TEXT as the plan sketched, so the section component is what is matched.
    const bool matches =
        (image.format == BinaryFormat::Elf && section.name == ".gopclntab") ||
        (image.format == BinaryFormat::MachO &&
         (section.name == "__gopclntab" || section.name.ends_with(",__gopclntab")));
    if (matches) {
      found = &section;
      break;
    }
  }
  if (found == nullptr) {
    return GoPcLnTabReadResult{};
  }
  if (!checked::in_range(found->file_offset, found->file_size, file.size())) {
    return go_error(Status::InvalidInput, "gopclntab.outside_file",
                    "the .gopclntab section lies outside the file", found->file_offset);
  }
  const auto bytes = file.subspan(static_cast<std::size_t>(found->file_offset),
                                  static_cast<std::size_t>(found->file_size));
  return read_gopclntab(bytes, image.bits == 32 ? 4U : 8U, image.endian, max_functions);
}

}  // namespace donkey
