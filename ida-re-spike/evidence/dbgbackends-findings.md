# win32_user.dll / windbg_user.dll - PLUGIN descriptors and init chains

Targets (image base `0x180000000` for both):

- `C:\Program Files\IDA Professional 9.3\plugins\win32_user.dll` (191,488 bytes)
- `C:\Program Files\IDA Professional 9.3\plugins\windbg_user.dll` (207,360 bytes)

Method: `ida-re\tools\dump_plugin_struct2.py` for the `PLUGIN` export qwords, then Ghidra 12.2 headless analysis in private projects
`C:\Users\palaa\code\zerg-work\dbgbackends\win32_user_private` and
`C:\Users\palaa\code\zerg-work\dbgbackends\windbg_user_private`, with `DecompileSelected.java`.
The shared `ida-re\ghidra-dll-project` and `ida-re\ghidra-project` were not opened or modified. Static analysis only; neither DLL was executed.

---

## 1. win32_user.dll

### 1.1 PLUGIN export descriptor

`PLUGIN` export VA: **`0x18002c000`**.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x13000000384` | packed descriptor dwords: **version `0x384` (900)**, **flags `0x130`** |
| 1 | `0x180001310` | **init** (code in `.text`) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x1800236a8` | comment -> `"Userland win32 debugger plugin"` |
| 5 | `0x1800236a8` | help -> `"Userland win32 debugger plugin"` |
| 6 | `0x180023690` | wanted_name -> `"Local Windows debugger"` |
| 7 | `0x1800236a7` | wanted_hotkey -> empty string (NUL at this address) |

The packed qword splits as `(flags << 32) | version`: high dword **`0x130`**, low dword **`0x384`**. Qwords from index 8 onward are adjacent data, not `plugin_t` fields (e.g. `[8] = 0xffffffff`).

### 1.2 Init pointer chain

1. `PLUGIN.init` = **`0x180001310`** (`FUN_180001310`). It is itself the wrapper/constructor: it does not tail-call a separate constructor.
2. The wrapper allocates a **`0x630`-byte** `dbg_plugmod_t` with `qalloc_or_throw`.
3. Object **callback table at `+0x00`** = **`0x180023ee8`**. Its first qword is **`0x180004d80`**.
4. First entry `FUN_180004d80` is a trampoline:

   ```c
   undefined8 FUN_180004d80(longlong *param_1) {
     undefined8 uVar1 = (**(code **)(*param_1 + 0x20))();
     return CONCAT71((int7)((ulonglong)uVar1 >> 8), 1);
   }
   ```

   `+0x20` is table entry 4 = **`0x180003480`**. The trampoline returns bool true regardless of the callee's low byte.
5. Secondary debugger-event table at **`+0x68`** = **`0x180023f20`**; first entry **`0x180003ac0`** (`debugger_t` event dispatcher).

### 1.3 Decompiled init behavior (`FUN_180001310`)

