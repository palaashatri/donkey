# ida32-w155: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w155` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w15*` findings file:
`ida32-w15-findings.md` (F436), `ida32-w150-findings.md`, `ida32-w151-findings.md`,
`ida32-w152-findings.md`, `ida32-w153-findings.md`. The concurrent names round `ida32-w154` had
no findings file yet, so its eight picks were read from its workspace
(`zerg-work\ida32-w154\work\picks.json` and `decomp32\`) and excluded explicitly:
`create_bytearray_linput`, `del_debug_names`, `del_idcv_attr`, `del_item_color`, `del_mapping`,
`del_qatexit`, `del_source_linnum`, `del_str_type`.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (159 files), the 197 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record) and `swarm-board.md`. 332 names survived these sieves (`work/select.py`,
`work/survivors.json`); the eight picks are the middle of the sorted survivor list.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in the
corpus (`work/diff_pairs.py` address check: CLEAN), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w155\proj` (`ida32w155`) with `-noanalysis`,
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
   stored `dll-decomp` evidence file - 6/8 at 0 residual after the same normalization; the two
   residuals are symbol resolution only (stored evidence prints `get_ph` / `get_aflags`, the
   fresh no-analysis project prints `func_0x00010009f4e0` / `func_0x00010007c440`, which are
   exactly the addresses of `dll-decomp\dll_get_ph_10009f4e0.c` and
   `dll-decomp\dll_get_aflags_10007c440.c`, plus one line-wrap artifact in is_ident). Both sides
   of every pair diff come from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | normalized | verdict |
|---|---|---|---|---|---|
| `is_ident` | `0x100094b50` | `0x1000979f0` | 12 | 0 | identical after address normalization |
| `is_in_nlist` | `0x1001341b0` | `0x100141490` | 21 | 17 | inlining only (ida.dll inlines the node lookup; no logic change) |
| `is_invsign` | `0x10007a8c0` | `0x10007d1b0` | 14 | 12 | width only (EA param, kernel `-0xc0`, tree field widths) |
| `is_lzero` | `0x10007a920` | `0x10007d210` | 89 | 81 | width only (EA param, kernel/global offsets, tree field widths) |
| `is_main_thread` | `0x1003aa7a0` | `0x1003b97c0` | 16 | 8 | identical after data-address normalization (two globals) |
| `is_manual_insn` | `0x1001de0f0` | `0x1001e7790` | 4 | 0 | identical after address normalization |
| `is_name_defined_locally` | `0x100094c80` | `0x100097b20` | 8 | 6 | width only (EA-sized params, kernel `-0xc0`) |
| `is_numop` | `0x10007abd0` | `0x10007d4c0` | 0 | 0 | identical (byte-identical decompile) |

Total 164 raw / 124 normalized diff lines. **No new logic difference.**

## Per-export notes

- **is_ident** (`0x100094b50` vs `0x1000979f0`) - fully identical after address normalization;
  the 12 raw lines are callee symbol numbers and one address comment. Consumes the same
  `str2reg`/`is_parser`-style chain as the stored ida.dll evidence.
- **is_in_nlist** (`0x1001341b0` vs `0x100141490`) - same predicate, different code shape. ida.dll
  inlines the node lookup: tree find via `FUNC(root + 0x30, &node, &key)`, end-sentinel test
  against `root + 0x38` returning `0xffffff00`, else
  `CONCAT31(val >> 8, val != -1)` (declared `undefined4`). ida32 keeps the call
  `func_0x000100145080(root, param_1)` and returns `iVar2 != -1` (declared `bool`). The low
  byte - the predicate the SDK's `bool is_in_nlist(ea_t)` uses - is `val != -1` in both; the
  extra high bits in ida.dll are artifacts of the inlined expression. Kernel object `+0x6a0` vs
  `+0x5e0`. Inlining only, no logic change.
- **is_invsign** (`0x10007a8c0` vs `0x10007d1b0`) - same RB-tree walk, same `0x600` flag gate,
  same `& 0xf`-style dispatch on the found node. Width only: EA `param_1` `uint` vs
  `ulonglong`; kernel `+0x5a8` vs `+0x668` (standard `-0xc0`); tree root `+0x4b8` vs `+0x4e8`;
  node key 4-byte at `+0x1c` vs `plVar3[4]` (8-byte at `+0x20`); flags `plVar5+4` vs `plVar5+5`
  (same member after the wider key).
- **is_lzero** (`0x10007a920` vs `0x10007d210`) - same body: same `getinf_flag(0x2c, 0x80)`,
  same `0x1c000/0x4000` mode test with the `10/0/0x10` expected-value ladder, same three kernel
  calls, same RB-tree lookup and same `param_2 & 0xf` switch (`0`, `1`, `0xf` paths) returning
  the same expression. Width only: EA `param_1` `uint` vs `ulonglong`; kernel `+0x5a8` vs
  `+0x668`; the mode dword at `+0x368` vs `+0x410` (layout); tree root `+0x4b8` vs `+0x4e8`;
  node key 4-byte at `+0x1c` vs 8-byte at `+0x20`; flags `+0x20` vs `+0x28`; local EA temporaries
  `uint` vs `ulonglong`; decompiler variable numbering only otherwise.
- **is_main_thread** (`0x1003aa7a0` vs `0x1003b97c0`) - line-for-line identical body: same
  lazy init (allocate 0x10, store `-1` + `GetCurrentThreadId()`, init critical section), same
  `GetCurrentThreadId()` compare against `*(int *)(puVar1 + 1)`. Only the two data-global
  addresses differ (`puRam...101fe6558` vs `puRam...101fcb668`, and the cached critical-section
  global) - data layout, not code.
- **is_manual_insn** (`0x1001de0f0` vs `0x1001e7790`) - identical after address normalization:
  same `get_aflags()`-style call, same `CONCAT31((uint3)(uVar1 >> 0xd), (char)(uVar1 >> 5)) &
  0xffffff01` expression.
- **is_name_defined_locally** (`0x100094c80` vs `0x100097b20`) - same single forwarding call;
  only the last three parameters are `undefined4` (EA-sized) in ida32 vs `undefined8` in
  ida.dll and the kernel slot is `+0x5a8` vs `+0x668`.
- **is_numop** (`0x10007abd0` vs `0x10007d4c0`) - byte-identical decompile (0 raw diff lines);
  both are the same two-test predicate over the operand type.

## Cross-export note

No logic difference was found in any of the eight. Four pairs are code-identical after address
normalization (`is_ident`, `is_main_thread`, `is_manual_insn`, `is_numop`), one is inlining-only
(`is_in_nlist`) and three show only the standard width effects (`is_invsign`, `is_lzero`,
`is_name_defined_locally`; 124 normalized diff lines). The logic-differing set stays at seven
exports (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 162+ rounds,
1,251+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w155\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work\*.diff.txt`, `work\diff-summary.json`, `work\diff_pairs.py`,
`work\provenance.json`, `work\select.py`, `work\survivors.json`, `work\picks.json`,
`work\import.bat`, `work\decompile.bat`, import/decompile logs, Ghidra project `proj\ida32w155`.
ida.dll twins also exist as `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.

[done] eight exports (is_ident, is_in_nlist, is_invsign, is_lzero, is_main_thread, is_manual_insn, is_name_defined_locally, is_numop) compared: four identical, one inlining-only, three width-only; 164 raw / 124 normalized diff lines, no new logic difference
