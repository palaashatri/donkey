# ida32-w20: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w20` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w20\proj\ida32w20` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w20\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the earlier ida32 rounds: a word-boundary check over the
  corpus of all `ida32*-findings.md` files in `ida-re\evidence` plus the coordinator-round names
  read from the report (F42, F124, F132, F177, F332, F372, F381, F385) returns no ida32 comparison
  for any of the eight. The 216-name exclusion set is recorded in
  `zerg-work\ida32-w20\already_compared.txt`; all eight return `excluded=False` (0 overlap);
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

Chosen: `add_cref`, `del_cref`, `get_immvals`, `print_operand`, `set_segm_base`, `get_fchunk`,
`func_item_iterator_next`, `parse_decl_ex`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace, same rules as ida32-w19) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs:
  `zerg-work\ida32-w20\diff-all.txt`.
- Provenance: seven of the eight `ida.dll` decompiles are body-identical to the recorded
  `dll-decomp` evidence files (byte comparison after dropping the 3-line header). The exception is
  `add_cref`: the only differing line is a symbol-resolution artifact - the recorded evidence
  project (fully analyzed) prints `auto_mark_range(...)` where the fresh `-noanalysis` import
  prints `func_0x0001000f1800(...)` for the same call target. No code difference.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `add_cref` | `0x1000b14a0` | `0x1000b4830` | 177 | WIDTH-ONLY (EA/pointer params, BADADDR, kernel struct +0x58, 64-bit-only max_ea guard) |
| `del_cref` | `0x1000b1790` | `0x1000b4b30` | 32 | WIDTH-ONLY (EA params, kernel shifts, function record +0x1c vs qword[4]) |
| `func_item_iterator_next` | `0x1002186b0` | `0x100223750` | 32 | WIDTH-ONLY (iterator struct layout, chunk array stride 8 vs 0x10) |
| `get_fchunk` | `0x100218b80` | `0x100223c60` | 26 | WIDTH-ONLY (EA param, kernel +0x550 vs +0x5a8, tree +0x538 vs +0x588) |
| `get_immvals` | `0x1000bac00` | `0x1000be2c0` | 222 | WIDTH-ONLY (EA param, kernel shift, ph field +0x200 vs +0x258, op_t/insn_t shrink) |
| `parse_decl_ex` | `0x100265a40` | `0x1002715c0` | 2 | WIDTH-ONLY (kernel context slot only) |
| `print_operand` | `0x1000bb3e0` | `0x1000beb20` | 4 | WIDTH-ONLY (EA param, kernel shift) |
| `set_segm_base` | `0x100204cf0` | `0x10020eee0` | 16 | WIDTH-ONLY (EA param, kernel shift, segment_t EA field +0x1c vs +0x30) |

511 normalized diff lines total; 0 logic differences.

## Details

### add_cref (ida32 0x1000b14a0, ida.dll 0x1000b4830) - 177 diff lines
- Parameters `uint` vs `ulonglong` (two EAs), BADADDR `0xffffffff` vs `0xffffffffffffffff`.
- Kernel object `+0x5a8` vs `+0x668` (the known `-0xc0` context shift); inside the kernel struct
  the same fields sit at qword indices `0xd5`/`0xd8` in ida32 vs `0xe0`/`0xe3` in ida.dll
  (a consistent `+0x58` struct-size shift); netnode tag base `+0x9e` vs `+0xa7`.
- The `insn_t` stack object is smaller in ida32 (fewer 8-byte slots), so the decompiler prints
  many separate stack locals on the 64-bit side.
- ida.dll has one extra block ida32 lacks: `ea = max_ea; if (8-bit addressing) ea = -1;
  if (ea <= param_2) bail;` - the known 64-bit-only max_ea clamp compiled out of the 32-bit build.
- Same call sequence and same branches otherwise.

