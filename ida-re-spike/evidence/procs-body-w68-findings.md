# procs-body-w68 findings - one level deeper in six processor modules

Worker: procs-body-w68. Scope: nios2, j6800, jc8051, pdp11, m65, i51 - a callee of each notifier
that no earlier wave documented. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w68\ghidra` (project `w68proj`), decompiled output under
`...\procs-body-w68\decomp\<module>\`. All addresses are image-base-relative (PE base 0x130000000).

Method: the four shipped DLLs involved (i51, m65, pdp11, mc8) imported with `-noanalysis`, then
processed and decompiled with DecompileSelected.java by address. Every chosen address was first
grep-checked against the report and all evidence `*.md/*.txt/*.log` files and against
`evidence\dll-decomp` file names - all five chosen addresses have ZERO prior hits.

## Shipping check (three of the six "modules" have no DLL of their own)

- **nios2 - does not ship at all.** No Nios II processor module exists anywhere in
  `C:\Program Files\IDA Professional 9.3` (no `nios2.dll`, no Nios file, no Nios entry in the
  187-DLL inventory F333). What does ship: the 69 procs DLLs plus three Python processors
  (`ebc.py`, `msp430.py`, `spu.py`) - none for Nios. The only Nios-II mention in the whole install
  is the U-Boot architecture table in the `uimage` loader (`IH_ARCH_NIOS2 = 15  # Nios-II`,
  next to `IH_ARCH_NIOS = 13  # Nios-32`), i.e. a loader-side arch name, not a processor module.
  So there is no init chain and no callee to go deeper into.
- **j6800 - ships inside `mc8.dll`** (the shared MC68xx/HCS08 module; F635: CPU-name table
  0x130009bf0 lists 6809, 6808, hcs08, 6805, 6811, 6801, 6803, 6800). Analyzed below in mc8.dll.
- **jc8051 - ships as `i51.dll`** (the Intel 8051 module, netnode "$ intel 8051"). Analyzed below.

## nios2 - no shipped module

Chosen callee: **none** - there is no Nios II code in this installation to descend into.
Offsets/traps: not applicable. Nearest shipped evidence: `loaders\uimage.py` arch-name table only.

## j6800 - mc8.dll, chosen callee FUN_130002610 @ 0x130002610

- Notifier context: mc8 main table 0x13000a040 slot [0] = FUN_130003840 (F450); case 0x26 calls
  FUN_130002610(*param_3) - the 6800-family instruction-type dispatch.
- Behavior: FUN_130002610(insn) reads the signed byte at `insn+0x100`, computes an operand offset
  `((int)(char)b >> 7 & 0xfffffff0) + 8` (i.e. **+8 for b >= 0, -8 for b < 0**) and calls the
  object's vtable slot **+0x110** with `(insn, offset, PTR_DAT_1300087b8[(char)b])` - a type
  pointer taken from the pointer table at 0x1300087b8 indexed by the same signed byte. It is a
  two-slot operand-type setter (forward/backward operand), no return value.
- The notifier guards it: case 0x26 only runs for itype u16 `insn+0x18 == 0x43` and returns 2 when
  the byte at `insn+0x29 != 7`, else 0; every other itype falls through to 0.
- Offsets: insn +0x18 itype, +0x29 type byte, +0x100 dispatch byte; vtable +0x110; table
  0x1300087b8. Trap paths: **none** in the chosen callee (no interr/swi); the mc8 notifier traps
  elsewhere (interr 0x27cb/0x27cc/0x2860) but not on this path.
- Evidence: `decomp\mc8\dll_0x130002610_130002610_mc8.dll.c`,
  `decomp\mc8\dll_0x130003840_130003840_mc8.dll.c`.

## jc8051 - i51.dll, chosen callee FUN_1300046d0 @ 0x1300046d0

- Notifier context: i51 notifier FUN_130005150 (F441/F445), case 4 - the segment-setup case.
- Behavior: the segment creator. It builds a segm_desc_t on the stack (`&local_e8`), zeroing
  +0x10..+0x2a, setting **+0xbc = -1** and copying two .data qwords (_DAT_13000a300,
  _UNK_13000a308) into **eight 16-byte pairs at desc+0x38 .. +0xb7**. It then picks the start:
  if the mode/device dword `proc+0x100 < 1` -> `find_free_chunk(0, param_2, 0xf)`, else
  `getinf(0x14)` rounded up to 16. Then `desc+8 = param_2 + start` (end ea),
  `desc+0x30 = allocate_selector((start - param_3) >> 4)` (one selector per 16-byte paragraph),
  `desc+0xb8 = 0xc` (segment type), and `add_segm_ex(&local_e8, param_4 /*name*/, 0 /*sclass*/,
  3 /*flags*/)`. Returns `start - param_3`.
- Call sites in case 4: `(0xfe80, 0x180, "CODE")`, `(0x100, 0, "CODE")`, `(0x80, 0x80,
  "$ intel 8051")` - so param_2 is the segment span, param_3 the prefix excluded from selector
  allocation, param_4 the segment name.
- Offsets: proc +0x100 device/mode index; desc +0 start, +8 end, +0x30 selector, +0x38 defaults,
  +0xb8 type, +0xbc -1. Trap paths: **none** (no interr/swi).
- Also decompiled nearby but not chosen: FUN_130003230 @ 0x130003230 (case 0x20) is a 4-line
  predicate - true unless arg != 0 and itype == 0x18, in which case `get_byte(ea) != 0xff`.
- Evidence: `decomp\i51\dll_0x1300046d0_1300046d0_i51.dll.c`,
  `decomp\i51\dll_0x130005150_130005150_i51.dll.c`.

## pdp11 - pdp11.dll, chosen callee FUN_130002d90 @ 0x130002d90

- Notifier context: FUN_1300031c0 (F468/F499), case 0xc calls FUN_130002d90(*param_3).
- Behavior: a one-line virtual trampoline - `(*(*obj + 0x168))(obj, 0xb, 0, 0)`. It ignores the
  processor object entirely and tail-dispatches into vtable slot **+0x168** of the passed object
  with the constants 0xb, 0, 0; returns void.
- Sibling case, also never documented and zero-hit: case 0x12 -> FUN_1300023e0 @ 0x1300023e0 =
  `(*(*obj + 0x110))(obj, 8, PTR_DAT_130005d98[*(byte *)(obj + 0xfc)])` - same trampoline shape,
  slot +0x110, type pointer from table 0x130005d98 indexed by the byte at **obj+0xfc**.
- Offsets: vtable slots +0x168 and +0x110; obj +0xfc. Trap paths: **none** in either function.
- Note: the case-0x13 thunk target FUN_130002410 (operand formatter) was deliberately NOT chosen -
  the bare address 0x130002410 also appears as f2mc's function in F595/w27 (different DLL).
- Evidence: `decomp\pdp11\dll_0x130002d90_130002d90_pdp11.dll.c`,
  `decomp\pdp11\dll_0x1300023e0_1300023e0_pdp11.dll.c`.

## m65 - m65.dll, chosen callee FUN_130002040 @ 0x130002040

- Notifier context: m65's slot-[0] dispatcher FUN_130002340 (F450/F472), case 0xe calls
  FUN_130002040(proc, *param_3 /*op*/, param_3[1] /*ea*/).
- Behavior: operand-text output. It caches `op+0x10` (the op's ea), fetches the short segment name
  (`get_segm_name(..., ea, 1)`) and reads the address-space object `ash = *(proc+0x18)` and its
  u16 flags at `ash+4`: if bit **0x2** is clear it calls the helper FUN_130001b20 (itself a
  trampoline to outctx vtable **+0x90**), then appends the segment name through vtable **+0x80**
  (max length 0xffff) when bit **0x10** is set and `&DAT_130004f78` when bit **0x80** is set;
  if bit 0x2 is set only the helper runs. Finally, when `getinf(0x2c)` bit **8** is set and the
  cached ea differs from `get_segm_base(ea)`, it formats the delta with `btoa64` into a 0x88-byte
  buffer and calls the helper again.
- Offsets: op +0x10 ea; proc +0x18 ash; ash +4 flags (0x2/0x10/0x80); inf 0x2c bit 8; outctx vtable
  +0x80/+0x90. Trap paths: **none** in the chosen callee. (The neighbouring case-0xd printer
  FUN_1300018e0 does trap at interr 0x208/0x206 - already documented in F534 context.)
- Evidence: `decomp\m65\dll_0x130002040_130002040_m65.dll.c`,
  `decomp\m65\dll_0x130002340_130002340_m65.dll.c`,
  `decomp\m65\dll_0x130001b20_130001b20_m65.dll.c`.

## i51 - i51.dll, chosen callee FUN_130003650 @ 0x130003650

- Notifier context: FUN_130005150, case 0xd calls FUN_130003650(proc, *param_3, param_3[1], p4).
- Behavior: the instruction-line printer. If `ash+0x28` (instruction text) is empty it emits
  "end of file" through FUN_130003570 and returns. Otherwise: outctx vtable **+0x98** (no args),
  then **+0x30(ctx, ash+0x28, 0x1b)** (append the mnemonic field, cap 27), then
  `get_ea_name(buf, getinf(0x10), 3, 0)` (GN_VISIBLE|GN_COLORED). If a name was found it emits
  separator **+0x58(ctx, 0x20)**, appends `ash+0x30` through +0x30 when the segment flags
  `ash+4` bit **0x200** is set, appends the name, then flushes with **+0x78(ctx, 0xffff)** and
  qfree's the name buffer.
- Offsets: proc +0x18 ash; ash +0x28 text, +0x30 extra text, +4 flags; inf 0x10; outctx vtable
  +0x30/+0x58/+0x78/+0x98. Trap paths: **none**.
- Evidence: `decomp\i51\dll_0x130003650_130003650_i51.dll.c`,
  `decomp\i51\dll_0x130005150_130005150_i51.dll.c`.

## Collision check summary

| module | DLL | chosen callee | prior hits in report/evidence |
|---|---|---|---|
| nios2 | none shipped | - | - |
| j6800 | mc8.dll | 0x130002610 | 0 |
| jc8051 | i51.dll | 0x1300046d0 | 0 |
| pdp11 | pdp11.dll | 0x130002d90 | 0 (sibling 0x1300023e0: 0) |
| m65 | m65.dll | 0x130002040 | 0 |
| i51 | i51.dll | 0x130003650 | 0 |
