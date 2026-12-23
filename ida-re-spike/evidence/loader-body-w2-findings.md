# Loader callback bodies - wave 2 (nlm, os9, pef, pilot, psx, qnx)

Worker: loader-body-w2. Method: the six DLLs were imported into a private Ghidra 12.2
project `zerg-work/loader-body-w2/loader-body-w2.gpr` (`-noanalysis` import, then an
analysis pass per program) and the LDSC callbacks were decompiled by address with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Decompiled bodies are kept under
`zerg-work/loader-body-w2/decomp/<loader>/`. LDSC slot positions are those recorded in the
report (F373 for nlm/os9/pef, F376 for pilot/psx/qnx). Role assignments below are read from
the bodies themselves, not from the slot number.

Common pattern confirmed for all six: LDSC **[1] = accept** (reads a header prefix,
checks magic/heuristics, fills the format-name and processor-name output buffers) and
LDSC **[2] = load** (sets processor type, parses the full header, creates segments/entries).
This is the same convention established for COFF/DOS/NE/NLM/OS9/PEF and corrected for ELF
in F380.

---

## nlm.dll - LDSC 0x140007000, [1] FUN_140001000 accept, [2] FUN_1400010a0 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 0x18 bytes and `memcmp`s them against the
  24-byte signature at 0x140005348 = `4e 65 74 57 61 72 65 20 4c 6f 61 64 61 62 6c 65 20
  4d 6f 64 75 6c 65 1a` = **"NetWare Loadable Module\x1a"**. On match it sets format
  "Netware Loadable Module (NLM)" (0x1d chars) and processor "metapc", returns **9**; else 0.
- **LOAD FUN_1400010a0 @ 0x1400010a0**: `set_processor_type("metapc")`, `add_til`, then
  reads the **0x82-byte NLM header** into global 0x140007038. Fields used:
  - flags byte @+0x18 (`& 0x80` = compressed module)
  - entry target @+0x6e -> `add_entry` "nlm_start"
  - @+0x72 -> "nlm_terminate", @+0x76 -> "nlm_check_unload" (both only if nonzero and
    inside the image)
  - compressed path: reads a **0x114-byte extended header** and requires @+0x10e == 1,
    @+0x10f == 0x0a, uncompressed size @+0x110 >= 0x191; decompresses through a temp
    file ("Decompressing module...") and re-enters the normal path via `make_linput`.
  Then `import_module("nlm_root",...,"netware")`, `set_default_dataseg(2)` and
  `split_sreg_range(start, 2, 4, 1)` for the startup selector.
- **Traps**: short header reads -> fatal helper FUN_1400014b0 (lines 0x2cf / 0x334);
  "Unknown compressing method", "Cannot create temporary file for decompressing",
  "disk full or cannot write temporary file"; qalloc failure -> `swi(3)`.

## os9.dll - LDSC 0x140005000, [1] FUN_140001000 accept, [2] FUN_140001210 load

- **ACCEPT FUN_140001000 @ 0x140001000**: seeks 0, reads 0xd bytes, byte-swaps.
  OS-9 module check: sync word **0x87cd** (@+0), **header parity** byte @+8 must equal
  `~XOR(bytes 0..7)`, and module type nibble (byte @+6) `& 0xf` must be **1** (program
  module). On match: format "OS9 object file for 6809" (0x18), processor **"6809"**
  (@0x140003280, 4 bytes), returns 1. Fallback: rescan the file for a **FLEX STX** record
  chain (first byte 0x02; records `02 len len data...`; 0x16 terminator + 3 bytes; 0x00
  + 1 byte) and if at least one STX record exists: format "FLEX STX file" (0xd),
  returns 1. Else 0.
- **LOAD FUN_140001210 @ 0x140001210**: dispatch on the format name string -
  "OS9 object file for 6809" -> FUN_140001570 (OS-9 module materializer); anything else
  (FLEX STX) -> FUN_1400013c0.
- **Traps**: none in the accept path; it only accepts or rejects.