- Allocates/zeroes the `0x630` object; stores `get_ph()`, `get_ash()`, `get_eah()` at `+8/+0x10/+0x18`.
- Fills backend options: timeout `0x1f`, interface name `"win32"` at `+0x80`, processor name `"metapc"` at `+0x90`, magic `0x23fa184d0000` at `+0x98`, register-description pointers `0x18002cb30` / `0x18002cb70` at `+0xa0/+0xb0`, and masks `0x1000` / `0x10000`.
- Installs object table `0x180023ee8` at `+0`, event table `0x180023f20` at `+0x68`, initializes an embedded subobject at `+0xe0` (`FUN_180007090`), then registers the object through `set_module_data` at `DAT_18002dca0`.
- If `debug_exref & 0x10000` is set, logs `"%s: dbg_plugmod_t created\n"` (with `"remote "` prefix when the target flag bit is set).
- Calls backend probe/setup **`FUN_1800135e0`**. That function checks/sets up the native Win32 backend, acquires `SeDebugPrivilege`, resolves `ntdll.dll` APIs (`NtSystemDebugControl`, `NtLoadDriver`, `NtUnloadDriver`, `RtlAdjustPrivilege`, `NtCreateFile`, `NtDeviceIoControlFile`), loads `psapi.dll`, and resolves `OpenThread`, `GetThreadDescription`, and the `Wow64*ThreadContext*` APIs. It returns true when the backend state flags are nonzero.
- If the probe succeeds, init additionally requires: initialized netnode, non-mini IDB, `getinf_flag(3,0x100) == 0`, `getinf(5) == 0xb`, processor id `0` or `-1`, and a valid `$ PE header` netnode blob (0xf8 bytes, header checks).
- On success it sets `obj[0x13] |= 0x100000000000` (object offset `+0x98`), sets byte `+0xc9 = 0xb`, logs `"%s: init_plugin() is successful\n"`, calls `hook_event_listener(8, obj+0x68, obj, 0)`, and publishes `*dbg_exref = obj+0x78`.
- On failure it dispatches through object vtable `+8` (`0x180003160`) with `(obj, 1)` and returns NULL.

### 1.4 Notable strings (selected, with VAs)

- Identity: `"Local Windows debugger"` @ `0x180023690`; `"Userland win32 debugger plugin"` @ `0x1800236a8`; `"win32"` @ `0x180023ff4`; `"win32_user.pdb"` @ `0x180026fa4`; `"win32_user.dll"` @ `0x18002a682`.
- Lifecycle/logging: `"%s: dbg_plugmod_t created"` @ `0x180023fb0`; `"%s: init_plugin() is successful"` @ `0x180023fd0`; `"%s: dbg_plugmod_t deleting..."` @ `0x180024008`; `"%s: debugger_t::ev_init_debugger (%s,%d,)"` @ `0x180024028`; `"%s: debugger_t::ev_term_debugger"` @ `0x180024058`.
- Native debug API: `DebugActiveProcess`, `ContinueDebugEvent`, `WaitForDebugEvent`, `SuspendThread`, `ResumeThread`, `GetThreadContext`, `SetThreadContext`, `ReadProcessMemory`, `WriteProcessMemory`, `OpenProcess`, `Wow64GetThreadContext`, `Wow64SetThreadContext`, `GetThreadDescription`.
- Privilege / kernel support: `"SeDebugPrivilege"` @ `0x180025310`; `"Cannot set debug privilege: %s."` @ `0x180025330`; `"Failed to acquire 'load driver' privilege, please run as admin!"` @ `0x18002495e`; `"Failed to acquire 'debug' privilege, is system booted in /debug mode?"` @ `0x1800249be`; `"Failed to load 'kldbgdrv', please use local kernel debugging at least once!"` @ `0x180024a1e`; `NtSystemDebugControl`, `NtLoadDriver`, `NtUnloadDriver`, `RtlAdjustPrivilege`.
- Stack / exceptions: `"Stack view"` @ `0x180024398`; `"Structured exception handlers"` @ `0x180024188`; `"Failed to build the SEH list for thread %08X"` @ `0x180024328`.
- Breakpoints: `"%a: breakpoint vanished from memory"` @ `0x180024c98`; `"dbg_add_bpt(type=%d, ea=%a, len=%d) => %d"` @ `0x180025e58`; `"dbg_del_bpt(type=%d, ea=%a) => %d"` @ `0x180025e88`.
- Register groups: `"General registers"`, `"Segment registers"`, `"FPU registers"`, `"MMX registers"`, `"XMM registers"`, `"YMM registers"`.

---

## 2. windbg_user.dll

### 2.1 PLUGIN export descriptor

