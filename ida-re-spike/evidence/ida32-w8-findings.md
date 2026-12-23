# ida32-w8: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker `ida32-w8` (zerg). Compared eight core exports of `ida32.dll` (32-bit address-size
build, AMD64 host PE, image base `0x10000000` in this project) against their `ida.dll`
twins (64-bit address-size engine, image base `0x100000000`), after verifying each name is
NOT in the already-compared list (F42, F124, F132, F177, F315, F332, F340, F341, F349,
F372, F381, F384, F385, F394, F396, F400 and the ida32* findings files).

## Method

- Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w8\ida32w8`
  (`analyzeHeadless`, 8 GB heap, `JAVA_HOME` = jdk-25.0.5.103-hotspot), one import each of
  `ida32.dll` and `ida.dll` with `-noanalysis`.
- Decompiled by export name with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into
  `decomp32\` and `decomp64\`.
- `normalize_diff.py` (this workspace) normalizes image addresses (9-hex-digit symbols,
  `func_0x...` call-throughs, 16-hex-digit data globals) and produces a unified diff per
  export (`diff-report.txt`). Struct offsets, constants and types are deliberately NOT
  normalized, so width/layout differences stay visible.
- The one non-width candidate (`get_loader_name`) was re-checked in raw disassembly with
  `DumpRange.java` (logs `dump-range*.utf8.txt`).
- The `ida.dll` side decompiled here is byte-identical to the recorded evidence files in
  `ida-re\evidence\dll-decomp\` for all eight names (verified line by line).

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `run_plugin` | `0x100115040` | `0x10011b220` | 47 / 47 | 12 | width only |
| `del_func` | `0x100218540` | `0x100223490` | 162 / 160 | 240 | width only |
| `add_segm` | `0x1002047e0` | `0x10020e9c0` | 92 / 110 | 138 | width only |
| `del_items` | `0x100079620` | `0x10007be30` | 48 / 48 | 6 | width only |
| `get_loader_name` | `0x100252f00` | `0x10025e3b0` | 59 / 55 | 30 | **LOGIC DIFFERENCE (one extra block in ida32)** |
| `prev_head` | `0x10007bb70` | `0x10007e4e0` | 21 / 21 | 22 | width only |
| `put_dword` | `0x1001de450` | `0x1001e7b40` | 40 / 40 | 6 | width only |
| `bind_event_handler` | `0x1003bb790` | `0x1003ca7a0` | 38 / 38 | 6 | address only (no semantic difference) |

Total: 460 normalized diff lines.

## Per-export evidence

### run_plugin (ida32 0x100115040, ida.dll 0x10011b220) - 12 diff lines
- Instruction-count comment (1580 vs 1581) and code-label addresses only.
- Kernel context global `+0x6b0` (ida.dll) vs `+0x5f0` (ida32) - the recurring `-0xc0`
  kernel-struct shift; the same global pointer `uRam_ADDR` feeds both.
- No branch, call or constant difference beyond that.

### del_func (ida32 0x100218540, ida.dll 0x100223490) - 240 diff lines
- EA argument 8 -> 4 bytes (`undefined8` vs `undefined4`).
- `func_t`/segment-container shrink of `-0x18`: element offsets `+0x58 -> +0x40`,
  `+0x78 -> +0x60`, `+0x50 -> +0x38`, `+0x70 -> +0x58`, `+0x60 -> +0x48`.
- Netnode tree `+0xb1` -> `+0xa7`, kernel global `+0x668` -> `+0x5a8`, B-tree root
  `+0x630` -> `+0x570`, tree object `+0x588` -> `+0x538`.
- `0xffffffffffffffff` -> `0xffffffff` (BADADDR) and pointer-sized locals/`CONCAT44` splits.
- Branch skeleton and every call are the same in both; no logic difference.

### add_segm (ida32 0x1002047e0, ida.dll 0x10020e9c0) - 138 diff lines
- EA/flags parameters `ulonglong` -> `uint`; BADADDR `-1` compare becomes `0xffffffff`.
- `segment_t` stack object is smaller in ida32 (frame 0x148 -> 0xe8; fewer field
  initializers, the paired `_UNK_10198f990/_UNK_10198f998` constants appear 8 times vs 16);
  the flags dword is a full 4-byte slot in ida32 (`uStack_c8 = param_6 | 1`) instead of the
  low half of an 8-byte slot (`CONCAT44(uStack_128._4_4_, param_6) | 1`).
- Kernel global `+0x668` -> `+0x5a8`; db member `plVar2[3] + 0x18` -> `+8`; canary slot
  shrinks. Same calls (`FUN_ADDR(plVar2, &stack_seg, param_4, param_5)`) in both.

### del_items (ida32 0x100079620, ida.dll 0x10007be30) - 6 diff lines
- Three EA/size parameters 8 -> 4 bytes; kernel global `+0x668` -> `+0x5a8`; instruction
  count 289 vs 290. Nothing else.

### get_loader_name (ida32 0x100252f00, ida.dll 0x10025e3b0) - 30 diff lines
Width differences (expected):
- Netnode number is 8 bytes in ida.dll (`alStackX_18[0] = -1`, passed as one qword) vs two
  4-byte stack slots in ida32 (`uStackX_18 = 0xffffffff`, later `CONCAT44(uStackX_1c,
  uStackX_18)`); `uVar5 = -1` initialization is hoisted in ida.dll but set inside the
  early-exit branch in ida32 (same semantics).

Genuine logic difference (confirmed in raw disassembly, not a decompiler artifact):
- ida.dll @ `0x10025e471-0x10025e475`: `TEST CL,CL; JZ 0x10025e478; MOV byte ptr [RDI],0x0`
  then straight to `qstrlwr` (`0x1003afec0`).
- ida32 @ `0x100252fcc-0x100252fe4` adds six instructions after the NUL store
  (`dump-range2-ida32.txt`):
  ```
  100252fcc  MOV byte ptr [RBX],0x0        ; terminate at the last '.'
  100252fcf  LEA RAX,[RDI + 0x2]           ; RDI = loader-name string
  100252fd3  CMP RBX,RAX
  100252fd6  JBE 0x100252fe8
  100252fd8  CMP byte ptr [RBX + -0x2],0x33   ; '3'
  100252fdc  JNZ 0x100252fe8
  100252fde  CMP byte ptr [RBX + -0x1],0x32   ; '2'
  100252fe2  JNZ 0x100252fe8
  100252fe4  MOV byte ptr [RBX + -0x2],0x0    ; strip trailing "32"
  ```
- Interpreted (inference): on the path where the extension after the last dot does not
  resolve to a registered extlang, ida32.dll additionally removes a trailing `"32"` from
  the base loader name (e.g. `xyz32.dll` -> `xyz`), while ida.dll only truncates at the dot
  (`xyz32`). The two binaries therefore can return different loader names for such
  databases. This is a real branch difference between the shipped builds, not a width
  consequence.

### prev_head (ida32 0x10007bb70, ida.dll 0x10007e4e0) - 22 diff lines
- EA argument and return 8 -> 4 bytes, BADADDR `0xffffffffffffffff` -> `0xffffffff`,
  kernel global `+0x668` -> `+0x5a8`, second helper's result typed `ulonglong` vs `uint`
  (the `(ulonglong)uVar1` widening in ida32's return). Same two calls, same condition
  (`(uVar1 >> 10 & 1) == 0`).

### put_dword (ida32 0x1001de450, ida.dll 0x1001e7b40) - 6 diff lines
- EA parameter `longlong` -> `int`; kernel global `+0x668` -> `+0x5a8`; instruction count.
  The value parameter stays `ulonglong` in both.

### bind_event_handler (ida32 0x1003bb790, ida.dll 0x1003ca7a0) - 6 diff lines
- Only the instruction-count comment and the `code_r0x...` label address differ. All
  parameters, offsets (`param_2 + 0x10`, `+8`), calls and the `CONCAT71` return are
  identical - address normalization alone accounts for the whole diff.

## Cross-export note
Seven of the eight are width/layout only, matching the established pattern: 4- vs 8-byte
EA/node/pointer fields, the `-0xc0` kernel-global shift (`+0x668`/`+0x6a8` ->
`+0x5a8`/`+0x5e8`), BADADDR width, shrunken `func_t`/`segment_t`/db structs and 64-bit-only
`-1` sentinels. `get_loader_name` is the exception: it carries one extra branch in the
32-bit build, so the standing statement "only init_database and save_database differ
logically" now has a third member (`get_loader_name`). Count after this round: 85 + 8 = 93
unique ida32.dll exports directly compared.

## Evidence
- `C:\Users\palaa\code\zerg-work\ida32-w8\decomp32\` and `decomp64\` - the 16 decompiled .c files.
- `C:\Users\palaa\code\zerg-work\ida32-w8\diff-report.txt` - full normalized unified diff (460 diff lines).
- `C:\Users\palaa\code\zerg-work\ida32-w8\normalize_diff.py` - normalization and pairing.
- `C:\Users\palaa\code\zerg-work\ida32-w8\dump-range-ida32.utf8.txt`, `dump-range-ida64.utf8.txt`,
  `dump-range2-ida32.txt`, `dump-range2-ida64.txt` - raw disassembly around the get_loader_name block.
- `C:\Users\palaa\code\zerg-work\ida32-w8\import-decompile-ida32.log`, `import-decompile-ida64.log`.
- ida.dll twins: `C:\Users\palaa\code\ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.
