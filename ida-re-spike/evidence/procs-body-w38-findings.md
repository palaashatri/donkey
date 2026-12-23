# procs-body-w38 findings - one deeper notifier callee for pdp11, spc700, tms320c3, pic, mc68k, java

Worker: procs-body-w38. Scope: for each of six shipped processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`, one callee of the LPH[6] notifier that no earlier
wave documented, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w38\ghidra\w38`,
`-noanalysis` PE imports followed by an analysis pass, 8 GB heap, `DecompileSelected.java` by
address. Every chosen address was grepped against the report and all `ida-re\evidence` files;
the only prior hit is noted per section. All addresses are image-base-relative (PE base
0x130000000).

| module | notifier (earlier F entry) | notify case | chosen callee | shape |
|---|---|---|---|---|
| pdp11 | FUN_1300031c0 (F468/F499) | 0xd | **FUN_130002c80** | item-name + EA line printer |
| spc700 | FUN_130002ec0 (F454) | 0x5e | **FUN_130003d00** | standard modmerge handler registration |
| tms320c3 | FUN_130004200 (F453) | 0x10 | **FUN_130002bb0** | sreg-change annotator (twin of pic 0x130004320) |
| pic | FUN_130005c60 (F475) | 10 | **FUN_130001210** | family-dispatched instruction decoder |
| mc68k | FUN_13000bae0 (F416) | 0xb | **FUN_130008010** | operand applier + branch/reference fixups |
| java | FUN_1300080a0 (F528/F550) | 0x35 | **FUN_1300023b0** | StackMap push/pop commenter |

## pdp11.dll - FUN_130002c80 @ 0x130002c80 (notify 0xd)

- Call site: notifier case 0xd, `FUN_130002c80(module, insn, ...)`.
- Behavior: an item-name plus EA line printer. It reads the processor name at
  `*(module+0x18)+0x28` (the same `ph` sub-object used by the other pdp11 printers); when it is
  null it prints the literal `end of file` through FUN_130002250 and returns. Otherwise it opens
  the line (outctx slot `+0x98`), prints the name with attribute 0x1b (`+0x30`), then resolves
  `get_ea_name(qstring, getinf(0x10), 3, 0)`: if a name was produced it pads with spaces
  (`+0x58`, 0x20) until the running length reaches 8 (so at least one separator space) and
  prints the name (`+0x30`, attr 0).
  It ends the line (`+0x78`, 0xffff) and frees the qstring.
- Offsets: module `+0x18` processor handle, handle `+0x28` item name; outctx vtable `+0x30`,
  `+0x58`, `+0x78`, `+0x98`.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: the address appears in ida-re only as a call line inside
  `procs-body-w19-decomp\pdp11\dll_0x1300031c0_1300031c0.c`; its body was never dumped or
  documented before.
- Evidence: `C:\Users\palaa\code\zerg-work\procs-body-w38\decomp\pdp11\dll_0x130002c80_130002c80_pdp11.dll.c`.

## spc700.dll - FUN_130003d00 @ 0x130003d00 (notify 0x5e)

- Call site: notifier case 0x5e, `FUN_130003d00(*param_3)`.
- Behavior: the module's standard modmerge-handler registration. It builds the qstring
  `Processor specific` (0x12 chars + NUL), fills a 0x2c-byte stack record - `+0` the argument,
  `+8` the name qstring (ptr/len/cap), and dwords `-1` at `+0x20`, `2` at `+0x24`, `3` at
  `+0x28` - registers a one-time `atexit` handler `LAB_130005290` under the TLS guard
  `DAT_13000b164`, then calls
  `create_std_modmerge_handlers(&record, DAT_13000b140, &PTR_PTR_13000b090, 0, 0)`, and frees the
  name copy.
- Offsets: `DAT_13000b140` is the spc700 module-data global (LPH+0x140, F453); the handler table
  is `PTR_PTR_13000b090`; the record's fixed dwords are `-1/2/3`.
- Trap paths: none - no `interr`/`swi` (the name copy goes through `qalloc_or_throw`).
- Cross-module: same `Processor specific` registration name documented for m740/pic16 in F546;
  here it is a third module family using it.
- Evidence: `C:\Users\palaa\code\zerg-work\procs-body-w38\decomp\spc700\dll_0x130003d00_130003d00_spc700.dll.c`.

## tms320c3.dll - FUN_130002bb0 @ 0x130002bb0 (notify 0x10)

