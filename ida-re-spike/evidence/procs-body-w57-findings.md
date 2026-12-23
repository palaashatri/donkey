# procs-body-w57 findings - cr16, xtensa, jaguar, i960, mips3, mipsl

Worker: procs-body-w57. Scope: init-chain / notifier depth for six processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w57\ghidra` (procs-body-w57), decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w57\decomp\`. All addresses are image-base-relative
(PE base 0x130000000). Each chosen callee address was grep-checked absent from the report and from
every earlier evidence file before it was picked.

Shipped-DLL check: the procs directory contains exactly 69 DLLs (same count as F333). None is named
cr16.dll, jaguar.dll, mips3.dll or mipsl.dll, so four of the six assigned "modules" do not exist as
modules in this installation; their sections below record what does ship instead.

## Xtensa (deeper) - out operand printer FUN_130006dc0 (notifier case 0x13)

- Notifier FUN_1300076f0 (F428) case 0x13: `FUN_130006dc0(*param_3, param_3[1], param_3, param_4)`.
- FUN_130006dc0 @ 0x130006dc0 is the operand-output engine for the disassembly text. `param_1` is
  the xtensa processor object, `param_2` an operand record: byte +1 = optype, u16 +6 = register
  number, qword +0x10 = operand target EA, qword +0 = operand value.
- Offsets: `obj+0x4e*8` (qword at index 0x4e) points to a register table whose array base is at
  `+0x38`, entries 8 bytes each, indexed by the operand's u16 register number. Processor vtable
  slots used: `+0x10` out-string, `+0x18` out-char, `+0x30` out-register-name, `+0x70` out-value/EA.
  `obj+0x1c` is the address-map context passed to `map_code_ea`; `obj+0x1e` is the problem EA.
- Behavior by optype: 0 = print nothing; 1 = register name (code 0x21); 2/7 = `map_code_ea` then
  value print, and on failure out 0xc9 plus `remember_problem(2, obj[0x1e], 0)`; 4 = register name,
  then `,` (0x2c) and space (0x20), then value with subtype code 0xac (optype 4), 0xc (optype 5) or 0;
  5 = value with code 0xc; default = formatted diagnostic `FUN_130007210("out: %a: bad optype %d",
  obj[0x1e], optype, param_4)`.
- Trap paths: none - no interr/swi in this callee (verified in the decompilation). The two failure
  paths are the diagnostic string and the `remember_problem` flag.
- Evidence: `decomp\xtensa\dll_0x1300076f0_1300076f0_xtensa.dll.c`,
  `decomp\xtensa\dll_0x130006dc0_130006dc0_xtensa.dll.c`.

## i960 (deeper) - device-name matcher / load handler FUN_130002f90 (notifier case 0x56)

- Notifier FUN_1300031f0 (F435) case 5 falls through to case 0x56, which calls
  `FUN_130002f90(param_1)`.
- FUN_130002f90 @ 0x130002f90 resolves the processor/device name and reloads i960 options:
  1. `getinf_buf(1, buf, 0x10)` reads inf field 1 (`target.processor`, F35) into a 16-byte stack
     buffer (emptied on failure), copied into a heap qvector.
  2. It walks the processor-name string array reached from the ph handle at `param_1+0x10`:
     `ph = *(param_1+0x10)`, `names = *(ph+0x18)`, entries are char*; a leading `-` is skipped
     before each `strcmp` against the requested name.
  3. Name-list exhaustion is the trap path: if the next entry is NULL and no debugger is attached,
     `interr(0x2860)` (noreturn); under a debugger it executes `swi(3)` instead and returns.
  4. `setinf_flag(3, 0x20, 1 < matched_index)` - the inf flag is set only when the matched name is
     not one of the first two entries.
  5. `netnode_altval(*(param_1+0x78), -1, tag 0x41)` -> u16 at `param_1+0xe8` (strict flag,
     the value F462's FUN_130003d10 persists).
  6. `netnode_qsupstr(**(param_1+0xd8), param_1+0x88, -1, 0x53)` loads the saved device name into
     `+0x88` (note the double indirection: +0xd8 holds a pointer to the netnode handle); if a
     non-empty name was read, `FUN_130002a70(param_1+0x80, 0)` clears the cached device description.
  7. If an ioport vector exists at `+0xa0`: `FUN_130003bd0(plVar1, 0)`, `qfree`, zero `+0xa0` and
     the count at `+0xb0`.
  8. `read_ioports(param_1+0xa0, param_1+0x88, "i960.cfg", 0)` reloads the ioport table from
     I960.CFG for the device.
- Key offsets: +0x10 ph handle, +0x78 netnode (`"$ i960"`, F435), +0x80 cached device description,
  +0x88 device name, +0xa0 ioport vector, +0xb0 ioport count, +0xd8 pointer to netnode handle,
  +0xe8 u16 strict flag.
- Evidence: `decomp\i960\dll_0x1300031f0_1300031f0_i960.dll.c`,
  `decomp\i960\dll_0x130002f90_130002f90_i960.dll.c`.

## cr16 - does not ship

No cr16.dll in the procs directory (69 DLLs listed, F333 inventory). Nothing ships for this
processor in this installation, so there is no init body, notifier or callee to document. (The CR16
module, if ever present, would be a Processor SDK module outside this install.)

## jaguar - does not ship

No jaguar.dll in the procs directory. The Atari Jaguar processor module is not part of this
installation; no init chain exists to analyze.

## mips3 - does not ship as a DLL

No mips3.dll. The shipped MIPS module is mips.dll (documented at descriptor and body level in the
earlier MIPS procs waves). An ASCII scan of mips.dll exposes the processor short names it
advertises: `mipsb`, `mipsl`, `mipsr`, `mipsrl` (plus MIPS32/MIPS16/MIPS16e feature strings and
MIPS_* cfgopt names). No `mips3` string exists in the module, so MIPS III support is not a separate
processor name here.

## mipsl - does not ship as a DLL

No mipsl.dll. `mipsl` is one of mips.dll's processor short names (little-endian MIPS), alongside
mipsb/mipsr/mipsrl. Downstream code treats it as the canonical MIPS processor name: the loader
evidence maps accepted MIPS names to processor "mipsl" (`loader-body-w2-findings.md` lines 103-111)
and the ELF helper class returns "mipsl"/"mipsb" (`elf-core-findings.md` line 519). The init body
and notifier depth for the MIPS module were already documented in earlier waves, so nothing here is
reopened.

## Cross-checks and summary

- Two real modules analyzed deeper (xtensa, i960); four assigned names (cr16, jaguar, mips3, mipsl)
  are not shipped DLLs - mips3/mipsl resolve to mips.dll subtarget names, cr16/jaguar have no
  shipped module at all.
- New callees: xtensa FUN_130006dc0 (operand-output engine, no trap), i960 FUN_130002f90
  (device-name matcher + ioport reload, interr(0x2860)/swi(3) on name-list exhaustion).
- Both addresses were verified absent from the report and all prior evidence files.
