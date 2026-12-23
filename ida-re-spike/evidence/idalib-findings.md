# idalib.dll - findings (worker @idalib)

Target: `C:\Program Files\IDA Professional 9.3\idalib.dll`, 1,340,416 bytes (1.28 MB), PE32+ x86-64, image base `0x180000000`.
Method: pefile export/import enumeration; Ghidra 12.2 headless analysis in a private project at `C:\Users\palaa\code\zerg-work\idalib\proj` (post-script `ida-re/tools/ghidra-scripts/DecompileSelected.java`; decompiled output under `zerg-work/idalib/out` and `out2`).

## Export inventory (7 exports)

| Ord | VA | Name | Prefix |
|----:|----|------|--------|
| 1 | 0x1800c05a0 | close_database | close |
| 2 | 0x1800c05c0 | enable_console_messages | enable |
| 3 | 0x1800c05d0 | get_library_version | get |
| 4 | 0x1800c0680 | init_library | init |
| 5 | 0x1800c06b0 | make_signatures | make |
| 6 | 0x1800c06e0 | open_database | open |
| 7 | 0x1800c0c50 | set_screen_ea | set |

Counts by prefix: `close` 1, `enable` 1, `get` 1, `init` 1, `make` 1, `open` 1, `set` 1 (7 total; all in one contiguous .text slice 0xc05a0-0xc0c50). No C++-mangled exports, no data exports: this is a pure C ABI.

## Import profile

idalib.dll imports **762 functions from ida.dll** (ida.dll itself exports 1,897). It also imports from kernel32 (45), user32 (16), vcruntime140 (17), advapi32 (6), ole32/oleaut32 (3 each), shell32 (1) and the CRT API sets. The ida.dll imports cover the whole kernel surface: database lifecycle (`init_kernel`, `init_database`, `init_plugins`, `term_database`, `term_kernel`, `save_database`), netnodes, type system, segments, functions, qalloc/qstring/qvector, plugins (`find_plugin`, `run_plugin`, `invoke_plugin`, `get_plugin_options`), config (`read_config`, `get_config_value`), events, and undo. idalib is therefore a thin embeddable facade over the IDA kernel, not a reimplementation.

## Decompiled core exports

### init_library @ 0x1800c0680 - `init_library(int argc, char **argv)`
Tiny wrapper: zeroes two locals and calls the real initializer `FUN_1800c0080(argc, argv, &out1, &out2)`.
`FUN_1800c0080` (0x1800c0080) is the library bootstrap:
- lazy thread-local setup of two library-context objects (0x60-byte object via `FUN_1800a6bf0`; 0x198-byte object via `FUN_1800958d0`),
- `init_kernel(FUN_180071120, &...)` - kernel startup with an idalib callback,
- `init_plugins(0x80)` - loads the default (headless) plugin set,
- registration calls (`FUN_1800a3590`, `FUN_1800a79c0`),
- then calls `FUN_1800c0490(argc, argv, ...)` to parse the command line and optionally open a database; on failure logs `"Open database failed with result: %d\n"`,
- finally sets the global init flag `DAT_18013a5f0 = 0` (it starts as -1; `open_database` refuses to run while it is -1).

### open_database @ 0x1800c06e0 - `int open_database(const char *db_path, int run_auto_analysis, const char *cmdline, int *err)`
- Rejects calls before initialization: `"Error: open_database() can only be called after successfully initializing the IDA library. Call init_library() first.\n"`, returns -1.
- If `cmdline` is NULL/empty: sets `IDA_NO_HISTORY=1` and calls `FUN_1800c0490(2, {"idalib", db_path}, run_auto_analysis, err)` directly (kernel already up).
- Else: `parse_command_line(cmdline)`, builds argv as `{"idalib", <parsed args...>, db_path}`, re-runs the full bootstrap `FUN_1800c0080(argc, argv, ...)` (kernel reinitialization), then reads `get_plugin_options("idalib")`; if it contains `enable_history`, `IDA_NO_HISTORY` is set to "" (history on), otherwise "1" (history off); then opens via `FUN_1800c0490`.
- `FUN_1800c0490` (0x1800c0490) is the open engine: if `netnode_inited()` (a DB is already open) it errors `"Unable to open a new database because another is currently open. Please close %s before attempting to open a new one.\n"`; calls `init_database()`; checks `get_merge_state() & 4`; loads the DB (`FUN_18004d340`), `declare_ready_to_run()`; if `run_auto_analysis` is nonzero it runs `auto_wait()` and logs `"Auto analysis completed"` (or `"Auto analysis failed"` -> -1), otherwise logs `"Database initialized, you need to call auto_wait() for running auto analysis"`.

### close_database @ 0x1800c05a0 - `void close_database(char kill)`
If `kill == 0`, calls `set_database_flag(1, 1)` (flag index 1 = `DBFL_KILL` in the IDA SDK), then `term_database()`. It does not touch the kernel; the library stays initialized for a later `open_database`.

### get_library_version @ 0x1800c05d0 - `bool get_library_version(int *major, int *minor, int *patch)`
Fetches the IDA version string via `FUN_180012fb0` (lazy qstring, backed by `DAT_18013a888`), splits on '.', `atoi`s major/minor/patch. Returns 1 only if all three components parse; outputs are written only for components that exist.

### make_signatures @ 0x1800c06b0 - `void make_signatures(char arg)`
Looks up the `"makesig"` plugin (`find_plugin("makesig", 1)`) and runs it via `run_plugin(plugin, arg)` - programmatic access to the makesig plugin (FLIRT signature generation).

### enable_console_messages @ 0x1800c05c0 - `void enable_console_messages(bool on)`
Stores the argument in global `DAT_18013c328` (console message redirection switch).

### set_screen_ea @ 0x1800c0c50 - `void set_screen_ea(ea_t ea)`
Stores the argument in global `DAT_18013a5f8` (the library's current screen/display address).

## What idalib adds over ida.dll

ida.dll is the raw kernel (1,897 exports: all database, type, segment, netnode, plugin, qstring/qvector, config primitives). idalib.dll adds a **minimal 7-function embedding contract** for hosting IDA inside another process:
1. **Kernel lifecycle** - `init_library` performs what the GUI normally does (TLS context, `init_kernel`, `init_plugins(0x80)`, registration) and `close_database` tears a database down via `term_database`.
2. **Headless database open/close** - `open_database` handles argv construction (`"idalib"` program name), optional kernel reinitialization from a caller-supplied command line, `IDA_NO_HISTORY` policy (default off; opt-in via the `idalib` plugin option `enable_history`), single-database enforcement, and optional `auto_wait()` analysis.
3. **Minimal UI-free state hooks** - `set_screen_ea` and `enable_console_messages` replace what the GUI's view/console would set.
4. **Convenience bridges** - `get_library_version` (parses the IDA version string into ints) and `make_signatures` (drives the makesig plugin).

Supporting strings (VAs): `"idalib"`/`"enable_history"` @ 0x18010a480, `"Error: open_database() can only be called..."` @ 0x18010a4a0, `"Kernel reinitialization failed, error: %d.\n"` @ 0x18010a518, `"Unable to open a new database..."` @ 0x18010a2d0, `"1"` (IDA_NO_HISTORY default) @ 0x1800f0f7c.
