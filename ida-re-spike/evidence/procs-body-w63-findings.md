# procs-body-w63 findings - six processor modules one level deeper

Worker: procs-body-w63 (swarm worker). Scope: tms32055, tms32054, c166, s390, pdp11, ia (deeper).
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w63\proj` (project `procs63`, all six
DLLs imported with `-noanalysis` and analysed once). Decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w63\decomp` and `...\decomp2`; run logs under `...\logs`.

- Shipping check: ALL SIX ship as DLLs - `procs\tms32055.dll` (177,664 B; the C55x module, not
  "tms320c55.dll"), `tms32054.dll` (52,224), `c166.dll` (54,272), `s390.dll` (165,888),
  `pdp11.dll` (31,744), `ia.dll` (132,096). Nothing in this scope is a non-DLL module.
- All DLL addresses are image-base-relative (PE base 0x130000000) and are only comparable within one
  DLL: several unrelated DLLs share the same RVA text (e.g. LPH 0x13000e000 in both tms32054 and c166).
- Every chosen address below was grepped over the report and all `ida-re\evidence\*.md` before use:
  zero collisions for 0x130005e80, 0x1300035a0, 0x130003440, 0x130002650, 0x130003930, 0x130004810
  (helper callees 0x1300060c0/0x1300060f0/0x130003a30/0x130005440/0x130004e20 also clear).

## tms32055.dll - chosen callee FUN_130005e80 @ 0x130005e80 (notify case 0x10)

- Context (F651): LPH 0x13002b000, LPH[6] FUN_1300075b0, 0x108-byte object, vtable 0x130028758,
  notifier FUN_1300080f0. Case 0x10 is `FUN_130005e80(param_1, *param_3)`.
- Behavior: segment-register "assume" annotation printer (the same service as c166's FUN_130003280,
  F651). Runs only when `getinf(0x2c)` bit 9 is set and `getseg(ea)` succeeds. Walks every sreg from
  `ph.reg_first_sreg` to `ph.reg_last_sreg`, skipping the code sreg and the sreg at ph+0x54. For each
  sreg whose range starts at this EA (or EA is the segment start) and whose value differs from the
  range value at EA-1, it formats the value with `btoa64(buf,0x88,value,0)` and prints
  `assume %s = %s` (sreg name from the ph name table, hex value) through outctx vtable +0xa8
  (`FUN_1300060c0` passes mode 4 plus the two varargs). Special case: sregs 0x86/0x87/0x88 with a
  value != -1 print through outctx vtable +0x90 (`FUN_1300060f0`, register-name output) instead.
- Offsets: module+0x10 = ph; ph+0x38 = qword sreg-name table (8-byte entries); ph+0x44 first sreg,
  +0x48 last sreg, +0x50 code sreg, +0x54 skipped sreg; param_2 = outctx with EA at +0x10, vtable
  slots +0x90 and +0xa8.
- Trap paths: none in this body - no interr, no swi; only the __security_check_cookie epilogue. It
  fails silently (prints nothing). The module's known trap (`interr: setprc`) lives in the notifier.

## tms32054.dll - chosen callee FUN_1300035a0 @ 0x1300035a0 (notify case 0x3b)

- Context: notifier FUN_130005e00; LPH 0x13000e000; F651 documented the notifier's ioport path.
  Case 0x3b is `FUN_1300035a0(param_1, *param_3)`.
- Behavior: stack-frame analyzer over a function-bounds object {start, end, flags}. Bails when the
  object is null or flags(+0x18) == -1. It initialises a local insn_t lazily (`FUN_130003360` - the
  same 0x168-byte zero-init used elsewhere in this DLL), decodes instructions from start to end and
  counts ones with itype 0x94, operand-0 byte at insn+0x29 == 2 or 0xc, and module+0xe8 bit 1 set,
  provided operand-0 qword at insn+0x38 minus *(module+0xe0) is in [0, 0x1e] (an ioport-range
  match). A second forward scan stops at itype 0x90 with operand-0 byte == 5 and takes
  -*(int*)(insn+0x30) as a negative adjustment. Ends in `add_frame(bounds, count + adjust, 0, 0)`.
