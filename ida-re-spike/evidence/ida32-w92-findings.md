# ida32-w92 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w92 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w92/ghidra-project` (project `ida32w92`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w92/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w92/diff-output2.txt` and `normalized/diff-results.json` (driver
`scripts/diff_pairs.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000` in this project).

## Selection

The already-compared set was rebuilt with the same method as @ida32-w91
(`scripts/already_compared.py`): every export name in a summary-table row of any
`*ida32*findings*.md` plus every name recovered from retained `*_ida32.dll.c` decompile
artifacts across `zerg-work/` = **742 unique names** (734 before w91 + w91's eight; the board's
bookkeeping total at F649 is 755, so 13 names are counted by the coordinator but not present in
the tables/artifacts - the eight below are absent from both counts). Candidates were then
restricted to names with exactly one ida.dll evidence file matching exactly
`dll_<name>_<hexaddr>.c` in `dll-decomp` whose `<hexaddr>` equals the real ida.dll export
address, excluding the seven known logic-differing exports (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).
Each of the eight chosen was re-checked to be absent from the 742-name set, from every
ida32 findings file, and from `swarm-board.md`; they are mentioned in the report only as
ida.dll-side export documentation, never as ida32 comparisons.

Addresses were resolved twice: from the Ghidra-resolved export symbols during decompilation,
and independently from each PE export directory with a standalone reader
(`scripts/verify_addresses.py`) - all 16 addresses MATCH.

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`puRam`/...,
`0x`-prefixed and bare image-range hex) replaced with `<ADDR>`, and the per-line
`/* <addr>  <ordinal>  <name> */` comment folded to `/* <ADDR>  <ORD>  <name> */`.
Diff-line counts are changed (+/-) lines of the unified diff after that normalization.

## Results

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| alloc_type_ordinals | 0x100279000 | 0x100284c10 | no (address only) | 2 | width-only |
| append_struct_fields | 0x100094180 | 0x100096ff0 | no | 14 | width-only |
| bookmarks_t_get_by_inode | 0x1000fdaa0 | 0x100103760 | no | 22 | width-only |
| build_plugin_options | 0x1003b0ff0 | 0x1003c0010 | yes | 0 | identical |
| calc_max_align | 0x100078ea0 | 0x10007b650 | no | 24 | width-only |
| choose_local_tinfo | 0x100264eb0 | 0x1002709d0 | yes | 0 | identical |
| cliopts_t_find_long | 0x1003b1520 | 0x1003c0540 | yes | 0 | identical |
| create_frame_tlc | 0x1001200e0 | 0x1001265e0 | yes | 0 | identical |

**No new logic difference.** The logic-differing set stays at seven
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`).

## Per-export adjudication

- **alloc_type_ordinals** (2 lines): only the runtime-global field offset differs,
  `lRam + 0x668` (ida) vs `lRam + 0x5a8` (ida32) - the same singleton field in a structure
  whose layout shrinks with 32-bit pointers. Body, arithmetic (`+0x3f & 0xffffffc0`, `* 4`) and
  qrealloc loop are identical.
- **append_struct_fields** (14 lines): parameter types `longlong *`/`longlong` become
  `int *`/`int`; global +0x668/+0x5a8; next-field offset +0x698/+0x5d8; element scale
  `param_5 << 3` (ida) vs `param_5 << 2` (ida32) - pointer-array element size; and the two
  stores at +0x30/+0x38 (8-byte) vs +0x2c/+0x30 (4-byte). Same fields, same order, same guard
  (`offs == param_3 && size == 0`).
- **bookmarks_t_get_by_inode** (22 lines): `param_3` longlong/int (the `!= -1` sentinel is the
  same), `lVar3`/`iVar3` around the `+8` vtable call, and stack slots
  `uStackX_8` (8 bytes) / `auStackX_8` (4 bytes) plus `uStack_30`, `bStack_24`/`bStack_28` -
  the bookmarks-entry struct is address-sized. Loop, `netnode_qsupstr(..., 0x52)` and the
  `0xffffffff` failure return are identical.
- **calc_max_align** (24 lines): `longlong param_1` vs `int param_1`;
  `FUN(global + 0x538, ...)` vs `+0x4f0` (same segtree accessor); `get_segm_base` result
  longlong vs int; bit-scan loop (`uVar >> 1` while even, return 0x20 for zero delta) is
  identical.
- **build_plugin_options, choose_local_tinfo, cliopts_t_find_long, create_frame_tlc**:
  byte-for-byte equal after address normalization (0 diff lines).

## Evidence

- `zerg-work/ida32-w92/decomp-ida32/dll_<name>_<addr>_ida32.dll.c` (8 files)
- `zerg-work/ida32-w92/decomp-ida/dll_<name>_<addr>_ida.dll.c` (8 files)
- `zerg-work/ida32-w92/diff-output2.txt`, `zerg-work/ida32-w92/normalized/diff-results.json`
- `zerg-work/ida32-w92/already-compared.json` (742 names), `scripts/verify_picks.py`,
  `scripts/verify_addresses.py`
- Ghidra logs: `import-ida32.log`, `import-ida.log`, `decomp-ida32.log`, `decomp-ida.log`
