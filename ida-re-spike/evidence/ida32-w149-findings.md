# ida32-w149: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w149` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*` findings file: `ida32-w14-findings.md`
(F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md` (F756),
`ida32-w142-findings.md` (F757), `ida32-w143-findings.md`, `ida32-w144-findings.md`,
`ida32-w145-findings.md`, `ida32-w146-findings.md` and `ida32-w148-findings.md`. The concurrent
`ida32-w147` (names round) had no findings file yet, so every export whose name contains `name`
was excluded outright, and its eight decompiled picks were read from its workspace and excluded
explicitly: `reset_dirtree`, `retrieve_custom_argloc`, `revert_metadata`, `round_down_power2`,
`score_metadata`, `select_parser_by_srclang`, `set_auto_spd`, `set_custom_data_type_ids`.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (154 files, all `ida32-w14*` files included), the
191 report `### F<n>.` blocks that mention ida32 at all (whole-token search; ida.dll-only
documentation blocks are not a comparison record) and `swarm-board.md`. 1,742 common exports
have exactly one ida.dll evidence file; 356 names survived the whole-token sieve
(`work/select.py`, `work/survivors.json`).

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in
the corpus (`work/addr_check.py`), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w149\proj` (`ida32w149`) with `-noanalysis`,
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
   evidence file. Seven are identical after normalization; `create_tlc_for_til` differs only by
   symbol resolution (`get_idati()` recorded vs `func_0x000100285220()` here; `get_idati` is
   ida.dll export at exactly `0x285220`, checked in the PE export table). Effectively 8/8 from
   the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | normalized | verdict |
|---|---|---|---|---|---|
| `create_std_modmerge_handlers2` | `0x10012b140` | `0x1001319c0` | 10 | 2 | width only (record member `+0x90` vs `+0x8c`) |
| `create_tlc_for_til` | `0x1001201c0` | `0x1001266c0` | 18 | 4 | width only (kernel `+0x668` vs `+0x5a8`, global `+0x658` vs `+0x598`) |
| `create_zip_linput` | `0x1003bc1c0` | `0x1003cb1d0` | 12 | 0 | identical after address normalization |
| `del_encoding` | `0x1001cc5d0` | `0x1001d51c0` | 24 | 2 | width only (kernel `+0x618` vs `+0x558`) |
| `register_custom_callcnv` | `0x100133a40` | `0x100140ca0` | 10 | 2 | width only (kernel `+0x5f8` vs `+0x538`) |
| `register_custom_data_format` | `0x1000a6590` | `0x1000a9a40` | 6 | 4 | width only (record `+0x40` vs `+0x38`, kernel `+0x5f0` vs `+0x530`) |
| `register_custom_fixup` | `0x10009b170` | `0x10009e1b0` | 4 | 2 | width only (kernel `+0x668` vs `+0x5a8`, sub-object `+0x620` vs `+0x560`) |
| `register_loc_converter2` | `0x1000fe800` | `0x1001044d0` | 6 | 0 | identical after address normalization |

Total 90 raw / 16 normalized diff lines. "raw" = +/- lines before normalization of the
`/* 0xADDR ordinal name */` comment and address/symbol placeholders; "normalized" already
includes the address-comment reduction, so it equals the residual count. **No new logic
difference.**

## Per-export notes

- **create_std_modmerge_handlers2** (`0x10012b140` vs `0x1001319c0`) - identical body: same
  merge-handler chain walk (`puVar7 + 6` stride, `param_5` countdown), same
  `FUN(param_1, *(undefined8 *)(puVar7 + -3), uVar6)` constructor and same follow-up
  `FUN(lVar5, param_2, uVar1, (char)uVar3, uVar6, lVar2)`. The only difference is where the
  `param_2` field is stored in the created handler record: `+0x90` in ida.dll vs `+0x8c` in
  ida32.dll - a 4-byte layout shift (pointer-sized member), not a logic change. Distinct export
  from `create_std_modmerge_handlers` (F700): `ida.dll 0x131830` vs `0x1319c0`,
  `ida32.dll 0x12afb0` vs `0x12b140`.
- **create_tlc_for_til** (`0x1001201c0` vs `0x1001266c0`) - identical body: same
  `param_1 == 0` / kernel-based default fetch, same `under_debugger` -> `interr(0xc1e)` +
  `swi(3)` split, same 0x90-byte TLC record init (`puVar2[0x10] = 0`,
  `*(undefined4 *)(puVar2 + 0x11) = 0`), same `FUN(global, puVar2)` and same
  `*(undefined4 *)(puVar2 + 0x11) = *(undefined4 *)(lVar3 + 0x20)` tail. Both differences are
  the standard `-0xc0` 32-bit kernel shift: `+0x668` vs `+0x5a8` and `+0x658` vs `+0x598`.
- **create_zip_linput** (`0x1003bc1c0` vs `0x1003cb1d0`) - fully identical after address
  normalization (66/66 lines); only raw differences are image addresses of globals/strings.
- **del_encoding** (`0x1001cc5d0` vs `0x1001d51c0`) - identical body: same `param_1 < 1`
  early return 0, same encoding-service table fetch, same lookup/erase sequence and same
  return paths. Only the kernel/service global is read at `+0x618` in ida.dll vs `+0x558` in
  ida32.dll (the standard `-0xc0` shift).
- **register_custom_callcnv** (`0x100133a40` vs `0x100140ca0`) - identical body: same
  `""` default for the name, same `param_1 + 0x20 != 0` test selecting `*(char **)(param_1 +
  0x18)`, same registration call and result handling. Only the service global is `+0x5f8` vs
  `+0x538` (`-0xc0`).
- **register_custom_data_format** (`0x1000a6590` vs `0x1000a9a40`) - identical body: same
  `param_1 + 0x40 != 0` guard, same `FUN(service + 0x50, param_1, 0)` registration, same
  `-1` failure test, same `param_1 + 0x20 != 0` -> `_callui(0x5e, iVar1, 1)` and return 1/0.
  Width only: the guarded member is at `+0x40` in ida.dll vs `+0x38` in ida32.dll (a
  pointer-sized member ahead of it) and the service global is `+0x5f0` vs `+0x530` (`-0xc0`).
- **register_custom_fixup** (`0x10009b170` vs `0x10009e1b0`) - identical body: same
  `FUN(..., param_1, 0)` registration, same `uVar2 = uVar1 | 0x8000`, same `(int)uVar1 == -1`
  failure path. Only layout: kernel `+0x668` vs `+0x5a8` and the sub-object vtable slot
  `+0x620` vs `+0x560` (`-0xc0`).
- **register_loc_converter2** (`0x1000fe800` vs `0x1001044d0`) - fully identical after address
  normalization (14/14 lines). Distinct export from `register_loc_converter` (F701):
  `ida.dll 0x104470` vs `0x1044d0`, `ida32.dll 0xfe7a0` vs `0xfe800`.

## Cross-export note

No logic difference was found in any of the eight. Two pairs are code-identical after address
normalization (`create_zip_linput`, `register_loc_converter2`) and six show only the standard
width effects (the `-0xc0` kernel/service shift in five pairs, plus 4-byte record-member shifts
in `create_std_modmerge_handlers2` and `register_custom_data_format`; 16 normalized diff
lines). The logic-differing set stays at seven exports (init_database, save_database,
get_loader_name, init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 156+ rounds,
1,203+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w149\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `scripts/normalize_diff.py`, `work/select.py`,
`work/survivors.json`, `work/addr_check.py`, `work/prov_tlc.py`, `work/import.bat`,
`work/decompile.bat`, import/decompile logs, Ghidra project `proj/ida32w149`. ida.dll twins
also exist as `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (create_std_modmerge_handlers2, create_tlc_for_til, create_zip_linput, del_encoding, register_custom_callcnv, register_custom_data_format, register_custom_fixup, register_loc_converter2) compared: two identical, six width-only; 90 raw / 16 normalized diff lines, no new logic difference
