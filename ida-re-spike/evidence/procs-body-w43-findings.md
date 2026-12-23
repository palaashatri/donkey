# procs-body-w43 findings - one deeper callee per notifier for six processor modules

Worker: procs-body-w43. Scope: **st7, st20, st9, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w43\ghidra-procs43` (project `procs43`, six DLLs imported with
`-noanalysis` then analyzed once each). Decompiled output under `...\procs-body-w43\decomp\<module>\`,
run logs under `...\procs-body-w43\logs\`. All addresses are image-base-relative (PE base 0x130000000)
and are only meaningful inside their own module.

Method: the slot-[0] notifier of each module was decompiled first, then one direct callee that no
earlier wave documented was decompiled with DecompileSelected.java. Every chosen address was grepped
over all `ida-re` evidence (`*.md/*.txt/*.c/*.log`) before it was picked; the m740 note below records
the one address that appears elsewhere for a *different* module.

## st7 - notifier FUN_130002d80, chosen **FUN_130001f80 @ 0x130001f80** (notify case 0x13, via thunk)

- Behavior: operand printer for the ST7. `param_1` is the outctx, `param_2` the operand record. It
  switches on the operand-type byte `param_2[1]`, cases 0..7:
  case 0 returns 0; case 1 prints the register name resolved from the bank at
  `procdesc+0x38 + u16@op+6*8` through vtable `+0x30` with tag 0x21; case 2 conditionally brackets the
  operand with `0x28`/`0x5b`/`0x5d`, prints `0x2e`/`0x77` and dispatches through `FUN_1300021c0`
  after `FUN_130001940(outctx+0x1c, qword@op+0x10)`; case 3 prints `0x28` register `0x29`;
  case 4 prints `0x28`, then calls vtable `+0x10(op, 0x90 or 0xa0)`; case 5 prints `0x23` and
  vtable `+0x10(op, 0)`; case 7 is the same `FUN_130001940`/`FUN_1300021c0` path as case 2.
- Offsets: outctx flag byte `+0xfc` (bits 1/2/4/8); `outctx+0x270` (qword index 0x4e) holds the
  processor descriptor, `procdesc+0x38` the register-name pointer array (8-byte entries indexed by the
  u16 at op+6); operand record fields `+1` type byte, `+6` u16, `+0x10` qword; outctx vtable slots
  `+0x10`, `+0x18`, `+0x30`.
- Trap paths: type byte > 7 (including case 6) jumps to `interr(0x288b)`; when
  `under_debugger_exref` is set it calls `swi(3)` instead of the non-returning `interr`.
- Evidence: `decomp\st7\dll_0x130002d80_130002d80_st7.dll.c`,
  `dll_0x130001f80_130001f80_st7.dll.c`.

## st20 - notifier FUN_130002070, chosen **FUN_130001cc0 @ 0x130001cc0** (ioport config loader)

- Behavior: `param_1` is the ioport sub-object at proc+0x80. It bails when the device string is
  "NONE". Otherwise it asks the sub-object vtable `+0x48` for the cfg name (0x104 buffer), clears the
  enabled qword at `+0x40`, stores the mode dword (`param_2`, 7 from notify case 8, 0 from case 5/0x56)
  at `+0x50` when the sub-object vtable `+0x10` predicate passes, frees the old record vector at
  `+0x20` (`FUN_130002ae0` then `qfree`, length at `+0x30` cleared), then
  `read_ioports(&records, &device_string, cfg, &callbacks)` with the callback table
  `{PTR_FUN_130007120, param_1}`.
- Offsets: sub-object `+8` device string, `+0x10` length, `+0x20` record vector, `+0x28` record count,
  `+0x40` enabled qword, `+0x50` mode dword. Records are 0x58 bytes: `+0` port, `+8` name pointer,
  `+0x10` name length, `+0x20` comment pointer, `+0x28` comment length. When mode bit 0 is set it walks
  `count` records and calls vtable `+0x20(port, name, comment)` for each.
- Trap paths: none - no `interr`/`swi`; only the `/GS` stack-cookie check and the NONE early return.
- Evidence: `decomp\st20\dll_0x130002070_130002070_st20.dll.c`,
  `dll_0x130001cc0_130001cc0_st20.dll.c`.

## st9 - notifier FUN_130006f80, chosen **FUN_130003b20 @ 0x130003b20** (notify case 0x3b)

- Behavior: function-prologue/argument reconstructor. If the function flag byte at `func+0x10` bit 1
  is clear it decodes the previous instruction ending at `func+8`, and when that is opcode `0x47` it
  sets flags 2 and calls `update_func(func)`. It then decodes the instruction at `func+0` and, while
  the following instructions match a "store argument to stack" pattern
  (`byte@insn+0x29 == 4`, `byte@insn+0x51 == 1`, `u16@insn+0x2e == u16@first_insn+0x2e`), it accumulates
  the frame size by operand size (opcode 1 -> 1, opcode 2 -> 2), formats `arg_%d`, indexes the
  register-name bank at `procdesc+0x38` by the top 16 bits of the qword at `insn+0x50`, and calls
  `add_regvar`; on failure it prints `add_regvar() failed : error %d\n`.
- Offsets: `func_t` `+0` start EA, `+8` end EA, `+0x10` flags (bit 1 checked, bits 2 and 0x10 set);
  procmod `+0x10` processor descriptor, `desc+0x38` register-name pointer array; instruction record
  `+0x10` qword, `+0x18` opcode, `+0x1a` size, `+0x29`/`+0x51` operand bytes, `+0x2e` u16,
  `+0x50` qword. On a non-matching instruction it sets flag 0x10 and returns `add_frame(func,
  value, 0)`.
- Trap paths: none explicit; the malformed-prologue path is the `add_frame` return, and the only
  diagnostic is the `add_regvar` error message.
- Evidence: `decomp\st9\dll_0x130006f80_130006f80_st9.dll.c`,
  `dll_0x130003b20_130003b20_st9.dll.c`.

## z8 - notifier FUN_130003950, chosen **FUN_1300044d0 @ 0x1300044d0** (ioport loader + SFR naming)

- Behavior: `param_1` is the processor object, `param_2` the mode (7 from notify case 4, 5 from
  case 8). It reads the cfg name through the sub-object vtable `+0x48`, calls
  `choose_ioport_device(proc+0x88, cfg, 0)`; on failure it stores a 4-byte default at `+0x88` and
  returns. On success it calls `FUN_130003540(sub, 7, &mode)`, persists the device string at
  `+0x88`/`+0x90` into the netnode at `+0xd8` (supval tag 0x53), applies the name table with
  `FUN_130003190(sub, mode & ~1)`, then `FUN_130004740(proc)` (SFR name/INTMEM fixups). When mode bit
  0 is set and `proc+0xe0 == -1` it creates the INTMEM segment (`FUN_130003090(0x1000,0,"INTMEM",
  0,0xc)`, same callee as F455's z8 note) and runs `FUN_130004740` again; finally it walks the
  `proc+0xa0` record array (`proc+0xa8` count, 0x58-byte stride) and renames/comments each port.
- Offsets: processor `+0x80` ioport sub-object, `+0x88` device string, `+0x90` length, `+0xd8`
  netnode handle, `+0xe0` INTMEM base, `+0xa0` record array, `+0xa8` count. Record: `+0` port,
  `+8` name pointer, `+0x10` name length, `+0x20` comment pointer, `+0x28` comment length; a name is
  moved with `set_name`/`del_items` and a comment set when comment length > 1.
- Trap paths: none - no `interr`/`swi`; failure is the early return after the default cfg store.
- Evidence: `decomp\z8\dll_0x130003950_130003950_z8.dll.c`,
  `dll_0x1300044d0_1300044d0_z8.dll.c`.

## m740 - notifier FUN_130002780, chosen **FUN_1300015a0 @ 0x1300015a0** (notify case 0xb, operand analyzer)

- Behavior: `param_1` is the processor object, `param_2` the instruction. It takes the opcode u16
  from `insn+0x18`, bounds-checks it against the descriptor table at `procdesc+0x68`/`+0x6c`
  (0x10-byte records at `+0x70`), reads the record dword at `+8`, and stores
  `~flags & 1` into the processor byte at `+0xe0`. For each of the three operand slots
  (`+0x28`, `+0x50`, `+0x78`, presence byte at slot+1) it calls `FUN_1300016c0(proc, insn, slot)`.
  For opcodes 0x23/0x24 with the first operand present and insn byte `+0x48` bit 1 set it calls
  `remember_problem(6, ea, 0)`. If the `+0xe0` flag is set it emits a reference at the end of the
  instruction: `add_cref(ea, ea+size+1, 0x13)` plus `create_data` for opcode 0xe, otherwise
  `add_cref(ea, ea+size, 0x15)`.
- Offsets: procmod `+0x10` processor descriptor, `procmod+0xe0` analyzer flag; `desc+0x68` table
  base, `+0x6c` limit, `+0x70` record array; instruction `+0x10` EA, `+0x18` opcode, `+0x1a` size,
  operand slots `+0x28`/`+0x50`/`+0x78`, flags byte `+0x48`.
- Trap paths: no `interr`/`swi`; the problem-report path is `remember_problem(6, ea, 0)`, and an
  out-of-range opcode simply clears the flag instead of trapping.
- Note: the address `0x1300015a0` also appears in procs-body-w24-findings for **m16c** - a different
  DLL; this section documents m740's own function.
- Evidence: `decomp\m740\dll_0x130002780_130002780_m740.dll.c`,
  `dll_0x1300015a0_1300015a0_m740.dll.c`.

## m7700 - notifier FUN_130003930, chosen **FUN_130001e80 @ 0x130001e80** (notify case 0xb, operand analyzer)

- Behavior: same descriptor-table shape as m740's analyzer (opcode at `insn+0x18`, table
  `procdesc+0x68`/`+0x6c`/`+0x70`, 0x10-byte records, `~flags & 1` stored at `proc+0x105`), three
  operand slots `+0x28`/`+0x50`/`+0x78` applied through `FUN_130002110`, `remember_problem(6, ea, 0)`
  for opcodes 0x21/0x22, and the same end-of-instruction `add_cref`/`create_data` pair (opcode 0xd
  gets `add_cref(ea, ea+size+1, 0x13)` + `create_data`, others `add_cref(ea, ea+size, 0x15)`).
  It then switches on the opcode to maintain the fM/fX virtual segment registers with
  `split_sreg_range(ea+size, sreg, value, 3, 0)`: 0x13 -> sreg 10 = 0; 0x14 -> if the insn flags
  byte `+0x30` has bit 0x20, sreg 10 = 0, then with bit 0x10 sreg 0xb = 0; 0x3c -> sreg 10 = -1 then
  sreg 0xb = -1; 0x4c -> sreg 10 = 1; 0x4d -> with bit 0x20, sreg 10 = 1, then with bit 0x10
  sreg 0xb = 1.
- Offsets: procmod `+0x10` processor descriptor, `procmod+0x105` analyzer flag; `desc+0x68`
  base, `+0x6c` limit, `+0x70` array; instruction `+0x10` EA, `+0x18` opcode, `+0x1a` size,
  `+0x30` flags byte, `+0x48` byte, operand slots `+0x28`/`+0x50`/`+0x78`.
- Trap paths: none - no `interr`/`swi`; unknown opcodes return 1 without a sreg update.
- Evidence: `decomp\m7700\dll_0x130003930_130003930_m7700.dll.c`,
  `dll_0x130001e80_130001e80_m7700.dll.c`.

## Cross-checks

- All six chosen callees are direct calls in their notifier (cases 0x13, 8/5, 0x3b, 4/8, 0xb, 0xb
  respectively). Five addresses are absent from all earlier `ida-re` evidence; m740's 0x1300015a0
  appears in procs-body-w24 for m16c (a different DLL), as noted in its section.
- Explicit trap instructions in the six chosen callees: only st7 has `interr(0x288b)`/`swi(3)`;
  the other five are trap-free (one `remember_problem` path each in m740/m7700, one error message in
  st9). The notifiers themselves add `interr(0x2860)` in st20 and m7700 (already documented as the
  processor-name-table exhaustion trap).
