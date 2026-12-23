# ida32-w152: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w152` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*`/`ida32-w15*` findings file:
`ida32-w14-findings.md` (F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md`
(F756), `ida32-w142-findings.md` (F757), `ida32-w143-findings.md`, `ida32-w144-findings.md`,
`ida32-w145-findings.md`, `ida32-w146-findings.md`, `ida32-w147-findings.md` (the concurrent
names round, finished by pick time), `ida32-w148-findings.md`, `ida32-w149-findings.md`,
`ida32-w150-findings.md`, `ida32-w15-findings.md` (F436) and `ida32-w151-findings.md`.
None of the eight picks below appears in any of them.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (157 files), the 193 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record) and `swarm-board.md`. 356 names survived these sieves (`work/select.py`,
`work/survivors.json`); the eight picks are the middle of the sorted survivor list.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in the
corpus (`work/verify.py`), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w152\proj` (`ida32w152`) with `-noanalysis`,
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
| `is_debugger_on` | `0x1000bd2e0` | `0x1000c0b80` | 6 | 2 | width only (kernel `-0xc0`, member `+0x280` vs `+0x288`) |
| `is_defarg` | `0x10007a680` | `0x10007cf30` | 4 | 0 | identical after address normalization (goto label address only) |
| `is_diff_merge_mode` | `0x10012b320` | `0x100131ba0` | 8 | 6 | identical after address normalization (global data addresses only) |
| `is_ea_tryblks` | `0x1002a0530` | `0x1002acce0` | 8 | 2 | width only (EA parameter type `undefined4` vs `undefined8`) |
| `is_fltnum` | `0x10007a750` | `0x10007d000` | 2 | 0 | identical after address normalization |
| `is_forced_operand` | `0x10007a800` | `0x10007d0b0` | 44 | 42 | width only (EA param, kernel `-0xc0`, table stride, 64-bit-only `is_cvt64` EA normalization) |
| `is_func_locked` | `0x100219120` | `0x1002241f0` | 4 | 2 | width only (kernel `-0xc0`, sub-object `+0x538` vs `+0x588`) |
| `is_get_nlist_demangled_name_supported` | `0x10004b6a0` | `0x10004bf30` | 2 | 0 | identical after address normalization |

Total 78 raw / 54 normalized diff lines. **No new logic difference.**

## Per-export notes

- **is_debugger_on** (`0x1000bd2e0` vs `0x1000c0b80`) - identical one-expression body
  (`*(longlong *)(*(longlong *)(kernel + slot) + member) != 0`): kernel `+0x5a8` vs `+0x668`
  (standard `-0xc0`) and the tested member `+0x280` vs `+0x288` (one pointer-sized member ahead).
- **is_defarg** (`0x10007a680` vs `0x10007cf30`) - same shift/mask loop over `param_1 & 0xf << ...`
  with the same two exits; the only raw difference is the shared goto label `code_r0x00010006e8fc`
  vs `code_r0x0001000707ec` (an address).
- **is_diff_merge_mode** (`0x10012b320` vs `0x100131ba0`) - line-for-line identical body: same
  `& 3` test on a global byte, same `0x04/0x05/0x04` byte comparisons, same `1` return and same
  masked return. Only the global variable addresses differ (`bRam.../cRam...` at `0x101fc2dd0`/
  `0x101fc2ef0` vs `0x101fddcc0`/`0x101fddde0` - data layout, not code).
- **is_ea_tryblks** (`0x1002a0530` vs `0x1002acce0`) - same stack tryblk record (identical field
  offsets and initializers, including the `0xffffffff` terminator), same `FUN(...,param_1,param_2,0)`
  call and same `lStack_30 == 0` early return; only the EA parameter type differs
  (`undefined4` vs `undefined8`).
- **is_fltnum** (`0x10007a750` vs `0x10007d000`) - fully identical after address normalization
  (27/27 lines); only the address comment differs.
- **is_forced_operand** (`0x10007a800` vs `0x10007d0b0`) - same double `is_manual` gate, same
  `(param_2 & 0xf) < 8` test, same `netnode_qsupstr(...,0,...,0x53)` and same `0 < len -> 1`
  return. Width only: EA `param_1` `int` vs `ulonglong`; `-1` sentinel 32 vs 64 bit; kernel
  `+0x5a8` vs `+0x668`; the per-operand table read with stride 4 vs 8. ida.dll additionally
  contains the established `is_cvt64` EA-normalization block (matcher field `+0x18 == 4` and
  high dword `-1`/`1` -> mask by `+0x10`), the same 64-bit-only compat guard recorded for
  `get_xrefpos` (ida32-w15) and `is_call_insn` (ida32-w34).
- **is_func_locked** (`0x100219120` vs `0x1002241f0`) - identical body: one `FUN(mgr, param_1)`
  call, `0 < result`. Kernel `+0x5a8` vs `+0x668` (`-0xc0`) and the sub-object `+0x538` vs
  `+0x588` (0x50 = pointer-sized members).
- **is_get_nlist_demangled_name_supported** (`0x10004b6a0` vs `0x10004bf30`) - both are
  `return 1;`; only the address comment differs.

## Cross-export note

No logic difference was found in any of the eight. Four pairs are code-identical after address
normalization (`is_defarg`, `is_diff_merge_mode`, `is_fltnum`,
`is_get_nlist_demangled_name_supported`) and four show only the standard width effects
(`is_debugger_on`, `is_ea_tryblks`, `is_forced_operand`, `is_func_locked`; 54 normalized diff
lines). The logic-differing set stays at seven exports (init_database, save_database,
get_loader_name, init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 159+ rounds,
1,227+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w152\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/diffs/*.diff.txt`, `work/diff-summary.json`,
`work/diff_pairs.py`, `work/provenance.json`, `work/verify.py`, `work/select.py`,
`work/survivors.json`, `work/picks.json`, Ghidra project `proj/ida32w152`. ida.dll twins also
exist as `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (is_debugger_on, is_defarg, is_diff_merge_mode, is_ea_tryblks, is_fltnum, is_forced_operand, is_func_locked, is_get_nlist_demangled_name_supported) compared: four identical, four width-only; 78 raw / 54 normalized diff lines, no new logic difference
