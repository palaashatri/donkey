# pluginsrest findings - armlinux_stub, bochs_user, idaclang, linux_stub, win32_stub

Method: PLUGIN export descriptor dumped with `ida-re/tools/dump_plugin_struct2.py`; init functions decompiled with Ghidra 12.2 headless in a private project (`zerg-work/pluginsrest/proj`, scripts `ida-re/tools/ghidra-scripts/DecompileSelected.java`). No shared Ghidra project, report or board was touched.
Descriptor convention: packed qword = `(flags << 32) | version` (version = low dword, flags = high dword; never drop a trailing zero).

Common: all five DLLs have image base 0x180000000 and plugin version 0x384 (900). Descriptor layout observed: [0] version/flags, [1] init, [2] term (always NULL), [3] NULL, [4] comment, [5] help (same as comment), [6] wanted_name, [7] wanted_hotkey (empty string "" for the four stubs, NULL for idaclang).

## armlinux_stub.dll
- Descriptor: PLUGIN @ **0x180024000**, packed **0x13000000384** -> version **0x384**, flags **0x130** (0x100|0x20|0x10: multi + debugger + hide).
- Fields: init **0x180001000**, term 0, comment "Userland linux debugger plugin." @0x18001c728, wanted_name "Remote ARM Linux/Android debugger" @0x18001c700, hotkey "" @0x18001c722.
- Init chain: init 0x180001000 -> `qalloc_or_throw(0x480)` dbg_plugmod_t -> vtable `PTR_FUN_18001d020` (`*obj`), listener vtable `PTR_FUN_18001d058` at obj[0xd] -> `get_ph/get_ash/get_eah` -> static template: id 0x1f, module name "armlinux", processor name "armlinux", register-class table @0x180024040 ("General registers", "VFP registers", "NEON registers"), trap byte 0xE7F001F0 (ARM UDF) at obj+0xd1 -> `FUN_18001a4d8(0x28)` self-linked list (u16 0x101) -> `FUN_18000b360(obj+0x1e,"linux")` -> byte +0xc9 = 0x12 -> `set_module_data(&DAT_1800250a0, obj)`.
- Behavior: if a database is present (`netnode_inited && !is_miniidb && !getinf_flag(3,0x100)`), activates only when the object's remote bit (obj[0x13]&1) is set; otherwise (no/partial DB) activates only when `getinf(5)==0x12` and processor id is 0xd (ARM) or -1. On success: `hook_event_listener(2, obj+0x8d, obj, 0)`, flags `&= 0xffffff7fffffffff` then `|= 0x140000000000`, u16 +0xca = 0, `hook_event_listener(8, obj+0xd, obj, 0)`, `*dbg_exref = obj+0xf`. On failure: vtable+8 destructor(obj,1), returns NULL.

## bochs_user.dll
- Descriptor: PLUGIN @ **0x18004f000**, packed **0x13000000384** -> version **0x384**, flags **0x130**.
- Fields: init **0x180001330**, term 0, comment "Bochs debugger plugin." @0x18003f8e8, wanted_name "Local Bochs debugger" @0x18003f870, hotkey "" @0x18003f885.
- Init chain: init 0x180001330 -> `qalloc_or_throw(0x1f18)` (large object, embeds the Bochs CPU state) -> vtable `PTR_FUN_18003fc08`, listener vtable `PTR_FUN_18003fc40` at obj[0xd] -> `get_ph/get_ash/get_eah` -> template: id 0x1f, module "bochs", processor "metapc", register table @0x18004f920, trap byte 0xCC at obj+0xd1 -> `FUN_180004f50(obj+0x1c)` ctor -> `set_module_data(&DAT_180050ea0, obj)`.
- Behavior: activates when no database is initialized OR the processor id (`*(int*)(ph+4)`) is 0 or -1 (no filetype check). On success: flags `|= 0x100000000000` and `|= 0x400000000000`, `hook_event_listener(8, obj+0xd, obj, 0)`, `*dbg_exref = obj+0xf`. Otherwise destructor and return NULL.

