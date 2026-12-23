# ida32-w88 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w88 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w88/ghidra-project` (project `ida32w88`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w88/decomp-ida32` and `decomp-ida`; normalizing diffs in
`zerg-work/ida32-w88/normalized/diff-results.json` (driver `scripts/diff_pairs.py`, selection
`scripts/select.py`, evidence-twin check `scripts/check_evidence_twin.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000`). Addresses below come from the Ghidra-resolved export symbols; every ida.dll
address matches the shared evidence file name exactly, and an independent ida.dll decompile of
each function matched its `dll-decomp` evidence file at 0 diff lines after address normalization
(so all eight twins are genuine ida.dll evidence, not ida32 copies).

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching exactly `dll_<name>_<hexaddr>.c` in `dll-decomp`,
where `<hexaddr>` equals that name's real address in ida.dll's PE export table; drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`); and drop any
name with a whole-token mention in any `.md` under `ida-re/evidence`, in any report line outside
the giant (>1000-char) ida.dll inventory lines, or in `swarm-board.md` (the same conservative
filter as ida32-w87, which leaves 19 survivors after that round). The eight picked here are core
SDK exports: a hash updater, a text-diff mutator, an IDC-object unpacker, the zip/zlib core
(deflate, deflate-to-bytevec, inflate), an error formatter and a bit-toggle helper.

## Results

Normalization (`scripts/diff_pairs.py`): prefixed symbols
`FUN_/UNK_/DAT_/LAB_/func_0x/lRam/_DAT_/cRam/pcRam/off_/byte_/word_/dword_/qword_/uRam` followed by
a hex value, `0x`-prefixed and bare image-range hex addresses, and the per-line
`/* <addr>  <ordinal>  <name> */` comment folded to `/* <ADDR>  <ORD>  <name> */`. Diff-line counts
are changed (+/-) lines of the unified diff after that normalization.

| # | export | ida.dll addr | ida32.dll addr | diff lines | verdict |
|---|--------|-------------|----------------|-----------:|---------|
| 1 | sha256_update | 0x1003d04b0 | 0x1003c1480 | 0 | identical |
| 2 | txtdiff_t_diff_mod | 0x100161750 | 0x10015a570 | 0 | identical |
| 3 | unpack_idcobj_from_idb | 0x100244dd0 | 0x100239980 | 2 | width-only |
| 4 | zip_deflate | 0x1003cb620 | 0x1003bc610 | 0 | identical (canary global address only) |
| 5 | zip_deflate_bytevec | 0x1003cb7d0 | 0x1003bc7c0 | 0 | identical |
| 6 | zip_inflate | 0x1003cbac0 | 0x1003bcab0 | 0 | identical (two global addresses only) |
| 7 | vqperror | 0x1003b40e0 | 0x1003a50c0 | 0 | identical |
| 8 | toggle_bnot | 0x10007ebf0 | 0x10007c2b0 | 33 | width-only |

Totals: 35 changed diff lines across the eight after address normalization; no non-width
difference. The logic-differing set stays at seven.

## Per-function evidence

1. **sha256_update** (ida `0x1003d04b0`, ida32 `0x1003c1480`; 0 lines). Fully identical after
   address normalization: same context init, same block loop over 0x40-byte chunks, same tail
   buffering and length bookkeeping.
2. **txtdiff_t_diff_mod** (ida `0x100161750`, ida32 `0x10015a570`; 0 lines). Fully identical:
   same range walks, same matching-block bookkeeping and same edit application sequence.
3. **unpack_idcobj_from_idb** (ida `0x100244dd0`, ida32 `0x100239980`; 2 lines). Same five-argument
   unpacker call with the same static UNK descriptor. Only residual diff: `param_3` is declared
   `undefined8` (ida) vs `undefined4` (ida32) - a parameter width, not logic.
4. **zip_deflate** (ida `0x1003cb620`, ida32 `0x1003bc610`; 0 lines). Same 0x8000-byte stack
   window, same zlib state calls and same stream setup. The only raw difference was the `/GS`
   stack-cookie global (`_DAT_101fb7140` vs `_DAT_101f9c240`), i.e. an absolute data address;
   folded by normalization, no logic difference.
5. **zip_deflate_bytevec** (ida `0x1003cb7d0`, ida32 `0x1003bc7c0`; 0 lines). Fully identical:
   same byte-vector output binding and same deflate call sequence.
6. **zip_inflate** (ida `0x1003cbac0`, ida32 `0x1003bcab0`; 0 lines). Same inflate loop, same
   window handling and same error path. The only raw differences were two absolute data globals
   (`_DAT_101fb7140` canary and `cRam0000000101fe6590` vs `cRam0000000101fcb6a0`), folded by
   normalization; no logic difference.
7. **vqperror** (ida `0x1003b40e0`, ida32 `0x1003a50c0`; 0 lines). Fully identical: same
   varargs handling, same formatting state and same output calls.
8. **toggle_bnot** (ida `0x10007ebf0`, ida32 `0x10007c2b0`; 33 lines). Same control flow: same
   `FUN_<ADDR>(0x10,...)` op fetch, same `0x40000` flags tests, same `0x600` operand-type branch,
   same ordered-tree descent and the same `set_aflags`, `is_enum`, `is_stroff` calls and the same
   `0x200`/`0xfffffdff` mask idioms on both operand-tree paths. Residual diffs are all width or
   layout: `param_1` `ulonglong` (ida) vs `uint` (ida32); kernel-struct global `+0x668` vs
   `+0x5a8` (the established `-0xc0` shift); inner container `+0x4e8` vs `+0x4b8` (a 0x30 shrink
   from 8- to 4-byte members); tree-node key compared as an 8-byte value at `+0x20` (ida) vs a
   4-byte value at `+0x1c` (ida32); node attribute dword at `+0x28` vs `+0x20`; and internal code
   labels (`code_r0x...`) plus the callback global address. No branch, call or constant differs
   semantically.

Common pattern: every residual diff is a 4-vs-8-byte EA/pointer/parameter width, a struct offset
shift caused by those 32-bit members (kernel global `-0xc0`, inner containers), an absolute data
address, or an address embedded in a symbol/label name - all consistent with ida32.dll being the
32-bit address-size build of the same engine (F42).
