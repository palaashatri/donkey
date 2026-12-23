# procs-body-w90 findings - one deeper notifier callee for tms32055, tms32054, tms32028, tms320c6, z80, avr

Worker: procs-body-w90 (swarm worker). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w90\ghidra-procs` (ProcsW90; six procs DLLs imported
with `-noanalysis` and analysed once each). Decompiled output under `...\procs-body-w90\decomp\<module>\`.
All DLL addresses are image-base-relative (PE base 0x130000000). Every chosen address was grepped
over the report and all `ida-re\evidence\*.md` before use - each of the six has **zero hits**.
The direct callee level was not exhausted in any of these six modules, so no .text prologue scan
was needed.

## tms32055 - chosen callee FUN_1300061d0 @ 0x1300061d0 (notify case 0xc)

- Context (F367, F651, F667): tms32055.dll LPH 0x13002b000, LPH[6] FUN_1300075b0, notifier FUN_1300080f0,
  vtable 0x130028758. Already documented callees: FUN_130003690 (F667, decoder), FUN_130005220 (w62),
  FUN_130005e80 (F654).
- Behavior: reached from the notifier as `FUN_1300061d0((longlong *)*param_3)` - the argument is the
  output context (outctx), not the processor object. It drives the outctx vtable in a fixed sequence:
  1. `vtable[0x168/8](outctx, 0x1f, 0, 0)` - the same virtual slot the z80 and avr case-0xc handlers
     call with code 0xb and two strings (see their sections below), here with tag 0x1f and no strings;
  2. `vtable[0x98/8](outctx)` - emit the current line;
  3. three calls to FUN_1300060f0(outctx) - the register-name emitter documented in procs-body-w63
     (it prints through outctx slot +0x90);
  4. `vtable[0x98/8](outctx)` again.
- Offsets: outctx vtable slots +0x168 (tagged out method), +0x98 (line emitter), +0x90 (register-name
  output, in FUN_1300060f0). The tail at 0x130006237 is an indirect jump through a jump table
  (Ghidra: "Could not recover jumptable ... Too many branches"), so the function ends in a
  tail-dispatched out method rather than a return.
- Trap paths: none - no interr, no swi, no netnode, no stack cookie.
- Evidence: `decomp\tms32055\dll_0x1300061d0_1300061d0_tms32055.dll.c`,
  `dll_0x1300080f0_1300080f0_tms32055.dll.c`.

## tms32054 - chosen callee FUN_130005240 @ 0x130005240 (notify case 0xe)

- Context (F361, F453, F546, F654): tms32054.dll LPH 0x13000e000, LPH[6] FUN_130005390, notifier
  FUN_130005e00, vtable data at 0x13000e090. Already documented: FUN_130005bc0 (F546), FUN_130003530 (w62),
  FUN_1300035a0 (F654).
- Behavior: `FUN_130005240(module, outctx, segment)` annotates a segment for output.
  1. `is_spec_segm(*(byte *)(segment + 0xb8))` - returns immediately for special segment types
     (the byte at segment+0xb8 is the segment type, the same field the loader reads).
  2. `get_segm_class(&qstr, segment)`; the class string is compared with "CODE" and then "DATA".
     For either class it calls FUN_130004430(outctx), which is exactly `outctx->vtable[0x90/8]()`
     - the outctx line/printf slot.
  3. If the 8-byte field at segment+0x20 is nonzero it is converted to base-64 text with
     `btoa64(buf, 0x88, value, 0)` and FUN_130004430(outctx) is called again - a second output line
     carrying that numeric segment attribute.
  4. The class qstring is freed with qfree.
- Offsets: segment+0xb8 = segtype byte; segment+0x20 = numeric attribute printed on the second line;
  outctx vtable slot +0x90 (via the one-call wrapper FUN_130004430).
- Trap paths: none - only the `__security_check_cookie` epilogue (cookie DAT_13000e0c0).
- Evidence: `decomp\tms32054\dll_0x130005240_130005240_tms32054.dll.c`,
  `dll_0x130004430_130004430_tms32054.dll.c`, `dll_0x130005e00_130005e00_tms32054.dll.c`.

## tms32028 - chosen callee FUN_130008b00 @ 0x130008b00 (notify case 0x10)

- Context (F361, F453, F546, F651-adjacent): tms32028.dll LPH 0x13001e000, notifier FUN_13000b010
  (opens `$ tms320c28x` at +0x78). Already documented: FUN_1300062e0 (F546/w28), FUN_130005d80 (w60).
- Behavior: `FUN_130008b00(insn)` is an sreg-range-driven annotation printer.
  1. EA = insn[2] (+0x10); segment = getseg(EA).
  2. Gate: `getinf(0x2c)` bit 9 must be set, else return (the same inf bit 9 gate seen in the c166
     DPP annotator).
  3. `get_segm_class`; only "CODE" segments continue.
  4. `get_sreg_range(r, EA, 0x41)` - sreg 0x41 is the C28x data-page register. If the range starts
     exactly at EA it also reads `get_prev_sreg_range` and treats a value change as a reason to print.
  5. Prints via FUN_130008d30(insn) when (EA == segment start || value changed) && FUN_130008310(EA).
- Offsets: insn+0x10 = EA; sreg number 0x41; range record [0]=start, [2]=value; segment base = *segment;
  inf field 0x2c bit 9.
- Trap paths: none - only the cookie epilogue (cookie DAT_13001e0c0).
- Evidence: `decomp\tms32028\dll_0x130008b00_130008b00_tms32028.dll.c`,
  `dll_0x13000b010_13000b010_tms32028.dll.c`.

## tms320c6 - chosen callee FUN_130005d10 @ 0x130005d10 (notify case 0x11)

- Context (F360, F435, F474, F512, F532, F627): tms320c6.dll LPH 0x130010860, LPH[6] FUN_130006d80,
  notifier FUN_1300071e0, main table 0x13000db20. Already documented: FUN_130004bd0 (F532),
  thunk_FUN_1300063a0 at 0x1300068d0 (F512), FUN_130006b60 (F627).
- Behavior: the notifier calls `thunk_FUN_130005d10((longlong *)*param_3)`; the real body at
  0x130005d10 is the TMS320C6 **instruction renderer** on the outctx. Two paths:
  - itype (short at outctx+0xf8) != 0x136: emits a prefix/space sequence chosen by FUN_130005b90()
    and the flags at +0x2d0 & 0xc000, then the mnemonic from string table `PTR_s__13000d0c0`
    indexed by byte +0xfc, the addressing-mode suffix from `DAT_13000d1b0[byte +0x120]` (or
    DAT_13000d244), optional register name from `*(outctx+0x270)+0x38` indexed by signed char +0x129,
    three optional parallel/condition fields gated by byte pairs (+0x131/+0x134, +0x159/+0x15c) and
    +0x10c bit 8, each printed through vtable +0x128(0/1/2), then the indent from getinf(0x28)
    (`max(2, value-8)`) via vtable +0x78(-n). Unless byte +0xfd bit 1 is set it appends a symbol
    name: FUN_130007710 builds it from outctx[0x4d] and the insn EA, FUN_130006fa0 renders it, and
    when the result is short (local_30[0] < 2) it appends ' ' + get_ea_name(...,3,0).
  - itype == 0x136 (a unit/parallel form): prints the unit letter ('n' or 'p' - 0x6e/0x70), '.',
    a condition letter, '.', "DW/NDW" (or the 0x57 form), '.', "sat"/"nosat", '.', then seven bits
    of (flags >> 0x15) as '0'/'1' digits, 'b', and the same indent.
- Offsets: outctx +0xf8 itype, +0xf0 insn EA, +0x2d0 flag dword (mask 0xc000), +0xfc opcode/flags
  dword and byte, +0xfd flag byte (bit 1 = suppress name, bit 2 = register operand, bit 4), +0x10c,
  +0x120, +0x129, +0x131/+0x134, +0x159/+0x15c, +0x270 sub-object with a name table at +0x38;
  vtable slots +0x18, +0x30, +0x58, +0x78, +0x98, +0x120, +0x128, +0x138, +0x150.
- Trap paths: none - no interr/swi/netnode; only the cookie epilogue (cookie DAT_130010940).
- Evidence: `decomp\tms320c6\dll_0x130005d10_130005d10_tms320c6.dll.c`,
  `dll_0x1300071e0_1300071e0_tms320c6.dll.c`.

## z80 - chosen callee FUN_130003e20 @ 0x130003e20 (notify code 0x3e9 = 1001)

- Context (F339, F412, F416, F421, F526, F558, F594): z80.dll LPH 0x130010000, LPH[6] FUN_130005770,
  notifier FUN_130006160. Already documented: FUN_1300019e0 (F526), FUN_130004770 (F558),
  FUN_130004160 (F564), FUN_130004280 (F570), FUN_130004cc0 (F625), FUN_130007080 (F612),
  FUN_1300059a0 (F594).
- Behavior: the notifier's high-code path for 1001 (`param_2 == 0x3e9`) calls
  `FUN_130003e20(module, param_3[1])` and stores the result through `*param_3`. The function:
  1. returns -1 when the EA argument is -1;
  2. initialises a local insn_t with FUN_130003d00 and calls `decode_insn(insn, EA)`; a non-positive
     result returns -1;
  3. accepts only `is_call_insn(insn)` or itype (short at insn+0x18) == 0x5c;
  4. otherwise returns `*(ushort *)(insn + 0x1a) + *(longlong *)(insn + 0x10)` - the operand offset
     plus the instruction EA, i.e. the **call target address**.
- Offsets: insn+0x10 = EA, insn+0x18 = itype (0x5c is accepted as a call even when is_call_insn is
  false), insn+0x1a = operand offset. The companion code 1000 dispatches to FUN_130004770 (F558).
- Trap paths: none - failures are plain -1 returns; only the cookie epilogue (cookie DAT_1300100c0).
- Evidence: `decomp\z80\dll_0x130003e20_130003e20_z80.dll.c`, `dll_0x130006160_130006160_z80.dll.c`.

## avr - chosen callee FUN_130002260 @ 0x130002260 (notify case 0xc)

- Context (F354, F416, F427, F478, F526, F558, F564, F568, F573, F593, F612, F625): avr.dll
  LPH 0x13000b000, LPH[6] FUN_130002d50, notifier FUN_130003920, main table PTR_FUN_1300087c0.
- Behavior: `FUN_130002260(module, outctx)` prints the processor-specific info line. It reads the
  device-name qstring at module+0x88/+0x90 (empty string when the length is 0) and calls
  `outctx->vtable[0x168/8](outctx, 0xb, 0, name)` - code 0xb with an empty first string and the
  device name as second. This is the same outctx slot and the same code 0xb as z80's
  FUN_130004dd0 (where both strings are module fields at +0x88/+0xb8), so case 0xc is a shared
  "emit processor-specific text" convention across these modules; tms32055's FUN_1300061d0 calls
  the same slot with tag 0x1f and no strings.
- Offsets: module+0x88 = device-name pointer, +0x90 = its length; outctx vtable slot +0x168.
- Trap paths: none - no interr/swi/netnode; the tail at 0x130002289 is a jump-table indirect
  jump ("Could not recover jumptable ... Too many branches").
- Evidence: `decomp\avr\dll_0x130002260_130002260_avr.dll.c`,
  `dll_0x130003920_130003920_avr.dll.c`.
