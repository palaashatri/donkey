# ida32-w97 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w97 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w97/ghidra-project` (project `ida32w97`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w97/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w97/normalized/diff-results.json` and `diffs-all.txt` (driver
`scripts/diff_pairs.py`). Independent capstone assembly checks via `scripts/dis_export.py`
(`*.asm` in the workspace, control-flow fingerprints in `cf-fingerprint.txt`). Both binaries are
the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base `0x100000000`).

## Selection

The already-compared set was rebuilt independently (`scripts/pick_candidates.py`): every ida32.dll
export name mentioned in any `ida-re/evidence/*ida32*findings*.md` file plus every retained
`dll_<name>_<addr>_ida32.dll.c` artifact under `zerg-work/` gives **938 names** (a deliberately
conservative superset of the report's 795). From the 1,742 export names with exactly one matching
`dll-decomp` ida.dll twin whose address equals the real export address, 873 were un-compared.
Each of the eight chosen was re-checked (`scripts/verify_choice.py`) to
be absent from every report F-section that mentions ida32, absent from `swarm-board.md`, and
to have exactly one twin evidence file at the correct ida.dll address. A final grep
(`scripts/report_hits.py`) shows each name occurs in the report only inside ida.dll-only
F-sections - F190 (func_parent_iterator_set, gen_flow_graph), F184 (find_defjump_from_table),
F224 (idcv_num), F235 (lex_get_token), F270/F271 (qopen_shared), F277 (rangeset_t_next_range),
F304 (setup_selector) - none is an ida32 comparison.

Address note: the shipped export tables are indexed by the raw ordinal (entry 0 of
AddressOfFunctions is unused although Base=1); Ghidra's PE loader and pefile both resolve exports
that way. Addresses were resolved twice: from the Ghidra-resolved export symbols during
decompilation and independently from each PE export directory with pefile
(`scripts/export_addrs.py`). All eight names exist in `ida32-dll-exports.txt` (1896 names = the
installed ida32.dll export set; ida.dll has 1897).

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`uRam`/
`puRam`/`plRam`/`off_`/`byte_`/`word_`/`dword_`/`qword_`, `0x`-prefixed and bare image-range hex)
replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */` comment folded to
`/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the unified diff after
that normalization.

## Results

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| qopen_shared | 0x1003a8420 | 0x1003b7450 | yes | 0 | identical (52/52 instructions match) |
| setup_selector | 0x100204e30 | 0x10020f020 | no | 6 | width-only (ea return/param; kernel 0x668->0x5a8) |
| func_parent_iterator_set | 0x100218900 | 0x1002239e0 | no | 10 | width-only (kernel + sub-object + field offsets) |
| find_defjump_from_table | 0x10013ae20 | 0x1001483a0 | no | 57 | width-only (ea param/return; insn_t field offsets) |
| gen_flow_graph | 0x100240370 | 0x10024b7a0 | no | 12 | width-only (ea params; kernel shift; object size) |
| rangeset_t_next_range | 0x1003b6200 | 0x1003c52b0 | no | 43 | width-only (range_t element 8 vs 16 bytes) |
| idcv_num | 0x1003393a0 | 0x100346df0 | no | 20 | width-only (value field at +8 is 4 vs 8 bytes) |
| lex_get_token | 0x10034eaf0 | 0x10035c5b0 | yes | 0 | identical (59/59 instructions match) |

**No new logic difference.** The logic-differing set stays at seven (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`). Eight previously uncompared core exports, 2 identical + 6 width-only,
148 normalized diff lines total.

## Per-function notes

- **qopen_shared** and **lex_get_token**: zero normalized diff lines AND zero differing
  instructions in the capstone streams (52 vs 52 and 59 vs 59 instructions, same branch targets,
  same call counts).
- **setup_selector**: `ulonglong(uint)` vs `uint(uint)` signature, 6 diff lines; the only
  structural difference is the documented kernel struct shift (`+0x668` ida64 vs `+0x5a8`
  ida32 = -0xc0). Assembly: same 31-instruction mnemonic sequence, 7 operand diffs all 32-bit
  register forms.
- **func_parent_iterator_set**: 10 diff lines; kernel shift, a sub-object at `+0x588` ida64 vs
  `+0x538` ida32, and fields read at `+0x10`/`+0x20` ida64 vs `+8`/`+0x14` ida32 (4- vs 8-byte
  members). Assembly: 47 vs 47 instructions, 1 operand diff.
- **find_defjump_from_table**: 57 diff lines - the largest of the batch - all in ea width:
  `undefined8`/`longlong` returns vs `undefined4`/`uint`, `lVar3 = *(longlong *)(param_2 + 6)`
  vs `param_2[4]`, `*(param_2 + 2)` vs `param_2[2]`, `*(param_2 + 0xe)` vs `param_2[8]`, the
  `(longlong)(int)(...)` product cast, and `-1` vs `0xffffffff` sentinels; the kernel sub-object
  is `+0x538` vs `+0x4f0`. The 11-branch skeleton is identical in both builds (same jcc order,
  same 4 calls), with relative targets shorter by exactly the 2 extra 64-bit mov instructions.
- **gen_flow_graph**: 12 diff lines; `undefined8` vs `undefined4` parameter widths, kernel shift
  `+0x668`->`+0x5a8` twice (including the nested `*(*plVar2 + 0x668)+0x134` ->
  `*(*plVar2 + 0x5a8)+300`), and the flowchart object allocation `0x68` vs `0x60` bytes (one
  pointer-sized member). Assembly: 103 vs 103 instructions, same 11-branch skeleton, same 10 calls.
- **rangeset_t_next_range**: 43 diff lines; `range_t` is two ea_t so 16 bytes ida64 vs 8 bytes
  ida32. Binary-search arithmetic is the same formula with the smaller stride
  (`param_1[1] * 0x10 >> 4` vs `* 8 >> 3`, qword vs uint element indexing, end pointer
  `base + n*0x10 - 0x10` vs `base + (n-1)*8`), and the failure sentinel is `BADADDR`
  (`0xffffffffffffffff` vs `0xffffffff`). Assembly: same 9-branch skeleton, no calls.
- **idcv_num**: 20 diff lines; the value field at `param_1+8` is 8 bytes in ida64 but 4 in ida32.
  Assembly shows `mov qword ptr [rbx+8], 1` vs `mov dword ptr [rbx+8], 1`, and qword vs dword
  zero stores; ida32 zeroes `[8..0xf]` right after the callee while ida64 defers the 8-byte zero to
  the tail, but no read of that region happens in between and both exit with `[8..0x1f]` zeroed.
  Same 18-branch skeleton, same 9 calls.

## Twin provenance

The retained `dll-decomp` ida.dll twins of all eight were re-decompiled fresh and compared:
7 have 0 normalized diff lines; `qopen_shared` has 2, solely `qfree()` vs `func_0x<ADDR>()` - a
decompiler symbol-naming artifact at the same call site, not a logic difference.
