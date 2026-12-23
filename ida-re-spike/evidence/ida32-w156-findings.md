# ida32-w156: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w156` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w15*` findings file:
`ida32-w15-findings.md` (F436), `ida32-w150-findings.md`, `ida32-w151-findings.md`,
`ida32-w152-findings.md`, `ida32-w153-findings.md`, `ida32-w155-findings.md`. The concurrent
names round `ida32-w154` had no findings file yet, so its eight picks were read from its
workspace (`zerg-work\ida32-w154\work\picks.json` and `decomp32\`) and excluded explicitly:
`create_bytearray_linput`, `del_debug_names`, `del_idcv_attr`, `del_item_color`, `del_mapping`,
`del_qatexit`, `del_source_linnum`, `del_str_type`.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (160 files), the 198 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record) and `swarm-board.md`. 324 names survived these sieves (`work/select.py`,
`work/survivors.json`); the eight picks are the middle of the sorted survivor list.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in the
corpus (`work/diff_pairs.py` address check: CLEAN), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w156\proj` (`ida32w156`) with `-noanalysis`,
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
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance (`work\provenance.json`): each fresh ida.dll decompile was re-diffed against the
   stored `dll-decomp` evidence file - 7/8 at 0 residual after the same normalization; the one
   residual (is_public_name) is symbol resolution only (stored evidence prints `get_aflags`, the
   fresh no-analysis project prints `func_0x00010007c440`, which is exactly the address of
   `dll-decomp\dll_get_aflags_10007c440.c`). Both sides of every pair diff come from the same
   symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | normalized | verdict |
|---|---|---|---|---|---|
| `is_planned_proc` | `0x1000ed300` | `0x1000f1d10` | 10 | 8 | width only (EA param `int` vs `longlong`, kernel `-0xc0`) |
| `is_problem_present` | `0x100117210` | `0x10011d570` | 14 | 12 | width only (EA param, pointer-array stride 4 vs 8, member `0x1f0` vs `0x108`, kernel `-0xc0`) |
| `is_public_name` | `0x100094cc0` | `0x100097b60` | 4 | 0 | identical after address normalization (same get_aflags callee) |
| `is_refresh_requested` | `0x100279b60` | `0x100285770` | 6 | 2 | width only (kernel `-0xc0`, member `+0x20` unchanged) |
| `is_seg` | `0x10007ace0` | `0x10007d5d0` | 2 | 0 | identical after address normalization (address comment only) |
| `is_segm_locked` | `0x100081ba0` | `0x1000846b0` | 4 | 2 | width only (kernel `-0xc0`, sub-object `+0x4f0` vs `+0x538`) |
| `is_spec_segm` | `0x100081c30` | `0x100084740` | 2 | 0 | identical (address comment only) |
| `is_special_frame_member` | `0x10024bde0` | `0x100256e50` | 52 | 50 | width only (EA param, uniform `-0x10` stack-frame shift, tinfo local layout) |

Total 94 raw / 74 normalized diff lines. **No new logic difference.**

## Per-export notes

- **is_planned_proc** (`0x1000ed300` vs `0x1000f1d10`) - same body: one kernel call with the
  same trailing constant `0x1e`, then `result == param_1`. Width only: `param_1` is `int` vs
  `longlong` (EA), return temp `int` vs `longlong`, kernel `+0x5a8` vs `+0x668` (standard
  `-0xc0`).
- **is_problem_present** (`0x100117210` vs `0x10011d570`) - same body: one indexed lookup off
  the kernel problem table, `**table` as second argument, same trailing constant `0x141`, same
  `!= 0` result. Width only: `param_2` `undefined4` vs `undefined8` (EA); the problem array
  stride is 4 vs 8 (pointer-size element: `((param_1 + 0x1f0) * 4)` vs pointer arithmetic
  `+ param_1 + 0x108` on `undefined8 *`, i.e. `8*param_1 + 0x840`); the array's base index
  `0x1f0` vs `0x108` is a kernel-struct layout shift; kernel `+0x5a8` vs `+0x668` (standard
  `-0xc0`).
- **is_public_name** (`0x100094cc0` vs `0x100097b60`) - fully identical after normalization:
  same single `get_aflags()` call (ida32 `0x100079bd0`, ida `0x10007c440` - the ida.dll one is
  the stored `dll_get_aflags_10007c440.c` evidence) and the same
  `CONCAT31((uint3)(uVar1 >> 10),(char)(uVar1 >> 2)) & 0xffffff01` expression.
- **is_refresh_requested** (`0x100279b60` vs `0x100285770`) - same body: same refresh-check
  call, same early-out, same `(param_1 & uVar1) != 0` over `*(ulonglong *)(*(longlong *)(kernel +
  off) + 0x20)`. Width only: kernel `+0x5c8` vs `+0x688` (standard `-0xc0`); the `+0x20` member
  is unchanged.
- **is_seg** (`0x10007ace0` vs `0x10007d5d0`) - byte-identical body (the 4-entry / full-scan
  selector test with `0xf << ((1 < i) + 5 + i) * 4`); only the function address comment
  differs.
- **is_segm_locked** (`0x100081ba0` vs `0x1000846b0`) - same single call
  `FUNC(kernel_obj + off, param_1)` and `0 < result`. Width only: kernel `+0x5a8` vs `+0x668`
  (standard `-0xc0`) and the callee sub-object `+0x4f0` vs `+0x538` (layout).
- **is_spec_segm** (`0x100081c30` vs `0x100084740`) - byte-identical body (same
  `1/6/10/11` char test); only the function address comment differs.
- **is_special_frame_member** (`0x10024bde0` vs `0x100256e50`) - same body: same
  `get_udm_by_tid(&tinfo, &udm, param_1)`, same `-1` sentinel check, same
  `flags >> 0xc & 1`/`>> 0xd & 1` predicate, same two conditional tinfo cleanup blocks in the
  same order, same final `clear_tinfo_t`. Width only: `param_1` `undefined4` vs `undefined8`
  (EA) and a uniform `-0x10` stack-frame shift (tinfo at `uStack_48` vs `uStack_58`, udm at
  `uStack_88` vs `uStack_98`, all locals shifted together); declaration order/types differ only
  through that alignment.

## Cross-export note

No logic difference was found in any of the eight. Three pairs are code-identical after address
normalization (`is_public_name`, `is_seg`, `is_spec_segm`) and five show only the standard width
effects (`is_planned_proc`, `is_problem_present`, `is_refresh_requested`, `is_segm_locked`,
`is_special_frame_member`; 74 normalized diff lines). The logic-differing set stays at seven
exports (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 163+ rounds,
1,259+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w156\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work\*.diff.txt`, `work\diff-summary.json`, `work\diff_pairs.py`,
`work\provenance.json`, `work\select.py`, `work\survivors.json`, `work\picks.json`,
`work\import.bat`, `work\decompile.bat`, import/decompile logs, Ghidra project `proj\ida32w156`.
ida.dll twins also exist as `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.

[done] eight exports (is_planned_proc, is_problem_present, is_public_name, is_refresh_requested, is_seg, is_segm_locked, is_spec_segm, is_special_frame_member) compared: three identical, five width-only; 94 raw / 74 normalized diff lines, no new logic difference
