# ida-w7 - ida.dll export slice, lines 900-960: idadir and import_module

Worker ida-w7. Scope: lines 900-960 of `evidence/ida-dll-exports.txt` (`idadir` through
`insn_get_next_word`). Every other name in that range already has a decompile file in
`evidence/dll-decomp/` - the whole `idaplace_t__*` family, `idb_utf8`, `idbattrs_need_merging`,
the `idcv_*` value-type family, `idt_*`, `ieee2cpu`/`ieee_realcvt`, `indexer_*`,
`inform_idc_about_debthread`, `init_database`/`init_kernel`/`init_plain_idati`/`init_plugins`
and `insn_*` - so only the two names below lacked a dedicated analysis. `idadir` was mentioned
only in passing as a callee by other findings (F67's `<IDADIR>/license.txt` check and the
subdir search), never analyzed as an export.

## Method

1. `ida.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida-w7\ghidra-project` (project `ida-w7`) with `-noanalysis`
   and `GHIDRA_HEADLESS_MAXMEM=8G`.
2. One `-process` run with `DecompileSelected.java` decompiled the two exports by name; the raw C
   is in `C:\Users\palaa\code\zerg-work\ida-w7\decomp\`.
3. A second `-process` run decompiled the key callees into `C:\Users\palaa\code\zerg-work\ida-w7\decomp_helpers\`
   (`FUN_1003b8650`, `FUN_1003b3c20`, `FUN_10002b4d0`, `FUN_1015efaf0`, `FUN_100300150`).
4. Addresses are virtual addresses as used in the shared evidence corpus (PE image base
   `0x100000000`). `0x101fddb40` is the global current database context and `dbctx+0x668` is the
   `db_info` object (F33/F34 and the other ida.dll findings).

## Summary

| export | address |
|---|---|
| `idadir` | 0x1003b6980 |
| `import_module` | 0x100302b60 |

## idadir @ 0x1003b6980

Returns IDA's installation directory as a C string, lazily computed once and cached in the
static `char[0x104]` at `0x101fe63f0` under the process-wide environment critical section
`0x101fe6550` (the same mutex `qgetenv`/`qsetenv` use; locked by helper `FUN_1003b8650`, which
just calls `EnterCriticalSection` when the pointer is non-null, and released with
`qmutex_unlock`). On first use it reads the `IDADIR` environment variable (`qgetenv` with the
string at `0x101990c98`; the adjacent text warns "Environment variable IDADIR is defined, but
the directory..."); if set, that value is copied into the cache. Otherwise - and only when the
byte flag `0x101f6c590` (initialized to 1 in the DLL image, i.e. the "running as a DLL" build)
is set - it tries `GetModuleHandleW(L"ida")` (wide literal at `0x1019c7f60`) and takes that
module's file name; if the module is not found it falls back to `GetModuleFileNameW(NULL)`, the
host executable. The UTF-16 path is converted with `utf16_utf8`, copied with `qstrncpy`, and if
`qisdir` says it is not a directory `qdirname` strips the file name. When the caller passes a
non-empty `subdir`, it joins `cache + subdir` with `qmakepath` into a 0x104 stack buffer and
assigns it (length from `0x1015f0e20`, `FUN_10002b4d0` = `qvector_reserve` + memcpy + NUL
terminator) into the thread-local `qstring` obtained from `FUN_1003b3c20` (TLS array at
`gs:[0x58] + tls_index*8`, object at `+0x90`); the decompiled body is printed `void` because
the export has no prototype, but callers such as `get_install_root` (0x1003b6640) and
`get_ida_subdirs` (0x1003b6420) consume the returned `char *`. No `db_info` access at all. The
only trap path is the stack-cookie epilogue: the cookie from `0x101fb7140` is checked by
`FUN_1015efaf0`, which on mismatch sets STATUS_STACK_BUFFER_OVERRUN (0xC0000409) globals and
may `__fastfail(2)` via `IsProcessorFeaturePresent(0x17)`/`swi(0x29)`.

## import_module @ 0x100302b60

A five-argument exported wrapper that forwards unchanged to the IDS/TIL module import worker
`FUN_100300150`, passing the process-wide current database context `0x101fddb40` as its first
argument (the same context `switch_dbctx` swaps, F48/F...). The worker derives
`db_info = *(dbctx+0x668)` and operates on the IDS-module netnode embedded in it at
`db_info+0x738` (`puVar1+0xe7` with 8-byte elements; the same node `load_ids_module` uses and
F71 documents). Depending on the arguments it either takes the special `arg4 == -1` branch
(netnode lookup `func_100363990` with tag 0x41, `FUN_1001dea50(dbctx, 0x5e, name)`, then
`func_1003639d0(db_info+0x738, dbctx, -2, ...)`) or validates a name pointer resolved by
`FUN_100074370(db_info, name)` against a 16-byte [start,end) range read from the root netnode
handle `*db_info` with tag `0x1a` (`FUN_1001da150`), then opens the type library for the module:
it copies the path argument into a 0x104 buffer (`qstrncpy`, `strrpl('/' -> '\\')`), fills an
`idt_open` descriptor with the path, `get_idp_name` processor name, flags and a callback table
(`FUN_1003000f0`), and on failure repeatedly truncates the path at the last backslash and
retries the parent directory. On success it applies the library through `FUN_1002ffe10(dbctx,
&callbacks, arg2)` (callback `FUN_1003022d0`), prints `"ids/idsnames: %s autoloads %s.til\n"`
(format at `0x1019bb6f8`, via `FUN_10004bc80`) for each loaded TIL and calls `add_til(name, 2)`,
then commits the netnode bookkeeping: `FUN_100301f70(db_info+0x738, dbctx, -2)` for the
provisional case or `FUN_100300dd0(db_info, index)` plus `FUN_100111790(3, 1, index)` for a real
index, before freeing the vector of TIL names. `import_module` itself has no `db_info` access
and no trap path; the worker traps with `interr(0x1d8)` followed by `swi(3)` when the resolved
pointer falls outside that netnode range (straight `swi(3)` when the `under_debugger` global is
set), and both functions are stack-cookie protected (`FUN_1015efaf0`, cookie `0x101fb7140`,
0xC0000409 on mismatch).

## Evidence files

- `C:\Users\palaa\code\zerg-work\ida-w7\decomp\dll_idadir_1003b6980.c`
- `C:\Users\palaa\code\zerg-work\ida-w7\decomp\dll_import_module_100302b60.c`
- `C:\Users\palaa\code\zerg-work\ida-w7\decomp_helpers\dll_0x100300150_100300150.c`
- `C:\Users\palaa\code\zerg-work\ida-w7\decomp_helpers\dll_0x1003b8650_1003b8650.c`
- `C:\Users\palaa\code\zerg-work\ida-w7\decomp_helpers\dll_0x1003b3c20_1003b3c20.c`
- `C:\Users\palaa\code\zerg-work\ida-w7\decomp_helpers\dll_0x10002b4d0_10002b4d0.c`
- `C:\Users\palaa\code\zerg-work\ida-w7\decomp_helpers\dll_0x1015efaf0_1015efaf0.c`
