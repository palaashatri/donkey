# procs-body-w12 findings - init-chain bodies of six more processor modules

Worker: procs-body-w12. Scope: LPH[6] init bodies of **h8, i960, m32r** (deeper re-reads) and
**oakdsp, pic16, sam8** (first bodies) under `C:\Program Files\IDA Professional 9.3\procs\`.
Private Ghidra 12.2 projects: `C:\Users\palaa\code\zerg-work\procs-body-w12\ghidra-<module>`,
decompiled output under `...\procs-body-w12\decomp\<module>\`, run logs under `...\procs-body-w12\logs\`.
All addresses are image-base-relative (PE base 0x130000000).

Method: each DLL imported with `-noanalysis`, analyzed once, LPH[6] read from the LPH table with
DumpQwords.java (index 6), init decompiled with DecompileSelected.java, allocation size read from
`MOV ECX,<size>` in the listing (DumpFunc.java), main vtable dumped (DumpQwords.java), slot-[0]
notifier decompiled, and one distinctive callee decompiled. LPH[0]/[1]/[2] re-reads agree with
F357/F358/F366/F367 (h8 flags 0x15; i960 0x20; m32r 0x25; oakdsp 0x31, LPH[2] 0x10/0x10; pic16 0x45,
LPH[2] 0x10/8; sam8 LPH[0] high 0x8020).

## h8 (deeper) - LPH 0x130017000, LPH[6] = 0x13000d610 (FUN_13000d610)

- Gate: `CMP EDX,0x59; JNZ` -> return 0. Object size: **0xe8** (`MOV ECX,0xe8`), constructed inline.
- Vtable: **0x1300147c8** at +0; [0] = FUN_13000dd40 (notifier), [1] = FUN_13000d850. Sub-table
  0x130014778 at +0x80. Module data: `set_module_data(&DAT_130017140, obj)` (LPH+0x140).
- Notifier FUN_13000dd40 re-read: `netnode_check(+0x78,"$ h8",0,1)` + `setinf_flag(3,0x20,1)` on
  case 0; h8.cfg ioport select persisted at supval 0x53 (cases 4/8); case 3 installs one of three
  opcode/format tables (0x130013dd0 / 0x130013c40 / 0x1300139e0) into proc+0x10+0x38; case 0x60
  event conversion.
- One level deeper - **FUN_13000eab0** (device-index applier, called from cases 2 and 0x56): reads
  the u16 device word from table `&DAT_130014428 + index*2` into obj+0xe0; when the high nibble is
  set and bit 8 clear it ORs 4 into the processor flags dword (proc+0x10)+8; when bit 3 is set it
  ORs 1 and forces +0x48 = 0x30, +0x4c = 4.
  Evidence: `decomp\h8\dll_0x13000d610_13000d610.c`, `dll_0x13000dd40_13000dd40.c`,
  `dll_0x13000eab0_13000eab0.c`, `logs\h8-*.log`.

## i960 (deeper) - LPH 0x13000b000, LPH[6] = 0x130002720 (FUN_130002720)

- Gate: `CMP EDX,0x59; JNZ` -> return 0. Object size: **0xad0** (`MOV ECX,0xad0`), inline.
- Vtable: **0x130008c08** at +0; [0] = FUN_1300031f0 (notifier), [1] = FUN_130002960. Sub-table
  0x130008bb8 at +0x80. Module data: `set_module_data(&DAT_13000b140, obj)` (LPH+0x140).
- Notifier FUN_1300031f0 re-read: cases 0/0x5f `netnode_check(+0x78,"$ i960",0,1)`; case 8 the
  "Intel 960 specific options" dialog (I960.CFG device list, I960_STRICT) with the strict u16 kept
  at +0xe8 and persisted at supval 0x41; case 5 restores the device from supstr 0x53 and deletes
  the altval; case 0x60 converts two event supvals (0x53, 0x241).
- One level deeper - **FUN_130003d10** (case 4 device setup): persists the strict u16 +0xe8 as an
  8-byte netnode supval at tag 0x41 on the module netnode (+0x78).
  Evidence: `decomp\i960\dll_0x130002720_130002720.c`, `dll_0x1300031f0_1300031f0.c`,
  `dll_0x130003d10_130003d10.c`, `logs\i960-*.log`.

## m32r (deeper) - LPH 0x13000c000, LPH[6] = 0x130003420 (FUN_130003420)

- Gate: `CMP EDX,0x59; JNZ` -> return 0. Object size: **0xf8** (`MOV ECX,0xf8`), inline.
- Vtable: **0x1300096c0** at +0; [0] = FUN_130003d00 (notifier), [1] = FUN_130003710. Sub-table
  0x130009670 at +0x80. Module data: `set_module_data(&DAT_13000c140, obj)` (LPH+0x140).
- Notifier FUN_130003d00 re-read: `netnode_check(+0x78,"$ m32r",0,1)`; m32r.cfg device select
  persisted at supval 0x53; case 8 the "m32r related options" dialog (synthetic instructions,
  register aliases) persisting the option dword at altval 0x41 and swapping the format table
  (0x1300090a0 / 0x130008ec0) into proc+0x10+0x38; case 0x60 event conversion (0x53, 0x241).
- One level deeper - **FUN_130003780** (sub-object +0x80 config loader, called from case 4 and the
  restore path with mode 7/0): bails on device "NONE"; fetches the cfg name through sub-vtable
  +0x48 into a 0x104 buffer, clears +0x40, enables IO via +0x10, calls
  `read_ioports(obj+0x20, obj+0x08, cfg, &PTR_FUN_130009538)`, then walks the 0x58-byte ioport
  records calling +0x20(port, name, comment) - the same shape as 78k0's loader (F458).
  Evidence: `decomp\m32r\dll_0x130003420_130003420.c`, `dll_0x130003d00_130003d00.c`,
  `dll_0x130003780_130003780.c`, `logs\m32r-*.log`.

## oakdsp - LPH 0x130012000, LPH[6] = 0x1300099f0 (FUN_1300099f0)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x108** (`MOV ECX,0x108`), constructed inline.
- Vtable: **0x13000f6f0** at +0; [0] = FUN_13000a200 (notifier), [1] = FUN_130009d00. Sub-table
  0x13000f6a0 at +0x80. Module data: **`set_module_data(&DAT_130017e88, obj)` - LPH+0x5e88**, not the
  usual LPH+0x140 (deviation; the global sits far past the descriptor block).
- Notifier FUN_13000a200: case 0 `netnode_check(+0x78,"$ oakdsp",0,1)` + FUN_1300088f0; case 1
  closes the +0xa0 sub-object and `clr_module_data(DAT_130017e88)`; case 2 pins the processor type
  at +0xf4 ("Sorry, processor type cannot be changed after loading"); case 4 ioport device select
  via choose_ioport_device2 over +0x88, applies it with FUN_13000aed0(...,6) and resets sregs
  0x2c..0x2e on the first two segments; case 8 options dialog via choose_ioport_device; case 0x56
  device-name match; case 0x5f netnode_check again; case 0x60 event conversion; case 99
  FUN_130008b10.
- One level deeper - **FUN_13000aed0** (device applier, cases 4/8/0x56): forwards to
  FUN_13000afc0(+0x80, device, mode), calls FUN_130009eb0, then walks the 0x58-byte ioport records
  at +0xa0: computes `get_name_ea(-1, name)` and, when it differs from base(+0xe8)+offset, renames
  the placeholder "..." and names/comments the real EA after the port.
  Evidence: `decomp\oakdsp\dll_0x1300099f0_1300099f0.c`, `dll_0x13000a200_13000a200.c`,
  `dll_0x13000aed0_13000aed0.c`, `logs\oakdsp-*.log`.

## pic16 - LPH 0x13000c000, LPH[6] = 0x130004480 (FUN_130004480)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x120** (`MOV ECX,0x120`), constructed inline. Layout deviation: the sub-table
  is at **+0x78** (0x1300097b8) and the netnode is at **+0xe0** (reached through the pointer at
  +0xd0), instead of the usual netnode +0x78 / sub-table +0x80.
- Vtable: **0x130009808** at +0; [0] = FUN_130005790 (notifier), [1] = FUN_1300047a0. Module data:
  `set_module_data(&DAT_13000c140, obj)` (LPH+0x140).
- Notifier FUN_130005790: cases 0/0x5f `netnode_check(+0xe0,"$ pic",0,1)` - the namespace is
  "$ pic", not "$ pic16"; case 4 creates a 0x10000 segment (find_free_chunk, FUN_130004840),
  selects the ioport device (choose_ioport_device2), persists it at supval 0x53 and refreshes;
  case 8 the "PIC specific options" dialog (`<~C~hoose device name:B:0::>`); case 0x56 device
  match then FUN_130006450; case 0x60 event conversion with two tags (0x53, 0x2241).
- One level deeper - **FUN_130006450** (device-index -> family selector): maps the index through
  `&DAT_130009388` into the family byte at +0xe8, then points +0x110 at "pic24.cfg", "pic30.cfg"
  or "pic33.cfg" (family 0/1/2); any other family traps `interr(0x2856)` or `swi(3)`.
  Evidence: `decomp\pic16\dll_0x130004480_130004480.c`, `dll_0x130005790_130005790.c`,
  `dll_0x130006450_130006450.c`, `logs\pic16-*.log`.

## sam8 - LPH 0x130007000, LPH[6] = 0x130002f80 (FUN_130002f80)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x80** (`qalloc_or_throw(0x80)`), constructed inline; only a zero byte at +0x78.
- Vtable: **0x130005f00** at +0; [0] = FUN_1300030c0 (notifier), [1] = FUN_130003060. **No
  sub-table, no netnode, and NO `set_module_data`** - the init simply returns the object (joins the
  deviation set S390, i860, ia, m65, tms320c1, tms320c5, unsp, xa).
- Notifier FUN_1300030c0: case 0 only `setinf_flag(3,0x20,0x130000001)`; case 4 creates the
  "code" segment at 0x10000 and the "meme" segment at 0x800000-0x810000 (add_segm_ex with
  allocate_selector, names from 0x130005f10 / 0x130005f18); case 0xb -> FUN_130002350;
  cases 0xc/0xd/0xe/0x11/0x13/0x14 dispatch to the instruction/operand helpers
  (FUN_130002e50, FUN_130002df0, FUN_130002ed0, thunk_FUN_1300029d0, thunk_FUN_130002b10,
  FUN_130002e70).
- One level deeper - **FUN_130002350** (case 0xb, operand analyzer): takes the u16 opcode from
  param_2+0x18, bounds-checks it against the descriptor table at proc+0x10 (+0x68 base, +0x6c
  limit, +0x70 array, 0x10-byte records) and reads the descriptor dword; sets the +0x78 flag from
  descriptor bit 0 (cleared for opcodes 0x21/0x22 with operand byte -1 or 8); emits operands via
  FUN_1300024b0 for descriptor bits 8/9/10 (forced, +0x28/+0x50/+0x78 slots) and bits 2/3/4
  (plain); `remember_problem(6, ea, 0)` on bit 0xe; when the flag stays set emits
  `add_cref(ea, ea + u16@+0x1a, 0x15)`.
  Evidence: `decomp\sam8\dll_0x130002f80_130002f80.c`, `dll_0x1300030c0_1300030c0.c`,
  `dll_0x130002350_130002350.c`, `logs\sam8-*.log`.

## Cross-checks and summary

- LPH[6] read from the tables: h8 0x13000d610, i960 0x130002720, m32r 0x130003420 (all three agree
  with F435/F447), oakdsp 0x1300099f0, pic16 0x130004480, sam8 0x130002f80.
- ALL SIX gate on `param_2 == 0x59` - **60 module sections now confirm the shared selector**
  (54 before; h8/i960/m32r are repeats), i.e. **57 distinct processor modules**.
- State-object sizes: h8 0xe8, i960 0xad0, m32r 0xf8, oakdsp 0x108, pic16 0x120, sam8 0x80.
- Notifiers: h8 FUN_13000dd40, i960 FUN_1300031f0, m32r FUN_130003d00, oakdsp FUN_13000a200,
  pic16 FUN_130005790, sam8 FUN_1300030c0.
- Netnode namespaces: "$ h8", "$ i960", "$ m32r", "$ oakdsp", "$ pic" (pic16 namespace);
  sam8 has none.
- Deviations recorded here: oakdsp module data at a global 0x5e88 past LPH (not +0x140); pic16
  netnode at +0xe0 and sub-table at +0x78; sam8 0x80-byte object with no netnode, no sub-table and
  no set_module_data.
