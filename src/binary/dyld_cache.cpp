#include "donkey/binary/dyld_cache.h"

#include <algorithm>
#include <charconv>
#include <cinttypes>
#include <cstdio>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "donkey/core/checked.h"
#include "donkey/core/sha256.h"
#include "parsers.h"

namespace donkey {
namespace {

// Field offsets in dyld_cache_header (public layout; see dyld_cache.h). The
// header has grown between generations: `mappingOffset` is also the header
// size (the mappings follow the header), so a field is present only when the
// header reaches its end. The image array lived at 24/28 in classic caches;
// newer caches leave those unused and carry the real offset/count near the
// end of the grown header.
constexpr std::uint64_t kMagicSize = 16;
constexpr std::uint64_t kMappingOffsetField = 16;
constexpr std::uint64_t kMappingCountField = 20;
constexpr std::uint64_t kImagesOffsetOldField = 24;
constexpr std::uint64_t kImagesCountOldField = 28;
constexpr std::uint64_t kDyldBaseField = 32;
constexpr std::uint64_t kCodeSignatureOffsetField = 40;
constexpr std::uint64_t kCodeSignatureSizeField = 48;
constexpr std::uint64_t kSlideOffsetField = 56;
constexpr std::uint64_t kSlideSizeField = 64;
constexpr std::uint64_t kLocalSymbolsOffsetField = 72;
constexpr std::uint64_t kLocalSymbolsSizeField = 80;
constexpr std::uint64_t kMappingWithSlideOffsetField = 312;
constexpr std::uint64_t kMappingWithSlideCountField = 316;
constexpr std::uint64_t kSubcacheArrayOffsetField = 392;
constexpr std::uint64_t kSubcacheArrayCountField = 396;
constexpr std::uint64_t kImagesOffsetField = 448;
constexpr std::uint64_t kImagesCountField = 452;
// mappingOffset past this offset means current-generation (56-byte) subcache
// entries carrying a file suffix; at or below it, first-generation 24-byte ones.
constexpr std::uint64_t kCacheSubTypeOffset = 456;

constexpr std::uint64_t kMappingSize = 32;
constexpr std::uint64_t kImageSize = 32;
constexpr std::uint64_t kMappingWithSlideSize = 56;
constexpr std::uint64_t kSubcacheSizeV1 = 24;
constexpr std::uint64_t kSubcacheSize = 56;

std::string hex64(std::uint64_t value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "0x%" PRIx64, value);
  return buffer;
}

std::string uuid_hex(std::span<const std::byte> uuid) {
  static constexpr char kHex[] = "0123456789abcdef";
  std::string text;
  text.reserve(uuid.size() * 2);
  for (const std::byte value : uuid) {
    const auto byte = std::to_integer<unsigned>(value);
    text += kHex[byte >> 4U];
    text += kHex[byte & 0xFU];
  }
  return text;
}

/// The mapping holding `address` in a validated (sorted, non-overlapping) table.
const DyldCacheMapping* mapping_for(const std::vector<DyldCacheMapping>& mappings,
                                    std::uint64_t address) noexcept {
  std::size_t lo = 0;
  std::size_t hi = mappings.size();
  while (lo < hi) {
    const std::size_t mid = lo + (hi - lo) / 2;
    if (address < mappings[mid].address) {
      hi = mid;
    } else {
      lo = mid + 1;
    }
  }
  if (lo == 0) {
    return nullptr;
  }
  const DyldCacheMapping& candidate = mappings[lo - 1];
  if (address - candidate.address < candidate.size) {
    return &candidate;
  }
  return nullptr;
}

}  // namespace

