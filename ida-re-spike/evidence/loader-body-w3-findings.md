# Loader callback bodies - wave 3 (aof, amiga, geos, intelomf, javaldr, lx, mas, n64rom, expload, hpsom, sbn, archldr_zip)

Worker: loader-body-w3. Method: the twelve DLLs were imported into a private Ghidra 12.2
project `zerg-work/loader-body-w3/loader-body-w3.gpr` (`-noanalysis` import, then an
analysis pass per program) and the LDSC callbacks (plus a few directly-called helpers)
were decompiled by address with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
Decompiled bodies are kept under `zerg-work/loader-body-w3/decomp/<loader>/`. LDSC slot
positions are those recorded in the report (F374: aof/amiga/geos; F375: intelomf/javaldr/
lx/mas/n64rom; F377: archldr_zip; F378: expload/hpsom/sbn). Every slot value was
independently re-read from the DLL export table (`zerg-work/loader-body-w3/dump_ldsc.py`)
and all agree with the report. Role assignments below are read from the bodies, not from
the slot number.

Common pattern: **[1] = accept** (reads a header prefix, checks magic/heuristics, fills
the format-name and processor-name output buffers) and **[2] = load** (sets the processor
type, parses the full header, creates segments/entries), as established in F380/F398.
Confirmed for all twelve here except archldr_zip, whose table only has [1] and [5]
([5] = archive-member extraction). Additional slots found in the bodies: expload [3] =
save, sbn [3] = save, amiga [4] = rebase/move hook. sbn's [1] is a jmp thunk that Ghidra
did not turn into a function (see below - this corrects the "data slot" wording of F378).

---

## aof.dll - LDSC 0x140006000, [1] FUN_140001000 accept, [2] FUN_1400010b0 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 0xc bytes; dword @0 must be **0xC3CBC6C5**
  or **0xC5C6CBC3** (the AOF chunk-file magic in the two byte orders) and dword @8 must be
  <= dword @4. On match: format **"ARM Object File"** (0xf), processor **"arm"**
  (0x140004338), returns 1; else 0.
