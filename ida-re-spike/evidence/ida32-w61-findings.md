# ida32-w61 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w61 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w61/ghidra` (`ida32w61`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w61/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w61/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000`
(ida32.dll and ida.dll both load there in this project).

Selection: I intersected the 1,896 names in `ida32-dll-exports.txt` with the ida.dll twins that have
a `dll-decomp` evidence file, removed every name that appears in the summary tables of any
`ida32*` findings file in `ida-re/evidence` (the already-compared list, 491 table names), and
removed every name that appears in the report within 400 characters of an `ida32` mention. All eight
chosen names are clear of the 507-export compared list; none is in the six-export logic-differing
set (init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name).
Candidate names rejected during verification: validate_idb (already compared in the ida32core
round), get_sreg_range and set_database_flag (report mentions near ida32), move_segm, set_fixup,
serialize_tinfo (no ida.dll evidence file). My fresh ida.dll decompiles resolved to exactly the
addresses recorded in the evidence file names for all eight.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000,
canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of the
un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, 32/64-bit shift masks). Every diffA hunk was read by hand, and the two non-obvious
ones (get_fixup_value, get_node_info) were re-checked in raw disassembly with
`work/scripts/DumpAsm.java` (linear sweep, no analysis needed).

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| get_fixup_value | 0x10009ac70 | 0x10009ddb0 | 129 | 129 | 123 | WIDTH-ONLY |
| enum_import_names | 0x1002f6110 | 0x100302ab0 | 24 | 24 | 24 | WIDTH-ONLY |
| get_node_info | 0x1002406e0 | 0x10024bb10 | 105 | 87 | 85 | WIDTH-ONLY |
| get_module_data | 0x10009c320 | 0x10009f4b0 | 8 | 8 | 8 | WIDTH-ONLY |
| create_dirtree | 0x10032def0 | 0x10033b850 | 32 | 22 | 20 | WIDTH-ONLY |
| delinf | 0x1001d8fa0 | 0x1001e2340 | 16 | 10 | 8 | WIDTH-ONLY |
| find_custom_data_type | 0x1000a62f0 | 0x1000a97a0 | 26 | 8 | 8 | WIDTH-ONLY |
| register_custom_data_type | 0x1000a6600 | 0x1000a9ab0 | 4 | 4 | 4 | WIDTH-ONLY |

