# ida32-w7 - eight more ida32.dll vs ida.dll function comparisons

Worker: ida32-w7 (swarm, private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w7\ida32w7`).
Method: ONE import each of `ida32.dll` and `ida.dll` from `C:\Program Files\IDA Professional 9.3` with
`-noanalysis` (8 GB heap), decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`,
then unified-diffed after address normalization (`normalize_diff.py` in the workspace: FUN_/LAB_/DAT_/thunk_
symbols, bare 0x1XXXXXXXX constants and lRam/puRam globals replaced by `_ADDR`). Diff-line counts are
`+`/`-` lines excluding headers; "32/64 lines" are the decompiled body line counts.

Export selection was verified three ways: each name is in `ida32-dll-exports.txt`, each has an `ida.dll`
twin evidence file in `evidence\dll-decomp`, and NONE appears in an earlier ida32 F-entry
(F42, F124, F132, F140, F177, F315, F332, F340, F341, F349, F372, F381, F384, F385, F394, F396).

| export | ida32.dll addr | ida.dll addr | diff lines | 32/64 lines | verdict |
|---|---|---|---|---|---|
| get_bytes | 0x100079c40 | 0x10007c4c0 | 6 | 11/11 | WIDTH-ONLY |
| put_bytes | 0x10007bcb0 | 0x10007e630 | 200 | 176/172 | WIDTH-ONLY |
| get_first_seg | 0x100081880 | 0x100084370 | 12 | 20/20 | WIDTH-ONLY |
| get_last_seg | 0x1000818a0 | 0x100084390 | 18 | 32/32 | WIDTH-ONLY |
| get_wide_byte | 0x10007a2b0 | 0x10007cba0 | 6 | 11/11 | WIDTH-ONLY |
| get_cmt | 0x100079c80 | 0x10007c500 | 6 | 24/24 | WIDTH-ONLY |
| decode_insn | 0x1000ba0e0 | 0x1000bd780 | 206 | 114/134 | WIDTH-ONLY |
| get_qword | 0x10007a090 (thunk -> 0x10006c6c0) | 0x10007c960 (thunk -> 0x10006e4e0) | 54 | 50/20 | WIDTH-ONLY |

Total: 508 normalized diff lines; no logic difference in any of the eight.

## Per-export notes

- **get_bytes** (6): `param_3` is `undefined4` in ida32 vs `undefined8` in ida.dll (32-bit size/EA argument); the
  kernel global is `+0x5a8` vs `+0x668` (the known -0xc0 shift); instruction-count comment 540 vs 541.
  Same single tail call with the same argument order.
- **put_bytes** (200): same algorithm and same loop structure (three sorted ranges merged, `interr(0x3c,...)`
  on overlap, same callback dispatch). All differences are 4- vs 8-byte types (`uint`/`ulonglong`, EA
  `param_1`, range entries), BADADDR `0xffffffff` vs `0xffffffffffffffff`, kernel global +0x5a8/+0x668,
  and struct-field offsets 8 bytes lower in ida32 (`[0x70]->[0x6f]`, `[0x71]->[0x70]`, `[99]->[0x62]`,
  `[0x56]->[0x55]`, `[0x57]->[0x56]`). The only stride change is the third range array: `ulonglong*`
  index*3 (24-byte element) vs `uint*` index*4 (16-byte element) - a layout shrink, same bounds source.
  The differing variable numbering (`iVar6`/`iVar7`) is register-allocation reuse: ida32 reuses the bitness
  temp for `(int)param_3` after its last use.
- **get_first_seg** (12): kernel global +0x5a8/+0x668; segm-array offsets `+0x558 -> +0x508` and
  `+0x538 -> +0x4f0`; same two calls (`find` + `update`-style) with the same arguments.
- **get_last_seg** (18): same shifts as get_first_seg; the three `WARNING: Removing unreachable block (ram,0x...)`
  comments differ only by code address (normalized text otherwise identical).
- **get_wide_byte** (6): `param_1` `undefined4` vs `undefined8` (EA); kernel global shift. Same call shape.
- **get_cmt** (6): `param_2` `undefined4` vs `undefined8` (EA); kernel global shift. Same call shape.
- **decode_insn** (206): `param_1` is `int*` vs `longlong*`, `param_2` `uint` vs `longlong` (EA), and
  `insn_t` is 0xd8 bytes in ida32 vs 0x168 in ida.dll (memset size), so every insn_t field offset halves
  (`+0x1a -> +0xe` for the opcode word, `+0x22 -> +0x16`, `+10*8 -> +0xc*4`, etc.); kernel global shift;
  `BADADDR` -1 vs 0xffffffff. Two 64-bit-only blocks are compiled out of the ida32 build, both width
  consequences of a 32-bit `ea_t`: (1) the `max_ea` mask applied to the high EA word (`uVar10 = [segmask] &
  lVar8*0x10`, with the `-1` sentinel path) - ida32 simply computes `param_2 - iVar6*0x10`; (2) the EA-limit
  clamp in the range check, `((max_ea - param_2) < len) || (seg_end < len + param_2)`, where ida32 uses
  `(~param_2 < len) || (*(uint*)(seg+4) < len + param_2)`. Same instruction buffer layout, same early-out
  on `param_1[2] == param_2`, same calls in the same order.
- **get_qword** (54): both exports are jump thunks (`MOV EDX,ECX`, load kernel global, `JMP`). ida32 reads
  the high dword as word(+4) + byte(+6)<<16 + byte(+7)<<24 with three byte-order-predicate calls, ida.dll
  reads it in one dword call with `[maxea] & (ea+4)` masking and one predicate call (raw disassembly in
  `dump-insns-ida32.log` / `dump-insns-ida64.log`). The same four bytes are read, the missing mask is the
  32-bit EA consequence, and the predicate is re-evaluated rather than cached - no different result.
  Kernel global shift in the thunk.

## Evidence

- `C:\Users\palaa\code\zerg-work\ida32-w7\decomp32\` and `decomp64\` - the 16 decompiled .c files
  (`dll_<name>_<addr>.c`, resolved address in the header).
- `C:\Users\palaa\code\zerg-work\ida32-w7\diff-report.txt` - full normalized unified diff (508 lines).
- `C:\Users\palaa\code\zerg-work\ida32-w7\normalize_diff.py` - normalization and pairing.
- `C:\Users\palaa\code\zerg-work\ida32-w7\dump-insns-ida32.log`, `dump-insns-ida64.log` - raw disassembly
  of the get_qword thunk and implementation in both builds.
- `C:\Users\palaa\code\zerg-work\ida32-w7\import-ida32.log`, `import-ida64.log`, `decompile-ida32.log`,
  `decompile-ida64.log` - import/decompile provenance.
