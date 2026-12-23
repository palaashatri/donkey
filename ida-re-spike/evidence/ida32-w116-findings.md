# ida32-w116 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w116 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w116/ghidra` (`ida32w116`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name
with `ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w116/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w116/work/diffs/` (drivers `work/diff_pairs.py`, `work/canon_diff.py`,
results `work/diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection

`work/pick_candidates.py` checked all 1,896 names in `ida32-dll-exports.txt` against
whole-token mentions in every `*findings.md` under `ida-re/evidence` and in every report
F-block that mentions `ida32` (156 blocks; the deliberately conservative
over-approximation of the compared union used by the earlier ida32 rounds), and required
an ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`: 497 candidates remained
(489 after this write-up itself joins the mention union).
The eight below have **zero whole-token mentions** in that union, are none of the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and
each has exactly one ida.dll evidence file. Their remaining report mentions were checked
individually: all are single ida.dll-family coverage lists (F258, F288, F294 etc.), none
is an ida32 comparison.

## Method

Normalization: strip `// requested/resolved` headers; drop Ghidra plate comments;
neutralize `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000),
address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, `lRam`,
`Stack`, `Var`, ...) and stack-temporary renames. Numbers, struct offsets and C types are
kept so width/layout differences stay visible. `raw` = changed lines (both sides) of the
un-normalized unified diff; `diffA` = after address normalization; `diffW` = residual
after a second pass unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`,
32/64-bit shift masks and qword/dword memory ops); `canon` = residual after dropping
declarations and canonicalizing local names by first use (structural diff).
Provenance: each picked function's recorded ida.dll evidence body was compared with the
fresh ida.dll decompile - **identical for seven**. `reorder_dummy_names` differs in 6
lines only because the evidence decompile had two callees symbol-resolved (`qfree`,
`netnode_supdel_all`) where the fresh `-noanalysis` project shows `func_0x...`; argument
lists and call positions are identical, so the evidence is the same function.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | canon | verdict |
|---|---|---|---|---|---|---|---|
| find_defined | 0x1001e4290 | 0x1001ed9a0 | 24 | 22 | 20 | 14 | WIDTH-ONLY |
| deref_idcv | 0x1003383b0 | 0x100345e20 | 26 | 22 | 22 | 20 | WIDTH-ONLY (address-only) |
| get_nlist_ea | 0x100146740 | 0x10014db90 | 14 | 12 | 8 | 8 | WIDTH-ONLY |
| put_dbg_byte | 0x1000bd320 | 0x1000c0bc0 | 6 | 6 | 4 | 2 | WIDTH-ONLY (effectively identical) |
| del_refinfo | 0x1000c0330 | 0x1000c3de0 | 30 | 30 | 28 | 21 | WIDTH-ONLY |
| get_prev_hidden_range | 0x10007a050 | 0x10007c920 | 12 | 12 | 10 | 8 | WIDTH-ONLY |
| reorder_dummy_names | 0x100095530 | 0x100098430 | 87 | 83 | 81 | 46 | WIDTH-ONLY |
| func_tail_iterator_set_ea | 0x100218ac0 | 0x100223ba0 | 36 | 36 | 24 | 28 | WIDTH-ONLY |

Totals: 235 raw diff lines, 223 after address normalization, 197 after width
unification, 147 after structural canonicalization. All eight are width-only; **no new
logic difference** was found. The logic-differing set stays at seven.

## Per-function notes

### find_defined (ida32 0x1001e4290 vs ida 0x1001ed9a0) - WIDTH-ONLY
Same flow: `callui(9,0,out1,out2)` when flag bit 0xb is set, default out value otherwise,
then dispatch `FUN(...,&UNK,0)` or `FUN()` on bit 0. The out/param values are 4-byte ints
in ida32 and 8-byte longs in ida64 (ea_t stack slots), and the default
`-(uint)(bit)` is the algebraically identical `((uint)bit ^ 1) - 1` (both give -1 for
bit=1, 0 for bit=0). Kernel global at +0x5a8 vs +0x668 (the known -0xc0 shift) and the
global base differ. No logic difference.

### deref_idcv (ida32 0x1003383b0 vs ida 0x100345e20) - WIDTH-ONLY
All 22 residual lines are addresses: the interr helper (0x1003a5070 vs 0x1003b4090,
same 0x61b argument), the free helper (0x1003a0e10 vs 0x1003afc60, no arguments), the
`copy_idcv` callee and the `code_r0x...` goto labels. Control flow and every operation
are identical.

