# procs-body-w5 findings - init-chain bodies of six more processor modules

Worker: procs-body-w5. Scope: LPH[6] init bodies of tms320c6, st9, h8, i960, m16c, nec850
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w5\ghidra` (procs-body-w5), decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w5\decomp\<module>\`.

Method: each DLL imported with -noanalysis, then processed (analysis on) and probed with a private
LphChain.java (dumps LPH qwords 0-7, decompiles LPH[6] and its direct callees); vtables dumped with
DumpQwordsMulti.java and object sizes that the decompiler dropped read from the instruction stream
with DisasmRange.java. All addresses are image-base-relative (PE base 0x130000000).

## tms320c6 - LPH 0x130010860, LPH[6] = 0x130006d80 (FUN_130006d80)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0xa0 (`qalloc_or_throw(0xa0)`).
- Vtable: 0x13000db20 at +0; [0] = FUN_1300071e0 (notifier), [1] = FUN_130006ee0.
  Sub-vtable 0x13000db10 at +0x80 ([0]=FUN_130006fe0, [1]=FUN_130006ea0, then aliases the main vtable).
- Handles: +0x10/+0x18/+0x20 = get_ph/get_ash/get_eah. +0xd8 = &netnode field +0x78 (set in every
  module of this batch); [0x12] self pointer; u16 [+0x9a] = 1 (option word).
  Module data: set_module_data(&DAT_130010a60, obj).
- One level deeper - FUN_1300071e0 (vtable[0], notify switch): case 0
  `hook_event_listener(3, obj+0x80, &LPH, 0)` then `netnode_check(obj+0x78, "$ tms", 0, 1)`;
  case 5 migrates the legacy global netnode **"$ tms node"** (altvals tag 0x41) into "$ tms"
  supvals; cases 8/0x56 parse the **TMS6_SCALE_OFFSETS** cfgopt table and persist the u16 option
  word at supval tag 0x41 ("TMS6 specific options" help). Evidence:
  `decomp\tms320c6\fn_FUN_130006d80_130006d80.c`, `decomp\tms320c6\dll_0x1300071e0_1300071e0.c`.

## st9 - LPH 0x130012000, LPH[6] = 0x1300065a0 (FUN_1300065a0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x1250 (`MOV ECX,0x1250` in the listing; decompiler dropped the argument).
- Vtable: 0x13000f098 at +0; [0] = FUN_130006f80 (notifier), [1] = FUN_130006ab0.
  Sub-vtable 0x13000f048 at +0x80; neighbouring strings "decimal"/"hexadecimal".
- Handles: +0x10/+0x18/+0x20. +0xd8 = &netnode +0x78; [0x1c] self pointer;
  dword [+0x1244] = 1 (register print style), u16 [+0x1248] = 3.
  Module data: set_module_data(&DAT_130012140, obj).
- One level deeper - FUN_130006f80 (vtable[0], notify switch): case 0
  `netnode_check(obj+0x78, "$ st9", 0, 1)` and `register_custom_refinfo(&DAT_13000e9c8)` stored at
  +0x1240; case 4 prompts "Do you want to split the loaded file contents into 64K banks?" and
  rebuilds segments in 0x10000 chunks; case 8 is the **ST9 related options** dialog (general register
  print style decimal/hex/binary) written to +0x1244 and persisted at netnode supval tag 0x41.
  Evidence: `decomp\st9\fn_FUN_1300065a0_1300065a0.c`, `decomp\st9\dll_0x130006f80_130006f80.c`.

## h8 - LPH 0x130017000, LPH[6] = 0x13000d610 (FUN_13000d610)

- Gate: `CMP EDX,0x59; JNZ` -> `return 0`.
- Object size: 0xe8 (`MOV ECX,0xe8` in the listing).
- Vtable: 0x1300147c8 at +0; [0] = FUN_13000dd40 (notifier), [1] = FUN_13000d850 (deleting
  destructor: remove_event_listener + qfree). Sub-vtable 0x130014778 at +0x80.
- Handles: +0x10/+0x18/+0x20. +0xd8 = &netnode +0x78; dword [+0xd0] = 0; dword [+0xe0] = 0xff0000
  (option/support mask); u16 [+0xe4] = 0. Module data: set_module_data(&DAT_130017140, obj).
- One level deeper - FUN_13000dd40 (vtable[0], notify switch): case 0
  `netnode_check(obj+0x78, "$ h8", 0, 1)` + setinf_flag(3,0x20,1); cases 4/8 select the ioport
  device from **h8.cfg** and persist it in "$ h8"; case 3 installs one of three opcode/format tables
  (PTR_DAT_130013dd0 / 130013c40 / 1300139e0) into the processor handle; case 0x56 matches the
  processor name and traps `interr(0x2860)` (or swi(3) under a debugger) on exhaustion; case 0x60
  converts event supvals. Evidence: `decomp\h8\fn_FUN_13000d610_13000d610.c`,
  `decomp\h8\dll_0x13000dd40_13000dd40.c`.

## i960 - LPH 0x13000b000, LPH[6] = 0x130002720 (FUN_130002720)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0xad0 (`MOV ECX,0xad0` in the listing).
- Vtable: 0x130008c08 at +0; [0] = FUN_1300031f0 (notifier), [1] = FUN_130002960 (deleting
  destructor). Sub-vtable 0x130008bb8 at +0x80. Vtable-adjacent string: "HELP\nIntel 960
  specifications...".
- Handles: +0x10/+0x18/+0x20. +0xd8 = &netnode +0x78; sentinels -1 at +0x68/+0x78;
  qword [+0xac0] = 0. Module data: set_module_data(&DAT_13000b140, obj).
- One level deeper - FUN_1300031f0 (vtable[0], notify switch): cases 0/0x5f
  `netnode_check(obj+0x78, "$ i960", 0, 1)`; case 4 device setup (FUN_130002d30/FUN_130003d10);
  case 8 is the **Intel 960 specific options** dialog ("Choose device name" from I960.CFG,
  I960_STRICT) with the strict flag kept as u16 [+0xe8] and persisted at supval tag 0x41;
  case 0x60 converts two event supval triples (tags 0x53 and 0x241). Evidence:
  `decomp\i960\fn_FUN_130002720_130002720.c`, `decomp\i960\dll_0x1300031f0_1300031f0.c`.

## m16c - LPH 0x130024330, LPH[6] = 0x130010950 (FUN_130010950)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x218 (`qalloc_or_throw(0x218)`; memset 0x103 bytes at +0xe9).
- Vtable: 0x130017138 at +0; [0] = FUN_130011050 (notifier), [1] = FUN_130010c90; the bytes right
  after slot 1 are **"$ m16c"** and "SFR". Sub-vtable 0x1300170e8 at +0x80.
- Handles: +0x10/+0x18/+0x20. +0xd8 = &netnode +0x78; sentinel -1 at [+0x1f0]; dword [+0x1ec] = 0;
  u16 [+0x214] = 0. Module data: set_module_data(&DAT_130024480, obj).
- One level deeper - FUN_130011050 (vtable[0], notify switch): case 0
  `netnode_check(obj+0x78, "$ m16c", 0, 1)`, registers a custom data type and format
  (&DAT_130016ab0 / &DAT_130016b10) and stores their ids at +0x1f0/+0x1f4, attaching the format to
  the type; case 4 selects the device (m16c.cfg via choose_ioport_device2 over the +0xe8 buffer)
  and creates the **SFR** segment if absent ("Failed creating SFR segment" on failure); case 2 maps
  device index 0-6 into +0x1ec and traps `interr(0x285f)` otherwise; case 0x22/0x23 recognise
  specific opcode ranges. Evidence: `decomp\m16c\fn_FUN_130010950_130010950.c`,
  `decomp\m16c\dll_0x130011050_130011050.c`.

## nec850 - LPH 0x130021100, LPH[6] = 0x1300093b0 (FUN_1300093b0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x110 (`qalloc_or_throw(0x110)`).
- Vtable: 0x13001c540 at +0; [0] = FUN_130009dc0 (notifier), [1] = FUN_130009550.
  Sub-vtable 0x13001c530 at +0x80 (its [2] aliases the main vtable at +0x10 - an interior view;
  neighbouring string "HELP\nV850 specifications...").
- Handles: +0x10/+0x18/+0x20. +0xd8 = &netnode +0x78; -1 at [0x13]-[0x16] (+0x98..+0xb0);
  u16 [+0xb8] = 1; dword [+0xbc] = 0; u16 [+0x100] = 0xffff; dword [+0x104] = 0xffffffff;
  dword [+0x108] = 2; byte [+0x10c] = 0.
  Module data: set_module_data(&DAT_130021480, obj).
- One level deeper - FUN_130009dc0 (vtable[0], notify switch, >1000 lines): case 0
  `netnode_check(obj+0x78, "$ prog pointers", 0, 1)` and
  `hook_event_listener(3, obj+0x80, &LPH, 0)`; it then dispatches the whole processor event
  space - sreg pairs 0x84/0x85/0x87 at +0xa0/+0xa8/+0xb0 (get_sreg/set_sreg), segment and
  fixup events (0x3e9/0x3ef/0x3f0/0x7d1/0x7d4/0x7d9-0x7e0), assembler/out events (0xbb9-0xbc7)
  and the 0x60 supval conversion. Evidence: `decomp\nec850\fn_FUN_1300093b0_1300093b0.c`,
  `decomp\nec850\dll_0x130009dc0_130009dc0.c`.

## Cross-checks and summary

- LPH[6] read from the tables themselves for all six (this batch): tms320c6 0x130006d80,
  st9 0x1300065a0, h8 0x13000d610, i960 0x130002720, m16c 0x130010950, nec850 0x1300093b0.
- ALL SIX gate on `param_2 == 0x59` - six more distinct ISAs: H8, i960, M16C, NEC850 (V850),
  ST9, TMS320C6. Combined with the earlier waves this is 19 distinct processor modules/ISAs
  sharing the selector, further confirming F369's reading that 0x59 is a mode/phase selector,
  not a processor id.
- State-object sizes: tms320c6 0xa0, h8 0xe8, nec850 0x110, m16c 0x218, i960 0xad0, st9 0x1250.
- Uniform shape: qalloc_or_throw + get_ph/get_ash/get_eah at +0x10/+0x18/+0x20, main vtable at +0,
  a second vtable at +0x80, a netnode at +0x78 with its own address stored at +0xd8, -1 sentinels,
  and set_module_data(&module_data, obj) in all six. The netnode namespaces exposed by the
  notifiers: "$ tms" (tms320c6), "$ st9", "$ h8", "$ i960", "$ m16c", "$ prog pointers" (nec850).
