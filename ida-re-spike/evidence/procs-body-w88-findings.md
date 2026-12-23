# procs-body-w88 findings - one deeper callee in pdp11, m65, i51, spc700, nec850, h8

Worker: procs-body-w88. Scope: deeper callees in **pdp11, m65, i51, spc700, nec850, h8**
(`C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w88\ghidra-<module>` (one per module), decompiled output under
`...\procs-body-w88\decomp\` and `...\runs\`. All addresses are image-base-relative (PE base 0x130000000).

Method: each DLL imported and analyzed in its own project, the full function list of each module
exported, the call graph walked breadth-first from the module notifier (and from documented bodies),
and every candidate address intersected with the set of all `1300xxxxx` addresses that already occur
anywhere in `ida-re/report/ida-pro-reverse-engineering.md` or under `ida-re/evidence/` (4,085 distinct
addresses at the time of the run, `zerg-work\procs-body-w88\addr-corpus.txt`). Each of the six chosen
addresses has zero prior occurrences. The parent chain is stated per section; where no direct child of a
documented body survived the collision filter, the chosen function is a deeper callee inside the
notifier's call tree and that is said explicitly.

## pdp11 - FUN_130002800 @ 0x130002800 (vararg bridge to the outctx formatted-output slot)

- Parent: called by the RAD50 data-directive printer **FUN_130002830** (F539) at its line 58 and by the
  .PSECT/.ASECT printer **FUN_130002db0** (F555) at lines 37 and 42.
- Behavior: three statements. It homes the third and fourth arguments into stack slots
  (`local_res18 = param_3; local_res20 = param_4;`) and tail-calls
  `(**(code **)(*param_1 + 8))(param_1, param_2, &local_res18)`. So it is the Win64 vararg packer for the
  outctx method in **vtable slot +8**: `param_1` is the outctx, `param_2` the packed format string, and
  the two variadic arguments are passed as a pointer to their stack copy (the standard Win64 rule that
  varargs must be duplicated on the stack).
- Offsets: outctx vtable at `param_1+0`, formatted-output method at slot **+8**; the two vararg homes
  are the 8-byte stack slots `local_res18`/`local_res20`.
- Formats seen (packed IDA strings at the call sites, quoted as exact bytes): `0x130005e00` =
  `\x01\x04 %s Overlay Segment %s, Region %s\x02\x04` (.PSECT printer, three `%s` placeholders);
  `0x130005e68` = `\x01 .byte \x02\x20\x1f\x01%s4 \x02\x1f\x01\x04%s %c\x02\x04` (data-byte printer:
  the ".byte " text plus two `%s` and one `%c`, with 0x01/0x02 packed-escape runs; the 4th argument at
  the FUN_130002830 call site is the name pointer `*(*(param_1+0x18)+0x30)`).
- Trap paths: none (no interr/swi, no calls other than the vtable slot).

## m65 - FUN_130001cb0 @ 0x130001cb0 (operand-type to reftype mapper)

- Parent: called from the m65 operand applier **FUN_1300015a0** (line 64), in the immediate/5 branch
  after `op_adds_xrefs(flags, opcode)` says the operand adds xrefs; the result becomes the `reftype`
  argument of `insn_add_off_drefs(insn, desc, off, reftype)`.
- Behavior: reads the operand-descriptor type byte `desc[1]` and returns a reftype:
  type **2 -> 0x2a9**, type **4 -> 0xa1**, type **7 -> 0x2a9**, anything else -> **0**. (At this call
  site the descriptor is type 4 or 5, so the live values are 0xa1 for an immediate and 0 for type 5;
  the 2/7 entries keep the helper table-complete for other descriptors.)
- Offsets: descriptor field **+1** = operand type. No module-state access, no netnode.
- Trap paths: none.

## i51 - FUN_130004c10 @ 0x130004c10 (processor option dialog builder, interr 0x208)

- Parent: called directly by the i51 notifier **FUN_130005150** (F445 vtable[0]); strict "callee of the
  notifier" pick.
- Behavior: builds the 8051 module's options dialog text and runs it:
  1. `qsnprintf(local_438, 0x400, ...)` writes the module's base option text into a **0x400-byte** buffer.
  2. For each bit of `param_2` it appends one checkbox line, keeping a checked-mask in
     `local_448[0]` (bit 1 -> `"\n<#Rename port and I/O registers#I/O ports:C>"`,
     bit 2 -> `"\n<#Adjust the segments#Memory layout:C>"`,
     bit 4 -> `"\n<#Create interrupt vectors and/or entry points#Interrupts:C>"`), then closes the
     dialog with `">\n\n"`. The `<#caption#item:C>` syntax is IDA's dialog-item markup with hotkey C.
  3. Calls **FUN_130004af0(text, choice_array, checked_mask, choice_count)** to display it; on
     acceptance it folds the dialog result back into `*param_3` (bits 1/2/4 preserved or cleared
     according to the checked state) and returns 1, otherwise returns 0.
- Offsets: text buffer `local_438` 0x400 bytes, dialog result `local_38[0]`, checked mask
  `local_448[0]`, stack cookie `DAT_13000c0c0` at `local_38[0]`'s slot; the write pointer is compared
  against `local_38` (buffer end) before every append.
- Trap paths: if an append would pass the buffer end ->
  `if (not under_debugger) interr(0x208);` then unconditional `swi(3)` (the non-returning overflow
  guard). `0x208` is already in the procs trap survey (F534/F539).

## spc700 - FUN_1300028f0 @ 0x1300028f0 (state sub-object destructor)

- Parent: called by **FUN_130002ad0** (F454 vtable[1]) as `FUN_1300028f0(param_1 + 0x10)`, i.e. it
  destroys the sub-object embedded at +0x10 of the spc700 module state.
- Behavior: writes the vtable `PTR_FUN_130008218` at +0, then tears down three owned buffers:
  `[7]` (qfree, clears `[8]` and `[9]`), `[4]` (first `FUN_130003860(param_1+4, 0)`, then qfree,
  clears `[6]`), and `[1]` (qfree, clears `[2]` and `[3]`). Each block is guarded by a non-null
  pointer test, so it is a classic re-entrant destructor.
- Offsets: vtable +0; buffer groups at **+8/+0x10/+0x18**, **+0x20/+0x28/+0x30**,
  **+0x38/+0x40/+0x48** (pointer / size / capacity triplets).
- Trap paths: none (only qfree/FUN_130003860).

## nec850 - FUN_130007cb0 @ 0x130007cb0 (V850 stack-delta analyzer, interr 0x291a)

- Parent chain: notifier **FUN_130009dc0** (F515) -> FUN_130006e80 -> this function (BFS level 2).
  No direct child of a documented nec850 body survived the collision filter; this is a deeper callee
  inside the notifier tree, one of the stack-tracker helpers that feed `add_auto_stkpnt`.
- Behavior: switches on the instruction type `insn[3]` (= +0x18, short) and computes the stack delta
  written by `add_auto_stkpnt(ea, delta)` where `ea = *(ushort *)(insn+0x1a) + insn[2]` (instruction
  word + EA field at +0x10):
  - cases 0x25/0x46/0x47: only when `op1 type +0x29 == 5`, `op2 type +0x51 == 1`, `op2 reg +0x56 == 3`
    and op3 is absent (`+0x79 == 0`) or `+0x79 == 1` with `+0x7e == 3`; delta = `insn[6]` (+0x30).
  - cases 0x2b/0x2d/0x4d/0x4e/0x4f/0x54/0x55: resolve the two stack operands through
    **FUN_130014870** (returns 5 or 6) or directly from `insn[0xb]` (+0x58) and `insn[6] << 2`, then
    `delta = +/- (res20 + bitcount(res18) * 4)` - the register-list pop/push size, sign chosen by the
    push/pop direction flag.
  - cases 0xd6/0xd7: `delta = +/- (((*(ushort*)(insn+0x42) - *(ushort*)(insn+0x40)) * 4) + 4)`.
- Offsets: insn itype +0x18, +0x1a, +0x29/+0x2a/+0x2e, +0x40/+0x42, +0x51/+0x56, +0x58, +0x79/+0x7e;
  module max-EA mask read via `param_1+0x20 -> +0x10`.
- Trap paths: for opcodes 0x4d/0x4e (operand `+0x51 != 9`) and 0x54/0x55 (`+0x29 != 9`):
  `if (not under_debugger) interr(0x291a);` then `swi(3)`. **0x291a is a new trap code** for the survey.

## h8 - FUN_130005030 @ 0x130005030 (H8 family sub-decoder)

- Parent chain: notifier **FUN_13000dd40** (F435/F508) -> main decoder FUN_130001010 -> this function
  (BFS level 2). Deeper callee inside the notifier tree; no direct child of a documented h8 body
  survived the collision filter.
- Behavior: decodes one H8 instruction group and fills `insn_t`:
  - first opcode byte -> `proc+0xe3`, sets `insn+0x29 = 3` (operand type), `insn+0x2d` = operand
    count-1 (`insn+0x1c`), `insn+0x2e` = `(opcode >> 4) & 7` plus **0x20** when the device word
    `proc+0xe0 & 0xf000` is set (register bank), and clears `insn+0x48`.
  - reads two more opcode bytes; the low nibble of the first selects the sub-form. For sub-form 0 it
    first tries the shared helper **FUN_130006980**, then the 0x60/0x61/0x62 special maps (itype
    written to `insn+0x18`: 0x60 group -> 0x20/0x5f/0x60, 0x61 -> 0x1e, 0x62 -> 0x17/0x61/0x62), and
    for those it copies five qwords `+0x28..+0x48` to `+0x50..+0x70` (the second operand slot) and
    derives the register number from `DAT_130012ba0[operand_count] + opcode_bits`.
  - the general path chains **FUN_1300061d0**, **FUN_130005ee0**, **FUN_130005c20**,
    **FUN_130005b00**, **FUN_1300060d0**, **FUN_130005a90**, **FUN_130006050** and
    **FUN_130008980**, returning `*(ushort *)(insn+0x1a)` on success and 0 when no sub-decoder
    claims the opcode.
- Offsets: proc +0xe0 (device word), +0xe3 (opcode cache); insn +0x18 (itype), +0x1a (word/length),
  +0x1c (operand counter, drives +0x2d and the register-base index), +0x29/+0x2d/+0x2e (op1), +0x48,
  +0x50..+0x70 (op2 slot), register-base table `DAT_130012ba0`.
- Trap paths: none (no interr/swi in this function or its helpers reached here).

## Cross-module notes

- The six picks add one new trap code to the procs survey: **0x291a** (nec850). The i51 pick reuses
  the known **0x208** overflow guard.
- Address-level collision filtering is per-address across the whole corpus, not per module: several
  good candidates were dropped because the same numeric address was already documented in another
  DLL (for example pdp11's notify-0x13 thunk target FUN_130002410 is st7's documented function and
  i51's main decoder address 0x130001010 is hppa's documented decoder).
