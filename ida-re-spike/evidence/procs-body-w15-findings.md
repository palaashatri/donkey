# procs-body-w15 findings - one level deeper in six processor modules

Worker: procs-body-w15. Scope: init-chain bodies of **sam8, pic, pic16, avr, arm, mips** under
`C:\Program Files\IDA Professional 9.3\procs\`, each with one callee of its notifier/constructor that
earlier waves did not document. Private Ghidra 12.2 projects: `C:\Users\palaa\code\zerg-work\procs-body-w15\ghidra-<module>`
(procs-<module>), decompiled output under `...\decomp\<module>\`, logs under `...\logs\`, helper copies of
DecompileSelected/DumpQwords in `...\scripts\`. All addresses are image-base-relative (PE base 0x130000000).

Method: each DLL imported with `-noanalysis`, LPH table dumped with DumpQwords.java, full analysis run on
first `-process`, then init + notifier/constructor + the chosen callee decompiled with DecompileSelected.java
by address in the same private project. LPH[6] re-read in this project for all six agrees with the report:
sam8 0x130002f80, pic 0x1300049c0, pic16 0x130004480, avr 0x130002d50, arm 0x1300223a0, mips 0x13001c8e0.
All six init bodies gate on `param_2 == 0x59` (repeat confirmations of the shared selector).

## sam8 - LPH 0x130007000, LPH[6] = 0x130002f80 (FUN_130002f80)

- Init re-read: gate 0x59; `qalloc_or_throw(0x80)`; vtable `PTR_FUN_130005f00` at +0; no sub-table, no
  netnode, no `set_module_data` (the F462 minimal-module deviation re-confirmed).
- Notifier FUN_1300030c0 (vtable[0]): case 0 `setinf_flag(3,0x20,0x130000001)`; case 4 adds the "code"
  (0x10000) and "meme" (0x800000) segments; case 0xb -> FUN_130002350 (F462); cases 0xc/0xd/0xe/0x11/0x13/0x14
  are operand-output helpers.
- **Deeper callee FUN_130002b10 @ 0x130002b10** (reached from case 0x13 via `thunk_FUN_130002b10`): the SAM8
  operand output formatter (outctx in param_1, insn in param_2). It switches on the operand type byte at
  insn+1 (1..10) and drives the outctx vtable:
  - type 1: u16 at insn+6 through `FUN_1300028a0(..., -1)`.
  - type 3: emits '#' (0x23) then formats the u16 register at insn+0x18: `< 0xc0` -> `"0%XH"`
    (0x130005a04) else `"R%u"` (0x1300059f8) with the 0xc0 offset; wraps in '[' ']' and prints the second
    half with `"RR%u"` (0x1300059fc).
  - type 4: direct address at insn+0x10; when insn+6 == 2 it adds 0x800000 (the "meme" segment base from
    case 4) and prints via FUN_130002840, then `"RR%u"` of the u16 at insn+0x1a.
  - type 5: delegates to outctx vtable+0x10 (custom operand printer).
  - type 9 and the default: outctx vtable+0x70 (decode address); on failure it emits problem 0xa1 via
    vtable+0x10 and calls `remember_problem(2, *(longlong *)(outctx + 0xf0), 0)` - outctx+0xf0 is the
    current instruction EA. This is the module's only diagnostic path (no interr).
  - type 0xb: `FUN_1300028a0` with the u16 at insn+6 and the int at insn+0x18.
- Offsets touched: insn +1 (operand type), +6 (u16), +0x10 (operand value), +0x18 (u16/int), +0x1a (u16),
  +0x20/+0x21 (bool flags); outctx vtable slots +0x10/+0x18/+0x30/+0x70 and outctx+0xf0 (EA).
- Netnode/config: **none** - no netnode call in this body (SAM8 has no namespace at all).
- Alternatives inspected and left out as thin: FUN_130002df0 (three indirect calls), FUN_130002e50
  (one indirect call), FUN_130002ed0 (getinf(0x2c) bit 8 + segment-base delta).
- Evidence: `decomp\sam8\dll_0x130002b10_130002b10.c`, `dll_0x1300030c0_1300030c0.c`,
  `dll_0x130002f80_130002f80.c`, `dll_0x130002df0_130002df0.c`, `dll_0x130002e50_130002e50.c`,
  `dll_0x130002ed0_130002ed0.c`, `logs\sam8-*.log`.

## pic - LPH 0x13000e000, LPH[6] = 0x1300049c0 (FUN_1300049c0)

- Init re-read: gate 0x59; object 0x120; vtable `PTR_FUN_13000ac48` at +0, sub-vtable `PTR_FUN_13000abf8` at
  +0x78; `set_module_data(&DAT_13000e140)`; +0xf8 = "pic12.cfg", u16 +0xf4 = 1, family byte +0xf6 = 0.
- Notifier FUN_130005c60 (vtable[0], F475): `netnode_check(+0xe0, "$ pic", 0, 1)` in cases 0/0x5f; case 4
  creates the 0x200 config segment and calls the callee; case 0x56 name match -> FUN_130006b90 (F450).
- **Deeper callee FUN_130006e40 @ 0x130006e40** (case 4, arg 5 or 7): the PIC ioport device applier.
  It calls `choose_ioport_device2(obj+0x80, *(obj+0xf8), &local_18)` where local_18 is the callback table
  `PTR_FUN_13000a8e8` plus a local uint option mask. If a device was chosen: when the qstring at +0x80 is
  not "NONE" the device name is persisted with `netnode_supset(*(obj+0xe0), -1, name, 0, 0x53)` (fallback
  string is the empty string at 0x13000a351). Then `FUN_130005520(obj+0x78, 7, &mask)` queries the
  family-specific feature bits of the device; on success `FUN_130006c90(obj+0x78, name, mask & ~1)`
  installs the ioports, and when mask bit 0 is set `FUN_130004ea0(obj, name, mask & ~1, *(obj+0xf8))`
  renames the port/register placeholders.
- Offsets: +0x78 ioport sub-object, +0x80/+0x88 device-name qstring, +0xe0 netnode, +0xf8 default device
  name; mask bit 0 gates the rename pass.
- Netnode/config: `$ pic` netnode (+0xe0), supval tag **0x53** = device name.
- Trap paths: none in this body.
- Evidence: `decomp\pic\dll_0x130006e40_130006e40.c`, `dll_0x130005c60_130005c60.c`,
  `dll_0x1300049c0_1300049c0.c`, `logs\pic-*.log`.

## pic16 - LPH 0x13000c000, LPH[6] = 0x130004480 (FUN_130004480)

- Init re-read: gate 0x59; object 0x120; vtable `PTR_FUN_130009808` at +0, sub-vtable `PTR_FUN_1300097b8`
  at +0x78; netnode at +0xe0 through the pointer at +0xd0; `set_module_data(&DAT_13000c140)`.
- Notifier FUN_130005790 (F462): "$ pic" namespace at +0xe0, family selector FUN_130006450 (F462) in
  case 2, options/device path in case 4, dialog in case 8, name match in 0x56, event conversion in 0x60.
- **Deeper callee FUN_1300050e0 @ 0x1300050e0** (case 4, called as `FUN_1300050e0(netnode +0x78, 7,
  &mask)`): the PIC16 loader-options form builder. For every bit present in param_2 it appends a checkbox
  line to a 0x400 stack buffer after the header: bit 0 `"<#Rename port and I/O registers#I/O ports:C>"`,
  bit 1 `"<#Adjust the segments#Memory layout:C>"`, bit 2 `"<#Create interrupt vectors and/or entry
  points#Interrupts:C>"`, then `">\n\n"`. Checked state is tracked in a u16[8] array initialised from
  `*param_3`. It runs the variadic dialog runner `FUN_130004db0(string, u16array, checked_mask, bit)` -
  the same runner the notifier uses for the "PIC specific options" dialog in case 8. On OK it rewrites
  `*param_3` with the three bits set/cleared from the dialog result and returns 1; a cancelled dialog or
  param_2 == 0 returns 0.
