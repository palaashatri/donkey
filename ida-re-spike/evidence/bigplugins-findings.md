# bigplugins - descriptor/init findings

Worker: bigplugins. Scope: 13 plugin DLLs in `C:\Program Files\IDA Professional 9.3\plugins`.
Method: PLUGIN descriptor dumped with `ida-re/tools/dump_plugin_struct2.py` (pefile); decompilation in private Ghidra 12.2 projects (`zerg-work/bigpl/proj/<name>`) via `analyzeHeadless.bat` + `DecompileSelected.java`. All DLLs are x64 PE, image base 0x180000000.

Descriptor slot 0 is the packed qword `(flags << 32) | version`; every one of the 13 has **version = 0x384 (900)**. Flags dword listed per DLL.

Ordered by file size.

## 1. rust.dll (31,232 B)
- Descriptor @0x180009000: `0x10100000384` -> version 0x384 (900), flags **0x101**.
- Init chain: PLUGIN.init 0x180001010 (alloc 0xd8) -> ctor 0x180001040 -> main vtable 0x180006540 -> [0] 0x180002c90.
- Behavior: Rust demangling helper ("Rust language helper", name "rust", netnode "$ rust"); loads `librustdemangle.dll` from IDAdir; registers event listeners at obj+0x12 (event 3) and obj+0x15 (event 0). vtable[0] dispatches on run code (0 -> FUN_180001830, 1 -> FUN_180002930).

## 2. picture_search.dll (47,104 B)
- Descriptor @0x18000c000: `0x11000000384` -> version 0x384 (900), flags **0x110**.
- Init chain: PLUGIN.init 0x180001060 (requires GUI, callui(0x35); else "requires IDA gui") -> wrapper 0x180001410 (0x120 object) -> plugin_ctx_t vtable **0x180007e38** (via RTTI; [0] 0x1800031e0 returns 0) -> hook_event_listener(1, obj+0xd).
- Behavior: GUI plugin registering 5 actions: search_for_pictures (Search for pictures), open_picture (Open picture), open_in_viewer (Ctrl+Shift+O), save_picture (Ctrl+S), jump_to_address (Ctrl+Shift+J); embedded chooser_base_t objects (vtable 0x180007968).

## 3. rtti.dll (71,680 B)
- Descriptor @0x180013000: `0x15100000384` -> version 0x384 (900), flags **0x151**.
- Init chain: PLUGIN.init 0x180001000 (alloc 0x218, self-contained) -> main vtable 0x18000f3d0 -> [0] 0x180001540 (returns 1); listener vtable 0x18000f3e0 at obj+0xd; hook_event_listener(0,...).
- Behavior: "Parse rtti information" (name "rtti"); MSVC RTTI parser, ships `__CT_flags`/`__TI_flags` legacy tables.

## 4. patfind.dll (72,704 B)
- Descriptor @0x180012000: `0x14000000384` -> version 0x384 (900), flags **0x140**.
- Init chain: PLUGIN.init 0x1800016b0 (alloc 0x200) -> wrapper 0x1800020f0 -> main vtable 0x18000c5a0 -> [0] thunk 0x180006d10 -> FUN_180003560.
- Behavior: "Find functions"; reads `patfind` config with PATTERN_SEARCH_DIR (default `<idadir>/ghidra_patterns`), honours `auto_run=0/1/2` option; first callback loads the pattern file for the current processor and reports "Patfind: Found %zu functions, in %f seconds" (or "No pattern definition file found for processor").

## 5. svdimport.dll (93,696 B)
- Descriptor @0x180018010: `0x10800000384` -> version 0x384 (900), flags **0x108**.
- Init chain: PLUGIN.init 0x180001010 (alloc 0x68, self-contained) -> main vtable 0x180013650 -> [0] 0x180006500.
- Behavior: "SVD file management" / "This plugin is designed to load SVD files", hotkey Ctrl+Shift+F11; vtable[0] opens a chooser ("SVD form files"), parses the SVD and frees the parse structures. CMSIS-SVD peripheral/register import for ARM devices.

