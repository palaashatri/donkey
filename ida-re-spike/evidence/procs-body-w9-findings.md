# procs-body-w9 findings - init-chain bodies of six more processor modules

Worker: procs-body-w9. Scope: LPH[6] init bodies of **tms32028, tms32054, tms320c1, tms320c3, tms320c5, spc700**
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w9\ghidra-<module>` (one per module), decompiled output under
`...\procs-body-w9\decomp\<module>\`, run logs under `...\procs-body-w9\logs\`. All addresses are
image-base-relative (PE base 0x130000000).

Method: each DLL imported with `-noanalysis`, then analyzed, LPH[6] read from the LPH table with
DumpQwords.java (index 6), decompiled with DecompileSelected.java, vtable slots dumped, the slot-[0]
notifier decompiled, and one distinctive callee per module decompiled. LPH[0]/LPH[1] re-reads agree with
the descriptors in F361/F359 for all six modules (LPH[0] low dword 0x384; flags 0x41/0x22/0x36/0x2e/4/0x43).

## tms32028 - LPH 0x13001e000, LPH[6] = 0x13000a3d0 (FUN_13000a3d0)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x140** (`qalloc_or_throw(0x140)`), constructed inline by FUN_13000a550.
- Vtable: **0x13001a528** at +0 (set by the ctor); [0] = FUN_13000b010 (notifier), [1] = FUN_13000a980,
  [2..] the "HELP\nTMS320C28x specific options..." text. Sub-tables +0x80 = 0x13001a4c8,
  +0xe0 = 0x13001a518; self pointer +0xf0; dword +0xfc = 3.
- Module data: `set_module_data(&DAT_13001e1f0, obj)` (LPH+0x1f0).
- Notifier FUN_13000b010: case 0 `hook_event_listener(3, obj+0xe0, &LPH, 0)` +
  `netnode_check(obj+0x78, "$ tms320c28x", 0, 1)`; case 1 unhooks and `clr_module_data`; case 4
  `read_ioports(obj+0xa0, obj+0x88, "tms32028.cfg", 0)`, persists the option word, then sets default
  sregs 0x40/0x41/0x3f from it; case 8 options dialog (IO / OBJMODE / AMODE / device name, saved to
  supval tag 0x41); case 0x56 processor-name match, restoring the option word with
  `netnode_altval(node, -1, 0x41)`; case 0x60 event conversion over tags 0x53 and 0x241; case 0x5f re-opens
  the netnode.
- One level deeper - **FUN_13000bf00** (called from case 4): takes the u16 option word at obj+0xfc and
  writes it as an 8-byte value with `netnode_supset(node, -1, &word, 8, 0x41)` into `$ tms320c28x` - the
  same tag the case-0x56 restore reads.
  Evidence: `decomp\tms32028\dll_0x13000a3d0*.c`, `dll_0x13000a550*.c`, `dll_0x13000b010*.c`,
  `dll_0x13000bf00*.c`, `logs\tms32028-*.log`.

## tms32054 - LPH 0x13000e000, LPH[6] = 0x130005390 (FUN_130005390)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xf0** (`MOV ECX,0xf0` at 0x13000539f; the decompiler drops the size argument).
- Vtable: **0x13000b2c8** at +0; [0] = FUN_130005e00 (notifier), [1] = FUN_130005630. Sub-table
  +0x80 = 0x13000b278 ([0] = FUN_130005590). Object fields: +0x78 = -1, +0xd8 = obj+0x78, +0xe8 = 3.
- Module data: `set_module_data(&DAT_13000e140, obj)` (LPH+0x140).
- Notifier FUN_130005e00: case 0 `netnode_check(obj+0x78, "$ tms320c54", 0, 1)` and seeds +0xe0 from
  altval tag 0x41; case 2 selects the device from table DAT_13000b0b8 (`interr: setprc` path on failure);
  case 4 `read_ioports(obj+0xa0, obj+0x88, "tms320c54.cfg")`, clears sregs 0x2d..0x31 and derives sreg
  0x2d from the CODE segment word; case 8 options dialog (IO / MMR / device / data-segment address);
  case 0xba stores the 8-byte data-segment address at supval 0 tag 0x41; case 0x60 event conversion over
  tags 0x53 and 0x241.
- One level deeper - **FUN_130006da0**: persists the u16 IO/MMR option word at obj+0xe8 as an 8-byte
  `netnode_supset(node, -1, &word, 8, 0x41)` value in `$ tms320c54`.
  Evidence: `decomp\tms32054\dll_0x130005390*.c`, `dll_0x130005e00*.c`, `dll_0x130006da0*.c`,
  `logs\tms32054-*.log`.

## tms320c1 - LPH 0x130006000, LPH[6] = 0x130002290 (FUN_130002290)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x88** (`qalloc_or_throw(0x88)`).
- Vtable: **0x130004890** at +0; [0] = FUN_1300023d0 (notifier), [1] = FUN_130002370; [2] packs the two
  strings "dp0"/"dp1".
- **Deviation**: no `set_module_data` - the init just returns the object (joins S390/i860/ia/m65), and the
  notifier opens **no netnode** at all.
- Notifier FUN_1300023d0: case 0 `setinf_flag(3,0x20,1)`; case 4 `find_free_chunk(0,0x100,0xf)` then two
  0x80-byte segments with `allocate_selector` + `add_segm_ex`, named "dp0"/"dp1", selectors stored at
  obj+0x78/+0x80; cases 0xb/0xd/0xe/0x11/0x13 the usual operand helpers.
- One level deeper - **FUN_130001c60** (case 0xb): operand/cref builder. Reads the u16 opcode at
  param_2+0x18, indexes the instruction descriptor table hanging off proc+0x10 (+0x68 base, +0x6c limit,
  +0x70 array, 0x10-byte records), then for each set flag bit validates the operand at param_2+0x28/+0x50/
  +0x78 with FUN_130001dc0; if every check passes it emits
  `add_cref(target_ea, target_ea + u16_at_+0x1a, 0x15)`, and bit 0xe records `remember_problem(6, ea, 0)`.
  Evidence: `decomp\tms320c1\dll_0x130002290*.c`, `dll_0x1300023d0*.c`, `dll_0x130001c60*.c`,
  `logs\tms320c1-*.log`.

## tms320c3 - LPH 0x130019000, LPH[6] = 0x130003790 (FUN_130003790)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xf8** (`MOV ECX,0xf8` at 0x13000379f; decompiler drops the argument).
- Vtable: **0x130016d58** at +0; [0] = FUN_130004200 (notifier), [1] = FUN_130003a30; [2..] the strings
  "real_vc_errors = %d \n", "$ tms320c3x" and IEEE constants 0x3f800000/1.0/2.0/-1.0. Sub-table
  +0x80 = 0x130016d08 ([0] = FUN_130003990).
- Module data: `set_module_data(&DAT_130019150, obj)` (LPH+0x150).
- Notifier FUN_130004200: case 0 `netnode_check(obj+0x78, "$ tms320c3x", 0, 1)` + FUN_130001fd0; case 4
  gates on FUN_130003d30 and then names the first segment (DAT_130016340), clears sregs 0x1b..0x1d on the
  first two segments and calls FUN_130004db0(proc, 7); case 5/0x56 restores supstr tag 0x53; case 0x60
  event conversion (one tag, 0x53); case 0x5f re-opens the netnode.
- One level deeper - **FUN_130003d30**: `getinf(5)` (file type) gate - returns true only for ftypes
  **2, 5, 6, 0xd** (`ft==2 || ((ft-5)&~9)==0 && ft!=0xe`), deciding whether case 4 does its first-segment
  setup.
  Evidence: `decomp\tms320c3\dll_0x130003790*.c`, `dll_0x130004200*.c`, `dll_0x130003d30*.c`,
  `logs\tms320c3-*.log`.

## tms320c5 - LPH 0x13000b000, LPH[6] = 0x130003940 (FUN_130003940)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x88** (`qalloc_or_throw(0x88)`).
- Vtable: **0x130008cc0** at +0; [0] = FUN_130003a90 (notifier), [1] = FUN_130003a30; [2..] "CODE",
  "cseg", "dseg", "TMSFIX".
- **Deviation**: no `set_module_data` (returns the object directly) and no netnode in the notifier.
- Notifier FUN_130003a90: case 2 stores the device index at obj+0x78; case 4 sets the first segment's
  inf fields, class "CODE"/name "cseg" (or creates a 0x10000-byte "dseg" chunk), sets sreg 0xc/0xd,
  materializes the device register names from tables DAT_130007db0 / DAT_1300088d0, and reads the
  `TMSFIX` environment variable into obj+0x7c; case 0x56 processor-name match; case 5 raises inf flag
  0x40.
- One level deeper - **FUN_130002c70** (case 0xd): output-line helper. Bails with "end of file" when the
  address-space text field *(ash+0x28) is empty; otherwise calls vtable +0x98, copies 0x1b bytes from
  ash+0x28, appends `get_ea_name(getinf(0x10))` through +0x58/+0x30, and terminates with +0x78(-1).
  Evidence: `decomp\tms320c5\dll_0x130003940*.c`, `dll_0x130003a90*.c`, `dll_0x130002c70*.c`,
  `logs\tms320c5-*.log`.

## spc700 - LPH 0x13000b000, LPH[6] = 0x1300027e0 (FUN_1300027e0)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xf0** (`MOV ECX,0xf0` at 0x1300027ef; decompiler drops the argument).
- Vtable: **0x130008390** at +0; [0] = FUN_130002ec0 (notifier), [1] = FUN_130002ad0; [2..] the
  "DSPRegisters" type name and the "DSP Registers {V0V0 = 0x..." format text. Sub-table
  +0x80 = 0x130008340 ([0] = FUN_130002a90); self pointer +0xe0; byte +0xe8.
- Module data: `set_module_data(&DAT_13000b140, obj)` (LPH+0x140).
- Notifier FUN_130002ec0: case 0/0x5f `netnode_check(obj+0x78, "$ spc700", 0, 1)`; case 4 reads the
  device name from the netnode hash (`"device"`, default "spc700"), stores it, `netnode_supset` tag
  0x53, loads the ioport config, parses and saves the 128-entry `DSPRegisters` enum type when absent,
  and zeroes sregs 8/9; case 0x60 event conversion (tag 0x53); cases 0x22/0x23/0x24/0x26 classify DSP
  register operands.
- One level deeper - **FUN_130002b40** (the +0x80 config loader): skips everything when the device
  string is "NONE"; asks the sub-object vtable +0x48 for the cfg file name into a 0x104 buffer, clears
  +0x40, enables IO via +0x10, calls `read_ioports(obj+0xa0, obj+0x88, cfg, &PTR_FUN_130008208)`, then
  walks the 0x58-byte ioport records calling vtable +0x20(port, name, module) per entry.
  Evidence: `decomp\spc700\dll_0x1300027e0*.c`, `dll_0x130002ec0*.c`, `dll_0x130002b40*.c`,
  `logs\spc700-*.log`.

## Cross-checks and summary

- LPH[6] read from the tables themselves: tms32028 0x13000a3d0, tms32054 0x130005390,
  tms320c1 0x130002290, tms320c3 0x130003790, tms320c5 0x130003940, spc700 0x1300027e0.
- ALL SIX gate on `param_2 == 0x59`, extending F450's count from 36 to **42 processor modules** - the
  shared selector holds for six more distinct ISAs (TMS320C28x, C54x, C1x, C3x, C5x, SPC700).
- State-object sizes: tms320c1 0x88, tms320c5 0x88, tms32054 0xf0, spc700 0xf0, tms320c3 0xf8,
  tms32028 0x140. The procs range stays 0x80 (S390/i860/m65) .. 0x15e8 (ia).
- Netnode namespaces from the slot-[0] notifiers: "$ tms320c28x", "$ tms320c54", "$ tms320c3x",
  "$ spc700". **tms320c1 and tms320c5 have no netnode at all**, and both (with no `set_module_data`)
  join the "object returned directly" deviation set.
- `set_module_data` module-data globals: tms32054/spc700 LPH+0x140, tms320c3 LPH+0x150,
  tms32028 LPH+0x1f0; tms320c1/tms320c5 none - confirming again (F450) that no fixed LPH offset exists.
