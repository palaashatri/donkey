# ida32-w62 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w62 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w62/ghidra` (`ida32w62`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w62/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w62/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000`
(ida32.dll and ida.dll both load there in this project).

Selection: intersected the 1,896 names in `ida32-dll-exports.txt` with the 1,772 names that have a
`dll-decomp` evidence file, removed every name that appears in the summary tables of any `ida32*`
findings file in `ida-re/evidence` (the already-compared list, 497 table names), every name that
appears in the report within 400 characters of an `ida32` mention (554 names), and the six
logic-differing names. Each of the eight chosen names was then re-verified: absent from the
already-compared set, absent from the ida32 comparison sections of the report, and not one of
`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`. Their report mentions are ida.dll-only documentation (e.g. compare_arglocs
`0x10028ed80` at line 2296, calc_varglocs `0x10028ecc0` at line 2236, backup_metadata
`0x10037fc40` at line 2159), never an ida32 comparison.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000,
canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of the
un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, 32/64-bit shift masks). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| read_config2 | 0x10030b710 | 0x100318e20 | 76 | 8 | 8 | WIDTH-ONLY |
| compare_arglocs | 0x1002830a0 | 0x10028ed80 | 152 | 146 | 146 | WIDTH-ONLY |
| get_idp_descs | 0x1000a1b70 | 0x1000a4e90 | 46 | 8 | 8 | WIDTH-ONLY |
| add_encoding | 0x1001cc5b0 | 0x1001d51a0 | 26 | 4 | 4 | WIDTH-ONLY |
| backup_metadata | 0x1003705e0 | 0x10037fc40 | 46 | 28 | 28 | WIDTH-ONLY |
| apply_metadata | 0x100370420 | 0x10037fa80 | 61 | 41 | 37 | WIDTH-ONLY |
| calc_varglocs | 0x100282fe0 | 0x10028ecc0 | 6 | 2 | 2 | IDENTICAL |
| get_tinfo_details | 0x1000de130 | 0x1000e1d50 | 18 | 12 | 12 | WIDTH-ONLY |

Totals: 431 raw diff lines, 249 after address normalization, 245 after width unification.
No new logic difference. Running total: 515 + 8 = 523 unique ida32.dll core exports compared;
the six-export logic-differing set is unchanged.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_read_config2_100318e20.c`, `dll_compare_arglocs_10028ed80.c`,
`dll_get_idp_descs_1000a4e90.c`, `dll_add_encoding_1001d51a0.c`,
`dll_backup_metadata_10037fc40.c`, `dll_apply_metadata_10037fa80.c`,
`dll_calc_varglocs_10028ecc0.c`, `dll_get_tinfo_details_1000e1d50.c`.
Provenance check (`work/provenance_check.py`): my fresh ida.dll decompiles are
normalized-identical to the recorded evidence for five of the eight; read_config2,
apply_metadata and compare_arglocs differ only in callee symbol naming (evidence renders
`qfree`/`set_name`/`set_func_cmt`/`get_ph` where my `-noanalysis` decompile shows `FUN` at the
same call sites) - no code difference.

## Per-function notes

### read_config2 (ida32 0x10030b710 vs ida 0x100318e20) - WIDTH-ONLY
8 residual lines. Same 1,493/1,494-instruction config parser. Only the kernel global
(`0x101fc2c48` vs `0x101fddb40`), the stack-canary seed (`_DAT_101f9c240` vs `_DAT_101fb7140`)
and one internal code label re-addressed (`code_r0x10030b78d` vs `code_r0x100318e9d`).
No control-flow, constant or call difference.

### compare_arglocs (ida32 0x1002830a0 vs ida 0x10028ed80) - WIDTH-ONLY
146 residual lines of a 195-instruction function. Address-size driven throughout: the argloc
pointer field is 32-bit in ida32 and 64-bit in ida64, so the case 1/6 comparisons are 32-bit
`SBORROW4` tests vs full 64-bit compares, case 5 reads the second dword at +4 vs the second qword
truncated to int, and the kernel-manager global is +0x5a8 vs +0x668 with one kernel field at
+0x2dc vs +0x384 (the known 0xa8 layout shift). The remainder is decompiler restructuring: the
shared compare tail became explicit `code_r0x...` labels with an `uVar8` result variable. Same
switch cases, same `interr(0x449)` trap, same vtable +0x28 callback dispatch.

### get_idp_descs (ida32 0x1000a1b70 vs ida 0x1000a4e90) - WIDTH-ONLY
8 residual lines. Kernel manager +0x5a8 vs +0x668; the processor-descriptor list pointer sits at
+0x518 in the 32-bit kernel struct vs +0x5d8 in the 64-bit one. Same 658/659 instructions.

### add_encoding (ida32 0x1001cc5b0 vs ida 0x1001d51a0) - WIDTH-ONLY
4 residual lines: only the kernel-manager global and its offset (+0x558 vs +0x618).

### backup_metadata (ida32 0x1003705e0 vs ida 0x10037fc40) - WIDTH-ONLY
28 residual lines, same 84-instruction body. `get_func()` result is held as a 4-byte pointer vs
8-byte pointer, `calc_func_metadata` returns int vs longlong (the `(int)uVar4 != 0` test becomes
`lVar3 != 0`), and `ea2node` returns a 32-bit vs 64-bit node number that is passed on to
`netnode_setblob`. No other change.

### apply_metadata (ida32 0x100370420 vs ida 0x10037fa80) - WIDTH-ONLY
41 address-normalized / 37 width-unified lines, same 57 instructions. Parameter widths differ
(EA `undefined4` vs `undefined8`, flags `uint` vs `ulonglong`), func_t member offsets shift with
the address size (flags +8 -> +0x10, argument count +0x28 -> +0x44), the argument-location array
is walked as 4-byte slots (`lVar3 + uVar5*8` reading `undefined4`) vs 8-byte slots (`*puVar3`,
`puVar3 += 2`), and the `param_3 & 0x10000` bit test is rewritten as `param_3 >> 0x10 & 1`.
Same netnode store and update_func tail.

### calc_varglocs (ida32 0x100282fe0 vs ida 0x10028ecc0) - IDENTICAL
The only 2 residual lines are the Ghidra plate comment (function address). Both decompiles are
147-instruction identical: the same `argloc_t` classification (`& 0xf0 == 0xc0`) and the same
location arithmetic. No width effect at all.

### get_tinfo_details (ida32 0x1000de130 vs ida 0x1000e1d50) - WIDTH-ONLY
12 residual lines. Kernel manager +0x5a8 vs +0x668, the type-service vtable slot +0x640 vs
+0x700, and internal branch-label re-addressing. Same 816/817 instructions, same 0x100 bound
check and `& 0x70 == 0x70` type predicate.
