# procs-body-w25 findings - one deeper callee per notifier for six processor modules

Worker: procs-body-w25. Scope: the slot-[0] notifiers of **m740, m7700, m7900, mc6812, mc6816,
pic** (level 1-2 context from F447/F450/F460/F463/F466/F469/F475/F517). Private Ghidra 12.2
project `w25` at `C:\Users\palaa\code\zerg-work\procs-body-w25\ghidra-procs`, decompiled output
under `...\procs-body-w25\decomp\<module>\`. All addresses are image-base-relative (PE base
0x130000000). The six DLLs were imported with `-noanalysis`, analyzed headlessly, then decompiled
by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`.

For every module I re-decompiled the notifier first, then picked one **direct callee of the
notifier** that no earlier wave documented, avoiding every callee named in F460/F463/F466/F469/
F475/F517 and in the w7/w8/w15 evidence files (m740 FUN_130003160, m7700 FUN_1300034e0, m7900
FUN_13000d740, mc6812 FUN_130003e90, mc6816 FUN_130003a10, pic FUN_130006e40). A grep over all
`ida-re\**\*.md` for the six chosen addresses below returns no prior mention.

## m740 - notifier FUN_130002780, chosen FUN_130001c90 @ 0x130001c90

- Call site: notifier case 0x13, `FUN_130001c90((longlong *)*param_3, param_3[1])`; the notifier
  maps the byte result to `(ret & 0xff) * 2 - 1` (so 1 on success).
- Behavior: an instruction-record dispatcher for the first notify argument (a vtable object used
  as an output context). It switches on the record type byte at rec+1 (values 0..7):
  - type 1: prints one register-descriptor entry - `vtable+0x30(ctx, *(ctx[0x4e]+0x38 +
    *(u16 *)(rec+6)*8), 0x21)`, i.e. an 8-byte-stride pointer array inside the sub-object at
    ctx+0x270, indexed by the record's u16 field.
  - type 5: unless `rec+0x20 & 4`, emits '#' (0x23) via `vtable+0x18`, then prints the operand
    with `vtable+0x10(ctx, rec, 0)`.
  - type 4: `FUN_130001e70(ctx)` - prints an operand with sign/space/closing punctuation
    (chars 0x2c, 0x20, 0x29), reads the flag byte at ctx+0x128 and the pointer array at
    ctx+0x270/+0x38 indexed by the u16 at ctx+0x10e, and consults the byte at ctx+0x27c.
  - default (0, 2, 7, ...): `FUN_130001d90(ctx, rec, 1)` - wraps the operand in '(' / '\\'
    according to rec+0x20 bits 1/0 (bit 0 also forces an 8-bit width), tries
    `vtable+0x70(ctx, rec, ctx[0x1c]*0x10 + *(rec+0x10))`, emits a quote (0x12) via +0x38,
    prints with `vtable+0x10(ctx, rec, 0xa1)` (`0x91` for 8-bit), then closes with +0x40 and ')'.
- Offsets: record +1 type, +6 u16 index, +0x10 value, +0x20 flag byte; ctx +0xe0 (used as
  `ctx[0x1c] * 0x10`), +0x128 flag byte, +0x10e u16, +0x270 sub-object (+0x38 array), +0x27c
  flags. Vtable slots used: +0x10, +0x18, +0x30, +0x38, +0x40, +0x70.
- Trap paths: types 3 and 6, and any type > 7, reach `interr(0x2728)` (non-returning); when
  `under_debugger` is set a `swi(3)` is executed instead. The type-4 callee FUN_130001e70 has its
  own `interr(0x2727)` for a record with none of the flag bits 1/2/4/8/0x10/0x20 set.
- Evidence: `decomp\m740\dll_0x130001c90_130001c90.c`, `dll_0x130001d90_130001d90.c`,
  `dll_0x130001e70_130001e70.c`, `dll_0x130002780_130002780.c`.

## m7700 - notifier FUN_130003930, chosen FUN_130001d40 @ 0x130001d40

