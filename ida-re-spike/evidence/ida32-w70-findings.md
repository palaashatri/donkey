# ida32-w70 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w70 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w70/ghidra` (`ida32w70`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w70/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w70/work/diffs/` (driver `work/diff_pairs.py`, results in
`work/diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

Selection: verified against the already-compared record before choosing.
`work/pick_candidates.py` checked every one of the 1,896 names in `ida32-dll-exports.txt` against
whole-token mentions in all 185 `*findings.md` files under `ida-re/evidence` (a deliberately
conservative over-approximation of the compared union) and required an ida.dll evidence file
`dll_<name>_<addr>.c` in `dll-decomp` (311 candidates). Each of the eight below has **zero
whole-token mentions** in every findings file (`work/verify_not_compared.py`: findings_hits=0,
report_backtick=False for all eight), is not one of the seven known logic-differing exports
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exists in `ida32-dll-exports.txt` with an ida.dll
evidence file. No ida32-side evidence file existed for any of them before this round.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments,
`(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed
symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, ...) and `Stack`/`Var`
local-name suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second pass
unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift masks).
Residual plate-comment lines (function address + size) are comments, not code.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| netnode_supfirst_idx8 | 0x100356b40 | 0x100364680 | 108 | 108 | 106 | WIDTH-ONLY (caveat) |
| rangeset_t_add2 | 0x1003b5880 | 0x1003c48c0 | 22 | 12 | 8 | WIDTH-ONLY |
| set_jumptable_info | 0x1001de680 | 0x1001e7d70 | 25 | 21 | 17 | WIDTH-ONLY |
| remove_func_tail | 0x100219260 | 0x100224330 | 107 | 97 | 93 | WIDTH-ONLY |
| op_custfmt | 0x10007b910 | 0x10007e260 | 20 | 8 | 6 | WIDTH-ONLY |
| tiplace_t__enter | 0x100120e80 | 0x100127380 | 6 | 4 | 4 | IDENTICAL (plate comments only) |
| value_repr_t__from_opinfo | 0x1001f6fa0 | 0x100200710 | 32 | 32 | 32 | WIDTH-ONLY |
| try_to_add_libfunc | 0x10021eb90 | 0x100229de0 | 94 | 70 | 60 | WIDTH-ONLY |

Totals: 414 raw diff lines, 352 after address normalization, 326 after width unification.
All eight are width-only or identical; no new logic difference was found.

## Per-function notes

### netnode_supfirst_idx8 (ida32 0x100356b40 vs ida 0x100364680) - WIDTH-ONLY (caveat)
Kernel handle `lRam_101fc2c48 + 0x5e8` vs `lRam_101fddb40 + 0x6a8` (established +0xc0 slot
shift); return `uint` 0xffffffff vs `ulonglong` ADDR. ida32 always builds the 6-byte request
(`+0x2d` = 6, bswap32 node id at `+6` qword, tag at `+0x34`) and parses a fixed 10-byte record
(`*psVar4 == 10`, tag at +7, bswapped id, bswapped value). ida64 branches on `plVar2[1] == 0`:
the 10-byte request with an 8-byte swapped id and tag at +8, else the same 6-byte form (tag
`+0x3c`); record validation is dynamic (`bVar1*2+2` from the id-size byte at kernel+0x16f9), id
compare via the same swap, value read as 8 bytes or bswapped 4 bytes depending on
`*(byte *)(lVar4 + 0x1760) & 2` (the 64-bit-IDB flag). Same query/same result semantics; the
8-byte-node-id path has no ida32 counterpart - same adjudication as netnode_qhashlast
(F606 round, ida32-w69-findings.md).

### rangeset_t_add2 (ida32 0x1003b5880 vs ida 0x1003c48c0) - WIDTH-ONLY
Same range-vector merge loop. Element type `uint` vs `ulonglong`, stride 2 dwords vs 2 qwords,
end bound `*param_2 + param_2[1] * 8` vs `param_2[1] * 0x10 + *param_2` - i.e. the rangeset is
an array of (start, end) EA pairs, 32-bit in ida32 and 64-bit in ida64. Same
`must_journal()`/callback/return logic.

### set_jumptable_info (ida32 0x1001de680 vs ida 0x1001e7d70) - WIDTH-ONLY
Writes the jump-table key with `netnode_supset(node, 4, buf, len)` in both builds. ida32 packs
(ea, value) with `pack_dd` into 10/6-byte stack slots; ida64 uses `pack_dq` into 20/4-byte
slots - the same variable-length key encoding parameterized by EA width. Params
`undefined4` vs `undefined8`; stack-cookie global differs.