- **Trap path**: every string append is bounds-checked against the stack-cookie slot (local_38); on
  exhaustion `interr(0x208)`, and `swi(3)` under a debugger (no return).
- Offsets: the u16 option array entries 0..2 are the three checkboxes; `*param_3` is the option mask the
  caller later applies with FUN_130004910 / FUN_130004ac0.
- Netnode/config: no netnode call in this body (all netnode work stays in the notifier).
- Evidence: `decomp\pic16\dll_0x1300050e0_1300050e0.c`, `dll_0x130005790_130005790.c`,
  `dll_0x130004480_130004480.c`, `logs\pic16-*.log`.

## avr - LPH 0x13000b000, LPH[6] = 0x130002d50 (FUN_130002d50)

- Init re-read: gate 0x59; object 0x160; vtable `PTR_FUN_1300087c0` at +0, `PTR_FUN_130008760` at +0x80,
  `PTR_FUN_1300087b0` at +0xe8; `set_module_data(&DAT_13000b180)`.
- Notifier FUN_130003920 (F416/F427): `"$ atmel"` at +0x78, event hook at +0xe8, +0x120 = FUN_1300033a0,
  custom fixup u16 +0x138 / refinfo dword +0x13c, +0x118 = refinfo | 0x40, EEPROM segment + file2base in
  case 4, device name persisted at supval 0x53 of the netnode at +0x78.
