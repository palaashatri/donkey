# ida32-w71 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w71 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w71/ghidra` (`ida32w71`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w71/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w71/work/diffs/` (driver `work/diff_pairs.py`, results
`work/diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection

`work/pick_candidates.py` checked every one of the 1,896 names in `ida32-dll-exports.txt`
against whole-token mentions in all 185 `*findings.md` files under `ida-re/evidence`
(the same deliberately conservative over-approximation of the compared union used by the
earlier ida32 rounds) and required an ida.dll evidence file `dll_<name>_<addr>.c` in
`dll-decomp`: 882 candidates. Each of the eight below has **zero whole-token mentions** in
every findings file (`work/verify_not_compared.py`: findings_hits=0), is not one of the
seven known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and
exists in `ida32-dll-exports.txt` with an ida.dll evidence file. The report's mentions of
these names were checked individually: all are ida.dll-family coverage lists (F-entries
grouping already-decompiled ida.dll exports), none is an ida32 comparison. No ida32-side
evidence file existed for any of them before this round.

## Method

Normalization: strip `// requested/resolved` headers; drop Ghidra plate comments;
neutralize `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000),
address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, `lRam`,
`Stack`, `Var`, ...) and stack-temporary renames. Numbers, struct offsets and C types are
kept so width/layout differences stay visible. `raw` = changed lines (both sides) of the
un-normalized unified diff; `diffA` = after address normalization; `diffW` = residual
after a second pass unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`,
32/64-bit shift masks and qword/dword memory ops).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| add_sourcefile | 0x100078dc0 | 0x10007b570 | 26 | 22 | 20 | WIDTH-ONLY |
| auto_apply_tail | 0x1000ecd50 | 0x1000f16d0 | 46 | 42 | 40 | WIDTH-ONLY |
| build_strlist | 0x1002db0e0 | 0x1002e7690 | 12 | 12 | 12 | WIDTH-ONLY |
| calc_frame_offset | 0x10024b880 | 0x100256900 | 6 | 6 | 4 | WIDTH-ONLY (effectively identical) |
| change_segment_status | 0x100079060 | 0x10007b820 | 58 | 42 | 38 | WIDTH-ONLY |
| create_align | 0x100079430 | 0x10007bc10 | 66 | 66 | 66 | WIDTH-ONLY (max_ea guard) |
| delete_all_xrefs_from | 0x1000b17b0 | 0x1000b4b50 | 53 | 51 | 51 | WIDTH-ONLY (max_ea clamp) |
| determine_rtl | 0x10021e870 | 0x100229ac0 | 93 | 79 | 79 | WIDTH-ONLY |

Totals: 360 raw diff lines, 320 after address normalization, 310 after width
unification. All eight are width-only; **no new logic difference** was found. The
logic-differing set stays at seven.

## Per-function notes

### add_sourcefile (ida32 0x100078dc0 vs ida 0x10007b570) - WIDTH-ONLY
Same guard `param_3 == 0 || param_2 <= param_1` -> false, same call sequence into the
`source_file` container (`FUN(lVar2, param_1, param_2, 1)`, insert of a 3-field record,
`qstrdup` of the name, and `qfree` on failure). Kernel handle `+0x5a8` vs `+0x668` and the
container sub-object `+0x428` vs `+0x448` (embedded object whose fields include EAs -
layout shift). Stack record slots `uStack_18/14/10` vs `uStack_28/20/18`: two EA fields
plus a pointer, 4+4+4 vs 8+8+8 bytes. Return `bool` in both.

### auto_apply_tail (ida32 0x1000ecd50 vs ida 0x1000f16d0) - WIDTH-ONLY
Same loop over the notification-point table (`*piVar == 0x23`), same `getinf(10)` mask
test, same auto_apply decision and the same `interr(0x2c)+swi(3)` fallthrough when not
under a debugger. Kernel `+0x5a8` vs `+0x668`; `*plVar2 + 0x520` vs `+0x5e0` (kernel
sub-object); `plVar2 + 0xa7` vs `+0xb1` and `+0x38` vs `+0x50` are pointer-index vs
byte-offset forms of the same fields in the widened kernel object; the netnode-style
record buffer is one EA (`auStackX_8[2]` 4 bytes vs `uStackX_8` 8 bytes) with the same
`0x41` tag. Return `void`.

### build_strlist (ida32 0x1002db0e0 vs ida 0x1002e7690) - WIDTH-ONLY
One virtual call `(**(code **)(*(int *)(kernel_slot) + 0x48))(subobject + 0x48, &out)`
in both builds. The `out` parameter is an EA-sized value: ida32 initializes one 4/8-byte
slot to 0xffffffffffffffff, ida64 initializes a 16-byte pair (`uStack_18`, `uStack_10`) to
the same 64-bit sentinel. Kernel `+0x628` vs `+0x6e8`. Return `void`.

### calc_frame_offset (ida32 0x10024b880 vs ida 0x100256900) - WIDTH-ONLY (effectively identical)
Thin forwarder `FUN(*(undefined4 *)(kernel + 0x5a8), param_1, param_3, param_4, param_2)`;
the only difference is the kernel slot `+0x5a8` vs `+0x668` and the `undefined4` vs
`undefined8` kernel handle load. Same argument order.