Totals: 344 raw diff lines, 292 after address normalization, 280 after width unification.
No new logic difference. Running total: 507 + 8 = 515 unique ida32.dll core exports compared;
the six-export logic-differing set is unchanged.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_get_fixup_value_10009ddb0.c`, `dll_enum_import_names_100302ab0.c`,
`dll_get_node_info_10024bb10.c`, `dll_get_module_data_10009f4b0.c`,
`dll_create_dirtree_10033b850.c`, `dll_delinf_1001e2340.c`,
`dll_find_custom_data_type_1000a97a0.c`, `dll_register_custom_data_type_1000a9ab0.c`.
Canonical cross-check (`work/provenance_check.py`): my fresh ida.dll decompiles are
normalized-identical to the recorded evidence for seven of the eight; get_fixup_value differs only
in callee symbol naming - the evidence renders `get_byte`/`get_dword` where my fresh decompile shows
`FUN` at the same call sites with the same arguments - no code difference.

## Per-function notes

### get_fixup_value (ida32 0x10009ac70 vs ida 0x10009ddb0) - WIDTH-ONLY
123 residual lines. Same descriptor lookup (fixup descriptor table at kernel+0x560 in ida32,
kernel+0x620 reached through the +0x668 netnode manager in ida64), same 16-entry short-index table,
same four-way switch on the descriptor's value-size byte (1/2/4/8) and the same shift/mask math.
Residuals are widths only: the shift-mask constants are 0x1f/0x20 in ida32 and 0x3f/0x40 in ida64,
the value arithmetic is 32-bit vs 64-bit, and ida64 masks the callback result with the
address-space mask (`& *(ulonglong *)(node+0x18)+0x10`) where ida32 returns the 32-bit EAX directly
(the mask is a no-op at 32-bit width). The C-level callback argument count differs (ida32
`(lVar7,param_1)` vs ida64 `(lVar8)`) but the raw asm proves this is a decompiler artifact:
ida32 sets `RCX=RBX; EDX=ECX; JMP RAX`, ida64 `RCX=RBX; CALL RAX` with RDX still holding param_1
from the thunk prologue (`MOV RDX,RCX` at 0x10009ddb4) - both callbacks receive the same two
arguments.

### enum_import_names (ida32 0x1002f6110 vs ida 0x100302ab0) - WIDTH-ONLY
24 residual lines. Same import-module enumeration: netnode manager at kernel+0x5a8 vs +0x668,
element index `puVar1 + 0xdc` (dword stride) vs `+0xe7` (qword stride) - the same byte offset - and
the same 0x41-flag iterator call. Residuals: the output slot is `int aiStackX_8[2]` (32-bit) vs
`longlong lStackX_8`, `(longlong)param_1` cast in ida64, and the index variable is `int` vs
`longlong`. The -1 sentinel and the `0 < (int)uVar3` re-tries are identical.

### get_node_info (ida32 0x1002406e0 vs ida 0x10024bb10) - WIDTH-ONLY
85 residual lines (both are wrappers around the real bodies 0x10023da00 / 0x100248cf0, followed
through by the decompiler and re-checked in asm). Same netnode blob read
(`netnode_qgetblob(&buf,1,param_3<<0x10,0x67)`, with the same divide guard producing -1), same
unpack_dd of the first field, same unpack_ds of the blob, same two trailing unpack_dd fields. The
one structural difference is EA-width driven: ida64 calls an internal bitness predicate
(0x1003b6bc0) and then unpacks the node EA with either `unpack_dq` (64-bit db) or `unpack_dd`
(32-bit db), maps the 0xffffffff sentinel to -1, and masks `ea + param_2` with the address-space
mask `*(node+0x18)+0x10`; ida32 always uses `unpack_dd` and needs neither the discriminator nor
the mask because EA is inherently 32-bit. The result field is at +0x14 (dword) in ida32 and +0x18
(qword) in ida64 - struct layout. param_2 is `int` vs `longlong`; the second parameter object field
is +0x20 vs +0x28 (same layout shift).

### get_module_data (ida32 0x10009c320 vs ida 0x10009f4b0) - WIDTH-ONLY
8 residual lines. Byte-for-byte the same function: same +0xa8 bound check, same +0xa0 array base,
same `param_1 * 8` indexing, same zero return. Only the kernel-struct global addresses differ
(0x101fc2c48 vs 0x101fddb40 and +8).

### create_dirtree (ida32 0x10032def0 vs ida 0x10033b850) - WIDTH-ONLY
20 residual lines. Same dirtree construction: kernel-global load, same +0x18 size guard, same
dirtree handle acquisition, same field-by-field zeroing of 0x11 qwords, same vtable install, same
0x67-field init. Layout/width residuals: the allocated object is 0xa0 bytes in ida32 and 0xa8 in
ida64 (one extra pointer slot), the -1 sentinel stored at object+0x13 is 0xffffffff vs
0xffffffffffffffff, and the int field after it is at byte offset 0x9c in ida32 vs 0xa0
(`puVar5 + 0x14`) in ida64. One stack temporary disappears in ida64 - decompiler artifact.

### delinf (ida32 0x1001d8fa0 vs ida 0x1001e2340) - WIDTH-ONLY
8 residual lines. Same inf-record deletion: same guard call, same condition, same 99 bound. The
only differences are width/layout: the cached value is `0xffffffff` vs `0xffffffffffffffff`
(uStack_20, the -1 sentinel), the kernel field read is `*(undefined4 *)(kernel+0x514)` vs
`*(undefined8 *)(kernel+0x5d0)`, and the kernel global is 0x101fc2c48 vs 0x101fddb40.

### find_custom_data_type (ida32 0x1000a62f0 vs ida 0x1000a97a0) - WIDTH-ONLY
8 residual lines. Same custom-data-type search: kernel field at +0x530 (ida32) vs +0x5f0 (ida64)
and the same loop/compare/cleanup structure; the only other diff is the address of an internal
branch label. Both have the identical 438/439-instruction shape.

### register_custom_data_type (ida32 0x1000a6600 vs ida 0x1000a9ab0) - WIDTH-ONLY
4 residual lines. One call: `FUN(*(undefined8 *)(kernel+0x530),param_1,0)` vs
`FUN(*(undefined8 *)(kernel+0x5f0),param_1,0)`. Same -1 check afterwards. Kernel struct offset
shift only.
