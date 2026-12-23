# hexarc / hexrv / hexv850 - PLUGIN descriptor, init chain and license gate

Worker: @hexmods (swarm `zerg-20261222060908`), wave 2.
Date: 2026-12-22. Scope: `C:\Program Files\IDA Professional 9.3\plugins\hexarc.dll`, `hexrv.dll`, `hexv850.dll`; `hexx64.dll` only as the reference for the normalized gate compare.
Method: private Ghidra 12.2 project (my own, `C:\Users\palaa\code\zerg-work\hexmods\ghidra-project`) via `analyzeHeadless.bat`, `JAVA_HOME=C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`, decompiled with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Descriptor qwords also cross-checked with `ida-re\tools\dump_plugin_struct2.py` + `pefile` (raw PE image, independent of Ghidra). Decompiled bodies and the compare script are kept in `zerg-work\hexmods\` (`decomp\`, `compare_gates.py`, `normalized_gates.txt`).

Inputs (SHA-256 not needed for identity; file names + sizes):
- hexarc.dll 3,414,528 bytes
- hexrv.dll 3,423,744 bytes
- hexv850.dll 3,428,864 bytes
- hexx64.dll 3,557,376 bytes (reference)

## 1. PLUGIN descriptor (all four exports have identical layout)

`PLUGIN` export VAs: hexarc `0x180328300`, hexrv `0x18032a300`, hexv850 `0x18032c300`, hexx64 `0x180349300` (image base `0x180000000`).

Interpretation of the observed fields:
- qword 0 = `0x0000010000000384`: packed low dword `0x384` = plugin version 900, high dword `0x1` = flags (same packing convention as the gdb_user descriptor, where the flags dword was 0x130).
- qword 1 = `init` function pointer (the only per-DLL code pointer in the descriptor).
- qwords 2-3 = 0.
- qword 4 = comment `"This is a decompilation plugin."`, qword 6 = name `"Hex-Rays Decompiler"`; qwords 5 and 7 point to empty strings in .rdata.
- qwords 8-11 = inline, non-pointer string `"HEXRAYS_VERSION9.3.0.260213"` (27 chars + NUL, exactly 4 qwords). The gate uses this symbol + 0xf, i.e. the `"9.3.0.260213"` part.
- qwords 12+ = array of (section-name pointer, attributes) pairs: `"ROM"` 1, `".text"` 1, `".rdata"` 1, `".got"` 2, `".got2"` 3, `".got.plt"` 3, `".plt"` 2, `".rodata"` 1, `".data.rel.ro"` 3, `".lit4"` 0xffffffff, `".lit8"` 0xffffffff, `"__text"` 1, `"__const"` 1, `"__const_coal"` 1. These are the ELF/Mach-O style section names the decompiler loader knows about, with attribute flags.

Full descriptor qwords (40 qwords each = 0x140 bytes; identical except pointer fields):

| idx | hexarc @0x180328300 | hexrv @0x18032a300 | hexv850 @0x18032c300 | hexx64 @0x180349300 (ref) |
|----:|---------------------|--------------------|----------------------|--------------------------|
| 0 | 0x10000000384 | 0x10000000384 | 0x10000000384 | 0x10000000384 |
| 1 | 0x1802239a0 (init) | 0x180223f80 (init) | 0x1802239d0 (init) | 0x180225560 (init) |
| 2 | 0 | 0 | 0 | 0 |
| 3 | 0 | 0 | 0 | 0 |
| 4 | 0x1802c9f08 "This is a decompilation plugin." | 0x1802caf08 | 0x1802ccf28 | 0x1802e50f8 |
| 5 | 0x1802c9f28 | 0x1802caf28 | 0x1802ccf48 | 0x1802e5118 |
| 6 | 0x1802c9f30 "Hex-Rays Decompiler" | 0x1802caf30 | 0x1802ccf50 | 0x1802e5120 |
| 7 | 0x1802c9f44 | 0x1802caf44 | 0x1802ccf64 | 0x1802e5134 |
| 8 | "HEXRAYS_" (0x5f53594152584548) | same | same | same |
| 9 | "VERSION9" (0x394e4f4953524556) | same | same | same |
| 10 | ".3.0.260" (0x3036322e302e332e) | same | same | same |
| 11 | "213" (0x333132) | same | same | same |
| 12 | 0x1802c9c0c "ROM" | 0x1802cac0c | 0x1802ccc2c | 0x1802e4dfc |
| 13 | 1 | 1 | 1 | 1 |
| 14 | 0x1802c9c10 ".text" | 0x1802cac10 | 0x1802ccc30 | 0x1802e4e00 |
| 15 | 1 | 1 | 1 | 1 |
| 16 | 0x1802c9c18 ".rdata" | 0x1802cac18 | 0x1802ccc38 | 0x1802e4e08 |
| 17 | 1 | 1 | 1 | 1 |
| 18 | 0x1802c9c20 ".got" | 0x1802cac20 | 0x1802ccc40 | 0x1802e4e10 |
| 19 | 2 | 2 | 2 | 2 |
| 20 | 0x1802c9c28 ".got2" | 0x1802cac28 | 0x1802ccc48 | 0x1802e4e18 |
| 21 | 3 | 3 | 3 | 3 |
| 22 | 0x1802c9c30 ".got.plt" | 0x1802cac30 | 0x1802ccc50 | 0x1802e4e20 |
| 23 | 3 | 3 | 3 | 3 |
| 24 | 0x1802c9c3c ".plt" | 0x1802cac3c | 0x1802ccc5c | 0x1802e4e2c |
| 25 | 2 | 2 | 2 | 2 |
| 26 | 0x1802c9c48 ".rodata" | 0x1802cac48 | 0x1802ccc68 | 0x1802e4e38 |
| 27 | 1 | 1 | 1 | 1 |
| 28 | 0x1802c9c50 ".data.rel.ro" | 0x1802cac50 | 0x1802ccc70 | 0x1802e4e40 |
| 29 | 3 | 3 | 3 | 3 |
| 30 | 0x1802c9c60 ".lit4" | 0x1802cac60 | 0x1802ccc80 | 0x1802e4e50 |
| 31 | 0xffffffff | 0xffffffff | 0xffffffff | 0xffffffff |
| 32 | 0x1802c9c68 ".lit8" | 0x1802cac68 | 0x1802ccc88 | 0x1802e4e58 |
| 33 | 0xffffffff | 0xffffffff | 0xffffffff | 0xffffffff |
| 34 | 0x1802c9c70 "__text" | 0x1802cac70 | 0x1802ccc90 | 0x1802e4e60 |
| 35 | 1 | 1 | 1 | 1 |
| 36 | 0x1802c9c78 "__const" | 0x1802cac78 | 0x1802ccc98 | 0x1802e4e68 |
| 37 | 1 | 1 | 1 | 1 |
| 38 | 0x1802c9c80 "__const_coal" | 0x1802cac80 | 0x1802ccca0 | 0x1802e4e70 |
| 39 | 1 | 1 | 1 | 1 |

## 2. Init chain: init -> wrapper -> table -> gate

Every module uses the same three-level shape as hexx64:

```
PLUGIN.init  ->  init wrapper (reads &table, calls wrapper)
wrapper      ->  ((code *)*table)()          // calls table[0], the gate
table[0]     ->  jmp thunk -> gate body      // license/support + processor gate
table[1]     ->  failure/cleanup callback ("could not initialize processor subsystem")
table+0x10   ->  "SupportExpired" key string, then the support-expiry message text
```

The init wrapper always does `local_res8[0] = &table; lVar = wrapper(local_res8); if (lVar == -1) lVar = 0; return lVar;` - i.e. it returns the gate's result (module object pointer) or 0 on failure.

Per-DLL chain:

| | hexarc | hexrv | hexv850 | hexx64 (ref) |
|---|---|---|---|---|
| PLUGIN.init | 0x1802239a0 | 0x180223f80 | 0x1802239d0 | 0x180225560 |
| init wrapper | FUN_180226360 | FUN_180226940 | FUN_180226390 | FUN_180227f20 |
| callback table | 0x1802cdff0 | 0x1802ceff0 | 0x1802d1010 | 0x1802e91e0 |
| table[0] gate entry | 0x1802262a0 (thunk) | 0x180226880 (thunk) | 0x1802262d0 (thunk) | 0x180227e60 (thunk) |
| gate body | FUN_1802273f0 | FUN_1802279d0 | FUN_180227420 | FUN_180228fb0 |
| table[1] failure cb | 0x180226ae0 | 0x1802270c0 | 0x180226b10 | 0x1802286a0 |
| module ctor (0x5a8 bytes) | FUN_180224ba0 | FUN_180225180 | FUN_180224bd0 | FUN_180226760 |
| set_module_data | &DAT_180328f34 | &DAT_18032b9f4 | &DAT_18032d554 | &DAT_18034b6f4 |
| set_hexdsp (decoder) | FUN_18022be50 | FUN_18022c430 | FUN_18022be80 | FUN_18022da10 |

Table dump (8 qwords at the table address, e.g. hexarc):
```
[0] 0x1802262a0 CODE   <- gate (thunk -> FUN_1802273f0)
[1] 0x180226ae0 CODE   <- failure callback
[2..] "SupportExpired", 0, "AUTOHIDE REGISTRY\nHIDECANCEL\nThe technical support period ..."
```
hexrv table @0x1802ceff0: [0] 0x180226880, [1] 0x1802270c0, then "SupportExpired" ...
hexv850 table @0x1802d1010: [0] 0x1802262d0, [1] 0x180226b10, then "SupportExpired" ...
hexx64 table @0x1802e91e0: [0] 0x180227e60, [1] 0x1802286a0, then "SupportExpired" ...

## 3. What the gate does (hexarc body, identical logic in all four)

`FUN_1802273f0` / `FUN_1802279d0` / `FUN_180227420` / `FUN_180228fb0`:

1. `qalloc_or_throw(0x5a8)` then the module ctor; the object is the decompiler plugmod (same 0x5a8 size as hexx64).
2. Reads `plVar8[1]` (module descriptor) and `plVar8[0xe]` (processor info). If `*(int *)(module_desc + 4) != *(int *)(procinfo + 0x10)` the module cannot handle the database's processor and it prints `"%s: requires %s processor (%s cannot handle it)"`.
3. License/support check on the object at `plVar8[0x69]`:
   - `+0x50` = technical-support expiration, `+0x4c` = license expiration.
   - support expired (`+0x50 < now`, license not expired): shows "technical support period ... has expired. You have 3 month grace period ..." with a 30-day grace (`0x278d00` = 2,592,000 s) and a 7-day re-display interval (`0x93a80` = 604,800 s), registry value `SupportExpiredDisplayed`;
   - support expiring within 30 days: "... will expire soon ...", registry value `SupportExpiringDisplayed`;
   - license expired (`+0x4c != 0 && now >= +0x4c`): "Sorry, your Hex-Rays license has been expired."
   - all three open `https://www.hex-rays.com` via `FUN_1802261d0(...)`/`callui_exref(0x30, url)`.
