# ida32-w157: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w157` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w15*` findings file:
`ida32-w15-findings.md` (F436), `ida32-w150-findings.md`, `ida32-w151-findings.md`,
`ida32-w152-findings.md`, `ida32-w153-findings.md`, `ida32-w155-findings.md` and
`ida32-w156-findings.md`. The concurrent names round `ida32-w154` had no findings file yet, so its
eight picks were read from its workspace (`zerg-work\ida32-w154\work\picks.json`) and excluded
explicitly: `create_bytearray_linput`, `del_debug_names`, `del_idcv_attr`, `del_item_color`,
`del_mapping`, `del_qatexit`, `del_source_linnum`, `del_str_type`.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (161 files), the 199 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record) and `swarm-board.md`. 316 names survived these sieves (`work/select.py`,
`work/survivors.json`); the eight picks are the middle of the sorted survivor list.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus (independent re-grep: 0 hits each), not in the
seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and exactly
one exact `dll_<name>_<addr>.c` ida.dll evidence file each. After decompilation, each ida32.dll
address below has ZERO occurrences in the corpus (`work/diff_pairs.py` address check: CLEAN),
so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w157\proj` (`ida32w157`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
   resolved; no decompile failed.
3. Normalized unified diff (`work\diff_pairs.py`, same rules as the earlier ida32 rounds):
   image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
   `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and `caseD_`/
   `switchD_` labels are normalized, and the `/* 0xADDR ordinal name */` address comment is
   reduced to its name. Numbers, hex struct offsets and C types are deliberately kept, so
   width/layout differences stay visible. Full diffs: `work\*.diff.txt`.
4. Every residual line was adjudicated by reading the surrounding decompiled code (for
   is_valid_cp the full 85-line bodies of both sides were traced branch by branch for all
   three `param_2` cases).
5. Provenance (`work\provenance.json`): each fresh ida.dll decompile was re-diffed against the
   stored `dll-decomp` evidence file - 7/8 at 0 residual after the same normalization; the one
   residual (is_weak_name) is symbol resolution only (stored evidence prints `get_aflags`, the
   fresh no-analysis project prints `func_0x00010007c440`, which is exactly the address of
   `dll-decomp\dll_get_aflags_10007c440.c`). Both sides of every pair diff come from the same
   symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | normalized | verdict |
|---|---|---|---|---|---|
| `is_numop0` | `0x10007abf0` | `0x10007d4e0` | 14 | 14 | identical (unreachable-block warning addresses only) |
| `is_numop1` | `0x10007ac10` | `0x10007d500` | 14 | 14 | identical (unreachable-block warning addresses only) |
| `is_ordinal_name` | `0x100255ae0` | `0x100261020` | 2 | 0 | identical (address comment only) |
| `is_planned_ea` | `0x1000ed2d0` | `0x1000f1cd0` | 10 | 8 | width only (EA param `int` vs `longlong`, kernel `-0xc0`) |
| `is_type_choosable` | `0x1001f6ef0` | `0x100200660` | 14 | 6 | width only (kernel `-0xc0`, EA-sized locals/stack slots) |
| `is_valid_cp` | `0x100094e30` | `0x100097cd0` | 94 | 86 | identical logic (decompiler control-flow shape only; all struct offsets equal) |
| `is_varsize_item` | `0x10007af20` | `0x10007d810` | 6 | 4 | width only (EA param, kernel `-0xc0`) |
| `is_weak_name` | `0x100095250` | `0x100098130` | 4 | 0 | identical after address normalization (same get_aflags callee) |

Total 158 raw / 132 normalized diff lines. **No new logic difference.**

## Per-export notes

- **is_numop0** (`0x10007abf0` vs `0x10007d4e0`) - identical body (21/21 lines): the operand
  type predicate. The only residuals are the seven decompiler
  `/* WARNING: Removing unreachable block (ram,0x...) */` comments, whose addresses differ
  per build; no instruction or expression differs.
- **is_numop1** (`0x10007ac10` vs `0x10007d500`) - same as is_numop0: identical body
  (21/21 lines), only the seven unreachable-block warning addresses differ.
- **is_ordinal_name** (`0x100255ae0` vs `0x100261020`) - fully identical (30/30 lines); the
  only residual is the function address comment.
