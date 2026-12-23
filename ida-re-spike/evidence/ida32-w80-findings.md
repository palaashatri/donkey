# ida32-w80 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w80 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w80/ghidra-project` (`ida32w80`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w80/decomp-ida32` and `decomp-ida`, logs `decomp-ida32.log`, `decomp-ida.log`,
`import-*.log`; normalized diffs in `zerg-work/ida32-w80/normalized/`
(driver `diff_pairs.py`, results `diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered with `select.py`: keep only names
with exactly one ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`, drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop any
name with a whole-token mention in any of the 202 `*findings*.md` files under `ida-re/evidence`
(806 unmentioned candidates remained). The eight chosen names were re-checked against the
report's 114 ida32 F-entry blocks (`check_report.py`): **zero mentions** for every one of the
eight; each appears exactly once in the whole report, only in the ida.dll function inventory.
So none of them had been compared before.

All eight are core SDK exports: EA/name diffing, char-literal formatting, 128-bit number
formatting, base64 decoding, the IDC lexer, the type-attribute setter, EA-to-string and
stack-pointer-delta recalculation.

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames. Numbers, struct
offsets and C types are kept so width/layout differences stay visible. `raw` = changed lines
(both sides) of the un-normalized unified diff; `diffA` = after address normalization;
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, dword/qword memory ops).

Export addresses below were independently re-read from both PE export directories with
pefile (`pe_addr_check.py`) and match the Ghidra-resolved symbols exactly. The ida.dll side of
each pair was also compared against the shared `dll-decomp` evidence file: five are identical
after normalization; for `lex_init_file`, `set_tinfo_attr` and `recalc_spd_before_ea` the
shared copy differs only in resolved import names (`qfree`, `get_aflags`) and decompiler
structuring, because the shared project had analysed import thunks while this project imports
with `-noanalysis`; the `// resolved:` header address in each evidence file matches this
project's ida.dll address, so the provenance is the same function.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| get_ea_diffpos_name | 0x100166aa0 | 0x10016dd20 | 627 | 63 | 43 | WIDTH-ONLY (address-size max_ea check, b2a32/b2a64, struct offsets) |
| format_charlit | 0x1000ba290 | 0x1000bd950 | 116 | 32 | 32 | WIDTH-ONLY (global struct offsets + string-constant addresses) |
| num2str_uint128 | 0x1003ae760 | 0x1003bd780 | 120 | 2 | 2 | EFFECTIVELY IDENTICAL (instruction-count comment) |
| atob64 | 0x101920390 | 0x101937ec0 | 174 | 66 | 66 | WIDTH-ONLY (global struct offset 0x368 vs 0x410 + labels) |
| lex_init_file | 0x10034ebc0 | 0x10035c680 | 102 | 4 | 4 | EFFECTIVELY IDENTICAL (stack-cookie global + count comment) |
| set_tinfo_attr | 0x1000de880 | 0x1000e24a0 | 58 | 6 | 6 | WIDTH-ONLY (tinfo-state offsets 0x5a8/0x640 vs 0x668/0x700) |
| ea2str | 0x1000dffb0 | 0x1000e3cb0 | 116 | 34 | 32 | WIDTH-ONLY (b2a32/b2a64, vtable offset, folded 32-bit mask) |
| recalc_spd_before_ea | 0x10024bf10 | 0x100256f80 | 121 | 83 | 71 | WIDTH-ONLY (state offsets, 64-bit-only callback path) |

Totals: 1,434 raw diff lines, 290 after address normalization, 256 after width unification.
All eight are width-only or effectively identical; **no new logic difference** was found. The
logic-differing set stays at seven.

## Per-export notes

### get_ea_diffpos_name (ida32 0x100166aa0, ida 0x10016dd20) - 627 raw, 63 diffA, 43 diffW
- Same name/EA diff function. Residuals: global state at `+0x5a8` vs `+0x668`, struct member
  `+8` vs `+0x18`, `+0x4f0` vs `+0x538`, `+0x17` vs `+0x2b`, `b2a32` vs `b2a64` (EA formatter),
  stack-cookie global, and extra decompiler temporaries around `STK * -0x10` vs `STK - VAR`.
