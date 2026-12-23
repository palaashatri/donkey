# ida32-w81 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w81 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w81/ghidra-project` (`ida32w81`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w81/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w81/normalized/` (driver `diff_pairs.py`, results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project; every address below was re-read from both PE export directories
with pefile and matches the Ghidra-resolved symbol.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`select.py`): keep only names with
exactly one ida.dll evidence file matching **exactly** `dll_<name>_<hexaddr>.c` in `dll-decomp`
(an exact regex - a plain glob would wrongly accept `dll_add_frame_member_*.c` for
`add_frame`), drop the seven known logic-differing exports (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`), and drop any name with a whole-token mention in any of the 204
`*findings*.md` files under `ida-re/evidence`. A second check required every remaining mention
in the report to sit only in the giant ida.dll inventory lines (line length > 1000), i.e. no
name appears in any ida32 F-entry block. All eight chosen names pass with zero mentions
anywhere else, so none had been compared before.

Chosen (core SDK exports, all address-width sensitive): `b2a_width`, `can_be_off32`,
`calc_offset_base`, `align_up_to_stack`, `align_down_to_stack`, `apply_tinfo_to_stkarg`,
`calc_stkvar_struc_offset`, `create_zstd_linput`.

## Method

Normalization: strip the `// requested`/`// resolved` headers and the decompiler's
`/* 0x...  N  name */` banner; neutralize VA-like hex tokens (0x1xxxxxxxx, keeping
0x100000000 itself), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `LAB_`, `SUB_`,
`func_0x`, `code_r0x`, `lRam`) and decompiler temporaries (`uVar1`, `iVar2`, ...). Numbers,
struct offsets, C types and stack-local offsets are kept so width/layout differences stay
visible. `raw` = changed lines (both sides) of the un-normalized unified diff; `diffA` = after
address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long/longlong`, `uint/ulong/ulonglong`, `dword/qword`, stack-local and
`local_` names). Provenance: each ida.dll decompile was also compared against the shared
`dll-decomp` evidence file after normalization - **0 diff lines** for all eight, so both sides
are the same functions as the existing evidence.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| b2a_width | 0x1003ae0d0 | 0x1003bd0f0 | 6 | 2 | 2 | WIDTH-ONLY (default width 4 vs 8 = sizeof(ea_t)) |
| can_be_off32 | 0x1000c0230 | 0x1000c3cc0 | 75 | 55 | 43 | WIDTH-ONLY (EA return type, sel slot, max_ea mask folded in 32-bit build) |
| calc_offset_base | 0x1000c01b0 | 0x1000c3b70 | 101 | 85 | 81 | WIDTH-ONLY (EA param, insn_t/op_t layout, inlined insn init) |
| align_up_to_stack | 0x1000a1ea0 | 0x1000a51a0 | 55 | 21 | 19 | WIDTH-ONLY (EA params/return, BADADDR sentinel, struct offsets) |
| align_down_to_stack | 0x1000a1dd0 | 0x1000a50d0 | 36 | 26 | 26 | WIDTH-ONLY (EA param/return, struct offsets, equivalent loop shape) |
| apply_tinfo_to_stkarg | 0x100264dc0 | 0x1002708e0 | 6 | 4 | 2 | WIDTH-ONLY (global struct offset 0x5a8 vs 0x668 only) |
| calc_stkvar_struc_offset | 0x10024b8b0 | 0x100256930 | 53 | 41 | 41 | WIDTH-ONLY (EA field width, op_t stride, 64-bit-only truncation) |
| create_zstd_linput | 0x1003c1ec0 | 0x1003d2060 | 12 | 0 | 0 | IDENTICAL after address normalization |

Totals: 344 raw diff lines, 238 after address normalization, 214 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven, and the running total of unique compared ida32 exports is
675 (667 + these 8).

## Per-export notes

### b2a_width (ida32 0x1003ae0d0, ida 0x1003bd0f0) - 6 raw, 2 diffA, 2 diffW
- Same width-selection function (clamp 1..0x10). Sole residual: when the requested width is 0,
  ida32 uses `4` and ida uses `8` - i.e. `sizeof(ea_t)` as the default width. The following
  table index `&UNK_... + (radix_idx * 0x10 + width) * 8` is the same on both sides.
- Pure address-size consequence; the two tables are the same table at different image VAs.

### can_be_off32 (ida32 0x1000c0230, ida 0x1000c3cc0) - 75 raw, 55 diffA, 43 diffW
- Same function: get flags -> decode op -> if it is a 4-byte off32 operand compute target and
  check `is_spec_ea` / netnode. ida32 takes/returns `int` (4-byte EA), ida `ulonglong`; the
  failure sentinel is `-1` vs `0xffffffffffffffff` (same all-ones EA).
- The selector field is read as `uStack_24._4_4_` (4-byte field in an 8-byte slot) in ida32
  and as a full `longlong` slot in ida; op_t stack slots and offsets shift accordingly.
- ida masks each addition with `max_ea` (`& *(ulonglong *)(*(longlong *)(lVar4 + 0x18) + 0x10)`)
  while ida32 has no mask. In the 32-bit build `max_ea` is the constant 0xFFFFFFFF, so the
  mask is a no-op and was optimized out; in ida it depends on the database address size. This
  is the same `max_ea` folding class recorded in ida32-w80's get_ea_diffpos_name note.
- Kernel-struct offsets 0x5a8->0x668, 0x4f0->0x538; everything else identical.

### calc_offset_base (ida32 0x1000c01b0, ida 0x1000c3b70) - 101 raw, 85 diffA, 81 diffW
- Same function (decode one instruction, then for a 2-byte offset operand compute the
  operand's offset base). EA parameter is `int` in ida32, `longlong` in ida.
- insn_t layout: ida32 zeroes/initializes the 0x138-byte stack insn inline
  (`uStack_118 = -1; iStack_110 = -1; ... = 0;`) before `decode_insn`; ida calls the
  constructor `func_0x000100048a90(auStack_198)` instead - inlining difference, same source
  `insn_t insn; insn.init(); decode_insn(&insn, ea)`.
- op_t stride is 0x18 in ida32 and 0x28 in ida, so the operand byte is read at a different
  field offset (0x...6 vs `acStack_16e[...]`); global offsets 0x5a8->0x668; cast
  `(char)`/`(longlong)` differences only.

### align_up_to_stack (ida32 0x1000a1ea0, ida 0x1000a51a0) - 55 raw, 21 diffA, 19 diffW
- Same alignment search over a stack-frame gap: segment/function lookup, alignment mask
  `2 << flags`, loop that advances while not aligned and not code. ida32 uses `int/uint`
  parameters and return, ida `longlong/ulonglong`; the "no address" sentinel is `0xffffffff`
  vs `0xffffffffffffffff` (BADADDR).
- Function/segment field read at `+0x17` vs `+0x2b` (32-bit struct layout), kernel offsets
  0x5a8->0x668 and 0x4f0->0x538, signed/unsigned cast differences in the alignment test.

### align_down_to_stack (ida32 0x1000a1dd0, ida 0x1000a50d0) - 36 raw, 26 diffA, 26 diffW
- Same function: compute alignment from segment flags, mask the EA down, then walk
  backwards while the bytes are not code. ida32 `uint -> int`, ida `longlong`.
- Same 0x17/0x2b and 0x5a8/0x668/0x4f0/0x538 offsets. Loop is written differently by the
  decompiler (ida32 decrements `param_1` and the counter together and returns
  `iVar5 + uVar4`; ida keeps `base = param_1 - aligned` and returns `aligned + base`) but is
  the same source loop.

### apply_tinfo_to_stkarg (ida32 0x100264dc0, ida 0x1002708e0) - 6 raw, 4 diffA, 2 diffW
- Body is a single five-argument forward call. Only residual: global struct offset
  `RAM + 0x5a8` vs `RAM + 0x668` (the known 32-bit kernel-struct shift). Effectively
  identical.

### calc_stkvar_struc_offset (ida32 0x10024b8b0, ida 0x100256930) - 53 raw, 41 diffA, 41 diffW
- Same function: resolve flags, get the structure member for a stack variable, scale the
  member offset by the type size, sign-correct it, apply it.
- EA stored in the op_t at `param_2 + 8` (4 bytes) vs `param_2 + 0x10` (8 bytes); op_t stride
  0x18 vs 0x28; member offsets 0x24/0x20 vs 0x38/0x30.
- ida truncates the scaled offset to 32 bits unless the database is 8-byte addressed
  (`if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) != 8) ... = (longlong)(int)...`); ida32
  has no such code because its offsets are 32-bit already. Same width-driven guard class as
  can_be_off32's max_ea mask.
- `if (VAR < 1)` vs `(INTW)VAR < 1` is an unsigned-vs-signed spelling of the same count test;
  the `swi(3)` trap paths (interr 0x3d) are identical.

### create_zstd_linput (ida32 0x1003c1ec0, ida 0x1003d2060) - 12 raw, 0 diffA, 0 diffW
- IDENTICAL after address normalization: same global accesses, same call sequence, same
  null check. The 12 raw lines are only differing address constants.
