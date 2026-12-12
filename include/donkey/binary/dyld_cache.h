#pragma once

// Dyld shared caches and Mach-O kernel collections (G30-T2): a bounded index
// reader over a dyld shared cache (`read_dyld_cache_index`, modelled on
// `read_archive`) and opening exactly one image out of the cache
// (`parse_dyld_cache_image`), parsed over the whole-cache bytes through the
// Mach-O container context in `src/binary/macho.cpp`. A kernel collection is
// an ordinary Mach-O and needs no special path here: it opens as one kernel
// image (per-kext prelink extraction is not done).
//
// The layouts are the public `dyld_cache_header` / mapping / image-info /
// subcache-entry definitions from Apple's open-source dyld
// (`dyld_cache_format.h`), reimplemented in Donkey's own words; no code or
// data from them is vendored. Caches are read little-endian (every cache
// generation in current use is arm64/x86_64). Slide information, the code
// signature and local symbols are recorded as present/absent only: they are
// never interpreted or applied in T2, so an opened image's addresses are the
// stored cache addresses and the image is marked partial when slide info is
// present. Images that live only in a sibling subcache file are listed as
// subcache entries but cannot be opened from this file alone.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/cancellation.h"
#include "donkey/core/result.h"

namespace donkey {

struct DyldCacheMapping {
  std::uint64_t address = 0;      ///< first virtual address of the mapping (unslid)
  std::uint64_t size = 0;         ///< bytes mapped
  std::uint64_t file_offset = 0;  ///< where the mapping's bytes are in the cache file
  std::uint32_t max_prot = 0;     ///< VM_PROT_* bits (r=1, w=2, x=4)
  std::uint32_t init_prot = 0;
};

struct DyldCacheImageInfo {
  std::string path;           ///< sanitized stored image path; `--dyld-image` matches this exactly
  std::uint64_t address = 0;  ///< virtual address of the image's Mach-O header (unslid)
  std::uint64_t file_offset =
      0;  ///< cache offset of that header, through the mapping holding `address`
  /// The entry's `modTime`/`inode` fields (the two words after `address` in
  /// `dyld_cache_image_info`): recorded for completeness, never used as bounds.
  /// There are no size/vm-offset fields in that layout (Apple's
  /// `dyld_cache_format.h`, `dyld_cache_image_info {address, modTime, inode,
  /// pathFileOffset, pad}`), so an image's extent is not taken from its entry.
  std::uint64_t mod_time = 0;
  std::uint64_t inode = 0;
};

struct DyldCacheSubcache {
  /// The entry's file suffix (for example ".25.data"), validated printable with no
  /// '/'. Empty for first-generation entries, which carry no suffix string.
  std::string extension;
  std::string uuid;                   ///< the subcache file's UUID as 32 lowercase hex digits
  std::uint64_t cache_vm_offset = 0;  ///< entry's offset from the main cache base address
};

struct DyldCacheIndex {
  std::vector<DyldCacheMapping> mappings;
  std::vector<DyldCacheImageInfo> images;
  std::vector<DyldCacheSubcache> subcaches;
  /// Slide information is recorded, never applied (see the file comment).
  bool slide_info_present = false;
  bool code_signature_present = false;
  bool local_symbols_present = false;
  std::uint64_t dyld_base_address = 0;
  /// Reading stopped early, or an optional recorded table was out of range. The
  /// valid prefix (mappings always complete; images/subcaches up to the stop) is
  /// kept, and `note` says why.
  bool partial = false;
  std::string note;
};

struct DyldCacheOptions {
  std::uint64_t max_mappings = 1024;
  std::uint64_t max_images = 200'000;
  std::uint64_t max_path_bytes = 4096;
  /// Cap on the summed image-path bytes kept in an index, in addition to the
  /// per-path `max_path_bytes`: path strings are retained in memory, so their
  /// total is bounded separately (a cache cannot keep more than this many path
  /// bytes however many images it declares).
  std::uint64_t max_total_path_bytes = 64ULL << 20;
  std::uint64_t max_subcaches = 64;
  CancellationToken cancellation_token;
};

/// True when `data` starts with a known dyld cache magic: a `dyld_v1` variant
/// (the 16-byte magic is `dyld_v1` followed by spaces and a printable
/// architecture suffix, as in `dyld_v1   arm64e`). Anything else, including a
/// cache header too short to hold the magic, is not a cache.
[[nodiscard]] bool is_dyld_cache(std::span<const std::byte> data) noexcept;

/// Lists `data` as a dyld shared cache. A bad magic is `InvalidInput` with the
/// code `dyld_cache.bad_magic`; a truncated or out-of-range header, mapping
/// array or image array is `InvalidInput`/`ResourceLimit` with no partial
/// index (nothing past it is trustworthy). A malformed image or subcache entry
/// after valid ones keeps the valid prefix with `partial` and `note`, like
/// `read_archive`. Optional tables (slide info, code signature, local
/// symbols) are recorded as present/absent only; a nonzero range outside the
/// file makes the index partial with a note, never an error.
[[nodiscard]] Result<DyldCacheIndex> read_dyld_cache_index(std::span<const std::byte> data,
                                                           const DyldCacheOptions& options = {});

/// Opens one image out of the cache in `data`. `selector` is an exact stored
/// image path (as listed by `read_dyld_cache_index`) or `#<index>`; there is
/// no default-to-first image. An unknown `#<index>` or path is
/// `dyld_cache.image_not_found`; an unknown path in a cache that lists
/// subcaches is `dyld_cache.subcache_unavailable` (the image may live in a
/// sibling subcache file, which T2 never opens). `cache_path` becomes the
/// image's `path` (project identity and SHA-256 are the cache's); the
/// selector is named in `format_detail` only. The chosen image's segments
/// must lie inside the cache mappings with their declared (cache-absolute)
/// file offsets agreeing with the mapping translation — a header declaring
/// image-relative offsets (`__TEXT` fileoff 0) is refused — and no segment of
/// the opened image may cover another listed image's header in virtual or
/// file space, or the open is refused with `dyld_cache.image_inconsistent`:
/// a malformed entry cannot attribute the following image's bytes to this
/// one, and segments are never guess-translated.
[[nodiscard]] Result<BinaryImage> parse_dyld_cache_image(std::span<const std::byte> data,
                                                         const std::string& cache_path,
                                                         std::string_view selector,
                                                         const DyldCacheOptions& options = {});

}  // namespace donkey
