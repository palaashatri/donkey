# ida32 vs ida.dll - eight more core exports (worker ida32-w10)

Worker: `ida32-w10`. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Private Ghidra 12.2 project: `zerg-work\ida32-w10\ida32w10` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap). Decompiled with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` by export name into
`zerg-work\ida32-w10\decomp32\` and `decomp64\`.

Selection: each of the eight was verified present in `ida32-dll-exports.txt`, absent from the
already-compared set (the 18 ida32 rounds recorded in `ida32core/more/next/next2/verdicts/w1..w9-findings.md`
plus F42's `get_license_manager`/`getinf`), and its ida.dll twin verified to have an evidence file in
`ida-re\evidence\dll-decomp`. All eight also have zero ida32 mentions in the report. None overlaps
any earlier round.

Normalization: addresses in the `0x1........` image range -> `ADDR` (`0x100000000` kept as
`LIMIT`), `FUN_*`/`func_0x*`/`thunk_FUN_*` -> `FUN`, `uRam/lRam*` globals -> `GLOBAL`,
`code_r0x*`/`joined_r0x*`/`LAB_*` -> `LABEL`, Ghidra stack/local temporaries -> `STACK`/`VAR`.
Numbers, hex offsets and C types are deliberately kept. Script: `zerg-work\ida32-w10\normalize_diff.py`;
full diffs: `zerg-work\ida32-w10\diff-all.txt`.

## Summary

| export | ida32 addr | ida.dll addr | diff lines | verdict |
|---|---|---|---|---|
| `patch_bytes` | `0x10007ba90` | `0x10007e3e0` | 4 | WIDTH-ONLY |
| `get_name_expr` | `0x1000949a0` | `0x100097840` | 6 | WIDTH-ONLY |
| `get_dword` | `0x100079d70` | `0x10007c5f0` | 12 | WIDTH-ONLY |
| `op_offset` | `0x1000c0540` | `0x1000c4000` | 12 | WIDTH-ONLY |
| `generate_disasm_line` | `0x100051080` | `0x100051a40` | 16 | WIDTH-ONLY |
| `op_enum` | `0x1000e5b60` | `0x1000e98e0` | 16 | WIDTH-ONLY |
| `get_16bit` | `0x100079a70` | `0x10007c2e0` | 29 | WIDTH-ONLY |
| `xrefblk_t_next_from` | `0x1000b2080` | `0x1000b5690` | 52 | WIDTH-ONLY |

Totals: 8/8 width-only, 0 genuine logic differences, 147 normalized diff lines.
No non-width difference survived examination; no control-flow or data-flow change was found.

Recurring width pattern in every pair: the kernel global object is reached at `+0x5a8` in
ida32 against `+0x668` in ida.dll (**+0xc0**, the shift already established by the earlier
rounds), and EA parameters are `int`/`undefined4` (32-bit) in ida32 against
`longlong`/`ulonglong`/`undefined8` in ida.dll.

## Per-function evidence

### patch_bytes (4 diff lines)
ida32 `0x10007ba90` vs ida.dll `0x10007e3e0` (`dll_patch_bytes_10007ba90.c` / `dll_patch_bytes_10007e3e0.c`).
Both are one-call wrappers: `FUN(*(undefined8 *)(GLOBAL + 0x5a8),param_1,param_2,param_3,&UNK)`.
Only `param_1` (`undefined4` -> `undefined8`, the EA) and the kernel offset differ.

### get_name_expr (6 diff lines)
ida32 `0x1000949a0` vs ida.dll `0x100097840`. Same single forwarded call to the kernel object;
differences are three parameter widths (`undefined4` vs `undefined8` for EA/pointer args) and
`GLOBAL + 0x5a8` vs `+0x668`.

### get_dword (12 diff lines)
ida32 `0x100079d70` vs ida.dll `0x10007c5f0`. The one candidate-looking hunk is EA masking:
ida32 calls `FUN_10006ae20(puVar1, param_1 + 2)` / `(puVar1, param_1 + 3)`, ida.dll computes
`param_1 + 2U & *(ulonglong *)(puVar1[3] + 0x10)` and the same mask on `+1` before the call.
The mask is the database address-space mask; in the 32-bit-only build it is `0xffffffff`, so
`(ea + k) & mask` folds to `ea + k`. Width consequence, no logic difference. Remaining lines:
kernel `+0xc0` shift and local types.

### op_offset (12 diff lines)
ida32 `0x1000c0540` vs ida.dll `0x1000c4000`. Same body: build a local `op_t`-style request
(`STACK = param_3`), call `FUN(*(undefined8 *)(GLOBAL + ...), param_1, param_2, &STACK)`.
Differences: three stack locals `undefined4` -> `undefined8`, four parameter widths, kernel
offset. Note `op_offset_ex` was already compared in F262; this is the plain `op_offset`.

### generate_disasm_line (16 diff lines)
ida32 `0x100051080` vs ida.dll `0x100051a40`. Same function body and constants (flag tests
`& 0x600) == 0x200`, `0xfff3ffff` mask, same `getinf_flag(0x2c, 0x20)` call). Differences are
`param_2` (`undefined4` -> `undefined8`, genflags-sized argument), one stack slot width, the
global `_DAT_101f9c240` vs `_DAT_101fb7140` (stack-cookie/global layout), and kernel offsets
`+0x5a8`/`+0x668`, `+0x200`/`+600`, `+0x2d8`/`+0x380`, `+0x368`/`+0x410`, `+0x580`/`+0x640`.
The sub-offsets shift by +0x58 and +0xa8 - pointer-sized members of the same global structure,
consistent with the per-structure shifts already recorded (e.g. +0x1f8/+0x250).

### op_enum (16 diff lines)
ida32 `0x1000e5b60` vs ida.dll `0x1000e98e0`. One examined candidate, dismissed as width:
`aiStackX_18[0] + (uint)param_4 * 0x1000000 + 1` (ida32, `int[4]`) vs
`alStackX_18[0] + ((ulonglong)param_4 << 0x38) + 1` (ida.dll, `longlong[2]`). 0x1000000 = 1<<24
and 0x38 = 56 = 8*8-8: both are "serial in the top byte of ea_t" - the shift is
`8*(sizeof(ea_t)-1)`. The buffer-length argument to the helper is likewise `4` vs `8`
(sizeof(ea_t)), and the buffer is the same 16 bytes. Remaining lines: parameter widths and
the kernel `+0xc0` shift.

### get_16bit (29 diff lines)
ida32 `0x100079a70` vs ida.dll `0x10007c2e0`. One examined candidate, dismissed: ida32 tests
`if (iStack_30 != -1)` before reading; ida.dll does
`uVar11 = 0x100000000; if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) uVar11 = 0xffffffffffffffff;`
then `if (uStack_40 < uVar11)`. This is the same `ea != BADADDR` validity test: in a 32-bit-EA
build BADADDR is `0xffffffff`, so `!= -1` is `< 0x100000000`, while ida.dll must consult the
IDB address size at run time. Same verdict as the earlier `add_func_ex` BADADDR hunk. Remaining
lines: EA parameter `int` -> `ulonglong`, local widths, kernel `+0xc0` shift, and decompiler
idiom `STACK + -1` vs `STACK - 1`.

### xrefblk_t_next_from (52 diff lines)
ida32 `0x1000b2080` vs ida.dll `0x1000b5690`. Two examined candidates, both width:
1. `xrefblk_t` layout: fields at `+9`/`+0xa`/`+0xb` and `param_1[1]` (uint, +4) in ida32 vs
   `+0x11`/`+0x12`/`+0x13` and `param_1[1]` (ulonglong, +8) in ida.dll - the EAs in the block
   are pointer-sized. Same code otherwise (`& 0x1f`, `>> 5 & 1`, `& 0x18`, `& 4`).
2. 64-bit range test against inf field 0x1a (the imagebase/limit bound). ida32 reads 8 bytes
   into `uStackX_18` and compares the 32-bit EA as `ea < (uint)low` / `high <= ea` - i.e.
   `low <= ea < high` split into 32-bit halves. ida.dll reads 0x10 bytes and tests
   `(ea < lo64) || (hi64 <= ea)` with one 64-bit EA. Same source comparison, 32-bit
   specialization.

## Note

The eight pick no low-value or already-seen functions: none appears in any prior ida32 findings
file, and each ida.dll evidence file named above pre-exists in `dll-decomp`.
