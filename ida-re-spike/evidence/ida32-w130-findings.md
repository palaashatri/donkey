# ida32-w130: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w130 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w130/proj/ida32w130`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates were restricted to exports of `ida32-dll-exports.txt` whose names start with
t, u, v, w, x, y or z (139 names; d-g belongs to ida32-w127 and h-m to ida32-w128,
n-s to ida32-w129). The compared set was rebuilt from every `*finding*.md` under
`ida-re/evidence` (including all `ida32-w12*` findings files present at selection time:
w12, w120-w126, w128, w129 - w127 had not produced a findings file yet) plus the swarm
board, with an exact-token boundary regex per candidate (`work/rank_candidates.py`):
13 t-z names have ZERO hits and an ida.dll twin evidence file. Each candidate was then
checked against the report's `### F<n>.` blocks (`work/check_report.py`): six of the 13
occur in no block that mentions ida32 at all. The two vcred names chosen are among the
seven that do appear in an ida32-mentioning block, and every such mention was read and
adjudicated as plain ida.dll documentation, never an ida32-vs-ida comparison:

| export | report mentions | nature |
|---|---|---|
| vcred_reg_set_store_info | L3020, F310 sweep list | ida.dll documentation |
| vcred_do_load_password | L1179, F52 helper list | ida.dll documentation |

None of the eight is in the seven-name logic-differing set (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names
   from each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`): `lRam/puRam/uRam00000001XXXXXXXX`,
   `func_0x...`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1...`, `code_r0x0*1...`,
   `(ram,0x1...)` and bare `0x1...` address literals -> ADDR; 3-line request header
   dropped. "Raw" = body diff before normalization; "Norm" = +/- lines after
   normalization (diff headers excluded).
3. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles were
   re-diffed against the stored `dll-decomp` evidence - 7/8 at 0 residual.
   `vcred_reg_set_store_info` has 2 residual lines that are only a symbol rendering
   (`qfree` vs its unresolved thunk name `func_0x0001003afc60`; `qfree` is exported at
   `0x1003afc60`, cf. `dll-decomp/dll_qfree_1003afc60.c`), same call and arguments.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| tag_strlen | 0x10009d0e0 | 0x1000a0300 | 33 | 31 | width only |
| tag_off | 0x10009ccf0 | 0x10009fee0 | 4 | 2 | identical (address-only) |
| tag_addr | 0x10009cb10 | 0x10009fd00 | 24 | 14 | width only |
| tag_on | 0x10009cd80 | 0x10009ff70 | 4 | 2 | identical (address-only) |
| tag_skipcodes | 0x10009d070 | 0x1000a0290 | 14 | 4 | width only |
| tag_skipcode | 0x10009d020 | 0x1000a0240 | 10 | 4 | width only |
| vcred_reg_set_store_info | 0x100365190 | 0x100374840 | 12 | 2 | identical (address-only) |
| vcred_do_load_password | 0x100364f50 | 0x100374600 | 28 | 2 | identical (address-only) |

Total 129 raw / 61 normalized diff lines; **0 logic differences**.

## Per-export notes

- **tag_strlen** (0x10009d0e0 vs 0x1000a0300) - 91 vs 108 body lines. Line for line the
  same tag-string walker: same tag-type dispatch (0 terminator, 1/2/3/4 codes), same
  `get_utf8_char` path, same `[1] == 0x28` check and the same two 2-byte skips. The only
  structural difference is the hex-EA skip after `\x01(`: bound 8 in ida32 vs 0x10 in
  ida.dll (unrolled by 4 on the 64-bit side, `apbStackX_8[0][1..3] == 0`), i.e. max hex
  digits of a 32-bit vs 64-bit EA - the same pattern already documented for tag_remove
  (F716). The `} while (uVar3 == 2); return` vs `if (...) return; } while(true)` tail is
  the same CFG rendered differently.
- **tag_off** (0x10009ccf0 vs 0x10009fee0) - identical bodies; the only normalized line
  is the intra-body address comment. Same bounds checks with `interr(0x4c9)`,
  `interr(0x206)`, `interr(0x207)` and the `under_debugger` + `swi(3)` fallback, same
  2/param_3/0 packing.
- **tag_addr** (0x10009cb10 vs 0x10009fd00) - `param_2` (the EA) is `undefined4` vs
  `undefined8`, and the `qsnprintf` cap is 9 vs 0x11 (8 vs 16 hex digits + NUL, with the
  matching `auStack_36[14]` vs `[22]` buffer and canary slot +0x28 vs +0x20). Same
  netnode tag header 0x2801, same `qvector_reserve` append path, same canary check.
- **tag_on** (0x10009cd80 vs 0x10009ff70) - identical bodies; only the intra-body
  address comment differs. Same bounds checks and `interr(0x4c9)/interr(0x206)` paths,
  same 1/param_3/0 packing.
- **tag_skipcodes** (0x10009d070 vs 0x1000a0290) - identical except the hex-EA scan bound
  8 vs 0x10 (max hex digits of an EA); same 1..4 code dispatch, same `[1] != '('` path.
- **tag_skipcode** (0x10009d020 vs 0x1000a0240) - identical except the same 8 vs 0x10
  hex-EA scan bound; same code dispatch and `+2`/`+1` returns.
- **vcred_reg_set_store_info** (0x100365190 vs 0x100374840) - identical bodies
  (61 lines each): same registry credential-store sequence, same `RegSetValueExA` on
  `puStack_38[0x123]` with name `+0x50c`, same `RegCloseKey`, same refcount field
  `+0x124` decrement with `ReleaseMutex`/`qmutex_unlock` teardown, same return of the
  cached dword. Only callee/global addresses differ.
- **vcred_do_load_password** (0x100364f50 vs 0x100374600) - identical bodies (57 lines
  each): same early `FUN_X()` cache check returning true, same two qstring setups, same
  vtable call `(**(code **)(*plVar2 + 8))(plVar2,&puStack_30,puVar3,puVar4,&UNK,param_3)`,
  same conditional copy into `param_2` and same two `qfree` cleanups. Only addresses
  differ.

## Contribution to the running total

8 new unique exports (context running total 1,051 -> 1,059). The logic-differing set
stays at seven.

## Evidence

Under `zerg-work/ida32-w130/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diffs/*.diff.txt`, `work/diff-summary.json`, `work/candidates.json`,
`work/rank_candidates.py`, `work/check_report.py`, `work/diff_pairs.py`,
`work/crosscheck64.py`, Ghidra project `proj/ida32w130`.

[done] eight t-z exports (tag_strlen, tag_off, tag_addr, tag_on, tag_skipcodes, tag_skipcode, vcred_reg_set_store_info, vcred_do_load_password) compared: all width-only or identical, 129 raw / 61 normalized diff lines, no new logic difference