- **Deeper callee FUN_130003190 @ 0x130003190** (called from cases 5/0x56 and 8 as
  `FUN_130003190(param_1 + 0x80, 0)`): the AVR ioport/register config loader for the +0x80 sub-object.
  It reads the device-name qstring at +0x08/+0x10; if it is not "NONE" it fetches the device description
  through sub-vtable +0x48 into a 0x104 stack buffer, clears +0x40, asks the +0x10 usability predicate and
  stores the flag dword at +0x50 (bit 0 = rename ports), frees the old ioport table (+0x20 data, +0x28
  count, +0x30 cleared) via FUN_130004690/qfree, and reloads it with
  `read_ioports(&table +0x20, &name +0x08, desc, &PTR_FUN_130008628)`. When bit 0 of +0x50 is set it walks
  the 0x58-byte ioport records and calls sub-vtable +0x20(port_ea, register_name, comment) for each.
- Offsets: sub-object +0x08 qstring data / +0x10 length, +0x20 ioport table, +0x28 count, +0x30 cleared,
  +0x40 cleared, +0x48 description vtable slot (predicate at +0x10), +0x50 flag dword; record stride 0x58.
- Netnode/config: no netnode call in this body; it repopulates the in-memory ioport table from the device
  description that the notifier persists at tag 0x53.
- Trap paths: none in this body.
- Evidence: `decomp\avr\dll_0x130003190_130003190.c`, `dll_0x130003920_130003920.c`,
  `dll_0x130002d50_130002d50.c`, `logs\avr-*.log`.

## arm - LPH 0x130077770, LPH[6] = 0x1300223a0 (FUN_1300223a0)

- Init re-read: gate 0x59; `qalloc_or_throw(0x2b0)`; constructor FUN_130022440; `set_module_data(&DAT_130078fe0)`.
- Constructor FUN_130022440 (F416): base handles, three sub-vtables (`PTR_FUN_130060658` at +0,
  `PTR_FUN_130060638` at +0x78, `PTR_FUN_130060648` at +0x90), two intrusive list heads, then
  `FUN_1300329d0()` stored at +0x260 and `FUN_13001d490()`.
- **Deeper callee FUN_1300329d0 @ 0x1300329d0** (no args, returns the table): ARM fixup/relocation
  descriptor-table builder. It allocates 0x1f8 bytes with FUN_130056400 (NULL on failure) and fills a bank
  of 0x38-byte entries: each entry is `{+0 tag 0x38, +0x10 count, +0x14 feature mask, +0x18 value 0x40,
  +0x20/+0x28/+0x30 callbacks}`. Masks observed: 0x1004, 0x101004, 0x201004, 0x301004, 0x1f04. Named
  classes embedded in the bank: **MV16_00, MV16_16, MV16_32, MV16_48, PAGEOFF, PREL31**, plus the shared
  sub-tables **PAGE** (0x130062dc8), **HI12** (0x130062e30), **LO21** (0x130062f00) - the ARM relocation
  kinds. Top-level callbacks FUN_130032cd0 (+0x60) and FUN_130032d10 (+0x68); the repeated per-class
  callback trio is FUN_1300333c0 / FUN_1300334e0 / FUN_130033550.
