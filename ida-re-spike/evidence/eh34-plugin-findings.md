# eh34.dll plugin analysis

- Target: `C:\Program Files\IDA Professional 9.3\plugins\eh34.dll`
- Size: 449024 bytes; SHA-256 `920755ED553459B628728AD56691B40FA7BF28CF4BB2878E5C0EE2127CD44114`
- Working copy: `C:\Users\palaa\code\zerg-work\eh34\eh34.dll`
- Private Ghidra project: `C:\Users\palaa\code\zerg-work\eh34\ghidra-project` (project `eh34`, Ghidra 12.2 PUBLIC, JDK 25). The shared projects `ida-re\ghidra-dll-project` and `ida-re\ghidra-project` were not opened or modified.
- Static analysis only; the DLL was not executed.

## 1. PLUGIN export descriptor (pefile)

`PLUGIN` export VA: `0x18006b070` (image base `0x180000000`). This is the only export.

Raw qword dump (`dump_plugin_struct2.py`, 24 qwords):

```
PLUGIN export VA: 0x18006b070 (image base 0x180000000)
  [ 0]        0x11000000384
  [ 1]          0x180051800 CODE (in .text)
  [ 2]                  0x0
  [ 3]                  0x0
  [ 4]          0x18005f160 -> string: Hex-Rays MSVC x64 C++ exception handling support
  [ 5]          0x18005f198 -> string: Hex-Rays MSVC x64 C++ exception handling support
  [ 6]          0x18005f1cc -> string: eh34
  [ 7]          0x18005f1d1 (data pointer)
  [ 8]   0xffffffff00009875
  [ 9]                  0x0
  [10]       0x2b992ddfa232
  [11]                  0x0
  ...
```

Interpreted as IDA SDK `plugin_t`:

| idx | field | value | note |
|---|---|---|---|
| 0 | version / flags (packed ints) | `0x384` (900) / `0x11` | version 900; flags = `PLUGIN_MOD (0x1) \| PLUGIN_HIDE (0x10)` |
| 1 | `init` | `0x180051800` | in `.text` |
| 2 | `term` | `0` | not set |
| 3 | `run` | `0` | no `run(argc, argv)` |
| 4 | `comment` | `0x18005f160` | "Hex-Rays MSVC x64 C++ exception handling support" |
| 5 | `help` | `0x18005f198` | same string |
| 6 | `wanted_name` | `0x18005f1cc` | "eh34" |
| 7 | `wanted_hotkey` | `0x18005f1d1` | empty string |

Entries `[8]` onward are adjacent data, not part of the descriptor.

## 2. Init pointer chain (Ghidra, private project)

`PLUGIN.init` -> wrapper/constructor -> callback table -> first entry:

1. **init** = `0x180051800` (`FUN_180051800`).
2. init allocates a `0xdb0`-byte object (`qalloc_or_throw`) and calls **wrapper/constructor** `FUN_1800533f0`.
3. `FUN_1800533f0` stores a **callback table** (vtable) pointer at object offset 0: `*param_1 = &PTR_FUN_18005fa10` (table VA `0x18005fa10`).
4. **First entry** of that table = `0x180005e20` (`FUN_180005e20`, decompiles to `return 1;`). Second entry = `0x1800542f0` (teardown/destructor: reinstalls the same table, calls `FUN_18000aa20`, `clr_module_data(DAT_18006b280)`, `FUN_180053770`, swaps vptr to `0x18005f200`, then optionally `qfree`).
5. The constructed object is registered through `set_module_data(&DAT_18006b280, obj)`; `0x18006b280` is zero-filled in the file image and is filled at runtime.

Note: `0x18005fa10` is not a pure pointer array - it holds two code pointers followed by embedded strings/data (`"hexx64"`, `"%a: compile-time impossibility"`, `"bad allocation"`, ...).

## 3. Decompiled init behavior

`FUN_180051800` (PLUGIN.init):

```c
undefined8 FUN_180051800(void)
{
  char cVar1;
  int iVar2;
  longlong lVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  undefined8 uVar6;

  lVar3 = get_ph();
  if (*(int *)(lVar3 + 4) == 0) {          // processor id == 0 (PLFM_386, x86/x64)
    cVar1 = getinf_flag(3,4);              // IDA inf flag bit
    if (cVar1 != '\0') {
      iVar2 = getinf(5);
      if (iVar2 == 0xb) {                  // IDA inf field 5 == 0xB
        iVar2 = getinf(99);
        if ((iVar2 != 0xb0) && (iVar2 != 0x100)) {   // inf field 99 not 0xB0/0x100
          lVar3 = find_plugin("hexx64",1); // Hex-Rays x64 decompiler plugin
          if (lVar3 != 0) {
            puVar4 = (undefined8 *)qalloc_or_throw(0xdb0);
            puVar5 = (undefined8 *)0x0;
            if (puVar4 != (undefined8 *)0x0) {
              puVar5 = FUN_1800533f0(puVar4);   // constructor/wrapper
            }
            uVar6 = set_module_data(&DAT_18006b280,puVar5);  // register with hexx64 module data
            return uVar6;
          }
        }
      }
    }
  }
  return 0;
}
```