`PLUGIN` export VA: **`0x18002f000`**.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x13000000384` | packed descriptor dwords: **version `0x384` (900)**, **flags `0x130`** |
| 1 | `0x180001330` | **init** (code in `.text`) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x180025760` | comment -> `"WinDbg debugger plugin"` |
| 5 | `0x180025760` | help -> `"WinDbg debugger plugin"` |
| 6 | `0x180025730` | wanted_name -> `"Windbg debugger"` |
| 7 | `0x180025740` | wanted_hotkey -> empty string (NUL at this address) |

Again the packed qword splits as `(flags << 32) | version`: high dword **`0x130`**, low dword **`0x384`**. Qwords from index 8 onward are adjacent data, not `plugin_t` fields (e.g. `[8] = 0x180025c50` -> `"KitsRoot10"`, followed by `"KitsRoot81"` and `"KitsRoot"`).

### 2.2 Init pointer chain

1. `PLUGIN.init` = **`0x180001330`** (`FUN_180001330`). It is itself the wrapper/constructor.
2. The wrapper allocates a **`0x1078`-byte** `dbg_plugmod_t` with `qalloc_or_throw`.
3. Object **callback table at `+0x00`** = **`0x180025cf8`**. Its first qword is **`0x180004c60`**.
4. First entry `FUN_180004c60` is the same trampoline shape as win32:

   ```c
   undefined8 FUN_180004c60(longlong *param_1) {
     undefined8 uVar1 = (**(code **)(*param_1 + 0x20))();
     return CONCAT71((int7)((ulonglong)uVar1 >> 8), 1);
   }
   ```

   `+0x20` is table entry 4 = **`0x180004810`**; the trampoline forces a true return.
5. Secondary debugger-event table at **`+0x68`** = **`0x180025d30`**; first entry **`0x1800036f0`** (`debugger_t` event dispatcher).
6. Separate event-listener table at **`+0xf38`** = **`0x1800257b0`**; first entry **`0x1800047f0`**:

   ```c
   undefined8 FUN_1800047f0(longlong param_1,longlong param_2) {
     if (param_2 == 0xc) {
       FUN_180004c80(*(longlong *)(param_1 + 0x10));
     }
     return 0;
   }
   ```

   It reacts only to event id `0xc`.

### 2.3 Decompiled init behavior (`FUN_180001330`)

- Allocates/zeroes the `0x1078` object; stores `get_ph()`, `get_ash()`, `get_eah()` at `+8/+0x10/+0x18`.
- Fills backend options: timeout `0x1f`, interface name `"windbg"` at `+0x80`, processor name `"metapc"` at `+0x90`, magic `0x23fa09417051` at `+0x98`, register-description pointers `0x18002fbb0` / `0x18002fbf0` at `+0xa0/+0xb0`, and masks `0x1000` / `0x1030000`.
- Installs object table `0x180025cf8` at `+0`, event table `0x180025d30` at `+0x68`, initializes an embedded subobject at `+0x1c` (`FUN_180008550`), installs the event-listener table `0x1800257b0` at `+0xf38` (with back-pointer) and another embedded table `0x180025ce8` at `+0xf50`, zeroes the following `0x104` bytes, sets `+0x106c = 0`, `+0x1070 = 0x80`, `+0x1074 = 0`, then registers the object through `set_module_data` at `DAT_180030f70`.
- If `debug_exref & 0x10000` is set, logs `"%s: dbg_plugmod_t created\n"` (with `"remote "` prefix when the target flag bit is set).
- Calls backend probe **`FUN_180002dc0(obj)`**. The probe requires processor id `0` or `-1`; checks netnode initialized, non-mini IDB, `getinf_flag(3,0x100) == 0`, `getinf(5) == 0xb`, and `$ PE header` sanity; it also consults the `$ windbg_params` netnode and calls `FUN_180002ff0()` while setting bits in `+0x98`. It then hooks event listeners 1 (`obj+0xf38`) and 6 (`obj+0xf50`), sets byte `+0xc9 = 0xb`, sets `+0x98 |= 0x100000000000`, and returns `0x100000000001`.
- On probe failure the init path dispatches through object vtable `+8` (`0x180002140`) with `(obj, 1)` and returns NULL.
- On success it logs `"%s: init_plugin() is successful\n"`, calls `hook_event_listener(8, obj+0x68, obj, 0)`, and publishes `*dbg_exref = obj+0x78`.

