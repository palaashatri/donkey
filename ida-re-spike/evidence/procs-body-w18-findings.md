# procs-body-w18 findings - one deeper callee per notifier for six processor modules

Worker: procs-body-w18. Scope: the slot-[0] notifiers of **nec850, mc6812, mc6816, m740, m7700,
m7900** (level 1-2 context from F435/F447/F460/F463/F466/F469). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w18\ghidra-<module>` (one per module), decompiled output
under `...\procs-body-w18\decomp\<module>\`. All addresses are image-base-relative (PE base
0x130000000). Each DLL was imported with `-noanalysis`, analyzed headlessly, then decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`.

For every module I picked one **direct callee of the notifier** that no earlier wave documented
(avoiding the callees named in F460/F463/F466/F469, and F435/F450's `FUN_13000af50` for nec850).
Each notifier was re-decompiled first; its switch agrees with the earlier findings.

## nec850 - notifier FUN_130009dc0, chosen FUN_13000b030 @ 0x13000b030

- Call site: notifier case 8 (options callback), `FUN_13000b030(proc, *param_3, param_3[1],
  param_3[2], param_3[4])`. A non-zero result is stored through `param_3[3]` and the notifier
  returns -1.
- Behavior: V850 options handler with two entry modes. With a NULL name it runs the
  "V850 specific options" dialog (`FUN_130009610`, callback `FUN_13000abb0`) whose template edits
  the CALLT base pointer, GP/TP/EP addresses, "Allow hidden R1 modifications" and the
  GP/TP/EP/R2 callee-saved flags. With a name it is a cfgopt applier: it walks 5-qword entries at
  table 0x13001c000 (`PTR_s_V850_MACRO_HIDDEN_R1_13001c000`) until the entry pointer reaches the
  `"V850_MACRO_HIDDEN_R1"` literal, calling `cfgopt_t__apply3(entry,0,argc,argv,proc)` on a match,
  then handles the four names V850_CTBP_EA, V850_GP_EA, V850_TP_EA, V850_EP_EA itself.
- Offsets: proc+0x98 CALLT base, +0xa0 GP, +0xa8 TP, +0xb0 EP; u16 status at +0xb8 (bit0
  hidden-R1, bit1 GP valid, bit2 TP valid, bit3 EP valid, bit4 R2 callee-saved - corroborated by
  notifier cases 0xbbb/0xbbe/0xbc1/0xbc2 which compute their return values from +0xb8). Changed
  values are mirrored with `set_default_sreg_value(0,...)` to sregs 0x86 (CTBP), 0x84 (GP),
  0x85 (TP), 0x87 (EP); a non-zero last argument triggers the refresh `FUN_13000ae20`.
- Trap paths: no `interr`. Error returns: 0 = dialog cancelled / nothing applied, 1 = unknown
  cfgopt name, 2 = value count != 2 for one of the four *_EA names.
- Evidence: `decomp\nec850\dll_0x13000b030_13000b030.c`, `dll_0x130009dc0_130009dc0.c`.

## mc6812 - notifier FUN_130006110, chosen FUN_130001960 @ 0x130001960

- Call site: notifier case 10 (ana), `FUN_130001960(proc, *param_3)`; it returns the instruction
  length from insn+0x1a.
- Behavior: the 68HC12 instruction decoder. When processor mode (+0xf8) == 2 and sreg 0x26 is
  valid it delegates to `FUN_130001010`. Otherwise it fetches the first byte and a 4-byte opcode
  entry from `DAT_130009520` (s16 mnemonic id at +0, u16 operand mask at +2), storing the
  mnemonic at insn+0x18. Opcode 0xc4 is a prefix: the second byte indexes `DAT_130009920`; a zero
  entry, or mask bit 0xd with mode != 2, falls back to plain 0xc4 with a byte operand; otherwise
  the opcode index becomes 0x100|byte and the mask is ANDed with 0xdfff. The mask then drives a
  long operand-class switch (0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200,
  0x408, 0x410, 0x480, 0x802, 0x804, 0x810, 0x880, 0x1002, 0x1004, 0x1010, 0x1080), with extra
  tables at `DAT_130009d28`/`DAT_130009d50` for register classes.
- Offsets: proc+0xf8 mode; insn+0x10 byte source/EA, +0x18 mnemonic, +0x1a length, +0x29/+0x2d
  operand types, +0x2e operand class, +0x30/+0x38 immediate/target values, +0x48 flags (bit 0x40
  set for the 0xf2..0xfd mnemonic group), +0x51/+0x55/+0x56 third operand, +0x58/+0x60 extra
  immediate, +0x79/+0x7d/+0x88 relative-branch fields. Post-decode aliasing rewrites the mnemonic
  from following bytes (0xb->0x30/0x34/0x2f, 0x79->0x5c/0x44, 0x7a->2, 0x7b->3, 0x92->0xad/
  0xaf/0xae).
- Trap paths: unknown operand class -> `interr(0x27b3)`; when `under_debugger` is set a `swi(3)`
  is executed instead (non-returning). Decode failures return 0.
- Evidence: `decomp\mc6812\dll_0x130001960_130001960.c`, `dll_0x130006110_130006110.c`.

## mc6816 - notifier FUN_130003dd0, chosen FUN_130003750 @ 0x130003750

- Call sites: notifier case 4 (line 53) and case 0x56 (line 153), both on the sub-object at
  proc+0x80.
- Behavior: ioport configuration loader for the +0x80 sub-object. It bails when the device string
  is "NONE" (or empty). Otherwise it reads the device name through vtable+0x48 into a 0x104 stack
  buffer, clears +0x40, calls vtable+0x10 (validate) and stores the incoming argument at +0x50
  only when validation succeeds, frees the old record vector at +0x20, then calls
  `read_ioports(&+0x20, &+8, namebuf, &callback_table)` with callback table
  `PTR_FUN_130033f68` and itself as context. If option bit 0 at +0x50 is set and the record count
  is non-zero, it walks the +0x28 records (0x58-byte stride) and registers each device through
  vtable+0x20(ctx, record[0], nameA, nameB); nameA/nameB come from the per-record (ptr +8,
  len +0x10) and (ptr +0x20, len +0x28) pairs, with the empty-string constant `DAT_130033a17`
  substituted when a length is 0.
- Offsets: sub-object +8 name buffer, +0x10 name length, +0x20 record base, +0x28 record count,
  +0x30 cleared on reload, +0x40 option byte cleared, +0x50 option word; vtable +0x10 validate,
  +0x20 register device, +0x48 get device name. (param_1 is a longlong*, so indexing [10] is byte
  offset 0x50.)
- Trap paths: no `interr` in this callee; the "NONE" case is the graceful bail and read_ioports
  errors are reported through the `PTR_FUN_130033f68` callback table.
- Evidence: `decomp\mc6816\dll_0x130003750_130003750.c`, `dll_0x130003dd0_130003dd0.c`.

## m740 - notifier FUN_130002780, chosen FUN_1300019d0 @ 0x1300019d0

- Call site: notifier case 0xd.
- Behavior: operand printer for an address-name operand. If the address-space name field
  `*(*(proc+0x18)+0x28)` is empty it reports "end of file" through `FUN_130001970` and returns.
  Otherwise: outctx vtable +0x98 (begin), then +0x30(addr-space name, tag 0x1b); `getinf(0x10)` +
  `get_ea_name` build the symbol name, and when one exists it emits a space (+0x58, 0x20) and the
  symbol (+0x30); it finishes with +0x78(0xffff) and frees the name buffer.
- Offsets: proc+0x18 = address-space handle, AS+0x28 = current name pointer; outctx vtable
  +0x98, +0x30, +0x58, +0x78.
- Trap paths: no `interr`; the empty-name path is the graceful "end of file" message.
- Evidence: `decomp\m740\dll_0x1300019d0_1300019d0.c`, `dll_0x130002780_130002780.c`.

## m7700 - notifier FUN_130003930, chosen FUN_130002a30 @ 0x130002a30

- Call site: notifier case 0xe.
- Behavior: annotates an operand with its segment name and paragraph offset.
  `get_segm_name(buf, seg, 1)` then `FUN_130002670(outctx)` prints the segment name; it takes the
  current address from outctx+0x10, subtracts `get_segm_para(seg)`, and when the difference is
  non-zero formats it with `btoa64` into a 0x88-byte buffer and prints that too via
  `FUN_130002670`. The segment-name buffer is freed at the end.
- Offsets: outctx+0x10 current address; the segment EA is the third argument; scratch buffer
  0x88 bytes on the stack.
- Trap paths: no `interr` and no error branch - a zero paragraph difference simply skips the
  offset text.
- Evidence: `decomp\m7700\dll_0x130002a30_130002a30.c`, `dll_0x130003930_130003930.c`.

## m7900 - notifier FUN_13000d080, chosen FUN_13000bd30 @ 0x13000bd30

- Call site: notifier case 0xd.
- Behavior: the same address-name operand printer shape as m740's case 0xd (vtable +0x98 begin,
  +0x30(name, tag 0x1b), `getinf(0x10)` + `get_ea_name` symbol, +0x58 space, +0x30 symbol,
  +0x78(0xffff), qfree), but it **pads**: it takes `strlen` of the operand name and emits spaces
  until the column reaches 8 before printing the symbol name. Empty-name path:
  `FUN_13000bcd0(outctx, "end of file")`.
- Offsets: proc+0x18 = address-space handle, AS+0x28 = current name pointer; outctx vtable
  +0x98, +0x30, +0x58, +0x78.
- Trap paths: no `interr`; the empty-name path is the graceful "end of file" message. The only
  behavioral difference from m740's twin is the 8-column padding loop.
- Evidence: `decomp\m7900\dll_0x13000bd30_13000bd30.c`, `dll_0x13000d080_13000d080.c`.

## Cross-checks and summary

- All six chosen callees are direct targets of their module's slot-[0] notifier and none of the
  six addresses was named in any report/evidence file before this one (grep over `ida-re\**\*.md`).
- Trap inventory: `interr(0x27b3)` in mc6812 FUN_130001960 (with the `under_debugger` -> `swi(3)`
  fallback); the other five have no `interr` - nec850 uses error return codes (0/1/2), mc6816
  bails on "NONE", and m740/m7900 print "end of file" via their message helpers.
- The m740/m7900 pair are the same operand-printing callback in two Mitsubishi DLLs; m7900 adds
  the 8-column padding. The nec850 callee extends F435/F450's sreg-event picture with the
  dialog/cfgopt side of the same +0xb8 status word.