- Call site: notifier case 0x10, `FUN_130002bb0(module, insn, ...)`.
- Behavior: a segment-register change annotator. It runs only when `getinf(0x2c)` bit 9 is set
  and the instruction's segment resolves. For each sreg from `ph+0x44` (min) to `ph+0x48`
  (max), skipping `ph+0x50`, it reads the current range (`get_sreg_range`) and value
  (`get_sreg`) at the instruction EA and the previous range at EA-1. When the EA is at the
  segment start or the value changed, it prints `assume %s = %s` (register name from
  `*(ph+0x38)+8*sreg`, value via `btoa64` base 10 into a 0x88 buffer) - or `drop %s` when the
  value is -1 - skipping sreg `ph+0x54`.
- Offsets: insn `+0x10` EA; ph `+0x38` register-name array (8-byte entries), `+0x44` min sreg,
  `+0x48` max sreg, `+0x50` and `+0x54` skipped sregs; stack cookie `DAT_1300190c0`.
- Cross-module: the same body exists in pic.dll as FUN_130004320 (also notify 0x10; cookie
  `DAT_13000e0c0`, printer FUN_130003ab0) - one shared source compiled into both modules.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `C:\Users\palaa\code\zerg-work\procs-body-w38\decomp\tms320c3\dll_0x130002bb0_130002bb0_tms320c3.dll.c`
  (twin `decomp\pic\dll_0x130004320_130004320_pic.dll.c`).

## pic.dll - FUN_130001210 @ 0x130001210 (notify 10)

- Call site: notifier case 10, `FUN_130001210(module, insn, ...)`; the notifier returns its
  value as the decode result (instruction length).
- Behavior: family-dispatched instruction decoder. On `module+0xf6`: family 0 reads one
  `get_wide_byte` at the EA, sets length 1 and decodes through FUN_1300014e0 (8-bit core);
  family 1 likewise through FUN_1300017c0 (14-bit core); family 2 reads a word
  (`insn_get_next_word`) and decodes through FUN_130001ce0. It then rejects a zero mnemonic
  (`insn+0x18`) or zero length (`insn+0x1a`). When `getinf_flag(0xb,4)` or option byte
  `module+0xf4` bit 0 is set, mnemonic families are rewritten: 0xb -> 0x26/0x27 by
  `insn+0x56`; 0x13/0x14/0x15/0x16 -> after a FUN_130003660 check 0x2a..0x35 by `insn+0x58`
  (0/1/2); 0x1b -> 0x29; then `insn+0x29` and `insn+0x51` are cleared. It finishes with
  `construct_macro({table PTR_FUN_130009560, module, 0}, insn, flag)` where flag is
  `(ph+0xc & 0x10) != 0 && getinf_flag(0xb,4)`.
- Offsets: module `+0xf6` family selector, `+0xf4` option byte; insn `+0x10` EA, `+0x18`
  mnemonic, `+0x1a` length, `+0x29` operand type, `+0x51`, `+0x56`, `+0x58` operand field.
- Trap paths: family byte > 2 calls `FUN_130002430("interr: ana", ...)` followed by an
  unconditional `swi(3)` - the same hard-trap idiom documented for `interr: emu` in F537.
- Evidence: `C:\Users\palaa\code\zerg-work\procs-body-w38\decomp\pic\dll_0x130001210_130001210_pic.dll.c`.

## mc68k.dll - FUN_130008010 @ 0x130008010 (notify 0xb)

