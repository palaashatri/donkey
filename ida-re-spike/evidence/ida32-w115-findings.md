# ida32-w115 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w115 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w115/ghidra` (`ida32w115`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w115/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w115/work/diffs/` (drivers `work/diff_pairs.py`, `work/canon_diff.py`,
results `work/diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection

`work/pick_candidates.py` checked every one of the 1,896 names in `ida32-dll-exports.txt`
against whole-token mentions in all `*findings.md` files under `ida-re/evidence` (the same
deliberately conservative over-approximation of the compared union used by the earlier
ida32 rounds) and required an ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`:
552 candidates remained. `work/verify_not_compared.py` confirms all eight below have
**zero whole-token mentions** in every findings file (findings_hits=0), none is one of the
seven known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and all
exist in `ida32-dll-exports.txt` with an ida.dll evidence file. The report's mentions of
these names were checked individually: all are ida.dll-family coverage lists (F107, F113,
F155 etc. grouping already-decompiled ida.dll exports), none is an ida32 comparison.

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
fresh ida.dll decompile - **identical for all eight**, so every evidence file is a genuine
ida.dll decompile.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | canon | verdict |
|---|---|---|---|---|---|---|---|
| get_item_refinfo | 0x100094840 | 0x1000976c0 | 76 | 76 | 70 | 20 | WIDTH-ONLY (refinfo_t layout) |
| get_refinfo_descs | 0x10009ae50 | 0x10009de80 | 6 | 4 | 4 | 2 | WIDTH-ONLY |
| get_last_hidden_range | 0x100079f80 | 0x10007c840 | 22 | 22 | 22 | 14 | WIDTH-ONLY |
| get_sp_delta | 0x10024bd50 | 0x100256dc0 | 20 | 20 | 18 | 6 | WIDTH-ONLY |
| is_basic_block_end | 0x100240700 | 0x10024bb30 | 22 | 20 | 20 | 12 | WIDTH-ONLY |
| invalidate_dbgmem_contents | 0x1000bd210 | 0x1000c0ab0 | 394 | 390 | 388 | 36 | WIDTH-ONLY |
| linearray_t_set_place | 0x10012bae0 | 0x100138c90 | 6 | 4 | 4 | 2 | WIDTH-ONLY (effectively identical) |
| get_problem | 0x100117140 | 0x10011d4a0 | 24 | 24 | 24 | 11 | WIDTH-ONLY |

Totals: 570 raw diff lines, 560 after address normalization, 550 after width
unification, 103 after structural canonicalization. All eight are width-only; **no new
logic difference** was found. The logic-differing set stays at seven.

## Per-function notes

### get_item_refinfo (ida32 0x100094840 vs ida 0x1000976c0) - WIDTH-ONLY
Same guard/flow: fast path `(meta >> 10 & 1)` + `is_off(meta, opoff)` -> `FUN_1000c2e30`
(ida.dll twin of the same helper), else operand-offset resolution
`(meta & 0x600) == 0x200` -> `FUN_100075170`, then `FUN_100096e80` (refinfo resolver) and
the conditional copy-out. ida32 carries explicit `param_2 & 0xffffffff` masks and
`(int)param_2` truncations that ida.dll does not need (ea_t is natively 32-bit in ida32).
The copy-out writes 4 dwords (16 bytes) in ida32 but 4 dwords + 2 qwords (32 bytes) in
ida64 - the refinfo_t struct has four address-sized fields, so it is 0x10 bytes in ida32
and 0x20 in ida64. The kernel-struct offset shift (-0xc0) and global-base difference are
the usual build difference. No logic difference.

### get_refinfo_descs (ida32 0x10009ae50 vs ida 0x10009de80) - WIDTH-ONLY
Identical body (same qvector_reserve growth loop, same 10 static descriptor records of
0x18 bytes, same per-index loop copying `<8-byte name><8-byte ptr><8-byte ptr>` records).
Only the kernel-struct base offset (0x560 vs 0x620, the -0xc0 shift) and the global base
address differ.

