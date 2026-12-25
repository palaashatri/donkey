#include "donkey/binary/image.h"
#include "donkey/binary/isolation.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <tuple>

#include "donkey/binary/dyld_cache.h"
#include "donkey/binary/records.h"
#include "donkey/binary/relocate.h"
#include "donkey/core/checked.h"
#include "donkey/core/sha256.h"
#include "parsers.h"

namespace donkey {
namespace {

Diagnostic error(Status status, std::string code, std::string message,
                 std::optional<std::uint64_t> offset = std::nullopt) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

bool matches(std::span<const std::byte> data, std::uint64_t offset,
             std::initializer_list<unsigned char> bytes) {
  if (offset > data.size() || bytes.size() > data.size() - offset) {
    return false;
  }
  std::size_t i = 0;
  for (const unsigned char byte : bytes) {
    if (static_cast<unsigned char>(data[static_cast<std::size_t>(offset) + i]) != byte) {
      return false;
    }
    ++i;
  }
  return true;
}

Result<BinaryFormat> detect_format(std::span<const std::byte> data) {
  if (matches(data, 0, {0x7F, 'E', 'L', 'F'})) {
    return BinaryFormat::Elf;
  }
  if (matches(data, 0, {'M', 'Z'})) {
    return BinaryFormat::Pe;
  }
  if (data.size() >= 4) {
    ByteReader reader(data);
    auto magic = reader.u32(0, Endian::Little);
    if (magic) {
      switch (magic.value()) {
        case 0xFEEDFACEU:
        case 0xFEEDFACFU:
        case 0xCEFAEDFEU:
        case 0xCFFAEDFEU:
        case 0xCAFEBABEU:
        case 0xBEBAFECAU:
        case 0xCAFEBABFU:
        case 0xBFBAFECAU:
          return BinaryFormat::MachO;
        default:
          break;
      }
    }
  }
  return BinaryFormat::Raw;
}

unsigned default_bits_for_architecture(Architecture architecture) noexcept {
  switch (architecture) {
    case Architecture::X86_64:
    case Architecture::AArch64:
    case Architecture::RiscV64:
      return 64;
    case Architecture::Mips64:
    case Architecture::Ppc64:
      return 64;
    case Architecture::X86:
    case Architecture::Arm:
    case Architecture::Mips32:
    case Architecture::Ppc32:
      return 32;
    case Architecture::Unknown:
      return 0;
  }
  return 0;
}

Result<void> parse_raw(ByteReader reader, BinaryImage& image, const LoadOptions& options) {
  image.format = BinaryFormat::Raw;
  image.architecture = options.preferred_architecture;
  image.endian = options.raw_endian;
  image.bits =
      options.raw_bits != 0 ? options.raw_bits : default_bits_for_architecture(image.architecture);
  image.image_base = options.raw_base_address;
  if (options.has_raw_entry_point) {
    image.entry_point = options.raw_entry_point;
  } else if (image.architecture != Architecture::Unknown) {
    image.entry_point = options.raw_base_address;
  }
  image.format_detail = "raw bytes";
  const bool executable = image.architecture != Architecture::Unknown;

  Section section;
  section.id = SectionId{1};
  section.name = "raw";
  section.type = "raw";
  section.file_offset = 0;
  section.file_size = reader.size();
  section.virtual_size = reader.size();
  section.address = options.raw_base_address;
  section.readable = true;
  section.executable = executable;
  image.sections.push_back(section);

  Segment segment;
  segment.index = 0;
  segment.name = "raw";
  segment.file_offset = 0;
  segment.file_size = reader.size();
  segment.virtual_size = reader.size();
  segment.virtual_address = options.raw_base_address;
  segment.readable = true;
  segment.executable = executable;
  image.segments.push_back(segment);
  return {};
}

}  // namespace

const char* format_name(BinaryFormat format) noexcept {
  switch (format) {
    case BinaryFormat::Unknown:
      return "Unknown";
    case BinaryFormat::Raw:
      return "Raw";
    case BinaryFormat::Elf:
      return "ELF";
    case BinaryFormat::Pe:
      return "PE";
    case BinaryFormat::MachO:
      return "Mach-O";
  }
  return "Unknown";
}

const char* architecture_name(Architecture architecture) noexcept {
  switch (architecture) {
    case Architecture::Unknown:
      return "unknown";
    case Architecture::X86:
      return "x86";
    case Architecture::X86_64:
      return "x86_64";
    case Architecture::Arm:
      return "arm";
    case Architecture::AArch64:
      return "aarch64";
    case Architecture::RiscV64:
      return "riscv64";
    case Architecture::Mips32:
      return "mips32";
    case Architecture::Ppc32:
      return "ppc32";
    case Architecture::Mips64:
      return "mips64";
    case Architecture::Ppc64:
      return "ppc64";
  }
  return "unknown";
}

std::optional<Architecture> parse_architecture(std::string_view name) noexcept {
  if (name == "x86" || name == "i386") {
    return Architecture::X86;
  }
  if (name == "x86_64" || name == "x86-64" || name == "amd64") {
    return Architecture::X86_64;
  }
  if (name == "arm" || name == "arm32") {
    return Architecture::Arm;
  }
  if (name == "aarch64" || name == "arm64") {
    return Architecture::AArch64;
  }
  if (name == "riscv64") {
    return Architecture::RiscV64;
  }
  if (name == "mips32") {
    return Architecture::Mips32;
  }
  if (name == "ppc32") {
    return Architecture::Ppc32;
  }
  if (name == "mips64") {
    return Architecture::Mips64;
  }
  if (name == "ppc64") {
    return Architecture::Ppc64;
  }
  return std::nullopt;
}

const char* symbol_kind_name(SymbolKind kind) noexcept {
  switch (kind) {
    case SymbolKind::Unknown:
      return "unknown";
    case SymbolKind::Function:
      return "function";
    case SymbolKind::Object:
      return "object";
    case SymbolKind::Section:
      return "section";
    case SymbolKind::File:
      return "file";
    case SymbolKind::Import:
      return "import";
    case SymbolKind::Export:
      return "export";
  }
  return "unknown";
}

const char* symbol_binding_name(SymbolBinding binding) noexcept {
  switch (binding) {
    case SymbolBinding::Unknown:
      return "unknown";
    case SymbolBinding::Local:
      return "local";
    case SymbolBinding::Global:
      return "global";
    case SymbolBinding::Weak:
      return "weak";
  }
  return "unknown";
}

void BinaryImage::add_diagnostic(Status status, std::string code, std::string message,
                                 std::optional<std::uint64_t> offset) {
  diagnostics.push_back(Diagnostic::make(status, std::move(code), std::move(message), offset));
}

Result<std::uint64_t> BinaryImage::va_to_file_offset(std::uint64_t va) const {
  for (const Segment& segment : segments) {
    if (segment.file_size == 0) {
      continue;
    }
    if (va >= segment.virtual_address && va - segment.virtual_address < segment.file_size) {
      std::uint64_t offset = 0;
      if (!checked::add_overflow(segment.file_offset, va - segment.virtual_address, offset)) {
        return offset;
      }
    }
  }
  for (const Section& section : sections) {
    // Sections without an address (ELF .symtab/.strtab/.shstrtab, Mach-O debug
    // data) live only in the file and must never claim VA space.
    if (section.address == 0 || !section.has_file_data || section.file_size == 0) {
      continue;
    }
    if (va >= section.address && va - section.address < section.file_size) {
      std::uint64_t offset = 0;
      if (!checked::add_overflow(section.file_offset, va - section.address, offset)) {
        return offset;
      }
    }
  }
  return error(Status::InvalidInput, "image.unmapped_va",
               "virtual address is not backed by file data", va);
}

Result<std::uint64_t> BinaryImage::file_offset_to_va(std::uint64_t file_offset) const {
  for (const Segment& segment : segments) {
    if (segment.file_size == 0) {
      continue;
    }
    if (file_offset >= segment.file_offset &&
        file_offset - segment.file_offset < segment.file_size) {
      std::uint64_t address = 0;
      if (!checked::add_overflow(segment.virtual_address, file_offset - segment.file_offset,
                                 address)) {
        return address;
      }
    }
  }
  for (const Section& section : sections) {
    if (section.address == 0 || !section.has_file_data || section.file_size == 0) {
      continue;
    }
    if (file_offset >= section.file_offset &&
        file_offset - section.file_offset < section.file_size) {
      std::uint64_t address = 0;
      if (!checked::add_overflow(section.address, file_offset - section.file_offset, address)) {
        return address;
      }
    }
  }
  return error(Status::InvalidInput, "image.unmapped_offset",
               "file offset is not backed by a mapped segment", file_offset);
}

const Section* BinaryImage::section_for_va(std::uint64_t va) const noexcept {
  for (const Section& section : sections) {
    if (section.address == 0 && format != BinaryFormat::Raw) {
      continue;
    }
    if (va >= section.address && va - section.address < section.virtual_size) {
      return &section;
    }
  }
  return nullptr;
}

bool BinaryImage::is_executable_address(std::uint64_t address) const noexcept {
  const Section* section = section_for_va(address);
  if (section != nullptr) {
    return section->executable;
  }
  // `section_for_va` passes over sections at address 0, which in ELF are the
  // non-allocated ones (.symtab, .strtab, debug data), never code. In a Mach-O
  // relocatable object (MH_OBJECT) the sections keep the addresses they were
  // written with, so `__text` starts at 0 and is code.
  for (const Section& candidate : sections) {
    if (candidate.address == 0 && candidate.executable && address < candidate.virtual_size) {
      return true;
    }
  }
  // An image with sections names its code: an address in an executable segment
  // but in no section is a header or padding (the Mach-O header at the start of
  // __TEXT, which the exported `__mh_execute_header` names; the ELF header of an
  // executable first segment), not code. Only an image without sections (an ELF
  // with its section headers removed, a raw image) falls back to its segments.
  if (!sections.empty()) {
    return false;
  }
  const Segment* segment = segment_for_va(address);
  return segment != nullptr && segment->executable;
}

const Segment* BinaryImage::segment_for_va(std::uint64_t va) const noexcept {
  for (const Segment& segment : segments) {
    if (va >= segment.virtual_address && va - segment.virtual_address < segment.virtual_size) {
      return &segment;
    }
  }
  return nullptr;
}

const Symbol* BinaryImage::symbol_at(std::uint64_t va) const noexcept {
  for (const Symbol& symbol : symbols) {
    if (symbol.address == va && symbol.kind != SymbolKind::Import) {
      return &symbol;
    }
  }
  return nullptr;
}

bool BinaryImage::is_thumb_address(std::uint64_t address) const noexcept {
  // The ranges are sorted and disjoint: the first range that ends past the address decides.
  const auto after = std::upper_bound(
      thumb_ranges.begin(), thumb_ranges.end(), address,
      [](std::uint64_t value, const ThumbRange& range) { return value < range.address; });
  if (after == thumb_ranges.begin()) {
    return false;
  }
  const ThumbRange& range = *std::prev(after);
  return address >= range.address && address < range.end();
}

Result<BinaryImage> parse_binary(std::span<const std::byte> data, std::string path,
                                 const LoadOptions& options) {
  // A dyld shared cache is never raw bytes and never its first image: with a
  // `--dyld-image` selector it opens exactly that one image over this span
  // (in load_binary, the possibly memory-mapped whole cache), and without one
  // it is refused by name.
  if (options.dyld_image.has_value()) {
    if (options.force_raw) {
      return error(Status::InvalidInput, "dyld_cache.conflicting_options",
                   "--dyld-image cannot be combined with --raw", 0);
    }
    if (options.memory_map.has_value()) {
      return error(Status::InvalidInput, "fwmap.conflicting_options",
                   "--dyld-image cannot be combined with --memory-map", 0);
    }
    if (options.svd.has_value()) {
      return error(Status::InvalidInput, "svd.conflicting_options",
                   "--svd cannot be combined with --dyld-image", 0);
    }
    if (!is_dyld_cache(data)) {
      return error(Status::InvalidInput, "dyld_cache.bad_magic",
                   "--dyld-image was given but the file is not a dyld shared cache", 0);
    }
    DyldCacheOptions cache_options;
    cache_options.cancellation_token = options.cancellation_token;
    return parse_dyld_cache_image(data, path, *options.dyld_image, cache_options);
  }
  if (!options.force_raw && is_dyld_cache(data)) {
    return error(Status::InvalidInput, "dyld_cache.needs_image",
                 "this is a dyld shared cache; open one image with --dyld-image "
                 "<path|#index> (list them with `dyld list`)",
                 0);
  }

  BinaryImage image;
  image.path = std::move(path);
  image.file_size = static_cast<std::uint64_t>(data.size());
  {
    // Hash in chunks so large (mapped) files report progress and can be
    // cancelled instead of hashing a whole gigabyte in one call.
    constexpr std::size_t kChunk = 4u << 20;
    Sha256 hasher;
    for (std::size_t offset = 0; offset < data.size(); offset += kChunk) {
      if (options.cancellation_token.is_cancelled()) {
        return error(Status::Cancelled, "io.cancelled", "file loading was cancelled", 0);
      }
      hasher.update(data.subspan(offset, std::min(kChunk, data.size() - offset)));
      if (options.progress) {
        options.progress(std::min<std::uint64_t>(offset + kChunk, data.size()), data.size());
      }
    }
    image.sha256 = Sha256::hex(hasher.finish());
  }

  if (data.empty()) {
    return error(Status::InvalidInput, "image.empty_file", "the file is empty", 0);
  }

  const ByteReader reader(data);
  if (options.force_raw || options.memory_map.has_value()) {
    image.format = BinaryFormat::Raw;
  } else {
    auto format = detect_format(data);
    if (!format) {
      return format.diagnostic();
    }
    image.format = format.value();
  }

  switch (image.format) {
    case BinaryFormat::Elf:
      if (auto parsed = binary::detail::parse_elf(reader, image); !parsed) {
        return parsed.diagnostic();
      }
      break;
    case BinaryFormat::Pe:
      if (auto parsed = binary::detail::parse_pe(reader, image); !parsed) {
        return parsed.diagnostic();
      }
      break;
    case BinaryFormat::MachO:
      if (auto parsed = binary::detail::parse_macho(reader, image, options.preferred_architecture);
          !parsed) {
        return parsed.diagnostic();
      }
      break;
    case BinaryFormat::Raw:
      if (options.memory_map.has_value()) {
        // Firmware: the user's map places the original bytes (no decoded
        // copy, file offsets absolute), beside the records branch above.
        // Map singletons win; the plain raw flags only fill what it omits.
        MemoryMap effective_map = options.memory_map.value();
        if (!effective_map.has_architecture &&
            options.preferred_architecture != Architecture::Unknown) {
          effective_map.architecture = options.preferred_architecture;
          effective_map.has_architecture = true;
        }
        if (!effective_map.has_bits && options.raw_bits != 0) {
          effective_map.bits = options.raw_bits;
          effective_map.has_bits = true;
        }
        if (!effective_map.has_endian) {
          effective_map.endian = options.raw_endian;
          effective_map.has_endian = true;
        }
        const SvdIndex* svd = options.svd.has_value() ? &options.svd.value() : nullptr;
        if (auto parsed = binary::detail::parse_firmware_image(reader, image, effective_map, svd);
            !parsed) {
          return parsed.diagnostic();
        }
      } else if (auto parsed = parse_raw(reader, image, options); !parsed) {
        return parsed.diagnostic();
      }
      break;
    case BinaryFormat::Unknown:
      return error(Status::InternalError, "image.unknown_format",
                   "format detection returned an unknown format", 0);
  }

  // SVD names are labels only (G30-T3): the firmware path applied them
  // itself; every other format gets them here. This never marks the image
  // partial.
  if (options.svd.has_value() && !options.memory_map.has_value()) {
    apply_svd_names(image, options.svd.value());
  }

  // Assign stable IDs in deterministic order.
  for (std::size_t i = 0; i < image.sections.size(); ++i) {
    image.sections[i].id = SectionId{i + 1};
  }
  for (std::size_t i = 0; i < image.symbols.size(); ++i) {
    image.symbols[i].id = SymbolId{i + 1};
  }
  return image;
}

Result<LoadedBinary> load_binary(const std::string& path, const LoadOptions& options) {
  if (options.cancellation_token.is_cancelled()) {
    return error(Status::Cancelled, "io.cancelled", "file loading was cancelled");
  }
  if (options.isolate) {
    LoadOptions inner_options = options;
    inner_options.isolate = false;
    return load_binary_isolated(path, inner_options);
  }
  // Only regular files are read in-process. A FIFO, socket or character
  // device can block a read forever, where no between-chunk cancellation
  // check would ever run. (A hung network mount can also stall a read in the
  // kernel; `LoadOptions::isolate` bounds that case with a worker deadline.)
  {
    std::error_code ec;
    const auto status = std::filesystem::status(path, ec);
    if (ec || !std::filesystem::exists(status)) {
      return error(Status::InvalidInput, "io.open_failed", "could not open the file for reading");
    }
    if (!std::filesystem::is_regular_file(status)) {
      return error(Status::InvalidInput, "io.not_regular_file",
                   "only regular files can be loaded (not a pipe, socket or device)");
    }
  }
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    return error(Status::InvalidInput, "io.open_failed", "could not open the file for reading");
  }
  const std::streampos end = file.tellg();
  if (end < 0) {
    return error(Status::InvalidInput, "io.size_failed", "could not determine the file size");
  }
  const auto size = static_cast<std::uint64_t>(end);
  if (size > options.max_file_bytes) {
    return error(Status::ResourceLimit, "io.file_too_large",
                 "file exceeds the configured size limit");
  }
  if (size == 0) {
    return error(Status::InvalidInput, "image.empty_file", "the file is empty");
  }

