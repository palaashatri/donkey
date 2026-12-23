# ida32-w69 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w69 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w69/ghidra` (`ida32w69`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w69/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w69/work/diffs/` (driver `work/diff_pairs.py`, results in
`work/diff-results.json`). Both binaries are AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

Selection: verified against the already-compared record before choosing. `work/pick_candidates.py`
checked every one of the 1,896 names in `ida32-dll-exports.txt` against whole-token mentions in
all 183 `*findings.md` files under `ida-re/evidence` (1,573 names mentioned, a deliberately
conservative over-approximation of the 571-name compared union) and required an ida.dll evidence
file `dll_<name>_<addr>.c` in `dll-decomp` (319 candidates). Each of the eight below has **zero
whole-token mentions** in every findings file, is not one of the seven known logic-differing
exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and exists in
`ida32-dll-exports.txt` with an ida.dll evidence file. Several names occur in the report only
inside ida.dll deep-dive entries (e.g. F246-F249 document netnode_qhashlast, next_chunk,
prev_chunk, xrefblk_t_next_to for ida.dll); none occurs in an ida32 comparison entry.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments,
`(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed
symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, ...) and `Stack`/`Var`
local-name suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second pass
unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift masks).
Residual plate-comment lines (function address + size) are comments, not code.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| netnode_is_available | 0x100358ea0 | 0x100367770 | 4 | 4 | 4 | WIDTH-ONLY |
| netnode_qhashlast | 0x100356870 | 0x1003643a0 | 120 | 120 | 120 | WIDTH-ONLY (caveat) |
| netnode_qhashprev | 0x1003568c0 | 0x1003643f0 | 6 | 6 | 4 | WIDTH-ONLY |
| netnode_supstr_idx8 | 0x100356d40 | 0x100364880 | 6 | 6 | 4 | WIDTH-ONLY |
| rangeset_t_upper_bound | 0x1003b6b50 | 0x1003c5c60 | 24 | 24 | 22 | WIDTH-ONLY |
| next_chunk | 0x10007b110 | 0x10007da20 | 31 | 29 | 23 | WIDTH-ONLY |
| prev_chunk | 0x10007bae0 | 0x10007e440 | 48 | 30 | 20 | WIDTH-ONLY |
| xrefblk_t_next_to | 0x1000b20a0 | 0x1000b56b0 | 94 | 94 | 90 | WIDTH-ONLY |

Totals: 333 raw diff lines, 313 after address normalization, 287 after width unification.
All eight are width-only; no new logic difference was found.

## Per-function notes

### netnode_is_available (ida32 0x100358ea0 vs ida 0x100367770) - WIDTH-ONLY
Four lines, all location: kernel handle `lRam_101fc2c48 + 0x5e8` vs `lRam_101fddb40 + 0x6a8`
(established +0xc0 slot shift) and the plate comment. Same body: `lVar1 = **(longlong **)(...)`,
`(lVar1 == 0) || (*(char *)(lVar1 + 0x16ac) == '\0')` early-out, and the same
`(ulonglong)(uint7)((ulonglong)lVar1 >> 8) << 8` packed return (state in the low byte, node/field
in the next seven).

### netnode_qhashlast (ida32 0x100356870 vs ida 0x1003643a0) - WIDTH-ONLY (caveat)
Largest pair. Both reject the BADNODE id (ida32 `param_1 == 0xffffffff` -> -1; ida64 `param_1 == -1`
-> `0xffffffffffffffff`), both compute `cVar7 = tag + 1` (or -1) and then build the same query:
- ida64: request length at kernel+0x35, node id at +0x38, tag byte at +0x3c (or +0x40), then calls the
  shared helper `FUN_100370950(lVar1, tag, id, param_2, 0, 0, 0)`.
- ida32: request length at kernel+0x2d (=6), bswap32 node id at +0x30, tag at +0x34, then inlines the
  lookup: `FUN_1015f1480(handle); record = func_0x1015f1dc0(handle);` tag at record+7 vs param_3,
  node number at record+3 vs bswap32(param_1), `len = *record - 6`, value at record+8, extracted by
  `func_0x1015e16ba` then `FUN_100358280` (param_2 == 0) or `FUN_100358340`, with the error callback
  `pcRam_101fcac30` on failure.
- The one structural difference: ida64 branches on `*(longlong *)(lVar1 + 8) == 0` and then writes a
  10-byte request with an 8-byte `swap64` node id, else the 6-byte 4-byte-id request. ida32 always
  writes the 6-byte form. The helper `FUN_100370950` (decompiled) reads the same `+8` field as an
  alternate handle and selects 8- vs 4-byte id comparison with the 64-bit-IDB flag
  `*(byte *)(lVar5 + 0x1760) & 2`; `0x1003b3bd0` resolves to `swap64`. The same `if (plVar1[1] == 0)`
  10/6 branch was already adjudicated WIDTH-ONLY for netnode_lower_bound and netnode_next in
  `ida32-verdicts-findings.md` (ida32 hardcodes the 4-byte-key form; the 64-bit-IDB path exists only
  in ida64). Same here: tag/id/value/error-callback semantics are equal, the record header in ida64
  sits one byte later (length field at +1 vs +0, id at +4 vs +3; the tag is +7 in both for 4-byte ids)
  because the id can be 8 bytes, and the extra branch/inlining is the only control-flow difference.
  Caveat: the 8-byte-node-id path has no ida32 counterpart at all.

### netnode_qhashprev (ida32 0x1003568c0 vs ida 0x1003643f0) - WIDTH-ONLY
One-line forwarder to the shared netnode helper. Only differences: `param_1` `undefined4` vs
`undefined8` (node id width) and kernel slot +0x5e8 vs +0x6a8. Same helper, same five arguments,
same `void` return.

### netnode_supstr_idx8 (ida32 0x100356d40 vs ida 0x100364880) - WIDTH-ONLY
Same forwarder pattern with the `param_5 | 0x800` idx8 selector on the last argument. Only
`param_1` width and the kernel slot differ.

### rangeset_t_upper_bound (ida32 0x1003b6b50 vs ida 0x1003c5c60) - WIDTH-ONLY
Identical binary search over the range vector (companion of rangeset_t_lower_bound, F603):
count bitfield mask `<< 3 >> 3` vs `<< 4 >> 4`, node stride `8` vs `0x10`, the bound compare
reads `*(uint *)` vs `*(ulonglong *)` at node+0, pointer bump `+8` vs `+0x10`, and `param_2`
`uint` vs `ulonglong`. Same loop invariant, same midpoint `>> 1`, same `-1 - mid` bound update.

### next_chunk (ida32 0x10007b110 vs ida 0x10007da20) - WIDTH-ONLY
Kernel handle +0x5a8 vs +0x668 (twice), container callback field +0x310 vs +0x318 and range set
+0x378 vs +0x380 (+8 inside the same sub-object). `param_1` is `undefined4` vs `undefined8`; the
`0xffffffff` sentinel becomes `ADDR` (-1); the final compare is `(uint)uVar6 < uVar5` vs
`uVar6 < uVar5`, which in ida32 is the same comparison because the EA is 32-bit. Same min() logic
and same optional second-source override.

### prev_chunk (ida32 0x10007bae0 vs ida 0x10007e440) - WIDTH-ONLY
Backward twin of next_chunk: kernel slot +0xc0, container callbacks +0x310/+0x318 and
+0x2a8/+0x2b0, range set +0x378/+0x380, element stride 8 vs 0x10 with the end field at +4 vs +8,
`uint`/`int` vs `ulonglong`/`longlong` return, BADADDR -1. Same bounding search, same cache update
(`plVar3[3] = ...`), same `-1` result path.

### xrefblk_t_next_to (ida32 0x1000b20a0 vs ida 0x1000b56b0) - WIDTH-ONLY
xrefblk_t field offsets grow with `ea_t`: to +4 vs +8, iscode +8 vs +0x10, type +9 vs +0x11,
flags +0xb vs +0x13.
The `getinf_buf(0x1a, ...)` interval test reads 8 bytes and compares two 32-bit halves in ida32
(`if (uStackX_10 < (uint)uStackX_18)` / `if (uStackX_18._4_4_ <= uStackX_10)`) versus 0x10 bytes and
64-bit compares in ida64 - the same `[lo, hi)` membership test. BADADDR `0xffffffff` vs `ADDR`.
Same iteration loop and same `bVar != (flags >> 4 & 1)` exit condition.

## Evidence summary
- Decompiles: `zerg-work/ida32-w69/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `zerg-work/ida32-w69/out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the
  ones encoded in the `dll-decomp` evidence file names.
- ida.dll evidence files in `dll-decomp`: `dll_netnode_is_available_100367770.c`,
  `dll_netnode_qhashlast_1003643a0.c`, `dll_netnode_qhashprev_1003643f0.c`,
  `dll_netnode_supstr_idx8_100364880.c`, `dll_rangeset_t_upper_bound_1003c5c60.c`,
  `dll_next_chunk_10007da20.c`, `dll_prev_chunk_10007e440.c`, `dll_xrefblk_t_next_to_1000b56b0.c`.
  All eight match my fresh ida.dll decompiles exactly after header stripping
  (`work/check_evidence.py`).
- Supporting decompiles: `FUN_100370950` (the shared query helper) and `swap64`
  (`0x1003b3bd0`) from ida.dll.
- Selection log: `work/pick_candidates.py`; chosen names in `work/names.txt`.