- **LOAD FUN_1400010b0 @ 0x1400010b0**: `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`,
  `set_processor_type("arm",1)`; re-reads the 12-byte header {magic, u32 chunkCount,
  u32 field2}. If magic == 0xC5C6CBC3 the file is big-endian: `setinf_flag(3,0x20,1)` and
  all header fields are byte-swapped. The chunk table is chunkCount entries of **0x10
  bytes**: `char name[8]`, u32 fileOffset @+8, u32 size @+0xc.
  - Five chunks are mandatory: **OBJ_HEAD, OBJ_AREA, OBJ_IDFN, OBJ_SYMT, OBJ_STRT**;
    anything missing -> fatal **"One of required chunks is missing"**.
  - **OBJ_AREA** is walked as 0x14-byte area records {u64 attributes, u32 flags @+4,
    u32 size @+8, u32 nRelocs @+0xc, u32 @+0x10}; area bytes are read sequentially from
    the chunk and each area is followed by nRelocs * 8 bytes of relocation records.
    Attribute bits seen: 0x10000000000000 Thumb code area, 0x8000000000000 No Software
    Stack Check, 0x4000000000000 Extended FP instructions, 0x200000000000 and
    0x10000000000 also consumed. Flags @+4: low 5 bits are an alignment shift
    (`(u16 & 0x1f) << 10`), bits 0xe/0x11/0x15/0x16/10/0x14 map to segment permission
    bits, `& 0xc00` forces seg attribute byte +0x29 = 6. Each area becomes a segment
    (CODE/DATA/BSS by attribute, "$litpool_e$" literal pool segment), and its flags are
    stored in netnode **"$ arm segflags"**.
  - Relocation record (8 bytes): {u32 targetAddress, u32 info}. info bit 0x1b selects
    symbol reference (index into OBJ_SYMT) vs area reference; bits 0x1a/0x1c adjust the
    addend; `info & 0x3000000` is the width: 0 = 8-bit, 0x1000000 = 16-bit,
    0x2000000 = 32-bit, 0x3000000 = ARM branch (opcode top nibble 0xa/0xb is patched
    PC-relative, otherwise a helper reports **"This relocation type is not implemented
    yet"**). Applied with `set_fixup` (types 0xd/1/4).
  - **OBJ_STRT** supplies the entry: `setinf(0xe/0xf/0x10)`. Translator name from
    OBJ_IDFN is printed as **"Translator  : %s"**.
- **Traps**: fatal **"Corrupted file"** on every bounds violation, **"One of required
  chunks is missing"**, **"Cannot allocate area at %a"**, **"Bad reference to area %zu at
  file offset %I64x"**, **"Bad relocation record at file offset %I64x"**, **"Can't find
  area for relocation target %a at %I64x"**, and the generic **"%s is incorrect,
  maximum possible value is %u%s"** with "Number of chunks". qcalloc failure -> `swi(3)`.

## amiga.dll - LDSC 0x140006000, [1] FUN_1400024c0 accept, [2] FUN_140001000 load, [4] FUN_140002580 rebase hook

- **ACCEPT FUN_1400024c0 @ 0x1400024c0**: seeks 0, reads 4 bytes, byte-swaps to big-endian
  and requires **0x3F3** (HUNK_HEADER). On match: format **"Amiga hunk file"** (0xf),
  processor **"68040"** (5), returns 1.
- **LOAD FUN_140001000 @ 0x140001000**: `set_processor_type("68040",1)`. Two passes over
  the big-endian hunk stream `{u32 type, payload}`.
  - Hunk types handled (switch value = type - 999 for 0x3e7..0x3ff): **0x3e7 UNIT**
    ("Unit: %s"), **0x3e8 NAME** ("Title: %s"), **0x3e9 CODE**, **0x3ea DATA**,
    **0x3eb BSS**, **0x3ec RELOC32**, **0x3ed RELOC16**, **0x3ee RELOC8**, **0x3ef EXT**,
    **0x3f0 SYMBOL**, **0x3f1 DEBUG**, **0x3f2 END**, **0x3f3 HUNK_HEADER**,
    **0x3fc RELOC32SHORT**, **0x3fd**, **0x3fe ABSRELOC16**, **0x3ff**, and
    **0x4e9 PPC_CODE** (switches the processor to **"ppc"**, 0x140004308;
    "PPC_CODE" segment class).
  - Pass 1 creates segments for CODE/DATA/BSS/PPC hunks: `find_free_chunk` (align 0xf),
    `set_selector`, `add_segm_ex` (classes CODE/DATA/BSS). The first CODE hunk is
    stored in `setinf(0xe/0xf)`. Hunk start addresses are kept in side arrays.
  - Pass 2 applies relocations. Each relocation hunk is a list
    `{u32 targetHunk, u32 count, count * u32 offsets}` terminated by 0; the target
    segment base is added to each location and `set_fixup` records it. Width comes from
    the hunk type: 32-bit for 0x3ec/0x3f7/0x3fc/0x3fd/0x3ff, 16-bit for
    0x3ed/0x3f8/0x3fe, 8-bit for 0x3ee/0x3f9. EXT records are decoded as
    **EXT_DEF / EXT_ABS / EXT_RES / EXT_REF32 / EXT_COMMON / EXT_REF16 / EXT_REF8**
    (plus "EXT_??? (%02x)") and SYMBOL records become names via `set_name`.
- **[4] FUN_140002580 @ 0x140002580 (rebase/move hook)**: only acts when param_1 == -1.
  It walks every fixup (`get_first_fixup_ea`/`get_next_fixup_ea`), re-applies it with
  the delta param_2 (`put_word`/`put_dword`/`put_byte` for fixup types 1/4/0xd) and adds
  param_2 to the image base (`setinf(0xc, getinf(0xc)+param_2)`); always returns 1.
- **Traps**: **"Segment address overlow: %a..%a"** (sic), **"Too big segment %a..%a"**,
  **"Truncated file"**, **"Unknown hunk type %04X - Aborting!"**, **"Number of
  relocations ... is incorrect, maximum possible value is %u"**, **"There %s %u extra
  byte%s at end of file."**, **"This file contains some untested records"**.

## geos.dll - LDSC 0x140008000, [1] FUN_140001000 accept, [2] FUN_140001150 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 0x100 bytes. Magic dword @0 is
  **0x53CF45C7** (GEOS 1: also requires u16 @+4 == 0 and validates a 0x58-byte extended
  header at file offset **200**) or **0x53C145C7** (GEOS 2: requires u16 @+0x28 == 1 and
  uses the header at 0x100). The 0x58 header's u16 at +0x1c selects the name suffix:
  1 **"Application"**, 2 **"Library"**, 3 **"Driver"**, else "Unknown type".
  Format **"GEOS%d %s"** (GEOS1/GEOS2), processor **"metapc"**, returns 1.
- **LOAD FUN_140001150 @ 0x140001150**: `setinf_flag(3,2,0)`,
  `set_processor_type("metapc",1)`; re-reads the 0x100 header and picks header offset
  200 (GEOS 1) or 0x100 (GEOS 2). Calls **FUN_140002b80(li, hdrOff, extraOff)**, the real
  materializer:
  - reads the 0x58 main header (program name 8 chars @+0x10; **export count u16
    @+0x2e**, **library count u16 @+0x30**, **segment count u16 @+0x32**), then the
    0xe-byte library records -> netnodes **"$lib %.8s"**; the 4-byte export entries;
    the 0xe-byte segment records {u16 attrs @0, u16 size @2, u32 fileOffset-derived
    fields}. Each segment gets `find_free_chunk` + `file2base` +
    `add_segm_ex`, class **CODE** when attribute 0x200 else **DATA**; attribute names
    printed include ZEROINIT, LOCK, NO_ERR, UI, RONLY, OBJ_RES, CODE, CONFORMING, FIXED,
    SHARABLE, DISCARDABLE, SWAPABLE, LMEM, DEBUG, DISCARDED, SWAPPED.
  - then FUN_140002810, FUN_140001af0, FUN_140001320 (relocations, skipped when env
    **IDA_NORELOC** is set), FUN_1400018f0 (exports) and FUN_140002150.
  - Back in the callback: GEOS 1 -> FUN_140003830, GEOS 2 -> FUN_140003a30; then
    `setinf(0x3a, getinf(0x3a)|6)` and `add_til(ClassStruct TIL @0x140005928)`.
- **Traps**: max-value warnings for **"The library count"**, **"Number of exports"**,
  **"Number of segments"** (`... is incorrect, maximum possible value is ...`);
  allocation failures reported via FUN_140003800 ("libnode", "geos_segments");
  **`interr(0x208)`** when the attribute string overflows its 0x400 buffer (only
  continues under a debugger). Relocation helpers carry "Unknown fixup type %02X",
  "Unknown relocation type %02X", "Illegal library number in relocations", "Strange
  library relocation at %d:%04X", "Program offset relocation encountered".

## intelomf.dll - LDSC 0x140006000, [1] FUN_140001000 accept, [2] FUN_1400010d0 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 1 byte, must be **0x80** (OMF record
  lead byte), then a 0xa3-byte record whose u32 length field must be smaller than the
  file size. On match: format **"Intel OMF386"** (0xc), processor **"metapc"**, returns 1.
