# ida32-w151: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w151` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*`/`ida32-w15*` findings file:
`ida32-w14-findings.md` (F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md`
(F756), `ida32-w142-findings.md` (F757), `ida32-w143-findings.md`, `ida32-w144-findings.md`,
`ida32-w145-findings.md`, `ida32-w146-findings.md`, `ida32-w147-findings.md` (the names round
that may still have been finishing - its file exists and was verified against),
`ida32-w148-findings.md`, `ida32-w149-findings.md`, `ida32-w150-findings.md` and
`ida32-w15-findings.md`. None of their picks overlap this round.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (156 files), the 192 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record) and `swarm-board.md`. 364 names survived (`work/select.py`, `work/survivors.json`).

Each of the eight chosen was re-checked individually (`work/verify8.py`): present in both export
lists, ZERO whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in the
corpus (`work/crosscheck.py`), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w151\proj` (`ida32w151`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
   resolved; no decompile failed.
3. Normalized unified diff (`work/diff_pairs.py`, same rules as the earlier ida32 rounds):
   image addresses (`0x1........`), `(ram,0x1...)`, `FUN_*`/`func_0x*`/`thunk_FUN_*`,
   `uRam/lRam/puRam/...` globals (with optional leading `_`), `_UNK_/_DAT_/_PTR_` data symbols,
   `code_r0x*`/`joined_r0x*`/`LAB_*`/`switchD_`/`caseD_` labels and `local_/in_stack_/extraout_`
   stack temporaries are normalized, and the `/* 0xADDR ordinal name */` address comment is
   reduced to its name. Numbers, hex struct offsets and C types are deliberately kept, so
   width/layout differences stay visible. Full diffs: `work/diffs/*.diff.txt`.
4. Every residual line was adjudicated by reading the surrounding decompiled code (all eight
   pairs have matching line counts 1:1).
5. Provenance (`work/crosscheck.py`): each fresh ida.dll decompile was compared against the
   stored `dll-decomp` evidence - **8/8 byte-identical** (0 residual after normalization), so
   both sides of every diff come from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| `create_hit_counter` | `0x1003b2790` | `0x1003c17b0` | 2 | 0 | identical (unreachable-block warning address only) |
| `create_moddata_diff_source` | `0x1001d8cd0` | `0x1001e2070` | 4 | 2 | width only (EA field at +0x30: 4-byte `0xffffffff` vs 8-byte `-1`) |
| `create_nodeval_diff_source` | `0x10012a890` | `0x100131110` | 2 | 0 | identical (stack-cookie global address only) |
| `create_nodeval_merge_handler2` | `0x10012aaa0` | `0x100131320` | 4 | 2 | width only (handler record store `+0x8c` vs `+0x90`) |
| `create_nodeval_merge_handlers2` | `0x10012ad30` | `0x1001315b0` | 4 | 2 | width only (same `+0x8c` vs `+0x90`) |
| `create_nodeval_vd_merge_handler` | `0x10012ae70` | `0x1001316f0` | 8 | 6 | width only (EA arg 4 vs 8 bytes, stack slot, `+0x8c` vs `+0x90`) |
| `create_single_var_tlc` | `0x100120150` | `0x100126650` | 2 | 0 | identical |
| `del_idc_func` | `0x10033dfa0` | `0x10034b9f0` | 8 | 6 | identical after address normalization (global table names/addresses) |

Total 34 raw / 18 normalized diff lines. **No new logic difference.**

## Per-export notes

- **create_hit_counter** (`0x1003b2790` vs `0x1003c17b0`) - identical body: same
  `func_0x...1726(1)` retry loop, same `func_0x...1744(1)` error test, same `FUN_1003a0cd0()`
  + `swi(3)` fatal path. The only residual is the decompiler comment
  `/* WARNING: Removing unreachable block (ram,0x...15e029e) */` vs `(ram,0x...15ef9ce)` - a
  code address, no instruction differs.
- **create_moddata_diff_source** (`0x1001d8cd0` vs `0x1001e2070`) - identical 0x80-byte
  object initialization: every field index `puVar2[1]`..`puVar2[0xf]` is 1:1 (same vtable store,
  same `switch_dbctx` result at [5], same [7]/[8]/[9]/[10..0xc] zeroing, same conditional
  `FUN(puVar2 + 10, ...)`, same tail reads at `lVar1 + 8/0x18/0x20` and same final init call).
  The single difference is field [6] at `+0x30`: ida32 writes a 4-byte `0xffffffff`
  (`*(undefined4 *)(puVar2 + 6)`), ida.dll writes the full 8-byte `-1` (`puVar2[6]`). That is
  the EA/BADADDR width of the same member, not a logic change.
- **create_nodeval_diff_source** (`0x10012a890` vs `0x100131110`) - identical body: same
  0x60-byte allocation, same `FUN(lStack_38, param_1, param_2, param_3)` constructor, same
  `param_7[7]` vtable callback `+0x20` with the `plVar1 != param_7` argument, same clear and
  same cookie epilogue. The only residual is the stack-cookie global
  `_DAT_101f9c240` vs `_DAT_101fb7140` - the same cookie constant at each build's data address.
- **create_nodeval_merge_handler2** (`0x10012aaa0` vs `0x100131320`) - same signature, same
  `param_8/param_4` precondition with the `*param_1` vtable `+8` test, same `param_6 | 0x4000`
  vs `param_6` select on `param_7`, same constructor and same follow-up call. Only the
  `param_3` store into the created handler record differs: `+0x8c` (ida32) vs `+0x90`
  (ida.dll), a 4-byte layout shift (the same shift already recorded for
  create_std_modmerge_handlers2 in ida32-w149).
- **create_nodeval_merge_handlers2** (`0x10012ad30` vs `0x1001315b0`) - identical loop over
  the 6-dword descriptor array (`puVar6 + 6` stride, `param_6` countdown), same vtable gate,
  same `qvector_reserve(..., 8)` append. Only the same `+0x8c` vs `+0x90` handler-record store.
- **create_nodeval_vd_merge_handler** (`0x10012ae70` vs `0x1001316f0`) - identical structure:
  same OR-chain gate, same vtable `+8` test, same `param_8[7]` callback sequence, same both
  branches clearing `param_8[7]`, same cookie epilogue. Width only: `param_7` and its stack
  copy `uStack_a8` are 4 bytes in ida32 vs 8 in ida.dll (an EA-sized value), plus the same
  `+0x8c` vs `+0x90` handler-record store.
- **create_single_var_tlc** (`0x100120150` vs `0x100126650`) - fully identical: same 0xa8-byte
  allocation, same null test, same 5-argument constructor call and return. Only addresses and
  callee numbers differ.
- **del_idc_func** (`0x10033dfa0` vs `0x10034b9f0`) - identical body: same mutex protect,
  same table base pointer and count, same `func_0x...` string compare, same
  `(entry - base) / 0x28` index, same `*(lVar5 + 0x30) <= index` guard, same
  `puVar1[index * 5 + 1] = 0`, same `goto` and unlock. The differences are symbol naming only:
  the table bound prints as `_DAT_101f4c000` (ida32, a `_DAT_` symbol) vs
  `uRam0000000101f6c2b0` (ida.dll, a `Ram` symbol) - the same global at each build's address
  (the exact artifact already recorded for set_idc_setattr in ida32-w145) - plus the
  `/* WARNING: Globals starting with '_' overlap ... */` comment that only the ida32 output has.

## Cross-export note

No logic difference was found in any of the eight. Four pairs are code-identical after address
normalization (`create_hit_counter`, `create_nodeval_diff_source`, `create_single_var_tlc`,
`del_idc_func`) and four show only the standard width effects (`create_moddata_diff_source`,
`create_nodeval_merge_handler2`, `create_nodeval_merge_handlers2`,
`create_nodeval_vd_merge_handler`; 18 normalized diff lines). The logic-differing set stays at
seven exports (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 158+ rounds,
1,219+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w151\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/diffs/*.diff.txt` (normalized residual diffs),
`work/diff-summary.json`, `work/diff_pairs.py`, `work/crosscheck.py`, `work/crosscheck64.json`,
`work/select.py`, `work/survivors.json`, `work/picks.json`, `work/verify8.py`, Ghidra project
`proj/ida32w151`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c` (8/8 byte-identical to the fresh decompiles).

[done] eight exports (create_hit_counter, create_moddata_diff_source, create_nodeval_diff_source, create_nodeval_merge_handler2, create_nodeval_merge_handlers2, create_nodeval_vd_merge_handler, create_single_var_tlc, del_idc_func) compared: four identical, four width-only; 34 raw / 18 normalized diff lines, no new logic difference
