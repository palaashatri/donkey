#!/usr/bin/env python3
"""Hand-built synthetic dyld shared cache fixture for Donkey's G30-T2 tests.

Written for this repository. No Apple cache, toolchain output or vendor file
is used; see PROVENANCE.md in this directory. The byte layouts follow the
public format definitions in Apple's open-source dyld header
``dyld_cache_format.h`` (``dyld_cache_header``, ``dyld_cache_mapping_info``,
``dyld_cache_image_info``, ``dyld_subcache_entry``), implemented here from
those definitions in this script's own code.

Outputs (written next to this script):
  dyld_shared_cache  a two-image cache with two mappings, an image array, a
                     path string pool, a dummy slide-info range, a recorded
                     code-signature range and one subcache entry.
  libalpha.dylib     the first embedded Mach-O (x86_64), standalone.
  libbeta.dylib      the second embedded Mach-O (arm64), standalone.
  kernelcache        one standalone Mach-O kernel collection (arm64,
                     MH_EXECUTE with LC_MAIN), opened as one kernel image.

Cache layout (offsets the unit tests mirror; keep them in sync):
  0x000  dyld_cache_header, 512 bytes (mappingOffset = 512)
  0x200  two dyld_cache_mapping_info entries (32 bytes each)
  0x240  two dyld_cache_image_info entries (32 bytes each)
  0x280  one dyld_subcache_entry (56 bytes, current generation)
  0x2C0  path pool: "/usr/lib/libAlpha.dylib\\0/usr/lib/libBeta.dylib\\0"
  0x300  dummy slide-info range (16 bytes)
  0x2000 libAlpha Mach-O at virtual address 0x100001000
  0x12000 libBeta Mach-O at virtual address 0x100011000
  0x28000 recorded code-signature range (0x100 bytes, zeros)
Mappings: [0x100000000, +0x20000) -> file 0x1000 (r-x), containing both
images; [0x100020000, +0x8000) -> file 0x21000 (rw-), no image segment.

Each embedded Mach-O has __TEXT, __DATA (image-relative offset 0x1000) and
__LINKEDIT (image-relative offset 0x1100) segments whose vmaddr - image base
equals their image-relative fileoff, one section per __TEXT/__DATA segment,
an LC_UUID and an LC_SYMTAB with one function symbol.

Declared file offsets differ between the standalone files and the copies
embedded in the cache, as they do in a real cache: a standalone Mach-O
declares image-relative offsets (__TEXT fileoff 0), while the cache builder
rewrites every segment/section/linkedit offset of a cached image to its
region in the cache file (Apple dyld cache_builder,
NewSharedCacheBuilder.cpp: ``segment.fileOffset =
dylibSegment.subCacheFileOffset.rawValue()``; section offsets likewise take
cache-file offsets). So the embedded libAlpha declares __TEXT fileoff
0x2000 (its header's cache offset, the mapping translation of its vmaddr
0x100001000 under mapping 1), __DATA fileoff 0x3000 and __LINKEDIT/symtab
offsets shifted by the same 0x2000. The image-info entries carry
modTime/inode words (``dyld_cache_image_info`` is {address, modTime, inode,
pathFileOffset, pad} in Apple's dyld_cache_format.h), fixed values below.
"""

import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent

HEADER_SIZE = 512
MAPPINGS_OFF = 0x200
IMAGES_OFF = 0x240
SUBCACHE_OFF = 0x280
STRINGS_OFF = 0x2C0
SLIDE_OFF = 0x300
SLIDE_SIZE = 0x10
CODESIG_OFF = 0x28000
CODESIG_SIZE = 0x100
PATH_ALPHA = b"/usr/lib/libAlpha.dylib"
PATH_BETA = b"/usr/lib/libBeta.dylib"

MAPPING1 = (0x100000000, 0x20000, 0x1000, 7, 5)   # addr, size, fileoff, maxprot, initprot
MAPPING2 = (0x100020000, 0x8000, 0x21000, 7, 3)
IMG1_OFF = 0x2000
IMG2_OFF = 0x12000
IMG1_BASE = 0x100001000
IMG2_BASE = 0x100011000
CACHE_SIZE = 0x29000

MH_MAGIC_64 = 0xFEEDFACF
MH_EXECUTE = 2
MH_DYLIB = 6
CPU_TYPE_X86_64 = 0x01000007
CPU_TYPE_ARM64 = 0x0100000C
LC_SEGMENT_64 = 0x19
LC_SYMTAB = 0x2
LC_UUID = 0x1B
LC_MAIN = 0x80000028

IMAGE_SIZE = 0x1300
CODE_OFF = 0x200


