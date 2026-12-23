# ida32-w60 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w60 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w60/ghidra` (`ida32w60`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w60/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w60/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000`.

Selection: I intersected the 1,896 names in `ida32-dll-exports.txt` with the ida.dll twins that have
a `dll-decomp` evidence file (1,787 names), removed every name mentioned as an exact token in any
`ida32*finding*.md` file (the already-compared list), and removed every name backticked in the report
or appearing within 400 characters of an `ida32` mention there. All eight chosen names are clear of
the 499-export compared list; none is in the six-export logic-differing set (init_database,
save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name). My fresh ida.dll
decompiles resolved to exactly the addresses recorded in the evidence file names for all eight.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000,
canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of the
un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, `CONCAT`, `& 0xffffffff`). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| metadata_visitor_t__visit | 0x10038ad00 | 0x100399a00 | 335 | 97 | 97 | WIDTH-ONLY |
| value_repr_t__print_ | 0x1001811a0 | 0x1001888c0 | 246 | 30 | 30 | WIDTH-ONLY |
| print_strlit_type | 0x10002d4c0 | 0x10002d600 | 104 | 0 | 0 | IDENTICAL |
| op_based_stroff | 0x10007b390 | 0x10007dce0 | 387 | 49 | 47 | WIDTH-ONLY |
| parse_dbgopts | 0x1003b1b70 | 0x1003c0b90 | 72 | 2 | 2 | WIDTH-ONLY |
| set_target_assembler | 0x1000a1c50 | 0x1000a4f50 | 116 | 8 | 4 | WIDTH-ONLY |
| optimize_argloc | 0x1002834d0 | 0x10028f1b0 | 43 | 9 | 9 | WIDTH-ONLY |
| navstack_t_get_all_current | 0x1000fe2c0 | 0x100103f90 | 44 | 4 | 2 | WIDTH-ONLY |

Totals: 1,347 raw diff lines, 199 after address normalization, 191 after width unification.
No new logic difference. Running total: 499 + 8 = 507 unique ida32.dll core exports compared; the
six-export logic-differing set is unchanged.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_metadata_visitor_t__visit_100399a00.c`, `dll_value_repr_t__print__1001888c0.c`,
`dll_print_strlit_type_10002d600.c`, `dll_op_based_stroff_10007dce0.c`,
`dll_parse_dbgopts_1003c0b90.c`, `dll_set_target_assembler_1000a4f50.c`,
`dll_optimize_argloc_10028f1b0.c`, `dll_navstack_t_get_all_current_100103f90.c`.
Canonical cross-check: my fresh ida.dll decompiles are normalized-identical to the recorded evidence
for five of the eight. The other three differ only in callee symbol naming - the evidence renders
`get_custom_data_type`/`get_custom_data_format`/`qfree` (value_repr_t__print_),
`get_encoding_name`/`get_default_encoding_idx` (print_strlit_type) and
`cleanup_argloc` (optimize_argloc) where my fresh decompile shows `func_0x...` at the same call
sites with the same arguments - no code difference.

## Per-function notes

### metadata_visitor_t__visit (ida32 0x10038ad00 vs ida 0x100399a00) - WIDTH-ONLY
97 residual lines. Same 12-case dispatch (cases 0/1/2, 3/4, 5/6, 7, 8, 9) calling
`extract_*_from_metadata` and the visitor vtable slots +0x18/+0x20/+0x28/+0x30/+0x38, with the same
merge-handler teardown loops. Residuals are layout and naming: metadata element stride 0x450 ->
0x890 (the 64-bit element adds 0x440), the sub-record cleanup strides 0x118 -> 0x1a0 and
0x20/0x38/0x60/0x70 field offsets scaling, stack buffer 3336 -> 2216 bytes, the stack-cookie global,
the element-count threshold `3 < n` -> `1 < n` (tracks the doubled element size, same byte budget),
and decompiler local-name swaps between adjacent registers (`uStack_XX`/`lStack_XX`,
`uVar_XX`/`lVar_XX`) with identical operations. The case-9 frame-desc init `0xffffffff00000000`
is one 8-byte store in ida32 but two 4-byte stores (0, -1) in ida.dll - the same 8 bytes - followed
by the same `& 0xffffffffffff0000` mask and zeroing.

### value_repr_t__print_ (ida32 0x1001811a0 vs ida 0x1001888c0) - WIDTH-ONLY
30 residual lines. `value_repr_t` member indexing shifts (param_1[3] -> [5], [4] -> [6],
+0x1c -> +0x2c) because each member doubles to 8 bytes; `(uint)param_1[1] != 0` becomes a plain
64-bit null test on the wider member. Same 0xf low-nibble dispatch, same bit-0xc test, same
`& 0xf0` cases 0x10/0x20/0x30/0, same `qvector_reserve(...,0x18)` vector element, same 0xffffffff
sentinel. One hunk prints the type name via `get_numbered_type_name(0, *(uint *)(param_1+0xc))` in
ida32 vs `(uint)param_1[2]` in ida.dll - the same field read 4 vs 8 bytes wide.

### print_strlit_type (ida32 0x10002d4c0 vs ida 0x10002d600) - IDENTICAL
0 changed lines after address normalization (338 lines each; the 104 raw lines are callee
addresses, global addresses and plate comments).

### op_based_stroff (ida32 0x10007b390 vs ida 0x10007dce0) - WIDTH-ONLY
49/47 residual lines. The ea parameter is `uint` in ida32 and `longlong` in ida.dll (sign test
`-1 < (int)param_3` vs `-1 < param_3`); kernel base 0x5a8 -> 0x668; `udm_t` stride 0x80 -> 0x90 and
the member's tinfo field reached at `lVar*0x80 + ... + 0x40` vs `puVar+8` on the 0x90 record; the
tinfo-id vector element is 4 -> 8 bytes (`qvector_reserve(...,4)` vs `(...,8)`, 4- vs 8-byte store);
local qword buffer 12 -> 14 entries. Same flow: `get_flags` 0x600/0xf0000000 checks,
`get_tinfo_details(...,0xd,...)`, `udt_type_data_t__find_member(...,0x1000000)`, `interr` path,
`clear_tinfo_t`.

### parse_dbgopts (ida32 0x1003b1b70 vs ida 0x1003c0b90) - WIDTH-ONLY
2 residual lines: only the stack-cookie global address. Both bodies are the same
`qstrncpy(...,0x400)` / argv walk.

### set_target_assembler (ida32 0x1000a1c50 vs ida 0x1000a4f50) - WIDTH-ONLY
8/4 residual lines: kernel base 0x5a8 -> 0x668 plus local variable widths
(`uint`/`undefined4` -> `ulonglong`/`undefined8`).

### optimize_argloc (ida32 0x1002834d0 vs ida 0x10028f1b0) - WIDTH-ONLY
9 residual lines: kernel base 0x5a8 -> 0x668, and the argloc value field is 4 vs 8 bytes wide -
`piVar[2]` compare/store becomes `*(longlong *)(piVar+2)` (same record, same `piVar+6` stride,
same `*ushort` at +0x12). Same 0xffff bound test and same `*param_1 = 1` result path.

### navstack_t_get_all_current (ida32 0x1000fe2c0 vs ida 0x100103f90) - WIDTH-ONLY
4/2 residual lines: the output parameter is `undefined4 *` in ida32 vs `undefined8 *` in ida.dll
(ea-sized item) and the kernel base 0x5a8 -> 0x668. Same stack walk and same callback.
