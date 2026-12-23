# procs-body-w6 findings - init-chain bodies of six more processor modules

Worker: procs-body-w6. Scope: LPH[6] init bodies of alpha, arc, h8500, i51, i860, ia
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w6\ghidra-<module>` (one per module), decompiled
output under `...\procs-body-w6\decomp\<module>\`. All addresses are image-base-relative
(PE base 0x130000000).

Method: each DLL imported with -noanalysis, then processed (analysis on) and probed with a
private LphDeep.java: it dumps LPH qwords 0-7, decompiles LPH[6], resolves every PTR_/DAT_
symbol referenced by the decompiled init, dumps those tables and decompiles their slot [0].
i51's object size was recovered from the listing (`MOV ECX,0x120`) because the decompiler
dropped the argument.

## alpha - LPH 0x13000d000, LPH[6] = 0x1300042d0 (FUN_1300042d0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0xe0 (`qalloc_or_throw(0xe0)`).
- Vtable: 0x13000a338 at +0; [0] = FUN_130004a00 (notifier), [1] = FUN_1300043f0; the qwords
  after slot 1 are strings ("%s@ha", **"alpha.cfg"**, "No class defined in function ...").
  Sub-table 0x13000a328 at +0x80 ([0] = FUN_1300050e0, [1] = FUN_130004510; its [2]/[3] alias
  the main vtable - interior view).
- Handles +0x10/+0x18/+0x20 = get_ph/get_ash/get_eah; -1 sentinels at +0x68/+0x78/+0xc8;
  u16 [+0xd8] = 2; dword [+0xdc] = 0; self pointer [0x12]. Module data:
  set_module_data(&DAT_13000d140, obj).
- One level deeper - FUN_130004a00 (notify switch): case 0
  `netnode_check(obj+0x78, "$ alpha", 0, 1)`, `hook_event_listener(3, obj+0x80, &LPH, 0)` and
  `register_custom_refinfo(&DAT_130009968)` stored at +0xd4; case 4 does sreg setup
  (`copy_sreg_ranges(0x40,0x42,1)` for input format 0xb) and persists aux at supval 0x53;
  case 8 is the **ALPHA specific options** dialog (ALPHA_STRICT / ALPHA_SIMPLIFY /
  ALPHA_MNEMONIC in u16 +0xd8, persisted at supval tag 0x41); case 0x5f re-opens "$ alpha".
  Evidence: `decomp\alpha\fn_FUN_1300042d0_1300042d0.c`,
  `decomp\alpha\fn_FUN_130004a00_130004a00.c`, `decomp\alpha\chain.txt`.

## arc - LPH 0x130021380, LPH[6] = 0x13000b1f0 (FUN_13000b1f0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x14d0 (`qalloc_or_throw(0x14d0)`).
- Vtable: 0x13001c4e8 at +0; [0] = FUN_13000c1c0 (notifier), [1] = FUN_13000b690; slots [3..]
  embed the **"HELP\nARC specific options ..."** help text. Sub-tables: 0x13001c488 at
  +0x1418 ([0] = FUN_13000b650) and 0x13001c4d8 at +0x1480 ([0] = FUN_13000cc10; its [2] is the
  main vtable - interior view). The init memcpy's **0x1380 bytes from 0x130020000 into +0x80**,
  a prebuilt instruction/format descriptor block.
- Handles +0x10/+0x18/+0x20; module data: set_module_data(&DAT_1300215e0, obj).
- One level deeper - FUN_13000c1c0 (notify switch): case 0
  `netnode_check(obj+0x78, "$ arc", 0, 1)`, setinf_flag(3,0x20,0),
  `hook_event_listener(3, obj+0x1480, &LPH, 0)` and two custom refinfo registrations
  (&DAT_13001c0f8 at +0x14a4, &DAT_13001c098 at +0x14a8); case 2 stores the core variant
  (+0x1498, 0-2) which case 4 names **"ARC4" / "ARCompact" / "ARCv2"**; case 8 is the
  **ARC specific options** dialog (simplify, inline constant pool, track register accesses,
  trap 0 stops flow, core variant) persisted at supval 0x41; case 0x60 converts event supvals
  (tags 0x53/0x241/0x2241/0x2264/0x273).
  Evidence: `decomp\arc\fn_FUN_13000b1f0_13000b1f0.c`,
  `decomp\arc\fn_FUN_13000c1c0_13000c1c0.c`, `decomp\arc\chain.txt`.

## h8500 - LPH 0x13000a000, LPH[6] = 0x130003b40 (FUN_130003b40)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0xa0 (`qalloc_or_throw(0xa0)`).
- Vtable: 0x1300073b0 at +0; [0] = FUN_130003db0 (notifier), [1] = FUN_130003c50; strings
  "far"/"near", "%s %s", "cfg" and "HELP\nH8/500 specifications ..." follow the code slots.
- Handles +0x10/+0x18/+0x20; dword [+0x98] = 0xff000000 (option/support mask).
  Module data: set_module_data(&DAT_13000a140, obj).
- One level deeper - FUN_130003db0 (notify switch): case 0
  `netnode_check(obj+0x78, "$ h8/500", 0, 1)`, setinf_flag(3,0x20,1) and **h8500.cfg**
  ioports read into +0x80; case 5/0x56 reload the option word from netnode altval tag 0x41;
  case 8 is the **H8/500 specific analyzer options** dialog (disassemble mixed size
  instructions, u16 +0x98, persisted at supval 0x41); case 0x60 converts event supvals
  (tag 0x241). Evidence: `decomp\h8500\fn_FUN_130003b40_130003b40.c`,
  `decomp\h8500\fn_FUN_130003db0_130003db0.c`, `decomp\h8500\chain.txt`.

## i51 - LPH 0x13000c000, LPH[6] = 0x1300042f0 (FUN_1300042f0)

- Gate: `CMP EDX,0x59; JNZ` -> `return 0`.
- Object size: 0x120 (`MOV ECX,0x120` in the listing; the decompiler dropped the argument).
- Vtable: 0x13000a1a8 at +0; [0] = FUN_130005150 (notifier), [1] = FUN_130004590; the qwords
  after slot 1 are **"$ intel 8051"**, FSR/INTMEM/SF strings and "CODE"/"source"/"binary".
  Sub-table 0x13000a148 at +0x80; third table 0x13000a198 at +0xe8 ([0] = FUN_1300059e0, an
  interior view of main+0x10). u16 [+0x118] = 0x100; module data:
  set_module_data(&DAT_13000c140, obj).
- One level deeper - FUN_130005150 (notify switch): case 0
  `hook_event_listener(3, obj+0xe8, &LPH, 0)` (matching the +0xe8 table),
  `netnode_check(obj+0x78, "$ intel 8051", 0, 1)`, setinf_flag(3,0x20,1); case 2 refuses an
  on-the-fly mode change ("Sorry, it is not possible to change the processor mode on the
  fly..."); case 4 creates the CODE (0x100) and "$ intel 8051" (0x80) segments, reads
  **i51.cfg** ioports and persists the device at supval 0x53; case 8 is the device dialog via
  i51.cfg; case 0x56 matches the processor name and traps `interr(0x2860)` on exhaustion.
  Evidence: `decomp\i51\fn_FUN_1300042f0_1300042f0.c`,
  `decomp\i51\fn_FUN_130005150_130005150.c`, `decomp\i51\chain.txt`.

## i860 - LPH 0x130007000, LPH[6] = 0x130002ac0 (FUN_130002ac0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x80 (`qalloc_or_throw(0x80)`) - ties S390 (F414) for the smallest object.
- Vtable: 0x1300057d0 at +0; [0] = FUN_130002c00 (notifier), [1] = FUN_130002ba0;
  [3]/[4] = data 0x130007150 / 0x1300071f0; [8] = 0x140.
- Handles +0x10/+0x18/+0x20; **NO set_module_data** - the object is returned directly
  (same deviation as S390, F414).
- One level deeper - FUN_130002c00 is a **minimal notifier**: no case 0/1/4/8 at all. Only
  case 2 (stores a 1-or-2 word at +0x78), case 0x56 (processor-name match, traps
  `interr(0x2860)`) and the standard interface callbacks 0xa/0xb/0xc/0xd/0xe/0x11/0x13.
  No netnode namespace is exposed. Evidence: `decomp\i860\fn_FUN_130002ac0_130002ac0.c`,
  `decomp\i860\fn_FUN_130002c00_130002c00.c`, `decomp\i860\chain.txt`.

## ia - LPH 0x130021000, LPH[6] = 0x1300040b0 (FUN_1300040b0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x15e8 (`qalloc_or_throw(0x15e8)`) - the largest procs state object so far
  (above st9 0x1250, F435). 0x1308 bytes zeroed at +0x168 by memset; FUN_130002560
  initializes the 0x2d-qword struct at +0x1478.
- Vtable: 0x13001ead0 at +0; [0] = FUN_130004330 (notifier), [1] = FUN_130004250; slots [2..]
  are register-name format strings ("%r %d", "%p %d", "%b %d", "cfm", "@brc", "@mix", "@shu",
  "@flt", "@rev", "@cs", "ds", "gp").
- Handles +0x10/+0x18/+0x20; **NO set_module_data** - the object is returned directly
  (second deviation of this batch, like i860/S390).
- One level deeper - FUN_130004330 (notify switch): case 0 calls FUN_130004810, the
  **register-name table builder** (frees 0x262 strings, qstrdup's 128 GR names, 64 predicate
  names and special registers cpuid/pr.rot/psr.l/psr.um/@brcst/@shuf, installs the table at
  processor+0x38) and sets getinf(0x37) |= 0x10; case 4 resolves gp from the shared
  **"$ got"** netnode altval (or the "start_ptr" symbol) and `set_default_sreg_value(0,0x261,gp)`;
  case 0x56 matches the processor name. ia exposes no netnode namespace of its own.
  FUN_130002560 (the +0x1478 initializer, also called from case 0x25) writes -1 sentinels and
  zeroes over 0x2d qwords. Evidence: `decomp\ia\fn_FUN_1300040b0_1300040b0.c`,
  `decomp\ia\fn_FUN_130004330_130004330.c`, `decomp\ia\dll_0x130004810_130004810.c`,
  `decomp\ia\fn_FUN_130002560_130002560.c`, `decomp\ia\chain.txt`.

## Cross-checks and summary

- LPH[6] read from the tables themselves for all six: alpha 0x1300042d0, arc 0x13000b1f0,
  h8500 0x130003b40, i51 0x1300042f0, i860 0x130002ac0, ia 0x1300040b0.
- ALL SIX gate on `param_2 == 0x59` - six more distinct ISAs (Alpha, ARC, H8/500, i51/8051,
  i860, IA-64), bringing the modules confirmed on the shared selector to 25. F369's reading
  (0x59 is a mode/phase selector, not a processor id) holds for every module checked.
- State-object sizes: i860 0x80, h8500 0xa0, alpha 0xe0, i51 0x120, arc 0x14d0, ia 0x15e8.
  The procs range is now 0x80 (S390/i860) .. 0x15e8 (ia).
- set_module_data is called by alpha, arc, h8500 and i51; **i860 and ia return the object
  directly**, joining S390 as the only modules that skip module-data publication.
- Netnode namespaces exposed by the notifiers: **"$ alpha"** (alpha), **"$ arc"** (arc),
  **"$ h8/500"** (h8500), **"$ intel 8051"** (i51); i860 has no namespace and no case 0/1/4/8
  notifier at all, ia has none of its own (it reads the shared "$ got" node for gp).
- Four notifiers are full processor notify switches (option dialogs persisted at supval 0x41,
  cfg-file ioports, custom refinfo registrations); i860's is minimal and ia's is a
  register-table/segment helper.
