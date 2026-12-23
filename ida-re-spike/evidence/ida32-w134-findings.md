# ida32-w134 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w134 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w134/proj` (`ida32w134`), ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
Raw decompiles in `zerg-work/ida32-w134/decomp32` and `decomp64`; normalized diffs in
`zerg-work/ida32-w134/work/diffs/` (driver `work/diff_pairs.py`, summary in
`work/diff-summary.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds whose names start with
a-c or h-z (d-g is reserved for ida32-w127, which may still be in flight). The compared
set was rebuilt from the report's `### F<n>.` blocks (only the 175 blocks that mention
ida32 at all) plus every `ida32*.md` findings file under `ida-re/evidence` that exists at
pick time (138 files: w1-w126, w128-w133; w127's file does not exist yet), searched as
whole tokens (deliberately conservative). Each candidate also had to have an exact
`dll_<name>_<addr>.c` evidence file for its ida.dll twin in `dll-decomp` (exact match, so
prefix traps like `netnode_suplast` vs `netnode_suplast_idx8` are rejected) and zero
whole-token hits in `swarm-board.md`. 373 names survived; the eight below were then
re-checked individually (`work/verify_picks.py`: in32=True in64=True, findings_hits={},
report=False, board=False for all eight) and none is in the seven-name logic-differing
set (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Method

Normalization (same as preceding ida32 rounds, `work/diff_pairs.py`): strip
`// requested/resolved` headers; neutralize Ghidra plate comments, `(ram,0x...)`
warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed symbols
(`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `Ram...`) and `Stack`/`Var` local-name
suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second
pass unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift
masks, masks). Residual plate-comment lines (function address + size) are comments, not
code. Data-symbol constants were read back with `DumpQwords.java` where a residual
address was a data reference.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| ieee_realcvt | 0x1000bb0a0 | 0x1000be7a0 | 56 | 2 | 2 | IDENTICAL (plate comment only) |
| copy_argloc | 0x1002559e0 | 0x100260f20 | 69 | 65 | 65 | WIDTH-ONLY |
| create_idcv_ref | 0x100338060 | 0x100345ad0 | 34 | 22 | 22 | IDENTICAL (store reordering) |
| cfg_get_cc_parm | 0x100295c90 | 0x1002a1a90 | 40 | 4 | 4 | WIDTH-ONLY |
| jvalue_t_clear | 0x100355330 | 0x100362e60 | 26 | 2 | 2 | IDENTICAL (plate comment only) |
| indexer_match | 0x100149540 | 0x1001508c0 | 16 | 6 | 6 | WIDTH-ONLY |
| qlread | 0x1003b0570 | 0x1003bf590 | 16 | 2 | 2 | IDENTICAL (plate comment only) |
| pretty_print_size | 0x1003c2260 | 0x1003d2400 | 32 | 16 | 16 | IDENTICAL (data addresses; constants verified equal) |

Totals: 289 raw diff lines, 119 after address normalization, 119 after width
unification. All eight are width-only or identical; **no new logic difference** was
found. Eight new unique exports (none previously compared).

## Per-function notes

### ieee_realcvt (ida32 0x1000bb0a0 vs ida 0x1000be7a0) - IDENTICAL
Only residual is the plate comment `/* 0xbb0a0 937 ieee_realcvt */` vs
`/* 0xbe7a0 938 ieee_realcvt */` (one extra padding byte). Full bodies identical,
including the IEEE single/double/half conversion case table.

### copy_argloc (ida32 0x1002559e0 vs ida 0x100260f20) - WIDTH-ONLY
Same structure: `param_2 != param_1` guard, helper call, switch on `*param_2`, then
`*param_1 = *param_2`. Residuals:
- Kernel handle `lRam_101fc2c48 + 0x5a8` vs `lRam_101fddb40 + 0x668` (established
  +0xc0 slot shift); the type-details bank at +0x810/+0x818 vs +0x8d8/+0x8e0 (+0xc8,
  i.e. one EA-sized member more in the 64-bit layout), same bounds check
  `iVar1 < 7 || count <= iVar1-7`, same `-0x38 + i*8` element lookup, same virtual
  `+0x10` call.
- `case 5`: ida32 allocates 8 bytes and copies one qword; ida64 allocates 0x10 and
  copies two qwords - the EA-bearing payload struct is `{ea_t; int}`-like, 8 bytes
  with the 4-byte ea_t vs 16 with the 8-byte ea_t (+alignment). The zero path
  (`param_1[2]=param_1[3]=0`) is identical.
- `case 2` (scattered): identical 0x18-byte element vector copy loop, only variable
  numbering differs.
- Remaining lines are decompiler variable numbering (`plVar5/plVar6`, `lVar6/lVar7`,
  `uVar8/uVar9`) and one extra `uVar5` declaration feeding the second copied qword.

### create_idcv_ref (ida32 0x100338060 vs ida 0x100345ad0) - IDENTICAL
Same guards, same case-5 call, same case-7 branch (`[0x10..0x17]` zeroed, helper call,
`[0x18..0x1f]` zeroed), same `*param_1='\n'` and same `*param_2=='\n'` split (copy four
dwords vs `~(index)` at +0x10). The only change is store scheduling: ida32 zeroes
`[8..0xf]` inside the case-7 branch (after the call) and again in the else arm, while
ida64 does it once unconditionally before the `if`. The net memory state is the same on
every path (no aliasing hazard: `param_1 == param_2` still ends with `*param_1='\n'` and
zeros copied), so this is compiler store motion, not logic.

### cfg_get_cc_parm (ida32 0x100295c90 vs ida 0x1002a1a90) - WIDTH-ONLY
Only residual code line: `lVar12 = *(longlong *)(kernel + 0x5a8) + 0xd0` vs
`+ 0x668) + 0xd8` - the +0xc0 kernel shift plus a further +8 because an EA-sized member
preceding the map at +0xd0/+0xd8 is 4 vs 8 bytes. Everything else (netnode_inited
fallback to the static `0x101fc30c8`, qstring build via qvector_reserve, the
std::map lower-bound walk with `+0x19` nil flag and `[4]/[5]` key, the final
`FUN_100294970` fallback) matches textually after normalization.

### jvalue_t_clear (ida32 0x100355330 vs ida 0x100362e60) - IDENTICAL
Only residual is the plate comment (1041 vs 1042 bytes). Body identical.

### indexer_match (ida32 0x100149540 vs ida 0x1001508c0) - WIDTH-ONLY
Residuals: kernel handle +0x5a8 vs +0x668 (+0xc0), the indexer map pointer at +0x678
vs +0x738 (+0xc0), and the enabled flag at `+0x1f9` vs `+0x201` (+8, one EA-sized
member more in the 64-bit layout). Same `func_0x...` lookup, same
`puStack_18 != plVar1[6]` check, same `FUN_1001556c0(..., param_1, param_3, param_4)`
dispatch and same `FUN_100157e00(param_1, name, *(int *)(param_4+8))` tail.

### qlread (ida32 0x1003b0570 vs ida 0x1003bf590) - IDENTICAL
Only residual is the plate comment (1388 vs 1389 bytes). Body identical.

### pretty_print_size (ida32 0x1003c2260 vs ida 0x1003d2400) - IDENTICAL
16 residual lines are qsnprintf format-string data references at different data
addresses: `_UNK_1019b0518/510/508/500` (ida32) vs `_UNK_1019c9098/090/088/080`
(ida64). Dumped the qwords in both programs (DumpQwords.java): the pairs are
bit-identical - 0x3d70000000000000 (9.0949e-13), 0x3e10000000000000 (9.3132e-10),
0x3eb0000000000000 (9.5367e-07), 0x3f50000000000000 (9.7656e-04) - i.e. the same
TB/GB/MB/KB divisors at relocated data. Logic identical.