bool is_dyld_cache(std::span<const std::byte> data) noexcept {
  if (data.size() < kMagicSize) {
    return false;
  }
  constexpr std::string_view kPrefix = "dyld_v1";
  for (std::size_t i = 0; i < kPrefix.size(); ++i) {
    if (static_cast<char>(data[i]) != kPrefix[i]) {
      return false;
    }
  }
  for (std::size_t i = kPrefix.size(); i < kMagicSize; ++i) {
    const auto byte = static_cast<unsigned char>(data[i]);
    if (byte < 0x20U || byte >= 0x7FU) {
      return false;
    }
  }
  return true;
}

Result<DyldCacheIndex> read_dyld_cache_index(std::span<const std::byte> data,
                                             const DyldCacheOptions& options) {
  const ByteReader reader(data);
  const std::uint64_t total = reader.size();
  if (!is_dyld_cache(data)) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.bad_magic",
                                      "the file does not start with a dyld_v1 cache magic", 0);
  }
  // The header must at least hold the fields through dyldBaseAddress, and the
  // mappings start right after it, so mappingOffset is the header size.
  if (total < kDyldBaseField + 8) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.truncated_header",
                                      "the dyld cache header is truncated", 0);
  }
  const auto mapping_offset = reader.u32(kMappingOffsetField, Endian::Little);
  const auto mapping_count = reader.u32(kMappingCountField, Endian::Little);
  const auto dyld_base = reader.u64(kDyldBaseField, Endian::Little);
  if (!mapping_offset || !mapping_count || !dyld_base) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.truncated_header",
                                      "the dyld cache header is truncated", 0);
  }
  const std::uint64_t header_size = mapping_offset.value();
  if (header_size < kDyldBaseField + 8 || header_size > total) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.truncated_header",
                                      "the dyld cache header size lies outside the file",
                                      kMappingOffsetField);
  }
  if (mapping_count.value() == 0) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.no_mappings",
                                      "the dyld cache declares no mappings", kMappingCountField);
  }
  if (mapping_count.value() > options.max_mappings) {
    return make_error<DyldCacheIndex>(Status::ResourceLimit, "dyld_cache.too_many_mappings",
                                      "mapping count exceeds the limit", kMappingCountField);
  }
  std::uint64_t mapping_bytes = 0;
  if (checked::mul_overflow(mapping_count.value(), kMappingSize, mapping_bytes) ||
      !checked::in_range(header_size, mapping_bytes, total)) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.truncated_mappings",
                                      "the mapping array lies outside the file", header_size);
  }

  DyldCacheIndex index;
  index.dyld_base_address = dyld_base.value();
  index.mappings.reserve(mapping_count.value());
  const auto add_note = [&index](std::string note) {
    index.partial = true;
    if (!index.note.empty()) {
      index.note += "; ";
    }
    index.note += note;
  };

  // Mappings are a core table: any malformed entry refuses the whole read.
  std::uint64_t previous_end = 0;
  for (std::uint64_t i = 0; i < mapping_count.value(); ++i) {
    if (options.cancellation_token.is_cancelled()) {
      return make_error<DyldCacheIndex>(Status::Cancelled, "io.cancelled",
                                        "reading the dyld cache was cancelled", 0);
    }
    const std::uint64_t at = header_size + i * kMappingSize;
    const auto address = reader.u64(at, Endian::Little);
    const auto size = reader.u64(at + 8, Endian::Little);
    const auto file_offset = reader.u64(at + 16, Endian::Little);
    const auto max_prot = reader.u32(at + 24, Endian::Little);
    const auto init_prot = reader.u32(at + 28, Endian::Little);
    if (!address || !size || !file_offset || !max_prot || !init_prot) {
      return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.bad_mapping",
                                        "a mapping entry could not be read", at);
    }
    const auto bad_mapping = [&at](std::string message) {
      return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.bad_mapping",
                                        std::move(message), at);
    };
    if (size.value() == 0) {
      return bad_mapping("a mapping has zero size");
    }
    std::uint64_t address_end = 0;
    if (checked::add_overflow(address.value(), size.value(), address_end)) {
      return bad_mapping("a mapping address range wraps around");
    }
    if (!checked::in_range(file_offset.value(), size.value(), total)) {
      return bad_mapping("a mapping file range lies outside the cache file");
    }
    if ((max_prot.value() & ~7U) != 0 || (init_prot.value() & ~max_prot.value()) != 0) {
      return bad_mapping("a mapping has protection bits outside its maximum protection");
    }
    if (i > 0 && address.value() < previous_end) {
      return bad_mapping("the mappings overlap or are out of order");
    }
    previous_end = address_end;
    index.mappings.push_back(DyldCacheMapping{address.value(), size.value(), file_offset.value(),
                                              max_prot.value(), init_prot.value()});
  }

  // The image array. Newer headers (reaching the fields at 448/452) carry the real
  // offset/count there; classic ones carry them at 24/28.
  std::uint64_t images_offset = 0;
  std::uint64_t images_count = 0;
  const auto read_images_fields = [&](std::uint64_t offset_field, std::uint64_t count_field,
                                      std::uint64_t& offset_out, std::uint64_t& count_out) {
    const auto off = reader.u32(offset_field, Endian::Little);
    const auto count = reader.u32(count_field, Endian::Little);
    if (!off || !count) {
      return false;
    }
    offset_out = off.value();
    count_out = count.value();
    return true;
  };
  const bool new_images_fields = header_size >= kImagesCountField + 4;
  if (new_images_fields
          ? !read_images_fields(kImagesOffsetField, kImagesCountField, images_offset, images_count)
          : !read_images_fields(kImagesOffsetOldField, kImagesCountOldField, images_offset,
                                images_count)) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.truncated_header",
                                      "the dyld cache header is truncated", 0);
  }
  if (images_count > options.max_images) {
    return make_error<DyldCacheIndex>(Status::ResourceLimit, "dyld_cache.too_many_images",
                                      "image count exceeds the limit", 0);
  }
  std::uint64_t images_bytes = 0;
  if (checked::mul_overflow(images_count, kImageSize, images_bytes) ||
      !checked::in_range(images_offset, images_bytes, total)) {
    return make_error<DyldCacheIndex>(Status::InvalidInput, "dyld_cache.truncated_images",
                                      "the image array lies outside the file", images_offset);
  }

  // Image entries: a malformed entry stops the list with the valid prefix kept.
  // `dyld_cache_image_info` is {address, modTime, inode, pathFileOffset, pad}:
  // the modTime/inode words are read and recorded (they are not bounds — see
  // dyld_cache.h), and a duplicate header address stops the list so two entries
  // cannot claim the same header bytes. Retained path bytes are capped in
  // total (`max_total_path_bytes`) as well as per path.
  std::unordered_set<std::string> seen_paths;
  std::unordered_set<std::uint64_t> seen_addresses;
  std::uint64_t total_path_bytes = 0;
  for (std::uint64_t i = 0; i < images_count; ++i) {
    if (options.cancellation_token.is_cancelled()) {
      return make_error<DyldCacheIndex>(Status::Cancelled, "io.cancelled",
                                        "reading the dyld cache was cancelled", 0);
    }
    const std::uint64_t at = images_offset + i * kImageSize;
    const auto address = reader.u64(at, Endian::Little);
    const auto mod_time = reader.u64(at + 8, Endian::Little);
    const auto inode = reader.u64(at + 16, Endian::Little);
    const auto path_offset = reader.u32(at + 24, Endian::Little);
    std::string stop;
    std::string path;
    if (!address || !mod_time || !inode || !path_offset) {
      stop = "an image entry could not be read";
    } else {
      const auto raw_path = reader.c_string(path_offset.value(), options.max_path_bytes);
      if (!raw_path) {
        stop = "an image path is not NUL-terminated within the limit";
      } else if (raw_path.value().empty()) {
        stop = "an image path is empty";
      } else if (raw_path.value().size() > options.max_total_path_bytes - total_path_bytes) {
        stop = "the total image path bytes exceed the limit";
      } else {
        total_path_bytes += raw_path.value().size();
        path = sanitize_name(raw_path.value());
      }
    }
    const DyldCacheMapping* mapping = nullptr;
    if (stop.empty()) {
      mapping = mapping_for(index.mappings, address.value());
      if (mapping == nullptr) {
        stop = "an image address lies outside every mapping";
      } else if (!seen_paths.insert(path).second) {
        stop = "a duplicate image path";
      } else if (!seen_addresses.insert(address.value()).second) {
        stop = "a duplicate image address";
      }
    }
    if (!stop.empty()) {
      add_note("image " + std::to_string(i) + ": " + stop);
      break;
    }
    DyldCacheImageInfo info;
    info.path = std::move(path);
    info.address = address.value();
    info.file_offset = mapping->file_offset + (info.address - mapping->address);
    info.mod_time = mod_time.value();
    info.inode = inode.value();
    index.images.push_back(std::move(info));
  }

  // Subcache array (present only when the grown header reaches its fields).
  if (header_size >= kSubcacheArrayCountField + 4) {
    const auto subcache_offset = reader.u32(kSubcacheArrayOffsetField, Endian::Little);
    const auto subcache_count = reader.u32(kSubcacheArrayCountField, Endian::Little);
    if (!subcache_offset || !subcache_count) {
      add_note("the subcache array fields could not be read");
    } else if (subcache_count.value() > options.max_subcaches) {
      add_note("the subcache count exceeds the limit; subcaches are not listed");
    } else if (subcache_count.value() > 0) {
      const std::uint64_t entry_size =
          header_size > kCacheSubTypeOffset ? kSubcacheSize : kSubcacheSizeV1;
      std::uint64_t subcache_bytes = 0;
      if (checked::mul_overflow(subcache_count.value(), entry_size, subcache_bytes) ||
          !checked::in_range(subcache_offset.value(), subcache_bytes, total)) {
        add_note("the subcache array lies outside the cache file; subcaches are not listed");
      } else {
        for (std::uint64_t i = 0; i < subcache_count.value(); ++i) {
          const std::uint64_t at = subcache_offset.value() + i * entry_size;
          const auto uuid = reader.slice(at, 16);
          const auto vm_offset = reader.u64(at + 16, Endian::Little);
          std::string suffix;
          std::string stop;
          if (!uuid || !vm_offset) {
            stop = "a subcache entry could not be read";
          } else if (entry_size == kSubcacheSize) {
            const auto raw = reader.slice(at + 24, 32);
            if (!raw) {
              stop = "a subcache entry could not be read";
            } else {
              const std::string_view bytes(reinterpret_cast<const char*>(raw.value().data()),
                                           raw.value().size());
              const std::size_t terminator = bytes.find('\0');
              suffix = std::string(
                  terminator == std::string_view::npos ? bytes : bytes.substr(0, terminator));
              for (const char c : suffix) {
                const auto byte = static_cast<unsigned char>(c);
                if (byte < 0x20U || byte >= 0x7FU || c == '/' || c == '\\') {
                  stop = "a subcache suffix is not one printable path component";
                  break;
                }
              }
              if (suffix.empty() || suffix == "." || suffix == "..") {
                stop = "a subcache suffix is not one printable path component";
              }
            }
          }
          if (!stop.empty()) {
            add_note("subcache " + std::to_string(i) + ": " + stop);
            break;
          }
          index.subcaches.push_back(
              DyldCacheSubcache{std::move(suffix), uuid_hex(uuid.value()), vm_offset.value()});
        }
      }
    }
  }

  // Optional tables: recorded as present/absent, never interpreted. A nonzero
  // range outside the file makes the index partial with a note.
  const auto record_range = [&](std::uint64_t offset_field, std::uint64_t size_field,
                                std::uint64_t needed, const char* what, bool& present) {
    present = false;
    if (header_size < needed) {
      return;
    }
    const auto offset = reader.u64(offset_field, Endian::Little);
    const auto size = reader.u64(size_field, Endian::Little);
    if (!offset || !size) {
      add_note(std::string(what) + " fields could not be read");
      return;
    }
    present = size.value() != 0;
    if (present && !checked::in_range(offset.value(), size.value(), total)) {
      add_note(std::string(what) +
               " range lies outside the cache file (recorded, not interpreted)");
    }
  };
  record_range(kSlideOffsetField, kSlideSizeField, kSlideSizeField + 8, "the slide-info",
               index.slide_info_present);
  if (header_size >= kMappingWithSlideCountField + 4) {
    const auto mws_offset = reader.u32(kMappingWithSlideOffsetField, Endian::Little);
    const auto mws_count = reader.u32(kMappingWithSlideCountField, Endian::Little);
    if (!mws_offset || !mws_count) {
      add_note("the mapping-and-slide table fields could not be read");
    } else if (mws_count.value() > 0) {
      index.slide_info_present = true;
      std::uint64_t mws_bytes = 0;
      if (mws_count.value() > options.max_mappings ||
          checked::mul_overflow(mws_count.value(), kMappingWithSlideSize, mws_bytes) ||
          !checked::in_range(mws_offset.value(), mws_bytes, total)) {
        add_note(
            "the mapping-and-slide table lies outside the cache file or exceeds the "
            "mapping limit (recorded, not interpreted)");
      }
    }
  }
  record_range(kCodeSignatureOffsetField, kCodeSignatureSizeField, kCodeSignatureSizeField + 8,
               "the code-signature", index.code_signature_present);
  record_range(kLocalSymbolsOffsetField, kLocalSymbolsSizeField, kLocalSymbolsSizeField + 8,
               "the local-symbols", index.local_symbols_present);

  return index;
}

