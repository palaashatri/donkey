# procs-body-w10 findings - init-chain bodies of six more processor modules

Worker: procs-body-w10. Scope: LPH[6] init bodies of **st7, st20, st9 (deeper), unsp, xa, z8**
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w10\ghidra-<module>` (one per module), decompiled output under
`...\procs-body-w10\decomp\<module>\`, run logs under `...\procs-body-w10\logs\`. All addresses are
image-base-relative (PE base 0x130000000).

Method: each DLL imported with `-noanalysis`, analyzed once, LPH[6] read from the LPH table with
DumpQwords.java (index 6), the init decompiled with DecompileSelected.java, instruction listing of the
allocation site dumped with DumpFunc.java (object size), vtable slots dumped, the slot-[0] notifier
decompiled, and one distinctive callee per module decompiled. LPH[0]/[1]/[2] re-reads agree with the
descriptors in F360/F367 for all six modules (LPH[0] low dword 0x384; flags 0xa/0x1e/0x2a/0x40/0x8051/0x11).

## st7 - LPH 0x13000a000, LPH[6] = 0x130002690 (FUN_130002690)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xe8** (`MOV ECX,0xe8` before the allocator call), constructed inline.
- Vtable: **0x130007920** at +0; [0] = FUN_130002d80 (notifier), [1] = FUN_130002920, [2] = the inline
  name "$ st7". Sub-table at +0x80 = 0x1300077f8.
- Module data: `set_module_data(&DAT_13000a140, obj)` (LPH+0x140).
- Notifier FUN_130002d80: case 0 `netnode_check(obj+0x78, "$ st7", 0, 1)` + `setinf_flag(3,0x20,1)`;
  case 1 closes the ioport sub-object and `clr_module_data`; case 4 ioport device select, persists the
  device string with `netnode_supset(node,-1,...,0x53)` and marks 0x600/0x200 items for deletion before
  `create_data`; case 5/0x56 restore supstr tag 0x53; case 8 options dialog; case 0x60 event conversion
  via `cvt64_node_supval_for_event`; case 0x5f re-opens the netnode.
- One level deeper - **FUN_130002990**: ioport config loader. Bails when the device string is "NONE";
  asks the sub-object vtable +0x48 for the cfg name into a 0x104 buffer, clears +0x40, enables IO via
  +0x10, calls `read_ioports(obj+0x20, obj+0x08, cfg, &PTR_FUN_1300077e8)`, then walks the 0x58-byte
  ioport records calling vtable +0x20(port, name, comment) per entry.
  Evidence: `decomp\st7\dll_0x130002690*.c`, `dll_0x130002d80*.c`, `dll_0x130002990*.c`, `logs\st7-*.log`.

## st20 - LPH 0x130009000, LPH[6] = 0x1300019c0 (FUN_1300019c0)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xe8** (`MOV ECX,0xe8`), constructed inline.
- Vtable: **0x130007258** at +0; [0] = FUN_130002070 (notifier), [1] = FUN_130001c50, [2] = "$ st20".
  Sub-table at +0x80 = 0x130007130.
- Module data: `set_module_data(&DAT_130009140, obj)` (LPH+0x140).
- Notifier FUN_130002070: case 0/0x5f `netnode_check(obj+0x78, "$ st20", 0, 1)`; case 1
  `clr_module_data`; case 2 stores the processor subtype at +0xe0 and, for subtype 1, points
  `*(obj+0x10)+0x60` at DAT_130006dd0; case 5 pushes supstr tag 0x53 and deletes altval 0; case 8
  `choose_ioport_device(obj+0x88, "st20.cfg", 0)`, persists the device string, reloads config; case 0x56
  matches the processor name from `getinf_buf(1)` against the table at `*(obj+0x10)+0x18` (traps
  `interr(0x2860)` when exhausted); case 0x60 event conversion.
- One level deeper - **FUN_1300014d0** (case 0xb): operand analyzer. Takes the u16 opcode from
  `param_2+3` (= +0x18), bounds-checks it against the descriptor table at proc+0x10 (+0x68 base,
  +0x6c limit, +0x70 array, 0x10-byte records), derives the flag byte +0xe4 from descriptor bits,
  emits operands through FUN_130001300 for bits 8 and 4, and when the flag stays set emits
  `add_cref(target, target + u16@+0x1a, 0x15)`.
  Evidence: `decomp\st20\dll_0x1300019c0*.c`, `dll_0x130002070*.c`, `dll_0x1300014d0*.c`, `logs\st20-*.log`.

## st9 - LPH 0x130012000, LPH[6] = 0x1300065a0 (FUN_1300065a0) - deeper re-read

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x1250** (`MOV ECX,0x1250`), constructed inline - reconfirms F435's largest-so-far
  size for st9 (since superseded by ia 0x15e8, F441).
- Vtable: **0x13000f098** at +0; [0] = FUN_130006f80 (notifier), [1] = FUN_130006ab0, [2] = "decimal"
  (the register print style names). Sub-table at +0x80 = 0x13000f048. Object extras: self pointer at
  +0xe0, dword +0x1244 = 1, u16 +0x1248 = 3.
- Module data: `set_module_data(&DAT_130012140, obj)` (LPH+0x140).
- Notifier FUN_130006f80: case 0 `setinf_flag(3,0x20,1)`, `netnode_check(obj+0x78, "$ st9", 0, 1)`,
  `register_custom_refinfo(&DAT_13000e9c8)` stored at +0x1240; case 1 unregisters the refinfo and
  `clr_module_data`; case 4 offers "Do you want to split the loaded file contents into 64K banks?"
  and splits the first segment into 0x10000-byte segments; case 8 HELP text (decimal/hex/binary
  general-register print style) persisted at supval tag 0x41; case 0x60 event conversion over tags
  0x53 and 0x241.
- One level deeper - **FUN_1300079e0**: applies the print style. Validates the word at +0x1244
  (traps `interr(0x275f)` on an impossible combination), prints "General register print style: %s",
  copies 0x1138 bytes of the default register table PTR_DAT_13000c980 to +0xe8, rebuilds up to 0xff
  register names ("R%d" / "R0x%X" / "R<8 bits>b") into the 0x18-byte-entry vector at +0x1220, then
  installs the table with `*(ph+0x38) = obj+0xe8` - i.e. the custom register-name table seen in
  registers (the F435 "register print style" statement, now resolved to its writer).
  Evidence: `decomp\st9\dll_0x1300065a0*.c`, `dll_0x130006f80*.c`, `dll_0x1300079e0*.c`, `logs\st9-*.log`.

## unsp - LPH 0x130007000, LPH[6] = 0x130002700 (FUN_130002700)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x80** (`qalloc_or_throw(0x80)`), constructed inline.
- Vtable: **0x130004fa0** at +0; [0] = FUN_130002840 (notifier), [1] = FUN_1300027e0, [2] = 0.
- **Deviation**: no `set_module_data` - the init returns the object directly (joins S390/i860/ia/m65/
  tms320c1/c5), and the notifier has **no netnode at all**.
- Notifier FUN_130002840: only cases 10, 0xb, 0xc, 0xd, 0xe, 0x11, 0x13 - case 0x11 calls
  FUN_130001fc0 on the instruction pointer, case 0xd the out_insn printer (below); everything else
  returns 0.
- One level deeper - **FUN_1300024f0** (case 0xd): out_insn line printer. Emits "end of file" when the
  address-space text field `*(ash+0x28)` is empty; else vtable +0x98, copies 0x1b bytes from ash+0x28,
  appends `get_ea_name(getinf(0x10))` through +0x58/+0x30, and terminates with +0x78(-1).
  Evidence: `decomp\unsp\dll_0x130002700*.c`, `dll_0x130002840*.c`, `dll_0x1300024f0*.c`, `logs\unsp-*.log`.

## xa - LPH 0x130010000, LPH[6] = 0x130007910 (FUN_130007910)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x80** (`qalloc_or_throw(0x80)`), constructed inline.
- Vtable: **0x13000d9c8** at +0; [0] = FUN_130007bb0 (notifier), [1] = FUN_1300079f0, [2] = "CODE".
- **Deviation**: no `set_module_data` (returns the object) and no netnode in the notifier.
- Notifier FUN_130007bb0: case 0 `setinf_flag(3,0x20,0)`; case 2 stores a config word at +0x78;
  case 4 segment setup - first segment rebased, split into 64K "ROMxx"/"RAM%02x" segments, a 0x26-entry
  table of special addresses exported as entries/data with names and comments, INTMEM 0x2000000-
  0x2000400 created, default dataseg set, and 0x80000000 raised in inf 10 for file type 2; case 0xd the
  out_insn printer (below); case 0x19 sets sreg 0x26 from the INTMEM segment base.
- One level deeper - **FUN_130007620** (case 0xd): out_insn line printer, structurally identical to
  unsp's FUN_1300024f0 (same 0x1b-byte copy from ash+0x28, `getinf(0x10)`, get_ea_name, vtable
  +0x98/+0x30/+0x58/+0x78) with one XA extra: when `ash+4 & 0x200` is set it also prints the
  `ash+0x30` text before the name.
  Evidence: `decomp\xa\dll_0x130007910*.c`, `dll_0x130007bb0*.c`, `dll_0x130007620*.c`, `logs\xa-*.log`.

## z8 - LPH 0x13000a000, LPH[6] = 0x130002d80 (FUN_130002d80)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xf0** (`MOV ECX,0xf0`), constructed inline.
- Vtable: **0x1300082f8** at +0; [0] = FUN_130003950 (notifier), [1] = FUN_130003020, [2] = "Error in".
  Sub-table at +0x80 = 0x1300082a8. Object extras: +0xe8 = -1, byte +0xec = 0.
- Module data: `set_module_data(&DAT_13000a140, obj)` (LPH+0x140).
- Notifier FUN_130003950: case 0 `netnode_check(obj+0x78, "$ Zilog Z8", 0, 1)` + `setinf_flag(3,0x20,1)`;
  case 1 closes the sub-object and `clr_module_data`; case 4 sets inf 0x10/0xf (+0xc bias), walks a
  six-entry table creating data/offset/name/comment for special SFR addresses, and creates an INTMEM
  segment when +0xe0 == -1; case 5 restores supstr tag 0x53; case 8 options dialog; case 0x60 event
  conversion.
- One level deeper - **FUN_130003090** (called as `FUN_130003090(0x1000, 0, "INTMEM", 0, 0xc)`):
  segment creator. `find_free_chunk(0, size, 0xf)`, computes the end, `allocate_selector((start-base)>>4)`,
  fills a 0x100-byte segment_t-like record (class/name from the arguments, sreg byte param_5) seeded
  from _DAT_130008360/_UNK_130008368 pairs, then `add_segm_ex(&record, name, class, 3)`; returns
  start - base.
  Evidence: `decomp\z8\dll_0x130002d80*.c`, `dll_0x130003950*.c`, `dll_0x130003090*.c`, `logs\z8-*.log`.

## Cross-checks and summary

- LPH[6] read from the tables themselves: st7 0x130002690, st20 0x1300019c0, st9 0x1300065a0,
  unsp 0x130002700, xa 0x130007910, z8 0x130002d80.
- ALL SIX gate on `param_2 == 0x59`, extending F453's count from 42 to **48 processor modules** - the
  shared selector holds for six more distinct ISAs (ST7, ST20, ST9, UNSP, XA, Z8).
- State-object sizes: unsp 0x80, xa 0x80, st7 0xe8, st20 0xe8, z8 0xf0, st9 0x1250 (reconfirmed).
  The procs range stays 0x80 (S390/i860/m65/unsp/xa) .. 0x15e8 (ia).
- Netnode namespaces from the slot-[0] notifiers: "$ st7", "$ st20", "$ st9", "$ Zilog Z8".
  **unsp and xa have no netnode at all**, and both (with no `set_module_data`) join the "object
  returned directly" deviation set (S390, i860, ia, m65, tms320c1, tms320c5).
- `set_module_data` module-data globals: st7/st9/z8 LPH+0x140, st20 LPH+0x140; unsp/xa none.
- Recurring level-2 shapes: the ioport config loader (st7), the descriptor-table operand analyzer
  (st20), the register-name table writer (st9), the out_insn line printer (unsp and xa - nearly
  identical code, XA adds the 0x200-flag extra text), and the segment creator (z8).
