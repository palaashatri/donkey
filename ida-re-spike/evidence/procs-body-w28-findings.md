# procs-body-w28 findings - one deeper notifier callee in six more processor modules

Worker: procs-body-w28 (swarm worker). Scope: the LPH[6] notifiers of **tms32028, tms32054,
tms320c3, m740, pic16, sam8** under `C:\Program Files\IDA Professional 9.3\procs\`, one previously
undocumented callee per notifier. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w28\proj\procs-w28` (all six DLLs imported with
`-noanalysis`), decompiled output under `...\procs-body-w28\decomp\<module>\`, run logs under
`...\procs-body-w28\logs\`. All addresses are image-base-relative (PE base 0x130000000).

Method: each notifier was decompiled first, then candidate callees were decompiled with
DecompileSelected.java by address; for each module exactly one callee was kept, after grepping all of
`ida-re` (`*.md`, `*.txt`, `*.c`, `*.log`) for its address. Import-thunk names (`func_0x...`) were
resolved locally from each DLL's own import directory (thunk `FF 25 disp32` -> IAT slot -> ida.dll
export name); no shared project or file outside this worker's scope was used.

## tms32028 - notifier FUN_13000b010, chosen FUN_1300062e0 @ 0x1300062e0

- Call site: notifier case 0xb, `FUN_1300062e0(obj, *param_3 /* insn */)`.
- Prior coverage: w9/F453 documented the init body and the case-4 callee FUN_13000bf00; 0x1300062e0
  appears in no ida-re evidence file (grep FREE).
- Behavior: the module's instruction analyzer. It takes the opcode `u16` at insn+0x18 and looks up the
  descriptor dword in the table hanging off the processor handle (`ph = *(obj+0x10)`: base +0x68,
  limit +0x6c, array +0x70, 0x10-byte records, dword at record+8; out-of-range gives 0). It sets
  `*(obj+0xff) = ~descriptor & 1` (bit 0 = suppress cref), fetches `get_flags_ex(insn_ea, 0)`, and
  emits operands through FUN_130006d20 for descriptor bits 8/9/10 (operand slots insn+0x28/+0x50/+0x78,
  forced flag 1) and bits 2/3/4 (same slots, forced flag 0). For opcode 0x77 it writes a byte 1 with
  `netnode_supset(*(obj+0x78), insn_ea+1, &one, 1, 0x152)`. It then calls FUN_1300081c0(obj, insn),
  clears the cref flag when the opcode is 0x12/0x15/0x7a with insn+0x71 == 0xf or when
  `segtype(insn_ea) == 1` (code segment), and if the flag survives emits
  `add_cref(insn_ea, insn_ea + *(u16*)(insn+0x1a), 0x15)`.
- Post-pass: only when `getinf_flag(10, 0x1000)` and `get_auto_state() == 0x28`. If the cref flag is
  clear it calls `recalc_spd(insn_ea)`. Otherwise it checks FUN_130008a30 for the +0x28 and +0x50
  operands, then for opcodes 4/5 (operand type insn+0x29 == 1 and insn+0x2e == 0x1b), 0x6b/0x6d and
  0x83/0x84 computes a delta (`get_dtype_size(*(u8*)(insn+0x2d))` negated for 0x6b, negated insn+0x58
  for 0x83/0x84) and calls FUN_130005d20(insn, delta). Always returns 1.
- Offsets: ph +0x68/+0x6c/+0x70; insn +0x10 EA, +0x18 opcode, +0x1a length, +0x28/+0x50/+0x78 operand
  slots, +0x29 type, +0x2d dtype, +0x2e u16, +0x58 value, +0x71 byte; obj +0x10 ph, +0x78 netnode,
  +0xff cref flag. Netnode `$ tms320c28x`, supval tag 0x152 keyed by EA+1.
- Trap paths: none in this callee - no `interr`/`swi`; the descriptor index is bounds-checked and an
  unknown descriptor simply produces no operands. (The notifier itself traps `interr(0x2860)` in case
  0x56.)
- Evidence: `zerg-work\procs-body-w28\decomp\tms32028\dll_0x1300062e0_1300062e0.c`,
  `dll_0x13000b010_13000b010.c`, `logs\tms32028-pass1.log`, `logs\tms32028-pass2.log`,
  `logs\tms32028-thunks.txt`.

## tms32054 - notifier FUN_130005e00, chosen FUN_130005bc0 @ 0x130005bc0

- Call site: notifier case 0x56 (case 5 falls through into it), `FUN_130005bc0(obj)`.
- Prior coverage: w9/F453 documented the init body and FUN_130006da0 (persists the option word);
  0x130005bc0 appears in no ida-re evidence file (grep FREE).
- Behavior: the `-d`/device command-line option handler. It fetches the switch string with
  `getinf_buf(1, buf, 0x10)` into a qstring, then walks the argument vector at `ph+0x18`
  (NUL-terminated `char**`, `ph = *(obj+0x10)`), stripping a leading '-' and `strcmp`-ing each argument.
  On a match it stores the device byte `(&device_table)[index]` at obj+0xea, reads supval tag 0x53
  with `netnode_qsupstr(**(obj+0xd8), obj+0x88, -1, 0x53)`, reloads the ioport sub-object at +0x80
  (FUN_1300056a0(...,0)) when the name is non-empty, and when the name is shorter than 2 bytes reads
  `read_ioports(obj+0xa0, obj+0x88, "tms320c54.cfg", 0)` and persists the name with
  `netnode_supset(*(obj+0x78), -1, name, 0, 0x53)`. It clears inf flag 0x40 (`setinf_flag(3,0x40,0)`),
  then restores `obj+0xe8 = (u16)netnode_altval(*(obj+0x78), -1, 0x41)` and
  `obj+0xe0 = netnode_altval(*(obj+0x78), 0, 0x41)` (option word and data-segment address).
- Trap paths: an unmatched option ends in `interr(0x2860)` followed by `swi(3)`; when
  `under_debugger` is set only `swi(3)` runs (no `interr`).
- Offsets: obj +0x78 netnode, +0x80 ioport sub-object, +0x88/+0x90 qstring, +0xa0 ioport records,
  +0xd8 pointer to the netnode handle, +0xe0 data-segment address, +0xe8 option word, +0xea device
  byte; ph +0x18
  argv. Tags: 0x53 supval (device name), 0x41 altval -1 (option word), 0x41 altval 0 (data-segment).
- Evidence: `zerg-work\procs-body-w28\decomp\tms32054\dll_0x130005bc0_130005bc0.c`,
  `dll_0x130005e00_130005e00.c`, `logs\tms32054-pass1.log`, `logs\tms32054-pass2.log`,
  `logs\tms32054-thunks.txt`.

## tms320c3 - notifier FUN_130004200, chosen FUN_130001ca0 @ 0x130001ca0

- Call site: notifier case 10, `FUN_130001ca0(obj, *param_3 /* insn */)`.
- Prior coverage: w9/F453 documented the init body and FUN_130003d30 (file-type gate);
  0x130001ca0 appears in no ida-re evidence file (grep FREE).
- Behavior: the C3x instruction decoder, driven by a 0x78-byte descriptor table at `*(obj+0xe0)`
  with count `*(int*)(obj+0xe8)`. It reads the 32-bit instruction word at insn+0x10 (byte-wise
  `get_wide_byte`), increments the length `u16` at insn+0x1a, and indexes the table with the top 9
  bits `(word >> 0x17) & 0x1ff`. The record's mnemonic `u16` at +0 goes to insn+0x18; mnemonic 0x5b
  is an escape that follows the sub-index `u32` at record+4 to a second record. A 0 mnemonic means
  "invalid" and returns 0.
- Field extraction: up to three callbacks per record, at +8/+0x18/+0x28, each paired with a mask at
  +0x10/+0x20/+0x30 and shift at +0x14/+0x24/+0x34; the callback gets `(&insn, (word & mask) >>
  (shift & 0x1f))` and any false return aborts with 0. If the record byte at +0x70 is set, the second
  operand slot is selected (insn+0x50, also copied to insn+0x21), the sub-index at +4 selects a second
  record, insn+0x20 takes that record's byte +0x38, and a second bank of up to three callbacks at
  +0x40/+0x50/+0x60 runs with masks +0x48/+0x58/+0x68 and shifts +0x4c/+0x5c/+0x6c. Returns the
  instruction length (insn+0x1a) on success.
- Offsets: obj +0xe0 table, +0xe8 count; insn +0x10 EA, +0x18 mnemonic, +0x1a length, +0x20/+0x21
  operand bytes, +0x28/+0x50 operand slots; record stride 0x78 with fields +0/+4/+8/+0x10/+0x14/
  +0x18/+0x20/+0x24/+0x28/+0x30/+0x34/+0x38/+0x40..+0x6c/+0x70.
- Trap paths: none - no `interr`/`swi`; all failures return 0.
- Evidence: `zerg-work\procs-body-w28\decomp\tms320c3\dll_0x130001ca0_130001ca0.c`,
  `dll_0x130004200_130004200.c`, `logs\tms320c3-pass1.log`, `logs\tms320c3-pass2.log`,
  `logs\tms320c3-thunks.txt`.

## m740 - notifier FUN_130002780, chosen FUN_130003660 @ 0x130003660

- Call site: notifier case 0x5e, `FUN_130003660(*param_3)`.
- Prior coverage: w7/F447 init body, w18/F517 the case-0xd operand printer, w25/F537 the case-0x13
  record dispatcher; 0x130003660 appears only as a dispatch line in w18's notifier decompile, its
  behavior is undocumented.
- Behavior: registers the "Processor specific" module-merge handler set. It builds the qstring
  "Processor specific" by `qvector_reserve(..., 0x13, 1)` + `memmove` of 0x12 chars from
  0x130006478 + NUL, duplicates it with `qalloc_or_throw(0x13)`/`memcpy`, fills a stack descriptor
  with the incoming object (uStack_40 = param_1, +0x20 = -1, +0x24 = 2, +0x28 = 3), frees the
  temporary, then runs a TLS-guarded one-shot initializer on the guard global 0x130008164
  (guard helper pair FUN_130003ac0/FUN_130003a54 around FUN_130003f14(&UNK_130004b80) - the same
  pattern the notifier uses in case 0x60; the 3-instruction stub at 0x130004b80 just stores a
  function pointer into a global). Finally it calls
  `create_std_modmerge_handlers(&descriptor, module_data /*0x130008140*/, &table /*0x130008090*/,
  0, 0)`.
- Offsets: handler table 0x130008090 = {0x130006440, 0x130006178, 0x13000639c, 0x1300063c0,
  qword[4] = 1, qword[5] = 0, qword[6] = 0x100}; descriptor fields +0x10 object, +0x20 -1, +0x24 2,
  +0x28 3; module data global 0x130008140; guard 0x130008164; one-shot stub 0x130004b80.
- Trap paths: none - no `interr`/`swi`, no netnode access.
- Evidence: `zerg-work\procs-body-w28\decomp\m740\dll_0x130003660_130003660.c`,
  `dll_0x130002780_130002780.c`, `logs\m740-pass1.log`, `logs\m740-pass2.log`, `logs\m740-thunks.txt`.

## pic16 - notifier FUN_130005790, chosen FUN_130006840 @ 0x130006840

- Call site: notifier case 0x5e, `FUN_130006840(*param_3)`.
- Prior coverage: w12/F462 init body, w15/F478 the options form FUN_1300050e0; 0x130006840 appears in
  no ida-re evidence file (grep FREE).
- Behavior: the same "Processor specific" modmerge registration as m740's FUN_130003660 (see above),
  with pic16's own constants: qstring source 0x1300099e8 ("Processor specific", immediately followed
  by "pic16"), descriptor fields +0x20 = -1, +0x24 = 2, +0x28 = 3, TLS guard 0x13000c17c with
  one-shot stub 0x130007e50, and `create_std_modmerge_handlers(&descriptor, module_data
  /*0x13000c140*/, &table /*0x13000c090*/, 0, 0)`.
- Offsets: handler table 0x13000c090 = {0x1300099b0, 0x1300099fc, 0x1300098ac, 0x1300098e0,
  qword[4] = 2, qword[5] = 0, qword[6] = 0x100} - identical shape to m740, differing only in the
  handler pointers and qword[4] (2 here, 1 in m740).
- Trap paths: none - no `interr`/`swi`, no netnode access.
- Evidence: `zerg-work\procs-body-w28\decomp\pic16\dll_0x130006840_130006840.c`,
  `dll_0x130005790_130005790.c`, `logs\pic16-pass1.log`, `logs\pic16-pass2.log`,
  `logs\pic16-thunks.txt`.

## sam8 - notifier FUN_1300030c0, chosen FUN_1300029d0 @ 0x1300029d0 (via thunk 0x1300029c0)

- Call site: notifier case 0x11 calls the thunk at 0x1300029c0; its bytes are
  `E9 0B 00 00 00` (`jmp 0x1300029d0`) followed by `CC` padding, so the real body is FUN_1300029d0.
- Prior coverage: w12 listed the target only as "thunk_FUN_1300029d0" among the case helpers and
  documented FUN_130002350; w15 documented FUN_130002b10. No behavior of FUN_1300029d0 was recorded.
- Behavior: the outctx finalizer for SAM8 condition-code operands. It calls outctx vtable +0x120,
  reads the opcode `u16` at ctx+0xf8, and for opcode 0x22 (or 0x21 with the byte at ctx+0xfc != -1)
  takes the condition code `cc = *(u8*)(ctx+0xfc)`. If cc > 0xf it looks the descriptor up in the
  table at `*(ctx+0x270)` (base +0x68, limit +0x6c, array +0x70, stride 0x10) and raises the UI
  internal error `callui(0x18, 2, "%a (%s): Internal error: bad condition code %i", &ea)` with the
  current EA `*(ctx+0xf0)`. Otherwise it prints the cc name from the 16-entry string table
  0x130005a60 ("F","LT","LE","ULE","OV","MI","EQ","C","T","GE","GT","UGT","NOV","PL","NE","NC")
  through vtable +0x30(..., 0x20), then ',' and ' '.
- Trailer: the flag bytes at ctx+0x109, ctx+0x131 and ctx+0x159 each trigger
  vtable +0x128(ctx, 0/1/2), with ',' and ' ' printed before kinds 1 and 2; the routine ends with
  vtable +0x78(ctx, -1).
- Offsets: ctx +0xf0 EA, +0xf8 opcode u16, +0xfc condition code, +0x270 processor handle; flags
  +0x109/+0x131/+0x159; vtable slots +0x18, +0x30, +0x58, +0x78, +0x120, +0x128.
- Trap paths: no `interr`/`swi`; the bad-condition-code path is the callui internal-error dialog
  (format string at 0x130005a10), not a processor trap.
- Evidence: `zerg-work\procs-body-w28\decomp\sam8\dll_0x1300029d0_1300029d0.c`,
  `dll_0x1300029c0_1300029c0.c` (thunk view), `dll_0x1300030c0_1300030c0.c`,
  `logs\sam8-pass1.log`, `logs\sam8-pass2.log`, `logs\sam8-pass3.log`, `logs\sam8-thunks.txt`.

## Cross-checks and summary

- One new callee per module, all six decompiled from the module's own notifier: tms32028
  FUN_1300062e0 (case 0xb), tms32054 FUN_130005bc0 (case 0x56), tms320c3 FUN_130001ca0 (case 10),
  m740 FUN_130003660 (case 0x5e), pic16 FUN_130006840 (case 0x5e), sam8 FUN_1300029d0 (case 0x11,
  through the 5-byte thunk at 0x1300029c0).
- Roles: three decode/analyze paths (tms32028 descriptor-driven analyzer, tms320c3 descriptor-table
  decoder, sam8 cc
  finalizer), one command-line option handler (tms32054), and two modmerge registrations (m740 and
  pic16, the same shared "Processor specific" implementation with different handler tables).
- Trap paths: only tms32054 FUN_130005bc0 traps (`interr(0x2860)` + `swi(3)`, or `swi(3)` alone
  under a debugger). The other five have none; sam8's bad-condition-code path is a callui dialog.
- Netnode use: tms32028 writes supval tag 0x152 (EA+1); tms32054 reads/writes tag 0x53 and altval
  tag 0x41; the four others use no netnode in the chosen callee.
- Each chosen address was grepped over all ida-re `*.md/*.txt/*.c/*.log` first; only m740's and sam8's
  appeared before, and only as dispatch-target lines in notifier decompiles/listings.