- **LOAD FUN_1400010d0 @ 0x1400010d0**: `set_processor_type("metapc",1)`,
  `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`; skips the 0x80 byte, re-reads the 0xa3-byte
  record into global **DAT_1400060c0**, then a 0x40-byte module record. Dwords of that
  record are used as seek/count pairs:
  - pubdefs: seek **local_260+1**, **local_25c** entries; each is a 9-byte record
    {u16 seg, u16 offset, ...} + length-prefixed name -> `add_entry(segBase+offset)`.
  - extdefs: FUN_140001c90(handle, **local_258+1**, **local_254**).
  - fixups: FUN_1400021a0(handle, **local_250+1**, **local_24c**).
  - segments are created earlier by FUN_140001ee0(li, **local_278+1**, **local_274**).
  - `set_default_dataseg` when DAT_140006030 != -1; prints **"Module: %*.*s"**.
- **Traps**: fatal **"Corrupted pubdefs"** when a pubdef record is shorter than 9 bytes;
  helper strings: "Corrupted segmentation info", "Corrupted extdefs", "Corrupted text
  data", "Corrupted fixups", "Corrupted iterated data", "Unknown relocation type %02X",
  "Unknown relocation target %04X", "Untested relocation type", "Fixup count",
  "read_fixup", "txtfix.blk_type == %d!".

