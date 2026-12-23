# ida32-w64 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w64 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w64/ghidra` (`ida32w64`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w64/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w64/work/diffs/` (driver `work/diff_pairs.py`, results in `work/diff-results.json`).
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000`
in this project (the same convention as the report).

Selection: took the 1,896 names in `ida32-dll-exports.txt`, kept those with a named ida.dll
evidence file in `dll-decomp`, and removed every name appearing as a whole token in any
`ida32*` findings file in `ida-re/evidence` (the conservative already-compared list, 631 names
detected, wider than the 531 counted comparisons). The eight chosen names were then
re-verified against the report: `get_ash`, `set_dbgmem_source`, `get_idainfo_by_type`,
`netnode_qhashstr`, `netnode_supdel_all`, `create_undo_point`, `qstrrchr` and
`del_jumptable_info` have no ida32 comparison section (their only report mentions are
ida.dll-only documentation, e.g. `get_ash` in F42-adjacent lists and `netnode_supdel_all` in
F247), and none is one of the seven known logic-differing exports (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`).

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000,
canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of the
un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, 32/64-bit shift masks). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| get_ash | 0x10009c250 | 0x10009f3e0 | 4 | 4 | 4 | WIDTH-ONLY |
| set_dbgmem_source | 0x1000bd380 | 0x1000c0c20 | 68 | 60 | 60 | WIDTH-ONLY |
| get_idainfo_by_type | 0x100265580 | 0x1002710f0 | 4 | 4 | 4 | WIDTH-ONLY |
| netnode_qhashstr | 0x1003568f0 | 0x100364420 | 6 | 6 | 4 | WIDTH-ONLY |
| netnode_supdel_all | 0x100356a70 | 0x1003645b0 | 28 | 20 | 18 | WIDTH-ONLY |
| create_undo_point | 0x100108ab0 | 0x10010eb90 | 24 | 4 | 4 | WIDTH-ONLY |
| qstrrchr | 0x100416a30 | 0x100425990 | 2 | 2 | 2 | IDENTICAL (comment-only) |
| del_jumptable_info | 0x1001dd9d0 | 0x1001e6f90 | 66 | 56 | 54 | WIDTH-ONLY |

Totals: 202 raw diff lines, 156 after address normalization, 150 after width unification.
Seven of the eight are width-only and one is fully identical; no new logic difference was
found. Running total: 531 + 8 = 539 unique ida32.dll exports directly compared (the
coordinator's bookkeeping is authoritative for the report).

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_get_ash_10009f3e0.c`, `dll_set_dbgmem_source_1000c0c20.c`,
`dll_get_idainfo_by_type_1002710f0.c`, `dll_netnode_qhashstr_100364420.c`,
`dll_netnode_supdel_all_1003645b0.c`, `dll_create_undo_point_10010eb90.c`,
`dll_qstrrchr_100425990.c`, `dll_del_jumptable_info_1001e6f90.c`.

## Per-function notes

### get_ash (ida32 0x10009c250 vs ida 0x10009f3e0) - WIDTH-ONLY
4 residual lines: the engine context global is relocated and the address-space handle sits at
+0x368 in ida32 vs +0x410 in ida64 (+0xa8, pointer-sized growth of the context struct). Same
single `return ctx + slot` body.

### set_dbgmem_source (ida32 0x1000bd380 vs ida 0x1000c0c20) - WIDTH-ONLY
60 residual lines, all one qword-index shift: every member access moves by one slot
(`[0x50]`->`[0x51]` ... `[0x58]`->`[0x59]`, `[0x5a]`->`[0x5b]`, `[0x5c]`->`[0x5d]`, `[0x5d]`->`[0x5e]`,
`[99]`->`[100]`) because one pointer-sized field was added to the debug-memory source object;
byte fields +0x29c/+0x29d -> +0x2a4/+0x2a5 (+8); a tree-free size argument is 0x28 vs 0x38
(pointer-sized node growth); BADADDR is written as 0xffffffff vs -1; kernel slots
+0x5a8/+0x658 -> +0x668/+0x718. Control flow, branch tests and call sequence are identical.

### get_idainfo_by_type (ida32 0x100265580 vs ida 0x1002710f0) - WIDTH-ONLY
4 residual lines: kernel slot +0x5a8 -> +0x668; same single forward call with the same five
arguments.

### netnode_qhashstr (ida32 0x1003568f0 vs ida 0x100364420) - WIDTH-ONLY
4 residual lines: the first parameter is a netnode number, `undefined4` in ida32 vs
`undefined8` in ida64, and the netnode manager slot is +0x5e8 vs +0x6a8. Same one-call wrapper.

### netnode_supdel_all (ida32 0x100356a70 vs ida 0x1003645b0) - WIDTH-ONLY
18 residual lines: the netnode request key is built at +0x2d (ida32) vs +0x35 (ida64); key
length is 6 (2-byte length + 4-byte node number, written with an inline `bswap`) vs 10
(2 + 8-byte node number through the 64-bit conversion helper); the tag byte is at +0x34 vs
+0x40; the kernel journal flag is read at +0x1744 vs +0x1764. The journal branch
(`must_journal`, 3-zeroed locals, journal callback on success, free of the packet) and the
manager call are identical.

### create_undo_point (ida32 0x100108ab0 vs ida 0x10010eb90) - WIDTH-ONLY
4 residual lines: only the kernel slot +0x658 -> +0x718; the undo-point body, the
journal-availability tests and both early-exit paths are textually identical.

### qstrrchr (ida32 0x100416a30 vs ida 0x100425990) - IDENTICAL
The only differing line is the Ghidra plate comment (function address and instruction count
1440 vs 1441); the wide-string reverse-search loop is identical.

### del_jumptable_info (ida32 0x1001dd9d0 vs ida 0x1001e6f90) - WIDTH-ONLY
54 residual lines. The export itself is a thunk: `netnode_supdel(ea2node(ea), 4, 0x53)`
(asm: `MOV EDX,0x4; MOV R8D,0x53; JMP` the netnode helper - ida32 0x100356a50, ida64
0x100364590), and the decompiler inlines that helper, so the diff is the `netnode_supdel`
width pattern documented above for `netnode_supdel_all`: key 6+4 vs 10+8, tag byte position,
kernel flag +0x1744 vs +0x1764, inline bswap vs conversion helper. The 64-bit build also
carries a 2-byte key-length overflow guard (`abort(); swi(3)`) around its runtime-computed
length, which ida32 lacks because its length is a compile-time constant. The apparent
failure-return difference (0 vs BADADDR) is a partial-register artifact, not logic: both
standalone helpers return an undefined low byte on the `param_1 == BADADDR` path
(ida32 masks `param_2`, ida64 masks the incoming RAX - see
`zerg-work/ida32-w64/out/helpers/dll_0x100356a50_100356a50_ida32.dll.c` and
`dll_0x100364590_100364590_ida.dll.c`).
