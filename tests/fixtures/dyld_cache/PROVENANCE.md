# Provenance: dyld shared cache fixtures (G30-T2)

Every file in this directory is **synthetic and hand-built by
`make_sample_dyld_cache.py`**, a generator written for this repository.
No Apple dyld shared cache, kernel collection, toolchain output or vendor
file was fetched, copied or committed, and none is needed: the layouts
follow the public format definitions in Apple's open-source dyld header
`dyld_cache_format.h` (`dyld_cache_header`, `dyld_cache_mapping_info`,
`dyld_cache_image_info`, `dyld_subcache_entry`) and the `mach_header_64` /
`LC_SEGMENT_64` / `LC_SYMTAB` layouts, reimplemented in the generator's own
code. Nothing from those headers is vendored into Donkey.

`make_sample_dyld_cache.py` is deterministic (fixed UUIDs, zero timestamps)
and writes, next to itself:

- `dyld_shared_cache` — a 512-byte-header cache with two mappings, two
  Mach-O images (x86_64 and arm64 dylibs), an image array, a path pool, a
  dummy slide-info range, a recorded code-signature range and one subcache
  entry (`.test.data`). The exact byte layout is documented in the
  generator's docstring and mirrored by `tests/unit/dyld_cache_test.cpp`.
- `libalpha.dylib`, `libbeta.dylib` — the two embedded Mach-O images,
  standalone, with the same virtual addresses, so a test can compare an
  image opened from the cache with the standalone file. The standalone files
  declare image-relative offsets (`__TEXT` fileoff 0); the copies inside
  `dyld_shared_cache` declare cache-absolute offsets (`__TEXT` fileoff ==
  the header's cache offset, the mapping translation of its vmaddr), as
  Apple's cache builder writes them (`cache_builder/
  NewSharedCacheBuilder.cpp` in apple-oss-distributions/dyld:
  `segment.fileOffset = dylibSegment.subCacheFileOffset`). The image-info
  entries carry fixed modTime/inode words (`dyld_cache_image_info` is
  `{address, modTime, inode, pathFileOffset, pad}` in the same header).
- `kernelcache` — one standalone arm64 `MH_EXECUTE` Mach-O with `LC_MAIN`,
  standing in for a Mach-O kernel collection opened as one kernel image
  (per-kext extraction from a prelink dictionary is not part of G30-T2).

Regenerate with:

```
python tests/fixtures/dyld_cache/make_sample_dyld_cache.py
```

Truncations of `dyld_shared_cache` under `tests/fuzz/corpus/dyld_cache/`
are seeds for `fuzz_dyld_cache`, produced by the same generator's output.
