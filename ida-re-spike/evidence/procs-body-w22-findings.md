# procs-body-w22 findings - init-chain bodies of six more processor modules

Worker: procs-body-w22. Scope: LPH[6] init bodies of cli, dalvik, java, wasm, script, ia
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w22\ghidra-<module>`; decompiled output under
`...\procs-body-w22\decomp\<module>\`. All addresses are image-base-relative (PE base 0x130000000).
Method: each DLL imported and analyzed headlessly, `DumpQwords.java LPH 8` for the table,
`DecompileSelected.java` by address for LPH[6], the vtable slots and one callee; `InsnDump.java`
(private) only where the decompiler dropped a constant.

## cli - LPH 0x130011000, LPH[6] = 0x130009fd0 (FUN_130009fd0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x28a0 (`qalloc_or_throw(0x28a0)`); memset of 0x2800 bytes at +0x98; u32 0 at +0x2898,
  u16 0 at +0x289c.
- Vtable: 0x13000ed58 at +0; [0] = FUN_13000a260 (notifier), [1] = FUN_13000a140. Sub-table
  0x13000ed48 at +0x78 ([0] = FUN_13000a1c0, [1] = FUN_13000a100; its [2]/[3] alias main [0]/[1] -
  interior view). Self pointer +0x88, -1 sentinel +0x90.
- **NO set_module_data** - the object is returned directly (joins s390/i860/ia/m65 in that deviation).
- One level deeper - FUN_130005120 (notify case 0xd): resolves the current EA name
  (`getinf(0x10)` + `get_ea_name`) and delegates to FUN_130005210 after `get_ash()`.
- Notifier FUN_13000a260: case 0 `netnode_check(param_1+0x90,"$ cli",0,1)` +
  `hook_event_listener(3,param_1+0x78,&LPH,0)`; case 0x32 decodes a 0x70000000-range opcode using
  private-netnode altval tag 0x72 / supval tag 0x62 and formats it with `get_name_expr`; case 0x5f
  refuses "moving of 'private netnode range'". Netnode namespace: **"$ cli"**.
  Evidence: `decomp\cli\dll_0x130009fd0_130009fd0.c`,
  `decomp\cli\dll_0x13000a260_13000a260.c`, `decomp\cli\dll_0x130005120_130005120.c`.

## dalvik - LPH 0x130015000, LPH[6] = 0x1300040f0 (FUN_1300040f0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0xd8 (`qalloc_or_throw(0xd8)`).
- Vtable: 0x130011118 at +0; [0] = FUN_1300045d0 (notifier), [1] = FUN_130004200. Strings after
  slot 1: "DEX Module, Interface version %u", "Optimized", "Input DEX File version %u",
  **"$ dex_metadata version"**. -1 sentinels at +0x68, +0x78, +0xa0; byte +0x84.
- Module data: `set_module_data(&DAT_1300151e0, obj)`.
- One level deeper - FUN_13000b4f0 (notify case 0): lazily builds the 0xe0-byte **UI action
  descriptor** array at +0xc8 - actions "dalvik:TypeNames"/"Type Names",
  "dalvik:FollowExc"/"Follow Exception", "dalvik:ReverseFollowExc"/"Reverse Follow Exception",
  "Jump/Clear mark...", "dalvik:RenDexMethod"/"Rename DEX Method", "View/Open subviews/Problems",
  hotkey "Shift+N", group "Edit/Rename" - then registers each with `callui_exref(0x7f,...)` and
  `callui_exref(0x81,...)`.
- Notifier FUN_1300045d0: 0x7d2 returns 8; case 0 runs FUN_13000b4f0 then `setinf_flag(3,0x20,0)`,
  clears inf bits and `set_cp_validity(8,0x2e,...)`; case 1 tears down and `clr_module_data`;
  case 4/5 verify the DEX interface version stored in **"$ dex_meta"** (hash key "version",
  expected 8) with "HIDECANCEL" prompts - interr 0x2825/0x2826/0x2827 when no debugger; case 3000
  is the same handshake from the loader side (`netnode_hashset(...,"version",...,0x48)`); case 0x24
  reads supval tag 0x14d from node +0xa0; case 0xbba stores a uint at +0x80.
  Evidence: `decomp\dalvik\dll_0x1300040f0_1300040f0.c`,
  `decomp\dalvik\dll_0x1300045d0_1300045d0.c`, `decomp\dalvik\dll_0x13000b4f0_13000b4f0.c`.

## java - LPH 0x130025000, LPH[6] = 0x130007450 (FUN_130007450)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x102a8 (`qalloc_or_throw(0x102a8)`); two 0x8000-byte memsets at +0xc4 and +0x826a
  in the ctor; one intrusive-list head (FUN_130019ba8(0x38), marker u16 0x101) at +0x10298.
- Ctor: FUN_130007610. Vtable: 0x13001dd40 at +0; [0] = FUN_1300080a0 (notifier),
  [1] = FUN_1300079f0. Sub-table 0x13001dd30 at +0x78 - main (0x13001dd40) is an interior view at
  sub-table+0x10. Self pointer +0x88; option word at +0x94 (init 0x40000019).
- Module data: `set_module_data(&DAT_130025260, obj)`.
- One level deeper - FUN_13000d540 (notify case 4/5/0x56): the Java-file setup path. Writes the
  input filename into private-netnode supval -2 (tag 0x53) and the inf value 0x2e into supval -4
  (tag 0x41); converts old database formats (altval 0x13 -> 0x7c, 0x97 refused as "Intermediate
  (developer) database format", 0xa1 refused as "Very old database format"); path buffer is
  0x400 bytes, truncated at a '/' and prefixed from DAT_13001f4dc; works on the
  **"$ Constant Pool ~"** netnode.
- Notifier FUN_1300080a0: case 0 `hook_event_listener(3,param_1+0x78,&LPH,0)` + setinf_flag(3,0x20,1);
  case 1 unhooks, qfrees three +0x1049..+0x104b pointers, `clr_module_data`; case 4 requires
  `getinf(5)==0x11` else "The input file does not have a supported Java file format"; case 8 is the
  **JAVA specific options** dialog (HELP captured: Multiline .debug, Hide StackMap(s), Auto
  strings, Save to jasmin, Enable encoding, Nopath .attribute, Bad index as string - 8 mask bits
  at +0x94, persisted at supval tag 0x41 on node +0x8238); case 3000 `qlfile` + FUN_130010670 +
  set_target_assembler; case 0x4c installs FUN_130008750 as a callback.
  Evidence: `decomp\java\dll_0x130007450_130007450.c`,
  `decomp\java\dll_0x130007610_130007610.c`, `decomp\java\dll_0x1300080a0_1300080a0.c`,
  `decomp\java\dll_0x13000d540_13000d540.c`.

## wasm - LPH 0x13001e000, LPH[6] = 0x13000a8b0 (FUN_13000a8b0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x188 (`qalloc_or_throw(0x188)`); six intrusive-list heads at +0x88, +0x138,
  +0x148, +0x158, +0x168, +0x178, each node initialized with marker u16 0x101 (alloc sizes
  0x40/0x28/0x30/0x40/0x30/0x30).
- Ctor: FUN_13000a950. Vtable: 0x13001ba38 at +0; [0] = FUN_13000af50 (notifier),
  [1] = FUN_13000ae20; string "$ wasm" follows slot 1. Options word u16 at +0x78 (init 7), netnode
  handle at +0x80.
- Module data: `set_module_data(&DAT_13001e360, obj)`.
- One level deeper - FUN_130009650 (notify case 8): the **WebAssembly specific options** dialog -
  HELP text captured ("Enable macro instructions", "Show branching depth", "Add indentation"),
  three bit flags in u16 +0x78, applied through `cfgopt_t__apply3` over the
  PTR_s_WASM_SIMPLIFY table, persisted with `netnode_supset(node+0x80, -1, ..., tag 0x41)`.
- Notifier FUN_13000af50: a minimal switch (param_2 < 100) - case 0
  `netnode_check("$ wasm",0,1)` stored at +0x80 and returns 1; case 8 assembler; 10/0xb/0x11/0x13/
  0x35/0x3b/0x3c/99 dispatch. **No case 1 (teardown), no case 4/5, no option-dialog case** - it is
  the sparsest notifier in this batch. Netnode namespace: **"$ wasm"**.
  Evidence: `decomp\wasm\dll_0x13000a8b0_13000a8b0.c`,
  `decomp\wasm\dll_0x13000a950_13000a950.c`, `decomp\wasm\dll_0x13000af50_13000af50.c`,
  `decomp\wasm\dll_0x130009650_130009650.c`.

## script - LPH 0x130008000, LPH[6] = 0x1300014e0 (FUN_1300014e0)

- Gate: `CMP EDX,0x59; JNZ` -> return 0.
- Object size: 0x390 (`MOV ECX,0x390` in the listing; the decompiler dropped the argument).
- Vtable: 0x130005ec8 at +0; [0] = FUN_1300020e0 (notifier), [1] = FUN_130001710. Sub-table
  0x130005eb8 at +0x360 ([0] = LAB_1300020c0, [1] = FUN_1300016d0; [2]/[3] alias main [0]/[1] -
  interior view). Self pointer +0x370; byte +0x318 = 2; +0xa0 points at +0x2c0; the block at
  +0x120 is filled from the "assembler" definition table PTR_DAT_130005330.
- **NO set_module_data** - the object is returned directly (second new skip in this batch).
- One level deeper - FUN_130001db0 (called from notifier case 0): the **processor-module script
  config parser**. Sets version 900 at +0x78, validates processor fields against table
  PTR_DAT_130005b60 ("Processor field '%s' is missing or incorrectly defined"), parses the
  "assembler" block against PTR_DAT_130005330, sets +0x84 |= 2, resolves optional extlang entries
  "asm_out_func_header"/"asm_out_func_footer" into +0x1e0/+0x1e8, parses "codestart", "retcodes"
  and "instruc" arrays (warns and adjusts when the instruc array size disagrees with
  'instruc_end'), and finally **installs this very LPH[6] allocator FUN_1300014e0 as the +0xa8
  callback** ("Wrong or missing processor instructions definition 'instruc' array" otherwise).
- Notifier FUN_1300020e0: case 0 resolves the extlang and the four optional notifier entry points
  via `FUN_130002ca0(...,"_get_idp_notifier_addr"/"_get_idp_notifier_ud_addr"/
  "_get_idb_notifier_addr"/"_get_idb_notifier_ud_addr")` into +0x350/+0x358/+0x378/+0x380,
  hooks the event listener at +0x360, and calls "notify_init" through the extlang; case 1 runs
  "notify_term", unhooks and frees; any other code is forwarded to the extlang notifier at +0x350;
  `interr(0x2887)` when neither exists. No netnode namespace.
  Evidence: `decomp\script\dll_0x1300014e0_1300014e0.c`,
  `decomp\script\dll_0x1300020e0_1300020e0.c`, `decomp\script\dll_0x130001db0_130001db0.c`.

## ia - LPH 0x130021000, LPH[6] = 0x1300040b0 (FUN_1300040b0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x15e8 (`qalloc_or_throw(0x15e8)`); memset of 0x1308 bytes at +0x168; the 0x168-byte
  block at +0x1478 is initialized by FUN_130002560 (template of -1 at qwords 0/1/2 and zeros, u32
  fields at qword+4 slots).
- Vtable: 0x13001ead0 at +0 (re-dumped: [0] = FUN_130004330 notifier, [1] = FUN_130004250 dtor,
  then register-name strings "%r %d", "%p %d", "%b %d", "cfm", "@brc", "@mix", "@shuf", "@flt",
  "@rev", "@cs", "ds", "gp", "start_ptr", "br.").
- **NO set_module_data** - the object is returned directly (same deviation as w6).
- One level deeper - vtable slot [1] = FUN_130004250, the **deleting destructor**: resets the vtable
  to PTR_LAB_13001eac0, calls `remove_event_listener()`, then `qfree` when (flags & 1) && !(flags & 4)
  (MSVC scalar-deleting-dtor pattern). FUN_130002560 (the +0x1478 initializer) is the only other
  callee of LPH[6] besides get_ph/get_ash/get_eah/memset.
- Notifier FUN_130004330 was already documented in w6 (case 0 register-table builder
  FUN_130004810 + getinf(0x37) |= 0x10; case 4 gp from shared "$ got"; case 0x56 name match).
  Evidence: `decomp\ia\dll_0x1300040b0_1300040b0.c`, `decomp\ia\dll_0x130004250_130004250.c`,
  `decomp\ia\dll_0x130002560_130002560.c`.

## Cross-checks and summary

- LPH[6] read from the tables themselves: cli 0x130009fd0, dalvik 0x1300040f0, java 0x130007450,
  wasm 0x13000a8b0, script 0x1300014e0, ia 0x1300040b0.
- ALL SIX gate on `param_2 == 0x59` - six more modules on the shared selector (F369's reading that
  0x59 is a mode/phase selector, not a processor id, still holds).
- State-object sizes: dalvik 0xd8, wasm 0x188, script 0x390, cli 0x28a0, ia 0x15e8, java 0x102a8
  (java is the largest procs state object seen; it exceeds ia's 0x15e8 from w6).
- set_module_data: dalvik, java and wasm publish module data; **cli, script and ia do not**
  (cli and script are new skips; ia repeats w6).
- Netnode namespaces from the notifiers: **"$ cli"** (cli), **"$ dex_meta"** (dalvik version
  handshake), **"$ wasm"** (wasm); java uses an unnamed private node at +0x8238 (plus
  "$ Constant Pool ~"), script and ia expose none of their own (script forwards to an extlang,
  ia reuses "$ got").
- Notifier shapes: java and dalvik are full notify switches with option dialogs persisted at
  supval tag 0x41; wasm is minimal (only cases 0/8/10/0xb/0x11/0x13/0x35/0x3b/0x3c/99, no teardown);
  script is an extlang proxy; cli is a private-netnode consumer; ia's is the w6 register helper.