- One operator change: ida32 `if (param_2 != -1)` vs ida64 `if (param_2 < uVar10)` where
  `uVar10 = 0x100000000` (4-byte DB) or `-1` (8-byte DB). This is the same `ea < max_ea()`
  source test: in the 32-bit build `0x100000000` is not representable, so `max_ea` is the
  constant `0xFFFFFFFF` and the test folds to `!= -1`. Only the input EA `0xFFFFFFFF` behaves
  differently (rejected by ida32, accepted by the 4-byte-mode path of ida64) - an address-size
  consequence, not new logic.

### format_charlit (ida32 0x1000ba290, ida 0x1000bd950) - 116 raw, 32 diffA, 32 diffW
- Same char-literal formatter. Every residual is a pointer-size-shifted global offset
  (`+0x3a1`/`+0x449`, `+0x3a8`/`+0x450`, `+0x368`/`+0x410`) or a string-constant address;
  same branch structure, same masks (0x80/0x20/8/0x10) on the same bytes.

### num2str_uint128 (ida32 0x1003ae760, ida 0x1003bd780) - 120 raw, 2 diffA, 2 diffW
- Only the instruction-count comment differs (1239 vs 1240). Identical 128-bit decimal
  conversion logic.

### atob64 (ida32 0x101920390, ida 0x101937ec0) - 174 raw, 66 diffA, 66 diffW
- Same base64 decode. All residual lines are the global struct offset `+0x368` vs `+0x410`
  (same masks 0x3000/0xe00/0x1c000/0xe0000 tested against the same constants) plus joined-label
  addresses.

### lex_init_file (ida32 0x10034ebc0, ida 0x10035c680) - 102 raw, 4 diffA, 4 diffW
- Only the stack-cookie global address and the instruction-count comment (1054 vs 1055).

### set_tinfo_attr (ida32 0x1000de880, ida 0x1000e24a0) - 58 raw, 6 diffA, 6 diffW
- Global tinfo state `+0x5a8` vs `+0x668` and member `+0x640` vs `+0x700` (pointer-sized
  members), plus the count comment (1693 vs 1694).

### ea2str (ida32 0x1000dffb0, ida 0x1000e3cb0) - 116 raw, 34 diffA, 32 diffW
- Same EA-to-string routine: `b2a32` vs `b2a64`, global `+0x5a8` vs `+0x668`, vtable slot
  `+0x9e` vs `+0xa7`, member `+0x17` vs `+0x2b`, and `param_3 & mask` which in the 32-bit build
  folds away because the mask is all-ones there.

### recalc_spd_before_ea (ida32 0x10024bf10, ida 0x100256f80) - 121 raw, 83 diffA, 71 diffW
- Same SP-delta recalculation skeleton (same call sequence roles: find_sp_value, the
  flags&2 test, the walk loop, the final update). Residuals: global `+0x5a8` vs `+0x668`,
  member `+4`/`int` vs `+8`/`longlong`, stack-cookie global, and decompiler temporaries.
- The ida64 decompile additionally shows a callback-dispatcher block (`FUN_10004bce0` ids
  0x2d/0x51 plus `FUN_1000b5d00`) feeding the high part of the address before it is combined;
  ida32 has no such block. This is 64-bit-only address handling (the block's value is added to
  a 64-bit address and is guarded by the 0x800000 address-size flag), i.e. the same
  address-width design difference, not changed shared logic. Instruction counts are 1507 vs
  1508, so the bodies are the same size; the block is expressed differently by the decompiler.

## Conclusion

Eight more core exports compared; all eight are width-only or effectively identical, so the
running ida32 total is 667 unique exports (659 previously + 8) with the same seven
logic-differing exports. No new logic difference was found.

## Evidence

- Project: `zerg-work/ida32-w80/ghidra-project` (`ida32w80`), imports `import-ida32.log`,
  `import-ida.log`.
- Decompiles: `zerg-work/ida32-w80/decomp-ida32/dll_<name>_<addr>_ida32.dll.c` and
  `zerg-work/ida32-w80/decomp-ida/dll_<name>_<addr>_ida.dll.c` for all eight names.
- Diffs: `zerg-work/ida32-w80/normalized/<name>.diff`, `diff-results.json`.
- Address verification: `pe_addr_check.py` (pefile export tables of both DLLs).
- Prior-comparison verification: `select.py` (202 findings files), `check_report.py`
  (114 ida32 F-entry blocks, zero mentions).
- Shared ida.dll evidence: `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c` for each name.
