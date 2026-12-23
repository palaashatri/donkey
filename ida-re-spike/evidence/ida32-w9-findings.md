# ida32-w9: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker `ida32-w9` (swarm). Compared eight core exports of `ida32.dll` (32-bit address-size
build, AMD64 host PE, image base `0x100000000`) against their `ida.dll` twins (64-bit
address-size engine, image base `0x100000000`), after verifying each name is NOT in the
already-compared list (F42, F124, F132, F177, F315, F332, F340, F341, F349, F372, F381,
F384, F385, F394, F396, F400, F404 and the `ida32*` findings files).

## Method

- Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w9\ida32w9` (Ghidra
  12.2 PUBLIC, 8 GB heap, `JAVA_HOME` = jdk-25.0.5.103-hotspot), ONE import each of
  `ida32.dll` and `ida.dll` with `-noanalysis`.
- Decompiled by export name with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into
  `decomp32\` and `decomp64\` (logs `import-decompile-ida32.log` / `import-decompile-ida64.log`).
- `normalize_diff.py` (this workspace) normalizes image addresses (9-hex-digit symbols,
  `func_0x...` call-throughs, 16-hex-digit data globals) and produces a unified diff per
  export (`diff-report.txt`). Struct offsets, constants and types are deliberately NOT
  normalized, so width/layout differences stay visible.
- The `ida.dll` side decompiled here is byte-identical to the recorded evidence files in
  `ida-re\evidence\dll-decomp\` for all eight names (verified line by line).
- `get_item_end`'s export thunk was re-checked in raw disassembly with `DumpRange.java`
  (logs `dump-ida64-get_item_end.log` / `dump-ida32-get_item_end.log`).

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `get_byte` | `0x100079c20` | `0x10007c4a0` | 28 / 28 | 6 | width only |
| `get_wide_dword` | `0x10007a2e0` | `0x10007cbd0` | 40 / 40 | 12 | width only (32-bit specialization) |
| `put_qword` | `0x1001de470` | `0x1001e7b60` | 51 / 52 | 75 | width only |
| `get_item_end` | `0x100079f60` | `0x10007c820` | 105 / 124 | 169 | width only (32-bit specialization) |
| `add_entry` | `0x1002424f0` | `0x10024d760` | 11 / 11 | 6 | width only |
| `get_flags_ex` | `0x100079db0` | `0x10007c630` | 72 / 72 | 34 | width only |
| `get_extra_cmt` | `0x100209900` | `0x100213f90` | 12 / 12 | 10 | width only |
| `parse_decl` | `0x100265a00` | `0x100271580` | 11 / 11 | 4 | width only |

Total: 316 normalized diff lines, no logic difference.

## Per-export evidence

### get_byte (ida32 `0x100079c20` vs ida.dll `0x10007c4a0`; 6 diff lines)
- Signature `get_byte(undefined4 param_1)` vs `(undefined8 param_1)` - 4- vs 8-byte EA.
- Kernel context global `lRam...` `+0x5a8` vs `+0x668` (the established `-0xc0` shift).
- Same single `func_...` call afterwards.

### get_wide_dword (ida32 `0x10007a2e0` vs ida.dll `0x10007cbd0`; 12 diff lines)
- Signature `int` vs `longlong` EA parameter; kernel global `+0x5a8` vs `+0x668`.
- Internal label address differs (`code_r0x...`).
- ida.dll computes `FUN(puVar1, *(ulonglong *)(puVar1[3] + 0x10) & param_1 + 2U)`; ida32
  computes `FUN(puVar1, param_1 + 2)`. The missing mask is the 64-bit-only `max_ea` clamp
  (same pattern already classified width-only in get_entry / plan_and_wait); with a 32-bit
  EA type the mask is a no-op and was compiled out.

### put_qword (ida32 `0x1001de470` vs ida.dll `0x1001e7b60`; 75 diff lines)
- EA parameter `int` vs `longlong`; kernel global `+0x5a8` vs `+0x668`.
- Local holding `param_1 + 4` is `int` (ida32) vs `longlong` (ida.dll); remaining hunks are
  decompiler register naming (`lVar1`/`iVar6`, `uVar8`/`uVar7`, ...).
- Identical call sequence in both builds: dbnetnode check `(*node,3,0x20)`, writes at
  `ea`, `ea+4`, `ea+6`, `ea+7` with the same shifts/masks (`& 0xffffffff`, `* '\x02' & 0x3f`,
  `& 0x3f`) and the same final 3-argument call.

### get_item_end (ida32 `0x100079f60` vs ida.dll `0x10007c820`; 169 diff lines)
- Both exports are thunks: ida.dll `JMP 0x10006dd90`, ida32 `JMP 0x10006c030` (raw dump).
- BADADDR is `0xffffffff` (ida32) vs `0xffffffffffffffff` (ida.dll).
- ida.dll first computes `max_ea` = `0x100000000`, or `-1` when the database is
  8-bit-addressed (`*(int *)(*(longlong *)(kernel + 0x18) + 0x18) == 8`), and skips the
  work when `param_1 == max_ea`. ida32 hardcodes `if (param_1 == -1) return 0xffffffff;` -
  in the 32-bit build both 64-bit cases collapse to `0xFFFFFFFF`, so the db-width branch
  is compiled out (32-bit specialization, same class as earlier rounds).
- Kernel/struct field offsets all shrink with 4-byte fields: cached EA `+0x3d4` vs
  `+0x3e8`, `+0x300` vs `+0x308`, `+0x318` vs `+0x320`, result `+0x3d8` vs `+0x3f0`.
- Tree node: 4-byte key at `+0x1c` vs 8-byte key at `+0x20`, length at `+0x20` vs `+0x28`,
  flags at `+0x24` vs `+0x30`; the end computation is the same `start + length`.
- Overflow guard `~uVar9 < uVar8` (ida32) is algebraically the same as
  `max_ea - uVar10 < uVar7` (ida.dll) with `max_ea = 0xFFFFFFFF`.
- Both paths end in the same `swi(3)` trap.

### add_entry (ida32 `0x1002424f0` vs ida.dll `0x10024d760`; 6 diff lines)
- First two EA parameters `undefined4` vs `undefined8`; kernel global `+0x5a8` vs `+0x668`.
- Same single call with all six arguments forwarded.

### get_flags_ex (ida32 `0x100079db0` vs ida.dll `0x10007c630`; 34 diff lines)
- EA parameter `uint` vs `ulonglong`; BADADDR test `0xffffffff` vs `0xffffffffffffffff`.
- Kernel fields shift by 8 (`+0x300`/`+0x308`, `+0x318`/`+0x320`, `+0x320`/`+0x328`), the
  cached-descriptor inner offset `+0x24` vs `+0x30`, rangeset `+0x3a0` vs `+0x3a8`,
  mapping tree `+0x4c8` vs `+0x4f8` - all 4- vs 8-byte field shrink.
- Tree key is a 4-byte uint at `+0x1c` vs an 8-byte value at `+0x20`; the mapped attribute
  read for the high dword is `plVar9[4]` (`+0x20`) vs `plVar9[5]` (`+0x28`) - same
  `uVar10 | (ulonglong)attr << 0x20` composition.

### get_extra_cmt (ida32 `0x100209900` vs ida.dll `0x100213f90`; 10 diff lines)
- `param_3` typed `int` (ida.dll) vs `undefined4` (ida32); the interned result `uVar1` is
  `undefined4` vs `undefined8` (an EA).
- Kernel globals `+0x5a8` / `+0x5e8` vs `+0x668` / `+0x6a8` (both `-0xc0`).
- `(longlong)param_3` cast exists only in the 64-bit build; call shape and `0x53` marker
  argument identical.

### parse_decl (ida32 `0x100265a00` vs ida.dll `0x100271580`; 4 diff lines)
- Only the kernel context global shift (`+0x5a8` vs `+0x668`); both are one-call wrappers
  forwarding the same six arguments.

## Verdict

All eight are WIDTH-ONLY: every residual hunk is a 4- vs 8-byte EA/pointer, the `-0xc0`
kernel-global shift, a struct-member shrink, BADADDR width, or a 64-bit-only `max_ea` /
db-width check compiled out of the 32-bit build. No control-flow or behavioral difference
was found. This keeps the established picture: only `init_database`, `save_database` and
`get_loader_name` differ logically between the two engine builds.
