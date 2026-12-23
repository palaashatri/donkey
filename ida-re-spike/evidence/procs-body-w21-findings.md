# procs-body-w21 findings - one level deeper in six processor modules

Worker: procs-body-w21. Scope: **arm, mips, pc (x86), z80, avr, riscv** under
`C:\Program Files\IDA Professional 9.3\procs\`, one callee per module of a notifier or main-table
method that earlier waves did not document. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w21\ghidra` (project `w21`, six programs imported with
`-noanalysis`), decompiled output under `...\decomp\<module>\`, logs under `...\logs\`. All
addresses are image-base-relative (PE base 0x130000000).

Method: each program fully analyzed on first `-process`, then the parent method and the chosen
callee decompiled with DecompileSelected.java by address. Every chosen callee was checked
against F345/F370/F391/F412/F416/F428/F437/F438/F482/F523 and the w15 callee list; each is new.

## arm - FUN_1300227e0 @ 0x1300227e0

- Reached from: main-table [1] `FUN_130022b20` (F437 main table `{FUN_130024870, FUN_130022b20}`):
  the deleting destructor calls `FUN_1300227e0(this)`, then `qfree(this)` (or `_guard_check_icall`
  when the free flag is set).
- Behavior: the real destructor of the 0x2b0-byte ARM processor object. It tears down, in order:
  - `[0]` vtable reset to `PTR_FUN_130060658` (the main table of F437/F419);
  - `[0x47]` (+0x238) freed with FUN_1300544c0 - this is the object FUN_130052490 creates in
    notify case 0 and case 1 frees (F437's parent method);
  - `[0x4c]` (+0x260) freed with FUN_130032cc0 - the ARM fixup descriptor bank built by
    FUN_1300329d0 (w15/F428);
  - `[0x48]` (+0x240), `[0x4a]` (+0x250), `[0x15]` (+0xa8) zeroed;
  - `[0x45]` (+0x228) through FUN_130022730 and `[0x43]` (+0x218) through FUN_130001dc0 - the two
    intrusive list heads the constructor allocated (0x40- and 0x30-byte nodes);
  - `[0x3e]` (+0x1f0) and `[0x3b]` (+0x1d8) reset to `PTR_LAB_1300605f8` (the fourth vtable the
    constructor stores twice);
  - seven length-carrying vectors freed with `qfree` after clearing their counts:
    `[0x38]` (+0x1c0, the custom-data-format id vector), `[0x35]` (+0x1a8), `[0x32]` (+0x190),
    `[0x2e]` (+0x170), `[0x2b]` (+0x158), `[0x21]` (+0x108), `[0x1e]` (+0xf0);
  - three event listeners removed: `[0x12]` (+0x90) and `[0xf]` (+0x78) after resetting them to
    `PTR_LAB_130060610`, then `[0]` with `remove_event_listener(this)` - matching the
    `hook_event_listener(3/1, ...)` registrations in the parent notifier.
- Trap paths: none (no interr/swi in the body).

## mips - FUN_1300010e0 @ 0x1300010e0

- Reached from: notify `FUN_13001e4c0` case 0x60, called as
  `FUN_1300010e0(proc, param_3[5], *param_3, (byte)param_3[1], param_3[2], param_3[3], (int)param_3[4])`.
- Behavior: netnode record accessor for the MIPS processor netnode at `proc+0x98`
  (`"$ mips"`). It first rejects records whose node number (`param_3`) is not its own netnode.
  Then it switches on the record letter `param_4`:
  - `'A'` (callee): node indexes 0xfffffffc..0xffffffff are ignored; otherwise `node2ea`, an
    `is_mapped` check and a 4-byte size check, then the altval at tag **0x341** is read and written
    back as an 8-byte supval at 0x341.
  - `'S'` (supstr, index must be -1): reads the supstr at tag **0x53**, shrinks it by one byte
    (drops the trailing NUL) and writes it back at 0x53.
  - `'l'` (local GOT, size must be 4): altval at tag **0x16c**; when non-zero, supval 1 (8 bytes)
    is written at 0x16c.
  - `'o'` (no offset for li, size must be 1): charval at tag **0x16f**; when non-zero, supval 1
    (1 byte) is written at 0x16f.
  - `'s'`: `node2ea` then FUN_130024d20 / FUN_130024f10 append into a qstring which is freed.
- Offsets: processor +0x98 = netnode; netnode tags 0x341, 0x53, 0x16c, 0x16f.
- Trap paths: no interr/swi. Error paths are formatted messages through FUN_130001430 -
  "An unmapped address in the MIPS 'callee' record for %a",
  "Wrong data size in the MIPS '%s' record for %a" (callee / local GOT / no offset for li),
  "An unknown index in the MIPS 'supstr' record for %X" - returning 0, or 0xffffffff on the size
  errors.

## pc (x86) - FUN_1300487f0 @ 0x1300487f0

- Reached from: main-table [1] `FUN_13005b870` (F438/F415), the deleting destructor of the
  0x6f8-byte x86 object; it is the first call in the body (this pointer in RCX, dropped by the
  decompiler).
- Behavior: releases two heap sub-objects of the x86 processor object:
  - `+0x5b8`: if non-null, frees its vector at +0x38 (through FUN_130055250, then `qfree`,
    clearing +0x38/+0x48), its vector at +0x20 (count +0x28, capacity +0x30), its vector at +8
    (count +0x10, capacity +0x18), then `free()`s the sub-object;
  - `+0x5c0`: if non-null, calls FUN_130045330 on `sub+8` then `free()`s it.
  Both pointers are cleared afterwards.
- Trap paths: none (no interr/swi; plain heap teardown).

## z80 - FUN_1300019e0 @ 0x1300019e0

- Reached from: notify `FUN_130006160` case 10, `FUN_1300019e0(proc, *param_3)`; returns a 16-bit
  value.
- Behavior: the module's main opcode decoder. It clears the insn fields at +0x2d/+0x55/+0x18,
  fetches the first byte with `insn_get_next_byte`, stores it in `proc+0xe4`, and dispatches on
  the top two bits (0x00/0x40/0x80/0xc0) plus the low nibble, filling the instruction record at
  `param_2`. It handles the extended/Z180 opcode space gated on bits 0x10/0x20/0x3b of the flags
  dword at `proc+0xe0`, the 0xCB/0xDD/0xED/0xFD prefix paths (index-register handling via
  FUN_130002d20, bit-op tables at DAT_130009f50 / DAT_13000a3d0), and the regular opcode tables
  DAT_130009460/470/480/490/4a0/4b0/4c0/4d0/558/0a568. It calls the operand helpers
  FUN_130002a90, FUN_130002ad0, FUN_130002b10, FUN_130002b50, FUN_130002c30, FUN_130003630 and,
  after the switch, FUN_130001000 or FUN_1300016a0 depending on a capability bit at
  `*(proc+0x18)+4 & 0x40`.
- Offsets: proc +0xe0 flags dword, +0xe4 current opcode dword, +0x18 sub-object pointer; insn
  +0x18 itype, +0x1a returned type word, +0x1c flags, +0x29 operand class, +0x2c/+0x2d flags,
  +0x2e register, +0x30/+0x38 and +0x50..+0x70 operands, +0x51 operand type, +0x54/+0x55 flags,
  +0x56 register, +0x58/+0x60 immediates.
- Trap paths: none - an unrecognized encoding leaves itype 0 and returns 0.

## avr - FUN_1300047d0 @ 0x1300047d0

- Reached from: notify `FUN_130003920` case 4 (segment/EEPROM setup),
  `FUN_1300047d0(param_1, param_2, pIVar12, param_4)`.
- Behavior: subtarget feature applier. It switches on the subtarget number at `proc+0x140`
  (value-1) and selects three dwords per subtarget, stored at `proc+0x150`, `proc+0x154` and
  `proc+0x158` (values given as +0x150/+0x154/+0x158, e.g. subtarget 1 -> 0x20/0x200/0x40,
  subtargets 2 and 0x19 -> 0x200/0x1000/0x200, subtargets 4 and 101 -> 0x400/0x1000/0x200,
  subtarget 0x1f -> 0x1000/0x10000/0x1000). For an unknown
  subtarget it zeroes `proc+0x140` and returns 0. Otherwise it asks
  `choose_ioport_device2(proc+0x88, "avr.cfg", &callback_table)` (table PTR_FUN_1300087e8 with
  `proc` as context):
  - no device chosen: builds the default name `"avr%d"` through FUN_130004de0, clears a byte at
    `+4` of the object addressed by the qstring pointer at +0x88, stores the three feature dwords
    and returns 1;
  - device chosen: normalizes the qstring at +0x88, persists the device name with
    `netnode_supset(*(proc+0xd8), -1, name, len, 0x53)`, reloads the ioport table through
    FUN_130003190(proc+0x80, 4) (w15) and calls `auto_mark_range(0, -1, 0x28)`.
- Offsets: processor +0x80 ioport sub-object, +0x88/+0x90 device-name qstring, +0xd8 netnode,
  +0x140 subtarget, +0x150/+0x154/+0x158 feature dwords.
- Trap paths: none (no interr/swi; unknown subtarget is a silent reset to 0).

## riscv - FUN_130013130 @ 0x130013130

- Reached from: the constructor `FUN_1300127c0` (init `FUN_130012590` -> ctor, F409/F428) stores it
  as the field handler of the HI20 record (slot [0x1a]) and the GOT20 record (slot [0x21]) in the
  five-record fixup bank.
- Behavior: upper-immediate field fixup. It reads the 32-bit instruction at the target address
  (`get_dword(param_2)`), computes
  `((*(int*)(ctx+0x20) + *(int*)(ctx+0x18) + 0x800) & 0xfffff000) | (insn & 0xfff)`
  and writes it back with `put_dword`. The 0x800 is the standard round-up for the sign-extended
  low 12 bits, the 0xfff mask keeps the opcode/rd fields, and ctx+0x18/+0x20 are the two target
  components summed for the upper 20 bits (HI20/GOT20 are the same operation).
- Offsets: fixup context +0x18 and +0x20; instruction word at the EA passed in param_2.
- Trap paths: none (no interr/swi; no netnode in this body).