def segment64(name, vmaddr, vmsize, fileoff, filesize, maxprot, initprot, sections):
    out = struct.pack(
        "<II16sQQQQiiII",
        LC_SEGMENT_64,
        72 + 80 * len(sections),
        name.encode().ljust(16, b"\0"),
        vmaddr,
        vmsize,
        fileoff,
        filesize,
        maxprot,
        initprot,
        len(sections),
        0,
    )
    for sect, seg, addr, size, off, align, flags in sections:
        out += struct.pack(
            "<16s16sQQIIIIIIII",
            sect.encode().ljust(16, b"\0"),
            seg.encode().ljust(16, b"\0"),
            addr,
            size,
            off,
            align,
            0,
            0,
            flags,
            0,
            0,
            0,
        )
    return out


def build_macho(base, cputype, cpusubtype, filetype, uuid_bytes, code, symbol_name,
                with_main, file_base=0):
    """One minimal Mach-O 64 image of IMAGE_SIZE bytes; vmaddr-base == the
    image-relative file offset. Declared offsets are image-relative plus
    `file_base`: 0 for a standalone file, the image's cache offset for the
    copy embedded in the cache (cache-absolute, as a real cache builder
    writes them; see the module docstring). Byte positions inside the blob
    do not move."""
    strings = b"\0" + symbol_name.encode() + b"\0"
    symoff = file_base + 0x1100
    stroff = symoff + 16

    text = segment64(
        "__TEXT", base, 0x1000, file_base, 0x1000, 7, 5,
        [("__text", "__TEXT", base + CODE_OFF, len(code), file_base + CODE_OFF, 4, 0x80000400)],
    )
    data = segment64(
        "__DATA", base + 0x1000, 0x1000, file_base + 0x1000, 0x100, 3, 3,
        [("__data", "__DATA", base + 0x1000, 0x100, file_base + 0x1000, 3, 0)],
    )
    linkedit = segment64("__LINKEDIT", base + 0x1100, 0x1000, file_base + 0x1100, 0x200, 1, 1, [])
    uuid_cmd = struct.pack("<II", LC_UUID, 24) + uuid_bytes
    symtab_cmd = struct.pack("<IIIIII", LC_SYMTAB, 24, symoff, 1, stroff, len(strings))
    commands = [text, data, linkedit, uuid_cmd, symtab_cmd]
    if with_main:
        commands.append(struct.pack("<IIQQ", LC_MAIN, 24, file_base + CODE_OFF, 0))
    commands = b"".join(commands)

    ncmds = 5 + (1 if with_main else 0)
    header = struct.pack(
        "<IIIIIIII",
        MH_MAGIC_64,
        cputype,
        cpusubtype,
        filetype,
        ncmds,
        len(commands),
        0x200085,
        0,
    )
    assert len(header) == 32 and 32 + len(commands) <= CODE_OFF

    image = bytearray(IMAGE_SIZE)
    image[0:32] = header
    image[32:32 + len(commands)] = commands
    image[CODE_OFF:CODE_OFF + len(code)] = code
    image[0x1000:0x1010] = struct.pack("<QQ", 0x1122334455667788, 0x99)
    # nlist_64: n_strx, n_type (N_SECT|N_EXT), n_sect, n_desc, n_value. Blob
    # positions stay image-relative; only the declared offsets carry file_base.
    blob_symoff = 0x1100
    image[blob_symoff:blob_symoff + 16] = struct.pack("<IBBHQ", 1, 0x0F, 1, 0, base + CODE_OFF)
    image[blob_symoff + 16:blob_symoff + 16 + len(strings)] = strings
    return bytes(image)


