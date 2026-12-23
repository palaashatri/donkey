# ida32-w150: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w150` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*`/`ida32-w15*` findings file:
`ida32-w14-findings.md` (F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md`
(F756), `ida32-w142-findings.md` (F757), `ida32-w143-findings.md`, `ida32-w144-findings.md`,
`ida32-w145-findings.md`, `ida32-w146-findings.md`, `ida32-w148-findings.md`,
`ida32-w149-findings.md` and `ida32-w15-findings.md`. The concurrent `ida32-w147` (names round)
had no findings file yet, so its eight workspace picks were read from
`zerg-work\ida32-w147\decomp32` and excluded explicitly: `reset_dirtree`,
`retrieve_custom_argloc`, `revert_metadata`, `round_down_power2`, `score_metadata`,
`select_parser_by_srclang`, `set_auto_spd`, `set_custom_data_type_ids`; every export whose
name contains `name` was excluded outright as well.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (154 files, all `ida32-w14*`/`ida32-w15*` files
included), the 191 report `### F<n>.` blocks that mention ida32 at all (whole-token search;
ida.dll-only documentation blocks are not a comparison record) and `swarm-board.md`.
348 names survived these sieves (`work/select.py`, `work/survivors.json`); the eight picks are
the middle of the sorted survivor list.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in
the corpus (`work/verify.py`), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w150\proj` (`ida32w150`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
   resolved; no decompile failed.
3. Normalized unified diff (`work/diff_pairs.py`, same rules as the earlier ida32 rounds):
   image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
   `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and `caseD_`/
   `switchD_` labels are normalized, and the `/* 0xADDR ordinal name */` address comment is
   reduced to its name. Numbers, hex struct offsets and C types are deliberately kept, so
   width/layout differences stay visible. Full diffs: `work/diffs/*.diff.txt`.
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance (`work/verify.py`): each fresh ida.dll decompile was re-diffed against the stored
   `dll-decomp` evidence file - **8/8 at 0 residual** after the same normalization, so both
   sides of every diff come from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | normalized | verdict |
|---|---|---|---|---|---|
| `invalidate_visea_cache` | `0x10007a4c0` | `0x10007cd60` | 11 | 9 | width only (kernel `-0xc0`; four EA fields vs merged stores) |
| `is_attached_custom_data_format` | `0x1000a64f0` | `0x1000a99a0` | 12 | 2 | width only (kernel `-0xc0`) |
| `is_auto_enabled` | `0x1000ed290` | `0x1000f1c90` | 8 | 4 | width only (kernel/sub-object `-0xc0`, byte field `+0x1c`) |
| `is_bnot` | `0x10007a4f0` | `0x10007cda0` | 14 | 12 | width only (EA param, tree key/flags 4 vs 8 bytes) |
| `is_c_keyword` | `0x10034e950` | `0x10035c410` | 6 | 0 | identical after address normalization |
| `is_char` | `0x10007a520` | `0x10007cdd0` | 2 | 0 | identical after address normalization |
| `is_cp_graphical` | `0x1004161b0` | `0x100425110` | 4 | 0 | identical after address normalization |
| `is_debugger_memory` | `0x1000bd260` | `0x1000c0b00` | 14 | 10 | width only (EA param, kernel `-0xc0`, member offsets) |

Total 71 raw / 37 normalized diff lines. **No new logic difference.**

## Per-export notes

- **invalidate_visea_cache** (`0x10007a4c0` vs `0x10007cd60`) - same body: kernel-context load
  and four cache-field resets, then `return`. Width only: kernel `+0x5a8` vs `+0x668` (standard
  `-0xc0`), and the four EA-sized fields sit at `+0x4dc`, `+0x4e0`, `+0x4e4`, `+0x4e8` in
  ida32.dll (the two middle ones emitted as one 8-byte `-1` store) vs `+0x510`, `+0x518`,
  `+0x520`, `+0x528` in ida.dll (four 8-byte stores). Same values (0, then `-1` x3).
- **is_attached_custom_data_format** (`0x1000a64f0` vs `0x1000a99a0`) - identical body; the only
  residual is the service global `+0x530` vs `+0x5f0` (the standard `-0xc0`).
- **is_auto_enabled** (`0x1000ed290` vs `0x1000f1c90`) - identical body; kernel `+0x5a8` vs
  `+0x668` (`-0xc0`), the sub-object read from it `+0x520` vs `+0x5e0` (`-0xc0`), and the tested
  byte `+0x41` vs `+0x5d` (a pointer-sized member ahead of it).
- **is_bnot** (`0x10007a4f0` vs `0x10007cda0`) - same RB-tree walk, same key compare, same
  `param_3 & 0xf` dispatch and same return paths. Width only: EA `param_1` `uint` vs
  `ulonglong`; kernel `+0x5a8` vs `+0x668`; tree root `+0x4b8` vs `+0x4e8`; node key read as a
  4-byte field at `+0x1c` vs `plVar3[4]` (8-byte at `+0x20`); flags field at `plVar5+4` vs
  `plVar5+5` (same member after the wider key).
- **is_c_keyword** (`0x10034e950` vs `0x10035c410`) - fully identical after address
  normalization (24/24 lines); only the address comment differs.
- **is_char** (`0x10007a520` vs `0x10007cdd0`) - fully identical after address normalization
  (27/27 lines); only the address comment differs.
- **is_cp_graphical** (`0x1004161b0` vs `0x100425110`) - fully identical after address
  normalization (20/20 lines); only the address comment differs.
- **is_debugger_memory** (`0x1000bd260` vs `0x1000c0b00`) - same body: same three-part debugger
  test, same `FUN(plVar1,0)`, same `rangeset_t_find_range` call and same `1`/`0` returns. Width
  only: EA `param_1` `undefined4` vs `undefined8`; kernel `+0x5a8` vs `+0x668`; member indices
  `0x53`/`0x50` vs `0x54`/`0x51` (pointer-sized elements), the sub-object `+0x1f8` vs `+0x250`
  (same `0x58` shift recorded for `cleanup_appcall` in ida32-w146), and the range set at
  `+0x55` vs `+0x56`.

## Cross-export note

No logic difference was found in any of the eight. Three pairs are code-identical after address
normalization (`is_c_keyword`, `is_char`, `is_cp_graphical`) and five show only the standard
width effects (`invalidate_visea_cache`, `is_attached_custom_data_format`, `is_auto_enabled`,
`is_bnot`, `is_debugger_memory`; 37 normalized diff lines). The logic-differing set stays at
seven exports (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 157+ rounds,
1,211+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w150\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/diffs/*.diff.txt`, `work/diff-summary.json`,
`work/diff_pairs.py`, `work/provenance.json`, `work/verify.py`, `work/select.py`,
`work/survivors.json`, `work/picks.json`, Ghidra project `proj/ida32w150`. ida.dll twins also
exist as `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (invalidate_visea_cache, is_attached_custom_data_format, is_auto_enabled, is_bnot, is_c_keyword, is_char, is_cp_graphical, is_debugger_memory) compared: three identical, five width-only; 71 raw / 37 normalized diff lines, no new logic difference