### del_cref (ida32 0x1000b1790, ida.dll 0x1000b4b30) - 32 diff lines
- EA parameters `int`/`uint` vs `longlong`/`ulonglong`; kernel `+0x5a8` vs `+0x668`.
- Kernel struct fields qword `0xd5`/`0xd8` vs `0xe0`/`0xe3` (same `+0x58` shift).
- Function-tree record: ida32 reads the 32-bit EA at `+0x1c`, ida.dll reads the 64-bit EA at
  `+0x20` (`VAR[4]`); both walk the tree with the same 2-qword element step.
- BADADDR return `0xffffffff` vs `0xffffffffffffffff`; a few locals widened.

### func_item_iterator_next (ida32 0x1002186b0, ida.dll 0x100223750) - 32 diff lines
- `func_item_iterator_t` layout: ida32 stores `int` EA and 8-byte array elements, ida.dll stores
  pointer-sized fields and 0x10-byte elements (the func chunk array). Field accesses
  `+0x68`/`+0x70` vs qwords `[0x10]`/`[0x11]`, and `param_1[3]` vs `param_1[4]`.
- Element address arithmetic `VAR * 8 + base` vs `VAR * 0x10 + base`.
- Same do/while loop, same calls and same exit conditions.

### get_fchunk (ida32 0x100218b80, ida.dll 0x100223c60) - 26 diff lines
- EA parameter `uint` vs `ulonglong`; return `uint *` vs `ulonglong *`.
- Kernel `+0x550` vs `+0x5a8` (same `+0x58` kernel-struct shift), function tree
  `+0x538` vs `+0x588` (the known `0x50` tree shift).
- Same chunk lookup (range check `*VAR <= param_1 < VAR[1]`) and same call `FUN(entry+8, tree)`.

### get_immvals (ida32 0x1000bac00, ida.dll 0x1000be2c0) - 222 diff lines
- EA parameter `int` vs `longlong`; kernel `+0x5a8` vs `+0x668`; canary global differs by layout.
- Processor descriptor field `*VAR + 0x200` vs `*VAR + 0x258` (again `+0x58`), same call shape.
- Output `op_t` struct field at `+8` vs `+0x10` (pointer-size member).
- The `op_t` copy in and out of the caller buffer is unrolled field-by-field in ida32 but emitted
  as a 16-byte-per-iteration loop in ida.dll - the element-size specialization of one array copy
  (same fields, same order; the ida.dll `op_t` is `0x58` bytes larger).
- `insn_t` stack object smaller in ida32 (stack slot splits), as in add_cref.

### parse_decl_ex (ida32 0x100265a40, ida.dll 0x1002715c0) - 2 diff lines
- Only the kernel context slot `+0x5a8` vs `+0x668`; the single forwarding call is identical.

### print_operand (ida32 0x1000bb3e0, ida.dll 0x1000beb20) - 4 diff lines
- EA parameter `undefined4` vs `undefined8`; kernel `+0x5a8` vs `+0x668`; same forwarding call.

### set_segm_base (ida32 0x100204cf0, ida.dll 0x10020eee0) - 16 diff lines
- EA parameter `int` vs `longlong`; kernel `+0x5a8` vs `+0x668`.
- The `segment_t` EA field read/written at `+0x1c` vs `+0x30` (EA-sized member plus alignment);
  same `set_segm_base` logic (`FUN(seg, base)` compare, update, notify).

## Cross-export notes

- Recurring shifts, all consistent with a pointer/EA-width difference: context slot
  `+0x5a8`/`+0x668` (0xc0) in 8/8; kernel struct member `+0x58` in add_cref, del_cref, get_fchunk
  and get_immvals; function tree `+0x538`/`+0x588` (0x50); netnode tag base `+0x9e`/`+0xa7`.
- The only non-layout hunk is add_cref's 64-bit-only max_ea clamp, the same guard already
  classified as width-driven in earlier rounds (e.g. F341 get_entry, F429 patch_dword).

## Conclusion

Eight more `ida32.dll` exports compared (unique total 181 + 8 = 189). All eight are width-only;
the logic-differing set is unchanged at five: `init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`.