- Call site: notifier case 0x3b, `FUN_130001d40((longlong *)*param_3)`; the notifier returns 1 and
  discards the callee's result.
- Behavior: function-prologue / frame auto-detector on a func_t*. First `FUN_130002430(func[0])`
  scans instructions forward: it stops on mnemonic 0x47 and returns success (with a byte of the
  length) when mnemonic 0x46 is met. On success it sets func[2] |= 2 and uses context base 3
  (otherwise 2). It then decodes the first insn into a 0x168-byte insn_t (initialized by
  FUN_130001c20: 0x2d qwords, -1 at +0/+8/+0x10, zero elsewhere). If the mnemonic is 0x33 it
  decodes a second insn at ea+len, then keeps decoding while the mnemonic is 0x31, adding 2 to
  the frame size per step; finally it formats "Auto Size (%d) - Context Size (%d)" (auto size =
  the accumulated 2-byte steps, context size = the base plus 2), stores it with
  `set_func_cmt(func, text, 0)` and calls `add_frame(func, autoSize, 0, 0)`.
- Offsets: func_t [0] start EA, [1] end EA, [2] flags dword (bit 1 set). insn_t: 0x168 bytes,
  mnemonic at +0x18, length u16 at +0x1a. The 0x33/0x31 mnemonics are the prologue/context prefix
  pair. Non-matching prologues return `(len >> 8) << 8` (the length high byte).
- Trap paths: none - no `interr` in this callee nor in FUN_130002430/FUN_130001c20; a failed
  prologue scan simply skips the frame/comment work.
- Evidence: `decomp\m7700\dll_0x130001d40_130001d40.c`, `dll_0x130002430_130002430.c`,
  `dll_0x130001c20_130001c20.c`, `dll_0x130003930_130003930.c`.

## m7900 - notifier FUN_13000d080, chosen FUN_13000a440 @ 0x13000a440

- Call site: notifier case 0xb, `FUN_13000a440(param_1, (longlong *)*param_3)`; the notifier
  returns 1 when the callee returns non-zero, else -1.
- Behavior: the emu (post-decode) handler. It first splits sreg 0xf from the byte at insn+0x12,
  looks up the 0x10-byte opcode descriptor (ph+0x10: valid range +0x68/+0x6c, table +0x70) and
  sets proc+0xf8 = `~(mask & 1) & 1` from the descriptor's +8 dword. It then reads the forced
  flags of five operands and applies FUN_13000a8c0 to each operand whose mask bit is set -
  bits 0x100/0x200/0x400/0x800/0x1000 with flag 1, bits 4/8/0x10/0x20/0x40 with flag 0. Mask bit
  0x4000 reports `remember_problem(6, ea, 0)`. If proc+0xf8 is set it adds a code ref
  `add_cref(ea, ea+len, 0x15)`. Finally a mnemonic switch updates sreg ranges for the next
  address: 0x38 -> 0x15=0; 0x39 -> 0x15=0 / 0x16=0 by flag bits 0x20/0x10; 0x64 -> sregs
  0x11/0x12/0x13 from operand values and 0x14 from an operand; 0x65 -> sreg 0xe; 0x8e -> 0x15=-1;
  0xa6 -> 0x15=1; 0xa7 -> 0x15/0x16 = 1 by the same flag bits.
- Offsets: insn+0x10 EA, +0x12 byte, +0x18 mnemonic, +0x1a length, +0x30 flag byte, operand
  records at +0x28 stride 0x28 (operand values compared at +0x58/+0x80/+0xa8/+0xd0); proc+0xf8
  mode byte. The sub-callee FUN_13000a8c0 switches on the operand type byte (op+1): type 2 maps a
  register through sreg 0x10 (bank selector) to a code EA and creates op data + drefs, types 4/8
  resolve immediates/displacements, 5/10 add offset drefs, 7 creates call/jump crefs (type
  0x12/0x13 for 0x5e, 0x11/0x10 for 0x5f/0x60 plus `func_does_return`), 9 builds a far pointer from
  a word and sreg 0xf.
