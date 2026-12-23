# ida32-w44: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w44 (swarm worker under the coordinator). Scope: eight core exports not compared in
any earlier round: `add_mapping`, `add_regvar`, `addr_from_tag`, `apply_named_type`,
`auto_apply_type`, `begin_type_updating`, `build_stkvar_xrefs`, `calc_arglocs`.

Selection was verified before use: each name is present in `ida32-dll-exports.txt`, each has an
exact-name ida.dll evidence file in `dll-decomp/`, and none appears in any `ida32-*findings.md` or
`ida-w*-findings.md` (checked against the derived compared set, plus the coordinator-only rounds
F42/F124/F132/F140/F177/F332/F372/F381/F384/F385).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w44\proj\ida32w44`, ONE import
   each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, 8 GB heap via `MAXMEM=8G`, JDK 25).
2. One `-process`/import run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize.py`, same rule family as earlier rounds: image addresses
   `0x1XXXXXXXX`, long hex constants, metadata-comment address+instruction-count lines,
   `FUN/LAB/UNK/SUB/DAT/Ram/lRam` symbol names, `param_N`, stack locals (`*StackX_*`), decompiler
   temp names (`*VarN`) -> placeholders; whitespace collapsed, empty lines dropped, line structure
   kept). "Diff lines" = +/- lines excluding diff headers.
4. Provenance: 7 of the 8 fresh ida.dll decompilations are byte-identical after normalization to
   the stored `dll-decomp` evidence files; `add_mapping` differs only in one call display
   (`auto_mark_range` in the stored file vs `FUNCREF` in the fresh no-analysis import) - same
   target, no semantic difference.
5. Auxiliary callee decompiles (`aux32/`, `aux64/`) adjudicate `auto_apply_type`'s largest diff.

## Summary

| export | ida32.dll address | ida.dll address | non-empty lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `add_mapping` | `0x10017e140` | `0x1001857d0` | 34 / 34 | 26 | width only |
| `add_regvar` | `0x10024d120` | `0x1002582c0` | 9 / 9 | 4 | width only |
| `addr_from_tag` | `0x10009cac0` | `0x10009fcb0` | 16 / 22 | 10 | width only |
| `apply_named_type` | `0x100264d60` | `0x100270880` | 63 / 63 | 4 | width only |
| `auto_apply_type` | `0x1000ecd70` | `0x1000f16f0` | 47 / 54 | 43 | width only (64-bit EA clamp - see below) |
| `begin_type_updating` | `0x10002b230` | `0x10002b380` | 23 / 23 | 0 | identical (ICF alias) |
| `build_stkvar_xrefs` | `0x1000b16e0` | `0x1000b4a80` | 7 / 7 | 4 | width only |
| `calc_arglocs` | `0x100282cd0` | `0x10028e9b0` | 34 / 34 | 0 | identical |

No export shows a behavior logic difference. 91 normalized diff lines total. Running total: 381
ida32.dll exports compared across all rounds; the logic-differing set is still six
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`).

## Per-function evidence

### add_mapping (ida32 0x10017e140, ida.dll 0x1001857d0) - 26 diff lines
- Parameter/local types widen (`uint` -> `ulonglong`, `int` -> `longlong`, `uint *` ->
  `ulonglong *`); same control flow (mapping-range loop, `while` walk, success return 1).
- Kernel context global `+0x5a8` vs `+0x668` (the known `-0xc0` shift); mapping-tree member
  `+0xee` vs `+0xfc` (pointer-size struct growth).
- Same three calls in the same order.

### add_regvar (ida32 0x10024d120, ida.dll 0x1002582c0) - 4 diff lines
- Three EA parameters are `undefined4` in ida32 vs `undefined8` in ida.dll; kernel global
  `+0x5a8` vs `+0x668`. Single forwarded call, same argument order.

### addr_from_tag (ida32 0x10009cac0, ida.dll 0x10009fcb0) - 10 diff lines
- One 8-byte stack copy in ida32 (`*(undefined8 *)(param_2 + 2)`) becomes four 4-byte copies in
  ida.dll (`+2/+6/10/0xe`): the address/tag fields are pointer-sized, so the 64-bit build copies
  four of them. `qsscanf` call and stack-cookie check are identical.

### apply_named_type (ida32 0x100264d60, ida.dll 0x100270880) - 4 diff lines
- First parameter `int` vs `longlong`; kernel global `+0x5a8` vs `+0x668`. Every tinfo
  get/set/clear call and the `0x2d` property check are identical.

### auto_apply_type (ida32 0x1000ecd70, ida.dll 0x1000f16f0) - 43 diff lines
- Kernel global `+0x5a8` vs `+0x668`; type-system member `+0x520` vs `+0x5e0`; netnode field
  `+0x2c` vs `+7` pointers (0x38) - pointer width.
- The 64-bit build has an extra clamp block before the range swap:
  `lVar7 = plVar1[3]; param_1 <= *(ulonglong *)(lVar7 + 0x10)` then
  `uVar5 = 0x100000000; if (*(int *)(lVar7 + 0x18) == 8) uVar5 = MAXEA;` -
  i.e. it clamps `param_1 + 1` to `max_ea` depending on the IDB address size. This is an
  address-size consequence: ida32.dll only ever supports 32-bit addresses. The boundary
  `param_1 == 0xffffffff` where the two builds would differ is excluded by the outer
  `param_1 != BADADDR` guard, so no reachable behavior change.
- Aux callees `FUN_1000ea6f0` (ida32) and `FUN_1000ef140` (ida.dll) are structural twins
  (same RB-tree walk, erase and reinsert); their differences are 32-bit packed EA arguments
  (`CONCAT44`) vs separate 64-bit EA/pointer arguments and pointer-size member offsets. The
  "extra third argument" at the call site is incomplete prototype recovery in the no-analysis
  import, not a semantic difference.

### begin_type_updating (ida32 0x10002b230, ida.dll 0x10002b380) - 0 diff lines
- Both exports resolve to the shared `_guard_check_icall` stub (ICF-folded with 17 other
  exports listed in the metadata comment); the body is `return;` in both builds.
- The only raw difference is the metadata comment (address and per-name instruction counts,
  +1 in the 64-bit build), which the normalization removes.

### build_stkvar_xrefs (ida32 0x1000b16e0, ida.dll 0x1000b4a80) - 4 diff lines
- Parameters 3/4 `undefined4` vs `undefined8`; kernel global `+0x5a8` vs `+0x668`. Single
  forwarded call, same order.

### calc_arglocs (ida32 0x100282cd0, ida.dll 0x10028e9b0) - 0 diff lines
- Fully identical after normalization (same calls, same control flow, same constants).

## Artifacts

- Project: `C:\Users\palaa\code\zerg-work\ida32-w44\proj\ida32w44`
- Decompiles: `decomp32/`, `decomp64/`; aux callees `aux32/`, `aux64/`
- Normalizer/diff driver: `normalize.py`, `diffall.py`; full diff: `diff-report.txt`
- Provenance check: `provenance.py`