- Offsets: table header +0..0x37 (tag, PAGE ptr at +8, 10 at +0x10, 4 at +0x14, 0x40 at +0x18, callbacks
  +0x60/+0x68), then 8 entries of 0x38 bytes filling up to 0x1f8. The table is stored at processor +0x260.
- Netnode/config: no netnode call (pure descriptor construction).
- Trap paths: none - allocation failure is returned as NULL.
- Evidence: `decomp\arm\dll_0x1300329d0_1300329d0.c`, `dll_0x130022440_130022440.c`,
  `dll_0x1300223a0_1300223a0.c`, `logs\arm-*.log`.

## mips - LPH 0x130052010, LPH[6] = 0x13001c8e0 (FUN_13001c8e0)

- Init re-read: gate 0x59; object 0x278; vtable `PTR_FUN_1300451a0` at +0, sub-vtable `PTR_FUN_130045190`
  at +0x80; `set_module_data(&DAT_130052310)`.
- Notifier FUN_13001e4c0 (F416): case 0 hooks at +0x80, `netnode_check(+0x98, "$ mips", 0, 1)`,
  FUN_130026ba0, then the callee result at +0x270; case 1 tears down with FUN_130027f90(*(+0x270));
  cases 0x3f/0x41/0x56 call `invalidate_regfinder_cache`; case 0x62 returns +0x270.
- **Deeper callee FUN_130027040 @ 0x130027040** (case 0, `param_1` = processor object): MIPS register-finder
  constructor. Allocates 0xf8 bytes with FUN_13002c0cc (NULL on failure), installs `PTR_FUN_130049538` as
  vtable, stores the owner back-pointer at +8, sets u32 +0x10 = 5, u32 +0x14 = 1, +0x48 = -1, zeroes the
  rest, sets u16 +0xf0 = 0x100, then runs the base initialiser `reg_finder_ctr(obj)` and swaps the vtable
  to `PTR_FUN_130049588` (base -> derived construction step).
- Offsets: +8 owner (processor), +0x10 = 5, +0x14 = 1, +0x48 = -1, +0xf0 (u16) = 0x100; vtable +0.
- Netnode/config: no netnode call; the object is the register-finder cache at processor +0x270 that the
  notifier invalidates in cases 0x3f/0x41/0x56 and destroys in case 1.
- Trap paths: none - allocation failure returns NULL.
- Evidence: `decomp\mips\dll_0x130027040_130027040.c`, `dll_0x13001e4c0_13001e4c0.c`,
  `dll_0x13001c8e0_13001c8e0.c`, `logs\mips-*.log`.

## Cross-checks and summary

- LPH[6] re-dumped from the tables in this private project for all six: sam8 0x130002f80, pic 0x1300049c0,
  pic16 0x130004480, avr 0x130002d50, arm 0x1300223a0, mips 0x13001c8e0 - all match the report.
- The 0x59 gate is re-confirmed in all six init bodies (repeat confirmations).
- Deeper callees documented here: sam8 FUN_130002b10 (operand formatter), pic FUN_130006e40 (ioport
  device applier, netnode supval 0x53), pic16 FUN_1300050e0 (options form builder, interr(0x208) trap),
  avr FUN_130003190 (ioport config loader), arm FUN_1300329d0 (fixup descriptor bank), mips FUN_130027040
  (register-finder constructor). None of them appears in F416/F450/F462/F468/F471 or in the w10-w14 callee
  lists.
- Trap paths: only pic16 has one in these six bodies (buffer-bound interr(0x208)/swi(3)); sam8 reports
  through remember_problem, the other four have no trap.
