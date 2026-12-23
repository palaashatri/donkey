# ida32-w25: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w25` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w25\proj\ida32w25` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap `MAXMEM=8G`, JDK 25), decompiled by export
name with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w25\decomp32\`
and `decomp64\`, then normalized and diffed with `zerg-work\ida32-w25\scripts\normalize_diff.py`
(same rules as ida32-w22/w23/w24: image addresses, `FUN_*`/`func_0x*`/`thunk_*`, globals,
`UNK_/DAT_/PTR_`, labels and temporaries replaced; numbers, hex struct offsets and C types kept).
Provenance: each fresh `ida.dll` decompile is body-identical to the recorded
`dll-decomp\dll_<name>_<addr>.c` evidence file (byte comparison after dropping the 3-line header).

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set: the 256-name list inherited from `zerg-work\ida32-w24`
  (`already_compared.txt` = 248-name base + the w24 round); checked with
  `zerg-work\ida32-w25\scripts\select.py`;
- no mention of the name anywhere in the `ida32*findings*.md` corpus or as a compared export in
  the report;
- its `ida.dll` twin has an exact-name decompile evidence file `dll_<name>_<addr>.c` in
  `ida-re\evidence\dll-decomp`.

Chosen as remaining core engine surface: stack-point tracking (`add_auto_stkpnt`), chunk access
(`chunk_start`), item creation (`create_16bit_data`), instruction decoding (`decode_preceding_insn`),
flag mutation (`enable_flags`), ea/node conversion (`end_ea2node`, the companion of the already
compared `ea2node`), memory compare (`equal_bytes`) and binary search (`find_binary`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `add_auto_stkpnt` | `0x10024b570` | `0x1002565f0` | 4 | WIDTH-ONLY (EA/flag params 4 vs 8 bytes; kernel +0x5a8 vs +0x668) |
| `chunk_start` | `0x100079140` | `0x10007b900` | 26 | WIDTH-ONLY (EA param; rangeset +0x378 vs +0x380; payload +0x310 vs +0x318; BADADDR width) |
| `create_16bit_data` | `0x1000792b0` | `0x10007ba80` | 9 | WIDTH-ONLY (EA truncation; BADADDR `0xffffffff` vs `0xffffffffffffffff`; kernel shift) |
| `decode_preceding_insn` | `0x1000ba120` | `0x1000bd7c0` | 17 | WIDTH-ONLY (EA param; BADADDR width; variable reuse = structuring artifact) |
| `enable_flags` | `0x100079a10` | `0x10007c240` | 12 | WIDTH-ONLY (two 4- vs 8-byte stack slots; kernel shift) |
| `end_ea2node` | `0x100079a40` | `0x10007c270` | 22 | WIDTH-ONLY (64-bit-only EA sign-extension guard for 4-byte databases - same pattern as `get_forced_operand`, F436) |
| `equal_bytes` | `0x1001e4000` | `0x1001ed6f0` | 4 | WIDTH-ONLY (EA param; kernel shift) |
| `find_binary` | `0x1001e4040` | `0x1001ed730` | 38 | WIDTH-ONLY (EA params/results; 32-bit truncations; BADADDR width; kernel shift) |

132 normalized diff lines total; 0 logic differences.

## Details

### add_auto_stkpnt (ida32 0x10024b570, ida.dll 0x1002565f0) - 4 diff lines
- `param_2`/`param_3` `undefined4` vs `undefined8` (EA and delta); `param_1` stays `longlong`.
- Kernel global `+0x5a8` vs `+0x668`; same null/`(FUN(param_2) & 2) != 0` test and same callee.

### chunk_start (ida32 0x100079140, ida.dll 0x10007b900) - 26 diff lines
- `param_1` `undefined4` vs `undefined8` (EA); return stays `ulonglong`.
- Kernel global `+0x5a8` vs `+0x668` (loaded twice, same double deref); rangeset member
  `+0x378` vs `+0x380`; range payload `+0x310` vs `+0x318`; entry element `+0x30` vs `+0x38`.
- Same lookup `rangeset_t_find_range`, same null path, same `BADADDR` sentinel - only its width
  changes (`0xffffffff` vs `0xffffffffffffffff`) and the `(uint)` casts disappear.

### create_16bit_data (ida32 0x1000792b0, ida.dll 0x10007ba80) - 9 diff lines
- `param_1` `undefined4` vs `undefined8` (EA).
- ida32 explicitly truncates `param_2 = param_2 & 0xffffffff` (32-bit EA operand), absent in the
  64-bit build.
- Kernel global `+0x5a8` vs `+0x668`; the final call's `0xffffffff` vs `0xffffffffffffffff`
  argument is the BADADDR width. Same inf comparison and same call sequence.

### decode_preceding_insn (ida32 0x1000ba120, ida.dll 0x1000bd7c0) - 17 diff lines
- `param_2` `uint` vs `ulonglong` (EA).
- The `0xffffffff` returns become `0xffffffffffffffff` (BADADDR width); kernel global `+0x5a8`
  vs `+0x668`.
- The remaining lines are a decompiler structuring artifact: ida32 keeps the running EA in a
  separate local (`VAR = param_2; ... VAR = VAR - 1`), ida.dll reuses `param_2`. Same loop and
  same `(VAR & 0x600) == 0x200` test.

### enable_flags (ida32 0x100079a10, ida.dll 0x10007c240) - 12 diff lines
- `param_1`/`param_2` `undefined4` vs `undefined8`; the two stack slots holding them are
  `undefined4` (4 bytes) vs `undefined8` (8 bytes).
- Kernel global `+0x5a8` vs `+0x668`; the forwarded call is identical `(kernel, &slots, param_3, 0)`.

### end_ea2node (ida32 0x100079a40, ida.dll 0x10007c270) - 22 diff lines
- Signature `int end_ea2node(int)` vs `ulonglong end_ea2node(longlong)`.
- Both get the inf/segment-delta value with the same getter (`FUN_1001d11d0` vs `FUN_1001da070` -
  decompiled and confirmed to be the same wrapper: inf slot `+0x514` vs `+0x5d0`, table `+0x208`
  vs `+0x260`, 100-entry bound, same `interr(0xa4d)`/`swi(3)` trap) and add the EA.
- ida.dll then applies the 64-bit-only EA sign-extension guard for 4-byte databases:
  `if (*(int *)(ctx + 0x18) == 4) { if high32 in {-1, 1} ea &= max_ea (+0x10); if (ea == 0) ea = 0x100000000; }`.
  ida32 has no counterpart - its EA is 32 bits by construction. This is the same guard already
  documented for `get_forced_operand` (F436), which was classified width-only; it is a 64-bit
  data-format compatibility path, not an ida32 behavior that is missing.

### equal_bytes (ida32 0x1001e4000, ida.dll 0x1001ed6f0) - 4 diff lines
- `param_1` `undefined4` vs `undefined8` (EA); kernel global `+0x5a8` vs `+0x668`; one forwarding
  call with identical argument sequence.

### find_binary (ida32 0x1001e4040, ida.dll 0x1001ed730) - 38 diff lines
- Return and EA parameters `undefined4`/`uint` vs `undefined8`/`ulonglong`; locals shrink to
  32-bit in ida32 (`int`, `undefined4`).
- ida32 truncates operands and results to 32 bits (`param_2 & 0xffffffff`, `VAR = (int)VAR;
  VAR = VAR & 0xffffffff`), absent in the 64-bit build; the `-1` sentinels become
  `0xffffffffffffffff` (BADADDR width).
- Kernel global `+0x5a8` vs `+0x668`. Same bounds swap, same search call, same `CONCAT44` argument
  construction.

## Verdict

All eight are WIDTH-ONLY: every residual difference is a 4- vs 8-byte EA/pointer/slot, the known
`-0xc0` kernel-global layout shift, a member offset inside a pointer-bearing struct, a BADADDR/mask
width, a decompiler structuring artifact, or the 64-bit-only EA sign-extension guard for 4-byte
databases. No control-flow or semantic difference was found in any of the eight.

[done] eight exports (add_auto_stkpnt, chunk_start, create_16bit_data, decode_preceding_insn,
enable_flags, end_ea2node, equal_bytes, find_binary) compared: all width-only, 132 diff lines,
no logic difference
