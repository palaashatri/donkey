# libsrest - findings (worker @libsrest)

Targets (4 DLLs in `C:\Program Files\IDA Professional 9.3\`):
`idalib32.dll` (1,338,880 B), `libdwarf.dll` (629,248 B), `libSwiftDemangle.dll` (423,424 B), `librustdemangle.dll` (30,208 B).

Method: pefile export/import enumeration (`zerg-work/libsrest/enum_exports.py` -> `exports.json`); Ghidra 12.2 headless in a private project `C:\Users\palaa\code\zerg-work\libsrest\proj` (post-script `ida-re/tools/ghidra-scripts/DecompileSelected.java`, decompiled output under `zerg-work/libsrest/out`). All four images are PE32+ x86-64, image base `0x180000000`.

---

## 1. idalib32.dll - 7 exports (embedding facade, same contract as F121 idalib)

PE name `idalib32.dll`. Pure C ABI, no mangled or data exports. Imports **761 functions from ida32.dll** (the ida32 kernel surface), plus KERNEL32 (45), USER32 (16), VCRUNTIME140 (17), ADVAPI32 (6), ole32/oleaut32 (3 each), SHELL32 (1), MSVCP140 (1), VCRUNTIME140_1 (1) and the CRT API sets. It is the exact 7-function contract of idalib.dll (F121), linked against `ida32.dll` instead of `ida.dll` (762 imports there); both `ida.dll` and `ida32.dll` are themselves AMD64 images, so the "32" suffix distinguishes the kernel edition, not the process bitness.

| Ord | VA | Name |
|----:|----|------|
| 1 | 0x1800bf650 | close_database |
| 2 | 0x1800bf670 | enable_console_messages |
| 3 | 0x1800bf680 | get_library_version |
| 4 | 0x1800bf730 | init_library |
| 5 | 0x1800bf760 | make_signatures |
| 6 | 0x1800bf790 | open_database |
| 7 | 0x1800bfd00 | set_screen_ea |

Counts by prefix: close 1, enable 1, get 1, init 1, make 1, open 1, set 1. All in one contiguous slice 0xbf650-0xbfd00 (idalib's was 0xc05a0-0xc0c50).

### Decompiled core exports

- **init_library @ 0x1800bf730** - `void init_library(uint argc, undefined8 argv)`: zeroes two locals and calls the bootstrap `FUN_1800bf130(argc, argv, &local_res18, &local_res20)` - the same shape as idalib's `FUN_1800c0080(argc, argv, &out1, &out2)` (kernel init + plugin init + command-line handling).
- **open_database @ 0x1800bf790** - `(char *db_path, ulonglong run_auto_analysis, char *cmdline, uint *err)`:
  - if the global init flag `DAT_18013962c == -1`: logs `"Error: open_database() can only be called after successfully initializing the IDA library. Call init_library() first.\n"` and returns -1;
  - empty `cmdline`: `qsetenv("IDA_NO_HISTORY", "1")`, argv = {"idalib", db_path}, calls the open engine `FUN_1800bf540(2, argv, run, err)` (idalib: `FUN_1800c0490`);
  - non-empty `cmdline`: `parse_command_line`, argv = {"idalib", <parsed args>, db_path}, re-runs bootstrap `FUN_1800bf130`, then `get_plugin_options("idalib")` + `strstr(..., "enable_history")` decides `IDA_NO_HISTORY` ("" if enabled, "1" otherwise), then `FUN_1800bf540`; on bootstrap failure logs `"Kernel reinitialization failed, error: %d.\n"`.
  - Verified string data: `DAT_1800eff7c` = `"1"` (default IDA_NO_HISTORY), `DAT_1800ef46b` = `""` (history on), `s_idalib_180109440` = `"idalib"` (argv[0]).
- **close_database @ 0x1800bf650** - `void close_database(char kill)`: if `kill == 0`, `set_database_flag(1, 1)` (DBFL_KILL), then `term_database()`; the kernel stays initialized.
- **get_library_version @ 0x1800bf680** - `ulonglong get_library_version(int *major, int *minor, int *patch)`: fetches the IDA version string via `FUN_180012f70` (qstring pair), `strchr('.')` + `atoi` for each component; returns 1 only when the patch component exists and is non-empty, writing each output only for components present.

What it provides: the minimal headless embedding contract for hosting the IDA kernel inside another process - kernel lifecycle (init_library / close_database), database open with history policy and optional auto analysis (open_database), version query, makesig bridge, and the two UI-free state hooks (set_screen_ea, enable_console_messages) - i.e. F121's facade in its ida32-kernel edition.

---

## 2. libdwarf.dll - 345 exports (libdwarf consumer API)

PE name `LIBDWARF.dll`. Every export is `dwarf_*` (345/345) - the classic libdwarf C consumer API: init/finish (`dwarf_init_b`, `dwarf_finish`), DIE/attribute traversal (`dwarf_attr`, `dwarf_diename`, `dwarf_siblingof_b`, `dwarf_offdie_b`, `dwarf_next_cu_header_d`), form decoding (`dwarf_formstring`, ...), error handling (`dwarf_errmsg`), plus DWARF5 index tables, line tables, frame info, macro info, etc. Imports are only KERNEL32 (15) and the CRT API sets - it is fully self-contained (no IDA dependency), a general-purpose DWARF debug-info reader.

### Decompiled core exports

- **dwarf_init_b @ 0x18001ec70** - `(int fd, uint flags, ..., Dwarf_Debug *dbg, Dwarf_Error *err)`: null-checks the output handle (error code 0x1d1), probes the object kind via `FUN_18003c6f0`, dispatches on the probe result (kind 1 -> ELF-ish path `FUN_180010b70`, 3 -> `FUN_18003dd70`, 2/5 -> `FUN_180032090`), and on success registers the debuglink search path `"/usr/lib/debug"` through the `dwarf_add_debuglink_global_path` pointer.
- **dwarf_attr @ 0x180043a00** - `(Dwarf_Die *die, short attrnum, Dwarf_Attribute **out, Dwarf_Error *err)`: validates the Dwarf_Debug magic `0xebfdebfd` (`"DW_DLE_DBG_NULL ..."`), decodes the abbrev entry for the DIE (`FUN_18004d1a0`), scans the attribute list (`FUN_180042dd0`), allocates a 0x50-byte Dwarf_Attribute (`FUN_180002820`), fills attr number/form/form-class/cu context/value and links it to the DIE; error strings `"DW_DLE_ALLOC_FAIL allocating a single Dwarf_Attribute in function dwarf_attr()."`.
- **dwarf_formstring @ 0x1800153e0** - `(Dwarf_Attribute *attr, Dwarf_... , Dwarf_Error *err)`: validates the attribute's Dwarf_Debug magic and that attribute and cu_context share the same Dwarf_Debug, then switches on the form: DW_FORM_string (0x8) reads inline, strp forms (0xe/0x1f/0x26/0x27/0x28) index the string section, strp_sup/GNU_strp_alt (0x1f02/0x1f21) go through the supplementary/tied-file object, with bounds checks against the section end (`"DW_DLE_READ_LITTLEENDIAN_ERROR Read would end past the end of section"`) and the tied-file fallbacks `"<DW_FORM_strp_sup-no-tied-file>"` / `"<DW_FORM_GNU_strp_alt-no-tied-file>"`.

What it provides: a self-contained DWARF debug-information reader (used by IDA to parse DWARF symbols), driven entirely by the caller; not an IDA facade.

---

## 3. libSwiftDemangle.dll - 5 exports (Swift demangler)

PE name `libSwiftDemangle.dll`. Imports only KERNEL32 (73) - self-contained Swift demangler with a C ABI.

| Ord | VA | Name |
|----:|----|------|
| 1 | 0x180001000 | fnd_get_demangled_name |
| 2 | 0x180001000 | swift_demangle_getDemangledName |
| 3 | 0x180001410 | swift_demangle_getModuleName |
| 4 | 0x1800012e0 | swift_demangle_getSimplifiedDemangledName |
| 5 | 0x180001540 | swift_demangle_hasSwiftCallingConvention |

Ord 1 and ord 2 are an alias pair at the same entry `0x180001000`.

### Decompiled core exports

- **swift_demangle_getDemangledName @ 0x180001000** (resolved symbol `fnd_get_demangled_name`) - `(short *mangled, char *out, size_t outLen)`: builds two std::function-style option structs on the stack (`_Func_impl_no_alloc<...basic_string<char>...>::vftable`, callback `FUN_180024450`), then calls the core demangler `FUN_180001120(mangled, out, outLen, &demangleOptions)`; destroys the std::function after the call.
- **swift_demangle_getSimplifiedDemangledName @ 0x1800012e0** - same wrapper shape, different options bitfield (`local_80 = 0x101`, simplification flags set), calling the same core `FUN_180001120`.
- **swift_demangle_getModuleName @ 0x180001410** - `(char *mangled, char *out, size_t outLen)`: demangles via `FUN_180023f30`, then `strncpy(out, moduleName, outLen)` and forces `out[outLen-1] = 0`; frees the temp std::string (small-string 0xf threshold, freeing through `thunk_FUN_180042078`).

What it provides: the four Swift demangling entry points IDA uses - full demangled name, simplified name, module name, and a Swift-calling-convention predicate - all thin C wrappers over a C++ demangler core.

---

## 4. librustdemangle.dll - 1 export (Rust demangler)

File `librustdemangle.dll`; the PE internal name is **`libiberty.dll`**. Imports KERNEL32 (15), VCRUNTIME140 (4) and the CRT API sets. Single export:

| Ord | VA | Name |
|----:|----|------|
| 1 | 0x180005340 | rust_demangle_callback |

### Decompiled core export

- **rust_demangle_callback @ 0x180005340** - `bool rust_demangle_callback(char *mangled, uint flags, void (*callback)(...), void *ctx)`: accepts Rust **v0** names (`_R` prefix, first char validated against the charset table `DAT_180007300` bit 0x80) and **legacy** names (`_ZN...E`; here `local_64 = -1` mode), scans the symbol against the same charset table while counting length, then:
  - legacy path: requires the trailing `E` and a final `"17h"` + 16-hex-digit hash component (length >= 0x14; the 16 hash digits are folded into a bitmask that must have >4 bits set), then iterates path components via the parser `FUN_1800048f0` and emits them through `FUN_180004be0` / the caller callback `local_80`;
  - v0 path: when the flag `(flags >> 3) & 1` is clear it excludes the 19-byte crate-hash suffix from the parse length (`local_90 -= 0x13`), parses elements with `FUN_1800048f0`, emits `"."` between elements via the callback (`(*callback)(&DAT_1800071a0, 2, ctx)`), and returns success only if no parse error and the whole input was consumed.
  - `flags & 0x40000` is recorded into `local_60` (set to -1); the decompiled body does not consume it.

What it provides: a callback-based Rust symbol demangler (both legacy and v0 schemes) - the demangler entry point IDA uses for Rust binaries; the callback design lets the caller stream the demangled name without allocating a result buffer.

---

## Summary

| DLL | Exports | Core API decompiled | Provides |
|-----|--------:|---------------------|----------|
| idalib32.dll | 7 | init_library, open_database, close_database, get_library_version | headless IDA-kernel embedding facade over ida32.dll (F121 contract) |
| libdwarf.dll | 345 | dwarf_init_b, dwarf_attr, dwarf_formstring | self-contained DWARF debug-info consumer API |
| libSwiftDemangle.dll | 5 | getDemangledName, getSimplifiedDemangledName, getModuleName | Swift demangler (4 entry points, 1 alias pair) |
| librustdemangle.dll | 1 | rust_demangle_callback | callback-based Rust demangler (legacy + v0) |
