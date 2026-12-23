# ida32-w90 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w90 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w90/ghidra-project` (project `ida32w90`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w90/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w90/normalized/diff-results.json` (driver `scripts/diff_pairs.py`, selection
`scripts/select.py` + `scripts/already_compared.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000` in this project). Every ida.dll address below was verified twice: read from the
Ghidra-resolved export symbols at import, and independently from the PE export directory with a
standalone reader (the selection script resolves each name through the ida.dll export table and
requires the `dll-decomp` evidence file name to carry exactly that address).

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered: keep only names with exactly one ida.dll
evidence file matching exactly `dll_<name>_<hexaddr>.c` in `dll-decomp`, where `<hexaddr>` equals
that name's real address in ida.dll's PE export table; drop the seven known logic-differing
exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`); and drop every name present in
the already-compared list. That list was rebuilt from all 90 `ida32-*findings*.md` summary tables
(726 unique export names) plus the retained `*_ida32.dll.c` decompile artifacts of every private
workspace (`zerg-work\ida32-w*\decomp-ida32`, `out\ida32`, ...); each of the eight chosen names
was re-checked to be absent from that set, from every ida32 findings file and from
`swarm-board.md`. The eight picked are core SDK exports: a hash update, an AES key schedule,
the extlang selector, two file/linput helpers, a bookmark accessor, the fixup deleter and the
trusted-idb predicate.

## Results

Normalization: addresses (prefixed symbols `FUN_`/`UNK_`/`_DAT_`/`func_0x`/`lRam`/...,
`0x`-prefixed and bare image-range hex) replaced with `<ADDR>`, and the per-line
`/* <addr>  <ordinal>  <name> */` comment folded to `/* <ADDR>  <ORD>  <name> */`. Diff-line
counts are changed (+/-) lines of the unified diff after that normalization.

| # | export | ida.dll addr | ida32.dll addr | diff lines | verdict |
|---|--------|-------------|----------------|-----------:|---------|
| 1 | MD5Update | 0x1003cf570 | 0x1003c0540 | 0 | identical |
| 2 | aes_setkey_dec | 0x10193c900 | 0x101924dd0 | 0 | identical |
| 3 | select_extlang | 0x10034cd80 | 0x10033f320 | 0 | identical |
| 4 | qfopen | 0x1003bae70 | 0x1003abe50 | 0 | identical |
| 5 | create_generic_linput | 0x1003bf0d0 | 0x1003b00b0 | 0 | identical |
| 6 | bookmarks_t_get | 0x1001036b0 | 0x1000fd9f0 | 10 | width-only |
| 7 | del_fixup | 0x10009db80 | 0x10009aa50 | 16 | width-only |
| 8 | is_trusted_idb | 0x1002e7f10 | 0x1002db930 | 4 | width-only |

Totals: 30 changed diff lines across the eight; no non-width difference. The logic-differing
set stays at seven.

## Per-function evidence

1. **MD5Update** (ida `0x1003cf570`, ida32 `0x1003c0540`; 0 lines). Fully identical after
   normalization: the MD5 block-buffer update loop (count arithmetic, `qmemcpy` into the 0x40-byte
   block, calls to the transform, running length/bit-count fields).
2. **aes_setkey_dec** (ida `0x10193c900`, ida32 `0x101924dd0`; 0 lines). Fully identical: the
   inverse AES key schedule (round-key copy, `aes_setkey_enc` on the reversed round keys, the
   per-round `InvMixColumns`-style transform). Only the stack-cookie global and internal code
   labels differed before normalization, address only.
3. **select_extlang** (ida `0x10034cd80`, ida32 `0x10033f320`; 0 lines). Fully identical: locks
   the extlang mutex, linear-scans the registry array `0x101fe5ad8` (count `0x101fe5ae0`) for the
   entry pointer (defaulting to `0x101f6cd00` when the argument is null), and on a new index
   stores it at `0x101fe5af0` and notifies with `func_0x0001000a3360(2)`; returns 1 on hit.
   Companion of `install_extlang`/`find_extlang` (already compared).
4. **qfopen** (ida `0x1003bae70`, ida32 `0x1003abe50`; 0 lines). Fully identical: builds the
   path into a 0x14-byte buffer with `qstrncpy`/`qstrncat`, then opens through the q-file layer.
   Only the stack-cookie global and internal labels differed before normalization.
5. **create_generic_linput** (ida `0x1003bf0d0`, ida32 `0x1003b00b0`; 0 lines). Fully identical:
   allocates the 0x40-byte generic linput object, installs its vtable-ish callback table and the
   caller's read/seek pointers, initializes the position fields; a pure constructor with no
   address-sized members of its own.
6. **bookmarks_t_get** (ida `0x1001036b0`, ida32 `0x1000fd9f0`; 10 lines). Same body: guards the
   bookmark object, runs the locator helper over the kernel database object, tests the found
   flag and `-1` address, and copies the result through the accessor. Residual diffs: kernel
   global `+0x668` (ida) vs `+0x5a8` (ida32) - the known `-0xc0` pointer-shrink - one stack
   variable `bStack_14` vs `bStack_18` (frame layout), and one internal code label
   (`code_r0x000100103726` vs `code_r0x0001000fda66`), address only.
7. **del_fixup** (ida `0x10009db80`, ida32 `0x10009aa50`; 16 lines). Same body: fetches the
   database object, walks the fixup b-tree comparing the node EA key with the argument, and on a
   hit calls the erase helper plus the second service with tags `0xa6`/`0x153`. Residual diffs:
   parameter `ulonglong` (ida) vs `uint` (ida32) - `ea_t` width; kernel global `+0x668` vs
   `+0x5a8`; b-tree root array index `[0xfa]` vs `[0xec]` and `+0xfa`/`+0xf9` vs `+0xec`/`+0x75c`
   (the fixed-size node/manager fields around the root shift with pointer size - field gaps are
   8 bytes in ida vs 4 in ida32); node key read `plVar4[4]` (8-byte) vs
   `*(uint *)((longlong)plVar4 + 0x1c)` (4-byte EA). All consistent with the 32-bit
   address-size build (F42), not logic.
8. **is_trusted_idb** (ida `0x1002e7f10`, ida32 `0x1002db930`; 4 lines). Same body: engine
   context `+0x708` (ida) vs `+0x648` (ida32), database object `+0x668` vs `+0x5a8`, then tests a
   field (`+0x160` vs `+0x158`, 8 vs 4+4 bytes) against 0 and falls back to a predicate call on
   the context. Residual diffs are exactly those three offsets - the `-0xc0` kernel-struct
   shrink plus the field's own 8-byte member becoming two 4-byte ones.

## Evidence-twin check

For each of the eight, my independent ida.dll decompile was compared after normalization with
its `dll-decomp` evidence file at the same ida.dll address: all 8 match at 0 diff lines. The
evidence twins are genuine ida.dll decompiles, not ida32 copies.
