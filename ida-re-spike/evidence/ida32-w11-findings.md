# ida32 vs ida.dll - eight more core exports (worker ida32-w11)

Worker: `ida32-w11`. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Private Ghidra 12.2 project: `zerg-work\ida32-w11\ida32w11` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap). Decompiled with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` by export name into
`zerg-work\ida32-w11\decomp32\` and `decomp64\`.

Selection: each of the eight was verified present in `ida32-dll-exports.txt`, absent from the
already-compared set (the 19 ida32 rounds in `ida32core/more/next/next2/verdicts/w1..w10-findings.md`
plus F42's `get_license_manager`/`getinf`), and its ida.dll twin verified to have an evidence file
in `ida-re\evidence\dll-decomp`. One initial candidate, `get_func_cmt`, was rejected after it was
found in `ida32-w4-findings.md`, and was replaced by `get_jumptable_info`. None of the final eight
appears in any earlier ida32 comparison (report mentions of them are ida.dll-side coverage entries
only).

Normalization: addresses in the `0x1........` image range -> `ADDR` (`0x100000000` kept as
`LIMIT`), `FUN_*`/`func_0x*`/`thunk_FUN_*` -> `FUN`, `uRam/lRam*` globals -> `GLOBAL`,
`code_r0x*`/`joined_r0x*`/`LAB_*` -> `LABEL`, Ghidra stack/local temporaries -> `STACK`/`VAR`.
Numbers, hex offsets and C types are deliberately kept. Script: `zerg-work\ida32-w11\normalize_diff.py`;
full diffs: `zerg-work\ida32-w11\diff-all.txt`.

## Summary

| export | ida32 addr | ida.dll addr | diff lines | verdict |
|---|---|---|---|---|
| `get_first_cref_from` | `0x1000b18f0` | `0x1000b4cc0` | 31 | WIDTH-ONLY (helper inlined in ida32) |
| `get_jumptable_info` | `0x1001ddce0` | `0x1001e7300` | 43 | WIDTH-ONLY |
| `get_opinfo` | `0x10007a000` | `0x10007c8d0` | 4 | WIDTH-ONLY |
| `get_segment_cmt` | `0x100081a40` | `0x100084550` | 16 | WIDTH-ONLY |
| `get_switch_info` | `0x1001ddef0` | `0x1001e7560` | 8 | WIDTH-ONLY |
| `set_func_cmt` | `0x1002192b0` | `0x100224380` | 121 | WIDTH-ONLY |
| `set_opinfo` | `0x10007c110` | `0x10007eaf0` | 4 | WIDTH-ONLY |
| `set_segment_cmt` | `0x100081d90` | `0x100084920` | 121 | WIDTH-ONLY |

Totals: 8/8 width-only, 0 genuine logic differences, 348 normalized diff lines.
No non-width difference survived examination; no control-flow or data-flow change was found.

Recurring width pattern in every pair: the kernel global object is reached at `+0x5a8` in ida32
against `+0x668` in ida.dll (**+0xc0**, the shift already established by the earlier rounds), EA
parameters are `int`/`undefined4` (32-bit) in ida32 against `longlong`/`ulonglong`/`undefined8`
in ida.dll, and the stack-cookie global differs (`_DAT_101f9c240` vs `_DAT_101fb7140`).

## Per-function evidence

### get_first_cref_from (31 diff lines)
ida32 `0x1000b18f0` vs ida.dll `0x1000b4cc0` (`dll_get_first_cref_from_1000b4cc0.c`).
ida.dll is one call `FUN_1000b29f0(kernel, &cref, ea)` followed by a type-byte store at
`kernel + 0x730`. ida32 has the body of that helper inlined: tail test `(get_flags(ea) & 0x600)
== 0x200`, head resolution, the EA bound test, then either `type = 0x15` or a call to the
low-level worker, and the same type-byte store at `kernel + 0x6d8`. Examined and dismissed:
1. The inlined bound test is `head == -1` in ida32, while in ida.dll (inside
   `FUN_1000b29f0`) it is `head < 0x100000000`, raised to `0xffffffffffffffff` only when the
   IDB address size is 8 - the same BADADDR/MAXEA specialization recorded for `get_entry`
   (F132) and `get_16bit` (ida32-w10).
2. Decompiling the workers directly proves they are twins: ida32 `FUN_1000af5b0` vs ida.dll
   `FUN_1000b2b40` - identical body, `*param_2 = 0xffffffff` vs `0xffffffffffffffff`, kernel
   `+0x6d9` vs `+0x731`, `param_1 + 0xc3` vs `+0xce`. The helper `FUN_1000b29f0` was simply
   inlined by the ida32 build and not by the ida.dll build; no behavior change.

### get_jumptable_info (43 diff lines)
ida32 `0x1001ddce0` vs ida.dll `0x1001e7300` (`dll_get_jumptable_info_1001e7300.c`).
Same body: `ea2node`, `netnode_supval(node, 4, buf, len)`, early-out when fewer than 2 entries,
then two `unpack_dd` reads. ida.dll requests `0x14` bytes instead of `10` (the record is
`4 + 2*sizeof(ea_t)` shaped), and for each field branches on the IDB address size: `unpack_dq`
for an 8-byte EA, else `unpack_dd` with `0xffffffff` sign-extended to `0xffffffffffffffff`.
The output record is `undefined4 *` vs `undefined8 *`, so its second EA field sits at `+4` vs
`+8`. All width.

### get_opinfo (4 diff lines)
ida32 `0x10007a000` vs ida.dll `0x10007c8d0` (`dll_get_opinfo_10007c8d0.c`). One forwarded
kernel call `FUN(kernel, param_1, param_2, param_3, param_4)`. Only `param_2` (the EA,
`undefined4` -> `undefined8`) and the kernel offset `+0x5a8` vs `+0x668` differ.

### get_segment_cmt (16 diff lines)
ida32 `0x100081a40` vs ida.dll `0x100084550` (`dll_get_segment_cmt_100084550.c`). Same body
reading the segment-comment supstr. Differences are the output-buffer pointer
(`undefined4 *` vs `undefined8 *`), the kernel `+0xc0` shift, the segment container
`+0x4f0` vs `+0x538` (**+0x48**) and its inner field `+0x508` vs `+0x558` (**+0x50**), plus one
`(longlong)` cast on the netnode argument. Pointer-sized struct members, no logic change.

### get_switch_info (8 diff lines)
ida32 `0x1001ddef0` vs ida.dll `0x1001e7560` (`dll_get_switch_info_1001e7560.c`). Same body:
`ea2node`, supstr into a 1024-byte buffer, deserialize, then the two identical flag masks
(`0xfffeffff` when bit 0 is clear; `0xfff7bffd` when kernel type `0xd` and `& 0x84002 ==
0x84002`), then the same post-processing call. Differences: `param_2` EA width, the 16-byte
node/tag stack record typed `undefined4[4]` vs `undefined8[2]`, the kernel type field
`+0x2dc` vs `900` (0x384, **+0xa8**), and the stack-cookie global. All layout.

### set_func_cmt (121 diff lines)
ida32 `0x1002192b0` vs ida.dll `0x100224380` (`dll_set_func_cmt_100224380.c`). Same control
flow on both sides: null guard against kernel `+0x550` vs `+0x5a8`; notify `FUN(0x38, ...)`;
`ea2node`; delta type `0x43`/`0x52`; empty-comment path probes the record length, reads the
record (8 vs `0x10` buffer, `dd` vs `dq`+sign-extension by address size, magic `0x1020304`,
in-bounds checks), deletes the old value and notifies `FUN(0x39, ...)`; non-empty path takes
the short `netnode_supset(ea, text, len+1)` branch below 0x3ff bytes, else the multi-line
branch (`netnode_check`, header write of 8 vs `0x10` bytes, per-line `supset` with an `int` vs
`longlong` index). Every hunk is a parameter/local width, a kernel/container offset shift, or
decompiler shaping of the same branches; no differing condition or call order.

### set_opinfo (4 diff lines)
ida32 `0x10007c110` vs ida.dll `0x10007eaf0` (`dll_set_opinfo_10007eaf0.c`). One forwarded
kernel call. Only `param_1` (the EA, `undefined4` -> `undefined8`) and the kernel offset differ.

### set_segment_cmt (121 diff lines)
ida32 `0x100081d90` vs ida.dll `0x100084920` (`dll_set_segment_cmt_100084920.c`). The same
supval-record writer as `set_func_cmt`, for segment comments: container `+0x4f0` vs `+0x538`,
inner field `+0x508` vs `+0x558`, notify argument `+0x510` vs `+0x560` (all **+0x48/+0x50**),
plus the identical set of width-driven hunks (`dd`/`dq` + sign-extension, 8 vs `0x10` record
sizes, pointer-sized locals and netnode arguments). Width only.

## Note

The eight pick no low-value or already-seen functions: none appears in any prior ida32 findings
file, and each ida.dll evidence file named above pre-exists in `dll-decomp` (all eight fresh
ida64 decompilations resolved to the same addresses as the evidence files).
