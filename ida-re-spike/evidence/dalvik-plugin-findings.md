# dalvik_user.dll - PLUGIN descriptor and init chain

## Source
- DLL: `C:\Program Files\IDA Professional 9.3\plugins\dalvik_user.dll` (389,120 bytes; copied to a private work dir as read-only input)
- ImageBase: `0x180000000`; `PLUGIN` export VA: `0x18005E000` (RVA 0x5E000)
- Step 1 tool: pefile dump following the pattern of `C:\Users\palaa\code\ida-re\tools\dump_plugin_struct2.py`
- Step 2 tool: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\dalvik\dalvik-project` (analyzeHeadless + `DecompileSelected.java`), decompile output in `C:\Users\palaa\code\zerg-work\dalvik\decomp\`
- The shared projects `ida-re\ghidra-dll-project` and `ida-re\ghidra-project` were not touched.

## PLUGIN descriptor fields (24 qwords at 0x18005E000)
| idx | value | note |
|---|---|---|
| 0 | 0x13000000384 | packed dwords 0x384 / 0x13 |
| 1 | 0x1800010B0 | **init** (CODE, in .text) |
| 2 | 0 | |
| 3 | 0 | |
| 4 | 0x18004AF88 | -> string "Dalvik debugger plugin." |
| 5 | 0x18004AF88 | -> string "Dalvik debugger plugin." |
| 6 | 0x18004A9B0 | -> string "Dalvik debugger" |
| 7 | 0x18004A9C0 | data pointer (empty string "") |
| 8 | 0x18004ABE0 | -> string "General registers" |
| 9 | 0 | |
| 10 | 0x18004ABF4 | -> string "IP" |
| 11 | 0x20100000013 | packed dwords 0x13 / 0x201 |
| 12 | 0 | |
| 13 | 0 | |
| 14 | 0x1400000064 | packed dwords 0x64 / 0x14 |
| 15 | 0x138800000020 | packed dwords 0x20 / 0x1388 |
| 16 | 0x18004ABE0 | -> string "General registers" |
| 17 | 0 | |
| 18 | 0x18004E558 | data pointer (binary data, not a string) |
| 19 | 0x28 | |
| 20 | 0x4000000 | |
| 21 | 0x18004D768 | -> string "DEX" |
| 22 | 0x18004D760 | -> string "Dalvik" |
| 23 | 0xFFFFFFFF | -1 |

## Init pointer chain
1. **init** = descriptor[1] = `0x1800010B0` (`FUN_1800010b0`, decompiled to `dll_0x1800010b0_1800010b0.c`)
2. init is a **wrapper** that builds a `dbg_plugmod_t`/`dbg_t` object (0x640 bytes via `qalloc_or_throw`) and installs:
   - object vtable `PTR_FUN_18004BC88` at offset 0
   - secondary vtable `PTR_FUN_18004BCC0` at offset 0xD*8 = 0x68
   - **callback table** `PTR_FUN_18004AFE0` at offset 0xC5*8 = 0x628, registered with `hook_event_listener(1, &obj[0xC5], obj, 0)`
3. **callback table** @ `0x18004AFE0`; **first entry** = `0x180006230` (`FUN_180006230`) -> on event id 0xC it opens netnode `"$ dalvik debugger "` and rewrites its sup-values (`netnode_check` / `netnode_supset`).
4. Other first entries followed for completeness:
   - vtable `0x18004BC88`[0] = `0x180006B80` (thunk: calls virtual method at `*this+0x20`, returns 1)
   - vtable `0x18004BCC0`[0] = `0x180005650` (450-line `debugger_t` event dispatcher: `switch` on event code, e.g. case 0 `ev_init_debugger`, case 1 `ev_term_debugger`, plus `ev_bin_search`, `ev_set_dbg_options`, read/write registers, memory, breakpoints, threads, frames)

## Decompiled init behavior (0x1800010B0)
- Allocates and zeroes a 0x640-byte debugger module object; fills processor/register info from `get_ph()`, `get_ash()`, `get_eah()`; stores the interface name `"dalvik"` twice, register-class lists (`0x18005E040` "General registers", `0x18005E050`), and constants `0x1F`, `0xF`, `0x3F0000`.
- Sets the vtables/callback table as above, `obj[199] = obj`, then `set_module_data(&DAT_18005E220, obj)`.
- Only if the processor id (`*(int*)(ph+4)`) is `0x3C` (60) or `-1`: restores 15 saved sup-values from table `0x18004AC20` into netnode `"$ dalvik debugger "`, ORs flag `0x80000000000`, calls `hook_event_listener(1, ...)` and `hook_event_listener(8, obj+0xD, obj, 0)`, and publishes the object as `*dbg_exref = obj+0xF`.
- Otherwise it calls vtable[1] with (obj, 1) to destroy the object and returns NULL.
- Debug logging (when `debug_exref & 0x10000`): "dbg_plugmod_t created", "init_plugin() is successful", "remote " prefix for remote targets.

## Notable strings (selected)
- Plugin/UI: "Dalvik debugger", "Dalvik debugger plugin.", "Dalvik debugger configuration", "General registers", "IP", "Java locals", "Java instance field", "Java variable", "Dalvik", "DEX", file filter "Android application package|*.apk;|Android application manifest|AndroidManifest.xml"
- ADB/JDWP config keys: `ADB_PATH`, `ADB_LAUNCH_TIMEOUT`, `ADB_LAUNCH_COUNT`, `ADB_MAX_DUMP_LEN`, `ADB_CLIENT_TIMEOUT`, `ADB_APP_START`, `ADB_CONNECT`, `JDWP_WAIT_FOREVER`, `JDWP_HOST`, `ANDROID_ADB_SERVER_PORT`, `ANDROID_ADB_SERVER_ADDRESS`, `ANDROID_HOME`, `ANDROID_SDK_HOME`, `adb.exe`
- Transport/debug protocol: "TCP-connection to adb server", "host:transport:%s", "track-jdwp", "jdwp:%d", "JDWP-Handshake", "JDWP encoder", "am start -D -n '%s/%s' -a android.intent.action.MAIN -c android.intent.category.LAUNCHER", "getprop persist.sys.dalvik.vm.lib", "protocol fault (status %02x %02x %02x %02x?!)"
- Errors/messages: "IDB doesn't contain DEX information, it's impossible to debug it", "Sorry, the Dalvik module cannot read the process memory", "Sorry, the Dalvik module cannot write registers", "Please enter the PID of JDWP process to attach to", "Unable to set breakpoint at %a", "Deferring breakpoint. It will be set after the class '%s' is loaded."
- Netnode / metadata: "$ dalvik debugger ", "$ dex_meta", "$ dex_cmn", "$ dex_var", "dex_version", "DEVSERNUM", "dalvik_user.pdb", "dalvik_user.dll"
- IDC functions registered: `dalvik_get_local`, `dalvik_get_instance_fld`, `dalvik_get_array_size`, `dalvik_get_array_elem`, `dalvik_get_local_typed`