- Call site: notifier case 0xb, `FUN_130008010(module, insn)`; returns 1.
- Behavior: the operand applier. The mnemonic (`u16` at `insn+0x18`) indexes a descriptor
  table at `ph+0x70` (valid in `[ph+0x68, ph+0x6c)`, stride 0x10, flags dword at record `+8`);
  bit 0 of the flags is inverted into `module+0xd0`. Flags bits 8/9/0xa apply operands 1..3 in a
  first pass (post=1) and bits 4/8/0x10 repeat them in a second pass (post=0) through
  `FUN_130006b50`; bit 0xe reports problem type 6. Per-mnemonic fixups follow:
  - 0xaa: walks back with `decode_prev_insn` on a scratch insn_t (FUN_130004750); for a previous
    branch/call (itype 4) or a type-0x91/subtype-2 reference it computes the target from the
    previous operand offset, masks it with `*(*(module+0x20)+0x10)`, records
    `add_cref(ea, target)` and, if the target is a returning function (`func_does_return`), sets
    `module+0xd0 = 1`; `FUN_130005700(insn)` then post-processes the instruction.
  - 0xbd with flags bit 0xb clear: `get_word(ea)`, `FUN_13000b920(module, word, 0)` yields a
    register-list record; if it has more than one entry, `set_cmt(ea, *(record+0x20), 0)`.
  - 0xb6 with operand type 5 and `insn+0x30 < 0x10`, for file types 2/5/6/0xd: mapped address
    `value*4+0x80`; `add_dref(ea, addr, 1)` and `add_cref(ea, get_dword(addr), 0x11)`.
  - 0x77 with `flags & 0xf000000 == 0`: toggles operand sign when `is_invsign` disagrees with
    `module+0xb8` bit 0.
  - 0x76/0x91 with operand type 2: at auto state > 0x27 it re-decodes and applies `op_offset`
    with the default refinfo type unless the operand already carries a 0x200 refinfo class.
  - 0x74 with operand type 4 and the byte signature `N, 0xfb, 0x18, 0x06` at EA: EA is matched
    against a two-entry table (`DAT_13000f818` addresses, `PTR_DAT_13000f808` expected bytes via
    `equal_bytes(..., 0xff)`); on a hit the count byte at +5 selects `count>>3` following 4-byte
    items that become data (`create_data(..., 0x20000000, 4)`, `set_op_type(0x11111101100000)`)
    with `add_cref(ea, item+4, 0x13)`.
- `getinf_flag(10,0x1000)` at auto state 0x28 runs `recalc_spd(ea)` or `FUN_130009590(insn)` for
  stack-pointer bookkeeping. Finally, when `module+0xd0` is set, `add_cref(ea, ea+len, 0x15)`.
- Offsets: ph `+0x68/+0x6c/+0x70` descriptor table; module `+0x10` ph, `+0x20` address-mask
  holder, `+0xb8` option u16, `+0xd0` flag byte; insn `+0x10` EA, `+0x18` mnemonic, `+0x1a`
  length, `+0x28/+0x50/+0x78` operand slots, `+0x29` operand type, `+0x30` operand value.
- Trap paths: none - no `interr`/`swi`; stack cookie `DAT_1300160c0`.
- Evidence: `C:\Users\palaa\code\zerg-work\procs-body-w38\decomp\mc68k\dll_0x130008010_130008010_mc68k.dll.c`.

## java.dll - FUN_1300023b0 @ 0x1300023b0 (notify 0x35)

- Call site: notifier case 0x35, `FUN_1300023b0(module, *param_3, param_3[1])`; the notifier
  maps a non-zero result to 1.
- Behavior: a StackMap commenter. It runs only when the private netnode at `module+0x81a9`
  exists. It classifies the instruction as a push or pop: operand type (`insn+0x29`) 2 gives
  `Add 8-bit signed const to` (mnemonic 0x84), `Return` (0xa9), or `Push`/`Pop` from the opcode
  descriptor at `ph+0x68/0x6c/0x70` (stride 0x10, flags bit 4 = Pop; `insn+0x48` must be 0);
  any other operand type must be 0 with `insn+0x48 >= 0`, and the label is `Push` when the
  mnemonic is < 0x3b else `Pop`. The lookup key is the operand value (`insn+0x38`) directly for
  type 2, otherwise `value - module+0x818d` (rejected if negative). It reads a 10-byte record
  with `netnode_supval(node, key, buf, 10)` and resolves its u16 field at record `+4` through
  `FUN_130013670(module, index, module+0xc4, 0x8000, 0xd)`; on success it formats `"%s %s"`
  (label, resolved name) into a qstring via FUN_1300025a0 and returns name length-1, else 0.
- Offsets: module `+0x81a9` StackMap netnode, `+0x818d` code base, `+0xc4` name buffer
  (0x8000 capacity), `+0x10` ph; insn `+0x18` mnemonic, `+0x29` operand type, `+0x38` operand
  value, `+0x48` flag.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `C:\Users\palaa\code\zerg-work\procs-body-w38\decomp\java\dll_0x1300023b0_1300023b0_java.dll.c`.

## Summary

Six previously undocumented notifier callees across six processor modules: two printers
(pdp11, java), one merge-handler registrar (spc700), one sreg annotator shared between
tms320c3 and pic, one family-dispatched decoder with a hard trap (pic), and one operand
applier with branch/reference fixups (mc68k). The pic decoder is the only one of the six that
contains a trap path (`interr: ana` + `swi(3)`).
