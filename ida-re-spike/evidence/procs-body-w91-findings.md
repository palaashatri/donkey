# procs-body-w91 findings - deeper callees for pic16, pic, i196, mc6812, tms32028, 78k0

Worker: procs-body-w91 (swarm worker). Scope: the six procs DLLs named in the brief under
`C:\Program Files\IDA Professional 9.3\procs\`: pic16.dll, pic.dll, i196.dll, mc6812.dll,
tms32028.dll, 78k0.dll. Nothing else was touched.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w91\proj\procs-w91`
(six DLLs imported with `-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM, then analyzed during
the `-process` passes). Decompiles via `ida-re\tools\ghidra-scripts\DecompileSelected.java`;
per-DLL function inventory via a private `DumpFuncs.java` (entry, name, size, callers) at
`zerg-work\procs-body-w91\scripts\`. All addresses are image-base-relative (PE base 0x130000000).

Collision screen: every `1300xxxxx`-shaped token in the report and in ALL ida-re evidence files
(recursively, any format) was normalized into one set - 4,169 unique addresses saved at
`zerg-work\procs-body-w91\addrset.txt`. Each subject below was required to be ABSENT from that
set, i.e. it has no section and no mention anywhere in the report or evidence.

Summary:

| module | chosen callee | parent | traps |
|---|---|---|---|
| pic16.dll | FUN_1300056b0 @ 0x1300056b0 | notifier FUN_130005790, case 4 | none |
| pic.dll | FUN_130003c10 @ 0x130003c10 | notifier FUN_130005c60, case 0x11 (thunk) | none |
| i196.dll | FUN_1300038a0 @ 0x1300038a0 | notifier FUN_130003e40, case 0x13 (thunk) | none (remember_problem) |
| mc6812.dll | FUN_130006a10 @ 0x130006a10 | FUN_1300069f0 (direct level exhausted) | none |
| tms32028.dll | FUN_130009130 @ 0x130009130 | notifier FUN_13000b010, case 0x13 (thunk) | 0x28ed, 0x27ac, 0x27ab, 0x27ad (all NEW) |
| 78k0.dll | FUN_130004d40 @ 0x130004d40 | FUN_130003fc0 (direct level exhausted) | none |

## pic16 - pic16.dll, chosen FUN_1300056b0 @ 0x1300056b0 (callee of notifier FUN_130005790, case 4)

- Prior coverage of this module: init chain F462, case-4 options form FUN_1300050e0 F478, family
  selector FUN_130006450, modmerge registration F546, segment line printer FUN_1300042c0 F645.
- Call site: notifier case 4, immediately after
  `netnode_altval(proc+0xe0, 0, 0x41) -> node2ea -> proc+0xf0`, called as
  `FUN_1300056b0(proc, 1)`; the caller then copies `proc+0x11c` into `proc+0xc8`.
- Behavior: ioport sub-table reset and reload. It first destroys the qvector at `proc+0x98`
  (`FUN_1300062c0` on the vector, `qfree` of its data) and clears `proc+0xa8`, stores the mode
  argument at `proc+0xc8`, builds a two-entry descriptor `{&PTR_FUN_130009498, ctx = proc+0x78}`
  and calls `read_ioports(proc+0x98)` followed by
  `FUN_130004f90(proc, proc+0x80, *(u64*)(proc+0x110), &descriptor)`.
- Offsets: proc `+0x78` descriptor context, `+0x80` target of the apply call, `+0x98` ioport
  vector data, `+0xa8` cleared, `+0x110` config index, `+0xc8` mode dword; function table
  `PTR_FUN_130009498`.
- Trap paths: none - no `interr`/`swi` in the body.
- Evidence: `zerg-work\procs-body-w91\decomp\pic16\dll_0x1300056b0_1300056b0_pic16.dll.c`,
  parent `...\dll_0x130005790_130005790_pic16.dll.c`.

## pic - pic.dll, chosen FUN_130003c10 @ 0x130003c10 (notifier FUN_130005c60, case 0x11)

- Prior coverage: descriptor F359, init chain F450, family selector FUN_130006b90, ioport applier
  FUN_130006e40 F478, emu handler FUN_130002870 F537, family-2 decoder FUN_130001ce0 F645, sreg
  annotator twin FUN_130004320 F575, sub-code dispatcher FUN_130003f80 F605.
- Call site: notifier case 0x11 -> `thunk_FUN_130003c10(outctx)`; case 0x11 is the
  instruction-output slot of the notify map (same convention as F519/F549).
- Behavior: full instruction-line printer. It first decides a leading space from the PREVIOUS
  instruction, family-dependently (`proc+0xf6`): family 0 (12-bit) tests the previous byte against
  `(b&0xfc0) in {0x2c0,0x3c0}` or `(b&0xf00) in {0x600,0x700}`; family 1 (14-bit) tests
  `(b&0x3f00) in {0xb00,0xf00}` or `(b&0x3c00) in {0x1800,0x1c00}`; family 2 (16-bit) reads the
  previous word and accepts `w>>10 in {0xb,0xf,0x12,0x13,0x18,0x19}` or `(w>>10 & 0x38)==0x28`.
  It then emits the mnemonic (vtable `+0x120`) and operand 0 (vtable `+0x128`), and for each of two
  optional operand slots (gated by outctx bytes `+0x131`, `+0x159`) prints `, ` before the next
  operand. Special case: if an operand slot has type 2 with value 0xfdf, it resolves the function
  frame tinfo (`get_func`, `tinfo_get_func_frame`, `find_tinfo_udt_member` for member 0) and prints
  the frame-member name through out_name (vtable `+0x30`), defaulting to the empty string
  `DAT_13000a351`. It finishes with vtable `+0x138` and `+0x78(outctx, -1)`.
- Offsets: outctx `+0x2d0` flags (bit 0x10000 gate), `+0x268` proc pointer, `+0xf0` current EA,
  `+0x118`/`+0x140` operand values, `+0x131`/`+0x159` optional-operand flags, `+0x109` operand type;
  proc `+0xf6` family byte; outctx vtable slots `+0x18` (out_symbol), `+0x30` (out_name),
  `+0x58` (out_char), `+0x78`, `+0x120`, `+0x128`, `+0x138`.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `zerg-work\procs-body-w91\decomp\pic\dll_0x130003c10_130003c10_pic.dll.c`,
  parent `...\dll_0x130005c60_130005c60_pic.dll.c`.

## i196 - i196.dll, chosen FUN_1300038a0 @ 0x1300038a0 (notifier FUN_130003e40, case 0x13)

- Prior coverage: descriptor F367, init chain F471, decoder FUN_130001760 F645, processor-name
  index FUN_130003cf0.
- Call site: notifier case 0x13 -> `thunk_FUN_1300038a0(outctx, op, ...)`; the notifier scales the
  result as `(ret & 0xff)*2 - 1`.
- Behavior: operand printer, switch on `op+1` optype. 0 -> nothing. 5 -> `out_symbol(0x130000023)`
  then `out_operand(op, 4)`. 8/9 -> `out_symbol(0x13000005b)` then fall into the 2/7 path.
  2/7/8/9/0xa -> take a value (`op+0x10`, or `op+8` for 0xa after `out_operand` with
  `((FUN_130003700(outctx+0xe0)&0xff)+1)*0x20 | 0x84` and a bracket), resolve
  `get_sreg(EA, optype != 7)` and try `out_ea(op, sreg*0x10 + value, value)`. If out_ea fails it
  emits `out_operand` with a type mask (0x89, or 9 for optype 0xa, plus 0x10 or the register-bank
  stride) and calls `remember_problem(2, EA, 0)`. Any other optype prints
  `"out: %a: bad optype %d"` through FUN_130003ab0. Always returns 1.
- Offsets: op `+1` optype, `+6` byte, `+8`/`+0x10` values; outctx `+0xf0` EA; outctx vtable
  `+0x10` (out_operand), `+0x18` (out_symbol), `+0x70` (out_ea).
- Trap paths: none - failure is the remember_problem path, not `interr`/`swi`.
- Evidence: `zerg-work\procs-body-w91\decomp\i196\dll_0x1300038a0_1300038a0_i196.dll.c`,
  parent `...\dll_0x130003e40_130003e40_i196.dll.c`.

## mc6812 - mc6812.dll, chosen FUN_130006a10 @ 0x130006a10 ('area' memory-layout directive parser)

- Direct callee level is EXHAUSTED: every function the notifier FUN_130006110 references already
  appears in the corpus. I scanned .text with DumpFuncs (mc6812 has 241 functions, 167 unmentioned)
  and picked the largest fresh processor-relevant function with a live caller: FUN_130006a10
  (1194 bytes), called only by FUN_1300069f0 (a 31-byte wrapper with no callers, likely a vtable
  slot).
- Behavior: parses an `area` configuration directive. It qsscanf-parses
  `"area %1023s %1023s %a:%a"` into area name, region name, start and end address. It builds the
  format `"RAM=%zu ROM=%zu EPROM=%zu <device>=%zu "` (device name from proc vtable `+8`), then
  re-parses the stored memory-size string `*param_2` with it. `delta = end - start`; a
  case-insensitive substring match on the region name distributes delta: `"RAM"` -> RAM size,
  the device name -> ROM size, `"EPROM"` -> EPROM size, `"ROM"` -> device size. If all four are
  zero the stored string is cleared (`param_2[1]=0`), otherwise it is re-rendered by
  FUN_130007000. Then, when the proc flag byte `(proc+0x50) & 2` is set and `get_first_seg()` is
  non-zero, the area is offered to the segment callbacks (vtable `+0x38`, then `+0x40`); if both
  decline it fills an add_segm_ex request (start/end, `setup_selector(0)`, name = region token,
  class = area token, STACK class -> align 5 else 2, `ph+8 & 0x10000000` / `getinf_flag(3,4)`
  decide the segment type) and calls `add_segm_ex`.
- Offsets: cached keywords RAM `0x13000caec`, ROM `0x13000caf8`, empty string `0x13000be11`;
  stack cookie `DAT_13000f0c0`; `param_2` is a qstring `{data +0, len +8, cap +0x10}`; proc flag
  byte at `+0x50`; proc vtable `+8` device-name getter, `+0x38`/`+0x40` segment callbacks.
- Trap paths: none - a malformed directive just returns the string `"syntax error"`.
- Cross-check: F702 recorded the same `area` directive idiom in m740 (FUN_130002b70/FUN_1300032c0,
  with a 78k0s cross-DLL collision) - same idiom, independent DLL, distinct address.
- Evidence: `zerg-work\procs-body-w91\decomp\mc6812\dll_0x130006a10_130006a10_mc6812.dll.c`,
  caller `...\dll_0x1300069f0_1300069f0_mc6812.dll.c`.

## tms32028 - tms32028.dll, chosen FUN_130009130 @ 0x130009130 (notifier FUN_13000b010, case 0x13)

- Prior coverage: descriptor F361, init chain F453, analyzer FUN_1300062e0 F546, case-4 callee
  FUN_13000bf00, frame detector FUN_130005d80 F645.
- Call site: notifier case 0x13 -> `thunk_FUN_130009130(outctx, op)`; the notifier scales the
  result as `(ret & 0xff)*2 - 1`.
- Behavior: operand printer, switch on `op+1` optype 0..0xd over the outctx services
  `+0x10` (out_operand), `+0x18` (out_symbol), `+0x30` (out_name), `+0x68` (out_value),
  `+0x70` (out_ea). 0 -> nothing. 1 -> optional `#` (`op+0x20`) / `@` (`op+0x21==5`), then a
  name with fixed strings selected by `op+0x21` 1..4 (0x1300197b0/0x1300197b8/0x130019698/
  0x130019694). 2/3 -> FUN_130009b90 / FUN_130009d30. 4 -> immediate with special bracket forms
  for value 0x3f and 0x1b (out_operand 0xc0/200). 5 -> by `op+0x21`: 2 memory form using sreg and
  `netnode_altval(..., 0x341)` with FUN_130006250/FUN_130008e40, 3 plain operand, 5 two
  register fields `(value & 0x1f)` and `(value>>8 & 7)`. 7 -> EA-like, FUN_130008dd0 when
  `op+0x21==2` else FUN_130008d80. 8 -> FUN_13000a050(op+0x21). 9 -> strings from
  0x130019550..0x130019570 by `op+0x21` 0..7, case 5 selecting 0x130019568/0x130019564 via
  FUN_130005d60. 0xa -> bit-mask: 0 -> symbol 0x30; 0xff -> `#` then out_value(0xff,0x10);
  else walk up to 0x40 bits printing names from PTR_DAT_1300194e0. 0xb -> out_value(signed
  byte,10). 0xc -> register group from PTR_DAT_1300195f0 / PTR_DAT_130019580. 0xd ->
  FUN_130009960. Afterwards a shift suffix from `op+0x23` is appended: 0x20 `" << #16"`,
  0x30 `" << PM"`, 0x40 `" << T"`, 0x80|n `" << #n"`, 0xc0|n `" >> #n"`, else `" << #"`+mask.
- Offsets: op `+1` optype, `+6` u16, `+8`/`+0x10` values, `+0x20`/`+0x21` bytes, `+0x23` shift
  descriptor; outctx `+0xe0`, `+0xf0` EA, `+0x268`, `+0x270` insn, `+0xfa` u16; outctx vtable
  `+0x10`, `+0x18`, `+0x30`, `+0x68`, `+0x70`.
- Trap paths: FOUR guard sites of the shape `if (*under_debugger_exref == 0) interr(code); ...
  swi(3);` - `interr(0x28ed)` (optype >= 0xe default), `interr(0x27ac)` (optype 9, `op+0x21` >= 8),
  `interr(0x27ab)` (optype 0xa, value > 0xff), `interr(0x27ad)` (optype 0xc, register index > 0xf).
  All four codes are NEW to the trap survey (no prior mention in the report or evidence).
- Evidence: `zerg-work\procs-body-w91\decomp\tms32028\dll_0x130009130_130009130_tms32028.dll.c`,
  parent `...\dll_0x13000b010_13000b010_tms32028.dll.c`.

## 78k0 - 78k0.dll, chosen FUN_130004d40 @ 0x130004d40 (ioport record-vector truncate)

- Direct callee level is EXHAUSTED: the notifier FUN_1300043f0's only unmentioned callees are the
  generic qstring helpers FUN_130004180 (append) and FUN_130004240 (clear); the other two fresh
  tokens, 0x13000443c and 0x130004588, are switch labels INSIDE the notifier, not functions. A
  .text scan (195 functions, 113 unmentioned) yielded FUN_130004d40 (305 bytes), called by
  FUN_130003fc0 (the documented ioport config loader, F458/w11), by FUN_130003dc0 (a vtable
  destructor installing PTR_FUN_130007dc0) and by the qstring helper FUN_130004240.
- Behavior: truncates a vector of 0x58-byte ioport records to `param_2` entries. For every dropped
  record it frees the 0x30-stride sub-table at `rec+0x38` (entry count `rec+0x40`): each entry
  holds two qstrings (data `+0`/`+0x18`, length/capacity `+8`/`+0x10` and `+0x20`/`+0x28`) which are
  qfree'd, then the table itself is freed; it also frees the record qstrings at `+0x20` and `+8`
  with the same data/len/cap pattern. Finally it stores the new count at `vector+8`.
- Offsets: vector `{data +0, count +8}`; record stride 0x58; record qstrings at `+8` and `+0x20`;
  sub-table `+0x38`, count `+0x40`, cleared `+0x48`; sub-entry stride 0x30.
- Trap paths: none - no `interr`/`swi`.
- Cross-check: F702 documented the same ioport record-vector truncate/destroy with 0x58-byte
  records in st20 - the 0x58 ioport record layout is a shared procs convention.
- Evidence: `zerg-work\procs-body-w91\decomp\78k0\dll_0x130004d40_130004d40_78k0.dll.c`,
  callers `...\dll_0x130003dc0_130003dc0_78k0.dll.c`, `...\dll_0x130004240_130004240_78k0.dll.c`.

## Cross-checks

- All six subjects were absent from `addrset.txt` (4,169 addresses from the report and every
  ida-re evidence file); no subject address is documented or even mentioned anywhere in ida-re.
- Two modules (mc6812, 78k0) had their direct notifier-callee level exhausted; both were resolved
  by scanning .text of the analyzed program (DumpFuncs inventory) for unmentioned functions.
- New trap codes contributed: 0x28ed, 0x27ac, 0x27ab, 0x27ad (tms32028).
- Two cross-module conventions corroborated: the `area` directive parser (mc6812, after m740's
  F702) and the 0x58-byte ioport record layout (78k0, after st20's F702).
