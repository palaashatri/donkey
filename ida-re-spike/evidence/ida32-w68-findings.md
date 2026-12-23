# ida32-w68 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w68 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w68/ghidra` (`ida32w68`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w68/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w68/work/diffs/` (driver `work/diff_pairs.py`, results in
`work/diff-results.json`). Both binaries are AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

Selection: verified against the already-compared record before choosing. A scanner
(`work/pick_candidates.py`) checked every one of the 1,896 names in `ida32-dll-exports.txt`
against whole-token mentions in all 181 `*findings.md` files under `ida-re/evidence`
(971 names mentioned, a deliberately conservative over-approximation of the 563-name compared
union) and required an ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`
(907 candidates). Each of the eight below has **zero whole-token mentions** in every findings
file, is not one of the seven known logic-differing exports (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`), and exists in `ida32-dll-exports.txt` with an ida.dll evidence file.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments,
`(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed
symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, ...) and `Stack`/`Var`
local-name suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second pass
unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift masks).
Residual plate-comment lines (function address + size) are comments, not code.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| netnode_hashprev | 0x100356640 | 0x100364170 | 6 | 6 | 4 | WIDTH-ONLY |
| netnode_qhashnext | 0x100356890 | 0x1003643c0 | 6 | 6 | 4 | WIDTH-ONLY |
| netnode_blobshift | 0x1003562f0 | 0x100363e20 | 6 | 6 | 4 | WIDTH-ONLY |
| getn_selector | 0x100081ab0 | 0x1000845c0 | 35 | 35 | 29 | WIDTH-ONLY |
| get_hidden_range_num | 0x100079ea0 | 0x10007c740 | 20 | 20 | 18 | WIDTH-ONLY |
| rename_entry | 0x100242660 | 0x10024d8d0 | 41 | 33 | 31 | WIDTH-ONLY |
| get_fixup_handler | 0x10009ac10 | 0x10009dd50 | 6 | 4 | 4 | WIDTH-ONLY |
| rangeset_t_lower_bound | 0x1003b6100 | 0x1003c5190 | 24 | 24 | 22 | WIDTH-ONLY |

Totals: 144 raw diff lines, 134 after address normalization, 116 after width unification.
All eight are width-only; no new logic difference was found.

## Per-function notes

### netnode_hashprev (ida32 0x100356640 vs ida 0x100364170) - WIDTH-ONLY
One-line forwarder to the shared netnode helper: `FUN(*(undefinedN *)(kernel + 0x5e8),
param_1..param_5)` vs `FUN(*(undefinedN *)(kernel + 0x6a8), ...)`. The sub-object slot grows
0x5e8 -> 0x6a8 (the established +0xc0 kernel layout growth) and the kernel global address
differs; same five arguments and identical call shape. Residual lines are the plate comment
and the call's pointer expression.

### netnode_qhashnext (ida32 0x100356890 vs ida 0x1003643c0) - WIDTH-ONLY
Same pattern with four arguments: kernel sub-object +0x5e8 vs +0x6a8, global address
differs, same helper call. No logic difference.

### netnode_blobshift (ida32 0x1003562f0 vs ida 0x100363e20) - WIDTH-ONLY
Same pattern with five arguments: kernel sub-object +0x5e8 vs +0x6a8, global address
differs, same helper call. No logic difference.

### getn_selector (ida32 0x100081ab0 vs ida 0x1000845c0) - WIDTH-ONLY
Selector table reached through the kernel: `A = **(kernel+0x5a8)` in ida32 reads the table
at `A+0x600`; ida64 uses `A = **(kernel+0x668)` and reads `*(A+0x6c0)` (same field, +0xc0).
Table count is `+0x18` vs `+0x20` and the entry array `+0x10` vs `+0x18` (8-byte pointer
growth), entry stride `8` vs `0x10` (sel_t/para_t are 4 vs 8 bytes), so `puVar1[1]` in
ida32 is the second 4-byte slot of an 8-byte entry while ida64 uses a 16-byte entry. The
early-return expression differs only in which register is left over (`uVar3 & ADDR` vs
`uVar1 & ADDR`; both decompile a `return false` whose low byte is 0). Same params, same
`param_1/param_2 != 0` stores, same `CONCAT71(... , 1)` success return.

### get_hidden_range_num (ida32 0x100079ea0 vs ida 0x10007c740) - WIDTH-ONLY
Kernel handle +0x5a8 vs +0x668; the hidden-range container field is +0x488 vs +0x4b8
(+0x30, a different sub-object than the kernel). Same linked structure (`*plVar2`, stride
`0x10`), same `(ea >= start) && (ea < end)` test, same `(node - base) >> 4` index and same
`0xffffffff` not-found sentinel. The `undefinedN *` vs `TYPE *` local is a width artifact.

### rename_entry (ida32 0x100242660 vs ida 0x10024d8d0) - WIDTH-ONLY
Kernel handle +0x5a8 vs +0x668; the entry table is `puVar1 + 0xeb` vs `puVar1 + 0xf8`
(entry stride growth, the same +0xeb/+0xf8 pair already established for get_entry_name).
The `-1` sentinel is `0xffffffff` in ida32 (shown as `(TYPE)uVar4 != -1`) vs
`0xffffffffffffffff` in ida64 (shown as `uVar4 != ADDR`), and all temporaries/params are
32- vs 64-bit. Same control flow, same constants `0x41`, `0x53` and `0x1802`, same
`show_auto`/`get_ea_name`/`append_cmt` call sequence.

### get_fixup_handler (ida32 0x10009ac10 vs ida 0x10009dd50) - WIDTH-ONLY
Kernel handle +0x5a8 vs +0x668, then the fixup vtable field `+0x560` vs `+0x620`
(+0xc0). Same `(param_1 & 0xffff) >> 0xf` test, same `< 0x10` ordinal check and same
8-byte table indexing on both builds.

### rangeset_t_lower_bound (ida32 0x1003b6100 vs ida 0x1003c5190) - WIDTH-ONLY
Identical binary search over a range vector; only the element width differs: the count
bitfield mask is `<< 3 >> 3` vs `<< 4 >> 4`, node stride `8` vs `0x10`, the compare reads
`+4` vs `+8` into the node, and the pointer bump is `+8` vs `+0x10`. Same loop invariant,
same midpoint `>> 1`, same `-1 - mid` bound update.

## Evidence summary
- Decompiles: `zerg-work/ida32-w68/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `zerg-work/ida32-w68/out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the
  ones encoded in the `dll-decomp` evidence file names.
- ida.dll evidence files in `dll-decomp`: `dll_netnode_hashprev_100364170.c`,
  `dll_netnode_qhashnext_1003643c0.c`, `dll_netnode_blobshift_100363e20.c`,
  `dll_getn_selector_1000845c0.c`, `dll_get_hidden_range_num_10007c740.c`,
  `dll_rename_entry_10024d8d0.c`, `dll_get_fixup_handler_10009dd50.c`,
  `dll_rangeset_t_lower_bound_1003c5190.c`. Seven match my fresh ida.dll decompiles
  byte-for-byte after header stripping; `dll_rename_entry_10024d8d0.c` differs only in
  symbol resolution (`mark_builtin_widgets`/`qfree` named there, `func_0x000100285900`/
  `func_0x0001003afc60` here because this project was imported with `-noanalysis`).
- Selection log: `work/candidates.txt` (907 unmentioned exports with ida.dll evidence);
  chosen names in `work/names.txt`.