### remove_func_tail (ida32 0x100219260 vs ida 0x100224330) - WIDTH-ONLY
Kernel slot +0x5a8 vs +0x668 and sub-object +0x538 vs +0x588. All remaining differences are
`func_t`/tail-chunk struct layout: tail count at +0x68 vs +0x80, tail vector at +0x70 vs +0x88,
chunk count at +0x14 vs +0x20, chunk vector at +0x18 vs +0x28, element stride 4 vs 8 (ea_t),
and the 32-bit `uStackX_18/1c` split of the saved value vs one 64-bit `uVar9/10`. Same
`qrealloc` decision, same merge-state call, same add/remove journal bookkeeping (0x28/0x29
events), same return 1.

### op_custfmt (ida32 0x10007b910 vs ida 0x10007e260) - WIDTH-ONLY
Only the kernel handle slot (+0x5a8 vs +0x668), the stack-cookie global, and `param_1`
`undefined4` vs `undefined8` (EA). Same 0..8 operand-index guard and same two callees.

### tiplace_t__enter (ida32 0x100120e80 vs ida 0x100127380) - IDENTICAL
Both builds resolve the export to the same ICF-folded function `idt_count_entries` (export
alias confirmed in both symbol tables), a one-line virtual dispatch
`(**(code **)(*param_1 + 0x10))()`. The four diff lines are only the two-line plate comments
(address + size); zero code differences.

### value_repr_t__from_opinfo (ida32 0x1001f6fa0 vs ida 0x100200710) - WIDTH-ONLY
Identical control flow, constants, and trap (`interr(0xb69)` + `swi(3)`). Differences are
`value_repr_t`/`opinfo_t` layout scaling with the address width:
- case 5 copies 16 bytes into `param_1[1..2]` in ida32 but 32 bytes into `param_1[1..4]` in
  ida64 (a value member holding EA-sized fields);
- case 8 stores the resolved value repr at +0xc vs +0x10;
- case 10 reads the opinfo EA at +4 vs +8 and a field at +0x84 vs +0x108 (exact 2x), storing
  at +0xc vs +0x10 and a second field at +8 vs +8 (param_1[1]);
- the trailing flag block uses `param_1[3]/[4]` (+0x18/+0x20) vs `param_1[5]/[6]`
  (+0x28/+0x30) and reads +0x1c vs +0x2c.
Kernel handle +0x5a8 vs +0x668 as usual.

### try_to_add_libfunc (ida32 0x10021eb90 vs ida 0x100229de0) - WIDTH-ONLY
Kernel slot +0x5a8 vs +0x668; tree/vector sub-objects at +0x610 vs +0x6d0, +0x9e vs +0xa7
and +0xa7 vs +0xb1 (element-index forms of the same shifted fields; +0x538 vs +0x588 appears
again as in remove_func_tail). `param_1` EA is `uint` vs `ulonglong`; BADADDR 0xffffffff vs
ADDR. Struct fields read at `puVar6[0x18]` vs `[0x17]` and `[6]` vs +0x2c are the same members
in a layout shifted by EA width. Same libfunc lookup/apply sequence, same debug prints, same
return values.

## Evidence summary
- Decompiles: `zerg-work/ida32-w70/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `zerg-work/ida32-w70/out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the
  ones encoded in the `dll-decomp` evidence file names.
- ida.dll evidence files in `dll-decomp`: `dll_netnode_supfirst_idx8_100364680.c`,
  `dll_rangeset_t_add2_1003c48c0.c`, `dll_set_jumptable_info_1001e7d70.c`,
  `dll_remove_func_tail_100224330.c`, `dll_op_custfmt_10007e260.c`,
  `dll_tiplace_t__enter_100127380.c`, `dll_value_repr_t__from_opinfo_100200710.c`,
  `dll_try_to_add_libfunc_100229de0.c`. `work/check_evidence.py`: three match byte-for-byte
  after header stripping; five differ only in callee naming (`func_0x...` vs named `FUN_...`),
  because the evidence project had those callees analyzed and this project was imported with
  `-noanalysis` - no code difference.
- Selection logs: `work/pick_candidates.py`, `work/verify_not_compared.py`,
  `work/candidates.txt`, `work/names.txt`; diff driver `work/diff_pairs.py`.