- **is_planned_ea** (`0x1000ed2d0` vs `0x1000f1cd0`) - same body: one kernel call with the
  same trailing constant `0x14`, then `result == param_1`. Width only: `param_1`/return
  `int` vs `longlong` (EA), kernel `+0x5a8` vs `+0x668` (standard `-0xc0`).
- **is_type_choosable** (`0x1001f6ef0` vs `0x100200660`) - same body: same kernel object
  load, same two calls, same final `FUNC(auStackX_18,*puVar1,0,0x1041)` test. Width only:
  kernel `+0x5a8` vs `+0x668` (standard `-0xc0`) and the EA-sized local/array slots are 4-byte
  (`undefined4 uVar3`, `undefined4 auStackX_18[4]`) vs 8-byte (`undefined8`,
  `undefined8 auStackX_18[2]`) - same stack area, different element width.
- **is_valid_cp** (`0x100094e30` vs `0x100097cd0`) - the largest diff (86 normalized lines) but
  no logic difference: the two bodies are the same predicate with a different decompiler
  control-flow shape (ida.dll emits shared `code_r0x.../joined_r0x...` labels and a single
  `uVar5` result variable; ida32 emits early `return 1;`/`return 0;`). Traced case by case:
  - `param_2 == 1`: both first test `node->[0x38] != 0 && rangeset_t_find_range(node+0x30, ea) != 0`
    -> success; else both return 0 when `node->[0x58] == 0`; with `param_3 == 0` both fall to
    the same final `lVar3->[0xc0]`/`lVar3+0xb8` range check; with `param_3 != 0` both scan the
    same pointer array (`param_3[1]` count, `(*param_3)[i]`, `entry->[8]` gate, find_range on
    the entry) and return 1 on a hit, 0 on exhaustion.
  - `param_2 == 2`: both return 0 for `ea == 0`; both return 1 when `node->[0x38] == 0`; both
    check `find_range(node+0x30, ea)` and fall to the same final check on miss.
  - `param_2 == 6`: same as case 2 plus the same secondary `FUN(lVar3,4)` node with the same
    `[0x38]`/find_range tests before the final check.
  - other `param_2`: both reach the same `interr(0x5ba)` / `swi(3)` path (with the same
    `under_debugger` gate).
  All struct offsets used are literally equal in both builds (`0x38`, `0x30`, `0x58`, `0xc0`,
  `0xb8`); only the kernel global address (`0x101fddb40` vs `0x101fc2c48`, data layout) and
  callee addresses differ. Classified identical logic, recorded explicitly because of the diff
  size.
- **is_varsize_item** (`0x10007af20` vs `0x10007d810`) - same one-line forwarder. Width only:
  first parameter `undefined4` vs `undefined8` (EA) and kernel `+0x5a8` vs `+0x668`
  (standard `-0xc0`).
- **is_weak_name** (`0x100095250` vs `0x100098130`) - identical body (11/11 lines): same single
  `get_aflags()` call and same `(... >> 0xb) & 1`-style extraction. The callee prints as
  `func_0x000100079bd0` (ida32) vs `func_0x00010007c440` (ida.dll) - the per-build get_aflags
  address (ida.dll's is the stored `dll_get_aflags_10007c440.c` evidence) - plus the function
  address comment.

## Cross-export note

No logic difference was found in any of the eight. Five pairs are code-identical after address
normalization (`is_numop0`, `is_numop1`, `is_ordinal_name`, `is_weak_name`, plus
`is_valid_cp` whose remaining diff is purely decompiler control-flow shape), and three show
only the standard width effects (`is_planned_ea`, `is_type_choosable`, `is_varsize_item`; 132
normalized diff lines). The logic-differing set stays at seven exports (init_database,
save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 164+ rounds,
1,267+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w157\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work\*.diff.txt`, `work\diff-summary.json`, `work\diff_pairs.py`,
`work\provenance.json`, `work\select.py`, `work\survivors.json`, `work\picks.json`,
`work\import.bat`, `work\decompile.bat`, import/decompile logs, Ghidra project `proj\ida32w157`.
ida.dll twins also exist as `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.

[done] eight exports (is_numop0, is_numop1, is_ordinal_name, is_planned_ea, is_type_choosable, is_valid_cp, is_varsize_item, is_weak_name) compared: five identical, three width-only; 158 raw / 132 normalized diff lines, no new logic difference
