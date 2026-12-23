# ida32-w22: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w22` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w22\proj\ida32w22` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w22\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set: word-boundary check over the corpus of all `ida32*findings*.md`
  files plus the 224-name coordinator exclusion list inherited from `zerg-work\ida32-w21`
  (extended with w21's own eight), recorded as 232 names in `zerg-work\ida32-w22\already_compared.txt`;
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`;
- its name never appears in an `ida32*findings*.md` file (checked for all eight).

The `ida32-ranking.md` top-25 list is exhausted, so the eight were chosen from the remaining
candidates as core database/analysis surface: `set_switch_info`, `get_aflags`, `patch_word`,
`put_word`, `find_imm`, `find_text`, `set_segm_end`, `upd_abits`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace, same rules as ida32-w21) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs:
  `zerg-work\ida32-w22\diff-all.txt`.
- Provenance: seven of the eight `ida.dll` decompiles are body-identical to the recorded
  `dll-decomp` evidence files (byte comparison after dropping the 3-line header). The exception is
  `set_switch_info`: the only differing line is a symbol-resolution artifact - the recorded evidence
  project (fully analyzed) prints `qfree()` where the fresh `-noanalysis` import prints
  `func_0x0001003afc60()` for the same call target. No code difference.
- `patch_word` is a 6-instruction tail-jump thunk in both builds (ida32 `0x1001de200` ->
  `0x1001dbe40`, ida.dll `0x1001e78f0` -> `0x1001e5130`); the compared body is the implementation's,
  inlined by the decompiler. Raw thunk assembly in `asm32_patch_word.txt` / `asm64_patch_word.txt`:
  the only difference is `MOV EDX,ECX` (32-bit EA) vs `MOV RDX,RCX` (64-bit EA).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `set_switch_info` | `0x1001de810` | `0x1001e7f20` | 239 | WIDTH-ONLY (switch_info_t EA fields 4 vs 8 bytes: pack_dd -> pack_dq, array indices vs byte offsets, case-list stride 4 vs 8, node numbers, kernel +0x200 vs +0x258) |
| `get_aflags` | `0x100079bd0` | `0x10007c440` | 12 | WIDTH-ONLY (EA param/key 4 vs 8 bytes, value field +0x20 vs +0x28, tree container +0x4b8 vs +0x4e8, kernel +0x5a8 vs +0x668) |
| `patch_word` | `0x1001de200` (thunk -> `0x1001dbe40`) | `0x1001e78f0` (thunk -> `0x1001e5130`) | 22 | WIDTH-ONLY (EA param, BADADDR, max-EA bound folded to `0xfffffffe` vs computed from address width at runtime) |
| `put_word` | `0x1001de490` | `0x1001e7b80` | 4 | WIDTH-ONLY (EA param, kernel shift) |
| `find_imm` | `0x1001e4360` | `0x1001eda80` | 4 | WIDTH-ONLY (EA params, kernel shift) |
| `find_text` | `0x1001e4670` | `0x1001eddb0` | 25 | WIDTH-ONLY (EA params, BADADDR, stack-slot widths/renaming, kernel shift) |
| `set_segm_end` | `0x100204db0` | `0x10020efa0` | 68 | WIDTH-ONLY (EA params, max-EA clamp only in 64-bit, segment_t field layout, kernel/tree tag base +0x9e vs +0xa7, min/max structuring artifact) |
| `upd_abits` | `0x10007c3b0` | `0x10007ecb0` | 68 | WIDTH-ONLY (EA param/key, BADADDR, kernel shift, tree container +0x4b8 vs +0x4e8, 4- vs 8-byte netnode value, max-EA canonicalization mask, De Morgan restructure) |

442 normalized diff lines total; 0 logic differences.

## Details

### set_switch_info (ida32 0x1001de810, ida.dll 0x1001e7f20) - 239 diff lines
- `param_1` `undefined4` vs `undefined8` (EA), `uStack_84`/`uStack_a8` slot width.
- Serialized `switch_info_t`: ida32 packs four 4-byte EAs with `pack_dd` (`param_2[2..5]`);
  ida.dll packs four 8-byte EAs with `pack_dq` (`*(undefined8 *)(param_2 + 2/4/6/8)`). The later
  scalars shift accordingly: `param_2[6]` -> `[10]`, `[7]` -> 8-byte at `+0xc`, `[8]` -> `+0xe`,
  `[9]` -> `[0x10]`, `[10]` -> `[0x11]`, `[0xb]` -> `+0x12`; `[0xc]` -> `[0x14]`, `[0xd]` -> `+0x16`,
  `[0xe]` -> `+0x18`, `[0x10]` -> `[0x1a]`.
- Case list: 4-byte entries with stride 4 (`lVar10 = lVar10 + 4`, `pack_dd` of the delta) vs
  8-byte entries with stride 8 (`+ 8`, `pack_dq`).
- Node numbers and record pointers: `netnode_supset(*(undefined4 *)(*(longlong *)(lVar10 + 0x200) + 0x68),
  iVar2, ...)` vs `*(undefined8 *)(*(longlong *)(lVar9 + 600) + 0x68), lVar3` - 600 decimal = 0x258,
  the known `-0x58` inner-struct shift, plus 4- vs 8-byte node number.
- Case-value sentinel `-1` (BADADDR) and the EA array element width (`*(uint *)(...+uVar9*4)` vs
  `*(longlong *)(...+uVar8*8)`).
- Index increment `(ulonglong)((int)uVar9 + 1)` vs `uVar5 = uVar5 + 1; uVar8 = (ulonglong)uVar5`
  (int vs ulonglong index).
- Provenance note: body differs from the recorded evidence by exactly one line (`qfree()` vs
  `func_0x0001003afc60()`), a symbol-resolution artifact only.

### get_aflags (ida32 0x100079bd0, ida.dll 0x10007c440) - 12 diff lines
- `uint param_1` vs `ulonglong param_1` (EA).
- Tree node key: `*(uint *)((longlong)plVar + 0x1c)` vs `(ulonglong)plVar[4]` (8 bytes at `+0x20`);
  the returned flags field correspondingly moves from `plVar[4]` (`+0x20`) to `plVar[5]` (`+0x28`).
- Tree container `+0x4b8` vs `+0x4e8`, kernel global `+0x5a8` vs `+0x668`. Control flow identical.

### patch_word (ida32 0x1001de200 -> body 0x1001dbe40, ida.dll 0x1001e78f0 -> body 0x1001e5130) - 22 diff lines
- `uint param_1` vs `ulonglong param_1` (EA), kernel `+0x5a8` vs `+0x668`.
- The second patched byte is guarded by `param_1 < 0xfffffffe` (ida32) vs
  `param_1 < (width == 8 ? 0xfffffffffffffffe : 0xffffffff)` (ida.dll, read from
  `*(int *)(db[3] + 0x18)` = address width). Same source expression `param_1 < max_ea - 1`:
  ida32's 32-bit address space folds it to a constant; in ida.dll max_ea depends on the runtime
  address width (0x100000000 vs 0xffffffffffffffff), hence the runtime computation. No new branch
  in the 32-bit build - the shared tail after the if/else simply uses the reassigned `param_2`
  exactly as the 64-bit early-return path uses the shifted value.

### put_word (ida32 0x1001de490, ida.dll 0x1001e7b80) - 4 diff lines
- `int param_1` vs `longlong param_1` (EA); kernel global `+0x5a8` vs `+0x668`. Body otherwise
  identical (one forwarding call).

### find_imm (ida32 0x1001e4360, ida.dll 0x1001eda80) - 4 diff lines
- `undefined4` vs `undefined8` for `param_1`/`param_3` (EA params); kernel `+0x5a8` vs `+0x668`.
  Same forwarding call arguments.

### find_text (ida32 0x1001e4670, ida.dll 0x1001eddb0) - 25 diff lines
- Return type `undefined4` vs `undefined8`, `param_1` EA width; BADADDR result `0xffffffff` vs
  `0xffffffffffffffff`.
- Two output stack arrays: `auStackX_10`/`auStackX_8` (ida32) vs `auStackX_18`/`auStackX_10`
  (ida.dll) - same values (0 and `param_3`) stored in the same order, only frame offsets/widths
  differ; `uStack_28`/`uStack_10` are 4-byte in ida32 and 8-byte in ida.dll.
- Kernel global `+0x5a8` vs `+0x668`. The call shape `FUN(db, arr1, &puStack_20, &puStack_38,
  arr2, param_4, param_5)` and all branching identical.

### set_segm_end (ida32 0x100204db0, ida.dll 0x10020efa0) - 68 diff lines
- `undefined4`/`uint` EA params vs `undefined8`/`ulonglong`; segment end `uVar2` 4 vs 8 bytes.
- ida.dll clamps `param_2` to max_ea (`0x100000000`, or `0xffffffffffffffff` when address width is 8)
  before the equality test; ida32 has no clamp because a `uint` EA cannot exceed the 32-bit space.
- Segment record: `puVar10[6]` (uint at `+0x18`) vs `*(ushort *)((longlong)puVar10 + 0x2c)` - the
  same small flag field after the widened EA members; tag base `+0x9e` vs `+0xa7`; final flag byte
  `+0x18` vs `+0x2c`.
- `if (param_2 != 0xffffffff)` vs `if (param_2 < max_ea)`: for a `uint` EA the first is the folded
  form of the second. The min/max blocks are printed in a different variable order in the two
  decompiles (`if (param_2 < uVar2) swap` vs `if (uVar2 <= param_2) swap`) but compute the same
  min/max; the `in_stack` mask moved by one statement. Control flow identical.

### upd_abits (ida32 0x10007c3b0, ida.dll 0x10007ecb0) - 68 diff lines
- `uint param_1` vs `ulonglong param_1` (EA); tree key `+0x1c` (4 bytes) vs `plVar[4]` (8 bytes at
  `+0x20`), flags value `+0x20` vs `+0x28`; tree container `+0x4b8` vs `+0x4e8`; kernel
  `+0x5a8` vs `+0x668`; rangeset member `+0x65` vs `+0x66`.
- Netnode get/set: 4-byte EA slots and `netnode value size 4` vs 8-byte slots and size 8;
  BADADDR `0xffffffff` vs `0xffffffffffffffff`.
- ida.dll additionally canonicalizes the computed EA when the address width is 4 and the high
  dword is sign-extended (`(int)(v >> 0x20) == -1 || == 1`), masking with max_ea; the 32-bit build
  needs no such mask. Same pattern already seen in set_segm_end.
- Final guard is De Morgan-equivalent: `if ((A == 0) && (B == 0) || cb == 0) return;` vs
  `if ((A != 0) || (B != 0)) && (cb != 0)) cb(...);` - ida32's extra jumptable warning is a
  decompiler artifact.

## Verdict

All eight are WIDTH-ONLY: every residual difference is a 4- vs 8-byte EA/pointer/node, the known
`-0xc0` kernel-global shift with inner-struct shifts, a struct-member widening that moves later
fields, a BADADDR-width constant, a 32-bit-only truncation or a 64-bit-only max-EA mask, or a
decompiler structuring artifact. No control-flow or semantic difference was found in any of the
eight. Running unique ida32.dll total: 205 exports directly compared; the logic-differing set
remains init_database, save_database, get_loader_name, init_plugins and set_processor_type.

[done] eight exports (set_switch_info, get_aflags, patch_word, put_word, find_imm, find_text, set_segm_end, upd_abits) compared: all width-only, 442 diff lines, no logic difference