## javaldr.dll - LDSC 0x140004000, [1] FUN_140001000 accept, [2] FUN_140001100 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 4 bytes; must be **0xCAFEBABE** (class
  file magic). Then reads minor u16 and major u16 (classic layout @+4 and @+6). Major
  version must be in **0x2d..0x37** (JDK 1.1..1.11); the printed number is
  `major - 0x2c` (0x2d -> 1) and major **0x2f** adds the suffix **"/CLDC"**. Format
  **"JavaVM Class File (JDK 1.%u%s)"**, processor **"java"** (0x1400031e0), returns
  **0x11**.
- **LOAD FUN_140001100 @ 0x140001100**: `set_processor_type("java",1)`; calls
  FUN_1400011e0(3000, li, (flags >> 0xc) & 1, loadInfo) which is just
  **`invoke_callbacks(0, 3000, args)`** - the loader delegates all real work to the
  registered plugin callbacks. If that returns nonzero: **`interr(0x4e4f)`** + `swi(3)`
  when no debugger is attached, plain `swi(3)` under a debugger.
- **Traps**: only interr(0x4e4f)/swi(3) above.

## lx.dll - LDSC 0x14000a008, [1] FUN_140001750 accept, [2] FUN_140001000 load

- **ACCEPT FUN_140001750 @ 0x140001750**: the locator FUN_1400031b0 returns the header
  offset; signature word **0x584C ("LX")** -> format **"Linear eXecutable (LX)"**,
  **0x454C ("LE")** -> **"Linear Executable (LE)"**, processor "metapc", returns
  **0x8007** / **0x8008**.
- **Locator FUN_1400031b0 @ 0x1400031b0**: reads 0x1c bytes at successive offsets;
  accepts a direct LX/LE signature; for **MZ/ZM (0x5a4d/0x4d5a)** requires a sane
  header (field @+0x3c... it only follows e_lfanew at +0x3c when a u16 @+2 >= 0x40),
  reads the signature at e_lfanew; otherwise follows the **"BW" (0x5742)** chain: next
  offset is the dword after the BW header, and it must increase. Returns -1 on failure.
- **LOAD FUN_140001000 @ 0x140001000**: `set_processor_type("metapc",1)`,
  `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`; header offset from the locator, then reads
  **0xc4 bytes** of LX/LE header. Fields used: signature @0 (0x584c/0x454c), byte-order
  bytes (must both be 0 - else fatal **"IDA supports Intel byte ordering only"**),
  format level dword (must be 0 - fatal **"Unknown LX format level %u"**), version,
  module flags (mask 0x38000), **object count @local_d4**, **object table offset
  @local_d8**, data-pages offset local_98 vs object-iterated-pages offset local_cc
  (warning when both nonzero and different), **resource table offset/count
  local_c8/local_c4**, **fixup page table local_c0**, **fixup record table local_bc**,
  import-module name table local_90/0x8c, fixup section local_ac/0xb0/local_104,
  **entry object/offset local_100/local_fc**, **stack object/size local_f8/local_f4**,
  data segment local_84.
  - Objects: 0x18-byte entries {u32 virtualSize @0, u32 base @4, u32 flags @8,
    u32 pageMapIndex @0xc, u32 pageMapEntries @0x10, u32 reserved @0x14}; flags bit 3
    (with a manual-load override) and bit 8 skip/honor the object; FUN_140004190
    creates the segment and loads the pages.
  - Resources: 0x10-byte entries {u16 type, u16 id, u16 object, u16 pad, u32 offset,
    u32 size}; a comment is emitted per resource ("Resource ID/Type/Location").
  - Fixups: FUN_1400033b0 (page table), FUN_140003900, FUN_140001b10, FUN_1400023c0,
    then per fixup page FUN_140001ec0.
  - Entry: `setinf(0xe)` object selector, `setinf(0xf)` offset, `setinf(0x10)`,
    `split_sreg_range` with the CS selector stored at PH+0x54. Stack: `setinf(0xd) =
    sel2para(stackSel)`, `setinf(0x11)` stack size, segment class **"STACK"** and
    seg+0x29 = 5. If the LE module flags match protected-mode patterns, `setinf(0x17,
    0xc0000000)` + FUN_140005450(0xbc0).