def build_cache(alpha, beta):
    cache = bytearray(CACHE_SIZE)

    magic = b"dyld_v1   arm64e"
    assert len(magic) == 16
    cache[0:16] = magic
    # Classic fields (offsets also used by classic-generation caches).
    struct.pack_into("<II", cache, 16, HEADER_SIZE, 2)          # mappingOffset/Count
    struct.pack_into("<II", cache, 24, 0, 0)                     # imagesOffset/CountOld (unused)
    struct.pack_into("<Q", cache, 32, MAPPING1[0])               # dyldBaseAddress
    struct.pack_into("<Q", cache, 40, CODESIG_OFF)               # codeSignatureOffset
    struct.pack_into("<Q", cache, 48, CODESIG_SIZE)              # codeSignatureSize
    struct.pack_into("<Q", cache, 56, SLIDE_OFF)                 # slideInfoOffset (classic)
    struct.pack_into("<Q", cache, 64, SLIDE_SIZE)                # slideInfoSize (classic)
    struct.pack_into("<Q", cache, 72, 0)                         # localSymbolsOffset
    struct.pack_into("<Q", cache, 80, 0)                         # localSymbolsSize
    cache[88:104] = bytes(range(16))                             # cache uuid
    # Newer-generation fields (present because the 512-byte header reaches them).
    struct.pack_into("<I", cache, 392, SUBCACHE_OFF)             # subCacheArrayOffset
    struct.pack_into("<I", cache, 396, 1)                        # subCacheArrayCount
    struct.pack_into("<I", cache, 448, IMAGES_OFF)               # imagesOffset
    struct.pack_into("<I", cache, 452, 2)                        # imagesCount

    for i, (addr, size, fileoff, maxprot, initprot) in enumerate([MAPPING1, MAPPING2]):
        struct.pack_into("<QQQII", cache, MAPPINGS_OFF + 32 * i, addr, size, fileoff, maxprot, initprot)

    path1_off = STRINGS_OFF
    path2_off = STRINGS_OFF + len(PATH_ALPHA) + 1
    # dyld_cache_image_info {address, modTime, inode, pathFileOffset, pad}:
    # fixed modTime/inode words (recorded, not bounds).
    struct.pack_into("<QQQII", cache, IMAGES_OFF, IMG1_BASE, 1700000000, 111, path1_off, 0)
    struct.pack_into("<QQQII", cache, IMAGES_OFF + 32, IMG2_BASE, 1700000100, 222, path2_off, 0)

    cache[SUBCACHE_OFF:SUBCACHE_OFF + 16] = bytes(0xA0 + i for i in range(16))
    struct.pack_into("<Q", cache, SUBCACHE_OFF + 16, 0x20000)     # cacheVMOffset
    suffix = b".test.data\0"
    cache[SUBCACHE_OFF + 24:SUBCACHE_OFF + 24 + len(suffix)] = suffix

    cache[path1_off:path1_off + len(PATH_ALPHA) + 1] = PATH_ALPHA + b"\0"
    cache[path2_off:path2_off + len(PATH_BETA) + 1] = PATH_BETA + b"\0"
    cache[SLIDE_OFF:SLIDE_OFF + SLIDE_SIZE] = b"\x5a" * SLIDE_SIZE

    cache[IMG1_OFF:IMG1_OFF + len(alpha)] = alpha
    cache[IMG2_OFF:IMG2_OFF + len(beta)] = beta
    return bytes(cache)


def main():
    # x86_64: push rbp; mov rbp, rsp; xor eax, eax; pop rbp; ret
    alpha_code = bytes.fromhex("554889e531c05dc3")
    # arm64: stp x29, x30, [sp, #-16]! ... ret (two instructions are enough here)
    beta_code = struct.pack("<II", 0xA9BF7BFD, 0xD65F03C0)
    alpha = build_macho(IMG1_BASE, CPU_TYPE_X86_64, 3, MH_DYLIB,
                        bytes(range(0x10, 0x20)), alpha_code, "_alpha_func", False)
    beta = build_macho(IMG2_BASE, CPU_TYPE_ARM64, 0, MH_DYLIB,
                       bytes(range(0x20, 0x30)), beta_code, "_beta_func", False)
    # The copies embedded in the cache declare cache-absolute offsets.
    alpha_cached = build_macho(IMG1_BASE, CPU_TYPE_X86_64, 3, MH_DYLIB,
                               bytes(range(0x10, 0x20)), alpha_code, "_alpha_func", False,
                               file_base=IMG1_OFF)
    beta_cached = build_macho(IMG2_BASE, CPU_TYPE_ARM64, 0, MH_DYLIB,
                              bytes(range(0x20, 0x30)), beta_code, "_beta_func", False,
                              file_base=IMG2_OFF)
    kernel_base = 0xFFFFFE0000804000
    kernel = build_macho(kernel_base, CPU_TYPE_ARM64, 0, MH_EXECUTE,
                         bytes(range(0x30, 0x40)), beta_code, "_km_start", True)
    cache = build_cache(alpha_cached, beta_cached)

    outputs = {
        "dyld_shared_cache": cache,
        "libalpha.dylib": alpha,
        "libbeta.dylib": beta,
        "kernelcache": kernel,
    }
    for name, blob in outputs.items():
        (HERE / name).write_bytes(blob)
        print(f"{name}: {len(blob)} bytes")
    print(f"alpha at cache offset {IMG1_OFF:#x} (va {IMG1_BASE:#x}), "
          f"beta at {IMG2_OFF:#x} (va {IMG2_BASE:#x})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
