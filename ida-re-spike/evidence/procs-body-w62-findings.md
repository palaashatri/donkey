# procs-body-w62 findings - six processor modules one level deeper

Worker: procs-body-w62 (swarm worker). Scope: c166 (deeper), st10 (subtarget check),
tms32055 (deeper), tms32054 (deeper), tms320c6 (subtarget check), msp430 (Python processor).
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w62\ghidra-procs`
(one project, four DLLs imported with `-noanalysis` and analysed once each); decompiled output under
`...\procs-body-w62\decomp\<module>\`, run logs under `...\procs-body-w62\logs\`.
All DLL addresses are image-base-relative (PE base 0x130000000). Every chosen address was grepped
over the report and all `ida-re\evidence\*.md` before use; collisions are called out in each section.

## c166 - chosen callee FUN_130003280 @ 0x130003280 (notify case 0x10)

- Context (already in F458/F543/F583): LPH 0x13000e000, LPH[6] = 0x130004680, notifier FUN_130005960,
  vtable 0x13000b6d8. My DumpQwords re-read: LPH[0] 0x0000001d00000384 (flags 0x1d), LPH[1]
  0x000000830001400f, LPH[2] 8/8, LPH[3] "Siemens C166", LPH[4] "Siemens C166 family", LPH[6]
  FUN_130004680 - agrees with F363.
- Collision check: `0x130003280` is mentioned once in procs-body-w27-findings.md (line 125) as a
  candidate that was *not* documented ("documented nowhere yet"). It is not in the report and no
  evidence file documents it; this entry closes that dangling mention.
- Behavior: reached from the notifier as `FUN_130003280(param_1, *param_3)` (case 0x10). It is the
  C166 DPP/banked-address annotation printer. Only when `getinf(0x2c)` bit 9 is set and the EA
  (`param_2[2]`) lies in a segment: it walks every segment register from `ph.reg_first_sreg`
  (ph+0x44) to `ph.reg_last_sreg` (ph+0x48), skipping `ph.reg_code_sreg` (ph+0x50). For each sreg
  with a range at this EA it calls `get_sreg_range` and then `get_prev_sreg_range`; when the range
  starts at this EA or the value differs from the previous one it formats the value with
  `btoa64(buf,0x88,value,0)`, looks up the register name in the ph+0x38 name table (8-byte entries)
  and emits a line through the outctx vtable slot +0x90 (`FUN_130003a00` is just that virtual
  call). The 16 KB page math `value * 0x4000 + *(module+0xe8)` is the linear address (C166 DPP
  pages are 16 KB).
- Offsets: module object at param_1, ph at +0x10; ph+0x38 name table, +0x44 first sreg,
  +0x48 last sreg, +0x50 code sreg (skipped); outctx at param_2 with the instruction EA at
  param_2[2] (+0x10) and the output vtable at *param_2.
- Trap paths: none - no `interr`, no `swi`, no netnode use; the only failure mode is the
  `__security_check_cookie` check epilogue. It fails silently by printing nothing.
- Evidence: `decomp\c166\dll_0x130003280_130003280_c166.dll.c`,
  `dll_0x130003a00_130003a00_c166.dll.c`, `dll_0x130005960_130005960_c166.dll.c`,
  `logs\c166-pass1.log`.

## st10 - subtarget check: NOT a DLL module

- No `st10*.dll` exists anywhere in IDA Professional 9.3 (recursive search: zero hits under
  `procs\`, `plugins\`, `loaders\`, root). The only st10 artifact is `cfg\st10.cfg`.
- What ships instead: `C:\Program Files\IDA Professional 9.3\cfg\st10.cfg`, 800,753 bytes - a
  device/ioport database consumed by **c166.dll**. Its header documents the format (`.devicename`,
  `portname address`, `portname.bitname bitnumber`, `area CLASS NAME START:END`, `entry NAME ADDR
  COMMENT`). `.default ST10C167`, then nine device sections: ST10C167, ST10F168, ST10F269,
  ST10F276, ST10F280, ST10R167, ST10R172L, ST10R272L, ST10X167, with 57 `area` lines (memory
  configuration) and 410 `entry` lines (interrupt vectors). c166.dll's options-dialog HELP text
  explicitly names "c166.cfg (or st10.cfg)" (F458). Also shipped: c166.cfg (1,922,602 bytes),
  c166v1.cfg (198,691), c166v2.cfg (749,933), and a `sig\c166` FLIRT signature directory.
- Conclusion: st10 is a cfg-level subtarget of c166.dll, not a separate processor module. This
  confirms F648 with the file-level detail.

## tms32055 - init chain LPH[6] = 0x1300075b0 (FUN_1300075b0) + chosen callee FUN_130005220

- LPH 0x13002b000 (DumpQwords): [0] 0x0000002300000384 (flags 0x23), [1] 0x0000000200404001,
  [2] 8/8, [3] "TMS32055", [4] "TMS320C55x Series:Texas Instruments", [5] PTR_DAT_130028538,
  [6] FUN_1300075b0, [7] PTR_DAT_130027aa0 - LPH[0]/[1] agree with F367.
- Init FUN_1300075b0: gate `if (param_2 != 0x59) return 0;`. Object size **0x108**
  (`MOV ECX,0x108` at 0x1300075bf, decompiler drops the argument). Fields: +0x10 ph, +0x18 ash,
  +0x20 eah, +0x68 = -1, +0x78 = -1, +0x80 = sub-table 0x130028708, +0xd8 = &+0x78,
  +0xe0 = self, dword +0x100 = 3, byte +0x104 = 0xff. Vtable **0x130028758**: [0] FUN_1300080f0
  (notifier), [1] FUN_1300078d0, [2] 0, [3..] "HELP\nTMS320C55x specific..." text. Module data:
  `set_module_data(&DAT_13002b140, obj)` (LPH+0x140).
- Notifier FUN_1300080f0: case 0 `netnode_check(obj+0x78, "$ tms320c54", 0, 1)` (the C55 module
  opens the same netnode name as tms32054.dll - both DLLs contain the literal "$ tms320c54") +
  `setinf_flag(3,0x20,1)`; case 1 FUN_130007d40 cleanup + `clr_module_data`; case 2 device index
  -> DAT_130028548 byte stored at +0x102, trap `FUN_130003de0("interr: setprc", ...)` when
  nonzero; case 4 `read_ioports(...,"tms320c55.cfg")`, persist device string at netnode supstr
  0x53, FUN_130008ce0, reset sregs 0x86..0x8c and print the "AUTOHIDE REGISTRY" defaults text;
  case 5/0x56 name apply FUN_130007ee0; case 8 options dialog TMS320C55_IO / TMS320C55_MMR into
  the u16 at +0x100, persisted at netnode tag 0x41; cases 0xb/0xc/0xd/0xe/0xf/0x10/0x11/0x12/0x13/
  0x2b/0x2f/0x3b/0x3d/0x5e the usual operand/ana/out helpers (0x3d returns 2); case 99
  FUN_130006120 (out_insn-style btoa64 formatter). Case 0x60 converts netnode tags 0x53 and 0x241.
- Chosen callee **FUN_130005220 @ 0x130005220** (case 0x3b): stack-frame analyzer. Requires a
  non-null frame object whose [3] is -1, initialises a local insn_t (FUN_130003520), then walks
  instructions from [0] to [1] summing stack pushes for opcodes 0xed (+2, or +4 when byte +0x4a
  bit 3 is set), 0xee (+4) and 0xd3 (+2), stopping at any other opcode. A second scan looks for the
  prologue pattern opcode 0x59 with byte +0x51 == 1, short +0x56 == 0x43 and byte +0x29 == 5 -
  the same pattern the operand applier (FUN_1300053d0, case 0x59) uses to adjust SP - and takes
  the destination immediate at +0x30 doubled as the frame size. Ends in
  `add_frame(frame, size, pushes, 0)`; its return value is masked and ignored by the notifier.
- Trap paths: this callee has none. In the module, the traps are case 2's `interr: setprc`
  (through FUN_130003de0) plus the shared `_guard_check_icall` slots.
- Collision check: 0x130005220 and 0x1300075b0 have zero hits in report/evidence (the string
  "FUN_1300075b0" appears in unrelated z80 evidence - different DLL). FUN_1300053d0 was avoided
  because 0x1300053d0 appears as a pdp11 *data-table* address in procs-body-w52.
- Evidence: `decomp\tms32055\dll_0x1300075b0_1300075b0_tms32055.dll.c`,
  `dll_0x1300080f0_1300080f0_tms32055.dll.c`, `dll_0x130005220_130005220_tms32055.dll.c`,
  `logs\tms32055-pass1..4.log`.

## tms32054 - chosen callee FUN_130003530 @ 0x130003530 (from notify case 4)

- Context (F361/F453/F546): LPH 0x13000e000, LPH[6] = FUN_130005390, notifier FUN_130005e00,
  earlier callees FUN_130006da0 and FUN_130005bc0 (device option handler, interr(0x2860)).
- Chosen callee: called in the case-4 ioport loop as
  `FUN_130003530(module, &ioport_ctx, *(ioports+0xa0 + i*0x58), 0)`. It resolves an ioport
  offset to a linear address: when the flag argument is nonzero it reads sreg 0x2f (the C54 DP
  register) with `get_sreg(seg_ea, 0x2f)`, bails on -1, and forms
  `((DP & 0x1ff) << 7) | (offset & 0x7f)`; then `use_mapping(*(module+0xe0) + addr)`.
- Offsets: module+0xe0 = data-segment linear address (seeded from netnode altval tag 0x41 in
  case 0, updated by supval 0 at case 0xba and by the options dialog). sreg 0x2f = DP; the
  combination is a 9-bit page << 7 plus a 7-bit offset.
- Trap paths: none in this callee. The module's traps are the case-2 `interr: setprc` path
  (FUN_130002e20, shared with `interr: ana: ana()` in the case-10 decoder FUN_130001010).
- Collision check: 0x130003530 has zero hits in the report and evidence.
- Evidence: `decomp\tms32054\dll_0x130003530_130003530_tms32054.dll.c`,
  `dll_0x130005e00_130005e00_tms32054.dll.c`, `logs\tms32054-pass1..2.log`.

## tms320c6 - subtarget check

- Ships as one module: `procs\tms320c6.dll` (66,560 bytes). The only other C6 artifacts are
  `sig\tms320c6\tms320c6.sig` (7,142 bytes) and `sig\tms320c6\coff.sig` (128). There is **no**
  `tms320c6.cfg` (cfg\ has only tms32028/tms320c3/tms320c54/tms320c55 for the TMS family) and no
  C62x/C64x/C67x DLL anywhere in the install.
- LPH 0x130010860 (DumpQwords): [0] 0x0000000e00000384 (flags 0xe), [1] 0x0000000201800006,
  [2] 8/8, [3] "TMS320C6", [4] "TMS320C6 series:Texas Instruments TMS320C6xxx", [5]
  PTR_DAT_13000d6f0, [6] FUN_130006d80, [7] PTR_DAT_13000d790 - agrees with F360/F435.
- ASCII string scan of the DLL: "TMS320C6x COFF Assembler", "TMS320C6",
  "TMS320C6 series:Texas Instruments TMS320C6xxx", "TMS6 specific options", "TMS6_SCALE_OFFSETS",
  "$ tms", "$ tms node", "tms6", "tms320c6.pdb". No C62x/C64x/C67x/device names.
- Conclusion: no subtarget split at the shipped-module level - one module self-describes as the
  whole C6xxx family (single short/long name pair in the LPH). Anything subtarget-specific (e.g.
  the TMS6_SCALE_OFFSETS table) is internal to this one DLL, not a separate artifact.

## msp430 - procs\msp430.py (Python processor, no DLL)

- What ships: `C:\Program Files\IDA Professional 9.3\procs\msp430.py`, 60,476 bytes, 1420 lines
  (Copyright 2010-2026 Hex-Rays). No msp430 DLL, no cfg, no sig - it is the only msp430 artifact.
  This is the Hex-Rays demonstration processor module; it targets Python 3 (with a `range = xrange`
  shim for Python 2) and imports ida_bytes/ua/idp/auto/nalt/funcs/lines/problems/offset/segment/
  name/netnode/xref/idaapi, ida_frame and idc.
- Module-level helpers and constants: BITS, BIT, SIGNEXT (bit-field extraction), is_imm_op,
  same_op, is_autoinc, is_fixed_spd; FL_INDIRECT/FL_AUTOINC (o_phrase), FL_ABSOLUTE/FL_SYMBOLIC
  (o_mem); AUX_SIZEMASK/AUX_NOSUF/AUX_WORD/AUX_BYTE/AUX_A/AUX_AX/AUX_REPIMM/AUX_REPREG/AUX_ZC;
  AM_REGISTER/INDEXED/INDIRECT/AUTOINC plus extra AM_IMM20/AM_ABS20/AM_SYM20 (100/101/102);
  DLEN_WORD/BYTE/AWORD/LONG.
- Class structure: one class `msp430_processor_t(processor_t)` with 26 methods, plus
  `PROCESSOR_ENTRY()` returning a new instance. Class attributes: id = PLFM_MSP430;
  flag = PR_SEGS|PRN_HEX|PR_RNAMESOK|PR_WORD_INS|PR_USE32|PR_DEFSEG32; cnbits = dnbits = 8;
  psnames ['msp430']; plnames ['Texas Instruments:Texas Instruments MSP430']; segreg_size 0;
  codestart '\x0B\x12' (push R11); a 101-entry `instruc` table (1 placeholder + 100 mnemonics:
  MSP430 base, MSP430X, jumps and emulated forms) and an assembler spec ("Generic MSP430
  assembler", .msp430 header, real_width (0,7,15,19)).
- processor_t subclass methods: mandatory callbacks ev_ana_insn (0x1319), ev_emu_insn (0x626),
  ev_out_operand (0x663), ev_out_mnem (0x713), ev_out_insn (0x731), plus init_instructions
  (0x1350), init_registers (0x1368) and __init__ (0x1411); optional callbacks
  ev_get_frame_retsize (0x416, return-address size 2 via ida_pro.int_pointer.frompointer),
  ev_get_autocmt (0x420) and ev_is_sane_insn (0x425). Private helpers: is_movpc, changes_pc,
  handle_operand (xrefs/stkvar creation), add_stkpnt, trace_sp (SP delta tracking),
  check_switch (jump-table pattern matcher), fill_op (operand filler for the 6 addressing modes),
  handle_reg_extw (.rpt/.zc prefixes, rrcx->rrux), decode_format_I/II, decode_jump,
  decode_430x_mova/calla/pushm, match_op, simplify (maps raw mnemonics to emulated ones).
- Trap / failure paths (no interr, no swi - this module never calls the assertion machinery):
  1. ev_is_sane_insn returns -1 for words 0x0000/0xffff (kernel stops the instruction).
  2. ev_ana_insn returns 0 for an odd EA (word-aligned ISA), for an extension word before
     jump/mova/pushm forms, and when the decoded itype is `null`.
  3. decode_format_I sets insn.size = 0 when the opcode field is < 4.
  4. decode_format_II turns a RETI with nonzero operand fields, or SWPB/SXT/CALL/RETI with a
     nonzero B/W bit, into `null` (bad instruction).
  5. fill_op calls `warning("bad A(%d) in fill_op")` for an impossible addressing mode.
  6. ev_out_operand prints an unresolved name as a COLOR_ERROR hex address and calls
     remember_problem(PR_NONAME, ea).
  7. ev_emu_insn calls remember_problem(PR_JUMP, ea) for CF_JUMP instructions and
     idc.recalc_spd for non-flow instructions.
  8. Latent bug: match_op line 1152 `return false` - lowercase `false` is undefined in Python,
     so it would raise NameError if reached; the method has no callers in the file (dead code).
- Evidence: `C:\Program Files\IDA Professional 9.3\procs\msp430.py` (lines cited above).