Result<BinaryImage> parse_dyld_cache_image(std::span<const std::byte> data,
                                           const std::string& cache_path, std::string_view selector,
                                           const DyldCacheOptions& options) {
  auto index = read_dyld_cache_index(data, options);
  if (!index) {
    return index.diagnostic();
  }

  const DyldCacheImageInfo* chosen = nullptr;
  if (selector.starts_with('#')) {
    std::uint64_t wanted = 0;
    const std::string_view digits = selector.substr(1);
    const char* begin = digits.data();
    const char* end = digits.data() + digits.size();
    const auto parsed = std::from_chars(begin, end, wanted);
    if (parsed.ec == std::errc() && parsed.ptr == end && wanted < index.value().images.size()) {
      chosen = &index.value().images[static_cast<std::size_t>(wanted)];
    }
    if (chosen == nullptr) {
      return make_error<BinaryImage>(Status::InvalidInput, "dyld_cache.image_not_found",
                                     "the cache has no image #" + std::string(digits), 0);
    }
  } else {
    for (const DyldCacheImageInfo& image : index.value().images) {
      if (image.path == selector) {
        chosen = &image;
        break;
      }
    }
    if (chosen == nullptr) {
      if (!index.value().subcaches.empty()) {
        return make_error<BinaryImage>(
            Status::InvalidInput, "dyld_cache.subcache_unavailable",
            "no image '" + std::string(selector) +
                "' in this cache file; it may live in a sibling subcache file, which is not "
                "opened (list them with `dyld list`)",
            0);
      }
      return make_error<BinaryImage>(Status::InvalidInput, "dyld_cache.image_not_found",
                                     "the cache has no image '" + std::string(selector) + "'", 0);
    }
  }

  BinaryImage image;
  image.path = cache_path;
  image.format = BinaryFormat::MachO;
  image.file_size = static_cast<std::uint64_t>(data.size());
  {
    constexpr std::size_t kChunk = 4u << 20;
    Sha256 hasher;
    for (std::size_t offset = 0; offset < data.size(); offset += kChunk) {
      if (options.cancellation_token.is_cancelled()) {
        return make_error<BinaryImage>(Status::Cancelled, "io.cancelled",
                                       "file loading was cancelled", 0);
      }
      hasher.update(data.subspan(offset, std::min(kChunk, data.size() - offset)));
    }
    image.sha256 = Sha256::hex(hasher.finish());
  }

  const auto magic = [&] {
    const ByteReader reader(data);
    const auto little = reader.u32(chosen->file_offset, Endian::Little);
    const auto big = reader.u32(chosen->file_offset, Endian::Big);
    if (!little || !big) {
      return false;
    }
    return little.value() == 0xFEEDFACFU || little.value() == 0xFEEDFACEU ||
           big.value() == 0xFEEDFACFU || big.value() == 0xFEEDFACEU;
  }();
  if (!magic) {
    return make_error<BinaryImage>(
        Status::InvalidInput, "dyld_cache.image_inconsistent",
        "image '" + chosen->path + "' does not start with a Mach-O header at its cache offset",
        chosen->file_offset);
  }

  binary::detail::MachoContainerContext context;
  context.header_offset = chosen->file_offset;
  // Cache mode: declared offsets are cache-absolute, so there is no storage
  // base to add to them (see MachoContainerContext).
  context.storage_base = 0;
  context.read_limit = static_cast<std::uint64_t>(data.size());
  context.cache_mappings = &index.value().mappings;
  context.cache_image_address = chosen->address;
  if (auto parsed = binary::detail::parse_macho_at(ByteReader(data), image, context); !parsed) {
    return parsed.diagnostic();
  }

  // Cross-check the opened image against the rest of the index: no segment of
  // this image may cover another listed image's header, in virtual space
  // ([vmaddr, vmaddr+filesize)) or in file space ([file_offset, +filesize)).
  // The mappings span the whole cache (macho.cpp has already checked each
  // segment against them), so without this a malformed header/entry could
  // attribute the following image's bytes to this one. Image-info entries
  // carry no size to bound an image by (see dyld_cache.h), so the other
  // images' headers are the bound. File-backed ranges only: zerofill and
  // __PAGEZERO carry no bytes of another image.
  for (const DyldCacheImageInfo& other : index.value().images) {
    if (other.address == chosen->address) {
      continue;
    }
    for (const Segment& segment : image.segments) {
      if (segment.file_size == 0) {
        continue;
      }
      const bool covers_address = other.address >= segment.virtual_address &&
                                  other.address - segment.virtual_address < segment.file_size;
      const bool covers_offset = other.file_offset >= segment.file_offset &&
                                 other.file_offset - segment.file_offset < segment.file_size;
      if (covers_address || covers_offset) {
        return make_error<BinaryImage>(
            Status::InvalidInput, "dyld_cache.image_inconsistent",
            "segment '" + segment.name + "' of image '" + chosen->path +
                "' covers the header of image '" + other.path +
                "'; the entry/header attributes another image's bytes to this one",
            other.file_offset);
      }
    }
  }

  image.format_detail += " [dyld cache '" + chosen->path + "' at " + hex64(chosen->address) +
                         ", cache dyld base " + hex64(index.value().dyld_base_address) + "]";
  if (index.value().slide_info_present) {
    image.partial = true;
    image.add_diagnostic(Status::Partial, "dyld_cache.slide_not_applied",
                         "slide info is present in the cache and is not applied; addresses are "
                         "the stored cache addresses");
  }
  if (index.value().partial) {
    image.partial = true;
    image.add_diagnostic(Status::Partial, "dyld_cache.partial_index",
                         "the cache index is partial: " + index.value().note);
  }

  // Assign stable IDs in deterministic order, as parse_binary does.
  for (std::size_t i = 0; i < image.sections.size(); ++i) {
    image.sections[i].id = SectionId{i + 1};
  }
  for (std::size_t i = 0; i < image.symbols.size(); ++i) {
    image.symbols[i].id = SymbolId{i + 1};
  }
  return image;
}

}  // namespace donkey