- Trap paths: none in FUN_13000a440 or FUN_13000a8c0 - unknown operand types simply fall through
  to a generic `map_code_ea` + FUN_13000a3d0 path.
- Evidence: `decomp\m7900\dll_0x13000a440_13000a440.c`, `dll_0x13000a8c0_13000a8c0.c`,
  `dll_0x13000d080_13000d080.c`.

## mc6812 - notifier FUN_130006110, chosen FUN_130003bb0 @ 0x130003bb0

- Call site: notifier case 0xb, `FUN_130003bb0(param_1, *param_3)`; the notifier maps non-zero to
  1, else -1.
- Behavior: the emu handler with automatic stack-pointer tracking. It looks up the opcode
  descriptor (ph+0x10 as above) and sets proc+0x158 = `~(mask & 1) & 1`. If
  `getinf_flag(10, 0x1000)` and `get_auto_state() == 0x28` and the EA belongs to a function, it
  switches on the mnemonic and calls `add_auto_stkpnt(func, ea+len, delta)`:
  0x44/0x93/0x94/0x95 -> -1; 0x5c/0x99/0x9a/0x9b -> +1; 0x96/0x97/0x98/0x109 -> -2;
  0x9c/0x9d/0x9e/0x10a -> +2; 0x79 and the default class (operand type 4, operand class 5,
  flags&3) take the delta from the operand value at insn+0x38 (negated when flags&0x10 is set).
  It then applies FUN_130003550 to the operands selected by mask bits 0x100/0x200/0x400 (flag 1)
  and 4/8/0x10 (flag 0), clears proc+0x158 when the EA is in a code segment (`segtype == 1`) and
  adds `add_cref(ea, ea+len, 0x15)` when the flag is still set.
- Offsets: insn+0x10 EA, +0x18 mnemonic, +0x1a length, +0x29 operand type, +0x2e operand class,
  +0x30 flag byte, +0x38 operand value, operand records +0x28 stride 0x28; proc+0x158; ph+0x10.
- Trap paths: the chosen callee has none, but its operand applier FUN_130003550 does:
  `interr(0x277b)` when a type-5 operand is reached with no xref permission, and
  `interr(0x2884)` for an unknown operand type - both non-returning, with a `swi(3)` executed
  instead when `under_debugger` is set.
- Evidence: `decomp\mc6812\dll_0x130003bb0_130003bb0.c`, `dll_0x130003550_130003550.c`,
  `dll_0x130006110_130006110.c`.

## mc6816 - notifier FUN_130003dd0, chosen FUN_130002930 @ 0x130002930

- Call site: notifier case 0x10, `FUN_130002930(param_1, *param_3)`; the notifier returns 1.
- Behavior: sreg "assume" annotator. Only when `getinf(0x2c)` bit 9 is set and the EA's segment
  exists, it walks the register bank from ph+0x10's +0x44 (low) to +0x48 (high), skipping the
  registers at +0x50 and +0x54. For each register it reads the sreg range at the EA; when the
  range starts at the EA (or EA is the segment start), it compares the current `get_sreg` value
  with the value at the start of the previous range (read at ea-1). When the value changed (or
  the range begins at the segment start) it formats the value masked by
  `*(proc+0x20)+0x10` with btoa64 and emits the comment
  `"assume %s = %s"` via FUN_1300027f0, with the register name from the ph+0x38 name array
  (8-byte stride).
- Offsets: ph+0x10: +0x38 register-name array, +0x44 first reg, +0x48 last reg, +0x50 and +0x54
  skipped regs; proc+0x20: +0x10 value mask; insn+0x10 EA.
- Trap paths: none - no `interr`, no error branch; registers without a range are silently
  skipped.
- Evidence: `decomp\mc6816\dll_0x130002930_130002930.c`, `dll_0x130003dd0_130003dd0.c`.

## pic - notifier FUN_130005c60, chosen FUN_130002870 @ 0x130002870

- Call site: notifier case 0xb, `FUN_130002870(param_1, *param_3)`; the notifier maps non-zero to
  1, else -1.
