# ida32-w57 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w57 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w57/ghidra` (`ida32w57`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w57/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w57/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs, image base `0x100000000`.

Selection: I intersected the 1,896 names in `ida32-dll-exports.txt` with the ida.dll twins that have
`dll-decomp` evidence (1,772 names), then removed every name mentioned as an exact token in any of
the 61 `ida32*finding*.md` files (the already-compared list, 1,237 names remained) and checked each
chosen name's report occurrences to confirm they are ida.dll-side documentation (F152, F278 etc.),
not ida32 comparisons. All eight are clear of the 475-export compared list.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >=
0x100000000, canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`,
`code_r0x`, `func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of
the un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, `CONCAT`, `& 0xffffffff`). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| add_til | 0x100264ad0 | 0x1002705e0 | 44 | 12 | 12 | WIDTH-ONLY |
| atoea | 0x101920940 | 0x101938470 | 12 | 2 | 0 | WIDTH-ONLY |
| btoa_width | 0x1000a72f0 | 0x1000aa7a0 | 58 | 20 | 20 | WIDTH-ONLY |
| calc_crc32 | 0x1003bcca0 | 0x1003cbcb0 | 102 | 0 | 0 | IDENTICAL |
| cfgopt_t__apply | 0x10030af90 | 0x1003186a0 | 2 | 0 | 0 | IDENTICAL |
| insn_create_op_data | 0x1000bb120 | 0x1000be820 | 90 | 28 | 26 | WIDTH-ONLY |
| parse_decls_with_parser | 0x1002a8780 | 0x1002b4300 | 6 | 2 | 2 | WIDTH-ONLY |
| read_config | 0x10030b5c0 | 0x100318cd0 | 18 | 0 | 0 | IDENTICAL |

Totals: 332 raw diff lines, 64 after address normalization, 60 after width unification.
No new logic difference. Running total: 475 + 8 = 483 unique ida32.dll core exports compared; the
six-export logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name) is unchanged.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_add_til_1002705e0.c`, `dll_atoea_101938470.c`, `dll_btoa_width_1000aa7a0.c`,
`dll_calc_crc32_1003cbcb0.c`, `dll_cfgopt_t__apply_1003186a0.c`,
`dll_insn_create_op_data_1000be820.c`, `dll_parse_decls_with_parser_1002b4300.c`,
`dll_read_config_100318cd0.c`.
Canonical cross-check: my fresh ida.dll decompiles are body-identical to all 8 recorded evidence
files (0 differing lines each), so the comparison is against the same code the report documents.

## Per-function notes

### add_til (ida32 0x100264ad0 vs ida 0x1002705e0) - WIDTH-ONLY
Kernel core object base shift 0x5a8 -> 0x668 twice (the TIL manager pointer read off the database
core); the UI-callback global (0x101fc2bc0 vs 0x101fddab8 - the same callback the report's ida.dll
entry names at 0x101fddab8) is invoked with (0, BADADDR), 0xffffffff vs 0xffffffffffffffff. Same
`add_base_tils(&ptr, *(manager+8), 0, name, 1)` call, same load-message path, same two callback
branches and goto.

### atoea (ida32 0x101920940 vs ida 0x101938470) - WIDTH-ONLY
Only the first parameter type: `int *` -> `longlong *` (the ea_t out-parameter, 4 -> 8 bytes); the
body is otherwise line-for-line identical (diffW 0; the one residual callee name FUN_10191f5b0 vs
FUN_101936fe0 is an internal helper address, same call).

### btoa_width (ida32 0x1000a72f0 vs ida 0x1000aa7a0) - WIDTH-ONLY
Kernel base shift 0x5a8 -> 0x668 and address-space context fields 0x10c -> 0x114, 0x350 -> 0x3f8,
0x358 -> 0x400, 0x368 -> 0x410 (each member one pointer/ea wider). The formatting decision tree
(prefix checks, segment-relative flag masks 0x10/0xe00/0x3000/0xe0000/0x1c000, fallback lengths)
is identical.

### calc_crc32 (ida32 0x1003bcca0 vs ida 0x1003cbcb0) - IDENTICAL
0 changed lines after address normalization (102 raw lines are callee/global addresses). Same
table-driven CRC32 with the 256-entry dword table; the report documents the ida.dll side at
0x1003cbcb0.

### cfgopt_t__apply (ida32 0x10030af90 vs ida 0x1003186a0) - IDENTICAL
Trivial 3-argument wrapper: `cfgopt_t__apply3(param_1, 0, param_2, param_3, 0)` in both (8 lines).

### insn_create_op_data (ida32 0x1000bb120 vs ida 0x1000be820) - WIDTH-ONLY
All 28 diffA lines are width/calling-convention artifacts: param_2 `int` -> ea_t (`ulonglong`);
BADADDR `-1` -> `0xffffffffffffffff`; the insn_t ea field at `+8` (4 bytes) -> `+0x10` (8 bytes,
which also shifts the `+ param_3` arithmetic to longlong); kernel base 0x5a8 -> 0x668; callee result
`int` -> `longlong` (`iVar4`/`lVar7`, the `(int)` cast and `(uint)` truncation of the difference);
the 32-bit return-pair artifacts (`CONCAT44(uVar9,0xffffffff)` vs `0xffffffffffffffff`, the
`ppuVar8 = &puStack_50` temp and `uVar9 = ... >> 0x20`). Same calls (FUN_10008bb10/FUN_10008e860,
FUN_10006bbf0/FUN_10006d8f0, FUN_1001d11d0/FUN_1001da070, is_spec_ea, get_dtype_flag,
FUN_1000b5830/FUN_1000b90f0, FUN_1000b6190/FUN_1000b9a90, FUN_10006c030/FUN_10006dd90,
FUN_100066760/FUN_100068080, FUN_1000681b0/FUN_100069bf0) and the same control flow.

### parse_decls_with_parser (ida32 0x1002a8780 vs ida 0x1002b4300) - WIDTH-ONLY
Kernel base shift 0x680 -> 0x740 for the mutex-guarded parser pointer; same `qmutex_lock` and
same remainder.

### read_config (ida32 0x10030b5c0 vs ida 0x100318cd0) - IDENTICAL
47 lines each; 18 raw diff lines are address/callee naming only, 0 after normalization. Same
lex_init_string loop, same error path (`qstrerror` + FUN_10030ad20), same cleanup.
