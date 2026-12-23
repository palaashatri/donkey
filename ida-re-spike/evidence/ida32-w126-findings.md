# ida32-w126: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w126 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w126/proj/ida32w126`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.

## Selection check (against the already-compared record)

Candidates = the 1,896 names of `ida32-dll-exports.txt` that have an ida.dll decompile
`dll_<name>_<addr>.c` in `evidence/dll-decomp` (475 with a twin). Each was searched as a
whole token in every `*finding*.md` under `ida-re/evidence` (291 files) plus the swarm
board (`work/rank_candidates.py`): 469 have ZERO hits, i.e. have never been named in a
comparison. Each of the eight chosen was additionally re-checked against the report by
grep: only ida.dll documentation mentions exist, no "ida32 vs" F-entry contains them.
None is in the seven-name logic-differing set (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names from
   each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`): `lRam/puRam/uRam00000001XXXXXXXX`,
   `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1XXXXXXXX`,
   `code_r0x0*1XXXXXXXX`, `(ram,0x1XXXXXXXX)` and bare `0x1XXXXXXXX` -> ADDR placeholders;
   3-line request header dropped. "Diff lines" = +/- lines excluding diff headers.
3. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles re-diffed
   against the stored `dll-decomp` evidence - 7/8 at 0 residual; `dummy_name_ea` has 2
   residual lines that are only a symbol rendering (`netnode_altval` vs its unresolved
   thunk name `func_0x000100363dd0`), same call and arguments.
4. Raw instruction ranges dumped with `DumpRange.java` for `generate_deref_chain` (the one
   pair with a structural question), see `work/dump-gdc-32.txt` / `work/dump-gdc-64.txt`.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| append_tinfo_covered | 0x1000dd9b0 | 0x1000e15d0 | 40 | width only |
| apply_once_tinfo_and_name | 0x100264d80 | 0x1002708a0 | 46 | width only |
| create_byfunc_merge_handler | 0x1002183b0 | 0x1002232f0 | 55 | width only |
| describe_tlc_ordinal | 0x100120360 | 0x100126860 | 4 | width only |
| dummy_name_ea | 0x1000943e0 | 0x100097250 | 83 | width only |
| find_custom_refinfo | 0x10009aac0 | 0x10009dbf0 | 4 | width only |
| generate_deref_chain | 0x100191620 | 0x100198de0 | 28 | PENDING |
| numop2str | 0x1000a7550 | 0x1000aaa00 | 16 | width only |

Total 276 normalized diff lines. No pair is textually equal; every residual is
pointer/EA width, the struct layout it implies, or a decompiler rendering of the same
control flow.
