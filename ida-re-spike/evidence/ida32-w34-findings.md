# ida32-w34: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w34\proj` (`ida32w34`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap, decompiled by name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual addresses (image base
`0x100000000` for both builds).

## Selection check

Each name was taken from `ida32-dll-exports.txt`, intersected with the ida.dll twins that have
evidence files in `dll-decomp\`, and checked against the already-compared set (all `ida32*-findings.md`
files plus every ida32/ida64 F-entry of the report, whole-word matched): none of the eight appears in
that set (0 hits for each). For each, the twin evidence file exists, and this round's own ida.dll
decompilation is body-identical to the stored evidence file except two resolved callee names
(`get_aflags` and `set_abits` appear as unresolved `FUN()` in my `-noanalysis` import; same call
sites) - provenance column below.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `get_octet` | `0x100079fe0` | `0x10007c8b0` | 52 | width-only | `dll_get_octet_10007c8b0.c` (body-identical) |
| `get_wide_value` | `0x10007a300` | `0x10007cbf0` | 21 | width-only (inlining + 64-bit-only guard) | `dll_get_wide_value_10007cbf0.c` (body-identical) |
| `get_data_value` | `0x100079cc0` | `0x10007c540` | 12 | width-only | `dll_get_data_value_10007c540.c` (body-identical) |
| `is_call_insn` | `0x1001de0b0` | `0x1001e7750` | 2 | width-only | `dll_is_call_insn_1001e7750.c` (body-identical) |
| `is_ret_insn` | `0x100094ce0` | `0x100097b80` | 10 | width-only | `dll_is_ret_insn_100097b80.c` (body-identical) |
| `get_manual_insn` | `0x1001ddda0` | `0x1001e7400` | 3 | width-only | `dll_get_manual_insn_1001e7400.c` (two callee-name lines) |
| `get_source_linnum` | `0x10007a0d0` | `0x10007c9a0` | 37 | width-only | `dll_get_source_linnum_10007c9a0.c` (body-identical) |
| `set_source_linnum` | `0x1001de7c0` | `0x1001e7ec0` | 10 | width-only | `dll_set_source_linnum_1001e7ec0.c` (two callee-name lines) |

Total: 147 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 293 + 8 = 301.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), RAM references
collapsed, `FUN_*`/`func_0x*`/`UNK_*`/`DAT_*`/`LAB_*`/labels collapsed, `xVarN`/`param_N`/stack locals
renamed, comments and `//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w34\diff-all.txt`; script `zerg-work\ida32-w34\normdiff.ps1`.

- **get_octet** (52): kernel slot `+0x5a8` (ida32) vs `+0x668` (ida.dll) - the recurring -0xc0 shift;
  the 4-byte length field at `+0xc` vs `+0x14`; the node number read as `(int)param_2[1]` vs the full
  64-bit `param_2[1]`; the pre-read bound check `node != -1` (32-bit BADADDR) vs
  `node < LIMIT-or-0xffffffffffffffff`, where the limit is selected by
  `*(*(lVar1+0x18)+0x18) == 8` - a 64-bit max-node guard with no 32-bit counterpart; the low-dword
  increment `*(int *)(param_2+1) = (int)param_2[1]+1` vs the full `param_2[1]++`; and the return type
  `undefined1` vs `ulonglong` (CONCAT71 preserves the undefined high byte). Same branch structure,
  same `interr(0xb1f)` and `under_debugger` paths, same memory-width selection, same final shift.
- **get_wide_value** (21): inlining/refactor, not logic. ida32 does the `+0x1d` EA adjustment inline,
  puts the EA in a 4-byte key buffer and calls `FUN_100355f00`, a two-line wrapper that loads the
  netnode tree at `kernel+0x5e8` and invokes `FUN_100359060` - the same inner `netnode_supval`
  (`0x100356d80`) calls - with an 8-byte out buffer, then returns `out-1` or `-1`. ida.dll calls one
  shared helper `FUN_10006f8a0`, which performs the same `+0x1d` adjustment and calls
  `FUN_100363a30` - the exact twin of `FUN_100355f00` (same two-line body: tree at `kernel+0x6a8`,
  then `FUN_100367970`, the inner ida.dll's `netnode_supval` uses) - and sets `*out = -1` on failure
  or `*out -= 1` on success, returning a status that `get_wide_value` ignores (it returns the buffer
  either way: `-1` on failure, value-1 on success, identical to ida32). The helper additionally
  carries the `is_cvt64` max-EA guard (`*(param_1[3]+0x18) == 4` mask at `param_1[3]+0x10`) that
  exists only in the 64-bit build, the same guard seen in `get_source_linnum` here and in
  F436/F433.
- **get_data_value** (12): parameter and stack widths (`uint *`/`int`/`uint` vs
  `ulonglong *`/`longlong`/`ulonglong`; 16- vs 32-byte stack buffer), kernel slot shift, mask
  `0xfffffffc` vs `0xfffffffffffffffc`, and the pointer cast in the null check. Same helpers, same
  read loop, same branches.
- **is_call_insn** (2): `*(undefined2 *)(param_1 + 0xc)` vs `+0x18` - the insn_t feature field offset
  (the 64-bit build's EA field is 8 bytes). Same `FUN(0x22,...)`, same `has_insn_feature(...,2)`, same
  `uVar2 < 0x80000000` test.
- **is_ret_insn** (10): kernel slot `+0x5a8` vs `+0x668` (two uses, one through `*plVar1`), insn_t EA
  field `*(undefined4 *)(param_1+8)` vs `*(undefined8 *)(param_1+0x10)`, stack-local types. Same
  `FUN(0x23,...)`, same `getinf_flag(3,0x40)`, same list walk and returns.
- **get_manual_insn** (3): `param_2` `undefined4` vs `undefined8` (EA) and one duplicate local
  declaration. Same aflags helper (`get_aflags` in the evidence), same
  `netnode_qgetblob(node, buf, 1, 0x2000, 0x453)`.
- **get_source_linnum** (37): kernel slot shift; kernel pointer-array index `0x97` vs `0x9d`;
  btree node key 4-byte at `+0x1c` vs qword at `+0x20`; flags word at `+4` dwords vs `+5` qwords
  (same key-width consequence); `netnode_supval` buffer 4 vs 8; return `int` vs `longlong`; and the
  ida.dll-only `is_cvt64` max-EA guard block. Same search loop, same early-out on `flags & 1`.
- **set_source_linnum** (10): parameter widths (`ulonglong`+`int` vs `undefined8`+`longlong`),
  `ea2node(param_1 & 0xffffffff)` vs `ea2node(param_1)`, `netnode_supset` buffer 4 vs 8 bytes. Same
  `set_abits` call, same tag 9, same `0x41`.

## Evidence

- Workspace: `C:\Users\palaa\code\zerg-work\ida32-w34\` (proj, decomp32, decomp64, norm32, norm64,
  prov, logs, normdiff.ps1, diff-all.txt).
- Import logs: `logs\import-ida32.log`, `logs\import-ida64.log`; decompile logs:
  `logs\decomp-ida32.log`, `logs\decomp-ida64.log`.
- Helper identity evidence: `decomp32\dll_0x100355f00_100355f00.c`,
  `decomp32\dll_netnode_supval_100356d80.c`, `decomp64\dll_0x10006f8a0_10006f8a0.c`,
  `decomp64\dll_0x100363a30_100363a30.c`, `decomp64\dll_netnode_supval_1003648c0.c`.
- Twin .c files under `ida-re\evidence\dll-decomp\` as listed in the table.
