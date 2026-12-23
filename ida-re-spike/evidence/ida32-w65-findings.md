# ida32-w65 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w65 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w65/ghidra` (`ida32w65`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w65/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w65/work/diffs/` (driver `work/diff_pairs.py`, results in
`work/diff-results.json`), disassembly cross-checks in `work/asm32.txt`,
`work/asm32b.txt`, `work/asm64b.txt`, `work/helper32.txt`, `work/helper64.txt`.
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project (same convention as the report).

Selection: took the 1,896 names in `ida32-dll-exports.txt`, kept only names with an exact
ida.dll evidence file `dll_<name>_<hexaddr>.c` in `dll-decomp` (strict match, so e.g.
`get_named_type` is *not* counted via `dll_get_named_type_tid_...c`), and removed every name
appearing as a whole token in any `ida32*findings*.md` file (conservative token-level union of
69 findings files - a strict superset of the coordinator's 539 compared exports). The eight
chosen names were then re-checked against the report: their only mentions are ida.dll-only
documentation (e.g. `op_seg` in F251, `netnode_copy2` in F245, `del_switch_info` in the F109
list, `set_refinfo` in F299), with no ida32 comparison section, and none is one of the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments,
`(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed
symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `lRam`, ...) and `Stack`/`Var`
local-name suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second pass
unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift masks).
Every diffA hunk was read by hand; the two non-obvious ones were checked in assembly.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| get_prev_func_addr | 0x100218fc0 | 0x1002240d0 | 50 | 50 | 40 | WIDTH-ONLY |
| get_dtype_size | 0x1000baad0 | 0x1000be190 | 6 | 2 | 2 | IDENTICAL (comment-only) |
| get_first_hidden_range | 0x100079d90 | 0x10007c610 | 12 | 12 | 12 | WIDTH-ONLY |
| get_jtable_target | 0x10013af50 | 0x1001484d0 | 60 | 60 | 58 | WIDTH-ONLY |
| del_switch_info | 0x1001dda40 | 0x1001e7000 | 68 | 58 | 56 | WIDTH-ONLY |
| set_refinfo | 0x1000c05a0 | 0x1000c4070 | 24 | 14 | 4 | WIDTH-ONLY |
| netnode_copy2 | 0x100356460 | 0x100363f90 | 6 | 6 | 4 | WIDTH-ONLY |
| op_seg | 0x10007b930 | 0x10007e280 | 14 | 6 | 4 | WIDTH-ONLY |

Totals: 240 raw diff lines, 208 after address normalization, 180 after width unification.
Seven of the eight are width-only and one is identical (comment only); no new logic
difference was found. Running total: 539 + 8 = 547 unique ida32.dll exports directly
compared (the coordinator's bookkeeping is authoritative for the report).

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_get_prev_func_addr_1002240d0.c`, `dll_get_dtype_size_1000be190.c`,
`dll_get_first_hidden_range_10007c610.c`, `dll_get_jtable_target_1001484d0.c`,
`dll_del_switch_info_1001e7000.c`, `dll_set_refinfo_1000c4070.c`,
`dll_netnode_copy2_100363f90.c`, `dll_op_seg_10007e280.c`. The ida32 side was decompiled
fresh in this project (addresses above).

## Per-function notes

### get_prev_func_addr (ida32 0x100218fc0 vs ida 0x1002240d0) - WIDTH-ONLY
40 residual lines. Same function-tree walk and same early-outs (`ptr == 0 || ea == 0` ->
BADADDR). The tree node layout is pointer-sized: child count/limit at +0x68 vs +0x80 and
entry array at +0x70 vs +0x88, with 8-byte boundary entries `{start,end}` in ida32 vs
0x10-byte entries in ida64 (asm: `LEA R9,[RAX+RCX*0x8]` vs `SHL RAX,0x4; ADD RAX,[RDX+0x88]`).
The kernel slot moves +0x5a8 -> +0x668 and the tree-manager method +0x538 -> +0x588. The
decompiler drops the second argument of the final `FUN(kernel+0x588, node)` call in ida64
only because RDX already holds the node; ida32 asm explicitly does `MOV RDX,R8` before the
same call (0x100219067 / 0x100224185) - artifact, not logic. BADADDR prints as 0xffffffff
vs 0xffffffffffffffff (ea_t width).

### get_dtype_size (ida32 0x1000baad0 vs ida 0x1000be190) - IDENTICAL
Only the Ghidra plate comment differs (address and instruction count 575 vs 576). The
`switch(param_1)` over the dtype enum with all case returns is textually identical.

### get_first_hidden_range (ida32 0x100079d90 vs ida 0x10007c610) - WIDTH-ONLY
12 residual lines: kernel slot +0x5a8 -> +0x668, hidden-range manager fields +0x488 ->
+0x4b8 and +0x470 -> +0x498 (pointer-sized growth), plus the plate comment. Same
null-check, same two manager calls, same return.

### get_jtable_target (ida32 0x10013af50 vs ida 0x1001484d0) - WIDTH-ONLY
58 residual lines. Same control flow: reject when `si.ea == BADADDR`, bound-check the case
index, resolve the segment (`get_segm_base`) or the stored base, classify flags 0x404 into
element sizes {2,4,8,1}, then call the jumptable helper with
`(si, elem*index + si.ea, base, segm)`. Differences are switch_info_t layout growth
(ea read 4 vs 8 bytes; ncases at +0x18 vs +0x28; the alternate base at +0x20 vs +0x38),
the kernel slot +0x5a8 -> +0x668, the jump-table service offset +0x4f0 -> +0x538, and
BADADDR width. The struct-offset residual is the same class already adjudicated for
get_switch_info in F417.

### del_switch_info (ida32 0x1001dda40 vs ida 0x1001e7000) - WIDTH-ONLY
56 residual lines. Asm shows both builds are the identical two-call thunk:
`FUN(kernel_ctx, ea)` (0x1001d9e10 / 0x1001e3170) then
`netnode_supdel(ea2node(ea), 8, 0x53)` (both tail-`JMP` into the netnode helper:
0x100356a50 -> 0x10035c8c0 in ida32, 0x100364590 -> 0x10036bb80 in ida64, with the same
node/8/0x53 argument setup). The decompiled diff is the inlined helper's key build:
6+4-byte key with inline `BSWAP` and tag at +0x34 vs 10+8-byte key via the node-conversion
helper and tag at +0x40, plus the 2-byte key-length overflow guard that ida64 needs because
its length is runtime-computed (same pattern adjudicated in F592). The apparent
failure-return difference is a partial-register artifact, not logic: on the BADADDR path
both helpers execute `XOR AL,AL` and return with stale upper register bits - ida32 happens
to leave EAX=0, ida64 returns 0xffffffffffffff00 (not BADADDR) - see helper dumps.

### set_refinfo (ida32 0x1000c05a0 vs ida 0x1000c4070) - WIDTH-ONLY
4 residual lines after width unification: kernel slot +0x5a8 -> +0x668 and the stack
parameter aggregate's members widen from 4 to 8 bytes (`undefined4` -> `undefined8` for the
GLOBAL slots holding param_3..param_6). Same single call `FUN(kernel, ea, n, &refinfo)`.

### netnode_copy2 (ida32 0x100356460 vs ida 0x100363f90) - WIDTH-ONLY
4 residual lines: netnode ids are `undefined4` in ida32 vs `undefined8` in ida64, and the
netnode-manager slot is +0x5e8 vs +0x6a8. Same one-call wrapper around the manager copy.

### op_seg (ida32 0x10007b930 vs ida 0x10007e280) - WIDTH-ONLY
4 residual lines: first parameter ea is 4 vs 8 bytes and the kernel context slot is
+0x5a8 vs +0x668. Same `get_flags`-style call (arg 4), same 0x600/0x400 test, same
`create_16bit_data` fallback.