- Behavior: the PIC emu handler (about 480 decompiled lines). It looks up the opcode descriptor
  and sets proc+0x101 = `~(mask & 1) & 1`, then applies FUN_1300031c0 to the three operands in two
  passes - mask bits 0x100/0x200/0x400 with pass 1, bits 4/8/0x10 with pass 0 - on operand
  records of 0x28 bytes. It then handles the family-specific register bank (family byte
  proc+0xf6: 0 -> mask 0x1f, 1 -> mask 0x7f, 2 -> full value, with special constants 0xfe0/0xffa/
  0xff9): mnemonic 0x80/0x81 split sreg 0xb/8 at the item end; for a list of mnemonics
  (0xc/0x17/0x18/0x1c/0x22/0x23/0x50/...) it copies the whole 0x168-byte insn_t to the stack,
  decodes the *previous* instruction with `decode_prev_insn`, and evaluates add/sub/and/or/xor on
  the register value; 0x11/0x5b swap nibbles; 0x13/0x14/0x5e/0x5f set/clear bit `1 << (bit-base)`
  (base 5 when the register is 8 (W) in families 0/1, else 0); 0x1d takes the operand value. Results
  go to FUN_130003780(proc, insn, reg, value), which splits sreg 8 (W) or 0xb (bank) at the target
  EA (or adds a code cref via FUN_130003900).
- Offsets: insn+0x10 EA, +0x18 mnemonic, +0x1a length, +0x29 operand type, +0x30/+0x38 operand
  values, +0x50/+0x51/+0x56 op fields, +0x58 operand field; proc+0xf6 family selector, +0xe8
  offset base, +0x101 flag; sregs 8 (W), 0xb (bank), 0xf. After the loop it also calls
  `op_offset` for mnemonic 0x25 and 0xc-with-register-4 when no offset flag is set, matches
  port symbol names by resolving the operand (FUN_130003910), `get_ea_name` and
  `_strnicmp(name, "tris"/"port", 4)`, then `set_op_type(prev_op, 0x66666606600000, 0)`; mnemonic
  0x75 splits sreg 8 at the item end; finally FUN_130003970 recomputes proc+0x101, a code segment
  clears it, and a set flag adds `add_cref(ea, ea+len, 0x15)`.
- Trap paths: none in FUN_130002870 itself; its operand applier FUN_1300031c0 traps:
  `interr(0x2846)` for an unknown operand type (with the `swi(3)` under_debugger fallback), and on
  the emu pass a `FUN_130002430("interr: emu", ...)` report followed by `swi(3)`.
- Evidence: `decomp\pic\dll_0x130002870_130002870.c`, `dll_0x1300031c0_1300031c0.c`,
  `dll_0x130003780_130003780.c`, `dll_0x130005c60_130005c60.c`.

## Cross-checks and summary

- All six chosen callees are direct targets of their module's slot-[0] notifier and none of the
  six addresses appears in any earlier report or evidence file (grep over `ida-re\**\*.md`).
- Trap inventory: `interr(0x2728)` in m740 FUN_130001c90 (plus 0x2727 in its type-4 callee);
  `interr(0x277b)`/`interr(0x2884)` in mc6812 FUN_130003550; `interr(0x2846)` in pic
  FUN_1300031c0; m7700, m7900 and mc6816 have no `interr` in their chosen callees. Every
  `interr` follows the same non-returning `under_debugger ? swi(3) : interr(n)` pattern.
- The opcode-descriptor lookup (ph+0x10: +0x68/+0x6c range, +0x70 table, 0x10-byte entries,
  +8 dword operand mask) recurs in m740, m7900 and mc6812 - it is the common per-module
  instruction-class source, and the mask bit 0 is what sets each module's "create code ref" flag
  (proc+0xf8/0x101/0x158).
- The m740 case-0x13 dispatcher has a sibling in m7700 with the same switch shape on the record
  type byte and the same 0x270/0x38 descriptor array, but trap code `interr(0x272e)`; not
  documented here.
