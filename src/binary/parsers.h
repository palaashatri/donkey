#pragma once

#include "donkey/binary/byte_reader.h"
#include "donkey/binary/dyld_cache.h"
#include "donkey/binary/firmware.h"
#include "donkey/binary/image.h"

namespace donkey::binary::detail {

// Parsers assume the magic bytes were already checked by parse_binary. They
// fill `image` completely or return a diagnostic; a failed parse must not be
// treated as a partial image.
[[nodiscard]] Result<void> parse_elf(ByteReader reader, BinaryImage& image);
[[nodiscard]] Result<void> parse_pe(ByteReader reader, BinaryImage& image);
[[nodiscard]] Result<void> parse_macho(ByteReader reader, BinaryImage& image,
                                       Architecture preferred_architecture = Architecture::Unknown);

/// Where a thin Mach-O header sits inside the reader it is parsed from, and how its
/// declared file offsets become stored offsets. A thin file is the header at 0 with
/// storage base 0; a fat slice passes a reader over the slice with the slice offset
/// as the storage base; both declare image-relative offsets. A dyld cache image
/// passes the whole-cache reader with the header's cache offset and the validated
/// cache mappings plus the image-info address: its declared offsets are
/// cache-absolute (the cache builder rewrites them to cache file offsets, so
/// __TEXT fileoff is the header's cache offset, not 0), stored offsets are the
/// declared offsets themselves, and segment translation against the mappings is a
/// hard check (`dyld_cache.image_inconsistent`) instead of an assumption.
/// `read_limit` is the exclusive end of this image's bytes in reader coordinates
/// (0: the whole reader).
struct MachoContainerContext {
  std::uint64_t header_offset = 0;
  std::uint64_t storage_base = 0;
  std::uint64_t read_limit = 0;
  const std::vector<DyldCacheMapping>* cache_mappings = nullptr;
  std::uint64_t cache_image_address = 0;
};

/// Parses the thin Mach-O whose header is at `context.header_offset` in `reader`,
/// deciding endianness and width from its magic (G30-T2).
[[nodiscard]] Result<void> parse_macho_at(ByteReader reader, BinaryImage& image,
                                          const MachoContainerContext& context);

/// Fills `image` (path, file size and SHA-256 already set by the caller) as a
/// firmware image placed by a user memory map (G30-T3). `svd` may be nullptr.
[[nodiscard]] Result<void> parse_firmware_image(ByteReader reader, BinaryImage& image,
                                                const MemoryMap& map, const SvdIndex* svd);

/// The bytes of the thin Mach-O that parse_macho took `architecture` from: `file` itself unless it
/// is universal, else the first slice of that architecture (empty when there is none).
[[nodiscard]] std::span<const std::byte> macho_slice_bytes(std::span<const std::byte> file,
                                                           Architecture architecture);

// Helpers shared by format parsers.
[[nodiscard]] Result<std::uint64_t> rva_to_file_offset(const BinaryImage& image, std::uint64_t rva);

}  // namespace donkey::binary::detail