## idaclang.dll
- Descriptor: PLUGIN @ **0x180020050**, packed **0x11000000384** -> version **0x384**, flags **0x110** (0x100|0x10; no 0x20 - not a debugger).
- Fields: init **0x1800011a0**, term 0, comment/help NULL, wanted_name "IDAClang" @0x1800174a0, hotkey NULL. Adjacent .rdata: "idaclang" @0x180017630 and netnode name "$ idaclang" @0x180017698.
- Init chain: init 0x1800011a0 -> `qalloc_or_throw(0xd0)` -> `FUN_1800011e0(obj)` -> plugmod vtable `PTR_LAB_1800174e0`, listener vtables `PTR_FUN_1800174f0` at obj[0xd] and `PTR_FUN_1800174d0` at obj[0xf], self pointers obj[0x11]/obj[0x12] -> `install_srclang_parser(&DAT_180020000)` -> `hook_event_listener(1, obj+0xd, obj, 0)` and `hook_event_listener(0, obj+0xf, obj, 0)` -> `read_config2("idaclang", 1, descriptors, 12)` -> `set_module_data(&DAT_1800201e0, obj)`.
- Behavior: registers a clang source-language parser and reads 12 config options: CLANG_APPLY_TINFO (default 1), CLANG_PARSE_STATIC_DECLS (2), CLANG_LOG_WARNINGS (1), CLANG_LOG_AST (2), CLANG_LOG_MACROS (4), CLANG_LOG_PREDEFINED (8), CLANG_LOG_UDTS (0x10), CLANG_LOG_FILES (0x20), CLANG_LOG_ARGV (0x40), CLANG_LOG_TARGET_INFO (0x80), CLANG_ARGV (string, default empty), CLANG_SMART_POINTERS (default 0).

## linux_stub.dll
- Descriptor: PLUGIN @ **0x180025000**, packed **0x13000000384** -> version **0x384**, flags **0x130**.
- Fields: init **0x1800012e0**, term 0, comment "Userland linux debugger plugin." @0x18001d768, wanted_name "Remote Linux debugger" @0x18001d720, hotkey "" @0x18001d736.
- Init chain: init 0x1800012e0 -> `qalloc_or_throw(0x490)` dbg_plugmod_t -> vtable `PTR_FUN_18001dfe8`, listener vtable `PTR_FUN_18001e020` at obj[0xd] -> `get_ph/get_ash/get_eah` -> template: id 0x1f, module "linux", processor "metapc", register table @0x180025388, trap byte 0xCC at obj+0xd1 -> `FUN_18000b880(obj+0x1c,"linux")` then obj[0x1c] = `PTR_FUN_18001dac0`, obj[0x73] = `PTR_LAB_18001dd20`, listener `PTR_FUN_18001d7f0` at obj[0x8f] -> byte +0xc9 = 0x12 -> `set_module_data(&DAT_180026520, obj)`.
- Behavior: same gate shape as armlinux: with a database present, activates only when the remote bit (obj[0x13]&1) is set; otherwise requires processor id 0 (metapc) or -1 (no filetype check). On success: `hook_event_listener(1, obj+0x8f, obj, 0)`, flags `|= 0x140000000000`, `hook_event_listener(8, obj+0xd, obj, 0)`, `*dbg_exref = obj+0xf`. On failure: destructor, NULL.

## win32_stub.dll
- Descriptor: PLUGIN @ **0x180027000**, packed **0x13000000384** -> version **0x384**, flags **0x130**.
- Fields: init **0x180001300**, term 0, comment "Userland win32 debugger plugin" @0x18001e7b0, wanted_name "Remote Windows debugger" @0x18001e790, hotkey "" @0x18001e7a8.
- Init chain: init 0x180001300 -> `qalloc_or_throw(0x470)` dbg_plugmod_t -> vtable `PTR_FUN_18001f080`, listener vtable `PTR_FUN_18001f0b8` at obj[0xd] -> `get_ph/get_ash/get_eah` -> template: id 0x1f, module "win32", processor "metapc", register table @0x1800273b0, trap byte 0xCC at obj+0xd1 -> `FUN_18000c4b0(obj+0x1c,"win32")` then obj[0x1c] = `PTR_FUN_18001edd8`, obj[0x73] = `PTR_LAB_18001f038` -> `set_module_data(&DAT_180028560, obj)`.
- Behavior: probes netnode `"$ pdb"` (`netnode_altval(...,1,0x41)`); a non-zero value short-circuits all gates. Otherwise activates if no/partial database, or when `getinf(5)==0xb` (PE) with processor id 0 or -1 and a valid `"$ PE header"` blob (0xf8 bytes; machine `(hdr.word & 0xfffc)==0 && hdr.word!=1`, i.e. i386). On success: obj[0x78] = `FUN_1800035d0` (PDB handler), flags `|= 0x140000000000`, byte +0xc9 = 0xb, `hook_event_listener(8, obj+0xd, obj, 0)`, `*dbg_exref = obj+0xf`. On failure: destructor, NULL.

## Cross-notes
- Four debugger stubs (armlinux, bochs, linux, win32) all carry PLUGIN flag 0x20 (debugger) and publish `*dbg_exref = obj+0xf`; idaclang does not.
- armlinux/linux/win32 set byte +0xc9 to their target filetype (0x12 for the linux/ARM stubs, 0xb for the PE win32 stub) and embed the architecture's breakpoint opcode at obj+0xd1 (0xCC for x86 metapc, 0xE7F001F0 ARM UDF for arm).
- Event ids are reported numerically (2/8 arm, 1/8 linux, 8 win32/bochs, 1/0 idaclang); the SDK enum was not available locally to map names.
