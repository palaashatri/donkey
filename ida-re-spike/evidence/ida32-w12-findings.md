# ida32 vs ida.dll - eight more core exports (worker ida32-w12)

Worker: `ida32-w12`. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Private Ghidra 12.2 project: `zerg-work\ida32-w12\ida32w12` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap). Decompiled with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` by export name into
`zerg-work\ida32-w12\decomp32\` and `decomp64\`.

Selection: each of the eight was verified present in `ida32-dll-exports.txt`, absent from the
already-compared set (the 20 ida32 rounds in `ida32core/more/next/next2/verdicts/w1..w11-findings.md`
plus F42's `get_license_manager`/`getinf` - a word-boundary grep over every `ida32*-findings.md`
returns 0 hits for all eight), and its ida.dll twin verified to have an evidence file in
`ida-re\evidence\dll-decomp`. Report mentions of the eight are ida.dll-side coverage entries only
(their quoted addresses equal my 64-bit decompile addresses, e.g. `set_segm_start 0x10020efe0`
in F300).

Normalization: addresses in the `0x1........` image range -> `ADDR` (`0x100000000` kept as
`LIMIT`), `FUN_*`/`func_0x*`/`thunk_FUN_*` -> `FUN`, `uRam/lRam*` globals -> `GLOBAL`,
`code_r0x*`/`joined_r0x*`/`LAB_*` -> `LABEL`, Ghidra stack/local temporaries -> `STACK`/`VAR`.
Numbers, hex offsets and C types are deliberately kept. Script: `zerg-work\ida32-w12\normalize_diff.py`;
full diffs: `zerg-work\ida32-w12\diff-all.txt`.

## Summary

| export | ida32 addr | ida.dll addr | diff lines | verdict |
|---|---|---|---|---|
| `append_cmt` | `0x1001dd790` | `0x1001e6d40` | 6 | WIDTH-ONLY |
| `find_byte` | `0x1001e41a0` | `0x1001ed8a0` | 10 | WIDTH-ONLY |
| `get_fixup` | `0x10009ab80` | `0x10009dcb0` | 19 | WIDTH-ONLY |
| `get_first_dref_from` | `0x1000abea0` | `0x1000af330` | 35 | WIDTH-ONLY |
| `get_first_cref_to` | `0x1000b19c0` | `0x1000b4d20` | 33 | WIDTH-ONLY |
| `get_import_module_name` | `0x1002f6150` | `0x100302af0` | 6 | WIDTH-ONLY |
| `get_entry_qty` | `0x100242620` | `0x10024d890` | 5 | WIDTH-ONLY |
| `set_segm_start` | `0x100204df0` | `0x10020efe0` | 97 | WIDTH-ONLY |

Totals: 8/8 width-only, 0 genuine logic differences, 211 normalized diff lines.
No non-width difference survived examination; no control-flow or data-flow change was found.

Recurring width pattern in every pair: the kernel global object is reached at `+0x5a8` in ida32
against `+0x668` in ida.dll (**+0xc0**, the shift already established by the earlier rounds), EA
parameters are `int`/`uint`/`undefined4` (32-bit) in ida32 against `longlong`/`ulonglong`/
`undefined8`/pointer (64-bit) in ida.dll, `BADADDR` is `0xffffffff` vs `0xffffffffffffffff`, and
the stack-cookie global differs (`lRam0000000101fc2c48` vs `lRam0000000101fddb40`).

## Per-function evidence

### append_cmt (6 diff lines)
ida32 `0x1001dd790` vs ida.dll `0x1001e6d40` (`dll_append_cmt_1001e6d40.c`).
Identical body (empty-comment early-out, read existing comment, trailing-text dedup, newline +
append through `qvector_reserve`, store via `FUN` or the `+0x538`/`+0x588` path). Differences:
`param_1` `undefined4` -> `undefined8` (EA), kernel `+0x5a8` -> `+0x668`, and the alternate store
path `FUN(lVar1 + 0x538)` -> `FUN(lVar1 + 0x588)` (container member moved +0x50). Width.

### find_byte (10 diff lines)
ida32 `0x1001e41a0` vs ida.dll `0x1001ed8a0` (`dll_find_byte_1001ed8a0.c`).
Same body: build a 0x50-byte search pattern from the byte, build the result vector, call the
low-level searcher, free both vectors. Differences: return type `undefined4` -> `undefined8`,
`param_1`/`param_2` `int` -> `longlong`, two `int` stack slots -> `longlong`, kernel `+0x5a8` ->
`+0x668`. Width.

### get_fixup (19 diff lines)
ida32 `0x10009ab80` vs ida.dll `0x10009dcb0` (`dll_get_fixup_10009dcb0.c`).
Same body: binary search of the fixup tree (key field at `+0x1c` 4-byte in ida32 vs `+0x20`
8-byte in ida.dll), then fill the caller's `fixup_desc_t` and return 1, or return 0 on miss.
Differences: `param_2` `uint` -> `ulonglong`; tree root member `+0x760` -> `2000` (0x7d0);
the descriptor stores differ in shape - ida32 writes 3 qwords (`node[4..6]`), ida.dll writes
5 qwords (`node[5..9]`). That is the descriptor's own layout: it holds 4 pointer-sized members
(`ea`, `off`, `displ`, ...) plus a 4-byte type; in ida32 each is 4 bytes (6 dwords = 24 bytes),
in ida.dll the pointer-sized fields are 8 bytes (4*8 + type/padding = 40 bytes = 5 qwords).
Same fields, same order, no extra data. Width.

### get_first_dref_from (35 diff lines)
ida32 `0x1000abea0` vs ida.dll `0x1000af330` (`dll_get_first_dref_from_1000af330.c`).
Same body: either the low-level path (`FUN(kernel, ea)` -> `func(...,100)` -> `func(...,0x1064)`
-> `FUN(kernel, ...)`) or the tree walk when `kernel+0x6d9`/`+0x731` is set; both store the
resulting type byte at `kernel+0x6d8`/`+0x730` and return the xref EA. Differences: `param_1`
`uint` -> `ulonglong`; kernel `+0x5a8` -> `+0x668`; the stack EA buffer `undefined4[2]` ->
`undefined8`; tree node key `*(uint *)(node+0x1c)` -> `node[4]` (`+0x20`); payload read
`*(uint *)(node+4)` -> `node[5]` and flag byte `node+0x24` -> `node[6]` (`+0x30`); segment
container `puVar1[0xb8]` -> `puVar1[0xc3]`; sentinel `(int)VAR == -1` / `return 0xffffffff` ->
`VAR == -1` / `return -1`. Every change is a 32-bit vs 64-bit field, offset shift or the
BADADDR width. Width.

### get_first_cref_to (33 diff lines)
ida32 `0x1000b19c0` vs ida.dll `0x1000b4d20` (`dll_get_first_cref_to_1000b4d20.c`).
Same body: `FUN(kernel, ea, 4)` type probe, then either the code path (set type 0x15, resolve
`FUN(kernel, ea)`) or the data path (`FUN(kernel, &out, ea)`), store the type byte at
`kernel+0x6d8`/`+0x730`, return the EA. Differences: `param_1` `undefined4` -> `undefined8`;
output buffer `uint` + `undefined1` -> `longlong` + `undefined1`; kernel shift; the
`goto LABEL`/`return STACK` restructuring is decompiler presentation of the same default
`-1` return; `(int)VAR == -1` -> `STACK == -1`. Width.

### get_import_module_name (6 diff lines)
ida32 `0x1002f6150` vs ida.dll `0x100302af0` (`dll_get_import_module_name_100302af0.c`).
Same body: bounds check against the import-module count and one name lookup. Differences:
kernel `+0x5a8` -> `+0x668`, count member `+0xe5` -> `+0xf0`, container `+0xdc` -> `+0xe7`
(both +0xb), and a `(longlong)(int)param_2` cast on the index. Width.

### get_entry_qty (5 diff lines)
ida32 `0x100242620` vs ida.dll `0x10024d890` (`dll_get_entry_qty_10024d890.c`).
Same body: one call `func(kernel + entry_container, *kernel, BADADDR, 0x41)`. Differences:
kernel `+0x5a8` -> `+0x668`, container `+0xeb` -> `+0xf8` (+0xd), `0xffffffff` ->
`0xffffffffffffffff`. Width.

### set_segm_start (97 diff lines)
ida32 `0x100204df0` vs ida.dll `0x10020efe0` (`dll_set_segm_start_10020efe0.c`).
Same body: resolve the segment (`FUN(kernel+0x9e)`), early-out when start unchanged or past the
end, adjust path when the new start is below the base, else move the segment start through the
same sequence of helpers (`FUN(0x15,...)`, boundary checks, `getinf(4)/setinf(4,...)`, `interr`
0x99/0x4e4, `callui(1)`). Differences are all widths/layout:
1. `param_1` `undefined4` -> `undefined8`, `param_2` `uint` -> `undefined *` (EA).
2. Segment container `kernel + 0x9e` -> `+0xa7` (0x4f0 -> 0x538, the +0x48 already recorded for
   `get_segm_class`/`get_segment_cmt`); segment fields `[1]`/`[6]` read as 4-byte `uint` in ida32
   vs 8-byte `ulonglong`/`ushort` in ida.dll.
3. Sub-object field `puVar3[3] + 8` -> `+0x18`; the post-insert segment member `+0x18` -> `+0x2c`.
4. Two 4-byte stack slots (`uStackX_8`/`uStackX_c`) -> two 8-byte slots (`puStack_40`/`puStack_38`).
5. Netnode record buffer: `netnode_supval(...,buf,4,...)` / `netnode_supset(...,buf,4,...)` with a
   `uint` buffer -> `...,&buf,8,...` with an 8-byte buffer, and the `buf[0] != 0` test becomes the
   8-byte `buf != 0` (one EA-sized record).
6. Operand order in the min/max swaps is flipped between the two decompiles, but the same
   (min,max) pair reaches the same callee; `uStackX_8` reload disappears because the value lives
   in the wider variable. Width.

No control-flow or data-flow change survived examination.
