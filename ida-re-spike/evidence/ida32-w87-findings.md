# ida32-w87 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w87 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w87/ghidra-project` (project `ida32w87`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w87/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w87/normalized/diff-results.json` (driver `scripts/diff_pairs.py`, selection
`scripts/select.py`, evidence-twin check `scripts/check_evidence_twin.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000` in this project). Addresses below were verified twice: read from the Ghidra-resolved
export symbols at import, and independently from the PE export directories of both DLLs with a
standalone reader. Every ida.dll address also matches the shared evidence file name, and an
independent ida.dll decompile of each function matched its `dll-decomp` evidence file at 0 diff
lines after address normalization (so all eight twins are genuine ida.dll evidence, not ida32
copies).

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching exactly `dll_<name>_<hexaddr>.c` in `dll-decomp`,
where `<hexaddr>` equals that name's real address in ida.dll's PE export table; drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`); and drop any
name with a whole-token mention in any `*findings*.md` / `.md` under `ida-re/evidence`, in any
report line outside the giant (>1000-char) ida.dll inventory lines, or in `swarm-board.md`.
27 names survived. The eight picked are core SDK exports: three custom-format table
unregisterers, an outctx line helper, an edm visitor, a structure-path writer, a qstring
converter and an IDC-object unpacker.

## Results

Normalization: addresses (prefixed symbols `FUN_`/`UNK_`/`func_0x`/`lRam`/..., `0x`-prefixed and
bare image-range hex) replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */`
comment folded to `/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the
unified diff after that normalization.

| # | export | ida.dll addr | ida32.dll addr | diff lines | verdict |
|---|--------|-------------|----------------|-----------:|---------|
| 1 | unregister_custom_data_format | 0x1000a9bd0 | 0x1000a6720 | 6 | width-only |
| 2 | unregister_custom_fixup | 0x10009e260 | 0x10009b220 | 2 | width-only |
| 3 | unregister_custom_refinfo | 0x10009e2b0 | 0x10009b270 | 4 | width-only |
| 4 | vadd_extra_line | 0x100214090 | 0x1002099e0 | 4 | width-only |
| 5 | visit_edms | 0x1000e9a20 | 0x1000e5c90 | 2 | width-only |
| 6 | write_struc_path | 0x10007edb0 | 0x10007c4a0 | 6 | width-only |
| 7 | user2qstr | 0x100425fe0 | 0x100417080 | 0 | identical |
| 8 | unpack_idcobj_from_bv | 0x100244da0 | 0x100239950 | 0 | identical |

Totals: 24 changed diff lines across the eight; no non-width difference. The logic-differing
set stays at seven.

## Per-function evidence

1. **unregister_custom_data_format** (ida `0x1000a9bd0`, ida32 `0x1000a6720`; 6 lines).
   Same body: bounds-check `param_1` against the vector count at `[0xb]`, element records of
   0x30 bytes with the pointer array at `[10]` and stride 0x10, then a memmove-style helper and
   count decrement. Residual diffs: kernel global `+0x5f0` (ida) vs `+0x530` (ida32), helper
   target `0x1015f0dc6` vs `0x1015e1696`, and one internal code label
   `code_r0x0001000a9499` vs `code_r0x0001000a5fe9`. `0x5f0 - 0x530 = 0xc0`.
2. **unregister_custom_fixup** (ida `0x10009e260`, ida32 `0x10009b220`; 2 lines).
   Same body: load kernel global, then the fixup table pointer from `+0x620`, test
   `(short)param_1 < 0`, compare against the table count at `+0x68`. Residual diff: kernel
   global `+0x668` -> `+0x5a8` and inner table `+0x620` -> `+0x560` (both exactly `-0xc0`).
3. **unregister_custom_refinfo** (ida `0x10009e2b0`, ida32 `0x10009b270`; 4 lines).
   Same body as #2 with the same `-0xc0` global/table shift; identical `& 0xffffffbf` mask
   (clear bit 6) and identical count check at `+0x68`.
4. **vadd_extra_line** (ida `0x100214090`, ida32 `0x1002099e0`; 4 lines).
   Thin forwarder to the outctx helper with the kernel global as first argument. Residual diffs:
   kernel global `+0x668` -> `+0x5a8` and the first parameter declared `undefined8` (ida) vs
   `undefined4` (ida32) - a pointer/EA width change, not logic.
5. **visit_edms** (ida `0x1000e9a20`, ida32 `0x1000e5c90`; 2 lines).
   Thin forwarder to the edm visitor with six arguments and a trailing 0. Only residual diff:
   kernel global `+0x668` -> `+0x5a8`.
6. **write_struc_path** (ida `0x10007edb0`, ida32 `0x10007c4a0`; 6 lines).
   Thin forwarder to the struc-path writer with the kernel global. Residual diffs: kernel
   global `+0x668` -> `+0x5a8`; `param_1` and `param_5` declared `undefined8` (ida) vs
   `undefined4` (ida32).
7. **user2qstr** (ida `0x100425fe0`, ida32 `0x100417080`; 0 lines). Fully identical after
   address normalization: same qstring reset (`param_1[1] = 0`), same capacity check
   (`param_1[2] < param_2[1]`), same copy loop and stack buffer.
8. **unpack_idcobj_from_bv** (ida `0x100244da0`, ida32 `0x100239950`; 0 lines). Fully identical
   after address normalization: same local descriptor initialized to a static UNK object, same
   five-argument unpacker call.

Common pattern: every residual diff is either the established `-0xc0` kernel-struct offset
shift (0x668/0x620/0x5f0 -> 0x5a8/0x560/0x530), a 4-vs-8-byte parameter width, or an address
embedded in a symbol/label name - all consistent with ida32.dll being the 32-bit address-size
build of the same engine (F42). The export ordinal comment also differs by one (e.g. 1830 vs
1829) because the two builds' export tables are offset by one in this range; bookkeeping only.
