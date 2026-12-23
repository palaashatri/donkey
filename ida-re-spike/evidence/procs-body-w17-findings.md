# procs-body-w17 findings - deeper callees for z8, xa, spc700, tms320c6, st9, h8500

Worker: procs-body-w17. Scope: one previously undocumented callee of the notifier (or constructor) per
module, for **z8, xa, spc700, tms320c6, st9, h8500** (all under `C:\Program Files\IDA Professional 9.3\procs\`).
Private Ghidra 12.2 workspace: `C:\Users\palaa\code\zerg-work\procs-body-w17` (project `ghidra-procs`,
scripts in `scripts\`, decompiled output in `decomp\<module>\`, run logs in `logs\`). All DLLs were imported
from the same project. All addresses are image-base-relative (PE base 0x130000000).

Method: each DLL imported with `-noanalysis`, then analyzed once; the module's slot-[0] notifier was
decompiled by address and its direct callees enumerated with a private `DecompileTree.java`
(`Function.getCalledFunctions`) which wrote every callee body to a `.c` file. Descriptors/LPH values and
notifier identities are from F455/F457/F474/F480/F442/F454 and are not re-derived here. The callees
already named by earlier waves were avoided (see each section).

## z8.dll
- Chosen callee: **FUN_130002420 @ 0x130002420**, notify case `0xb` of the notifier FUN_130003950.
  Avoided (already documented): FUN_130003090 (F455), FUN_1300026a0 (F482), FUN_130003020 (F457).
- Behavior: per-opcode operand applier. It reads the 16-bit itype at `insn+0x18`, bounds-checks it
  against the instruction descriptor table hanging off the processor handle (`+0x68` first index, `+0x6c`
  limit, `+0x70` array, `0x10`-byte records, flags dword at `record+8`), and sets the module display byte
  `obj+0xe8 = ~flags & 1`. Descriptor bits 8/9 apply operands 1/2 (`+0x28`/`+0x50`) as "plus" via
  FUN_130002120; bits 2/3 apply the same slots as "minus"; bit 0xe records `remember_problem(6, ea, 0)`.
  When the display byte is set it emits `add_cref(ea, ea + u16@+0x1a, 0x15)`. Two opcode-specific
  post-actions track sreg 0x22: itype `0x29` splits the range with the byte at `+0x30`; itype `0x1e`
  with operand-1 type `+0x29 == 2` and operand-1 value `+0x38 == 0xfd` splits it with -1
  (`split_sreg_range(ea+size, 0x22, value, 3, 1)`).
- Offsets: insn `+0x10` ea, `+0x18` itype, `+0x1a` size, `+0x28`/`+0x50` operand slots, `+0x29` op1
  type, `+0x30` byte operand, `+0x38` op1 value; processor object `+0x10` = handle, `+0xe8` display byte.
- Trap paths: no `interr`. An out-of-range itype silently yields flags 0 and forces the display byte
  (operand treated as unknown, cref still emitted); descriptor bit 0xe is the only problem report (type 6).
- Evidence: `decomp\z8\dll_callee_130002420.c` (entry `dll_entry_0x130003950_130003950.c`).

## xa.dll
- Chosen callee: **FUN_130005cb0 @ 0x130005cb0**, notify case `0x3b` of the notifier FUN_130007bb0.
  Avoided: FUN_130007620 (F455), FUN_130005fe0 (F482), FUN_1300079f0 (F455 vtable[1]).
- Behavior: stack-frame analyzer. It copies the current `insn_t` into a local and re-decodes it at the
  address from `*param_2`; when the first insn is opcode `0x25` or `0x17` it computes a linear target
  (`cs@+0 << 4` plus operand-1 value) masked against the current ea held in `*(obj+0x20)+0x10`, and
  remembers it for an automatic stack point. It then walks following instructions with `decode_insn`:
  for push/pop (`itype 0x38`, op1 type 3, operand 8/9) it adds 2 bytes per set bit of the op1 specflag
  byte `+0x48` (bits 0..7, max 16 bytes) to a pushed-bytes counter; for lea/add/sub (`0x29`/`0x43`/3 with
  op1 type 1 and reg `0x17`) it accumulates the op2 value `+0x58` into a frame delta. It finishes with
  `add_frame(outctx, delta, pushed, 0)` and, for the first-insn match, `add_auto_stkpnt(func, ea+size,
  -(pushed+delta))`.
- Offsets: insn `+0` cs, `+0x10` ea, `+0x18` itype, `+0x1a` size, `+0x29` op1 type, `+0x2e` op1 reg,
  `+0x38` op1 value, `+0x48` op1 specflag, `+0x51` op2 type, `+0x56` op2 reg, `+0x58` op2 value,
  `+0x60` op2 addr, `+0x78` op3 type; object `+0x20` extended-address helper (`+0x10` current ea).
- Trap paths: no `interr`. A positive lea offset is reported via FUN_130005c50
  (`"%a: positive offset %a"`) and then sign-corrected by -0x10000; a failed `decode_insn` ends the walk
  silently.
- Evidence: `decomp\xa\dll_callee_130005cb0.c` (entry `dll_entry_0x130007bb0_130007bb0.c`).

## spc700.dll
- Chosen callee: **FUN_1300020d0 @ 0x1300020d0**, notify case `0x10` of the notifier FUN_130002ec0.
  Avoided: FUN_130002b40 (F453/w9), FUN_130002ad0 (F454 vtable[1]).
- Behavior: prints the segment-register values that changed at the current instruction. It walks sreg
  numbers from `ph+0x44` (minimum) to `ph+0x48` (maximum), skipping sregs 7 and 8, reads the current
  range at the instruction ea and the previous range at ea-1, and prints only when the value differs
  from the previous one (or the insn flags `& 0x600 == 0x600` with bit 0x1c set). sreg 9 prints the
  fixed text at DAT_130007e70; every other sreg appends `" %s=%a"` (qsnprintf) with the register name
  from the table at `ph+0x38` indexed by sreg. The accumulated line is emitted through
  FUN_130001ac0(outctx, DAT_130007e80, buffer, ...).
- Offsets: processor object `+0x10` handle; handle `+0x38` register-name array (8-byte entries),
  `+0x44` min sreg, `+0x48` max sreg; insn `+0x10` ea (`param_2[2]`), `+0x2d0` flags (`param_2[0x5a]`);
  the sreg range record is `{start, end, value}` (value at local_468, previous value at local_448).
- Trap paths: the line buffer (`local_438[127]` qwords, canary at local_38) is checked before every
  append; on overflow it takes the hard-trap pair - `interr(0x206)` when no debugger is present,
  otherwise `swi(3)` (int3).
- Evidence: `decomp\spc700\dll_callee_1300020d0.c` (entry `dll_entry_0x130002ec0_130002ec0.c`).

## tms320c6.dll
- Chosen callee: **thunk_FUN_1300063a0 @ 0x1300068d0** (a thunk; body of FUN_1300063a0), notify case
  `0x13` of the notifier FUN_1300071e0. Avoided: FUN_1300071e0 (F435/F474), FUN_130006ee0 (F474),
  FUN_130006fe0/FUN_130006ea0 (F435 sub-table).
- Behavior: operand printer (`outctx, op_t*, ...`). Switch on the op type byte `+1`: 0 nothing;
  1 register name from `ph+0x38` (index u16 at `+6`, 8-byte entries) through outctx `+0x30(...,0x21)`;
  3/4 register plus memory decoration, with the indirect form `[...]`/`(...)`: case 4 shifts the op
  value by the byte at `+3` and prints the bracketed value only when the module option byte
  `[0x4d]+0x9a` bit 0 is clear and `op_adds_xrefs` fails; 5 immediate, printed with class 0 for
  itypes 0x2d/0x2e (and 0x2c with `get_dword(ea)&0x7c==0x28`) else class 4; 7 direct address
  `ea = segbase*0x10 + op value`, resolved by FUN_1300052a0 - on failure it prints `0x12/ea/0x12` and
  `remember_problem(2, ea, 0)`, on a partial match it prints `+offset`; 8 base-register list (2 or 4
  names, separator 0x3a); 9 8-bit mask expanded to register-name pairs from `"LLSSDDMM"` with 0x20
  separators; 10 walks back up to 14 instructions with `decode_prev_insn` looking for opcode 0xcd..0xcf,
  then decodes bit fields via DAT_13000d080/DAT_13000d081 and prints two decimal numbers.
- Offsets: op `+1` type, `+3` shift byte, `+6` index u16, `+0x10` value/addr, `+0x20` specflag,
  `+0x21` subtype; outctx `[0x1c]` segment base, `[0x1e]` ea, `[0x1f]` itype, `[0x4d]` module data
  (`+0x9a` option byte), `[0x4e]` processor handle (`ph+0x38` name table), `[0x5a]` flags; vtable slots
  `+0x10, +0x18, +0x30, +0x38, +0x40, +0x58, +0x68, +0x70`.
- Trap paths: no `interr`; the default case is a diagnostic FUN_130006d40(`"out: %a: bad optype %d"`,
  ea, type) that still returns success; an unresolved direct address is reported as a type-2 problem.
- Evidence: `decomp\tms320c6\dll_callee_1300068d0.c` (entry `dll_entry_0x1300071e0_1300071e0.c`).

## st9.dll
- Chosen callee: **thunk_FUN_130005d70 @ 0x130006000** (a thunk; body of FUN_130005d70), notify case
  `0x13` of the notifier FUN_130006f80. Avoided: FUN_1300079e0 (F455), FUN_1300060d0 (F482),
  FUN_130006ab0 (F480 vtable[1]).
- Behavior: operand printer (`outctx, op_t*`). Switch on the type byte `+1`:
  1: when specflag bit 0 is set it brackets FUN_130006010 with `0x28`/`0x29`; when specflag bit 2 is
  also set it prints `0x2e` (and `0x21` for bit 3) and finishes with vtable `+0x10(...,0)`. 2/6/7: optional `0x28`, then
  FUN_130003e40 on the `+0x1c` sub-object and vtable `+0x70`; when that fails it prints `0xa1` through
  `+0x10`. 3: subtype byte `+0x21` - 0 prints `"(" value ")"` plus `0x2b`, 1 prints `0x2d` then the
  shared tail, 2 prints the value then `"("` and the combined 16-bit word (hi `+0x21`, lo `+0x22`) `")"`.
  4: FUN_130003e40, `+0x10(...,0xa1)`, shared tail. 5: optional `0x28`; a symbol lookup
  FUN_130006d00(module data `[0x4d]`) - on no name it prints optional `0x23` and class 0, otherwise the
  symbol name (or DAT_13000aecf) through `+0x30(...,0x22)`; specflag bit 0 appends `0x29`.
- Offsets: op `+1` type, `+0x20` specflag, `+0x21`/`+0x22` subtype bytes; outctx vtable slots `+0x10,
  +0x18, +0x30, +0x70`, module data at `[0x4d]`, sub-object at `+0x1c`.
- Trap paths: **interr(0x275d)** for an unknown subtype of operand type 3, and **interr(0x275e)** for
  an unknown operand type; both use `swi(3)` (int3) when a debugger is attached.
- Evidence: `decomp\st9\dll_callee_130006000.c` (entry `dll_entry_0x130006f80_130006f80.c`).

## h8500.dll
- Chosen callee: **thunk_FUN_130003510 @ 0x130003a20** (a thunk; body of FUN_130003510), notify case
  `0x13` of the notifier FUN_130003db0. Avoided: FUN_130003db0 and FUN_130003c50 (F442).
- Behavior: operand printer (`outctx, op_t*`). Switch on the type byte `+1`: 0 nothing; 1 register name
  from `ph+0x38` (index u16 at `+6`) through `+0x30(...,0x21)`; 2 literal marker `0x130000040`.
  3: with specflag `+0x20` non-zero it prints `0x40`, optional `0x2d` (specflag 1), the register, and
  `0x2b` for specflag 2; with specflag 0 it prints that form only when the operand is already an
  offset/stack var/enum/struct offset (`is_off/is_stkvar/is_enum/is_stroff` on `*param_2` with flags
  `[0x5a]`). 4: `0x40 "("`, then an option-derived class from the u32 at `+0xfc` (bit 4 -> 0x40, else
  bit 3 -> 0x20, else 0x10; bit 2 -> |0x84 else |0x80), `+0x10(...)`, FUN_130003a30, `0x2c`, register,
  `0x29`. 5: marker `0x130000023`, value 4 when itype `[0x1f]` is 0xe/0x10/0x11 else 0, `+0x10`,
  FUN_130003a30. 6/7 and the common tail: for type 7 the address is `segbase[0x1c]*0x10 + op value
  (+0x10)`, else the op value is adjusted by FUN_130002e00 on the `+0x1c` sub-object - result 8
  replaces the high byte from sreg 0xb when option bit 0x20 is set, result 0x10 either replaces the
  high 16 bits with the current ea (type != 2) or takes sreg 0xd; then vtable `+0x70(...,-1)`. On
  failure a name lookup FUN_130003d30(module data `[0x4d]`, ea) prints the name with `0x22`, or else
  `0x12 ea 0x12` plus `remember_problem(2, ea, 0)`; finally FUN_130003a30.
- Offsets: op `+1` type, `+6` index u16, `+0x10` value/addr, `+0x20` specflag; outctx `[0x1c]`
  segment base, `[0x1e]` ea, `[0x1f]` itype, `[0x4d]` module data, `[0x5a]` flags, `+0xfc` option dword;
  vtable slots `+0x10, +0x18, +0x30, +0x70`.
- Trap paths: **interr(0x2773)** for an unknown operand type, with `swi(3)` under a debugger; an
  unresolved address takes the type-2 problem report instead of a trap.
- Evidence: `decomp\h8500\dll_callee_130003a20.c` (entry `dll_entry_0x130003db0_130003db0.c`).

## Summary
- Six modules, six previously undocumented callees: z8 operand applier (case 0xb), xa stack-frame
  analyzer (case 0x3b), spc700 sreg-change printer (case 0x10), and the tms320c6/st9/h8500 operand
  printers (case 0x13, all reached through thunks).
- Trap paths: interr codes 0x206 (spc700 buffer overflow), 0x275d/0x275e (st9), 0x2773 (h8500), each
  with the `swi(3)` debugger fallback; z8/tms320c6/xa use problem reports or diagnostics instead.
- No earlier procs-body wave or report entry documents any of the six chosen addresses (0x130006000
  collides only with an LPH descriptor address of the unrelated tms32028 module).