## 6. replay_user.dll (98,816 B)
- Descriptor @0x180014000: `0x13000000384` -> version 0x384 (900), flags **0x130**.
- Init chain: PLUGIN.init 0x1800012f0 (alloc 0x3f0 dbg_plugmod_t, self-contained) -> main vtable 0x18000f708 -> [0] 0x180004270 (tail-calls vtable+0x20, returns 1); listener vtable 0x18000f740 at obj+0xd; hook_event_listener(8,...); set_module_data @0x180017de0.
- Behavior: "Trace replayer" debugger for x86 ("replay"/"metapc" proc module; registers R0..R2); activates only for metapc-family processor ids and when its processor check passes, then installs itself as debugger.

## 7. dscu.dll (99,840 B)
- Descriptor @0x180018000: `0x11000000384` -> version 0x384 (900), flags **0x110**.
- Init chain: PLUGIN.init 0x180001000 (alloc 0x3c8) -> ctor 0x1800022e0 -> main vtable 0x1800138c8 -> [0] 0x18000e0e0; validated by FUN_1800080d0 (dtor on failure via vtable+8).
- Behavior: dyld shared-cache utility; netnode "$ dscu"; menu actions "Load module/dependency/section/branch island/branch mapping/GOT/gap/dyld header". vtable[0] is the run dispatcher (switch on codes 0-9: print regions, resolve address to module/section, load module, mapping, gap, header, ...).

## 8. eh_parse.dll (150,528 B)
- Descriptor @0x180025000: `0x15100000384` -> version 0x384 (900), flags **0x151**.
- Init chain: PLUGIN.init 0x180001010 (alloc 0x278) -> ctor 0x180001040 -> main vtable 0x18001b7d8 -> [0] 0x1800020a0; event listener tables at obj+0x48 (event 3) and obj+0x4b (event 0).
- Behavior: "EH parse file" / "Load debug information from a TDS file"; on load (inf flag 0xb) parses exception-handling/unwind data (0x1800026d0, 0x18000de60, 0x18000da30); ctor picks processor-specific handlers (metapc 0xc, ARM-ish 0xd, generic) and registers magic 0x45485f5041525345.

## 9. pin_user.dll (171,008 B)
- Descriptor @0x180027020: `0x13000000384` -> version 0x384 (900), flags **0x130**.
- Init chain: PLUGIN.init 0x180001350 (alloc 0x990 dbg_plugmod_t, self-contained) -> main vtable 0x18001e3f0 -> [0] 0x180004ee0 (tail-calls vtable+0x20, returns 1); listener vtable 0x18001e428 at obj+0xd; hook_event_listener(1, obj+0x12f) and (8, obj+0xd); set_module_data @0x180028d60.
- Behavior: "PIN tracer" debugger for x86 ("metapc"); registers with the debugger subsystem, sets inf flags (0x40000000000/0x100000000000) only when the x86 processor check and FUN_18000a100 pass.

## 10. goomba.dll (175,616 B)
- Descriptor @0x18002b000: `0x11000000384` -> version 0x384 (900), flags **0x110**.
- Init chain: PLUGIN.init 0x180001020 (self-contained) -> main vtable 0x1800247f0 -> [0] 0x180003060 (returns 1); listener vtable 0x1800247d8 at obj+0x11; hexdsp callbacks registered via get_hexdsp()(0x23e, FUN_180002200, obj).
- Behavior: "gooMBA plugin for Hex-Rays decompiler" - Mixed Boolean Arithmetic deobfuscator; requires Hex-Rays (callui(7,0xdec0de00000004)==0xdec0de), registers action "goomba:run" ("De-obfuscate arithmetic expressions"), config keys MBA_RUN_AUTOMATICALLY, MBA_Z3_TIMEOUT, MBA_ORACLE_PATH, MBA_Z3_ASSUME_TIMEOUTS_CORRECT; VD_MSYNTH_PATH env triggers oracle synthesis then exit, VD_MBA_AUTO forces auto mode.

