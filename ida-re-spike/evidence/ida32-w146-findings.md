# ida32-w146: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w146` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*` findings file: `ida32-w14-findings.md`
(F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md` (F756),
`ida32-w142-findings.md` (F757), `ida32-w143-findings.md` and `ida32-w144-findings.md`.
The concurrent `ida32-w145` (names round) had no findings file yet, so its deterministic pick
rule (`work/select.py` lines 87-89 over its `survivors.json`: the eight tail survivors
`set_interr_throws`, `set_idc_setattr`, `set_idc_method`, `set_idc_getattr`, `set_group_selector`,
`set_file_ext`, `set_error_string`, `set_default_encoding_idx`) was reproduced and excluded, and
no chosen export contains `name`.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (150 files, all `ida32-w14*` files included), the 188
report `### F<n>.` blocks that mention ida32 at all (whole-token search; ida.dll-only
documentation blocks are not a comparison record), and `swarm-board.md`. 389 names survived.

Each of the eight chosen was re-checked individually (`work/select.py`): present in both export
lists, ZERO whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), not in `ida32-w145`'s pick region, and exactly one
exact `dll_<name>_<addr>.c` ida.dll evidence file each. After decompilation, each ida32.dll
address below has ZERO occurrences in the corpus; the ida.dll addresses that do occur are the
report's ida.dll-only documentation of the same exports (e.g. F147 for the bookmarks pair), i.e.
never an ida32 comparison.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w146\proj` (`ida32w146`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
   resolved; no decompile failed.
3. Normalized unified diff (`scripts\normalize_diff.py`, same rules as the earlier ida32
   rounds): image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...`
   globals, `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and
   `local_/in_stack_/extraout_` stack temporaries are normalized, and the
   `/* 0xADDR ordinal name */` address comment is reduced to its name. Numbers, hex struct
   offsets and C types are deliberately kept, so width/layout differences stay visible.
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance: each fresh ida.dll decompile was re-diffed against the stored `dll-decomp`
   evidence file - 7/8 textually identical; `calc_default_sizeof_ldbl` differs only by symbol
   resolution (`get_ph()` recorded vs `func_0x00010009f4e0()` here; `get_ph` is export #738 of
   ida.dll at exactly that address). Effectively 8/8 from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `bookmarks_t_set_desc` | `0x1000fdd50` | `0x100103a20` | 37 | width only (EA-sized stack pair, types, stack layout) |
| `bookmarks_t_size` | `0x1000fdeb0` | `0x100103b80` | 10 | width only (kernel `+0x5a8` vs `+0x668`, stack slots) |
| `calc_default_sizeof_ldbl` | `0x100264e00` | `0x100270920` | 0 | identical after address normalization |
| `calc_idasgn_state` | `0x10021e670` | `0x100229a80` | 8 | width only (sentinel widths, member offset) |
| `calc_tinfo_gaps` | `0x1000dd9d0` | `0x1000e15f0` | 16 | width only (kernel `+0x5a8` vs `+0x668`, EA pair slot) |
| `check_process_exit` | `0x1003aa6d0` | `0x1003b96f0` | 0 | identical after address normalization |
| `cleanup_appcall` | `0x1002378b0` | `0x100242ce0` | 4 | width only (global slot `+0x1f8` vs `+0x250`) |
| `cliopts_t_add` | `0x1003b12e0` | `0x1003c0300` | 0 | identical after address normalization |

Total 75 normalized diff lines. **No new logic difference.**

## Per-export notes

- **bookmarks_t_set_desc** (`0x1000fdd50` vs `0x100103a20`) - same call sequence: desc-pair
  builder `FUN(&uStack_30, GLOBAL, param_2, param_4, ...)`, flag test `bStack & 1`, EA-pair copy
  into a stack pair, `FUN(pair, uStack_30, 1, 0x41)`, `param_3 <` compare, source-pointer select
  (`&DATA` or `*param_1`), second `FUN(...,1,0x41)` with `<=` compare, the `interr(0x51f)` +
  `swi(3)` debugger split, `FUN(pair, uStack_30, param_3, src, 0, 0x52)`, `FUN(uStack_28)`,
  `uStack_20 = 0`. Differences are width/layout only: the stack EA pair is `undefined8` in
  ida.dll vs `undefined4[2]` in ida32.dll (copied as one 8-byte vs one 4-byte store), the flag
  byte sits at `bStack_c` vs `bStack_10`, the helper return is `ulonglong` vs `uint`, and the
  `(ulonglong)param_3` cast disappears.
- **bookmarks_t_size** (`0x1000fdeb0` vs `0x100103b80`) - same `FUN(&uStack_38, <kernel>, param_1,
  param_2, 0)` call and same `bStack & 1` branch. The kernel slot is `+0x5a8` in ida32.dll vs
  `+0x668` in ida.dll (the standard `-0xc0` 32-bit shift). Stack buffer `undefined8[2]` vs
  `undefined4[4]` (same 16 bytes), `uStack_20` is 4 vs 8 bytes, flag byte at `+0x18` vs `+0x14`.
- **calc_default_sizeof_ldbl** (`0x100264e00` vs `0x100270920`) - fully identical after address
  normalization (36/36 lines); the only raw difference is the callee symbol (`get_ph`).
- **calc_idasgn_state** (`0x10021e670` vs `0x100229a80`) - identical control flow: kernel slot
  `+0x5a8` vs `+0x668`, then `FUN(subobject, *kernel, -2, 0x41)` compared with `param_1`
  (return 1), `FUN(subobject, *kernel, -1, 0x41)` compared (return 4 if not above), and
  `FUN(subobject, *kernel, param_1, 0x1050)` feeding `3 - (cVar2 != 0)`. Width only: the EA
  sentinels are `0xfffffffe`/`0xffffffff` vs `0xfffffffffffffffe`/`0xffffffffffffffff`, the
  `(longlong)param_1` cast disappears, and the sub-object member offset is byte `0x804` vs
  `0x8c8` (rendered `puVar1 + 0x119` with the 8-byte element stride) - a layout shift consistent
  with pointer-sized members ahead of it. Same three calls, same tags, no extra branch or call.
- **calc_tinfo_gaps** (`0x1000dd9d0` vs `0x1000e15f0`) - identical body (same three kernel
  `FUN` calls with identical tags `2`, `0`, `0`, same `& 0x3f` type test against
  `0xd/0x1d/0x29`, same rangeset sequence `rangeset_t_add` / `rangeset_t_sub2` /
  `rangeset_t_swap`). Width only: kernel `+0x5a8` vs `+0x668`, and the 16-byte EA pair
  `uStack_68`/`lStack_60` becomes `uStackX_10`/`iStackX_14` (4-byte values, different stack
  slots), with the `(longlong)iVar3` cast disappearing.
- **check_process_exit** (`0x1003aa6d0` vs `0x1003b96f0`) - fully identical after address
  normalization (39/39 lines).
- **cleanup_appcall** (`0x1002378b0` vs `0x100242ce0`) - identical body: same null test on the
  kernel-context slot, same `FUN(0x614)` early return, same `_callui(0x42b)` default, same
  `_callui(0x453, ...)` / `FUN(0x5b)` path. The slot is `+0x1f8` in ida32.dll vs `+0x250` in
  ida.dll (a `0x58` layout shift), and the tested mask is the SAME constant `0x100000000000` in
  both builds (verified on the raw lines).
- **cliopts_t_add** (`0x1003b12e0` vs `0x1003c0300`) - fully identical after address
  normalization (55/55 lines).

## Cross-export note

No logic difference was found in any of the eight. Three pairs are code-identical after address
normalization (`calc_default_sizeof_ldbl`, `check_process_exit`, `cliopts_t_add`) and five are
width/layout only (`bookmarks_t_set_desc`, `bookmarks_t_size`, `calc_idasgn_state`,
`calc_tinfo_gaps`, `cleanup_appcall`; 75 normalized diff lines). The logic-differing set stays at
seven exports (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 153+ rounds,
1,179+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w146\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `scripts/normalize_diff.py`, `work/select.py`,
`work/survivors.json`, `work/import.bat`, `work/decompile.bat`, import/decompile logs, Ghidra
project `proj/ida32w146`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (bookmarks_t_set_desc, bookmarks_t_size, calc_default_sizeof_ldbl, calc_idasgn_state, calc_tinfo_gaps, check_process_exit, cleanup_appcall, cliopts_t_add) compared: three identical, five width-only; 75 normalized diff lines, no new logic difference
