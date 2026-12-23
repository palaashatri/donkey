# Reverse engineering IDA Pro 9.3 (Windows x64)

Static analysis of the installed IDA Professional 9.3 application. IDA was **not executed** during this
investigation; every statement below comes from static evidence (Ghidra decompilation, PE metadata,
string/data references), and the few inferences are marked as such.

## 1. Target identity (observed)

| Artifact | Bytes | SHA-256 |
|---|---|---|
| `ida.exe` (GUI front-end) | 6,727,680 | `59918c6cc7cd825e2825eeb93f633fb33d162de84047d2f270153e892faddead` |
| `ida.dll` (engine) | 34,590,720 | `c73b7eba74b55b834f5b5aa024c33d6d83009166fffc79c6d83fa3a70da327a1` |

- `ida.exe` version resource: `9.3.26.0213`, company `Hex-Rays SA`, description
  "The Interactive Disassembler", OriginalFilename **`ida64.exe`** (the on-disk name is `ida.exe`,
  but it is a 64-bit binary).
- `ida.exe`: PE AMD64, GUI subsystem, image base `0x140000000`, entry `0x14036bfa0`.
- `ida.dll`: PE AMD64, image base `0x100000000`, `.text` virtual size `0x1987696` (~26.7 MB).

## 2. Method and tooling

- **REA 7.2.0** CLI (`npx rea-agents@latest`) with the **Ghidra 12.2** native provider:
  - `analyze ida.exe` â†’ binary overview
    (Evidence `ev_7b8a722ab5d2e573d9715f11a1835071464ab4277ef85a4521c6c021bf4bf394`),
    17,896 procedures / 14,135 strings.
  - `function ida.exe 0x14002d030` â†’ complete function dossier
    (Evidence `ev_35174ee7cfcba29cda7a60928e6b77b50185d40fd6a9e0fb53c749beeb7ae703`,
    parent `ev_b3b8ba17255cfd85b51bdf4fe91ec1c4a512da804d7df6fb45b99a8b3d7e8e7b`).
  - `inspect-native-exports ida.dll`
    (Evidence `ev_2801d9207c4b029b44b706fa312c2cac08483fe69f00a6ad60f77027be9ad0a4`).
  - `inspect-binary-hardening ida.exe`
    (Evidence `ev_1be98a829deeb372de8059dd804b7a09086e68e706a99bd6d18a30e4b4ebcbde`).
- **GhidraMCP** headless (Ghidra 12.1.4 + JDK 21) driving `ida.exe` in a persistent project for
  targeted decompilation of ~20 functions selected through string xrefs.
- **pefile** for PE headers, sections, imports and exports.
- Raw ASCII string extraction from both binaries.
- **ida.dll deep-dive (second pass)**: `REA analyze` on `ida.dll` with a 30-minute startup budget
  (`REA_GHIDRA_STARTUP_TIMEOUT_MS=1800000`) ran Ghidra 12.2 analysis but failed three ways: first at
  Ghidra's checkpoint with `Can't checkpoint with locked buffers (1 locks found)`
  (`failure_kind: process`); then twice with `resource_constraint`
  (`java.lang.OutOfMemoryError: Java heap space`), the second time with
  `GHIDRA_HEADLESS_MAXMEM=8G`; and finally with `provider_timeout` (Ghidra did not finish
  import+analysis within 30 minutes, no OOM confirmed). A fourth attempt with an 8 GB heap and a
  60-minute deadline **succeeded**, producing REA Evidence
  `ev_d5062baf5509b622b6f6e0c7b2e40224b688bdd91945e27042e0b8da0b264fa6` for `ida.dll`
  (provider `rea-workflow` over Ghidra 12.2, subject SHA-256 `c73b7eba…`). Instead,
  `analyzeHeadless` imported `ida.dll` with `-noanalysis` into a project and a post-script
  (`tools/ghidra-scripts/DecompileSelected.java`) resolved six exported functions by name and
  decompiled them on demand. That path succeeded and its output is in `evidence\dll-decomp\`.

## 3. Architecture

Official IDA facts: `ida.exe` is a thin Qt 6 GUI over the engine library. This is confirmed by the
import tables: 4,048 imported functions, of which 1,621 from `Qt6Widgets.dll`, 602 from `Qt6Core.dll`,
543 from `Qt6Gui.dll`, and **1,061 from `ida.dll`** (the SDK: `get_segment_alignment`,
`get_func_name`, `get_name_ea`, `load_nonbinary_file`, `interr`, â€¦).

```mermaid
flowchart LR
  subgraph GUI["ida.exe (Qt6 front-end)"]
    U["Qt Widgets dialogs<br/>(uic-generated ui_* classes)"]
    L["license / EULA gate"]
    P["plugin manager UI"]
  end
  subgraph ENG["ida.dll (engine, 1,897 exports)"]
    SDK["IDA SDK API<br/>add_*/get_*/set_*/q*"]
    LM["license manager"]
    DB[("database (.idb/.i64)")]
    DEC["decompiler core<br/>(CLP constraints)"]
  end
  U --> SDK
  L --> LM
  P --> SDK
  SDK --> DB
  SDK --> DEC
  DEC --> CLP["clp64.dll"]
  DEC --> Z3["libz3.dll"]
  SDK --> CLANG["libclang.dll (C parser)"]
  GUI --> QT["Qt6*.dll"]
  I32["ida32.dll (32-bit engine)"] -.parallel build.-> SDK
```

The decompiler is split per architecture into plugin modules in `plugins\`: `hexx64.dll` (3.39 MB,
x86-64), `hexarm.dll`, `hexmips.dll`, `hexppc.dll`, `hexarc.dll`, `hexrv.dll`, `hexv850.dll`.
`ida.dll` exposes the dispatcher around them: `get_hexdsp` / `set_hexdsp` plus the `hexplace_t__*`
location methods. Other notable plugin modules: `idapython3.dll` (Python), `dbg.dll` +
`gdb_user.dll` / `win32_user.dll` / `windbg_user.dll` (debuggers), `dwarf.dll`, `pdb.dll`,
`idaclang.dll`, `objc.dll`, `swift.dll`, `rust.dll`, `golang.dll`.

Supporting modules observed on disk (sizes, MB): `libclang.dll` 50.49, `ida.dll` 32.99,
`ida32.dll` 32.88, `libz3.dll` 16.52, `clp64.dll` 2.99, `idalib.dll`/`idalib32.dll` 1.28,
`libdwarf.dll` 0.6, `libSwiftDemangle.dll` 0.4, `librustdemangle.dll` 0.03.
The decompiler's constraint engine is not `clp64.dll`: that module is COIN-OR CLP 1.17.10, a
linear-programming solver (F136). A Z3 solver (`libz3.dll`) and an embedded Clang
(`libclang.dll`) are shipped as separate engine components.

`ida.exe` exports only three symbols: `entry` (`0x14036bfa0`), `tree_sitter_c` (`0x14036aba0`) and
`callui` (data at `0x140609328`).

`ida.dll` exports **1,897 functions** (Evidence `ev_2801d9â€¦0a4`), the classic IDA SDK surface:
`MD5Init/MD5Update/MD5Final`, `add_byte`, `add_dword`, `add_cref`, `add_dref`, `add_entry`,
`add_frame_member`, `add_func_ex`, `add_idc_class`, `add_idc_func`, `add_idc_gvar`, `add_mapping`, â€¦

## 4. Findings (each with evidence)

### F1. Startup license/EULA gate â€” `FUN_14002d030` @ `0x14002d030`
Evidence: REA function dossier (`ev_35174eeâ€¦703`): 648 instructions, 65 basic blocks,
53 callees, 2 callers, 20 referenced strings.

Observed behavior (from the Ghidra pseudocode):
1. Builds `<IDADIR>/license.txt` (`idadir(0)` + `qmakepath`) and checks it with `qfileexist`.
   Missing file â†’ fatal path (`FUN_140028050` prints "The license.txt file is missing or unreadable,
   cannot continue").
2. Reads the registry value **`EULA 90`** (`reg_int_op("EULA 90",â€¦)`) for EULA acceptance.
   If not accepted: in batch mode it refuses ("License not yet accepted, cannot run in batch mode");
   otherwise it shows the agreement dialog ("You have to agree with the license in order to use IDA")
   and, after acceptance, persists `EULA 90 = 1` and shows a message box
   "Interactive Disassembler (64-bit)".
3. Calls `get_license_manager()` (an `ida.dll` import) and queries the current license through a
   vtable slot (`+0x50` on the singleton).
4. Renders the license display: `"Version %s"` + `" Windows x64 (64-bit address size)"`,
   `"License expires on " + qstrftime("%Y-%m-%d")`, and a license ID formatted with
   `"%02X-%02X%02X-%02X%02X-%02X"` from the first 8 bytes of the license record.

Why it matters for RE: this is IDA's whole startup trust chain in one function: file check â†’
registry EULA flag â†’ `ida.dll` license manager â†’ UI. It shows where IDA treats "licensed" as a
prerequisite to even constructing the application, and it documents the on-disk license record layout
(first bytes = license ID fields).

### F2. About dialog (Qt uic class `ui_dialog_t` / `AboutDialog`) â€” `FUN_14002c750` @ `0x14002c750`
Builds the about box from widgets: icon label (`:/IDAG/resources/appico_large.png` from the Qt
resource system), and labels `product`, `version`, `copyright`, `license`, `comments`, `url`, plus
`demo_limitations`. Text literals decompiled in `FUN_14002c4f0`:
`<b>IDA - The Interactive Disassembler</b>`, `(c) 2026 Hex-Rays SA`, `Experimental version`,
`www.hex-rays.com`. Qt's `connectSlotsByName` and the `AboutDialog::vftable` /
`ui_dialog_t::vftable` assignments show this is generated from a `.ui` form.

### F3. License status strings â€” `FUN_140029760` @ `0x140029760`
References strings about **borrow period**, **check-out grace period**, `in %d day%s`,
`until tomorrow`, `%d day%s` â€” the floating/borrowed-license expiry messaging.

### F4. License ID formatting helper â€” `FUN_14003baf0` @ `0x14003baf0`
Formats the license ID with `%02X-%02X%02X-%02X%02X-%02X` and the fallback literal `<invalid>`.
Same format string as F1, so the ID is a 12-hex-digit, 6-field identifier (bytes 0â€“7 of the record,
where fields 2 and 3 are 16-bit).

### F5. Plugin manager UI model â€” `FUN_140039070` @ `0x140039070`
Maps a plugin descriptor to a display origin: `built-in`, `built-in (run plugin)`,
`current processor module`, `plugin "%s"`, `processor module "%s"`. A plugin record has a type field
(`+0x88`: 0/2 = built-in, 1 = current processor) and for file plugins a name at `+0x30`.

### F6. Plugin menu paths
`FUN_14003b2d0` builds `Edit/%s/` menu paths; `FUN_140104720` references `Plugins/Decompiler`.
IDA's plugin actions are injected into the menu tree by string path, which is how third-party
plugins land under `Edit â†’ Plugins â†’ â€¦`.

### F7. Load-file dialog (`LoadFileDialog`) â€” `FUN_14016ca00` @ `0x14016ca00`
Complete widget inventory of the import dialog: `loaderList`, `processorTypeLabel`,
`segmentEdit`, `offsetEdit`, `analysisCheck`, `analysisIndicatorCheck`, `kernelOptButton`,
`processorOptionsButton`, and the options group with `loadingOptionsCheck`,
`fillSegmentGapsCheck`, `loadAsCodeSegmentCheck`, `createSegmentsCheck`, `createFLATGroupCheck`,
`makeImportsSegmentCheck`, `loadResourcesCheck`, `renameDllEntriesCheck`, `manualLoadCheck`.
Related dialog `FUN_14016a920` asks "Do you want to change the processor type to %s?" and offers a
"Dump file" mode. This is the loader-selection workflow described in IDA's manual, recovered as code.

### F8. Decompiler location types surviving in the GUI â€” `FUN_14019f200` @ `0x14019f200`
`srtcmp`-compares a `place_t` subclass name against `simpleline_place_t`, `srcdbg_place_t`,
`hexrays_place_t`, `mbui_place_t`. Related: action name `hx:GenPseudo` and the warning channel
`dummy_hexrays:warn` (`FUN_140039af0`). The GUI needs to know which decompiler view a location
belongs to, and it identifies the C++ classes by RTTI-style name strings.

### F9. Embedded tree-sitter C grammar
`tree_sitter_c` (`0x14036aba0`) is a tiny function returning `&DAT_140564f10` â€” the address of the
`TSLanguage` table for C. IDA embeds tree-sitter's C grammar and exports it (likely for IDAPython or
plugins that parse C code, e.g. decompiler output).

### F10. Debugger launch trust gate â€” `FUN_1400d47c0` @ `0x1400d47c0`
Checks `is_trusted_idb()` and the registry `DefaultRemoteHost64` (debugger host selection), then
shows a security warning before launching a process under the debugger: "RISK OF UNAUTHORIZED CODE
EXECUTION!", noting that **idc/python code in breakpoints/event/trace conditions will run**, and
referencing `MAX_TRUSTEDâ€¦`. This is IDA's defense against opening an untrusted IDB and having its
embedded Python execute.

### F11. Graph viewer consistency check â€” `FUN_1401307c0` @ `0x1401307c0`
Compares cached node text/color against fresh values and warns that `graph_viewer_t` data changed
without `refresh()`: "â€¦later versions of IDA will likely not [accept it]. Please consider calling
refresh_viewer() (or the Refresh() method if you are using IDAPython)".

### F12. IDAPython docs hook â€” `FUN_14017f240` @ `0x14017f240`
Opens `https://docs.hex-rays.com/developer-guide/idapython` (help menu action).

### Engine-side findings in `ida.dll` (second pass)

These come from targeted decompilation of exported functions (addresses are `ida.dll` virtual
addresses, image base `0x100000000`). Export names are authoritative SDK names; surrounding
interpretation is inferred from the code and marked as such.

### F13. License manager singleton â€” `get_license_manager` @ `0x100060390`
- Global singleton pointer `lRam0000000101fddb00`; the manager instance is cached at
  `plRam0000000101fddb08`.
- Lazily constructed: `new_license_manager()`, then vtable calls `+0x10` and `+0x28` with pointers
  into `.data` (`0x101f6c678`, `0x101f6c650`) â€” likely configuration sources (inferred).
- Discovery of license sources on disk: `get_ida_subdirs(&list, 0, 4)` followed by
  vtable `+0x8` (register source) for each returned path. Registry evidence from strings:
  `Licenses\%s.%s%s%s`, `IDA_LICENSE`, `license-server`.
- Failure handling is `interr(0xcb4)` / `interr(0xc3a)` guarded by the `under_debugger` global:
  when a debugger is attached IDA traps (`swi(3)`) so the debugger can catch it, else it raises an
  internal error. This is IDA's internal-error idiom, observed as code.

### F14. License manager object layout â€” `new_license_manager` @ `0x10041b130`
Allocates `0x228` bytes, installs vftable `&UNK_1019cc700`, creates a `qmutex` at field `+0x1b0`
(`puVar1[0x36]`) for thread safety, sets a dword at `+0x1f8` to `10` and `+0x1fc` to `0x1c20`
(7200). The two constants are fields of the manager; their meaning (timeouts/limits) is unknown.

### F15. Decompiler dispatcher accessor â€” `get_hexdsp` @ `0x10009f490`
Returns 0 unless the decompiler-init flag `cRam0000000101fddb48` is set, otherwise returns
`*(global_ctx + 0x60)` where `global_ctx = lRam0000000101fddb40`. This is the handle the GUI/plugins
use to reach the decompiler API provided by the architecture `hex*.dll` module.

### F16. Plugin invocation path â€” `run_plugin` @ `0x10011b220`
- Gets the plugin context from the global `uRam0000000101fddb40 + 0x6b0` when the engine is ready
  (`func_0x00010009ef90()`).
- With `debug & 0x20` (debug logging flag), logs plugin details through `FUN_10004bc80`.
- Calls `FUN_100117f40(plugin, arg)` for the actual plugin dispatch, then does action bookkeeping:
  walks a linked list of registered plugin actions and compares entries to the plugin pointer
  (`puVar1[6] == param_1`), honoring flags `& 0x28` and bit 3 of a flags dword.
- Calls `FUN_10011a300(context, plugin)` or `FUN_10011a520(plugin)` to finish.

### F17. Plugin discovery/registration â€” `init_plugins` @ `0x10011b160`
951 instructions; decompiled first 240 lines retained in
`evidence\dll-decomp\dll_init_plugins_10011b160.c`.
- Enumerates a subdirectory with `get_ida_subdirs(&list, &UNK_101990288, 0)` and for every entry
  calls `FUN_100114dc0(path, â€¦, 0, 10)` (module registration, inferred) under the mutex
  `lRam0000000101fddc40`.
- The plugin registry is a global list (`lRam0000000101fddc80`, list head at
  `*plRam0000000101fddc80`) whose entries carry names at `+0x38` and an extension string used with
  `get_file_ext` + `_stricmp`/`strcmp` against the input file name (loader/plugin matching,
  inferred).
- `param_1 == 0x80` is required on the first call (a flag word; `interr(0x9e0)` otherwise).

### F18. Loader list construction â€” `build_loaders_list` @ `0x10025d700`
Copies the input file name (`param_2`) into a vector, queries the engine global
(`FUN_100259f90(uRam0000000101fddb40, &locals)`), installs a callback struct, and runs
`for_all_extlangs(&callbacks, 1)`. It returns the resulting loader list and frees the temporaries.
This shows loaders are registered in the same "extlang" registry iterated by `init_plugins`;
`get_loader_name`, `get_loader_name_from_dll` and `vloader_failure` are separate exports of the
same subsystem.

### F19. Borrowed-license record layout â€” `get_borrowed_license` @ `0x100421ab0`
Looks up a borrowed license through `FUN_10041fcd0` and copies a **0x118-byte (280-byte) record**
into the caller's struct: string fields at `+0x18 â€¦ +0xe0`, 4-byte fields at `+0xe8`, `+0xec`,
`+0xf0`, `+0xf4`, `+0xf8`, a 2-byte field at `+0xfc`, and a 3-qword field swapped from
`+0x100 â€¦ +0x110`. A vector of these records (stride 0x118) is freed afterwards. The record layout
is a concrete cross-reference for the GUI's license display (F1/F3).

### F20. Loader lookup by file extension â€” `get_loader_name_from_dll` @ `0x10025e4d0`
Takes a module path, finds the last `.`, and calls `find_extlang(ext + 1, 0)` on the extension: the
"extlang" registry is keyed by file extension, which is how IDA maps an input file to a loader.
It then decrements a refcount at `+0xc` of the matched entry and lowercases the returned name
(`qstrlwr`). Confirms the loader model inferred in F18.

### F21. Plugin name derivation â€” `plugin_name_from_path_or_name` @ `0x1003c6c10`
If the argument has no extension it is copied whole; otherwise the extension is stripped
(`[start, last_dot)`) and the result stored as a length-carrying string triple. The plugin's display
name is its file name without extension.

Additional exports decompiled without detailed write-up (files in `evidence\dll-decomp\`):
`find_plugin` @ `0x10011af00`, `invoke_plugin` @ `0x10011b1a0`, `get_plugins` @ `0x10011b0f0`,
`set_processor_type` @ `0x1000a4f30`.

### F22. Plugin subsystem teardown â€” `term_plugins` @ `0x10011b260`
1,770 instructions. When called with the high-bit flag word, it locks the plugin mutex and walks the
plugin list (`puRam0000000101fddc48`): for each entry with a zeroed field at `+0xc0` it
1. unregisters it (`FUN_10011a260`),
2. erases its name from a sorted registry map at `0x101fddca0` (the code performs a string-keyed
   binary-tree search with `strcmp` followed by `FUN_10007f620`, a tree-erase),
3. frees the plugin name (`[1]`), path (`[2]`), a field at `[0x13]`, and the plugin object itself.
When the list is empty it resets the registry tree and frees the mutex. So the plugin registry is
both an intrusive linked list and a string-keyed ordered map, protected by one mutex.

### F23. Borrowed-license enumeration from the registry â€” `visit_borrowed_licenses` @ `0x100422570`
Reads a **registry binary value** (`reg_bin_op(path, 0, &blob, 0, 0, 2)`), parses it with
`FUN_100420c10` into a vector of records of stride `0x118` (matching F19's record size; each record
holds a pointer/count pair to `0x70`-byte items), and invokes the caller's visitor callback for
every item: `(**(code **)*param_1)(param_1, item, record + 3)`. This is the mechanism by which the
license UI enumerates all borrowed/activated licenses, and it shows the licenses are persisted in
the registry as one binary blob rather than files.

### F24. Loader failure ends in a trap â€” `vloader_failure` @ `0x10025f250`
1,880 instructions. Reports the failure (`FUN_10025a180`, a message function, and a debug log gated
by `debug & 0x10`), builds a message string, and then deliberately executes `swi(3)` - i.e. an
intentional breakpoint/trap. Loader admission failures are fatal by design; under a debugger the
trap is catchable, otherwise it terminates the process.

### F25. Loader name comes from the database netnode â€” `get_loader_name` @ `0x10025e3b0`
Calls `netnode_check(&nn, &UNK_1019b21c0, 0, 1)` and reads a super-string with
`netnode_qsupstr(nn, buf, 0, 0x53)`: the name of the loader that created the current database is
stored in a **netnode**, IDA's core database node type (70 `netnode_*` exports exist in `ida.dll`).
The function then maps that DLL name to the extlang registry entry exactly as F20 does and
lowercases it. This is direct evidence that IDA's database is a netnode graph.

### F26. Plugin ABI descriptor in `plugins\dbg.dll` @ `0x180011000`
`dbg.dll` exports exactly one symbol, `PLUGIN`, and it is **data, not code**: forcing a function at
that address produced invalid instructions (`halt_baddata`), while dumping the bytes shows a
`plugin_t` descriptor. First qwords (file `evidence\dbg-plugin-struct.txt`):

```
[ 0] 0x11100000384     // packed: version = 0x384 (900), flags = 0x111
[ 1] 0x180001000       // module-related pointer
[ 4] 0x18000c4d0 -> "Load debug information from a DBG file"   // comment
[ 5] 0x18000c500
[ 6] 0x18000c558 -> "Load DBG file"                             // wanted_name
[ 7] 0x18000c566
[ 8] 0x2b992ddfa232
```

So a native IDA plugin is a DLL exporting a `plugin_t` global: interface version 900 matches the
IDA 9.x SDK line, followed by a flags bitset and string pointers (comment, help, name, hotkey).
This is the same descriptor the GUI plugin manager (F5) and `init_plugins`/`run_plugin`
(F16/F17) consume.

### F27. The x86-64 decompiler module `plugins\hexx64.dll` @ `0x180225560`
`hexx64.dll` (3.39 MB) also exports only `PLUGIN` (`0x180349300`), a `plugin_t` descriptor. Its
first qword is `0x10000000384` (version 900, flags `0x1`), qword[1] is an init pointer
`0x180225560`, and the descriptor embeds:

- name at `0x1802e5120`: **"Hex-Rays Decompiler"**
- comment at `0x1802e50f8`: **"This is a decompilation plugin."**
- qwords [8..11] as ASCII: **`HEXRAYS_VERSION9.3.0.260213`** (matches the IDA build version)
- qwords [12..23]: section-name table (`ROM`, `.text`, `.rdata`, `.got`, `.got2`, `.got.plt`, â€¦)

The init chain was followed three levels:
1. `FUN_180225560` (init): registers a callback table `&UNK_1802e91e0` through `FUN_180227f20`.
2. `FUN_180227f20`: pure virtual dispatch `(*(*param_1))()`.
3. `FUN_180227e60` (`0x180227e60`, 6,452 bytes of decompiled code): the decompiler's
   **license/support gate + registration**, observed behavior:
   - constructs a 0x5a8-byte state object, reads license fields (`+0x4c`, `+0x50`) and the
     current `_time64(0)`;
   - when support has expired (or expires within `0x278d00` = 30 days), it formats a warning,
     checks a registry-stored "last displayed" timestamp (cooldown `0x93a80` = 7 days), shows it
     through `callui` (the `ida.exe` export from F-section architecture) and writes the timestamp
     back to the registry;
   - checks edition feature bits (`& 0x180`, plus a dynamic mask derived from
     `func_0x0001802bcc81(3,4)` / `(3,2)`: `0x100` or `(n+1)*0x40`); if the feature is not licensed
     it raises `interr(0xc7fb)` and traps (`swi(3)`) unless a debugger is attached;
   - when licensed, it locks a global mutex, registers the decompiler (`FUN_1802294f0`) and a
     callback (`FUN_18022da10`), and releases the state object through its vtable.

This ties the `ida.dll` license record fields (F19) to actual enforcement inside the decompiler
module: the support period and edition features come from the license record, and the module
refuses to register the decompiler otherwise.

### F28. Netnode storage layer is a global B-tree manager â€” `netnode_check` @ `0x100363ef0`
The netnode API (70 exports) is a thin faÃ§ade over one global manager object reached through the
engine context: `*(longlong *)(lRam0000000101fddb40 + 0x6a8)`. `netnode_check(&out, name, value,
create)`:
- initializes `out` to `-1` (`BADADDR`),
- takes the tree root `*manager` and calls `FUN_10036b670(root, ctx, out, name, value, create,
  manager[0x10a])`,
- returns 1 only when the lookup/insert succeeded.

`netnode_supset` â†’ `FUN_10036b9b0(manager, â€¦)` and `netnode_hashset` â†’ `FUN_1003705a0(manager, â€¦)`
are one-call wrappers into the same manager, i.e. the super-string and hash sub-layers are
separate containers hanging off it.

### F29. Netnode iteration and key/value encoding â€” `netnode_start` / `netnode_next`
@ `0x100364570` / `0x100364300`
- Iteration uses a cursor stored inside the manager struct (key buffer/length at `+0x35`,
  state bytes at `+0x3c`, a 4-byte key field at `+0x38`, and an 8-byte "end key" at `+0x41`).
- `netnode_next` stops when the current key's leading character exceeds `'.'` (0x2e):
  `if (('. ' < key[3])) return 0;` - so only entries whose name prefix sorts at or before '.'
  (e.g. `'$'`) are enumerated.
- The node number is a 4-byte value stored in the entry: read directly, or byte-swapped
  (`bswap`) when the flag `*(byte *)(program + 0x1760) & 2` is set. `netnode_start` returns the
  first such number (with the same conditional swap), and both functions skip the entry equal to
  the caller's current node.

Together with F25 (loader name read from a netnode via `netnode_qsupstr`), this shows IDA's
database is a string-keyed B-tree whose entries carry netnode numbers, with typed sub-containers
(super strings, hashes, alt-values) addressed through the same manager.

### F30. Architecture decompiler modules share one code base â€” `plugins\hexarm.dll`
`hexarm.dll` (3.4 MB) has the same `plugin_t` descriptor shape as `hexx64.dll`: version 900,
flags `0x1`, name "Hex-Rays Decompiler", comment "This is a decompilation plugin.", the same
`HEXRAYS_VERSION9.3.0.260213` tag, and init pointer `0x180225d80` (`evidence\hexarm-plugin-struct.txt`).
Following the chain (init â†’ wrapper `FUN_180228740` â†’ callback table at `0x1802e8120`):

- Table entry [0] `0x180228680` decompiles to **the same function as hexx64's `FUN_180227e60`**:
  after normalizing addresses, the two decompilations are equal in length (5,508 characters) and
  differ only in address constants and resolved global names. The license/support gate and
  decompiler registration are therefore shared source compiled into each architecture module,
  not per-module implementations.
- Table entry [1] `0x180228f30` (new): if a state object is passed, calls its vtable slot 1
  (release), unlocks the global mutex at `uRam000000018034bf34`, then invokes
  `callui(0x17, &UNK_1802e8430, &locals)` - the same `callui` bridge into `ida.exe` observed
  in F27.

This closes the loop between `ida.exe` (UI), `ida.dll` (engine, license manager) and the
per-architecture `hex*.dll` decompiler plugins: they all cooperate through the license record and
the `callui` UI entry point.

### F31. B-tree page structure behind the netnode database
Internal helpers `FUN_101608c50` @ `0x101608c50` (lookup/first) and `FUN_101609580` @ `0x101609580`
(next), called by `netnode_start`/`netnode_next` (F29), operate on the database manager object:
- Manager fields observed: busy/state flag `+0x16ac`, root page id `+0x660` (`-1` = empty
  database), tree level count `+0x662`, page size or similar at `+0x24`, the current key at
  `+0xa68`, the current record at `+0xa70`, and a result-valid flag `+0x107c`.
- **Maximum key length is `0x204` (516 bytes)**: a longer key raises error `0x12` and traps.
- A page (`FUN_101607990` returns the page descriptor) has its record count as a short at `+4`,
  a data pointer at `+8`, and a **slot array of 6-byte entries** starting at `+6`: slot `i` is at
  `page + 6 + i*6` and holds a 2-byte value. The code indexes records as
  `page[6 + idx*6]`, so keys/records are addressed by 6-byte slots, and page traversal is
  level-ordered (`FUN_101607780` loads a page by id, `FUN_10160c510`/`FUN_10160c560` maintain the
  cursor stack).
- Key comparison goes through `FUN_1016120f0(key, storedKey)` and the standard binary-search
  pattern (`-1 < cmp`, descend left/right).
This is the API-level structure of the `.i64` file's B-tree: pages of 6-byte slots, 16-bit page ids, and keys under 516 bytes.

### F32. Extlang registry and config directives
- `find_extlang` @ `0x10034c810`: a global array `plRam0000000101fe5ad8` with count
  `uRam0000000101fe5ae0`, protected by mutex `uRam0000000101fe5ad0`. With mode `2` it looks up by
  index; otherwise it linearly scans entries with `_stricmp` against field `+0x18` (mode 0) or
  `+0x10` (other modes) - the two name fields of a loader/processor entry - increments the
  refcount at `+0xc`, and returns the entry. This is the registry `get_loader_name_from_dll`
  (F20) and `build_loaders_list` (F18) resolve against.
- `process_config_directive` @ `0x1002a1bb0`: lexes a config directive string (`lex_init_string`,
  `FUN_100316d80` tokenizer, keyword table `0x1019b5650`), stores entries into the database info
  object (context `+0x668`, offset `+0x28` when the netnode layer is initialized, else a static
  default) and commits them with `dto_copy_to_inf(lVar3 + 0x168)`. This is the parser for IDA
  configuration directives (`-c` options / config files), i.e. how runtime settings reach the
  database info structure.

### F33. The `.i64` file header and its validation code
Observed bytes (real database `re-comparison\scratch\ida\tiny-pe-x86_64.exe.i64`, 82,798 bytes,
first 256 bytes):

```
0000  49 44 41 32 00 00 6d 00 ...            "IDA2" magic, then zero-padded
001a  dd cc bb aa                           marker 0xAABBCCDD
001e  8e 03                               version-like 0x038e
0020  c0 00                               version-like 0x00c0
0060  72 37 25 1e c2 a1 41 e5 11 9f 47 d5 c3 00 00 00  16-byte GUID-like database id
```

The magic `IDA2` and the GUID field are observations; the meaning of the small integers at
`+0x1e`/`+0x20` is inferred from their position and the validation code below.

Code reading that file (from `ida.dll`):
- `init_database` @ `0x100056d00`: process-wide, mutex-guarded database subsystem init; parses
  `-d` command-line options and requires the netnode subsystem to be initialized
  (`netnode_inited()`).
- `validate_idb` @ `0x1003061f0`: reads the database-info object at context `+0x668`
  (`puRam0000000101fddb40[0xcd]` - the same object used by F32's config parser and the netnode
  layer), builds a 0x90-byte buffer (6 entries of 0x18 bytes via `FUN_1015efb3c(buf, 0x18, 6, ...)`; an earlier revision said 24 bytes - corrected in F48), calls `FUN_1003044c0(info, query, â€¦, â€¦)`, reports
  progress through `callui(0x18, 10, 0)`, and on success can convert/upgrade the database
  (`FUN_100303b30`).
- `get_db_byte` @ `0x10007c560`: indexed byte read from the same object
  (`FUN_10006d8f0(context[0x668], index, 2)`), returning `0xff` when the read fails - the accessor
  by which header fields are read.

So the persisted database is: a 256-byte-ish header ("IDA2" + marker + version fields + GUID)
followed by the B-tree pages of F31, all addressed through one info object in the engine context.

### F34. The loader pipeline driver behind `load_binary_file`
`load_binary_file` @ `0x10025e560` and `load_nonbinary_file` @ `0x10025e5b0` are thin wrappers
that pass the loader context (`context + 0x680`) to `FUN_10025a500` @ `0x10025a500` and
`FUN_10025afe0` @ `0x10025afe0`. The binary driver `FUN_10025a500` (6,207 bytes of decompiled code)
was read in full; observed sequence:
1. Store the caller's flag word into the database info record: `*(ushort *)(db_info + 0x910) = flags`
   (`db_info = *(context + 0x668)` - the same object as F32/F33). Individual bits are unpacked
   (bit 7 â†’ a "loading" byte at `param_1+1`, high-byte bits â†’ local flags).
2. Open a database operation `FUN_10004bce0(6, path, â€¦)`; conditionally call `FUN_1001d1200()`.
3. Notify the UI with `(*_callui)(0x19)`.
4. Write `inf` fields through the SDK accessors: `setinf(0xc, â€¦)`, `setinf(0xf, -1)`,
   `getinf(0xc)`, `setinf(0xe)`.
5. Compute the load size: file length (`func_0x0001003bf630`) minus the start offset, divided by
   the per-processor instruction granularity `(ctx[0x390 + i*4] + 7) >> 3` bytes - two dwords at
   `ctx+0x390` are indexed by a flag, i.e. the processor module descriptor's address/instruction
   units.
6. Overflow-check the end offset against the address space limit (`0x100000000`, or
   `-1` when the database is 8-bit-addressed per `db_info->+0x18->+0x18 == 8`); on overflow it
   asks the user through `FUN_100049950(0, â€¦)`, which can abort.
7. `allocate_selector(...)`, fill a `segment_t`-like stack struct, then
   `add_segm_ex(&seg, 0, name, 0)` - the SDK segment creation - and load the file bytes via
   `FUN_100259ba0`.
8. Post-load `inf` fixups: clear bit 31 of `inf[10]`, copy `inf[0x13]â†’inf[0x15]`,
   `inf[0x14]â†’inf[0x16]`, set `inf[0x10] = -1`, raise `inf[0x17]` to at least 0x20, then
   `FUN_10025bd40()`.
9. Finish with `FUN_10025ca90`, `FUN_1001dea50(ctx, 0x5f, file_size)`, `flush_buffers()`,
   close the operation `FUN_10004bce0(7, ok)` and clear the loading flag.

This extends the `.i64` info-record picture: fields `0xc, 0xe, 0xf, 0x10, 0x13â€“0x17` are read or
written during loading, and `+0x910` holds the loader flags. The exact meaning of each `inf`
index is not established here (they are the SDK's standard `inf` accessors).

### F35. The complete info-record field catalog
`getinf` @ `0x1001e2520` and `setinf` @ `0x1001e28a0` take a field index, reject `index >= 100`
with `interr(0xa4d)`, and dispatch on a **0x40-byte descriptor** at `0x1019a58c0 + index*0x40`.
The descriptor layout observed is `{name_ptr, offset_or_key, size, 0, 0, type_marker,
default_ptr, flags}`. The full table was dumped from the file bytes
(`evidence\inf-field-table.txt`); representative entries:

```
idx  name                                offset  size
  1  target.processor                    0x6     0x10
  5  input.file_format                   0x20    2
  6  input.operating_system              0x22    2
 12  addresses.loading_base             0x30    8      <- used by the loader driver (F34)
 13  addresses.initial_ss               0x38    8
 19  addresses.min_ea                   0x68    8
 20  addresses.max_ea                   0x70    8
 23  suspiciousness_limits.low          0x88    8
 25  xrefs.max_depth                    0x98    8
 34  names.max_autogenerated_name_length 0xbc    2
 50  strlits.break                      0xda    1
 53  strlits.name_prefix                0xe0    0x10
 59  compiler.sizeof.int                0x102   1
 62  compiler.alignment                 0x105   1
 69  input.loader_name                  0x1      -     (string field, marker 0x53)
 77  idb.initial_ida_version             -1       -     (metadata field)
 89  idb.idb_creation_time               -2       -
 92  input.checksum.crc32                -5       -
 93  addresses.imagebase                 -6       -
 95  input.filesize                      -8       -
 97  input.path                          -        -
 99  compiler.calling_convention        0x10c   4
```

Three classes of entries:
1. **fixed-layout values** (indices 0â€“68, 99): stored at a byte offset in the record with a
   width of 1, 2, 4, 8 or 0x10 bytes;
2. **variable-length strings** (69â€“87): the "offset" column is a key and field 5 is `0x53`,
   the same string-store marker seen with `netnode_qsupstr` (F25);
3. **metadata fields** (88â€“96): addressed by negative keys (`-1 â€¦ -8`) for
   `idb.initial_idb_version`, `idb.idb_creation_time`, checksums (`crc32`), `addresses.imagebase`
   and `input.filesize`.

The accessors read/write through `FUN_1001d9730` / `FUN_1001e1c60` with the engine context
(fields at `context+0x260`, a value slot at `+0x5d0`). This is the catalog of everything an `.i64`
can persist in its info record, and it cross-checks F34: the loader driver's `setinf(0xc, base)`
is `addresses.loading_base`.

### F36. The page read path from cursor to page cache
Traced five levels below the netnode cursor (all decompiled, files in `evidence\dll-decomp\`):

```
netnode_start/next (F29)
  -> FUN_101608c50        B-tree descent, slot array at page+6
  -> FUN_101607990        current page descriptor (manager+0xa68); lazily loads if data ptr is null
  -> FUN_101607920        reloads the cursor stack for all levels
  -> FUN_10160c560        per-level fetch: cache page id in stack entry, else query page
  -> FUN_10160e9e0        page cache + decode
```

Observed structures:
- **Cursor stack**: an array of 0x20-byte entries at `manager+0x668`, one per tree level
  (`manager+0x662` = depth). Each entry holds the page id at `[0]`, the page descriptor at `[2]`,
  and the record count at `[4]`.
- **Page descriptor** (`FUN_101607990` returns it): data pointer at `+8`, record count as a short
  at `+4`.
- **Page cache** (`FUN_10160e9e0`): reserves a cache slot (`FUN_10160dd00(manager[4])`), loads the
  page by id (`FUN_10160e240(manager[2], page_id, 0)`), then:
  - requires `0 < count < page_size / 0xb` (else the page is rejected);
  - reads the last slot/free offset as `*(ushort *)(page + 10 + count*6)` - so the slot table
    starts at `+10` with 6-byte entries (F31 saw slots at +6; the two views are the same table
    with different base offsets: header fields occupy +4..+9);
  - stores the page id as a dword at `page - 8`;
  - if the page is newly read, calls `FUN_101613050(manager, page)` (or `FUN_101612ea0`) to
    validate record ordering; these are key-comparison checks over front-coded records (F37),
    not decompression;
  - sets the page's dirty bit in the bitmap at `manager[0x5ae]` (size `manager[0x5ac]` bytes,
    bit = `page_id >> 3`, mask `1 << (page_id & 7)`).

So an `.i64` page is: id stored before the buffer, a small header (count at +4, slot table from
+10), 6-byte slot entries, front-coded records (F37), and a dirty bitmap tracked in memory.

### F37. Record encoding: front-coded keys with order validation
`FUN_101613050` @ `0x101613050` and `FUN_101612ea0` @ `0x101612ea0` (called from the page cache,
F36) walk the slot table (`page+10`, stride 6) and compare adjacent records:
- **Record layout at a slot offset**: a 16-bit value at `+0` = length of the prefix shared with
  the previous record; at `+2+prefix` another 16-bit value = suffix length; then the suffix
  bytes. Bounds checks require `prefix + 3 + suffix` to stay inside the page for both records
  being compared.
- The effective key of record *i* = the first `prefix` bytes of record *i-1*'s key + record *i*'s
  suffix. `FUN_1016120f0` performs the actual comparison.
- Return values are bitmasks: `FUN_101613050` sets `0x80` when previous >= current and `0x100`
  additionally when equal; `FUN_101612ea0` does a byte-wise reconstruction comparison with the
  same scheme, a `0x60e` key-size limit and a `0x4000` flag for oversized keys.
- `FUN_10160e9e0` uses the result to accept the page into its dirty bitmap or to trap - i.e. a
  sorted-order consistency validation of each B-tree page on load.

*Correction*: F36's earlier call-site inference of "page compression/decryption" is superseded -
these functions show front-coded keys and ordering checks, and no decompression was observed in
them. Whether other parts of the database apply compression remains unknown.

### F38. The IDAPython plugin `plugins\idapython3.dll`
`idapython3.dll` (120 KB) exports the same `PLUGIN` descriptor (`0x180020010`): version 900,
flags `0x19`, comment and name "IDAPython", Python file association strings "Python" and "py",
init pointer `0x180001c90`, and a second code pointer `0x1800012d0`
(`evidence\idapython3-plugin-struct.txt`).

- `FUN_180001c90` (init): allocates a **0x4a0-byte singleton** stored in `DAT_180020328`,
  captures engine handles via `get_ph()`, `get_ash()` and `get_eah()` (processor / address-space /
  address handles), installs a vtable at `[0]` and further function tables at `[0xd]` and
  `[0xf]`, a self-pointer at `[0x11]`, version markers `0x1010001` at `+0xb4` and `0x101` at
  `+0xb8`, an `0xff` byte at `+0xba`, zeroes a 0x390-byte region and sets a 0x100 short at
  `+0x498`. A second init raises `interr(0x7797)` (guarded by `under_debugger`), and
  `FUN_180008260(singleton)` performs the actual Python startup; on failure the singleton is
  destroyed through its vtable.
- `FUN_1800012d0` (run): forwards `(filename, args, argv, dict?)` to
  `FUN_180004210(singleton, â€¦)` - the embedded Python script execution path used when IDA opens
  or runs a `.py` file.

This confirms IDAPython as an in-process plugin: the C++ side is a thin singleton/handle layer,
with the Python runtime itself living in the shipped `python` directory.

### F39. The debugger plugin object `plugins\dbg.dll` init @ `0x180001000`
The `dbg.dll` descriptor's init pointer (`0x180001000`, F26) allocates a **0x100-byte module
object** and fills it:
- engine handles via `get_ph()`, `get_ash()`, `get_eah()` (the same idiom as F38's IDAPython
  singleton),
- vtable at `[0] = &PTR_FUN_18000ccd8` and an auxiliary table at `[0xd] = &PTR_FUN_18000cce8`,
- address-like fields set to `-1` (`[0x11]`â€“`[0x13]`, `[0x17]`) and a dword `0xffffffff` at
  `+0xfc`,
- registration into the engine with `hook_event_listener(0, obj+0xd, obj, 0)` and
  `set_module_data(&DAT_180011180, obj)`.

Together with F38 this shows the plugin-object idiom used across IDA's plugins: a heap
singleton holding engine handles and function tables, registered as an event listener or module.

*Cross-module note*: `dbg.dll` is the loader for DBG debug-info files (F26), and its object here
is the debugger module registered with the engine - the same object the debugger UI in
`ida.exe` (F10's trust gate) operates on.

### F40. The database save path â€” `save_database` @ `0x10020b7f0`
1,584 instructions; complements the read path of F36/F37:
1. Consults the license manager (vtable `+0x58`) with the current time before saving.
2. Updates the database flags at `ctx+0x48` from the caller's argument (bits 1, 4, 8), and
   handles a snapshot vector at `db_file_obj+0xd8` (path strings in a 0x80-byte buffer at
   `+0x58`).
3. `update_snapshot_attributes(0, â€¦)` then pre-save hooks (`FUN_10006c290`, `FUN_1002b2450`,
   `FUN_1001d4e60`), UI notification `callui(0xc)`.
4. Persists metadata through the info record: `FUN_1001dea50(ctx, 0x5a, â€¦)` and
   `(ctx, 0x5b, â€¦)` - catalog indices 90/91, i.e. the negative-key metadata fields of F35
   (`0x5f` = `input.filesize` was the same accessor in F34).
5. Writes an 8-byte value taken from `db_info+0x7a8` into the netnode at `db_info+0x7a0` with
   `netnode_supset(node, -1, &value, 8)` - database identity/state stored as a netnode super-string.
6. Performs the actual file write in `FUN_1002081e0(db_file_obj, path, flag&1, snapshot)` between
   `func_0x...36a9c0(ctx, 0)` and `(ctx, 1)` (lock/unlock), reporting failure with `callui(0xd)`.

### F41. The upload/merge request path â€” `upload_idb` @ `0x10193ae90`
1,842 instructions. Under a global mutex (`qmutex_create` on first use, `interr(0x50a)` on
failure), it checks an "upload already running" flag, honors a `0x40` bypass bit, and builds a
0xe0-byte request object: a flags dword at `+0xd8`, and multiple qstring path fields at `[0]`,
`[3]`, `[6]`, â€¦ filled from the arguments (project/database paths). This is the IDA-side
plumbing for uploading a database (e.g. for IDA Teams / license-server workflows), separate from
the local save in F40.

### F42. `ida32.dll` is the 32-bit address-size build of the same engine
`ida32.dll` is itself an AMD64 PE (machine `0x8664`, image base `0x100000000`) with **1,896
exports**, one fewer than `ida.dll` (1,897): "32" denotes the 32-bit address-size edition, not a
32-bit host binary. Imported into the same project and decompiled the same two functions as in
the 64-bit engine, then compared with addresses normalized:

- `get_license_manager` (`ida.dll` `0x100060390` vs `ida32.dll` `0x10005ece0`): identical
  pseudocode; only the function address, the instruction-count comment (677 vs 676) and one
  empty-string constant reference differ.
- `getinf` (`ida.dll` `0x1001e2520` vs `ida32.dll` `0x1001d9210`): identical except the address,
  the instruction count (848 vs 847), and one local that is `undefined8` in `ida.dll` but
  `undefined4` in `ida32.dll` - a pointer-sized value read from the same context slot, i.e.
  exactly the 64-bit vs 32-bit EA difference.

So both engine builds come from one source base; the 32-bit edition differs where
address-sized values shrink to 4 bytes.

### F43. Inside the database writer `FUN_1002081e0` @ `0x1002081e0`
The save routine called by F40 was read in full (9,178 bytes of decompiled code). Observed:
1. **Disk-space preflight**: `get_free_disk_space(dir)` is compared with the required size
   (`FUN_100205fe0`) + 0x400 bytes; if short, it shows a prompt (`FUN_100205df0`) and aborts in
   batch mode.
2. `set_ida_state(3)` marks IDA busy; database flags at `db_file_obj+0x104` are adjusted
   (bit 2 set when a snapshot-flag byte at `+0x109` is clear or bit 4 is set).
3. **Six indexed file slots**: a loop `i = 0..5` builds a file name with
   `set_file_ext(buf, 0x104, basename, FUN_1003117e0(i))` - the database is composed of up to six
   component files with extensions given by the index function. For each slot it either resolves
   the file through the netnode path (`FUN_10036aa30`) or opens an existing file with
   `open_linput`, and for slots 4 and 5 it reads and compares signature blocks (â‰¤0x20 bytes and
   8 bytes respectively; mismatch raises `interr(0x5f4)`).
4. The opened set is passed to `FUN_100312880(writer, path, files, db_file_obj+0xf0)`, with UI
   progress `callui(0x18, 10, 0, &callui)` - the same callui code used by `validate_idb`
   (F33).
5. **Backup handling**: if the target file already exists, a temporary/backup name is computed
   (`FUN_100315800`) and the old database is renamed or copied (`qrename` / `qcopyfile`) depending
   on access checks; failures surface `get_errdesc` messages.
6. Finally `FUN_100208d70(dir, target)` cleans up and `FUN_100206e20(db_file_obj)` runs on
   success when the caller requested it.

Inference: IDA's database is a set of component files (not necessarily a single file), which is
consistent with `.i64` files being the main member while auxiliary members (e.g. names/types
files) may coexist. **Resolved later**: `FUN_1003117e0` @ `0x1003117e0` indexes a six-entry
static table at `0x1019bc810` (stride 0x10); dumping it gives the component extensions
`id0, id1, nam, seg, til, id2` (`evidence\db-file-ext-table.txt`) - IDA's classic multi-file
database layout, packed by the `.i64` container.

### F44. The database byte/metadata accessor `FUN_10006d8f0` @ `0x10006d8f0`
This is the function behind `get_db_byte` (F33). It takes the database object, an address and
flag bits, and returns a packed value:
- First it positions with `FUN_1000721a0(db, ea, 0)`, then checks a **one-entry cache**:
  `db+0x320` holds the cached address, `db+0x328` the cached value pointer; a hit returns
  `*cached`.
- For sentinel values (`>= 0xfffffffffffffffe`, i.e. `-1`/`-2`) it returns a descriptor field
  (`*(uint *)(db+0x308 + 0x30)`) instead.
- Otherwise the metadata byte comes from `func_0x0001000720d0(db, ea)` and is placed at
  **bits 9+** (`value << 9`); if the address is in the rangeset at `db+0x3a8`, bit `0x100` is
  added.
- Flag-dependent extras: with `param_3 & 3` clear the low 9 bits are masked off; when
  `param_3 & 2` is clear it probes instruction-level state (`FUN_1000bfad0`, `FUN_1000bfe40`)
  and can set bit `0x100`; when `param_3 & 4` is clear it searches a tree at `db+0x4f8` for the
  address and ORs the mapped 32-bit attribute into the **high 32 bits** (`entry[5] << 0x20`).

So one address's metadata is: low 9 bits = flags (rangeset/instruction marks), bits 9+ = the
stored byte, high dword = map-held attributes. `get_db_byte` returns the byte (bits 9+) and
`0xff` on failure, which matches this packing.

### F45. The DWARF loader plugin `plugins\dwarf.dll`
`dwarf.dll` (0.55 MB) exports the `PLUGIN` descriptor at `0x180089000`: version 900, flags
`0x101`, comment "Load debug information from a DWARF file", name "Load DWARF file", init
`0x1800010c0` (`evidence\dwarf-plugin-struct.txt`). Its init:
- calls `FUN_18005a8e0()` (a capability/feature check); on failure it reports through
  `FUN_180006ce0(&UNK_180071278)` and returns 0;
- otherwise allocates a **0xad8-byte object** and constructs it with `FUN_1800028d0` - the DWARF
  loader/parser state, an order of magnitude larger than `dbg.dll`'s 0x100-byte module object
  (F39).

Together with F26/F39/F45, the plugin family picture is consistent: each `plugins\*.dll` is a
`plugin_t` descriptor plus a constructor that allocates its own state object and registers it
with the engine.

### F46. Extlang registration â€” `install_extlang` @ `0x10034cb40` / `select_extlang`
`install_extlang` manages the same global registry used by `find_extlang` (F32):
- rejects a null entry or one with a nonzero refcount at `+0xc` (returns `-1`);
- locks the mutex `0x101fe5ad0`, scans the array for a duplicate pointer (returns `-1`), then
  reuses a null slot or appends with `qvector_reserve` on `(array, count, count+1, 8)`;
- calls `func_0x0001000a3360(0, entry, slot_index)` as a notification hook and returns the slot
  index.

This confirms the registry layout: array pointer at `0x101fe5ad8`, count `0x101fe5ae0`, capacity
`0x101fe5ae8`, mutex `0x101fe5ad0`. `select_extlang` @ `0x10034cd80` is the companion that makes a
registered entry current.

### F47. The PDB loader plugin `plugins\pdb.dll`
`pdb.dll` (0.44 MB) exports `PLUGIN` at `0x18006d000`: version 900, flags `0x111`, comment
"Load debug information from a PDB file", name "Load PDB file (dbghelp 4.1+)", init
`0x180001010` (`evidence\pdb-plugin-struct.txt`). Its init:
- allocates 0x200 bytes and constructs the loader object (`FUN_1800035c0`);
- registers it via `FUN_1800146d0(obj, &status)`;
- on failure reports through `callui(0x449, obj[0x3d])` and frees the object, returning null;
- on success releases the local reference through the vtable (the registered object keeps the
  real one) and returns.

So `pdb.dll` is the dbghelp-backed debug-info loader, the sibling of `dbg.dll` (DBG files) and
`dwarf.dll` (F45), all three following the descriptor + state-object pattern.

### F48. IDB attribute validation core and identity strings
`FUN_1003044c0` @ `0x1003044c0` (called by `validate_idb`, F33) is the attribute-validation
dispatcher over a 0x90-byte buffer of six 0x18-byte qstring-like entries:
- zeroes all entries, then for each attribute class calls `FUN_100302e50(buf, query, out, class)`
  after a class-specific availability check (`FUN_100303650`, `FUN_100303d50`, `FUN_100304a10`,
  and the initial one after `FUN_100368e70`) with classes `0, 2, 3, 5`;
- on a mismatch (`uVar11 != uVar48`) it walks a static table at `0x1019bb9f0` (0x10-byte entries
  `{name_ptr, type:int}`, terminated at `0x1019bba40`) to find the entry with type `4`, prints the
  differing attribute names, sets flag `0x10` in the first dword, and swaps result vectors
  (0x18-byte entries) into the record at `+0x60`.

Strings resolved from the image for the surrounding identity code:
- `get_loader_name` (F25) opens the netnode named **`"$ loader name"`** (`0x1019b21c0`).
- `visit_borrowed_licenses` (F23) reads the registry value **`"Offline"`** (`0x1019cda20`) - the
  offline license blob - with the debug message
  "Failed to unpack borrowed license info" (`0x1019cda28`).

*Correction*: F33's description of the buffer as "24-byte query" was wrong - the 0x18 is the size
of one element and there are six (0x90 bytes total), matching the six database components
(id0, id1, nam, seg, til, id2) resolved in F43.

### F49. The graph plugin `plugins\xref_graph.dll`
Descriptor at `0x18003c000`: version 900, flags `0x11`, comment "This is a sample graph plugin.",
name "Xref Graph", init `0x180001000` (`evidence\xref_graph-plugin-struct.txt`). Init:
- gates on `callui(0x35)` (graph capability) and returns 0 if unavailable;
- allocates 0x738 bytes and constructs the graph viewer object with `FUN_1800016c0`.

### F50. Named netnodes observed in a real `.i64`
The `$`-prefixed netnode names in `ida.dll` (e.g. `$ loader name`, `$ original user`,
`$ sourcefiles`, `$ patches`, `$ fixups`, `$ PE header`, `$ dirtree/funcs`, `$ structs`,
`$ IDA trusted_idbs`) were searched for verbatim in the actual database
`tiny-pe-x86_64.exe.i64` (`evidence\i64-netnode-names.txt`):

```
'$ PE header'     @ 0x72ab      '$ original user' @ 0xb8a5
'$ loader name'   @ 0x7349      '$ dirtree/funcs' @ 0xbbd6
'$ patches'       @ 0x7503      '$ sourcefiles'   @ 0xbc9d
'$ fixups'        @ 0x7511      '$ structs'       not found
'IDA2'            @ 0x0
```

So named netnodes are stored verbatim in the B-tree pages, and `"$ loader name"` - the node read
by `get_loader_name` (F25/F48) - is present in the file at `0x7349`. `"$ structs"` is absent in
this sample, which only means that this database defines no local types under that node; an
absent name does not prove the feature is unused. `"$ IDA trusted_idbs"` links the trust check in
F10 to its persistent node.

### F53. The named-record catalog of a real `.i64` (62 netnodes)
Scanning `tiny-pe-x86_64.exe.i64` for printable `"$ "`-prefixed strings yields exactly **62 unique
named netnodes** (`evidence\i64-all-netnode-names.txt`), i.e. the database's named record types:

```
$ PE header        $ segs             $ funcs            $ entry points
$ imports          $ enums            $ libfuncs         $ signature names
$ loader name      $ sourcefiles      $ fileregions      $ patches
$ fixups           $ tryblks          $ vftables         $ swift
$ hexrays          $ idaclang         $ dirtree/funcs    $ dirtree/names
$ dirtree/tinfos   $ dirtree/imports  $ dirtree/bpts     $ dirtree/bookmarks_*
$ Auto             $ Auto ready       $ idpflags         $ strict_bitness
$ upgrade 700      $ mbui.view_id     $ refinfo handlers $ seen data types
...
```

Observations:
- The catalog covers exactly the engine concepts from this report: loader identity
  (`$ loader name`), segments (`$ segs`), functions (`$ funcs`), names/imports
  (`$ dirtree/*`), types (`$ enums`), debug info (`$ debugger *`), decompiler state
  (`$ hexrays`), C++ vftable detection (`$ vftables`), exception handling (`$ tryblks`),
  Swift (`$ swift`) and the Clang parser (`$ idaclang`).
- `$ upgrade 700` is a schema/upgrade marker - the database records which format generation it
  was written with.
- No name obviously belongs to the 8-byte identity value at `db_info+0x7a8`; that node is
  therefore likely addressed by a numeric index rather than a `$` name, and its initializer
  remains unmapped (open item).

This gives the record catalog at name level, complementing the descriptor-level catalog in F35.

### F54. The Objective-C plugin `plugins\objc.dll`
Descriptor at `0x18002e000`: version 900, flags `0x1`, name "Objective-C", no comment, init
`0x180001050` (`evidence\objc-plugin-struct.txt`). The init is **processor-gated**:
- It queries a processor property (`func_0x000180020b52(5)`) and only continues when it equals
  `0x19`; otherwise it registers a single UI action and returns.
- On the matching processor it registers Objective-C identifier characters
  `+ - [ ] ( ) : $` with `func_0x000180020c1e(4, ch, -1, 1)`, allocates a 0xB58-byte object
  (`FUN_180001310`), hooks four event handlers at `+0x8b0`, `+0x8c8`, `+0x8e0`, `+0x8f8` for event
  types 0, 3, 2, 1 (`func_0x000180020bd6`), and adds UI entries through `callui` codes
  `0x449`, `0x7f` and `0x81`.

So Objective-C support (selectors, message syntax, brackets) only activates for the processor
family it was written for, and it plugs into the UI through the same `callui` bridge seen in
F27/F30.

### F55. Engine bootstrap - `init_kernel` @ `0x100057c40`
949 instructions. Observed:
1. Stores the UI callback in `_callui` (the function `ida.exe` provides - the bridge used
   throughout this report).
2. Seeds the RNG: `gen_rand_buf(0x40)`; on failure `srand(time)` and 16 `rand()` values.
3. When not under a debugger, allocates 16 heap blocks of random sizes (`& 0xfff`) and frees
   some - a guard/decoy allocation pattern.
4. `GetModuleHandleA` + `GetProcAddress` of one optional function, then installs
   `_set_invalid_parameter_handler(_guard_check_icall)`.
5. Calls `callui(0x35)` and stores the result at `0x101fddab0` (the graph capability checked by
   F49), then `callui(7, 0x1da11b00000000, 0, 0)` for display metrics.
6. Parses the command line (`FUN_1003bf930`), extracting the `-O` option and removing it from
   `argv`.
7. Initializes credentials: `vcred_init(*(appctx + 0x210))` - the vault setup of F51 runs at
   startup - then two credential objects (`+0x218`, `+0x220`) through `FUN_100374910`.
8. Sets up the object at `appctx+0x238`: copies a 16-byte value, stores port `0x1bb` (443,
   HTTPS), and calls `FUN_100374bd0` (endpoint/network setup).
9. Registers `qatexit(term_kernel)` for teardown.

### F56. Data-organization descriptor - `dto_init` @ `0x1001e24a0`
376 instructions. Fills a small descriptor from one byte `param_2` (bitness/endianness flag):
magic `0x10` first, then the flag itself and derived fields - bytes `2`/`0`, `1`, `0x18` or `0x28`
depending on the flag, a 16-bit field `0x28` (or `0x84` when the flag is 0), and a trailing `1`.
The exact field semantics are inferred from value patterns only; the function is the initializer
of the descriptor consumed by the `dto_*` accessors (`get_idainfo_by_udm` etc. in the exports).

### F57. Third decompiler module confirms the shared code base - `plugins\hexmips.dll`
Descriptor at `0x180336300`: version 900, flags `0x1`, "Hex-Rays Decompiler", "This is a
decompilation plugin.", init `0x1802243e0` (`evidence\hexmips-plugin-struct.txt`). The chain is
init → `FUN_180226da0(&table)` → table at `0x1802d7010` whose entry [0] is `0x180226ce0`, and
that function is **identical after address normalization** to hexx64's gate `FUN_180227e60`
(normalized length 4,948 in both; the unified diff is exactly two lines, the `// resolved`
header). With hexarm (F30) and hexmips both matching hexx64, the decompiler modules are shown to
be the same decompiler core compiled per architecture, differing only in the architecture tables
they carry.

### F58. Extlang registry lifecycle
The registry from F32/F46 has a *current entry* index at `0x101fe5af0`:
- `get_current_extlang` @ `0x10034cae0`: under the mutex, returns `array[current]` and increments
  its refcount (`+0xc`), or 0 when the index is out of range.
- `remove_extlang` @ `0x10034cc50`: finds the entry, and when it is the current one, scans the
  array for the default entry (`0x101f6cd00`) and switches the current index to it, notifying
  through `func_0x0001000a3360(2)`. It refuses to remove an entry with a nonzero refcount
  (`interr(0x5a2)` unless a flag is set), clears the slot and notifies
  `func_0x0001000a3360(1, entry, slot)`.
- `for_all_extlangs`, `load_til`, `load_til_header`, `get_idati`, `dirtree_get_id`, `dirtree_set_id`, `dbg_load_exceptions`, `launch_process`, `pipe_process`, `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x10034c910`: iterates the array with a callback (2,430 bytes of
  decompiled code, file `dll_for_all_extlangs_10034c910.c`).

### F59. Kernel/database teardown
- `term_database` @ `0x100057050`: mutex- and flag-guarded; flushes buffers, calls
  `FUN_10020b7e0(1)` (the save-side shutdown), and when netnodes exist and the db field at
  `ctx+0x384` is not `-1`, runs database cleanup (`FUN_1002b2640`, `FUN_1000a1370`), reads the
  root filename, and notifies the UI with `callui(0x14, ctx[0xb])`.
- `term_kernel` @ `0x1000571b0`: the shutdown registered by `qatexit` in F55. It loops
  `term_database` while the database is active, calls `term_plugins(0x80)` (F22), tears down the
  remaining subsystems, and finally - if a temp directory is registered
  (`0x101fdda90`, count `>1`) - enumerates it, unlinks every file and removes the directory.

### F60. Type-library (TIL) layer entry points
- `get_idati`, `dirtree_get_id`, `dirtree_set_id`, `dbg_load_exceptions`, `launch_process`, `pipe_process`, `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x100285220`: returns `*(db_info + 8)` - the process-wide type-info accessor
  (the `idati` object every `tinfo_t` operation resolves against).
- `load_til` @ `0x1002857b0`: forwards to `FUN_1002752e0(*(*(db_info) + 0x688), name, …, 1)` -
  the TIL manager hangs off the database core object at `+0x688`.
- `load_til_header` @ `0x1002857f0`: opens a TIL header (`FUN_1002756b0`), searches the manager's
  loaded-TIL vector (base `+8`, count `+0x10`, capacity `+0x18`) for a duplicate, appends when
  new, increments the handle's refcount at `+0x50`, and closes the file.

So IDA's type system is a manager list of refcounted TIL handles addressed from the database
object, with `get_idati`, `dirtree_get_id`, `dirtree_set_id`, `dbg_load_exceptions`, `launch_process`, `pipe_process`, `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` exposing the current one to the rest of the SDK.

### F61. Dirtree node accessors
- `dirtree_get_id` @ `0x10033bd90` (alias `dirtree_get_nodename`): returns the name string of the
  dirtree node at `param_1+0x28` (data at `+0x10`, length at `+0x18`), or an empty string.
- `dirtree_set_id` @ `0x10009c2e0` (alias `dirtree_set_nodename`): a virtual call through the
  node's vtable slot `+0x48`, i.e. the setter is polymorphic over dirtree node types.

These are the API behind the `$ dirtree/*` netnodes seen in F53.

### F62. Exception records are delta-packed netnode blobs - `dbg_load_exceptions`, `launch_process`, `pipe_process`, `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`
@ `0x100179e00`: gets the exception netnode through `FUN_1001746a0(db_info, …)` and reads a blob
with `netnode_qgetblob(node, &buf, 1, 0, 0x45)`. It then deserializes with IDA's packing helpers:
`unpack_dd` for 32-bit values (the first one's sign bit marks a variant) and `unpack_ds` for
length-prefixed strings, filling a vector of **0x38-byte exception records**, each holding two
qstring fields (at `+0x20` and `+8`) plus two 32-bit fields. Existing records are freed first.

This is a concrete example of the `.i64` record encoding beyond the B-tree keys (F37): values are
stored as **delta-packed blobs** in netnodes (`unpack_dd`/`unpack_ds`), decoded on load into fixed
stride C++ structures.

### F63. Debugger process plumbing - `launch_process` / `pipe_process` / `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`
@ `0x1003b9840` / `0x1003d12d0` / `0x1003ba970`:
- `pipe_process`: creates up to two inheritable pipes (`CreatePipe` with a 0x18-byte
  `SECURITY_ATTRIBUTES`, inherit flag 1), clears inheritance on the parent ends with
  `SetHandleInformation(handle, HANDLE_FLAG_INHERIT=1, 0)`, stores the child ends in the process
  descriptor at `+0x20`/`+0x28`, calls `launch_process`, closes the now-unneeded ends, and on
  failure reports through `FUN_10002cc20` with the process name at `+0x10`.
- `launch_process` (18,460 bytes of decompiled code): builds the process invocation and calls
  **`CreateProcessW`** - the debugger's child-process creation for stdio capture.
- `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`: `TerminateProcess(handle, 0xff)`, tolerating `ERROR_INVALID_HANDLE` (6), then
  `CloseHandle`.

So the debugger launches targets with redirected stdio pipes and terminates them through these
three SDK entry points.

### F64. Navigation history and graph subsystem hooks
- `setup_graph_subsystem` @ `0x10024bbd0`: resolves the graph object from the database core
  (`*(*(db_info) + 0x638)`) and stores a path string (up to 0x400 bytes at `+8`) and a callback
  pointer at `+0x408`.
- `navstack_t_init` @ `0x100104070`: forwards to `FUN_100100380(db_info, …)` - the navigation
  stack is initialized against the database object.
- `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x1000b8570`: one address carries many export aliases
  (`lochist_entry_t_deserialize`, `lochist_t_back/fwd/get/init/seek`,
  `simpleline_place_t__rebase`, `tiplace_t__rebase`) and the body is simply `return 0;`. These are
  **default stub implementations** of the location-history and place-rebase interfaces - the
  interface exports exist at fixed addresses so the decompiler-specific `hexplace_t`/`mbui`
  implementations (F8) can be layered over them.

This illustrates a recurring pattern in IDA's SDK: several exported names share one address when
they are default implementations of a virtual interface.

### F65. Trust check and IDC-object serialization
- `is_trusted_idb` @ `0x1002e7f10`: returns true when the trust attribute at
  `(*(context+0x708) → db_info → +0x160)` is null, otherwise returns
  `FUN_1002e78b0(trust_ctx) == 1`. This is the check used by the debugger warning (F10) and the
  `$ IDA trusted_idbs` netnode (F50).
- `pack_idcobj_to_idb` @ `0x100244d10`: serializes an IDC object into the database through a
  serializer descriptor (`0x1019b0fa8`/`0x1019b0f80`) with a flag word (`param_4 | 1`) and
  returns the packed buffer.
- `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x100244dd0`: the inverse, reading a buffer through the descriptor
  `0x1019b0f90` with `FUN_1002414d0`.

Together these show the IDB supports typed object storage (pack/unpack) alongside the netnode
records, and that database trust is an attribute of the IDB itself.

### F66. Decompiler interface internals
- `set_hexdsp` @ `0x10009f590`: writes the decompiler dispatcher pointer into `*(context+0x60)`
  (the slot read by `get_hexdsp`, F15) but only after the init flag at `0x101fddb48` is set;
  otherwise it raises `interr(0x73f)`.
- `vshow_hex` @ `0x1003cc1d0` / `vshow_hex_file` @ `0x1003cc380`: the hex-dump renderer - 16 bytes
  per line with an address column and ASCII rendering via `qsnprintf` format strings, emitted
  through the message callback `FUN_10004bc80`, plus a `callui(0x17, …)` notification.
- `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x10011f7a0`: factory for the decompiler's 0x20-byte location object
  (vtable `0x1019994c8`): stores the address at `[2]`, asks the owning view for its place (vtable
  `+0x40`, falling back to `+0x48` with the address), stores a dword at `+8`, and derives the
  final field as `-result & address` (an alignment mask).

These fill in the dispatcher side of the per-architecture decompiler modules (F27/F30/F57): the
`hex*.dll` plugin installs a dispatcher, and `ida.dll` exposes it to the rest of the SDK through
`get_hexdsp`/`set_hexdsp` with `hexplace_t` locations.

### F67. Resource directory resolution - `get_ida_subdirs` / `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`
`get_ida_subdirs(container, subdir, flags)` @ `0x1003b6420` assembles search directories:
- with flag bit 0 set it includes the current processor-module directory (`get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`),
- with bit 1 set it adds `idadir(subdir)`,
- it adds every registered extra root from the list returned by `FUN_1003b61b0`,
- it checks an environment variable chosen by matching `subdir` against four known names, and
- falls back to `idadir(subdir)` when no root was added.

The four names and their environment overrides were resolved from the image
(`evidence\subdir-strings.txt`):

```
subdir   env var
'sig'    IDASGN     (FLIRT signatures)
'ids'    IDAIDS     (IDS modules)
'idc'    IDAIDC     (IDC scripts)
'til'    IDATIL     (type libraries)
```

`get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1000a4eb0` returns the current processor module's DLL name (from the db core
at `+0x5d8`), stripped of its extension and lowercased. Together these explain the "4" argument in
F13's license-source scan (`get_ida_subdirs(&list, 0, 4)` = a different resource kind) and the
plugin directory enumeration in F17.

### F68. Database-context switching and attribute merging
- `get_dbctx_id` @ `0x10009f3f0`: under mutex `0x101fddb50`, returns the current context id
  `*(context+0x58)` (or `-1` when no database is open).
- `switch_dbctx` @ `0x10009f5f0`: validates an index against the open-context count at
  `0x101fddb60`, sets the decompiler-init flag `0x101fddb48` (the flag used by F15/F66), selects
  the context from the array at `0x101fddb58 + idx*8`, copies the debugger pointer from `+0x250`
  and swaps the global current context `0x101fddb40`. IDA therefore supports several database
  contexts in one process (the `dbctx` of `validate_idb`, F48).
- `idbattrs_need_merging` @ `0x1001e2830`: walks attribute entries (stride 0x40: pointer at `+0`,
  flags in the low nibble at `+8`) and reports that merging is needed if any entry has a pointer
  or non-zero flags.

### F69. Database flag word and mini-IDB detection
- `is_database_flag` @ `0x10020b7e0` and `set_database_flag` @ `0x10020bbc0`: test/set/clear bits
  of the **database flags dword at `context+0x48`** - the same word read and written by the save
  path (F40) and updated by `switch_dbctx`-adjacent code. This is IDA's central "database state"
  bitset (e.g. read-only/dirty/snapshot bits).
- `is_miniidb` @ `0x100084650`: iterates the segment container at `db_info+0x538` and returns true
  only if every segment entry has bit 8 set in its flags byte at `+0x2c` (or the container is
  empty) - the "mini IDB" test for a stripped-down database.
- `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x1001d5390` (2,637 bytes) decompiled alongside; it queries the database encoding
  state.

### F70. Info-record accessors and database-extension recognition
- `get_idainfo_by_type` @ `0x1002710f0`: wrapper around `FUN_100267650(db_info, …)` - the info-record
  getter by type index (the storage behind F35's catalog).
- `get_idainfo_by_udm` @ `0x100200350`: the full accessor. It queries `FUN_100267650(db_info, 0,
  type, out, descriptor+0x40, 0)`, then for a typed member (`descriptor+0x48`, type nibble `0xc`
  with a resolvable short at `+0x50`) copies the value out (`FUN_1001f82e0`) or sets it
  (`FUN_1001ff920`); a member whose type is `0x500000` goes through `FUN_1000c3930`.
- `is_database_busy` @ `0x10009f4f0`: returns the byte at `db_info+0x998`.
- `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x10020b750`: case-insensitive match of a file extension against
  `"ida"`, `"idb"`, `"i64"` (resolved from the image) plus the first two component extensions
  from F43's table (`id0`, `id1`). This is the check that decides whether a file is an IDA
  database.
- `validate_idb_names` @ `0x10020bed0`: reads the database's name list (`FUN_100368e70`),
  prints each 0x18-stride name through the message callback and returns the entry count (0 on
  failure) - the consistency check for the names container.

### F71. IDS-module loading - `load_ids_module` @ `0x100302b90`
Loads a type-library `.ids` module into the database:
- The path is resolved against the current root file name (extension `ids`) or, when that does not
  match, against the module name itself with `qsplitfile`; already-loaded modules are tracked in
  the netnode at `db_info+0x738` (8-byte value stored at tag `-2` via `FUN_1003639d0`).
- It sets bit 4 in the database load flags at `db_info+0x910` (the same flag word the loader
  driver writes in F34) and then parses the module with `idt_open(&descriptor, FUN_1003000f0)`.
- `load_dirtree` @ `0x10021e0b0` is a one-line virtual dispatch (slot `+0x30`) on the dirtree
  object - the API behind the `$ dirtree/*` records.

### F72. Processor-module descriptor list and IDC file resolution
- `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree` @ `0x1000a4e90`: lazily builds the processor-module descriptor list at
  `db_core+0x5d8`. On first use it initializes the container, registers a descriptor callback
  (`FUN_100259a10`), pulls every registered module from the extlang registry with
  `for_all_extlangs(&cb, 1)` (F32), removes entries flagged unloadable (byte at `+0x51`) while
  compacting the 0x58-stride vector, and - if anything was removed - rewrites the cached list
  file in the user IDA directory (`get_user_idadir()`), one line per module and per
  register-class entry.
- `get_idc_filename` @ `0x10035c2a0`: resolves an IDC script path under mutex `0x101fe5a88` by
  searching registered directories, lazily filling them with `get_ida_subdirs(entry, "idc", 0)`
  (F67's IDC resource kind), checking each candidate with `qfileexist`, and falling back to
  `getsysfile`.

So processor modules and IDC scripts are both resolved through the same extlang/resource
machinery, and the processor list is cached to disk between runs.

### F73. Merge-handler registry
`get_merge_handlers` @ `0x100131b30` builds the registry used by the merge subsystem (F52):
it walks a static table of **0x3a (58) entries** of 10 dwords each (`UNK_101999cd0`), where
entry `[-1]` is a type index and `[0]` a handler id (`-1` = special). Depending on the merge mode
byte at `0x101fddde0` (only mode 5 skips some types - the check excludes type indices 9-11 and
0x1d), each entry is either registered through `FUN_10012bb00` into the tree at `0x101fddcd0`
or appended to the id vector at `0x101fdde50` (count `0x101fdde58`, capacity `0x101fdde60`).
It returns `0x101fdddf0` as the handler registry and optionally the tree root. `merge_handler_ctr`
@ `0x100131bd0` constructs one handler from a name string (parsed with separator `UNK_101993de8`
into qvectors) and `build_snapshot_tree` @ `0x10020a8b0` (18,549 bytes) builds the snapshot
comparison tree that feeds these handlers.

### F74. The netnode keyspace model
Three more netnode exports complete the picture of how records are keyed in the B-tree
(manager at `context+0x6a8`, F28/F29):

- `netnode_exist` @ `0x100364030`: builds a key with first byte `0`, length 10, and the
  byte-swapped node number in the following 4 bytes; searches the tree and confirms the stored
  4-byte value at entry `+4` equals the node number. So numeric nodes are indexed by a
  zero-prefixed key whose value is the node number itself.
- `netnode_get_name` @ `0x100364050`: builds a key with first byte **`'N'` (0x4e)** plus the
  byte-swapped node number, reads the record, and interprets it as `[u16 length][name bytes]`
  (verifying the trailing NUL); a special case for length 9 with an empty first char calls
  `FUN_1003662d0` (a default-name path). Optional output copies the name into a qvector.
- `netnode_rename` @ `0x1003644e0`: one-call wrapper over `FUN_10036f530(manager, …)`;
  `netnode_copy`, `get_debugger_plugins`, `free_debug_event`, `process_zipfile`, `get_problem`, `forget_problem`, `get_problem_desc`, `get_problem_name`, `netnode_valstr`, `netnode_qvalstr`, `netnode_altval`, `netnode_supstr`, `vcred_load_site`, `vcred_do_load_password`, `vcred_do_load_proxy_password`, `lcred_process_switch`, `getinf_buf`, `setinf_buf`, `getinf_str`, `get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers` @ `0x100363f50` decompiled alongside.

Combined with F29 (iteration stops when the key byte exceeds `'.'`), the keyspace falls into
classes by first key byte: `0x00` = numeric node index, `'$'` (and other bytes ≤ `'.'`) =
user-visible named netnodes, `'N'` = node-name records. This is the closest static view of the
record namespace obtained without a PDB.

### F75. Debugger plugin list, event recycling and zip iteration
- `get_debugger_plugins` @ `0x10011b040`: returns the vector of debugger plugins from the plugin
  context (`context+0x6b0`, vector at `+0x10`, entries of 0x10 bytes), lazily populating it with
  `FUN_1001164f0(..., 1)` on first use (guarded by a byte at `+0x28`).
- `free_debug_event` @ `0x1003cd4d0`: recycles a debug event by its type
  (`*(uint *)(event+0x14) & 0xfffffff`): types 1/8/11 and 3/9/10 free an attached string,
  type 5 releases through `FUN_1000499b0`, type 7 frees the exception text from `FUN_10004a6d0`;
  unexpected types raise `interr(0xcdf)`/`interr(0xce1)`. The type dword is cleared at the end.
- `process_zipfile`, `get_problem`, `forget_problem`, `get_problem_desc`, `get_problem_name`, `netnode_valstr`, `netnode_qvalstr`, `netnode_altval`, `netnode_supstr`, `vcred_load_site`, `vcred_do_load_password`, `vcred_do_load_proxy_password`, `lcred_process_switch`, `getinf_buf`, `setinf_buf`, `getinf_str`, `get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers` @ `0x1003cb3f0`: iterates a ZIP archive (open, entry enumeration, per-entry
  read) and invokes a caller callback for each member with its name and sizes - the generic zip
  reader behind archive-capable inputs.

### F76. The "problem" record family
`get_problem` @ `0x10011d4a0`, `get_problem_desc`, `get_problem_name`, `netnode_valstr`, `netnode_qvalstr`, `netnode_altval`, `netnode_supstr`, `vcred_load_site`, `vcred_do_load_password`, `vcred_do_load_proxy_password`, `lcred_process_switch`, `getinf_buf`, `setinf_buf`, `getinf_str`, `get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers` and `forget_problem` @
`0x10011d370` manage IDA's problem records (bad instructions, undefined bytes, overlapping items,
…), which are stored **inside the database info object**: each problem type is a byte index and
its container lives at `db_info + (type + 0x108) * 8`, accessed with netnode-style calls
(`func_0x000100363890` / `func_0x000100363930` with tags `0x141`, `0x41`, `0x53`).

- `get_problem(type, ea)` maps an address to a stored problem entry, adjusting the address by a
  segment base (`FUN_1001da070(db_core, 0x1d)`) and masking it for 32-bit databases
  (`db_core[3]+0x18 == 4` is the address-size test).
- `forget_problem(type, ea)` deletes one: type 0xe goes through a std::map-style search over
  exception addresses and erases with `FUN_100061bb0`, then the entry is removed from the type's
  container. Debug logging (flag `0x800`) prints a per-type name from the table at
  `0x101998dc0` (stride 0x18).

So the database also carries per-address problem markers grouped by type, alongside code, data and
names.

### F77. Netnode value accessor families
More accessors extend the keyspace model of F74:
- `netnode_valstr` @ `0x100364970` and `netnode_qvalstr` @ `0x1003644c0`: the node's value string
  is stored under key tag **`'V'` (0x56)** + byte-swapped node number; the record is
  `[u16 length][bytes]`. The `q` variant allocates instead of copying into a caller buffer
  (bounds-checked, `interr(0x4c9)` for a negative size).
- `netnode_altval` @ `0x100363dd0`: reads indexed alt-values through the key builder
  `FUN_100367aa0`. The stored record follows the `[u16 len]` header; the value is read as 8 bytes
  or 4 bytes depending on the big-endian flag at `program+0x1760` (the same flag as F29), with
  request flags selecting byte reads (`0x1000`), default `-1` (`0x200`) and an index-adjustment
  callback (`0x200`).
- `netnode_supstr`, `vcred_load_site`, `vcred_do_load_password`, `vcred_do_load_proxy_password`, `lcred_process_switch`, `getinf_buf`, `setinf_buf`, `getinf_str`, `get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers` @ `0x100364840`: one-call wrapper over the super-string reader
  `FUN_100367870` (the family used by F25/F48).

The tag-byte namespace is therefore more than `0x00`/`$`/`N`: `'N'` = names, `'V'` = value
strings, with alt-values and super-strings stored in per-node indexed containers behind the same
B-tree manager.

### F78. Vault credential resolution
Companions of `vcred_init` (F51):
- `vcred_load_site` @ `0x100374690`: derives the site key (`FUN_100373610`) and reads the
  registry value `DefaultSite` into the credential struct at `+0xb0`.
- `vcred_do_load_password` @ `0x100374600`: returns a cached password when available
  (`FUN_100373780`), otherwise runs `FUN_100373880`, obtains the vault provider
  (`FUN_1003752d0`) and calls its vtable slot `+8` with site, user, key `0x1019c2140` and the
  caller's argument; a successful result is copied into the output qstring.
- `vcred_do_load_proxy_password` @ `0x100374670`: the proxy-password variant.
- `lcred_process_switch`, `getinf_buf`, `setinf_buf`, `getinf_str`, `get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers` @ `0x1003752c0`: parses vault overrides from the command line. Each
  option starts with `-` and one letter: `-P<proxy>` (sets flag bits `0x402` at `+0xa8` and
  stores the proxy), `-h<host>` (field `+8`), `-p<password>` (field `+0x40`), `-u<user>`
  (field `+0x28`). Any other switch returns 0.

So the credential struct seen in F51 (`+8` host, `+0x28` user, `+0x40` password, `+0x58` proxy
list, `+0xb0` site, flags at `+0xa8`) is filled from three sources in order: CLI switches,
environment variables, and the `hvui` registry / vault store.

### F79. Info-record accessor variants
`getinf_buf` @ `0x1001e25d0`, `setinf_buf` @ `0x1001e2970` and `getinf_str` @ `0x1001e2770`
confirm the catalog model of F35: they share the same bounds check (`index < 100`,
`interr(0xa4d)`) and the same 0x40-byte descriptor table at `0x1019a58c0`, but dispatch to
different handlers - `FUN_1001d9370` for buffer-valued fields instead of the fixed-value
`FUN_1001d9730` of `getinf`. The descriptor's type marker (the `0x53` seen for string fields)
therefore selects which accessor family a field uses: fixed, buffer or string.
`get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers` @ `0x100131b50` returns the title string of one of the three
mergeable database slots (table at `0x101fddce0`, stride 0x18, empty when length < 2,
`interr(0xa8a)` for an out-of-range index).

### F80. Processor switching - `set_processor_type` @ `0x1000a4f30`
1,669 instructions, read at branch level (not every path):
- The requested name (`proc[:subformat]`, split on `':'`) is matched case-insensitively against
  the processor descriptor list at `db_core+0x5d8` (F72), including the cached descriptor file.
- A database operation is opened with `FUN_10004bce0(2, index, flags)`, the processor name is
  written into the info record (`FUN_1001deac0(db_core, 1, name, min(len, 0x10))`), and the
  database mode at `db_core+0x98` decides which teardown/rebuild branch runs
  (`FUN_10026e910`, `FUN_10010aa70`, `FUN_1002b0960`).
- For mode 3 it sets `db_core+0x9c` and reworks address ranges via `FUN_1000edaf0`.
- After a successful switch it calls **`init_plugins(0x40)`** - the plugin subsystem (F17) is
  re-initialized for the new processor.
- Failure paths print messages and trap (`interr(0x570/0x572/0x573)`, `swi(3)`), consistent with
  the rest of the engine.

This is the orchestration layer behind the "Do you want to change the processor type to %s?"
prompt seen in F71's dialog.

### F81. Blob and hash storage model
`netnode_blobsize` @ `0x100363e60` (3,153 bytes) shows how variable-length values are stored:
- the B-tree key for a blob record is `[tag byte][node number][blob index]`, where the node
  number and index are byte-swapped on big-endian databases (flag at `program+0x1760`, F29),
  the index is 8 bytes (6-byte key + 8) or 4 bytes normally, and only 1 byte when request flag
  `0x800` is set;
- each record starts with a `u16` length followed by the payload, and `netnode_blobsize` sums
  those lengths across all indices of a node (an infinite walk terminated by a missing record);
- request flag `0x100` routes the index through a transform callback before lookup.

`netnode_getblob` @ `0x100364070` and `netnode_hashfirst` @ `0x1003640d0` are thin wrappers over
`FUN_10036ebc0` and `FUN_10036fff0`, i.e. the blob and hash containers are separate sub-layers
addressed through the same manager, matching the model of F28/F74/F77.

### F82. Xref-resolved netnode names (first results from the fully analyzed `ida.dll`)
With `ida.dll` fully auto-analyzed in the GhidraMCP project, xrefs to string addresses were
resolved (Evidence files `xrefs-*.json`, `decomp-*.c`):
- `"$ id numbers"` (`0x101d61700`) has exactly **one** referencing function: `FUN_1015f2b10`,
  the initializer of a string-window index object. It installs vftables, opens the netnodes
  `"$ proximity view"`, `"$ pv known blobs"` and `"$ hidden msg"`, reads a 16-byte value with
  `FUN_1001da150(db_core, 0x1a, …)`, opens `"$ id numbers"` via `FUN_1003637b0`, then builds a
  std::map of ids by reading `netnode_altval(index)` until the stored count and finally marks all
  known blobs. So `"$ id numbers"` is the numeric-to-string-id index of the strings subsystem.
- `"$ IDA trusted_idbs"` (`0x1019ba950`) has exactly one xref: `FUN_100001960`, which is
  `DAT_101fde250 = CreateMutexA(0, 0, "$ IDA trusted_idbs"); atexit(...)`.

*Correction*: F50 described `"$ IDA trusted_idbs"` as the trust check's "persistent node". It is
actually a **named mutex** that guards the trusted-IDB state, not a database netnode - consistent
with it being absent from the 62 named netnodes found inside the `.i64` file (F53).

The `db_info+0x7a0/+0x7a8` identity netnode itself was not among these string xrefs; locating its
initializer would need a data-flow search rather than a name xref, and remains open.

### F83. The db_info+0x7a0/+0x7a8 fields resolved
A displacement scan of every instruction in the fully analyzed `ida.dll`
(`tools\ghidra-scripts\Scan7a0.java`: 193 operand hits for `0x7a0`/`0x7a8`, most of them
stack-local noise) left two real candidates on heap objects, and decompilation identified the
initializer as `FUN_100206d30`:

```c
lVar1 = *(longlong *)(param_1 + 0x668);            // db_info
netnode_check(lVar1 + 0x798, "$ nmSerEA", 0, 1);
netnode_check(lVar1 + 0x7a0, "$ nmSerN", 0, 1);
*(longlong *)(lVar1 + 0x7a8) = netnode_altval(*(longlong *)(lVar1 + 0x7a0), -1, 0x41);
netnode_check(lVar1 + 0x7c8, "$ fixups", 0, 1);
FUN_100363aa0(lVar1 + 0x788, param_1, "$ patches", 0);
FUN_100363aa0(lVar1 + 0x738, param_1, "$ imports", 0);
```

So `db_info+0x7a0` is the handle of the **`"$ nmSerN"`** netnode (next to `"$ nmSerEA"` at
`+0x798`), and `+0x7a8` caches its `altval(-1)` - the last used index. `flush_buffers` (F40's
callee) writes the cached value back with tag `-1` when the database is flushed, which keeps the
counter consistent with the stored entries. Both `"$ nmSerN"` and `"$ nmSerEA"` were independently
found inside the real `.i64` in F53.

The same function also binds `"$ fixups"` (`+0x7c8`), `"$ patches"` (`+0x788`) and
`"$ imports"` (`+0x738`) to fixed db_info slots, completing the netnode-slot map of the database
object.

### F84. The Golang helper plugin `plugins\golang.dll`
Descriptor at `0x180022000`: version 900, flags `0x15`, name "Golang helper", init
`0x180001130` (`evidence\golang-plugin-struct.txt`). Init allocates a 0x220-byte object
(`FUN_180001d30`) which:
- stores three engine handles from SDK getters at `[1]`-`[3]`,
- installs the primary vtable `0x180019448` plus auxiliary tables at `[0xd]`, `[0x10]`,
  `[0x13]`, `[0x15]`, `[0x19]`, `[0x1a]`,
- sets interface version fields `0x1010000` at `+0x204` and `0x100` at `+0x208`,
- hooks three engine event listeners (`func_0x00018001429d(3, …)`, `(0, …)` and
  `func_0x000180014165(0, …)`),
- registers a UI action through `callui(0x7f, …)` / `callui(0x81, …)` and publishes itself as
  module data (`func_0x0001800142bb(0x180022250, obj)`).

This is the same plugin-object idiom as F38 (IDAPython), F39 (dbg), F45 (dwarf) and F54 (objc):
descriptor + heap object holding engine handles, function tables and event hooks.

### F87. Decompiler core registration - `FUN_1802294f0` in `hexx64.dll`
Beyond the descriptor/init chain of F27: when the license/support gate passes it calls
`FUN_1802294f0` @ `0x1802294f0`, the actual registration core (4,583 bytes of decompiled code).
Observed actions:
- runs internal setters (`FUN_1802229b0`, `FUN_180228ab0`) and checks a callback from the
  decompiler object's vtable before continuing;
- installs a process-wide invalid-parameter handler (`_set_invalid_parameter_handler` with
  `FUN_18022c7b0`) and initializes further decompiler state (`FUN_18021f130`, `FUN_18028c220`,
  `FUN_180267260`, `FUN_18027da40`, …);
- registers four engine event hooks via `func_0x0001802bd347(event, …)` for event ids 0–3 and a
  UI action with `func_0x0001802bd341(&UNK_1802e47c0, 0x1b, FUN_180228870, param_1)`, trapping
  (`interr(0xcc9f)`) when the action registration fails;
- builds diagnostic strings (version/edition fields at decompiler state `+0x54…+0x59`) and logs
  them.
On the alternate branch (a capability flag set) it also calls `FUN_1802832d0` and sets a bit in
the state object before registering.

This is the deepest decompiler-module code reached so far; function names are Ghidra-level and
the individual callees remain unexamined.

### F88. Engine handle getters and the context layout
Three one-line exports return addresses inside the global context object (`0x101fddb40`):
- `get_ph` @ `0x10009f4e0` → `ctx + 0x380` (processor handle),
- `get_ash` @ `0x10009f3e0` → `ctx + 0x410` (address-space handle),
- `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10009f480` → `ctx + 0x5b0` (address handle).

These are the handles that every plugin init object captures (F38, F39, F84). They also fill in
the context layout gathered across this report:

```
ctx+0x380  processor handle      ctx+0x5d0  value slot (F35)
ctx+0x390  instruction units     ctx+0x5d8  idp container (F72)
ctx+0x410  address space        ctx+0x668  database info object (F33+)
ctx+0x48   db flags word        ctx+0x6a8  netnode B-tree manager (F28)
ctx+0x58   db context id        ctx+0x6b0  plugin context (F75)
ctx+0x260  inf record           ctx+0x708  trust context (F65)
ctx+0x4c/0x50  support period fields
```

### F89. Ordered B-tree search and entry layout - `netnode_lower_bound` @ `0x1003642b0`
`netnode_lower_bound(node, index, flags)` performs an ordered search in the tree and then
validates the found entry:
- the key is `[tag byte][node number][optional index]` (index byte-swapped on big-endian
  databases, F29/F81), with index `param_2 - 1` when an index is given;
- the found entry is checked against the manager's key-length byte at `+0x16f9`: the short at
  `entry+1` must equal `keylen*2 + 2`, the node number stored at `entry+4` must match the
  requested node (with the same conditional byte swap), and the byte at `entry+4+keylen` must
  equal the requested tag;
- on success it returns the 4-byte value stored at `entry+5+keylen`, else `-1`.

So a B-tree entry carries its node number and tag inline, with the payload length derived from
the key length - matching the `[u16 len][payload]` records seen by the blob accessors (F81).
`netnode_charval` @ `0x100367ba0` is the 1-byte variant (request flag `0x1000`, value read at
`record+2`, default `-1` when flag `0x200` is set), and `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1003648c0` wraps the
super-value reader.

### F90. Function database model - `add_func_ex` / `get_func` / `reanalyze_function`
- `get_func` @ `0x100223cd0`: looks an address up in the function tree at `db_info+0x588`
  (`FUN_10013ab00`). If the entry is a tail chunk (bit 15 of the flags dword at `+0x10`), it
  resolves the owner through a second tree at `db_info+0x5a8` and verifies that the requested
  address lies in the owner's range.
- `add_func_ex` @ `0x1002231e0` (8,135 bytes): the function-creation path. It checks the code
  metadata for the address with the accessor from F44 (`FUN_10006d8f0(db_info, ea, 4)`,
  flag bits `0x600`), consults `inf` fields (`FUN_1001da070(*db_core, 9/10)`), derives the function
  end when unset, creates the `func_t` (`FUN_100216f50`, fallback `FUN_100219590`) and inserts it
  into the function tree (`FUN_10013af10(db_info+0x588, …)`), then registers the name
  (`get_ea_name` → `FUN_10013dda0`/`FUN_100076dd0`). The remainder (read out of context here)
  continues with the chunk bookkeeping.
- `reanalyze_function` @ `0x1002242d0`: wrapper dispatching to `FUN_10021c510(db_info, ea,
  callback, args, flag)` - the auto-analysis re-run entry for one function.

So functions are stored in an address-keyed tree with a companion tail-chunk tree, and creation
reuses the per-address metadata byte accessed in F44.

### F91. Function attributes and return determination
- `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1002234d0`: resolves the function through the tree at `db_info+0x588`
  (following tail chunks to the owner), then reads its flags dword at `+0x10`. Bit 9 triggers a
  deeper recursive check (`FUN_10021fd20`) guarded by a depth counter at the global analysis
  object `+0x34` capped at 0x200. The return value is derived from the flag byte
  (`~flags & 1`); the exact bit semantics are not established here.
- `set_func_end` @ `0x1002243b0` (9,446 bytes): adjusts a function's end address - it re-reads
  the code metadata (F44 accessor `FUN_10006d8f0`), removes the old tree entry, reinserts the
  updated one (`FUN_10013af10(db_info+0x588)`) and mirrors the change into the chunk structure
  (`FUN_10021a110`).
- `set_func_cmt` @ `0x100224380` and `set_func_name_if_jumpfunc` @ `0x1002243d0` (6,628 bytes):
  set a function comment and auto-generate a name for jump functions, respectively.

The recurring helpers across F90/F91 are the function tree at `db_info+0x588`, the chunk mirror
at `+0x5a8`, and the metadata accessor of F44.

### F92. Exception record serialization format
`dbg_save_exceptions` @ `0x100179e20` is the writer matching the reader in F62
(`dbg_load_exceptions`):
- The blob starts with a header dword `record_count | 0x80000000` (the high bit marks the count
  field, matching the reader's sign-bit handling).
- Each record is 0x38 bytes (0xe dwords) and is serialized as:
  `pack_dd(field0)`, `pack_dd(field1)`, `pack_dd(len1)`, `string1 bytes`,
  `pack_dd(len2)`, `string2 bytes`.
- `pack_dd` is IDA's variable-length integer encoder (the counterpart of the reader's
  `unpack_dd`), and the string lengths are capped at `0xffffffff` (`interr(4)` otherwise).
- The growth code (reserve/copy per fragment) is the same qvector append idiom seen throughout
  the engine.

`copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1003cc950` (4,056 bytes) was decompiled alongside as another member of
the debug-event family (F75).

### F93. Environment access and process exit
- `qgetenv` @ `0x1003ba400`: thread-safe environment lookup. Lazy double-checked init of a
  thread-id guard struct (`GetCurrentThreadId`) and a `CRITICAL_SECTION` (`InitializeCriticalSection`),
  then `_dupenv_s(name, ...)`, copy of the value into a caller qvector (or discard), `free`, and
  `LeaveCriticalSection`. Returns false when the variable is unset or empty - the primitive behind
  every `VAULT_*`, `IDASGN`, `GHIDRA_*`-style lookup quoted in this report.
- `qexit` @ `0x1003af640`: process-exit path. Sets an exiting flag, constructs an exit-callback
  object (vtable `0x1019c6aa0`) and, depending on `is_main_thread()`, either invokes it directly
  or dispatches it through `callui(0x56, obj, 2)`; a re-entry guard raises `interr(0x222)`, then
  `exit(code)`.
- `qwait` is not an export of `ida.dll` (name lookup failed), so it was not analyzed.

### F94. The naming subsystem
- `get_ea_name` @ `0x1000975b0`: wrapper over `FUN_10008e150(db_info, …)` - resolves the name for an address.
- `validate_name` @ `0x100098690`: passes the name plus two option dwords into
  `FUN_100096640(ctx+0x380, …)` - i.e. validation runs against the processor handle (F88), since
  valid identifier characters are processor-specific (compare F54's Objective-C character
  registration).
- `set_name` @ `0x100098650` (14,702 bytes): the name-assignment path. It consults the
  demangler/name tables (`FUN_10008b6d0`, `FUN_10008c190`), opens a database operation for names
  (`FUN_10004bce0(0x1e, ea, name, flags)`), reads an `inf` field for limits, and emits
  warning/error messages for rejected names in several cases. The flag word controls options
  such as auto-generated names and local vs global scope (bits tested at `0xc`, `0x13`, ...).

Names live in the database alongside functions (F90) - the `$ dirtree/names` netnode (F86) is
their directory index.

### F95. Segment database model
- `add_segm_ex` @ `0x10020eb70`: one-call wrapper over `FUN_10020c1b0(db_info, …)`.
- `get_segm_name` @ `0x1000844b0`: reads the segment container at `db_info+0x538` (F69). The
  segment array is cached at `db_info+0x6c0` (`data` at `+0x70`, count at `+0x78`), entries of
  **0x38 bytes** = `segment_t`, with a qstring name at `+0` and a flags byte at `+0x2c`; when the
  cached index is invalid it resolves the segment index by address (`FUN_10013ae20`) and formats
  a default name. Optional post-processing cleans the name (`FUN_1000923d0`).
- `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10020ed30`: removes a segment from the tree at `db_info+0x538`
  (`FUN_10013a720`), clears netnode altval tag `10` for its address node, updates the **segment
  count** `inf` field 4 (`getinf(4)`/`setinf(4, n+1)`), notifies the UI with `callui(1)`, and
  fires database events `0x13`/`0x14` (`FUN_10006c370`). The `& 8` flag check on the segment entry
  is the same bit `is_miniidb` (F69) tests.
- `get_segm_by_name` @ `0x100084430` (7,348 bytes) is the name-to-segment search over the same
  container.

Segments are thus 0x38-byte records in an address-keyed tree, mirrored by a cached vector and
counted in the info record.

### F96. Archive input layer
- `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1003cb2b0`: installs a virtual **linput** (IDA's layered input-source
  abstraction) over a ZIP file by filling a callback table with its own functions
  (`FUN_1003cb1b0`, `FUN_1003cb140`, `FUN_1003cb100`, `is_control_tty`), opens the archive
  (`FUN_1016192a0`), iterates members (`FUN_101618e00` count, `FUN_101618ea0` next) and hands each
  to the member processor `FUN_1003cabf0`, then closes.
- `process_zipfile_entry` @ `0x1003cb580`: seeks to one named member
  (`FUN_101618f60(zip, name, (flag ^ 1) + 1)` - mode 1 or 2), processes it, closes.
- `process_archive` @ `0x10025e810` (13,411 bytes): the archive-capable loader driver - it
  resolves the nested file name, emits progress/message strings through the message callback and
  dispatches the extracted member to the loader machinery.

So archive handling in IDA is layered: `linput` (byte source) → zip callbacks → member
processing → loader dispatch.

### F97. IDAPython executor internals - `FUN_180004210` in `idapython3.dll`
The run function of F38 forwards to `FUN_180004210(filename, args, argv, code, error_out)`
(5,368 bytes decompiled). Observed:
- The CPython C-API is reached through the plugin singleton (`DAT_180020328`, F38) as a table of
  resolved function pointers: slots used include `+0x230`, `+0x248`, `+0x2d0`, `+0x3e8`
  (`1000` decimal in the pseudocode), `+0x1c0` (error check), `+0x1a0` and `+0x3f0`.
- It fetches the `__main__` module and its dict, then prepends the 24-byte header
  `"# -*- coding: UTF-8 -*-\n"` to the supplied code before compiling/executing it.
- Execution is two-phase: first with flag `0x102`, and if that fails, with `0x101` after
  formatting the Python exception via `PyW_GetError`.
- On success it runs an executor hook (`param_1[0x45]`), stores the result into the `__main__`
  dict and decrefs it.

So IDAPython resolves the Python DLL at runtime and keeps the API in a plugin-owned pointer
table; the executor itself is a small two-phase wrapper around the CPython run-string API.

### F98. Auto-analysis control
- `plan_and_wait` @ `0x1000f1d70` (4,760 bytes): the analysis planner for an address range.
  It optionally sets the high bit of `inf` field 10 (`setinf(10, flags | 0x80000000)`), collects
  the segments intersecting the range into a std::set, then for each planned phase checks the
  phase bitmask table at `0x101997370` (`&UNK_101997370 + phase*4`) against `inf[10]` and queues
  the range (`FUN_1000ef140`) when enabled. It shows the wait box (`callui(0x19)`), drives the
  analysis engine (`FUN_1000eeda0(…, 3)`), reports progress with `callui(0x18, 10, 0)`, and
  afterwards clears bit 0x10 in the affected segment flags and calls `update_segm`.
- `auto_cancel` @ `0x1000f1720`: removes an address range from the analysis queues of the
  context at `ctx+0x5e0` (queue ids 1, 2, 3, 6 plus two rangesets at `+0x470`/`+0x4b8`) and
  updates the corresponding netnode records (`tag 0x41` and `0x50`).
- `auto_wait` @ `0x1000f1a40`: waits for pending analysis (`FUN_1000ee370(db_info, 0, -1)`,
  returns true unless it reported -1).

This is the control surface around the auto-analysis engine whose phases create the `$ Auto*`
records seen in F86.

### F99. Checksum implementations
The checksum functions behind the info-record fields `input.checksum.crc32/md5/sha256` (F35):
- `calc_crc32` @ `0x1003cbcb0`: table-driven CRC32 using a 256-entry dword table at
  `0x101d632a0`, consuming multiple bytes per round (slice-by-4/8 style unrolled XORs).
- `calc_file_crc32` @ `0x1003cbcc0`: seeks the input file to 0, reads it in 0x1000-byte chunks and
  folds each chunk into the running CRC (`FUN_10161a290`).
- `sha256_init/update/final` @ `0x1003d0470`/`0x1003d04b0`/`0x1003d0290`: a standard SHA-256
  Merkle-Damgard implementation - `update` buffers against a 0x40-byte block (`*state & 0x3f`)
  copying into the state at `+0x28`.
- `MD5Init/Update/Final/Transform` @ `0x1003cf…`: standard MD5.

So all three checksums in the info record are conventional, self-contained hash implementations;
the field-population call sites were not traced in this pass.

### F100. Checksum field-population sites resolved
Following up F99 with xrefs in the fully analyzed `ida.dll` (callers of the inf setter
`FUN_1001dea50` scanned for indices 0x4c/0x50/0x5c), the writer is **`FUN_10025ca90`** @
`0x10025ca90`:
- allocates a 0x10000-byte buffer, `MD5Init` + `sha256_init`, seeks the input file to 0 and reads
  it in `0x10000`-byte chunks;
- per chunk: `crc = calc_crc32(crc, buf, n)`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `sha256_update`;
- at EOF: `MD5Final` (16 bytes), `sha256_final` (32 bytes) and then writes:
  - `FUN_1001dea50(inf, 0x5c, crc32)` - index 92 = `input.checksum.crc32`,
  - `FUN_1001deac0(inf, 0x4c, md5, 0x10)` - index 76 = `input.checksum.md5`,
  - `FUN_1001deac0(inf, 0x50, sha256, 0x20)` - index 80 = `input.checksum.sha256`.

This closes the checksum-field thread: all three info-record checksums are computed in one pass
over the loaded input file by this function (called from the binary/non-binary load drivers of
F34), and the indices match the F35 catalog names exactly. Evidence:
`checksum-setter-hits.txt` and `checksum-setter-10025ca90.c` are retained; the other scanned
setinf callers matched the marker strings only in unrelated contexts.

### F101. Entry-point database
- `get_entry` @ `0x10024d7a0`: reads the entry-point node at `db_info+0x7c0` (`[0xf8]`) with an
  altval-style lookup (tag `0x41`), stores ordinals as `ordinal - 1`, and normalizes the address
  by the segment delta for 32-bit databases (same masking idiom as F76).
- `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10024d860`: the reverse lookup - builds a B-tree key with tag
  **`'I'` (0x49)** and `ordinal+1`, then reads the stored 4- or 8-byte value (width selected by
  the big-endian database flag at `+0x1760`, as in F29).
- `add_entry` @ `0x10024d760`: wrapper over `FUN_10024c2c0(db_info, …)`.
- `get_entry_name` @ `0x10024d820`: name lookup for an entry.

So entry points are an ordinal-indexed netnode pair (forward: ordinal→ea under tag 0x41; reverse:
ea→ordinal under tag 'I'), persisted in the `$ entry points` record of the database (F53).

### F102. Search subsystem
- `find_binary` @ `0x1001ed730`: normalizes the address range (min/max), optionally snaps the
  bounds to the nearest valid code/data item (`func_0x00010007e590` backwards,
  `func_0x00010007db70` forwards), compiles the pattern with `FUN_1001ea160(db_info, …)`, and
  calls `bin_search` with converted option flags.
- `bin_search` @ `0x1001ecf30` (13,325 bytes): the low-level pattern scanner over the database -
  it uses the per-address metadata accessor (F44), the `inf` flag accessor
  (`getinf_flag(3, 0x40)`), and the file's byte-encoding state (`func_0x0001003b7850`), matching
  bytes with masks across the range.
- `find_code` @ `0x1001ed8c0` / `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1001ed8e0`: direction-aware searches
  (`param_2 & 1` selects backward), using the current selection from `callui(9, …)` when flag
  `0x800` is set, then dispatching to the forward (`FUN_100075390`) or backward
  (`FUN_100073da0`) search with a per-byte predicate.

So searching is layered: a compiled pattern or predicate → range bounds snapped to items →
low-level scan through the address metadata.

### F103. Type-system access layer
- `get_tinfo` @ `0x100204790`: resolves the type at an address - copies the `tinfo_t` (`copy_tinfo_t`),
  reads a 16-byte value from netnode tag `0x1a` (the same tag seen in F86's string-window
  initializer), looks it up (`FUN_1001f9190`), inspects a `tinfo` property (`get_tinfo_property`,
  low nibble `0xe` special case) and falls back to another resolver (`FUN_1001f8e10`) before
  clearing the temporary.
- `set_tinfo` @ `0x1002047d0`: the setter wrapper.
- `print_type` @ `0x100271780`: formats a type for display - gets the `tinfo` for the address
  (`FUN_1002038c0`), resolves the symbol name there (`get_ea_name`, with a `0x40` fallback flag),
  applies formatting (`FUN_1001ee560`) and calls `print_tinfo(...)` with the caller's flags
  (bit 4 selects one option); a failed lookup clears the `tinfo_t`.
- `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x100271580`: wrapper over `FUN_10026ccd0(db_info, …)` - the C declaration parser
  entry.

The type system is thus a tinfo store keyed through the database (with the TIL manager of F60),
exposed as address→type get/set plus text parse/print.

### F104. Fourth decompiler module confirms the shared gate - `plugins\hexppc.dll`
Descriptor at `0x18033f300`: version 900, flags `0x1`, "Hex-Rays Decompiler", "This is a
decompilation plugin.", init `0x180224c90` (`evidence\hexppc-plugin-struct.txt`). Chain:
init → `FUN_180227650` → table `0x1802deff0` → entry `0x180227590`. After address
normalization this function is identical to hexx64's gate `FUN_180227e60` (normalized length
4,948 in both; unified diff = 2 lines, the `// resolved` header). With hexarm (F30), hexmips
(F57) and now hexppc all matching, **all four examined `hex*.dll` modules carry the same
license/support gate and registration code**, differing only in architecture tables.

### F105. Core callbacks of the DBG-info plugin - `dbg.dll`
Following the vtable entries installed by the init (F39), at `PTR_FUN_18000ccd8` / `PTR_FUN_18000cce8`:
- `FUN_180008c90` (5,911 bytes) is the DBG-file ingestion callback:
  - `netnode_check("$ dbg_params")`, then `netnode_supval(node, 0, …)` must return exactly 0x18
    bytes (a parameter struct) and `netnode_supstr(node, 1, buf)` supplies the DBG file path;
  - opens the file with `open_linput`, then runs the **dwarf plugin** for the x86 processor
    families (`inf[5]` 10/11): `find_plugin("dwarf", 1)` + `run_plugin(...)` - direct
    plugin-to-plugin invocation - and persists the handle back into `"$ dbg_params"`;
  - scans the file for debug signatures: `0x4944` ("DI"), `0x4550` ("PE"), `0x454e` ("NE"),
    seeking to 0x3c to read the PE header pointer (`e_lfanew`), and dispatches to
    `FUN_180006090` / `FUN_180005ef0` per format.
- `FUN_180001810` is the destructor: restores the vtable, `remove_event_listener(obj+0xd)`,
  frees the owned fields and calls `clr_module_data`.
- `FUN_180007380` and `FUN_180001690` are further small callbacks from the same tables.

This shows the DBG plugin is not standalone: it parses the debug directory of the input and hands
work to the DWARF plugin through the same plugin registry as F75.

### F106. The XNU debugger backend `plugins\xnu_user.dll`
Descriptor at `0x180069000`: version 900, flags `0x13`, comment "Remote GDB debugger plugin",
name "Remote XNU debugger", init `0x1800011a0` (`evidence\xnu_user-plugin-struct.txt`). The init
(background headless run) allocates a **0x9f8-byte debugger object** and fills it:
- engine handles from SDK getters at `[1]`-`[3]`,
- protocol/connection parameters: short `0x1f` (31) and `0x10` (16) fields, buffer sizes
  `0x1000` and `0x10000`, a constant `0x23fa0112d445` at `[0x13]`,
- two embedded 0x400-byte sub-objects initialized by `FUN_18003e500` (packet buffers, with
  `&UNK_180054dd8` / `&UNK_180054e60` as their vtables),
- a std::list-style sentinel (self-linked triple, tag `0x101`) at `[0x135]`,
- primary vtable `&UNK_180055508` and an auxiliary table at `[0xd] = &UNK_180055540`,
- registration of the object with the debugger framework (`func_0x00018004ffd5(0x1800691f0,
  obj)`) and, after capability checks, installation of the event listener
  (`func_0x00018004ffb7(1, …)` / `(8, …)`) and publication as the active debugger
  (`*(longlong **)dbg_exref = obj + 0xf`).

This is the remote-GDB transport for macOS/XNU targets, the same object idiom as dbg.dll
(F39/F105) with protocol state instead of a debug-info loader.

### F107. The real body of segment creation - `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10020c1b0`
The 15,617-byte function behind `add_segm_ex` (F95), read in the version decompiled during the
checksum trace:
- **Validation** with coded failures: a null segment descriptor prints
  "add_segm_ex(): Invalid segment…" (0x1019ace78); a missing processor selection aborts with
  "You forgot to call set_processor_type()"; the start/end are checked against the address-space
  size (`0x100000000`, or `-1` for 8-byte addressed databases) and the segment base
  (`get_segm_base`), producing error codes `0x6c8`, `0x6c9`, `0x5dd`, `0x500`, `0x505`, `0x501`–
  `0x504`.
- **Tree operations** on the segment container at `db_info+0x538`: find (`FUN_10013ab00`),
  insert (`FUN_10013a660`), successor (`FUN_10013b240`), plus overlap resolution with neighbor
  adjustment (`FUN_10020e320`, recursive).
- **Info-record updates**: `inf` fields `0x17` (min ea) and `0x18` (max ea) are widened to the
  new segment, and `inf` field 4 (segment count) is incremented (`getinf(4)`/`setinf(4, n+1)`)
  unless the segment is a special one (flag `& 8`, F69) - matching `del_segm` (F95).
- **Events and UI**: `FUN_10006c370(0x3f, …)` and `(0x12, …)`, `callui(1)`, with progress/error
  reporting through `FUN_1000524d0`/`FUN_1000524a0`.

The function also consults `get_merge_state()` before mutating info fields, so segment creation is
merge-aware (F52/F73).

### F108. String-literal subsystem
- `get_str_type` @ `0x10007cae0`: normalizes the address (segment delta, 32-bit mask as in F76),
  reads a 4-byte record from the database netnode with tag `0x41` (`FUN_100363a30`), and returns
  `value - 1` or `-1` when absent. So each string literal address stores its type index in a
  netnode.
- `create_strlit` @ `0x10002cd90`: determines the element width (1/2/4 bytes) and header size
  (0/1/4) from the type bits, computes `get_max_strlit_length`, aligns the length, then creates
  the data item with type flag `0x50000000` (`create_data`) and records the encoding. When
  `inf` field `0x31` has bit 0 set it also auto-generates a name for the literal
  (`set_name(ea, name, 0x1800)`) and, depending on bits 0/1, runs the name-cleanup helpers
  (`func_0x000100098630`, `func_0x000100098150`).
- `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10002d5b0`: wrapper over `FUN_10002bb70(ctx, …)` - decodes the
  literal's bytes according to its recorded encoding.

The strlit type/encoding state lives in the same netnode infrastructure as the other record
families, with `inf` field `0x31` as the global policy word for auto-naming.

### F109. Switch and jumptable metadata records
- `get_switch_info` @ `0x1001e7560`: reads a super-value (tag `0x53`, buffer 0x400) from the
  address's netnode and deserializes the `switch_info_t` with `FUN_1001e6330`, then normalizes
  flags (clears bit 0x10000 when bit 0 is unset; for database sub-version 0xd clears
  `0x84002`-shaped flags) and post-processes with `FUN_1001e3c50`.
- `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1001e7300`: reads a 0x14-byte super-value at tag `4` and unpacks two
  values - as 64-bit with `unpack_dq`, or as 32-bit `unpack_dd` when the runtime check
  (`func_0x0001003b6bc0`) says so, with `0xffffffff` mapped to `-1`. The first value is converted
  from netnode address to ea with `node2ea`.
- `get_opinfo` @ `0x10007c8d0`: wrapper over `FUN_10006e200(db_info, …)`.

This is a third concrete example of the delta-packed netnode record encoding (F62/F92): typed
metadata blobs decoded by `unpack_d*` with sentinel handling, here for switch tables.

### F110. Merge-handler factories
- `create_nodeval_merge_handler` @ `0x1001311e0`: builds one merge handler for a node-value
  record. It first asks the target's vtable (`(*(*param_1) + 8)(*param_1, param_4)`) whether the
  record is relevant, allocates the handler with `FUN_10012e240(registry, name, flags)` (flags
  OR-ed with `0x4000` when no custom value-present callback object is passed), stores the record
  type at `+0x90`, initializes with `FUN_100128110(handler, type, name, mode)`, and finally
  releases the callback object through its vtable slot `+0x20`.
- `create_std_modmerge_handlers` @ `0x100131830`: the standard set - iterates descriptors of
  stride `0x18` (fields: name at `-0x18`, a mode byte at `-8`, flags at `0`, optional callback at
  `+8`), creating one handler per descriptor with the same `FUN_10012e240` /
  `FUN_100128110` pattern and a shared context value.
- `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1001313e0`: the plural/table-driven variant.

So merging is driven by a registry of per-record-type handlers, each created from descriptor
entries with a type id, a name and a mode/factory pair - the machinery behind F52's handler table
and F73's 58-entry registry.

### F111. Debugger memory state and input path
- `is_dbgmem_valid` @ `0x1000c0ad0`: true when the debug-memory object at `db_info+0x288` is
  absent or the config-valid byte at `db_info+0x2a5` is set.
- `invalidate_dbgmem_config` @ `0x1000c0a80`: clears that byte and resets the 8-byte cached
  address at `db_info+0x320` to `-1` (the same cache slot used by the byte accessor, F44).
- `invalidate_dbgmem_contents` @ `0x1000c0ab0` (7,091 bytes): the content-side invalidation.
- `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1000c0940`: when `inf[3]` has the high bit set it reads the stored
  input path from netnode tag `0x61` (0x104-byte buffer); otherwise it resolves through the
  `inf` buffer accessor for the descriptor at `0x1019a7100`.

So the debugger's memory view is another cached, flag-guarded structure hung off the same
`db_info` object, and the input path is persisted as a netnode super-string.

### F112. Dirtree entry array model
From the entry-accessor trio:
- `dirtree_find_entry` @ `0x10033b9a0`: the dirtree keeps an array of **0xc0-byte entries** at
  `tree+0x30` with the count at `+0x38`. A global current-entry pair
  (`0x101f6ccd0` = index, `0x101f6ccd8` = valid flag) caches the last lookup. For the cached
  entry it walks the entry's sub-list at `entry+0x18` (count at `entry+0x20`) with a **9-byte
  stride**, matching keys via `FUN_10033b5c0`. It returns a 16-byte result and sets
  `0xffffffffffffff02` in the high part when the key was not found (`uStack_40 == -1` but
  `uStack_38 != 0`).
- `dirtree_get_entry_attrs` @ `0x10033bcd0`: fetches the entry with `FUN_1003371d0` and formats
  its attributes into a qstring.
- `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10033bd20`: bounds-checks the index against the count and copies
  the 0xc0-byte entry (`FUN_100049100`), or dispatches through the tree's vtable for the special
  case.

The dirtree is thus an index-addressed array of fixed-size records with 9-byte keyed sub-lists -
the backing store of the `$ dirtree/*` netnodes (F53/F86).

### F113. Reference-info (refinfo) records
- `get_refinfo` @ `0x1000c3fe0`: with `opoff & 0xf == 0xf` it probes up to 8 reference slots, deriving a type index per slot (base 9 or 0xc depending on bit 0x80 for slots 0-2, a computed index for slots 6-7, base 0x12 or 0x15 otherwise) and calling `FUN_1000c0c70(ctx, ea, out, index)`; for a single slot below 8 it resolves one index.
- `get_item_refinfo` @ `0x1000976c0`: reads the per-address metadata with the F44 accessor, and when bit 10 is set tries the fast path `is_off(meta, opoff)` + `FUN_1000c2e30`. Otherwise it resolves the operand offset (`FUN_100075170` when the metadata flags are `0x200`), runs the general resolver `FUN_100096e80`, and copies out a `refinfo_t` (four 32-bit fields plus two 64-bit fields) when the lookup succeeded.
- `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x10009de80` (2,288 bytes): the descriptor table of the built-in reference types.

So fixups/reference info are per-address, per-operand records resolved through the same metadata byte as names and functions, with a small typed descriptor list.

### F114. Data-item creation - `add_byte` / `add_word` / `add_dword` / `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`
The `add_*` family creates a data item of a given width at an address:
- `add_byte` @ `0x1001e6bf0`: resolves the segment base for the address (`FUN_10006f6a0`) and
  creates the item with value `param_2 + base` and type 3 (`FUN_10007a960`).
- `add_dword` @ `0x1001e6c50` (1,192 bytes): converts the value to an address
  (`FUN_10006f7d0`), then splits it across the item fields according to bitness - it tests the
  32-bit mode flag (`FUN_1001da1c0(*db_core, 3, 0x20)`), shifts by the processor's byte width
  (`FUN_1000739b0`), writes the low half (`FUN_100075c50`) and creates the item.
- `add_word` @ `0x1001e6cf0` and `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1001e6ca0` are the 2- and 8-byte variants.

This is the low-level counterpart of the type-aware `create_data` (F108): width-specific item creation with address-splitting for the database's address size.

The prioritized open-items list produced during this pass is saved as
`report\open-items-draft.md` (15 items with F-cross-references and a concrete next step each).

### F115. More address-keyed record containers in db_info
- `add_hidden_range` @ `0x10007b460`: inserts a hidden range into the address-keyed tree at **`db_info+0x498`** (`FUN_10013a660`, the same tree API as segments and functions). Each entry is `{start, end, description, header, footer, color}` with the strings duplicated, and the most recent range is cached at `db_info+0x510…+0x528`.
- `add_sourcefile` @ `0x10007b570`: maps an address range to a source file name in the tree at **`db_info+0x448`**: it first clears/merges overlapping entries (`FUN_10013afa0`), inserts `{start, end, strdup(name)}`, then re-sorts (`FUN_10013b390`).
- `add_tryblk` @ `0x1002acba0` (9,076 bytes): exception try-block records - it resolves the owning function (`FUN_1002ac870`, `FUN_100070980`), gathers the existing block list (`FUN_1002a9f60`), rebuilds an array of 0xd-qword records (`FUN_1002a55d0`), and commits through `FUN_1002ab550`.
- `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding` @ `0x1002582c0`: register-variable registration (wrapper).

The recurring container pattern of the database object is now clear: fixed-stride records in address-keyed red-black trees at dedicated `db_info` offsets (segments `+0x538`, functions `+0x588`, names, source files `+0x448`, hidden ranges `+0x498`, …).

### F116. The GDB debugger backend `plugins\gdb_user.dll`
(Delegated analysis, full write-up in `evidence\gdb-plugin-findings.md`.)
Descriptor `PLUGIN` @ `0x18004c000`: packed version/flags `0x13000000384` (version 900,
flags 0x13), init `0x1800011e0`, term/run NULL, comment and help "Remote GDB debugger plugin",
name "Remote GDB debugger", empty hotkey. The init builds a **0x898-byte `dbg_plugmod_t`**,
installs vtables, hooks event listeners 1 and 8, and publishes itself as `dbg_exref`. Its
callback table at `0x18003d398` starts with a trampoline `0x180004980` that calls vtable slot
`+0x20` (`0x1800028c0`) and forces a true return; the second entry `0x1800024f0` is the
destructor used when init fails. Strings include GDB remote-protocol messages,
`gdb_arch.cfg`/`dbg_gdb.cfg` and `gdb:sendMonitorCmd`, with `getaddrinfo`/`getnameinfo` imports
for its network transport.

### F117. The Dalvik debugger backend `plugins\dalvik_user.dll`
(Delegated analysis, full write-up in `evidence\dalvik-plugin-findings.md`.)
Descriptor `PLUGIN` @ `0x18005e000`: init `0x1800010b0`, name "Dalvik debugger", comment
"Dalvik debugger plugin.", with register-class strings "General registers" / "IP". The init
wrapper builds a **0x640-byte `dbg_plugmod_t`**, whose callback table `0x18004afe0` starts with
`0x180006230`, which synchronizes the netnode **`"$ dalvik debugger "`** on event `0xC`. Init
only activates for processor id `0x3C` (DEX) or `-1`, hooks its event listeners and publishes
`*dbg_exref`.

Alongside F106 (XNU) and F116 (GDB), this completes the descriptor/init picture for three of
IDA's debugger backends.

### F118. The C++ exception-handling plugin `plugins\eh34.dll`
(Delegated analysis, full write-up in `evidence\eh34-plugin-findings.md`.)
Descriptor `PLUGIN` @ `0x18006b070`: version 900, flags `0x11` (MOD|HIDE), init `0x180051800`,
term/run null, name "eh34", comment "Hex-Rays MSVC x64 C++ exception handling support". The init
chain is init → constructor `FUN_1800533f0` → vtable/callback table `0x18005fa10` → entry
`0x180005e20` (`return 1`) and teardown entry `0x1800542f0`. The init gates on the x86
processor and `inf` fields, **requires `hexx64`**, allocates and constructs a **0xdb0-byte**
object, and registers it with `set_module_data(0x18006b280)`. The constructor installs decompiler
callbacks at `get_hexdsp` indices `0xCB` and `0xCD` from table `0x18006b000` - i.e. it plugs
exception-handling analysis directly into the decompiler dispatcher described in F15/F66.

### F119. Cross-references, address mappings and encodings
- `add_dref` @ `0x1000af2f0` (5,953 bytes): creates a data cross-reference. It dedups against a one-entry cache at `db_info+0xe0`/`+0xe4` (updating an existing entry's type/flag instead of duplicating), opens a database operation `FUN_10004bce0(0x40, from, to, type)`, stores the xref **bidirectionally in netnodes** - forward at tag `0x64` (100) on the source node, backward at tag `0x44` on the target - and refreshes the target's metadata/bad-instruction state. It respects merge-mode checks and the 32-bit address window from netnode tag `0x1a`.
- `add_cref` @ `0x1000b4830` (8,366 bytes): the code-reference counterpart.
- `add_mapping` @ `0x1001857d0`: inserts an address-translation mapping into the tree at **`db_info+0x7e0`** (`[0xfc]`), resolving overlapping ranges by walking the tree, then re-marks the input range with `auto_mark_range(inf[0x13], inf[0x14], 0x28)`.
- `add_encoding` @ `0x1001d51a0`: registers a string encoding (entry stride 0x18) through `FUN_1001d00d0`/`FUN_100090bb0`.

This shows xrefs are stored as mirrored netnode tags (forward `0x64`, backward `0x44`) rather than in a dedicated tree, while address mappings get their own tree at `+0x7e0`.

### F120. Correction: plugin descriptor flags dwords
The verifier round (swarm) found that the descriptor's packed first qword must be split as
`(flags << 32) | version`: `0x13000000384` means version `0x384` (900) and flags `0x130`, not
`0x13`. Several earlier findings truncated trailing zeros of the flags dword. The correct values,
computed from the saved descriptor dumps (`q0 >> 32`):

```
dbg.dll       0x111      dwarf.dll    0x101      golang.dll   0x150
hexarm.dll    0x100      hexmips.dll  0x100      hexppc.dll   0x100
hexx64.dll    0x100      objc.dll     0x100      swift.dll    0x100
idapython3.dll 0x190     pdb.dll      0x111      xnu_user.dll 0x130
xref_graph.dll 0x110     dalvik_user.dll 0x130    eh34.dll     0x110
gdb_user.dll  0x130
```

Thus F27, F30, F38, F49, F54, F57, F84, F85, F104, F106, F116, F117 and F118 understated their
flags dwords (e.g. "0x1" where the value is "0x100"); F26, F45 and F47 were already correct.
The version dword `0x384` (900) in all of them is unaffected. The swarm board entry for gdb was
corrected to `0x130` as the verifier requested.

### F121. The embedding facade `idalib.dll`
(Delegated analysis, full write-up in `evidence\idalib-findings.md`.)
`idalib.dll` (1.28 MB, PE32+ x86-64, base `0x180000000`) is a **pure C ABI** facade with exactly
**7 exports**, all decompiled: `close_database` 0x1800c05a0, `enable_console_messages`
0x1800c05c0, `get_library_version` 0x1800c05d0, `init_library` 0x1800c0680, `make_signatures`
0x1800c06b0, `open_database` 0x1800c06e0, `set_screen_ea` 0x1800c0c50 (one contiguous .text
slice). It imports **762 functions from `ida.dll`** (of 1,897) and wraps the engine for embedding
in other programs: kernel plugin init (`init_plugins(0x80)`), history policy from
`IDA_NO_HISTORY`, single-database enforcement, and an optional `auto_wait`.
So IDA-as-a-library is a thin lifecycle layer (init → open → use → close) over the same engine
documented throughout this report.

### F122. Windows debugger backends `plugins\win32_user.dll` / `windbg_user.dll`
(Delegated analysis, full write-up in `evidence\dbgbackends-findings.md`.)
Both are `PLUGIN`-descriptor debugger backends with version `0x384` (900) and flags `0x130`:
- `win32_user.dll` (191,488 bytes): `PLUGIN` @ `0x18002c000`, init `0x180001310`, a **0x630**-byte
  object, callback table `0x180023ee8` → entry `0x180004d80` → vtable `+0x20` = `0x180003480`,
  event table `0x180023f20`.
- `windbg_user.dll` (207,360 bytes): `PLUGIN` @ `0x18002f000`, init `0x180001330`, a
  **0x1078**-byte object, callback table `0x180025cf8` → entry `0x180004c60` → vtable `+0x20` =
  `0x180004810`, event tables `0x180025d30` and `0x1800257b0`.

With F106 (XNU), F116 (GDB) and F117 (Dalvik), all five main debugger backends are now documented
at descriptor/init level, and they share the same shape: descriptor → init → heap object →
vtable+event tables → `dbg_exref` publication.

### F123. Correction: netnode key layout (supersedes parts of F74)
An independent verifier re-read the F74 decompilations plus the key-search helper
`FUN_101608c50` and established the entry layout as `[u16 len][key bytes...][u16 vlen][value]`
(first key byte at entry+2):
- **Claim 1 CONFIRMED with corrections**: numeric keys are zero-prefixed with the byte-swapped
  node number, but the searched key length is **9**, the node field is **8 bytes**, and the
  stored field is compared at **entry+3**, not entry+4. The leading key byte is an invariant
  that these functions never write.
- **Claim 2 REFUTED**: the `'N'` (0x4e) tag is **not a key prefix**. It is written as the last
  key byte (key[9] for 10-byte keys, key[5] for 6-byte keys), i.e. the key is
  `[prefix][node number][tag]`. The value format `[u16 len][name]` with a trailing-NUL trim is
  confirmed.
- **Claim 3 CONFIRMED**: iteration stops when the first key byte exceeds `'.'` (0x2e)
  (`netnode_next` compares `'.' < *(char *)(lVar4 + 3)`; `netnode_start` checks equality).

So the corrected key namespace is: `[prefix byte][node number][tag byte]`, where the prefix
distinguishes named vs numeric nodes, the tag selects the sub-record type (`'N'` name, `'V'`
value string, `'I'` reverse index, …), and the value follows as a length-prefixed record.

### F124. 64-bit vs 32-bit engine comparison of four core exports
(Delegated analysis, full write-up in `evidence\ida32core-findings.md`.)
`ida32.dll` was imported once (private project) and four top-ranked exports were decompiled and
diffed against their `ida.dll` twins:
- `netnode_check` (ida32 `0x1003563c0`): differs in 10 lines - a 4-byte node number
  (`0xffffffff`) where the 64-bit engine uses 8 bytes, plus a kernel-struct field shift of
  `-0xc0`.
- `get_db_byte` (ida32 `0x100079ce0`): 6 diff lines - 4-byte EA parameter and the same struct
  shrink.
- `validate_idb` (ida32 `0x1002f9660`): 4 diff lines - only a kernel array index shift
  (`0xb5` vs `0xcd`), no width-dependent locals.
- `save_database` (ida32 `0x100201820`): 55 diff lines - the netnode number and the sup-set
  value are 4 vs 8 bytes and the same struct shrink, **plus one real code difference**:
  `ida.dll` wraps three cache-flush calls in an `if (global_flag == 0)` guard that `ida32.dll`
  lacks (verified in the raw bytes, so not a decompiler artifact).

So the two engine builds differ almost exclusively in address width, with the one structural
exception being that guarded flush block in the 32-bit edition's save path.

### F125. The remaining three decompiler modules - `hexarc`, `hexrv`, `hexv850`
(Delegated analysis, full write-up in `evidence\hexmods-findings.md`.)
All three descriptors share the same layout: q0 `0x10000000384` (version 900, flags `0x100`),
init at q1, name "Hex-Rays Decompiler", the inline `HEXRAYS_VERSION9.3.0.260213` tag and the
section-name table. Chains:
- `hexarc`: init `0x1802239a0` → `FUN_180226360` → table `0x1802cdff0` → gate `0x1802262a0` →
  `FUN_1802273f0`
- `hexrv`: init `0x180223f80` → `FUN_180226940` → table `0x1802ceff0` → gate `0x180226880` →
  `FUN_1802279d0`
- `hexv850`: init `0x1802239d0` → `FUN_180226390` → table `0x1802d1010` → gate `0x1802262d0` →
  `FUN_180227420`

A normalized token comparison (1,609 tokens each, addresses and symbols normalized) against
hexx64's gate yields **1.0000 similarity for all three** - same support/license-expiry messages,
30-day grace (`0x278d00`), 7-day re-show (`0x93a80`), processor-ID check and 0x5a8-byte plugmod
object. With F27/F30/F57/F104 this proves **all seven `hex*.dll` decompiler modules are one code
base compiled per architecture**.

### F126. What db_info+0x7a0/+0x7a8 really is: a serial-number allocator
Following the corroboration note `evidence\dbidentity-corroboration.md` and decompiling
`FUN_10008a540` @ `0x10008a540`:
- It checks an `inf` field (`FUN_1001da070(*db_info, 0x23) == '\n'`), then looks up an 8-byte
  altval (tag `0x141`) in the netnode at **`db_info+0x7a0`** (`[0xf4]`) for the given address.
- If absent it increments the 8-byte counter at **`db_info+0x7a8`** (`[0xf5]`), journals when
  required, and stores the new serial both ways: `serial → node` in `+0x7a0` and
  `node+1 → serial` in **`+0x798`** (`[0xf3]`, `"$ nmSerEA"`), both with tag `0x41`.

So `+0x7a8` is the **last assigned serial number** of IDA's name-serialization scheme
(`"$ nmSerN"` / `"$ nmSerEA"`), not a database GUID or checksum - nothing links it to the `.i64`
header GUID, and F83's "identity" wording should be read as "serial counter". The unit and every
increment site are not fully enumerated; the next query would be the other altval readers of
`+0x7a0` in the fully analyzed import.

Conflict noted but unresolved: F71 uses `db_info+0x738` for IDS-module bookkeeping while F83's
initializer binds `"$ imports"` at the same slot; both were decompiled, so the slot may serve one
named node used by both paths.

### F127. Ten more `ida.dll` exports: function and type accessors
(Delegated analysis, full write-up in `evidence\getfam-findings.md`; each export has a section
with behavior, callees, kernel/db offsets and trap paths.)
Function accessors: `get_func_cmt` `0x100223dd0`, `get_func_frame` `0x1000e2560`,
`get_func_ranges` `0x100223e80`, `get_func_bitness` `0x100223d20`,
`get_func_chunknum` `0x100223d60`, `get_func_num` `0x100223e20`, `get_func_qty` `0x100223e40`
- these read the function tree at `db_info+0x588` (F90) and its chunk mirror (F90/F91).
Type accessors: `get_enum_id` `0x1000e9880`, `get_idcv_attr` `0x100346060`,
`get_idcv_class_name` `0x100346580` - the type-system side (F60/F103).
Operational note from the worker: a private `ida.dll` import needs about 8 GB heap; the default
2 GB analyzeHeadless setting aborts.

### F128. Ten more `ida.dll` exports: frame, stack-variable and translation records
(Delegated analysis, full write-up in `evidence\addfam-findings.md`.)
Record creators for the database containers documented earlier:
`add_base_tils` `0x100284bd0`, `add_frame` `0x100256660`, `add_frame_member` `0x100256700`,
`add_spaces` `0x10009fac0`, `add_stkvar` `0x100256740`, `add_undo_record` `0x10010e9f0`
(the journal hook seen in F126), `add_user_stkpnt` `0x100256860`, `add_regarg` `0x100309020`,
`add_refinfo_dref` `0x1000b4850` (the refinfo layer of F113) and `add_segment_translation`
`0x10020eba0` (segment translation records, cf. F119). Each entry in the evidence file documents
behavior, callees, `db_info` offsets and trap paths.

### F129. Six more plugins: signature/idt/COM/TDS/SAM/UI-switch helpers
(Delegated analysis, full write-up in `evidence\smallplugins-b-findings.md`; all are SDK
version 900.)
- `makesig.dll`: registers a signature/pattern generator action. Flags **0x110**.
- `makeidt.dll`: writes `.IDT` files; in auto mode it hooks event 3 and exits. Flags **0x140**.
- `comhelper.dll`: scans and renames COM GUIDs, persisting state in the netnode `$ comhelper`.
  Flags **0x100**.
- `tds.dll`: loads TDS debug information into PE databases. Flags **0x119**.
- `samaout.dll`: dumps SAM8 disassembly to SAMA `.ASM` output. Flags **0x100**.
- `uiswitch.dll`: drives the manual switch-idiom dialog. Flags **0x110**.

*Correction*: the worker's file wrote the flags dwords as `0x11`, `0x14`, `0x10` for values whose
packed qwords are `0x11000000384`, `0x14000000384`, `0x10000000384` - the trailing zero of the
flags dword was dropped again (same defect class as F120). The values above are the correct
`qword >> 32` splits.

### F130. Six more plugins: strings, unpack, nextfix, callee, bdescr, uunp
(Delegated analysis, full write-up in `evidence\smallplugins-a-findings.md`; all SDK version
900.)
- `strings.dll`: sample run entry `0x180001270`. Flags **0x100**.
- `uunp.dll`: PE unpacker run entry `0x180003060`. Flags **0x100**.
- `nextfix.dll`: jumps to the next fixup, entry `0x1800010d0`. Flags **0x100**.
- `callee.dll`: changes the callee, entry `0x180001190`. Flags **0x100**.
- `unpack.dll`: no vtable; init `0x180001070` → detector `0x1800013f0` → worker `0x1800010f0`.
  Flags **0x0** (the descriptor qword is just `0x384`).
- `bdescr.dll`: Borland RTTI dialog, entry `0x180001c80`. Flags **0x107** (MULTI|SEG|DRAW|MOD).

*Correction*: four entries in the worker's file recorded flags `0x1` for qword `0x10000000384`;
the correct flags dword is `0x100` (fourth occurrence of this truncation, cf. F120/F129).

### F131. Thirteen more plugins: debugger stubs, EH/RTTI, Rust/Swift tooling, MBA deobfuscator
(Delegated analysis, full write-up in `evidence\bigplugins-findings.md`; all SDK version 900,
13/13 reached.)
Flags observed: `0x101`, `0x108`, `0x110` (×3), `0x130` (×5), `0x140`, `0x151` (×2). The group
includes five debugger plugmods (`ios_user`, `mac_stub`, `arm_mac_stub`, `pin_user`,
`replay_user`), the Hex-Rays MBA deobfuscator, SVD import, RTTI and EH parsers (`rtti`,
`eh_parse`), the Rust demangler, the pattern finder (`patfind`), the dyld-cache utility (`dscu`),
`goomba` and `picture_search`.

**Incident recorded**: the worker's early process-cleanup command matched on 'analyzeHeadless'
and force-killed Java/cmd processes beyond its own, which may have terminated another worker's
Ghidra run; it then switched to tracking only PIDs it created. Concurrent workers that fail
unexpectedly around this time should be re-run.

### F132. Four more 64- vs 32-bit engine comparisons
(Delegated analysis, full write-up in `evidence\ida32next-findings.md`.)

```
export        ida32 addr    equal  diff lines  non-width difference
add_func_ex   0x1002182b0   no     384         inlined struct init + symbol naming only (no behavior change)
add_segm_ex   0x100204990   no     4           none
get_entry     0x100242530   no     25          none (64-bit-EA mask absent - a 32-bit consequence, verified in asm)
switch_dbctx  0x10009c460   no     12          none
```

Every residual difference is an EA/pointer width or struct-offset shift; no control-flow
difference was found in any of the four. Together with F42/F124/F132, ten `ida32.dll` functions
are now directly compared with their `ida.dll` twins.

### F133. The .i64 writer wrapper and upgrade executor
(Delegated analysis, full write-up in `evidence\dbtasks-findings.md`.)
REA was attempted three times on `ida.dll` and failed with no Evidence IDs:
`resource_constraint` (Ghidra `java.lang.OutOfMemoryError: Java heap space`, AddressTableAnalyzer),
then `configuration_invalid` (`REA_GHIDRA_DISABLED_ANALYZERS` must use the registered analyzer
name "Create Address Tables"), then `execution_failure` (exit `0xFFFFFFFF`). Fallback: a read-only
copy of the analyzed project and Ghidra headless decompilation.
- `FUN_100312880` @ `0x100312880`: writer wrapper - it collects the six component file handles
  (F43), opens the target, delegates to the payload writer `FUN_100312520`, manages the error
  qstring and unlinks the partial file on failure. **No compression, checksum or header-version
  logic of its own.**
- `FUN_100303b30` @ `0x100303b30`: the upgrade executor called by `validate_idb` - dispatches on
  the mismatch flags at `+0x90` set during validation and runs per-section converters (including
  a `switch_dbctx` and a two-pass `FUN_100305d80` for the names list). **No checksum or
  compression arithmetic.**

So neither function contains the header-integer semantics or any whole-file compression: the
`.i64` header fields at `+0x1e`/`+0x20` (F33) stay inferred, and no compression was found
anywhere in the save path examined so far.

### F134. Correction: .i64 header fields across five samples
A verifier hexdumped the first 0x100 bytes of all five `.i64` files in
`re-comparison\scratch\ida\` (`evidence\header-multisample.md`):
- **CONFIRMED 5/5**: magic `IDA2` at 0; marker `0xAABBCCDD` at +0x1a (little-endian);
  `0x038e` at +0x1e.
- **REFUTED**: F33's `+0x20 = 0x00c0`. The u16 at +0x20 is `0x0000` in every sample; the varying
  value is at **+0x22** - `0x00c0` for the three tiny databases, `0x0140` for
  `stack_argument-x86_64.i64`, `0x03e0` for `windows-exceptions-cpp-x64.exe.i64`.
- **CONFIRMED with a nuance**: a 16-byte value at +0x60 exists in all samples, but it is
  **per-database identity** (all five differ; only the first 13 bytes vary, +0x6d..+0x6f are
  zero).

Constant across samples: the magic, the prologue bytes 0x04-0x19, the marker, `0x038e`, the zero
u16 at +0x20 and the zero fill +0x70..+0xdf. Per-database: +0x22, +0x2a, the counters at
+0x40..+0x5f, the 16-byte identity at +0x60 and the byte at +0xed.

### F135. Ten more `ida.dll` exports: iteration and type-name accessors
(Delegated analysis, full write-up in `evidence\ida4-findings.md`.)
Iterators over the database containers: `get_next_func` `0x100223fb0`, `get_prev_func`
`0x100224070`, `get_next_func_addr` `0x100224010`, `get_next_seg` `0x1000843c0`,
`get_prev_seg` `0x1000843e0`, `get_next_cref_from` `0x1000b4e90`, `get_next_cref_to`
`0x1000b4f40` (the xref layer of F119), plus type-name accessors `get_named_type`
`0x100285240`, `get_numbered_type` `0x1002855a0` (F60's TIL layer) and `get_original_qword`
`0x1001e74a0`. The worker documented `db_info` offsets `0x668/8/0x538/0x558/0x588/0x730` and
trap paths (`interr 0x44f/0x28/0x834` + `swi(3)`).

### F136. `clp64.dll` is COIN-OR CLP, a linear-programming solver
(Delegated analysis, full write-up in `evidence\clp-findings.md`.)
`clp64.dll` is **COIN-OR CLP (Coin Linear Programming) 1.17.10**, the open-source simplex/barrier
LP solver - not a constraint-logic engine. Evidence: the version string `1.17.10` in `.rdata`, the
debug PDB path `…\1.17.10\build\x64_win_vc_opt\clp64.pdb`, source paths such as
`src\Clp/ClpSimplexDual.cpp` and `src\CoinUtils/CoinLpIO.cpp`, and **179 C-ABI exports**
(142 `Clp_*`, 36 `ClpSolve_*`, one unprefixed `maximumIterations`). Five core exports were
decompiled: each `Clp_*` export is a thin `extern "C"` wrapper over `ClpSimplex`/`ClpModel`
methods (a 0x708-byte model object behind a 0x10-byte handle); `maximumIterations` is a plain
getter for the member at model+0x128. Imports are only MSVCP140/KERNEL32/VCRUNTIME140/UCRT API
sets - **no Z3 linkage** (apparent "z3"/"IDA" hits in the code were x86 byte patterns).

*Correction*: the architecture section previously called `clp64.dll` the decompiler's constraint
engine; that was an inference from the name and is refuted here. IDA bundles this LP solver as a
third-party library component.

### F137. Ten more `ida.dll` exports: filesystem and dirtree helpers
(Delegated analysis, full write-up in `evidence\ida3-findings.md`.)
Decompiled from one private `-noanalysis` import: `chdir`, `getcwd`, `findfirst`, `findnext`,
`mkdir`, `link`, `bulk_move`, `change_rank`, `get_abspath_by_relpath`, `get_dir_size` plus eight
helper callees. The findings file also reconstructs the shared `dirtree_t` object model from the
code and records dirtree/`db_info` offsets and `interr` trap paths. These exports are the
filesystem-facing half of the dirtree layer documented in F61/F112.

### F138. The last five plugin DLLs
(Delegated analysis, full write-up in `evidence\pluginsrest-findings.md`.)
- `armlinux_stub.dll`, `bochs_user.dll`, `linux_stub.dll`, `win32_stub.dll`: packed descriptor
  `0x13000000384` (version `0x384`, flags `0x130`) - debugger plugins that publish `dbg_exref`,
  like the backends in F116/F122.
- `idaclang.dll`: packed `0x11000000384` (flags `0x110`) - the Clang-based source-language
  parser, reading 12 configuration options.

With this, every IDA-authored DLL in `plugins\` has at least descriptor/init coverage; the
remaining uncovered modules in the install are third-party libraries (Qt, libclang, libz3, CLP
now identified in F136) and the small demangle helpers handled in F139+.

### F139. Remaining support libraries
(Delegated analysis, full write-up in `evidence\libsrest-findings.md`.)
- `idalib32.dll`: 7 exports, the same embedding-facade contract as `idalib.dll` (F121) but over
  `ida32.dll` (761 imports); decompiled `init_library` `0x1800bf730`, `open_database`
  `0x1800bf790`, `close_database` `0x1800bf650`, `get_library_version` `0x1800bf680`.
- `libdwarf.dll`: **345** `dwarf_*` exports - a self-contained DWARF consumer API (used by the
  DWARF loader of F45); decompiled `dwarf_init_b` `0x18001ec70`, `dwarf_attr` `0x180043a00`,
  `dwarf_formstring` `0x1800153e0`.
- `libSwiftDemangle.dll`: 5 exports, e.g. `fnd_get_demangled_name` (alias of
  `swift_demangle_getDemangledName` @ `0x180001000`), `simplified` `0x1800012e0`, `module`
  `0x180001410`, `hasSwiftCallingConvention` `0x180001540`; 3 decompiled.
- `librustdemangle.dll`: 1 export, `rust_demangle_callback` `0x180005340` (PE internal name
  `libiberty.dll`) - legacy and v0 Rust demangling through a callback; decompiled.

These are the third-party/support pieces behind the processor- and language-specific plugins
(F54/F85/F131): each plugin is a thin IDA integration over a standalone demangler or parser
library.

### F140. Four more 64- vs 32-bit comparisons
(Delegated analysis, full write-up in `evidence\ida32next2-findings.md`.)
- `getinf` (`0x1001d9210`): 10 diff lines, all width/MAXVALUE/struct offsets - corroborates F42.
- `bin_search` (`0x1001e3870`): 619 diff lines, but the 27 calls are in identical order
  (555 vs 554 instructions) - all width/layout.
- `plan_and_wait` (`0x1000ed350`, a thunk to `0x1000eade0`): 99 diff lines; width/layout plus
  the 64-bit-only EA-limit clamp (`0x100000000`/`MAXEA` by segment bitness), which cannot exist
  with a 32-bit `ea_t`.
- `init_database` (`0x1000557c0`): 195 diff lines and a **real non-width difference** -
  `ida.dll` (216 insn/31 calls) has an `is_cvt64`-guarded 32→64-bit conversion/reopen block
  (`term_database`, `set_database_flag`, `callui(0xb4)`, a second open) that `ida32.dll`
  (124 insn/16 calls) lacks. Bitness-driven, but an entire conditional code path, not a width
  change.

The worker also cross-checked its fresh `ida.dll` decompilations against existing evidence files
(byte-identical) and noted that the decompiler's header number is not an instruction count and
must not be used to compare function sizes.

### F141. Ten `ida.dll` crypto/encoding utilities
Decompiled from the saved project (files `dll_aes_*`, `dll_bf_*`, `dll_base64_*`,
`dll_MD5Transform_*`, `dll_asctoreal_*`, `dll_atoea_*`):
- `aes_setkey_dec` `0x10193c900` / `aes_decrypt_cbc` `0x10193c820`: AES key schedule (decrypt
  direction) and CBC-mode decryption.
- `bf_set_key` `0x10193d300` / `bf_decrypt_ecb` `0x10193d250` / `bf_decrypt_cbc` `0x10193d0b0`:
  Blowfish key schedule (18 rounds, P-array and S-boxes from the constant block at
  `0x101e27950`, key bytes mixed cyclically) and ECB/CBC decryption.
- `base64_encode` `0x101629340` / `base64_decode` `0x101629220`: standard base64 with the
  alphabet at `0x101d66d60`, padding and qvector output.
- `MD5Transform` `0x1003ced50`: the MD5 compression function (companion of F99).
- `atoea` `0x101938470`: parses an address from text - skips whitespace, honors a sign, detects
  `0x`, `0b` and leading-zero (`0`) prefixes as hex/binary/octal, converts with the
  `strtoull`-style helper, and returns whether the whole string was consumed.
- `asctoreal` `0x1003c7cc0` (15,260 bytes): the ASCII-to-real (floating point) parser.

These are the self-contained crypto/parsing helpers IDA uses for license vault traffic, file
encodings and numeric input - conventional implementations, no proprietary algorithm observed.

### F142. Ten `ida.dll` append helpers
Decompiled from the saved project (`dll_append_*.c`):
- `append_snprintf` `0x1003b03e0`: bounded append of a formatted string into a C buffer (finds the terminator, checks remaining space, calls `qvsnprintf`).
- `append_cmt` `0x1001e6d40`: reads the comment at an address (`FUN_10006db90`), avoids duplicating the same trailing text, inserts a newline and appends, then writes it back.
- `append_func_tail` `0x100223200` (9,056 bytes): appends a tail chunk to a function, maintaining the chunk mirror at `db_info+0x5a8` (F90/F91).
- Type formatting: `append_argloc` `0x100260ef0`, `append_abi_opts` `0x100270780`, `append_struct_fields` `0x100096ff0`, `append_tinfo_covered` `0x1000e15d0`.
- Text/flow helpers: `append_disp` `0x1000e3ae0`, `append_notification_point` `0x1000e4db0`, `append_to_flowchart` `0x10024b500`.

These are the string-building and container-append primitives used throughout the accessors
documented above.

### F143. Ten `ida.dll` type-application helpers
Decompiled from the saved project (`dll_apply_*.c`):
- `apply_cdecl` `0x1002707b0`: parses a C declaration with the parser core of F103 (`FUN_10026ccd0`) into a `tinfo_t` and applies it (`FUN_100263ed0`, flags `| 1`).
- `apply_tinfo` `0x1002708c0`, `apply_callee_tinfo` `0x100270790`, `apply_tinfo_to_stkarg` `0x1002708e0`: apply a computed type to an address, a callee or a stack argument.
- `apply_named_type` `0x100270880`: resolves a named type against the metadata byte (F44), the TIL store (F60) and special-segment rules, converting between pointer/array forms depending on database bitness before applying.
- `apply_once_tinfo_and_name` `0x1002708a0`: apply type and name once.
- `apply_fixup` `0x10009dae0` (the refinfo/fixup layer of F113), `apply_idasgn_to` `0x1002299a0` and `apply_startup_sig` `0x1002299c0` (FLIRT signature application), `apply_metadata` `0x10037fa80`.

These are the write-side counterparts of the type accessors in F103: parse/resolve a type, then commit it to the database at an address.

### F144. Ten more `ida.dll` exports: analysis-queue helpers
Decompiled from the saved project (`dll_auto_*.c`, `dll_backup_metadata*`, `dll_base2file*`):
- `auto_get` `0x1000f1740`: polls the analysis queue across **14 phase types** (name table at `0x1019972e0`); if nothing is pending for range `(0,-1)` it sets the phase bitmask at queue `+0x74` to `0x3fff` and state 2.
- `auto_is_ok` `0x1000f1760`: inspects the same 0xe-bit phase mask at `+0x74` and, for unfinished phases, searches the pending map at `+0x90`; returns the first pending index or 1 when all phases are done.
- `auto_wait_range` `0x1000f1a70`: waits for a range by driving `FUN_1000eeda0(range,3)` in a loop under a busy flag at queue `+0x5c`, with a wait box (`callui(0x19)`) and cancellation (`callui(0x1b)` → returns -1).
- `auto_make_step` `0x1000f17e0`, `auto_unmark` `0x1000f1a20`, `auto_recreate_insn` `0x1000f1820`, `auto_apply_type` `0x1000f16f0`, `auto_apply_tail` `0x1000f16d0`: queue marking and re-analysis requests (companions of F98/F144's control group).
- `backup_metadata` `0x10037fc40`, `base2file` `0x10025d5d0`: metadata backup and base-address-to-file-offset conversion.

So auto-analysis is a work queue with a 14-phase bitmask, a pending map and a driver loop shared by all the `auto_*` entry points.

### F145. Ten more `ida.dll` exports: parser, TIL loading and utility helpers
Decompiled from the saved project:
- `basic_parser_parse` `0x10035de70`: the table-driven parser state machine - it walks 6-byte triples `[short value][short next][bytes]`, dispatches action callbacks from a table indexed by the byte at `+5`, treats return code `0x5e3` specially, and advances by `[+4]` or falls through to the next record.
- `add_til` `0x1002705e0`: loads a type library by name through `add_base_tils` and `FUN_1002651a0`, printing load messages and invoking the UI callback at `0x101fddab8`.
- `alloc_type_ordinals` `0x100284c10`: allocates the type-ordinal table.
- `addr_from_tag` `0x10009fcb0`: converts a tag record (bytes at `+2..+0x11`) into an address with `qsscanf`.
- `bind_event_handler` `0x1003ca7a0`: event-handler binding.
- `bitcount` `0x1003b7850`: popcount helper.
- `back_char` `0x100425dc0`: character-class helper.
- `add_auto_stkpnt` `0x1002565f0`: adds an automatic stack pointer change.
- Two names that are *not* ordinary functions: `batch` (`0x101fe60d8`) is a **data symbol** (the batch-mode flag, decompilation fails by design) and `begin_type_updating` resolves to the `_guard_check_icall` thunk.

### F146. Ten more `ida.dll` exports: alignment and address conversion
Decompiled from the saved project:
- `align_down_to_stack` `0x1000a50d0`: aligns an address down toward the stack direction - it finds the owning segment in the tree at `+0x538`, takes its bitness byte (`+0x2b`) or the global default, computes the mask `(2 << bitness) - 1`, then walks backward while the F44 metadata accessor reports no item bits (`0x600`) at the address.
- `align_up_to_stack` `0x1000a51a0`: the upward variant.
- `b2a_width` `0x1003bd0f0`: width of a formatted address for a bit count and radix (radix defaulted from `get_default_radix`, normalized to 2/8/10/16; width table at `0x1019c83a8`).
- `b2a32` `0x1000aa260` / `b2a64` `0x1000aa340`: binary-address to ASCII for 32- and 64-bit values.
- `atob32` `0x101937910` / `atob64` `0x101937ec0`: the inverse parsers (ASCII to binary address).
- `atos` `0x1000e3bb0`: address to string.
- `allocate_selector` `0x10020ecb0`: allocates a segment selector.
- `attach_custom_data_format` `0x1000a95a0`: registers a custom data-format descriptor.

These are the numeric/address formatting primitives behind the listing text and the segment/selector bookkeeping (F95/F107).

### F147. Ten more `ida.dll` exports: bookmarks container and bit helpers
Decompiled from the saved project:
- `bookmarks_t_get` `0x1001036b0`: validates the bookmarks object (its dirtree at `+0x28`), builds a view context (`FUN_1000fa460` over `db_core`) and looks up the entry by inode (`FUN_1000fdb00`) with a cached-index flag check.
- `bookmarks_t_get_dirtree_id` `0x100103930`: compares the owning dirtree's id (vtable `+0x70`) with two known dirtree ids and returns 4 or 6/7 - classifying which dirtree (and thus which database) the bookmarks belong to.
- `bookmarks_t_find_index` `0x100103460` (binary search), `bookmarks_t_get_by_inode` `0x100103760`, `bookmarks_t_get_desc` `0x100103890`, `bookmarks_t_erase` `0x100103420`, `bookmarks_t_mark` `0x1001039e0`: the rest of the container API.
- `bitcountr_zero` `0x1003b78b0`: count-trailing-zeros via a de Bruijn-style lookup table at `0x1019c7fd0` (returns 0x40 for 0).
- `bitrange_t_extract_using_bitrange` `0x1003cc580` / `bitrange_t_inject_using_bitrange` `0x1003cc6b0`: bit-field extract/inject helpers used by data-type handling (F60/F103).

Bookmarks are per-database records stored inside a dirtree, addressed by inode, and identified by the dirtree's own id.

### F148. Ten more `ida.dll` exports: number formatting and name builders
Decompiled from the saved project:
- `btoa128` `0x1000aa4c0`, `btoa32` `0x1000aa630`, `btoa64` `0x1000aa780`, `btoa_width` `0x1000aa7a0`:
  binary-value to ASCII formatting for 128/32/64-bit values; `btoa128` consults the address-space handle at `ctx+0x410` (F88) to decide segment-relative output.
- `build_stkvar_name` `0x1002568e0`: builds a stack-variable name from the frame metadata and a database operation (`FUN_10004bce0(0x3c, …)`), using the stack alignment (`1 << (bits + 4)`).
- `build_anon_type_name` `0x10028e990`: generates names for anonymous types.
- `build_plugin_options` `0x1003c0010` / `build_license_source_plugin_options` `0x100421650`: serialize plugin option sets (the counterpart of `parse_plugin_options`, F5-adjacent).
- `bookmarks_t_set_desc` `0x100103a20`, `bookmarks_t_size` `0x100103b80`: bookmarks container API (F147).

Together with F146 these are the formatting/name-construction layer used by the listing, the stack frame view and the plugin configuration.

### F149. Ten more `ida.dll` exports: calculators and builders
Decompiled from the saved project (`dll_calc_*.c`, `dll_build_*.c`):
- `calc_dataseg` `0x1000bd600`: determines the data segment for an address - uses the F44 metadata accessor on the item at `+0x10` and the `inf` fields at `+0x50`/`+0x54`.
- `calc_bg_color` `0x1000a52a0`: computes a background color for a listing line.
- `calc_arglocs` `0x10028e9b0`: computes the argument locations of a function type.
- `calc_default_sizeof_ldbl` `0x100270920`: determines the default `long double` size for the current compiler settings.
- `calc_fixup_size` `0x10009db10`: size of a fixup (the F113 layer).
- `calc_def_align` `0x10007b630`, `calc_frame_offset` `0x100256900`, `calc_c_cpp_name` `0x1001f3050`.
- `build_stkvar_xrefs` `0x1000b4a80`: collects xrefs to a stack variable.
- `build_strlist` `0x1002e7690`: builds a string list.

These are the small computational helpers behind the type/frame/listing layers documented above; their individual field-level semantics were not all traced.

### F150. Ten more `ida.dll` exports: metadata and geometry calculators
Decompiled from the saved project (`dll_calc_*.c`):
- `calc_func_metadata` `0x10037fc60` (18,060 bytes): the large function-metadata calculator (counterpart of `apply_metadata`, F143); its internals were not traced beyond the outer structure.
- `calc_func_size` `0x100223220`: computes a function's size from its ranges (F90).
- `calc_idasgn_state` `0x100229a80`: FLIRT signature state.
- `calc_max_align` `0x10007b650`, `calc_min_align` `0x10007b7d0`, `calc_max_item_end` `0x10007b6c0`: item geometry and alignment limits.
- `calc_number_of_children` `0x1001f3080`: children of a type/aggregate.
- `calc_offset_base` `0x1000c3b70` and `calc_probable_base_by_value` `0x1000c3c60`: address-base heuristics for the loader.
- `calc_prefix_color` `0x1000a53e0`: listing prefix coloring (paired with F149's background color).

### F151. Ten more `ida.dll` exports: thunks, switches, varargs and IDC dispatch
Decompiled from the saved project (`dll_calc_*.c`, `dll_call_*.c`, `dll_can_be_off32_*`):
- `calc_thunk_func_target` `0x1002232d0`: resolves a thunk's real target - reads the thunk body, runs db operation `0x37`, validates against the function tree at `+0x588` and its tail chunks (`FUN_10013a9d0`/`FUN_10013aea0`), cross-checks with the flow resolver (`FUN_1000b29f0`/`FUN_1000b2ce0`) and traps with `interr(0x575)` on unexpected states.
- `calc_switch_cases` `0x1001480c0`: enumerates the cases of a switch table.
- `calc_varglocs` `0x10028ecc0` / `calc_retloc` `0x10028ea40`: vararg and return-value locations of a function type.
- `calc_stkvar_struc_offset` `0x100256930`: offset of a structure field inside a stack variable.
- `calc_tinfo_gaps` `0x1000e15f0`: padding gaps of an aggregate type.
- `calc_reference_data` `0x1000c3c80` / `can_be_off32` `0x1000c3cc0`: reference/fixup heuristics for 32-bit offsets.
- `call_idc_func` `0x100345920`: builds a 0xa0-byte argument context and invokes the IDC function dispatcher (`FUN_100345400`), then frees it.
- `call_system` `0x1003bde50`: the system() wrapper used e.g. by script execution.

### F152. Ten more `ida.dll` exports: config options and database mutations
Decompiled from the saved project:
- `cfgopt_t__apply` `0x1003186a0` / `apply2` `0x1003186c0` / `apply3` `0x1003186e0`: apply configuration options. `apply3` dispatches on the option type flags (low nibble = type, `0x40000` flag, high-bit string types), the machinery behind the config directives of F32.
- `cfg_get_cc_parm` `0x1002a1a90`: reads a calling-convention parameter from the config.
- `change_storage_type` `0x10007b840`: changes how an item is stored - consults the F44 metadata accessor (item bits `0x600`) and the database address size (`+0x18 == 8`).
- `change_segment_status` `0x10007b820`: segment flag mutation (F95/F107).
- `change_codepage` `0x1003b29d0`: switches the database code page.
- `capture_process_output` `0x1003b9360`: collects a child process's stdout/stderr (companion of F63's `launch_process`).
- `cancel_undo_point` `0x10010ea10`: drops the current undo journal point (F128's journal hook).
- `can_define_item` `0x10007b7e0`: whether an item can be defined at an address.

### F153. Ten more `ida.dll` exports: jump-table checks and type choosers
Decompiled from the saved project:
- `check_flat_jump_table` `0x100148120` (15,118 bytes) and `check_spoiled_jpt` `0x100148180`: jump-table validation. The latter looks up a per-processor descriptor (`idp+0x68..0x70`, 0x10-stride records) and, for each descriptor flag bit (4, 8, 0x10, 0x20), walks the 0x28-stride table entries, calling a callback per entry and marking the ones it rejects.
- `check_for_table_jump` `0x100148140`: detects table-jump shapes.
- `check_process_exit` `0x1003b96f0`: child-process exit check (companion of F63/F152).
- `choose_ioport_device` / `choose_ioport_device2` `0x10193e640` / `0x10193e680`: I/O port device selection.
- `choose_local_tinfo` `0x1002709d0`, `choose_local_tinfo_and_delta` `0x100270a10`, `choose_named_type` `0x100270a50`: type-selection helpers over the TIL store (F60).
- `chunk_size` `0x10007b860`: size of the chunk containing an address.

### F154. The command-line option parser - `cliopts_t_*`
Decompiled from the saved project:
- `cliopts_t_apply` `0x1003c03b0`: parses `argv` against an option table of **0x28-byte entries**
  (`{short char at +0, long name at +8, handler at +0x18, arg kind at +0x20}`). `--name` is
  matched with `strcmp` against the long name, `-c` by its character; the entry's handler is
  invoked with the remaining argument count (kind `-1` = consumes the rest, `0` = no argument),
  and unknown options either stop parsing or trigger the usage/trap path depending on the
  "ignore unknown" byte at `+0x50`. It returns the number of consumed arguments.
- `cliopts_t_add` `0x1003c0300`: appends an option entry to the table.
- `cliopts_t_find_long` `0x1003c0540` / `cliopts_t_find_short` `0x1003c05c0`: lookups by
  long/short form.

So IDA's own command line (the `-O`, `-c`, `-d` switches seen in F34/F55) is parsed by this
table-driven parser, with per-option callbacks.

Also decompiled in this batch: `chunk_start` `0x10007b900`, `cleanup_appcall` `0x100242ce0`,
`cleanup_argloc` `0x100260f00`, `cleanup_name` `0x1000970f0`, `clear_strlist` `0x1002e76d0`,
`clear_tinfo_t` `0x1000e1610` - the destructor/reset helpers of the type and name layers.

### F155. Ten more `ida.dll` exports: metadata clearing, highlighting and jpt helpers
Decompiled from the saved project:
- `clr_abits` `0x10007b9a0`, `clr_lzero` `0x10007b9c0`, `clr_op_type` `0x10007ba60`: clear per-address instruction metadata (the F44 byte's flag bits, zero-flag and operand-type fields).
- `clr_node_info` `0x10024b520`: clears node info in the flowchart.
- `code_highlight_block` `0x10035ef90` (14,947 bytes): the syntax highlighter for a block of code (token classification and coloring used by the listing).
- `combine_regs_jpt` `0x1001481a0`: combines register values across jump-table entries (F153 family).
- `close_ids_file` `0x101938a60` / `close_linput` `0x1003bef60`: resource cleanup for the IDS file and the layered input source.
- `closing_comment` `0x1000a4dc0`: closing-comment handling in the listing writer.
- `cliopts_t_usage` `0x1003c05f0`: prints the usage text from the option table (F154).

### F156. Ten more `ida.dll` exports: IDC compiler, type comparison, TIL compaction
Decompiled from the saved project:
- `compile_idc_text` `0x100353010` (and `compile_idc_file` `0x100352f10`, `compile_idc_snippet` `0x10034b910`): the IDC script compiler entries. Under the extlang mutex (`0x101fe5a88`, the mutex from F72), they fetch the active compiler object, initialize the lexer on the source (`lex_init_string`) and run the compiler (`FUN_100350ca0`).
- `compare_tinfo` `0x1000e1680`: compares two types through the type engine at `db_core+0x700` (`FUN_1000cc040`) with a std::set scratch object.
- `compare_arglocs` `0x10028ed80` (3,803 bytes), `compare_bpt_locs` `0x100179d30`: comparisons of argument locations and breakpoint locations.
- `compact_numbered_types` `0x100284c80`, `compact_til` `0x100284cb0`: TIL ordinal compaction (F60).
- `construct_macro` `0x1000bd6e0`: builds a macro for an assembly instruction.
- `convert_encoding` `0x1003b2bd0` (13,640 bytes): converts string bytes between encodings (the encoding registry of F119).

So IDC scripts are lexed and compiled inside the engine, alongside the binary's own IDC function table (`add_idc_func`, F148-adjacent).

### F157. Ten more `ida.dll` exports: data creation, copies and merge handlers
Decompiled from the saved project:
- `create_align` `0x10007bc10`: creates an alignment directive - validates the alignment is a power of two, checks it against the segment bounds, creates the item with type `0xb0000000`, and stores `align+1` in netnode tag `0x11` (tag `0x41`).
- `create_16bit_data` `0x10007ba80`, `create_32bit_data` `0x10007bb40`: width-specific data creation (companions of F114).
- `copy_sreg_ranges` `0x10010c960`: copies segment-register ranges between addresses via the container at `db_core+0x6c8`, bounded by the processor's min/max ea (`idp+0x44`/`+0x48`).
- `copy_argloc` `0x100260f20`, `copy_idcv` `0x1003459b0`, `copy_named_type` `0x100284d20`: value/type copies (F103/F60 layers).
- `correct_address` `0x10020ed00`: address normalization.
- `cpu2ieee` `0x1001f30a0`: converts the processor's floating-point representation to IEEE.
- `create_byfunc_merge_handler` `0x1002232f0`: merge handler for per-function records (F52/F110/F73 family).

### F158. Ten more `ida.dll` exports: object factories
Decompiled from the saved project:
- `create_dirtree` `0x10033b850`: constructs a 0xa8-byte dirtree object - it stores the db context and node, initializes it (`FUN_100339c50`), and opens the netnode named by the node's name string (`FUN_1003637b0`), so dirtrees are bound to named netnodes.
- `create_bytearray_linput` `0x1003befc0` / `create_generic_linput` `0x1003bf0d0`: layered input sources over byte arrays and generic readers (the `linput` abstraction of F96).
- `create_encoding_helper` `0x100213e40`, `create_lexer` `0x10035c110`, `create_idcv_ref` `0x100345ad0`, `create_frame_tlc` `0x1001265e0`, `create_hit_counter` `0x1003c17b0`, `create_func_table` `0x1001481d0`, `create_filename_cmt` `0x10025d8b0`: factories for the encoding registry, the IDC lexer, IDC value references, frame type-link-checking, a hit counter, jump-function tables and file-name comments.

### F159. Ten more `ida.dll` exports: merge diff sources and flowchart factories
Decompiled from the saved project:
- Merge/diff family (companions of F52/F73/F110): `create_moddata_diff_source` `0x1001e2070`, `create_moddata_merge_handler` `0x1001e2180`, `create_nodeval_diff_source` `0x100131110`, `create_nodeval_merge_handler2` `0x100131320`, `create_nodeval_merge_handlers2` `0x1001315b0`, `create_nodeval_vd_merge_handler` `0x1001316f0` - diff sources produce the value streams the handlers merge.
- `create_multirange_qflow_chart` `0x10024b660`: flowchart over a multirange (address-set) body; the plain `create_qflow_chart` is its single-range sibling.
- `create_memory_linput` `0x10025d8d0`: linput over an in-memory buffer (F96 family).
- `create_numbered_type_name` `0x10028eda0`: builds the display name of a numbered type (F60).
- `create_outctx` `0x1000bd720`: creates an output context for the listing text generators.

### F160. Ten more `ida.dll` exports: compressed input sources and switch tables
Decompiled from the saved project:
- `create_zstd_linput` `0x1003d2060`: builds a **Zstandard** decompression stream (state object with vtable `0x1019c8fe0`, zstd stream created by `FUN_1004343d0`) and wraps it as a linput (type 4). `create_zip_linput` `0x1003cb1d0` does the same for ZIP. So the input layer *can* decompress zstd/zip streams - this shows the capability, not which database members use it.
- `create_switch_table` `0x1001481f0` (8,301 bytes) / `create_switch_xrefs` `0x100148210`: build switch tables and their cross-references (F151/F153 family).
- `create_undo_point` `0x10010eb90`: opens a journal undo point (F128/F152 family).
- Merge family: `create_std_modmerge_handlers2` `0x1001319c0`.
- Type/location helpers: `create_tinfo` `0x1000e17b0`, `create_tlc_for_til` `0x1001266c0`, `create_single_var_tlc` `0x100126650`.
- `create_xrefs_from` `0x1000b4ab0`: enumerates outgoing xrefs (F119).

### F161. Ten more `ida.dll` exports: declaration compiler and debugger regions
Decompiled from the saved project:
- `declaration_compiler_t__parse_decl` `0x1002fbcf0`: translates the public `parse_decl` flag word into the internal parser flags (base `0x420` plus shifted bits for each option) and parses through `FUN_1002cb980`, post-processing the result with `FUN_1002d5180`. Companions: `parse_decl2` `0x1002fbd00`, `compile` `0x1002fbc30` (14,574 bytes), `compile2` `0x1002fbc40` (15,795 bytes), `ctor`/`dtor`.
- `dbg_appcall` `0x100242d80` (47,612 bytes decompiled - the largest single function in this report): the debugger's application-call machinery; only its size and role are recorded here, its internals were not traced.
- `dbg_save_manual_regions` `0x1000c09d0` / `dbg_restore_manual_regions` `0x1000c09b0`: persist and restore manually defined debug memory regions (the debug-memory state of F111).
- `cvt64_node_supval_for_event` `0x1015fa010`: converts netnode super-values for event delivery (netnode layer, F28/F74).

### F162. Ten more `ida.dll` exports: decoding and declaration helpers
Decompiled from the saved project:
- `decode_insn` `0x1000bd780`: decodes one instruction at an address into an `insn_t` (dispatching to the processor module), with `decode_preceding_insn` `0x1000bd7c0` and `decode_prev_insn` `0x1000bd8b0` for backwards decoding.
- `declaration_compiler_t__parse_decls` `0x1002fc160` (14,602 bytes), `set_pp_callbacks` `0x1002fc170` (preprocessor callbacks), `set_smart_pointers` `0x1002fc280`: more of the C declaration compiler (F161/F103).
- `decorate_name` `0x10028ee90`: decorates a type name for display.
- `deep_copy_idcv` `0x100345be0`: deep copy of an IDC value (F157's `copy_idcv` is the shallow one).
- `define_stkvar` `0x100256950`: defines a stack variable in the frame.
- `del_aflags` `0x10007bdd0`: clears address flags in the per-address metadata (F44).

### F163. Ten more `ida.dll` exports via the ida5 worker
(Delegated analysis, full write-up in `evidence\ida5-findings.md`.)
From a private `-noanalysis` import (24 exports decompiled in one run; 10 written up):
`lookup_loc_converter2` `0x100103e80`, `ltype_info_t__fill` `0x10015f380`,
`make_name_public` `0x100098230`, `mem2base` `0x10025e700`, `merge_handler_dtr` `0x100131be0`,
`merge_handler_perform_merging` `0x100131dd0`, `move_segm` `0x100211ec0`,
`name_requires_qualifier` `0x1000e2200`, `navstack_t_stack_nav` `0x100104340`,
`navstack_t_register_live` `0x1001040d0`. The findings file documents each with callees,
`db_info` offsets and trap paths, and lists 13 further decompiled names for follow-up.
This closes the longest-running worker of the swarm (spawned before the free-model zerg).

### F164. Ten more `ida.dll` exports: deletion APIs
Decompiled from the saved project (`dll_del_*.c`): `del_cref` `0x1000b4b30` and `del_dref`
`0x1000af310` (remove xrefs, mirroring F119's bidirectional netnode tags), `del_fixup`
`0x10009db80` (F113 layer), `del_frame` `0x100256a30` (stack frame removal), `del_hidden_range`
`0x10007bde0` (F115 container), `del_idasgn` `0x100229aa0` (FLIRT signature unload),
`del_idc_func` `0x10034b9f0` (IDC function table), `del_encoding` `0x1001d51c0`,
`del_extra_cmt` `0x100213f50` and `del_debug_names` `0x100097120`.

### F165. Ten more `ida.dll` exports: second deletion batch
Decompiled from the saved project (`dll_del_*.c`): `del_items` `0x10007be30` (undefine items at
addresses), `del_mapping` `0x1001858c0` (address-translation tree `+0x7e0`, F119),
`del_refinfo` `0x1000c3de0` (F113), `del_jumptable_info` `0x1001e6f90` (F109),
`del_named_type` `0x100284e20` and `del_numbered_type` `0x100284f00` (F60), `del_node_info`
`0x10024b6a0` (flowchart), `del_idcv_attr` `0x100345d20`, `del_item_color` `0x1001e6f10`,
`del_qatexit` `0x1003af070` (exit-handler list, cf. F93).
These are the delete-side counterparts of the record families documented in the corresponding
earlier findings.

### F166. Ten more `ida.dll` exports: third deletion batch
Decompiled from the saved project (`dll_del_*.c`): `del_segment_translations` `0x10020ed50`,
`del_selector` `0x1000841a0`, `del_source_linnum` `0x1001e6fb0` and `del_sourcefile`
`0x10007bf60` (the source-file tree `+0x448`, F115), `del_sreg_range` `0x10010c9f0` (the
segment-register range container, F157), `del_stkpnt` `0x100256a50` (stack-point deltas),
`del_str_type` `0x10007bf80` (F108), `del_switch_info` `0x1001e7000` (F109), `del_til`
`0x100270a90` (TIL manager, F60), `del_regvar` `0x100258300`.
Together with F164/F165 this covers the deletion API for nearly every record family in the
database.

### F167. Ten more `ida.dll` exports: fourth deletion batch
Decompiled from the saved project (`dll_del_*.c`, `dll_delete_*.c`): `delete_all_xrefs_from`
`0x1000b4b50` (clears every outgoing xref, the inverse of F119's mirrored tags),
`delete_imports` `0x1003029d0` (5,613 bytes, drops the import module records), `delete_switch_table`
`0x100148380` (6,505 bytes, F151/F160 family), `delete_frame_members` `0x100256a70`,
`delete_extra_cmts` `0x100213f70`, `delete_dirtree` `0x10033b880`, `del_tinfo_attr`
`0x1000e17e0`, `del_tryblks` `0x1002acbc0` (F115 family), `del_value` `0x10007bfa0` and
`del_wide_value` `0x10007c130` (the wide variant for 64-bit values).
This completes the deletion API across the item, xref, import, switch, frame and type layers.

### F168. Ten more `ida.dll` exports: demangling and deserialization
Decompiled from the saved project (`dll_*.c`): `demangle` `0x10031ed50` and `demangle_name`
`0x100319160` (**20,578 bytes** - the dispatcher over the per-language demanglers, cf. the MSVC
`__RTDynamicCast`-style names seen in imports and the Swift/Rust demanglers in F85/F139),
`deserialize_tinfo` `0x1000e1800` and `deserialize_insn` `0x1003cd290` (with
`deserialize_dynamic_register_set` `0x1003ccbd0`, 10,473 bytes - reading a register set back from
a serialized form), `delete_wrong_frame_info` `0x100256a90` (11,940 bytes - repairs inconsistent
frame records), `delinf` `0x1001e2340`, `deref_idcv` `0x100345e20`, `deref_ptr` `0x100270b80`,
`describe_tlc_ordinal` `0x100126860`.
The demangle dispatcher and the register-set deserializer are the largest functions in this
batch; their internals were not traced further.

### F169. Ten more `ida.dll` exports: diff and dirtree operations
Decompiled from the saved project (`dll_*.c`): `diff_metadata` `0x100398210` (**46,528 bytes** -
the metadata differ, counterpart of `apply_metadata`/`calc_func_metadata` in F143/F150),
`diff_source_merge_region` `0x100161670` (2,233 bytes), `dirtree_add_event_handler`
`0x10033b8a0`, `dirtree_bulk_move` `0x10033b8b0` (19,485 bytes), `dirtree_bulk_remove`
`0x10033b8c0` (4,845 bytes) - the dirtree mutation API from F112, `determine_rtl`
`0x100229ac0` (detects the right-to-left setting consulted in F34's loader), `detach_tinfo_t`
`0x1000e18b0`, `detach_custom_data_format` `0x1000a96a0`, `destroy_lexer` `0x10035c180`,
`destroy_moddata_merge_handlers` `0x100131aa0`.
`diff_metadata` is the largest function decompiled in this whole report; only its role was
recorded.

### F170. Ten more `ida.dll` exports: dirtree filesystem API
Decompiled from the saved project (`dll_dirtree_*.c`): the filesystem-like interface of the
dirtree container (F61/F112/F169): `dirtree_chdir` `0x100334c80`, `dirtree_findfirst`
`0x10033baf0` / `dirtree_findnext` `0x10033bbb0` (directory iteration, 2,831 bytes for next),
`dirtree_get_abspath_by_cursor` `0x10033bbc0` (5,120 bytes) and
`dirtree_get_abspath_by_relpath` `0x10033bbd0` (path resolution),
`dirtree_get_parent_cursor` `0x10033bdb0`, `dirtree_get_dir_size` `0x10033bc80`,
`dirtree_get_rank` `0x10033be70` / `dirtree_change_rank` `0x10033b8d0` (ordering of nodes) and
`dirtree_errstr` `0x10033b980`.
So the dirtree is a mini-filesystem with cursors, paths, ranks and directory iteration, persisted
in the `$ dirtree/*` netnodes (F53/F86).

### F171. Ten more `ida.dll` exports: dirtree mutation API
Decompiled from the saved project (`dll_dirtree_*.c`): `dirtree_mkdir` `0x10033c070` (4,907
bytes), `dirtree_rename` `0x10033c0a0` (5,244 bytes), `dirtree_link` `0x10033bf10` /
`dirtree_link_inode` `0x10033c030` (hard links by inode), `dirtree_new_shadow_dirtree`
`0x10033c080` (a shadow view of another dirtree - used for diff/merge sessions), `dirtree_getcwd`
`0x10033be80`, `dirtree_is_dir_ordered` `0x10033bed0` / `dirtree_is_orderable` `0x10033bf00`,
`dirtree_make_cursor` `0x10033c040` and `dirtree_remove_event_handler` `0x10033c090`.
With F170 this makes the dirtree API one of the most completely mapped subsystems of `ida.dll`.

### F172. Ten more `ida.dll` exports: dirtree resolution and dto/inf copies
Decompiled from the saved project (`dll_*.c`): `dirtree_resolve_cursor` `0x10033c0b0` /
`dirtree_resolve_path` `0x10033c130` (path→cursor resolution, F170 family), `dirtree_rmdir`
`0x10033c160`, `dirtree_set_natural_order` `0x10033c1d0` / `dirtree_traverse` `0x10033c1e0`,
`disable_flags` `0x10007c1b0` (clears bits in the F44 metadata byte), `display_gdl` `0x10024b710`
(renders a graph-description-language listing of a flowchart), `dstr_tinfo` `0x10029a8b0`
(serializes a type to text),
`dto_copy_from_inf` `0x1001e2370` / `dto_copy_to_inf` `0x1001e2460` - copying the
data-organization descriptor (F56's `dto_init` output) from and to the `inf` record (F35), the
field-format bridge between the descriptor and the database info.

### F173. Ten more `ida.dll` exports: concurrency and pipes
(Delegated analysis, full write-up in `evidence\ida7-findings.md`.)
The platform abstraction layer: `qthread_create` `0x1003ba7c0`, `qthread_join` `0x1003ba8d0`,
`qthread_self` `0x1003ba940`, `qthread_kill` `0x1003ba8f0`, `qmutex_unlock` `0x1003ba660`,
`qsem_post` `0x1003ba6c0`, `qsem_wait` `0x1003ba6e0`, `qpipe_create` `0x1003d1550`,
`qpipe_read` `0x1003d15a0`, `qpipe_write` `0x1003d16a0` - threads, semaphores and anonymous pipes
(the primitives behind the mutexes quoted throughout this report and the child-process I/O of
F63/F152).

### F174. Four decompiler registration internals in `hexx64.dll`
(Delegated analysis, full write-up in `evidence\hexxcore-findings.md`.)
- `FUN_18021f130`: initializes the stock and SSE-vector type tables (`__m128` … `__m512d`) and
  wide-char types from the 3-record table at `0x1802e4382`.
- `FUN_18028c220`: registers the hex-view (`mbui`) UI elements, its menus and the
  `mbui_place_t` converter - the UI half of the place type seen from `ida.exe` in F8.
- `FUN_180267260`: forwards UI notification `0x449`.
- `FUN_18027da40`: registers the `cfunc_t` IDC class together with the `decompile`,
  `__dtor__` and `__getattr__` functions - this is how decompiler results are exposed to IDAPython/IDC.

These extend F87 from "registration core reached" to four named registration duties: types, UI,
notifications and script exposure.

### F175. Ten more `ida.dll` exports: setters and serializers
(Delegated analysis, full write-up in `evidence\ida8-findings.md`; addresses confirmed against the
PE export directory.)
`serialize_json` `0x100363730` (the JSON serializer underlying the CLI/Evidence-style output),
`set_aflags` `0x10007e6f0` (address metadata bits, the write side of F44), `set_cmt` `0x10007e8a0`
(comment write, cf. `append_cmt` F142), `set_compiler_string` `0x100271fc0` (compiler/ABI
configuration, cf. F35/F100), `set_entry_forwarder` `0x10024da70` (entry points, F101),
`set_fixup` `0x10009e240` (F113), `set_frame_size` `0x1002571d0` (stack frames, F128),
`set_idcv_attr` `0x100347740` (IDC values, F157), `set_import_name` `0x100302ba0` (import modules,
F167) and `set_jumptable` `0x100148600` (F109/F151).

### F176. Ten more `ida.dll` exports: netnode write and index accessors
(Delegated analysis, full write-up in `evidence\ida6-findings.md`.)
The write/index half of the netnode API documented in F28/F29/F74/F77/F81:
`netnode_set` `0x100364510`, `netnode_setblob` `0x100364530`, `netnode_supdel` `0x100364590`,
`netnode_supdel_range` `0x100364600`, `netnode_supfirst` `0x100364660`, `netnode_suplast`
`0x1003646a0`, `netnode_supnext` `0x1003646e0`, `netnode_supprev` `0x100364730`,
`netnode_supshift` `0x100364800` and `netnode_valobj` `0x100364940` - the super-value ordered
container (first/last/next/prev, delete, range delete, shift) plus value/blob writers. Each entry
in the evidence file lists behavior, callees, manager/`db_info` offsets and trap paths.
With this, the netnode API of `ida.dll` is essentially fully covered.

### F177. Four more 64- vs 32-bit netnode comparisons
(Delegated analysis, full write-up in `evidence\ida32more-findings.md`.)

```
export               ida32 addr    equal  diff lines  non-width difference
netnode_lower_bound  0x100356780   no     129         none
netnode_start        0x100356a30   no      83         none
netnode_next         0x1003567d0   no      85         none
netnode_blobsize     0x100356330   no     110         none
```

All four are small thunks into shared implementations; every difference is the 8-byte
netnode mode (present only in `ida.dll`, which supports both IDB address sizes) versus
`ida32.dll`'s 4-byte-only mode, plus the known `-0xc0` kernel-struct shift. This refines F42's
"same source" result: `ida32.dll` is the build with 32-bit-only addressing compiled in
(no behavior difference observed).

### F178. Ten more `ida.dll` exports: address/node conversion and arithmetic
Decompiled from the saved project (`dll_*.c`):
- `ea2node` `0x10007c1d0`: converts an address to a netnode number as `ea + inf[0x1d]`
  (the segment delta), masked into the 32-bit address space when the database is 4-byte
  addressed - the exact conversion every netnode record in this report relies on.
- `ea2str` `0x1000e3cb0`: address to text (companion of F146/F151's `atoea`/`btoa_*`).
- `eadd` `0x1003c8650` (10,618 bytes): extended-precision addition; `ecmp` `0x1003c8b90`,
  `ediv` `0x1003c8cc0`: extended compare and divide; `eetol` `0x1003c8e80`: extended to long.
  These are the arbitrary-precision integer helpers.
- `echsize` `0x10193f4f0`: item size for the current processor.
- `dummy_name_ea` `0x100097250`: generates a dummy name at an address.
- `dump_func_type_data` `0x10029ab00`: dumps function type data.
- `dump_tinfo_stats` resolves to the `_guard_check_icall` thunk (no separate function).

### F179. Ten more `ida.dll` exports: extended-precision float helpers
Decompiled from the saved project (`dll_e*.c`): the IEEE-754 extended-precision arithmetic used to evaluate operands and constants - `emul` `0x1003c9540` (multiply), `emdnorm` `0x1003c9100` (8,662 bytes, normalize/round), `eldexp` `0x1003c8ee0` (scale by a power of two), `eltoe`/`eltoe64` `0x1003c9010`, `eltoe64u` `0x1003c9020`, `eetol64`/`eetol64u` (`0x1003c8e80`/`0x1003c8eb0`), `emovi` `0x1003c9480` / `emovo` `0x1003c94f0` (to/from 80-bit memory format).
Note: two names are aliases of functions already recorded - `eetol64` resolves to `eetol` (F178) and `eltoe64` to `eltoe` - which is the export-aliasing pattern documented in F64.

### F180. Ten more `ida.dll` exports: flags, enums and file enumeration
Decompiled from the saved project (`dll_*.c`): `enable_flags` `0x10007c240` (the write side of
`disable_flags`/F44), `enable_auto` `0x1000f1a90` (auto-analysis switch, F98 family),
`enable_numbered_types` `0x100284f40` (TIL ordinals, F60), `end_ea2node` `0x10007c270` (the end
of the ea→node mapping, F178), `enum_import_names` `0x100302ab0` (import module enumeration,
F167), `enum_type_data_t__get_max_serial` `0x1000e9820`,
`enum_type_data_t__get_value_repr` `0x1001882b0` / `set_value_repr` `0x100188340` (enum member
representation in the type system, F60/F103), and `enumerate_files` `0x1003ce8e0` (filesystem
enumeration used by the dirtree layer, F170).
`end_type_updating` resolves to the `_guard_check_icall` thunk (no separate function).

### F181. Ten more `ida.dll` exports: IDC evaluators and selector enumeration
Decompiled from the saved project (`dll_*.c`): the IDC expression evaluators
`eval_expr` `0x10034c400`, `eval_expr_long` `0x10034c520`, `eval_idc_expr` `0x10034c680` and
`eval_idc_snippet` `0x10034bad0` (the evaluation side of the IDC compiler in F156), the segment
selector enumerators `enumerate_segments_with_selector` `0x100084210` /
`enumerate_selectors` `0x100084230` (F95's selector allocator), `eshift` `0x1003c96f0`
(extended-precision shift, F179 family), `equal_bytes` `0x1001ed6f0` and
`event_source_dispatch` `0x1003ca890` (event delivery, F75 family).
`errorexit` (`0x101fe60dc`) is a **data symbol**, not a function - decompilation fails by design,
as with `batch` in F145.

### F182. Ten more `ida.dll` exports: metadata extraction and script execution
Decompiled from the saved project (`dll_*.c`): the metadata extractors
`extract_extra_cmts_from_metadata` `0x100393380`, `extract_frame_desc_from_metadata`
`0x100393440`, `extract_insn_cmts_from_metadata` `0x100393570`,
`extract_insn_opreprs_from_metadata` `0x100393630` (the read side of `apply_metadata`, F143),
`extract_argloc` `0x100260f40` (19,145 bytes - argument-location extraction from a type),
`extract_name` `0x100097270`, `extract_module_from_archive` `0x10020b4d0` (the archive layer of
F96), `expand_vault_cmdline_macros` `0x1019446c0` (the vault command-line macro expansion of
F51/F78), `extend_sign` `0x1003b78e0` (sign extension) and `exec_system_script`
`0x10034c6f0` (script execution, F156 family).

### F183. Ten more `ida.dll` exports: metadata, flow and find helpers
Decompiled from the saved project (`dll_*.c`): more metadata extractors
(`extract_insn_opreprs_from_metadata_ex` `0x1003936f0`, `extract_type_from_metadata`
`0x1003937b0`, `extract_user_stkpnts_from_metadata` `0x100393840`), `fc_calc_block_type`
`0x10024b730` (flowchart block classification, F159 family), `file2base` `0x10025d980` (the
inverse of F178's `base2file`), `filter_tlc` `0x100126a90` (type-link-check filtering, F158),
the byte searchers `find_byte` `0x1001ed8a0` / `find_byter` `0x1001ed8b0` (F102 family),
`find_custom_callcnv` `0x100140a70` and `find_custom_data_format` `0x1000a9780` (the custom
format registry of F146).

### F184. Ten more `ida.dll` exports: finders
Decompiled from the saved project (`dll_find_*.c`): `find_func_bounds` `0x1002234b0`
(**23,097 bytes** - determines the bounds of a function, the largest analysis function in this
batch), `find_error` `0x1001eda60` (4,929 bytes - locates the next problematic item, the search
side of F76's problem records), `find_custom_data_type` `0x1000a97a0`,
`find_custom_refinfo` `0x10009dbf0`, `find_custom_fixup` `0x10009dba0` (the custom-format
registries of F113/F146), `find_defjump_from_table` `0x1001483a0` (default case of a jump
table, F151), `find_free_chunk` `0x1001e7040`, `find_free_selector` `0x1000842a0` (F95's selector
allocator), `find_defined` `0x1001ed9a0` and `find_idc_class` `0x10034bcb0`.

### F185. Ten more `ida.dll` exports: second finder batch
Decompiled from the saved project (`dll_find_*.c`): `find_notype` `0x1001edc10` (5,210 bytes -
locates the next untyped byte, driving the "undefined" listing), `find_jtable_size`
`0x1001484b0` (2,339 bytes - jump-table size heuristics, F151/F153), `find_not_func`
`0x1001edab0`, `find_idc_func` `0x10034bcd0` / `find_idc_gvar` `0x10034bde0` (the IDC function
and global tables), `find_ioport` `0x10193e830` / `find_ioport_bit` `0x10193e870`,
`find_reg_access` `0x1001edc30`, `find_imm` `0x1001eda80` and `find_nearest_rvi`
`0x1016039e0`.

### F186. Ten more `ida.dll` exports: third finder batch
Decompiled from the saved project (`dll_find_*.c`): `find_tinfo_udt_member` `0x1000e1cc0`
(6,680 bytes - resolves a member inside a user-defined type, F60/F103), `find_reg_value`
`0x101603a20` / `find_reg_value_info` `0x101603bb0` / `find_sp_value` `0x101603c90` (register
and stack-pointer value tracking), `find_regvar` `0x100258330` (the register-variable table,
F128), `find_selector` `0x100084320` (F95), `find_srclang_parser` `0x1002b3b20` (the
source-language parser registry behind `idaclang`, F138), `find_suspop` `0x1001edc70`,
`find_syseh` `0x1002acc30` (the C++ exception-handler model of F118) and `find_text`
`0x1001eddb0`.

### F187. Ten more `ida.dll` exports: file wrappers and first-item accessors
Decompiled from the saved project (`dll_*.c`): the `fopen` mode wrappers `fopenA` `0x1003bac00`,
`fopenM` `0x1003bac40`, `fopenRB` `0x1003bac80`, `fopenRT` `0x1003bacc0`, `fopenWB` `0x1003bad00`,
`fopenWT` `0x1003bad40` (each a 302-306-byte wrapper around the C runtime `fopen` with fixed
mode letters), `first_idcv_attr` `0x100345fb0` (IDC value attributes, F157), `first_named_type`
`0x100285050` (TIL iteration, F60), `find_unknown` `0x1001ede90` (F184 family) and
`for_all_arglocs` `0x10028ef70` (argument-location visitor, F151).

### F188. Ten more `ida.dll` exports: formatters and cleanup
Decompiled from the saved project (`dll_*.c`): the text formatters `format_c_number`
`0x1003bd190` (10,383 bytes - renders a number as C source text, cf. F147/F148),
`format_charlit` `0x1000bd950` (8,333 bytes - character/string literal rendering),
`format_cdata` `0x1001f3100`, `format_timestamp` `0x10161d630`; `for_all_srclang_parsers`
`0x1002b3c10` (iterates the source-language parser registry, F186); `freadbytes` `0x1003bb5d0`
(the binary read primitive behind the linput layer); and the cleanup functions `free_dll`
`0x1002fc5d0`, `free_idasgn` `0x1003a0c70` (FLIRT signature teardown), `free_idcv`
`0x100345fe0` and `free_loaders_list` `0x10025d9c0` (the loader list of F18/F72).

### F189. Ten more `ida.dll` exports: function item iterators and cleanup
Decompiled from the saved project (`dll_*.c`): the `func_item_iterator` family
(`func_item_iterator_next` `0x100223750`, `prev` `0x100223880`, `succ` `0x1002239c0`,
`decode_prev_insn` `0x1002235e0`, `decode_preceding_insn` `0x1002235b0`) - the iterator over the
address set of one function's body (the same traversal my own `Scan7a0.java` script used in
F83/F120); `func_has_stkframe_hole` `0x100270d70` (detects gaps in the stack frame, F128);
`free_regarg` `0x100309050`, `free_regvar` `0x100258430`, `free_result_vec` `0x1001507b0`,
`free_til` `0x1002850a0` (release helpers for register args/vars, result vectors and TIL handles,
F60).

### F190. Ten more `ida.dll` exports: iterators and generators
Decompiled from the saved project (`dll_*.c`): `func_parent_iterator_set` `0x1002239e0`,
`func_tail_iterator_set` `0x100223a90` / `func_tail_iterator_set_ea` `0x100223ba0` (the tail-chunk
iterators over the function trees of F90/F91); `fwritebytes` `0x1003bb680` (binary write
primitive, counterpart of F188's `freadbytes`); and the generators `gen_file`
`0x100059f20` (source listing generation), `gen_exe_file` `0x10025da60` (7,049 bytes -
reconstructing an executable from the database), `gen_fix_fixups` `0x10009dc20` (fixup
regeneration, F113), `gen_flow_graph` `0x10024b7a0` / `gen_complex_call_chart` `0x10024b750`
(flowchart emission, F159) and `gen_decorate_name` `0x1002850c0`.

### F191. Ten more `ida.dll` exports: memory reads and disassembly generation
Decompiled from the saved project (`dll_*.c`): the memory read accessors `get_16bit` `0x10007c2e0` (4,492 bytes), `get_32bit` `0x10007c300` and `get_64bit` `0x10007c3a0` - the primitives behind every `read_memory`-style call in this report (F44 family); the listing generators `generate_disasm_line` `0x100051a40` (4,830 bytes) and `generate_disassembly` `0x100051db0`; `generate_deref_chain` `0x100198de0`; the graphs `gen_gdl` `0x10024b930` and `gen_simple_call_chart` `0x10024b9c0` (F190 family); `gen_rand_buf` `0x1003af100` (the random buffer used in F55's RNG seeding) and `gen_use_arg_tinfos` `0x100270d90`.

### F192. Ten more `ida.dll` exports: fourth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_aflags` `0x10007c440` (address metadata flags, the read side of F180's `enable_flags`/F44), `get_abi_name` `0x100285100` and `get_alias_target` `0x100285170` (3,055 bytes - alias resolution in the type system, F60), `get_arg_addrs` `0x100270ea0` (call-site argument addresses), `get_array_parameters` `0x1001e7160` (array type parameters, F109 family), `get_auto_display` `0x1000f1ae0` / `get_auto_state` `0x1000f1b60` (analysis-queue state, F98/F144 family), `get_available_core_count` `0x1003af180` (the CPU count used for parallel analyzers), `get_basic_file_type` `0x10025dfb0` (file-format sniffing used by the loader pipeline of F34) and `get_bpt_kernel_interface` `0x100179e40`.

### F193. Ten more `ida.dll` exports: fifth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_byte` `0x10007c4a0` / `get_bytes` `0x10007c4c0` (single/bytestring memory reads - the exact primitives behind every hex dump in this report), `get_cmt` `0x10007c500` (comment read, cf. `append_cmt` F142), `get_compilers` `0x10023eed0` (4,678 bytes - the compiler/ABI description table, cf. F35's compiler fields), `get_compiler_name` `0x10023ee80` / `get_compiler_abbr` `0x10023ee30`, `get_config_value` `0x1002a1b00` / `get_current_config` `0x1002a1b30` (the configuration layer of F32/F152), `get_cp_validity` `0x1000974d0` (checksum/codepage validity of the database) and `get_builtin_widgets_state` `0x100285190`.

### F194. Ten more `ida.dll` exports: sixth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the custom-extension registries - `get_custom_data_format` `0x1000a97c0` / `get_custom_data_formats` `0x1000a97f0`, `get_custom_data_type` `0x1000a9840` / `get_custom_data_types` `0x1000a98a0`, `get_custom_data_type_ids` `0x1000a9880` (4,456 bytes - the id list of registered custom data types), `get_custom_refinfo` `0x10009dc40`, `get_custom_callcnv` `0x100140b00` / `get_custom_callcnvs` `0x100140b50` (the custom calling-convention table, cf. F180's `enum` helpers); `get_current_idasgn` `0x100229ae0` (the active FLIRT signature, F188) and `get_data_elsize` `0x10007c520` (element size of a data item, F114 family).

### F195. Ten more `ida.dll` exports: seventh `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_data_value` `0x10007c540` (reads a data item's value, F114/F188 family), `get_dbg_byte` `0x1000c09f0` (the debug-memory byte read behind F111), the debug-name accessors `get_debug_name` `0x100097550` (3,999 bytes), `get_debug_name_ea` `0x100097570` and `get_debug_names` `0x100097590` (the names loaded from debug info, cf. `del_debug_names` F164), `get_default_encoding_idx` `0x1001d51e0` (F108/F119 encoding registry), `get_default_reftype` `0x1000c3ed0` (F113), `get_deref_color` `0x100198f90` (F149 color logic), `get_dirty_infos` `0x1002851f0` and `get_dbctx_qty` `0x10009f440` (the database-context count used by F68's `switch_dbctx`).

### F196. Ten more `ida.dll` exports: eighth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_dword` `0x10007c5f0` (4-byte memory read, F193 family), the data-type property accessors `get_dtype_by_size` `0x1000bdf60`, `get_dtype_flag` `0x1000be080`, `get_dtype_size` `0x1000be190` (the data-type descriptor of F114/F146), `get_ea_diffpos_name` `0x10016dd20` (14,594 bytes - the diff-position name resolver used by the merge/diff engine of F52/F73), `get_edm_by_tid` `0x100200330` (looks up a type by its type id, F60/F103), `get_effective_spd` `0x100256ab0` (effective stack-pointer delta, F128), `get_elf_debug_file_directory` `0x1002a1b60` (ELF debug-link directory, cf. `libdwarf` F139), `get_encoding_bpu` `0x1001d5220` / `get_encoding_bpu_by_name` `0x1001d52b0` (bytes-per-unit of a string encoding, F108/F119).

### F197. Ten more `ida.dll` exports: ninth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_encoding_name` `0x1001d5310` / `get_encoding_qty` `0x1001d5350` (the encoding registry of F108/F119), `get_entry_forwarder` `0x10024d7e0` / `get_entry_qty` `0x10024d890` (entry points, F101), `get_enum_expr` `0x1000be280` / `get_enum_member_expr` `0x1000e98b0` (enum expression rendering, F180 family), `get_error_data` `0x1003b3d20` / `get_error_string` `0x1003b3d70` (the error-state globals behind `errorexit`), `get_extra_cmt` `0x100213f90` (counterpart of `del_extra_cmt`, F164) and `get_fchunk` `0x100223c60` (function chunk lookup, F90/F91).

### F198. Ten more `ida.dll` exports: tenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the chunk accessors `get_fchunk_num` `0x100223c80` / `get_fchunk_qty` `0x100223ca0` (F90 family), the file-region accessors `get_fileregion_ea` `0x10025e260` / `get_fileregion_offset` `0x10025e320` (mapping database addresses to input-file offsets, cf. F178's `base2file`/`file2base`), `get_file_type_name` `0x10025e120` (the file-format string of F192's `get_basic_file_type`), `get_final_alignment` `0x1001e7230`, the xref head accessors `get_first_cref_from` `0x1000b4cc0` / `get_first_cref_to` `0x1000b4d20` / `get_first_dref_from` `0x1000af330` / `get_first_dref_to` `0x1000af440` (the first-item accessors over the mirrored netnode tags of F119).

### F199. Ten more `ida.dll` exports: eleventh `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the fixup accessors `get_fixup` `0x10009dcb0`, `get_fixup_desc` `0x10009dd30` (3,959 bytes - decodes a fixup descriptor), `get_fixup_handler` `0x10009dd50`, `get_fixup_value` `0x10009ddb0` and `get_first_fixup_ea` `0x10009dc80` (the refinfo/fixup layer of F113); the first-item accessors `get_first_fcref_from` `0x1000b4dd0` / `get_first_fcref_to` `0x1000b4e30` (far code refs, F198 family), `get_first_hidden_range` `0x10007c610` (F115 container), `get_first_seg` `0x100084370` (F95 tree) and `get_first_free_extra_cmtidx` `0x100213fe0` (F164 extra comments).

### F200. Ten more `ida.dll` exports: twelfth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_fixups` `0x10009ddd0` (5,128 bytes - enumerates all fixups, F199 family), `get_flags_by_size` `0x100270ff0` (maps a size to item flags, F114 family), `get_flags_ex` `0x10007c630` (extended instruction flags, F44/F180), `get_forced_operand` `0x10007c650` (forced operand display), `get_fpvalue_kind` `0x1003c9860` (floating-point value classification, F179 family), the frame accessors `get_frame_part` `0x100256ad0` (2,911 bytes), `get_frame_retsize` `0x100256cb0`, `get_frame_size` `0x100256d00`, `get_frame_var` `0x100256d80` (the stack frame model of F128), and `get_free_disk_space` `0x1003cc0f0` - the disk-space check used by the save path in F43.

### F201. Ten more `ida.dll` exports: thirteenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the hidden-range accessors (`get_hidden_range` `0x10007c720`, `get_hidden_range_num` `0x10007c740`, `get_hidden_range_qty` `0x10007c760` - the F115 container), the FLIRT signature accessors (`get_idasgn_desc` `0x100229b20`, `get_idasgn_header_by_short_name` `0x100229c30`, `get_idasgn_path_by_short_name` `0x100229d60`, `get_idasgn_qty` `0x100229d70`, `get_idasgn_title` `0x100229da0` - the signature database of F47/F188), `get_group_selector` `0x10017ab00` (F95 selector layer) and `get_idcv_slice` `0x100346600` (8,983 bytes - a slice of an IDC value, F157).

### F202. Ten more `ida.dll` exports: fourteenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_ids_string` `0x101938ab0` (5,646 bytes - a string from the IDS module data), `get_immvals` `0x1000be2c0` (7,371 bytes - immediate operand values), the import accessors `get_import_entry` `0x100302ad0` (5,199 bytes), `get_import_module_name` `0x100302af0`, `get_import_module_qty` `0x100302b40` (the import module model of F167), `get_item_end` `0x10007c820` (3,936 bytes - end of the item at an address), `get_item_flag` `0x1000975e0`, `get_item_color` `0x1001e72a0` (F149 coloring), `get_ind_purged` `0x10007c780` (purged-bytes indicator) and `get_install_root` `0x1003b6640` (the IDA installation directory used by F67's resource paths).

### F203. Ten more `ida.dll` exports: fifteenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_mac_addresses` `0x10193f5d0` (4,149 bytes - enumerates host MAC addresses, the machine-identification input for licensing, cf. F13/F51), `get_logical_core_count` `0x1003af1e0` (CPU count for parallel analysis, F192 family), `get_login_name` `0x1003af1f0` (the user name, used by `$ original user` F53/F86), `get_jtable_target` `0x1001484d0` (F151), `get_last_hidden_range` `0x10007c840` (F115), `get_last_seg` `0x100084390` (F95), `get_local_types_tlc` `0x100126ce0` (F158), `get_lookback` `0x1000be660`, `get_last_pfxlen` `0x100051ed0` (listing prefix length, F191 family) and `get_mangled_name_type` `0x10031a260` (demangler classification, F168).

### F204. Ten more `ida.dll` exports: sixteenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the name accessors `get_name_base_ea` `0x1000977e0` (1,884 bytes), `get_name_color` `0x100097800`, `get_name_expr` `0x100097840`, `get_name_value` `0x100097880` (the name model of F94), `get_named_type_tid` `0x100200440` (type id of a named type, F60/F196), `get_mapping` `0x100185930` / `get_mappings_qty` `0x1001859c0` (the address-translation mappings of F119), `get_merge_state` `0x100131b40` (the merge state consulted by F107/F110), `get_module_data` `0x10009f4b0` (module data registered by plugins, F84 family) and `get_manual_insn` `0x1001e7400` (a manually overridden instruction).

### F205. Ten more `ida.dll` exports: seventeenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_nice_colored_name` `0x1000978b0` (**20,219 bytes** - builds the colored name string for the listing, one of the largest UI-formatting functions found), `get_nlist_demangled_name` `0x100141430` (demangled name of an export/import entry), the next-item xref accessors `get_next_dref_from` `0x1000af4a0` / `get_next_dref_to` `0x1000af5b0` / `get_next_fcref_from` `0x1000b4fb0` / `get_next_fcref_to` `0x1000b5020` (F198/F199 family), `get_next_fchunk` `0x100223f70` (F90), `get_next_fixup_ea` `0x10009ddf0` (F199), `get_next_hidden_range` `0x10007c870` (F115) and `get_next_planned_ea` `0x1000f1b80` (the analysis queue of F98/F144).

### F206. Ten more `ida.dll` exports: eighteenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the name-list accessors `get_nlist_ea` `0x10014db90`, `get_nlist_idx` `0x10014dc00`, `get_nlist_name` `0x100141450`, `get_nlist_size` `0x100141470` (the export/import name list of F205's demangler entry), `get_node_info` `0x10024bb10` (flowchart node info, F155 family), `get_nsec_stamp` `0x1003af2e0` (high-resolution timestamp - the clock behind `_time64` uses in F27/F40), `get_numbered_type_name` `0x1002856c0` (TIL type name, F60), `get_octet` `0x10007c8b0` (byte read, F193 family), `get_offset_expr` `0x1000c3ef0` / `get_offset_expression` `0x1000c3f40` (rendering of offset expressions, F161 family).

### F207. Ten more `ida.dll` exports: nineteenth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_original_byte` `0x1001e7460` / `get_original_word` `0x1001e7540` / `get_original_dword` `0x1001e7480` (the original file bytes cached in the database, cf. `get_original_qword` F135), `get_op_tinfo` `0x1002046f0` (operand type), `get_ordinal_limit` `0x100285710` (TIL ordinal limit, F60), `get_outfile_encoding_idx` `0x1001d5370` (output encoding, F108), `get_parser_option` `0x1002b3fd0` (the declaration compiler's options, F161), `get_path` `0x10020b650` (the input path, F111 family), `get_physical_core_count` `0x1003af360` (hardware topology, F192/F203 family) and `get_place_class` `0x100103c00` (the `place_t` class model of F8/F64).

### F208. Ten more `ida.dll` exports: twentieth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_place_class_id` `0x100103c90` (F64 family), `get_plugin_options` `0x100057ba0` (the option strings parsed by F148's plugin option builders), `get_possible_item_varsize` `0x10007c900` (variable-size item heuristics, F114), `get_predef_insn_cmt` `0x1002a2210` (5,243 bytes - predefined instruction comments), `get_prev_fchunk` `0x100224030` / `get_prev_func_addr` `0x1002240d0` (F90 iterators), `get_prev_fixup_ea` `0x10009de60` (F199), `get_prev_hidden_range` `0x10007c920` (F115), `get_prev_sreg_range` `0x10010ca10` (segment-register ranges, F157) and `get_qerrno` `0x1003b3dc0` (the error number behind `get_error_data`, F197).

### F209. Ten more `ida.dll` exports: twenty-first `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_qword` `0x10007c960` (8-byte memory read, F193/F196 family), `get_radix` `0x10007c980` (2,137 bytes - the current display radix, the `param_2` default of F146's `b2a_width`), `get_redo_action_label` `0x10010ebb0` (undo/redo journal labels, F128/F152), `get_reftype_by_size` `0x100271130` (size→reftype mapping, F113), `get_reg_name` `0x10022a030` (register names of the processor module), `get_root_filename` `0x10020b6c0` (the database root name used by F71/F79), `get_scalar_bt` `0x10028efa0` (scalar type descriptor, F60), `get_search_utils` `0x1001cd5c0` (search helpers, F102), `get_segm_by_sel` `0x100084450` and `get_segm_class` `0x100084490` (segment lookup by selector and class, F95).

### F210. Ten more `ida.dll` exports: twenty-second `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the segment accessors `get_segm_num` `0x1000844d0`, `get_segm_para` `0x1000844f0`, `get_segm_qty` `0x100084510`, `get_selector_qty` `0x1000845a0`, `get_segment_cmt` `0x100084550` (3,019 bytes - the segment comment of F142's append logic), `get_segment_combination` `0x100084580` and `get_segment_translations` `0x10020ed70` (the translation table of F119/F162); `get_selected_parser_name` `0x1002b40a0` (the active source-language parser, F139/F186); `get_server_connection` `0x10037d2e0` / `get_server_connection2` `0x10037d310` (the license/team server connection of F51/F78).

### F211. Ten more `ida.dll` exports: twenty-third `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the segment-register accessors `get_sreg` `0x10010cac0`, `get_sreg_range` `0x10010cbd0` and `get_sreg_range_num` (the container copied in F157); `get_sp_delta` `0x100256dc0` / `get_spd` `0x100256e20` (stack-pointer delta helpers, F128); `get_sourcefile` `0x10007ca90` / `get_source_linnum` `0x10007c9a0` (the source-file mapping of F115); `get_spoiled_reg` `0x1000be680` (spoiled-register query used by the jump-table checks, F153); `get_srclang_parser_internal` `0x1002b4180` (the parser registry accessor of F186); `get_snippet_api` `0x100181810`; `get_special_folder` `0x1003b6730` (Windows known-folder lookup, companion of F67's resource dirs).

### F212. Ten more `ida.dll` exports: twenty-fourth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): `get_strid` `0x10007cb00` (3,151 bytes - the string-literal id at an address, F108 family), `get_stroff0` `0x10007cb20` (struct-offset computation for operand 0, F151 family), the string-list accessors `get_strlist_api` `0x1002e7710`, `get_strlist_item` `0x1002e7740`, `get_strlist_options` `0x1002e77e0`, `get_strlist_qty` `0x1002e7800` (the strings window's backing list, F159), `get_std_dirtree` `0x100112250` (the standard dirtree accessor, F170), `get_sreg_ranges_qty` `0x10010ccd0` (F157), `get_stkarg_area_info` `0x10028f0f0` (stack-argument area description, F151) and `get_stock_tinfo` `0x1000e1ce0` (the built-in type table of F174).

### F213. Ten more `ida.dll` exports: twenty-fifth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the type-detail accessors `get_tinfo_attr` `0x1000e1d00`, `get_tinfo_attrs` `0x1000e1d30` (7,294 bytes - enumerates all attributes of a `tinfo_t`), `get_tinfo_details` `0x1000e1d50`, `get_tinfo_by_flags` `0x100271160` and `get_tinfo_by_edm_name` `0x100200500` (type lookup by name in the EDM, F60/F196); the tid accessors `get_tid_name` `0x1002004c0` / `get_tid_ordinal` `0x1002004e0` (type-id name/ordinal); `get_stroff1` `0x10007cb40` / `get_stroff_path` `0x10007cb70` (struct-offset for operand 1 and the full path, F212 family); `get_struct_operand` `0x1000978d0` (operand describing a struct field).

### F214. Ten more `ida.dll` exports: twenty-sixth `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the type accessors `get_tinfo_from_tlc` `0x100126d10`, `get_tinfo_pdata` `0x1000e1e00` (4,962 bytes - target-specific type data), `get_tinfo_property4` `0x1000e1e60`, `get_tinfo_size` `0x1000e1ea0`, `get_tinfo_tid` `0x1000e1ec0` (4,603 bytes - canonically resolves a type to its type id, F60/F103), `get_type_by_tid` `0x100200520` and `get_type_ordinal` `0x100285750`; the EDM name resolvers `get_udm_by_fullname` `0x100200540` (4,185 bytes) / `get_udm_by_tid` `0x100200560`; `get_tryblks` `0x1002accc0` (the try-block records written by F115's `add_tryblk`).

### F215. Ten more `ida.dll` exports: twenty-seventh `get_*` batch
Decompiled from the saved project (`dll_get_*.c`): the undo/redo accessors `get_undo_info` `0x10010ec30` (3,350 bytes - the journal state behind F152's `cancel_undo_point`), `get_undo_action_label` `0x10010ebf0`, `get_undo_param` `0x10010ec50`, `get_undo_state` `0x10010ecd0`; `get_user_idadir` `0x1003b6840` (the per-user settings dir used by F67/F72); `get_utf8_char` `0x1003b2f10` (UTF-8 decoding, companion of F156's `convert_encoding`); the vault accessors `get_vault_server` `0x101957810`, `get_vault_filesys` `0x10194c990`, `get_vault_filter_explanations` `0x10194ebe0` (the credential-vault layer of F51/F78); and `get_vftable_ea` `0x100184b80` (C++ vftable detection, the `$ vftables` record of F53/F86).

### F216. Ten more `ida.dll` exports: twenty-eighth `get_*` batch
Decompiled from the saved project (`dll_*.c`): the memory-read family `get_wide_byte` `0x10007cba0`, `get_wide_word` `0x10007cc20`, `get_wide_dword` `0x10007cbd0`, `get_wide_value` `0x10007cbf0`, `get_word` `0x10007cc40` (the "wide" variants mask a byte with the metadata flags, F44/F193 family); `get_zero_ranges` `0x10007cc60` (ranges of zero bytes); `get_xrefpos` `0x1001e7660` (position of an xref in the operand); `get_vftable_ordinal` `0x100184ba0` (F215 family); `get_view_options` `0x1001e2510`; `getn_fchunk` `0x1002241b0` (indexed chunk access, F90 family).

### F217. Ten more `ida.dll` exports: indexed accessors and type guessing
Decompiled from the saved project (`dll_*.c`): the index-based (`getn_`) accessors `getn_func` `0x1002241d0` (F90), `getn_hidden_range` `0x10007cd40` (F115), `getn_selector` `0x1000845c0` / `getn_sreg_range` `0x10010cd10` (F95/F157), `getnseg` `0x100084610` and `getseg` `0x100084630` (segment by number/by address); `guess_func_cc` `0x10028f160` (7,475 bytes - infers a calling convention) and `guess_tinfo` `0x1002711a0` (5,220 bytes - infers a type for an item, F103 family); `h2ti` `0x10023eef0` (helper-address to type-info) and `handle_fixups_in_macro` `0x10009dfe0` (applies fixups inside a macro expansion, F113 family).

### F218. Ten more `ida.dll` exports: the hexplace_t methods and has_* predicates
Decompiled from the saved project (`dll_*.c`): the `hexplace_t` location methods exported by the engine - `hexplace_t__adjust` `0x10011dd60`, `hexplace_t__beginning` `0x10011de30`, `hexplace_t__clone` `0x10011dee0`, `hexplace_t__compare` `0x10004a190` (the `compare2` export aliases the same address), `hexplace_t__copyfrom` `0x10011df40`, `hexplace_t__deserialize` `0x10011df60`. These are the concrete overrides of the place interface whose default stubs were seen in F64 ("treating indirect jump as call" at one shared address). Also `has_backup_metadata` `0x100380740` (F150 family), `has_external_refs` `0x1000b5090` (xrefs leaving the database, F119) and `has_insn_feature` `0x1000be750` (instruction feature bits).

### F219. Ten more `ida.dll` exports: second hexplace_t batch
Decompiled from the saved project (`dll_*.c`): more `hexplace_t` methods - `hexplace_t__ea2str` `0x10011e070` (2,042 bytes - renders the location as text), `hexplace_t__ending` `0x10011e1e0`, `hexplace_t__enter` `0x10004a660`, `hexplace_t__equals` `0x10004a670`, `hexplace_t__generate` `0x10011e240`, `hexplace_t__id` `0x10011f790`, `hexplace_t__leave` `0x10004bc60`, `hexplace_t__name` `0x10011f840`, `hexplace_t__next` `0x10011f850`; plus `has_jump_or_flow_xref` `0x1000af610` (F218's `has_external_refs` companion). With F218 this covers 16 of the hexplace_t interface methods exported by the engine.

### F220. Ten more `ida.dll` exports: third hexplace_t batch and event hooks
Decompiled from the saved project (`dll_*.c`): `hexplace_t__out_one_item` `0x10011faa0`, `hexplace_t__prev` `0x10011f8f0`, `hexplace_t__print` `0x10011f970`, `hexplace_t__rebase` `0x10004bf20`, `hexplace_t__serialize` `0x10011f9f0`, `hexplace_t__toea` `0x10004c1c0` (the `touval` export aliases `toea`); `hide_name` `0x100097970`; `hook_event_listener` `0x1000e4f20` (2,302 bytes - the engine's event hook used by every plugin init in this report, e.g. F39/F84/F105); `hit_counter_timer` resolves to the `_guard_check_icall` thunk. With F218/F219, 22 of the hexplace_t methods are covered.

### F221. Ten more `ida.dll` exports: HTTP, notifications and the idaplace_t methods
Decompiled from the saved project (`dll_*.c`): the HTTP client `http_request` `0x10193a230` (**24,695 bytes** - one of the largest functions in the report, the network layer behind the server/license traffic of F51/F210) and `http_get_file` `0x101939cd0` (10,658 bytes); `hook_to_notification_point` `0x1000e50a0` (the notification hook companion of F220's `hook_event_listener`); `hvui_get_idaexe_path` `0x10194ebf0` (locating the ida.exe that hosts the UI, cf. F1's callui bridge); the `idaplace_t` location methods `idaplace_t__adjust` `0x1000a54b0`, `idaplace_t__beginning` `0x1000a54d0`, `idaplace_t__clone` `0x1000a54e0`, `idaplace_t__compare` `0x1000a5530`, `idaplace_t__copyfrom` `0x1000a5550` (the second place class after hexplace_t, F8/F218). `ida_checkmem` resolves to the `_guard_check_icall` thunk.

### F85. The Swift plugin `plugins\swift.dll`
Descriptor at `0x180022000`: version 900, flags `0x1`, name "Swift", init `0x180002110`
(`evidence\swift-plugin-struct.txt`). Like `objc.dll` (F54), the init is **processor-gated**:
it proceeds only when the processor property (`func_0x000180015c25(5)`) is `0x19`, `0x12` or `0xb`
(Apple-target processor families), otherwise it returns 0. On a matching processor it allocates a
0x1f0-byte object and constructs it with `FUN_180002bd0`. Swift demangling support is shipped
separately as `libSwiftDemangle.dll` (0.4 MB).

### F86. Initializer functions for the named database records
Every `"$ …"` netnode name found in the real `.i64` (F53) was located in `ida.dll`, and its
incoming references were resolved in the fully analyzed import (48 of 62 names found; 47 have
xrefs from 71 distinct functions; the mapping is saved as
`evidence\netnode-name-initializers.json`). The condensed name → initializer-function table
(`evidence\netnode-init-summary.txt`) shows how the database's record families are created:

```
$ original user                  -> FUN_10003a0d0
$ PE header                      -> FUN_1000589d0
$ hidden_ranges                  -> FUN_1000701c0
$ sourcefiles                    -> FUN_1000702a0
$ segstrings                     -> FUN_10007fd20
$ fixups, $ refinfo handlers      -> FUN_100099f10
$ seen data formats/types       -> FUN_1000a6810
$ Auto, $ auto tail parents,
  $ auto type callees,
  $ hindering addrs,
  $ postponed lastinsn           -> FUN_1000ed7d0
$ Auto ready, $ stkargs propagated -> FUN_1000eeda0
$ curlocs                        -> FUN_1000fc770
$ srareas                        -> FUN_100105e60
$ dirtree/tinfos                 -> FUN_10010eec0
$ dirtree/funcs                  -> FUN_10010f010
$ dirtree/names                  -> FUN_10010f140
$ dirtree/imports                -> FUN_10010f250
$ dirtree/bpts                   -> FUN_10010f9d0
$ ignore micro                   -> FUN_100127da0
$ nmSerEA, $ nmSerN              -> FUN_100131fa0 (also bound into db_info slots by F83)
$ vftables                       -> FUN_1001844b0
$ debugger application,
  $ upgrade 700                  -> FUN_1001dcd70
```

So each record family of the `.i64` is opened by a dedicated initializer, and several
initializers group related nodes (e.g. the five auto-analysis nodes, or the five dirtree nodes).
Fifteen names of the 62 were not found as literal strings in this `ida.dll` image (they may be
built at runtime from prefixes). All 71 referencing functions have now been decompiled and are
retained in `ida-re\evidence\netnode-init-*.c`.

### F51. Vault credential initialization - `vcred_init` @ `0x100374680`
1,863 instructions. Reading it with its referenced strings resolved from the image
(`evidence\vcred-strings.txt`) shows it initializes IDA's **credential vault** settings, not a
license parser:
- Registry root name `"hvui"`; if the current registry name differs it is (re)set with
  `set_registry_name("hvui")`.
- It reads `VaultCredentials` from the `Default` key and parses the stored string with
  `FUN_100373e90` into a credential struct (`param_1+8..+0x38` fields swapped in), then derives
  per-site subkeys (`FUN_100373610`) and reads `DefaultSite`, `UseProxy`, `Proxy` and
  `VaultStoreCredentials` values (`reg_str_get` / `reg_int_op`), mapping them to flag bits
  `0x400` and `0x200` at `param_1+0xa8`.
- Fallback to environment: `VAULT_HOST`, `VAULT_USER`, `VAULT_PASS`, `VAULT_SITE`, `VAULT_PROXY`
  (stored at `+8`, `+0x28`, `+0x40`, `+0xb0` and the proxy field), plus `http_proxy` handling that
  splits on `http://` and rejoins with `https://` - i.e. proxy URLs are normalized to TLS.

So IDA carries a HashiCorp-Vault-style credential store (`hvui` registry + `VAULT_*`
environment), used for authenticated services such as the license server or IDA Teams.

### F52. The merge-handler table - `merge_handler_init` @ `0x100129720`
1,126 instructions. It walks the descriptor at `param_1+8` with `count = *(int *)(desc+0x1c)`, and
for each index calls the caller-supplied factory `param_2(param_1, desc, *(uint *)(desc + 0x10 +
i*4))`, storing the returned handler pointers in an array at `param_1+0x38` and giving each
handler its index at `+0xc`. This is the per-record-type handler table used when merging two IDA
databases: each netnode record type gets a handler identified by an index from a type table in
the descriptor.

## 5. Import statistics of ida.exe

1,061 imports from `IDA.DLL` by prefix: `get_` 235, `q` 80, `set_` 64, `del_` 23, `add_` 15,
other 644. The engine DLL also imports networking/crypto stacks: `WS2_32.dll` (30:
`getaddrinfo`, `bind`, `listen`, â€¦), `WININET.dll` (14: `InternetOpenA`, `HttpSendRequestA`, â€¦),
`Secur32.dll` (9: `InitializeSecurityContextA`, `EncryptMessage`, â€¦), `CRYPT32.dll` (6 certificate
verification functions), `ntdll.dll` (`RtlCaptureContext`, `RtlGetLastNtStatus`). These support
license-server/activation traffic and TLS.

## 6. Coverage, limits and unknowns

- **Covered**: `ida.exe` fully imported and analyzed (17,896 procedures); ~20 functions decompiled;
- **Measured coverage delta** (`ida.dll`, re-measured after swarm waves 2-4 with
  `tools\coverage_now.py`, output in `evidence\coverage-now.txt`): of the 1,897 exports, **278 are
  now covered** by a `dll-decomp` file name (201) or a report mention (273), union 278, and
  **1,619 remain** - the honest ratio behind the "partial" limits below.
- **Measured module inventory** (subagent-measured): **69 DLLs** ship with IDA (51 in `plugins\`,
  18 top-level); **15 are covered** by an F-number (dbg, hexx64, hexarm, hexmips, hexppc,
  idapython3, dwarf, pdb, xref_graph, objc, golang, swift, xnu_user, ida32, plus `ida.dll`
  engine-wide), and **54 are not**. Largest uncovered: libclang 50.49 MB, hexv850 32.70,
  hexrv 32.65, hexarc 32.56, libz3 16.52 (third-party libraries included), then Qt6, clp64,
  idalib 1.28, and the remaining debugger/processor stubs. Of `ida32.dll`'s 1,896 exports, 278 have evidence or a report mention and 1,618 do not. Ten core exports were directly compared with `ida.dll` (F42, F124, F132). `idalib.dll` is fully covered (F121).  `ida.dll` inventoried (headers, imports, 1,897 exports, 910,677 raw strings) and **seventeen
  exported functions decompiled** (`get_license_manager`, `new_license_manager`,
  `get_borrowed_license`, `visit_borrowed_licenses`, `init_plugins`, `term_plugins`,
  `get_plugins`, `find_plugin`, `invoke_plugin`, `run_plugin`, `plugin_name_from_path_or_name`,
  `build_loaders_list`, `get_loader_name`, `get_loader_name_from_dll`, `vloader_failure`,
  `get_hexdsp`, `set_processor_type` (F80), plus the netnode layer `netnode_check`, `netnode_start`,
  `netnode_next`, `netnode_supset`, `netnode_qsupstr`, `netnode_hashset`, `netnode_kill`, `netnode_exist`, `netnode_get_name`, `netnode_rename`, `netnode_copy`, `get_debugger_plugins`, `free_debug_event`, `process_zipfile`, `get_problem`, `forget_problem`, `get_problem_desc`, `get_problem_name`, `netnode_valstr`, `netnode_qvalstr`, `netnode_altval`, `netnode_supstr`, `vcred_load_site`, `vcred_do_load_password`, `vcred_do_load_proxy_password`, `lcred_process_switch`, `getinf_buf`, `setinf_buf`, `getinf_str`, `get_merging_database_title`, `netnode_blobsize`, `netnode_getblob`, `netnode_hashfirst`, `netnode_hashstr`, plus the xref-resolved `FUN_1015f2b10` (string-window index) and `FUN_100001960` (trusted-IDB mutex), `FUN_100206d30` (db_info netnode-slot initializer), `flush_buffers`, the
  B-tree helpers `FUN_101608c50`/`FUN_101609580`, `find_extlang`, `install_extlang`, `select_extlang`, `process_config_directive`, `vcred_init`, `merge_handler_init`, `init_kernel`, `dto_init`, `term_kernel`, `term_database`, `get_current_extlang`, `remove_extlang`, `for_all_extlangs`, `load_til`, `load_til_header`, `get_idati`, `dirtree_get_id`, `dirtree_set_id`, `dbg_load_exceptions`, `launch_process`, `pipe_process`, `term_process`, `setup_graph_subsystem`, `navstack_t_init`, `lochist_t_init`, `is_trusted_idb`, `pack_idcobj_to_idb`, `unpack_idcobj_from_idb`, `set_hexdsp`, `vshow_hex`, `vshow_hex_file`, `hexplace_t__makeplace`, `get_ida_subdirs`, `get_idp_name`, `get_ph`, `get_ash`, `get_eah`, `netnode_lower_bound`, `netnode_charval`, `netnode_supval`, `add_func_ex`, `get_func`, `reanalyze_function`, `del_func`, `set_func_end`, `set_func_cmt`, `set_func_name_if_jumpfunc`, `func_does_return`, `dbg_save_exceptions`, `copy_debug_event`, `qgetenv`, `qexit`, `get_ea_name`, `set_name`, `validate_name`, `add_segm_ex`, `get_segm_name`, `get_segm_by_name`, `del_segm`, `process_archive`, `process_zipfile_entry`, `process_zip_linput`, and `FUN_180004210` (IDAPython executor in `idapython3.dll`), `plan_and_wait`, `auto_cancel`, `auto_wait`, `auto_mark_range`, `calc_crc32`, `calc_file_crc32`, `sha256_update`, `sha256_final`, `MD5Update`, `FUN_10025ca90` (checksum writer), `add_entry`, `get_entry`, `get_entry_name`, `get_entry_ordinal`, `bin_search`, `find_binary`, `find_code`, `find_data`, `get_tinfo`, `set_tinfo`, `print_type`, `parse_decl`, `hexppc.dll` gate `FUN_180227590`, plus hexarc/hexrv/hexv850 gates, `FUN_10008a540` (serial allocator), plus the F127 function/type accessors F128 record creators, , the F129 plugin helpers , the F130 plugin helpers , the F131 plugin batch and F133 db writer/upgrade executor, F135 iteration/type-name accessors, F137 filesystem/dirtree helpers, F138 remaining plugin DLLs, F139 support libraries, F141 crypto/encoding utilities, F142 append helpers, F143 type-application helpers, F144 analysis-queue helpers, F145 parser/TIL/utility helpers, F146 alignment/address conversion, F147 bookmarks/bit helpers, F148 formatting/name builders, F149 calculators/builders, F150 metadata/geometry calculators, F151 thunk/switch/vararg/IDC dispatch, F152 config/database mutations, F153 jump-table/type choosers, F154 CLI option parser, F155 metadata/highlighting helpers, F156 IDC compiler/type comparison, F157 data creation/copies/merge handlers, F158 object factories, F159 merge diff sources/flowchart factories, F160 compressed input sources/switch tables, F161 declaration compiler/debugger regions, F162 decoding/declaration helpers, F163 worker batch, F164 deletion APIs, F165 second deletion batch, F166 third deletion batch, F167 fourth deletion batch, F168 demangling/deserialization, F169 diff/dirtree operations, F170 dirtree filesystem API, F171 dirtree mutation API, F172 dirtree resolution/dto-inf copies, F173 concurrency/pipes, F174 hexx64 registration internals, F175 setters/serializers, F176 netnode write/index accessors, F177 ida32 netnode comparisons, F178 ea/node conversion and arithmetic, and `dbg.dll` callbacks `FUN_180008c90`/`FUN_180001810`, and `xnu_user.dll` init `FUN_1800011a0` and the segment core `FUN_10020c1b0`, `create_strlit`, `get_str_type`, `get_strlit_contents`, `get_opinfo`, `get_switch_info`, `get_jumptable_info`, `create_nodeval_merge_handler`, `create_std_modmerge_handlers`, `create_nodeval_merge_handlers`, `is_dbgmem_valid`, `invalidate_dbgmem_config`, `invalidate_dbgmem_contents`, `dbg_get_input_path`, `dirtree_find_entry`, `dirtree_get_entry_attrs`, `dirtree_get_entry_name`, `get_refinfo`, `get_item_refinfo`, `get_refinfo_descs`, `add_byte`, `add_word`, `add_dword`, `add_qword`, `add_tryblk`, `add_hidden_range`, `add_sourcefile`, `add_regvar`, `gdb_user.dll` init `FUN_1800011e0` and `dalvik_user.dll` init `FUN_1800010b0`, `win32_user.dll` init `0x180001310`, `windbg_user.dll` init `0x180001330`, and `eh34.dll` init `FUN_180051800`, `add_dref`, `add_cref`, `add_mapping`, `add_encoding`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`, `get_dbctx_id`, `switch_dbctx`, `idbattrs_need_merging`, `sha256_init`, `is_database_flag`, `set_database_flag`, `is_miniidb`, `idb_utf8`, `get_idainfo_by_type`, `get_idainfo_by_udm`, `is_database_busy`, `is_database_ext`, `load_ids_module`, `load_dirtree`, `get_idc_filename`, `get_idp_descs`, `get_merge_handlers`, `merge_handler_ctr`, `build_snapshot_tree`,
  `init_database`, `validate_idb`, `get_db_byte`, `load_binary_file`, `load_nonbinary_file`,
  `save_database`, `upload_idb`,
  `getinf`, `setinf`, `getinf_flag`, `setinf_flag`, plus the internal drivers
  `FUN_10025a500`/`FUN_10025afe0`, plus the page-read chain
  `FUN_101607990`/`FUN_101607920`/`FUN_10160c510`/`FUN_10160c560`/`FUN_10160e9e0`, the key
  comparators `FUN_101613050`/`FUN_101612ea0`, and the database writer `FUN_1002081e0`; the complete
  100-entry info-record field catalog (`evidence\inf-field-table.txt`));
  the `plugins\dbg.dll` plugin descriptor; the
  `plugins\hexx64.dll` and `plugins\hexarm.dll` decompiler descriptors and their
  init â†’ license/support-gate chains (proven to be shared code), the `plugins\idapython3.dll`
  descriptor and its init/run functions; `ida32.dll` (2 functions, compared with `ida.dll`);
  module
  layout of the install.
- **Not covered**: the remaining ~1,850 `ida.dll` exports were not
  analyzed function by function, and `ida32.dll` is covered by eighteen compared functions; of the `plugins\` DLLs only `dbg.dll` (descriptor + init),
  `hexx64.dll`/`hexarm.dll`/`hexmips.dll` (descriptor + license-gate chain), `idapython3.dll`
  (descriptor + init/run) and `dwarf.dll` (descriptor + init), `pdb.dll` (descriptor + init) and `xref_graph.dll` (descriptor + init) and `objc.dll` (descriptor + init) and `golang.dll` (descriptor + init) and `swift.dll` (descriptor + init) were examined (the other
  `hex*.dll` decompilers and debugger backends
  remain open, and the `.idb`/`.i64` database format was
  covered at header level (F33), netnode API and page/slot structure (F28â€“F31), with the
  complete info-record catalog (F35), the page read path (F36) and the front-coded record
  encoding (F37), but not its checksums or any whole-file compression). The
  `ida.dll` functions above were decompiled without Ghidra auto-analysis
  (`-noanalysis` import), so call-target names are unresolved where imports were not followed and
  cross-references are weaker than in the analyzed `ida.exe`; interpretations marked "inferred"
  are from code shape, not verified by renaming or runtime observation.
- The binaries reference a PDB (`ida.pdb`, GUID `dd549fe9-21a5-f835-b845-d542c8f13621`, age 1) that is
  **not shipped**, so all function names except imports/exports are Ghidra-generated (`FUN_â€¦`).
  Symbolic names used above (`graph_viewer_t`, `place_t` variants, `AboutDialog`) come from RTTI-style
  strings and vftable assignments in the code, not from a symbol table.
- String counts differ between engines/versions (REA/Ghidra 12.2: 14,135; Ghidra 12.1.4 session:
  12,112) because they count *defined* string data; this is inventory variance, not a contradiction.
- Ghidra 12.2 carries a known jump-table defect (`ghidra-9996`) noted in the REA limitations; it
  affects switch statements in some shapes, so branch targets of switch-heavy functions should be
  treated with care.
- Pseudocode shown is Ghidra's decompiler output, not IDA's original source.

## 7. Next probes

1. Continue the `ida.dll` deep-dive from the existing `ghidra-dll-project`: decompile
   `find_plugin`, `invoke_plugin`, `get_plugins`, `term_plugins`, `get_borrowed_license`,
   `visit_borrowed_licenses`, `get_loader_name_from_dll`, `set_processor_type` and
   `plugin_name_from_path_or_name`.
2. Re-attempt the REA analyze of `ida.dll` (the Ghidra checkpoint failure may be transient), or
   disable the packed-database cache, to get Evidence-backed records for the DLL.
3. Analyze `plugins\hex*64.dll` for the decompiler internals (per-architecture modules).
4. Analyze `plugins\dbg.dll` and `plugins\dwarf.dll` for the debugger and DWARF subsystems.
5. Compare `ida.exe` across IDA versions for UI-level diffs.

## 8. Sources

Local: `C:\Program Files\IDA Professional 9.3\ida.exe`, `ida.dll`, `ida32.dll`, `clp64.dll`,
`libz3.dll`, `libclang.dll`, `plugins\dbg.dll`, `plugins\hexx64.dll`, `plugins\hex*.dll`;
`C:\tools\ghidra_12.1.4_PUBLIC`, `C:\tools\ghidra_12.2_PUBLIC`.
Evidence files: `C:\Users\palaa\code\ida-re\evidence\` (`ida-exe-pe.txt`, `ida-dll-pe.txt`,
`gmcp-*.c`, `decoded\*.dec.c`, `rea-*.json/.txt`).
Tools: REA 7.2.0 (`npx rea-agents@latest`), Ghidra 12.2 + 12.1.4, GhidraMCP, pefile.

### F222. Ten more `ida.dll` exports: second idaplace_t batch
Decompiled from the saved project (`dll_idaplace_t__*.c`): more `idaplace_t` methods - `compare2` (aliases `compare`), `deserialize` `0x1000a5560`, `ending` `0x1000a5620`, `enter` `0x1000a5630`, `equals` `0x1000a5760`, `generate` `0x1000a5790`, `id` `0x1000a5980`, `leave` `0x1000a5990`, `makeplace` `0x1000a5a30`, `name` `0x1000a5a80`. The `idaplace_t` interface (address-based place class) is now covered alongside `hexplace_t` (F8/F218-F220).

### F223. Nine more `ida.dll` exports: third idaplace_t batch and IDC value getters
Decompiled from the saved project: `idaplace_t__next` `0x1000a5a90`, `prev` `0x1000a5ab0`, `print` `0x1000a5ad0`, `rebase` `0x1000a5ba0`, `serialize` `0x1000a5c10`, `toea` `0x100095900` (the `touval` export aliases `toea`); IDC value getters `idcv_float` `0x100346ae0`, `idcv_int64` `0x100346be0` (F157 family). The `idaplace_t` interface is covered end to end.

### F224. Nine more `ida.dll` exports: IDC value getters and IDT accessors
Decompiled from the saved project: `idcv_long` `0x100346ce0`, `idcv_num` `0x100346df0`, `idcv_object` `0x100346f70`, `idcv_string` `0x100346ff0` (F157/F223 family); IDT accessors `idt_count_entries` `0x100127380`, `idt_format_error` `0x10030ddc0`, `idt_get_by_ordinal` `0x10030de50`, `idt_get_initial` `0x10030de80`, `idt_get_next` `0x10030de90` - the reader side of `idt_open` used by F71 and F153.

### F225. Nine more `ida.dll` exports: TIL indexer and IEEE conversion
Decompiled from the saved project: the type-library indexer `indexer_get_subindex` `0x100150820`, `indexer_is_enabled` `0x100150890`, `indexer_match` `0x1001508c0`, `indexer_match_all` `0x100150990`, `indexer_match_all_async` `0x1001509c0`, `indexer_register_subindex` `0x100150ae0` (indexes type names across loaded TILs, F60/F190); `idt_open` `0x10030dea0`; and the floating-point conversions `ieee2cpu` `0x1001f3140`, `ieee_realcvt` `0x1000be7a0` (counterpart of F157's `cpu2ieee`).

### F226. Nine more `ida.dll` exports: instruction-level record creators
Decompiled from the saved project: `insn_add_cref` `0x1000b5190`, `insn_add_dref` `0x1000b51f0`, `insn_add_off_drefs` `0x1000b5370` (xref creation from a decoded instruction, F119); `insn_create_op_data` `0x1000be820`, `insn_create_stkvar` `0x1000be9a0`, `insn_get_next_byte` `0x1000be9d0`; `indexer_unregister_subindex` `0x100150b90`; `inform_idc_about_debthread` `0x10004c250`; `init_plain_idati` `0x100271540` (plain type-info base used before a TIL loads, F60).

### F227. Nine more `ida.dll` exports: installation hooks and caches
Decompiled from the saved project: `install_srclang_parser` `0x1002b4210` (F186/F211), `install_custom_argloc` `0x100260f60` (F151), `install_user_defined_prefix` `0x100051ef0`, `internal_register_place_class` `0x100103d20` (registers a `place_t` subclass - F8/F64/F218/F222); `insn_get_next_dword` `0x1000bea20`, `insn_get_next_word` `0x1000beaa0`, `insn_get_next_qword` `0x1000bea60`; `invalidate_cache_for_tlc` `0x100126dd0` (F158) and `invalidate_regfinder_cache` `0x101603de0` (F186's register-value cache).

### F228. Nine more `ida.dll` exports: predicates and cache invalidation
Decompiled from the saved project: `is_align_insn` `0x1000f1bb0`, `is_auto_enabled` `0x1000f1c90` (F144), `is_basic_block_end` `0x10024bb30` (F155), `is_bnot` `0x10007cda0`, `is_attached_custom_data_format` `0x1000a99a0` (F146), `is_c_keyword` `0x10035c410` (F161); `invoke_callbacks` `0x1000e5220` (the callback dispatch behind F220/F221), `invalidate_visea_cache` `0x10007cd60`, `invalidate_regfinder_xrefs_cache` `0x101603e80`.

### F229. Nine more `ida.dll` exports: instruction, character and debugger predicates
Decompiled from the saved project: `is_call_insn` `0x1001e7750`, `is_char` `0x10007cdd0`, `is_cp_graphical` `0x100425110` (F150), `is_custfmt` `0x10007ce80` (F146), `is_defarg` `0x10007cf30`, `is_debugger_memory` `0x1000c0b00`, `is_debugger_on` `0x1000c0b80` (F111), `is_diff_merge_mode` `0x100131ba0` (F107/F110), `is_ea_tryblks` `0x1002acce0` (F115/F214).

### F230. Nine more `ida.dll` exports: operand and function predicates
Decompiled from the saved project: `is_enum` `0x10007cf50`, `is_fltnum` `0x10007d000`, `is_invsign` `0x10007d1b0`, `is_forced_operand` `0x10007d0b0` (F200), `is_ident` `0x1000979f0` (the consumer of F94's `validate_name`), `is_func_locked` `0x1002241f0`, `is_indirect_jump_insn` `0x100224220`, `is_in_nlist` `0x100141490` (F206), `is_get_nlist_demangled_name_supported` `0x10004bf30` (F205).

### F231. Nine more `ida.dll` exports: address-state and operand predicates
Decompiled from the saved project: `is_loaded` `0x10007d1e0`, `is_mapped` `0x10007d460`, `is_manual` `0x10007d3b0`, `is_manual_insn` `0x1001e7790` (F204), `is_lzero` `0x10007d210` (F155), `is_numop` `0x10007d4c0`, `is_numop0` `0x10007d4e0`, `is_name_defined_locally` `0x100097b20` (F94), `is_main_thread` `0x1003b97c0` (F93).

### F232. Nine more `ida.dll` exports: operand, name and planning predicates
Decompiled from the saved project: `is_numop1` `0x10007d500`, `is_off` `0x10007d520` (the offset test used by F113's `get_item_refinfo`), `is_ordinal_name` `0x100261020`, `is_public_name` `0x100097b60` (F94), `is_planned_ea` `0x1000f1cd0`, `is_planned_proc` `0x1000f1d10` (F98/F144), `is_problem_present` `0x10011d570` (F76), `is_refresh_requested` `0x100285770`, `is_ret_insn` `0x100097b80`.

### F233. Nine more `ida.dll` exports: segment, stack and operand-state predicates
Decompiled from the saved project: `is_seg` `0x10007d5d0`, `is_segm_locked` `0x1000846b0`, `is_spec_ea` `0x1000846e0`, `is_spec_segm` `0x100084740` (used by F180's `apply_named_type`), `is_special_frame_member` `0x100256e50` (F128), `is_stkvar` `0x10007d680`, `is_stroff` `0x10007d730` (F212), `is_suspop` `0x10007d7e0`, `is_type_choosable` `0x100200660`.

### F234. Nine more `ida.dll` exports: name/encoding validity and text helpers
Decompiled from the saved project: `is_uname` `0x100097ba0` (F94), `is_valid_cp` `0x100097cd0`, `is_valid_typename` `0x100097e50` (F60), `is_valid_utf8` `0x1003b3080` (F215), `is_varsize_item` `0x10007d810` (F114), `is_weak_name` `0x100098130`, `iterate_func_chunks` `0x100224270` (F90), `itext` `0x10005d250` (F191), `jvalue_t_clear` `0x100362e60` (companion of F175's `serialize_json`).

### F235. Nine more `ida.dll` exports: lexer internals and JSON helpers
Decompiled from the saved project: the IDC/declaration lexer - `lex_get_token` `0x10035c5b0`, `lex_get_file_line` `0x10035c540`, `lex_define_macro` `0x10035c480`, `lex_enum_macros` `0x10035c4a0` (created by F158's `create_lexer`, used by F156's `compile_idc_text`); `l_compare2` `0x100138b10`, `l_equals` `0x100138b80` (F222 family), `leading_zero_important` `0x10007d840` (F155), `last_idcv_attr` `0x1003471a0` (F157), `jvalue_t_copy` `0x100362ff0` (F234).

### F236. Nine more `ida.dll` exports: lexer file/macro API and line arrays
Decompiled from the saved project: `lex_init_file` `0x10035c680`, `lex_term_file` `0x10035cbf0`, `lex_set_options` `0x10035cbe0`, `lex_print_token` `0x10035c8b0`, `lex_undefine_macro` `0x10035cc00` (completing the F235 lexer model); `lexcompare_tinfo` `0x1000e21e0` (F60/F156); the line-array container `linearray_t_ctr` `0x100138c10`, `linearray_t_beginning` `0x100138be0`, `linearray_t_copy_from` `0x100138c00` (the listing's line buffer, F191).

### F237. Nine more `ida.dll` exports: line-array navigation and misc
Decompiled from the saved project: more `linearray_t` methods - `linearray_t_down` `0x100138c30`, `linearray_t_up` `0x100138ce0`, `linearray_t_ending` `0x100138c70`, `linearray_t_set_place` `0x100138c90`, `linearray_t_dtr` `0x100138c40` (F236); `llong_scan` `0x1003b3b30` (F152 family) and `load_core_module` `0x1002fc610` (F47's plugin loader). `lochist_entry_t_serialize` resolves to the `_guard_check_icall` thunk and `lochist_t_back` to the shared default stub `0x1000b8570` documented in F64.

### F238. lochist_t interface: shared default stubs (guard-check thunk, stub 0x1000b8570 per F64, is_control_tty 0x100049680).
### F239. More coordinates: locks, log2 and converter lookup - lock_dbgmem_config 0x1000c0ba0, lock_func_range 0x1002242a0, lock_segm 0x100084760 (write-locks for the debug-memory, function and segment containers), log2ceil 0x1003b7940, log2floor 0x1003b79f0 (integer log2 helpers), lookup_loc_converter 0x100103e30 (location converter registry, F64/F72); three more lochist_t names alias the shared stubs of F238.
### F240. Merge-site (lsite) operations and linput makers - lsite_collect_files 0x10194cb10, lsite_create_merge_actor 0x101944a20, lsite_launch_ida_for_cvt64 0x101944af0, lsite_perform_diff 0x101944b00 (the IDA Teams merge-site layer; launch_ida_for_cvt64 is the 32-to-64-bit conversion launcher behind F140's is_cvt64 path), make_linput 0x1003bf1d0, lread 0x10025e5f0, lreadbytes 0x1003bf150 (layered-input read primitives, F96), lower_type 0x10028f180 (type lowering, F60 family), make_name_auto 0x100098150 (auto-name generation, F94).
### F241. Name-visibility setters and jump-table markers - make_name_non_public 0x100098170, make_name_non_weak 0x1000981d0, make_name_user 0x1000982b0, make_name_weak 0x1000982d0 (the name-kind setters behind F94/F231's predicates and F163's public-name path), make_script_ns 0x1003c67b0 (script namespace), map_code_ea 0x1000beae0 (maps an ea through the address mappings of F119), mark_builtin_widgets 0x100285900, mark_switch_insns_jpt 0x1001485c0, match_jpt 0x1001485e0 (jump-table matching, F151/F153).
### F242. Segment moves, metadata visitor and journal check - move_segm_start 0x10020ed90, move_segm_strerror 0x100212050 (moving segments; strerror formats move failures), merge_handler_perform_diff 0x100131ce0 (the diff executor of F73/F110; the dump_merge_results name aliases the guard-check thunk), metadata_visitor_t__visit 0x100399a00 (the visitor over metadata records, F143/F150/F182 family), move_idcv 0x100347230 (IDC value move, F157), move_privrange 0x100138720 (the private address range of F32's inf fields), memrev 0x1003afe80 (reverses a byte buffer), must_journal 0x10010ed00 (asks whether the undo journal is required - used by F126/F128's serial allocator and record creators).
### F243. Navigation stack API - navstack_entry_t_deserialize 0x100103ed0, navstack_entry_t_serialize 0x100103f10 (place entry serialization, F222/F223 family), navstack_t_deregister_live 0x100103f20, navstack_t_get_all_current 0x100103f90, navstack_t_get_current 0x100103fb0, navstack_t_get_stack_entry 0x100103fe0, navstack_t_perform_move 0x1001040a0, navstack_t_set_current 0x100104150, navstack_t_set_stack_entry 0x100104170 (the navigation-history stack behind F64/F238 and the NavStack UI; navstack_t_init was F64).
### F244. Navstack stack API and netnode alt-value maintenance - navstack_t_stack_clear 0x1001041a0, navstack_t_stack_index 0x1001042e0, navstack_t_stack_jump 0x100104320, navstack_t_stack_seek 0x1001043f0, navstack_t_stack_size 0x100104430 (F243 family), nbits 0x10007d950 (address bit count), netnode_altadjust 0x100363d10, netnode_altadjust2 0x100363d50, netnode_altshift 0x100363d90 (alt-value array maintenance: adjust/shift indices in the per-node alt container documented in F77/F81).
### F245. Netnode value/blob maintenance API - netnode_altval_idx8 0x100363df0, netnode_charval_idx8 0x100363ec0 (8-bit-indexed alt/char accessors of the per-node arrays in F77/F81), netnode_blobshift 0x100363e20, netnode_charshift 0x100363e80 (shift blob/char indices, sibling of F244's netnode_altshift), netnode_copy2 0x100363f90 (copy a whole node), netnode_delblob 0x100363fd0, netnode_delvalue 0x100363ff0, netnode_hashdel 0x1003640b0 (delete blob/value/hash entries), netnode_end 0x100364010 (close a node handle - the counterweight to netnode_start's open; batch iteration idiom of F28/F74).
### F246. Netnode hash iteration and availability - netnode_hashlast 0x100364100, netnode_hashnext 0x100364130, netnode_hashprev 0x100364170 (hash-entry cursor walk over the per-node hash table of F77), netnode_hashval 0x100364230, netnode_hashval_long 0x100364270 (hash value getters, short and long forms), netnode_lower_bound_idx8 0x1003642d0 (lower-bound search in the 8-bit-indexed array of F245), netnode_prev 0x100364320 (previous node in the id-sorted chain), netnode_inited 0x100367740, netnode_is_available 0x100367770 (state probes: netnode subsystem initialised / database open - the guards used before any node access).
### F247. Netnode query and sup-value API - netnode_qgetblob 0x100364340 (query blob), netnode_qhashfirst 0x100364380, netnode_qhashlast 0x1003643a0, netnode_qhashnext 0x1003643c0, netnode_qhashprev 0x1003643f0 (query-variant hash cursor, the read-only twins of F246), netnode_qhashstr 0x100364420 (query hash by string key), netnode_qsupstr_idx8 0x100364480 (query sup-string by 8-bit index), netnode_supdel_all 0x1003645b0, netnode_supdel_idx8 0x1003645d0 (delete all / indexed sup-values). Together with F245/F246 this completes the bulk of the public netnode accessor surface behind ida.hpp's netnode methods.
### F248. Netnode sup-value accessors and packet allocation - netnode_supdel_range_idx8 0x100364630 (delete a range of indexed sup-values), netnode_supfirst_idx8 0x100364680, netnode_suplast_idx8 0x1003646c0, netnode_supnext_idx8 0x100364700, netnode_supprev_idx8 0x100364750 (indexed sup-value cursor), netnode_supset_idx8 0x1003647c0 (store indexed sup-value), netnode_supstr_idx8 0x100364880 (get indexed sup-string), netnode_supval_idx8 0x100364900 (get indexed sup-value) - the full indexed sup container used for per-node auxiliary arrays; new_packet 0x100393900 (allocates a packet, the network/packet layer's constructor, F-family with F76's packet handling).
### F249. Address walkers, type-library cursors and attribute iteration - next_addr 0x10007d9a0, next_chunk 0x10007da20, next_head 0x10007dac0, next_not_tail 0x10007db70, next_that 0x10007db90 (the kernel's address-iteration primitives used by every database walk: next address in a range, next chunk/head, skip tails and skip-to-next-flagged item - the building blocks behind IDA's NextHead/NextAddr/NextThat and the ida.hpp iterator helpers), new_til 0x100285970 (create a type library, F-model of F93), next_named_type 0x1002859d0 (enumerate a named type, sibling of F92's named-type lookup), next_idcv_attr 0x100347340 (iterate an IDC value's attributes, F157 family), new_tlm_dumper 0x100399a10 (creates a type-library mark dumper - the TIL serialization writer of F93/F143).
### F250. Number formatting, instruction flags and xref classification - num2str_uint32 0x1003bda90, num2str_uint64 0x1003bdc80, num2str_uint128 0x1003bd780 (unsigned integer to string for 32/64/128-bit - the formatter behind every decimal display), num_flag 0x10007dc40 (numerical flag of an item, F-model of the flag space), next_visea 0x10007dbc0 (next visible address - the display-aware walker on top of F249's next_addr), op_adds_xrefs 0x10007dcc0 (does the instruction create xrefs - opcode classification used by xref building, F40/F107), numop2str 0x1000aaa00 (numeric opcode to mnemonic), node_iterator_goup 0x10024bb50 (node iterator up-navigation, the tree iterator used by the structure views), notify_dirtree 0x10033c2f0 (directory-tree change notification - the dirtree event of F113's file-tree model).
### F251. Operand-type setters and IDS file open - op_based_stroff 0x10007dce0 (set a structure-offset operand relative to a base), op_custfmt 0x10007e260 (custom display format), op_seg 0x10007e280 (segment-relative operand), op_stkvar 0x10007e310 (stack-variable operand), op_stroff 0x10007e3a0 (structure-offset operand) - the operand-annotation setters behind Ida's manual operand edits and the auto-analysis that marks offsets; op_offset 0x1000c4000, op_offset_ex 0x1000c4050 (generic offset operand with target and base, the engine version), op_enum 0x1000e98e0 (enum operand, resolving the enum member for display); open_ids_file 0x101938e80 (opens an IDS signature file - the signature-file reader behind loader/flirt matching, F-family with the .sig loaders in F45/F46).
### F252. Parsers and packers - pack_dw 0x1003b7dc0, pack_ds 0x1003b7d20, pack_dq 0x1003b7ce0 (pack 32/16/64-bit words into a byte buffer - the little-endian writer used by the .i64 serializers of F99/F100), pack_idcobj_to_bv 0x100244c20 (serialize an IDC object into a byte vector, F157 family), parse_binpat_str 0x1001edf20 (parse a binary-pattern search string into a compiled pattern - the input side of IDA's byte-pattern search), parse_borrow_date 0x100421c80 (parse the license borrow date, F13/F14 license manager), parse_command_line 0x1003c0760 (the global command-line parser that fills the switches - startup path of ida.exe's main), parse_config_value 0x100318930 (parse a config-file value, F-family with F115's config loader), optimize_argloc 0x10028f1b0 (optimize a function argument location assignment - the calling-convention/argument-location solver used by type analysis).
### F253. Declaration parser and JSON - parse_decl_ex 0x1002715c0 (parse one C declaration with options - the core of the type parser behind F92/F93), parse_decls_for_srclang 0x1002b4230, parse_decls_with_parser 0x1002b4300, parse_decls_with_parser_ext 0x1002b43f0 (batch declaration parsing per source language / with a chosen parser / extended), parse_json 0x1003632e0, parse_json_file 0x100363570, parse_json_string 0x100363640 (the JSON reader used for config and metadata), parse_dbgopts 0x1003c0b90 (parse debugger options into the dbg settings - F-family with the dbg plugin descriptors), parse_license_source_plugin_options 0x100421f10 (license source plugin options, F13/F14).
### F254. Byte patching and small parsers - patch_byte 0x1001e77b0, patch_word 0x1001e78f0, patch_dword 0x1001e77d0, patch_qword 0x1001e77f0 (write a typed value into the database's byte stream - the primitive behind IDAPython patch_byte and every in-place edit, paired with F252's pack_*), patch_bytes 0x10007e3e0 (bulk byte patch), patch_fixup_value 0x10009e120 (patch a relocation/fixup value - the loader-level edit used when applying relocations), parse_pretty_size 0x1003d2120 (parse a human-readable size like 1K/2M into bytes - the CLI option helper), parse_reg_name 0x10023efc0 (resolve a register name to register number, processor module dispatch), parse_timestamp 0x10161d760 (parse a timestamp string - the date helper shared with the license and file-stamp code).
### F255. Undo/redo, backward walkers and auto-queue peek - perform_undo 0x10010ed50, perform_redo 0x10010ed30 (execute one undo/redo step of the journal; must_journal was F242 - these are its consumers, F126/F128 family), peek_auto_queue 0x1000f1d50 (inspect the auto-analysis queue without dequeuing - the scheduler view behind F-family auto waits), prev_addr 0x10007e420, prev_chunk 0x10007e440, prev_head 0x10007e4e0 (backward twins of F249's next_addr/next_chunk/next_head), plan_to_apply_idasgn 0x100229dc0 (plan the application of an IDASGN signature set - the FLIRT matching driver, F-family with F251's open_ids_file), plugin_option_t_get_bool 0x1003c1110 (read a boolean plugin option, the plugin-option schema behind every plugin descriptor), pretty_print_size 0x1003d2400 (format a byte count as 1.2 MB - the output half of F254's parse_pretty_size).
### F256. Backward walkers, UTF-8 and declaration printing - prev_not_tail 0x10007e590, prev_that 0x10007e5b0, prev_visea 0x10007e5e0 (backward twins of F249/F250's next_not_tail/next_that/next_visea), prev_idcv_attr 0x100347490 (previous IDC attribute, F157/F254 family), prev_utf8_char 0x1003b31f0 (step back one UTF-8 code point - the string helper under every name/comment display), print_argloc 0x10028f1d0 (render an argument location - the output half of F252's optimize_argloc), print_auto_state 0x1000f1d90 (render the auto-analysis state - UI side of F255's peek_auto_queue), print_cdata 0x1001f31a0 (print compiled data items, the disassembly listing's data renderer), print_decls 0x100285a60 (print parsed declarations back to C text - the formatter of F253's parser, used for type export).
### F257. Listing renderers and byte output - print_insn_mnem 0x1000beb00 (render an instruction mnemonic), print_operand 0x1000beb20 (render one operand - the listing formatter's core, above the processor module's printer), print_fpval 0x1001f31d0 (render a floating-point value), print_idcv 0x100347660 (render an IDC value, F157), print_optype_description 0x1001e7910 (human-readable name for an operand type - the enum behind op_* of F251), print_refinfo 0x1001e7940 (render a reference-info record - offset/target/base display), print_strlit_type 0x10002d600 (render the string-literal type descriptor, F-family with the string-type table), print_tinfo 0x10029abf0 (render a type info as C text - the type formatter used by the export and the decompiler interface), put_byte 0x10007e600 (append one byte to the output buffer - the lowest-level writer paired with F254's patch_byte).
### F258. Output buffer writers and allocator - put_bytes 0x10007e630 (bulk byte append, F257's put_byte), put_word 0x1001e7b80, put_dword 0x1001e7b40, put_qword 0x1001e7b60 (typed appends), put_utf8_char 0x1003b32a0 (encode and append one code point - forward half of F256's prev_utf8_char), put_cstring_cp 0x1001d55c0 (append a code-point string as C string), put_dbg_byte 0x1000c0bc0 (append a byte to the debugger's output stream), qaccess 0x1003baef0 (check access to a memory range - the guard used before every read/write of database bytes), qalloc 0x1003afb40 (allocate from the query/heap pool, the allocator paired with qfree).
### F259. IDC handler registry, item attributes and flags (swarm ida-w2) - set_idc_dtor 0x10034be00, set_idc_getattr 0x10034be10, set_idc_setattr 0x10034c070 (swap a handler index at descriptor +0x38/+0x30/+0x34 under mutex 0x101fe5a88, resolving the name via the registry handle from FUN_10034a670 and FUN_100349af0 with 0x7fffffff as not-found and NULL as -1; returns the previous handler's name from the builtin table 0x101f6c2b8 [0x28-byte records, count 0x101f6c2b0] or the registry vector, empty string 0x10198c24b, fallback 0x10198f3cf), set_idc_method 0x10034be20 (insert a dotted attribute name into the RB-tree keyed by the substring after '.', node 0x40 bytes with value at +0x38; int3 trap on map insert overflow via FUN_10002b360), set_import_ordinal 0x100302c40 (maintain the ordinal<->module associations of an import netnode: tag-0x41 array via 0x100363970/0x100363990/0x100363820, delete 0x100363930, store 0x1003639d0, overflow tag 0x4f), set_item_color 0x1001e7c90 (colour+1 as netnode tag-0x14 supval indexed by tag 0x41, item flag bit 0x40000, callback 0x101fddab8), set_manual_insn 0x1001e7e10 (manual instruction text as tag-0x2000 blob, flag bit 0x20, journal undo via FUN_10010e9f0 when db+0x1764 and must_journal [F242]; abort trap on 16-bit buffer-length overflow), set_noret_insn 0x100224410 (flag bit 0x400000 with update helper FUN_10021fab0), set_header_path 0x10035cc10 (compiler include-path vector at settings+0x18, tokenized by qstrtok, reserve/grow +0x20/+0x28), set_node_info 0x10024bba0 (thin wrapper tail-calling FUN_10024b190 with db handle 0x101fddb40+0x668). Worker evidence: ida-re/evidence/ida-w2-findings.md.
### F260. Place values, jump-table tracking, XLEB128, registries and vault (swarm ida-w3) - tiplace_t__touval 0x100127b50 (packs min(index,0xfffffffffffff)<<12 | min(delta,0xfff); index from place+0x10, delta +0x18, end-iterator normalization via vtable +0x18, index array +0x20/+0x28), track_value_until_address_jpt 0x100148760 (jump-table walker: saves two 0xE0 decode-context blocks, iterates 0x100146250 with get_flags_ex 0x10007c630 requiring flags&0x600==0x600, decode_insn; interr(0x27c7)+swi(3) when neither get_func 0x100223cd0 nor getseg 0x100084630 resolves and not under_debugger), txtdiff_t_serialize 0x100161760 (tag-based serializer of 0x38-stride records at +0x38/count +0x40; kinds 0-3 and 6 map to tags 3-6; end tag 1; unrecovered jump table at 0x10015fc73), udm_t__compare_with 0x1000e3070 (wrapper calling FUN_1000cccb0 on the type service at context+0x700 with a 0x28-byte temporary container), unbind_event_source_all 0x1003ca9c0 (same body as unbind_event_handler_all, ordinals 1815/1816; removes a source from every handler's vector with memmove, O(handlers x sources)), unpack_xleb128 0x1003b8100 (bounded LEB128: width 0x10/0x20/0x40, signed flag with canonical-encoding check, truncation returns 0 leaving the cursor; interr(0x4a3)+swi(3) on bad width), unregister_custom_data_type 0x1000a9bf0 (1-based 0x30-byte records in the qvector at context+0x5f0; frees entry[3], _callui(0x5d, code, 0)), update_snapshot_attributes 0x10020bca0 (bitmask param_4: bit 2 rebuilds the path vector at obj+0xd8/+0xe0/+0xe8, bit 1 qstrncpy name into obj+0x58 [0x80 bytes], bit 4 toggles flags bit 2 at obj+0x104; current snapshot at context+0x5e8), vault_errstr 0x10194ed90 (58-entry message table at 0x101e29640, unknown code yields a question mark, qstring out via param_1), vcred_ask_user 0x1003745f0 (credential prompt: vtable +0/+0x18/+0x20, qstrings +8/+0x58/+0x90, flags dword +0xa8 bits 9/10/0x200/0x400; dialog FUN_10012a280 with callback FUN_100373580; registry updates via FUN_1003c1f30/set_registry_name/reg_delete/reg_int_op; returns 2 no-prompt, 0 cancel, 1 success). Worker evidence: ida-re/evidence/ida-w3-findings.md.
### F261. .i64 header constructor resolved (answers dbverify unknown 1) - FUN_10030ea50 0x10030ea50 is the in-memory header initializer: it writes the 6-byte magic via qstrncpy(param_1+0x19, param_2, 6), the marker 0xaabbccdd at +0xe2 and the version-like word 0x38e at +0xe6 (overwritten by param_10), a qword 0x6d at +0xce, the input CRC-style value param_3 at +0xde, copies up to 0x10 bytes of caller identity at +0x125 (param_6 clamped to 0x10 - this is the 16-byte identity field H6 at file +0x60), up to 0x80 bytes of name at +0x48, and computes the header extent as 0xed + 8*name_count (stored at +0xd6, default 0xed). FUN_100312520 0x100312520 is the container writer that calls it, then asserts qftell(stream) == that extent (interr(0xd05)+swi(3) on mismatch) before writing pages. So H1-H3 and H6 now have a producer (only H6's upstream source and the checksum consumers remain open). FUN_1003061f0 validate_idb 0x1003061f0 opens the six components (0x18-byte entries) through FUN_1003044c0 0x1003044c0, which calls the per-index opener FUN_100302e50 for indices 0,2,3,5 and prints component names via FUN_10004bc80 - it validates structure and creates missing components, with interr(0xb11)+swi(3) when a component name-table lookup fails; no stored-checksum comparison appears in this path. FUN_10004bce0 0x10004bce0 is only a 3-argument callback dispatcher (invoke_callbacks(0,...)), not the header parser - dbverify unknown 3 stays open.
### F262. Worker detail pass and file-open primitive (swarm ida-w1) - openM 0x1003bad80 (opens a file for modification via FUN_1003ba9c0 with mode table 0x1019c8358 [rb+N/rtN./wtN./wbN.]; on failure reports qerrstr(-1) through FUN_10004a6a0 and executes swi(3) - deliberate int3). The worker also re-derived nine exports already landed solo, adding detail: netnode_supdel_all 0x1003645b0 (BADNODE early-out; store request at store+0x35/0x38/0x40; direct FUN_10160b930 when idb+0x1764 is clear or must_journal [F242] false, else undo-record handling with get_undo_param(1), func_0x10010e9f0(1)/reset_undo and free), netnode_supset_idx8 0x1003647c0 (forwarder to FUN_10036b9b0 with attr|0x800 - the idx8 selector), new_packet 0x100393900 (40-entry table stride 0x18 at 0x1019c3af0 type bytes 0x0A..0x31 / constructors 0x1019c3b00 spanning 0x100380930..0x100384a20; default version 6; unknown type returns NULL), next_head 0x10007dac0 (resolves via FUN_100073bc0, FF_TAIL bit 0x400 via FUN_10006d8f0, filtered walk FUN_100073da0 with callback table 0x10006b550), next_idcv_attr 0x100347340 (upper-bound search in the attribute map: tag byte must be 0x05, node[0..2] left/parent/right, key node[4]/[5], end marker +0x19, strcmp descent, returns first key strictly greater or null at the sentinel), node_iterator_goup 0x10024bb50 (iterator {container, index+8}; vtable +0x30 count, +0x40 predicate), num_flag 0x10007dc40 (56-bit digit mask by the 2-bit field at db_info+0x388: 0x40->0x77777707700000, 0x80->0x22222202200000, 0xc0->0x66666606600000, else 0x11111101100000), op_offset_ex 0x1000c4050 (validates opinfo flags +0x18 [0x10/0x1000], rejects item types 5,6,8,9,A,B,D,E,F on tails, is_off or FUN_100077630 mask 0x55555505500000, installs via FUN_1000c37e0, sets type FUN_10006c370(0x11,...), re-points xrefs FUN_1000c1e80/FUN_1000af170, marks FUN_1000edaf0 0x28), op_stroff 0x10007e3a0 (forwarder to FUN_1000746c0). Worker evidence: ida-re/evidence/ida-w1-findings.md.
### F263. q-allocator and file primitives - qalloc_or_throw 0x1003afb90 (allocate or raise - the throwing variant of F258's qalloc), qcalloc 0x1003afbd0 (zeroed allocation), qbasename 0x1003b49f0 (file-name base component), qchdir 0x1003b4a40 (change directory), qchsize 0x1003b6fe0 (change file size - used by the idb grow path), qclose 0x1003b7090 (close a qfile), qcreate 0x1003b70c0 (create a qfile), qcleanline 0x1003c5e60 (normalize a line of text). Note: qcontrol_tty resolved to _guard_check_icall 0x10002b380 - the export is an alias of the Control-Flow-Guard dispatch check, i.e. the terminal-control name forwards to the CFG thunk in this build.
### F264. Time, path and file-stream helpers - qctime 0x1003af4b0, qctime_utc 0x1003af530 (local/UTC time formatting - the qtime layer under parse_timestamp F254 and the license dates), qdirname 0x1003b4aa0 (directory component of a path, twin of F263's qbasename), qdup 0x1003b7140 (duplicate a qfile handle), qerrstr 0x1003b3de0 (last OS error as text - the source of openM's error message in F262), qfclose 0x1003baf60, qfgetc 0x1003bb8f0, qfgets 0x1003bb930 (buffered stream read/close primitives). qdetach_tty also resolved to _guard_check_icall 0x10002b380, confirming F263's observation: the tty-control exports forward to the CFG dispatch thunk in this build.
### F265. File I/O and directory iteration - qfopen 0x1003bae70 (open a buffered qfile - the base of F262's openM, which calls it with a mode string), qfputc 0x1003bba10, qfputs 0x1003bba50 (buffered writes, twins of F264's qfgetc/qfgets), qflush 0x1003bb990 (flush a stream - the write-side barrier before the .i64 page commits of F36/F133), qfilelength 0x1003bf870, qfilesize 0x1003bf8d0 (length of an open file vs size of a named file), qfindfirst 0x1003c1690, qfindnext 0x1003c17a0, qfindclose 0x1003c1660 (directory scan - the find-first/next/close trio used to enumerate idb components and plugin directories).
### F266. Core file and memory primitives - qfread 0x1003bafc0, qfwrite 0x1003bb150 (stream read/write - qfwrite is the actual page writer under the .i64 save path of F36/F133), qfseek 0x1003bb090, qftell 0x1003bb0f0 (position; qftell is the function FUN_100312520 asserts against the header extent in F261), qfsize 0x1003bbd30 (size of an open stream), qfstat 0x1003b71d0 (stat a file), qfsync 0x1003b72a0 (flush to disk - durability barrier for the idb), qfree 0x1003afc60 (the deallocator paired with F258's qalloc; the most-used callee in the whole evidence set), qgetcwd 0x1003b4ba0 (current directory).
### F267. Host, path and line input - qgethostname 0x1003d2810, qhost2addr_ 0x1003d28f0 (host name and name-to-address resolution - the network layer under F76's packet handling and the remote-debugger transport), qgetline 0x1003bba90, qgets 0x1003bbcb0, qlfile 0x1003bf2e0, qlgetc 0x1003bf300 (line-oriented input: get line/get string, line-file wrapper and getc), qgmtime 0x1003af750 (broken-down UTC time, sibling of F264's qctime_utc), qisabspath 0x1003b4cc0 (absolute-path test), qisdir 0x1003b72f0 (directory test).
### F268. Line files and path creation - qlgets 0x1003bf340, qlgetz 0x1003bf450 (line-file get string / get zero-terminated string), qlread 0x1003bf590, qlseek 0x1003bf5b0, qlsize 0x1003bf630 (line-file read/seek/size - the line-buffered layer of F267), qlocaltime 0x1003af780 (broken-down local time, completing the qctime/qgmtime trio), qmake_full_path 0x1003b4d00 (combine a base dir and a relative path), qmakefile 0x1003b4ec0 (create a file with a default name pattern), qmkdir 0x1003b7350 (create a directory - used when the idb or a log dir is missing).
### F269. IDC registration and legacy add_segm (swarm ida-w4) - add_idc_class 0x10034b3b0 (registers a class record: lookup FUN_100349fc0 walks runtime+0x40 comparing the qstring at record+0x18; 0x40-byte record with self-linked list header and tag 0x101 at +0x18, base id at +0x10, own id from runtime+0x48 at +0x14, name qstring at +0x18, -1 at +0x30/+0x38; appended to vector +0x40/count +0x48/cap +0x50), add_idc_func 0x10034b500 (builtin function table 0x101f6c2b8 0x28-byte records count 0x101f6c2b0, the same table as F259; descriptor +0 name/+8 handler/+0x10 args/+0x18 arg types/+0x20 count/+0x24 flags; refuses names below the runtime+0x30 builtin boundary; destroys old entry [type array 0x20*count+8 via 0x1015f0a20, strings via 0x1003afc60]; qcalloc growth with FUN_1000743d0+swi(3) on failure; interr(0x5a5)+swi(3) on bad arg count, interr(0x5a6) on count-without-array), add_idc_gvar 0x10034b820 (global registry at runtime+0x58, 0x38-byte entries, count +0x60/cap +0x68; lookup FUN_10034a080 returns entry+0x18; tag byte +0x18 = 2; returns the idc_value_t), add_segm 0x10020e9c0 (legacy six-arg segment creator, the only db_info-touching export in the slice: end<start reports coded message 0x505 via FUN_100052510; address width from *(* (db_info+0x18)+0x18); para fixup via FUN_100080990/FUN_1000836b0; descriptor start/end/+0x30 para/+0x29 type [5 for STACK, 0x1019acd68]/+0x2b flags; calls the common core FUN_10020c1b0 - the same body as add_segm_ex in F107; stack cookie 0x101fb7140). Worker evidence: ida-re/evidence/ida-w4-findings.md.
### F270. Mutex, memory and pipe primitives - qmutex_lock 0x1003ba640, qmutex_free 0x1003ba600 (the process-wide lock primitive behind the IDC mutex 0x101fe5a88 used throughout F259/F262/F269, and the license/registry locks of F13/F14), qrealloc 0x1003afc70 (reallocate - completes the qalloc/qfree trio of F258/F266), qmove 0x1003bb1e0 (move data between buffers), qread 0x1003b7530 (positional read), qopen 0x1003b73c0, qopen_shared 0x1003b7450 (open a file, exclusively or shared - the handles used by the idb container and the shared-database mode), qpipe_close 0x1003d1530, qpipe_read_n 0x1003d15d0 (anonymous-pipe read used for spawning child processes - the layer under the debugger plugin's process control and ida.exe's -A execution).
### F271. Regex, semaphores and file positioning - qregcomp 0x1003d36c0, qregexec 0x1003d3750, qregerror 0x1003d3740, qregfree 0x1003d3800 (the POSIX-style regex wrapper used for text filters such as the binary-pattern parser F252 and the name-matching helpers), qsem_create 0x1003ba680, qsem_free 0x1003ba6a0 (semaphore primitives - the synchronisation under the shared-database mode opened by F270's qopen_shared), qrealloc_or_throw 0x1003afcd0 (throwing variant of F270's qrealloc), qrmdir 0x1003b7590 (remove a directory), qseek 0x1003b7600 (seek an open file - positional partner of F266's qftell).
### F272. C-string and environment helpers - qstrchr 0x1004258e0, qstrcmp 0x100425910 (the string primitives every name/hash lookup in F245-F248 and F259 builds on), qstpncpy 0x1003b4210 (bounded copy), qstrdup 0x1003afd20 (duplicate - used by F269's IDC registration for names and argument strings), qstr2user 0x100425ce0 (string to user-visible text - the encoding layer under the name/comment display of F256), qstrerror 0x10005d260 (error text by code - the coded-message table behind interr codes), qsetenv 0x1003ba700 (set an environment variable - the startup/config path of parse_command_line F252), qsleep 0x1003af7b0 (sleep - used by the auto-analysis idle loop and the license retry of F13), qstat 0x1003b7630 (stat a path - the file-existence check behind F265's find-first and F268's qmkdir).
### F273. String-library completion - qstrlen 0x1003b3340 (length - the callee behind the qstring length used everywhere from F252 pack_* to F269's IDC registration), qstrncmp 0x100425950, qstrrchr 0x100425990 (the remaining compare/search primitives), qstrncat 0x1003b4280, qstrncpy 0x1003b4320 (bounded append/copy - qstrncpy is the one used by F261's header magic fill), qstrtok 0x1003aff10 (tokenizer - used by F259's set_header_path and F252's parse_config_value), qstrftime 0x1003af7c0, qstrftime64 0x1003af830 (time formatting - the layer under F264's qctime), qstrupr 0x1003aff90 (upper-case in place). With F272 this closes the whole exported q-string surface.
### F274. Threads, temp files and remaining time helpers - qthread_equal 0x1003ba880, qthread_same 0x1003ba910, qthread_free 0x1003ba8a0 (thread identity and handle release - the threading layer under the auto-analysis worker threads and the debugger's process control), qtmpdir 0x1003b5050, qtmpnam 0x1003b5170, qtmpfile 0x1003bb470 (temp directory / name / file - used for the idb temporary files written during a save and for plugin scratch data), qtime64 0x1003af8a0, qtimegm 0x1003af910 (64-bit time and gm-time conversion, completing the qctime/qgmtime/qlocaltime family of F264/F267/F268), qtell 0x1003b77b0 (current position of a file handle - the non-stream twin of F266's qftell).
### F275. Formatted I/O and path helpers - qvprintf 0x1003b0620, qvfprintf 0x1003b04a0, qveprintf 0x1003b0460 (varargs formatters to stdout / file / stderr - the base of every message printed by the kernel and by F272's qstrerror callers), qvfscanf 0x1003b0570 (varargs scanner - the input side used by the config and licence parsers), qustrlen 0x1003b3370, qustrncpy 0x1003b34e0 (UTF-16 length and bounded copy - the wide-string twins of F273's qstrlen/qstrncpy, used for Windows API paths), qtouchfile 0x1003b77e0 (create or touch a file), qunlink 0x1003bb560 (delete a file - the clean-up after a failed idb save or a temporary extraction), quote_cmdline_arg 0x1003c1260 (quote one argument for CreateProcess - the exact helper used when ida.exe spawns the debug server or a -A batch child).
### F276. Range sets, waits and remaining q-IO - rangeset_t_add 0x1003c47b0, rangeset_t_add2 0x1003c48c0, rangeset_t_contains 0x1003c4a20, range_t_print 0x1003c46c0 (the address-range set: insert, insert-with-merge, membership test and range printing - the data structure behind segment/frac range queries such as F32's privrange and the memory-access guard qaccess of F258), qwait_for_handles 0x1003d16d0 (wait on several handles - the process/pipe wait used by the debugger's child control), qvsscanf 0x1003b0800 (varargs scanner completion of F275), qwrite 0x1003b7810 (positional write, twin of F270's qread), r50_to_asc 0x1000aaa50 (radix-50 to ASCII - the old name-encoding decoder used by classic object formats). Alias note: qwait_timed resolved to is_control_tty 0x100049680 - another export sharing a body, like F263/F264's tty names forwarding to the CFG thunk.
### F277. Range-set query API - rangeset_t_find_range 0x1003c4ad0 (locate the range containing an address), rangeset_t_has_common 0x1003c4b80, rangeset_t_has_common2 0x1003c4be0 (overlap tests, single and two-set), rangeset_t_intersect 0x1003c4c90 (set intersection), rangeset_t_lower_bound 0x1003c5190 (first range at or after an address - the balanced-tree search), rangeset_t_next_addr 0x1003c51f0, rangeset_t_next_range 0x1003c52b0, rangeset_t_prev_addr 0x1003c5380, rangeset_t_prev_range 0x1003c5450 (address/range cursors forward and backward). With F276 this is the complete exported rangeset_t API - the structure that backs every address-membership answer in the kernel, from segment membership to the sparse memory image.
### F278. Range-set mutation and config reading - rangeset_t_sub 0x1003c5690, rangeset_t_sub2 0x1003c5980 (set subtraction, one and two operands), rangeset_t_swap 0x1003c5a10 (swap two sets - the move idiom used by the .i64 component vectors of F261), rangeset_t_upper_bound 0x1003c5c60 (first range after an address - closes the rangeset_t API with F276/F277), rangeset_t_print 0x1003c54f0 (dump a set), rawcmt_to_tilcmt 0x10023f0a0 (convert a raw comment to a type-library comment - the comment model of F91), read2bytes 0x10193f8c0 (read a 16-bit value from the ids/loader stream, F-family with F251's open_ids_file), read_config 0x100318cd0, read_config2 0x100318e20 (read the config file, plain and extended - the loader behind parse_config_value F252 and the license/registry configuration of F13/F14).
### F279. Reanalysis entry points and IDS tables - reanalyze_callers 0x1000f1f40 (re-run analysis for the callers of a function - the fix-up used after a type or noret change), reanalyze_noret_flag 0x100224310 (recompute the no-return flag - the analysis half of F262's set_noret_insn), rebase_program 0x100212110 (rebase the whole program - the operation behind load-time image-base changes and set_imagebase), read_regargs 0x100309080 (read register arguments from a processor-module description), read_struc_path 0x10007e650 (read a structure-offset path operand), read_tinfo_bitfield_value 0x1000e22a0 (extract a bitfield value from a type), read_ids_file 0x101938ef0, read_ioports 0x10193e8e0 (read an IDS signature file / the ioport table - FLIRT and processor-module data readers, siblings of F251's open_ids_file), realtoasc 0x1003c98c0 (float to ASCII - the real-number formatter under F257's print_fpval).
### F280. Registry API and stack-pointer recalculation - reg_bin_op 0x1003c2f00 (binary registry operation), reg_data_type 0x1003c2fa0 (data type of a registry value), reg_delete 0x1003c30a0, reg_delete_subkey 0x1003c3150, reg_delete_tree 0x1003c3160 (delete a value / a subkey / a whole tree - the registry operations behind F13/F14's license state and F260's vcred_ask_user clean-up), rebuild_nlist 0x100098350 (rebuild the name list - the name cache behind F90's name model and every make_name_* of F241), recalc_spd 0x100256f40, recalc_spd_before_ea 0x100256f80, recalc_spd_for_basic_block 0x100256fb0 (recompute the stack pointer delta: whole function, before an address, per basic block - the analysis behind stack variables and the op_stkvar operand of F251).
### F281. Dirtree name accessor (swarm ida-w5) - dirtree_get_nodename 0x10033bd90 resolves to the same function as dirtree_get_id (Ghidra symbol lookup and the decompiler header both annotate the two labels at one address), CONFIRMING the alias claim at F113/dirtree family. Behavior: a leaf function; follows [param_1+0x28] to the current directory entry, returns the name at [entry+0x10], and when the length at [entry+0x18] is zero returns the shared empty string UNK_10198c24b. Despite the get_id spelling it returns the node NAME - get_nodename is the accurate name and get_id a legacy misnomer. No callees; no null check on [param_1+0x28], so an unset cursor entry faults. Evidence: dll-decomp/dll_dirtree_get_nodename_10033bd90.c and ida-re/evidence/ida-w5-findings.md.
### F282. Function accessors and idcv attribute resolution (swarm ida-w6) - get_func_bitness 0x100223d20 (bitness byte +0x2b of the segment record found in the tree db_info+0x538 via FUN_10013ab00; 0 when absent), get_func_chunknum 0x100223d60 (0 for the main range, else ((chunk - func[0x11]) >> 4) + 1 over the 16-byte tail array at func+0x88; -1 on miss), get_func_cmt 0x100223dd0 (reads tag 'C' 0x43 / 'R' 0x52 | 0x100 from the func netnode db_info+0x588 after checking the chunk mirror +0x5a8; a blob longer than 3 bytes starting with magic 0x01020304 is a chunked comment whose per-chunk 'S' 0x53 comments are concatenated with newline into a qvector), get_func_frame 0x1000e2560 (frame tinfo via FUN_10006ac40 + FUN_1000cd580; also named tinfo_get_func_frame), get_func_name 0x100223e00 (name via FUN_10008e150 after following the 0x8000 owner flag at record+0x10 through record+0x18; -1 on failure), get_func_num 0x100223e20 (0-based ordinal by binary search in the entry-point array at container+0x18/count +0x20, 16-byte entries, container *(*db_info+0x630)), get_func_qty 0x100223e40 (count at container+0x20), get_func_ranges 0x100223e80 (adds the main range and every tail chunk [count func+0x80, array +0x88] to a rangeset with F277's rangeset_t_add; returns the max end, -1 for an invalid function), get_idcv_attr 0x100346060 (under the IDC mutex 0x101fe5a88: null idcv resolves a numeric type id via find_idc_gvar/FUN_100349af0 with 0x7fffffff as miss -> set_error_string + error 0x602 via func_0x1003b4090; class-5 idcv walks the til name tree from FUN_10034a590 with strcmp and copies the match with copy_idcv; optional declaration-compiler fallback FUN_10033d320/FUN_100341420), get_idcv_class_name 0x100346580 (class byte must be 5 else qerrno 0x5fc stored through TLS GS:[0x58]+__tls_index*8 at +0x108; copies the til name via FUN_10002b4d0). Worker evidence: ida-re/evidence/ida-w6-findings.md.
### F283. Register finder and registry existence - reg_finder_ctr 0x101604030, reg_finder_dtr 0x101604140 (construct/destruct the register-value finder - the object that tracks a register's value along a code path), reg_finder_find 0x1016042b0 (main query: find the value of a register at an address), reg_finder_calc_op_addr 0x101603fa0 (effective address of a memory operand), reg_finder_can_resolve_mem 0x101603fe0 (whether the finder can resolve a memory reference), reg_finder_emulate_binary_op 0x1016041f0, reg_finder_emulate_unary_op 0x101604270, reg_finder_emulate_mem_read 0x101604260 (lightweight emulation of one instruction: binary op, unary op and memory read). This is the constant-tracking engine used by the analysis to resolve things like xor eax,eax / add rsp,8 patterns - it underpins op_stkvar and recalc_spd of F280 and the xref target resolution of F250. reg_exists 0x1003c3170 (does a registry key/value exist - the query twin of F280's reg_delete family).
### F284. Register-finder cache control and registry list API - reg_finder_invalidate_cache 0x1016043a0, reg_finder_invalidate_xrefs_cache 0x1016043b0 (drop the value/xref caches of F283's finder - called whenever the database changes under it), reg_finder_make_rfop 0x1016044c0 (build a finder operand record), reg_finder_may_modify_stkvar 0x1016044f0 (does the instruction possibly modify a stack variable - the guard that decides when recalc_spd of F280 must be re-run), reg_read_strlist 0x1003c3360 (read a registry string list), reg_str_set 0x1003c3560 (write a registry string), reg_subkey_children 0x1003c3600, reg_subkey_exists 0x1003c36a0 (enumerate / test registry subkeys - with F280's reg_delete family and reg_exists of F283 this completes the exported registry API used by the license and settings stores). Note: reg_hit_counter also resolved to _guard_check_icall 0x10002b380, the third tty/misc export forwarding to the CFG thunk (F263/F264/F276).
### F285. Registry string lists, custom-type registration and regex - reg_update_strlist 0x1003c3730, reg_write_strlist 0x1003c3810 (mutate / write a registry string list - with F284's readers this is the complete strlist API), reg_value_def_dstr 0x101604610, reg_value_info_dstr 0x101604650, reg_value_info_vals_union 0x101604690 (render a registry value's default and info as strings and its value union - the registry-value formatting behind regedit-style dumps), register_custom_callcnv 0x100140ca0 (register a custom calling convention - the hook by which plugins add cc entries to the type system), register_custom_data_format 0x1000a9a40 (register a custom data format - the counterpart of F260's unregister_custom_data_type in the qvector at context+0x5f0), register_cfgopts 0x100318f40 (register configuration options - the schema half of read_config of F278), regex_match 0x1001edf60 (match a compiled pattern with the regex layer of F271 - used by the binary-pattern search of F252).
### F286. Custom-format/fixup/refinfo registration and undo hooks - register_custom_data_type 0x1000a9ab0 (the registration twin of F260's unregister_custom_data_type in the context+0x5f0 vector), register_custom_fixup 0x10009e1b0, register_custom_refinfo 0x10009e200 (fixup and reference-info handlers - the tables consumed by patch_fixup_value of F254 and print_refinfo of F257), register_loc_converter 0x100104470, register_loc_converter2 0x1001044d0 (register a location converter, plain and extended - the adapter between place_t of F260 and plain addresses), register_post_event_visitor 0x1000e5310 (hook a visitor after each event - the notification fan-out behind the UI refresh), register_undo_handler 0x10010ed70, register_undo_handlers 0x10010eda0 (install undo callbacks - the handlers that perform_undo/perform_redo of F255 drive), reload_file 0x10025f210 (reload the input file - the entry point of IDA's File/Reload, re-running the loader and re-analyzing).
### F287. Relocation, problem memory and deregistration - reloc_value 0x1003b8210, relocate_relobj 0x1003b82d0 (apply a relocation to a value / relocate a relocatable object - the loader relocation engine whose result patch_fixup_value of F254 writes), remember_problem 0x10011d5b0 (record a problem in the problem list - the source of the Problems window's entries, e.g. the coded message 0x505 of add_segm in F269), reload_file_ex 0x10025f230 (extended reload, the sibling of F286's reload_file), remove_abi_opts 0x1002718c0 (drop ABI options - the type-system ABI table of optimize_argloc F252), remove_custom_argloc 0x100261070 (drop a custom argument location), remove_event_listener 0x10009f510 (unhook a listener registered for the event fan-out of F286's register_post_event_visitor), remove_func_tail 0x100224330 (detach a tail chunk from a function - the inverse of the chunk arrays read by F282's get_func_ranges), remove_srclang_parser 0x1002b44d0 (unregister a source-language parser - the counterpart of parse_decls_for_srclang in F253).
### F288. Names, type refs and UI refresh - rename_encoding 0x1001d5940 (rename a string-literal encoding - the encoding table of print_strlit_type F257), rename_entry 0x10024d8d0 (rename an entry point - the entry list behind the loader start record), rename_regvar 0x100258470 (rename a register variable - the regvar model of recalc_spd F280), reorder_dummy_names 0x100098430 (sort the dummy name list - the name cache of rebuild_nlist F280), replace_ordinal_typerefs 0x10028f2e0 (resolve ordinal type references to real types - the type-library import step), remove_tinfo_pointer 0x10028f210 (strip one pointer level from a type), replace_tabs 0x1003b4390 (expand tabs in a string), request_refresh 0x100285bb0 (queue a UI refresh - the public trigger that the event visitors of F286 fan out), reset_dirtree 0x10033c330 (clear and rebuild the directory tree - the reset twin of F281's dirtree accessors).
### F289. Install-directory resolution and IDS module import (swarm ida-w7) - idadir 0x1003b6980 (returns the install dir: lazy once-only cache char[0x104] at 0x101fe63f0 under env critical section 0x101fe6550 via FUN_1003b8650; IDADIR env override 0x101990c98; else when byte flag 0x101f6c590 [DLL build] is set, GetModuleHandleW(L ida) 0x1019c7f60 or GetModuleFileNameW(NULL) host exe; utf16_utf8 then qstrncpy, qdirname when qisdir fails; a subdir is joined with qmakepath into the TLS qstring at gs:[0x58]+tls_index*8, object +0x90 via FUN_1003b3c20; callers get_install_root 0x1003b6640, get_ida_subdirs 0x1003b6420; only trap path is the stack cookie 0x101fb7140 checked by FUN_1015efaf0 -> 0xC0000409/__fastfail(2)), import_module 0x100302b60 (forwards to FUN_100300150 with dbctx 0x101fddb40; db_info = *(dbctx+0x668); IDS-module netnode at db_info+0x738 [8-byte elements, the node load_ids_module uses, F71]: the arg4==-1 branch uses netnode tag 0x41 [func_100363990], FUN_1001dea50(dbctx,0x5e,name), func_1003639d0(...,-2,...); else the name from FUN_100074370(db_info,name) is validated against a 16-byte [start,end) range from root netnode handle *db_info tag 0x1a [FUN_1001da150], then idt_open with the path [qstrncpy, strrpl slash->backslash], get_idp_name processor, flags and callback table FUN_1003000f0, retrying the parent directory on failure; success applies FUN_1002ffe10(dbctx,&callbacks,arg2) [callback FUN_1003022d0], prints the ids/idsnames autoloads line [format 0x1019bb6f8] and add_til(name,2), then commits FUN_100301f70(...,-2) or FUN_100300dd0 + FUN_100111790(3,1,index); worker traps interr(0x1d8)+swi(3) on the netnode range check). Worker evidence: ida-re/evidence/ida-w7-findings.md.
### F290. Undo reset, metadata revert and bit helpers - reset_undo 0x10010edd0 (drop the undo journal - the reset called by netnode_supdel_all's undo path in F262 and by revert_*), revert_ida_decisions 0x1000f1f60 (discard analysis decisions - the auto-analysis take-back used by reanalyze_callers F279), revert_metadata 0x100380780 (revert metadata records - the visitor target of metadata_visitor_t__visit F242), revert_byte 0x1001e7ba0 (restore a patched byte - the inverse of F254's patch_byte), resolve_typedef 0x100194a30 (resolve a typedef to its underlying type - the type-system step used by print_tinfo F257), retrieve_custom_argloc 0x1002610f0 (look up a custom argument location - the read side of remove_custom_argloc F287), rotate_left 0x1003b7a90 (bit rotation), round_down_power2 0x1003b7b70, round_up_power2 0x1003b7ba0 (round to a power of two - the alignment helpers used by the memory allocator of F258/F270).
### F291. Segment adjustment, type scoring and dirtree save - segm_adjust_diff 0x100084790, segm_adjust_ea 0x1000847d0 (map an address/delta across segment moves - the primitives used by move_segm_start of F242 and by the loader when placing segments), same_value_jpt 0x1001485f0 (jump-table helper: are two values equal - sibling of track_value_until_address_jpt F260), save_tinfo 0x1000e23b0 (serialize a type into the til), score_tinfo 0x1002718d0, score_metadata 0x100399a40 (score a type / metadata record against a candidate - the ranking used by the type-library import and by metadata_visitor_t__visit F242), save_dirtree 0x10033c340 (persist the directory tree - the save half of reset_dirtree F288), sanitize_file_name 0x1003b5420 (make a string safe as a file name - the helper behind qmakefile F268 and the temp files of F274), search_path 0x1003b6bd0 (resolve a file name along the search path - the loader that finds plugins, til and idb components).
### F292. Segment helpers, parser selection and state setters - segtype 0x100084810 (type of a segment), sel2para 0x100084850 (selector to paragraph), select_parser_by_name 0x1002b44f0, select_parser_by_srclang 0x1002b4510 (choose a source-language parser - the driver over parse_decls_* of F253 and the registry of remove_srclang_parser F287), set_abits 0x10007e680 (the exported set-flags primitive: sets arbitrary item-flag bits; it is the 0x10007e680 callee used by set_item_color, set_manual_insn and set_noret_insn in F259/F262), set_array_parameters 0x1001e7bc0 (set array type parameters), set_auto_spd 0x1002570e0 (force stack-pointer recomputation - the setter over recalc_spd of F280), set_auto_state 0x1000f2020 (change the auto-analysis state machine - the control behind print_auto_state F256 and peek_auto_queue F255), set_bpt_ui_interface 0x100179e50 (install a breakpoint-list UI callback - the debugger's bpt window backend).
### F293. Compiler, debugger and naming setters - set_compiler 0x100271be0 (set the compiler/ABI of a type or the database - the table behind optimize_argloc F252 and remove_abi_opts F287), set_cp_validity 0x100098450 (mark a code-point/name entry valid), set_custom_data_type_ids 0x1000a9b20 (assign ids to a custom data type - the record fields of F260's unregister_custom_data_type), set_dbg_pointer 0x1000c0bf0, set_dbgmem_source 0x1000c0c20 (debugger memory-access hooks: pointer indirection and the source of debug memory reads - the layer under qaccess F258 while a debugger runs), set_debug_event_code 0x1003ce210 (record the last debug event code - the state consumed by the debugger plugins' event loop), set_debug_name 0x100098590, set_debug_names 0x1000985b0 (write one / all names into the debug name table), set_default_dataseg 0x10010cda0 (set the default data segment - used by the loader when a file has no data segments).
### F294. Error state, encoding and frame setters - set_error_string 0x1003b3f50, set_error_data 0x1003b3f00 (set the last error text and its attached data - the error state read by qerrstr F264 and by get_idcv_attr of F282), set_default_encoding_idx 0x1001d5960 (choose the default string encoding - the index renamed by F288's rename_encoding), set_default_sreg_value 0x10010ce50 (default segment-register value - the sreg defaults used when the loader maps a segment), set_dummy_name 0x100098630 (create a dummy name - the placeholders reordered by F288's reorder_dummy_names), set_forced_operand 0x1001e7c70 (force an operand display type - the override applied on top of print_operand F257), set_frame_member_type 0x100257190 (set the type of a stack-frame member - the frame model of get_func_frame F282), set_file_ext 0x1003bf740 (register a file extension - the table documented in db-file-ext-table.txt), set_filesys_callbacks 0x10194cc00 (install the filesystem callback vtable - the virtual-FS layer behind search_path F291).
### F295. Function start, selector grouping and IDA state - set_func_start 0x1002243f0 (change a function's start address - the operation behind user-defined function starts and the tail/owner fix-ups of F282), set_group_selector 0x10017ab50 (assign a selector to a group - the selector model used by sel2para F292), set_ida_state 0x1000f2070 (set the global IDA state word - the machine state behind set_auto_state F292 and the state transitions of the kernel while loading/analysing), set_idcv_slice 0x100347910 (set an IDC value to a slice of another - the idcv slice constructor of F157).
### F296. Immediate data and interr policy - set_immd 0x10007e8c0 (store immediate operand data for an item - the operand payload read by print_operand F257), set_interr_throws 0x1003b4060 (control whether interr throws a C++ exception instead of printing - the policy switch that decides between the normal interr path and the trap tails seen throughout this report, e.g. F260's track_value_until_address_jpt).
### F297. Jump-table info and leading-zero display - set_jumptable_info 0x1001e7d70 (attach jump-table metadata to an item - what mark_switch_insns_jpt of F241 and same_value_jpt of F291 fill in), set_lzero 0x10007e950 (toggle leading-zero display for an item - the flag consulted by the number formatter num2str_uint* of F250).
### F298. Operand and item setters - set_op_type 0x10007ead0 (set an operand's type - the writer over the op_* setters of F251), set_opinfo 0x10007eaf0 (store the operand info block), set_op_tinfo 0x1002047b0 (attach a type to an operand - the operand-type link used by the decompiler interface), set_notcode 0x10007ea00 (mark an item as data, not code - the inverse of the code marking and the flag op_adds_xrefs of F250 tests), set_moved_jpt 0x100148620 (record that a jump table moved - the jump-table state updated along with F297's set_jumptable_info), set_merge_state 0x100131de0 (set the idb merge state - the state checked by merge_handler_perform_diff of F242), set_module_data 0x10009f5d0 (attach module data - the per-module record behind loader/plugin bookkeeping), set_outfile_encoding_idx 0x1001d5980 (encoding for output files - the write-side twin of F294's set_default_encoding_idx), set_parser_argv 0x1002b45c0 (argv for a source-language parser - the configuration of select_parser_by_name in F292).
### F299. Segment and reference setters; qerrno identified - set_qerrno 0x1003b4090 IS the func_0x1003b4090 called by get_idcv_attr and get_idcv_class_name in F282 (and by F283/F285's error paths): the setter of the thread-local qerrno that F288's set_error_string feeds. set_segm_addressing 0x10020edb0 (set a segment's addressing mode - 16/32/64 bitness, read back by get_func_bitness F282), set_refinfo 0x1000c4070, set_refinfo_ex 0x1000c40c0 (attach reference info to an operand, plain and extended - the producer for print_refinfo F257), set_parser_option 0x1002b46a0 (option for a source-language parser), set_path 0x10020bbe0 (set the snapshot/database path - the field updated by update_snapshot_attributes F260), set_purged 0x100257200 (mark bytes purged - the flag that hides items from display), set_registry_name 0x1003c3940 (write a registry value by name - used by vcred_ask_user F260), set_regvar_cmt 0x100258600 (comment on a register variable - the regvar model of F288's rename_regvar).
### F300. Complete segment-attribute setter family - set_segm_start 0x10020efe0, set_segm_end 0x10020efa0, set_segm_name 0x10020efc0, set_segm_class 0x10020ef80, set_segm_base 0x10020eee0 (change one attribute of an existing segment: start, end, name, class, paragraph base - the mutators over the segment records stored in the tree at db_info+0x538 read by get_func_bitness F282), set_segment_translations 0x10020f000 (replace a segment's address translation list - the mapping used by segm_adjust_ea F291), set_segment_cmt 0x100084920 (segment comment - the repeatable comment of F113's file-tree model), set_selector 0x100084950 (selector value of a segment - paired with set_group_selector F295 and sel2para F292), set_source_linnum 0x1001e7ec0 (source line number of an item - the debug-line mapping displayed in the listing).
### F301. Switch, tail, string and type-attribute setters - set_switch_info 0x1001e7f20 (attach a switch description to an item - the record consumed by the jump-table walkers of F291/F297/F298), set_tail_owner 0x100224490 (assign a tail chunk to its owner function - the write side of get_func_chunknum F282 and remove_func_tail F287), set_stroff0 0x10007eb50, set_stroff1 0x10007eb90 (structure-offset operands, base forms 0 and 1 - the lower-level writers under op_stroff F251), set_str_type 0x10007eb30 (string-literal type of an item - the table rendered by print_strlit_type F257), set_sreg_at_next_code 0x10010cf50 (propagate a segment-register value to the next code address - the sreg tracking behind set_default_sreg_value F294), set_tinfo_attr 0x1000e24a0, set_tinfo_attrs 0x1000e24c0 (set one / several attributes of a type - the type-attribute model used by score_tinfo F291), set_target_assembler 0x1000a4f50 (target assembler dialect - the output-syntax switch behind the listing printer of F257).
### F302. Type properties, visibility and undo parameters - set_tinfo_property 0x1000e24e0, set_tinfo_property4 0x1000e2520 (set one / four type properties - the property bits scored by F291's score_tinfo), set_type_alias 0x100285bf0 (make a type an alias of another - the alias table resolved by resolve_typedef F290), set_type_choosable 0x1002006c0 (mark a type choosable in the type chooser UI), set_undo_param 0x10010ee10 (set the undo parameter consumed by must_journal F242 and the serial allocator of F126/F128), set_vftable_ea 0x100184bf0 (set the vftable address of a class - the C++ vtable model), set_visible_func 0x100224560, set_visible_segm 0x1000849e0 (per-function / per-segment visibility - the flags that hide items from the listing), set_wide_value 0x10007ebd0 (store a wide string value for an item - the wide-string counterpart of F301's set_str_type).
### F303. simpleline_place_t vtable family (22 exports) - the place_t implementation for a simple line-number location (used for the text view and source lines): adjust 0x10011d750, beginning 0x10011d770, clone 0x10011d780, compare 0x10011d7d0, copyfrom 0x10011d7f0, deserialize 0x10011d800, ending 0x10011dbc0, equals 0x10011d890, generate 0x10011dbe0, id 0x10011da10, makeplace 0x10011da20, name 0x10011da80, next 0x10011da90, prev 0x10011dab0, print 0x10011dac0, serialize 0x10011db10, toea 0x10004c1d0, touval 0x10011dba0. Two aliases prove shared vtable slots: simpleline_place_t__compare2 resolves to the SAME function as compare (0x10011d7d0), and simpleline_place_t__enter resolves to is_control_tty (0x100049680) while simpleline_place_t__leave resolves to _guard_check_icall (0x10002b380) - i.e. the enter/leave slots are the base-class defaults, not real navigation. This family is the concrete subclass of the place_t abstraction whose converter registry is F286's register_loc_converter, and its toea 0x10004c1d0 is shared with the address-to-place conversion used by the navstack of F243.
### F304. Xref position, selector setup and display toggles - set_xrefpos 0x1001e8580 (store the xref position of an operand - the cursor state used by the xref navigation), setup_selector 0x10020f020 (initialize a segment's selector - the counterpart of F300's set_selector and F295's set_group_selector), setup_lowcnd_regfuncs 0x10004c270 (install the low-condition register functions - the processor-module hook table used by the register-value tracking of F283), show_auto 0x1000f20b0 (toggle display of auto-generated items - the UI switch over set_auto_state F292), show_name 0x100098670 (show a name in the listing - the display side of rebuild_nlist F280).
### F305. TIL storage, sreg ranges and string-to-EA - sort_til 0x100285c10, store_til 0x100285c80 (order and persist a type library - the write side of the til container whose reader is F93), split_sreg_range 0x10010d100 (split a segment-register range at an address - the sreg history maintained alongside F294/F301), std_out_segm_footer 0x100084a20 (print the standard segment footer line - the listing renderer of F257 applied to segments), stoa 0x1000e3cd0 (string to address - the inverse of the address formatter, used by the command parser of F252), str2ea 0x101938560, str2ea_ex 0x101938590 (parse an address expression from text, plain and extended - the expression evaluator behind IDC's parse_ea), skip_spaces 0x1003c6090 (skip whitespace - shared by every parser in F252/F253), skip_utf8 0x1003b35c0 (advance over one UTF-8 sequence - the forward twin of F256's prev_utf8_char).
### F306. Byte swapping, string helpers and diff serialization - swap64 0x1003b3bd0, swap128 0x1003aea90 (endian swaps of 64- and 128-bit values - used wherever a big-endian on-disk field is read; the big-endian flag is program+0x1760 bit 2 per F123), swap_value 0x1003b8430 (swap a tagged value - the generic dispatcher over swap64/swap128), swap_idcvs 0x100345690 (swap two IDC value stacks - the idcv swap used by get_idcv_attr F282), str2reg 0x10022a150 (register name to register number - the processor-module lookup behind parse_reg_name F254), strarray 0x1003bf660 (string array helper), stristr 0x1003bf6b0 (case-insensitive substring search), strrpl 0x1003b4520 (replace all occurrences - the path normalizer used by import_module F289), strdiff_t_serialize 0x100161680 (serialize a string diff - the sibling of txtdiff_t_serialize F260).
### F307. Tagged-data API - tag_addr 0x10009fd00 (address encoded in a tag), tag_advance 0x10009fe00 (advance a tag cursor), tag_off 0x10009fee0, tag_on 0x10009ff70 (turn a tag off / on - the enable bits of the tag space), tag_remove 0x10009ffe0 (delete a tag), tag_skipcode 0x1000a0240, tag_skipcodes 0x1000a0290 (skip code while scanning tags - the walker used by the netnode entry decoder of F123), tag_strlen 0x1000a0300 (length of a tag's string). The tag space is the compact encoding used inside netnode values (F245-F248) and the .i64 entry stream.
### F308. tiplace_t vtable family (27 exports) - the type-member place abstraction (address of a member inside a type): adjust 0x100126ed0, beginning 0x100127000, clone 0x100127090, compare 0x1001270e0, compare2 0x100127100, copyfrom 0x100127200, deserialize 0x100127220, ending 0x1001272b0, equals 0x100127390, generate 0x1001273b0, id 0x1001274f0, makeplace 0x100127500, name 0x1001275a0, next 0x1001275b0, prev 0x100127770, print 0x1001278d0, serialize 0x100127aa0. Aliases prove shared vtable defaults: tiplace_t__enter resolves to idt_count_entries (0x100127380), leave to _guard_check_icall (0x10002b380), and toea to the SAME function as simpleline_place_t__toea (0x10004c1d0, F303) - so the type-place and line-place classes share their toea implementation. Together with touval (F260) this is the complete exported tiplace_t surface; it backs the member-selector places shown in the struct view and used by find_member (below).
### F309. Type members, macros and snapshot - udt_type_data_t__find_member 0x1000e3250, get_best_fit_member 0x1000e3290, deduplicate_members 0x1000e3120 (UDT member lookup, best-fit selection and duplicate removal - the member model under the tiplace_t navigation of F308 and find_member), tinfo_get_innermost_udm 0x1000e25c0 (innermost member of a nested type), tinfo_t__build_anon_type_name 0x10028f5f0 (generate a name for an anonymous type - the anonymous-struct naming rule), tinfo_errstr 0x10028f410 (error text for a type failure), til_add_macro 0x100285ca0, til_next_macro 0x100285d80 (add / iterate macros in a til - the macro table of F253's parser), take_memory_snapshot 0x100084b60 (snapshot the memory image - the operation behind the snapshot attributes of F260 and the dirtree of F281), throw_idc_exception 0x10004c290 (raise an IDC exception - the throw path governed by set_interr_throws F296), try_to_add_libfunc 0x100229de0 (attempt to add a library function - the FLIRT apply step over plan_to_apply_idasgn F255), txtdiff_t_diff_mod 0x100161750 (diff a modified text - sibling of strdiff_t_serialize F306), toggle_bnot 0x10007ebf0, toggle_sign 0x10007ec10 (toggle the bitwise-not / sign display of an operand), trim 0x1003c60d0 (trim whitespace - companion of skip_spaces F305), trim_jtable 0x100148770 (trim a jump table - the last jump-table fix-up next to F291's same_value_jpt), unbind_event_handler 0x1003ca900 (the single-handler form of F260's unbind_event_source_all). Alias note: tinfo_get_func_frame resolves to the SAME get_func_frame 0x1000e2560 documented in F282 - the alias was already recorded there and is now re-confirmed.
### F310. Final export sweep (58 names) - closes the ida.dll export list. Events/notification: unbind_event_handler_all 0x1003ca9c0 (same body as F260's unbind_event_source_all), unhook_event_listener 0x1000e5480, unhook_from_notification_point 0x1000e5530, unregister_post_event_visitor 0x1000e55e0 (unwiring of the event fan-out of F286). Debug memory: unlock_dbgmem_config 0x1000c0c40 (release the dbgmem lock of F293). Input: unmake_linput 0x1003bf650 (destroy a line input). Packing: unpack_dw 0x1003b8070 (32-bit unpack, inverse of F252's pack_dw), unpack_idcobj_from_bv 0x100244da0 (deserialize an IDC object, inverse of pack_idcobj_to_bv). Deregistration: unregister_custom_callcnv 0x100140d80, unregister_custom_data_format 0x1000a9bd0, unregister_custom_fixup 0x10009e260, unregister_custom_refinfo 0x10009e2b0 (the unregister twins of F286). Flags and updates: upd_abits 0x10007ecb0 (update flag bits - the counterpart of F292's set_abits), update_extra_cmt 0x100214070, vadd_extra_line 0x100214090 (extra comment lines above an address), update_fpd 0x100257220 (update the frame-pointer delta), update_func 0x100224580 (re-write a function record), update_hidden_range 0x10007ed20 (hidden (collapsed) range). Mappings and strings: use_mapping 0x1001859f0 (enable an address mapping), user2qstr 0x100425fe0, user2str 0x1004260e0 (user text to qstring / plain string - the inverse of F272's qstr2user), utf16_utf8 0x1003b3770, utf8_utf16 0x1003b3950 (the UTF conversions used by idadir F289 and all wide-API paths), vqmakepath 0x1003b5530 (varargs path join), vqperror 0x1003b40e0 (print an error through qvprintf F275). Value representation: value_repr_t__from_opinfo 0x100200710, value_repr_t__parse_value_repr 0x100188440, value_repr_t__print_ 0x1001888c0 (build, parse and print the operand-value representation - the formatting model between opinfo and print_operand F257). Vault: vault_get_action_name 0x10194ee80, vault_get_revision_postfix 0x10194ef10, vault_is_valid_email 0x10194ef40, vault_is_valid_name 0x10194f070 (vault naming/validation, siblings of F260's vault_errstr). Credentials: vcred_process_switch 0x100374700, vcred_reg_del_store_info 0x1003747a0, vcred_reg_set_site 0x1003747b0, vcred_reg_set_store_info 0x100374840, vcred_reg_should_store_info 0x100374860, vcred_write 0x100374890 (the credential store of F260's vcred_ask_user). Type checking: verify_argloc 0x10028f730, verify_tinfo 0x1000e3530 (validate an argument location / a type - the checker used by score_tinfo F291), write_tinfo_bitfield_value 0x1000e3590 (inverse of read_tinfo_bitfield_value F279), visit_edms 0x1000e9a20, visit_subtypes 0x1000e3550 (enumerate enum data members / subtypes - the traversal behind the type views). Visits: visit_patched_bytes 0x1001e8620 (iterate patched bytes - the list behind revert_byte F290), visit_snapshot_tree 0x10020bef0 (walk the snapshot tree - the traversal saved by save_dirtree F291), visit_stroff_udms 0x10007ed70, write_struc_path 0x10007edb0 (read/write a struct-offset path, pair of F279's read_struc_path). Errors: verror 0x1003af920, winerr 0x1003af980 (formatted error / last Win32 error text). Xrefs: xrefblk_t_first_from 0x1000b53f0, xrefblk_t_first_to 0x1000b5540, xrefblk_t_next_from 0x1000b5690, xrefblk_t_next_to 0x1000b56b0, xrefchar 0x1000b56d0 (the xref-block iterator used by every xref display and by op_adds_xrefs F250 - first/next for from and to, plus the xref type character). Compression: zip_deflate 0x1003cb620, zip_deflate_bytevec 0x1003cb7d0, zip_inflate 0x1003cbac0, zip_extract_archive_entry 0x1003cb810 (zlib deflate/inflate and archive extraction - the compressed-resource layer used for the .til and the vq/packed blobs). With this entry every exported name of ida.dll (1897) has dedicated decompilation evidence.
## Coverage status update (as of F532)

ida.dll export coverage is complete: tools/coverage_now.py reports 1897 of 1897 exports covered by dedicated decompilation evidence (remaining: 0), up from the ~1,100 that motivated the partial-work caveat in the limits section. The .i64 model is closed end to end: identity is a per-database random value consumed by build_snapshot_tree (F379), the header constructor is resolved (F261), the checksum descriptor rows are verified in memory (F371) and the page model is documented field by field with no per-page checksum (F465). The shipped-DLL inventory is complete at 187 DLLs (F333; the limits section above counts 69), 129 of them named for the first time there.

Plugin core chains: dwarf (F311/F324/F325), golang (F312/F313/F326), swift (F314/F420), xref_graph (F316/F420/F514), objc (F317/F418/F514), eh34 (F318/F418/F432), xnu_user/win32_user/windbg_user/gdb_user (F319-F322, vtables F430), idapython3 (F323/F420/F432), rust (F331), dalvik_user (F334/F426/F432), pdb (F327 - the full loading chain), hexmips (F514), hexx64 (F392/F402/F507).

libdwarf.dll's 345 exports are mapped into 22 families (F338). All 39 loader descriptors are documented (F335-F343, F373-F378), with core LOAD chains for ELF (F380), PE (F368), Mach-O (F362), COFF (F351), DEX (F382) and OMF (F387), and callback-level bodies for NE, SNES, DOS, RT-11, XBE, NLM, OS9, PEF, Pilot, PSX, QNX, w32run, windmp, EPOC and more (F388-F390, F393, F397-F399, F401, F403, F410, F413). All 69 processor modules have their LPH descriptors documented (F339-F367) and 31+ main tables were resolved to methods/config/netnode names, with init chains and decoders followed several levels deep in many ISAs (the 0x59 selector is confirmed on 57+ modules).

ida32.dll has more than 380 exports directly compared against ida.dll (F42-F531), all width-only or identical except SIX with genuine logic differences: init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name (the last two name-normalization cases are a coherent 32-bit design difference).

The hex decompiler's public API is fully mapped: the 625-opcode dispatcher (F402) and all 48 families characterized (F507).

Remaining depth work: the ida32 long tail (~1,500 exports still uncompared), per-function coverage inside large processor modules beyond the documented chains, and the third-party/Qt runtime DLLs (libclang, libz3, Qt6, PySide) that are inventory-only by scope.
### F311. dwarf.dll state object constructor (core chain, level 1) - FUN_1800028d0 0x1800028d0 builds the 0xad8-byte DWARF plugin object allocated by F45's init. Layout: vtable pointer at +0x00 = UNK_180070138 with a second vtable at +0x68 = UNK_180070148; three API handles stored at +8/+0x10/+0x18 from func_0x1800699ca/9d0/9d6; +0x78 initialised by FUN_180006310 with UNK_1800715c0 (size 0xb); BADADDR sentinels at +0x90 and +0x158/+0x160; config words at +0xa0 = 0x28 (stride) and +0xa8 dword = 0x4000000; vtable-ish pointers +0x98/+0xb0/+0xb8 = UNK_180070ca4 and +0x98? see file; a self-linked 0x30-byte list header (tag 0x101 at +0x18) allocated by FUN_180069ed8 at +0xe0; a 100-entry, 0x18-stride table constructed at +0x128 by FUN_180069da0 with element init UNK_1800023a0 and destructor FUN_180003cb0; a secondary vtable at +0xa88 = UNK_180070128 with back-pointer +0xa98 = the object itself; and finally the UI hook: callui_exref(0x449, &vtable_at_0x98) and, when it returns true, func_0x1800699be(0, +0xa88, object, 0) registers the object with that UI service. This is the same plugin-object idiom as F38/F39/F45/F54, now at constructor level; evidence file dll-decomp/dll_0x1800028d0_1800028d0.c.
### F312. golang.dll state object constructor (core chain, level 1) - FUN_180001130 0x180001130 (F84's init) allocates 0x220 bytes and calls FUN_180001d30 0x180001d30. The constructor lays out seven vtables in the object: +0x00 = UNK_180019448, +0x68 = UNK_180018410, +0x80 = UNK_180018420, +0x98 = UNK_180018430, +0xa8 = UNK_180019430, +0xc8 = UNK_180019458, +0xd0 = UNK_180019470, each paired with a back-pointer to the object itself at +0x78/+0x88/+0xa0/+0xb0/+0xb8/+0xd8; three API handles at +8/+0x10/+0x18 from func_0x1800142a9/42af/42b5; a self-linked 0x30-byte list header (tag 0x101 at +0x18) from FUN_1800143cc stored at +0x130; a stride field +0x140 = 8; a dense BADADDR sentinel block +0x148..+0x1e8 (gaps at +0x150/+0x160/+0x170/+0x180/+0x190/+0x198/+0x1a0/+0x1a8/+0x1b0/+0x1b8/+0x1c0/+0x1c8/+0x1d0/+0x1d8/+0x1e0 hold 0); config words +0x204 dword = 0x1010000 and +0x208 dword = 0x100; and a final call to FUN_180008840 0x180008840 which completes the registration. Same plugin-object idiom as F311 (dwarf), F45, F84. Evidence: dll-decomp/dll_0x180001d30_180001d30.c.
### F313. golang.dll service registration and path-list setup (core chain, level 2) - FUN_180008840 0x180008840, called at the end of F312's constructor. Guarded by a byte flag at +0x20a (once-only). Step 1: func_0x000180014297(UNK_18001cd04, 1, UNK_1800180e0, 3, 0, 0, 0, object) - a named-service/action registration passing a 3-entry callback table and the object as context. Step 2: func_0x0001800142c7(UNK_18001cd04) fetches the registered string back; it is copied into a qstring (grow, memcpy, NUL) and then SPLIT on the separator at UNK_18001cd0c into a qvector of 0x18-byte qstring elements (the standard ptr/len/cap layout) - i.e. a path-list or name-list is parsed into the object. The identity of the registered name string is not yet resolved: no GOROOT/GOPATH literal exists in golang.dll (only gopclntab/pclntab at file offset 0x15e49), so the name must be built at runtime or stored in another section - marked inferred. Evidence: dll-decomp/dll_0x180008840_180008840.c.
### F314. swift.dll state object constructor (core chain, level 1) - the descriptor dump (swift-plugin-struct.txt) gives PLUGIN 0x180022000 with qword0 0x10000000384 -> version 0x384 (900), flags 0x100, name String Swift, init 0x180002110. FUN_180002110 0x180002110 first gates on the input file type via func_0x180015c25(5): only types 0x19, 0x12 and 0xb proceed (three accepted object formats), then allocates 0x1f0 bytes and calls the constructor FUN_180002bd0 0x180002bd0: vtables +0x00 = UNK_18001aa00, +0xa8 = UNK_18001a9d0, +0xc0 = UNK_18001a9e0, +0xd8 = UNK_18001a9f0 (back-pointers +0xb0/+0xc8/+0xe0 to the object); three API handles at +8/+0x10/+0x18 from func_0x180015d1b/d21/d27; BADADDR sentinel at +0x68; a 0xb0-byte zeroed block at +0x108; two self-linked list headers (tag 0x101 at +0x18) of 0xa0 and 0x88 bytes at +0x1b8 and +0x1c8 from FUN_180015f48; func_0x180015c31(param_1+0x68, UNK_18001c188, 0, 1) then FUN_180010450(param_1); finally it inspects the qstring at +0x70/+0x78 and branches when its length is >= 2 (the plugin reacts to a string set earlier, probably a file extension or option). Level 2 of the chain: the constructor tail formats a runtime value from func_0x180015e17(0) into a 0x104-byte buffer at 0x180022640 (format UNK_18001abd8), calls FUN_180013090(param_1+0x11, path, &out) to resolve it, warns through FUN_180012f00(UNK_18001c518, ...) when that fails, registers three actions with func_0x180015d0f(1/0/3, param_1+0x15/+0x18/+0x1b, object, 0), and finishes with func_0x180015d2d(0x180022620, object). Same plugin-object idiom as F311 (dwarf) and F312 (golang). Evidence: dll-decomp/dll_0x180002110_180002110.c and dll_0x180002bd0_180002bd0.c.
### F315. ida32 vs ida64 round 5: eight more exports (swarm ida32-w1) - get_func 0x100218bf0 vs 0x100223cd0 (42 diff lines), get_segm_name 0x1000819b0 vs 0x1000844b0 (20), get_tinfo 0x1001fac20 [thunk to impl 0x1001f9d90] vs 0x100204790 (40), set_tinfo 0x1001fac60 vs 0x1002047d0 (6), setinf 0x1001d9580 vs 0x1001e28a0 (10), getinf_buf 0x1001d92c0 vs 0x1001e25d0 (10), setinf_buf 0x1001d9640 vs 0x1001e2970 (10), netnode_getblob 0x100356540 vs 0x100364070 (6). ALL EIGHT differ in width only, after address normalization: the -0xc0 kernel-global shift (+0x5a8 vs +0x668; +0x5e8 vs +0x6a8), the -0x58 inf-table shift (+0x208 vs +0x260), the -0xbc db field (+0x514 vs +0x5d0), 4- vs 8-byte EA/node fields (func_t element layout 8 bytes smaller; get_tinfo compares two 32-bit EAs where ida.dll compares two 64-bit EAs) - with raw-byte disassembly confirmation for get_func and the get_tinfo thunk/implementation (DumpRange.java dumps). No logic difference; neither init_database's is_cvt64 block nor save_database's guarded flush has an analogue here. Running total: 25 ida32.dll core exports compared, only init_database and save_database show whole-code-path differences. Worker evidence: ida-re/evidence/ida32-w1-findings.md.
### F316. xref_graph.dll state object constructor (core chain, level 1) - FUN_180001000 0x180001000 (F49's init) first checks a UI capability with callui_exref(0x35) and returns 0 when absent, then allocates a 0x738-byte object and calls FUN_1800016c0 0x1800016c0. The constructor sets the main vtable at +0x00 = UNK_180023470 with a second table at +0x68 = UNK_180023488, three API handles at +8/+0x10/+0x18 (func_0x18001e188/e18e/e194), and then lays out a long series of identical 10-qword configuration blocks: each block is {vtable-or-callback pointer (e.g. UNK_180022e38, UNK_180022e88, UNK_180022ed0, UNK_180022f18), a paired UNK_180022e18/e60/eb0/ef8 pointer, a back-reference to the block itself, a dword size 0x40, a count 1, a dword sentinel -1, and a dword 4}. This repeating pattern is the widget/option table of the graph view (each block an independently constructed sub-widget), matching the plugin-object idiom of F311-F314. Evidence: dll-decomp/dll_0x180001000_180001000.c and dll_0x1800016c0_1800016c0.c.
### F317. objc.dll state object constructor (core chain, level 1) - FUN_180001310 0x180001310 builds the 0xB58-byte Objective-C plugin object allocated by F54's init. Layout: main vtable UNK_1800249d8 at +0x00; three API handles at +8/+0x10/+0x18 (func_0x180020be2/be8/bee); BADADDR at +0x68; an embedded sub-object at +0x70 constructed by func_0x180005670(param_1+0xe, param_1) and a second at +0x368 by FUN_180017100(param_1+0x6d, param_1); a dword limit 10000 at +0x724; then two vtable clusters - UNK_1800248a8 at +0x730 followed by twelve BADADDR sentinels (+0x738..+0x790), and UNK_1800248c0 at +0x7a8 followed by another twelve (+0x7b0..+0x808); config block with stride 0x28 at +0x820, paired pointers UNK_1800253bc at +0x830/+0x838 and dword 0x4000000 at +0x828; vtable UNK_180024938 at +0x818 with back-pointer +0x840; and a count 1 at +0x850 with UNK_1800248d8 at +0x848. The two sentinel-filled clusters are the selector/message caches the plugin probes (each slot BADADDR until a selector is interned). Evidence: dll-decomp/dll_0x180001310_180001310.c.
### F318. eh34.dll state object and exception-record reader (core chain, level 1) - FUN_180051800 0x180051800 (the documented init) is processor-gated: it reads the processor descriptor via func_0x1800550ba, requires func_0x1800550ae(3,4), processor type property func_0x180055072(5) == 0xb (ARM), and register-width property (99) not 0xb0/0x100; then it locks UNK_18005fa20, allocates 0xdb0 bytes, constructs FUN_1800533f0 and publishes the object with set_module_data(0x18006b280, obj). The constructor FUN_1800533f0 0x1800533f0 sets vtable UNK_18005fa10 at +0x00, three API handles at +8/+0x10/+0x18 (func_0x1800550ba/50c0/50c6), an embedded sub-object at +0x68 via FUN_180051930(param_1+0xd, param_1), then OPENS A STREAM with func_0x180054f46(..., UNK_18005ec80, 0, 0) and reads a 0xf8-byte record: it validates the read length == 0xf8, a non-zero field uStack_a8 with uStack_a8 < iStack_a4 + uStack_a8 (a bounds pair), queries func_0x180055072(0x5d), seeks func_0x180054f64(stream, -2, 0x41), and checks the record magic sStack_120 == 0x20b before consuming the record - this is the ARM EHABI (exception-handling ABI) .ARM.exidx/.eh_frame reader that gives eh34 its name. It then initialises two sub-objects with FUN_180050680(param_1+0x66, ...) and FUN_180050680(param_1+0xf4, ...) and walks with FUN_18000a080. Evidence: dll-decomp/dll_0x180051800_180051800.c and dll_0x1800533f0_1800533f0.c.
### F319. xnu_user.dll init inlines its constructor (core chain, level 1) - FUN_1800011a0 0x1800011a0 does not delegate: it allocates the 0x9f8-byte plugin object itself with func_0x18004fee5(0x9f8), installs the three API handles at +8/+0x10/+0x18 from func_0x18004ffc3/ffc9/ffcf, and zero-fills +0x20..+0x60 before continuing into the Mach-O/kext loading model (the same architecture as F311-F318, with the constructor merged into the init). The later part of the function is the xnu kernel-cache/kext segment setup already evidenced at descriptor level; this entry records that the object lifetime begins entirely inside init - there is no separate FUN_ ctor to follow, unlike dwarf/golang/swift/objc/eh34. Evidence: dll-decomp/dll_0x1800011a0_1800011a0.c.
### F320. win32_user.dll init inlines its constructor (core chain, level 1) - FUN_180001310 0x180001310 allocates the 0x630-byte state object itself (func_0x180020550(0x630)), installs API handles at +8/+0x10/+0x18 (func_0x1800205c2/5c8/5ce), sets vtables UNK_180023ee8 at +0x00 and UNK_180023f20 at +0x68, and fills an embedded config record: first byte 0x1f, strings UNK_180023ff4/UNK_180023ffc, a magic 0x23fa184d0000, function pointers 0x18002cb30 and 0x18002cb70, dwords 0x4c and 0x1000 and 0x10000, a self-referential byte pointer at +0xc0 -> +0xd1 (value 0xcc) and a byte 1. It then calls FUN_180007090(puVar7+0x1c), registers with the debugger core func_0x1800205d4(0x18002dca0, object), and when the global debug flags (debug_exref & 0x10000) are set, formats and emits a diagnostic through FUN_180004e70(&..., UNK_180023710, version, UNK_1800236a7 or UNK_180023708) and FUN_180003730(UNK_180023fb0, text). Finishes with FUN_1800135e0; on failure it destroys the object through its vtable slot +8. Same inline-constructor pattern as F319 (xnu_user). Evidence: dll-decomp/dll_0x180001310_180001310.c.
### F321. windbg_user.dll init inlines its constructor (core chain, level 1) - FUN_180001330 0x180001330 allocates the 0x1078-byte WinDbg session object inline (func_0x180020c60(0x1078)), installs the API handles at +8/+0x10/+0x18 (func_0x180020d0e/d14/...), and proceeds to build the DbgEng client model (the debugger plugin object idiom of F320/win32_user and F319/xnu_user, with the constructor merged into init). The 0x1078 size makes it the largest of the debugger state objects seen (win32_user 0x630, xnu_user 0x9f8). Evidence: dll-decomp/dll_0x180001330_180001330.c.
### F322. gdb_user.dll init inlines its constructor (core chain, level 1) - FUN_1800011e0 0x1800011e0 allocates the 0x898-byte GDB session object inline (func_0x180038a95(0x898)), installs the API handles at +8/+0x10/+0x18 (func_0x180038b73/b79/b7f), and continues into the GDB remote-protocol client setup. Completes the debugger-plugin family at constructor level: win32_user 0x630 (F320), xnu_user 0x9f8 (F319), windbg_user 0x1078 (F321), gdb_user 0x898 (this entry) - all four use the same inline-constructor idiom instead of the separate FUN_ ctor seen in dwarf/golang/swift/objc/eh34/xref_graph (F311-F318). Evidence: dll-decomp/dll_0x1800011e0_1800011e0.c.
### F323. idapython3.dll state object and executor (core chain, level 1) - descriptor facts: PLUGIN 0x180020010, qword0 0x19000000384 -> version 0x384 (900), flags 0x190, name IDAPython, file ext py, init 0x180001c90, run 0x1800012d0. FUN_180001c90 0x180001c90 allocates a 0x4a0-byte object (qalloc_or_throw), stores the kernel handles get_ph()/get_ash()/get_eah() at +8/+0x10/+0x18, sets vtables PTR_FUN_180018b10 at +0x00, PTR_FUN_180018b20 at +0x68, PTR_FUN_180018b00 at +0x78 (back-pointer +0x88), config words 0x1010001 at +0xb4, 0x101 at +0xb8, 0xff at +0xba, zeroes 0x390 bytes at +0x108, sets word 0x100 at +0x498 and byte 0 at +0x49a; it then checks the global Python C-API table DAT_180020328 and calls interr(0x7797) (non-returning) when the table is missing and no debugger is attached. FUN_180004210 0x180004210 is the executor: it calls API-table slots +0x230, looks up the __main__ module via +0x248, and proceeds with the dict/globals accessors at +0x2d0 to run a Python statement/expression with the given context arguments - the entry behind every IDAPython action and extlang command. Evidence: dll-decomp/dll_0x180001c90_180001c90.c and dll_0x180004210_180004210.c.
### F324. dwarf.dll main vtable resolved (core chain, level 2) - a new helper script (tools/ghidra-scripts/DumpQwords.java) dumps qwords with symbol resolution. The vtable at UNK_180070138 (F311's +0x00 slot) has 7 code slots followed by a string block: [0] FUN_1800105e0, [1] FUN_1800047b0, [2] 0x18000a190, [3] 0x1800044b4, [4] FUN_1800044f0, [5] 0x18000b4e0, [6] FUN_18000b4f0; then the ELF diagnostic strings Unknown ELF class %d should be %d for 32-bit, %d for 64-bit and Unknown ELF byte sex %d should be %d for LSB, %d for MSB. Slot 0 FUN_1800105e0 0x1800105e0 is therefore the main DWARF/ELF load entry: a large function (0x8c8-byte frame) that receives the object and an int mode, validating the ELF class/byte-sex before parsing. This ties the dwarf plugin's runtime to the ELF container model and gives the real functional entry point of the plugin (past descriptor/init). Evidence: ghidra-dwarf-vtable.log and dll-decomp/dll_0x1800105e0_1800105e0.c.
### F325. *Correction* to F311 - the dwarf +0x68 pointer is not a second vtable: UNK_180070148 = 0x180070138 + 0x10, and the dump of 0x180070148 reproduces entries [2]..[6] of the main table (0x18000a190, 0x1800044b4, FUN_1800044f0, 0x18000b4e0, FUN_18000b4f0) followed by the same ELF strings. So the object stores a SUB-INTERFACE view at +0x68 pointing two slots into its main vtable, not an independent table. Same reading likely applies to the other plugin objects where a +0x68 table pointer was recorded (golang F312, swift F314, objc F317, xref_graph F316) and those entries should be re-read the same way: the pattern is one vtable plus interior interface pointers.
### F326. Follow-up to F325: golang's tables checked - UNK_180018410 (the +0x68 table recorded in F312) is an INDEPENDENT table, not an interior pointer: it holds 6 code slots [FUN_180009b40, FUN_180002f30, FUN_180009f50, FUN_180002f30, FUN_180008040, FUN_180003100] before its own string block (%a: golang...). The main golang table UNK_180019448 holds 2 code slots [FUN_180013ac0, FUN_180002f70] followed by the golang:detect_and_parse strings. So the interior-pointer pattern of F325 is confirmed only for dwarf; golang really has separate interface tables. Evidence: ghidra-golang-vtable.log and ghidra-golang-vtable2.log.
### F327. pdb.dll core loading chain (swarm pdb-deep) - extends F47 from descriptor/init to the full reader. Descriptor PLUGIN 0x18006d000 v900 flags 0x111, init 0x180001010: qalloc_or_throw(0x200) -> ctor FUN_1800035c0 -> option parser FUN_1800146d0 (get_plugin_options(pdb) split on ':': off disables [status byte 1], msdia sets +0x1cc=1, pdbida +0x1cc=2, fallback/nofallback set +0x1d0; unknown option prints Wrong option for the PDB plugin + swi(3)) -> callui(0x449, obj+0x1e8) + set_module_data(0x18006d280). Loader object layout (0x200 bytes): vtable A 0x180054110 at +0 [slots 0x180026670, 0x180005390, 0x180013ac0, 0x180004fdc], get_ph/get_ash/get_eah at +8/+0x10/+0x18, vtable B 0x180054120 at +0x68 (event-listener sub-interface, hooked by hook_event_listener(0, obj+0x68, obj, 0)), dword 0x5d8a at +0x188, provider default 2 at +0x1c0, override +0x1cc, MSDIA fallback +0x1d0, list sentinel +0x1d8 (0x40 bytes, marker 0x101), sub-object at +0x1e8 (vtable 0x180059cc0, back-pointer +0x28). Load entry FUN_180026670 dispatches on the load reason: case 4 reads \$ dbg_params via netnode_supval (interr(0x7777)+swi(3) on short read unless under_debugger), case 3 reads the \$ pdb netnode (altval 0x41, supstr 0x53, stricmp pdb, flags 0x10 toggle), case 0 locates the PDB with FUN_180008c30 (\$ PE header altval -2; callui(0x1e) enumeration with callback FUN_18000c4a0 reading attrs 0x14/0x1e; .pdb extension match stored in rec[0..2] else rec[3..5]), case 1 uses FUN_18000eb90; then apply FUN_1800078b0: provider branches PDBIDA (logs PDB: using PDBIDA provider; FUN_18002a800->FUN_180009b60->FUN_18002a010 loop) or MSDIA (0x68-byte file object FUN_180014060, error table 0x180053b80 mapping the 0x8009xxxx range, special -0x7fffbffe = MS DIA SDK is not installed); result stored with netnode_supset(node,0,&result,8,0x41). Per-file wrapper FUN_180009b60 builds the 0x90-byte type-import context FUN_1800038c0 (vtable 0x1800591c8, five self-linked list sentinels, idati +0x78, file descriptor +0x80) and drives the import driver FUN_180009190 (type classes 0xc/0xb/0x11, symbol loop, finalizer FUN_18000bd80 building vftables). File open FUN_180014060: CoInitialize guarded by 0x18006d288, DIA loaded by FUN_18000ad30 (CoCreateInstance over CLSID table 0x18006d040, else LoadLibraryA of msdia140..71.dll [strings 0x180054030..0x180054090] + DllGetClassObject 0x180063f98), symsrv.dll option save/restore for symbol servers, session open FUN_1800094f0 (loadAndValidateDataFromPdb with GUID/sig/age, fallback loadDataFromPdb on mismatch), machine-type to compiler-id map (0x14c/0x1f1->0x44, 0x1c0/0x1c2->0x65, 0x1c4->0x68, 0x1f0->0x43, 0x1f2->0x45, 0x200->0x80, 0x8664->0xd0, 0xaa64->0xf6, else 3). Provider selection FUN_180013130/FUN_180012eb0 (vttables 0x180058ba0 and 0x180058bb8). Module map: enumeration FUN_18000cb40/CF30 with FUN_18000ca40 lower_bound, lazy load FUN_180013b80 (PDBSRC: loading symbols...), node 0x90 bytes with start +0x20, name +0x28, size +0x58, limit +0x60, loaded +0x68; erase FUN_18000c400; map-overflow traps FUN_180006d50+swi(3) at 0x1c71c71c71c71c7 and 0x3ffffffffffffff. Event listener FUN_180013ac0 (event 0x5e, 0x60 with cvt64_node_supval_for_event), destructor FUN_180005390 (callui(0x44a), clr_module_data, remove_event_listener). Reader paths confirmed by strings: dbghelp (SymEnumSymbols), MSDIA, native raw-MSF PDBIDA (Microsoft C/C++ MSF 7.00 at 0x18005b8a0 etc.), symbol server (_NT_SYMBOL_PATH, msdl.microsoft.com). Full detail: ida-re/evidence/pdb-deep-findings.md.
### F328. dbg.dll vtable contents resolved (core chain, level 2 of F39) - dumping the table from F39 (DumpQwords.java): the main vtable at 0x18000ccd8 has two code slots, FUN_180008c90 0x180008c90 and FUN_180001810 0x180001810, and is immediately followed at 0x18000cce8 by the auxiliary table with FUN_180007380 0x180007380 and FUN_180001690 0x180001690. Right after them in .rdata come the netnode name strings \$ NE header and \$ PE header - the very netnode names consumed by the PDB loader in F327 (its altval -2 read) and by the loader metadata path - then more pointers {FUN_180001770, guard thunk, LAB_180007850, FUN_1800089d0}. So F39's module object exposes exactly two virtual operations plus two auxiliary ones, and its data neighbours are the debug-header netnode names it manages. Evidence: ghidra-dbg-vtableA.log and ghidra-dbg-vtableB.log.
### F329. idaclang.dll descriptor resolved and state object (core chain, level 1) - the PLUGIN export at 0x180020050 dumps as qword0 0x11000000384 (version 0x384 = 900, flags 0x110 - matching the packed value recorded earlier), init FUN_1800011a0 0x1800011a0, plus data pointers at [6]/[8]/[9]/[10]/[11] and small constants 5 / 0x100 at [12]/[13]. FUN_1800011a0 allocates 0xd0 bytes (func_0x18001483e) and calls the constructor FUN_1800011e0 0x1800011e0, publishing the object with set_module_data(0x1800201e0, obj) through an unrecovered jump table. The constructor stores an API handle at +8 (func_0x18001488c) and then builds a long series of embedded descriptor records (many repeated stack triples), the same plugin-object idiom as F311-F314/F317-F323 now applied to the Clang-based source-language parser plugin. Evidence: ghidra-idaclang-desc.log, dll-decomp/dll_0x1800011a0_1800011a0.c and dll_0x1800011e0_1800011e0.c.
### F330. hex decompiler-module init chain and license gate (shared code base) - hexarm init FUN_180225d80 0x180225d80 builds a one-entry descriptor array pointing at UNK_1802e8120 and calls the registrar FUN_180228740 0x180228740, which is just an indirect call of the first slot. The table at 0x1802e8120 holds [0] FUN_180228680 0x180228680 (the real init) and [1] FUN_180228f30 0x180228f30, followed by the decompiler's registry/license strings (SupportExpriDDisplayed, AUTHORIZED REGISTRY HEADER...). FUN_180228680 allocates 0x5a8 bytes, constructs it with FUN_180226f80, and then runs the LICENSE EXPIRY CHECK: it calls FUN_18022b230 on the license object (field +0x69 of the state), gets the current time with _time64(0), and when the expiry field at +0x50 is non-zero and the state +0x4c is zero, computes expiry - now; if expired it formats a 0x400-byte message (UNK_1802e7ff0/UNK_1802e8130), parses the stored date (func_0x1802bc3a5), and if more than 0x93a80 seconds (7 days) past expiry calls FUN_1802285b0 with the warning strings UNK_1802e36e0/UNK_1802e83c4 and UNK_1802d2a39 - the same logic in every hex module because they share one code base (F27/F30/F57/F104). This is the gate that decides whether the decompiler runs or only warns. Evidence: ghidra-hexarm-table.log, dll-decomp/dll_0x180225d80_180225d80.c, dll_0x180228740_180228740.c and dll_0x180228680_180228680.c.
### F331. rust.dll core chain (swarm rust-deep) - descriptor PLUGIN 0x180009000: version 900, flags 0x101 (MOD|MULTI), name Rust language helper, extension rust, netnode name \$ rust, init 0x180001010. Init: qalloc_or_throw(0xd8) -> ctor FUN_180001040 (allocation failure is a C++ throw, not a null return). Object layout: main vtable 0x180006540 {FUN_180002c90, FUN_180001650} at +0; get_ph/get_ash/get_eah at +8/+0x10/+0x18; std::string demangler path +0x68; HMODULE librustdemangle.dll +0x80; rust_demangle_callback +0x88; listener-1 vtable 0x180006520 at +0x90 (invoke FUN_180002660, back-pointer +0xa0); listener-2 vtable 0x180006530 at +0xa8 (invoke FUN_180002690, back-pointer +0xb8); address-size helper +0xc0; netnode flags dword +0xc8 (bit 0 = strlits_done); ANALYSIS_OPTIONS +0xcc; address-size class +0xd0 (0x10/0x20/0x40, initial 0x40); config-loaded byte +0xd4; enabled tri-state +0xd5 (0xff auto, 0 off, 1 on); demangler-enabled byte +0xd6. Ctor steps: config load FUN_180002260, default path idadir(0)+librustdemangle.dll via qmakepath, demangler load FUN_180003d70 (warning through callui(0x18,2,...) on failure), hook_event_listener(3, +0x90) and (0, +0xa8), +0xcc = 1, and when enabled netnode_check(\$ rust)+altval(-1,'A') -> +0xc8. Vtable dispatch: FUN_180002c90 mode 0 -> options dialog FUN_180001830, mode 1 -> strlit work FUN_180002930; destructor FUN_180001650 (FreeLibrary, clr_module_data, remove_event_listener x2, qfree guarded by _guard_check_icall for bit 2). Listener-2 events: 0x5e register modmerge handlers for Plugins/Rust, 2/4/5 recompute address-size, 0x3e demangle, 0x56 reload flags. Config loader reads read_config2(rust, table 0x1800063f0: ENABLE_RUST->+0xd5, ANALYSIS_OPTIONS->+0xcc, DEMANGLER_ENABLED->+0xd6, DEMANGLER_PATH->+0x68), registry override RustDemanglerPath, and get_plugin_options(rust) split on ':' honoring on/off - any other token is a trap: verror + swi(3). Auto-detection FUN_180001e70: true when get_name_ea(BADADDR, rust_begin_unwind) resolves or bin_search finds rustc- in segments __const/.rodata/.rdata. Full detail (20+ functions, offsets, traps): ida-re/evidence/rust-deep-findings.md.
### F332. ida32 vs ida64 round 6: the nine top-ranked exports (coordinator pass) - decompiled from ida32.dll in the shared project (imported this session; image base 0x10000000) after a normalized comparison against their ida.dll twins in dll-decomp: netnode_check 0x1003563c0 vs 0x100363ef0 (10 diff lines of 27), get_db_byte 0x100079ce0 vs 0x10007c560 (6 of 19), validate_idb 0x1002f9660 vs 0x1003061f0 (34 of 83), save_database 0x100201820 vs 0x10020b7f0 (75 of 165/168), add_segm_ex 0x100204990 vs 0x10020eb70 (2 of 12), and four with substantial differences: add_func_ex 0x1002182b0 vs 0x1002231e0 (360 diff lines, 257 vs 207 decompiled lines), netnode_lower_bound 0x100356780 vs 0x1003642b0 (121, 74 vs 81), netnode_start 0x100356a30 vs 0x100364570 (83, 48 vs 67), netnode_next 0x1003567d0 vs 0x100364300 (81, 39 vs 70). Spot-check of netnode_next: width-only - the kernel global is +0x5e8 in ida32 vs +0x6a8 in ida.dll, the request-buffer fields sit 8 bytes lower (+0x2d/+0x34/+0x35 vs +0x35/+0x40), the node number is byte-swapped as a 32-bit value instead of the 64-bit rotate sequence, and the return is CONCAT71; one open question is that the 16-bit request-length abort appears inline only in the 64-bit build. add_func_ex's extra 50 lines are dominated by stack-local splits in the 32-bit frame, not yet classified. Evidence: ghidra-ida32-batch1.log and the dll_<name>_<addr>.c files in dll-decomp.
### F333. Complete shipped-DLL inventory (187 DLLs, extends the earlier 69-DLL count) - a recursive sweep of C:\Program Files\IDA Professional 9.3 found 187 distinct DLLs; the full list with sizes and file versions is saved at ida-re/evidence/dll-inventory.tsv. Distribution by directory: procs 69 (processor modules: x86/mips/arm families plus 78k0, ad218x, alpha, avr, c166, dsp56k, f2mc, fr, h8, h8500, hppa, i196, i51, i860, i960, ia, kr1878, lx, m16c, m32r, m65, m65816, m740, m7700, mc6812, mc6816, mc68k, mc8, nds32, nec850, oakdsp, pdp11, pic, pic16, riscv, rl78, rx, s390, sam8, sbn, sh3, sparc, st20, st7, st9, tms32028/54/55/c1/c3/c5/c6, tricore, unsp, xa, xtensa, z8, z80 ...), plugins 51 (the plugin set documented in F26-F139 plus imageformats/bochs/iconengines/platforms/styles subfolders), loaders 39 (amiga, aof, coff, dex, dos, dump, elf, epoc, geos, intelomf, java/javaldr, lx, macho, mas, ne, nlm, omf, os9, pe, pef, pilot, psx, qnx, rt11, snes, w32run, wasm/wasmldr, windmp, xbe ...), 18 at the install root (ida.dll, ida32.dll, idalib.dll, idalib32.dll, libclang, libdwarf, librustdemangle, libSwiftDemangle, libz3, clp64, seven Qt6 DLLs), 3 imageformats, 2 bochs, and the Python/Qt runtime DLLs under python\ (pyside6.abi3, shiboken6.abi3). Of these, 129 were never named in this report before this entry; they are now covered at inventory level (name, size, version) and remain unanalysed at code level - the honest scope boundary.
### F334. dalvik_user.dll core chain (swarm dalvik-deep) - the DEX debugger path at function level: init 0x1800010b0 -> constructor 0x18000a740 (debugger_t at plugmod+0xe0, vtable 0x18004b270) -> dex_info container 0x18000ae20 -> netnode caches \$ dex_meta / \$ dex_cmn / \$ dex_var (0x180021180, 0x180020a00) -> class/method lookup (0x1800138b0, 0x180021980, 0x18001f800) -> EA-to-source-item resolution (0x18000f160, 0x1800141c0, 0x18001fd80, 0x18001f3d0, 0x180020de0) -> attach/JDWP (0x1800052e0, 0x1800180e0, 0x180034370, 0x180039390) and the IDC register-tracking path (0x18004b4f0/0x18004be70 -> 0x180007710, 0x18001aa80, 0x18001caf0, 0x18001c540, 0x180007b90, 0x180008020), plus dispatcher 0x180005650. Trap paths: interr codes 0x45e, 0x470, 0x4e89, 0x4e8a, 0x4e90, 0x5f2, 0xd0d with swi(3) fallbacks and /GS stack cookies. This is the full Dalvik debug-info reader behind the plugin descriptor documented earlier - the DEX metadata netnodes mirror the .i64 netnode storage of F28/F123, and the register-tracking path connects to the register-value engine of F283. Full detail: ida-re/evidence/dalvik-deep-findings.md.
### F335. ELF loader (loaders\elf.dll) LDSC descriptor resolved - elf.dll exports exactly one symbol, the LDSC loader descriptor at 0x14006e030 (image base 0x140000000). Its qwords: [0] 0x384 (version 900); [1] FUN_1400224f0, [2] FUN_1400218f0, [3] FUN_140021950 - the three loader callbacks; [6] 0x1400543e0 with size 0x10000; [11] 0x1400543e8 with size 0xbfff2; [16] 0x1400543f0 with size 0xafff1 (the extension/format data tables). Callback identification by decompilation: FUN_1400224f0 0x1400224f0 is the LOAD path - it parses the input through FUN_140023ea0 and FUN_140023bc0 into stack structures (a 0x1f0-byte ELF header view plus a 0x240-byte context) and calls the ELF header parser FUN_140041eb0, with a stack cookie from 0x14006e100; FUN_1400218f0 0x1400218f0 is the SAVE/container path - FUN_140023bc0(param_1, param_2) builds the container, then FUN_140035780 and FUN_1400247a0 write and finalize it; FUN_140021950 0x140021950 is the third (large) callback taking an address and an option block (the load-with-options or archive entry). This is the first loader analysed at entry-point level; the ELF loader is the counterpart of F327's PDB reader on the input side. Evidence: ghidra-elf-ldsc-table.log and dll-decomp/dll_0x1400224f0_1400224f0.c, dll_0x1400218f0_1400218f0.c, dll_0x140021950_140021950.c.
### F336. PE loader (loaders\pe.dll) LDSC descriptor resolved - LDSC at 0x14002e000 (image base 0x140000000): qword0 0x100000384 -> version 0x384 (900), flags 1; [1] FUN_140001be0 0x140001be0, [2] FUN_140001000 0x140001000, [4] FUN_140001fe0 0x140001fe0 - the three loader callbacks; -1 sentinels at [6]/[7] and 0x8000 at [8] (the maximum image size hint). FUN_140001be0 takes (context, address, int* format) - the ACCEPT/format-detection callback that fills the format code; FUN_140001000 is the main LOAD entry (lowest RVA in .text, the loader's first export callback); FUN_140001fe0 is the third callback (save/rebuild path). Together with F335 (ELF) this gives entry-point-level documentation for the two most important loaders; the PE loader is the one that produced every ida.exe/idb input in this report. Evidence: ghidra-pe-ldsc-table.log and dll-decomp/dll_0x140001be0_140001be0.c, dll_0x140001000_140001000.c, dll_0x140001fe0_140001fe0.c.
### F337. Mach-O loader (loaders\macho.dll) LDSC descriptor resolved - LDSC at 0x14004b000 (image base 0x140000000): [0] 0x384 (version 900); [1] FUN_1400012e0, [2] FUN_140001000, [4] FUN_140001960 - the three loader callbacks; data pointer table at [6]-[11] = 0x14003cc58, 0x14003cc68, 0x14003cc78, 0x14003cc88, 0x14003cca0, 0x14003ccb8 (the Mach-O magic/fat-header accepted-format table). FUN_1400012e0 0x1400012e0 is the ACCEPT callback (returns the format code through its third argument, walking the magic table); FUN_140001000 0x140001000 is the LOAD entry; FUN_140001960 0x140001960 is the third callback (save/rebuild). Loader entry points documented for ELF (F335), PE (F336) and Mach-O (this entry) - the three container formats IDA reads on this platform. Evidence: ghidra-macho-ldsc-table.log and dll-decomp/dll_0x1400012e0_1400012e0.c, dll_0x140001000_140001000.c, dll_0x140001960_140001960.c.
### F338. libdwarf.dll API mapped by family (swarm libdwarf-deep) - all 345 export-table entries (344 unique; dwarf_get_CHILDREN_name appears twice) grouped into 22 families: init/finish 43, name tables 43, frames/CFI 35, attributes/forms 32, line tables 31, DIE 29, macros 14, gdbindex 14, str/addr 13, loclists 12, ranges 12, leb128/CRC 11, dnames 10, errors 8, pubnames 8, xu-index 6, CU header 6, abbrev 5, aranges 5, gnu-index 4, misc 2, debug_sup 1. Nineteen representative functions were decompiled and documented (dwarf_init_b, dwarf_attr, ...). Key internals: the Dbg section magic 0xebfdebfd at the start of every debug section, the error model (error code + string through a 0x6f-byte static message table), and the tracked-allocator header magic 0xfeadbeef in front of every heap block - the allocator whose free path pairs with the qfree family of F266. Attribute/DIE/compilation-unit record layouts and the trap/error codes (0x17, 0x3e, 0x51, 0x60, 0x68, 0x70, 0x141, 0x14b, 0x1c3, 0x1d1 ...) are recorded in the evidence file. This is the DWARF consumer library that the dwarf plugin (F45/F311/F324) links against. Evidence: ida-re/evidence/libdwarf-deep-findings.md.
### F339. Processor-module descriptor layout - z80.dll LPH at 0x130010000 (procs image base 0x130000000; LPH is the processor_t handle, the procs counterpart of plugins' PLUGIN and loaders' LDSC). First 0x140 bytes dumped: [0] 0x100000384 (version 0x384 = 900, flags 1); [1] 0x000200020000 and [2] 0x0000000800000008 (numeric processor capabilities - bits per byte and related counts); [3]/[4]/[5] data pointers 0x13000da30/da88/d970; [6] FUN_130005770 0x130005770 (first code pointer - the assembler/disassembler entry); [8]-[10] the small ASCII fragments 0x32/0x34/0x33 decoding to the register-name text 42 / 3 / 23; [24] 0x00002b992ddfa232 and [32] 0xffffd466d2205dcd (fixed magic constants in the descriptor); [33] 0xffffffff80000000 (the address mask of the 32-bit z80 address space, i.e. -0x80000000), [34] 0xffffffffffffffff (BADADDR); [35] 0x0000000200000001, [36] 0x0000000000080000, [37] 0x0000000002000000 (feature flags). This documents the procs-level descriptor layout on a small representative module; all 69 processor modules share the LPH export shape. Evidence: ghidra-z80-lph-table.log.
### F340. Follow-up to F332: the four large ida32 diffs classified (swarm ida32-verdicts) - all four are WIDTH-ONLY with zero genuine logic differences. add_func_ex 0x1002182b0/0x1002231e0: 30 hunks - 27 width-only, 2 stack/inlining artifacts, 1 candidate (a BADADDR compare) judged equivalent. netnode_lower_bound 0x100356780/0x1003642b0: 15 hunks - the hardcoded key length 10 (= 4*2+2) in ida32 is the 4-byte-mode specialization of ida.dll's dynamic keylen*2+2. netnode_start 0x100356a30/0x100364570: 12 hunks, all width/artifact. netnode_next 0x1003567d0/0x100364300: 11 hunks - F332's open question (the 16-bit request-length abort only in the 64-bit build) is answered: it is a u16-overflow guard on len += 8 for an 8-byte key store, and ida32 has no counterpart because it writes a 4-byte key with a 32-bit length. Recurring shift pattern re-confirmed: kernel slot +0xc0 (0x5e8->0x6a8, 0x5a8->0x668), node fields +8->+0x10 and +0x10->+0x18, netnode tree +0xa7->+0xb1 (0x538->0x588). Evidence: ida-re/evidence/ida32-verdicts-findings.md.
### F342. DEX loader (loaders\dex.dll) LDSC descriptor resolved - LDSC at 0x140025008 (image base 0x140000000): [0] 0x384 (version 900); [1] FUN_140001620 0x140001620; [2] FUN_140001060 0x140001060 - the two loader callbacks (accept and load, in the same [1]=accept/[2]=load positions as F335/F336/F337); [6] 0xffffffff (BADADDR sentinel); [7] 0x00002b992ddfa232 - the SAME fixed magic constant seen in the z80 LPH descriptor at [24] (F339), confirming it is a build-wide constant embedded in every descriptor, not a per-module value. This is the container reader that feeds Dalvik class/method metadata to the dalvik_user plugin chain of F334. Evidence: ghidra-dex-ldsc-table.log and dll-decomp/dll_0x140001620_140001620.c, dll_0x140001060_140001060.c.
### F341. ida32 vs ida64 round 7: seven more ranked exports (swarm ida32-w2) - netnode_blobsize 0x100356330 (impl 0x10035f240) vs 0x100363e60 (impl 0x10036e8b0), 110 diff lines; set_name 0x100095750 vs 0x100098650, 550; get_ea_name 0x100094740 vs 0x1000975b0, 6; plan_and_wait 0x1000ed350 (impl 0x1000eade0) vs 0x1000f1d70 (impl 0x1000ef850), 99; bin_search 0x1001e3870 vs 0x1001ecf30, 619; get_entry 0x100242530 vs 0x10024d7a0, 25 (tail helper 0x100072220 vs 0x100074370); switch_dbctx 0x10009c460 vs 0x10009f5f0, 12. ALL SEVEN width-only: 4- vs 8-byte EA/node/pointer fields, the kernel-global -0xc0 shift, struct-member shrink offsets and BADADDR-width constants. Raw-byte dumps proved the two notable cases are 64-bit-only guards compiled out of the 32-bit build - get_entry's ea &= max_ea mask block and plan_and_wait's EA clamp - and netnode_blobsize is a 32-bit specialization (ida.dll's 8-byte-index path absent). Running total: 32 ida32.dll exports compared, and still only init_database/save_database differ logically. Evidence: ida-re/evidence/ida32-w2-findings.md.
### F343. WebAssembly loader (loaders\wasmldr.dll) LDSC descriptor resolved - LDSC at 0x140014000: [0] 0x100000384 (version 900, flags 1); [1] FUN_140003ad0 0x140003ad0; [2] FUN_140003b90 0x140003b90 - the accept and load callbacks in the same positions as F335-F337/F342; [8] 0x00002b992ddfa232 - the third occurrence of the build-wide descriptor magic (also in z80 LPH [24] of F339 and dex LDSC [7] of F342), now established as a constant embedded in every IDA descriptor across procs, loaders and plugins. The wasm processor module (procs\wasm.dll) is the code counterpart; this loader parses the module sections into the idb. Evidence: ghidra-wasmldr-ldsc-table.log and dll-decomp/dll_0x140003ad0_140003ad0.c, dll_0x140003b90_140003b90.c.
### F344. ARM processor-module descriptor - procs\arm.dll LPH at 0x130077770 (procs image base 0x130000000): [0] 0x0000000d00000384 -> version 0x384 (900), flags 0xd (vs z80's flags 1 in F339); [1] 0x0000017a1420700f (processor capability bits); [2] 0x0000000800000008; [3]/[4]/[5] data pointers; [6] FUN_1300223a0 0x1300223a0 (first code pointer - assembler/disassembler entry, same slot as z80's FUN_130005770); [8] dword pair 0xc3/0x14; [9] 0x16/1; [10] 0x15/0x16 (opcode-class bounds); [13] 0x471; [16] 0x0000000100080404 (feature flags); then a repeating register-class descriptor table from [19]: each entry is {name pointer, size 0xb8, flags 0x02040003, class id} with ids 1, 2, 8, ... - the ARM register classes (general, status, vector...). Same LPH shape as z80 (F339), larger and with the ARM-specific register taxonomy. Evidence: ghidra-arm-proc-lph-table.log.
### F345. ARM processor state object (core chain) - FUN_1300223a0 0x1300223a0 (LPH [6], F344) is the processor init callback: it returns 0 unless the selected processor id is 0x59 (ARM), then allocates 0x2b0 bytes (func_0x130055ba4) and calls the constructor FUN_130022440 0x130022440, publishing the object with set_module_data(0x130078fe0, obj) through an unrecovered jump table. This is the procs-level analogue of the plugin init chains (F311-F323): a descriptor slot points at an init that builds a per-processor state object registered with the kernel. Evidence: dll-decomp/dll_0x1300223a0_1300223a0.c.
### F346. ARM processor state constructor layout - FUN_130022440 0x130022440 builds the 0x2b0-byte object of F345: vtable UNK_130060658 at +0x00, sub-interface tables UNK_130060638 at +0x78 (back-pointer +0x88) and UNK_130060648 at +0x90 (back-pointer +0xa0), three API handles at +0x10/+0x18/+0x20 (func_0x130055f82/f88/f8e), BADADDR sentinels at +0x68 and +0xb0, and a word 0x129 (297) at +0xb8 - consistent with the instruction-template count of the ARM decoder. The rest is a large zeroed region (+0xd4..+0x180) for per-instruction state. This completes the ARM chain (LPH F344 -> init F345 -> constructor F346) at the same depth as the plugin chains of F311-F323. Evidence: dll-decomp/dll_0x130022440_130022440.c.
### F347. MIPS processor-module descriptor - procs\mips.dll LPH at 0x130052010: [0] 0x0000000c00000384 -> version 0x384 (900), flags 0xc; [1] 0x0000017b10a07807 (capability bits); [2] 0x0000000800000008; [3]/[4]/[5] data pointers 0x130043810/438d0/44c10; [6] FUN_13001c8e0 0x13001c8e0 (first code pointer); [8]-[10] ASCII register-name fragments (0x45/0x41 = EA, 0x44 = D, 0x41/0x42 = AB); [13] 0x6e6; [16] 0x00000099000f0700; then {count, opcode-range} descriptor pairs: [19] (0x41, 0x342) and [22] (0x6c, 0x141) - the instruction-group tables of the MIPS decoder. Across z80 (flags 1), MIPS (0xc) and ARM (0xd) the LPH [0] always carries version 0x384 in the low dword and module-specific flags in the high dword, and [6] is always the assembler/disassembler entry. Evidence: ghidra-mips-proc-lph-table.log.
### F348. x86 processor-module descriptor - procs\pc.dll LPH at 0x13015c380: [0] 0x0000000000000384 -> version 0x384 (900), flags 0 (unlike z80 flags 1, MIPS 0xc, ARM 0xd); [1] 0x000000220a243427 (capability bits); [2] 0x0000000800000008; [3]/[4]/[5] data pointers 0x13014f8e0/4f970/4f5f0; [6] FUN_13005b0c0 0x13005b0c0 (first code pointer - the x86 assembler/disassembler entry); [8] dword pair 0xad/0x1d; [9] 0x22/2; [10] 0x1e/0x20 (opcode-class bounds); [13] 0x7a0. The x86 processor module is the one that decodes every ida.exe function in the fully analyzed database of this report. Evidence: ghidra-pc-proc-lph-table.log.
### F349. ida32 vs ida64 round 8: the just-below-cut set (swarm ida32-w3) - getinf_str 0x1001d9450 vs 0x1001e2770 (10 diff lines), getinf_flag 0x1001d9390 vs 0x1001e26a0 (10), setinf_flag 0x1001d9710 vs 0x1001e2a50 (10), get_hexdsp 0x10009c300 vs 0x10009f490 (4), set_hexdsp 0x10009c400 vs 0x10009f590 (4), load_binary_file 0x1002530e0 vs 0x10025e560 (6), init_kernel 0x100056630 vs 0x100057c40 (16), process_config_directive 0x100295db0 vs 0x1002a1bb0 (10). ALL EIGHT width-only: 4- vs 8-byte inf values and EA parameters, struct and kernel-global offsets, image-layout globals - no logic differences. Running total: 40 ida32.dll exports directly compared, and still only init_database and save_database show genuine logic differences. Evidence: ida-re/evidence/ida32-w3-findings.md.
### F350. RISC-V processor-module descriptor - procs\riscv.dll LPH at 0x130028000: [0] 0x0000004800000384 -> version 0x384 (900), flags 0x48; [1] 0x000000721400600f (capability bits); [2] 0x0000000800000008; [3]/[4]/[5] data pointers 0x130021eb0/21ec0/21ea0; [6] FUN_130012590 0x130012590 (first code pointer); [8]-[10] ASCII register-name fragments (0x65/0x62 = eb, 0x64 = d, 0x62/0x63 = bc). With z80 (flags 1), MIPS (0xc), ARM (0xd) and x86 (0) this is the fifth procs module documented; the LPH layout invariants hold (version 0x384 low dword, assembler entry at [6], 8/8 at [2]). Evidence: ghidra-riscv-lph-table.log.
### F351. COFF loader (loaders\coff.dll) core chain (swarm coff-w1) - LDSC at 0x14001e000 (single export): [0] 0x384, [1] accept FUN_140001000, [2] load FUN_140001080, [8] the build-wide magic 0x2b992ddfa232 (F339/F342/F343), [16] 0xffffd466d2205dcd, [17] 0xffffffff, [18] BADADDR, [19]-[22] scalar config, [23] 0x14001b300 - an RTTI/exception vtable block (locators 0x14001b5f8/750/670, bad allocation string 0x14001b340), not a callback table. accept FUN_140001000 = ctor FUN_140001270 -> format detection FUN_140001b20 (1 = AR/import-library member, 0x800a = COFF or PE-style image, 0 = unrecognised) -> dtor FUN_140001600; load FUN_140001080 = ctor -> main body FUN_140006a00 (stores the u16 argument at ctx+0xa5, re-runs accept internally). The 0x1d0-byte stack context layout: +8 input stream, +0x10 file base offset, +0x18 sub-format id (TMS320/ARM/MSP430 ids via the machine tables FUN_140004dd0/FUN_140004500), +0x1c sub-variant, +0x28 aux object (0x50 bytes: back-pointer, symbol table +0x38, count +0x40, size limit +0x10), +0x39 COFF machine, +0x3b file-type flags (4 plain COFF, 9 anonymous-object variant, 0 PE fallback; bits 1/3 drive the section-table seek), +0x3c 4GB flag, +0x3d section count, +0x41 symbol count, +0x45 TimeDateStamp, +0x49 symbol-table offset, +0x51 SizeOfOptionalHeader, +0x53 Characteristics, +0x55 section vector (base/count/cap, element 0x4c), netnodes at +0x6d/+0x75 (\$ COFF secaddr)/+0x7d, +0x8d section-address array object (0x18 bytes, entries 0x20 with segment base at +0x10), four 0x80008000 dwords at +0x95..+0xa1. Header locator/validator FUN_140003030 with BIGOBJ-style anonymous objects and PE fallback FUN_14000bc10/FUN_14000ba40; internal section record 0x4c bytes, symbol record 0x18 bytes; symbol processors FUN_14000f1e0/FUN_14000ec80; XCOFF .loader parsers FUN_1400130a0/FUN_140013700; trap paths FUN_140008190/FUN_1400081c0. Full detail: ida-re/evidence/coff-w1-findings.md.
### F352. Four more processor-module descriptors (procs sweep) - with DumpQwords.java extended to resolve symbol names, the LPH export was dumped for ppc.dll (0x130067000: flags 0xf, capability 0x16310207007, first code pointer FUN_1300226d0), sparc.dll (0x130013000: flags 0x17, capability 0x1201803806, first code pointer FUN_130008fb0), hppa.dll (0x130011000: flags 0x19, capability 0x200a0f807, first code pointer FUN_130007c30) and s390.dll (0x130028a10: flags 0x46, capability 0x22007, first code pointer FUN_130004290). In all four, as in the five earlier ones (F339/F344/F347/F348/F350), LPH[0] has 0x384 (version 900) in the low dword with module-specific flags in the high dword, and LPH[2] is 0x0000000800000008. Nine of the 69 processor modules are now documented at descriptor level (z80, ARM, MIPS, x86, RISC-V, PPC, SPARC, HPPA, S390). Evidence: ghidra-procs-lph-batch2.log.
### F353. OMF loader (loaders\omf.dll) LDSC descriptor resolved - LDSC at 0x140014000: [0] 0x384 (version 900); [1] FUN_140001080 0x140001080 (accept); [2] FUN_140001140 0x140001140 (load); [6] = 2 (loader priority/count field); [7]-[11] BADADDR sentinels (this loader's descriptor has no magic constant at [8], unlike COFF/DEX/wasmldr). Accept logic: if the global once-flag at 0x14001434d is set it fills the format name (string 0x14000f518, length 0x24) and extension (0x14000f704, length 6) and returns 0x800c; otherwise it probes with FUN_14000a5c0(param_3, 0, 1, 0) and on success fills the format name 0x14000f540 (length 0x1e), sets the flag and returns 0xc00c - the OMF format code. Loaders documented at entry-point level now number six (ELF, PE, Mach-O, DEX, WebAssembly, OMF) plus the COFF core chain (F351). Evidence: ghidra-omf-ldsc-table.log and dll-decomp/dll_0x140001080_140001080.c, dll_0x140001140_140001140.c.
### F354. AVR processor-module descriptor - procs\avr.dll LPH at 0x13000b000: [0] 0x0000001400000384 -> version 0x384 (900), flags 0x14; [1] 0x0000000200000008 -> dword pair (8, 2); [2] 0x0000000800000010 -> dword pair (0x10, 8) - the low dword 0x10 (16) is the instruction word size and differs from the 8 seen in every other module so far (F339/F344/F347/F348/F350/F352), matching AVR's 16-bit instruction words; [3]/[4]/[5] data pointers 0x1300085c0/85d8/8498; [6] FUN_130002d50 0x130002d50 (first code pointer). This makes [2]'s low dword a proven instruction-unit-width field rather than a constant. Ten of 69 processor modules now documented. Evidence: ghidra-avr-lph.log.
### F355. Four more processor-module descriptors - tricore.dll LPH 0x130027000 (flags 0x1b, capability 0x300004007), xtensa.dll LPH 0x130013040 (flags 0x47, capability 0x20000002f), sh3.dll LPH 0x130011b40 (flags 0x12, capability 0x200804007), pdp11.dll LPH 0x130008000 (flags 6, capability 0x200020140). All four keep the invariants: 0x384 in the low dword of LPH[0], 0x0000000800000008 at LPH[2]. Fourteen of the 69 processor modules are now documented at descriptor level (z80, ARM, MIPS, x86, RISC-V, PPC, SPARC, HPPA, S390, AVR, tricore, xtensa, sh3, pdp11). Evidence: ghidra-procs-lph-batch3.log.
### F356. Four more processor-module descriptors - mc68k.dll LPH 0x130016000 (flags 7, capability 0x220000106), java.dll LPH 0x130025000 (flags 8, capability 0x200080088), wasm.dll LPH 0x13001e000 (flags 0x4b, capability 0x120008000a), cli.dll LPH 0x130011000 (flags 0x13, capability 0x210082002). All keep the invariants (0x384 low dword at LPH[0], 0x0000000800000008 at LPH[2]). Eighteen of the 69 processor modules are now documented at descriptor level; the flags values now span 0 (x86), 1 (z80), 6 (pdp11), 7 (68k), 8 (java), 0xc (MIPS), 0xd (ARM), 0x12 (sh3), 0x13 (cli), 0x14 (AVR), 0x17 (SPARC), 0x19 (HPPA), 0x1b (tricore), 0x46 (S390), 0x47 (xtensa), 0x48 (RISC-V), 0x4b (wasm), 0xf (PPC) - i.e. a per-module capability bitmask, not a constant. Evidence: ghidra-procs-lph-batch4.log.
### F357. Four more processor-module descriptors - alpha.dll LPH 0x13000d000 (flags 0x18, capability 0x211007801), arc.dll LPH 0x130021380 (flags 0x3f, capability 0x204a0500f), h8.dll LPH 0x130017000 (flags 0x15, capability 0x200000102), i960.dll LPH 0x13000b000 (flags 0x20, capability 0x20000100f). Invariants hold (0x384 at LPH[0], 8/8 at LPH[2]). Twenty-two of the 69 processor modules now documented. Evidence: ghidra-procs-lph-batch5.log.
### F358. Five more processor-module descriptors - m32r.dll LPH 0x13000c000 (flags 0x25, capability 0x20001000e), m65.dll LPH 0x130007000 (flags 5, capability 0x20001), m65816.dll LPH 0x13000f000 (flags 0x3d, capability 0x20001 - the same 0x20001 as m65, the 65xx family), mc8.dll LPH 0x13000c940 (flags 9, capability 0x200024001), nds32.dll LPH 0x130020150 (flags 0x4c, capability 0x20000400f). Invariants hold. Twenty-seven of the 69 processor modules now documented at descriptor level - about 40 percent of the procs set - with the family-shared capability values (m65/m65816) showing LPH[1] encodes the instruction-set family. Evidence: ghidra-procs-lph-batch6.log.
### F359. Five more processor-module descriptors - nec850.dll LPH 0x130021100 (flags 0x37, capability 0x1120020100f), pic.dll LPH 0x13000e000 (flags 0x16, capability 0x120000c009, and LPH[2] = 0x000000080000000c -> low dword 0xc = 12, the 12-bit instruction words of the PIC family - the second confirmation after AVR's 0x10 in F354 that LPH[2]'s low dword is the instruction-unit width), rl78.dll LPH 0x13000d000 (flags 0x49, capability 0x10002400b), rx.dll LPH 0x130010000 (flags 0x4a, capability 0x200000006), spc700.dll LPH 0x13000b000 (flags 0x43, capability 0x20001). Thirty-two of the 69 processor modules now documented. Evidence: ghidra-procs-lph-batch7.log.
### F360. Five more processor-module descriptors - st7.dll LPH 0x13000a000 (flags 0xa, capability 0x200000008), st9.dll LPH 0x130012000 (flags 0x2a, capability 0x200014009), st20.dll LPH 0x130009000 (flags 0x1e, capability 0x200000008), tms320c6.dll LPH 0x130010860 (flags 0xe, capability 0x201800006), unsp.dll LPH 0x130007000 (flags 0x40, capability 0x20009, and LPH[2] = 0x0000001000000010 -> both dwords 0x10: 16-bit instruction words, a third non-8 width after AVR 0x10 and PIC 0xc). Thirty-seven of the 69 processor modules now documented. Evidence: ghidra-procs-lph-batch8.log.
### F361. The TMS320 processor family descriptors - tms32028.dll LPH 0x13001e000 (flags 0x41, capability 0x20402c003), tms32054.dll LPH 0x13000e000 (flags 0x22), tms320c1.dll LPH 0x130006000 (flags 0x36, capability 0x10009), tms320c3.dll LPH 0x130019000 (flags 0x2e, capability 0x200804807), tms320c5.dll LPH 0x13000b000 (flags 4, capability 0x20009). LPH[2] tracks ISA nicely: four of them are 0x0000001000000010 (16-bit) while the C3 float DSP is 0x0000002000000020 (32-bit) - the strongest confirmation yet that LPH[2] is the instruction-unit width. Forty-two of the 69 processor modules documented. Evidence: ghidra-procs-lph-batch9.log.
### F362. Mach-O loader core chain (swarm macho-core) - extends F337 from descriptor to the full LOAD path: LDSC at 0x14004b000 corroborated and extended - the platform data table has 10 entries, not the 6 qwords dumped in F337 (the table continues past the dumped window). Main chain: load callback FUN_140001000 -> main body FUN_14001a8f0 -> fat/universal parser and subfile classifier -> IMG4/IM4P DER unwrap (Apple img4 payloads) -> Mach-O header read with endianness swap -> LC-table validation and per-LC dispatch (LC_SEGMENT/LC_SEGMENT_64 handlers, symbol/dysymtab/stub/relocation paths) -> segment/section materializer FUN_14001b840 -> dyld-cache and kernelcache loaders. Loader context is 0x360 bytes and the parser state 0x208 bytes; 30+ functions were decompiled. Trap paths recorded with exact messages and addresses in ida-re/evidence/macho-core-findings.md. This makes macho.dll the second loader after coff (F351) with a documented core chain.
### F363. Five more processor-module descriptors - 78k0.dll LPH 0x13000a000 (flags 0x26, capability 0x20001), c166.dll LPH 0x13000e000 (flags 0x1d, capability 0x830001400f), dsp56k.dll LPH 0x13002f6b0 (flags 0x1c, capability 0x200010800, and LPH[2] = 0x0000001800000018 -> 24-bit instruction words, matching Motorola's 24-bit DSP56K - a fourth width after AVR/PIC 0x10/0xc and TMS320C3 0x20), f2mc.dll LPH 0x130011000 (flags 0x21, capability 0x200004001), fr.dll LPH 0x13000b000 (flags 0x2b, capability 0x20001000e). Forty-seven of the 69 processor modules now documented. Evidence: ghidra-procs-lph-batch10.log.
### F364. Five more processor-module descriptors - h8500.dll LPH 0x13000a000 (flags 0x1a, capability 0x200004001), i51.dll LPH 0x13000c000 (flags 3, capability 0x200030008), i860.dll LPH 0x130007000 (flags 2, capability 2), ia.dll LPH 0x130021000 (flags 0x1f, capability 0x10006001), m16c.dll LPH 0x130024330 (flags 0x3e, capability 6). Fifty-two of the 69 processor modules now documented at descriptor level (75 percent), all with the LPH invariants confirmed. Evidence: ghidra-procs-lph-batch11.log.
### F365. Five more processor-module descriptors - 78k0s.dll LPH 0x13000a000 (flags 0x27, capability 0x20000), ad218x.dll LPH 0x13001a8a0 (flags 0x30, capability 0x200010800, LPH[2] = 0x0000001000000018 -> 24-bit instruction words), kr1878.dll LPH 0x130009000 (flags 0x2f, capability 0x200010801, LPH[2] = 0x0000000800000010 -> 16-bit), m740.dll LPH 0x130008000 (flags 0x28, capability 0x200010008), m7700.dll LPH 0x13000a000 (flags 0x29, capability 0x200014009). Fifty-seven of the 69 processor modules documented, with the instruction-width field now observed at 8, 0xc, 0x10, 0x18, 0x20 and 0x30-bit-capable variants. Evidence: ghidra-procs-lph-batch12.log.
### F366. Five more processor-module descriptors - dalvik.dll LPH 0x130015000 (flags 0x3c, capability 0x108110e), m7900.dll LPH 0x130014000 (flags 0x2d, capability 0x200014009), mc6812.dll LPH 0x13000f000 (flags 0xb, capability 0x200004009), mc6816.dll LPH 0x130036000 (flags 0x2c, capability 0x200004001), oakdsp.dll LPH 0x130012000 (flags 0x31, capability 0x201010801, LPH[2] = 0x0000001000000010 -> 16-bit instruction words). Sixty-two of the 69 processor modules documented. Evidence: ghidra-procs-lph-batch13.log.
### F367. Final processor-module batch - closes the procs set at 69/69. pic16.dll LPH 0x13000c000 (flags 0x45, capability 0x20000c009, LPH[2] = 0x0000000800000010 -> 16-bit storage words), sam8.dll LPH 0x130007000 (flags 0x8020 - the high half of LPH[0]'s flags field can carry high bits), script.dll LPH 0x130008000 (flags 0x38, LPH[1] and LPH[2] all zero - the scriptable-processor stub, the only LPH with an empty capability block), tms32055.dll LPH 0x13002b000 (flags 0x23, capability 0x200404001), xa.dll LPH 0x130010000 (flags 0x8051), z8.dll LPH 0x13000a000 (flags 0x11, capability 0x200034009), i196.dll LPH 0x13000b000 (flags 0x10, capability 0x1000b). ALL 69 shipped processor modules now have their LPH descriptor documented (F339, F344, F347, F348, F350, F352, F354-F367): version 0x384 in the low dword of LPH[0] everywhere, LPH[2] = instruction-unit width pair (8/8 in most, 0xc PIC, 0x10 AVR/PIC16/UNSP/OAKDSP/TMS320C-family, 0x18 DSP56K/AD218X, 0x20 TMS320C3), LPH[3] a data pointer, and LPH[1] a family capability bitmask. Evidence: ghidra-procs-lph-batch14.log and ghidra-i196-lph.log.
### F368. PE loader core LOAD body (swarm pe-core) - extends F336. LDSC re-dumped independently: [1] accept FUN_140001be0, [2] load FUN_140001000, [4] third callback FUN_140001fe0; [6]/[7] are MUTABLE -1 sentinels filled by the load body with the netnode ids of \$ PE header and \$ cli (DAT_14002e030/38); [8] 0x8000 max image size hint; [16] 0x2b992ddfa232 is the default __security_cookie seed used as DAT_14002e080. Loader globals after the descriptor: epoc/wince/loader flags at 0x14002e1e0-e1f2, .NET CLI object 0x14002e1f8/f200, CLR metadata 0x14002e610-628. Context object (ctor FUN_140006100, dtor FUN_140006530): vtable PTR_FUN_140023918 during load / base PTR_FUN_1400238e0 after, section record vector at +8/+0x10/+0x18 (0x20-byte entries: VA start, VA end, raw offset+flags, aligned vsize), DOS/TE header copy +0x20 (TE StrippedSize +0x26, ImageBase +0x30), NORMALIZED NT header copy at +0x48 (0xf8 bytes, PE32-shaped: PE32+ 64-bit stack/heap fields collapsed to low dwords so the 16 data directories fit +0xc0..+0x13f; this 0xf8 block is exactly what is stored in netnode \$ PE header tag 0 via netnode_set), raw NT buffer +0x140, ImageBase +0x248, e_lfanew +0x250, UniLink flag +0x254, ph +0x258, address-space helper +0x260 (alignment mask +0x10, width +0x18), section VA vector +0x268, import object +0x280 (vtable PTR_FUN_1400238f0) with IAT bounds +0x2f8/+0x300, delay-import +0x328 with bounds +0x3a0/+0x3a8. Header parser chain FUN_140011590 -> FUN_140011490 -> FUN_14000ee80 proves support for normal PE, headerless PE, EFI TE (VZ, EFI_TE_IMAGE_HEADER), UniLink and .NET images. Section mapping FUN_14000e980/FUN_140010930 with mapper vtable FUN_140013b80/FUN_14000dbd0, HEADER segment FUN_14000e460, gap filler FUN_14000e210, overlay FUN_14000e6d0. Imports FUN_140010620/FUN_140014510/FUN_140010350 + object callbacks; exports FUN_14000df80/FUN_14000fab0/FUN_140008520; base relocations FUN_1400072f0; TLS FUN_140005ad0/FUN_1400056a0; load config FUN_140002220/FUN_140003ba0; .NET FUN_1400183d0/FUN_140010dd0; debug directory FUN_14000dc70. Resources: the directory is recorded and annotated but no resource-tree parser exists among the reached load-path functions (ManifestResource is a .NET metadata name). 40+ functions documented. Full detail: ida-re/evidence/pe-core-findings.md.
### F369. *Correction* to F345 and x86 processor init - FUN_13005b0c0 0x13005b0c0 (pc.dll LPH [6], the x86 twin of ARM's FUN_1300223a0) has the SAME shape: return 0 unless param_2 == 0x59, then allocate (0x6f8 bytes for x86; ARM was 0x2b0), call the constructor FUN_13005b100 and publish via set_module_data(0x13015c5b8, obj). Because both ARM and x86 gate on 0x59, F345's statement that 0x59 is the ARM processor id is a CORRECTION: 0x59 is a selector common to at least two processor modules - most likely a phase/mode argument (e.g. a loader-type or 'processor requested' code), not an ARM id. The per-module difference is the state-object size and the module-data handle (0x130078fe0 ARM vs 0x13015c5b8 x86). Evidence: dll-decomp/dll_0x13005b0c0_13005b0c0.c against dll_0x1300223a0_1300223a0.c.
### F370. x86 processor state constructor layout - FUN_13005b100 0x13005b100 builds the 0x6f8-byte x86 processor object of F369: vtable UNK_130150368 at +0x00, sub-interface UNK_130150358 at +0x78 (back-pointer +0x88), three API handles at +0x10/+0x18/+0x20 (func_0x1300615bc/619a6/61a54), BADADDR sentinels at +0x68 and +0xc8, a 0x104-byte zeroed buffer at +0xd1 (the same 0x104 path buffer size used by idadir F289 and reg paths), and BADADDR at +0x1d8. Structurally identical to ARM's F346 constructor - procs state objects are one uniform class with per-ISA payload. Evidence: dll-decomp/dll_0x13005b100_13005b100.c.
### F371. Checksum descriptor rows verified in memory (closes dbverify items I1-I3 to verified-by-bytes+code) - dumping the 100-entry info-record descriptor table at 0x1019a58c0 + idx*0x40 in ida.dll gives, for the three checksum fields: idx 76 -> name pointer 0x1019a7688, key 0x516, marker 0x53, flags 0x0000040000000042; idx 80 -> name 0x1019a76b8, key 0x545, marker 0x53, same flags; idx 92 -> name 0x1019a7778, key -5 (0xfffffffffffffffb), marker 0x41, flags 1. These match the independently dumped inf-field-table.txt rows exactly ('input.checksum.md5' 0x516 ... 0x53 ..., 'input.checksum.sha256' 0x545 ..., 'input.checksum.crc32' -5 ... 0x41 ...), so the index/key/type mapping used by i64trace's consumer analysis is now confirmed at both the catalog and the in-memory table level: md5 and sha256 are string fields (0x53) and crc32 is an altval (0x41). Evidence: ghidra-inf-desc-checksums.log and inf-field-table.txt.
### F372. ida32 vs ida64 round 9 (coordinator pass) - netnode_exist 0x100356500 vs 0x100364030 (42 diff lines, 33 vs 39 decompiled lines), netnode_get_name 0x100356520 vs 0x100364050 (66, 68 vs 82), netnode_hashfirst 0x1003565a0 vs 0x1003640d0 (6, 12 vs 12), validate_idb_names 0x100201f00 vs 0x10020bed0 (52, 67 vs 67). Spot-check of netnode_hashfirst: width-only - the node parameter is undefined4 in ida32 vs undefined8 in ida.dll, the kernel global offset differs, and the shared worker FUN_100360740 vs FUN_10036fff0 has the same call shape; no logic difference. This brings the directly compared ida32 count to 44. Evidence: ghidra-ida32-batch7.log and the dll_<name>_<addr>.c files.
### F373. Five more loader LDSC descriptors - dos.dll LDSC 0x14000b000: version 900, FOUR code callbacks [1]-[4] = FUN_140001000, FUN_140001270, FUN_140001b40, FUN_140001d30 (the richest loader table so far - DOS EXE plus overlay/COM handling); ne.dll LDSC 0x14000a000: [1] FUN_140001600, [2] FUN_140001000; nlm.dll LDSC 0x140007000: [1] FUN_140001000, [2] FUN_1400010a0; os9.dll LDSC 0x140005000: [1] FUN_140001000, [2] FUN_140001210; pef.dll LDSC 0x140007000: [1] FUN_140001500, [2] FUN_140001000 (the same VA as nlm's LDSC only because they are different programs). All five: [0] = 0x384 exactly (version 900, flags 0 for these loaders) and callbacks start at [1]. The FUN_ names are per-program defaults and do NOT denote shared code across DLLs - only the slot positions are comparable. Eleven loaders now have their LDSC tables documented (F335-F337, F342, F343, F351, F353, this entry). Evidence: ghidra-loaders-ldsc-batch1.log.
### F374. Five more loader LDSC descriptors - aof.dll LDSC 0x140006000 ([1] FUN_140001000, [2] FUN_1400010b0), amiga.dll LDSC 0x140006000 ([1] FUN_1400024c0, [2] FUN_140001000, [4] FUN_140002580 - a three-callback table), dump.dll LDSC 0x140005000 ([0] = 0x0000000300000384 -> version 900 with flags 3, the first loader with non-zero descriptor flags; [1] FUN_140001000, [2] FUN_140001440), epoc.dll LDSC 0x140010000 ([1] FUN_140001170, [2] FUN_140001000, [4] FUN_140001260), geos.dll LDSC 0x140008000 ([1] FUN_140001000, [2] FUN_140001150). Sixteen of the 39 shipped loaders now have their LDSC table documented; the callback count and the flags dword vary per loader (dump flags 3; pe flags 1 in F336). Evidence: ghidra-loaders-ldsc-batch2.log.
### F375. Five more loader LDSC descriptors - intelomf.dll LDSC 0x140006000 ([1] FUN_140001000, [2] FUN_1400010d0), javaldr.dll LDSC 0x140004000 ([1] FUN_140001000, [2] FUN_140001100), lx.dll LDSC 0x14000a008 ([1] FUN_140001750, [2] FUN_140001000 - note the descriptor starts at an 8-byte-misaligned-looking base because the LDSC symbol begins at +8 of the data block), mas.dll LDSC 0x140005000 ([1] FUN_140001000, [2] FUN_140001060), n64rom.dll LDSC 0x140005000 ([1] FUN_140001440, [2] FUN_140001000). Twenty-one of the 39 shipped loaders now have their LDSC table documented. Evidence: ghidra-loaders-ldsc-batch3.log.
### F376. Five more loader LDSC descriptors - pilot.dll LDSC 0x140007000 ([1] FUN_140001b40, [2] FUN_140001000), psx.dll LDSC 0x140008000 ([1] FUN_140001100, [2] FUN_140001000), qnx.dll LDSC 0x140005000 ([1] FUN_140001000, [2] FUN_1400011c0), rt11.dll LDSC 0x140006000 ([1] FUN_140001000, [2] FUN_140001160), snes.dll LDSC 0x140008000 ([0] = 0x0000000100000384 -> flags 1; [1] FUN_140001000, [2] FUN_140001090). Twenty-six of the 39 shipped loaders now have their LDSC table documented (two thirds). Evidence: ghidra-loaders-ldsc-batch4.log.
### F377. Four more loader LDSC descriptors - w32run.dll LDSC 0x140005000 ([1] FUN_140001000, [2] FUN_140001120), windmp.dll LDSC 0x14000e000 ([1] FUN_140001000, [2] FUN_1400010a0), xbe.dll LDSC 0x140006000 ([0] flags 1; [1] FUN_140001000, [2] FUN_1400010d0), archldr_zip.dll LDSC 0x140008000 ([1] FUN_140001940, and the unusual [5] FUN_1400019f0 - the only loader so far with a callback past slot [4], fitting the archive/zip loader's extra extract entry). Thirty of the 39 shipped loaders now have their LDSC table documented. Evidence: ghidra-loaders-ldsc-batch5.log.
### F379. .i64 identity and checksum questions resolved (swarm i64trace) - answers to the three unknowns in dbverify-note.md, all verified-by-code (60+ functions checked in a private Ghidra 12.2 project). Q1 IDENTITY: the 16-byte identity field - at file offset +0x5d, *Correction* to H6's +0x60 - is a per-database RANDOM value, not a GUID, timestamp or hash: FUN_100209c10 loads it from the header into db_file_obj+0xf0 and, when it is all-zero, calls gen_rand_buf 0x1003af100, which is CryptAcquireContextA + CryptGenRandom; the save path FUN_1002081e0 -> FUN_100312880 -> FUN_100312520 -> FUN_10030ea50 (F261) writes it back. Its consumer is build_snapshot_tree, which uses it to match sibling <db>_*.i64 files. Q2 CHECKSUMS: md5 (info idx 0x4c) and sha256 (idx 0x50) ARE consumed - by FUN_100039eb0 (IDC retrieve_input_file_md5), FUN_100039fc0, FUN_10004f590 and FUN_10037bb70 - but crc32 (idx 0x5c) has NO reader anywhere in ida.dll, and validate_idb/FUN_1003044c0 never touch any checksum (consistent with F261). The CRC32-mismatch prompt seen in strings comes from the packed-container trailer check in FUN_100310780, not from the info-record field. Q3 HEADER WORDS: +0x22 and +0x2a are NOT independent fields - they are bytes 1-2 of the id0/id1 component sizes stored at file +0x21/+0x29 (writer FUN_1003136a0; readers FUN_100311ac0/FUN_100311450), and 0xed + sum(component sizes) + 4 equals the file size in all five real samples. With F261 (header constructor) and F371 (descriptor rows) this closes the .i64 identity/checksum model from producer to consumer. Full detail: ida-re/evidence/i64trace-findings.md.
### F378. Four more loader LDSC descriptors - aif.dll LDSC 0x140006000 ([1] FUN_140001000, [2] FUN_1400010b0), expload.dll LDSC 0x140005000 ([1] FUN_140001000, [2] FUN_140001110, [3] FUN_140001650 - a three-callback table), hpsom.dll LDSC 0x140006000 ([1] FUN_140001000, [2] FUN_1400011b0), sbn.dll LDSC 0x140005000 ([0] flags 1; [1] DAT_140001000 - a data slot, not code, the first loader whose first callback is data - then [2] FUN_140001010, [3] FUN_140001040). Thirty-four of the 39 loaders with LDSC exports documented (the three stubs arm_mac_stub/mac_stub/goomba live in plugins\, and java.dll is a processor, not a loader). Evidence: ghidra-loaders-ldsc-batch6.log.
### F380. ELF loader core chain (swarm elf-core) - *Correction* to F335: the elf.dll LDSC callback roles are [1] FUN_1400224f0 = ACCEPT/format-naming, [2] FUN_1400218f0 = LOAD entry, [3] FUN_140021950 = SAVE - not the load/save/third assignment guessed in F335 from the first decompiled lines. This matches the standard loader pattern ([1] accept, [2] load) established for COFF/DOS/NE/NLM/OS9/PEF and the other loaders in F373-F378. Core chain: the LOAD body is FUN_140035780 with 50+ chained functions covering the ELF32/64 header view and ehdr parse, PHT/SHT readers and mapping, PT_LOAD/PT_INTERP/PT_TLS/PT_NOTE handling, the dynamic table, symbols and version tables, REL/RELA relocations, notes and the ELF writer. Netnodes used: \$ elfnode, \$ got, \$ IDALDR. Trap codes: interr 0x4e22..0x4e98 with swi(3) and fatal messages. Full detail (521 lines): ida-re/evidence/elf-core-findings.md.
### F381. ida32 vs ida64 round 10 (coordinator pass) - del_segm 0x100204b50 vs 0x10020ed30 (71 diff lines, 67 vs 68 decompiled lines), get_segm_by_name 0x100081930 vs 0x100084430 (46, 224 vs 224), get_entry_name 0x1002425b0 vs 0x10024d820 (8, 13 vs 13), get_entry_ordinal 0x1002425f0 vs 0x10024d860 (37, 35 vs 42), find_plugin 0x100114d90 vs 0x10011af00 (332, 242 vs 264), invoke_plugin 0x100114fc0 vs 0x10011b1a0 (8, 35 vs 35). Spot-checks: get_entry_name is width-only (param_2 undefined4 EA vs undefined8; kernel global shifted); invoke_plugin is width-only (identical three-call shape FUN_100115690/FUN_1001198f0 vs FUN_10010f400/FUN_100113780 with the same param_1+offset argument, kernel global shifted). Fifty ida32 exports now directly compared. Evidence: ghidra-ida32-batch8.log and the dll_<name>_<addr>.c files.
### F382. DEX loader core chain (swarm dex-core) - extends F342. LDSC 0x140025008: [1] FUN_140001620 = accept, [2] FUN_140001060 = load. Documented registry/entry/context layouts, the per-dex loader FUN_14000eac0, the DEX validator FUN_140015fb0 (0x70-byte header, magic/version incl. ODEX), the header parser FUN_1400161a0, the map_list FUN_140017000 (21-type descriptor table), the required-section checker FUN_140015b80, the materializer FUN_140014810, and the string_ids/type_ids/proto/field/method/class_defs/code_item/annotation paths - 60+ chained functions with netnode storage, bounds checks, interr codes 0x4e89-0x4e92 and UI prompts. Notable: the DEX checksum and signature fields are read and annotated but NOT verified by the loader (the same trust posture as validate_idb in F379, which also checks no checksum). 72 functions decompiled and kept in zerg-work\dex-core. Full detail (513 lines): ida-re/evidence/dex-core-findings.md.
### F383. hex decompiler state object constructor (shared code base, level 2 of F330) - FUN_180226f80 0x180226f80 builds the object that F330's license gate operates on: vtable UNK_1802e70c0 at +0x00, three API handles at +8/+0x10/+0x18 (func_0x1802bbcaf/bc369/bc36f), BADADDR at +0x68, a helper object from FUN_18029bc90 stored at +0x70, two fixed containers constructed by FUN_1802bd470 with element init UNK_180012e60 and destructor FUN_1800145d0 - one of 0x16 (22) elements at +0xc8 and one of 4 at +0x178 (the 22-entry and 4-entry tables are the same capacities seen in the hex module's type-descriptor tables) - a BADADDR pair at +0x198/+0x1a0, and four sub-interface vtables UNK_1802e7070/7080/7090/70a0 at +0x1c8/+0x1e0/+0x1f8/+0x210 each with a back-pointer to the object. Because all seven hex*.dll share this code base (F27/F30/F57/F104), the same constructor exists in every one; hexarm is the representative. Evidence: dll-decomp/dll_0x180226f80_180226f80.c.
### F384. ida32 vs ida64 round 11 (swarm ida32-w4) - get_func_name, get_func_cmt, get_func_frame, get_func_num, get_func_ranges, get_segm_class, get_segm_num, getnseg compared against their ida.dll twins: ALL EIGHT WIDTH-ONLY (222 diff lines total, 6-68 each) - 4- vs 8-byte EAs/node numbers/pointers, func_t fields 8 bytes smaller (+0x18->+0x10, +0x80->+0x68, +0x88->+0x70), range element 0x10->8, kernel global -0xc0 (+0x668->+0x5a8), tree +0x588->+0x538, BADADDR-width constants and one instruction fewer per function. Running total: 58 ida32.dll exports directly compared, and still only init_database/save_database differ logically. Evidence: C:\Users\palaa\code\ida32-w4-findings.md and zerg-work\ida32-w4 (decomp32/decomp64, normalize_diff.py, diff-report.txt).
### F385. ida32 vs ida64 round 12 (coordinator pass) - get_sreg 0x100106b70 vs 0x10010cac0 (23 diff lines, 35 vs 36 decompiled lines), get_sreg_range 0x100106c80 vs 0x10010cbd0 (7, 21 vs 24), get_sreg_ranges_qty 0x100106d80 vs 0x10010ccd0 (6, 18 vs 18), get_selector_qty 0x100081a90 vs 0x1000845a0 (4, 11 vs 11), get_name_base_ea 0x100094940 vs 0x1000977e0 (60, 69 vs 73), get_name_color 0x100094960 vs 0x100097800 (19, 61 vs 62), get_name_expr 0x1000949a0 vs 0x100097840 (8, 14 vs 14), get_name_value 0x1000949e0 vs 0x100097880 (7, 13 vs 12). Spot-check get_name_expr: width-only - all EA parameters are undefined4 in ida32 vs undefined8 in ida.dll, kernel global shifted, same call shape. Sixty-six ida32 exports now directly compared. Evidence: ghidra-ida32-batch9.log.
### F386. WebAssembly loader core chain (swarm wasm-core) - extends F343. LDSC 0x140014000: accept FUN_140003ad0, load FUN_140003b90. Documented: the 0x120-byte loader context, the main section walker FUN_140003ed0 (validates the \0asm preamble and version, reads ULEB128 section sizes, uses a 14-entry section-name table, enforces section ordering and name-section rules with traps), all 12 per-section readers (type, import, function, table, memory, global, export, start, element, code, data, custom), the name section, name/entry-point application, \$ wasm netnode persistence (tags 0x166/0x170/0x172/0x67/0x69/0x65/0x73), the destructor, and the two trap styles - fatal verror+swi(3) vs warning callui_ex. 42 distinct functions named with addresses; full detail (404 lines): ida-re/evidence/wasm-core-findings.md.
### F387. OMF loader core chain (swarm omf-core) - extends F353. LDSC 0x140014000 re-confirmed: [1] accept FUN_140001080, [2] load FUN_140001140; *refinement* of F353 - slots [7]-[11] (dumped there as BADADDR) are MUTABLE netnode globals the loader fills at runtime, the same mutable-slot pattern as PE's [6]/[7] in F368. FUN_140001140 runs THREE sequential passes over the input (definition pass, data-record pass, final load pass), each driven by a decoded dispatch table; the record-object layout (0x40 bytes), checksum handling, prompts and finalization are documented. Record handlers mapped to OMF record types with addresses: THEADR, COMENT, MODEND, EXTDEF, PUBDEF/LOCSYM, LNAMES, SEGDEF (FUN_14000c9d0), GRPDEF with group materialization (FUN_140005b50/5a60/42c0), COMDEF, LEXTDEF/LCOMDEF/CEXTDEF, LLNAMES, LINNUM, FIXUPP decode/apply (FUN_14000b790/c330/9280/6590/d2e0/9ae0/5ca0), LEDATA/LIDATA with data flush (FUN_14000c880/9070/88b0), BAKPAT/NBKPAT, COMDAT, LINSYM, ALIAS, VERNUM, VENDEXT - 30+ chained functions plus a trap-path table. Full detail (28.9 KB): ida-re/evidence/omf-core-findings.md.
### F388. NE loader (loaders\ne.dll) callbacks at function level - from F373's LDSC 0x14000a000 ([1] FUN_140001600 accept, [2] FUN_140001000 load). ACCEPT FUN_140001600 0x140001600: reads 0x1c bytes with a positional read helper; if the first word is 0x454e (NE) it accepts directly; else if the word is MZ/ZM (0x5a4d/0x4d5a) and a field is at least 0x40, it seeks to 0x3c, reads e_lfanew, seeks there and reads 0x40 bytes, requiring the NE signature - the classic MZ-stub-then-NE detection. A flag byte in the read header chooses between two format-name tables (UNK_140008248 vs UNK_140008268) and is stored in the global at 0x14000a160. LOAD FUN_140001000 0x140001000 takes (context, ushort) and opens by parsing the NE header into a large stack frame of 16-bit fields (segment count, entry table, resident/non-resident name tables, module reference table ...), then drives segment and entry creation - the 16-bit Windows executable path. Both are stack-cookie protected (_DAT_14000a040). Evidence: dll-decomp/dll_0x140001600_140001600.c and dll_0x140001000_140001000.c.
### F389. SNES loader (loaders\snes.dll) callbacks at function level - LDSC 0x140008000 ([0] flags 1; [1] FUN_140001000 accept, [2] FUN_140001090 load). ACCEPT FUN_140001000 0x140001000: parses a candidate header with FUN_140001ec0 into a small stack struct, queries a size/type pair with FUN_1400033c0, and rejects when the size is below 9 or the type equals 9; on acceptance it writes the format name (8 bytes at UNK_140006670) and file extension (6 bytes at UNK_14000667c) and returns 1. The 8/6 name/extension lengths match the OMF accept's string lengths (F353: 0x24 name / 6 extension differ; here 8/6) - the extension field is consistently 6 bytes across loaders. LOAD FUN_140001090 0x140001090 is the ROM-mapping body. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x140001090_140001090.c.
### F390. DOS loader (loaders\dos.dll) callbacks at function level - LDSC 0x14000b000 with four callbacks (F373): FUN_140001000 accept 0x140001000, FUN_140001270 0x140001270, FUN_140001b40 0x140001b40, FUN_140001d30 0x140001d30. The accept path is gated by a global callback-phase counter at 0x14000b260 (proceeds only while it is <= 3), reads the input size and a name pointer, and writes the 6-byte extension through FUN_140002da0(&UNK_140007594, 6) - the same 6-byte extension field as every other loader (F389). It then checks the DOS-header minimum size (0x1d) before accepting. The four-callback table matches DOS's richer load model (EXE plus COM/overlay), and all four functions are stack-cookie protected (_DAT_14000b040). Evidence: dll-decomp/dll_0x140001000_140001000.c, dll_0x140001270_140001270.c, dll_0x140001b40_140001b40.c and dll_0x140001d30_140001d30.c.
### F391. MIPS processor state object and the 0x59 gate (third confirmation) - FUN_13001c8e0 0x13001c8e0 (mips.dll LPH [6], F347) again returns 0 unless param_2 == 0x59, allocates a 0x278-byte object (func_0x13002bb95) and constructs it inline with three API handles at +0x10/+0x18/+0x20 (func_0x13002bccd/be41/be47). With ARM (F345/F369) and x86 (F369) this is the THIRD processor module gating on 0x59, so the correction in F369 is now triply confirmed: 0x59 is a shared selector (phase/mode), not a processor id. State-object sizes by module: ARM 0x2b0 (F346), MIPS 0x278, x86 0x6f8 (F370). Evidence: dll-decomp/dll_0x13001c8e0_13001c8e0.c.
### F392. hexx64 registration and decompiler API objects (swarm hexapi-w1) - the full init chain: PLUGIN init 0x180225560 -> FUN_180227f20 -> table 0x1802e91e0[0] -> gate FUN_180228fb0 (thunk 0x180227e60) -> registration FUN_1802294f0 -> set_hexdsp(FUN_18022da10) - the last step answering F394's open question: the hexdsp interface installed in the global context is the dispatcher FUN_18022da10, a 625-opcode dispatch table. Objects documented: the 0x5a8-byte state object (vtable 0x1802e8180, the 0xee0-byte decompiler object at +0x70, the tinfo_t 22+4 arrays of F383, five event listeners, the license record at +0x348); the 0xee0-byte decompiler core (vtable 0x1802f4840, internal name HEXX64); the 0x19f0-byte pseudocode view; the 0x850-byte microcode view; plus 27 cfgopt entries and all trap codes. Nineteen functions in total. This closes the hex decompiler internals to the object-and-dispatch level: the plugin registers a dispatcher, and every decompiler API call in F27/F30/F57/F104 goes through the 625-opcode table. Full detail (32.7 KB): ida-re/evidence/hexapi-w1-findings.md.
### F393. RT-11 loader (loaders\rt11.dll) callbacks at function level - LDSC 0x140006000 ([1] FUN_140001000 accept, [2] FUN_140001160 load). ACCEPT FUN_140001000 0x140001000: requires the file size to be non-zero and a multiple of 0x200 (the RT-11 block size: size & 0x1ff == 0); reads the word at file offset 0x20 and requires it even, greater than 0xff and not past EOF; reads the word at 0x28 and requires it even and within the file; then compares the file-name argument against the string at UNK_1400042d0 (case-insensitive) - the extension gate - and on success fills the format name (0x15 bytes at UNK_1400042d8) and extension (5 bytes at UNK_1400042f0) and returns the format code 0x11. The block-multiple check is the cleanest proof that RT-11 images are raw block devices. LOAD FUN_140001160 0x140001160 maps the blocks into segments. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x140001160_140001160.c.
### F394. ida32 vs ida64 round 13 (swarm ida32-w6) - eight exports compared, all width-only (normalized diff lines 42/64/6/100/106/48/8/46): netnode_exist, netnode_get_name, netnode_hashfirst, netnode_end, get_segm_by_name, get_segm_para, get_func_qty, validate_idb_names. Bookkeeping: five of these (netnode_exist, netnode_get_name, netnode_hashfirst, validate_idb_names = F372; get_segm_by_name = F381) were already compared by the coordinator - the worker's independent verdicts AGREE (width-only), which is useful corroboration but adds no new coverage; the NEW ones are netnode_end, get_segm_para and get_func_qty. Unique ida32 exports directly compared: 69. Still only init_database/save_database differ logically. Evidence: ida-re/evidence/ida32-w6-findings.md.
### F395. PPC processor state object and the 0x59 gate (fourth confirmation) - FUN_1300226d0 0x1300226d0 (ppc.dll LPH [6], F352) returns 0 unless param_2 == 0x59, allocates the state object with func_0x13003155d, and constructs it inline with three API handles at +0x10/+0x18/+0x20 (func_0x13003170d/318ff/31905). With ARM (F345), x86 (F369), MIPS (F391) and now PPC this is the FOURTH processor module gating on 0x59 - the shared selector of F369 is now established across four modules. State-object sizes so far: ARM 0x2b0, MIPS 0x278, x86 0x6f8. Evidence: dll-decomp/dll_0x1300226d0_1300226d0.c.
### F396. ida32 vs ida64 round 14 (swarm ida32-w5) - eight exports compared, all width-only: netnode_rename 0x1003569a0 vs 0x1003644e0 (6 diff lines), netnode_copy 0x100356420 vs 0x100363f50 (6), netnode_kill 0x100356760 vs 0x100364290 (96), netnode_altval 0x1003562a0 vs 0x100363dd0 (32), netnode_hashset 0x100356680 vs 0x1003641b0 (6), get_segm_qty 0x100081a00 vs 0x100084510 (4), set_segm_name 0x100204dd0 vs 0x10020efc0 (81 - it uses the ida.dll side landed in F300), set_selector 0x100081dc0 vs 0x100084950 (6). Total 237 diff lines, no logic difference; netnode_altval's only non-obvious hunk (a 64-bit node-cache select) was checked in raw disassembly and is the node-width dispatch compiled out of the 32-bit build. Bookkeeping: the worker reports a running total of 74, but after the coordinator rounds (F385 66 + F394 3 + these 8) the UNIQUE total is 77 ida32 exports directly compared - the worker's count did not include the coordinator batches. Still only init_database/save_database differ logically. Evidence: ida-re/evidence/ida32-w5-findings.md.
### F397. XBE loader (loaders\xbe.dll) callbacks at function level - LDSC 0x140006000 ([0] flags 1; [1] FUN_140001000 accept, [2] FUN_1400010d0 load). ACCEPT FUN_140001000 0x140001000 reads 0x178 bytes from file offset 0 (the Xbox executable header size) and requires the magic 0x48454258 = XBEH (little-endian bytes 58 42 45 48) at offset 0; on success it fills a 14-byte (0xe) format name at UNK_1400042c0 and returns the format code. Two helper probes FUN_1400012c0 run before the header read (they distinguish the two accepted variants - plain XBE and the debug variant). Stack-cookie protected (_DAT_140006040). LOAD FUN_1400010d0 0x1400010d0 maps the XBE sections. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x1400010d0_1400010d0.c.
### F398. Six loader callback pairs identified (swarm loader-body-w2) - all six confirm the [1]=accept, [2]=load convention of F380/F373-F378. nlm: accept checks the 24-byte NetWare Loadable Module\x1a signature; load parses the 0x82 header (entries @+0x6e/0x72/0x76, compression fields @+0x10e/0x10f/0x110). os9: accept checks 0x87cd sync word + header parity + type nibble 1, with a FLEX STX-scan fallback; load dispatches OS9 vs FLEX. pef: accept checks Joy!peff, version 1 and the pwpc/m68k magic; load parses the 0x28 PEF header + 0x1c section table. pilot: accept heuristically validates a PalmOS PDB (no magic) for ARM/68K; load parses the 0x4e header + 10-byte records. psx: accept detects SCE/PS-X EXE, BIOS bytes, LNK\x02 and LIB+version; load dispatches per format with an interr(0x27fe) trap. qnx: accept checks magic 0x182/0x11e at +0xa and walks section records; load builds segments/fixups with Bad file header format / Corrupted file traps. Full detail: ida-re/evidence/loader-body-w2-findings.md.
### F399. w32run loader (loaders\w32run.dll) callbacks at function level - LDSC 0x140005000 ([1] FUN_140001000 accept, [2] FUN_140001120 load). ACCEPT FUN_140001000 0x140001000 reads 0x1c bytes and requires the MZ signature (0x5a4d) plus a non-zero paragraph count field; it then seeks to count*0x10 - the new-executable header located by paragraphs, the same MZ-then-new-header idiom as NE (F388) and PE (F368). Stack-cookie protected (_DAT_140005040). LOAD FUN_140001120 0x140001120 maps the executable. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x140001120_140001120.c.
### F400. ida32 vs ida64 round 15 (swarm ida32-w7) - eight NEW unique exports (none in earlier F-entries), all width-only, 508 normalized diff lines total: get_bytes 0x100079c40 vs 0x10007c4c0 (6 diff lines), put_bytes 0x10007bcb0 vs 0x10007e630 (200), get_first_seg 0x100081880 vs 0x100084370 (12), get_last_seg 0x1000818a0 vs 0x100084390 (18), get_wide_byte 0x10007a2b0 vs 0x10007cba0 (6), get_cmt 0x100079c80 vs 0x10007c500 (6), decode_insn 0x1000ba0e0 vs 0x1000bd780 (206), get_qword 0x10007a090 vs 0x10007c960 (54). Every residual difference is a 4- vs 8-byte EA/pointer, the -0xc0 kernel-global shift, a struct shrink, BADADDR width, or 64-bit-only max_ea masking compiled out; get_qword's split word + 2-byte reads were confirmed in raw disassembly to fetch the same four bytes. UNIQUE TOTAL: 85 ida32.dll exports directly compared - and still only init_database/save_database differ logically. Evidence: ida-re/evidence/ida32-w7-findings.md and zerg-work/ida32-w7/diff-report.txt.
### F401. windmp loader (loaders\windmp.dll) callbacks at function level - LDSC 0x14000e000 ([1] FUN_140001000 accept, [2] FUN_1400010a0 load). ACCEPT FUN_140001000 0x140001000 queries a format id with FUN_140005280 and scans the 16-byte-stride descriptor table at 0x14000a3a0..0x14000a400 (six entries of {int id, pad, qword pointer}); no match returns 0. On a match it takes the entry's pointer, resolves it with FUN_1400090ce and registers the format through FUN_140004c10(param_1, entry, resolved) - so the table is the minidump-variant dispatch (each entry a dump flavor with its own handler), and a zero pointer/zero resolution leaves param_1+8 null. LOAD FUN_1400010a0 0x1400010a0 maps the minidump's memory ranges into segments. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x1400010a0_1400010a0.c.
### F402. hexdsp dispatcher decoded: the 625-opcode table (swarm hexdispatch-w2) - FUN_18022da10 0x18022da10 (installed by set_hexdsp, F392) is ONE opcode switch: CMP ECX,0x273 / JA epilogue / MOVSXD RAX,ECX / LEA RDX,[image base] / MOV ECX,[RDX+RAX*4+0x232560] / ADD RCX,RDX / JMP RCX. The table sits at 0x180232560 with 628 dword entries (opcodes 0..0x273), stride 4, each entry a 32-bit RVA from the image base; 625 entries have real handlers (590 distinct targets) and opcodes 0xa8, 0x26c, 0x26d are absent (they point at the epilogue). The table is FAMILY-GROUPED: 13 entries per API family (opcode = 13*family + method), 48 complete families plus 4 tail opcodes, and every shared handler block groups opcodes by the same op % 13. Twenty-six opcodes were characterized (container/iterator methods, node allocators, object reset 0x83, id queries 0x93/0x94, tinfo factories 0xa4/0xaa, bitvector copy 0xcc, tail methods 0x26e..0x273) plus trap codes 0xc83a and 0xcd9a..0xcda2. This is the complete public hexrays API surface: every decompiler call in F27/F30/F57/F104 is one of these 625 opcodes. Deliverables: ida-re/evidence/hexdispatch-w2-findings.md and the full 628-entry map ida-re/evidence/hexdispatch-w2-opcode-map.txt.
### F403. EPOC loader (loaders\epoc.dll) callbacks at function level - LDSC 0x140010000 ([1] FUN_140001170 accept, [2] FUN_140001000 load, [4] FUN_140001260). ACCEPT FUN_140001170 0x140001170 allocates a 0x9c-byte (156) buffer, zero-fills it, seeks to 0 and reads exactly 0x9c bytes from the input, then calls the format validator FUN_1400090a0(buffer, param_1, param_2, 0) - the 156-byte EPOC/Symbian executable header probe; anything short of 0x9c is rejected. The buffer is freed through the qfree thunk on exit. LOAD FUN_140001000 0x140001000 maps the EPOC image and FUN_140001260 0x140001260 is the third callback (save/rebuild). Evidence: dll-decomp/dll_0x140001170_140001170.c, dll_0x140001000_140001000.c and dll_0x140001260_140001260.c.
### F404. ida32 vs ida64 round 16 (swarm ida32-w8) - eight new unique exports (none duplicate the earlier 85), 460 normalized diff lines: run_plugin 0x100115040 vs 0x10011b220 (12), del_func 0x100218540 vs 0x100223490 (240), add_segm 0x1002047e0 vs 0x10020e9c0 (138), del_items 0x100079620 vs 0x10007be30 (6), get_loader_name 0x100252f00 vs 0x10025e3b0, prev_head, put_dword, bind_event_handler. Seven are width-only or address-only. THE EXCEPTION: get_loader_name has one genuine extra branch in ida32, raw-asm confirmed by the worker (DumpRange.java) - after truncating at the last dot it strips a trailing 32 from the loader base name when the extlang lookup fails; ida.dll lacks that block. This is the THIRD export with a real logic difference after init_database and save_database (the 32-bit build disambiguates loader names like pe32). Provenance note: the worker re-checked its claim in raw disassembly in its private workspace; the coordinator has not independently re-verified it against a shared evidence file. UNIQUE TOTAL: 93 ida32 exports directly compared. Evidence: ida-re/evidence/ida32-w8-findings.md.
### F405. Extlang iteration identified and a snapshot-tree address corrected - *Correction*: the giant limits-section list associated build_snapshot_tree with 0x10034c910, but decompiling that address resolves it to for_all_extlangs 0x10034c910: it locks the extlang registry mutex (global 0x101fe5ad0), walks the registry vector (base 0x101fe5ad8, count 0x101fe5ae0, current index 0x101fe5af0), calls the visitor param_1 through vtable slot 0 for each entry, and in set-current mode (param_2 != 0) re-finds the entry, updates the current index and calls func_0x1000a3360(2, extlang, idx, param_4, mutex). The REAL build_snapshot_tree address is 0x10020a8b0 (as recorded in i64trace-findings.md), and it was decompiled: a large 0xbe8-frame function that enumerates the sibling <db>_*.i64 snapshot files - the identity-matching consumer documented in F379. Both functions are now evidenced in dll-decomp (dll_0x10034c910_10034c910.c and dll_0x10020a8b0_10020a8b0.c).
### F406. Extlang-switch notification dispatcher - FUN_1000a3360 0x1000a3360 (the callback F405's for_all_extlangs calls as func_0x1000a3360(2, extlang, index, ...)): unless the global _errorexit is set, it packages (param_1, param_2, param_3) and calls invoke_callbacks(3, 6, &args) - i.e. notification class 3, code 6, carrying (2, extlang pointer, index). This is the event that tells the UI an extlang became current, and the _errorexit guard suppresses it during shutdown/error unwinding. Evidence: dll-decomp/dll_0x1000a3360_1000a3360.c.
### F407. Follow-up to F404: the get_loader_name logic difference is now INDEPENDENTLY VERIFIED by the coordinator against shared evidence - ida32.dll get_loader_name 0x100252f00 (dll-decomp/dll_get_loader_name_100252f00.c lines 47-50) contains: if extlang lookup failed (bVar1) then truncate at the last dot (*puVar3 = 0) and, only when the two chars before the dot are '3','2', zero out the preceding '3' too (puVar3[-2] = 0) - i.e. strip a trailing 32 from the loader base name - followed by qstrlwr. The ida.dll twin 0x10025e3b0 (dll_get_loader_name_10025e3b0.c) does the same truncation (*puVar3 = 0) and qstrlwr but has NO '3'/'2' comparison. The difference is real: the 32-bit build normalizes loader names like foo32 -> foo, the 64-bit build does not. This upgrades F404's provenance from worker-only to coordinator-verified.
### F408. ida32 vs ida64 round 17 (swarm ida32-w9) - eight new unique exports (none previously compared), all WIDTH-ONLY across 316 normalized diff lines: get_byte, get_wide_dword, put_qword, get_item_end, add_entry, get_flags_ex, get_extra_cmt, parse_decl. Residual differences are only 4- vs 8-byte EA/fields, the -0xc0 kernel-global shift, struct shrink, BADADDR width and 64-bit-only max_ea/db-width checks compiled out. UNIQUE TOTAL: 101 ida32.dll exports directly compared. Logic-differing exports remain three: init_database, save_database, get_loader_name (F404/F407). Evidence: ida-re/evidence/ida32-w9-findings.md and zerg-work/ida32-w9/diff-report.txt.
### F409. RISC-V processor state object and the 0x59 gate (fifth confirmation) - FUN_130012590 0x130012590 (riscv.dll LPH [6], F350) returns 0 unless param_2 == 0x59, allocates 0x200 bytes (func_0x13001a7af) and calls the constructor FUN_1300127c0 0x1300127c0, registering with set_module_data through an unrecovered jump table. FIVE processor modules (ARM F345, x86 F369, MIPS F391, PPC F395, RISC-V) now gate on 0x59 - the shared selector reading of F369 is universal across the sampled procs set. State-object sizes: ARM 0x2b0, MIPS 0x278, RISC-V 0x200, x86 0x6f8. Evidence: dll-decomp/dll_0x130012590_130012590.c.
### F410. dump loader (loaders\dump.dll) callbacks characterized - LDSC 0x140005000 with [0] flags 3 (F374) and [1] FUN_140001000 accept, [2] FUN_140001440 load. Unlike every binary loader so far, ACCEPT FUN_140001000 0x140001000 is a TEXT-FORMAT parser, not a magic check: it reads lines into a 0x400-byte buffer (func_0x140001be7), strips comments after 0x2d/0x20 (func_0x140001b8d), skips leading whitespace with isspace, and splits each line into whitespace-separated tokens stored in a stack array of char* (capacity 0x400), counting lines in iVar12. When no line matches it falls into a diagnostic path gated by the global debug bits at debug_exref (& 0x10) that prints through FUN_140001b50(UNK_140003250, ...). LOAD FUN_140001440 0x140001440 then materializes segments from the parsed records. So dump.dll imports IDA's own text dump listings rather than an executable container - consistent with its flags being the only loader descriptor with value 3 so far. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x140001440_140001440.c.
### F411. ida32 vs ida64 round 18 (swarm ida32-w10) - eight new exports, ALL width-only (147 normalized diff lines total): patch_bytes (4), get_name_expr (6), get_dword (12), op_offset (12), generate_disasm_line (16), op_enum (16), get_16bit (29), xrefblk_t_next_from (52). Candidate hunks examined and dismissed: the BADADDR test in get_16bit, folded EA masking in get_dword, ea_t-high-byte packing in op_enum, and the 64-bit inf bound split into 32-bit halves in xrefblk_t_next_from. UNIQUE TOTAL: 109 ida32.dll exports directly compared; the logic-differing set remains three (init_database, save_database, get_loader_name). Evidence: ida-re/evidence/ida32-w10-findings.md.
### F412. z80 processor state object and the 0x59 gate (sixth confirmation) - FUN_130005770 0x130005770 (z80.dll LPH [6], F339) returns 0 unless param_2 == 0x59 and otherwise allocates and constructs the z80 state object inline with API handles at +0x10/+0x18 (func_0x13000730e/737a). SIX processor modules now gate on 0x59 (ARM, x86, MIPS, PPC, RISC-V, z80) - the shared-selector reading of F369 holds for every module checked. Evidence: dll-decomp/dll_0x130005770_130005770.c.
### F413. Remaining twelve loader bodies documented (swarm loader-body-w3) - per loader with callback roles, addresses, magic constants, header fields and trap paths: aof, amiga, geos, intelomf, javaldr, lx, mas, n64rom, expload, hpsom, sbn, archldr_zip. Roles are [1]=accept / [2]=load everywhere (the now-universal convention), with expload and sbn also carrying [3]=save, amiga a [4]=rebase hook, and archldr_zip [5]=archive-member extraction. *Correction* to F378: sbn's [1] slot is NOT a data slot - it is a 5-byte jmp thunk (E9 5B 00 00 00) that jumps to the accept function at 0x140001060; Ghidra had labeled the thunk target DAT_140001000, which F378 repeated. LDSC slots were independently re-read from the PE files and agree with the report. With this, all 39 shipped loaders have documented descriptors and every loader with a real body has been characterized at callback level. Full detail: ida-re/evidence/loader-body-w3-findings.md.
### F414. Six processor init bodies (swarm procs-body-w2) - LPH[6] entries verified from the tables and decompiled: sparc 0x130008fb0, hppa 0x130007c30, s390 0x130004290, riscv 0x130012590 (the same entry as F409), tricore 0x1300192d0, xtensa 0x130007440. ALL SIX gate on param_2 == 0x59, which brings the set of modules confirmed to share that selector to ELEVEN unique ISAs (ARM, x86, MIPS, PPC, RISC-V, z80, SPARC, HPPA, S390, tricore, xtensa) - a universal procs convention, not a processor id (F369). State-object sizes: s390 0x80, hppa 0xc8, sparc 0x130, tricore 0x170, riscv 0x200, xtensa 0x260. The three handles at +0x10/+0x18/+0x20 are get_ph/get_ash/get_eah everywhere with ONE deviation: S390 does not call set_module_data and simply returns the object. Deeper callees: SPARC fixup FUN_130009470, HPPA notify FUN_130008070, S390 notify FUN_1300043e0 (UTF-32BE encoding), tricore notify FUN_13001a480, xtensa notify FUN_1300076f0; RISC-V's constructor FUN_1300127c0 builds LO12I/LO12S/GOT20 fixup records. Evidence: ida-re/evidence/procs-body-w2-findings.md.
### F415. x86 processor main interface table resolved - the vtable pointer at pc.dll object +0x00 (UNK_130150368, F370) is a 2-method table followed by data: [0] FUN_13005d060 0x13005d060, [1] FUN_13005b870 0x13005b870, then [2] the byte table 0x0302010003020100 (bytes 0,1,2,3,0,1,2,3 - an opcode/prefix class map), [3] 0x0070696507060504 (bytes 4,5,6,7 followed by the ASCII eip - the register-name text for the instruction pointer), [4] 0x3f20, [5]-[7] the scanf-style format  %I64x%n %x%n (the hex number parser used by str2ea F305 and the command parser F252), [8]-[10] the message Invalid input format, and the following qwords the text The loaded binary file can be disassembled (the message shown after loading a raw binary). So the x86 processor exposes exactly TWO virtual methods; everything else in the table is static data. This mirrors F324 (dwarf: 7 methods + ELF strings) and F326 (golang: 2 methods + detect strings). Evidence: ghidra-x86-vtable.log.
### F416. Six processor chains with notify dispatchers (swarm procs-body-w3) - state-object sizes: z80 0xf0, mips 0x278, arm 0x2b0, ppc 0x230, mc68k 0xd8, avr 0x160; ALL gate on 0x59 and publish via set_module_data. One level deeper, the notify dispatchers reveal the per-processor netnode namespaces: FUN_130006160 (z80, netnodes \$ z80 and z180), FUN_13001e4c0 (mips, \$ mips and \$ got), FUN_130024720 (ppc, \$ toc and \$ golang), FUN_13000bae0 (mc68k, \$ mc68k, \$ frame pointers and the atrap.cfg config), FUN_130003920 (avr, \$ atmel plus custom fixup/refinfo registration and EEPROM handling); the ARM constructor FUN_130022440 (F346) was re-read as three sub-vtables plus two intrusive list heads. Full entries for mc68k and avr are new here; z80/mips/arm/ppc entries were only deepened. Evidence: ida-re/evidence/procs-body-w3-findings.md.
### F417. ida32 vs ida64 round 19 (swarm ida32-w11) - eight exports compared, ALL width-only (348 normalized diff lines, 0 logic differences): get_first_cref_from, get_jumptable_info, get_opinfo, get_segment_cmt, get_switch_info, set_func_cmt, set_opinfo, set_segment_cmt. (One initial candidate, get_func_cmt, was rejected as already compared in F384 and replaced.) Residual differences: the +0xc0 kernel shift, 4- vs 8-byte EA parameters, dd/dq unpack with 0xffffffff sign-extension, pointer-sized struct offsets; get_first_cref_from shows a helper inlined only in ida32, and decompiling the workers proved them twins with no behavior change. UNIQUE TOTAL: 117 ida32.dll exports directly compared; the logic-differing set is still three (init_database, save_database, get_loader_name). Evidence: ida-re/evidence/ida32-w11-findings.md.
### F418. Plugin main vtables resolved (swarm plugin-chain-w2) - one level deeper for eh34, golang and objc (F312-F318). eh34 main table 0x18005fa10: slot 0 is an availability predicate, slot 1 the 0xdb0-byte deleting destructor, and a 0x18-byte sub-object destructor uses an INTERIOR pointer into the main table (main+0x40) - the same interior-table pattern as dwarf (F325), now confirmed in a second plugin. golang main table 0x180019448: slot 0 is an action entry that patches an inf block and stores state in the \$ golang netnode, slot 1 the 0x220-byte deleting destructor - and its strings corroborate the F326 reading of the table. objc main table 0x1800249d8: slot 0 is the run-code dispatcher with cases 0-8 (options dialog bounded by the 10000 limit of F317, \$ objc netnode access, module_path error, unknown run code), plus the 0xb58 and 0x50 deleting destructors. This converts each plugin's vtable pointer from a single address into a documented interface (2-3 slots each). Evidence: ida-re/evidence/plugin-chain-w2-findings.md.
### F419. ARM processor main table resolved and compared with x86 - the table at UNK_130060658 (F346's +0x00 slot) has TWO code slots, FUN_130024870 0x130024870 and FUN_130022b20 0x130022b20, followed by static data IDENTICAL to x86's (F415): the value 0x3f20, the scanf format %I64x%n %x%n, the message Invalid input format, and the text The loaded binary file can be disassembled. So processor main tables across modules share one base template: exactly two virtual methods per module (different addresses per ISA) plus a common static-data block copied verbatim. This strengthens F415: the two methods are the processor's only virtual operations and everything else is inherited data. Evidence: ghidra-arm-vtable.log.
### F420. Four more plugin vtables resolved (swarm plugin-chain-w3) - dwarf main table 0x180070138 extended by slots 1-3: [1] the 0xad8-byte deleting destructor (re-confirming F325's +0x68 = main+0x10 interior pointer), [2] a false predicate, [3] the same destructor reached through the +0x68 interface. swift main table 0x18001aa00: 2 code slots plus demangler type-name strings, and the FOUR tables recorded in F314 are interior views of ONE bank at 0x18001a9b0 - the interior-table pattern now confirmed in swift as well as dwarf and eh34; [0] is the run(code) dispatcher (Error: unknown run code %d), [1] the 0x1f0-byte deleting destructor. xref_graph 0x180023470: it is a Qt C++ vtable (demangled metaObject@QObject thunk) - [0] a UI dialog/action handler, [1] the 0x738-byte deleting destructor, [3] the Qt metaObject thunk; the string block decodes to graph-view labels/shortcuts. idapython3 0x180018b10: a three-view code bank (base 0x180018b00, main +0x10, +0x20 for the +0x68 pointer) - [0] the run(arg) entry (interactive Python prompt persisted in netnode IDAPython_Data), [1] the 0x4a0-byte deleting destructor, [2] an event handler for codes 0x14/0x4b/0x4c. Addresses, sizes and qwords are factual; operation names are inferred from call shape and strings where APIs are externals. Evidence: ida-re/evidence/plugin-chain-w3-findings.md.
### F421. z80 processor main table resolved - the +0x00 vtable of F412's object is UNK_13000dce8 (with a sub-table UNK_13000dbc0 at +0x80). Contents: [0] FUN_130006160 0x130006160 - the notify dispatcher documented in F416 - [1] FUN_130005a10 0x130005a10, [2] the inline string $ z80 (0x30387a2024), [3]/[4] BADADDR, [5] data pointer 0x13000dd50, [6] BADADDR, [9] the marker 0x53 ('S'). Unlike x86/ARM (F415/F419, whose tables are two methods plus the shared scanf/error data block), the z80 table carries its own netnode name inline and leads with the notifier - the per-module tables differ in content while sharing the same construction idiom. Evidence: ghidra-z80-vtable.log.
### F422. MIPS processor main table resolved - the +0x00 vtable of F391's object is UNK_1300451a0 (sub-table UNK_130045190 at +0x80). Contents: [0] FUN_13001e4c0 0x13001e4c0 - the MIPS notify dispatcher of F416 - [1] FUN_13001cb60 0x13001cb60, then a string block starting The loaded binary file can be disassembled in various modes. Please select the desired ... (the MIPS endianness/mode selection prompt). So like z80 (F421) the MIPS table leads with its notifier, but unlike z80 it carries long UI messages instead of a netnode name. Across x86/ARM (shared scanf/error block), z80 (\$ z80 inline) and MIPS (mode-selection prompt) the tables are per-module while the first-code-pointer init idiom is shared. Evidence: ghidra-mips-vtable.log.
### F423. Notification core invoke_callbacks - invoke_callbacks 0x1000e5220 is the hub behind every notification cited in this report (F406's invoke_callbacks(3,6,...), _callui dispatches, plugin events). Behavior: if func_0x10009ef90 reports callbacks enabled it takes the UI callback table from context+0x690; class param_1 greater than 8 is a hard error (interr(0x57b)+swi(3)), so there are exactly NINE notification classes 0..8. With no UI table it locks the mutex at 0x101fddb78 and dispatches on the static table at 0x101fddb80; with one it dispatches on table+8 - both through FUN_1000e43e0. One special case bypasses the table result: class 0 with code 0x4b calls ieee_realcvt(*param_3, param_3[1], *(u16*)(param_3+2)) - which explains why ieee_realcvt is an exported function (the ieee2cpu/ieee_realcvt family in the export list): it is the floating-point conversion notification. Evidence: dll-decomp/dll_invoke_callbacks_1000e5220.c.
### F424. ida32 vs ida64 round 20 (swarm ida32-w12) - eight exports compared, ALL WIDTH-ONLY (211 normalized diff lines, 0 logic differences): append_cmt (6), find_byte (10), get_fixup (19), get_first_dref_from (35), get_first_cref_to (33), get_import_module_name (6), get_entry_qty (5), set_segm_start (97). Residual differences: EA/pointer width, the +0xc0 kernel-struct shift, a +0x48 segment-container shift, BADADDR width, widened netnode records and stack buffers. Selection was verified against the export list, all 16 prior ida32 findings files and ida.dll evidence availability. UNIQUE TOTAL: 125 ida32.dll exports directly compared; logic-differing set still three (init_database, save_database, get_loader_name). Evidence: ida-re/evidence/ida32-w12-findings.md.
### F425. The error reporter interr - interr 0x1003af370 never returns. It first queries func_0x1003b3c70 (the policy flag set by set_interr_throws, F296): if false it prints a formatted message (FUN_10004a6a0 with format UNK_1019c6ab0 and the numeric code) and executes swi(3); if true it captures a stack context (func_0x1003aeb20 into a stack buffer, formatted with UNK_101f561b8) and then also executes swi(3). So every interr(x) + swi(3) tail documented throughout this report is really just interr(x) - the trailing swi(3) shown by the decompiler is the unreachable return path, not a second trap. The numeric code is the message id printed in the non-throwing case. Evidence: dll-decomp/dll_interr_1003af370.c.
### F426. Four more plugin interfaces resolved (swarm plugin-chain-w4) - dbg: tables 0x18000ccd8/0x18000cce8 re-dumped and ALL FOUR slots decompiled - the first is the DBG ingestion path (dwarf/pdb debug-info ingestion, PE-header cross-check, image base from netnode altval(-2)), the second the 0x100-byte destructor, the third the event 0x5f netnode refresh, the fourth the +0x68-view destructor. idaclang: main vtable 0x1800174e0 (found in FUN_1800011e0) and both aux tables are views of ONE bank at 0x1800174b0 - the interior-view pattern again - with 12 CLANG_* records resolved, the 0xd0-byte destructor and the \$ idaclang event handlers documented. rust: bank 0x180006500 dumped (main table 0x180006540, listener tables, run entry, the 0xd8-byte destructor and event semantics). dalvik_user: the debugger_t vtable 0x18004b270 dumped (24 qwords), slots 0-7 decompiled, and the dispatcher 0x180005650 decoded as a command switch over 0..0x2c on that interface. Full detail (658 lines): ida-re/evidence/plugin-chain-w4-findings.md.
### F427. AVR processor main table resolved - the +0x00 vtable of F416's AVR object is PTR_FUN_1300087c0 (sub-tables PTR_FUN_130008760 at +0x80 and PTR_FUN_1300087b0 at +0xe8). Contents: [0] FUN_130003920 0x130003920 (the AVR notify dispatcher of F416), [1] FUN_130003010 0x130003010, [2]/[3] the sscanf format %1231[^=] = %d (the key=value config parser), [4] the literal SUBARCH, [5] FUN_130002fe0 0x130002fe0, [6] FUN_130004130 0x130004130, then the message The input file is ... at [8]. So the AVR table mixes its notifier, two more methods and an INLINE CONFIG PARSER for SUBARCH = <n> - the sub-architecture selection that the $ atmel config of F416 feeds. This is the most functionally explicit procs table so far (x86/ARM shared data, z80 netnode name, MIPS prompt, AVR config format). Evidence: ghidra-avr-vtable.log.

### F428. Six processor init-chain callees at level 2 (swarm procs-body-w4) - deeper documentation of the F414 modules, exposing each ISA's fixup-record model: SPARC fixup FUN_130009470 is a 10-bit PC-relative patcher; the SPARC chain uses the "$ sparc" netnode, two 0x38-byte fixup records named LO10 and HI22, refinfo records, and its only trap is interr(0x2860) on processor-name exhaustion. HPPA notify FUN_130008070: "$ hppa" node, hpux.cfg ioports, two fixup records L21 and R11 with branch and load/store displacement callbacks, two refinfos, and "$ got"/DP resolution. S390 notify FUN_1300043e0: NO netnode; two fixup records PC16BDL and PC32BDL, and UTF-32BE as default encoding. TriCore notify FUN_13001a480: "$ tricore" node, HIGHA16 refinfo/format block, tricore.cfg device, a register-finder object and a case-99 dispatch table. Xtensa notify FUN_1300076f0: "$ xtensa options" node, instruction-format table install, four option altvals/supvals persisted at keys -1..-4. RISC-V constructor FUN_1300127c0: five fixup records (HI20, GOT20, LO12I, LO12S, CALL) with apply FUN_130014500 (op_offset_ex + macro fixups, connecting to F251) and their field handlers. Evidence: ida-re/evidence/procs-body-w4-findings.md.

### F429. ida32 vs ida64 round 21 (swarm ida32-w13) - eight new exports (all verified absent from the 21 prior rounds), ALL WIDTH-ONLY (564 diff lines, no logic difference): set_func_end 0x1002192e0 vs 0x1002243b0 (312), set_func_start 0x100219320 vs 0x1002243f0 (171), split_sreg_range 0x100107020 vs 0x10010d100 (6), set_default_sreg_value 0x100106f00 vs 0x10010ce50 (20), add_hidden_range 0x100078cc0 vs 0x10007b460 (17), get_frame_size 0x10024bc90 vs 0x100256d00 (7), demangle_name 0x10030ba50 vs 0x100319160 (2), patch_dword 0x1001de130 vs 0x1001e77d0 (29). Residual hunks: 4- vs 8-byte EA/pointer fields, the +0xc0 kernel shift, struct-member shrink, element strides, or the 64-bit-only max_ea guard compiled out (patch_dword). UNIQUE TOTAL: 133 ida32.dll exports directly compared; logic-differing set still three. Evidence: ida-re/evidence/ida32-w13-findings.md and zerg-work/ida32-w13/diff-all.txt.
### F430. Debugger plugin vtables resolved (swarm plugin-chain-w5) - main tables from the init constructors: win32_user UNK_180023ee8, windbg_user UNK_180025cf8, gdb_user UNK_18003d398, xnu_user UNK_180055508. All four are 7-slot tables with a shared structure: [0] a run trampoline (CALL [*this+0x20]; return 1), [1] the deleting destructor whose free sizes 0x630/0x1078/0x898/0x9f8 match the F319-F322 object sizes exactly (independent corroboration), [2] get-debugger-interface returning object+0xe0 for the Windows debuggers or +0x1e8 for the remote GDB/XNU ones. The +0x68 view is the event-8 listener, and its slot [0] is the debugger command dispatcher - a switch over cases 0..0x2c on the embedded debugger_t with an attach trap interr(0x5f2) - the SAME 0..0x2c command range decoded for dalvik_user in F426, proving one debugger command interface across native and VM debugger plugins. F116's gdb trampoline 0x180004980 -> vtable+0x20 is confirmed. Evidence: ida-re/evidence/plugin-chain-w5-findings.md.

### F431. PPC processor main table resolved - the +0x00 vtable of F395's object is UNK_13005eeb8 (sub-tables UNK_13005ee58 at +0x80 and UNK_13005eea8 at +0xe8). Contents: [0] FUN_130024720 0x130024720 (the PPC notify dispatcher of F416), [1] FUN_130022bc0 0x130022bc0, then the message Bad ISA flags; assuming AltVec decoding. - so the PPC module validates its ISA flag word and falls back to Altivec instruction decoding. Across the six resolved procs tables the pattern is now fully characterized: the notifier is always slot [0], exactly one more method follows, and the rest of the table is module-specific data or messages (x86/ARM shared scanf/error block, z80 $ z80 name, MIPS mode prompt, AVR SUBARCH config format, PPC AltVec fallback message). Evidence: ghidra-ppc-vtable.log.

### F432. Four more interfaces resolved at vtable level (swarm plugin-chain-w6) - hexx64 state vtable 0x1802e8180 has 4 slots: configure (the options editor), release (frees the 0x5a8 object), a zero stub, and the decompilation-failure handler with its #error/exit trap. eh34 main table 0x18005fa10: the run path is slot [0] returning 1 - the descriptor's run entry is 0 because eh34 is hook-driven - plus the 0xdb0 destructor, an interior view at [8] = main+0x40 (the interior-pointer pattern again), three {data, dtor, getter} records, and the +0x68 sub-object's 0xd48-byte interface bank at 0x18005f8a0. idapython3 event handler FUN_18000b080: code 0x14 drains the Python-holder vector after force-freeing forms, 0x4b rebuilds idc.ARGV and executes a script, 0x4c sets the interactive flag, prints the banner fallback and executes. dalvik_user dispatcher FUN_180005650: the full 76-slot debugger_t vtable 0x18004b270 with the complete case-to-offset map (0..0x2c), the attach path FUN_1800052e0, and slots +0x40/+0x50/+0x70 decompiled. Evidence: ida-re/evidence/plugin-chain-w6-findings.md.

### F433. ida32 vs ida64 round 22 (swarm ida32-w14) - eight new pairs, each verified absent from the 133 already compared: build_loaders_list, find_extlang, install_extlang, get_ida_subdirs, visit_borrowed_licenses are IDENTICAL after address normalization (0 diff lines - the first fully identical pairs found); create_strlit is width-only (23 diff lines: EA truncation, BADADDR 32/64); and TWO have genuine non-width differences: init_plugins (24 diff lines - ida32 has an extra relative-path matching loop, 3 extra call sites confirmed in asm) and set_processor_type (200 diff lines - widths/struct shifts PLUS two 64-bit-only blocks present only in ida.dll: an is_cvt64 guard and a 0x10002000 inf-flag guard with an extra inf-bit call). The is_cvt64 guard reappearing here ties to init_database's logic difference, so the cvt64 conversion path is a systematic 32/64 divergence, not an isolated one. UNIQUE TOTAL: 141 ida32.dll exports compared; logic-differing set grows to FIVE (init_database, save_database, get_loader_name, init_plugins, set_processor_type). Evidence: ida-re/evidence/ida32-w14-findings.md and zerg-work/ida32-w14/.

### F434. S390 processor main table resolved - FUN_130004290 0x130004290 (LPH[6]) gates on 0x59, allocates exactly 0x80 bytes (matching F414's size) and assigns vtable UNK_13001dff0, returning the object directly (no set_module_data - the S390 deviation recorded in F414 is visible here). The table: [0] FUN_1300043e0 0x1300043e0 (the S390 notify of F416/F428), [1] FUN_130004380 0x130004380, [2] the literal UTF-32BE - confirming F428's default-encoding claim at table level - [4] 0x38, [5] data pointer 0x13001e048, [6] 0x0001110200000008, [7] 2. The S390 module is the most self-contained of the processor set: 0x80-byte object, no module-data publication, one notifier, one method and an encoding literal. Evidence: ghidra-s390-vtable.log and dll-decomp/dll_0x130004290_130004290.c.

### F435. Six more processor init bodies (swarm procs-body-w5) - tms320c6 LPH[6] 0x130006d80, size 0xa0, vtable 0x13000db20, notifier FUN_1300071e0 ("$ tms", TMS6_SCALE_OFFSETS); st9 0x1300065a0, size 0x1250 (the largest state object so far), vtable 0x13000f098, notifier FUN_130006f80 ("$ st9", custom refinfo, register print style); h8 0x13000d610, size 0xe8, vtable 0x1300147c8, notifier FUN_13000dd40 ("$ h8", h8.cfg, interr 0x2860); i960 0x130002720, size 0xad0, vtable 0x130008c08, notifier FUN_1300031f0 ("$ i960", I960.CFG/I960_STRICT); m16c 0x130010950, size 0x218, vtable 0x130017138, notifier FUN_130011050 ("$ m16c", SFR segment, interr 0x285f); nec850 0x1300093b0, size 0x110, vtable 0x13001c540, notifier FUN_130009dc0 ("$ prog pointers", event hook). All six gate on 0x59 - NINETEEN distinct ISAs now confirm the shared selector - and all publish via set_module_data. State sizes across the whole procs set now span 0x80 (S390) to 0x1250 (ST9). Evidence: ida-re/evidence/procs-body-w5-findings.md.

### F436. ida32 vs ida64 round 23 (swarm ida32-w15) - eight new pairs, ALL WIDTH-ONLY (207 normalized diff lines): get_word, get_sourcefile, get_xrefpos, set_xrefpos, get_frame_var, get_reg_name, get_forced_operand, set_forced_operand. Residuals: the -0xc0 kernel shift, EA/struct shrink, and max_ea plus is_cvt64 guards compiled out of the 32-bit build - get_xrefpos's is_cvt64 branch is documented as a 64-bit data-format compatibility path, the third appearance of that guard (init_database, set_processor_type F433, get_xrefpos). UNIQUE TOTAL: 149 ida32.dll exports directly compared. Evidence: ida-re/evidence/ida32-w15-findings.md.
### F437. ARM interface view completed - dumping the two sub-tables of F346's object: +0x80 (UNK_130060638) = {FUN_1300260b0, FUN_130022c00} and +0x90 (UNK_130060648) = {FUN_130026910, FUN_130022c00}, both two code slots, while the main table at +0x00 (F419) = {FUN_130024870, FUN_130022b20} followed by the shared data block. FUN_130022c00 appears in BOTH sub-tables - a method shared by the two views - and the whole object is therefore three 2-slot interfaces plus one shared data block. This matches the dwarf plugin pattern (F324/F325/F420: one bank with interior views) at the processor level: the +0x80/+0x90 pointers are views onto two-slot interfaces of one object, not independent vtables. Evidence: ghidra-arm-subtables.log.

### F438. x86 interface view completed - the +0x78 pointer of F370's object is UNK_130150358 = 0x130150368 - 0x10, an INTERIOR view two qwords before the main table, holding {FUN_13005c780, FUN_13005b830} and then continuing directly into the main table {FUN_13005d060, FUN_13005b870} plus the shared data block (F415). So x86, like ARM (F437) and dwarf (F325/F420), uses ONE code bank with interior interface pointers rather than independent vtables: every table pointer recorded across this report should be read as an offset into a single bank unless proven otherwise. This generalizes F325 from a dwarf-specific correction to an architecture-wide pattern with three confirmed instances (dwarf, ARM, x86). Evidence: ghidra-x86-subtable.log.

### F439. ida32 vs ida64 round 24 (swarm ida32-w16) - eight exports, ALL WIDTH-ONLY (138 diff lines, 0 logic differences): get_32bit 0x100079a90 vs 0x10007c300 (15), get_original_dword 0x1001dde20 vs 0x1001e7480 (11), get_wide_word 0x10007a390 vs 0x10007cc20 (6), netnode_prev 0x1003567f0 vs 0x100364320 (50), netnode_delvalue 0x1003564c0 vs 0x100363ff0 (20), get_func_bitness 0x100218c40 vs 0x100223d20 (8), get_func_chunknum 0x100218c80 vs 0x100223d60 (8), set_segm_addressing 0x100204bd0 vs 0x10020edb0 (20). Each name verified absent from the already-compared set first. UNIQUE TOTAL: 157 ida32.dll exports directly compared; the five-name logic-differing set (init_database, save_database, get_loader_name, init_plugins, set_processor_type) is unchanged. Evidence: ida-re/evidence/ida32-w16-findings.md.
### F440. HPPA processor main table resolved - FUN_130007c30 0x130007c30 (LPH[6]) sets vtable UNK_13000e3e0. Contents: [0] FUN_130008070 0x130008070 (the HPPA notify of F416/F428), [1] FUN_130007d70 0x130007d70, [2]/[3] the format string 01 20 6c 25 25 25 73 02 with length 0x20 and [4]/[5] 01 20 72 25 25 25 73 02 with length 0x20 (two printf-style templates for left/right relocation rendering), [6]/[7] the literal _GLOBAL_OFFSET_TABLE. The GOT name in the table directly corroborates F428's finding that the HPPA notifier resolves the $ got netnode and the DP register - the table carries the exact symbol name used for that resolution. Evidence: ghidra-hppa-vtable.log and dll-decomp/dll_0x130007c30_130007c30.c.

### F441. Six more processor init chains (swarm procs-body-w6) - state-object sizes: alpha 0xe0, arc 0x14d0, h8500 0xa0, i51 0x120, i860 0x80, ia 0x15e8 (the new largest, above ST9's 0x1250 from F435). ALL SIX gate on 0x59 - TWENTY-FIVE distinct ISAs now confirm the shared selector. Notifiers expose the netnode namespaces "$ alpha", "$ arc", "$ h8/500" and "$ intel 8051". Two structural exceptions: i860 and ia skip set_module_data (joining S390 from F434), with i860 having no notify case 0/1/4/8 at all and ia reading the shared "$ got" node (the same GOT netnode as HPPA F428/F440). Evidence: ida-re/evidence/procs-body-w6-findings.md.

### F442. H8500 processor main table resolved - FUN_130003b40 0x130003b40 (LPH[6]) sets vtable UNK_1300073b0. Contents: [0] FUN_130003db0 0x130003db0 (the H8/500 notify behind F441's "$ h8/500" node), [1] FUN_130003c50 0x130003c50, [2] the literal far 00 near (the H8/500 memory-model names), [4]/[5] two packed format fragments (25 73 01 09 3a 02 09 20 = %s 01/09 : 02/09 space, and 01 04 %s space %s 02), [6] a record containing the text cfg (04 00 00 00 cfg 00) - the h8500.cfg configuration file name that F441's ioports read uses. So the H8500 table carries its notifier, one method, the far/near model names, printing templates and the cfg name, matching the AVR pattern (F427) of a table that is half code, half module config. Evidence: ghidra-h8500-vtable.log and dll-decomp/dll_0x130003b40_130003b40.c.

### F443. Five hexdsp opcode families characterized (swarm hexapi-w2) - extends F402's 26 characterized opcodes with five COMPLETE families (43 callees decompiled): family 18 (ops 0xea-0xf6) = the address-range-set interface (subset, intersect, containment, length, compare, print - built on the rangeset_t of F276/F277); family 21 (0x111-0x11d) = a tagged variant value container with lvar and float payloads and the copy/assign/swap/destructor quad; family 24 (0x138-0x144) = type-detail records (tinfo<->details with arglocs, compare, print - connecting to print_tinfo F257 and optimize_argloc F252); family 30 (0x186-0x192) = the microcode function (mba_t) interface (stack argloc, blocks, passes, lvar preallocation, message dump); family 35 (0x1c7-0x1d3) = the ctree item/visitor interface (recursive walk, type propagation, item copy/destructor/swap/compare). Each family is documented with all 13 opcodes, handler addresses and per-method behavior. The 625-opcode surface is now mapped at family level for 48 families, with 31 opcodes characterized in depth. Evidence: ida-re/evidence/hexapi-w2-findings.md.

### F444. ida32 vs ida64 round 25 (swarm ida32-w17) - eight new exports, each verified absent from all 25 prior rounds and backed by an ida.dll twin: netnode_hashval, netnode_qgetblob, update_func, rebase_program, get_segm_by_sel, segtype, set_tail_owner, func_item_iterator_prev. ALL WIDTH-ONLY after address normalization (127 diff lines total): 4- vs 8-byte EA/node/pointer fields, the -0xc0 kernel shift, struct shrink, max_ea guards compiled out. UNIQUE TOTAL: 165 ida32.dll exports directly compared; the logic-differing set is unchanged at five (init_database, save_database, get_loader_name, init_plugins, set_processor_type). Evidence: ida-re/evidence/ida32-w17-findings.md.
### F445. i51 processor main table resolved - FUN_1300042f0 0x1300042f0 (LPH[6]) sets vtable UNK_13000a1a8 (sub-tables UNK_13000a148 at +0x80 and UNK_13000a198 at +0xe8). Contents: [0] FUN_130005150 0x130005150 (the i51 notify), [1] FUN_130004590 0x130004590, [2]/[3] the register-name strings FSR, INTM and EM (the 8051 special-function-register names), [4]/[5] the netnode name "$ intel 8051" - matching the notifier namespace recorded in F441 - and [6]/[7] the strings CODE and source. So the i51 table is notifier + method + SFR register names + its netnode name + segment/source class names, another half-code half-config table like AVR (F427) and H8500 (F442). Evidence: ghidra-i51-vtable.log and dll-decomp/dll_0x1300042f0_1300042f0.c.

### F446. ida32 vs ida64 round 26 (swarm ida32-w18) - eight new exports (verified against all 26 prior rounds; every ida.dll twin decompile was body-identical to the dll-decomp evidence): netnode_hashstr 0x1003566c0 vs 0x1003641f0 (4 diff lines), netnode_altval_idx8 0x1003562c0 vs 0x100363df0 (24, the 4-byte netnode mode), rangeset_t_contains 0x1003b59e0 vs 0x1003c4a20 (41, range_t is 8 vs 16 bytes - connecting to F276/F277), get_first_dref_to 0x1000abfa0 vs 0x1000af440 (16), get_next_fcref_from 0x1000b1cb0 vs 0x1000b4fb0 (18), iterate_func_chunks 0x1002191a0 vs 0x100224270 (2), get_prev_sreg_range 0x100106ad0 vs 0x10010ca10 (9, struct copy), and qstrcmp 0x1004169b0 vs 0x100425910 which is FULLY IDENTICAL (0 diff lines - the second identical pair after F433's five). 114 diff lines total, 0 logic differences. UNIQUE TOTAL: 173 ida32.dll exports directly compared; logic-differing set unchanged at five. Evidence: ida-re/evidence/ida32-w18-findings.md.
### F447. Six more processor init chains with tables (swarm procs-body-w7) - mc6812 LPH[6] 0x130005820, size 0x160, vtable 0x13000cb68, notifier FUN_130006110; mc6816 0x130003440, 0xe8, 0x1300340a0, FUN_130003dd0; m740 0x1300020c0, 0xe8, 0x130006358, FUN_130002780; m7700 0x130002f80, 0x108, 0x130008458, FUN_130003930; m7900 0x13000c900, 0x100, 0x130012018, FUN_13000d080; m32r 0x130003420, 0xf8, 0x1300096c0, FUN_130003d00. All six gate on 0x59 and publish via set_module_data with the module-data global at LPH+0x140, and their netnode namespaces are "$ mc6812", "$ mc6816", "$ m740", "$ m7700", "$ m7900" and "$ m32r". The 0x59 selector is now confirmed on 31 processor modules. One deeper callee per module was decompiled (mc6812 operand-type resolver, m7700 ioport reader, m32r callui dialog). Evidence: ida-re/evidence/procs-body-w7-findings.md.

### F448. m740 processor main table resolved - vtable UNK_130006358 (from F447's table): [0] FUN_130002780 0x130002780 (the m740 notifier of F447), [1] FUN_130002360 0x130002360, then the message No device defined in the configuration file. So the m740 module validates its configuration (the m740.cfg-style device description read by its notifier) and reports a missing device through the table. This is the seventh procs main table resolved and it follows the same half-code half-config shape as AVR (F427), H8500 (F442) and i51 (F445). Evidence: ghidra-m740-vtable.log.

### F449. ida32 vs ida64 round 27 (swarm ida32-w19) - eight new core exports (all ida.dll twins body-identical to recorded evidence): get_segment_combination 0x100081a70 vs 0x100084580 is IDENTICAL (0 diff lines - third identical pair), while get_item_flag, set_op_type, set_default_dataseg, get_data_elsize, get_zero_ranges, get_segment_translations and set_segment_translations are WIDTH-ONLY (5/4/12/18/19/25/28 diff lines; 111 total). No logic differences. UNIQUE TOTAL: 181 ida32.dll exports directly compared; logic-differing set stays at five. Evidence: ida-re/evidence/ida32-w19-findings.md.
### F450. Six more processor init chains (swarm procs-body-w8) - m65 LPH[6] 0x130002200: 0x80-byte object, vtable 0x1300058b8, and a NEW DEVIATION - no netnode and no set_module_data at all; m65816 0x1300033e0: 0x110, vtable 0x13000b9e0, "$ m65816" mapper/hash state; mc8 0x130002f50: 0xbc8, vtable 0x13000a040, "$ mc68xx"; nds32 0x13000a960: 0xb8, vtable 0x13001ae30, "$ nds32" plus a 0xf8-byte register finder; nec850 0x1300093b0 reconfirmed with sub-table 0x13001c530 resolved and the sreg-event helper FUN_13000af50 documented; pic 0x1300049c0: 0x120, vtable 0x13000ac48, "$ pic", family selector FUN_130006b90 (pic12/14/16.cfg). All six gate on 0x59 - THIRTY-SIX processor modules now confirm the shared selector - and each section records LPH[6], gate, size, vtable, notifier and one deeper callee. m65 joins S390, i860 and ia in skipping set_module_data. Evidence: ida-re/evidence/procs-body-w8-findings.md.

### F451. m65816 processor main table resolved - vtable 0x13000b9e0 (from F450): [0] FUN_130003ec0 0x130003ec0 (the m65816 notifier), [1] FUN_1300037b0 0x1300037b0, then three mapper-type names: TypeNormal at [2]/[3], TypeBxsSlotted at [4]/[5] and TypeBxsBios at [6]/[7]. These are the 65816 memory-mapping modes of the module ("BXS" = banked extended-slot variants, the SNES-style mapping schemes), i.e. the mapper/hash state that F450's notifier section mentions. Eighth procs main table resolved; pattern holds (notifier at [0], one method, rest module config strings). Evidence: ghidra-m65816-vtable.log.

### F452. ida32 vs ida64 round 28 (swarm ida32-w20) - eight new exports (verified absent from the 216-name compared set): add_cref 0x1000b14a0 vs 0x1000b4830 (177 diff lines), del_cref 0x1000b1790 vs 0x1000b4b30 (32), func_item_iterator_next 0x1002186b0 vs 0x100223750 (32), get_fchunk 0x100218b80 vs 0x100223c60 (26), get_immvals 0x1000bac00 vs 0x1000be2c0 (222), parse_decl_ex 0x100265a40 vs 0x1002715c0 (2), print_operand 0x1000bb3e0 vs 0x1000beb20 (4), set_segm_base 0x100204cf0 vs 0x10020eee0 (16). ALL WIDTH-ONLY (511 diff lines): EA/pointer widths, context +0x5a8/+0x668, kernel-struct +0x58, tree +0x538/+0x588, netnode tag +0x9e/+0xa7, and add_cref's 64-bit-only max_ea clamp. Provenance: 7/8 body-identical to dll-decomp; add_cref differs only in one symbol name (auto_mark_range vs an unresolved thunk to the same target) caused by the -noanalysis import. UNIQUE TOTAL: 189 ida32.dll exports directly compared; logic-differing set unchanged (init_database, save_database, get_loader_name, init_plugins, set_processor_type). Evidence: ida-re/evidence/ida32-w20-findings.md.
### F453. Six more processor init chains (swarm procs-body-w9) - tms32028, tms32054, tms320c1, tms320c3, tms320c5, spc700 all documented with LPH[6], gate, size (0x88-0x140), vtable and notifier. ALL SIX gate on 0x59, which now holds for 42 processor modules. Netnode namespaces: "$ tms320c28x", "$ tms320c54", "$ tms320c3x", "$ spc700"; tms320c1 and tms320c5 have NO netnode and skip set_module_data (joining S390, i860, ia and m65). One deeper callee per module was documented (tms320c1 operand/cref builder, tms320c3 file-type gate, spc700 ioport loader). Evidence: ida-re/evidence/procs-body-w9-findings.md.

### F454. spc700 processor main table resolved - FUN_1300027e0 0x1300027e0 (LPH[6], gate 0x59) sets vtable UNK_130008390. Contents: [0] FUN_130002ec0 0x130002ec0 (the spc700 notifier), [1] FUN_130002ad0 0x130002ad0, then the literal DSPRegisters and an EMBEDDED C SOURCE TEXT: enum DSP Registers { V0VOL = 0x... - the processor module carries its own register-declaration source, which it feeds to the declaration compiler (parse_decl of F253) at load time instead of hard-coding the register set. That is the same technique idaclang uses for CLANG_* records (F426) but self-contained inside the processor module. Ninth procs main table resolved. Evidence: ghidra-spc700-vtable.log and dll-decomp/dll_0x1300027e0_1300027e0.c.

### F455. Six more processor init chains (swarm procs-body-w10) - st7 LPH[6] 0x130002690, size 0xe8, vtable 0x130007920, notifier "$ st7", deeper ioport loader FUN_130002990; st20 0x1300019c0, 0xe8, 0x130007258, "$ st20", deeper operand analyzer FUN_1300014d0; st9 (deeper re-read) 0x1300065a0, 0x1250, 0x13000f098, "$ st9" + custom refinfo, deeper register-name writer FUN_1300079e0; unsp 0x130002700, 0x80, 0x130004fa0, NO netnode, deeper out_insn printer FUN_1300024f0; xa 0x130007910, 0x80, 0x13000d9c8, NO netnode, deeper out_insn printer FUN_130007620 (adds 0x200-flag text); z8 0x130002d80, 0xf0, 0x1300082f8, "$ Zilog Z8", deeper segment creator FUN_130003090. The 0x59 gate is now confirmed on 48 processor modules, and unsp and xa join the no-set_module_data deviation set (S390, i860, ia, m65, tms320c1, tms320c5, unsp, xa). Evidence: ida-re/evidence/procs-body-w10-findings.md.

### F456. ida32 vs ida64 round 29 (swarm ida32-w21) - eight fresh exports, ALL WIDTH-ONLY (204 normalized diff lines, 0 logic differences): add_dref, apply_tinfo, find_selector, get_abi_name, get_fixup_desc, get_frame_part, get_mapping, get_udm_by_tid. The one suspicious apply_tinfo hunk was resolved in raw assembly - both builds pass 0 as op_offset's sixth argument. Provenance: 7/8 evidence-body-identical; get_frame_part differs only by a get_ph() symbol-resolution artifact. UNIQUE TOTAL: 197 ida32.dll exports directly compared; logic-differing set unchanged at five. Evidence: ida-re/evidence/ida32-w21-findings.md.
### F457. z8 processor main table resolved - vtable 0x1300082f8 (from F455): [0] FUN_130003950 0x130003950 (the Zilog Z8 notifier of F455), [1] FUN_130003020 0x130003020, [2]-[6] the message Error in definition of segment %s %s, [7] the literal CODE. The segment error text pairs with F455's deeper segment creator FUN_130003090 - the module reports malformed segment definitions through this table. Tenth procs main table resolved; the same shape holds (notifier at [0], one method, then module text). Evidence: ghidra-z8-vtable.log.

### F458. Six more processor init chains (swarm procs-body-w11) - 78k0 (size 0xe8, notifier "$ 78k0", deeper ioport loader), 78k0s (0xe8, "$ 78k0s", operand analyzer), ad218x (0x2b0, "$ ad218x", operand analyzer - DEVIATION: stores module data at LPH+0x16c instead of the usual +0x140), c166 (0x120, "$ c166", port-name applier), f2mc (0xf8, "$ f2mc", RET marker scan), fr (0xe8, "$ fr", frame detector). All six gate on 0x59 - FIFTY-FOUR processor modules now confirm the shared selector - and slot [0] of each main table is the notifier exposing the netnode namespace. Evidence: ida-re/evidence/procs-body-w11-findings.md.

### F459. ida32 vs ida64 round 30 (swarm ida32-w22) - eight exports, ALL WIDTH-ONLY (442 normalized diff lines, 0 logic differences): set_switch_info 0x1001de810 vs 0x1001e7f20 (239 diff lines), get_aflags 0x100079bd0 vs 0x10007c440 (12), patch_word 0x1001de200 vs 0x1001e78f0 (22), put_word 0x1001de490 vs 0x1001e7b80 (4), find_imm 0x1001e4360 vs 0x1001eda80 (4), find_text 0x1001e4670 vs 0x1001eddb0 (25), set_segm_end 0x100204db0 vs 0x10020efa0 (68), upd_abits 0x10007c3b0 vs 0x10007ecb0 (68). Every residual difference is a 4-vs-8-byte EA/pointer/node, the kernel-global shift, struct-member widening, a BADADDR constant, or a max-EA mask/artifact. UNIQUE TOTAL: 205 ida32.dll exports directly compared; logic-differing set remains init_database, save_database, get_loader_name, init_plugins, set_processor_type. Evidence: ida-re/evidence/ida32-w22-findings.md.
### F460. mc6812 processor main table resolved - vtable 0x13000cb68 (from F447): [0] FUN_130006110 0x130006110 (the mc6812 notifier), [1] FUN_130005b80 0x130005b80, [2]/[3] the operand-size names tribyte and byte3 (the 68HC12 has 3-byte and 1-byte operand forms), [4] the netnode name "$ mc6812" (matching F447's notifier namespace), [7] BADADDR. Eleventh procs main table resolved; the notifier-first shape holds and this table is the first to carry operand-size class names. Evidence: ghidra-mc6812-vtable.log.

### F461. ida32 vs ida64 round 31 (swarm ida32-w23) - eight new exports (verified absent from the 232-name compared list; all ida.dll decompiles body-identical to recorded evidence): apply_fixup 0x10009a9b0 vs 0x10009dae0 (4 diff lines), decode_prev_insn 0x1000ba200 vs 0x1000bd8b0 (37), file2base 0x100252490 vs 0x10025d980 (4), lread 0x100253170 vs 0x10025e5f0 (4), netnode_altadjust 0x1003561e0 vs 0x100363d10 (4), put_byte 0x10007bc80 vs 0x10007e600 (4), qalloc 0x1003a0cf0 vs 0x1003afb40 (0 - IDENTICAL, fourth identical pair), validate_name 0x100095790 vs 0x100098690 (2, callee structurally identical). 59 diff lines total, 0 logic differences. UNIQUE TOTAL: 213 ida32.dll exports directly compared; logic-differing set unchanged at five. Evidence: ida-re/evidence/ida32-w23-findings.md.
### F462. Six more processor init chains (swarm procs-body-w12) - h8 (0xe8, deeper device-index applier FUN_13000eab0), i960 (0xad0, strict-flag persister FUN_130003d10), m32r (0xf8, ioport config loader FUN_130003780), oakdsp (0x108, "$ oakdsp", DEVIATION: module data at a global 0x5e88 past LPH), pic16 (0x120, "$ pic" namespace, netnode at +0xe0), sam8 (0x80 - NO netnode, NO sub-table and NO set_module_data, the most minimal processor module seen). All six gate on 0x59: with the earlier waves, 60 module sections covering 57 distinct processor modules confirm the shared selector. Evidence: ida-re/evidence/procs-body-w12-findings.md.

### F463. m7700 processor main table resolved - vtable 0x130008458 (from F447): [0] FUN_130003930 0x130003930 (the m7700 notifier), [1] FUN_130003450 0x130003450, then the message No device defined in the configuration file - the EXACT same text found in m740's table (F448), so the Mitsubishi 740/7700 modules share their device-configuration validation code and message. Twelfth procs main table resolved. Evidence: ghidra-m7700-vtable.log.

### F464. ida32 vs ida64 round 32 (swarm ida32-w24) - eight new exports (verified absent from the 248-name compared set; exact-name dll-decomp evidence for each): add_byte, add_word, getseg, set_segm_class, move_segm_start, get_hidden_range, update_hidden_range and get_stkarg_area_info. Seven are WIDTH-ONLY and get_stkarg_area_info is effectively IDENTICAL (differs only by a warning-comment address): 209 normalized diff lines, 0 logic differences. update_hidden_range's large diff was proven to be inlining - the journaling that ida.dll inlines lives in ida32's callee FUN_10012f7d0 with the same logic. UNIQUE TOTAL: 221 ida32.dll exports directly compared; logic-differing set unchanged (init_database, save_database, get_loader_name, init_plugins, set_processor_type). Evidence: ida-re/evidence/ida32-w24-findings.md.
### F465. .i64 B-tree page model documented field by field (swarm btree-w1) - 41 functions re-decompiled in a private project, extending F36/F37. Page header is 6 bytes: u32 level/leaf flag at +0, u16 record count at +4; 6-byte slots start at +6; the free-space pointer lives in sentinel slot[count]+4. Slot fields: f0 = key prefix length, f1 = child/skip count, f2 = record offset. Limits: max key 0x204, value part 0x404, reconstruction limit 0x60e. Cursor stack entries are 0x20 bytes: +0 page id, +8 page handle, +0x10 count, +0x18 index, +0x1c match flag, +0x1e saved slot field. CHECKSUM VERDICT (answers dbverify N7): there is NO per-page checksum - confirmed; pages are raw qread/qwrite of page_size bytes at page_id*page_size, every header byte is accounted for and no digest call exists anywhere in the path. Two corrections: page-8 is the page SIZE (in-memory field), not a page id; and the slot base is +6 (F36's +10 is slot[0]+4, i.e. the first slot's free pointer). All claims are tagged verified-by-code or inferred in the evidence file. Evidence: ida-re/evidence/btree-w1-findings.md.

### F466. m7900 processor main table resolved - vtable 0x130012018 (from F447): [0] FUN_13000d080 0x13000d080 (the m7900 notifier), [1] FUN_13000cbf0 0x13000cbf0, then the message No device defined in the configuration file. This is the THIRD Mitsubishi module carrying that exact text (m740 F448, m7700 F463, m7900 here), confirming the M16/M740/M7700/M7900 family shares one device-configuration validation implementation across its processor DLLs. Thirteenth procs main table resolved. Evidence: ghidra-m7900-vtable.log.

### F467. ida32 vs ida64 round 33 (swarm ida32-w25) - eight exports, ALL WIDTH-ONLY (132 normalized diff lines, 0 logic differences): add_auto_stkpnt 0x10024b570 vs 0x1002565f0 (4), chunk_start 0x100079140 vs 0x10007b900 (26), create_16bit_data 0x1000792b0 vs 0x10007ba80 (9), decode_preceding_insn 0x1000ba120 vs 0x1000bd7c0 (17), enable_flags 0x100079a10 vs 0x10007c240 (12), end_ea2node 0x100079a40 vs 0x10007c270 (22), equal_bytes 0x1001e4000 vs 0x1001ed6f0 (4), find_binary 0x1001e4040 vs 0x1001ed730 (38). end_ea2node's only real extra is the 64-bit-only EA sign-extension guard for 4-byte databases - the same guard pattern as get_forced_operand in F436. UNIQUE TOTAL: 229 ida32.dll exports directly compared; logic-differing set unchanged at five. Evidence: ida-re/evidence/ida32-w25-findings.md.
### F468. Six more processor chains (swarm procs-body-w13) - pdp11 LPH[6] 0x130002fc0: gate 0x59, 0x98-byte object, vtable 0x130006370, notifier FUN_1300031c0 ("$ pdp-11 overlay translations" at +0x78), publishes via set_module_data. sh3 0x130008560: gate 0x59, 0xc68-byte object, vtable 0x13000dbe0, notifier FUN_130009040 ("$ sh3 additional info" at +0xf8 - a module-data offset deviation), interr(0x2860) trap. Second-level callees for four F428 modules: xtensa FUN_130008110 (options dialog/mask rebuild), tricore FUN_130019950 (device ioport/register materializer), sparc FUN_13000a0c0 (options dialog + cfgopt apply), s390 FUN_1300045a0 (fixup registration; s390 still has no set_module_data). All gate on 0x59. Evidence: ida-re/evidence/procs-body-w13-findings.md.

### F469. mc6816 processor main table resolved - vtable 0x1300340a0 (from F447): [0] FUN_130003dd0 0x130003dd0 (the mc6816 notifier), [1] FUN_1300036e0 0x1300036e0, then the dialog text MC6816 specific options\n followed by a dialog template beginning %*\n <~C~> ... choose device nam... - the ~C~ marker is IDA's dialog hotkey syntax, so this table embeds the processor's options dialog (a device-name chooser) as data. Fourteenth procs main table resolved; the family pattern now spans messages, config formats, register names, mapper names, operand-size names, an embedded C enum (spc700 F454) and now a full dialog template. Evidence: ghidra-mc6816-vtable.log.

### F470. ida32 vs ida64 round 34 (swarm ida32-w26) - eight exports, ALL WIDTH-ONLY (181 normalized diff lines, 0 logic differences): create_switch_table (88), func_does_return (24), netnode_altshift (4), netnode_inited (2), netnode_qvalstr (32), parse_binpat_str (4), segm_adjust_diff (14), segm_adjust_ea (13). Each verified absent from the 256-name compared set and backed by an exact-name twin; every ida.dll decompile body-identical to dll-decomp evidence. Details: kernel +0x5a8/+0x668 and netnode +0x5e8/+0x6a8 shifts, switch_info_t offsets shifting monotonically with widened fields, func_t +8->+0x10, the 32-bit netnode specialization in netnode_qvalstr, and the 64-bit-only EA truncation compiled out of segm_adjust_diff/ea (an alias stub in ida32 vs two functions in ida.dll); the one CONCAT44 hunk was checked against the callee (uint param_5) and is a dead high half. UNIQUE TOTAL: 237 ida32.dll exports directly compared; logic-differing set unchanged at five. Evidence: ida-re/evidence/ida32-w26-findings.md.
### F471. Six more processor init chains (swarm procs-body-w14) - all six LPH[6] bodies gate on 0x59: dsp56k 0x260, i196 0xa0, kr1878 0xc8, rl78 0xe8, m16c 0x218, m32r 0xf8 (lx is not a procs DLL, so rl78 was substituted). Notifiers: "$ dsp56k", "$ rl78", "$ m16c", "$ m32r" at +0x78; "$ kr1878" at +0xa8 (a netnode-offset deviation); i196 has no netnode and no set_module_data. Deeper callees documented per module (dsp56k processor-type setter FUN_130017930, kr1878 ioport renamer FUN_130004110, m32r options callback FUN_130003a40). Evidence: ida-re/evidence/procs-body-w14-findings.md.

### F472. m65 processor main table resolved - vtable 0x1300058b8 (from F450): [0] FUN_130002340 0x130002340, [1] FUN_1300022e0 0x1300022e0, [2] zero, [3]/[4] data pointers 0x130007150 and 0x1300071f0, [5]/[6] BADADDR, [7] 0x140. Unlike every other resolved procs table this one has NO string block at all - no messages, no netnode name, no config text - which exactly matches F450's reading of m65 as the most minimal module (no netnode, no set_module_data). Fifteenth procs main table resolved; the table contents range from m65's bare two-method form to AVR's embedded config parser (F427) and mc6816's dialog template (F469). Evidence: ghidra-m65-vtable.log.

### F473. mc8 processor main table resolved - vtable 0x13000a040 (from F450): [0] FUN_130003840 0x130003840 (the mc8 notifier), [1] FUN_1300033d0 0x1300033d0, [2]/[3] the placeholder name pd.unused2, [4] the netnode name "$ mc68xx" (matching F450's notifier namespace), [6]/[7] the placeholder pd.unused. The pd.* names are reserved/unused-field placeholders in the module's register or netnode schema. Sixteenth procs main table resolved. Evidence: ghidra-mc8-vtable.log.

### F474. tms320c6 processor main table resolved - vtable 0x13000db20 (from F435): [0] FUN_1300071e0 0x1300071e0 (the tms320c6 notifier), [1] FUN_130006ee0 0x130006ee0, [2]/[3] the netnode name "$ tms node", then the instruction-class names CALL at [4], BRANCH at [5] and INDIRECT at [7]. The TMS320C6's branch/call/indirect addressing classes are thus table data, and the netnode name refines F435's "$ tms" to "$ tms node". Seventeenth procs main table resolved. Evidence: ghidra-tms320c6-vtable.log.

### F475. pic processor main table resolved - vtable 0x13000ac48 (from F450): [0] FUN_130005c60 0x130005c60 (the pic notifier), [1] FUN_130004ce0 0x130004ce0, [2]-[4] the format string add_mapping %a -> %a with a trailing newline (a diagnostic for address-mapping insertion), [5] DATA, [6] FSR (register names), [7] the start of a help text HELP\nPIC... Eighteenth procs main table resolved. Evidence: ghidra-pic-vtable.log.

### F476. ida32 vs ida64 round 35 (swarm ida32-w27) - eight new core exports (42 normalized diff lines total): get_idp_name 0x1000a1b90 vs 0x1000a4eb0, get_import_module_qty, get_strlit_contents, get_tinfo_size, is_loaded, netnode_charval, netnode_hashnext, term_kernel. Seven are width-only. get_idp_name is the SIXTH LOGIC DIFFERENCE: ida32 additionally strips a trailing 32 before the extension separator - the same normalization pattern as get_loader_name (F404, coordinator-verified in F407) - while ida.dll does not. So the 32-bit build systematically normalizes module/loader names by removing the 32 suffix in at least two places, which is a coherent design difference rather than an isolated one. UNIQUE TOTAL: 245 ida32.dll exports directly compared; logic-differing set is now SIX (init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name). Evidence: ida-re/evidence/ida32-w27-findings.md and zerg-work/ida32-w27/diff-all.txt.
### F477. m32r processor main table resolved - vtable 0x1300096c0 (from F447): [0] FUN_130003d00 0x130003d00 (the m32r notifier), [1] FUN_130003710 0x130003710, then the help text HELP\nMitsubishi 32-bit (m32r) related operations: \n. Nineteenth procs main table resolved; this is the first table whose payload is a help string rather than a message, config format, register name or dialog template. Evidence: ghidra-m32r-vtable.log.

### F478. Six deeper processor callees documented (swarm procs-body-w15) - sam8 FUN_130002b10 (operand formatter, calls remember_problem - the F287 problem-list entry), pic FUN_130006e40 (ioport applier persisting to "$ pic" supval 0x53), pic16 FUN_1300050e0 (options form, interr(0x208)), avr FUN_130003190 (ioport config loader), arm FUN_1300329d0 (a fixup descriptor BANK: MV16*, PAGEOFF, PREL31, PAGE, HI12, LO21 - these are the ARM ELF relocation kinds, extending the fixup-record model of F428), mips FUN_130027040 (register-finder constructor, connecting to F283's reg_finder). LPH[6] and the 0x59 gate were re-confirmed for all six and two earlier offset claims were corrected after re-check. Evidence: ida-re/evidence/procs-body-w15-findings.md.

### F479. Four more hexdsp families characterized (swarm hexapi-w3) - extends F443: family 14 (ops 0xb6-0xc2) = argloc/type-location interface (tinfo validation and storage, for_all_arglocs iteration with calc_tinfo_gaps, lvar/argument vector lookup by name or overlap); family 16 (0xd0-0xdc) = bitvector primitives (bit/range clear, &= ~src, truncate, shift, test, find, print, is_empty, popcount, run length); family 17 (0xdd-0xe9) = more bitvector ops (fill, has_common, intersect, subset, compare, print) plus rangeset insertion (add range, add range set, add intersection, subtract range); family 19 (0xf7-0x103) = type-location record print/compare over {bitvector, rangeset} and register bookkeeping (id-to-size mapping, kr%02X_%d naming, two id vectors at decompiler+0x428/+0x440, bitmap builder). 52 methods and 61 distinct callees decompiled; nine of the 48 hexdsp families are now characterized (five in F443, four here). Evidence: ida-re/evidence/hexapi-w3-findings.md.

### F480. st9 processor main table resolved - vtable 0x13000f098 (from F455): [0] FUN_130006f80 0x130006f80 (the st9 notifier), [1] FUN_130006ab0 0x130006ab0, [2] decimal, [3]/[4]/[5] hexadecimal and binary (the three radix names, which tie this table to the digit-mask logic of num_flag - F250/F280), [6]/[7] General register... (register-bank description text). Twentieth procs main table resolved. Evidence: ghidra-st9-vtable.log.

### F481. ida32 vs ida64 round 36 (swarm ida32-w28) - eight more exports: add_dword, add_qword, del_value, get_dtype_by_size, get_radix, get_path, getn_func, print_insn_mnem. Seven are width-only and get_path is IDENTICAL after address normalization (98 naive diff lines, 0 logic differences); getn_func's 38-line diff was adjudicated by raw disassembly as a decompiler tail-call artifact, not a logic change. UNIQUE TOTAL: 253 ida32.dll exports directly compared; the six-name logic-differing set (init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name) is unchanged. Evidence: ida-re/evidence/ida32-w28-findings.md.
### F482. Six more deeper processor callees (swarm procs-body-w16) - st7 FUN_130002440 (segment-directive printer); st20 FUN_130001740 (operand formatter with an interr(0x2889) trap); st9 FUN_1300060d0 (register-bank comment - the text side of F480's table); unsp FUN_130001b90 (operand descriptor applier); xa FUN_130005fe0 (compare/branch recognizer); z8 FUN_1300026a0 (operand formatter). All six avoid the callees already named in F455 and each was decompiled in a private project with evidence retained. Evidence: ida-re/evidence/procs-body-w16-findings.md.

### F483. Four more hexdsp families characterized (swarm hexapi-w4) - extends F443/F479: family 20 (0x104-0x110) = mba-level helpers (graph/partition machine, record comparators, lvar/stack-var access, float-constant print); family 22 (0x11e-0x12a) = mop_t constructors, predicates, recursive compare/walk; family 23 (0x12b-0x137) = mop_t resize/shift, ea extraction, minsn optimizer bridge, print, register constructor; family 25 (0x145-0x151) = minsn_t copy/swap/init plus the microcode tree-map container. Key structural identification: the tagged node is mop_t (its printer defaults to ILLEGAL_MOP) and the 0x50-byte record is minsn_t with the left/right/destination operands at +0x20/+0x30/+0x40. 59 files decompiled; THIRTEEN of the 48 hexdsp families are now characterized. Evidence: ida-re/evidence/hexapi-w4-findings.md.

### F484. unsp processor main table resolved - vtable 0x130004fa0 (from F455): [0] FUN_130002840 0x130002840, [1] FUN_1300027e0 0x1300027e0, [2] zero, [3]/[4] data pointers at module-relative VAs 0x130007150 and 0x1300071f0, [5] zero, [6]/[7] BADADDR. No string block. Note: m65's table (F472) had data pointers at the SAME module-relative VAs - but each DLL is loaded at its own 0x130000000, so this is layout similarity from the same source template linked identically, NOT shared memory; the contents at those VAs differ per module. Twenty-first procs main table resolved; the minimal two-method form (m65, unsp) now has two instances. Evidence: ghidra-unsp-vtable.log.

### F485. ida32 vs ida64 round 37 (swarm ida32-w29) - eight new exports (verified absent from the 280-name compared set, exact-name twin evidence): add_tryblk, apply_callee_tinfo, find_func_bounds, get_refinfo, get_udm_by_fullname, getn_sreg_range, insn_add_cref, rangeset_t_add. ALL EIGHT WIDTH-ONLY (1,184 naive normalized diff lines, 0 logic differences). Five are forwarding thunks on both builds, so their diffs were re-adjudicated implementation-vs-implementation after a linear sweep resolved the targets; the one ida.dll-only block (insn_add_cref's address-space limit check at 0x100000000) is the known bitness branch; and find_func_bounds' sentinel constants were proven to be (2^64-1)/sizeof(node) for 0x20- vs 0x28-byte nodes rather than a logic change. UNIQUE TOTAL: 261 ida32.dll exports directly compared; six-name logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w29-findings.md.
### F486. Four more hexdsp families characterized (swarm hexapi-w5) - extends F443/F479/F483: family 4 = STL red-black-tree container instantiation; family 26 = minsn_t instruction API; family 31 = mba_t block-graph maintenance plus minsn iterators; family 45 = interactive decompiler UI actions. 54 callees decompiled. SEVENTEEN of the 48 hexdsp families are now characterized, covering the container, microcode instruction, block-graph and UI layers in addition to the earlier rangeset, variant, type-detail, mba, ctree, argloc, bitvector, type-location, mop and minsn families. Evidence: ida-re/evidence/hexapi-w5-findings.md.

### F487. xa processor main table resolved - vtable 0x13000d9c8 (from F455): [0] FUN_130007bb0 0x130007bb0, [1] FUN_1300079f0 0x1300079f0, then the memory-space names CODE at [2], ROMxx at [3], ROM00 at [4], INTMEM at [5] and SFR at [6]. These are the XA address-space classes (code, two ROM windows, internal memory, special-function registers) - the same class-name idea as i51's FSR/INTM/EM (F445) and m65816's mapper types (F451). Twenty-second procs main table resolved. Evidence: ghidra-xa-vtable.log.

### F488. ida32 vs ida64 round 38 (swarm ida32-w30) - eight new exports (verified absent from the compared list; every ida.dll decompile matched its stored evidence): get_dbg_byte, get_auto_state, set_visible_segm, enumerate_segments_with_selector, get_stroff_path, get_fchunk_qty, find_regvar, del_hidden_range. ALL WIDTH-ONLY (156 normalized diff lines total: 12, 2, 15, 51, 4, 2, 31, 39): 32- vs 64-bit EAs, pointer/struct layouts and the known kernel-struct shift; no logic differences. UNIQUE TOTAL: 269 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w30-findings.md.
### F489. Four more hexdsp families characterized (swarm hexapi-w6) - extends F443/F479/F483/F486: family 28 (0x16c-0x178) = mblock_t API (instruction-list insert/remove, block-wide minsn/mop visitors, the optimize/DCE driver trio, sub-mop extraction/description); family 33 (0x1ad-0x1b9) = the hexx64 front-end service bank (config apply, version string 9.3.0.260213 - matching the HEXX64 build tag of F392 - pseudocode-view open/activate, text export, the crash-report uploader using the $ vd interr netnode, minsn builders); family 43 (0x22f-0x23b) = a 0xe0-byte ctree/view state object (ctor/dtor, tree rebuild, type-name and struct-member builders, cfunc dirty marking, decompile-driver wrappers); family 44 (0x23c-0x248) = the ctree item/location cursor API (text<->citem mapping, position/ea resolution, refresh/notification, callback registry). All 13 opcodes documented per family; 58 method callees plus 28 second-level helpers decompiled. TWENTY-ONE of the 48 families are now characterized. Evidence: ida-re/evidence/hexapi-w6-findings.md.

### F490. st7 processor main table resolved - vtable 0x130007920 (from F455): [0] FUN_130002d80 0x130002d80 (the st7 notifier), [1] FUN_130002920 0x130002920, [2] the netnode name "$ st7", [3] zero, [4]/[5] BADADDR, [6] data pointer 0x130007990, [7] BADADDR. Twenty-third procs main table resolved - a minimal form like m65/unsp (F472/F484) but with its netnode name inline like z80 (F421). Evidence: ghidra-st7-vtable.log.

### F491. ida32 vs ida64 round 39 (swarm ida32-w31) - eight more core exports, ALL WIDTH-ONLY (294 normalized diff lines): parse_command_line, parse_config_value, perform_undo, print_tinfo, netnode_hashdel, patch_byte, put_bytes, plan_to_apply_idasgn. Residuals: 4- vs 8-byte EA/struct fields, kernel-context offsets, 0xffffffff vs 0xffffffffffffffff sentinels, label/address names, and - for netnode_hashdel - a mirror-image inlining split proven by the shared name-length field; patch_byte and plan_to_apply_idasgn were proven semantically equivalent case by case. UNIQUE TOTAL: 277 ida32.dll exports directly compared; the six-export logic-differing set is unchanged. Evidence: ida-re/evidence/ida32-w31-findings.md.
### F492. Four more hexdsp families characterized (swarm hexapi-w7) - extends F443/F479/F483/F486/F489: family 15 (0xc3-0xcf) = type-declaration parse/validate/apply plus bitvector primitives; family 29 (0x179-0x185) = mop range/type queries, ea<->offset conversion, argloc conversion; family 40 (0x208-0x214) = type-detail record builders with a per-address netnode store using tags 'c', 'f', 'i', 'l', 'u'; family 46 (0x256-0x262) = type-editor widget actions (apply type, labels, comments, radix, enum/struct pickers). A cross-family result: families 15, 40 and 46 proved to be ONE type-editing service - they share the editor object, the callui table and the netnode tag set 'c','d','f','i','l','u'. 52 methods documented, 71 callees decompiled. TWENTY-FIVE of the 48 hexdsp families are now characterized. Evidence: ida-re/evidence/hexapi-w7-findings.md.

### F493. st20 processor main table resolved - vtable 0x130007258 (from F455): [0] FUN_130002070 0x130002070 (the st20 notifier), [1] FUN_130001c50 0x130001c50, [2] the netnode name "$ st20", [3]/[4] BADADDR, [5] data pointer 0x1300072c0, [6] BADADDR, [7] zero. Identical shape to st7's table (F490): notifier + one method + inline netnode name + sentinels. Twenty-fourth procs main table resolved; the ST family consistently uses this minimal two-method form. Evidence: ghidra-st20-vtable.log.

### F494. ida32 vs ida64 round 40 (swarm ida32-w32) - eight unclaimed core exports (verified none was in the 40 prior rounds): declaration_compiler_t__compile, func_item_iterator_decode_prev_insn, func_item_iterator_succ, idaplace_t__makeplace, lochist_t_get_current, simpleline_place_t__serialize, tiplace_t__toea, udt_type_data_t__deduplicate_members. ALL WIDTH-ONLY (171 normalized diff lines, 0 logic differences): struct/vector layout shrinks, 4- vs 8-byte EA fields and BADADDR, engine-global offsets, label names. simpleline_place_t__serialize is identical, and lochist_t_get_current and tiplace_t__toea are ICF aliases (to is_control_tty and simpleline_place_t__toea respectively) in BOTH builds - the same folded-function pattern documented in F303 and F405. UNIQUE TOTAL: 285 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w32-findings.md.
### F495. Four more hexdsp families characterized (swarm hexapi-w8) - extends F443/F479/F483/F486/F489/F492: family 10 (0x82-0x8e) = the value-range set valrng_t (set algebra, bit split/update, membership, printer) layered on rangeset_t from family 18; family 13 (0xa9-0xb5) = the tinfo_t type interface (build from string/size, apply at address, three printers, two comparators, overlap/location predicates); family 32 (0x1a0-0x1ac) = decompiler service bank (address-slot mapping with a +0x500 table, mba block/map access, microcode address pass, ctree rewrite driver); family 36 (0x1d4-0x1e0) = ctree expression utilities (type recalculation, structural equality, containment, bit offsets, constant extraction, print/clone) layered on family 35. 52 method callees plus 12 helpers decompiled (167 functions total). TWENTY-NINE of the 48 hexdsp families are now characterized - 60 percent. Evidence: ida-re/evidence/hexapi-w8-findings.md.

### F496. 78k0 processor main table resolved - vtable 0x130007ee8 (from F458's module section): [0] FUN_1300043f0 0x1300043f0 (the 78k0 notifier), [1] FUN_130003f50 0x130003f50, [2]/[3] the bank-name format Bank_d%s, [4]-[7] the memory description Internal high-speed RAM Bank(%d ... So the 78k0 table embeds both a bank-naming format and the internal high-speed RAM bank description - the same half-code half-config shape as AVR (F427), H8500 (F442) and i51 (F445). Twenty-fifth procs main table resolved. Evidence: ghidra-78k0-vtable.log.

### F497. ida32 vs ida64 round 41 (swarm ida32-w33) - eight not-yet-covered exports (each verified 0 hits in the compared set), 145 normalized diff lines total, 0 logic differences: cfgopt_t__apply3 0x10030afd0 vs 0x1003186e0 (25 diff lines, width-only), declaration_compiler_t__compile2 0x1002ef5a0 vs 0x1002fbc40 (26, address constants proven same code), declaration_compiler_t__parse_decl2 0x1002ef660 vs 0x1002fbd00 (8, labels), declaration_compiler_t__set_smart_pointers 0x1002efbe0 vs 0x1002fc280 (IDENTICAL), enum_type_data_t__set_value_repr 0x100180c20 vs 0x100188340 (IDENTICAL), idaplace_t__generate 0x1000a2410 vs 0x1000a5790 (34, layout offsets), tiplace_t__next 0x1001210c0 vs 0x1001275b0 (20), udt_type_data_t__get_best_fit_member 0x1000df650 vs 0x1000e3290 (32; udm_t stride 0x90 vs 0x80). UNIQUE TOTAL: 293 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w33-findings.md.
### F498. Four more hexdsp families characterized (swarm hexapi-w9) - extends F443/F479/F483/F486/F489/F492/F495: family 9 (0x75-0x81) = an intrusive red-black-tree container (begin/root/succ/pred, payload accessor, lower_bound, insert, erase, clear, size, destroy, allocators); family 11 (0x8f-0x9b) = a service bank (valrng print/single-range queries, decompilation message reporter, opcode predicates and conditional maps, {ea,int} comparator, qstring appendf); family 27 (0x15f-0x16b) = minsn_t services (operand accessors, opcode predicates, list navigation, serialize/deserialize with a per-opcode l/r/d flag table, instruction printer, debug dumpers); family 34 (0x1ba-0x1c6) = operand resolution, opcode permutation/pair tables, constant-number formatting, ea comparators. 46 callees plus 14 helpers cited by address. THIRTY-THREE of the 48 hexdsp families are now characterized - 69 percent. Evidence: ida-re/evidence/hexapi-w9-findings.md.

### F499. pdp11 processor main table resolved - vtable 0x130006370 (from F468): [0] FUN_1300031c0 0x1300031c0 (the pdp11 notifier), [1] FUN_1300030d0 0x1300030d0, [2]-[5] the netnode name "$ pdp-11 overlay translations" inline, [6] data pointer 0x1300064a0, [7] BADADDR. This independently confirms F468, which saw the same string through the notifier's +0x78 pointer: the table and the notifier reference the same netnode name. Twenty-sixth procs main table resolved. Evidence: ghidra-pdp11-vtable.log.

### F500. ida32 vs ida64 round 42 (swarm ida32-w34) - eight new pairs (each verified absent from the 293 already-compared exports; 6/8 ida.dll twins body-identical to dll-decomp evidence, the other two differ only in resolved callee names): get_octet, get_wide_value, get_data_value, is_call_insn, is_ret_insn, get_manual_insn, get_source_linnum, set_source_linnum. ALL WIDTH-ONLY (147 normalized diff lines, 0 logic differences); get_wide_value's only structural gap is inlining plus the known 64-bit-only is_cvt64 max-EA guard (its fourth appearance). UNIQUE TOTAL: 301 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w34-findings.md.
### F501. Four more hexdsp families characterized (swarm hexapi-w10) - extends F443/F479/F483/F486/F489/F492/F495/F498: family 0 (0x00-0x0c), family 5 (0x41-0x4d) and family 8 (0x68-0x74) are three further red-black-tree associative-container instantiations - map<{qword,int}, record>, map<qword, qvector> and map<citem*, record> - with all 13 opcodes documented (families 5 and 8 share their erase/clear instantiations); family 38 (0x1ee-0x1fa) = ctree utilities: a recursive C-source printer covering if/for/while/do/switch/break/continue/return/goto/try/throw, structural cexpr/cinsn comparators, predicate and visitor launchers, and two node rewrites. Cross-family result: the opcode space splits at the comparator level - expressions 0..0x45 use cexpr comparator FUN_1801892b0 while statements 0x46..0x54 use cinsn comparator FUN_180188c60. 42 callees decompiled. THIRTY-SEVEN of the 48 hexdsp families are now characterized - 77 percent. Evidence: ida-re/evidence/hexapi-w10-findings.md.

### F502. i960 processor main table resolved - vtable 0x130008c08 (from F441): [0] FUN_1300031f0 0x1300031f0 (the i960 notifier), [1] FUN_130002960 0x130002960, [2] zero, then the options text HELP\nIntel 960 specific options\n\n Choose ... So the i960 table is notifier + method + a user-facing options help string, the same shape as m32r's help payload (F477). Twenty-seventh procs main table resolved. Evidence: ghidra-i960-vtable.log.

### F503. ida32 vs ida64 round 43 (swarm ida32-w35) - eight new exports (all verified not previously compared): lock_segm, move_privrange, rename_regvar, set_purged, get_alias_target, set_visible_func, qstrncmp, set_debug_name (0x100081c50/0x1001417e0/0x10024d2d0/0x10024c170/0x100279560/0x100219490/0x1004169f0/0x100095690 vs 0x100084760/0x100138720/0x100258470/0x100257200/0x100285170/0x100224560/0x100425950/0x100098590). qstrncmp is IDENTICAL; the other seven are width-only (kernel +0xc0 shift, 4- vs 8-byte EAs, struct strides): 237 normalized diff lines total, 0 logic differences. UNIQUE TOTAL: 309 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w35-findings.md.
### F504. Four more hexdsp families characterized (swarm hexapi-w11) - extends F443/F479/F483/F486/F489/F492/F495/F498/F501: family 37 (0x1e1-0x1ed) = cinsn_t statement-node value semantics (copy/move/destructor and per-op compares over statement opcodes 0x46-0x54); family 39 (0x1fb-0x207) = cexpr_t / ctree_item_t interface (expression deep compares, item type/offset resolution, accessors, printing, type calculation, item construction); family 41 (0x215-0x221) = cfunc/view state methods (ctree build/refresh driver, prototype/body printing, label checking, type reconstruction, map accessors); family 42 (0x222-0x22e) = the same view object (user label/comment/numform maps, printer callback registration, tagged-text-to-item resolution). All 52 method handlers plus 20 second-level callees decompiled, and the cexpr (0..0x45) / cinsn (0x46..0x54) opcode split was independently reconfirmed. FORTY-ONE of the 48 hexdsp families are now characterized - 85 percent. Evidence: ida-re/evidence/hexapi-w11-findings.md.

### F505. sh3 processor main table resolved - vtable 0x13000dbe0 (from F468): [0] FUN_130009040 0x130009040 (the sh3 notifier), [1] FUN_130008910 0x130008910, [2]/[3] the configuration file name sh3.cfg, [4]-[7] the help text HELP\n\nConvert immediate loads ... So the sh3 table pairs its notifier with one method, its cfg name and a user help string - the same half-code half-config shape as H8500 (F442), i51 (F445), m740 (F448), m7700 (F463), m7900 (F466), m32r (F477), 78k0 (F496) and i960 (F502). Twenty-eighth procs main table resolved. Evidence: ghidra-sh3-vtable.log.

### F506. ida32 vs ida64 round 44 (swarm ida32-w36) - eight new core exports (each verified absent from the 309-export compared set): get_original_byte 0x1001dde00 vs 0x1001e7460 (14 diff lines), get_original_word 0x1001dded0 vs 0x1001e7540 (6, max_ea mask compiled out), set_ida_state 0x1000ed4c0 vs 0x1000f2070 (6), get_next_dref_from 0x1000abff0 vs 0x1000af4a0 (32), get_next_fcref_to 0x1000b1d10 vs 0x1000b5020 (10), auto_make_step 0x1000ece50 vs 0x1000f17e0 (55), set_compiler 0x100266050 vs 0x100271be0 (52, 64-bit-only branch compiled out), get_tryblks 0x1002a0510 vs 0x1002accc0 (46). ALL WIDTH-ONLY (221 diff lines, 0 logic differences). UNIQUE TOTAL: 317 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w36-findings.md.
### F507. hexdsp family set COMPLETE: 48/48 characterized (swarm hexapi-w12) - the seven remaining complete families: 1, 2, 3, 6 and 7 are five more red-black-tree map instantiations (argloc->argloc, u64->{vec,tinfo}, {u64,int}->{vec,u8}, int->qstring, u64->vec), family 12 is the type-service bank (tagged-text sinks, tinfo predicates/constructors), and family 47 the view action bank plus mop/minsn constant evaluators. Only trivial stubs remain uninteresting: family 12 method 12 and family 47 methods 9/10 are epilogue-and-return-0. With F402's dispatcher decode and F443/F479/F483/F486/F489/F492/F495/F498/F501/F504/F507 family characterizations, ALL 48 families of the public hexrays API (625 opcodes) are now documented by family and behavior. Evidence: ida-re/evidence/hexapi-w12-findings.md.

### F508. h8 processor main table resolved - vtable 0x1300147c8 (from F441): [0] FUN_13000dd40 0x13000dd40 (the h8 notifier), [1] FUN_13000d850 0x13000d850, [2] the netnode name "$ h8", [3]/[5]/[6] packed format fragments of the shape 01/02 <marker> %s 02/09 - the printf templates used when rendering registers (the text .reg ( at [4] is part of the same template group), [7] BADADDR. Twenty-ninth procs main table resolved. Evidence: ghidra-h8-vtable.log.

### F509. m16c processor main table resolved - vtable 0x130017138 (from F441): [0] FUN_130011050 0x130011050 (the m16c notifier), [1] FUN_130010c90 0x130010c90, [2] the netnode name "$ m16c", [3] SFR, [4]-[7] the message Failed creating SFR segment. This independently matches F441's notifier section, which recorded the SFR segment handling and the interr(0x285f) trap - the message is the non-fatal companion of that trap. Thirtieth procs main table resolved. Evidence: ghidra-m16c-vtable.log.

### F510. ida32 vs ida64 round 45 (swarm ida32-w37) - eight new pairs: merge_handler_dump_merge_results, cfgopt_t__apply2, declaration_compiler_t__ctor, declaration_compiler_t__dtor and declaration_compiler_t__set_pp_callbacks are IDENTICAL (0 normalized diff lines); func_item_iterator_decode_preceding_insn is width-only with 2 lines (kernel slot +0x5a8 vs +0x668), hexplace_t__compare2 4 lines (uint vs ulonglong field), hexplace_t__touval 4 lines (4- vs 8-byte EA). Total 10 normalized diff lines, 0 logic differences; all eight ida.dll decompilations match stored evidence at 0 diff lines. UNIQUE TOTAL: 325 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w37-findings.md.
### F511. nds32 processor main table resolved - vtable 0x13001ae30 (from F450): [0] FUN_13000bad0 0x13000bad0 (the nds32 notifier), [1] FUN_13000aa90 0x13000aa90, [2] the netnode name "$ nds32", [3] @got (the GOT netnode name - the same GOT concept as HPPA's _GLOBAL_OFFSET_TABLE in F440 and ia's shared "$ got" in F441), [4] the fragments ta and cpr (register class names), [6]/[7] the help text HELP\nNDS32 spects... So the nds32 table combines its notifier, method, netnode names, register-class names and help text. Thirty-first procs main table resolved. Evidence: ghidra-nds32-vtable.log.

### F512. Six more deeper processor callees (swarm procs-body-w17) - z8 FUN_130002420 (notify 0xb) operand applier (descriptor table at ph+0x68/0x6c/0x70, display byte +0xe8, sreg 0x22 splits, type-6 problem report); xa FUN_130005cb0 (notify 0x3b) stack-frame analyzer (push/pop 2 bytes per specflag bit, lea/add/sub deltas, add_frame + add_auto_stkpnt, a positive-offset diagnostic); spc700 FUN_1300020d0 (notify 0x10) sreg-change printer (ph+0x38 name table, format %s=%a, buffer-overflow trap interr(0x206)/swi(3)); tms320c6 thunk_FUN_1300063a0 at 0x1300068d0 (notify 0x13) operand printer (out: %a: bad optype %d, type-2 problem on bad address); st9 thunk_FUN_130005d70 at 0x130006000 (notify 0x13) operand printer (interr(0x275d)/interr(0x275e) with swi(3) fallback); h8500 thunk_FUN_130003510 at 0x130003a20 (notify 0x13) operand printer (sreg 0xb/0xd address fixups, interr(0x2773), type-2 problem). The notify-code dispatch (0xb, 0x3b, 0x10, 0x13) shows each notifier's case numbers map to concrete engine services: operand apply, stack analysis, sreg display and operand printing. Evidence: ida-re/evidence/procs-body-w17-findings.md.

### F513. ida32 vs ida64 round 46 (swarm ida32-w38) - eight place_t-family exports: idaplace_t__equals, idaplace_t__serialize, idaplace_t__deserialize, simpleline_place_t__compare, simpleline_place_t__generate, tiplace_t__equals, tiplace_t__serialize and lochist_t_size. Five are IDENTICAL after address normalization; three are width-only - the EA field 4 vs 8 bytes, pack_dd vs pack_dq, and ida.dll's is_cvt64/max_ea compatibility branch in deserialize (the fifth is_cvt64 sighting). 0 logic differences. UNIQUE TOTAL: 333 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w38-findings.md.
### F514. Four remaining plugin-chain targets resolved (swarm plugin-chain-w7) - hexmips: init chain 0x1802243e0 -> 0x1802d7010 -> 0x180226ce0 -> the license gate FUN_180227e30 (0xc7fb trap, 30-day/7-day constants), and the 0x5a8 state object whose main table 0x1802d5fb0 plus five sub-views are all interior views of one bank at 0x1802d5f60 (the one-bank pattern of F325/F437/F438 now confirmed in a SIXTH place); slots 0-3 decompiled (configure, 0x5a8 destructor, stub, swi(3) failure handler). objc: the +0x68 slot resolved as the "$ objc" NETNODE HANDLE, not a vtable - the ctor writes -1, init calls netnode_check/supset, and the run dispatcher uses it - so F325's interior-view prediction does NOT apply here and the surrounding tables are independent. swift: the full run(code) dispatcher FUN_1800129d0 (cases 0-6, default Error: unknown run code %d) plus the is-active predicate, options driver, work helper and message printer. xref_graph: Qt slots [3]..[13] resolved (metaObject/qt_metacast/qt_metacall/eventFilter/timerEvent/childEvent/customEvent/connectNotify/disconnectNotify), slot [6]'s destructor proving +0x68 = main+0x18 (another interior pointer), slot [7]'s event override dispatching custom event 0x3e9 to FUN_180004650. Evidence: ida-re/evidence/plugin-chain-w7-findings.md.

### F515. nec850 processor main table resolved - vtable 0x13001c540 (from F435): [0] FUN_130009dc0 0x130009dc0 (the nec850 notifier), [1] FUN_130009550 0x130009550, then the help text HELP\nV850 specific options\n\n Allow hidden R1 mod... The module's options text names the V850 architecture explicitly. Thirty-second procs main table resolved. Evidence: ghidra-nec850-vtable.log.

### F516. ida32 vs ida64 round 47 (swarm ida32-w39) - eight new exports: five IDENTICAL and three width-only (tiplace_t__makeplace 14 diff lines, idaplace_t__compare2 4, idaplace_t__print 8) - 0 logic differences. UNIQUE TOTAL: 341 ida32.dll exports directly compared; six-export logic-differing set unchanged. The place_t family (F513, this entry) is now largely covered, with the majority of its functions byte-identical after address normalization. Evidence: ida-re/evidence/ida32-w39-findings.md.
### F517. Six deeper processor notifier callees (swarm procs-body-w18) - nec850 FUN_13000b030: V850 options dialog/cfgopt applier (proc+0x98/0xa0/0xa8/0xb0/0xb8, sregs 0x84-0x87; error codes 0/1/2, no interr); mc6812 FUN_130001960: the main 68HC12 decoder (opcode tables, the 0xc4 prefix, operand-class switch) with trap interr(0x27b3)+swi(3) fallback; mc6816 FUN_130003750: ioport loader/registrar for the +0x80 sub-object (0x58-byte records, vtable +0x10/+0x20, no interr); m740 FUN_1300019d0: address-name operand printer (graceful end-of-file path, no interr); m7700 FUN_130002a30: segment-name + paragraph-offset annotator (no interr); m7900 FUN_13000bd30: the same operand printer as m740 but padding the name to 8 columns (no interr). This wave reaches the actual instruction-decode path (mc6812) and shows the Mitsubishi printers are shared implementations with per-module padding. Evidence: ida-re/evidence/procs-body-w18-findings.md.

### F518. z80 +0x80 sub-interface resolved - the sub-table at UNK_13000dbc0 (recorded in F421) is a 3-entry alternating {handler, data pointer} table: {FUN_1300059a0, 0x130005cb0}, {FUN_130005cc0, 0x130005fc0}, {FUN_130005bf0, 0x130005f20}. So a procs sub-view is not a vtable of methods but a list of handler/context pairs - each handler receives its paired data pointer. This refines the ARM reading (F437), where sub-tables appeared as two-slot code tables: the two-slot form is the {handler, data} pair seen here, not two independent methods. Evidence: ghidra-z80-subtable.log.

### F519. Six deeper processor notifier callees (swarm procs-body-w19) - m32r FUN_1300011a0 (notify 10): instruction decoder with descriptor tables 0x1300080a0/0x1300082a2 and an interr(0x27dc) trap; m16c FUN_13000e460 (0xb): operand applier with flag +0x214 and problem span 0x15; nds32 FUN_130005990 (0xb): the largest, descriptor table via globals 0x1300201b8/1bc/1c0 (a deviation from the usual ph-relative tables), branch/call fixups and netnode tags 0x22/0x23/0x364; h8 FUN_130009fd0 (0xb): operand applier with flag +0xe5 and an opcode-0x32 special case; sh3 FUN_130004c90 (0xb): operand applier plus reference fixups at netnode +0xf8 tag 0x143; pdp11 FUN_1300019c0 (0xb): operand applier with flag +0x8c and SOB (opcode 0x49) handling. Pattern result: notify code 0xb is the operand-apply service in FIVE of these six modules, so the notifier case numbers are a cross-module convention, not per-module choices. Evidence: ida-re/evidence/procs-body-w19-findings.md.

### F520. ida32 vs ida64 round 48 (swarm ida32-w40) - eight new pairs (each verified absent from the 341-export compared set), ALL WIDTH-ONLY: get_nice_colored_name (176 diff lines), calc_func_metadata (369), append_func_tail (172), set_idcv_slice (766), extract_argloc (246), same_value_jpt (350), deserialize_dynamic_register_set (3), reanalyze_callers (168). Two non-width artifacts were adjudicated: the is_cvt64 guard in extract_argloc (callee confirmed at 0x1003b6bc0 - sixth sighting of that guard) and an inlining difference in reanalyze_callers (the ida.dll helper FUN_1000edaf0 reproduces the ida32 inline block, called with 0x1e). UNIQUE TOTAL: 349 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w40-findings.md.
### F521. ieee_realcvt - the floating-point converter behind invoke_callbacks' special case - ieee_realcvt 0x1000be7a0 (called by the notification hub F423 for class 0, code 0x4b) takes (ushort *value, longlong out, ushort format). Verified from its prologue: the high bit of the format (0x80) is masked off with 0xff7f, the low 3 bits select the format ((byte)format & 7), format 5 is REJECTED with return 0xffffffff, and the value pointer is advanced by (format & 7) * 2 - i.e. formats are addressed in 2-byte units of a format-descriptor table, so the function converts an IEEE-encoded real between the numeric formats known to the kernel (the same pair exported as ieee2cpu/ieee_realcvt). It is the engine behind every floating-point operand display (print_fpval F257) and the FP notification path of F423. Evidence: dll-decomp/dll_ieee_realcvt_1000be7a0.c.

### F522. ida32 vs ida64 round 49 (swarm ida32-w41) - eight new pairs (verified absent from the prior 349-export set): create_func_table 0x10013ac60 vs 0x1001481d0 (14 diff lines, width only), calc_func_size 0x1002182f0 vs 0x100223220 (22), calc_switch_cases 0x10013ab50 vs 0x1001480c0 (8), get_entry_forwarder 0x100242570 vs 0x10024d7e0 (4), apply_cdecl 0x100264c90 vs 0x1002707b0 (4), guess_tinfo 0x100265630 vs 0x1002711a0 (17), get_64bit 0x100079b30 vs 0x10007c3a0 (44; inlining plus the 64-bit EA mask, callees matched), get_flags_by_size 0x100265480 vs 0x100270ff0 (IDENTICAL). Seven width-only, one identical, 0 logic differences. UNIQUE TOTAL: 357 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/ida32-w41-findings.md.
### F523. Six deeper processor callees (swarm procs-body-w20) - ppc FUN_130018ff0: instruction target resolver (mask tables, EA mask, netnode tag 0x101); sparc FUN_130008c30: segment-directive renderer (.text/.data special case, .section template); s390 FUN_130001040: instruction decoder over descriptor array 0x130012020 with an interr(0x2862) trap; tricore FUN_1300136f0: decode probe over the 0x1300271f0 hash table producing five operand records; xtensa FUN_130005d30: analyzer/operand filler with fixup emission and target negation; riscv FUN_1300070c0: instruction alignment/padding with an interr(0x2877) trap. This wave reaches actual decode logic in s390 and riscv and the target-resolution logic in ppc - the deepest point yet reached in processor modules beyond their descriptors. Evidence: ida-re/evidence/procs-body-w20-findings.md.

### F524. x86 main table slot [1] identified: the deleting destructor - FUN_13005b870 0x13005b870 (F415 table [1]) resets the vtable from UNK_130150368 to the base UNK_1301501f8, calls FUN_1300487f0, frees three ptr/len/cap triples at +0xc0, +0x16 and +0x13 through the qfree thunk, calls FUN_130016f90 on +0xbe, and finally frees the object itself when (flags & 1) and not (flags & 4) - the standard MSVC deleting-destructor signature (bit 0 = delete, bit 2 = guard-checked free). So the x86 main table (F415) is {one operation, deleting destructor}, exactly like the plugin tables where slot [1] is the dtor (F418/F420/F430). The procs and plugin object models converge on the same two-slot interface shape. Evidence: dll-decomp/dll_0x13005b870_13005b870.c.

### F525. ida32 vs ida64 round 50 (swarm ida32-w42) - eight new pairs: save_tinfo, deserialize_tinfo, get_tinfo_pdata, get_named_type_tid, get_type_by_tid, get_stock_tinfo are width-only (kernel +0x5a8/+0x668, db +0x640/+0x700, udm stride 0x80/0x90, 32-bit tids, range_t 8 vs 16 bytes; 2-24 diff lines each); set_sreg_at_next_code is an ida32 forwarder whose implementation-vs-implementation adjudication (resolver inlined in ida32 = FUN_100107900 in ida.dll, setter twins FUN_1000ff420/FUN_100105090) shows INLINING ONLY; get_frame_retsize is IDENTICAL (0 diff lines). Provenance: 7/8 fresh ida.dll decompiles body-identical to evidence; the eighth differs only in one unresolved-symbol name. UNIQUE TOTAL: 365 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w42-findings.md.
### F526. Six deeper processor callees (swarm procs-body-w21) - arm FUN_1300227e0: the 0x2b0 object destructor (7 vectors, 2 list heads, the fixup bank and 3 event listeners); mips FUN_1300010e0: "$ mips" netnode record handler (tags 0x341/0x53/0x16c/0x16f); pc/x86 FUN_1300487f0: sub-object teardown at +0x5b8/+0x5c0 (the function called by F524's destructor); z80 FUN_1300019e0: the MAIN OPCODE DECODER (proc +0xe0 flags, +0xe4 opcode, instruction fields); avr FUN_1300047d0: subtarget feature applier (+0x150/0x154/0x158), avr.cfg, supval 0x53; riscv FUN_130013130: HI20/GOT20 upper-immediate fixup (context +0x18/+0x20, 0x800 round-up - the fixup family of F428/F478). Trap paths recorded per module: none use interr/swi here; mips reports via message calls, avr/z80 fail silently. The z80 decoder is the first main instruction decoder reached at this depth in the procs set. Evidence: ida-re/evidence/procs-body-w21-findings.md.

### F527. MIPS sub-interface is an interior view - the +0x80 pointer UNK_130045190 equals the main table 0x1300451a0 minus 0x10, holding {FUN_13001f860, FUN_13001cc80} immediately followed by the main table {FUN_13001e4c0, FUN_13001cb60} and its string block (F422). This is the SIXTH confirmed interior-view instance (dwarf F325, ARM F437, x86 F438, hexmips F514) of the one-code-bank pattern - the +0x80 slot is simply a pointer 2 qwords earlier into the same bank, not a separate table. Note F518's z80 sub-table finding stands independently (that one was a {handler, data} pair list), so procs sub-views come in both forms: interior table offsets and handler/data pair lists. Evidence: ghidra-mips-subtable.log.

### F528. Six more processor init chains (swarm procs-body-w22) - cli LPH[6] 0x130009fd0: 0x28a0 object, vtable 0x13000ed58 (sub-table at +0x78), notifier "$ cli", no set_module_data, deeper case-0xd name output FUN_130005120; dalvik 0x1300040f0: 0xd8 object, vtable 0x130011118, notifier with a "$ dex_meta" version handshake, deeper UI action-table builder FUN_13000b4f0; java 0x130007450: 0x102a8 object - the LARGEST procs state yet - vtable 0x13001dd40, full notify switch with the JAVA options dialog, deeper loader setup FUN_13000d540; wasm 0x13000a8b0: 0x188 object, vtable 0x13001ba38, minimal notifier exposing "$ wasm", deeper options dialog FUN_130009650; script 0x1300014e0: 0x390 object, vtable 0x130005ec8 (interior sub-table at +0x360), no set_module_data, deeper config parser FUN_130001db0 which installs LPH[6] itself as the +0xa8 callback; ia 0x1300040b0: 0x15e8 object, vtable 0x13001ead0, no set_module_data, deeper deleting destructor FUN_130004250 (remove_event_listener) plus the +0x1478 initializer FUN_130002560. All six gate on param_2 == 0x59. Sizes now span 0x80 (S390/sam8) to 0x102a8 (java). Evidence: ida-re/evidence/procs-body-w22-findings.md.

### F529. ida32 vs ida64 round 51 (swarm ida32-w43) - eight new exports (373 unique total, none previously covered): perform_redo, register_undo_handler, get_numbered_type_name, del_named_type, set_type_alias, get_fchunk_num, func_tail_iterator_set, netnode_supstr. ALL WIDTH-ONLY (100 diff lines): kernel +0xc0 shift, 4- vs 8-byte EAs/pointers, struct shrinks, BADADDR widths; aux callees for func_tail_iterator_set proven twins. UNIQUE TOTAL: 373 ida32.dll exports directly compared; logic-differing set still six. Evidence: ida-re/evidence/ida32-w43-findings.md.
### F530. x86 main table slot [0] identified: the notify dispatcher - FUN_13005d060 0x13005d060 is a large function (0x3d8-byte frame) with the (processor object, notification code, va_list pointer) signature used by every procs notifier. With F524 (slot [1] = deleting destructor) the x86 main table of F415 is now fully identified as {notify, deleting destructor}, matching the notifier-first pattern of z80 (F421), MIPS (F422), PPC (F431) and the rest. The x86 notifier is the biggest one seen, consistent with x86 having the most instruction forms. Evidence: dll-decomp/dll_0x13005d060_13005d060.c.

### F531. ida32 vs ida64 round 52 (swarm ida32-w44) - eight new exports (add_mapping, add_regvar, addr_from_tag, apply_named_type, auto_apply_type, begin_type_updating, build_stkvar_xrefs, calc_arglocs), ALL WIDTH-ONLY: 91 normalized diff lines total (max 43 for auto_apply_type, where the 64-bit build adds an EA clamp that is an address-size consequence with an unreachable boundary; aux callees proven structural twins). begin_type_updating and calc_arglocs are fully identical, and begin_type_updating is an ICF alias of _guard_check_icall in BOTH builds (the folded-function pattern of F303/F405/F494). UNIQUE TOTAL: 381 ida32.dll exports directly compared; six-name logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w44-findings.md.
### F532. Six deeper processor callees (swarm procs-body-w23) - tms320c6 FUN_130004bd0 (operand applier), st7 FUN_130001150, st20 FUN_130001010, z8 FUN_1300011e0, 78k0 FUN_130001030 (all ana/decoders with op_t/insn offsets documented), mc8 FUN_130006290 (modmerge registration). Each callee was verified absent from the report and all earlier procs findings; none contains interr/swi (they fail through return codes). The four decoder entries show that at this depth each processor's notify dispatch reaches a per-ISA instruction analysis routine. Evidence: ida-re/evidence/procs-body-w23-findings.md.

### F533. ida32 vs ida64 round 53 (swarm ida32-w45) - eight uncovered exports: width-only idaplace_t__enter (28 diff lines), idaplace_t__leave (12), idaplace_t__rebase (22, stride 16->24-byte entries), tiplace_t__prev (2), tiplace_t__print (7); IDENTICAL tiplace_t__beginning, simpleline_place_t__deserialize and lochist_t_fwd (an ICF alias of lochist_entry_t_deserialize in BOTH builds). 71 diff lines total, no logic difference. UNIQUE TOTAL: 389 ida32.dll exports directly compared; logic-differing set still six. Evidence: ida-re/evidence/ida32-w45-findings.md.
### F534. Six deeper processor callees (swarm procs-body-w24) - h8500 FUN_130002e90 (notify 0x10): sreg-change annotation printer; i51 FUN_1300037a0 (0xe): operand text printer; i960 FUN_130001060 (0xa): instruction decoder with opcode/descriptor tables; m16c FUN_13000fa60 (0xd): segment-name printer with interr(0x206)/swi(3); m65816 FUN_130002310 (0xd): segment-name+offset printer with interr(0x208)/0x206; m65 FUN_130001460 (0xb): descriptor-table decoder. Each address was checked against the report and every earlier evidence file so none repeats. The 0x206/0x208 trap pair reappears here after F512's spc700 interr(0x206). Evidence: ida-re/evidence/procs-body-w24-findings.md.

### F535. MIPS main table slot [1] identified: the deleting destructor - FUN_13001cb60 0x13001cb60 (F422 table [1]) frees a long series of ptr/len/cap triples (object indices 0x28/0x29/0x2a, 0x24/0x25/0x26, 0x21/0x22/0x23, 0x14/0x16 ...) through the qfree thunk, calls the sub-destructor FUN_13001ff30 on one member, and finally frees the object itself when (param_2 & 1) is set - the same deleting-destructor signature as x86's F524. So the two-slot main table is {notify, deleting destructor} for MIPS as well, reinforcing F524's convergence result: procs objects expose exactly one operation plus their destructor. Evidence: dll-decomp/dll_0x13001cb60_13001cb60.c.

### F536. ida32 vs ida64 round 54 (swarm ida32-w46) - eight exports (verified absent from the 389-export set), ALL IDENTICAL after address normalization (0 diff lines): tiplace_t__leave, tiplace_t__ending, tiplace_t__compare, tiplace_t__copyfrom, tiplace_t__clone, simpleline_place_t__print, simpleline_place_t__next, simpleline_place_t__prev - including the ICF-folded stub tiplace_t__leave. This is the largest all-identical batch so far and confirms that the place_t abstraction is essentially unchanged between the 32- and 64-bit builds (its members are not address-sized). UNIQUE TOTAL: 397 ida32.dll exports directly compared; logic-differing set unchanged at six. Evidence: ida-re/evidence/ida32-w46-findings.md.
### F537. Six deeper processor callees (swarm procs-body-w25) - m740 FUN_130001c90: case-0x13 record dispatcher with interr(0x2728)+swi(3); m7700 FUN_130001d40: prologue/frame auto-detector (Auto Size / Context Size, add_frame); m7900 FUN_13000a440: emu handler updating the DPR/DT/PG/PC/PS sreg ranges; mc6812 FUN_130003bb0: emu handler with add_auto_stkpnt deltas (+/-1, +/-2, operand-derived); mc6816 FUN_130002930: sreg annotator printing assume %s = %s with masked values; pic FUN_130002870: the full PIC emu handler (family selector, prev-insn arithmetic, tris/port naming) whose operand applier traps interr(0x2846). Each callee was re-grepped against all prior evidence before documenting. The emu handlers (m7900, mc6812, pic) are the first ones documented in the procs set - they emulate instructions to derive register/stack state. Evidence: ida-re/evidence/procs-body-w25-findings.md.

### F538. z80 main table slot [1] identified: the deleting destructor - FUN_130005a10 0x130005a10 (F421 table [1]) runs the sub-destructor FUN_130005880 on member +0x80, resets the vtable to the base UNK_13000db80, and when (param_2 & 1) and not (param_2 & 4) frees the object through the qfree thunk (with _guard_check_icall when bit 4 is set - the CFG-checked free). The {notify, deleting destructor} composition is now confirmed in THREE processor modules: x86 (F524), MIPS (F535) and z80. Every resolved procs main table follows the same two-slot interface shape as the plugins (F418/F420/F430). Evidence: dll-decomp/dll_0x130005a10_130005a10.c.

### F539. Six deeper processor callees (swarm procs-body-w26) - tms320c1 FUN_130001030 (case 0xa): full C1x decoder (opcode-class chain, operand slots +0x28/+0x50, rejects via return 0); tms320c5 FUN_130001010 (0xa): C5x decoder (device index +0x78, word cache +0x80, 256-byte opcode tables); spc700 FUN_1300022c0 (0xd): annotation printer (~1 KB buffer, EA name, interr(0x208)/interr(0x206)+swi(3) - the same trap pair as F534); s390 FUN_130003df0 (0x11): operand-sequence printer (vtable +0x120/+0x128/+0x138/+0x78, 0x28-stride separator array at +0x134); hppa FUN_130001010 (0xa): the full PA-RISC decoder (table 0x13000b510, five operand records, PSW-W/simplify options at ph+0x98); pdp11 FUN_130002830 (0x14): data-directive printer (RAD50/word rendering, flags at insn+0x2d0, default fallback - RAD50 connects to F276's r50_to_asc). Three full instruction decoders in one wave (C1x, C5x, PA-RISC) - the deepest decode coverage so far. Evidence: ida-re/evidence/procs-body-w26-findings.md.

### F540. ida32 vs ida64 round 55 (swarm ida32-w47) - eight fresh exports (all verified uncompared; 8/8 ida.dll decompiles match stored evidence): simpleline_place_t__clone, __equals, __adjust, __copyfrom, __ending and tiplace_t__name are IDENTICAL (0 diff lines); idaplace_t__ending (6 diff lines) and idaplace_t__prev (8) are width-only (address-sized fields; ending shows the +0xc0 kernel-struct shift, 0x5a8 vs 0x668). No logic difference. UNIQUE TOTAL: 405 ida32.dll exports directly compared; six logic-differing exports unchanged. Evidence: ida-re/evidence/ida32-w47-findings.md.
### F541. aif loader callbacks at function level - LDSC 0x140006000 ([1] FUN_140001000 accept, [2] FUN_1400010b0 load). ACCEPT FUN_140001000 0x140001000 seeks to 0, reads exactly 0x80 bytes and passes them to the header validator FUN_140001800; only when the full 0x80 read succeeds and the validator accepts does it fill the format name (0xe = 14 bytes at UNK_140004340) and the file extension (3 bytes at UNK_140004350 - the SHORTEST extension field in any loader so far, versus the 5-6 bytes elsewhere). Stack-cookie protected (_DAT_140006080). LOAD FUN_1400010b0 0x1400010b0 maps the image. Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x1400010b0_1400010b0.c.

### F542. ida32 vs ida64 round 56 (swarm ida32-w48) - eight unchecked exports: lochist_t_seek, idaplace_t__touval, idaplace_t__id, idaplace_t__name, simpleline_place_t__beginning, simpleline_place_t__touval, simpleline_place_t__name, simpleline_place_t__id. All width-only or IDENTICAL (17 normalized diff lines total); no logic difference. Notable: simpleline_place_t__touval is ICF-folded into idaplace_t__toea in ida32 but separate in ida.dll, and the two __id functions read the same .data slots (offsets 0x5698/0x56c8) with only a 0x1b000 image-layout shift. All eight fresh ida.dll decompiles match stored evidence after normalization. UNIQUE TOTAL: 413 ida32.dll exports directly compared; six logic-differing exports unchanged. Evidence: ida-re/evidence/ida32-w48-findings.md.
### F543. Six deeper processor callees (swarm procs-body-w27) - 78k0 FUN_130002fb0: operand applier; c166 FUN_130005690: processor-name apply with interr(0x2860); f2mc FUN_130002370: ana wrapper with verror+swi(3); fr FUN_1300025d0: multi-operand printer; m16c FUN_130005f60: decoder with a NEW trap code interr(0x2861); h8 FUN_13000c860: sreg assume printer. Every address was checked absent from the report and earlier procs-body findings. The trap-code survey now includes 0x206, 0x208, 0x2728, 0x275d, 0x275e, 0x2773, 0x27b3, 0x27dc, 0x2846, 0x285f, 0x2860, 0x2861, 0x2862, 0x2877, 0x2889 across the procs set - a dense numeric map of the processor-module assertion sites. Evidence: ida-re/evidence/procs-body-w27-findings.md.

### F544. aif header validator - FUN_140001800 0x140001800 (the accept validator of F541) scans the static table at 0x140004320 (entries walked by puVar10) comparing a 0x3c-byte string at header +0x44 (param_1[4] + 4) against each entry with func_0x140003086(..., entry, 0x3c), then loops over a 0x20-entry block comparing 32-bit words of the header. So AIF acceptance is a magic/name-table match over a 156-byte header, not a single signature. The global at 0x140006038 (iVar4) tunes how many words are compared. Evidence: dll-decomp/dll_0x140001800_140001800.c.

### F545. ida32 vs ida64 round 57 (swarm ida32-w49) - eight never-compared core exports: 4 IDENTICAL (set_module_data, qctime, lochist_entry_t_serialize, lochist_t_get) and 4 width-only/layout (netnode_altadjust2 4 diff lines, get_str_type 18, navstack_t_get_current 6, set_auto_state 2) - 30 diff lines total, 0 logic differences; 8/8 fresh ida.dll decompiles body-identical to stored evidence. UNIQUE TOTAL: 421 ida32.dll exports directly compared; six logic-differing exports unchanged. Evidence: ida-re/evidence/ida32-w49-findings.md.
### F546. Six deeper processor callees (swarm procs-body-w28) - tms32028 FUN_1300062e0: descriptor-driven analyzer; tms32054 FUN_130005bc0: device option handler with an interr(0x2860) trap; tms320c3 FUN_130001ca0: 0x78-byte descriptor-table decoder; m740 FUN_130003660 and pic16 FUN_130006840: the SAME Processor specific modmerge registration (shared implementation across two unrelated processor families - a cross-family reuse result); sam8 FUN_1300029d0: condition-code finalizer via thunk 0x1300029c0. Each address was grepped against all prior evidence and import thunk names were resolved from the DLLs' own import tables. Evidence: ida-re/evidence/procs-body-w28-findings.md.

### F547. hpsom loader callbacks at function level - LDSC 0x140006000 ([1] FUN_140001000 accept, [2] FUN_1400011b0 load). ACCEPT FUN_140001000 0x140001000 seeks to 0, reads exactly 0x80 bytes, and first VERIFIES A HEADER CHECKSUM: it accumulates eight running XOR words over the 0x80 bytes in four rounds and accepts only when (uVar5^uVar9^uVar7^uVar11) == (uVar6^uVar10^uVar8^uVar12) - a pairwise XOR checksum over the whole header. It then reads the 16-bit type field (uStack_a8._2_2_) and dispatches through a switch over SOM file-type codes (0x104, 0x106, 0x107, ... up to 0x619), each case selecting a format-name string (UNK_140004370/140004388/140004420 ...). This is the HP SOM object-file loader, and it is one of the few loaders in the whole report that actually verifies a checksum - in contrast to the .i64 container (no per-page checksum, F465) and the DEX loader (checksum annotated but not verified, F382). Stack-cookie protected (_DAT_140006040). Evidence: dll-decomp/dll_0x140001000_140001000.c and dll_0x1400011b0_1400011b0.c.

### F548. ida32 vs ida64 round 58 (swarm ida32-w50) - eight exports compared: del_segm, get_name_value, get_first_fixup_ea, get_root_filename, enumerate_files, get_selector_qty, del_frame, get_import_entry. Six WIDTH-ONLY, two IDENTICAL logic, 183 diff lines total, no new logic difference. BOOKKEEPING CORRECTION: two of the eight were already compared by the coordinator - del_segm in F381 and get_selector_qty in F385 - so despite the worker's count this round adds SIX unique exports, and the UNIQUE TOTAL is 427 ida32.dll exports directly compared (not 429). The six-name logic-differing set is unchanged. Evidence: ida-re/evidence/ida32-w50-findings.md.
### F549. Six deeper processor callees (swarm procs-body-w29) - arm FUN_130035100 (case 0xbc4): stream record-table parser (0x20-byte records, is_cvt64 32/64 branches, context offsets +0x00..+0x68); mips FUN_13001df80 (case 4): ABI/compiler materializer ("$ mips" netnode tag 0x41/-2, ABI tables 0x130044eb0, creates __builtin_va_list); pc/x86 FUN_13005f720 (case 0x33): register-name formatter (register space 0..0xac, size classes 8/0x10/0x20/0x40, name tables 0x13014e6d0+); sparc FUN_130008350 (case 0x11): operand-sequence printer over the outctx vtable +0x120/+0x128/+0x138 with 0x28-stride operand flags at +0x131/+0x159; s390 FUN_130003c40 (case 0x28): switch/table-jump recognizer with validator table 0x130011fd0 = {FUN_130002f70, FUN_130002da0}; hppa FUN_1300070a0 (case 0xe): segment-directive printer that skips special segments (+0xb8) and compares names against .text/.data/.rdata/.comm with validate_name(...,6,1). All six were grep-verified novel against every earlier procs evidence file and none contains interr/swi. The case numbers (0xbc4, 4, 0x33, 0x11, 0x28, 0xe) extend the cross-module notify-code convention map of F519. Evidence: ida-re/evidence/procs-body-w29-findings.md.

### F550. java processor main table resolved - vtable UNK_13001dd40 (from F528's java object, the largest procs state at 0x102a8): [0] FUN_1300080a0 0x1300080a0, [1] FUN_1300079f0 0x1300079f0, [2]/[3] blank padding, [4]-[6] the printf format %5u=> %08lX %5u%c %s (offset arrow, hex opcode, operand, char and trailing text - the Java bytecode listing format), [7] the text Database... Twenty-fourth procs main table resolved; this is the only one carrying a full disassembly-line format rather than names or messages. Evidence: ghidra-java-vtable.log.

### F551. ida32 vs ida64 round 59 (swarm ida32-w51) - eight not-yet-covered core exports, ALL WIDTH-ONLY: find_free_selector 0x1000817b0 vs 0x1000842a0 (40 diff lines), del_selector 0x1000816b0 vs 0x1000841a0 (4), enumerate_selectors 0x100081740 vs 0x100084230 (24), create_32bit_data 0x100079370 vs 0x10007bb40 (12), calc_max_item_end 0x100078f10 vs 0x10007b6c0 (30), del_stkpnt 0x10024ba10 vs 0x100256a50 (41), find_jtable_size 0x10013af30 vs 0x1001484b0 (91), delete_imports 0x1002f6030 vs 0x1003029d0 (180; the hash key is ea_t, 4 vs 8 hashed bytes). All verified absent from the compared list before selection. UNIQUE TOTAL: 435 ida32.dll exports directly compared; six logic-differing exports unchanged. Evidence: ida-re/evidence/ida32-w51-findings.md.
### F552. Six deeper processor callees (swarm procs-body-w30) - cli FUN_130001010: CIL decoder with interr(0x287f); dalvik FUN_130008fb0: DEX netnode cache ($ dex_cmn / $ dex_var<N>) with traps 0x4e8a/0x4e89 - the SAME 0x4e8x range as the DEX loader's interr codes 0x4e89-0x4e92 in F382, proving the dalvik processor and the DEX loader share one message-code space; java FUN_13000aa60: constant-pool dumper with a non-returning Database is corrupted! path; wasm FUN_13000a2a0: operand printer with interr(0x28f6); script FUN_130003330: extlang acquisition with sibling trap 0xfb; ia FUN_130003c80: IA-64 operand printer with interr(0x2883). The 0x28xx trap block (0x2860, 0x2861, 0x2862, 0x2877, 0x287f, 0x2883, 0x2889, 0x28f6) is now clearly the processor-module assertion range. Evidence: ida-re/evidence/procs-body-w30-findings.md.

### F553. cli processor main table resolved - vtable 0x13000ed58 (from F528): [0] FUN_13000a260 0x13000a260, [1] FUN_13000a140 0x13000a140, [2] the netnode name "$ cli", then a diagnostic string whose qword-decoded fragments read ...private netnode range' is not ... (the exact leading word between "$ cli" and "private" is split across qword boundaries and is not confidently readable from the dump). So the cli module pairs two methods with its netnode name and a range-check diagnostic for private netnodes - the same netnode-range concept as import_module's range check in F289. Twenty-fifth procs main table resolved. Evidence: ghidra-cli-vtable.log.

### F554. ida32 vs ida64 round 60 (swarm ida32-w52) - eight new exports (all verified not previously compared, each with a dll-decomp twin): auto_recreate_insn, str2ea, demangle, define_stkvar, find_code, reanalyze_function, create_switch_xrefs, match_jpt. Result: 7 WIDTH-ONLY + 1 IDENTICAL (demangle, differing only by a global data address); zero logic differences (390 raw / 364 width-normalized diff lines). Notable: define_stkvar is an inlining difference (ida factors the offset math into FUN_1002506a0), and auto_recreate_insn folds an address-width clamp in the 32-bit build (the same class as the is_cvt64 guard sightings). UNIQUE TOTAL: 443 ida32.dll exports directly compared; six known logic differences unchanged. Evidence: ida-re/evidence/ida32-w52-findings.md.
### F555. Six deeper processor callees (swarm procs-body-w31) - h8 FUN_13000cae0: value/offset line printer (.assign vs = form, exact format strings resolved from .rdata); m16c FUN_1300101a0: instruction-line renderer (operand separators, three 0x28-stride slots); nds32 FUN_130007be0: 16/32-bit instruction length probe (0x92 / 0x920092 markers); sh3 FUN_130004880: operand immediate evaluator (9-record copy into FUN_130005520, negation on itype 0x5e); pdp11 FUN_130002db0: .PSECT/.ASECT printer with overlay-address annotation (tying to the "$ pdp-11 overlay translations" netnode of F499); 78k0 FUN_1300033c0: name-and-address operand printer (end-of-file fallback, 8-column pad). All six are trap-free and every address was checked against the report and all earlier evidence files with zero collisions. Evidence: ida-re/evidence/procs-body-w31-findings.md.

### F556. wasm processor main table resolved - vtable 0x13001ba38 (from F528): [0] FUN_13000af50 0x13000af50, [1] FUN_13000ae20 0x13000ae20, [2]/[3] the message OK\n and the netnode name "$ wasm" - the SAME netnode that the WebAssembly loader persists to in F386 - [4]/[5] the text import func, [6]/[7] func ( %s) pa... (function-import annotation formats). So the wasm processor and loader share the "$ wasm" netnode namespace, the same cross-module consistency seen between the dalvik processor and DEX loader (F552). Twenty-sixth procs main table resolved. Evidence: ghidra-wasm-proc-vtable.log.

### F557. ida32 vs ida64 round 61 (swarm ida32-w53) - eight new exports (each verified absent from the 443-export compared list): parse_decls, create_xrefs_from, set_refinfo_ex, get_first_fcref_to, get_next_dref_to, insn_create_stkvar, netnode_supval_idx8, get_op_tinfo. ALL WIDTH-ONLY (kernel base/struct shifts, 4->8-byte ea_t/fields, BADADDR sentinel); no logic differences. UNIQUE TOTAL: 451 ida32.dll exports directly compared; logic-differing set still six. Evidence: ida-re/evidence/ida32-w53-findings.md.
### F558. Six deeper processor callees (swarm procs-body-w32) - avr FUN_130001b30: opcode-table operand pass plus branch cref; arm FUN_130008a50: assembler decode helper with the sreg 0x14 predicate; mips FUN_130009110: backward instruction finder; z80 FUN_130004770: call/ret target resolver; riscv FUN_13000d010: the per-instruction ana core; ppc FUN_13001d0a0: type-record collector. All were verified absent from the report and every earlier procs-body evidence file, and none of the chosen bodies contains interr/swi. Evidence: ida-re/evidence/procs-body-w32-findings.md.

### F559. dalvik processor main table resolved - vtable 0x130011118 (from F528): [0] FUN_1300045d0 0x1300045d0, [1] FUN_130004200 0x130004200, [2]-[6] the message DEX Module, Interface version %u (with a trailing NUL), [7] the start of Optimiz... text. The DEX interface-version handshake appears both here and in the dalvik notifier's "$ dex_meta" version handshake (F528) - the processor validates the DEX interface version it speaks. Twenty-seventh procs main table resolved. Evidence: ghidra-dalvik-proc-vtable.log.

### F560. ida32 vs ida64 round 62 (swarm ida32-w54) - eight new exports (none in any earlier ida32 findings file): netnode_hashlast, netnode_qhashfirst, netnode_valstr, rangeset_t_swap, get_eah, get_idasgn_desc, parse_json, qgetline. Seven WIDTH-ONLY (the two netnode hash readers differ only by ida64's 64-bit node-number branch, proven via outlined-callee decompiles) and one IDENTICAL (qgetline). No new logic difference. UNIQUE TOTAL: 459 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w54-findings.md.
### F561. Six deeper processor callees (swarm procs-body-w33) - SPARC FUN_1300075e0 (notify 0xb): memory-order comments, switch tables, interr(0x208) trap; HPPA FUN_130003cb0 (0xb): operand pass with 0x8c name recovery; S390 FUN_130002ce0 (0x37): 14-byte pattern reference extractor; Xtensa FUN_130005a20 (0x3b): frame detector; TriCore FUN_130015000 (0xb): operand pass with stkvar/switch/mapping; PPC FUN_13001c370 (0xb): full post-pass with a jump-table and the netnode 0x341 path. All addresses were grep-checked absent from the report and prior evidence; only SPARC carries a trap (interr(0x208) -> swi(3)). The notify-code 0xb operand pass reappears in four of the six, reinforcing F519's cross-module convention result. Evidence: ida-re/evidence/procs-body-w33-findings.md.

### F562. script processor main table resolved - vtable 0x130005ec8 (from F528; its +0x360 slot is an interior sub-table): [0] FUN_1300020e0 0x1300020e0, [1] FUN_130001710 0x130001710, then the message Assembler failed to recognize the instruction ... So the scriptable processor pairs two methods with an assembler diagnostic - consistent with F528's reading that the script module installs LPH[6] itself as its own callback (a self-hosted processor). Twenty-eighth procs main table resolved. Evidence: ghidra-script-proc-vtable.log.

### F563. ida32 vs ida64 round 63 (swarm ida32-w55) - eight exports, ALL WIDTH-ONLY (2,310 raw diff lines -> 290 normalized -> 258 width-unified): diff_metadata, build_snapshot_tree, tinfo_get_innermost_udm, declaration_compiler_t__parse_decls, get_idcv_slice, resolve_typedef, store_til, register_custom_refinfo. Residuals: 4-vs-8-byte EA/node/pointer fields, the recurring kernel +0xc0 shift, struct strides (udm_t 0x80/0x90, metadata records doubling), 64-bit-only overflow guards, loop rotation and variable-coalescing artifacts. Notably build_snapshot_tree - the .i64 identity consumer of F379/F405 - is width-only across builds. UNIQUE TOTAL: 467 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w55-findings.md.
### F564. Six deeper processor callees (swarm procs-body-w34) - x86/pc FUN_13005ffc0: register-name resolver (name -> index + spec word, T1/T2/T3 tables); ARM FUN_130013600: itype-driven operand/address helper (EA mask, netnode tag 0x100); MIPS FUN_130009bd0: itype predicate returning 0/1/invert, gated by module+0x104; z80 FUN_130004160: 12-group register resolver (af/bc/de/hl plus shadow, ix/iy/sp/pc); AVR FUN_130004af0: device-config applier (ROM/EEPROM segments, I/O names, 0x58-byte table); RISC-V FUN_13000ca00: signed branch/jump displacement calculator. All address-unique against the report and all prior evidence (zero hits); none contains interr/swi and their failure returns are documented. Evidence: ida-re/evidence/procs-body-w34-findings.md.

### F565. ia (IA-64) processor main table resolved - vtable 0x13001ead0 (from F528): [0] FUN_130004330 0x130004330, [1] FUN_130004250 0x130004250 (the deleting destructor documented in F528), then the register-name formats r%d, ra%d and p%d at [2]/[3], b%d and cfm at [4], and the special-register names @brc at [5], @mix at [6], @shu at [7] (and following). So the IA-64 module's table is its register-naming scheme - general registers, return address, predicates, branch registers, the current frame marker and the special registers. Twenty-ninth procs main table resolved. Evidence: ghidra-ia-proc-vtable.log.

### F566. ida32 vs ida64 round 64 (swarm ida32-w56) - eight exports (all verified clear of the compared list): merge_handler_perform_diff is IDENTICAL; parse_reg_name, choose_ioport_device2, set_vftable_ea, calc_thunk_func_target, find_reg_value_info, reg_finder_find and build_stkvar_name are WIDTH-ONLY. Totals: 353 raw / 143 address-normalized / 115 width-unified diff lines. No new logic difference. UNIQUE TOTAL: 475 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w56-findings.md.
### F567. Six deeper processor callees (swarm procs-body-w35) - pdp11 FUN_1300022a0 (notify 0x11): register-mask output; java FUN_1300011f0 (10): bytecode decoder; cli FUN_1300014f0 (0xb): descriptor lookup plus operands; wasm FUN_130003d90 (10): wasm decoder whose error helper is verror followed by an UNCONDITIONAL swi(3); script FUN_130001860: teardown; ia FUN_130001be0: bundle/slot decoder (the IA-64 VLIW bundle structure). All six addresses had zero prior hits in the report and every evidence findings file; each section records address, behavior, offsets and trap paths. The wasm error helper is a rare case of a trap with no under_debugger branch - it always executes swi(3) after verror. Evidence: ida-re/evidence/procs-body-w35-findings.md.

### F568. AVR sub-interfaces resolved - the +0x80 pointer (UNK_130008760) is a mixed alternating list {FUN_130002fa0, data 0x130003390, FUN_1300034b0, FUN_1300036f0, FUN_130003300, data 0x1300036e0} - the same {handler, data} pair-list form as z80's F518; and the +0xe8 pointer (UNK_1300087b0) is an INTERIOR view: it equals the main table 0x1300087c0 minus 0x10, holding two extra code pointers {FUN_130004040, FUN_130003110} immediately before the main table's {FUN_130003920, FUN_130003010} and config format (F427). This is the SEVENTH confirmed interior-view instance (dwarf F325, ARM F437, x86 F438, hexmips F514, MIPS F527, AVR here) and the second {handler, data} list. The two forms documented in F518 and F527 are both present in a single module. Evidence: ghidra-avr-subtables.log.

### F569. ida32 vs ida64 round 65 (swarm ida32-w57) - eight not-yet-compared core exports: add_til, atoea, btoa_width, insn_create_op_data and parse_decls_with_parser are WIDTH-ONLY (kernel-base/field shifts, ea_t widths, BADADDR); calc_crc32, cfgopt_t__apply and read_config are IDENTICAL (0 lines after normalization). 332 raw diff lines -> 64 address-normalized -> 60 width-unified; no new logic difference. All eight fresh ida.dll decompiles are body-identical to the recorded evidence. UNIQUE TOTAL: 483 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w57-findings.md.
### F570. Six deeper processor callees (swarm procs-body-w36) - arm FUN_130023250 (notify 0x7d1): ABI/feature name builder; mips FUN_130020250 (notify 0xbba): sets the $gp default sreg 0x44 and the "$ mips" netnode tag 0x41; z80 FUN_130004280 (notify 0xb): operand applier over opcode descriptor bits; riscv FUN_13000fb20 (notify 0x24): instruction-target classifier with auto-state recursive decode; sparc FUN_130008080 (notify 0x7df): operand-record matcher; s390 FUN_130003d70 (notify 0x2b): decode probe returning 2 for opcode 0x450. The notify codes 0x7d1, 0xbba and 0x7df are far above the small case numbers mapped so far, showing that the notification space is a wide bitfield (0x7xx/0xbxx codes) rather than a handful of cases - extending F519's convention map. Only ARM's callee has a fault path (qalloc_or_throw on OOM); no interr/swi anywhere. Evidence: ida-re/evidence/procs-body-w36-findings.md.

### F571. Evidence-integrity caveat and a tooling fix - the decompile helper DecompileSelected.java named its output files dll_<spec>_<entrypoint>.c WITHOUT the program name, so two different DLLs exporting the same name (or a numeric spec like 0x140001000 used as a load address in many loaders) OVERWRITE each other's evidence: e.g. dll_0x140001000_140001000.c was successively the NE, SNES, DOS, RT-11, hpsom and other loaders' decompilation, and only the last run's content survives on disk. The per-loader documentation in the F entries is unaffected (each was written from the run's own output and is also preserved in the ghidra-*.log files), but a reader re-opening a dll_<spec>_<addr>.c for an old numeric finding may find a different program's function there. The script is now fixed to append the program name as a suffix (dll_<spec>_<addr>_<program>.c), which keeps tools/coverage_now.py's substring matching intact. Recommend preferring the ghidra-*.log files as evidence for numeric-spec findings made before this fix.

### F572. ida32 vs ida64 round 66 (swarm ida32-w58) - eight fresh exports (all verified absent from the 483-export compared list): load_core_module, get_plugins, get_debugger_plugins, compare_tinfo, verify_tinfo, merge_handler_init, get_compilers, reload_file. Three IDENTICAL and five WIDTH-ONLY (24 residual lines, all struct-offset/global shifts); no new logic difference. UNIQUE TOTAL: 491 ida32.dll exports directly compared; six logic-differing exports unchanged. Evidence: ida-re/evidence/ida32-w58-findings.md.
### F573. Six deeper processor callees (swarm procs-body-w37) - 78k0 FUN_130003520, avr FUN_130002500, h8 FUN_13000cd10, m16c FUN_13000fbf0, nds32 FUN_130011150, sh3 FUN_130008260, each documented with behavior, offsets and trap paths. Only nds32 adds a trap: swi(3) after the message map/set too long (the STL container-overflow assertion, the same pattern as the map-overflow traps in F269/F327). All six addresses were verified absent from the report and every earlier evidence file. Evidence: ida-re/evidence/procs-body-w37-findings.md.

### F574. NE load body re-decompiled under collision-free naming and read further - FUN_140001000 0x140001000 (ne.dll, LDSC [2], F388) parses the 0x40-byte NE header into 16-bit locals and drives the load from them: it branches on the file-type byte being 2 together with the header flags word bit 0x800 (cStack_42 == 2 and uStack_6c & 0x800 - the library/module flag), reads a netnode altval tag 0x41 for one 16-bit header field (sStack_6a), and when the global loader-flags word 0x14000a164 has bit 2 set uses the count pair uStack_54/uStack_52 to load and map two segment ranges via FUN_1400025b0 and FUN_140003d40 - all segment offsets being relative to the base uStack_94. It then seeks to uStack_74 + base, runs FUN_140001cc0 twice (once on the segment offset, once on iStack_4c), and calls FUN_140001d90(context, work-area, uStack_56 + base, uStack_80) for the main segment mapping. So the NE loader computes every file offset as header-field + image base, with the segment count pair and the reserved-field pair as the two loop drivers. Evidence: dll-decomp/dll_0x140001000_140001000_ne.dll.c (the first file saved under the F571 program-name convention).

### F575. Six deeper processor callees (swarm procs-body-w38) - pdp11 FUN_130002c80 (case 0xd): item-name + EA line printer; spc700 FUN_130003d00 (0x5e): Processor specific modmerge handler registration (the third module with that shared registration, after m740/pic16 in F546); tms320c3 FUN_130002bb0 (0x10): sreg-change annotator shared as a twin with pic FUN_130004320 (a second cross-family shared implementation); pic FUN_130001210 (10): family-dispatched decoder with an interr: ana trap + swi(3); mc68k FUN_130008010 (0xb): operand applier with branch/reference fixups (0xaa/0xbd/0xb6/0x74...); java FUN_1300023b0 (0x35): StackMap push/pop commenter. Each address was collision-checked against the report and all prior evidence. Evidence: ida-re/evidence/procs-body-w38-findings.md.

### F576. ida32 vs ida64 round 67 (swarm ida32-w59) - eight fresh exports: change_storage_type 0x100079080 vs 0x10007b840, check_flat_jump_table 0x10013abb0 vs 0x100148120, append_argloc 0x1002559b0 vs 0x100260ef0, create_filename_cmt 0x1002523c0 vs 0x10025d8b0, copy_debug_event 0x1003bd940 vs 0x1003cc950, code_highlight_block 0x100351460 vs 0x10035ef90, convert_encoding 0x1003a3bb0 vs 0x1003b2bd0, process_archive 0x100253390 vs 0x10025e810. TWO IDENTICAL (code_highlight_block 0 diff lines; convert_encoding only one moved global, its 0x80c0 constant verified equal by memory dump) and SIX WIDTH-ONLY (EA 4->8 bytes, struct offsets, 8->16-byte range_t, inlining/structuring). 2,100 raw -> 928 address-normalized -> 912 width-unified diff lines; no new logic difference. All eight verified clear of the compared list, the ICF-address guard and report contexts; ida.dll evidence cross-checked (7/8 normalized-identical, check_flat_jump_table differs only by auto_mark_range symbol naming). UNIQUE TOTAL: 499 ida32.dll exports directly compared; six-differing set unchanged. Evidence: ida-re/evidence/ida32-w59-findings.md.
### F577. PEF load body read further - FUN_140001000 0x140001000 (pef.dll, LDSC [2], F413) parses the PEF container header and BYTE-SWAPS every field: the 32-bit fields (uStack_458/454/450/44c/444) go through the classic 32-bit rotate-swap (x>>0x18 | (x&0xff0000)>>8 | (x&0xff00)<<8 | x<<0x18) and the 16-bit fields (uStack_448/446) through the 16-bit swap (>>8 | <<8) - the same endian machinery documented for swap64/swap128 in F306, here at 32/16-bit size. PEF is big-endian (PowerPC), so the loader normalizes every header word before use, and the swapped section count (uStack_448) drives the main loop. The function uses a 0x4c8-byte frame with a 1023-byte name buffer and is stack-cookie protected. Evidence: dll-decomp/dll_0x140001000_140001000_pef.dll.c.

### F578. swift.dll 0x180003d70 is a base-object destructor, not a demangler loader - FUN_180003d70 0x180003d70 sets the vtable to UNK_18001a9b0 (the swift code bank base documented in F420), calls a teardown thunk and, when (flags & 1) is set, frees 0x10 bytes. The demangler-load chain named FUN_180003d70 in F331 belongs to rust.dll - the same virtual address in a different DLL. This is exactly the class of confusion the F571 naming caveat warns about, and it is now avoided by the program-name file suffix: the swift decompile is saved as dll_0x180003d70_180003d70_swift.dll.c while rust's is a separate file. Lesson recorded: numeric-spec findings must always cite the program, not just the address.

### F579. ida32 vs ida64 round 68 (swarm ida32-w60) - eight new pairs (verified not previously compared and not in the logic-differing set): metadata_visitor_t__visit, value_repr_t__print_, print_strlit_type, op_based_stroff, parse_dbgopts, set_target_assembler, optimize_argloc, navstack_t_get_all_current. print_strlit_type is IDENTICAL; the other seven are WIDTH-ONLY (199 address-normalized diff lines, 191 after width unification) - kernel base 0x5a8->0x668, ea/member widths, struct strides 0x450->0x890 and 0x80->0x90, every hunk read by hand, no logic change. UNIQUE TOTAL: 507 ida32.dll exports directly compared; no new logic difference. Evidence: ida-re/evidence/ida32-w60-findings.md.
### F580. mas loader accept identified - FUN_140001000 0x140001000 (mas.dll LDSC [1], F375): it reads two bytes and accepts only when the full read succeeds and the 16-bit magic equals 0x1489, then fills the format name (0x20 = 32 bytes at UNK_140003550) and returns 1. A single-signature accept with the longest format-name field recorded so far (0x20, versus 8-0x24 elsewhere). Evidence: dll-decomp/dll_0x140001000_140001000_mas.dll.c.

### F581. geos loader accept identified - FUN_140001000 0x140001000 (geos.dll LDSC [1], F374): reads exactly 0x100 bytes and switches on the leading dword magic - 0x53cf45c7 accepted as variant 1 when the following short is zero (with a size value 200), or 0x53c145c7 accepted as variant 2 when another short equals 1; anything else falls through to rejection. So GEOS file acceptance is a two-magic 0x100-byte header test distinguishing two GEOS variants. Stack-cookie protected (_DAT_140008040). Evidence: dll-decomp/dll_0x140001000_140001000_geos.dll.c.

### F582. Six deeper processor callees (swarm procs-body-w39) - java FUN_130013a40: name-to-EA resolver; dalvik FUN_13000b830: opcode comment table; cli FUN_130006af0: operand output with a NEW trap 0x2880; wasm FUN_130006960: analysis pass with helper trap 0x28f7; script FUN_1300011c0: error reporter; ia FUN_130003760: instruction output. The trap survey gains 0x2880 and 0x28f7, further filling the 0x28xx processor-module assertion range (F552). All addresses had zero prior hits in the report and evidence. Evidence: ida-re/evidence/procs-body-w39-findings.md.

### F583. Six deeper processor callees (swarm procs-body-w40) - 78k0 FUN_130003820: operand engine with interr(0x2792); c166 FUN_130003a70: operand-line printer; fr FUN_130002460: segment-name printer; h8500 FUN_130003180: section-name mapper; i51 FUN_130003e70: operand engine; i960 FUN_130002300: operand engine with a NEW trap code 0x287d. All six verified absent from the report and every earlier evidence file. The trap survey gains 0x2792 and 0x287d - the latter extending the 0x28xx processor assertion range again. Three of the six are operand engines, reinforcing that the operand-apply path is the dominant notifier service across the procs set (F519). Evidence: ida-re/evidence/procs-body-w40-findings.md.

### F584. ida32 vs ida64 round 69 (swarm ida32-w61) - eight new core exports (all absent from the 507 compared), ALL WIDTH-ONLY (344 raw / 292 normalized / 280 width-unified diff lines): get_fixup_value 0x10009ac70 vs 0x10009ddb0 (129), enum_import_names 0x1002f6110 vs 0x100302ab0 (24), get_node_info 0x1002406e0 vs 0x10024bb10 (87), get_module_data 0x10009c320 vs 0x10009f4b0 (8), create_dirtree 0x10032def0 vs 0x10033b850 (22), delinf 0x1001d8fa0 vs 0x1001e2340 (10), find_custom_data_type 0x1000a62f0 vs 0x1000a97a0 (8), register_custom_data_type 0x1000a6600 vs 0x1000a9ab0 (4). get_fixup_value and get_node_info were re-adjudicated in raw asm - the callback arg-count gap is a decompiler artifact and the 64-bit-only unpack branch is the EA-width discriminator plus address mask. UNIQUE TOTAL: 515 ida32.dll exports directly compared; six-export logic-differing set unchanged. Evidence: ida-re/evidence/ida32-w61-findings.md.
### F585. calc_tinfo_gaps core behavior - calc_tinfo_gaps 0x1000e15f0 (the function used by hexdsp family 14's for_all_arglocs iteration, F479) takes (tinfo_t *out, ea_t) and first asks the database object (db_info+0x668) for the item type at the address with FUN_1000d3090(..., 2, ...), masking the result with 0x3f. Three type codes bypass the early exit: 0xd, 0x1d and 0x29. For any other type it empties the output tinfo - freeing the string at out[0] and zeroing the pointer/length/capacity at out[0]/out[1]/out[2] - sets out[3] = 0 and returns 1. For the three special types it instead resolves the member with FUN_1000d32e0(db, 0, ea, 0) and fetches the member type into a local tinfo via FUN_1000c8600(db, local, ea, 0) before computing the gap. The tinfo layout used (ptr/len/cap at +0/+8/+0x10) is the same qstring-style triple seen throughout the report. Evidence: dll-decomp/dll_calc_tinfo_gaps_1000e15f0.c.

### F586. Nine loader callback bodies documented (swarm loader-body-w4) - aof, amiga, intelomf, javaldr, lx, n64rom, expload, sbn and archldr_zip, each with its accept magic/header check, addresses, load first steps and trap paths (LDSC slots independently re-read and matching F374/F375/F377/F378). Notable details: intelomf's accept lead-byte compare is 0xB0 (raw bytes 80 7c 24 20 b0), and sbn's [1] resolves to thunk_FUN_140001060 - confirming F413's correction that it is CODE (a jump thunk), not the data slot that F378 originally recorded. With this, all 39 shipped loaders have both their LDSC table and their callback bodies documented. Evidence: ida-re/evidence/loader-body-w4-findings.md.

### F587. ida32 vs ida64 round 70 (swarm ida32-w62) - eight more exports (verified absent from the 515-export compared list and the six logic-differing ones): read_config2, compare_arglocs, get_idp_descs, add_encoding, backup_metadata, apply_metadata, get_tinfo_details are WIDTH-ONLY; calc_varglocs is IDENTICAL (only a plate-comment address differs). Totals: 431 raw / 249 address-normalized / 245 width-unified diff lines; no new logic difference. UNIQUE TOTAL: 523 ida32.dll exports directly compared - more than 27 percent of the table. Evidence: ida-re/evidence/ida32-w62-findings.md.
### F588. pilot loader accept read further - FUN_140001b40 0x140001b40 (pilot.dll LDSC [1], F376): it probes the input with FUN_140002860 (returning a type, 0 or 2), requires the global mode at 0x1400070c0 to equal 1, and for type 2 fills the format name (0x1c = 28 bytes at UNK_140005650) and extension (3 bytes at UNK_140005670). It then reads the 0x10-byte record at file offset 1 (func_0x140003354(1, buffer, 0x10)) - the PalmOS database name field - and expands it into a qstring (grow, copy). So pilot acceptance is: type probe + mode global + a 16-byte name at offset 1, matching PalmOS PDB's name-at-1 layout (F376 described it as heuristic with no magic). Stack-cookie protected (_DAT_140007040). Evidence: dll-decomp/dll_0x140001b40_140001b40_pilot.dll.c.

### F589. ida32 vs ida64 round 71 (swarm ida32-w63) - eight pairs (8/8 ida.dll twins normalized-identical to evidence): netnode_lower_bound_idx8 0x1003567a0 vs 0x1003642d0 (130 diff lines), set_header_path 0x10034f150 vs 0x10035cc10 (14), get_stroff0 0x10007a230 vs 0x10007cb20 (38), get_vftable_ea 0x10017d600 vs 0x100184b80 (37), parse_decls_with_parser_ext 0x1002a8870 vs 0x1002b43f0 (4), get_next_fchunk 0x100218e60 vs 0x100223f70 (12), get_first_fcref_from 0x1000b1a60 vs 0x1000b4dd0 (22) - all WIDTH-ONLY - and get_loader_name_from_dll 0x100253040 vs 0x10025e4d0 (11) which is the SEVENTH LOGIC-DIFFERING export: ida32 additionally strips a trailing 32 from the loader base name (asm-confirmed CMP [RBX-2],0x33 / CMP [RBX-1],0x32), exactly the 32-bit name-normalization already found in get_loader_name (F404/F407) and get_idp_name (F476). Those three now form a coherent family of logic differences rather than isolated ones. Totals: 366 raw / 268 normalized / 254 width-unified lines. UNIQUE TOTAL: 531 ida32.dll exports compared. Evidence: ida-re/evidence/ida32-w63-findings.md.
### F590. Six deeper processor callees (swarm procs-body-w41) - pdp11 FUN_130003640 (notify 0x4b): F/D float <-> 80-bit extended converter that imports emovo/emovi/eshift/emdnorm from ida.dll (the x87 emulation helpers of the FP subsystem that also backs ieee_realcvt, F521), with error codes -1/-2/-3; s390 FUN_130003140 (0x2e): operand predicate (field +6 == 0xf, type 3/4); hppa FUN_1300038b0 (0x3b): prologue frame detector that persists a candidate at netnode +0x78 tag 0x141 and calls add_frame; sparc FUN_130009f40 (notify 3000, 5/0x56): ioports 0x58-byte record vector truncate/free with 0x30-byte sub-records; xtensa FUN_130002ca0 (10): decode front-end over the format-class table 0x130013000 with descriptor tables and windowed-register fixups; tricore FUN_130017e50 (0x3f0): register-name resolver over the 21-entry table 0x13001fb80 and the ph name array with size masks 0x200000/0x400000/0x800000. None of the six contains interr/swi - only stack cookies and numeric returns. Evidence: ida-re/evidence/procs-body-w41-findings.md.

### F591. psx loader accept magics named - FUN_140001100 0x140001100 (psx.dll LDSC [1], F376) reads 0x4c bytes and accepts on an 8-byte compare: the .rdata at 0x140006518 decodes to SCE EXE and at 0x140006528 to PS-X EXE (matching F413's SCE/PS-X EXE summary) -> format name 0x1a bytes at 0x140006390. Otherwise it re-seeks, reads 0x10 bytes and compares them with the 16-byte signature at 0x140006540 - the raw bytes 13 00 08 3c 3f 24 08 35 80 1f 01 3c 10 10 28 ac, which are MIPS instructions, i.e. the well-known PSX BIOS entry-code signature - -> format 0x19 bytes at 0x1400063b0. The same .rdata block also contains LIB at 0x140006530 and LNK\x02 at 0x140006538, the additional variants of F413. Stack-cookie protected (_DAT_140008080). Evidence: ghidra-psx-magics.log and dll-decomp/dll_0x140001100_140001100_psx.dll.c.

### F592. ida32 vs ida64 round 72 (swarm ida32-w64) - eight exports (verified absent from the 631-name conservative compared list): get_ash, set_dbgmem_source, get_idainfo_by_type, netnode_qhashstr, netnode_supdel_all, create_undo_point, qstrrchr, del_jumptable_info. Seven width-only and qstrrchr IDENTICAL (comment-only difference): 202 raw / 156 normalized / 150 width-unified diff lines; no new logic difference. UNIQUE TOTAL: 539 ida32.dll exports directly compared. Evidence: ida-re/evidence/ida32-w64-findings.md.
### F593. Six deeper processor callees (swarm procs-body-w42) - one new deeper callee each for arm, mips, z80, ppc, avr and 78k0, all verified absent from the report and evidence. Highlights: ARM FUN_1300092f0 contains interr(0x27c3) (a register-index bound check); MIPS FUN_130011de0 reaches interr(0x27bb) through the operand helper FUN_130013e90; AVR FUN_130002640 reaches swi(3) on a bad phrase number (a bare trap, no interr message); z80, ppc and 78k0 are trap-free. The trap map gains 0x27c3 and 0x27bb. Offsets and trap paths documented per module. Evidence: ida-re/evidence/procs-body-w42-findings.md.

### F594. *Correction* to F518: the first z80 sub-table pair is {deleting destructor, data}, not {handler, data argument} - decompiling FUN_1300059a0 0x1300059a0 shows it calls FUN_130005880 and frees param_1 with size 0x60 when (param_2 & 1) is set, the standard deleting-destructor signature; it does not consume the paired qword 0x130005cb0 as an argument. So the alternating entries at UNK_13000dbc0 are best read as {destructor, associated data} records for three embedded sub-objects (verified for entry 0, probable for FUN_130005cc0/0x130005fc0 and FUN_130005bf0/0x130005f20). The same reading applies to the AVR pair list in F568. This is exactly the kind of first-glance label the report's correction convention exists for - the earlier claim was structural (alternating code/data) and remains true; only the "handler receives data" interpretation is retracted. Evidence: dll-decomp/dll_0x1300059a0_1300059a0.c.

### F596. ida32 vs ida64 round 73 (swarm ida32-w65) - eight not-yet-covered exports: get_prev_func_addr, get_dtype_size, get_first_hidden_range, get_jtable_target, del_switch_info, set_refinfo, netnode_copy2, op_seg. Seven width-only and get_dtype_size IDENTICAL (comment-only): 240 raw / 208 normalized / 180 width-unified diff lines; no new logic difference. Two non-obvious cases were checked in assembly: get_prev_func_addr (the dropped call argument is a decompiler artifact) and del_switch_info (a two-call thunk in both builds; the differing failure return is a partial-register artifact). Selection was verified against the conservative union of all 69 ida32 findings files and the report. UNIQUE TOTAL: 547 ida32.dll exports directly compared. Evidence: ida-re/evidence/ida32-w65-findings.md.
### F595. Six deeper processor callees (swarm procs-body-w43) - st7 FUN_130001f80: operand printer with interr(0x288b)/swi(3); st20 FUN_130001cc0: ioport config loader (0x58-byte records); st9 FUN_130003b20: prologue/argument reconstruction with an add_regvar error path; z8 FUN_1300044d0: ioport loader plus SFR naming (netnode tag 0x53); m740 FUN_1300015a0: operand analyzer calling remember_problem (the problem list of F287); m7700 FUN_130001e80: operand analyzer with fM/fX split_sreg_range. Each address was pre-checked against earlier evidence and every section records the callee address, behavior, offsets and trap paths. The trap map gains 0x288b. Evidence: ida-re/evidence/procs-body-w43-findings.md.

### F597. qnx loader accept traced - FUN_140001000 0x140001000 (qnx.dll LDSC [1], F376/F398): reads exactly 0x46 header bytes and requires the first two bytes and one short to be zero, then the magic short at +0xa to be 0x182 or 0x11e, and the section-count field to be within 0x30..0x44 stepped by 4 (the ((count - 0x30) >> 2) - 1 < 4 bound = at most 4 section records). It then walks 6-byte section records starting at count + 6: each record is a short type followed by 4 payload bytes, types must be <= 9, and the switch on type terminates the walk on type 0 or 9 while other cases dispatch. So the QNX header is fully structured: 0x46 bytes, magic at +0xa, a bounded record count, and 6-byte typed records. Stack-cookie protected (_DAT_140005040). Evidence: dll-decomp/dll_0x140001000_140001000_qnx.dll.c.

### F598. Six deeper processor callees (swarm procs-body-w44) - cli FUN_1300069e0 (case 0x11): outctx bookkeeping with netnode tags 0x71/0x75; dalvik FUN_130001e40 (case 0x3ea): descriptor-gated flow-target collector; java FUN_130009da0 (case 0x13 thunk target): operand printer; wasm FUN_130009830 (case 99): color-escaped annotation printer; script FUN_1300033b0: post-teardown extlang probe at iface+0x78; ia FUN_1300032d0 (case 0x2b): 16-byte bundle recognizer (the IA-64 VLIW bundle of F567). Each chosen address had zero prior occurrences in ida-re/evidence and no new interr/swi codes appeared. The notify case numbers again span the wide range (0x11, 0x3ea, 0x13, 99, 0x2b) - F570's bitfield reading holds. Evidence: ida-re/evidence/procs-body-w44-findings.md.

### F599. ida32 vs ida64 round 74 (swarm ida32-w66) - eight never-before-checked exports (verified against all 71 ida32 findings files and the report first): l_compare and lochist_t_deregister_live are ICF-folded to _guard_check_icall, tiplace_t__id and str2user are identical; create_insn, serialize_insn, serialize_dynamic_register_set and type_flag are width-only (type_flag's mask math is merely outlined into a helper in ida64, asm-confirmed). Diff totals 363 raw / 257 address-normalized / 239 width-unified. UNIQUE TOTAL: 555 ida32.dll exports directly compared; the seven known logic-differing exports are unchanged. Evidence: ida-re/evidence/ida32-w66-findings.md.
### F600. ida32 vs ida64 round 75 (swarm ida32-w67) - eight fresh exports: get_entry_name, del_dref, find_data, auto_get, bookmarks_t_mark are WIDTH-ONLY; call_system (global-address relocations only), reg_read_strlist and save_dirtree (plate comment only) are IDENTICAL. Totals: 190 raw -> 172 normalized -> 162 width-unified diff lines; no new logic difference. Notable: dll_get_entry_name_1002425b0.c in dll-decomp is actually an IDA32 decompile - the real ida.dll twin is 0x10024d820 - a direct instance of the F571 naming caveat (same spec, different program). UNIQUE TOTAL: 563 ida32.dll exports directly compared. Evidence: ida-re/evidence/ida32-w67-findings.md.
### F601. Six deeper processor callees (swarm procs-body-w45) - m32r FUN_130003130 (notify 0x13): operand renderer by type byte; nds32 FUN_130009840 (0x13): operand printer with AndeStar SFR/cache-register name tables; h8 FUN_13000cff0 (0x13): recursive operand renderer with interr(0x2770)/swi(3) on an unknown type; sh3 FUN_130007ca0 (0x13): operand renderer with swi(3) after %a: bad phrase number; pdp11 FUN_130003e00 (0x60): SRW-lock/condition-variable one-time-init guard for DAT_1300081c8 (the Windows synchronisation primitives again); java FUN_1300054e0 (0xf): exception-table .catch printer with the non-returning Database is corrupted! path on malformed records. All six collision-checked against the report and every evidence file. The trap map gains 0x2770, and the four notify-0x13 cases again show operand rendering as the dominant service (F519). Evidence: ida-re/evidence/procs-body-w45-findings.md.

### F602. PPC sub-interfaces resolved - the +0x80 pointer (UNK_13005ee58) is a mixed alternating list {FUN_130022b80, data 0x130023200, FUN_130023210, FUN_130023c00, FUN_130022ec0, data 0x130023ba0} - the same code/data form as z80 (F518) and AVR (F568); the +0xe8 pointer (UNK_13005eea8) is an INTERIOR view holding {FUN_1300243c0, FUN_130022b40} immediately before the main table at 0x13005eeb8 {FUN_130024720, FUN_130022bc0, Bad ISA flags...} - the eighth confirmed interior-view instance. So a single module (PPC) exhibits BOTH sub-view forms, exactly as F568 found for AVR: procs sub-interfaces are either {code, data} pair lists or interior offsets into the main bank, and both patterns coexist per module. Evidence: ghidra-ppc-subtables.log.

### F603. ida32 vs ida64 round 76 (swarm ida32-w68) - eight previously unexamined core exports: netnode_hashprev, netnode_qhashnext, netnode_blobshift, getn_selector, get_hidden_range_num, rename_entry, get_fixup_handler, rangeset_t_lower_bound. ALL WIDTH-ONLY (144 raw / 134 address-normalized / 116 width-unified diff lines): kernel/sub-object offset growth, 4- vs 8-byte ea_t/pointers and entry strides. UNIQUE TOTAL: 571 ida32.dll exports directly compared - over 30 percent of the table - and the seven known logic-differing exports remain the only ones. Evidence: ida-re/evidence/ida32-w68-findings.md.
### F604. Six deeper processor callees (swarm procs-body-w46) - st20 FUN_130001930 (notify 0xe): segment-name annotation printing section %s while skipping synthetic segments; st7 FUN_130003c60 (0x5e): the Processor specific modmerge registration record plus an atexit TLS init (the fourth module in that shared-registration family after m740/pic16 F546 and spc700 F575); st9 FUN_130006df0 (5/0x56): ioport config reload with the print style from netnode tag 0x41 stored at +0x1244; z8 FUN_130002c90 (0xe): packed-format segment/offset annotator (01 04 segment %s 02 04); m16c FUN_1300102e0 (0x13): operand printer over 11 type cases with a remember_problem(2,...) failure path; h8500 FUN_130003480 (0x12): outctx flag dispatch to the .b/.w//f//ne//eq tokens. None adds interr/swi. Evidence: ida-re/evidence/procs-body-w46-findings.md.

### F606. ida32 vs ida64 round 77 (swarm ida32-w69) - eight new exports: netnode_is_available, netnode_qhashlast, netnode_qhashprev, netnode_supstr_idx8, rangeset_t_upper_bound, next_chunk, prev_chunk, xrefblk_t_next_to. ALL WIDTH-ONLY (333 raw / 313 address-normalized / 287 width-unified diff lines): kernel slot +0xc0, container/element stride growth, 32- vs 64-bit ids/addresses, BADADDR sentinel. netnode_qhashlast has the largest gap (120/120/120) and is the same 64-bit-node-id branch already adjudicated width-only for netnode_lower_bound/netnode_next. All eight ida.dll evidence files match fresh decompiles exactly. UNIQUE TOTAL: 579 ida32.dll exports directly compared. Evidence: ida-re/evidence/ida32-w69-findings.md.
### F605. Six deeper processor callees (swarm procs-body-w47) - m740 FUN_130001bf0 (0x11): 2-flag prefix emitter (outctx +0x131/+0x159); m7700 FUN_130002890 (0xd): address-operand printer with an end-of-file fallback (insn value +0x28); m7900 FUN_13000bf90 (0x11): 4-flag variant of the same emitter (+0x131/0x159/0x181/0x1a9), space suppressed by proc flag bit 0; mc6812 FUN_130004100 (notify 1000): conditional-branch evaluator (opcode-to-flag switch, operand type 7 scan); mc6816 FUN_1300017f0 (0xa): ana() front-end where the proc+0xe0 error flag leads to verror + swi(3); pic FUN_130003f80 (0x13): 0..7 sub-code dispatcher. The procs trap map gains 0x2849, 0x284a and 0xf9. All chosen addresses had zero prior hits across ida-re. Evidence: ida-re/evidence/procs-body-w47-findings.md.

### F607. eh34 sub-object initializer is a five-field interface query - FUN_180050680 0x180050680 (called twice from F318's constructor) fills five dwords by invoking vtable slot 0 of the passed interface with the keys 4, 1, 2, 0x1f and 0 in that order, storing the results at +0/+4/+8/+0xc/+0x10. The call sequence and keys are verified; the meaning is inferred: a version/capability tuple queried from the EH parser interface (the 0x1f = 31 value suggests a maximum or build number). The same interface pointer is used for both sub-objects, so the plugin records one capability set per EH reader. Evidence: dll-decomp/dll_0x180050680_180050680.c.

### F608. ida32 vs ida64 round 78 (swarm ida32-w70) - eight new exports (zero prior mentions across all 185 findings files, verified): netnode_supfirst_idx8 (108 diff lines), rangeset_t_add2 (22), set_jumptable_info (25), remove_func_tail (107), op_custfmt (20), value_repr_t__from_opinfo (32), try_to_add_libfunc (94) are WIDTH-ONLY; tiplace_t__enter is IDENTICAL (only plate comments - both builds ICF-alias it to idt_count_entries, exactly as F308 recorded). No new logic difference. UNIQUE TOTAL: 587 ida32.dll exports directly compared; the seven known logic differences unchanged. Evidence: ida-re/evidence/ida32-w70-findings.md.
### F609. Six deeper processor callees (swarm procs-body-w48) - st7 FUN_130001c40: operand analyzer; st20 FUN_130001820: name-annotation printer; st9 FUN_130004980: GCC switch recognizer wrapper; z8 FUN_1300028c0: sreg 0x22 .rp %s comment emitter; m740 FUN_130001ae0: segment-relative annotator; m7700 FUN_130002400: 0x46/0x47 instruction scan mapped to 2/3. All trap-free. Four addresses are absent from all earlier evidence; the m740/m7700 ones appeared only as call sites in old notifier dumps - so this wave closes call-site-only references into documented functions. Evidence: ida-re/evidence/procs-body-w48-findings.md.

### F610. pdb sub-object vtable resolved (answers F327's open point) - the sub-object created at loader +0x1e8 has vtable 0x180059cc0 with the slot map {0: FUN_18000c610, 1: FUN_18000f930 (data-resolved; returns 1 per F327), 2: FUN_180007370 (module-range insert), 3: FUN_18000c400 (RB-tree erase helper), 4: _guard_check_icall, 5: data 0x180005ed0, 6: FUN_18000cb40, 7: FUN_18000cf30 (the symbol-enumeration pair)}. This confirms the slot 6/7 reading in F327 and fills the slot 0/1 semantics it left open: slot 0 (FUN_18000c610) is the module-map accessor that calls FUN_180012b80/FUN_180012370, and slot 1 is a constant-true capability predicate. Evidence: ghidra-pdb-subobj-vtable.log.

### F611. ida32 vs ida64 round 79 (swarm ida32-w71) - eight new exports (all verified un-compared across 185 findings files; ida.dll provenance confirmed): add_sourcefile 0x100078dc0 vs 0x10007b570, auto_apply_tail 0x1000ecd50 vs 0x1000f16d0, build_strlist 0x1002db0e0 vs 0x1002e7690, calc_frame_offset 0x10024b880 vs 0x100256900, change_segment_status 0x100079060 vs 0x10007b820, create_align 0x100079430 vs 0x10007bc10, delete_all_xrefs_from 0x1000b17b0 vs 0x1000b4b50, determine_rtl 0x10021e870 vs 0x100229ac0. ALL WIDTH-ONLY (360 raw / 320 address-normalized / 310 width-unified diff lines; max_ea guards in create_align and delete_all_xrefs_from). UNIQUE TOTAL: 595 ida32.dll exports directly compared - over 31 percent - and the logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w71-findings.md.
### F612. Six deeper processor callees (swarm procs-body-w49) - ARM FUN_130011390: operand record materializer (0x20-stride records); MIPS FUN_130018920: register-name resolver with $ -prefix tolerance; z80 FUN_130007080: TLS-guarded one-time registration; PPC FUN_130012250: operand/branch classifier filling a 3-dword record; AVR FUN_130005140: the SAME registration template as z80 (another cross-module twin, after F546's m740/pic16 and F575's tms320c3/pic); 78k0 FUN_130002dd0: operand-record filler from the main decoder. All six addresses grep-verified absent from the report and earlier evidence; none of the six bodies contains interr/swi. The recurring shared-implementation pattern (now five cross-module twins) suggests the procs DLLs were built from a smaller set of source templates. Evidence: ida-re/evidence/procs-body-w49-findings.md.

### F613. pdb sub-object slot 0 semantics resolved - FUN_18000c610 0x18000c610 (F610 slot 0) takes (sub_object, flag) and, only when the flag is non-zero, activates the reader: it calls FUN_180012b80 (a session/state check; returns immediately when false), then FUN_180012370 on the session pointer stored at sub+0x28 (the same PDB session as F327's file object), and if the qword at session+0x80 is less than 2 it clears sub+0x48 and returns the flag, otherwise it calls FUN_180004c60. So the slot is a session-ensure/activation method rather than a plain module-map accessor (refining F610's label): the session's +0x80 count decides between opening the data source (FUN_180004c60) and resetting the sub-object's +0x48 field. Evidence: dll-decomp/dll_0x18000c610_18000c610.c.

### F614. ida32 vs ida64 round 80 (swarm ida32-w72) - eight new pairs, ALL WIDTH-ONLY: apply_idasgn_to 0x10021e590 vs 0x1002299a0 (26 width-unified), choose_named_type 0x100264f30 vs 0x100270a50 (4, effectively identical), compact_til 0x1002790a0 vs 0x100284cb0 (4, effectively identical), del_numbered_type 0x1002792f0 vs 0x100284f00 (24), get_struct_operand 0x100094a30 vs 0x1000978d0 (10, struct layout shift), get_tid_name 0x1001f6d50 vs 0x1002004c0 (132), netnode_hashval_long 0x100356740 vs 0x100364270 (22, ida64-only 32-bit-value branch), deref_ptr 0x100265060 vs 0x100270b80 (77, default-arg materialization). All names verified un-compared and all ida.dll decompiles byte-identical to recorded evidence. UNIQUE TOTAL: 603 ida32.dll exports directly compared; the seven-difference set is unchanged. Evidence: ida-re/evidence/ida32-w72-findings.md.
### F615. Six deeper processor callees (swarm procs-body-w50) - java FUN_130001fc0 (notify 0xb): post-decode analyzer (descriptor cache at module+0xc0, limited/undocumented-opcode comments, operand applies, switch-case crefs); dalvik FUN_130002370 (0xb): post-decode fixup (fall-through cref, locret naming, arraydata_%a materializer, 8-slot operand walk); cli FUN_1300021e0 (0x14/0x16): line-output helper (clears outctx+0x90 bit 0x800, reads "$ cli" netnode altval tag 0x71); wasm FUN_130006520 (0x3b): branch-target namer over the RB-tree at module+0x168 producing L<value> names; script FUN_130001070 (init path): qstring assign (qvector data/len/cap, stored length includes the NUL); ia FUN_130003020 (0xb): operand applier (slot reader, module+0x1470 flag, counters at +0xa0..+0xa8). None of the six bodies has an interr/swi trap path. Evidence: ida-re/evidence/procs-body-w50-findings.md.

### F616. set_processor_type logic difference documented on the REAL address pair - the true pair is ida.dll 0x1000a4f30 vs ida32.dll 0x1000a1c30 (363 vs 371 decompiled lines, 242 normalized diff lines). The 64-bit-only logic block is a guard in FUN at line 131: && ((*(uint *)(plVar2[2] + 8) & 0x10002000) != 0x10002000) - i.e. ida.dll bails out unless the inf flags dword carries BOTH 0x10000000 and 0x2000, while ida32.dll has no such test. A *clarification* on addresses: 0x100266050/0x100271be0, which F433's batch associated with set_processor_type, independently resolve to set_compiler in BOTH builds (confirming F524's attribution); the set_processor_type logic difference is real but lives at 0x1000a4f30/0x1000a1c30. Evidence: dll-decomp/dll_set_processor_type_1000a4f30.c and dll_set_processor_type_1000a1c30_ida32.dll.c.
### F617. Six deeper processor callees (swarm procs-body-w51) - st7 FUN_130001ee0 (0x11): prefix-group emitter reading outctx +0x131/+0x159; st20 FUN_130001900 (0xc): outctx+0x168(ctx,1,0,0) helper; st9 FUN_130005ba0 (0x11): st7's prologue plus pending-operand print from state +0x1238; z8 FUN_130002bf0 (0xc): outctx+0x168(ctx,7,0,0); m740 FUN_130001ab0 (0xc): outctx+0x168(ctx,0xb,0,device-name) with an empty-string default at RVA 0x5cfa; m7700 FUN_1300049b0 (0x5e): the Processor specific modmerge registration with TLS-guarded atexit (the fifth module in that family). No interr/swi in any chosen body. Evidence: ida-re/evidence/procs-body-w51-findings.md.

### F618. ida32 vs ida64 round 81 (swarm ida32-w73) - eight exports, ALL WIDTH-ONLY (4,668 raw / 3,951 normalized diff lines): merge_handler_ctr, get_tinfo_attrs, guess_func_cc, set_func_name_if_jumpfunc, delete_wrong_frame_info, dbg_appcall, gen_exe_file, dirtree_rename. Residuals: kernel +0xc0 shift, EA-sized fields, BADADDR width, one max_ea guard, one outlined helper. The ida.dll side provenance was checked against dll-decomp. UNIQUE TOTAL: 611 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w73-findings.md.
### F619. ida32 vs ida64 round 82 (swarm ida32-w74) - eight exports, ALL WIDTH-ONLY (171 raw diff lines, 43 normalized, 31 after width unification): append_snprintf, basic_parser_parse, cliopts_t_apply, can_define_item, create_memory_linput, decorate_name, del_extra_cmt, compare_bpt_locs. Residuals: pointer-width types, the known kernel +0xc0 shift, 4- vs 8-byte stores, sign-extension casts, one-byte code-size comments. Control flow and constants match everywhere; all eight ida.dll decompiles byte-identical to recorded dll-decomp evidence. UNIQUE TOTAL: 619 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w74-findings.md.
### F620. The get_loader_name_from_dll / get_idp_name logic differences are ONE shared mechanism - the 32-bit build strips a trailing 32 from the module base name. Pairs: get_loader_name_from_dll ida32 0x100253040 vs ida.dll 0x10025e4d0 (45 vs 44 lines, 7 normalized diff lines); get_idp_name ida32 0x1000a1b90 vs ida.dll 0x1000a4eb0 (37 vs 37 lines, 36 normalized diff lines - mostly width and distinct helper thunks). In ida32.dll both functions truncate the name at the first '.', then, if at least two characters precede it and they are exactly '3''2', zero the '3' (e.g. a base name ending in 32 becomes the shorter name). ida.dll only truncates at the dot. Everything after that is identical in structure: qstrncpy of the module name, then a lowercase loop over the result. Evidence: dll-decomp/dll_get_loader_name_from_dll_100253040_ida32.dll.c vs dll_get_loader_name_from_dll_10025e4d0.c, and dll_get_idp_name_1000a1b90_ida32.dll.c vs dll_get_idp_name_1000a4eb0.c.
### F621. ida32 vs ida64 round 83 (swarm ida32-w75) - eight exports, ALL WIDTH-ONLY (201 raw / 127 address-normalized / 97 width-unified diff lines): base2file, get_fileregion_ea, get_fileregion_offset, del_segment_translations, calc_dataseg, calc_fixup_size, copy_sreg_ranges, get_spd. Residuals: pointer-width types, the +0xc0 kernel-offset shift, helper inlining. No new logic difference; UNIQUE TOTAL: 627 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w75-findings.md.
### F622. Six deeper processor callees (swarm procs-body-w52) - pdp11 FUN_130001010 (case 10): full PDP-11 decoder with trap sites interr(0x2764)/interr(0x2765) + swi(3) on the FP path (new trap entries for the map); sh3 FUN_13000a2d0 (0x5e): Processor specific merge-handler registration with one-time init at 0x130011dd4; m16c FUN_13000fd50 (0xe): .segment %s printer plus address-delta annotation (vararg confirmed in asm); h8 FUN_13000cc20 (0xc): .h8300%s%s CPU-directive header built from the device word at +0xe0; nds32 FUN_13000edd0 (0x7d8): relocation-record builder with element tags 0x40000/0x40004; m32r FUN_130002910 (0x29): multi-word operand collector into two vectors. Evidence: ida-re/evidence/procs-body-w52-findings.md.
### F623. ida32 vs ida64 round 84 (swarm ida32-w76) - eight netnode exports, ALL WIDTH-ONLY (446 raw / 374 normalized / 338 width-unified diff lines): netnode_charshift, netnode_charval_idx8, netnode_qsupstr_idx8, netnode_supdel_idx8, netnode_supdel_range_idx8, netnode_suplast_idx8, netnode_supnext_idx8, netnode_supprev_idx8. Residuals: 32-bit nodeidx_t values, the +0xc0 kernel shift, key-encoding inlining. UNIQUE TOTAL: 635 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w76-findings.md.
### F624. ida32 vs ida64 round 85 (swarm ida32-w77) - eight reg_finder_* exports: reg_finder_can_resolve_mem, reg_finder_ctr, reg_finder_dtr, reg_finder_emulate_mem_read, reg_finder_invalidate_cache, reg_finder_invalidate_xrefs_cache, reg_finder_make_rfop, reg_finder_may_modify_stkvar. Verdicts: 6 width-only (struct layout/pointer-size shifts), 1 width-only with inlining differences (emulate_mem_read, 221 normalized diff lines), 1 effectively identical (make_rfop, comment only). Totals: 529 raw / 335 normalized / 313 width-unified diff lines. UNIQUE TOTAL: 643 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w77-findings.md.
### F625. Six deeper processor callees (swarm procs-body-w53) - x86/pc 0x130060ad0: aliasing-safe qword vector append; arm 0x130010540: packed-operand field decoder; ppc 0x13001fdc0: 0x50-byte operand-record materializer; mips 0x130018000: operand value/address calculator including the Bad register number passed to mips.getr message path; avr 0x1300021a0: output-line helper via op_t vtable +0x90; z80 0x130004cc0: op_t output formatter. All six collision-checked (0 hits in the report and prior findings), decompiles in ida-re/evidence/procs-body-w53-decomp/, no new interr/swi trap codes. Evidence: ida-re/evidence/procs-body-w53-findings.md.
### F626. ida32 vs ida64 round 86 (swarm ida32-w78) - eight exports (145 raw / 25 normalized / 21 width-normalized diff lines): base64_decode 0x101611a40 vs 0x101629220 IDENTICAL; base64_encode 0x101611b60 vs 0x101629340 IDENTICAL; eval_expr_long 0x10033eac0 vs 0x10034c520 width-only (13); eval_idc_snippet 0x10033e080 vs 0x10034bad0 effectively identical (4); create_lexer 0x10034e650 vs 0x10035c110 IDENTICAL; destroy_lexer 0x10034e6c0 vs 0x10035c180 effectively identical (2); event_source_dispatch 0x1003bb880 vs 0x1003ca890 effectively identical (2); format_timestamp 0x101605e60 vs 0x10161d630 effectively identical (4). UNIQUE TOTAL: 651 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w78-findings.md.
### F627. Six deeper processor callees (swarm procs-body-w54) - mc68k FUN_1300086c0: operand decode/classify; sparc FUN_130004ee0: delay-slot/branch-target resolver; riscv FUN_13000d9a0: register-list builder, with its dispatcher FUN_1300136c0 newly identified; tms320c6 FUN_130006b60: segment-name sanitizer; tricore FUN_1300190b0: op_t operand printer; and msp430 is NOT a DLL module at all - it ships as the Python processor procs\msp430.py (source-level init chain documented instead). All addresses collision-checked; no new interr/swi traps. Evidence: ida-re/evidence/procs-body-w54-findings.md, decompiles in procs-body-w54-decomp/.
### F628. ida32 vs ida64 round 87 (swarm ida32-w79) - eight exports (560 raw / 178 normalized / 158 width-unified diff lines): MD5Transform 0x1003bfd20 vs 0x1003ced50 IDENTICAL; asctoreal 0x1003b8ab0 vs 0x1003c7cc0 effectively identical (global addresses only); eadd 0x1003b9440 vs 0x1003c8650 effectively identical; lsite_perform_diff 0x10192d140 vs 0x101944b00 effectively identical (global pointer addresses); detach_tinfo_t 0x1000ddc90 vs 0x1000e18b0 width-only (struct offsets); deserialize_insn 0x1003be270 vs 0x1003cd290 width-only (insn_t layout); mark_switch_insns_jpt 0x10013b040 vs 0x1001485c0 width-only (netnode handle + qvector element size); get_undo_info 0x100108b50 vs 0x10010ec30 width-only (global offset). UNIQUE TOTAL: 659 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w79-findings.md.
### F629. Six deeper processor callees (swarm procs-body-w55) - v850 ships as nec850.dll (no v850.dll): FUN_130005050 is a 16/32-bit instruction-width dispatcher (bits 0x600 of the first halfword) feeding the 1,450-line V850 decoder FUN_130002c10, trap-free; tms320c5 FUN_1300022d0: C5x analysis pass over the proc descriptor table (+0x68/+0x6c/+0x70, stride 0x10), delayed-branch/return recognition, sreg 0xd writes, trap-free; tms320c3 FUN_130005490: case-0x5e message emitter (0x13-byte qstring, TLS-guarded registration at 0x130019174), trap-free; h8500 FUN_130001da0: operand target resolver over an address range (opcodes 0x48/0x49, map record +0x30), trap-free. mn103 and m70k DO NOT SHIP in IDA 9.3 - recursive search finds no DLL, descriptor or pattern; the 69-DLL procs set has no MN103 or M70K module. Evidence: ida-re/evidence/procs-body-w55-findings.md.
### F630. ida32 vs ida64 round 88 (swarm ida32-w80) - eight exports (1,434 raw / 290 normalized / 256 width-unified diff lines): get_ea_diffpos_name, format_charlit, num2str_uint128, atob64, lex_init_file, set_tinfo_attr, ea2str, recalc_spd_before_ea - all WIDTH-ONLY or EFFECTIVELY IDENTICAL (num2str_uint128 and lex_init_file differ only by a comment/stack-cookie global). UNIQUE TOTAL: 667 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w80-findings.md.
### F631. ida32 vs ida64 round 89 (swarm ida32-w81) - eight exports (344 raw / 238 normalized / 214 width-unified diff lines): b2a_width, can_be_off32, calc_offset_base, align_up_to_stack, align_down_to_stack, apply_tinfo_to_stkarg, calc_stkvar_struc_offset - all WIDTH-ONLY - and create_zstd_linput, IDENTICAL after address normalization. UNIQUE TOTAL: 675 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w81-findings.md.
### F632. ida32 vs ida64 round 90 (swarm ida32-w82) - eight exports: set_path 0x100201c10 vs 0x10020bbe0 IDENTICAL; update_extra_cmt 0x1002099c0 vs 0x100214070 width-only (6); update_fpd 0x10024c190 vs 0x100257220 width-only (8); set_frame_member_type 0x10024c100 vs 0x100257190 width-only (2); set_regvar_cmt 0x10024d450 vs 0x100258600 width-only (12); set_notcode 0x10007c020 vs 0x10007ea00 width-only (14); trim_jtable 0x10013b1f0 vs 0x100148770 width-only (18); write_tinfo_bitfield_value 0x1000df920 vs 0x1000e3590 width-only (2). Residuals: the 0x5a8 to 0x668 kernel shift, 32-bit struct/op_t field offsets, BADADDR sentinels, truncation casts. UNIQUE TOTAL: 683 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w82-findings.md.
### F633. get_loader_name belongs to the F620 mechanism - pair ida32 0x100252f00 vs ida.dll 0x10025e3b0 (62 vs 58 normalized lines, 26 diff lines). ida32.dll truncates at the first '.' and then strips a trailing 32 from the base name; ida.dll only truncates at the dot (fresh decompiles dll_get_loader_name_100252f00_ida32.dll.c vs dll_get_loader_name_10025e3b0_ida.dll.c). Remaining diffs are width only: the netnode handle is two dwords vs a qword, global addresses, and ida32's call shows as an unresolved thunk where ida64 prints qbasename directly (same callee). This extends F620 to THREE functions: get_loader_name, get_loader_name_from_dll and get_idp_name.
### F634. ida32 vs ida64 round 91 (swarm ida32-w83) - eight exports: xrefchar 0x1000b20c0 vs 0x1000b56d0 IDENTICAL; visit_patched_bytes 0x1001def00 vs 0x1001e8620 width-only (36/12/8); set_moved_jpt 0x10013b0a0 vs 0x100148620 width-only (80/12/12, record 0x18 vs 0x28); set_stroff0 0x10007c1c0 vs 0x10007eb50 width-only (4/4/2); til_add_macro 0x10027a090 vs 0x100285ca0 width-only (8/2/2); tinfo_t__build_anon_type_name 0x100283910 vs 0x10028f5f0 width-only (18/2/2); unbind_event_handler 0x1003bb8f0 vs 0x1003ca900 IDENTICAL after normalization; unmake_linput 0x1003b0630 vs 0x1003bf650 identical logic (comment address only). UNIQUE TOTAL: 691 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w83-findings.md.
### F635. Six deeper processor callees (swarm procs-body-w56) - 6502 (m65.dll) FUN_130002030: operand-line printer/type resolver; 8051 (i51.dll) FUN_1300064f0: Processor specific modmerge registration; 6805 FUN_130001f50, 6800 FUN_130001580 and 6809 FUN_130002e50 all ship in mc8.dll (no own DLLs; note 0x130002e50 is also reused by an unrelated m7700 function); 6812 (mc6812.dll) FUN_1300055d0: operand printer with NEW trap sites interr(0x2885) + swi(3). The mc8.dll CPU-name pointer table at 0x130009bf0 lists 6809, 6808, hcs08, 6805, 6811, 6801, 6803, 6800. Evidence: ida-re/evidence/procs-body-w56-findings.md.
### F636. ida32 vs ida64 round 92 (swarm ida32-w84) - eight exports (44 raw / 14 normalized diff lines): set_filesys_callbacks and set_error_data FULLY IDENTICAL; vqmakepath and utf8_utf16 identical after address normalization; unhook_from_notification_point, unregister_custom_callcnv, unregister_post_event_visitor, verify_argloc width-only (kernel struct offsets +0x5d0/+0x690, +0x538/+0x5f8, +0x5a8/+0x668). Provenance diff 0/8 against dll-decomp. UNIQUE TOTAL: 699 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w84-findings.md.
### F637. Processor callees and shipping check (swarm procs-body-w57) - xtensa notifier case 0x13 callee FUN_130006dc0: operand-output engine (register table obj+0x4e -> +0x38, 8-byte entries; vtable +0x10/+0x18/+0x30/+0x70; bad-optype diagnostic, remember_problem), no interr/swi; i960 notifier case 0x56 callee FUN_130002f90: device-name matcher against ph+0x18 list with NEW trap sites interr(0x2860)/swi(3) on exhaustion, netnode +0x78 tag 0x41 -> u16 +0xe8, device name +0x88, ioports +0xa0/+0xb0 via i960.cfg. cr16 and jaguar DO NOT SHIP as DLLs at all; mips3 and mipsl do not ship either - mips.dll is the shipped module and advertises mipsb/mipsl/mipsr/mipsrl (no mips3 string). Evidence: ida-re/evidence/procs-body-w57-findings.md.
### F638. ida32 vs ida64 round 93 (swarm ida32-w85) - eight exports (193 raw / 39 normalized / 35 width-unified diff lines): set_dummy_name, set_outfile_encoding_idx, set_parser_argv, set_parser_option, set_stroff1, value_repr_t__parse_value_repr are WIDTH-ONLY (known kernel -0xc0 global shift, inner struct member shifts, 4- vs 8-byte fields, same control flow); set_merge_state and tinfo_errstr IDENTICAL after address normalization. UNIQUE TOTAL: 707 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w85-findings.md.
### F639. ida32 vs ida64 round 94 (swarm ida32-w86) - eight exports (46 raw / 30 normalized / 28 width-unified diff lines): hexplace_t__makeplace 0x100119340 vs 0x10011f7a0 width-only (4- vs 8-byte place_t fields); lochist_t_init 0x1000b4d90 vs 0x1000b8570 IDENTICAL (return 0, same 8-way ICF alias); set_qerrno IDENTICAL; term_process IDENTICAL; throw_idc_exception IDENTICAL after normalization; til_next_macro IDENTICAL after normalization; unlock_dbgmem_config 0x1000bd3a0 vs 0x1000c0c40 width-only (kernel -0xc0 shift); user2str IDENTICAL. UNIQUE TOTAL: 715 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w86-findings.md.
### F640. Subtarget ship-check and deeper callees (swarm procs-body-w58) - mipsb/mipsr/mipsrl DO NOT ship as DLLs: they are subtargets 1/3/2 of mips.dll (single LPH 0x130052010). Its callees: FUN_13001d810 endianness predicate with NEW trap 0x2761, FUN_13001cda0 16/32/64-bit mode selector with interr(0xadd), FUN_1300202d0 MIPS options/cfg handler. ppc_common/arm_common/riscv_common also do not ship - ppc.dll/arm.dll/riscv.dll are the modules. Callees: FUN_1300274b0 (PPC option handler), FUN_130035dd0 (ARM record-vector serializer), FUN_130014620 (RISC-V ABI-name applier). Evidence: ida-re/evidence/procs-body-w58-findings.md.
### F641. ida32 vs ida64 round 95 (swarm ida32-w87) - eight exports, all width-only or identical (24 normalized diff lines total): unregister_custom_data_format, unregister_custom_fixup, unregister_custom_refinfo, vadd_extra_line, visit_edms, write_struc_path, user2qstr, unpack_idcobj_from_bv. Differences are the known -0xc0 kernel-struct shift, 4/8-byte parameter widths and address-bearing symbols. UNIQUE TOTAL: 723 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w87-findings.md.
### F642. Processor callees and shipping check (swarm procs-body-w59) - sh ships as sh3.dll: FUN_130008180 (notify 0xd), a packed-format line printer over ph+0x28/+0x30 with a 3-char qstring; z180 is a subtarget inside z80.dll: FUN_130003f70 (notify 0x3ef), operand register classifier with class-mask table, plus its register-name/bitfield resolver FUN_130004670. st62, tlcs900, ez80 and st8 DO NOT SHIP in IDA 9.3 (no DLL, no string in any of the 69 procs DLLs; ST family ships only as st7/st9/st20, Zilog only as z80 with 8085/Z180 subtargets, m7x00 are Mitsubishi not TLCS). Both documented bodies trap-free. Evidence: ida-re/evidence/procs-body-w59-findings.md.
### F643. ida32 vs ida64 round 96 (swarm ida32-w88) - eight exports (35 changed lines): sha256_update, txtdiff_t_diff_mod, unpack_idcobj_from_idb, zip_deflate, zip_deflate_bytevec, zip_inflate, vqperror, toggle_bnot - seven normalized-identical; unpack_idcobj_from_idb (2 lines) and toggle_bnot (33 lines) width-only (EA/param width, -0xc0 kernel shift, struct offsets). All eight ida.dll evidence twins verified at 0 diff lines. UNIQUE TOTAL: 731 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w88-findings.md.
### F644. ida32 vs ida64 round 97 (swarm ida32-w89) - eight exports (51 changed diff lines): toggle_sign (37), vault_is_valid_email (6), vcred_process_switch (4), vcred_write (4) width-only (32-bit pointer/EA fields, kernel-struct offsets, relocated globals, jump labels); vault_get_action_name, vault_get_revision_postfix, vault_is_valid_name, vcred_reg_should_store_info IDENTICAL (0 lines). Both-build addresses verified against the PE export tables. UNIQUE TOTAL: 739 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w89-findings.md.
### F645. Processor callees and shipping check (swarm procs-body-w60) - pic16.dll is actually the PIC24/30/33 module: FUN_1300042c0 segment line printer, no traps. pic18 has NO pic18.dll: PIC18Cxx is family 2 of pic.dll (cfg pic16.cfg, 0x13000a490); family-2 decoder FUN_130001ce0 with NEW traps interr(0x2771)/interr(0x2772). hexagon DOES NOT SHIP in IDA 9.3. tms320c28 ships as tms32028.dll: FUN_130005d80 automatic frame detector (decode_insn/get_dtype_size/add_frame), no traps. 78k0 FUN_1300034d0: outctx printer forwarding two qstrings to vtable +0x168 (cross-checked case 0x13 thunk -> FUN_130003820, F583). mcs96 has NO mcs96.dll: MCS-96/196 ships as i196.dll (80196/8096...): decoder FUN_130001760, no traps. Evidence: ida-re/evidence/procs-body-w60-findings.md.
### F646. ida32 vs ida64 round 98 (swarm ida32-w90) - eight exports (30 diff lines total): MD5Update 0x1003cf570 vs 0x1003c0540 IDENTICAL; aes_setkey_dec 0x10193c900 vs 0x101924dd0 IDENTICAL; select_extlang 0x10034cd80 vs 0x10033f320 IDENTICAL; qfopen 0x1003bae70 vs 0x1003abe50 IDENTICAL; create_generic_linput 0x1003bf0d0 vs 0x1003b00b0 IDENTICAL; bookmarks_t_get 0x1001036b0 vs 0x1000fd9f0 width-only (10); del_fixup 0x10009db80 vs 0x10009aa50 width-only (16); is_trusted_idb 0x1002e7f10 vs 0x1002db930 width-only (4). Residuals: the -0xc0 kernel-struct shrink, 8- vs 4-byte EA/node-key fields, frame layout, code labels. UNIQUE TOTAL: 747 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w90-findings.md.
### F647. init_plugins logic difference documented on the real pair - ida32.dll 0x100114f80 vs ida.dll 0x10011b160 (383 vs 363 decompiled lines, 126 normalized diff lines). NOT the F620 name-strip mechanism: neither decompile contains the trailing-32 test. Both builds have exactly 7 qmutex references and 12 helper calls, but the control-flow skeleton differs by 12 nodes - the 32-bit build carries an extra while loop, an else branch and several extra ifs. Attribution is therefore open: it is partly helper inlining (ida64 inlines what ida32 calls) plus at least one genuine branch difference in the plugin-directory scan (string handling around get_ida_subdirs and the abs-path check). Evidence: dll-decomp/dll_init_plugins_100114f80_ida32.dll.c vs dll_init_plugins_10011b160_ida.dll.c.
### F648. Processor callees and shipping check (swarm procs-body-w61) - s390 notifier case 0x24 -> FUN_130003a70: ev_may_be_func prologue heuristic (itype 0x550/0x551 + op3 register 0xf -> 100), no traps; 78k0s notifier cases 4/5/0x56 -> FUN_130003ad0: ioport sub-object reconfigure/apply, mode gating, 0x58-byte record naming, no interr/swi. pcf, m8c, pic24 and st10 DO NOT SHIP as processor DLLs - what ships instead: FLAIR pcf.exe + pc.dll, mc8.dll, pic16.dll + pic24.cfg, c166.dll + st10.cfg. Evidence: ida-re/evidence/procs-body-w61-findings.md.
### F649. ida32 vs ida64 round 99 (swarm ida32-w91) - eight exports (74 diff lines total): patch_qword (31), revert_byte (25), bookmarks_t_get_desc (16), get_lookback (2) width-only; aes_decrypt_cbc, qfread, put_utf8_char, put_cstring_cp IDENTICAL. Evidence-twin check 8/8 at 0 diff lines. UNIQUE TOTAL: 755 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w91-findings.md.
### F650. ida32 vs ida64 round 100 (swarm ida32-w92) - eight exports: build_plugin_options, choose_local_tinfo, cliopts_t_find_long, create_frame_tlc IDENTICAL (0 diff lines); alloc_type_ordinals (2), append_struct_fields (14), bookmarks_t_get_by_inode (22), calc_max_align (24) width-only. Each name verified absent from the compared set and each address verified against both PE export directories. UNIQUE TOTAL: 763 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w92-findings.md.
### F651. Processor callees and shipping check (swarm procs-body-w62) - c166 FUN_130003280: DPP/banked-address sreg annotator (closes w27's undocumented mention), no traps. st10 has no DLL: ships only as cfg\st10.cfg (800,753 B, 9 ST10 devices, 57 area + 410 entry lines) consumed by c166.dll. tms32055 first depth pass: LPH[6] FUN_1300075b0, 0x108 object, vtable 0x130028758, notifier FUN_1300080f0 (opens the $ tms320c54 netnode), an interr: setprc trap path, callee FUN_130005220 frame analyzer. tms320c54 FUN_130003530: DP-page + data-segment address mapping for ioports, no traps. tms320c6: ONE DLL for the whole C6xxx family, no cfg, no C62x/C64x/C67x artifacts. msp430: procs\msp430.py is 1420 lines - one processor_t subclass, 26 methods, 100-mnemonic table, no interr/swi; documented failure paths plus the latent eturn false NameError in the dead match_op. Evidence: ida-re/evidence/procs-body-w62-findings.md, decompiles in procs-body-w62-decomp/.
### F652. ida32 vs ida64 round 101 (swarm ida32-w93) - eight exports: idt_open and set_cp_validity IDENTICAL; get_debug_name (34), get_tinfo_tid (50), get_fixups (184), delete_switch_table (237), find_notype (279), read_ioports (892) width-only (4/8-byte EAs, struct offsets, BADADDR, qvector strides; find_notype/read_ioports also inlining). delete_switch_table elides a 64-bit address mask under 32-bit arithmetic - no branch/constant change. Addresses verified 16/16 against both PE export directories; evidence twins provenance-checked 8/8. UNIQUE TOTAL: 771 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w93-findings.md.
### F653. ida32 vs ida64 round 102 (swarm ida32-w94) - eight exports: launch_process 0x1003aa820 vs 0x1003b9840 IDENTICAL; pipe_process 0x1003c3e20 vs 0x1003d12d0 IDENTICAL; load_til_header (2), print_type (4), navstack_t_init (2), hook_to_notification_point (2), setup_graph_subsystem (2) width-only/kernel-struct shift (+0x668 vs +0x5a8); pack_idcobj_to_idb (38) width-only stack layout. All 16 addresses independently confirmed from PE export tables (pefile); evidence twins 8/8 at 0 diff lines. UNIQUE TOTAL: 779 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w94-findings.md.
### F654. Six more processor callees (swarm procs-body-w63) - tms32055 FUN_130005e80: sreg assume printer; tms32054 FUN_1300035a0: frame analyzer (case 0x3b); c166 FUN_130003440: bank-mapped address annotator; s390 FUN_130002650: operand applier + auto-stkpnt (only problem path is remember_problem); pdp11 FUN_130003930: modmerge registration + atexit TLS; ia FUN_130004810: register-name table initializer. All six modules ship as DLLs; none of the chosen bodies has interr/swi. Evidence: ida-re/evidence/procs-body-w63-findings.md.
### F655. ida32 vs ida64 round 103 (swarm ida32-w95) - eight exports: bitrange_t_extract_using_bitrange and bitrange_t_inject_using_bitrange IDENTICAL; calc_c_cpp_name (2), combine_regs_jpt (4), compact_numbered_types (2), deep_copy_idcv (12, case merge - break paths all reach return 0), calc_probable_base_by_value (35, 32-bit ea types, equivalent control flow), del_tryblks (59, jump thunk in ida32 vs helper inlining plus 4-byte ea fields; callees compared and asm-confirmed) width-only. Names verified against the 921-name compared superset. UNIQUE TOTAL: 787 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w95-findings.md.
### F656. Six deeper notifier callees (swarm procs-body-w64) - mc68k FUN_13000c590: merge-handler registration (\$ frame pointers, tags 0x41/0x61c0); sparc FUN_130008410: operand printer with remember_problem path; ppc FUN_130021020: operand-output finalizer; arm FUN_130020ce0: AREA directive emitter (\$ arm segflags); mips FUN_130024f90 and riscv FUN_130016db0: register-change blob serializers (shared format, different headers). Each module's LPH table and primary vtable were re-dumped, confirming the notifier is vtable[0]. No interr/swi in any chosen callee. Evidence: ida-re/evidence/procs-body-w64-findings.md, 13 decompilations in procs-body-w64-decomp/.
### F657. init_database logic difference documented on the real pair - ida32.dll 0x1000557c0 vs ida.dll 0x100056d00 (112 vs 179 decompiled lines, 201 normalized diff lines). The 64-bit build carries extra logic the 32-bit build does not: a batch-mode branch (if (batch != (code)0x0)), a netnode_inited check with a fallback path, a get_merge_state check ((state & 3) == 0 jumps to a later path), and a FUN_100051fe0(&local, param_1, param_2) call that looks like database path/qstring construction. Some of the ida32 side may be outlined into helpers rather than absent, so the shape is 'ida64 inlines more + at least the batch branch is extra'; full statement-level attribution is open. Evidence: dll-decomp/dll_init_database_1000557c0_ida32.dll.c vs dll_init_database_100056d00_ida.dll.c.
### F658. save_database pair documented - ida32.dll 0x100201820 vs ida.dll 0x10020b7f0 (165 vs 168 decompiled lines, 79 normalized diff lines). Far narrower than init_database (F657): the same flag tests appear in both builds (& 1, & 4, & 8 on the saved-flags word), the same overall condition shapes, and the visible diff is dominated by the flags living in a 4-byte stack slot (auStack_100[0]) in ida32 vs an 8-byte one (uStack_100) in ida64 plus stack-layout shifts. Control-flow skeleton: 20 vs 21 branches, i.e. exactly ONE extra if in the 64-bit build. So save_database is effectively width-only plus one branch; attribution of that branch is open. Evidence: dll-decomp/dll_save_database_100201820_ida32.dll.c vs dll_save_database_10020b7f0_ida.dll.c.
### F659. Six deeper processor callees (swarm procs-body-w65) - st7 FUN_130001b60: zero-run probe (case 0x20); st9 FUN_1300062b0: address-name annotator (0xd); st20 FUN_1300015b0: length probe (0x2b); z8 FUN_130004b30: modmerge registration (0x5e); m740 FUN_1300023d0: ioport reloader (cases 5/0x56+8); m7700 FUN_1300026a0: sreg 9/10/0xb assume annotator (0x10). Four addresses absent from all prior evidence; the m740/m7700 ones collide only with other DLLs' addresses (noted). No new interr/swi traps. Evidence: ida-re/evidence/procs-body-w65-findings.md.
### F660. libz3.dll characterized (swarm runtimes-w1) - Z3 4.15.3.0 (PDB z3-z3-4.15.3\build\win32_x64), PE32+ x64, stamp 2025-08-21, 5 sections, no version resource, 786 exports (all Z3_*, ordinal base 1). NO main IDA binary (ida.dll, ida.exe, idat.exe, idalib*.dll, ida32.dll, idapython3.dll) imports or even names libz3. A sweep of all 271 PEs found exactly ONE consumer: plugins\goomba.dll (the gooMBA MBA-simplifier plugin), importing 102 z3 functions BY ORDINAL (resolved 102/102): solver/config/model-extraction core plus bitvector, FPA and seq/regex constructors. libz3 therefore serves a single plugin, not the IDA core. Evidence: ida-re/evidence/runtimes-w1-findings.md.
### F661. libclang.dll characterized (swarm runtimes-w2) - AMD64, timestamp 2025-04-07, 6 sections, version resource 20.1.0; 440 exports (100% clang_* C API, 434 distinct RVAs, 4 ICF alias groups). NO PE imports it statically: consumers are plugins\idaclang.dll and tools\idaclang\idaclang.exe, which LoadLibrary/GetProcAddress it (122 referenced API names, all exported). Embedded version: LLVM 20.1.0 (467a9a187b1719cbcec140c86fa10a677ef18f49) from Hex-Rays' third_party repo; the shipped docs still claim Clang 13.0 (STALE). Evidence: ida-re/evidence/runtimes-w2-findings.md.
### F662. Processor callees and shipping check (swarm procs-body-w66) - i860 is the only one of the six that ships as a DLL: notifier FUN_130002c00 case-0xa callee FUN_130001520 is the i860 instruction decoder (4-byte-alignment gate, instruction dword cached at processor+0x7c, dispatch on bits 26-31, fills insn_t itype +0x18 and 0x28-stride operand slots, returns 4/0 as size), no interr/swi; FUN_1300022c0 was deliberately avoided because F539 documented that address in spc700.dll. sh4 has NO sh4.dll: SH-4 LE/BE targets ship inside sh3.dll (covered as sh3, F468). m32c has NO m32c.dll: ships inside m16c.dll (Renesas M32C/80) plus cfg\m32c80.cfg. m88k, crest1 and openrisc are NOT SHIPPED at all ('crest' only matches specrestrict in ida.dll). Evidence: ida-re/evidence/procs-body-w66-findings.md.
### F663. Qt6Core.dll characterized (swarm runtimes-w3) - AMD64, image base 0x180000000, timestamp 2025-05-06, 7 sections incl. Qt-specific .qtmimed; imports only system/CRT DLLs (no Qt deps); PDB path C:\repos\third_party\Qt\6.8.0\build\qtbase\bin\Qt6Core.pdb. Exports: 8,143 all named - 8,081 MSVC-mangled C++ (QT 1772, QString 296, QByteArray 195, ...) plus 62 C-style (9 qt_version_tag_QT_6_0..6_8, 3 qt_*/qDetect*, ~50 bundled z_* zlib exports). Qt version 6.8.2 (resource FileVersion 6.8.2.0; runtime string 'Qt 6.8.2 (x86_64-little_endian-llp64 shared (dynamic) release build; by MSVC 2022)'). Consumers: of 271 PEs, 23 import Qt6Core (9,287 imports) - PySide6 QtCore.pyd 3,811; Qt6Gui 1,326; Qt6Widgets 1,184; ida.exe 602; qwindows 486; Qt6Svg 309; pyside6.abi3 246; Qt6PrintSupport 215; xref_graph 157; Qt6OpenGL 136; Qt6Xml 136; then qmodernwindowsstyle 108, qjpeg 107, QtSvg.pyd 65, QtOpenGLWidgets.pyd 64, ... (bochsys/bochsys32 are flat binaries, not PE). Evidence: ida-re/evidence/runtimes-w3-findings.md.
### F664. Qt6Gui.dll characterized (swarm runtimes-w4) - 8,937,472 bytes (SHA-256 ff8438f9...217f89), timestamp 2025-05-06 UTC, image base 0x180000000, entry 0x18060ed90, 7 sections (.text entropy 6.50); Qt version 6.8.2 (matches F663). Exports: 9,981 named, 0 forwarders, 896 classes - QText* 1214, QPlatform* 687 (46 platform-interface classes), QRhi* 545, QOpenGL* 529, QWindow 496, QFont* 476, QPixmap/QImage 404, QPainter 304; no QWidget exports (those are in Qt6Widgets). Consumers: 269 PEs swept, 19 import Qt6Gui.dll (9,338 imports total) - PySide6 QtGui.pyd 4437, Qt6Widgets 1857, qwindows.dll 823, ida.exe 543, Qt6OpenGL 465, Qt6PrintSupport 336, Qt6Svg 331, qmodernwindowsstyle 220, and 11 smaller ones. Evidence: ida-re/evidence/runtimes-w4-findings.md.
### F665. Qt6Widgets.dll characterized (swarm runtimes-w5) - 6,500,352 B (SHA-256 f2c9a50d...8869), AMD64, image base 0x180000000, entry 0x1803e4110, timestamp 2025-05-06 16:07:53 UTC, 6 sections, PDB Qt6Widgets.pdb from the 6.8.0 build tree. Exports: 8,470 total (ordinal base 1) - 8,192 named MSVC C++ (373 classes) covering ordinals 1..8192 plus 278 ordinal-only (8193..8470), 0 forwarders. Families: QGraphics* 1,321; QWidget* 827; dialogs 603; item views 573; QLayout* 521; item widgets 323; QText* 300; widget bases 248; QStyle* 233; QApplication 124; QT namespace 63; other 3,056. Consumers: 269 PEs swept, 9 import Qt6Widgets.dll (8,656 imports, no delay imports) - PySide6 QtWidgets.pyd 5,663; ida.exe 1,621; xref_graph 556; Qt6PrintSupport 415; qmodernwindowsstyle 197; Qt6OpenGLWidgets 66; QtPrintSupport.pyd 54; picture_search 49; QtOpenGLWidgets.pyd 35. Qt version 6.8.2 (FileVersion/ProductVersion 6.8.2.0), matching F663/F664. Evidence: ida-re/evidence/runtimes-w5-findings.md.
### F666. PySide6 binding core characterized (swarm runtimes-w6) - pyside6.abi3.dll: 236,032 B (SHA-256 4abd3f76...), AMD64, built 2025-12-23, 6 sections, no VERSIONINFO; exports 153 symbols (130 PySide:: C++ mangled, 6 *_TypeF type objects); imports shiboken6.abi3.dll (99), python3.dll (131), Qt6Core.dll (246). Sibling shiboken6.abi3.dll (371,200 B) exports 412 (311 Shiboken:: C++, 25 Sbk* C API). Full import-table sweep of 271 PEs: ONLY PySide6's own .pyd modules statically import the binding core - ida.exe never references it and idapython3.dll only carries the string 'pyside6' as its QT_API value (no import of it or python3.dll). Versions: PySide6/shiboken6 6.8.0, abi3 stable-ABI against python3.dll, max supported Python 3.13. Evidence: ida-re/evidence/runtimes-w6-findings.md.
### F667. Six deeper notifier callees (swarm procs-body-w67) - tms32055 FUN_130003690: case-10 decoder (tms32055.dll is the C55x module); i960 FUN_130002230 (0x11); spc700 FUN_130001810 (0xb); nec850 FUN_130007390 (case 1000); h8 FUN_130009e60: 0x3b frame analyzer; m16c FUN_13000f280: 0x28 jump-table probe. All six ship as DLLs; all addresses collision-free; none of the six callees contains an interr/swi trap path. Evidence: ida-re/evidence/procs-body-w67-findings.md.
### F668. Five remaining Qt6 runtime DLLs characterized (swarm runtimes-w8) - all Qt 6.8.2.0 x64, The Qt Company Ltd., one 2025-05-06 build batch: Qt6OpenGL (2.0 MB): 15,766 exports (all QOpenGLFunctions_*_Compatibility ladders), consumed by Qt6OpenGLWidgets + PySide6 QtOpenGL.pyd; Qt6Svg (0.5 MB): 887 exports, consumed by ida.exe, qsvgicon/qsvg plugins, PySide6; Qt6PrintSupport (0.4 MB): 473 exports, ida.exe + PySide6; Qt6Xml (0.1 MB): 283 exports, PySide6-only consumer; Qt6OpenGLWidgets (0.05 MB): 42 exports, ida.exe + xref_graph + PySide6. Tooling catch: pefile silently caps export parsing at its safety boundary - Qt6OpenGL was verified by an independent raw struct parse (8,192 reported vs 15,766 actual). Every shipped Qt6 DLL is now characterized. Evidence: ida-re/evidence/runtimes-w8-findings.md.
### F669. qwindows platform plugin characterized (swarm runtimes-w7) - C:\Program Files\IDA Professional 9.3\plugins\platforms\qwindows.dll (861,184 B, SHA-256 1eadc3b3...df2c81), AMD64 PE32+ GUI DLL, image base 0x180000000, entry 0x850e0, timestamp 2025-05-06 16:07:03 UTC, 7 sections incl. .qtmetad; imports 823 Qt6Gui + 486 Qt6Core (matches F663/F664). Exports: 2 only - qt_plugin_instance @0x180001b60, qt_plugin_query_metadata_v2 @0x180001c70; QWindows* classes are internal RTTI strings, not exports. Loader: statically imported by none of 271 PEs; runtime-loaded by Qt6Gui's QPlatformIntegrationFactory via Qt6Core QFactoryLoader, IID org.qt-project.Qt.QPA.QPlatformIntegrationFactoryInterface.5.3, class QWindowsIntegrationPlugin, key 'windows'; qt.conf sets Prefix = . Versions: RT_VERSION 6.8.2.0, .qtmetadata header 01 06 08 00, embedded PDB path says Qt\6.8.0. Evidence: ida-re/evidence/runtimes-w7-findings.md.
### F670. Remaining Qt plugin DLLs characterized (swarm runtimes-w10) - five DLLs, all x86-64, Qt 6.8.2.0, PE timestamp 2025-05-06, 2-export Qt plugin ABI, metadata decoded from .qtmetad CBOR: qgif (QGifPlugin, keys [gif], Qt6Gui 28/Qt6Core 34); qjpeg (QJpegPlugin, [jpg, jpeg, jfif], 47/107); qsvg (QSvgPlugin, [svg, svgz], Qt6Svg 7/Qt6Gui 40/Qt6Core 36); qmodernwindowsstyle (QModernWindowsStylePlugin, [windowsvista, windows11], Qt6Widgets 197/Qt6Gui 220/Qt6Core 108); qsvgicon (QSvgIconPlugin, [svg, svgz, svg.gz], Qt6Svg 8/Qt6Gui 37/Qt6Core 60). With F663-F670 the entire shipped Qt6 footprint (libraries + plugins) is characterized. Evidence: ida-re/evidence/runtimes-w10-findings.md, raw metadata in zerg-work/runtimes-w10/qt_plugins.json.
### F671. Python runtime characterized (swarm runtimes-w9) - NO python3*.dll exists in the IDA 9.3 install (271 PEs scanned recursively); only plugins\idapython3.dll: x64, 130,560 B, hash timestamp, 5 sections, no version resource; 86 exports, 25 PyW_* wrappers, NO core Py_* C API; imports ida.dll/KERNEL32/VC runtime only - no Python DLL. ida.dll and ida.exe export no Py* symbols either. 57 consumers import python3.dll (stable ABI, 4,809 symbols): 49 _ida_*.pyd, 6 PySide6, 2 shiboken6; ZERO import a versioned python3NN.dll. The install does not pin a Python version; shiboken6 declares 3.9-3.13 (max 3.13). On this machine CPython 3.13.17 resolves from %LOCALAPPDATA%\Programs\Python\Python313\ (python313.dll + python3.dll). Evidence: ida-re/evidence/runtimes-w9-findings.md.
### F672. _ida_*.pyd survey (swarm runtimes-w11) - all 49 modules are in python\lib-dynload (x64, one PyInit__ida_<module> export each); 42 also import idapython3.dll. Totals: 21,007,872 B (20.03 MiB), 1,783 ida.dll imports, 4,165 python3.dll imports; _ida_allins.pyd is the only zero-ida.dll module. Biggest ida.dll surface: _ida_typeinf.pyd (180) then _ida_bytes.pyd (173). PE timestamps are hash-derived (1972-2093) and reported as found. Evidence: ida-re/evidence/runtimes-w11-findings.md.
### F673. Processor callees and shipping check (swarm procs-body-w68) - nios2 SHIPS NOWHERE in IDA 9.3 (only the uimage loader's U-Boot arch table names Nios-II, id 15); j6800 lives in mc8.dll: FUN_130002610 (case 0x26, +/-8 operand slot via vtable +0x110, table 0x1300087b8); jc8051 lives in i51.dll: FUN_1300046d0 (segment creator - segm_desc fields, selector allocation, add_segm_ex); pdp11 FUN_130002d90 (trampoline to vtable +0x168) plus sibling FUN_1300023e0 (+0x110 dispatch); m65 FUN_130002040 (operand output; ash+4 flag bits 0x2/0x10/0x80, inf 0x2c bit 8 offset form); i51 FUN_130003650 (instruction-line printer; ash+0x28 text, +0x30, vtable +0x30/+0x58/+0x78/+0x98). All five chosen addresses had zero prior hits; no traps. Evidence: ida-re/evidence/procs-body-w68-findings.md.
### F674. Plugin DLL inventory (swarm runtimes-w12) - 51 plugin DLLs under plugins\ (non-recursive): ALL export exactly PLUGIN and import ida.dll (8-512 entries, 7,116 total). 50 of 51 names appear in this report; svdimport.dll is the only inventory-only one. PE timestamps span 1971-2098 (synthetic, not build dates). Evidence: ida-re/evidence/runtimes-w12-findings.md, raw data zerg-work/runtimes-w12/plugin-inventory.tsv.
### F675. Six deeper processor callees (swarm procs-body-w69) - java FUN_1300097b0 (0xd): conditional outctx print gated by module+0x18 flag bit 0, trap-free; dalvik FUN_130004050 (0x33): qstring vformat, stored length includes NUL, trap-free; wasm FUN_130009090 (0x35): opcode name from a 551-entry table into a qstring, trap-free; cli FUN_130001990 (0x2b): decodes and returns insn length only for opcode 0xb1, trap-free; script FUN_130002ca0 (init/term): extlang idcv call wrapper with interr(0xfd) + swi(3) when DAT_130008140 is null; ia FUN_130003460 (0xc): vtable+0x168(0xf,0,0) then vtable+0x98, trap-free. All addresses collision-checked (the script callee had only a call-site mention in w22). Evidence: ida-re/evidence/procs-body-w69-findings.md.
### F676. svdimport.dll characterized (swarm runtimes-w13) - 93,696 bytes (SHA-256 dbe1b2...5925), synthetic 2035 timestamp, 5 sections, no version resource. Single PLUGIN export at 0x180018010 is a plugin_t DATA DESCRIPTOR (v900, flags 0x108, init 0x180001010, name 'SVD file management', hotkey Ctrl+Shift+F11). 52 ida.dll imports - segment/name/data/comment/dirtree/file/JSON/HTTP families, no netnode or type APIs. Entry chain: init builds a 0x68-byte plugmod (vtable 0x180013650) whose run opens an 'Import SVD file' form and dispatches to a local CMSIS-SVD XML importer (creates the IOPORTS segment via FUN_180002710, materializes registers as named BYTE/WORD/DWORD data with RO/RW comments via FUN_180002f50) or a GitHub cmsis-svd-data browser that downloads .svd files via raw.githubusercontent.com and caches them under the user IDA dir. With this, EVERY plugin DLL in the product is characterized. Evidence: ida-re/evidence/runtimes-w13-findings.md.
### F677. ida32 vs ida64 round 104 (swarm ida32-w96) - eight exports (81 normalized diff lines): call_idc_func 0x100337eb0 vs 0x100345920, qopen 0x1003a8390 vs 0x1003b73c0, is_valid_utf8 0x1003a4060 vs 0x1003b3080 IDENTICAL; get_compiler_name 0x100233ad0 vs 0x10023ee80 effectively identical (table address only); set_immd (4), rangeset_t_has_common (26), get_arg_addrs (47 - loses only the is_64bit() branch, dead when sizeof(ea_t)==4) width-only; tag_advance (2) - scan bound 8 vs 0x10, address-width-derived, assembly-confirmed. UNIQUE TOTAL: 795 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w96-findings.md.
### F678. ida32 vs ida64 round 105 (swarm ida32-w97) - eight exports (148 normalized diff lines): qopen_shared and lex_get_token IDENTICAL (instruction streams match exactly); setup_selector (6), func_parent_iterator_set (10), find_defjump_from_table (57), gen_flow_graph (12), rangeset_t_next_range (43), idcv_num (20) width-only (ea/pointer width, the 0x668->0x5a8 kernel shift, struct field offsets and object sizes; control-flow fingerprints match). UNIQUE TOTAL: 803 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w97-findings.md.
### F679. Six deeper processor callees (swarm procs-body-w70) - st7 FUN_130002330 (0xd): address-name annotator, two colored formats (fully absent before); st20 FUN_130001700 (0x11): four-slot outctx finalizer with tail jump; st9 FUN_130005cf0 (0x12): register-name emitter with unchecked name-table index; z8 FUN_130002b90 (0xd): AS-name + unconditional 'end of file' via color-4 emitter; m740 FUN_130001010: main decoder - sub-decoder FUN_130001190 adds NEW trap interr(0x2729)+swi(3); m7700 FUN_130002b40 (0x11): two-flag prefix emitter. Three chosen addresses completely absent from the corpus; cross-DLL numeric-address collisions for st20/m740/m7700 noted in the evidence. Evidence: ida-re/evidence/procs-body-w70-findings.md.
### F680. ida32 vs ida64 round 106 (swarm ida32-w98) - eight exports (278 normalized diff lines): get_compiler_abbr IDENTICAL; get_enum_expr, get_enum_member_expr, get_group_selector, del_node_info, get_idasgn_qty, get_debug_names, get_auto_display width-only. Twin provenance checked against dll-decomp; capstone control-flow fingerprints checked. UNIQUE TOTAL: 811 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w98-findings.md.
### F681. Six deeper processor callees (swarm procs-body-w71) - st7 FUN_130001d90 (0x2b): decode probe, itype 0x29 gate, returns insn size; st20 FUN_130001460 (0x20): zero-run probe, eight get_word reads backwards from EA; st9 FUN_130004510 (0xb): ana core - descriptor-table flags, sreg 0x220/0x221 banking comments, switch-table recovery; z8 FUN_130003190 (5): ioport reload on the +0x80 object, 0x58-byte records; m740 FUN_130002590 (8): qstring assign helper shared with st7/st20/m7700; m7700 FUN_130002990 (0xc): device annotation (.MCU M37700/50 by mode) plus NEW trap interr(0x272d) with swi(3) fallback. All collision-checked. Evidence: ida-re/evidence/procs-body-w71-findings.md.
### F682. ida32 vs ida64 round 107 (swarm ida32-w99) - eight exports (623 raw / 461 normalized diff lines): copy_named_type IDENTICAL; auto_cancel, chunk_size, dbg_load_exceptions, dbg_save_exceptions, allocate_selector, del_sreg_range WIDTH-ONLY; auto_wait_range WIDTH-ONLY after adjudicating an inlining split (ida32 inlines the engine ida.dll keeps in FUN_1000eeda0, verified by decompiling the helper). UNIQUE TOTAL: 819 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w99-findings.md, diffs under zerg-work/ida32-w99/work/diffs/.
### F683. ida32 vs ida64 round 108 (swarm ida32-w100) - eight exports: append_to_flowchart 0x100240100 vs 0x10024b500 width-only (194 diff lines); calc_reference_data 0x1000c01f0 vs 0x1000c3c80 width-only (8); construct_macro 0x1000ba040 vs 0x1000bd6e0 width-only (75); create_outctx 0x1000ba080 vs 0x1000bd720 width-only (4); apply_startup_sig 0x10021e5b0 vs 0x1002299c0 width-only (12); capture_process_output 0x1003aa340 vs 0x1003b9360 label/address only (32 raw, 2 normalized); vshow_hex 0x1003bd1c0 vs 0x1003cc1d0 effectively identical (comment only, 2); set_bpt_ui_interface 0x100172a60 vs 0x100179e50 effectively identical (4 raw, 2 normalized). UNIQUE TOTAL: 827 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w100-findings.md.
### F684. Six deeper processor callees (swarm procs-body-w72) - st7 FUN_130002410 (case 0xc): outctx emit helper (+0x168(ctx,9,0,0) then tail call +0x98); st9 FUN_130006bb0 (case 8): callui(0x1e) dialog wrapper feeding the register-print-style at proc+0x1248; st20 FUN_130002f80 (0x5e): create_std_modmerge_handlers registration ('Processor specific', table 0x130009090) + TLS once-init; z8 FUN_130002630 (0x11): outctx separator helper over flag byte +0x131; m740 FUN_1300035b0 (case 8): callui(0x18,2) wrapper for the 'No devices defined' message; m7700 FUN_130003850 (case 4): callui(0x18,1) wrapper for the fM/fX help text. No new interr/swi traps. Evidence: ida-re/evidence/procs-body-w72-findings.md.
### F685. ida32 vs ida64 round 109 (swarm ida32-w101) - eight exports (564 raw / 278 normalized diff lines): eval_expr, extract_name, invoke_plugin width-only (pointer-sized args/fields, struct-layout shifts); find_plugin EQUIVALENT (De Morgan block reorder + ida64 inlining) - noted that ida32's non-exported helper has the trailing-'32' name match ida64 lacks (another instance of the F620 mechanism); gen_rand_buf, get_install_root, open_ids_file IDENTICAL; read_ids_file address-only. UNIQUE TOTAL: 835 ida32.dll exports directly compared; no new export-level logic difference, set stays at seven. Evidence: ida-re/evidence/ida32-w101-findings.md, diffs in zerg-work/ida32-w101.
### F686. Six fresh init-chain callees (swarm procs-body-w73) - st7 FUN_130001b50 and st20 FUN_130001450: case-0x37 BADADDR sentinel twins; st9 FUN_1300063b0: segment header printer with resolved ida.dll imports; z8 FUN_130003510 + 0x130004390: 0x58-record ioport vector teardown; m740 FUN_130003160: device config refresh; m7700 FUN_130002c10: operand dispatcher, documenting interr(0x272e) for the first time. All six addresses grep-screened against the report and every evidence file; four zero-hit, m740's only a w7 decompile artifact, m7700's only cross-DLL numeric collisions. Evidence: ida-re/evidence/procs-body-w73-findings.md, decompiles under zerg-work/procs-body-w73/decomp/.
### F687. ida32 vs ida64 round 110 (swarm ida32-w102) - eight exports: lex_define_macro IDENTICAL; create_tinfo, load_til, get_custom_data_types, is_dbgmem_valid, get_view_options, navstack_t_stack_jump (102 normalized lines, loop-shape codegen only, same semantics), set_array_parameters width-only. Addresses independently confirmed from both PE export tables. UNIQUE TOTAL: 843 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w102-findings.md, diffs in zerg-work/ida32-w102/diff-report-utf8.txt.
### F688. Six deeper procs callees (swarm procs-body-w74) - st7 FUN_130004084 (notify 0x60) and z8 FUN_130005004 (notify 0x60): IDENTICAL TLS once-init completion twins - counter 0x13000a108, SRW lock 0x13000a170, condvar 0x13000a168, TEB:0x58+__tls_index*8 dword +4; st9 FUN_130006bf0 (notify 4): callui(0x1c) dialog wrapper, result 1 gates the ioport reload; st20 FUN_1300016d0: op_t vtable +0x90 output dispenser (first undocumented function below case 0xd); m740 FUN_130001d90: operand printer in the case-0x13 record dispatcher (types 2/7; flags +0x20, disp +0x10, address = obj[0x1c]*0x10+disp via vtable +0x70, value type 0xa1/0x91); m7700 FUN_130004900 (notify 8): callui(0x18,2) wrapper for the 'No devices are defined in the configuration file %s' (m7700.cfg) message. All collision-checked against the report and 2,508 evidence files; no new interr/swi traps. Evidence: ida-re/evidence/procs-body-w74-findings.md.
### F689. ida32 vs ida64 round 111 (swarm ida32-w103) - eight exports: get_idcv_attr 0x1003385f0 vs 0x100346060 (90 raw / 0 norm) IDENTICAL; calc_retloc 0x100282d60 vs 0x10028ea40 (42/0) IDENTICAL; find_error (131/101), auto_unmark (178/176), get_predef_insn_cmt (170/158), next_not_tail (174/164), fc_calc_block_type (250/238), set_op_tinfo (51/29) width-only. Each name verified absent from a 1,075-name conservative token set; each twin matched at the ida.dll export address. UNIQUE TOTAL: 851 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w103-findings.md.
### F690. ida32 vs ida64 round 112 (swarm ida32-w104) - eight exports (105 normalized diff lines total): register_cfgopts IDENTICAL after normalization; hook_event_listener, get_strlist_item, find_reg_access, get_possible_item_varsize, set_debug_names, get_tinfo_by_flags, get_offset_expression width-only (kernel-global -0xc0 shift, 4- vs 8-byte ea_t/record fields, BADADDR sentinels, stack/loop codegen shape). Each name verified uncompared via a conservative token filter (1,114-name over-approximation of the 851-name list); ida64 decompiles match existing evidence exactly. UNIQUE TOTAL: 859 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w104-findings.md.
### F691. Six deeper procs callees (swarm procs-body-w75) - st7 0x1300040f0, m740 0x130003ac0 and st20 0x130003374: TLS once-init pair halves with lock/condvar/TLS offsets; st9 0x1300082e0: 'Processor specific' modmerge registration (zero corpus hits); z8 0x130002c10: 'end of %s' message emitter; m7700 0x130001010: opcode fetch/lookup step with insn +0x10/+0x18/+0x1a offsets. Each section records call-site case, behavior, offsets and trap paths - none contains interr/swi - plus an explicit collision check. Evidence: ida-re/evidence/procs-body-w75-findings.md.
### F692. ida32 vs ida64 round 113 (swarm ida32-w105) - eight exports (106 raw / 48 normalized diff lines): change_codepage and choose_ioport_device IDENTICAL after address normalization; calc_min_align, calc_def_align, declaration_compiler_t__parse_decl, eval_idc_expr, h2ti, read_regargs width-only. Selection verified (0 hits per name and per ida32 address across findings, report, board); ida.dll decompiles cross-check 7/8 at 0 residual (read_regargs renders func_0x0001003afc60 as qfree). UNIQUE TOTAL: 867 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w105-findings.md.
### F693. ida32 vs ida64 round 114 (swarm ida32-w106) - eight exports (131 raw / 85 normalized diff lines): next_addr, prev_addr, getn_fchunk, get_prev_fchunk, get_next_hidden_range, getn_hidden_range, hide_name, show_name - ALL WIDTH-ONLY after address normalization (ea_t parameters and sentinels, the recurring -0xc0 kernel-singleton shift, pointer-grown tree/object offsets, the ida64 is_cvt64 address-size guard in prev_addr, decompiler naming artifacts). Selection verified (0 hits per ida32 address); ida64 decompiles cross-check against dll-decomp twins at 0 residual (7/8) plus symbol-rendering-only residue (show_name). UNIQUE TOTAL: 875 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w106-findings.md.
### F694. ida32 vs ida64 round 115 (swarm ida32-w107) - eight exports (173 normalized diff lines total): check_for_table_jump, find_suspop, get_spoiled_reg, reanalyze_noret_flag, handle_fixups_in_macro, extract_module_from_archive, move_segm_strerror (identical after normalization), strdiff_t_serialize (address-comment only) - all width-only or identical. Names and ida32 addresses verified absent from the 115-round record. UNIQUE TOTAL: 883 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w107-findings.md.
### F695. Six deeper procs callees (swarm procs-body-w76) - st7 0x130004020, st20 0x130003310 and m740 0x1300039f0 are the undocumented MSVC __report_gsfailure template (cookie/exception-record block X, X+0x40, X+0x110, X+0x1b0; int 0x29 fast-fail or UnhandledExceptionFilter+TerminateProcess 0xc0000409); st9 documents the case-4 bank-split format predicate 0x130006cc0 and style persistence 0x130007f40 (netnode tag 0x41); z8 documents the default-arm INTMEM/RAM segment locator 0x130004740 (segment byte +0xb8, cache proc+0xe0); m7700 documents the case-0x60 TLS wait/publish pair 0x130004ef0/0x130004e84. Every address collision-screened (st20 0x130003310 zero hits; the rest at most a name-only mention). Evidence: ida-re/evidence/procs-body-w76-findings.md.
### F696. Trap-code synthesis (derived index over F1-F695, not new evidence) - 61 distinct interr codes are documented across this report, repeated for 0x206 (x4), 0x208 (x5), 0xa4d (x2), 0x2860 (x5) and 0x7797 (x2): 0xfd, 0x1d8, 0x206, 0x208, 0x222, 0x4a3, 0x4c9, 0x50a, 0x575, 0x57b, 0x5a2, 0x5a5, 0x5a6, 0x5f2, 0x5f4, 0x73f, 0x9e0, 0xa4d, 0xa8a, 0xadd, 0xb11, 0xc3a, 0xcb4, 0xcdf, 0xce1, 0xd05, 0x2728, 0x2729, 0x272d, 0x272e, 0x275d, 0x275e, 0x2761, 0x2764, 0x2765, 0x2770, 0x2771, 0x2772, 0x2773, 0x2792, 0x27b3, 0x27bb, 0x27c3, 0x27c7, 0x27dc, 0x27fe, 0x2846, 0x285f, 0x2860, 0x2861, 0x2862, 0x2877, 0x287f, 0x2883, 0x2885, 0x2889, 0x288b, 0x28f6, 0x7777, 0x7797, 0xc7fb, 0xcc9f. The processor band 0x27xx-0x28xx dominates (37 codes), including every code added in recent waves. Counts are report-text mentions, so they are a lower bound on occurrences per module.
### F697. ida32 vs ida64 round 116 (swarm ida32-w108) - eight exports (94 raw / 44 normalized diff lines): load_nonbinary_file, get_offset_expr, insn_add_off_drefs, gen_use_arg_tinfos, parse_decls_for_srclang, import_module, print_decls, make_name_user - ALL WIDTH-ONLY (kernel-struct offsets shift by the known -0xc0, ea_t params/slots widen). Each name verified against the compared record (name + decisive ida32-address check); all 8 ida.dll decompiles cross-checked at 0 residual lines. UNIQUE TOTAL: 891 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w108-findings.md.
### F698. ida32 vs ida64 round 117 (swarm ida32-w109) - eight exports: del_regvar 0x10024d160 vs 0x100258300, del_sourcefile 0x100079750 vs 0x10007bf60, del_til 0x100264f70 vs 0x100270a90, cleanup_name 0x100094280 vs 0x1000970f0, clear_strlist 0x1002db110 vs 0x1002e76d0, auto_is_ok 0x1000ecde0 vs 0x1000f1760, cancel_undo_point 0x100108930 vs 0x10010ea10 WIDTH-ONLY (2-32 extended diff lines: 0xc0 context shift, 4-byte ea_t field shifts); compile_idc_text 0x100345560 vs 0x100353010 IDENTICAL. clear_strlist's extra qword init disassembly-verified as range_t being 8 vs 16 bytes (2 x ea_t). UNIQUE TOTAL: 899 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w109-findings.md.
### F699. Six deeper procs callees with five NEW interr codes (swarm procs-body-w77) - st7 0x130001020, st9 0x130003ed0, st20 0x130001300, z8 0x130003540, m740 0x1300016c0, m7700 0x130001180: all real functions one level below documented case handlers, each with at most call-site-only prior mentions. NEW interr codes, confirmed absent from the corpus with positive controls: 0x275c (st9), 0x277e/0x2888 (st20), 0x2726 (m740), 0x272b (m7700). F696's trap-code index is therefore a lower bound (61 codes before these five). Evidence: ida-re/evidence/procs-body-w77-findings.md.
### F700. ida32 vs ida64 round 118 (swarm ida32-w110) - eight exports (273 normalized diff lines): append_notification_point 0x1000e10a0 vs 0x1000e4db0, create_multirange_qflow_chart 0x100240250 vs 0x10024b660, get_edm_by_tid 0x1001f6bc0 vs 0x100200330, patch_fixup_value 0x10009b0e0 vs 0x10009e120, create_std_modmerge_handlers 0x10012afb0 vs 0x100131830, dto_copy_from_inf 0x1001d9060 vs 0x1001e2370, get_next_fixup_ea 0x10009adc0 vs 0x10009ddf0 WIDTH-ONLY (residuals: context-pointer 0x5a8->0x668 shifts, ea_t struct offsets, shift masks 0x1f/0x3f, BADADDR 0xffffffff vs 0xffffffffffffffff); extract_insn_cmts_from_metadata 0x100383dc0 vs 0x100393570 IDENTICAL. Each name verified absent from the compared record (zero whole-token mentions in 115 ida32 findings files; zero ida32-address occurrences). UNIQUE TOTAL: 907 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w110-findings.md.
### F701. ida32 vs ida64 round 119 (swarm ida32-w111) - eight exports (58 std diff lines): get_dbctx_id, register_loc_converter, op_adds_xrefs, l_compare2, make_linput IDENTICAL; netnode_supset_idx8 (4), insn_add_dref (42), set_tinfo_attrs (4) WIDTH-ONLY (EA/pointer-width effects: context +0x5a8->+0x668, insn_t field shifts, size_t params). Names verified absent from the 907-export record by name and ida32 address. UNIQUE TOTAL: 915 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w111-findings.md.
### F702. Six second-level procs callees (swarm procs-body-w78) - st7 FUN_130001bd0: immediate-operand type marker (itypes 5-8, mask 0x22222202200000); st9 FUN_130004b70: SFR name resolver, page-dispatched via sreg 0x221; st20 FUN_130002ae0: ioport record-vector truncate/destroy (0x58-byte records); z8 FUN_130002120: operand applier with ERF_/R auto-naming; m740 FUN_130002b70 + FUN_1300032c0: 'area' memory-layout directive parser (cross-DLL collision with 78k0s noted); m7700 FUN_130002090: immediate-operand type marker (itypes 2/0x2d, mask 0x11111101100000). No new interr/swi codes; two /GS cookie sites, both the already-documented template. All six subjects collision-screened. Evidence: ida-re/evidence/procs-body-w78-findings.md.
### F703. ida32 vs ida64 round 120 (swarm ida32-w112) - eight exports (635 normalized diff lines): get_ids_string 0x101920f80 vs 0x101938ab0 IDENTICAL; realtoasc 0x1003ba8b0 vs 0x1003c98c0 width-only (50, global data addresses); format_c_number 0x1003ae170 vs 0x1003bd190 width-only (2); lexcompare_tinfo 0x1000de5c0 vs 0x1000e21e0 width-only (10); find_tinfo_udt_member 0x1000de0a0 vs 0x1000e1cc0 width-only (106); for_all_srclang_parsers 0x1002a8090 vs 0x1002b3c10 width-only (157, asm-confirmed call args); gen_fix_fixups 0x10009aaf0 vs 0x10009dc20 width-only (308, inlining adjudicated, asm-confirmed); zip_extract_archive_entry 0x1003bc800 vs 0x1003cb810 width-only (2). Names verified absent from the 915-export record by whole-token scan and ida32 address. UNIQUE TOTAL: 923 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w112-findings.md.
### F704. ida32 vs ida64 round 121 (swarm ida32-w113) - eight exports (94 normalized diff lines): get_cp_validity, get_dbctx_qty, get_error_string IDENTICAL; get_config_value (2), get_hidden_range_qty (2), get_debug_name_ea (16), del_aflags (26), get_default_reftype (48) width-only (context/struct offsets, EA/key width, BADADDR, stack-slot rendering, De Morgan inversion, CONCAT71 upper-bit junk with matching low-byte returns). Each name verified with zero mentions in the 121-round record. UNIQUE TOTAL: 931 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w113-findings.md.
### F705. Six second-level procs callees (swarm procs-body-w79) - st7 0x1300021c0: operand-name printer with remember_problem path; st9 0x130006070: SFR emitter + name cache at +0x1238; st20 0x1300011d0: 0x168-byte insn_t initializer; z8 0x130002880: callui 0x18/2 message wrapper; m740 0x130001970: vtable+0xa8 diagnostic forwarder; m7700 0x130002540: mask-driven register-list emitter. All parents verified as that module's documented bodies; no new traps (none of the bodies has interr/swi/cookie). Evidence: ida-re/evidence/procs-body-w79-findings.md.
### F706. ida32 vs ida64 round 122 (swarm ida32-w114) - eight exports (280 diff lines): num2str_uint64 identical after address normalization; ediv, bf_set_key, sha256_final identical; atob32 (150), term_plugins (8), parse_pretty_size (30), find_not_func (56, ea_t/BADADDR/stack slots) width/offset only. All eight pairs have identical decompiled line counts. UNIQUE TOTAL: 939 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w114-findings.md.
### F707. The last two unnamed DLLs identified (solo) - bochsrc.dll (13,824 B, x64, 5 sections) is the Bochs configuration loader: strings 'Bochs configuration file' and 'Failed to load Bochs debugger!', uses qfilesize, file2base, create_filename_cmt, vloader_failure. snes_spc.dll (12,288 B, x64, 5 sections) imports SNES-SPC700 Sound File Data: sets the spc700 processor, netnode '\$ spc700', prints 'You have just loaded a SNES SPC-700 sound file.', uses file2base, vloader_failure. With this, EVERY shipped DLL has at least a documented identity (name-level coverage 100%).
### F708. Six second-level procs callees (swarm procs-body-w80) - st7 0x130002790, st9 0x1300068e0, st20 0x1300016a0, z8 0x130001100, m740 0x1300021d0, m7700 0x130002e80: one per module, each with documented parent, behavior, offsets, trap paths and collision check. No new traps; two more cross-module shared templates found (st7/st9/m740 deleting destructors, st20/m740 message wrapper). Evidence: ida-re/evidence/procs-body-w80-findings.md.
### F709. ida32 vs ida64 round 123 (swarm ida32-w115) - eight exports (570 raw / 560 normalized / 550 width-unified / 103 structural diff lines): get_item_refinfo, get_refinfo_descs, get_last_hidden_range, get_sp_delta, is_basic_block_end, invalidate_dbgmem_contents, linearray_t_set_place, get_problem - ALL WIDTH-ONLY (kernel-struct -0xc0 shifts, pointer-sized fields e.g. refinfo_t 0x10->0x20, 0xffffffff vs 0xffffffffffffffff sentinels, 32-bit masks folded away in ida32). Provenance: fresh ida.dll decompiles identical to recorded evidence for all 8. UNIQUE TOTAL: 947 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w115-findings.md.
### F710. ida32 vs ida64 round 124 (swarm ida32-w116) - eight exports (235 raw / 197 width-unified / 147 canonical diff lines): find_defined 0x1001e4290 vs 0x1001ed9a0 (20), deref_idcv 0x1003383b0 vs 0x100345e20 (22, address-only), get_nlist_ea 0x100146740 vs 0x10014db90 (8), put_dbg_byte 0x1000bd320 vs 0x1000c0bc0 (4), del_refinfo 0x1000c0330 vs 0x1000c3de0 (28), get_prev_hidden_range 0x10007a050 vs 0x10007c920 (10), reorder_dummy_names 0x100095530 vs 0x100098430 (81), func_tail_iterator_set_ea 0x100218ac0 vs 0x100223ba0 (24) - ALL WIDTH-ONLY, provenance-checked against dll-decomp evidence. UNIQUE TOTAL: 955 ida32.dll exports directly compared (over half the table); logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w116-findings.md.
### F711. ida32 vs ida64 round 125 (swarm ida32-w117) - eight exports (62 normalized diff lines): get_basic_file_type 0x100252b10 vs 0x10025dfb0 and get_server_connection 0x10036dc80 vs 0x10037d2e0 IDENTICAL (comment-only diffs); get_std_dirtree (4), first_named_type (4), get_undo_state (4), get_vftable_ordinal (14), get_current_config (4), revert_ida_decisions (28) width-only (32- vs 64-bit EA/param fields, struct member shrink, -0xc0 kernel-global shift). UNIQUE TOTAL: 963 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w117-findings.md.
### F712. Six second-level procs callees (swarm procs-body-w81) - st7 0x1300037c0, st9 0x130006c40, st20 0x130001f00, z8 0x130003450, m740 0x130002650, m7700 0x130003240: documented with parents, behavior, offsets, trap paths and collision checks. No new interr/swi traps; shared templates noted. Evidence: ida-re/evidence/procs-body-w81-findings.md.
### F713. ida32 vs ida64 round 126 (swarm ida32-w118) - eight exports (96 normalized diff lines): get_utf8_char 0x1003a3ef0 vs 0x1003b2f10 and unpack_dw 0x1003a9040 vs 0x1003b8070 IDENTICAL code; skip_utf8 (8), bookmarks_t_find_index (32, EA-sized stack slots), search_path (6), get_special_folder (12), rangeset_t_prev_range (22, 8- vs 16-byte EA entries), navstack_t_set_current (12, kernel +0x5a8 vs +0x668) width-only. UNIQUE TOTAL: 971 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w118-findings.md.
### F714. Six second-level callees (swarm procs-body-w82) - st7 0x1300048e4, st20 0x130003bd4, z8 0x1300057e4, m740 0x1300042b4, m7700 0x130005664: the __report_gsfailure CORES (callees of documented cookie checkers; m7700's checker is called by the documented notifier) - int 0x29 fast-fail(2) or TerminateProcess(0xc0000409), with per-module record/context/descriptor offsets; st9 0x130004220: GCC switch recognizer called by documented FUN_130004980, trap-free. *Correction to F695*: F695's parent addresses actually resolve to __security_check_cookie, not to the gsfailure template itself. Collision checks: five addresses zero corpus hits; st9's four hits are call-site lines only. Evidence: ida-re/evidence/procs-body-w82-findings.md.
### F715. ida32 vs ida64 round 127 (swarm ida32-w119) - eight exports (299 normalized diff lines: 169 width-only, 130 address-only): http_request, init_plain_idati, get_tinfo_attr IDENTICAL (address-only); get_prev_fixup_ea, func_has_stkframe_hole, get_next_planned_ea, get_array_parameters, find_unknown width-only. UNIQUE TOTAL: 979 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w119-findings.md.
### F716. ida32 vs ida64 round 128 (swarm ida32-w120) - eight exports (489 normalized diff lines): check_spoiled_jpt, score_tinfo, append_abi_opts, get_custom_data_type_ids, invalidate_regfinder_cache, lex_print_token, tag_remove, display_gdl - five width-only, three identical (address-only). UNIQUE TOTAL: 987 ida32.dll exports directly compared (over 52% of the table); logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w120-findings.md.
### F717. ida32 vs ida64 round 129 (swarm ida32-w121) - eight exports (138 raw / 8 normalized diff lines): build_anon_type_name, get_tinfo_by_edm_name (+0x5a8 vs +0x668 kernel field), dstr_tinfo (+0x640 vs +0x700), set_dbg_pointer (+0x1f8 vs +0x250) WIDTH-ONLY (2 normalized lines each); get_merging_database_title, create_numbered_type_name, parse_json_file, bookmarks_t_get_dirtree_id IDENTICAL after address normalization. All 16 addresses confirmed against both PE export tables. UNIQUE TOTAL: 995 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w121-findings.md.
### F718. Six undocumented callees (swarm procs-body-w83) - st7 0x130004508: _onexit (via atexit 0x130004544, reached from F604's body); st20 0x1300037f8, z8 0x130005408, m740 0x130003ed8, m7700 0x130005288: the same CRT template with per-module table globals; st9 0x130009014: __report_gsfailure core behind cookie checker 0x1300087d0 (reached from F595's body), confirming w82's predicted X+0x130 record / X+0x1d0 context; noted adjacent interr(0x272f) in FUN_1300034f0 for a future wave. All six subject addresses have zero corpus hits. Evidence: ida-re/evidence/procs-body-w83-findings.md.
### F719. ida32 vs ida64 round 130 (swarm ida32-w122) - eight exports: dbg_save_manual_regions 0x1000bd130 vs 0x1000c09d0 width only (447 raw / 441 norm); dirtree_get_abspath_by_cursor 0x10032e260 vs 0x10033bbc0 width only (189/169); calc_number_of_children 0x1001e9900 vs 0x1001f3080 width only (60/10); is_valid_typename 0x100094f70 vs 0x100097e50 width only (62/2); vcred_init, make_script_ns, lex_undefine_macro, idcv_string IDENTICAL after address normalization (94/54/22/32 raw, 0 norm). UNIQUE TOTAL: 1,003 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w122-findings.md.
### F720. ida32 vs ida64 round 131 (swarm ida32-w123) - eight exports (1,003 raw / 761 normalized diff lines): parse_license_source_plugin_options, get_mac_addresses, expand_vault_cmdline_macros, prev_idcv_attr IDENTICAL after address normalization; reg_value_info_vals_union (413 norm), dirtree_bulk_remove (215), dbg_restore_manual_regions (129, is_cvt64 unpack guard), indexer_match_all (4) WIDTH-ONLY. 7/8 ida.dll decompiles match dll-decomp evidence at 0 residual (the 8th differs only by qfree symbol rendering). UNIQUE TOTAL: 1,011 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w123-findings.md.
### F721. ida32 vs ida64 round 132 (swarm ida32-w124) - eight exports (385 raw / 163 normalized diff lines): build_license_source_plugin_options, get_borrowed_license, parse_timestamp, parse_borrow_date, qcleanline, qstr2user IDENTICAL after address normalization (qstr2user residual is only WARNING-comment addresses at identical entry-relative offsets); rename_encoding (kernel field +0x558 vs +0x618), get_strid (int vs longlong, 8- vs 0x10-byte netnode EAs, is_cvt64 mask guard) WIDTH-ONLY. UNIQUE TOTAL: 1,019 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w124-findings.md.
### F722. Six deeper procs callees (swarm procs-body-w84) - st7: area-directive parser FUN_130003310 (0x4aa) + qstring helper FUN_130003900; st9: register/operand-type selector FUN_1300034f0 with interr(0x272f)+swi(3) (the F718 lead, now confirmed); st20: ioport sub-object teardown FUN_130001ac0 (init-installed +0x80 vtable); z8: area-directive parser FUN_130003ee0 (0x4aa, zero corpus hits, table-registered); m740: operand-format sub-decoder FUN_130001190 - interr(0x2729) reconfirmed; m7700: MCU register descriptor lookup FUN_130001880, adjacent FUN_1300010d0 adds NEW interr(0x272a). All six screened against the report and 3,088 evidence files. Evidence: ida-re/evidence/procs-body-w84-findings.md.
### F723. ida32 vs ida64 round 133 (swarm ida32-w125) - eight exports (376 raw / 200 normalized lines): rawcmt_to_tilcmt 0x100233cf0 vs 0x10023f0a0, for_all_extlangs 0x10033eeb0 vs 0x10034c910, process_zipfile 0x1003bc3e0 vs 0x1003cb3f0 IDENTICAL; gen_file (54), filter_tlc (2), del_tinfo_attr (4), create_moddata_merge_handler (4), find_reg_value (136, decode_insn arg proven same by disassembly) width-only. UNIQUE TOTAL: 1,027 ida32.dll exports directly compared; logic-differing set stays at seven. Evidence: ida-re/evidence/ida32-w125-findings.md.
### F724. Six second-level procs callees (swarm procs-body-w85) - st7 FUN_130001950: per-operand ref processor (interr 0x277f, NEW 0x288a); st9 FUN_130003970: insn_t constructor (0x168 bytes); st20 FUN_130003ca8: gsfailure context capture; z8 FUN_130002600: color-4 message emitter; m740 FUN_130001e70: operand printer (0x2727 reconfirmed); m7700 FUN_130002110: operand applier (NEW trap 0x272c). All six addresses have zero report hits and no section of their own in the 3,092-file evidence corpus; cross-DLL numeric collisions called out per section. Evidence: ida-re/evidence/procs-body-w85-findings.md.
