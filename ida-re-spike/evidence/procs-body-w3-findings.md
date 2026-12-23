# procs-body-w3 findings - deeper init-chain callees of six processor modules

Worker: procs-body-w3. Scope: z80, mips, arm, ppc, mc68k (procs\mc68k.dll), avr
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w3\ghidra\` (one project per DLL), decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w3\decomp\`.

Method: each DLL imported with -noanalysis, LPH[6] re-dumped from the descriptor table with
DumpQwords.java, then full analysis and decompilation with DecompileSelected.java by address.
Where the decompiler dropped an allocation-size constant, a private Probe.java disassembled the
first instructions of LPH[6]. All addresses are image-base-relative (PE base 0x130000000).

Common shape (extends F414): LPH[6] gates on `param_2 == 0x59` in all six, stores
get_ph/get_ash/get_eah at +0x10/+0x18/+0x20, writes a module vtable at +0 and publishes with
set_module_data. The deeper callee is vtable[0] (the notify dispatcher) in five modules and the
constructor in ARM; the notify dispatchers all switch on the event code and register the module's
options netnode.

## z80 - LPH 0x130010000, LPH[6] = FUN_130005770 (F412 recap; deeper callee only)

- Entry recap (new details): object size 0xF0 (`MOV ECX,0xf0; CALL 0x13000730e`), vtable
  0x13000dce8 at +0, second vtable 0x13000dbc0 at +0x80, self pointer obj+0x78 stored at +0xd8,
  -1 at +0x68/+0x78. Module data &DAT_130010140. (Corrects F412's handle naming: 0x13000730e is
  the allocator; get_ph/get_ash/get_eah are 0x13000737a/0x130007380/0x130007386.)
- ONE LEVEL DEEPER - FUN_130006160 (vtable[0] notify dispatcher): case 0/0x5F
  `netnode_check(param_1+0x78, "$ z80", 0, 1)`; case 1 `clr_module_data(0x130010140)`
  (the same handle the init publishes); case 2 FUN_130006cb0(param_1, *param_3);
  case 4 reads the processor name (FUN_130005f30) and `strcmp(name, "z180")`, switching the
  module to the Z180 subtarget via FUN_130005d00(param_1,2); case 5/0x56 option handling reading
  the processor name via getinf_buf(1,...) and walking the +0x18 sub-object's name list.
  High events 0x3e9/0x3ef/0x3f0/1000 dispatch to assembler/disassembler/analyzer helpers.
  Evidence: `decomp\dll_0x130005770_130005770.c`, `decomp\dll_0x130006160_130006160.c`.

## mips - LPH 0x130052010, LPH[6] = FUN_13001c8e0 (F391 recap; deeper callee only)

- Entry recap (new details): object size 0x278; vtable 0x1300451a0 at +0, second vtable
  0x130045190 at +0x80; self pointer at +0x90; dword +0x78 = 6 (not -1); u16 +0xbc = 0x75;
  -1 at +0x68/+0x98/+0x160.. and a long tail of -1 sentinels through +0x268. Module data
  &DAT_130052310.
- ONE LEVEL DEEPER - FUN_13001e4c0 (vtable[0] notify dispatcher): case 0
  `hook_event_listener(3, param_1+0x80, &LPH, 0)` + `netnode_check(param_1+0x98, "$ mips", 0, 1)`;
  case 1 unhooks and `clr_module_data(0x130052310)`; case 4 segment/option handling; case 0x7d1
  FUN_13001db40; case 0x3e9 disassembly address lookup FUN_130017df0; case 0x3ef/0x3f0
  assembler/disassembler (0x3f0 only when the mode dword at +0x78 is 1 or 2); case 0x7d2 reads
  the first segment's byte width (4 or 8 from +0x2b == 2) and traps with interr(0x27de) under no
  debugger; case 0x7d8/0x7d9/0x7da analyzer callbacks; case 3000 netnode_supset on +0x98.
  It also probes `"$ got"` netnodes (line 625) for the global-offset-table setup.
  Evidence: `decomp\dll_0x13001c8e0_13001c8e0.c`, `decomp\dll_0x13001e4c0_13001e4c0.c`.

## arm - LPH 0x130077770, LPH[6] = FUN_1300223a0 (F345 recap; deeper callee only)

- Entry recap: 0x2b0-byte object via qalloc_or_throw(0x2b0), then FUN_130022440(obj), then
  set_module_data(&DAT_130078fe0, obj).
- ONE LEVEL DEEPER - FUN_130022440 (the constructor, called with the fresh allocation): fills the
  base class (handles +0x10/+0x18/+0x20, -1 at +0x68) then builds THREE sub-vtables in place:
  primary PTR_FUN_130060658 at +0, PTR_FUN_130060638 at +0x78, PTR_FUN_130060648 at +0x90, with
  self pointers at +0x88 and +0xa0; u16 +0xb8 = 0x129 (the ARM instruction-unit mask seen as
  LPH[2] 8/8 in F344 is separate); a fourth vtable PTR_FUN_130060620 is stored twice, at +0x1d8
  and +0x1f0, with dword +0x1e0 = 1, byte +0x1e8 = 1, dword +0x1f8 = 1, byte +0x200 = 0;
  dword +0x214 = 0x10000; two intrusive list heads are allocated with FUN_130056400(0x30) and
  FUN_130056400(0x40), each node self-linked with u16 +0x18 = 0x101, stored at +0x218 and +0x228;
  finally FUN_1300329d0() result goes to +0x260 and FUN_13001d490() is called. Evidence:
  `decomp\dll_0x1300223a0_1300223a0.c`, `decomp\dll_0x130022440_130022440.c`.

## ppc - LPH 0x130067000, LPH[6] = FUN_1300226d0 (F395 recap; deeper callee only)

- Entry recap (new details): object size 0x230 (`MOV ECX,0x230; CALL 0x13003155d`); vtable
  0x13005eeb8 at +0; second vtable 0x13005ee58 at +0x80; third vtable 0x13005eea8 at +0xe8;
  self pointers at +0xf0 and +0x108; dword +0x1c8 = 7; dword +0x1cc = 0x8000;
  u16 +0x1d0 = 0xffff; -1 at +0x68/+0x158..+0x1b8/+0x220..; byte +0x22c = 0.
  Module data &DAT_1300672bc.
- ONE LEVEL DEEPER - FUN_130024720 (vtable[0] notify dispatcher): case 0
  `netnode_check(param_1+0x78, "$ toc", 0, 1)` + `hook_event_listener(3, param_1+0xe8, &LPH, 0)`;
  case 1 unhooks + `clr_module_data(0x1300672bc)`; case 4 options/segments; case 0x7d1
  FUN_130026070; case 0x3e9 FUN_13001be40; case 0x3ef FUN_13001cc30 (assembler); case 0x7d4
  handles type 0x70/0x40 via FUN_130016250 and frees embedded buffers for type 0x80/0x90;
  case 0xbb9 FUN_130027aa0; also probes a `"$ golang"` netnode (line 168).
  Evidence: `decomp\dll_0x1300226d0_1300226d0.c`, `decomp\dll_0x130024720_130024720.c`.

## mc68k - LPH 0x130016000, LPH[6] = FUN_13000b320 (FULL entry + one callee)

- Gate: `if (param_2 != 0x59) return 0;` - seventh module in this worker's set confirming 0x59.
- Object size: 0xD8 (`qalloc_or_throw(0xd8)`).
- Vtable: 0x130012428 at +0 ([0]=FUN_13000bae0 notify, [1]=FUN_13000b4f0, then ASCII data);
  second vtable 0x130012418 at +0x88 ([0]=FUN_13000b990, [1]=FUN_13000b4b0), self pointer at
  +0x98. Handles +0x10/+0x18/+0x20; -1 at +0x68, +0x78, +0x80, +0x90, +0xC0, +0xC8; u16 +0xB8 = 1;
  dword +0xbc = 0; byte +0xD0 = 0. Module data &DAT_130016230.
- ONE LEVEL DEEPER - FUN_13000bae0 (vtable[0] notify dispatcher): case 0
  `netnode_check(param_1+0x78, "$ mc68k", 0, 1)`, `netnode_check(param_1+0x80, "$ frame pointers", 0, 1)`,
  `hook_event_listener(3, param_1+0x88, &LPH, 0)`, `setinf_flag(3, 0x20, 1)`,
  `read_ioports(param_1+0xa0, 0, "atrap.cfg", 0)`; case 1 unhooks, frees the ioports object at
  +0xa0 and `clr_module_data(0x130016230)`; case 2 stores the subtarget number at +0xbc and
  installs one of two format tables (0x1300120a0/0x1300120d0) at `*(param_1+0x10)+0x28`;
  case 4 resolves "A5BASE" with get_name_ea into +0xc0. Evidence:
  `decomp\dll_0x13000b320_13000b320.c`, `decomp\dll_0x13000bae0_13000bae0.c`.

## avr - LPH 0x13000b000, LPH[6] = FUN_130002d50 (FULL entry + one callee)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x160 (`MOV ECX,0x160; CALL 0x1300053c6`; the decompiler dropped the argument).
- Vtable: 0x1300087c0 at +0 ([0]=FUN_130003920 notify, [1]=FUN_130003010, then a printf-style
  format string); second vtable 0x130008760 at +0x80 ([0]=FUN_130002fa0, [1]=LAB_130003390,
  [2]=FUN_1300034b0, [3]=FUN_1300036f0); third vtable 0x1300087b0 at +0xe8 ([0]=FUN_130004040,
  [1]=FUN_130003110). Handles +0x10/+0x18/+0x20; -1 at +0x68/+0x78/+0xC8/+0xD0; self pointers at
  +0xd8 (obj+0x78), +0xe0 and +0xf8; dword +0x100 = 0x38; "AVR16" string pointer at +0x108;
  dword +0x110 = 0; dword +0x114 = 0x1002; dword +0x118 = 0x40. Module data &DAT_13000b180.
- ONE LEVEL DEEPER - FUN_130003920 (vtable[0] notify dispatcher): case 0
  `netnode_check(param_1+0x78, "$ atmel", 0, 1)`, `hook_event_listener(3, param_1+0xe8, &LPH, 0)`,
  stores FUN_1300033a0 at +0x120, `register_custom_fixup()` -> u16 +0x138,
  `register_custom_refinfo(&DAT_1300084b0)` -> dword +0x13c, and +0x118 = refinfo|0x40;
  case 1 reverses all of it and `clr_module_data(0x13000b180)`; case 4 segment/EEPROM setup -
  for the binary EEPROM image it prompts with "*.bin"/"Please enter the binary EEPROM image file",
  `add_segm(..., "EEPROM")`, open_linput + file2base bounded by the size at +0x158; case 3000
  stores the subtarget at +0x140, the flag byte at +0x15c and marks +0x15d = 1.
  Evidence: `decomp\dll_0x130002d50_130002d50.c`, `decomp\dll_0x130003920_130003920.c`.

## Cross-checks and summary

- LPH[6] re-dumped from each table in the private projects: z80 0x130005770, mips 0x13001c8e0,
  arm 0x1300223a0, ppc 0x1300226d0, mc68k 0x13000b320, avr 0x130002d50 - matching
  F339/F347/F344/F352/F356/F354 (and F412/F391/F345/F395 for the already-landed four).
- The 0x59 gate is confirmed in mc68k and avr as well: THIRTEEN unique processor modules now
  (eleven from F414 + mc68k + avr).
- State-object sizes in this batch: mc68k 0xd8, z80 0xf0, avr 0x160, ppc 0x230, mips 0x278,
  arm 0x2b0.
- Every notify dispatcher (z80, mips, ppc, mc68k, avr) follows the same event-code contract:
  case 0 registers the per-module netnode name (`$ z80`, `$ mips`, `$ toc`, `$ mc68k`,
  `$ atmel`) plus an event hook, case 1 tears it down with clr_module_data, and the high codes
  0x3e9/0x3ef/0x3f0/0x7d1.. map to address/assembler/disassembler/analyzer helpers.