- Offsets: insn itype +0x18, size +0x1a, operand records at +0x28 stride 0x28 (op0 bytes +0x29,
  qwords +0x30/+0x38); module+0xe0 = data-segment linear base, module+0xe8 = option flags; bounds
  object start +0, end +8, flags +0x18.
- Trap paths: none in this body (no interr/swi; only the stack cookie). The module's traps are the
  `interr: setprc` path and `interr: ana: ana()` in the case-10 decoder (F651).
- Cross-module note: this is the same 0x3b service as tms32055's FUN_130005220 (F651), so case 0x3b
  = frame analysis is now confirmed in two TMS320 DLLs.

## c166.dll - chosen callee FUN_130003440 @ 0x130003440 (notify case 0x14)

- Context: notifier FUN_130005960; LPH 0x13000e000; F651 documented case 0x10 (DPP annotator).
  Case 0x14 is `FUN_130003440(param_1, *param_3, (char)param_3[1])`.
- Behavior: bank-mapped address annotator. Gates on a segment existing at the instruction EA,
  the segment's qword start == *(module+0xe8), and bit 0xe of the dword at param_2+0x2d0.
  Computes `ea - get_segm_base(seg)`; acts only when it exceeds 0xefff (i.e. the address is in an
  upper 64 KB bank). Builds the EA name with `get_ea_name(buf, ea, flags|1, 0, 1)`. Two cases:
  (1) offset in [0xffe0, 0x10000) - unless suppress-output, clears bits 0x1800 of the dword at
  param_2+0x90 and prints the name; (2) otherwise - unless suppress-output, temporarily clears bit 2
  of the dword pointed to by module+0x18, prints `btoa64(buf,0x88,offset,0x10)` (hex) plus the name,
  restores the bit, then walks the ioport record from `find_ioport(module+0xa0)`: count at
  record+0x40, 0x30-byte entries at record+0x38, and for entries whose qword +8 is > 1 fills a
  3-qword argument block (entry name, getinf(0x28), entry index) before each print. Finally
  tail-calls vtable slot +0x150 with (param_2, suppress).
- Offsets: module+0xe8 = mapped segment base, module+0x18 = pointer to a flag dword (bit 2 toggled),
  module+0xa0 = ioport sub-object; param_2 EA +0x10, flags dword +0x2d0 (bit 0xe), dword +0x90
  (bits 0x1800), vtable +0x150; ioport record +0x38 array / +0x40 count.
- Trap paths: none - no interr/swi; failures are silent (returns or skips). Only the stack cookie.

## s390.dll - chosen callee FUN_130002650 @ 0x130002650 (notify case 0xb)

- Context: notifier FUN_1300043e0 (F434/F414). Case 0xb is
  `FUN_130002650(param_1, *param_3, param_3, &IMAGE_DOS_HEADER_130000000)` - the operand applier.
- Behavior: reads itype from insn+0x18. If it is outside [ph+0x68, ph+0x6c) it marks the instruction
  valid (module+0x7c = 1); otherwise it indexes a 0x10-byte descriptor record at ph+0x70 and reads
  the u32 flags at record+8: valid = !(flags & 1); flags bits 8/9/10/11/12/13 apply operands 0..5
  (`FUN_130002960(module, insn, &op[i], 0)`), bits 2/3/4 apply operands 0..2 with argument 1, and
  bit 0xe calls `remember_problem(6, ea, 0)`. When valid it adds a flow cref of type 0x15 to
  ea+size. Finally, if inf field 10 has flag 0x1000, auto state is 0x28, the instruction is valid
  and a function exists: for itype 0x12 or 0x1a with operand-0 u16 at +6 == 0xf (r15, the ABI stack
  pointer) it takes the qword at insn+0x58; for itype 0x29d with both operand u16s at +6 equal 0xf
  it takes the qword at insn+0x60; if that value is nonzero it records an automatic stack-pointer
  change at ea+size (`add_auto_stkpnt`). Returns 1.
