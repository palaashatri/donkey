#include <algorithm>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <tuple>

#include "donkey/core/checked.h"
#include "parsers.h"

namespace donkey::binary::detail {
namespace {

constexpr std::uint32_t kLcSegment = 0x1;
constexpr std::uint32_t kLcSegment64 = 0x19;
constexpr std::uint32_t kLcSymtab = 0x2;
constexpr std::uint32_t kLcUnixThread = 0x5;
constexpr std::uint32_t kLcMain = 0x80000028;
constexpr std::uint32_t kLcUuid = 0x1b;
constexpr std::uint32_t kLcFunctionStarts = 0x26;
constexpr std::uint32_t kLcDyldChainedFixups = 0x80000034;
constexpr std::uint64_t kMaxLoadCommands = 4096;
constexpr std::uint64_t kMaxSections = 65536;
constexpr std::uint64_t kMaxSymbols = 1'000'000;
constexpr std::uint64_t kMaxFatArchitectures = 64;
constexpr std::uint64_t kMaxNameLength = 4096;

Diagnostic macho_error(Status status, std::string code, std::string message, std::uint64_t offset) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

Architecture cpu_to_architecture(std::uint32_t cputype) noexcept {
  switch (cputype) {
    case 7:
      return Architecture::X86;
    case 0x01000007:
      return Architecture::X86_64;
    case 12:
      return Architecture::Arm;
    case 0x0100000C:
      return Architecture::AArch64;
    default:
      return Architecture::Unknown;
  }
}

const char* filetype_name(std::uint32_t filetype) noexcept {
  switch (filetype) {
    case 1:
      return "MH_OBJECT";
    case 2:
      return "MH_EXECUTE";
    case 6:
      return "MH_DYLIB";
    case 7:
      return "MH_DYLINKER";
    case 8:
      return "MH_BUNDLE";
    case 9:
      return "MH_DYLIB_STUB";
    case 10:
      return "MH_DSYM";
    default:
      return "MH_UNKNOWN";
  }
}

std::string fixed_name(const ByteReader& reader, std::uint64_t offset, std::uint64_t length) {
  auto bytes = reader.slice(offset, length);
  if (!bytes) {
    return {};
  }
  std::string name(reinterpret_cast<const char*>(bytes.value().data()),
                   static_cast<std::size_t>(bytes.value().size()));
  const std::size_t terminator = name.find('\0');
  if (terminator != std::string::npos) {
    name.resize(terminator);
  }
  return name;
}

bool is_zerofill(std::uint32_t flags) noexcept {
  const std::uint32_t type = flags & 0xFFU;
  return type == 0x1U || type == 0xCU || type == 0x12U;
}

Result<void> parse_thin(ByteReader reader, BinaryImage& image, const MachoContainerContext& context,
                        bool is_64, bool is_fat) {
  // Declared file offsets follow two conventions. A standalone (or fat-slice)
  // image declares offsets relative to its own header, and stored offsets add
  // `storage_base` (the fat slice offset in the fat file); bounds are checked
  // against the image-relative limit. A dyld cache image declares cache-absolute
  // offsets: the cache builder rewrites each segment/section/linkedit offset to
  // the image's region in the cache file (Apple dyld cache_builder,
  // NewSharedCacheBuilder.cpp: `segment.fileOffset =
  // dylibSegment.subCacheFileOffset`), so __TEXT fileoff is the header's cache
  // offset, not 0. In cache mode stored offsets are the declared offsets
  // themselves (`storage_base` is unused), reads happen at the declared offset,
  // and bounds are checked against the whole-cache limit. The header sits at
  // `origin` in this reader either way (0 for thin and fat slices, the cache
  // offset for a cache image), which is where the load commands are read from.
  const bool in_cache = context.cache_mappings != nullptr;
  const std::uint64_t origin = context.header_offset;
  const std::uint64_t read_limit = context.read_limit != 0 ? context.read_limit : reader.size();
  if (origin > reader.size() || read_limit > reader.size() || read_limit < origin) {
    return macho_error(Status::InternalError, "macho.bad_container_context",
                       "the Mach-O container context lies outside the reader", origin);
  }
  const std::uint64_t rel_limit = read_limit - origin;
  const std::uint64_t declared_limit = in_cache ? read_limit : rel_limit;
  const auto stored = [&context, in_cache](std::uint64_t declared) -> std::optional<std::uint64_t> {
    if (in_cache) {
      return declared;
    }
    return checked::add(context.storage_base, declared);
  };
  // Reader offset a declared offset is read at (symtab bytes): the declared
  // offset itself in cache mode, `origin + declared` otherwise.
  const auto reader_offset = [origin,
                              in_cache](std::uint64_t declared) -> std::optional<std::uint64_t> {
    if (in_cache) {
      return declared;
    }
    return checked::add(origin, declared);
  };

  const std::uint64_t header_size = is_64 ? 32 : 28;
  auto cputype = reader.u32(origin + 4, image.endian);
  if (!cputype) return cputype.diagnostic();
  auto filetype = reader.u32(origin + 12, image.endian);
  if (!filetype) return filetype.diagnostic();
  auto command_count = reader.u32(origin + 16, image.endian);
  if (!command_count) return command_count.diagnostic();
  auto command_bytes = reader.u32(origin + 20, image.endian);
  if (!command_bytes) return command_bytes.diagnostic();
  auto flags = reader.u32(origin + 24, image.endian);
  if (!flags) return flags.diagnostic();

  image.architecture = cpu_to_architecture(cputype.value());
  image.bits = is_64 ? 64 : 32;
  image.macho_filetype = filetype.value();
  image.format_detail = std::string(is_64 ? "Mach-O 64 (" : "Mach-O 32 (") +
                        filetype_name(filetype.value()) + (is_fat ? ", fat slice)" : ")");

  if (command_count.value() > kMaxLoadCommands) {
    return macho_error(Status::ResourceLimit, "macho.too_many_load_commands",
                       "load command count exceeds the limit", origin + 16);
  }
  if (!checked::in_range(header_size, command_bytes.value(), rel_limit)) {
    return macho_error(Status::InvalidInput, "macho.load_commands_out_of_bounds",
                       "load commands extend past end of file", origin + 20);
  }

  struct SymbolTable {
    std::uint32_t symbol_offset = 0;
    std::uint32_t symbol_count = 0;
    std::uint32_t string_offset = 0;
    std::uint32_t string_size = 0;
    bool present = false;
  } symtab;
  std::optional<std::uint64_t> entry_offset;
  std::optional<std::uint64_t> thread_entry_va;

  // `command_offset` walks reader coordinates (origin + the relative offset), so the
  // load-command reads and their diagnostics need no per-site adjustment; values read
  // out of the commands themselves (segment fileoff, symtab offsets, ...) stay relative.
  std::uint64_t command_offset = origin + header_size;
  const std::uint64_t command_limit = command_offset + command_bytes.value();
  for (std::uint64_t i = 0; i < command_count.value(); ++i) {
    auto command_header = reader.slice(command_offset, 8);
    if (!command_header) {
      return command_header.diagnostic();
    }
    const ByteReader header(command_header.value());
    auto command = header.u32(0, image.endian);
    auto size = header.u32(4, image.endian);
    if (!command || !size) {
      return macho_error(Status::InternalError, "macho.command_read",
                         "failed to read a validated load command", command_offset);
    }
    if (size.value() < 8 || size.value() > command_limit - command_offset) {
      return macho_error(Status::InvalidInput, "macho.bad_load_command_size",
                         "load command size is invalid", command_offset);
    }

    if ((is_64 && command.value() == kLcSegment64) || (!is_64 && command.value() == kLcSegment)) {
      const std::uint64_t seg_header_size = is_64 ? 72 : 56;
      const std::uint64_t sec_header_size = is_64 ? 80 : 68;
      if (size.value() < seg_header_size) {
        return macho_error(Status::InvalidInput, "macho.short_segment_command",
                           is_64 ? "LC_SEGMENT_64 is too small" : "LC_SEGMENT is too small",
                           command_offset);
      }
      auto segment_bytes = reader.slice(command_offset, size.value());
      if (!segment_bytes) {
        return segment_bytes.diagnostic();
      }
      const ByteReader segment(segment_bytes.value());
      const std::string segment_name = fixed_name(segment, 8, 16);
      Result<std::uint64_t> vmaddr =
          is_64 ? segment.u64(24, image.endian)
          : segment.u32(24, image.endian).has_value()
              ? Result<std::uint64_t>(segment.u32(24, image.endian).value())
              : segment.u32(24, image.endian).diagnostic();
      Result<std::uint64_t> vmsize =
          is_64 ? segment.u64(32, image.endian)
          : segment.u32(28, image.endian).has_value()
              ? Result<std::uint64_t>(segment.u32(28, image.endian).value())
              : segment.u32(28, image.endian).diagnostic();
      Result<std::uint64_t> fileoff =
          is_64 ? segment.u64(40, image.endian)
          : segment.u32(32, image.endian).has_value()
              ? Result<std::uint64_t>(segment.u32(32, image.endian).value())
              : segment.u32(32, image.endian).diagnostic();
      Result<std::uint64_t> filesize =
          is_64 ? segment.u64(48, image.endian)
          : segment.u32(36, image.endian).has_value()
              ? Result<std::uint64_t>(segment.u32(36, image.endian).value())
              : segment.u32(36, image.endian).diagnostic();
      auto initprot = segment.u32(is_64 ? 60 : 44, image.endian);
      auto section_count = segment.u32(is_64 ? 64 : 48, image.endian);
      if (!vmaddr || !vmsize || !fileoff || !filesize || !initprot || !section_count) {
        return macho_error(Status::InternalError, "macho.segment_read",
                           "failed to read a validated segment", command_offset);
      }
      if (section_count.value() > kMaxSections ||
          image.sections.size() + section_count.value() > kMaxSections) {
        return macho_error(Status::ResourceLimit, "macho.too_many_sections",
                           "section count exceeds the limit", command_offset);
      }
      const std::uint64_t section_bytes_needed =
          seg_header_size + static_cast<std::uint64_t>(section_count.value()) * sec_header_size;
      if (section_bytes_needed > size.value()) {
        return macho_error(Status::InvalidInput, "macho.truncated_sections",
                           "segment section list exceeds the load command", command_offset);
      }
      if (filesize.value() != 0 &&
          !checked::in_range(fileoff.value(), filesize.value(), declared_limit)) {
        return macho_error(Status::InvalidInput, "macho.segment_out_of_bounds",
                           "segment extends past end of file",
                           reader_offset(fileoff.value()).value_or(origin));
      }
      const auto segment_stored = stored(fileoff.value());
      if (!segment_stored.has_value()) {
        return macho_error(Status::InvalidInput, "macho.segment_out_of_bounds",
                           "segment file offset overflows the container",
                           reader_offset(fileoff.value()).value_or(origin));
      }
      if (in_cache && filesize.value() != 0) {
        // G30-T2: a cache image's segment must lie within one cache mapping, and its
        // declared fileoff (cache-absolute, see above) must be exactly the mapping
        // translation of its vmaddr. Anything else is a header whose fileoff
        // convention disagrees with the cache; refuse it instead of silently
        // shifting the image.
        bool agrees = false;
        for (const DyldCacheMapping& mapping : *context.cache_mappings) {
          if (vmaddr.value() < mapping.address) {
            continue;
          }
          const std::uint64_t within = vmaddr.value() - mapping.address;
          if (within >= mapping.size) {
            continue;
          }
          std::uint64_t within_end = 0;
          agrees = !checked::add_overflow(within, filesize.value(), within_end) &&
                   within_end <= mapping.size &&
                   mapping.file_offset + within == segment_stored.value();
          break;
        }
        if (!agrees) {
          return macho_error(Status::InvalidInput, "dyld_cache.image_inconsistent",
                             "segment '" + sanitize_name(segment_name) +
                                 "' lies outside the cache mappings or its fileoff "
                                 "disagrees with the mapping translation",
                             command_offset);
        }
      }

      Segment parsed_segment;
      parsed_segment.index = static_cast<std::uint32_t>(image.segments.size());
      parsed_segment.name = sanitize_name(segment_name);
      parsed_segment.file_offset = segment_stored.value();
      parsed_segment.file_size = filesize.value();
      parsed_segment.virtual_address = vmaddr.value();
      parsed_segment.virtual_size = vmsize.value();
      parsed_segment.readable = (initprot.value() & 1U) != 0;
      parsed_segment.writable = (initprot.value() & 2U) != 0;
      parsed_segment.executable = (initprot.value() & 4U) != 0;
      image.segments.push_back(parsed_segment);

      for (std::uint64_t s = 0; s < section_count.value(); ++s) {
        const std::uint64_t at = seg_header_size + s * sec_header_size;
        auto name = fixed_name(segment, at, 16);
        auto segment_for_section = fixed_name(segment, at + 16, 16);
        Result<std::uint64_t> address =
            is_64 ? segment.u64(at + 32, image.endian)
            : segment.u32(at + 32, image.endian).has_value()
                ? Result<std::uint64_t>(segment.u32(at + 32, image.endian).value())
                : segment.u32(at + 32, image.endian).diagnostic();
        Result<std::uint64_t> section_size =
            is_64 ? segment.u64(at + 40, image.endian)
            : segment.u32(at + 36, image.endian).has_value()
                ? Result<std::uint64_t>(segment.u32(at + 36, image.endian).value())
                : segment.u32(at + 36, image.endian).diagnostic();
        auto file_offset = segment.u32(at + (is_64 ? 48 : 40), image.endian);
        auto alignment = segment.u32(at + (is_64 ? 52 : 44), image.endian);
        auto section_flags = segment.u32(at + (is_64 ? 64 : 56), image.endian);
        if (!address || !section_size || !file_offset || !alignment || !section_flags) {
          return macho_error(Status::InternalError, "macho.section_read",
                             "failed to read a validated section", command_offset + at);
        }
        Section parsed_section;
        parsed_section.id = SectionId{image.sections.size() + 1};
        parsed_section.name =
            sanitize_name(segment_for_section.empty() ? name : segment_for_section + "," + name);
        parsed_section.type = "macho_section";
        parsed_section.address = address.value();
        parsed_section.virtual_size = section_size.value();
        const bool zerofill = is_zerofill(section_flags.value());
        parsed_section.has_file_data = !zerofill;
        parsed_section.file_size = zerofill ? 0 : section_size.value();
        if (zerofill) {
          parsed_section.file_offset = 0;
        } else {
          const auto section_stored = stored(file_offset.value());
          if (!section_stored.has_value()) {
            return macho_error(Status::InvalidInput, "macho.section_out_of_bounds",
                               "section file offset overflows the container", command_offset + at);
          }
          parsed_section.file_offset = section_stored.value();
        }
        parsed_section.alignment = alignment.value();
        parsed_section.executable = (section_flags.value() & 0x80000000U) != 0 ||
                                    (section_flags.value() & 0x00000400U) != 0;
        parsed_section.readable = parsed_segment.readable;
        parsed_section.writable = parsed_segment.writable;
        if (!zerofill && parsed_section.file_size != 0 &&
            !checked::in_range(parsed_section.file_offset, parsed_section.file_size,
                               image.file_size)) {
          return macho_error(Status::InvalidInput, "macho.section_out_of_bounds",
                             "section extends past end of file", parsed_section.file_offset);
        }
        image.sections.push_back(std::move(parsed_section));
      }
    } else if (command.value() == kLcUuid) {
      // struct uuid_command { cmd, cmdsize, uuid_t uuid[16] }: the 16 bytes follow the header.
      if (size.value() < 24) {
        return macho_error(Status::InvalidInput, "macho.short_uuid_command", "LC_UUID is too small",
                           command_offset);
      }
      auto uuid = reader.slice(command_offset + 8, 16);
      if (!uuid) {
        return uuid.diagnostic();
      }
      static constexpr char kHex[] = "0123456789abcdef";
      std::string text;
      for (const std::byte value : uuid.value()) {
        const auto byte = std::to_integer<unsigned>(value);
        text += kHex[byte >> 4U];
        text += kHex[byte & 0xFU];
      }
      image.uuid = std::move(text);
    } else if (command.value() == kLcMain) {
      if (size.value() < 16) {
        return macho_error(Status::InvalidInput, "macho.short_main_command", "LC_MAIN is too small",
                           command_offset);
      }
      auto offset = reader.u64(command_offset + 8, image.endian);
      if (!offset) {
        return offset.diagnostic();
      }
      entry_offset = offset.value();
    } else if (!is_64 && command.value() == kLcUnixThread) {
      // i386 LC_UNIXTHREAD: flavor=1 (x86_THREAD_STATE32), count=16, eip at +56.
      if (image.architecture == Architecture::X86 && size.value() >= 60) {
        auto flavor = reader.u32(command_offset + 8, image.endian);
        auto eip = reader.u32(command_offset + 56, image.endian);
        if (flavor && eip && flavor.value() == 1U) {
          thread_entry_va = eip.value();
        }
      }
    } else if (command.value() == kLcFunctionStarts) {
      // struct linkedit_data_command { cmd, cmdsize, dataoff, datasize } (G23-T3).
      if (size.value() < 16) {
        return macho_error(Status::InvalidInput, "macho.short_function_starts_command",
                           "LC_FUNCTION_STARTS is too small", command_offset);
      }
      if (image.function_starts_size != 0) {
        return macho_error(Status::InvalidInput, "macho.bad_function_starts",
                           "a second LC_FUNCTION_STARTS", command_offset);
      }
      auto data_offset = reader.u32(command_offset + 8, image.endian);
      auto data_size = reader.u32(command_offset + 12, image.endian);
      if (!data_offset || !data_size) {
        return macho_error(Status::InternalError, "macho.function_starts_read",
                           "failed to read a validated LC_FUNCTION_STARTS", command_offset);
      }
      if (!checked::in_range(data_offset.value(), data_size.value(), declared_limit)) {
        return macho_error(Status::InvalidInput, "macho.bad_function_starts",
                           "the LC_FUNCTION_STARTS table lies outside the file", command_offset);
      }
      const auto function_starts_stored = stored(data_offset.value());
      if (!function_starts_stored.has_value()) {
        return macho_error(Status::InvalidInput, "macho.bad_function_starts",
                           "the LC_FUNCTION_STARTS offset overflows the container", command_offset);
      }
      image.function_starts_offset = function_starts_stored.value();
      image.function_starts_size = data_size.value();
    } else if (command.value() == kLcDyldChainedFixups) {
      // struct linkedit_data_command { cmd, cmdsize, dataoff, datasize } (G25-T3). The table
      // itself is not decoded here; recording it is what lets a pointer-chasing reader refuse
      // the image instead of reading its fixup-encoded pointers as plain addresses.
      if (size.value() < 16) {
        return macho_error(Status::InvalidInput, "macho.short_chained_fixups_command",
                           "LC_DYLD_CHAINED_FIXUPS is too small", command_offset);
      }
      if (image.chained_fixups_size != 0) {
        return macho_error(Status::InvalidInput, "macho.bad_chained_fixups",
                           "a second LC_DYLD_CHAINED_FIXUPS", command_offset);
      }
      auto data_offset = reader.u32(command_offset + 8, image.endian);
      auto data_size = reader.u32(command_offset + 12, image.endian);
      if (!data_offset || !data_size) {
        return macho_error(Status::InternalError, "macho.chained_fixups_read",
                           "failed to read a validated LC_DYLD_CHAINED_FIXUPS", command_offset);
      }
      if (!checked::in_range(data_offset.value(), data_size.value(), declared_limit)) {
        return macho_error(Status::InvalidInput, "macho.bad_chained_fixups",
                           "the LC_DYLD_CHAINED_FIXUPS table lies outside the file",
                           command_offset);
      }
      const auto chained_fixups_stored = stored(data_offset.value());
      if (!chained_fixups_stored.has_value()) {
        return macho_error(Status::InvalidInput, "macho.bad_chained_fixups",
                           "the LC_DYLD_CHAINED_FIXUPS offset overflows the container",
                           command_offset);
      }
      image.chained_fixups_offset = chained_fixups_stored.value();
      image.chained_fixups_size = data_size.value();
    } else if (command.value() == kLcSymtab) {
      if (size.value() < 24) {
        return macho_error(Status::InvalidInput, "macho.short_symtab_command",
                           "LC_SYMTAB is too small", command_offset);
      }
      auto symbol_offset = reader.u32(command_offset + 8, image.endian);
      auto symbol_count = reader.u32(command_offset + 12, image.endian);
      auto string_offset = reader.u32(command_offset + 16, image.endian);
      auto string_size = reader.u32(command_offset + 20, image.endian);
      if (!symbol_offset || !symbol_count || !string_offset || !string_size) {
        return macho_error(Status::InternalError, "macho.symtab_read",
                           "failed to read a validated LC_SYMTAB", command_offset);
      }
      symtab = SymbolTable{symbol_offset.value(), symbol_count.value(), string_offset.value(),
                           string_size.value(), true};
    }

    command_offset += size.value();
  }

  if (context.cache_mappings != nullptr) {
    // G30-T2: the cache image-info address is this header's virtual address. It must
    // lie inside the file-backed __TEXT segment the header declares, and the mapping
    // translation of that address must be where the header actually was found.
    const std::uint64_t header_address = context.cache_image_address;
    const Segment* containing = nullptr;
    for (const Segment& segment : image.segments) {
      if (header_address >= segment.virtual_address &&
          header_address - segment.virtual_address < segment.virtual_size) {
        containing = &segment;
        break;
      }
    }
    bool translates = false;
    for (const DyldCacheMapping& mapping : *context.cache_mappings) {
      if (header_address < mapping.address) {
        continue;
      }
      const std::uint64_t within = header_address - mapping.address;
      if (within >= mapping.size) {
        continue;
      }
      translates = mapping.file_offset + within == origin;
      break;
    }
    if (containing == nullptr || containing->name != "__TEXT" || containing->file_size == 0 ||
        !translates) {
      return macho_error(Status::InvalidInput, "dyld_cache.image_inconsistent",
                         "the cache image address is not the header of the __TEXT segment "
                         "the header declares, or does not translate to the header offset",
                         origin);
    }
  }

  // Preferred image base is the lowest file-backed segment address. Skip
  // __PAGEZERO, which has no file data and address 0. A dylib's __TEXT segment
  // also has address 0, but it is file-backed: it is the base, and the address
  // space of its sections and symbols starts there.
  bool have_base = false;
  for (const Segment& segment : image.segments) {
    if (segment.file_size == 0) {
      continue;
    }
    if (!have_base || segment.virtual_address < image.image_base) {
      image.image_base = segment.virtual_address;
      have_base = true;
    }
  }

  // Entry point: LC_MAIN stores a file offset relative to __TEXT.
  if (entry_offset.has_value()) {
    const Segment* text = nullptr;
    for (const Segment& segment : image.segments) {
      if (segment.name == "__TEXT") {
        text = &segment;
        break;
      }
    }
    if (text != nullptr) {
      // LC_MAIN's entryoff is in the same declared-offset convention as the
      // segments: cache-absolute in cache mode, image-relative otherwise, so the
      // __TEXT fileoff it is subtracted from is the stored offset in cache mode
      // and the image-relative offset (`storage_base` removed) otherwise.
      const std::uint64_t text_fileoff =
          in_cache ? text->file_offset : text->file_offset - context.storage_base;
      if (entry_offset.value() >= text_fileoff) {
        image.entry_point = text->virtual_address + (entry_offset.value() - text_fileoff);
      }
    }
  } else if (thread_entry_va.has_value()) {
    image.entry_point = thread_entry_va.value();
  } else if (filetype.value() == 2 || filetype.value() == 6 || filetype.value() == 7 ||
             filetype.value() == 8) {
    image.partial = true;
    image.add_diagnostic(Status::Partial, "macho.entry_point_unavailable",
                         "no LC_MAIN load command; entry point is unknown");
  }

  if (symtab.present) {
    const std::uint64_t nlist_size = is_64 ? 16 : 12;
    if (symtab.symbol_count > kMaxSymbols) {
      return macho_error(Status::ResourceLimit, "macho.too_many_symbols",
                         "symbol count exceeds the limit",
                         reader_offset(symtab.symbol_offset).value_or(origin));
    }
    if (!checked::in_range(symtab.symbol_offset,
                           static_cast<std::uint64_t>(symtab.symbol_count) * nlist_size,
                           declared_limit) ||
        !checked::in_range(symtab.string_offset, symtab.string_size, declared_limit)) {
      return macho_error(Status::InvalidInput, "macho.symbol_table_out_of_bounds",
                         "symbol table extends past end of file",
                         reader_offset(symtab.symbol_offset).value_or(origin));
    }
    const auto strings_at = reader_offset(symtab.string_offset);
    if (!strings_at.has_value()) {
      return macho_error(Status::InternalError, "macho.symbol_table_out_of_bounds",
                         "symbol string table offset overflows the container", origin);
    }
    auto strings = reader.slice(strings_at.value(), symtab.string_size);
    if (!strings) {
      return strings.diagnostic();
    }
    const std::string_view strings_view(reinterpret_cast<const char*>(strings.value().data()),
                                        static_cast<std::size_t>(strings.value().size()));

    using Key = std::tuple<std::string, std::uint64_t, std::uint8_t>;
    std::set<Key> seen;
    for (std::uint64_t i = 0; i < symtab.symbol_count; ++i) {
      const auto declared_at =
          checked::add(static_cast<std::uint64_t>(symtab.symbol_offset), i * nlist_size);
      const auto at_stored = declared_at ? reader_offset(declared_at.value()) : std::nullopt;
      if (!at_stored.has_value()) {
        return macho_error(Status::InternalError, "macho.symbol_read",
                           "failed to read a validated symbol", origin);
      }
      const std::uint64_t at = at_stored.value();
      auto string_index = reader.u32(at, image.endian);
      auto type = reader.u8(at + 4);
      auto section_index = reader.u8(at + 5);
      Result<std::uint64_t> value =
          is_64 ? reader.u64(at + 8, image.endian)
          : reader.u32(at + 8, image.endian).has_value()
              ? Result<std::uint64_t>(reader.u32(at + 8, image.endian).value())
              : reader.u32(at + 8, image.endian).diagnostic();
      if (!string_index || !type || !section_index || !value) {
        return macho_error(Status::InternalError, "macho.symbol_read",
                           "failed to read a validated symbol", at);
      }
      if ((type.value() & 0xE0U) != 0) {
        continue;  // N_STAB debug symbol
      }
      if (string_index.value() == 0 || string_index.value() >= strings_view.size()) {
        continue;
      }
      const std::size_t available = strings_view.size() - string_index.value();
      const std::size_t max_length =
          available < kMaxNameLength ? available : static_cast<std::size_t>(kMaxNameLength);
      const std::string_view raw_name = strings_view.substr(string_index.value(), max_length);
      const std::size_t terminator = raw_name.find('\0');
      if (terminator == std::string_view::npos) {
        return macho_error(Status::InvalidInput, "macho.unterminated_symbol_name",
                           "symbol name is not NUL-terminated", at);
      }
      if (terminator == 0) {
        continue;
      }
      Symbol symbol;
      symbol.name = sanitize_name(raw_name.substr(0, terminator));
      symbol.address = value.value();
      const std::uint8_t n_type = static_cast<std::uint8_t>(type.value() & 0x0EU);
      if (n_type == 0x0U) {
        symbol.kind = SymbolKind::Import;
        symbol.imported = true;
        symbol.binding = SymbolBinding::Global;
      } else {
        symbol.kind = SymbolKind::Object;
        if (n_type == 0xEU && section_index.value() >= 1 &&
            static_cast<std::size_t>(section_index.value()) <= image.sections.size()) {
          const Section& section = image.sections[section_index.value() - 1];
          if (section.executable) {
            symbol.kind = SymbolKind::Function;
          }
        }
        symbol.exported = (type.value() & 0x01U) != 0;
        symbol.binding = symbol.exported ? SymbolBinding::Global : SymbolBinding::Local;
      }
      const bool inserted =
          seen.emplace(symbol.name, symbol.address, static_cast<std::uint8_t>(symbol.kind)).second;
      if (inserted) {
        image.symbols.push_back(std::move(symbol));
      }
    }
  }
  return {};
}

}  // namespace

Result<void> parse_macho(ByteReader reader, BinaryImage& image,
                         Architecture preferred_architecture) {
  const auto little = reader.u32(0, Endian::Little);
  const auto big = reader.u32(0, Endian::Big);
  if (!little || !big) {
    return macho_error(Status::InvalidInput, "macho.truncated_header", "Mach-O header is truncated",
                       0);
  }

  const bool thin64_little = little.value() == 0xFEEDFACFU;
  const bool thin64_big = big.value() == 0xFEEDFACFU;
  const bool thin32_little = little.value() == 0xFEEDFACEU;
  const bool thin32_big = big.value() == 0xFEEDFACEU;
  const bool fat32_big = big.value() == 0xCAFEBABEU;
  const bool fat32_little = little.value() == 0xCAFEBABEU;
  const bool fat64_big = big.value() == 0xCAFEBABFU;
  const bool fat64_little = little.value() == 0xCAFEBABFU;

  if (thin64_little || thin64_big) {
    image.endian = thin64_little ? Endian::Little : Endian::Big;
    return parse_thin(reader, image, MachoContainerContext{}, true, false);
  }
  if (thin32_little || thin32_big) {
    image.endian = thin32_little ? Endian::Little : Endian::Big;
    return parse_thin(reader, image, MachoContainerContext{}, false, false);
  }

  if (!fat32_big && !fat32_little && !fat64_big && !fat64_little) {
    return macho_error(Status::InvalidInput, "macho.bad_magic", "unrecognized Mach-O magic", 0);
  }

  const bool is_fat64 = fat64_big || fat64_little;
  const Endian fat_endian = (fat32_big || fat64_big) ? Endian::Big : Endian::Little;
  const std::uint64_t entry_size = is_fat64 ? 32U : 20U;
  auto architecture_count = reader.u32(4, fat_endian);
  if (!architecture_count) {
    return architecture_count.diagnostic();
  }
  if (architecture_count.value() == 0 || architecture_count.value() > kMaxFatArchitectures) {
    return macho_error(Status::ResourceLimit, "macho.bad_fat_count",
                       "fat architecture count is invalid", 4);
  }
  if (!checked::in_range(8, static_cast<std::uint64_t>(architecture_count.value()) * entry_size,
                         reader.size())) {
    return macho_error(Status::InvalidInput, "macho.truncated_fat_header",
                       "fat architecture header table is truncated", 8);
  }

  struct Slice {
    std::uint32_t cpu = 0;
    Architecture arch = Architecture::Unknown;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
  };
  std::vector<Slice> slices;
  slices.reserve(architecture_count.value());
  for (std::uint64_t i = 0; i < architecture_count.value(); ++i) {
    const std::uint64_t at = 8 + i * entry_size;
    auto cpu = reader.u32(at, fat_endian);
    std::uint64_t slice_offset = 0;
    std::uint64_t slice_size = 0;
    if (is_fat64) {
      auto offset = reader.u64(at + 8, fat_endian);
      auto size = reader.u64(at + 16, fat_endian);
      if (!cpu || !offset || !size) {
        return macho_error(Status::InternalError, "macho.fat_arch_read",
                           "failed to read a validated fat architecture", at);
      }
      slice_offset = offset.value();
      slice_size = size.value();
    } else {
      auto offset = reader.u32(at + 8, fat_endian);
      auto size = reader.u32(at + 12, fat_endian);
      if (!cpu || !offset || !size) {
        return macho_error(Status::InternalError, "macho.fat_arch_read",
                           "failed to read a validated fat architecture", at);
      }
      slice_offset = offset.value();
      slice_size = size.value();
    }
    if (!checked::in_range(slice_offset, slice_size, reader.size())) {
      return macho_error(Status::InvalidInput, "macho.fat_slice_out_of_bounds",
                         "fat slice extends past end of file", slice_offset);
    }
    const Architecture arch = cpu_to_architecture(cpu.value());
    slices.push_back(Slice{cpu.value(), arch, slice_offset, slice_size});
    image.fat_architectures.push_back(arch);
  }
  if (slices.empty()) {
    return macho_error(Status::InvalidInput, "macho.empty_fat", "fat binary contains no slices", 4);
  }

  std::optional<Slice> chosen;
  if (preferred_architecture != Architecture::Unknown) {
    for (const Slice& slice : slices) {
      if (slice.arch == preferred_architecture) {
        chosen = slice;
        break;
      }
    }
    if (!chosen.has_value()) {
      return macho_error(Status::InvalidInput, "macho.slice_not_found",
                         "fat Mach-O does not contain a slice for architecture '" +
                             std::string(architecture_name(preferred_architecture)) + "'",
                         4);
    }
  } else {
    for (const Slice& slice : slices) {
      if (!chosen.has_value()) {
        chosen = slice;
      }
      if (slice.arch == Architecture::AArch64) {
        chosen = slice;
        break;
      }
      if (slice.arch == Architecture::X86_64 && chosen->arch != Architecture::AArch64) {
        chosen = slice;
      }
    }
  }

  auto slice_bytes = reader.slice(chosen->offset, chosen->size);
  if (!slice_bytes) {
    return slice_bytes.diagnostic();
  }
  const ByteReader thin(slice_bytes.value());
  const auto thin_little = thin.u32(0, Endian::Little);
  const auto thin_big = thin.u32(0, Endian::Big);
  if (!thin_little || !thin_big) {
    return macho_error(Status::InvalidInput, "macho.truncated_slice",
                       "fat slice is too small for a Mach-O header", chosen->offset);
  }
  bool slice_is_64 = false;
  if (thin_little.value() == 0xFEEDFACFU) {
    image.endian = Endian::Little;
    slice_is_64 = true;
  } else if (thin_big.value() == 0xFEEDFACFU) {
    image.endian = Endian::Big;
    slice_is_64 = true;
  } else if (thin_little.value() == 0xFEEDFACEU) {
    image.endian = Endian::Little;
    slice_is_64 = false;
  } else if (thin_big.value() == 0xFEEDFACEU) {
    image.endian = Endian::Big;
    slice_is_64 = false;
  } else {
    return macho_error(Status::Unsupported, "macho.unsupported_slice",
                       "selected fat slice is not a supported Mach-O image", chosen->offset);
  }
  MachoContainerContext slice_context;
  slice_context.header_offset = 0;
  slice_context.storage_base = chosen->offset;
  slice_context.read_limit = thin.size();
  return parse_thin(thin, image, slice_context, slice_is_64, true);
}

std::span<const std::byte> macho_slice_bytes(std::span<const std::byte> file,
                                             Architecture architecture) {
  const ByteReader reader(file);
  const auto magic = reader.u32(0, Endian::Big);
  const auto little = reader.u32(0, Endian::Little);
  if (!magic || !little || (magic.value() != 0xCAFEBABEU && little.value() != 0xCAFEBABEU)) {
    return file;
  }
  const Endian endian = magic.value() == 0xCAFEBABEU ? Endian::Big : Endian::Little;
  const auto count = reader.u32(4, endian);
  for (std::uint64_t i = 0; count && i < count.value() && i < kMaxFatArchitectures; ++i) {
    const std::uint64_t at = 8 + i * 20;
    const auto cpu = reader.u32(at, endian);
    const auto offset = reader.u32(at + 8, endian);
    const auto size = reader.u32(at + 12, endian);
    if (cpu && offset && size && cpu_to_architecture(cpu.value()) == architecture &&
        checked::in_range(offset.value(), size.value(), file.size())) {
      return file.subspan(offset.value(), size.value());
    }
  }
  return {};
}

Result<void> parse_macho_at(ByteReader reader, BinaryImage& image,
                            const MachoContainerContext& context) {
  const std::uint64_t at = context.header_offset;
  const auto little = reader.u32(at, Endian::Little);
  const auto big = reader.u32(at, Endian::Big);
  if (!little || !big) {
    return macho_error(Status::InvalidInput, "macho.truncated_header", "Mach-O header is truncated",
                       at);
  }
  if (little.value() == 0xFEEDFACFU) {
    image.endian = Endian::Little;
    return parse_thin(reader, image, context, true, false);
  }
  if (big.value() == 0xFEEDFACFU) {
    image.endian = Endian::Big;
    return parse_thin(reader, image, context, true, false);
  }
  if (little.value() == 0xFEEDFACEU) {
    image.endian = Endian::Little;
    return parse_thin(reader, image, context, false, false);
  }
  if (big.value() == 0xFEEDFACEU) {
    image.endian = Endian::Big;
    return parse_thin(reader, image, context, false, false);
  }
  return macho_error(Status::InvalidInput, "macho.bad_magic", "unrecognized Mach-O magic", at);
}

}  // namespace donkey::binary::detail