## pef.dll - LDSC 0x140007000, [1] FUN_140001500 accept, [2] FUN_140001000 load

- **ACCEPT FUN_140001500 @ 0x140001500**: calls FUN_140001df0 which reads **0x28 bytes**
  and requires container tags **"Joy!"** @+0, **"peff"** @+4, header version dword @+0xc
  == **1**, and PEF magic @+8 = **"pwpc"** (returns "ppc") or **"m68k"** (returns
  "68000"). If it returns NULL the loader rejects (0). On success: format
  "PEF (Mac OS or Be OS executable)" (0x20), processor string from the helper, returns 1.
- **LOAD FUN_140001000 @ 0x140001000**: netnode `$ toc`; re-reads the 0x28 header and
  byte-swaps it. Fields: magic @+8 (selects "ppc"/"68000"; unknown magic skips the
  `set_processor_type`), header version @+0xc, version dwords +0x10/+0x14/+0x18/+0x1c,
  **sectionCount u16 @+0x20**, instSectionCount u16 @+0x22, reserved @+0x24. The section
  table follows: sectionCount entries of **0x1c** bytes with +0 nameOffset (0xffffffff =
  unnamed), +0x10 packed size / reloc-entry count, +0x14 container offset,
  +0x18 sectionKind (0/6 CODE, 1 BSS or DATA, 2 DATA, 3 CONST, 4 loader section,
  5/7/8 skipped), +0x19 shareKind (1/4/5 with descriptive comments). Section data is
  copied from the container; the loader section (kind 4) is parsed from 8-byte entries
  via FUN_140002180. For PowerPC (procnum 0xf) a compiler is also set.
- **Traps**: "Unknown section type" (FUN_140001680); malformed table sizes are bounded by
  the reads.

## pilot.dll - LDSC 0x140007000, [1] FUN_140001b40 accept, [2] FUN_140001000 load

- **ACCEPT FUN_140001b40 @ 0x140001b40**: FUN_140002860 validates a **PalmOS PDB header
  (no magic)**: reads 0x4e bytes; requires attribute byte @+0x20 `& 1`, record count u16
  @+0x4c > 0, file size >= 0x4e + count*10, and every 10-byte record entry's offset
  inside the file; returns 1 for 68K, 2 if a record type **"ARMC"/"armc"** exists (ARM).
  A state counter 0x1400070c0 chooses the branch: first call -> 68K: format
  "PalmPilot program file (68K)", processor **"68K"** (@0x140005674), returns 0x4015
  (0xc015 if the id string matches 68K/68000/68010/.../ColdFire); later call ->
  ARM: format "PalmPilot program file (ARM)", processor **"ARM"** (@0x140005670),
  returns 0x15 (0x8015 if the id string starts with "ARM"), 0 if the helper said 68K.
- **LOAD FUN_140001000 @ 0x140001000**: dispatch on the format name (68K vs ARM) to
  choose processor and `set_target_assembler` (0 or 2). Reads the 0x4e PDB header:
  name[32] @0, attributes u16 @0x20, **version u16 @0x22**, dates @0x24.., type @0x3c,
  creator @0x40, **numRecords u16 @0x4c**; then the record list: 10-byte entries
  (u32 offset, u16 id @+4, u32 uid @+6) and per-record resource types "code" (0x65646f63),
  "data" (0x61746164), "libG" (0x62694c47/0x7262696c), "ARM" (0x434d5241/0x636d7261).
  Builds segments with add_segm/add_segm_ex, entries, "A4BASE" symbol for libG, applies
  **cwpalm.sig** when 68K code begins with `00 00 00 01 48 7a 00 04 06 97 ff ff ff ff 4e 75`
  (@0x140005640), prints Version/DatabaseType/appl/creator and runs `pilot.idc`.
- **Traps**: "Invalid file structure" (FUN_140002a40) on segment size underflow;
  add_segm/add_segm_ex failures -> fatal FUN_140002a40.

## psx.dll - LDSC 0x140008000, [1] FUN_140001100 accept, [2] FUN_140001000 load

