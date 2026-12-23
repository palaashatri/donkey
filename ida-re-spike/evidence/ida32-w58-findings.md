# ida32-w58 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w58 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w58/ghidra` (`ida32w58`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w58/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w58/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000`.

Selection: I intersected the 1,896 names in `ida32-dll-exports.txt` with the ida.dll twins that have
`dll-decomp` evidence, then removed every name mentioned as an exact token in any of the 61
`ida32*finding*.md` files (the already-compared list) and every name whose recorded twin address is
cited there (ICF-alias guard). All eight chosen names are also absent from any ida32 context in the
report (0 of their report mentions reference an ida32 comparison). All eight are clear of the
483-export compared list.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >=
0x100000000, canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`,
`code_r0x`, `func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of
the un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, `CONCAT`, `& 0xffffffff`). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| load_core_module | 0x1002eff70 | 0x1002fc610 | 8 | 0 | 0 | IDENTICAL |
| get_plugins | 0x100114f10 | 0x10011b0f0 | 18 | 8 | 8 | WIDTH-ONLY |
| get_debugger_plugins | 0x100114e60 | 0x10011b040 | 18 | 2 | 2 | WIDTH-ONLY |
| compare_tinfo | 0x1000dda60 | 0x1000e1680 | 10 | 4 | 4 | WIDTH-ONLY |
| verify_tinfo | 0x1000df8c0 | 0x1000e3530 | 16 | 2 | 2 | WIDTH-ONLY |
| merge_handler_init | 0x100123220 | 0x100129720 | 2 | 0 | 0 | IDENTICAL |
| get_compilers | 0x100233b20 | 0x10023eed0 | 14 | 0 | 0 | IDENTICAL |
| reload_file | 0x100253d90 | 0x10025f210 | 36 | 8 | 8 | WIDTH-ONLY |

Totals: 122 raw diff lines, 24 after address normalization, 24 after width unification.
No new logic difference. Running total: 483 + 8 = 491 unique ida32.dll core exports compared; the
six-export logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name) is unchanged.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_load_core_module_1002fc610.c`, `dll_get_plugins_10011b0f0.c`,
`dll_get_debugger_plugins_10011b040.c`, `dll_compare_tinfo_1000e1680.c`,
`dll_verify_tinfo_1000e3530.c`, `dll_merge_handler_init_100129720.c`,
`dll_get_compilers_10023eed0.c`, `dll_reload_file_10025f210.c`.
Canonical cross-check: my fresh ida.dll decompiles are body-identical to the recorded evidence
files for seven of the eight (0 differing lines). reload_file differs only in symbol naming: the
evidence file renders three calls as `qfree(...)`, my decompile as `func_0x0001003afc60(...)`, the
same call target (qfree @ 0x1003afc60 in ida.dll) - no code difference.

## Per-function notes

### load_core_module (ida32 0x1002eff70 vs ida 0x1002fc610) - IDENTICAL
0 changed lines after address normalization (8 raw lines are callee/global addresses and the plate
comment). Same shape: call the core-init helper, return 1 on 0, else on positive result format a
9-byte string and dispatch through the module loader with `param_2`; return `result & 0xffffff00`.

### get_plugins (ida32 0x100114f10 vs ida 0x10011b0f0) - WIDTH-ONLY
8 diffA lines, all struct/global offsets: kernel core base 0x5a8 -> 0x668 is not involved here;
the plugin-list pointer lives at core+0x5f0 -> core+0x6b0 (read twice), and the cached
pointer global 0x101fc2d60 -> 0x101fddc50. Same fast path (if initialized and list non-null take
list+8), same mutex lock/unlock fallback around the cached value.

### get_debugger_plugins (ida32 0x100114e60 vs ida 0x10011b040) - WIDTH-ONLY
2 diffA lines: plugin-list pointer at core+0x5f0 -> core+0x6b0. Same init check, same fallback to
the static 0x101fddc58/0x101fddc68 pair (ida32-side mirrors at its own globals), same iteration
over debugger plugin records.

### compare_tinfo (ida32 0x1000dda60 vs ida 0x1000e1680) - WIDTH-ONLY
4 diffA lines: kernel core base 0x5a8 -> 0x668 and the tinfo-manager virtual slot +0x640 -> +0x700
(wider members ahead of it). Same stack `qvector`-style argument block (0x28-byte allocation,
self-linked sentinel, 0x101 tag) passed with the same three parameters to the same virtual method,
same cleanup call.

### verify_tinfo (ida32 0x1000df8c0 vs ida 0x1000e3530) - WIDTH-ONLY
2 diffA lines: tinfo-manager pointer at core+0x640 -> core+0x700. Same small-ordinal fast path,
same `get_udm`-style lookup with 0x44/0x70 flag test and 0x100 bound, same member scan.

### merge_handler_init (ida32 0x100123220 vs ida 0x100129720) - IDENTICAL
Only the plate comment differs (2 raw lines). Same loop: walk the handler-count int at
`param_1+8`+0x1c, call the `param_2` factory for each 4-byte id at +0x10, store into the array at
`param_1+0x38`, zero `+0x48`, write the ordinal to `+0xc`.

### get_compilers (ida32 0x100233b20 vs ida 0x10023eed0) - IDENTICAL
14 raw lines are global/callee addresses only (0 global table pointer, 3 callees). Same 166-line
body: compiler descriptor table walk with name/abbr accessors and teardown.

### reload_file (ida32 0x100253d90 vs ida 0x10025f210) - WIDTH-ONLY
8 diffA lines: kernel core base 0x5c0 -> 0x680, stack-cookie global 0x101f9c240 -> 0x101fb7140,
and the `*(*plVar + base) + field` chain 0x5a8/0x848 -> 0x668/0x910 (kernel object base shift plus
one wider member, +0xc8). Same `getinf(5)` gate, same `open_linput` path, same 0x200 flag store
and test, same 0x400 buffer formatting, same cookie-protected epilogue.