## 11. arm_mac_stub.dll (203,264 B)
- Descriptor @0x180030000: `0x13000000384` -> version 0x384 (900), flags **0x130**.
- Init chain: PLUGIN.init 0x180001000 (alloc 0x560 dbg_plugmod_t, self-contained) -> main vtable 0x1800264a0 -> [0] 0x180005780 (tail-calls vtable+0x20, returns 1); listener vtable 0x1800264d8 at obj+0xd; extra tables at obj+0x1e/0xa6/0xa9; hook_event_listener(1, obj+0xa6), (2, obj+0xa9), (8, obj+0xd); set_module_data @0x1800310b4.
- Behavior: "Remote ARM Mac OS debugger" ("Userland Mac OS X debugger plugin.") using proc module "arm_mac"/"macosx"; X0.. registers plus VFP/NEON register groups; gated on netnode_inited / miniidb / inf flag 3&0x100 / (inf5==0x19 and proc 0xd or -1).

## 12. mac_stub.dll (204,288 B)
- Descriptor @0x180030000: `0x13000000384` -> version 0x384 (900), flags **0x130**.
- Init chain: PLUGIN.init 0x1800012e0 (alloc 0x538 dbg_plugmod_t, self-contained) -> main vtable 0x180026050 -> [0] 0x1800053a0 (tail-calls vtable+0x20, returns 1); listener vtable 0x180026088 at obj+0xd; hook_event_listener(1, obj+0xa4) and (8, obj+0xd); set_module_data @0x180031534.
- Behavior: "Remote Mac OS X debugger" ("Userland Mac OS X debugger plugin.") using proc module "macosx"/"metapc"; x86-64 register groups (RAX, RBX, RCX...); same netnode/miniidb/inf gating as arm_mac_stub.

## 13. ios_user.dll (416,256 B)
- Descriptor @0x180062ee0: `0x13000000384` -> version 0x384 (900), flags **0x130**.
- Init chain: PLUGIN.init 0x1800011a0 (alloc 0x9f0) -> wrapper 0x180001d30 -> main vtable 0x18004f868 -> [0] 0x1800058f0 (tail-calls vtable+0x20, returns 1); listener vtable 0x18004f8a0 at obj+0xd; event listeners obj+0x138 (event 1) and obj+0x13b (event 2); hook_event_listener(1/2/8); set_module_data @0x1800630b0.
- Behavior: "Remote iOS debugger" built on the "Remote GDB debugger plugin" - ARM debugger speaking the GDB remote protocol; network transport via getaddrinfo/getnameinfo/freeaddrinfo; validates its processor/context (FUN_18000edc0) before installing itself as debugger.

## Notes
- All 13 descriptors were reached with the dumper; packed qword always `0x<flags>00000384` (SDK version 900).
- Flags observed: 0x101, 0x108, 0x110 (x3), 0x130 (x5), 0x140, 0x151 (x2).
- vtable first entries: rust 0x180002c90, picture_search 0x1800031e0, rtti 0x180001540, patfind 0x180006d10, svdimport 0x180006500, replay_user 0x180004270, dscu 0x18000e0e0, eh_parse 0x1800020a0, pin_user 0x180004ee0, goomba 0x180003060, arm_mac_stub 0x180005780, mac_stub 0x1800053a0, ios_user 0x1800058f0.
- Debugger-style DLLs (replay_user, pin_user, mac_stub, arm_mac_stub, ios_user) share the same skeleton: dbg_plugmod_t allocation, [0] vtable trampoline to vtable+0x20, event listener at +0xd, processor-gated registration and `set_module_data` + debugger install.
