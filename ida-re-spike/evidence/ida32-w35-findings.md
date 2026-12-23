# ida32-w35: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w35\proj` (`ida32w35`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`),
decompiled by name with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual
addresses (image base `0x100000000` for both builds).

## Selection check

Each name was taken from `ida32-dll-exports.txt`, intersected with the ida.dll twins that have
evidence files in `dll-decomp\`, and checked against the already-compared set (all
`ida32*-findings.md` files - every backticked identifier, table first cell and bold bullet name -
plus every ida32/ida64 F-entry of the report, whole-word matched): none of the eight appears in
that set (0 hits for each). For each, the twin evidence file exists, and this round's own ida.dll
decompilation is body-identical to the stored evidence file except resolved callee names
(`qfree` appears as unresolved `FUN()` in my `-noanalysis` import for rename_regvar and
set_debug_name; same call sites) - provenance column below.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `lock_segm` | `0x100081c50` | `0x100084760` | 18 | width-only | `dll_lock_segm_100084760.c` (body-identical) |
| `move_privrange` | `0x1001417e0` | `0x100138720` | 74 | width-only (64-bit-only `is_cvt64` guard path) | `dll_move_privrange_100138720.c` (body-identical) |
| `rename_regvar` | `0x10024d2d0` | `0x100258470` | 39 | width-only | `dll_rename_regvar_100258470.c` (two callee-name lines) |
| `set_purged` | `0x10024c170` | `0x100257200` | 32 | width-only | `dll_set_purged_100257200.c` (body-identical) |
| `get_alias_target` | `0x100279560` | `0x100285170` | 2 | width-only | `dll_get_alias_target_100285170.c` (body-identical) |
| `set_visible_func` | `0x100219490` | `0x100224560` | 30 | width-only | `dll_set_visible_func_100224560.c` (body-identical) |
| `qstrncmp` | `0x1004169f0` | `0x100425950` | 0 | identical | `dll_qstrncmp_100425950.c` (body-identical) |
| `set_debug_name` | `0x100095690` | `0x100098590` | 42 | width-only | `dll_set_debug_name_100098590.c` (four callee-name lines) |

Total: 237 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 301 + 8 = 309.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), RAM references
collapsed, `FUN_*`/`func_0x*`/`UNK_*`/`DAT_*`/`LAB_*`/labels collapsed, `xVarN`/`param_N`/stack
locals renamed, comments and `//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w35\diff-all.txt`; script `zerg-work\ida32-w35\normdiff.ps1`.

- **lock_segm** (18): kernel slot `+0x5a8` (ida32) vs `+0x668` (ida.dll) - the recurring -0xc0
  shift; segment container `+0x508` vs `+0x558`; parameter `undefined4 *` vs `undefined8 *` (EA);
  `+0x4f0` vs `+0x538` in the helper call. Same branch structure, same `0xffffffff` failure
  return, same refcount increment/decrement.
- **move_privrange** (74): parameter `int` vs `longlong`; `FUN(*VAR,0x1a,&STACK,8)` vs `0x10`
  (address-sized info buffer); kernel shift; kernel byte flag `+0x119` vs `+0x133`. The
  vector walk is 0x20 bytes per element in both builds (8 dwords in ida32 vs 4 qwords in ida64),
  and the field reads at `+4`/`+2` (dword index) vs `[2]`/`[1]` (qword index) resolve to the same
  byte offsets 0x10/0x8. The only conditional difference is the ida64-only `is_cvt64` guard
  `*(int *)(puVar9[3] + 0x18) != 4` in front of an extra call at `+0x6b` (plus condition
  reordering); the 32-bit-only build has no 64-bit mode, so that path is compiled out - the same
  guard pattern adjudicated as width-only in F433/F436/F500.
- **rename_regvar** (39): kernel shift; EA parameter `uint *` vs `ulonglong *`; BADADDR
  `0xffffffff` vs `0xffffffffffffffff`; regvar head field `+0x10` vs `+0x18` and func_t chunk
  array `+0x40`/count `+0x38` vs `+0x58`/`+0x50` (embedded-EA layout); per-entry stride 0x20 vs
  0x28 bytes. Same `_stricmp`/`is_uname`/`qstrdup` sequence and returns (0, -1, -3).
- **set_purged** (32): kernel shift; kernel offsets `+0x4f0` vs `+0x538` and `+0x17` vs `+0x2b`;
  EA parameter `int` vs `longlong`; `netnode_supset` value 4 vs 8 bytes (node number is
  address-sized). The object read through `FUN()` has its qword at `+8` vs `+0x10` and the same
  logical field at `+0x1c` vs `+0x30` (int-index arithmetic in both), same compare/assign
  branches. The xref iterator uses the same 0x28-byte record in both.
- **get_alias_target** (2): only the kernel slot `+0x5a8` vs `+0x668`; otherwise identical.
- **set_visible_func** (30): kernel shift; func_t EA field `+8` vs `+0x10`; kernel container
  `+0x538` vs `+0x588`; container count field at `+0x68` vs `+0x80` and element array pointer at
  `+0x70` vs `+0x88` (uniform +0x18 layout shift); element stride 8 vs 16 bytes (EA-bearing
  records). Same loop, same flag masking (`0x40`/`0xbf`), same `update_func` calls.
- **qstrncmp** (0): normalized decompilation identical; the cleanest pair of the round.
- **set_debug_name** (42): EA parameter `uint` vs `ulonglong`; kernel shift; `+0x5d8` vs
  `+0x698`; netnode-tree fields `+0x38`/`+0x48` vs `+0x40`/`+0x50`; stack key `uint[2]` vs one
  qword; `plVar8 + 7` (dword index) vs `plVar8[7]` (qword index) - same byte offset 0x38; node
  number compared as `*(uint *)(VAR + 4)` vs `(ulonglong)VAR[4]`. Same tree descent, same
  `interr(0x6c6)` guarded by `under_debugger`.

Provenance: my ida.dll decompilations match the stored `dll-decomp` evidence after normalization
(0 diff lines for five; rename_regvar 2 and set_debug_name 4 lines, all resolved-vs-unresolved
callee names only).

[done]
