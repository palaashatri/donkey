# Loader callback bodies - wave 4 (aof, amiga, intelomf, javaldr, lx, n64rom, expload, sbn, archldr_zip)

Worker: loader-body-w4. Inputs: the nine DLLs under
`C:\Program Files\IDA Professional 9.3\loaders\`. Method: all nine were imported
with `-noanalysis` into a private Ghidra 12.2 project
`zerg-work/loader-body-w4/loader-body-w4.gpr` (8 GB heap), analyzed per program, and
the LDSC callbacks were decompiled by address with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Decompiled bodies are kept in
`zerg-work/loader-body-w4/decomp/<loader>/`. The LDSC tables were independently
re-read from each PE export table with a local Python parser; every slot below
matches the descriptor entries already recorded in the report (F374 aof/amiga,
F375 intelomf/javaldr/lx/n64rom, F377 archldr_zip, F378 expload/sbn).

Convention (read from the bodies, not the slot numbers): **[1] = accept**,
**[2] = load**. expload and sbn also carry **[3] = save**; amiga carries
**[4] = rebase/move hook**; archldr_zip has only accept plus **[5] = archive-member
extraction**. Addresses are virtual addresses (image base 0x140000000).

---

## aof.dll - LDSC 0x140006000, [1] 0x140001000 accept, [2] 0x1400010b0 load

- **ACCEPT 0x140001000**: `qlread` 0xc bytes. dword @0 must be **0xC3CBC6C5** or
  **0xC5C6CBC3** (AOF chunk magic, the two byte orders - decompiled as -0x3c34393b /
  -0x3a39343d) and dword @8 must be <= dword @4. On match it writes format
  **"ARM Object File"** (len 0xf) and processor **"arm"** (DAT_140004338, len 3),
  returns 1; otherwise 0.
- **LOAD 0x1400010b0, first steps**: `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`,
  `set_processor_type("arm",1)`, then `lread` the same 0xc-byte header. If the magic is
  0xC5C6CBC3 the file is big-endian: `setinf_flag(3,0x20,1)` and the header fields are
  byte-swapped. chunkCount = u32 @4; `qcalloc(chunkCount, 0x10)` and `lread` the chunk
  table of {char name[8], u32 fileOffset @+8, u32 size @+0xc}. It scans the table for
  **OBJ_HEAD, OBJ_AREA, OBJ_IDFN, OBJ_SYMT, OBJ_STRT**; then walks OBJ_AREA (0x14-byte
  area records, segments + netnode "$ arm segflags") and applies OBJ_SYMT relocations
  with `set_fixup`; OBJ_STRT supplies `setinf(0xe/0xf/0x10)`.
- **Traps**: fatal **"Corrupted file"** (0x1400027a0 from LAB_1400024f4),
  **"One of required chunks is missing"**, the max-value message with
  **"Number of chunks"**, and **"Cannot allocate area at %a"**; a `qcalloc` failure
  goes to FUN_140002800 + `swi(3)`.

## amiga.dll - LDSC 0x140006000, [1] 0x1400024c0 accept, [2] 0x140001000 load, [4] 0x140002580 rebase

- **ACCEPT 0x1400024c0**: `qlseek(0)`, `qlread` 4 bytes, byte-swap to big-endian and
  require **0x3F3** (HUNK_HEADER). On match: format **"Amiga hunk file"** (0xf),
  processor **"68040"** (5), returns 1. No trap path - it returns 0.
- **LOAD 0x140001000, first steps**: `set_processor_type("68040",1)`, size and seek,
  read the 4-byte hunk type and loop over the big-endian hunk stream
  `{u32 type, payload}`. Pass 1 creates segments (find_free_chunk/set_selector/
  add_segm_ex), pass 2 applies relocations with `set_fixup`.
- **[4] REBASE 0x140002580**: only acts when param_1 == -1. Walks every fixup
  (`get_first_fixup_ea`/`get_next_fixup_ea`), re-applies it with the delta param_2
  (`put_word`/`put_dword`/`put_byte` for fixup types 1/4/0xd), then
  `setinf(0xc, getinf(0xc)+param_2)`; always returns 1.
- **Traps** (load): **"Segment address overlow: %a..%a"** (sic), **"Too big segment
  %a..%a"**, **"Truncated file"**, **"Unknown hunk type %04X - Aborting!"**, the
  max-value message with **"Number of relocations"**, **"There %s %u extra byte%s at
  end of file."**, **"This file contains some untested records"**.

## intelomf.dll - LDSC 0x140006000, [1] 0x140001000 accept, [2] 0x1400010d0 load

- **ACCEPT 0x140001000**: seek 0, `qlread` 1 byte - it must be **0xB0** (decompiled
  `local_e8[0] == -0x50`; the raw compare at 0x140001000 is `80 7c 24 20 b0`, i.e.
  `cmp byte ptr [rsp+0x20], 0B0h`, NOT the generic OMF THEADR 0x80). Then `qlread` a
  0xa3-byte record; its first dword (record length field) must be < file size. On
  match: format **"Intel OMF386"** (0xc), processor **"metapc"** (6), returns 1.
- **LOAD 0x1400010d0, first steps**: `set_processor_type("metapc",1)`,
  `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`; seek 1 (past the 0xB0 lead byte), read
  the 0xa3-byte record into global DAT_1400060c0, then a 0x40-byte module record.
  Dwords of that record are seek/count pairs: FUN_140001ee0 (segments, seek+1/count),
  a pubdef loop (9-byte records {u16 seg, u16 offset, ...} + name -> `add_entry`),
  FUN_140001c90 (extdefs), FUN_1400021a0 (fixups). `set_default_dataseg` when
  DAT_140006030 != -1; prints **"Module: %*.*s"**.
- **Traps**: fatal **"Corrupted pubdefs"** when a pubdef record is shorter than 9 bytes.

## javaldr.dll - LDSC 0x140004000, [1] 0x140001000 accept, [2] 0x140001100 load

- **ACCEPT 0x140001000**: `lreadbytes` 4 -> must be **0xCAFEBABE** (Java class magic,
  decompiled -0x35014542). Reads minor u16, then major u16; major must be
  **0x2d..0x37** (JDK 1.1..1.11). The displayed number is major-0x2c and major
  **0x2f** appends **"/CLDC"**. Format **"JavaVM Class File (JDK 1.%u%s)"**,
  processor **"java"** (DAT_1400031e0, len 4), returns **0x11**.
- **LOAD 0x140001100, first steps**: `set_processor_type("java",1)`, then
  FUN_1400011e0(3000, li, (flags>>0xc)&1, param_4) - a callback invocation (the loader
  delegates the real work to registered plugin callbacks). If that returns nonzero:
  **`interr(0x4e4f)`** followed by `swi(3)` when not under a debugger, plain `swi(3)`
  under one.
- **Traps**: interr 0x4e4f + swi(3), as above.

## lx.dll - LDSC 0x14000a008, [1] 0x140001750 accept, [2] 0x140001000 load

- **ACCEPT 0x140001750**: calls the locator FUN_1400031b0; if it found a header,
  signature short **0x584C ("LX")** -> format **"Linear eXecutable (LX)"**, returns
  **0x8007**; **0x454C ("LE")** -> **"Linear Executable (LE)"**, returns **0x8008**;
  processor **"metapc"** (6) in both cases.
- **Locator 0x1400031b0**: reads 0x1c bytes at successive offsets. Accepts a direct
  LX/LE signature; for **MZ/ZM** (0x5a4d/0x4d5a) it requires the u16 @+2 to be >= 0x40,
  follows e_lfanew @+0x3c and reads the signature there; otherwise follows the
  **"BW" (0x5742)** chain - next offset is the dword at +0x1c after the BW header and
  must strictly increase. Returns -1 on failure.
- **LOAD 0x140001000, first steps**: `set_processor_type("metapc",1)`,
  `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`; saves param_2, records file size,
  locates the header, seeks and reads **0xc4 bytes** of LX/LE header. It fatals on
  non-zero byte-order bytes and on a non-zero format level, then parses object count/
  table offset, resources, fixup tables, entry and stack fields.
- **Traps**: **"IDA supports Intel byte ordering only"**, **"Unknown LX format level
  %u"**, the max-value message with **"Number of objects"**, plus helper warnings
  (e.g. "Object Iterated Pages Offset (%08X) is not equal to Data Pages Offset (%08X)").

## n64rom.dll - LDSC 0x140005000, [1] 0x140001440 accept, [2] 0x140001000 load

- **ACCEPT 0x140001440**: seek 0, `qlread` 0x1000 bytes. The first two bytes must be
  **0x80 0x37** (big-endian .z64; decompiled -0x80, '7') or **0x37 0x80** (16-bit
  swapped .v64). On match: format **"Nintendo ROM image"** (0x12), processor
  **"mipsr"** (5), returns 1.
- **LOAD 0x140001000, first steps**: `set_processor_type("mipsr",1)`,
  `setinf_flag(3,4,0)`, `setinf_flag(3,2,1)`; seek 0, read 0x1000. DAT_1400050e0 =
  (first byte == '7') drives FUN_140001600, which normalizes the buffer in place for
  .v64; header dwords are byte-reversed to big-endian. If the compressed flag
  (header +2) is 0x13 it warns **"IDA was never tested with compressed ROM
  images"**. It then maps the boot code at 0xa4000040..0xa4001000 (or warns
  **"The boot code is not loaded into the database, use manual load to load it"**)
  and loads the main image at the entry, then checks the processor id: 0xc applies
  n64.cfg, anything else hits **`interr(0x27fe)`** + swi(3) (or swi(3) under a
  debugger).
- **Traps**: interr 0x27fe, fatal **"n64 loader"** on buffer-allocation failure, and
  the boot-code warning.

## expload.dll - LDSC 0x140005000, [1] 0x140001000 accept, [2] 0x140001110 load, [3] 0x140001650 save

- **Header locator FUN_140001970** (used by accept and load): reads the first word;
  **MZ/ZM** -> computes the end of the DOS image from e_cblp/e_cp
  (`pages*0x200 + bytes`, minus one page when bytes != 0) and reads the signature
  there; otherwise the signature is at offset 0. Only **"P2" (0x3250)** and
  **"P3" (0x3350)** are accepted; returns the signature offset or -1.
- **ACCEPT 0x140001000**: locator, then `qlread` the **0x7c-byte EXP header**; flags
  byte @+2 bit 0 must be set (flat model - non-flat files only print
  **"Phar Lap run386-extender non flat model files not implemented yet"** under
  debug bits). It seeks to the RTP header (`offset field + base`), reads 0x16 bytes
  and requires signature **0x5844 ("DX")**. On match: format **"Phar Lap
  run386-extender flat model file"** (0x28), processor **"80486p"** (6), returns
  **0x11**.
- **LOAD 0x140001110, first steps**: `set_processor_type("80486p",1)`, locator,
  `get_eah`, seek, `lread` the 0x7c EXP header; if `qlsize < imageSize` it fatals
  **"Wrong image size %u"**. Then it copies/unpacks the image, creates the .text
  segment and sets entry/stack via `setinf(0xe/0xf/0x10/0x11)`.
- **[3] SAVE 0x140001650**: rebuilds a 0x200-byte EXP header from the two header
  netnodes and writes it plus the image with `qfwrite`/`base2file`.
- **Traps**: **"Wrong image size %u"**, **"Corrupted file"**, **`interr(0xadd)`** for
  an impossible level-bit combination.

## sbn.dll - LDSC 0x140005000, [0] flags 1, [1] 0x140001000 thunk, [2] 0x140001010 load, [3] 0x140001040 save

- **[1] 0x140001000**: Ghidra resolves it to `thunk_FUN_140001060` - a jmp thunk to
  the accept body at 0x140001060, confirming the F378/F413 correction that this slot
  is code, not data.
- **ACCEPT 0x140001060**: reads the **0x31-byte header**. A 16-bit byte sum over the
  0x2f header bytes must equal the u16 stored at **+0x2f**. It then walks the record
  chain `{u16, u32 addr, u16 size}` (skipping size+2 payload bytes) until size == 0
  and requires at least one record. On match: format **"Structured Binary Format,
  Softing GmbH"** (0x26), processor string at DAT_140003240 (len 4, "C166"),
  returns 1. No traps - failures return 0.
- **LOAD 0x140001010, first steps**: `set_processor_type(&DAT_140003240,1)` then
  FUN_140001260(li, &DAT_140003210, ...) with the loader options block
  {u32 0, u32 0, "Structured Binary Format"}.
- **[3] SAVE 0x140001040**: forwards to FUN_140001690 (header template + per-segment
  records + trailer).

## archldr_zip.dll - LDSC 0x140008000, [1] 0x140001940 accept, [5] 0x1400019f0 extract member

- **ACCEPT 0x140001940**: `qlseek(0)` then `get_basic_file_type(li)`. It scans the
  4-entry archive-type table at 0x140005688 (0x28-byte records; type dword at +8)
  for a matching type, copies the table's name string into the format buffer via
  FUN_140002250 and returns **type | 0x2000**; no match returns 0.
- **[5] 0x1400019f0, first steps**: `strcmp` the requested format name against the
  table names (no match -> **"Wrong file format name"** copied to the caller buffer).
  It prints **"HIDECANCEL\nBuilding list of the modules"**, calls the per-type lister
  at table entry +0x20 with callback FUN_1400022c0, builds a `strarray` of module
  names, then FUN_140002d90 decides: read the member in place (FUN_1400027d0) or
  create a temp name with `qtmpnam`, `fopenWB`, and **`zip_extract_archive_entry`**.
  On success the member name and data are returned to the caller.

---

## Cross-loader notes

- Every accept here except archldr_zip's type-sniffing writes the format and
  processor name through the loader's own helper and returns a loader-specific
  nonzero code (aof/amiga/intelomf/n64rom/sbn 1, javaldr 0x11, expload 0x11,
  lx 0x8007/0x8008, archldr_zip type|0x2000).
- Fixed magics seen: aof 0xC3CBC6C5/0xC5C6CBC3, amiga 0x3F3, javaldr 0xCAFEBABE,
  n64rom 0x8037/0x3780, expload "P2"/"P3" then "DX" 0x5844, lx MZ/BW walk to
  LX/LE, intelomf 0xB0 lead byte. sbn uses a header checksum only; archldr_zip uses
  the basic file-type sniffer.
- Each load callback re-reads the header itself; accept and load share no state
  except global option blocks.
