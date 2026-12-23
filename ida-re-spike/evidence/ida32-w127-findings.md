# ida32-w127: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w127 (swarm worker). Private workspace `zerg-work\ida32-w127`.
Scope restriction for this round (concurrent worker ida32-w126 compares names in parallel):
candidates limited to exports whose names start with **d, e, f or g**.

## Selection check (against the already-compared record)

Candidates = the 1,896 names of `ida32-dll-exports.txt` that have an ida.dll decompile
`dll_<name>_<addr>.c` in `evidence/dll-decomp` (1,772 with a twin), filtered to d/e/f/g names.
Each candidate was searched as a whole token in every `*finding*.md` under `ida-re/evidence`
(including the concurrent `ida32-w12*` files: w12, w120-w126) plus the swarm board
(`rank_candidates.py`), and every export named inside a report F-entry containing `ida32 vs`
(1,017 names - the authoritative comparison record) was excluded. 146 d/e/f/g names were clean;
the eight chosen have ZERO hits in that corpus and none is in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`).

Report mentions of the eight are ida.dll-side documentation only, never an ida32-vs comparison:
dirtree_new_shadow_dirtree L2440, diff_source_merge_region L2416, del_idasgn L2367, emul L2533,
find_custom_data_format L2576, free_til L2633, get_tid_ordinal L2713, get_vault_filesys L2719.

## Method

1. Private Ghidra 12.2 project, ONE import each of `ida32.dll` and `ida.dll` with `-noanalysis`
   (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JAVA_HOME jdk-25.0.5.103-hotspot).
   A first `-process` pass auto-analyzed the programs (analysis is not skipped by `-process`),
   which makes decompiles incomparable with the stored no-analysis evidence. The comparison was
   therefore redone in a second private project (`proj2/ida32w127b`) with import + postScript in
   a single `-noanalysis` invocation per DLL, exactly the pipeline of the earlier rounds.
2. Decompiled by export name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`
   into `decomp32b/` and `decomp64b/`. All 16 names resolved.
3. Address verification (`verify_exports.py`, stdlib PE parser): all 16 addresses match the PE
   export RVAs + image base 0x100000000, and the eight ida.dll addresses match the addresses in
   their stored dll-decomp evidence filenames. ida32.dll has 1,896 named exports, ida.dll 1,897.
4. Normalized unified diff (`normalize_diff_b.py`): FUN/DAT/UNK/LAB/SUB/thunk/code_r0x/func_0x
   symbols, `<x>Ram<addr>` globals and bare 0x1XXXXXXXX constants -> placeholders; decompiler
   address-annotation comment lines -> `/* ADDR */`; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization.
5. Provenance cross-check (`crosscheck64_b.py`): the eight ida.dll decompiles re-diffed against
   the stored `dll-decomp` evidence - **8/8 at 0 residual**.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| dirtree_new_shadow_dirtree | `0x10032e720` | `0x10033c080` | 34 | 14 | width only |
| diff_source_merge_region | `0x10015a490` | `0x100161670` | 14 | 0 | identical (address-only) |
| del_idasgn | `0x10021e690` | `0x100229aa0` | 95 | 93 | width only (loop rendering; see notes) |
| emul | `0x1003ba530` | `0x1003c9540` | 8 | 0 | identical (address-only) |
| find_custom_data_format | `0x1000a62d0` | `0x1000a9780` | 26 | 2 | width only |
| free_til | `0x100279490` | `0x1002850a0` | 20 | 8 | width only |
| get_tid_ordinal | `0x1001f6d70` | `0x1002004e0` | 52 | 32 | width only |
| get_vault_filesys | `0x101934fd0` | `0x10194c990` | 18 | 0 | identical (address-only) |

Total 267 raw / 149 normalized diff lines; **0 logic differences**.

## Per-export notes

- **dirtree_new_shadow_dirtree** (14 norm) - byte field at object `+0x6a` in ida32 vs `+0x6e` in
  ida.dll (4-byte shift after a preceding pointer-sized field); the copied record is 5 bytes in
  ida32 (`qalloc_or_throw(n*5)`, `memcpy(...,n*5)`) vs 9 bytes in ida.dll (`n*9`) - the record
  embeds one pointer plus a 1-byte tag; and the two 4-byte field copies at `+0xb0`/`+0xb4`
  collapse into one 8-byte copy plus a split `+0xb8`/`+0xbc` pair. Same tree construction and
  same call sequence.
- **diff_source_merge_region** (0 norm) - fully identical after address normalization (14 raw
  lines are function/global addresses).
- **del_idasgn** (93 norm) - the largest residual, examined line by line. All differences are:
  kernel global `+0x5a8` -> `+0x668`; container `+0x804` -> `+0x119` qwords (`+0x8c8`); netnode
  handle `+0x610` -> `+0x6d0`; netnode numbers `0xfffffffe`/`0xffffffff` -> 64-bit sign-extended
  forms; the netnode value buffer and its size fields 4 -> 8 bytes (`uStack_448 = 4` vs `8`);
  stack-cookie slots; and the main copy-down loop rendered as `while` in ida32 but as a
  strength-reduced `do/while` with a precomputed trip count in ida.dll. Tracing the loop: ida32
  runs with `param_1` from p to C-2 processing p+1..C-1 and exits with `iVar5 = C-1`; ida.dll
  runs `C-1-p` iterations of the same process/store pair (`lVar8` p+1..C-1, `lVar9` p..C-2) and
  ends with `lVar9 = param_1 = C-1` - same range, same calls, same order, same final index.
  Function-splitting note: in the analyzed pass ida.dll's `del_idasgn` is a 9-line wrapper
  calling `FUN_100226f00`, whose body (decompiled separately: same 0x488 frame, same netnode
  sequence) is exactly the body the no-analysis decompile shows inline - a tail-call/ICF
  artifact like the `getn_func` case of an earlier round, not a logic difference.
- **emul** (0 norm) - fully identical after address normalization (8 raw lines). IEEE-754
  extended multiply, same rounding path.
- **find_custom_data_format** (2 norm) - only the kernel singleton offset `+0x530` vs `+0x5f0`
  (+0xc0).
- **free_til** (8 norm) - kernel `+0x5a8` vs `+0x668` and the TIL container field `+0x5c8` vs
  `+0x688` (+0xc0 again, twice). Same release path.
- **get_tid_ordinal** (32 norm) - 13 "Removing unreachable block" warning comments whose only
  content is addresses (ida32 `0x1001ef6xx` vs ida.dll `0x1001f8bxx`), parameter width
  `undefined4` -> `undefined8`, and kernel `+0x5a8` -> `+0x668` (twice).
- **get_vault_filesys** (0 norm) - fully identical after address normalization (18 raw lines are
  vtable/global addresses).

## Contribution to the running total

8 new unique exports (running total 1,027 -> 1,035). The logic-differing set stays at seven.

## Evidence

Under `zerg-work\ida32-w127\`: `decomp32b\*_ida32.dll.c`, `decomp64b\*_ida.dll.c`,
`normalized-b\*.txt`, `diffs-b\*.diff.txt`, `rank_candidates.py`, `verify_exports.py`,
`normalize_diff_b.py`, `crosscheck64_b.py`, `run-ida32b.log`, `run-ida64b.log`,
`decomp64-worker\dll_0x100226f00_100226f00_ida.dll.c` (del_idasgn worker check),
Ghidra projects `proj\ida32w127` (analyzed pass, retained for adjudication) and
`proj2\ida32w127b` (authoritative no-analysis pass).