### get_nlist_ea (ida32 0x100146740 vs ida 0x10014db90) - WIDTH-ONLY
Identical name-list container usage (kernel +0x5e0 vs +0x6a0, count at +0x2a8/+0x2a0
with the same `>> 2` index scaling, array base at +0x70). ida32 returns a 4-byte ea
(`undefined4`, `* 4` element stride, sentinel 0xffffffff); ida64 returns an 8-byte ea
(`undefined8`, `* 8`, sentinel 0xffffffffffffffff).

### put_dbg_byte (ida32 0x1000bd320 vs ida 0x1000c0bc0) - WIDTH-ONLY (effectively identical)
One call `FUN(kernel_object,param_1,param_2,2)` and `!= 0` return; only the kernel global
base (+0x5a8 vs +0x668) and the global address differ. param_1 is 4- vs 8-byte.

### del_refinfo (ida32 0x1000c0330 vs ida 0x1000c3de0) - WIDTH-ONLY
Same branches on `param_2 & 0xf` (0xf special case, >8 reject) and the same three/single
netnode-array setter calls with tags 9/10/0xb and 0x53. Only the kernel/global base, the
callee addresses (same setter and same refinfo-type mapper), local types and the
`auStackX_10[2]` array vs scalar `&uStackX_18` stack shape differ. The extra ida64 line
is a `(int)` cast of the mapper result.

### get_prev_hidden_range (ida32 0x10007a050 vs ida 0x10007c920) - WIDTH-ONLY
Identical hidden-range vector logic: kernel +0x5a8/+0x668, vector head +0x470 vs +0x498
and end pointer +0x488 vs +0x4b8 (pointer/ea-width-dependent container fields), the same
0x10-byte element stride in both builds, same binary search helper and same
`FUN(vector, elem, elem, vector, ...)` update. No logic difference.

### reorder_dummy_names (ida32 0x100095530 vs ida 0x100098430) - WIDTH-ONLY
Same operation sequence: stack-cookie xor, `must_journal()` guard, `pack_dq` + growth
loop (`qvector_reserve`/memset/memcpy), `callui(0x8d,...)`, two `netnode supdel(...,0x41)`
calls on the kernel object, then the `FUN(kernel,0x13/0x14)` iteration with `show_auto`.
Differences: kernel +0x5a8/+0x668, global bases, stack-cookie global, callee addresses,
`0xffffffff` vs `0xffffffffffffffff` sentinels, and field indices inside the netnode
container object (0xe9/0xe8/0x744 vs 0xf5/0xf3/0xf4) - the usual pointer/ea-width layout
shift, not a changed operation. `0x7fffffffffffffff` overflow sentinel is identical on
both sides.

### func_tail_iterator_set_ea (ida32 0x100218ac0 vs ida 0x100223ba0) - WIDTH-ONLY
Same iterator logic: null guard, `func` pointer fetch, bounds check `idx < qty`, element
`array + idx*stride`, the two range tests `[start,end)`, the `FUN(kernel,func,ea)` lookup
and the index recomputation. Element stride is 8 in ida32 and 0x10 in ida64 (two
address-sized members), field indices in the iterator/func structs scale accordingly
(0x1a/0x1c vs 0x10/0x11), sentinels and kernel base shift as usual. No logic difference.

## Evidence index

- Project: `zerg-work/ida32-w116/ghidra/ida32w116.gpr` (imports: `import-ida32.log`,
  `import-ida64.log`; decompiles: `decomp-ida32.log`, `decomp-ida64.log`).
- Fresh decompiles: `out/ida32/dll_<name>_<ida32addr>_ida32.dll.c`,
  `out/ida64/dll_<name>_<idaaddr>_ida.dll.c` for all eight.
- Normalized diffs: `work/diffs/<name>.diff`; counts `work/diff-results.json`.
- Recorded ida.dll evidence files used for provenance: `dll-decomp/dll_find_defined_1001ed9a0.c`,
  `dll_deref_idcv_100345e20.c`, `dll_get_nlist_ea_10014db90.c`, `dll_put_dbg_byte_1000c0bc0.c`,
  `dll_del_refinfo_1000c3de0.c`, `dll_get_prev_hidden_range_10007c920.c`,
  `dll_reorder_dummy_names_100098430.c`, `dll_func_tail_iterator_set_ea_100223ba0.c`.