- **Traps**: the fatals above, plus **"%s is incorrect, maximum possible value is
  %u%s"** with "Number of objects"; helper messages "Object %u has zero length, object
  length is set to 1", "Object %u has virtual address %Xh which is already occupied,
  relocating it to %Xh", "Bad segment base value", "Wrong page size %u", "IDA does not
  know what to do with pages type %Xh", "Cannot unpack page type ITERATE 2, the input
  file is bad", "Bad import entry", "Too many imported by ordinal objects", "Corrupted
  fixup records", "Can't apply 16-bit offset fixup at 0x%a, target offset 0x%a,
  truncating to 16-bit...", "Unknown relocation source type %Xh at 0x%a", "Bad fixup
  target (source %a, target %a, fixup fileoff %Xh)", "Fixup target is illegal!".

## mas.dll - LDSC 0x140005000, [1] FUN_140001000 accept, [2] FUN_140001060 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 2 bytes; must be **0x1489**. On match:
  format **"Macro Assembler by Alfred Arnold"** (0x20), returns 1. No processor is set
  here.
- **LOAD FUN_140001060 @ 0x140001060**: seeks past the 2-byte magic and loops over
  records `{u8 type, payload}` through FUN_1400013a0 until it reports the end:
  - type **0**: creator string = the rest of the file (max 0x400) -> DAT_1400050d0.
  - type **0x80**: entry point, u32 -> DAT_1400054d0, and `setinf(0xf/0xe)` via segment
    lookup.
  - type **0x81**: processor record, 9 bytes {u8 processorId, u8 granularity (must be
    1), u8 segType, ...}. processorId is looked up in a **0x19-entry table of 0x10-byte
    records at 0x140003220**; only one processor record is allowed and it calls
    `set_processor_type`. Segment type byte maps to UNDEFINED/CODE/DATA/IDATA/XDATA/
    YDATA/BDATA/IO/REG/ROMDATA.
  - types **1..0x7e**: generic segment records, 8-byte header -> FUN_140001250
    (attributes, u16 size @+6, data follow).
  - After the loop, `get_ph()+4` must not be -1 (processor known), then prints
    **"Creator program   : %s"** and **"Entry point       : %s"**.
