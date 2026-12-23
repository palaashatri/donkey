# ida32-w28: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w28` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w28\proj\ida32w28` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25),
decompiled by export name with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into
`zerg-work\ida32-w28\decomp32\` and `decomp64\`, normalized and diffed with
`zerg-work\ida32-w28\scripts\normalize_diff_w28.py` (same rules as ida32-w22..w27: image
addresses, `FUN_*`/`func_0x*`/`thunk_*`, globals, `UNK_/DAT_/PTR_`, labels and temporaries
replaced; numbers, hex struct offsets and C types kept). Full normalized diff:
`zerg-work\ida32-w28\diff-all.txt`. Raw instruction listings for adjudication:
`zerg-work\ida32-w28\logs\sweep*` (SweepFunc.java linear sweep).

Provenance: five fresh `ida.dll` decompiles are body-identical to the recorded
`dll-decomp\dll_<name>_<addr>.c` evidence file (byte comparison after dropping the 3-line
header). `get_radix` and `get_dtype_by_size` differ only in symbol naming - the evidence shows
`func_0x00010009f4e0(x)` where this project resolves the same call target as `get_ph(x)`; the
bodies are otherwise identical. `getn_func`'s evidence file matches the naive decompile (below).

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set (`zerg-work\ida32-w25\already_compared.txt`, the 256-name
  base list from the 34 prior rounds, plus the 8 names of round w26 and the 8 of round w27 - 272
  names total, checked programmatically, all unique);
- zero mentions in the `ida32*findings*.md` corpus;
- its `ida.dll` twin has an exact-name decompile evidence file `dll_<name>_<addr>.c` in
  `ida-re\evidence\dll-decomp`.

Chosen as core engine surface: data-creation primitives (`add_dword`, `add_qword`), netnode
value deletion (`del_value`), type descriptor by size (`get_dtype_by_size`), radix and path
accessors (`get_radix`, `get_path`), netnode-backed function lookup (`getn_func`) and
disassembly formatting (`print_insn_mnem`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `add_dword` | `0x1001dd6a0` (thunk -> `0x1001dc4c0`) | `0x1001e6c50` (thunk -> `0x1001e5800`) | 4 | WIDTH-ONLY |
| `add_qword` | `0x1001dd6f0` (thunk -> `0x1001dc550`) | `0x1001e6ca0` (thunk -> `0x1001e58a0`) | 6 | WIDTH-ONLY |
| `del_value` | `0x1000797d0` | `0x10007bfa0` | 34 | WIDTH-ONLY |
| `get_dtype_by_size` | `0x1000ba8a0` | `0x1000bdf60` | 2 | WIDTH-ONLY |
| `get_radix` | `0x10007a0b0` | `0x10007c980` | 2 | WIDTH-ONLY |
| `get_path` | `0x100201680` | `0x10020b650` | 0 | IDENTICAL (normalized-equal) |
| `getn_func` | `0x1002190b0` | `0x1002241d0` (thunk -> `0x10021b9e0`) | 38 naive -> width-only after adjudication | WIDTH-ONLY |
| `print_insn_mnem` | `0x1000bb3c0` (thunk -> `0x1000b9660`) | `0x1000beb00` (thunk -> `0x1000bcc40`) | 12 | WIDTH-ONLY |

**Total 98 naive normalized diff lines; adjudicated: 7 width-only, 1 identical, 0 logic
differences.** Running total: the report's 245 unique exports plus these 8. The logic-differing
set stays at six: `init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`.

## Per-pair notes

### add_dword - 4 diff lines
Both exports are thunks with the same 5-instruction shape (load db global, take kernel at
`+0x5a8` vs `+0x668`, `JMP` to the implementation); the decompiler follows both symmetrically.
Only diffs: `param_1` is `int` (EA) in ida32 vs `longlong` in ida.dll, and the kernel offset
`+0x5a8` vs `+0x668`. Same netnode getter and same argument tuple afterwards.

### add_qword - 6 diff lines
Same pattern as `add_dword` (thunks to `0x1001dc550`/`0x1001e58a0`): EA parameter width, kernel
offset `+0x5a8` vs `+0x668`, plus the declaration order of two locals (`int` before `longlong` in
ida64, reversed in ida32). No semantic change - locals are renamed and reordered by the
decompiler.

### del_value - 34 diff lines
Real function on both sides (no thunk). Signature `void del_value(int)` vs `(longlong)`.
Kernel global `+0x5a8` vs `+0x668`; every subsequent kernel field moves by one pointer width
(`+0x300`/`+0x308`, `+0x318`/`+0x320`, `+0x320`/`+0x328`, `+0x3a8`/`+0x3b0`,
`+0x3c8`/`+0x3d0`). The `uint*` field indices shift by one dword (`VAR[100]` -> `VAR[0x65]`,
`99` -> `100`, `0x62` -> `99`, `0x75` -> `0x76`, `+0x74` -> `+0x75`, `+0x79` -> `+0x7a`) - the
same fields after a 4-byte-wider member. The range passed to `rangeset_t_sub` is a pair of
`int` stack slots in ida32 vs a pair of `longlong` in ida.dll (ea_t width). The statement
structure is 1:1 throughout; no ida32-only or ida.dll-only block.

### get_dtype_by_size - 2 diff lines
Signature `undefined8 get_dtype_by_size(uint)` vs `(ulonglong)` - the only diff. Same stock-type
lookup and same `get_ph()` call (evidence file names it `func_0x00010009f4e0`, same address).
Both are real functions at the export.

### get_radix - 2 diff lines
Single kernel read; only `GLOBAL + 0x5a8` vs `GLOBAL + 0x668` differs. Same default `2` result
and same `get_ph()` call as the evidence file (`func_0x00010009f4e0`).

### get_path - 0 diff lines
Fully identical after normalization: same three-way `param_1` switch (db, db+3, db+6 base
pointers), same `puVar2[1] == 0` empty-string fallback, same `interr(0x5bd)` and `swi(3)` paths.
Only the db global address and the empty-string constant address differ raw (both normalized).

### getn_func - 38 naive diff lines, adjudicated WIDTH-ONLY
The naive decompile diff is misleading and was adjudicated with raw disassembly
(`logs\sweep32-getn_func.txt`, `logs\sweep64-getn_func-impl.txt`):

- The `ida.dll` export `0x1002241d0` is a 4-instruction thunk that passes the kernel and EA to
  the implementation `0x10021b9e0`. In the unanalyzed program the decompiler follows the
  implementation's tail `JMP` into the netnode getter, so the recorded/decompiled ida.dll body
  contains an extra block (`FUN_1001ca270`, vector range check, `FUN_10013bf70`) that belongs to
  the getter, not to `getn_func`. The ida32 body ends in `RET` and has no such block.
- Ground truth: ida32 `getn_func` is 30 instructions ending `RET`; the ida64 implementation is
  29 instructions ending in a tail `JMP` to the same netnode getter. Mapping: kernel
  `+0x5a8` -> `+0x668`; function-list count `+0x18` -> `+0x20` and array `+0x10` -> `+0x18`
  (one pointer-width shift); element stride `ea*8` -> `ea*0x10` (ea_t + tag per element);
  netnode `kernel+0x538` -> `kernel+0x588`; tail-flag dword at `+8` -> `+0x10`; value at
  `+0x10` (4-byte) -> `+0x18` (8-byte); second getter call becomes a tail `JMP` (same callee
  role, `0x10012d770` ida32 vs `0x10013ab00` ida64). No ida32-only code and no ida64-only logic.

### print_insn_mnem - 12 diff lines
Both exports are thunks (ida32 `0x1000bb3c0` -> `0x1000b9660`, ida64 `0x1000beb00` ->
`0x1000bcc40`) and both implementations sweep to exactly **192 instructions**. Diffs: EA
parameter `undefined4` vs `undefined8`; one stack slot 4 vs 8 bytes; stack array `[216]` vs
`[360]` (frame layout); kernel `+0x5a8` vs `+0x668`; stack-cookie global `_DAT_101f9c240` vs
`_DAT_101fb7140`; and one field of the kernel subobject `MOV RDX,[RDX + 0x200]` vs
`[RDX + 0x258]` (same access at the same position in the 192-instruction stream, offset moved by
the 32-bit member shrink). No logic difference.

## Method note

Two traps were handled explicitly in this round: (1) with `-noanalysis`, export thunks let the
decompiler follow tail jumps into neighbouring functions, which can manufacture a fake logic
difference (the `getn_func` case); every non-trivial diff here was cross-checked against raw
instruction listings before the verdict. (2) The recorded `dll-decomp` evidence files may name a
call target differently (`func_0x...` vs a resolved export such as `get_ph`) depending on the
project's symbol table; provenance checks compare the call target address, not just the text.

[done] eight exports compared (add_dword, add_qword, del_value, get_dtype_by_size, get_radix, get_path, getn_func, print_insn_mnem): 7 width-only, 1 identical, no logic difference; the six-name logic set is unchanged