- Offsets: ph+0x68/0x6c = itype range, ph+0x70 = descriptor table (0x10-byte records, u32 flags at
  +8); module+0x7c = validity byte; insn EA +0x10, itype +0x18, size +0x1a, operands at +0x28
  stride 0x28 (register u16 at +6 of each op_t per ida_ua.py), qwords +0x58/+0x60.
- Trap paths: no interr/swi. The error path is `remember_problem(6, ...)` for descriptor bit 0xe.

## pdp11.dll - chosen callee FUN_130003930 @ 0x130003930 (notify case 0x5e)

- Context: notifier FUN_1300031c0 (F468/F499). Case 0x5e is `FUN_130003930(*param_3)`.
- Behavior: registers the standard "Processor specific" module-merge handler set. It builds a
  qvector holding "Processor specific" (0x12 chars + NUL, reserve 0x13), copies it into a second
  qvector, fills a descriptor block (param_1 first qword; -1, 2, 3 at +0x20/+0x24/+0x28) and calls
  `create_std_modmerge_handlers(&block, DAT_130008140, &PTR_PTR_130008090, 0, 0)` where DAT_130008140
  is the module-data global also cleared in notify case 1. One-time init via TLS guard
  DAT_1300081cc registers `atexit(FUN_130004e20)`; the exit handler resets PTR_PTR_130008090 to
  `&PTR_FUN_130006500`, restoring the handler table pointer at process exit (same atexit-TLS family
  as F575/F604).
- Offsets: descriptor block qwords at stack -0x40 (param_1), -0x20 = -1, -0x1c = 2, -0x18 = 3;
  two qvector {data,len,cap} triples below it; globals DAT_130008140 (module data) and
  PTR_PTR_130008090 (handler table pointer).
- Trap paths: none - no interr/swi; the only failure path is qalloc_or_throw on OOM.

## ia.dll - chosen callee FUN_130004810 @ 0x130004810 (notify case 0)

- Context: notifier FUN_130004330 (F565). Case 0 is `FUN_130004810(param_1)` - the register-name
  table (re)initializer; the notifier then sets inf field 0x37 bit 0x10.
- Behavior: frees the 0x262 qwords from module+0x160 (the whole name region up to +0x1470), clears
  ph+0x38, then rebuilds name strings with qsnprintf/qstrdup: four 0x80-entry tables at
  +0x160, +0x560, +0xba0 and +0xfa0 (entries 2 and 4 of each pair are the same formatted text with
  its first char overwritten by 'f' and 'c'), a 0x40-entry table at +0x960, eight entries at
  +0xb60..+0xb98, and a block of fixed special-register names at +0x13a0..+0x1468 ("cpuid" at
  +0x13b0, "pr.rot" +0x1410, "psr.l" +0x1420, "psr.um" +0x1428, "@brcst" +0x1430, "@shuf" +0x1440).
  Two entries of the first table are overwritten with 3-char strings via
  `qstrncpy(*(module+0x168), ..., 3)` and `qstrncpy(*(module+0x1c0), ..., 3)`. Finally
  `*(ph+0x38) = module+0x160` - the name array the notifier/print paths index.
- Offsets: module+0x10 = ph; ph+0x38 = name-table pointer; tables at module+0x160 (0x80 qwords),
  +0x560, +0x960 (0x40), +0xba0, +0xfa0, +0xb60..+0xb98, individual names +0x13a0..+0x1468;
  +0x168 and +0x1c0 are entries of the +0x160 table.
- Trap paths: none - no interr/swi; OOM in qstrdup and the stack cookie are the only failure modes.