- **Traps**: **"mas loader critical error: %s"**, **"only one processor record is
  allowed"**, **"Failed to determine the target processor, please specify it
  manually"**, **"unable to read header (%zu bytes)"**, **"unsupported granularity
  (%d)"**, **"processor type '0x%X' is currently unsupported"**, **"invalid segment
  '0x%X'"**, **"creator length is too large (%u >= %zu"**, **"unable to read creator
  string (i read %td)"**, **"unable to read entry_point"**, **"invalid record type
  '0x%X'"**, **"unable to read the record type"**.

## n64rom.dll - LDSC 0x140005000, [1] FUN_140001440 accept, [2] FUN_140001000 load

- **ACCEPT FUN_140001440 @ 0x140001440**: reads 0x1000 bytes; the first two bytes must
  be **0x80 0x37** (big-endian .z64) or **0x37 0x80** (16-bit swapped .v64). On match:
  format **"Nintendo ROM image"** (0x12), processor **"mipsr"** (5), returns 1.
- **LOAD FUN_140001000 @ 0x140001000**: `set_processor_type("mipsr",1)`,
  `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`; reads 0x1000 header bytes; v64 flag
  DAT_1400050e0 = first byte == '7'; FUN_140001600 normalizes the buffer in place when
  that flag is set (16-bit byte swap, pshufb mask at 0x140003590 =
  `01 00 03 02 05 04 07 06 ...`). Then header dwords at +4/+8/+0xc/+0x10/+0x14/+0x18/
  +0x1c and u16 at +0x3e are byte-reversed to big-endian numbers. Header fields (from
  the dump helper FUN_1400016b0): +0x20 image name (20 chars), +0x3b manufacturer
  (0x4e = Nintendo), +0xc release id, +0x3c cartridge id u16, +0x3e country
  (D/E/J/P/U), +2 compressed (0x13 yes / 0x12 no, warns **"IDA was never tested with
  compressed ROM images"**), +0x10 CRC1, +0x14 CRC2, +4 clock rate (0xf expected),
  +3 must be 0x40, unknown fields +0x18/+0x1c/+0x34..0x3a/+0x3f.
  - Boot code: if the ROM is larger than 0x1000 and manual load is not requested
    (`flags & 0x2008`), warns **"The boot code is not loaded into the database, use
    manual load to load it"**; otherwise maps it at **0xa4000040..0xa4001000** and
    creates segment **"BOOT"** (selector 1).
  - Main image: 0x10000-byte buffer, read/swap/`mem2base` in chunks starting at the
    entry dword (+8). Trailing zeros trimmed, size rounded to 4, `disable_flags`.
    Segments: **CODE** at the entry (selector 2), **SPDATA** at **0x4000000**
    (selector 3), **SPCODE** at **0x4001000** (selector 4). The SP area is filled with
    zero/nop instructions up to 0x4001fff and terminated with **0x3e00008** (jr ra).
    `setinf(0xe,2)`, `setinf(0xf, entry)`.
  - Then the header dump; if the processor id is 0xc (mips) it applies **n64.cfg**
    (FUN_140001960(3000,"n64.cfg")), otherwise **`interr(0x27fe)`** + swi(3) (or swi(3)
    under a debugger).
- **Traps**: the interr above, **"n64 loader"** fatal when the 0x10000 buffer
  allocation fails, and the boot-code warning.

## expload.dll - LDSC 0x140005000, [1] FUN_140001000 accept, [2] FUN_140001110 load, [3] FUN_140001650 save

- **Header locator FUN_140001970 @ 0x140001970** (shared by accept and load): reads the
  first word; **MZ/ZM (0x5a4d/0x4d5a)** -> computes the end of the DOS image from
  e_cblp/e_cp (`pages*0x200 + bytes`, minus one page when bytes != 0) and reads the
  signature there; otherwise the signature is at offset 0. Only **"P2" (0x3250)** and
  **"P3" (0x3350)** are accepted; returns the signature offset or -1.
- **ACCEPT FUN_140001000 @ 0x140001000**: after the locator, reads the 0x7c-byte EXP
  header; flags byte @+2 bit 0 means flat model. Non-flat files are rejected (only a
  debug-mode message **"Phar Lap run386-extender non flat model files not implemented
  yet"**). Flat files: seek to the RTP header (offset field + base), read 0x16 bytes,
  require signature **0x5844 ("DX")**. On match: format **"Phar Lap run386-extender
  flat model file"** (0x28), processor **"80486p"**, returns **0x11**.
- **LOAD FUN_140001110 @ 0x140001110**: `set_processor_type("80486p",1)`; locates and
  reads the 0x7c EXP header: {u16 signature @0, u16 flags @2 (bit0 LVL_FLAT, bit1
  LVL_MULTI), u16 headerSize @4, u32 fileSize @6, u32 expOffset, u32 imageOffset
  local_162, u32 imageSize local_15e, u32 loadAddress local_12a, u32 stackSize
  local_126, u16 SS local_122, u32 EIP local_120, u16 CS local_11c, u16 flags2
  local_116 (bit0 EXP_PACKED, bit1 EXP_XSUM), u32 memory local_114}. The 0x7c header
  and the 0x16-byte RTP header are stored in netnodes **"$ EXP header info"** and
  **"$ EXP RTP info"**. `setinf(0xc, loadAddress)`; flat -> 32-bit
  (`setinf_flag(3,4,0)`), non-flat -> `setinf_flag(3,2,0)`. Image copy: unpacked ->
  one `file2base(imageOffset, loadAddress, loadAddress+imageSize)`; packed ->
  2-byte page loop (page < 0x8000 copies raw, else FUN_140001ad0 expands iterate
  pages). Then `.text` segment via `add_segm_ex`, `set_segm_addressing(seg,1)`,
  default dataseg from the segment selector, `setinf(0xf, EIP)`, `setinf(0x11, stack
  size)`, `setinf(0x10, EIP)`, `setinf(0xe, CS selector)`, then prints the header
  fields ("Signature word", "Level", "Header size", "File size", "Image offset/size",
  "Initial ESP/SS/EIP/CS", "Flags EXP_XSUM/EXP_PACKED", "Memory for the load").
- **SAVE [3] FUN_140001650 @ 0x140001650**: reads the two netnodes back, rebuilds a
  **0x200-byte** EXP header (header fields plus the RTP data at +0x180), `qfwrite`s it
  to the output file and `base2file(0x200, getinf(0x13), getinf(0x14))`; returns
  true only when 0x200 bytes were written.
- **Traps**: **"Wrong image size %u"**, **"Corrupted file"** (segment creation
  failed), **`interr(0xadd)`** for an impossible level-bit combination, and the
  non-flat message above.

## hpsom.dll - LDSC 0x140006000, [1] FUN_140001000 accept, [2] FUN_1400011b0 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 0x80 bytes and XOR-folds the 32 dwords
  into 8 lanes; it accepts only when `(lane5^lane1^lane7^lane3) ==
  (lane6^lane2^lane8^lane4)`, i.e. the XOR of all header dwords is 0 (a checksum, there
  is no magic compare). The header is then byte-swapped and the file type u16 @+2
  selects the description: **0x104 Executable Library, 0x106 Relocatable, 0x107
  Non-sharable executable, 0x108 Sharable executable, 0x10b Sharable demand-loadable
  executable, 0x10d Dynamic Load Library, 0x10e Shared Library, 0x619 Relocatable
  Library**. Format **"HP-UX SOM (%s)"**, processor **"hppa"** (0x140004448),
  returns 1.
- **LOAD FUN_1400011b0 @ 0x1400011b0**: `set_processor_type("hppa",1)`; reads and
  swaps the 0x80 header; `setinf(0xc,0)`; file size -> DAT_1400060d8.
  - Aux header: {offset, size} from the header; entries `{u16 type, u16, u32 len}`
    walked while they fit; type **4** is the entry-point record: 0x30 more bytes,
    `setinf(0xe,0)` and `setinf(0xf, entryOffset)`; also records code start
    DAT_1400060d0. Traps **"Wrong header::aux_header_size"** (aux size beyond EOF) and
    **"Wrong aux_header size %zu"** (entry length > 0xff7).
  - Spaces FUN_140001e00, subspaces FUN_140001fc0, symbols FUN_140002350.
  - DL header at DAT_140006034: 0x70 bytes; magic **0x054EF630** or **0x058C7910**
    (else **"Unknown DL header version, skipping..."**), string table size/offset
    (loaded into "dl_strings", fatal on allocation failure), relocation section
    triggers **"The input file contains relocation information..."** once, then
    imports/exports via FUN_140001af0/FUN_1400018e0.
  - Finally probes the hppa startup stub with `decode_insn` (opcode/flag checks) and,
    when found, stores the GOT pointer in netnode **"$ got"**; `add_til(SOM TIL
    @0x1400045ac)`.
- **Traps**: the aux-header fatals, **"String table size ... is incorrect, maximum
  possible value is ..."**, **"dl_strings"** fatal, **"Unknown DL header version,
  skipping..."**.

## sbn.dll - LDSC 0x140005000, [0] flags 1, [1] jmp thunk -> accept, [2] FUN_140001010 load, [3] FUN_140001040 save

- **[1] 0x140001000 - correction to F378**: this is not a data slot. The bytes are
  `E9 5B 00 00 00` - a 5-byte **jmp thunk to 0x140001060**, the accept function
  (Ghidra had not disassembled it because it sits in the 0xCC padding between
  functions, hence DAT_140001000 in the first pass).
- **ACCEPT FUN_140001060 @ 0x140001060**: reads a **0x31-byte file header**; the 16-bit
  sum of bytes 0..0x2e must equal the u16 stored at **0x2f**. Then walks the record
  chain `{u16, u32 addr, u16 size}` (skipping size+2 payload bytes) until size == 0;
  at least one record must have been seen. On match: format **"Structured Binary
  Format, Softing GmbH"** (0x26), processor **"C166"** (0x140003240), returns 1.
- **LOAD [2] FUN_140001010 @ 0x140001010**: `set_processor_type("C166",1)` then
  FUN_140001260(li, &DAT_140003210, ...) - DAT_140003210 is the loader options block
  {u32 0, u32 0, "Structured Binary Format"}. The load body:
  - re-reads the 0x31 header; record loop `{u16, u32 base, u16 size, data[size],
    u16 checksum}`: size must be **<= 0x8000**, base **<= 0xffffff**, and the 16-bit
    sum of the header words + data must equal the trailing checksum (mismatch only
    warns **"Block checksum error, file is probably corrupted"**).
  - `mem2base(data, base)`; a CODE segment covering each contiguous address range is
    created lazily with `add_segm_ex` (class string at 0x1400032fc, default options
    block 0x140003210).
- **SAVE [3] FUN_140001040 @ 0x140001040 -> FUN_140001690**: writes the 0x31-byte
  header template DAT_140003308, then for every segment emits records
  `{u16 0, u32 addr, u16 size, data (<= 0x10000), u16 sum}` for each run of loaded
  bytes, and finally the 10-byte trailer DAT_140003340. Returns 1.
- **Traps**: **"Error reading file header\n"**, **"SBN: bad section size %zu at %a\n"**
  and **"SBN: bad section start address %a\n"**, each followed by the fatal
  **"Bad file format"**; the checksum mismatch is a warning only.

## archldr_zip.dll - LDSC 0x140008000, [1] FUN_140001940 accept, [5] FUN_1400019f0 extract archive member

- **Archive type table @0x140005688** (4 entries of 0x28 bytes: name pointer, file-type
  dword @+8, lister function @+0x20): **ZIP -> type 0xe, lister 0x1400013d0**;
  **OMF -> 0xf, lister 0x140001000**; **AR -> 0x10, lister 0x140001060**;
  **AIX AR -> 0x18**.
- **ACCEPT FUN_140001940 @ 0x140001940**: `get_basic_file_type(li)`; scans the table
  for a matching type; on match copies the table name into the format buffer and
  returns **type | 0x2000**; otherwise 0.
- **[5] FUN_1400019f0 @ 0x1400019f0 (extract archive member)**: matches the requested
  format name against the table; prints **"HIDECANCEL\nBuilding list of the
  modules"** and calls the per-type lister (`entry+0x20`) with callback FUN_1400022c0;
  builds a `strarray` of module names; then FUN_140002d90 decides whether the member is
  read in place (local_90 == 0 -> FUN_1400027d0) or must be inflated: a temp file name
  from `qtmpnam`, `fopenWB`, and **`zip_extract_archive_entry`**; on success the member
  name and its data are returned to the caller. Errors are copied into the caller's
  buffer, e.g. **"Wrong file format name"** and **"%s: %s"**.
- **Traps** (helper strings): the zlib/zip error texts ("error in zipfile", "zip stream
  error", "zip data error", "insufficient memory", "zip buffer error", "zip version
  error", "end of zip list file", "zip parameter error", "unzip internal error",
  "unzip crc error", "read error", "write error"), **"File is packed using unknown
  method."**, **"cannot open library"**, **"cannot open archive"**, **"archive read
  error"**, **"not enough memory"**, **"Checksum error at file position %08I64X,
  continue?"**, **"Too short OMF record"**, **"Archive: %s Type: %s"**, **"The
  requested archive member '%s' could not be found"**; the AIX AR path uses the
  **"<aiaff>"** / **"<bigaf>"** member names.

---

## Cross-loader notes

- Accept return values are loader-specific nonzero codes: aof 1, amiga 1, geos 1,
  intelomf 1, javaldr 0x11, lx 0x8007/0x8008, mas 1, n64rom 1, expload 0x11, hpsom 1,
  sbn 1, archldr_zip type|0x2000.
- Explicit magics vs heuristics: aof (chunk magic), amiga (0x3f3), geos (0x53CF45C7/
  0x53C145C7), javaldr (0xCAFEBABE), mas (0x1489), n64rom (0x8037/0x3780),
  intelomf (0x80 lead byte), expload ("P2"/"P3" then "DX"), lx (MZ/BM walk to LX/LE),
  sbn (checksum only), hpsom (XOR checksum + type range only), archldr_zip (file-type
  sniffing). Three of the twelve (sbn, hpsom, archldr_zip) have no fixed magic word.
- Slots past the documented table can contain unrelated nonzero data ([6]/[7] in
  intelomf, lx, n64rom), so only the report-documented slots should be treated as
  callbacks.
- The load callback always re-reads the header; accept and load do not share state
  except through global option blocks (sbn's DAT_140003210).
