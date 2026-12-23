# ida32-w91 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w91 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w91/ghidra-project` (project `ida32w91`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w91/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w91/normalized/diff-results.json` (driver `scripts/diff_pairs.py`, selection
rebuilt with `scripts/already_compared.py` + `scripts/candidates.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000` in this project). Every address below was resolved twice: read from the
Ghidra-resolved export symbols during decompilation, and independently from each PE export
directory with a standalone reader. The export ordinals differ by one between the builds for
all eight (ida32 ordinal = ida ordinal - 1): ida.dll has 1,897 exports and ida32.dll 1,896
(F42), so one missing export shifts the ordinals.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered: keep only names with exactly one
ida.dll evidence file matching exactly `dll_<name>_<hexaddr>.c` in `dll-decomp`, where
`<hexaddr>` equals that name's real address in ida.dll's PE export table; drop the seven known
logic-differing exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`); and drop every name present in
the already-compared list. That list was rebuilt from all 90 prior `ida32-*findings*.md` summary
tables (734 unique export names, up from 726 at @ida32-w90) plus the retained `*_ida32.dll.c`
decompile artifacts of every private workspace. Each of the eight chosen names was re-checked to
be absent from that 734-name set, from every ida32 findings file, from `swarm-board.md`, and from
the report. The eight picked are core SDK exports: a byte-patch helper, an AES-CBC decryptor, a
file read, a byte-revert helper, a UTF-8 emitter, a bookmark descriptor accessor, a
codepage-aware C-string emitter and a kernel lookback accessor.

## Results

Normalization: addresses (prefixed symbols `FUN_`/`UNK_`/`_DAT_`/`LAB_`/`func_0x`/`lRam`/`uRam`/
`puRam`/`plRam`/`off_`/`byte_`/`word_`/`dword_`/`qword_`, `0x`-prefixed and bare image-range hex)
replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */` comment folded to
`/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the unified diff
after that normalization.

| # | export | ida.dll addr | ida32.dll addr | diff lines | verdict |
|---|--------|-------------|----------------|-----------:|---------|
| 1 | patch_qword | 0x1001e77f0 | 0x1001de150 | 31 | width-only |
| 2 | aes_decrypt_cbc | 0x10193c820 | 0x101924cf0 | 0 | identical |
| 3 | qfread | 0x1003bafc0 | 0x1003abfa0 | 0 | identical |
| 4 | revert_byte | 0x1001e7ba0 | 0x1001de4b0 | 25 | width-only |
| 5 | put_utf8_char | 0x1003b32a0 | 0x1003a4280 | 0 | identical |
| 6 | bookmarks_t_get_desc | 0x100103890 | 0x1000fdbc0 | 16 | width-only |
| 7 | put_cstring_cp | 0x1001d55c0 | 0x1001cc9d0 | 0 | identical |
| 8 | get_lookback | 0x1000be660 | 0x1000baf60 | 2 | width-only |

Totals: 74 changed diff lines across the eight; no non-width difference. The logic-differing
set stays at seven.

## Per-function evidence

1. **patch_qword** (ida `0x1001e77f0`, ida32 `0x1001de150`; 31 lines). Same body: fetch the
   database object, probe it with the address, compute the shifted qword, gate on a 0x20-bit
   probe, write the low half, then conditionally write the second half at `ea+4` and OR the two
   result bytes. Residual diffs: parameter `ulonglong` (ida) vs `uint` (ida32) - `ea_t` width;
   kernel global `+0x668` vs `+0x5a8` (known `-0xc0` shift); and the second-write bound. In ida
   the bound is computed per branch as `0xfffffffc`, or `0xfffffffffffffffb` when
   `*(int *)(db[3] + 0x18) == 8` (address size 8); in ida32 it is the single fixed compare
   `0xfffffffa < ea` (proceed iff `ea < 0xfffffffb`). That is exactly `ea + 4 < max_ea` with
   `max_ea` = `0x100000000`/`BADADDR64` in the 64-bit-addressing-capable build versus the
   constant 32-bit `BADADDR` = `0xffffffff` in the 32-bit build - the address-space limit, a
   width-driven constant. The 32-bit build also merges the duplicated second-write into one
   tail (compiler restructure, same two results ORed). No behavioural difference for any EA
   below `0xfffffffb`.
2. **aes_decrypt_cbc** (ida `0x10193c820`, ida32 `0x101924cf0`; 0 lines). Fully identical
   after normalization: the 16-byte CBC block loop (decrypt call into the per-block routine,
   XOR with the previous ciphertext, overlap-safe byte-wise XOR when source and destination
   ranges intersect, chaining state updated in place, block count `(len-1 >> 4) + 1`).
3. **qfread** (ida `0x1003bafc0`, ida32 `0x1003abfa0`; 0 lines). Fully identical: rejects a
   negative length with `interr(0x4c9)`/`swi(3)` (debugger-gated), null `FILE*` sets errno 9 and
   returns -1, otherwise `fread` and, on a short read, reports eof (3) or error (1) through the
   same helper.
4. **revert_byte** (ida `0x1001e7ba0`, ida32 `0x1001de4b0`; 25 lines). Same body: fetch the
   database object, get the current netnode number, operate on the object's b-tree-ish field
   (`db + 0xf1` in ida, `db + 0xe6` in ida32 - a pointer-array index, 0x788 vs 0x730 bytes),
   query with tags `0x1050`/`0x41`, revert the byte through the same two services, and re-query
   with the same tags. Residual diffs: parameter `undefined8` vs `undefined4` (`ea_t`), kernel
   global `+0x668` vs `+0x5a8`, the netnode number typed `undefined8` vs `undefined4`, the field
   index, and local-variable ordering. All consistent with the 32-bit address-size build.
5. **put_utf8_char** (ida `0x1003b32a0`, ida32 `0x1003a4280`; 0 lines). Fully identical: the
   UTF-8 encoder (1-, 2-, 3- and 4-byte forms with the `0x10ffff` range check returning -1 and a
   NUL terminator after the encoded sequence).
6. **bookmarks_t_get_desc** (ida `0x100103890`, ida32 `0x1000fdbc0`; 16 lines). Same body:
   build the bookmark locator through the kernel object, test the found flag, run the locator
   to string form with `0x41`, bounds-check against the caller's size and copy the description
   with `netnode_qsupstr` tag `0x52`, then free the locator. Residual diffs: the netnode number
   slot is 8 bytes in ida (`undefined8 uStack_18`) but 4 in ida32 (`undefined4`, with the
   8-byte buffer split `undefined8` -> `undefined4[2]`), the found-flag byte moves
   `bStack_c` -> `bStack_10` (frame layout), and one internal code label (address only).
7. **put_cstring_cp** (ida `0x1001d55c0`, ida32 `0x1001cc9d0`; 0 lines). Fully identical: the
   vector-growing codepage-aware string emitter with its escape switch (0x22, 0x5c, and the
   `\a \b \t \n \v \f \r` cases 7-0xd), the -1 raw-copy path (length or strtlen), the graphical
   codepage copy path, and the fallback per-byte encodings.
8. **get_lookback** (ida `0x1000be660`, ida32 `0x1000baf60`; 2 lines). Same one-line body:
   return the dword at `db + 0x6c`. Residual diffs: kernel global `+0x668` vs `+0x5a8` (known
   `-0xc0` shift) and `0x6c` vs `100` (same constant, decimal rendering). Width-only.

## Evidence-twin check

For each of the eight, my independent ida.dll decompile was compared after normalization with
its `dll-decomp` evidence file at the same ida.dll address: all 8 match at 0 diff lines. The
evidence twins are genuine ida.dll decompiles, not ida32 copies.