- **ACCEPT FUN_140001100 @ 0x140001100**: multi-magic detection, reads a prefix then
  seeks back to 0 for each test:
  1. 0x4c bytes with **"SCE EXE"** or **"PS-X EXE"** @0 -> "Sony Playstation PSX image"
     (0x1a), processor "mipsl".
  2. 0x10 bytes == `13 00 08 3c 3f 24 08 35 80 1f 01 3c 10 10 28 ac` (@0x140006540)
     -> "Sony Playstation PSX BIOS" (0x19).
  3. 4 bytes == **"LNK\x02"** (@0x140006538) -> "Sony Playstation PSX object file"
     (0x20), returns 0x1a.
  4. 4 bytes == **"LIB"** (@0x140006534) with 4th byte 1 or 2 -> "Sony Playstation PSX
     library file" (0x21).
  Returns 0 (or 1) otherwise; every accepted name gets processor "mipsl".
- **LOAD FUN_140001000 @ 0x140001000**: `set_processor_type("mipsl")`, then dispatch on
  the format name -> FUN_140001b20 (image), FUN_140003ec0 (object), FUN_140003d90
  (library), FUN_1400017a0 (fallback). If the processor id is 0xc (mips) it applies
  `psx.cfg` (FUN_140001e90(3000,"psx.cfg")).
- **Traps**: if the processor is not mips and no debugger is attached -> `interr(0x27fe)`;
  otherwise `swi(3)`.

## qnx.dll - LDSC 0x140005000, [1] FUN_140001000 accept, [2] FUN_1400011c0 load

- **ACCEPT FUN_140001000 @ 0x140001000**: reads 0x46 bytes; requires byte@0 == 0,
  byte@1 == 0, u16@4 == 0, **u16@0xa magic in {0x182, 0x11e}**, and header size u16@2
  with `nseg = (hdr - 0x30) >> 2` in 1..4. Walks the section records `{u16 type, u32 size}`
  from **hdr+6**: type <= 9, type 0/9 reject, type 5 = end (accept), types 5/7 must have
  size 6, and each record must fit in the file. On success: format
  **"QNX %d-executable"** (0x10 or 0x20; 32-bit when flags byte @+8 `& 2`), processor
  "metapc", returns **0x11**.
- **LOAD FUN_1400011c0 @ 0x1400011c0**: reads the same header. Flags u32 @+8:
  private level `>>2 & 3`, LONG_LIVED (1), 32BIT (2), FLAT (0x10), NOSHARE (0x20).
  Segment table at +0x30, 4-byte entries `{size:28, attr:4}` (top nibble 2 = code);
  segment i base = previous end rounded up to 0x1000 (first base from a header dword);
  startup entry -> `setinf(0xf)`; creates `cseg_%.02u`/`dseg_%.02u` segments with
  selectors. Then walks the records: type 2 copies payload to segment base + u32 offset
  (bounds-checked), type 3 applies 6-byte fixups `{u16 seg, u32 offset}` with
  `set_fixup`. Finally default dataseg + signature **"wa16qnx"/"wa32qnx"**.
- **Traps**: "Bad file header format" (nseg > 4 or address wrap), "Corrupted file"
  (out-of-range segment/fixup offsets), `interr(0x206)` / `interr(0x208)` plus `swi(3)`
  when the code-flags string build overflows (only continues under a debugger).

---

## Cross-loader notes

- The accept-return values are nonzero accept codes, not uniform: nlm 9, os9 1,
  pef 1, pilot 0x15/0x4015/0x8015/0xc015, psx 1 or 0x1a, qnx 0x11.
- All six are x86-hosted 32-bit file formats loaded by 64-bit IDA: nlm/pef/psx/qnx/pilot
  header fields are big-endian at the source (explicit byte-swaps everywhere), os9 is
  big-endian with a parity byte, nlm is little-endian.
- Every loader fills the same two LDSC outputs: format-name string and processor name;
  the load callback re-reads the header (accept and load do not share state except
  pilot's counter and pef/psx's processor string).