Behavior summary:

- Runs only on an x86/x64 processor (`get_ph()->id == 0`), with an IDA inf flag bit set (`getinf_flag(3,4)`), `getinf(5) == 0xB`, and `getinf(99)` not in `{0xB0, 0x100}`. Exact IDA field names depend on the matching SDK header; values are reported literally.
- Requires the `hexx64` plugin (Hex-Rays x64 decompiler) to be loaded (`find_plugin("hexx64", 1)`); otherwise returns 0.
- Allocates and constructs a 0xdb0-byte plugin object, registers it as module data at `0x18006b280`, and returns the `set_module_data` result.

Constructor `FUN_1800533f0` highlights:

- Stores `get_ph()`, `get_ash()`, `get_eah()` into object fields 1-3, zeroes fields 4-0xc, sets the vptr.
- Calls `FUN_180051930(obj+0xd, obj)` (sub-object init).
- Reads the `"$ PE header"` netnode (`netnode_check` / `netnode_valobj`, expects a 0xf8-byte PE header blob) and validates header fields.
- Initializes two sub-structures: `FUN_180050680(&obj[0x66], obj[99]+0x40)` and `FUN_180050680(&obj[0xf4], obj[0xf1]+0x40)`.
- Calls `FUN_18000a080(obj+0xd, obj[0x17])` and `FUN_18000a300()` (metadata/cache parsing).
- Installs decompiler extension callbacks through `get_hexdsp()`: index `0xCB` once, then index `0xCD` for each dword of table `0x18006b000` (first dwords: `0xB, 0x2, 0x13, 0x14, 0x15, 0x16, 0x30, 0x6, 0x9, 0x8, 0xA, 0x6C, 0x6E, ...`). Note `0x18006b000 + 14*8 = 0x18006b070`, i.e. the table sits immediately before the PLUGIN descriptor.
- Finalizes with `FUN_18000a1b0` / `FUN_18000a530`.

## 4. Notable strings

Descriptor / identity:

- `Hex-Rays MSVC x64 C++ exception handling support`
- `eh34`, `eh34_dev`, `eh34 options`
- `Plugins/x64 C++ exception handling`
- `$ eh34 metadata`
- `CxxThrowException`

Diagnostics:

- `eh34_backbone_hook_t::install_filter() called while filter is already installed`
- `eh34_backbone_hook_t::%s(%a)`
- `[WARN] populate_eh34_caches failed: %s, disabling C++ exception analysis`
- `[WARN] rebuild_cache failed: %s, disabling C++ exception analysis`
- `EH3[%a]: bad magic number %08X`
- `EH3[%a]: incongruous max_state / ea [2]`
- `EH3[%a]: incongruous num_try_blocks / ea [2]`
- `EH3[%a]: incongruous num_ip_to_state_entries / ea [2]`
- `eh34_func_range_state_info_t::initialize: expected code %d to have zero offset in prolog`
- `preprocess_eh34_state: state %d is not a descendant of the root state %d min %d`
- `C++ exceptions not shown because they made the function too large`
- `Absent C++ exception handlers: %s`
- `Hidden C++ exception states: %s`

User-visible options / helpers:

- `C++ exceptions global settings`, `C++ exceptions per-function settings`
- `[EH34] Now globally %s, %s wind states, warning type = %s, %s hidden states. Refresh pseudocode views to see changes.`
- Helper names: `__eh34_try`, `__eh34_wind`, `__eh34_catch`, `__eh34_catch_type`, `__eh34_catch_ellipsis`, `__eh34_unwind`, `__eh34_throw`, `__eh34_enter_wind_state`, `__eh34_enter_try_state`, `__eh34_exit_wind_state`, `__eh34_exit_try_state`, `__eh34_continue_unwinding`, `__eh34_propagate_exception_into_caller`, `__eh34_caught`, `__eh34_caught_type`, `__eh34_caught_ellipsis`, `__eh34_scope_strut`, `__eh34_try_continuation`

## 5. Imports (context)

From `ida.dll`: `get_ph`, `get_ash`, `get_eah`, `getinf`, `getinf_flag`, `find_plugin`, `set_module_data`, `clr_module_data`, `get_hexdsp`, `netnode_check`, `netnode_valobj`, `qalloc_or_throw`, `qfree`, `hook_event_listener`, `get_func_ranges`, `lock_func_range`, `decode_insn`, `get_tinfo_property`, etc. Runtime: `MSVCP140.dll`, `VCRUNTIME140.dll`, `VCRUNTIME140_1.dll` (`__CxxFrameHandler4`), `KERNEL32.dll`, `api-ms-win-crt-*`.
