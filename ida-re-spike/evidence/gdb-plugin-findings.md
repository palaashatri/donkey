# gdb_user.dll - PLUGIN descriptor and init chain

Target: `C:\Program Files\IDA Professional 9.3\plugins\gdb_user.dll`
Image base: `0x180000000`. Method: pefile dump of the `PLUGIN` export (`dump_plugin_struct2.py`), then Ghidra 12.2 headless decompilation in a private project (`C:\Users\palaa\code\zerg-work\gdb\gdb_user_private`) with `DecompileSelected.java`.

## 1. PLUGIN export descriptor

`PLUGIN` export VA: `0x18004c000` (qwords read from the export address):

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x13000000384` | packed version/flags (low dword `0x384`, high dword `0x13`) |
| 1 | `0x1800011e0` | **init** (code, .text) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x18003cc00` | comment -> "Remote GDB debugger plugin" |
| 5 | `0x18003cc00` | help -> "Remote GDB debugger plugin" |
| 6 | `0x18003c9d0` | wanted_name -> "Remote GDB debugger" |
| 7 | `0x18003c9e4` | wanted_hotkey -> "" (empty string) |
| 8 | `0x18003c9e4` | data pointer (empty string) |
| 9 | `0x18003f350` | opaque data pointer (bytes `10 24 01 ...`) |
| 10 | `0x1` | integer field |
| 11 | `0x18001a6f0` | code pointer |
| 12 | `0xffffffffffffffff` | -1 |
| 13 | `0xffffffff` | 0xffffffff |
| 14/15 | `0x180042238` / `0x180035c30` | "getaddrinfo" + code thunk |
| 16/17 | `0x180042248` / `0x180036090` | "getnameinfo" + code thunk |
| 18/19 | `0x180042258` / `0x180035bd0` | "freeaddrinfo" + code thunk |

Entries 14-19 are adjacent dynamic-import thunk pairs; they may lie just past the plugin_t proper - field semantics after idx 9 are not certain.

## 2. Init pointer chain

1. `PLUGIN.init` = **`0x1800011e0`** (`FUN_1800011e0`).
2. Wrapper `0x1800011e0` builds a `dbg_plugmod_t` (0x898 bytes, `qalloc_or_throw`) and installs callback tables:
   - `+0x00`: **`0x18003d398`** (main plugmod vtable)  <- callback table
   - `+0x68`: `0x18003d3d0` (debugger event vtable)
   - `+0xE0`: `0x18003ccb8`
   - `+0x748`: `0x18003ccf0`
   - `+0x880`: `0x18003cc88` (event-listener vtable)
3. Callback table `0x18003d398`, first entry: **`0x180004980`**.

Table `0x18003d398` entries: `180004980, 1800024f0, 180002ea0, 1800028c0, 1800028c0, 180002de0, 180004a30, 180002fd0, 180002418, 180002dc0, 1800026b0`.

## 3. Decompiled behavior

### init wrapper `FUN_1800011e0`
- Allocates and zero-initializes the 0x898-byte `dbg_plugmod_t`; stores `get_ph()`, `get_ash()`, `get_eah()` handles at +8/+0x10/+0x18.
- Fills option fields (timeouts 0x1f/8, masks 0x1000/0x10000, magic `0x23fa2110d445`, name `"gdb"` at `0x18003d434`, empty hotkey string at `0x18003c9e4`).
- Installs the vtables above, initializes embedded sub-objects, registers module data: `set_module_data(&DAT_18004c1f0, plugmod)`.
- If `debug_exref` flag 0x10000 is set, logs `"%s: dbg_plugmod_t created"`.
- On success (`FUN_180007a70()` true and netnode/miniidb checks pass): `hook_event_listener(1, plugmod+0x880, plugmod, 0)`, sets flag `0x40000000000`, logs `"%s: init_plugin() is successful"`, `hook_event_listener(8, plugmod+0x68, plugmod, 0)`, and publishes `dbg_exref = plugmod+0x78`. On failure it calls vtable+8 (`FUN_1800024f0`, destructor) and returns NULL.

### First callback-table entry `FUN_180004980`
```c
undefined8 FUN_180004980(longlong *param_1) {
  undefined8 uVar1 = (**(code **)(*param_1 + 0x20))();   // vtable slot 4 = 0x1800028c0
  return CONCAT71((int7)((ulonglong)uVar1 >> 8), 1);     // always returns true
}
```
A thin trampoline: dispatches to vtable slot `+0x20` (entry 4, `0x1800028c0`) and forces a success (bool true) return.

### Second entry `FUN_1800024f0` (destructor, called from init's failure path)
- Reinstalls vtables, logs `"%s: dbg_plugmod_t deleting..."`, clears `dbg_exref`, `clr_module_data(DAT_18004c1f0)`, removes event listeners, tears down sub-objects, and `qfree`s the plugmod (unless flags 1/4 say otherwise).

## 4. Notable strings
- Plugin identity: `Remote GDB debugger plugin`, `Remote GDB debugger`, `dbg_gdb`, `$ gdb options`
- Imported networking: `getaddrinfo`, `getnameinfo`, `freeaddrinfo`
- Log/lifecycle: `%s: dbg_plugmod_t created`, `%s: init_plugin() is successful`, `%s: dbg_plugmod_t deleting...`
- Remote protocol: `GDB: Register layout (provided by the remote GDB stub)`, `GDB: Register layout (loaded from %s)`, `GDB: can't retrieve library list from remote`, `GDB: auxv`, `GDB: Testing support for 'p' packet`, `GDB: Detecting registers present in 'g' packet`, `GDB: The code at 0x%a differs between the database and the debugger backend.`, `gdb_arch.cfg`, `dbg_gdb.cfg`
- UI/actions: `Send a command to GDB monitor`, `gdb:sendMonitorCmd`, `SetGDBExtConfig`, `SetGDBReplay`, `TITLE Remote GDB debugger information`, `TITLE Debugger warning`
- External debugger: `Could not start external debugger with command line:`, `External debugger died, exit code %d`