4. Processor-ID / bitness gate: on match, checks `procinfo+0x30 & 0x180`, then a debugger check (`under_debugger_exref`), `getinf_flag(3,4)`/`getinf_flag(3,2)` to size the database (0x40/0x80/0x100 bits) and prints `"%s: is a %d-bit database, %s cannot handle it\n"` on mismatch.
5. On success: `set_module_data(&module_data, plVar8)`, processor-subsystem init, `set_hexdsp(decoder)`; on failure it calls the table[1] callback ("Hex-Rays: could not initialize processor subsystem").
6. The processor-name mapping inside the message code is the same generic list in every module: `x64` (0), `MIPS64` (0xc), `ARM64` (0xd), `PPC64` (0xf), `ARC` (0x3f), `?`. This is shared gate code; the per-module processor support comes from the module object built by the ctor, not from this list.
7. On any failure the gate destroys the object (`(*(code **)(*plVar8 + 8))(plVar8, 1)`) and returns 0.

## 4. Normalized compare of the gate against hexx64

Method (`compare_gates.py`): take the decompiled C body of each gate (header lines removed), replace address-bearing symbols (`FUN_*`, `DAT_*`, `LAB_*`, `PTR_LAB_*`, `s_*_<addr>`) with placeholders, replace absolute 0x180000000-based addresses with `<ADDR>`, keep all semantic constants (0x5a8, 0x278d00, 0x93a80, 0x180, 0x100, 0x40, 0x30, ...) and all string literals, tokenize and compare with `difflib.SequenceMatcher` (autojunk off).

Results (each gate body = 1,609 tokens):

| DLL | gate body | token similarity vs hexx64 | verdict |
|---|---|---|---|
| hexarc | FUN_1802273f0 | 1.0000 | IDENTICAL after normalization |
| hexrv | FUN_1802279d0 | 1.0000 | IDENTICAL after normalization |
| hexv850 | FUN_180227420 | 1.0000 | IDENTICAL after normalization |

So all three gates match hexx64's gate (`FUN_180228fb0`): same control flow, same string set, same constants, same call sequence - only the addresses differ. The thunk entries also match (`jmp` thunks), and the table layout (gate, failure callback, "SupportExpired", message text) is the same in all four modules.

Side note: the four descriptors are also identical apart from the init pointer and .rdata addresses; the modules are the same Hex-Rays decompiler framework with different processor back-ends.
