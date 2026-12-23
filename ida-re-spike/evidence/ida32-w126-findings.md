# ida32-w126: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w126 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w126/proj/ida32w126`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates = the names of `ida32-dll-exports.txt` that have an ida.dll decompile
`dll_<name>_<addr>.c` in `evidence/dll-decomp`. Each was searched as a whole token in every
`*finding*.md` under `ida-re/evidence` (291 files) plus the swarm board
(`work/rank_candidates.py`): 469 have ZERO hits, i.e. have never been named in a comparison.
Each of the eight chosen was additionally re-checked against the report by grep: only ida.dll
documentation mentions exist, no `ida32 vs` F-entry contains them. None is in the seven-name
logic-differing set (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names from
   each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`): `lRam/puRam/uRam00000001XXXXXXXX`,
   `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1XXXXXXXX`,
   `code_r0x0*1XXXXXXXX`, `(ram,0x1XXXXXXXX)` and bare `0x1XXXXXXXX` -> ADDR placeholders;
   3-line request header dropped. "Raw" = body diff before normalization; "Norm" = +/-
   lines after normalization (diff headers excluded).
3. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles re-diffed against
   the stored `dll-decomp` evidence - 7/8 at 0 residual; `dummy_name_ea` has 2 residual lines
   that are only a symbol rendering (`netnode_altval` vs its unresolved thunk name
   `func_0x000100363dd0`), same call and arguments.
4. Raw instruction ranges dumped with `DumpRange.java` for `generate_deref_chain` (the one
   pair with a structural question): `work/dump-gdc-32.txt`, `work/dump-gdc-64.txt`.
   `is_mapped` was decompiled in both builds to decide whether the check is absorbed there.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| append_tinfo_covered | 0x1000dd9b0 | 0x1000e15d0 | 58 | 40 | width only |
| apply_once_tinfo_and_name | 0x100264d80 | 0x1002708a0 | 54 | 46 | width only |
| create_byfunc_merge_handler | 0x1002183b0 | 0x1002232f0 | 67 | 55 | width only |
| describe_tlc_ordinal | 0x100120360 | 0x100126860 | 26 | 4 | width only |
| dummy_name_ea | 0x1000943e0 | 0x100097250 | 89 | 83 | width only |
| find_custom_refinfo | 0x10009aac0 | 0x10009dbf0 | 26 | 4 | width only |
| generate_deref_chain | 0x100191620 | 0x100198de0 | 34 | 28 | width only (one 64-bit-only guard, dead in 32-bit - see notes) |
| numop2str | 0x1000a7550 | 0x1000aaa00 | 44 | 16 | width only |

Total 398 raw / 276 normalized diff lines; **0 new logic differences**. No pair is textually
equal; every residual is pointer/EA width, the struct layout it implies, or a decompiler
rendering of the same control flow.

## Per-export notes

- **append_tinfo_covered** (0x1000dd9b0 vs 0x1000e15d0) - `param_3` is `int` (EA) in ida32 vs
  `longlong`; the `range_t` locals are two 4-byte EAs (`iStackX_10/iStackX_14`) vs two 8-byte
  ones (`lStack_38/lStack_30`); kernel singleton `+0x5a8` vs `+0x668` with the field read
  through it `+0x640` vs `+0x700` (0xc0); the per-element stride is `0x80` vs `0x90` (a record
  holding two EAs). Same calls (`rangeset_t_add`, netnode helpers) and branches otherwise.
- **apply_once_tinfo_and_name** (0x100264d80 vs 0x1002708a0) - `param_1` is `uint` vs
  `ulonglong ea_t` and the sentinel is `0xffffffff` vs `0xffffffffffffffff`; the 8-byte
  `tinfo_t` handle sits in a two-slot array (`auStack_28`) vs one `uStackX_10`; kernel `+0x5a8`
  vs `+0x668`; function-record field `+0x4f0` vs `+0x538`; netnode record byte `+0x16` vs
  `+0x2a`; a .data byte flag at `+0x2e4` vs `+0x38c` (0xa8 shift). Same score/copy/set sequence.
- **create_byfunc_merge_handler** (0x1002183b0 vs 0x1002232f0) - vector elements are
  `undefined4` vs `undefined8`; kernel `+0x5a8` vs `+0x668`, field `+0x570` vs `+0x630`,
  count `+0x18` vs `+0x20`, array `+0x10` vs `+0x18`, element stride 8 vs 0x10 (EA pairs);
  kernel array base at `+0xa7` vs `+0xb1` qwords. The same netnode walk and the same trip
  count (rendered as `lVar6 < lVar2` vs `lVar2--; != 0`).
- **describe_tlc_ordinal** (0x100120360 vs 0x100126860) - only the kernel singleton field
  `+0x598` vs `+0x658` (0xc0); everything else identical after label normalization.
- **dummy_name_ea** (0x1000943e0 vs 0x100097250) - frame is 0x20 smaller; kernel `+0x5a8` vs
  `+0x668`, field `+0x5d8` vs `+0x698`; format-string table slots `+0x150/+0x158/+0x198` vs
  `+0x158/+0x160/+0x1a0` (one pointer-size each); `qsscanf` EA out-slots are 4 vs 8 bytes; the
  `atos` result is a single 4-byte slot vs `CONCAT44` of two 4-byte slots; kernel pointer-array
  index `0xe8` vs `0xf3`. Same switch (cases 0/1/9/10/default) with the same calls.
- **find_custom_refinfo** (0x10009aac0 vs 0x10009dbf0) - kernel `+0x5a8` vs `+0x668`, field
  read through it `+0x560` vs `+0x620` (0xc0); everything else identical after label
  normalization.
- **generate_deref_chain** (0x100191620 vs 0x100198de0) - `callui` out-slot is 4 vs 8 bytes;
  kernel `+0x5a8` vs `+0x668` and `+0x4f0` vs `+0x538`; the `0xffffffff` sentinel is stored as
  4 vs 8 bytes; `is_mapped` receives the 32-bit-truncated EA (`uStack_40 & 0xffffffff`).
  Structural note: the 64-bit loop tests `if (max_ea < ea) return;` before `is_mapped`
  (`100198eb4 MOV RCX,[RAX+0x668] / 100198ebb MOV RAX,[RCX+0x18] / 100198ebf CMP
  RBX,[RAX+0x10] / 100198ec3 JA epilogue`), while the 32-bit loop has no such compare
  (`1001916dd MOV EDI,[RSP+0x48] / 1001916ec CALL is_mapped`); `is_mapped` itself is identical
  in both builds (same body, only widths: `dll_is_mapped_10007ab70_ida32.dll.c` vs
  `dll_is_mapped_10007d460_ida.dll.c`), so the guard is not absorbed there. With a 32-bit EA
  the guard is vacuous (EA cannot exceed the 32-bit address-space limit), i.e. compiler-
  eliminated dead code, not an observable behavior change within the 32-bit address model.
  The `return` vs `break` rendering of the two loop exits is a block-layout artifact: both
  jump to the same epilogue (`JZ 0x100191791` / `JLE 0x100191791` vs `JA/JZ 0x100198f72`).
- **numop2str** (0x1000a7550 vs 0x1000aaa00) - only `param_3` `undefined4` vs `undefined8` and
  a global read at `+0x368` vs `+0x410` (0xa8 shift, the same .data shift seen in
  apply_once_tinfo_and_name).

## Cross-export notes

Every pair that reaches the kernel singleton shows the established 0xc0 growth of the
64-bit object (`+0x5a8` vs `+0x668`, and the fields read through it move by 0xc0 as well:
`+0x640/+0x700`, `+0x4f0/+0x538`, `+0x570/+0x630`, `+0x598/+0x658`, `+0x560/+0x620`,
`+0x5d8/+0x698`). A second, separate .data shift of 0xa8 appears in two pairs
(`+0x2e4/+0x38c`, `+0x368/+0x410`). Pointer-sized fields are 8 bytes in both builds (both are
AMD64 PEs); only EA-sized members shrink, which explains the intermediate offsets
(e.g. `+0x16` vs `+0x2a`, `+0xe8` vs `+0xf3` array index) and the 8/0x10 vector strides.

## Contribution to the running total

8 new unique exports (context running total 1,027 -> 1,035). The logic-differing set stays
at seven.

## Evidence

Under `zerg-work/ida32-w126/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diffs/*.diff.txt`, `work/diff-summary.json`, `work/rank_candidates.py`,
`work/candidates.json`, `work/diff_pairs.py`, `work/crosscheck64.py`, `work/raw_counts.py`,
`work/dump-gdc-32.txt`, `work/dump-gdc-64.txt`, `work/DumpRange.java`,
Ghidra project `proj/ida32w126`.

[done] eight exports (append_tinfo_covered, apply_once_tinfo_and_name, create_byfunc_merge_handler, describe_tlc_ordinal, dummy_name_ea, find_custom_refinfo, generate_deref_chain, numop2str) compared: all width-only, 398 raw / 276 normalized diff lines, no new logic difference
