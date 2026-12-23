# ida32-w4: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w4 (swarm zerg-20261222060908). Scope: eight core `ida32.dll` exports not yet
compared in any earlier `ida32*` round, each with an `ida.dll` twin already decompiled in
`ida-re/evidence/dll-decomp`: `get_func_name`, `get_func_cmt`, `get_func_frame`, `get_func_num`,
`get_func_ranges`, `get_segm_class`, `get_segm_num`, `getnseg`. A name search of every
`ida32*-findings.md` shows no earlier direct comparison of any of the eight (mentions as callees
do not count).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w4\ida32w4` (project dir
   `zerg-work\ida32-w4`), with ONE import each of `ida32.dll` and `ida.dll`
   (`C:\Program Files\IDA Professional 9.3\`, `-noanalysis`, 8 GB heap, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize_diff.py` in this workspace, same rules as earlier rounds:
   `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
   `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders; 3-line file header dropped;
   output in `diff-report.txt`). "Diff lines" = +/- lines excluding diff headers.
4. Provenance cross-check: each of my ida.dll decompilations is byte-identical (body) to its
   existing `dll-decomp` evidence file, so the project setup matches the earlier rounds
   (all eight: identical-body=true).

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `get_func_name` | `0x100218d10` | `0x100223e00` | 22 / 22 | 18 | width only |
| `get_func_cmt` | `0x100218ce0` | `0x100223dd0` | 94 / 94 | 68 | width only |
| `get_func_frame` | `0x1000de940` | `0x1000e2560` | 23 / 23 | 18 | width only |
| `get_func_num` | `0x100218d30` | `0x100223e20` | 41 / 41 | 52 | width only |
| `get_func_ranges` | `0x100218d90` | `0x100223e80` | 36 / 36 | 28 | width only |
| `get_segm_class` | `0x100081990` | `0x100084490` | 49 / 49 | 12 | width only |
| `get_segm_num` | `0x1000819d0` | `0x1000844d0` | 22 / 22 | 20 | width only |
| `getnseg` | `0x100081b00` | `0x100084610` | 29 / 29 | 6 | width only |

None of the eight shows a logic difference: every ida.dll-only line is an 8-byte EA/node/
pointer-sized value, a 16-byte container element, a larger struct offset, or a wider BADADDR
sentinel; every ida32-only line is its 4-byte / 8-byte counterpart. The only other divergences
are instruction-count comments (exactly one fewer instruction in ida32 everywhere) and
address/symbol names. Running total: 58 ida32.dll exports directly compared, and still only
`init_database` and `save_database` differ logically.

