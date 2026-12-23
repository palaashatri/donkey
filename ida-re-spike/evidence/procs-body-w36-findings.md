# procs-body-w36 findings - deeper notifier callees for arm, mips, z80, riscv, sparc, s390

Worker: procs-body-w36. Scope: one callee per notifier (or decoder) for **arm, mips, z80, riscv,
sparc, s390** under `C:\Program Files\IDA Professional 9.3\procs\`. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w36\ghidra` (project `w36`), decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w36\decomp\<module>\`.

Method: each DLL imported with `-noanalysis` into the private project, then analyzed, then
decompiled with `DecompileSelected.java` by address (8 GB headless heap). All addresses are
image-base-relative (PE base 0x130000000). Every chosen address was grep-checked against the report
and every `*.md` under `ida-re\evidence` before selection: zero hits. Parents were re-decompiled in
this project and the case numbers below come from those files.

## arm.dll - FUN_130023250 @ 0x130023250 (notifier FUN_130024870, case 0x7d1)

- Behavior: ARM ABI/feature name builder. It reads `getinf_flag(3,4)` and `getinf(3)`; when the
  flag is clear and `(getinf(3) & 0x1006) == 0x1002` the ABI name is `"eabi"`, otherwise
  `"eabi-hard_float-8align4"`. That name is appended to the first vector (`param_2`). Two option
  descriptions are appended to the second vector (`param_3`):
  `"hard_float:Pass floating arguments in FPU registers#Use FPU registers in calls"` and
  `"8align4:Align __int64/double to 4 bytes inside structures#Force 4-byte align in structs"`.
  It then walks the 5-pointer table `PTR_DAT_13005f100` (indices 1..5) and appends each name; for the
  third entry, when `getinf_flag(3)` is clear and `(getinf(3) & 0x1006) != 0x1002`, it appends the
  literal `"-8align4"` (stored qword `0x346e67696c61382d`).
- Offsets: both vectors are `{+0: data, +8: count, +0x10: capacity}` with 0x18-byte elements
  `{+0: ptr, +8: len, +0x10: len}`; table `0x13005f100` = 5 qwords; special index = 3.
- Trap paths: no `interr`/`swi`. The only fault is `qalloc_or_throw` (line 130) on each element - an
  OOM throws. Local helper FUN_130026b30 is the vector append (0x18-byte element, ownership move);
  it has no trap either.
- Evidence: `decomp\arm\dll_0x130023250_130023250.c`, `...\dll_0x130026b30_130026b30.c`.

## mips.dll - FUN_130020250 @ 0x130020250 (notifier FUN_13001e4c0, case 0xbba)

- Behavior: `$gp` initializer. It takes the value in `param_2` (an address), masks it with
  `*(*(module+0x20)+0x10)` (the address mask of the module handle), stores the result at
  `module+0x160`, and makes it the default of sreg `0x44` (`$gp`) with
  `set_default_sreg_value(0, 0x44, value)`. When the flag `param_3` is non-zero (the notifier passes
  1) it also persists the value: `ea2node(module+0x160) + 1` is written with
  `netnode_supset(*(module+0x98), key 0, 8 bytes, tag 0x41)` into the `"$ mips"` netnode.
- Offsets: module +0x20 API handle (mask at +0x10), +0x98 `"$ mips"` netnode handle, +0x160 the
  stored `$gp`; sreg 0x44 = `$gp`; netnode supval tag 0x41, key 0.
- Trap paths: none (no `interr`/`swi`, no allocation).
- Evidence: `decomp\mips\dll_0x130020250_130020250.c`, `...\dll_0x13001e4c0_13001e4c0.c`.

## z80.dll - FUN_130004280 @ 0x130004280 (notifier FUN_130006160, case 0xb)

- Behavior: operand applier for a decoded instruction. It fetches the opcode descriptor:
  `ph = *(module+0x10)`; the opcode word is `*(ushort*)(insn+0x18)`; outside `ph+0x68..ph+0x6c`
  the descriptor flags are 0 and `module+0xe9` (problem flag) is set to 1; otherwise the flags dword
  is `*(uint*)(*(ph+0x70) + 8 + (opcode - *(ph+0x68))*0x10)`, `module+0xe9 = ~flags & 1`, and:
  bit 8 -> operand 1 descriptor apply (`FUN_130004500(module, insn, insn+0x28)`), bit 9 -> operand 2
  (`insn+0x50`), bit 0xe -> `remember_problem(6, *(insn+0x10), 0)`.
  Then an opcode switch: case 0x41 computes a branch displacement (8, or 1 when
  `*(module+0xe0) & 0x3b`, times `*(short*)(insn+0x30)`); cases 0x66/0x67/0x74 require
  `*(short*)(insn+0x2e) == 8` and share case 0x1e (when `*(char*)(insn+0x51) == 3` it calls
  `remember_problem` with a code derived from the two jump tables `switchdataD_13000444c` /
  `switchdataD_130004434` plus the PE magic 0x5a4d); case 0xc3 uses displacement 0x40; every such
  case ends in `map_code_ea(insn, disp, 0)` + `add_cref(*(insn+0x10), target, 0x11)`.
  Finally bit 2 -> `FUN_130004910(insn, insn+0x28)`, bit 3 -> `FUN_130004910(insn, insn+0x50)`,
  and when `module+0xe9` is still set it adds a relative cref `add_cref(*(insn+0x10),
  *(ushort*)(insn+0x1a) + *(insn+0x10), 0x15)`. Returns 1.
- Offsets: module +0x10 ph, +0xe0 option bits, +0xe9 problem flag; ph +0x68/+0x6c opcode bounds,
  +0x70 descriptor table (0x10-byte entries, flags at +8); insn/op_t +0x10 ea, +0x18 opcode word,
  +0x1a u16, +0x28 operand 1, +0x50 operand 2, +0x2e op1 type, +0x30 field, +0x51 op2 type.
- Trap paths: none (no `interr`/`swi`); the two local helpers FUN_130004500 / FUN_130004910 contain
  none either. Failures are silent (return 1 with the problem flag).
- Evidence: `decomp\z80\dll_0x130004280_130004280.c`, `...\dll_0x130004500_130004500.c`,
  `...\dll_0x130004910_130004910.c`.

## riscv.dll - FUN_13000fb20 @ 0x13000fb20 (notifier FUN_1300136c0, case 0x24)

- Behavior: instruction-target classifier. For any opcode other than 0x8c
  (`*(short*)(insn+0x18)`) it tail-dispatchs to FUN_13000fc40(insn). For opcode 0x8c: if the
  operand address `*(insn+0x38)` equals the instruction ea `*(insn+0x10)` it returns 100; if
  `has_jump_or_flow_xref()` is true it returns 0; it reads `get_flags_ex(target,4)` and, unless
  `(flags & 0x600) == 0x600` with bit 0x1c set, it returns 100 for that combination; otherwise it
  consults `get_auto_state()`: for auto state 0x28 with flags 0x600, or auto state 200 with
  `(flags & 0x600) == 0`, it decodes the target instruction into a local 0x170-byte insn_t and
  returns FUN_13000fc40 on it when `decode_insn` succeeds; finally it returns 1.
- Offsets: insn +0x10 ea, +0x18 opcode, +0x38 operand address; `get_flags_ex` mask 0x600 and code
  bit 0x1c; auto-state values 0x28 and 200 (0xc8).
- Trap paths: none (no `interr`/`swi`); FUN_13000fc40 has none either.
- Evidence: `decomp\riscv\dll_0x13000fb20_13000fb20.c`, `...\dll_0x13000fc40_13000fc40.c`.

## sparc.dll - FUN_130008080 @ 0x130008080 (notifier FUN_1300095b0, case 0x7df)

- Behavior: operand-record matcher. It initializes a local insn_t (0x170 bytes, base local_1b8),
  calls `decode_insn(insn, ea)`; on success it looks up the opcode descriptor
  (`ph = *(module+0x10)`, opcode at insn+0x18, bounds ph+0x68..ph+0x6c, flags at
  `*(ph+0x70)+8+idx*0x10`). It then walks the 3-dword mask table `DAT_13000cbb0` (until
  `0x13000cbbc`); for each mask bit set, when the operand's type byte at insn+0x29 is 1
  (register operand) and a record list is supplied, it scans `param_3[1]` records of 0x50 bytes at
  `*param_3` and compares the operand register `*psVar6` with `*(record+8)`. On a match it returns
  the record index; for opcodes 0x4d/0xa3/0xba it additionally calls
  `FUN_130007230(module, insn, insn+0x28, record+0x40, *(record+0x10), local_1d8)` and frees the
  produced buffer. No match returns -1.
- Offsets: insn +0x18 opcode, +0x29 operand type, +0x2e first operand register (0x14 stride);
  ph +0x68/+0x6c/+0x70; mask table 0x13000cbb0; record array `{+0: ptr, +8: count}`, records
  0x50 bytes with register at +8, value at +0x10, field at +0x40.
- Trap paths: none (no `interr`/`swi`); FUN_130007230 has none either.
- Evidence: `decomp\sparc\dll_0x130008080_130008080.c`, `...\dll_0x130007230_130007230.c`.

## s390.dll - FUN_130003d70 @ 0x130003d70 (notifier FUN_1300043e0, case 0x2b)

- Behavior: decode probe. It zero/`-1`-initializes a stack insn_t (0x170 bytes; `FUN_130001d60`
  writes -1 at +0, +8, +0x10 and clears every other qword/dword through +0x160), calls
  `decode_insn(insn, ea)`, and returns 0 when the decode fails. When the decoded opcode at
  `insn+0x18` (local_170) is 0x450 it returns 2, else 0.
- Offsets: insn_t +0x18 opcode; the initializer covers +0x00..+0x163 (last write is a dword at
  +0x160); stack cookie from `DAT_130028ac0`.
- Trap paths: none (no `interr`/`swi`); FUN_130001d60 has none either.
- Evidence: `decomp\s390\dll_0x130003d70_130003d70.c`, `...\dll_0x130001d60_130001d60.c`.

## Cross-checks and summary

- The six chosen addresses (0x130023250, 0x130020250, 0x130004280, 0x13000fb20, 0x130008080,
  0x130003d70) have zero occurrences in the report and in every `*.md` under `ida-re\evidence`
  before this file.
- Parents confirmed from my own decompiles: arm notify FUN_130024870 case 0x7d1; MIPS notify
  FUN_13001e4c0 case 0xbba; z80 notify FUN_130006160 case 0xb; RISC-V notify FUN_1300136c0 case
  0x24; SPARC notify FUN_1300095b0 case 0x7df; S390 notify FUN_1300043e0 case 0x2b.
- Trap paths: none of the six bodies (or their direct local helpers) contains `interr`/`swi`; the
  only fault is ARM's `qalloc_or_throw` on OOM. decode_insn is the shared engine API in the
  S390/SPARC/RISC-V paths; failures return 0/1/100 instead of trapping.