### 2.4 Notable strings (selected, with VAs)

- Identity: `"Windbg debugger"` @ `0x180025730`; `"WinDbg debugger plugin"` @ `0x180025760`; `"windbg"` @ `0x18002607c`; `"windbg_user.pdb"` @ `0x180029ea8`; `"windbg_user.dll"` @ `0x18002da32`.
- dbgeng / Debugging Tools: `"dbgeng.dll"` @ `0x180025ba8` and `0x180025ca8`; `"windbg.exe"` @ `0x180025bb8`; `"Debugging Tools for Windows"` @ `0x180025bd8`; `"Debugging Tools for Windows (x64)"` @ `0x180025bf8`; `"DebugCreate"` @ `0x180025cc8`; `"DebugConnect"` @ `0x180025cd8`; `"Windbg: using debugging tools from '%s'"` @ `0x180027e70`.
- Modes/options: `"kernel mode"` @ `0x180027308`; `"kernel mode (reconnect/initial-break)"` @ `0x180027330`; `"Enables non-invasive attach to user-mode processes"`; `"$ windbg_params"` @ `0x180025d40`.
- Session states: `DEBUG_SESSION_ACTIVE`, `DEBUG_SESSION_END_SESSION_ACTIVE_TERMINATE`, `DEBUG_SESSION_END_SESSION_ACTIVE_DETACH`, `DEBUG_SESSION_END_SESSION_PASSIVE`, `DEBUG_SESSION_END`, `DEBUG_SESSION_REBOOT`, `DEBUG_SESSION_HIBERNATE`, `DEBUG_SESSION_FAILURE`.
- Commands/UI: `"WINDBG"` @ `0x180026aa0`; `"WINDBG - Send a command to WinDbg"` @ `0x180026aa8`; `"Enter a WinDbg command"` @ `0x180026ad0`; `"WinDbg command"` @ `0x180027708`; `"windbg:command"` @ `0x180027718`; `"dbgeng>%s"` @ `0x1800278f0`; `"Could not send command to dbgengine."` @ `0x1800278c8`.
- Errors: `"Could not initialize WinDbg engine <%s> with error:"` @ `0x180027eae`; `"Please make sure you have the latest Debugging Tools from Microsoft."` @ `0x180027eed`; `"Failed to initialize debugger!"` @ `0x180028186`; `"No runnable debuggees!"` @ `0x180027918`.
- Lifecycle/logging: `"%s: dbg_plugmod_t created"` @ `0x1800262c0`; `"%s: init_plugin() is successful"` @ `0x1800262e0`; `"%s: dbg_plugmod_t deleting..."` @ `0x180026310`; `"%s: debugger_t::ev_init_debugger (%s,%d,)"` @ `0x180026330`; `"%s: debugger_t::ev_term_debugger"` @ `0x180026360`.
- Register groups: `"General registers"`, `"Segment registers"`, `"FPU registers"`, `"MMX registers"`, `"XMM registers"`, `"YMM registers"`.

---

## Common observations

- Both plugins are native Win32 debugger backends with identical packed descriptor headers (`version 900`, `flags 0x130`) but different init routines/object sizes (`0x630` win32 vs `0x1078` windbg).
- Both main callback tables start with a trampoline to vtable `+0x20` and force a true return.
- Both second-level tables (`+0x68`) start with a large `debugger_t` event dispatcher covering the debugger event ids (init/term, breakpoints, registers, memory, threads, frames, binary search, options, etc.).
- `windbg_user.dll` additionally wires an event-listener table at `+0xf38` whose first entry handles event `0xc`.