### change_segment_status (ida32 0x100079060 vs ida 0x10007b820) - WIDTH-ONLY
Same body: lock (`FUN(param_1,1)`), loader-flag test `puVar3[0x50]` vs `[0x51]`, same
`FUN(puVar3, ...)` calls, same `segment_t` flag word update at `param_1 + 6` (dword index 6
= byte 0x18) vs `(int)param_1 + 0x2c` - the `segment_t` field moved with EA/pointer
widening - same list update on the kernel queue (`puVar3 + 0x53` vs `+0x54`,
`+0x5c` vs `+0x5d`), same `update_segm`, same `callui(1)` and `FUN(*puVar3,3,...|0x100)`
refresh, same unlock. List nodes are `FUN(0x28)` vs `FUN(0x38)` and freed with the same
size (node holds two pointers + EA + flags). Return `int`.

### create_align (ida32 0x100079430 vs ida 0x10007bc10) - WIDTH-ONLY (max_ea guard)
Same power-of-2 validation (`param_3 < 0x21`), bit-count loop, same two kernel queries
(`FUN(uVar1, param_2 + param_1)`, `FUN(uVar1, param_1, iVar3, iVar5)`), same range check
and same `create item 0xb0000000` call, same `netnode_supset(param_1, 0x11, buf, 4, 0x41)`
store and return 1. Differences:
- EA `int` vs `ulonglong`, BADADDR `0xffffffff` vs `0xffffffffffffffff`, shift mask `0x1f` vs `0x3f`;
- alignment rounding `(param_1 - 1 + (1<<n)) & -(1<<n)` vs the mask form `(uVar5 + param_1) & ~uVar5` - algebraically the same for a power of two;
- ida64 has one extra guard after `param_1 = lVar8 + param_1`:
  `if (*(int *)(lVar3 + 0x18) == 4 && ((int)(param_1 >> 0x20) == -1 || == 1)) param_1 &= *(ulonglong *)(lVar3 + 0x10);`
  i.e. truncate to `max_ea` only when the database address size is 4 bytes. ida32 has no
  such guard because its address size is always 4 - the same width-derived class already
  seen in the get_32bit/get_wide_word rounds (ida32-w16/ida32-w34);
- the 5th `netnode_supset` argument prints as `CONCAT44(uVar10, 0x41)` where `uVar10` is the
  `0xffffffff` BADADDR constant stored just above; the meaningful low 32 bits are `0x41`
  as in ida32 - decompiler artifact of the widened argument, not a value change.

### delete_all_xrefs_from (ida32 0x1000b17b0 vs ida 0x1000b4b50) - WIDTH-ONLY (max_ea clamp)
Same two paths keyed on kernel flag byte (`+0x6d9` vs `+0x731`): a simple `FUN(lVar1, &cursor, ea)`
iteration, or the xref-blk iterator `FUN(&cursor, kernel + 0x588 vs +0x5e0, ea, delta, &ea_out, &delta_out)`.
Both delete (same `(flags & 0x20) == 0 && 1 < (byte)(flags - 4)` filter) and finally call
`FUN(lVar1, param_1, param_2)` and store `param_1` at `+0x6a8` vs `+0x700`. In the
iterator path ida64 clamps the delta: `delta = 1; if (ea <= *(uint *)(*(int *)(lVar1+0x18)+0x10)) delta = max_ea - ea;`
while ida32 computes it unconditionally - the max_ea clamp again (32-bit max_ea is fixed,
so no branch is needed). `param_1` is `int` vs `uint` (EA width). Same control flow.

### determine_rtl (ida32 0x10021e870 vs ida 0x100229ac0) - WIDTH-ONLY
Same `switch (FUN(*puVar2, 5))` over file types 4..0x19 selecting the same `&UNK` loader
description pointers, same `get_loader_name(auStack_418, 0x400)` in case 0x11, same
`get_ea_name` + `clr_abits(ea, 0x400)` (named `clr_abits` in the evidence project, an
unnamed `func_0x...` in this noanalysis project) for unnamed input, same linked-list
walk with `FUN(0x20)` vs `FUN(0x28)` node allocation and matching free size, same stack
cookie check `_DAT_... ^ (uint)auStack_468` (different global address). Kernel `+0x5a8`
vs `+0x668`. Differences are variable renames, address constants and scalar widths only.

## Evidence summary
- Decompiles: `zerg-work/ida32-w71/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the ones encoded in
  the `dll-decomp` evidence file names.
- Provenance: `work/diff_pairs.py` compares each ida.dll decompile with its recorded
  `dll-decomp` evidence file after dropping the 3-line header - seven byte-identical,
  `determine_rtl` differs on 2 lines only because the evidence project has `clr_abits`
  analyzed and named while this `-noanalysis` project shows it as `func_0x...` (no code
  difference).
- Selection logs: `work/pick_candidates.py`, `work/verify_not_compared.py`,
  `work/candidates.txt`; diff driver `work/diff_pairs.py`, `work/diff-results.json`,
  per-pair diffs in `work/diffs/`.
