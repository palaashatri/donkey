# ida32-w23: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w23` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w23\proj\ida32w23` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w23\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set: the 232-name list inherited from `zerg-work\ida32-w22`
  (`already_compared.txt`), which itself is the corpus check over all `ida32*findings*.md` files plus
  the coordinator exclusion list;
- its name has no ida32-vs-idass comparison anywhere in the `ida32*findings*.md` corpus or in the
  report (the only report mentions of these names are ida.dll-side analyses, e.g. F240/F244/F257/
  F258/F263);
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

Chosen as remaining core database/decoding/item/naming surface: `decode_prev_insn`, `apply_fixup`,
`put_byte`, `qalloc`, `lread`, `netnode_altadjust`, `validate_name`, `file2base`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `scripts\normalize_diff.py` (same rules as ida32-w22) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs: `diff-all.txt`.
- Provenance: for all eight, the fresh `ida.dll` decompile is body-identical to the recorded
  `dll-decomp` evidence file (byte comparison after dropping the 3-line header), so the evidence
  files are corroborated exactly.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `apply_fixup` | `0x10009a9b0` | `0x10009dae0` | 4 | WIDTH-ONLY (EA params 4 vs 8 bytes, kernel +0x5a8 vs +0x668) |
| `decode_prev_insn` | `0x1000ba200` | `0x1000bd8b0` | 37 | WIDTH-ONLY (EA param/return, BADADDR 0xffffffff vs -1, kernel shift, if/else structuring artifact) |
| `file2base` | `0x100252490` | `0x10025d980` | 4 | WIDTH-ONLY (EA params 3-4, kernel +0x5c0 vs +0x680) |
| `lread` | `0x100253170` | `0x10025e5f0` | 4 | WIDTH-ONLY (kernel pointer +0x5c0 vs +0x680, twice) |
| `netnode_altadjust` | `0x1003561e0` | `0x100363d10` | 4 | WIDTH-ONLY (EA/node params 1-4, kernel +0x5e8 vs +0x6a8) |
| `put_byte` | `0x10007bc80` | `0x10007e600` | 4 | WIDTH-ONLY (EA param, kernel +0x5a8 vs +0x668) |
| `qalloc` | `0x1003a0cf0` | `0x1003afb40` | 0 | IDENTICAL after normalization |
| `validate_name` | `0x100095790` | `0x100098690` | 2 | WIDTH-ONLY (one global member offset +0x2d8 vs +0x380; callee structurally identical) |

59 normalized diff lines total; 0 logic differences.

## Details

### apply_fixup (ida32 0x10009a9b0, ida.dll 0x10009dae0) - 4 diff lines
- `param_1`/`param_2` `undefined4` vs `undefined8` (EA and ea_t); `param_3` stays `undefined4` and
  `param_4` `undefined1` in both (fixup type/flags are not address-sized).
- Kernel global `+0x5a8` vs `+0x668`; the single forwarding call has the same argument sequence.

### decode_prev_insn (ida32 0x1000ba200, ida.dll 0x1000bd8b0) - 37 diff lines
- `param_2` `undefined4` vs `undefined8` (EA); return `ulonglong` vs `longlong`.
- BADADDR result `0xffffffff` (uint `uVar6`) vs `-1` (longlong `lVar5`).
- `if (param_1 != 0) { main path } ... trap` (ida32) vs `if (param_1 == 0) { trap } main path`
  (ida.dll): the same `interr(0x57f)`/`swi(3)` failure path, only the decompiler's if/else
  structuring differs. Call sequence `func(param_2)`, `func(...,4)`, flag mask `0x600`,
  `FUN(kernel, param_1, ea, 0)` is identical on both sides.
- Kernel global `+0x5a8` vs `+0x668`.

### file2base (ida32 0x100252490, ida.dll 0x10025d980) - 4 diff lines
- `param_3`/`param_4` `undefined4` vs `undefined8` (EA and size/offset); `param_1`/`param_2` and
  `param_5` keep their widths.
- Kernel global `+0x5c0` vs `+0x680`; same single forwarding call.

### lread (ida32 0x100253170, ida.dll 0x10025e5f0) - 4 diff lines
- Kernel global `+0x5c0` vs `+0x680`, in both the direct load and the nested
  `*(longlong *)(*VAR + offset)` dereference - the same member one struct level down.
- Control flow and `callui(0x1b)` fallback identical.

### netnode_altadjust (ida32 0x1003561e0, ida.dll 0x100363d10) - 4 diff lines
- `param_1`..`param_4` `undefined4` vs `undefined8` (node numbers and altval indices are
  address-sized); `param_5` keeps `undefined8` in both.
- Kernel global `+0x5e8` vs `+0x6a8`; same forwarding call.

### put_byte (ida32 0x10007bc80, ida.dll 0x10007e600) - 4 diff lines
- `param_1` `undefined4` vs `undefined8` (EA); `param_2` (value) keeps `undefined8`.
- Kernel global `+0x5a8` vs `+0x668`; same call with trailing constant 3 and `!= 0` result test.

### qalloc (ida32 0x1003a0cf0, ida.dll 0x1003afb40) - 0 diff lines
- IDENTICAL after normalization: same allocation routine body, same size handling.

### validate_name (ida32 0x100095790, ida.dll 0x100098690) - 2 diff lines
- Two-line forwarding wrapper; the only residual difference is the member offset on the global
  object: `FUN(lRam... + 0x2d8, param_1, &stack)` vs `FUN(lRam... + 0x380, param_1, &stack)`
  (delta 0xa8, the pointer-width layout shift; the base global itself is at a different data
  address in each build as usual).
- Corroboration: the callee pair was decompiled too (`corr32`/`corr64`, logs `corr32.log`/
  `corr64.log`) - `FUN_100093820` (ida32) and `FUN_100096640` (ida.dll) are structurally identical
  (same CFG, same `getinf(99)` gate, same string-table registration loop, same `str2reg` handling,
  same offsets +8/+0xc/+0x10/+0x18/+0x1c into the descriptor). Only addresses/symbols differ, so
  the wrapper differs only by the layout shift.

## Verdict

All eight are WIDTH-ONLY (one, `qalloc`, is fully identical): every residual difference is a
4- vs 8-byte EA/pointer/node, the known `-0xc0` kernel-global shift (or a smaller member-layout
shift inside one global object), a BADADDR-width constant, or a decompiler structuring artifact.
No control-flow or semantic difference was found in any of the eight. Running unique ida32.dll
total: 213 exports directly compared; the logic-differing set remains init_database, save_database,
get_loader_name, init_plugins and set_processor_type.

[done] eight exports (decode_prev_insn, apply_fixup, put_byte, qalloc, lread, netnode_altadjust, validate_name, file2base) compared: 7 width-only + qalloc identical, 59 diff lines, no logic difference