### get_last_hidden_range (ida32 0x100079f80 vs ida 0x10007c840) - WIDTH-ONLY
Identical logic: hidden-range vector at kernel+0x470/0x498, count at +0x488/+0x4b8,
`func_0x...6dc00`/`6fac0` element accessor (same helper, different address),
`FUN(...+0x40, ...)` update. Only container offsets (pointer-width shift), callee
addresses and the global base differ.

### get_sp_delta (ida32 0x10024bd50 vs ida 0x100256dc0) - WIDTH-ONLY
Identical logic: lookup `FUN_100253340(db, ea, ea2)` (same helper), null/mismatch guard,
then `delta = entry[1]` with `entry[-1]` adjustment when the entry is not the current
frame's list head. Only the frame field offset (0x30 vs 0x48 in the insn/frame struct),
pointer types and the global base differ.

### is_basic_block_end (ida32 0x100240700 vs ida 0x10024bb30) - WIDTH-ONLY
Identical logic: metadata lookup at `insn+len_field + ea_field` (offsets 0xe/8 vs 0x1a/0x10
in insn_t), same flag tests `(x>>0x10&1) && (x&0x600)==0x600 && !(x>>0xc&1)`, same
`FUN_100248f40` predicate, same `FUN_10004bce0(0x25, insn, flag)` callback dispatch, same
`is_call_insn` fallback and `FUN_1000b2b40` query with a `-1`-initialized 0x18-byte
descriptor (0xffffffff/undefined4 fields in ida32 vs 0xffffffffffffffff/undefined8 in
ida64). Only offsets, sentinels, types and addresses differ.

### invalidate_dbgmem_contents (ida32 0x1000bd210 vs ida 0x1000c0ab0) - WIDTH-ONLY
Largest of the batch (394 raw lines) but structurally identical: both decompile to 194
code lines with the same control flow - the global two-list cleanup
(`param_1 == -1` case resetting the list headers), the RB-tree walk with the two range
tests and erase path (`FUN` erase + `func_0x...afc60/...` node free + 0x48-byte node
release), the `[100] = -1` cache reset, then the second tree walk with the
overlap/`0x1000` gap update and the `FUN(tree, node)` erase loop. After canonical
variable naming the residual is 36 lines, all of them: kernel-struct offsets
(0x5a/0x5b, 0x5b/0x5c, 99/100 dwords, tree head 0x620 vs 0x6e0), `0xffffffff` vs
`0xffffffffffffffff` sentinels, `(uint)` vs `(ulonglong)` casts, callee addresses and
global bases. No logic difference.

### linearray_t_set_place (ida32 0x10012bae0 vs ida 0x100138c90) - WIDTH-ONLY (effectively identical)
Identical logic: null guard, clone-place at +0x18 (`+0x10`/`+0x18` vtable calls),
set-place at `+0x30`, reset via `FUN_100036860`, `-1` marker at +0x2c, the
`get_place_class`-style vtable call `+0x58` with `linearray`/`para`/`place`/`class`
arguments and the default class from a global (`iRam...101f51c10` vs `...101f6cc10`), the
interr(0x60)/swi(3) trap path, and the short-based index clamping. Only the global's
address differs (2 structural diff lines).

### get_problem (ida32 0x100117140 vs ida 0x10011d4a0) - WIDTH-ONLY
Same problem-container lookup `func_0x...355d60/...363890(db_info + (type + idx)*ptr,
node, ea, 0x141)` with the 32-bit index scaling `(type+0x1f0)*4` vs `(type+0x108)*8`, same
`!= -1` miss test, same segment-base adjustment `FUN_1001d11d0/...da070(db, 0x1d)`.
The only extra block in ida64 is the address-size mask
`if (db_core[3]+0x18 == 4 && (high32 == -1 || high32 == 1)) ea &= db_core[3]+0x10;` - the
32-bit database mask already described in the report's get_problem note. In the natively
32-bit build the mask is 0xFFFFFFFF on a 32-bit value, so the compiler folds the whole
block away; ida32 contains no reference to those fields. Width artifact, not a logic
difference.
