# ida32-w24: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w24` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w24\proj\ida32w24` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap `MAXMEM=8G`, JDK 25), decompiled by export name
with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w24\decomp32\` and
`decomp64\`. Both binaries load at image base `0x100000000` in this project.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set: the 232-name list inherited from `zerg-work\ida32-w22`
  (`already_compared.txt`), extended with the w22 round (set_switch_info, get_aflags, patch_word,
  put_word, find_imm, find_text, set_segm_end, upd_abits) and the w23 round (decode_prev_insn,
  apply_fixup, put_byte, qalloc, lread, netnode_altadjust, validate_name, file2base) - 248 names,
  saved as `zerg-work\ida32-w24\already_compared.txt`;
- no ida32-vs-ida comparison of the name anywhere in the `ida32*findings*.md` corpus;
- its `ida.dll` twin has an exact-name decompile evidence file `dll_<name>_<addr>.c` in
  `ida-re\evidence\dll-decomp`.

Chosen as remaining core engine surface: item creation (`add_byte`, `add_word`), segment access and
mutation (`getseg`, `set_segm_class`, `move_segm_start`), hidden ranges (`get_hidden_range`,
`update_hidden_range`) and stack-frame area info (`get_stkarg_area_info`).

## Method

- `scripts\normalize_diff.py` (same rules as ida32-w22/w23) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs: `diff-all.txt`.
- Provenance: for four exports (`add_byte`, `add_word`, `get_hidden_range`, `getseg`) the fresh
  `ida.dll` decompile is body-identical to the recorded `dll-decomp` evidence file (byte comparison
  after dropping the 3-line header). For the other four the bodies are identical except callee
  symbol resolution (evidence project shows `get_custom_callcnv`, `get_segm_para`, `get_merge_state`,
  `qfree`; this fresh import shows `func_0x...` at the same addresses) - an import symbol-table
  artifact of `-noanalysis`, not a code difference (`scripts\provenance.py`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `add_byte` | `0x1001dd640` | `0x1001e6bf0` | 4 | WIDTH-ONLY (EA param 4 vs 8 bytes, kernel +0x5a8 vs +0x668) |
| `add_word` | `0x1001dd740` | `0x1001e6cf0` | 4 | WIDTH-ONLY (EA param 4 vs 8 bytes, kernel +0x5a8 vs +0x668) |
| `get_hidden_range` | `0x100079e80` | `0x10007c720` | 26 | WIDTH-ONLY (return/EA width, kernel shift, container member offsets) |
| `get_stkarg_area_info` | `0x100283410` | `0x10028f0f0` | 2 | IDENTICAL apart from an address in a decompiler warning comment |
| `getseg` | `0x100081b20` | `0x100084630` | 26 | WIDTH-ONLY (return/EA width, kernel shift, container member offsets) |
| `move_segm_start` | `0x100204bb0` | `0x10020ed90` | 43 | WIDTH-ONLY (EA params, struct field offsets/widths, mask width, structuring artifact) |
| `set_segm_class` | `0x100204d90` | `0x10020ef80` | 7 | WIDTH-ONLY (kernel shift, segment field +0xc vs +0x18 with 4- vs 8-byte store) |
| `update_hidden_range` | `0x10007c420` | `0x10007ed20` | 97 | WIDTH-ONLY (field widths/offsets; the journaling helper inlined in the 64-bit build) |

209 normalized diff lines total; 0 logic differences.

## Details

### add_byte (ida32 0x1001dd640, ida.dll 0x1001e6bf0) - 4 diff lines
- `param_1` `undefined4` vs `undefined8` (EA); `param_2` (value) stays `uint`.
- Kernel global `+0x5a8` vs `+0x668`; the two forwarding calls keep the same argument sequence
  (`FUN(kernel, stackbuf, ea)` then `FUN(kernel, ea, value + stackbuf[0], 3)`), same `!= 0` result test.

### add_word (ida32 0x1001dd740, ida.dll 0x1001e6cf0) - 4 diff lines
- `param_1` `int` vs `longlong` (EA); `param_2` stays `longlong` (value).
- Kernel global `+0x5a8` vs `+0x668`; same single forwarding call and `!= 0` test.

### get_hidden_range (ida32 0x100079e80, ida.dll 0x10007c720) - 26 diff lines
- Return `uint *` vs `ulonglong *` (pointer to an EA/node element); `param_1` `uint` vs `ulonglong`.
- Kernel global `+0x5a8` vs `+0x668`; container member `+0x488` vs `+0x4b8` and payload `+0x470` vs
  `+0x498` (pointer-width layout shifts inside the kernel object; the `0x10` element stride and the
  `VAR[1] * 0x10 + *VAR` range check are identical).
- Same lookup, same `*VAR <= param_1 && param_1 < VAR[1]` containment test, same final call
  `FUN(VAR + 8, payload)`.

### get_stkarg_area_info (ida32 0x100283410, ida.dll 0x10028f0f0) - 2 diff lines
- Signature identical (`undefined8 param_1, uint param_2`); same `getinf(99)` default, same
  `param_2 < 0x200 && (0xff < param_2 || (param_2 & 0xffffff0f) == 0)` dispatch, same callcnv
  callback `(**(code **)(*plVar3 + 0x30))(plVar3, param_1)`.
- The only diff is the address inside the decompiler's "Could not recover jumptable" warning comment
  (`0x10028347b` vs `0x10028f15b`), i.e. IDENTICAL code.

### getseg (ida32 0x100081b20, ida.dll 0x100084630) - 26 diff lines
- Return `uint *` vs `ulonglong *`; `param_1` `uint` vs `ulonglong`.
- Kernel global `+0x5a8` vs `+0x668`; container member `+0x508` vs `+0x558` and payload `+0x4f0` vs
  `+0x538`. Same structure as `get_hidden_range`: identical lookup, range check and final call.

### move_segm_start (ida32 0x100204bb0, ida.dll 0x10020ed90) - 43 diff lines
- `param_1`/`param_2` `undefined4`/`uint` vs `undefined8`/`ulonglong` (EA and target EA); `param_3`
  (flags) stays `int`.
- Kernel global `+0x5a8` vs `+0x668`; segment-container member `+0x9e` vs `+0xa7`; table member
  `+8` vs `+0x18`; segment byte field `+0x17` vs `+0x2b`; second-level end field read as `uint` at
  `+4` vs `ulonglong` at `+8`.
- Same control flow on both sides: same early returns, same `callui(0x4fd, ...)`/`qfree` failure path,
  same `callui(0x4ff, ...)`, same `param_3 == -2` shortcut, same `get_segm_para` double call, same
  do/while over `checkmem`, same two `FUN(kernel, min, max, ...)` moves, same `get_merge_state`
  (`& 2` -> flag `| 0x10`) logic.
- The tail block is the same min/max computation written with swapped variable assignment order
  (decompiler structuring artifact); final mask `0xffffff00` vs `0xffffffffffffff00` is the width of
  the flags argument.

### set_segm_class (ida32 0x100204d90, ida.dll 0x10020ef80) - 7 diff lines
- Kernel global `+0x5a8` vs `+0x668`; one cosmetic local (ida32 keeps the call result in a separate
  `undefined4`, ida.dll in `int`).
- Segment field `+0xc` (read and written as `undefined4`) vs `+0x18` (read as `undefined4`, written as
  `longlong`): the same selector/info slot after the pointer-width layout shift, 4- vs 8-byte slot.
- Everything else identical: same name-vector build (`qvector_reserve`, `validate_name(&buf, 6,
  (param_3 & 0x80) << 3 | 1)`), same equality test, same `FUN(0x1b, ...)`/`FUN(0x1c, ...)` notifications,
  same `interr(0x4e6)`/`swi(3)` trap, same bit-range `FUN(&bits, ..., 5)` / `FUN(&bits, ..., 0x1b)` pair.

### update_hidden_range (ida32 0x10007c420, ida.dll 0x10007ed20) - 97 diff lines
- Cache initialization is the same four fields (value sequence 0, -1, -1, -1): ida32 stores
  `u32 0` at `+0x4dc`, one merged `u64 -1` at `+0x4e0` (two 4-byte fields), `u32 -1` at `+0x4e8`;
  ida.dll stores four `u64` fields at `+0x510`, `+0x518`, `+0x520`, `+0x528`. Kernel shift
  `+0x5a8` vs `+0x668`, container member `+0x488` vs `+0x4b8`, payload `+0x470` vs `+0x498`.
- The large diff is inlining: ida.dll inlines the journal/undo update into this function
  (`must_journal`, `qvector_reserve`, journal record byte `2`, hash lookup, `reset_undo`, `interr(5)`,
  `swi(3)`, swap and free), while ida32 calls it out of line as
  `FUN_10012f7d0(container + 8, kernel + 0x470, param_1)`.
- Callee corroboration: `FUN_10012f7d0` (ida32, decompiled to `dll_0x10012f7d0_10012f7d0.c`) performs
  exactly the inlined sequence: `must_journal` gate, `qvector_reserve` + journal byte `2`, the same
  FNV-style hash lookup over the range key, `reset_undo` on miss, then the payload update with the
  same `0xffffffff` overflow check, `interr(5)`/`swi(3)`, swap and free. Same logic, different
  inlining only.
- Trailing update block after the journal path is line-for-line the same in both builds
  (container refetch, `if (*entry != param_1) FUN(...)`, `*(byte *)(entry + 0xc) = 1`,
  `*(entryptr + 0x18) = entry`, `return 1`).

## Verdict

All eight are WIDTH-ONLY (one, `get_stkarg_area_info`, is effectively identical - only a warning
comment address differs): every residual difference is a 4- vs 8-byte EA/pointer/slot, the known
kernel-global layout shift, a member offset inside a pointer-bearing struct, a BADADDR/mask width, a
decompiler structuring artifact, or journaling inlined in one build and called out of line in the
other. No control-flow or semantic difference was found in any of the eight.
Running unique ida32.dll total: 221 exports directly compared (213 + 8); the logic-differing set
remains init_database, save_database, get_loader_name, init_plugins and set_processor_type.

[done] eight exports (add_byte, add_word, getseg, set_segm_class, move_segm_start, get_hidden_range,
update_hidden_range, get_stkarg_area_info) compared: 7 width-only + get_stkarg_area_info effectively
identical, 209 diff lines, no logic difference