Recurring shifts re-confirmed here: kernel-global slot `-0xc0` (`+0x668` -> `+0x5a8`), netnode
tree `+0x588` -> `+0x538` in the function tree (F340's `+0xa7`/`+0xb1` pointer arithmetic), and
`func_t` element 8 bytes smaller (`+0x18` -> `+0x10` tail-chunk field, `+0x80` -> `+0x68` range
count, `+0x88` -> `+0x70` range vector).

## Per-function evidence

### get_func_name (ida32 0x100218d10, ida.dll 0x100223e00) - 18 diff lines
- `undefined8 param_2` (EA) vs `undefined4 param_2`.
- `undefined8 *puVar3` vs `undefined4 *puVar3` - func_t fields are 8 vs 4 bytes.
- flags test `*(uint *)(puVar3 + 2)` = offset `+0x10` vs `(uint)puVar3[2]` = offset `+8`.
- tail-chunk lookup `puVar3[3]` = `+0x18` vs `puVar3[4]` = `+0x10`.
- kernel global `lRam_ADDR + 0x668` vs `+ 0x5a8`; tree `+0x588` vs `+0x538`.
- Comment `0x223e00 637` vs `0x218d10 636`. The BADADDR return `0xffffffffffffffff` is identical in both.

### get_func_cmt (ida32 0x100218ce0, ida.dll 0x100223dd0) - 68 diff lines
- `undefined8 *param_2` vs `undefined4 *param_2` (EA pointer).
- kernel global `+0x668` vs `+0x5a8`; tree `+0x588` vs `+0x538`; kernel field `+0x5a8` vs `+0x550` (`-0x58`).
- `netnode_qsupstr` return `ulonglong uVar2` vs `undefined4 uVar2` (ssize_t 8 vs 4);
  `ea2node` result `undefined8 uVar3` vs `undefined4 uVar2`; netnode handle
  `longlong lVar4` vs `int iVar3`; both `!= -1` checks unchanged.
- `netnode_qsupstr(lVar4,param_1,(longlong)iVar9,0x53)` vs `netnode_qsupstr(iVar3,param_1,iVar9,0x53)` -
  the 64-bit ABI promotes the index to 8 bytes; 32-bit needs no cast.
- qvector length locals `uVar2`/`uStack_40` 8 vs 4 bytes; final save/restore block has the same
  three qvector assignments with different decompiler variable reuse (`lVar4/lVar5/lVar8` vs
  `lVar5/lVar8/lVar7`) - an allocation artifact, not different data flow.
- Comment `0x223dd0 635` vs `0x218ce0 634`.

### get_func_frame (ida32 0x1000de940, ida.dll 0x1000e2560) - 18 diff lines
- `undefined8 *param_2` vs `undefined4 *param_2`; node local `longlong lVar3` vs `int iVar3`
  (both compared `!= -1`).
- kernel global `+0x668` vs `+0x5a8`.
- Comment `0xe2560 636 get_func_frame / 0xe2560 1776 tinfo_get_func_frame` vs
  `0xde940 635 / 0xde940 1775`.

### get_func_num (ida32 0x100218d30, ida.dll 0x100223e20) - 52 diff lines
- `undefined8 param_1` vs `undefined4 param_1` (EA); `ulonglong *puVar5` vs `uint *puVar6`.
- kernel global `+0x668` vs `+0x5a8`; kernel field `+0x630` vs `+0x570` (`-0xc0`);
  tree `plVar3 + 0xb1` (= `+0x588`) vs `plVar3 + 0xa7` (= `+0x538`).
- tail-chunk field `puVar5[3]` (`+0x18`) vs `puVar6[4]` (`+0x10`).
- sorted-array binary search: element stride `0x10` with `>> 4` vs `8` with `>> 3`
  (`uVar6 = lVar1 * 0x10 >> 4` vs `uVar7 = lVar1 * 8 >> 3`), same `+ lVar1 * 2` end pointer and
  same `>> 4` index return (the binary-search index scale is unchanged because `* 2` on a
  16/8-byte element absorbs the stride).
- Label naming artifact: `goto FUN_ADDR` (64-bit symbol `FUN_100210870`) vs
  `goto code_r0x000100210870` (unnamed code label in ida32) - same target role, address-only.
- Comment `0x223e20 638` vs `0x218d30 637`.

### get_func_ranges (ida32 0x100218d90, ida.dll 0x100223e80) - 28 diff lines
- Return type `ulonglong` vs `uint` (range end is an EA); `return 0xffffffffffffffff` vs
  `return 0xffffffff` (BADADDR width).
- kernel global `+0x668` vs `+0x5a8`.
- func_t fields: range count `+0x80` vs `+0x68`; ranges vector `+0x88` vs `+0x70`;
  range start EA `+8` (8 bytes) vs `+4` (4 bytes).
- range element stride `0x10` vs `8` throughout (`iVar4 * 0x10 + ...` vs `... + iVar4 * 8`;
  last-element EA at `-8` vs `-4`; `param_1[1] * 0x10` vs `* 8`).
- Comment `0x223e80 640` vs `0x218d90 639`.

### get_segm_class (ida32 0x100081990, ida.dll 0x100084490) - 12 diff lines
- `ulonglong uVar1` vs `uint uVar1`, read from segment field `+0x18` (8 bytes) vs `+0xc` (4 bytes).
- kernel global `+0x668` vs `+0x5a8`; kernel field `+0x6c0` vs `+0x600` (`-0xc0`).
- segment container bound `*(ulonglong *)(lVar3 + 0x78)` vs `*(ulonglong *)(lVar3 + 0x70)`;
  entry base `+0x70` vs `+0x68` (both `-8` shifts); entry stride `0x38` unchanged.
- `(ulonglong)uVar1` cast appears only in ida32's bound compare (widening for the compare).
- Comment `0x84490 770` vs `0x81990 769`.

### get_segm_num (ida32 0x1000819d0, ida.dll 0x1000844d0) - 20 diff lines
- `ulonglong param_1` vs `uint param_1` (EA argument).
- kernel global `+0x668` vs `+0x5a8`; segment vector head `+0x558` vs `+0x508` (`-0x50`).
- vector entry EA fields `*(ulonglong *)*plVar3` / `[1]` vs `*(uint *)*puVar3` / `[1]`
  (8 vs 4 bytes); entry stride stays `0x10` in both (`plVar2[1] * 0x10`, `>> 4` return).
- `longlong *plVar3` vs `undefined8 *puVar3` - decompiler type naming for the same 8-byte
  slot; the comparisons and the pointer-difference return are unchanged.
- Comment `0x844d0 772` vs `0x819d0 771`.

### getnseg (ida32 0x100081b00, ida.dll 0x100084610) - 6 diff lines
- kernel global `+0x668` vs `+0x5a8`; second-tree argument `kernel + 0x538` vs `kernel + 0x4f0`.
- Comment `0x84610 857` vs `0x81b00 856`.

## Evidence files
- This workspace: `C:\Users\palaa\code\zerg-work\ida32-w4\` - `normalize_diff.py`, `diff-report.txt`,
  `decomp32/` (ida32.dll .c files), `decomp64/` (ida.dll .c files), Ghidra project `ida32w4`.
- ida.dll twins (unchanged, verified identical): `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.
