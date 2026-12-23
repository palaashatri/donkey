# ida32-w125: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w125 (swarm worker, private workspace `zerg-work\ida32-w125`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

The corpus searched was every `*finding*.md` in `evidence\` (all findings files, not only the
`ida32*` ones, so the early rounds `ida3`-`ida8`, `ida32core`, `ida32next`, `ida32next2`,
`ida32more` are included) plus the swarm board, with an exact-token boundary regex per candidate
(`rank_candidates.py`). In addition, every export named inside a report F-entry containing
`ida32 vs` (129 entries - the authoritative comparison record) was excluded. Result: 475
exports have an ida.dll twin in `dll-decomp` and zero hits in that corpus. The eight chosen have
zero hits and none is in the seven-name logic-differing set (init_database, save_database,
get_loader_name, init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

The report was deliberately not part of the token corpus (it documents all 1,897 ida.dll
exports by name); each chosen name was re-checked against the report by hand:

| export | report mentions | nature |
|---|---|---|
| gen_file | L2640 | ida.dll documentation |
| filter_tlc | L2574 | ida.dll documentation |
| rawcmt_to_tilcmt | L2988 | ida.dll documentation |
| del_tinfo_attr | L2396 | ida.dll documentation |
| create_moddata_merge_handler | L2321 | ida.dll documentation |
| find_reg_value | L2600 | ida.dll documentation |
| for_all_extlangs | L244, L901, L1083, L2841, L3128, L3129 | ida.dll documentation / callee notes, never an ida32-vs-ida.dll comparison |
| process_zipfile | L1120, L1135, L2840 | ida.dll documentation |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w125\proj\ida32w125`: ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM, JAVA_HOME
   jdk-25.0.5.103-hotspot).
2. Two `-process` runs with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, decompiling the
   same eight names from each build into `decomp32\` and `decomp64\`. Every name resolved in both
   builds.
3. Address verification (`verify_exports.py`, stdlib PE parser): all 16 resolved addresses match
   the PE export RVAs + image base 0x100000000, and the eight ida.dll addresses match the
   addresses in their stored dll-decomp evidence filenames. ida32.dll has 1,896 named exports,
   ida.dll 1,897.
4. Normalized unified diff (`normalize_diff.py`): FUN/DAT/UNK/LAB/SUB/thunk/code_r0x/func_0x
   symbols, `<x>Ram<addr>` globals and bare 0x1XXXXXXXX constants -> placeholders; decompiler
   address-annotation comment lines -> `/* ADDR */`; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization (diff headers
   excluded).
5. Provenance cross-check (`crosscheck64.py`): the eight ida.dll decompiles were re-diffed
   against the stored `dll-decomp` evidence. 7/8 at 0 residual; `rawcmt_to_tilcmt` has 4
   residual lines, all `qfree` rendered as an unresolved `func_X` thunk with identical call sites
   and arguments - symbol rendering only, not a body difference.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| gen_file | `0x1000588c0` | `0x100059f20` | 68 | 54 | width only |
| filter_tlc | `0x100120590` | `0x100126a90` | 16 | 2 | width only |
| rawcmt_to_tilcmt | `0x100233cf0` | `0x10023f0a0` | 14 | 0 | identical (address-only) |
| del_tinfo_attr | `0x1000ddbc0` | `0x1000e17e0` | 26 | 4 | width only |
| create_moddata_merge_handler | `0x1001d8de0` | `0x1001e2180` | 24 | 4 | width only |
| find_reg_value | `0x1015ec3d0` | `0x101603a20` | 152 | 136 | width only |
| for_all_extlangs | `0x10033eeb0` | `0x10034c910` | 54 | 0 | identical (address-only) |
| process_zipfile | `0x1003bc3e0` | `0x1003cb3f0` | 22 | 0 | identical (address-only) |

Total 376 raw / 200 normalized diff lines; **0 logic differences**.

## Per-export notes

- **gen_file** - 108 body lines each. Parameter widths (`undefined4` -> `undefined8` for two
  arguments) and stack-slot names/sizes only. Same license-manager vtable call at +0x58, same
  `create_encoding_helper(0xffffffff,1)`, same seven-case switch with identical case bodies and
  identical callee arguments (`visit_patched_bytes` receives the two pointers merged into
  `uStack_190`/`uStack_188` on the 64-bit side), same encoding-helper destructor. No branch or
  call-sequence difference.
- **filter_tlc** - 105 body lines each. One residual pair: the kernel-singleton field is read at
  `+0x598` in ida32 and `+0x658` in ida.dll - the recurring 0xc0 kernel-object growth. Same
  filter body otherwise.
- **rawcmt_to_tilcmt** - 101 body lines each; fully identical after address normalization (14
  raw lines are function/global addresses). Same comment-model conversion.
- **del_tinfo_attr** - 85 body lines each. Two residual pairs, both the same 0xc0 kernel-object
  growth (`+0x5a8` vs `+0x668` for the singleton pointer, `+0x640` vs `+0x700` for the field read
  through it). Same attr-count test and deletion loop.
- **create_moddata_merge_handler** - 90 body lines each. Two residual pairs: a `0xffffffff`
  sentinel stored as a 4-byte value at `puVar5+6` in ida32 vs a full 8-byte `puVar5[6]` store in
  ida.dll (same slot, same value, wider store), and a 4-byte store of `param_2` at `lVar4+0x8c`
  vs `lVar4+0x90` (4-byte offset shift from a preceding pointer-sized field). Same
  `switch_dbctx()` sequence and same loop bound read at `+0x1c`.
- **find_reg_value** - the largest pair, 133 vs 79 body lines. All differences are
  representation/width: parameter and result widths (`undefined4*`/`undefined4` vs
  `undefined8*`/`undefined8`), the insn_t constructor inlined in ida32 (field-by-field init) vs
  an explicit `func_X(auStack_198)` call in ida.dll, different insn_t stack offsets, and a
  register-value record whose stride is 2 qwords in ida32 vs 3 qwords in ida.dll with the type
  field at `+8` vs `+0x18` (pointer-size-scaled record layout). The `decode_insn` call is
  rendered with one argument in ida32 and two in ida.dll, but disassembly of ida32
  `0x1015ec479`/`0x1015ec47e` shows `LEA RCX,[RSP+0x50]` then `CALL 0x1000ba0e0` (decode_insn)
  with RDX untouched since entry, i.e. RDX = param_2 exactly as in the 64-bit call - a
  decompiler rendering artifact, not a semantic difference. Everything else matches line for
  line: `FUN_X(0x53,...)` dispatch, the 1/2/4/8 switch with the 0x10000/0x20000000/0x40000000/
  0x60000000 flag values, the `-1 < param_3 < 0x10000` bound, the duplicate-scan loop and the
  cleanup call.
- **for_all_extlangs** - 81 body lines each; fully identical after address normalization (54 raw
  lines are function/global addresses). Same extlang registry walk.
- **process_zipfile** - 71 body lines each; fully identical after address normalization (22 raw
  lines). Same zip dispatch.

## Contribution to the running total

8 new unique exports (running total 1,019 -> 1,027). The logic-differing set stays at seven.

## Evidence

Under `zerg-work\ida32-w125\`: `decomp32\*_ida32.dll.c`, `decomp64\*_ida.dll.c`,
`normalized\*.txt`, `diffs\*.diff.txt`, `rank_candidates.py`, `normalize_diff.py`,
`verify_exports.py`, `crosscheck64.py`, `ghidra-scripts\ListCalls.java`,
`ghidra-scripts\DumpRange.java`, Ghidra project `proj\ida32w125`.
