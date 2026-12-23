# ida32-w131: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w131 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w131/proj/ida32w131`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds whose names start with
a, b or c (247 names; d-g belongs to ida32-w127). The compared set was rebuilt from
the report's `### F<n>.` blocks: only blocks that mention ida32 at all were treated
as comparison records, and a candidate counts as compared if its exact name token
appears in any of them (173 such blocks). Cross-checks:

- Every `ida32-w12*`/`ida32-w13*` findings file present at selection time was read
  for overlap: w12, w120-w126, w128-w130, w13. Their tables compare exactly 16
  exports (`add_hidden_range`, `append_cmt`, `demangle_name`, `find_byte`,
  `get_entry_qty`, `get_first_cref_to`, `get_first_dref_from`, `get_fixup`,
  `get_frame_size`, `get_import_module_name`, `patch_dword`,
  `set_default_sreg_value`, `set_func_end`, `set_func_start`, `set_segm_start`,
  `split_sreg_range`) - none of mine.
- Address-only check: the ida32 address of each of the eight chosen exports has
  ZERO occurrences in all `ida32*.md` evidence files and the report
  (`0x10024b5e0`, `0x1002fb900`, `0x1002049c0`, `0x10024b6c0`, `0x1003a8820`,
  `0x1000fd760`, `0x1000a1f80`, `0x1003aff40`), so no earlier round touched them
  even without naming them.
- Name mentions in findings: `add_frame` appears only as an exclusion example in
  w81/w82/w83 ("add_frame cannot match dll_add_frame_member_*.c") and `bitcount`
  only as a callee in ida32next2 - neither is a comparison. The other six names
  have zero mentions anywhere.
- None of the eight is in the seven-name logic-differing set (`init_database`,
  `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
  `get_idp_name`, `get_loader_name_from_dll`).

## Method

1. `DecompileSelected.java` decompiled the same eight names from each build into
   `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`), same normalization as the
   preceding ida32 rounds: `lRam/puRam/uRam00000001XXXXXXXX`, `func_0x...`,
   `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1...`, `code_r0x0*1...`,
   `(ram,0x1...)` and bare `0x1...` address literals -> ADDR; request header
   dropped. "Raw" = body diff before normalization; "Norm" = +/- lines after
   normalization (diff headers excluded).

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| add_frame | 0x10024b5e0 | 0x100256660 | 16 | 10 | width only |
| add_regarg | 0x1002fb900 | 0x100309020 | 6 | 4 | width only (kernel offset) |
| add_segment_translation | 0x1002049c0 | 0x10020eba0 | 22 | 10 | width only |
| add_stkvar | 0x10024b6c0 | 0x100256740 | 28 | 24 | width only |
| bitcount | 0x1003a8820 | 0x1003b7850 | 4 | 2 | identical (address-only) |
| bookmarks_t_erase | 0x1000fd760 | 0x100103420 | 8 | 4 | width only (kernel offset) |
| calc_bg_color | 0x1000a1f80 | 0x1000a52a0 | 42 | 24 | width only |
| close_linput | 0x1003aff40 | 0x1003bef60 | 10 | 2 | identical (address-only) |

Total 136 raw / 80 normalized diff lines; **0 logic differences**.

## Per-export notes

- **add_frame** (0x10024b5e0 vs 0x100256660) - same guard
  `param_1 == 0 || <ea field> != -1 || param_2 < 0` and the same tail call into the
  kernel vtable with all five arguments plus 1. Widths: `param_2` (EA) is `int` vs
  `longlong`, `param_4` is `undefined4` vs `undefined8`, the func_t EA field is
  `*(int *)(param_1 + 0x10)` vs `*(longlong *)(param_1 + 0x18)`, and the kernel
  global is `+0x5a8` vs `+0x668` (known -0xc0 shift).
- **add_regarg** (0x1002fb900 vs 0x100309020) - single call
  `(*(kernel + 0x5a8/+0x668))(param_1..param_4)` with identical arguments; the only
  difference is the kernel-global offset.
- **add_segment_translation** (0x1002049c0 vs 0x10020eba0) - same qvector append
  loop over segment translations: `qvector_reserve(..., elem_size 4)` and a
  4-byte store in ida32 vs element size 8 and an 8-byte store in ida.dll (the
  vector holds EAs). `param_1` is `int` vs `longlong` and `param_2` (the value
  stored) `undefined4` vs `undefined8`; kernel global -0xc0 shift.
- **add_stkvar** (0x10024b6c0 vs 0x100256740) - same NULL check on the
  func_t lookup, same vtable call chain and same `return lVar != -1`. `param_3` is
  `undefined4` vs `undefined8`; ida32 renders the 4-byte stack argument through a
  `in_stack_ffffffffffffffc8` alias with `CONCAT44(uVar3,param_3)` where ida.dll
  passes `param_3` directly (decompiler stack rendering, not a logic change); the
  func_t EA field is `*(undefined4 *)(param_1 + 8)` vs
  `*(undefined8 *)(param_1 + 0x10)`; kernel global -0xc0 shift.
- **bitcount** (0x1003a8820 vs 0x1003b7850) - identical bodies; the only
  normalized line is the intra-body address comment.
- **bookmarks_t_erase** (0x1000fd760 vs 0x100103420) - identical bodies; only the
  kernel-global offset differs (+0x5a8 vs +0x668).
- **calc_bg_color** (0x1000a1f80 vs 0x1000a52a0) - same six calls in the same
  order (`FUN_10004b450/0x36` config getter, `get_current_config`,
  `netnode_charval`, `get_item_color`, two netnode/tree lookups,
  `FUN_10012d770`), same 1/2/3 switch on the charval result and same
  `!= -1` returns. Differences are all layout: `param_1` EA `undefined4` vs
  `undefined8`; config fields +0x108/+0x10c/+0x110 vs +0x110/+0x114/+0x118 (each
  +8); returned-record members +0x24 vs +0x2c and +0x24 vs +0x40; container
  +0x4f0 vs +0x538; field +0x64 (printed 100) vs +0xbc; inf table +0x200 vs
  +0x258 (printed 600, the known -0x58 inf shift); kernel global -0xc0 shift.
  No branch or call differs.
- **close_linput** (0x1003aff40 vs 0x1003bef60) - identical bodies; the only
  normalized line is the intra-body address comment.

## Contribution to the running total

8 new unique exports (context running total 1,059 -> 1,067). The logic-differing
set stays at seven.

## Evidence

Under `zerg-work/ida32-w131/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diffs/*.diff.txt`, `work/diff-summary.json`, `work/diff_pairs.py`,
`pick_candidates*.py`, Ghidra project `proj/ida32w131`.

[done] eight a-c exports (add_frame, add_regarg, add_segment_translation, add_stkvar, bitcount, bookmarks_t_erase, calc_bg_color, close_linput) compared: all width-only or identical, 136 raw / 80 normalized diff lines, no new logic difference