  ByteBuffer data;
  if (size >= options.map_threshold_bytes) {
    file.close();
    auto mapped = ByteBuffer::map_file(path, size);
    if (!mapped) {
      return mapped.diagnostic();
    }
    data = std::move(mapped.value());
  } else {
    std::vector<std::byte> bytes(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    constexpr std::size_t kChunkSize = 64 * 1024;
    std::uint64_t offset = 0;
    while (offset < size) {
      if (options.cancellation_token.is_cancelled()) {
        return error(Status::Cancelled, "io.cancelled", "file loading was cancelled");
      }
      const auto to_read =
          static_cast<std::size_t>(std::min<std::uint64_t>(size - offset, kChunkSize));
      file.read(reinterpret_cast<char*>(bytes.data() + offset),
                static_cast<std::streamsize>(to_read));
      if (!file || static_cast<std::size_t>(file.gcount()) != to_read) {
        return error(Status::InvalidInput, "io.read_failed", "could not read the whole file");
      }
      offset += to_read;
    }
    data = ByteBuffer(std::move(bytes));
  }
  if (options.cancellation_token.is_cancelled()) {
    return error(Status::Cancelled, "io.cancelled", "file loading was cancelled");
  }

  // Intel HEX and S-record files are decoded into one flat image at their lowest address,
  // which is analysed as raw bytes. A malformed record is an error, not raw bytes.
  if (!options.force_raw && !options.dyld_image.has_value() && !options.memory_map.has_value()) {
    const RecordFormat records = detect_record_format(data.span());
    if (records != RecordFormat::None) {
      auto decoded = decode_records(data.span(), records, options.max_file_bytes);
      if (!decoded) {
        return decoded.diagnostic();
      }
      LoadOptions flat = options;
      flat.force_raw = true;
      flat.raw_base_address = decoded.value().base;
      flat.has_raw_entry_point = decoded.value().has_entry_point;
      flat.raw_entry_point = decoded.value().entry_point;
      data = ByteBuffer(std::move(decoded.value().bytes));
      auto flat_image = parse_binary(data.span(), path, flat);
      if (!flat_image) {
        return flat_image.diagnostic();
      }
      flat_image.value().format_detail = record_format_name(records);
      return LoadedBinary{std::move(flat_image.value()), std::move(data)};
    }
  }

  auto image = parse_binary(data.span(), path, options);
  if (!image) {
    return image.diagnostic();
  }
  // An ELF object is laid out and relocated. Its analysed bytes are a patched copy, so
  // the buffer that the image's file offsets refer to is replaced with that copy.
  if (image.value().format == BinaryFormat::Elf && is_relocatable_elf(data.span())) {
    auto linked = link_relocatable_object(data.span(), image.value());
    if (!linked) {
      return linked.diagnostic();
    }
    data = ByteBuffer(std::move(linked.value()));
  }
  return LoadedBinary{std::move(image.value()), std::move(data)};
}

Result<BinaryImage> load_binary_file(const std::string& path, const LoadOptions& options) {
  auto loaded = load_binary(path, options);
  if (!loaded) {
    return loaded.diagnostic();
  }
  return std::move(loaded.value().image);
}

std::optional<FileLocation> file_location_of(const BinaryImage& image,
                                             std::uint64_t address) noexcept {
  for (const Section& section : image.sections) {
    if (!section.has_file_data || section.file_size == 0 || address < section.address ||
        address - section.address >= section.file_size) {
      continue;
    }
    const std::uint64_t within = address - section.address;
    return FileLocation{section.file_offset + within, section.file_size - within};
  }
  return std::nullopt;
}

}  // namespace donkey
