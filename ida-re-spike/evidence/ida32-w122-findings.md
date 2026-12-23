# ida32-w122: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w122 (swarm worker, private workspace `zerg-work\ida32-w122`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

The corpus searched was every `*finding*.md` in `evidence\` (all 127, not only the `ida32*` ones,
so early rounds such as `ida3`-`ida8` are included) plus the swarm board, with an exact-token
boundary regex per candidate (`rank_candidates.py`). 502 exports have an ida.dll twin in
`dll-decomp` and zero hits in that corpus. The eight chosen have zero hits and none is in the
seven-name logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name, get_loader_name_from_dll). The report was deliberately not
part of the token corpus because it documents all 1,897 ida.dll exports by name (coverage
lists); each chosen name was re-checked against the report's ida32 F-entries by hand - there is
no ida32 comparison F-entry for any of the eight. Where the report does mention them (e.g.
`dbg_save_manual_regions` at line 2340, `dirtree_get_abspath_by_cursor` in F170) it is
ida.dll-side documentation of the 64-bit library, not an ida32-vs-ida.dll comparison.

| export | ida.dll evidence file |
|---|---|
| dbg_save_manual_regions | dll_dbg_save_manual_regions_1000c09d0.c |
| vcred_init | dll_vcred_init_100374680.c |
| make_script_ns | dll_make_script_ns_1003c67b0.c |
| dirtree_get_abspath_by_cursor | dll_dirtree_get_abspath_by_cursor_10033bbc0.c |
| lex_undefine_macro | dll_lex_undefine_macro_10035cc00.c |
| calc_number_of_children | dll_calc_number_of_children_1001f3080.c |
| idcv_string | dll_idcv_string_100346ff0.c |
| is_valid_typename | dll_is_valid_typename_100097e50.c |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w122\proj\ida32w122`: ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM, JAVA_HOME
   jdk-25.0.5.103-hotspot).
2. Two `-process` runs with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, decompiling the
   same eight names from each build into `decomp32\` and `decomp64\` (`decomp32.log`,
   `decomp64.log`). Every name resolved in both builds.
3. Address verification: the PE export tables of both DLLs were parsed independently
   (`verify_exports.py`, stdlib only). All 16 resolved addresses match the export RVAs + image
   base 0x100000000, and the eight ida.dll addresses also match the addresses in their stored
   dll-decomp evidence filenames (so no F571/F600 provenance caveat applies here).
4. Normalized unified diff (`normalize_diff.py`): FUN/DAT/UNK/LAB/SUB/thunk/code_r0x/func_0x
   symbols, `[a-z]Ram<addr>` globals and bare 0x1XXXXXXXX constants -> placeholders; decompiler
   address-annotation comment lines -> `/* ADDR */`; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization (diff headers
   excluded). Both sides were decompiled by the same pipeline, so the comparison is internally
   consistent.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| dbg_save_manual_regions | `0x1000bd130` | `0x1000c09d0` | 447 | 441 | width only |
| vcred_init | `0x100364fd0` | `0x100374680` | 94 | 0 | identical (address-only) |
| make_script_ns | `0x1003b7690` | `0x1003c67b0` | 54 | 0 | identical (address-only) |
| dirtree_get_abspath_by_cursor | `0x10032e260` | `0x10033bbc0` | 189 | 169 | width only |
| lex_undefine_macro | `0x10034f140` | `0x10035cc00` | 22 | 0 | identical (address-only) |
| calc_number_of_children | `0x1001e9900` | `0x1001f3080` | 60 | 10 | width only |
| idcv_string | `0x1003395a0` | `0x100346ff0` | 32 | 0 | identical (address-only) |
| is_valid_typename | `0x100094f70` | `0x100097e50` | 62 | 2 | width only |

Total 960 raw / 622 normalized diff lines; **0 logic differences**.

## Per-export notes

- **dbg_save_manual_regions** - 262 vs 261 body lines, the largest pair. Same skeleton: kernel
  global load, `FUN(ctx, node, 0x52)` save calls, then a record loop that, for every packed field,
  packs it (`pack_dd`/`pack_dq`), grows a qvector (`qvector_reserve`) and memcpys into it, with
  the same `under_debugger` check and `code_rX` early return. Differences: the kernel global is
  `+0x5a8` (ida32) vs `+0x668` (ida.dll) - the already-documented kernel-struct shift
  (F315/F340/F636) - the record stride is 0x40 vs 0x50, the field offsets shift by 8 per
  pointer-sized field (e.g. `piVar10[0xe]` +0x38 vs `plVar9[8]` +0x40; `piVar10+4` +0x10 vs
  `plVar9[3]` +0x18; byte field +0x3d vs +0x49), int fields become longlong (`pack_dd` ->
  `pack_dq`, `iVar3 = piVar10[0xf]` -> `lVar3 = plVar9[9]`) and the empty marker is 0xffffffff
  vs 0xffffffffffffffff. No branch or call-sequence difference remains.
- **vcred_init** - 289 lines each, fully identical after address normalization (function and
  global addresses, `set_registry_name`/`reg_str_get` operands).
- **make_script_ns** - 177 lines each, identical after normalization.
- **dirtree_get_abspath_by_cursor** - 167 vs 172 lines. Same control flow: cursor validity
  check (`== -1` sentinel), entry-table lookup (stride 0xc0, entry array +0x18), `FUN_X`
  path builder, whitespace-trim loop with qvector_reserve, final swap into `param_1`, return 1/0.
  Differences: `param_3` is `uint *` vs `ulonglong *` (the cursor index/inode are pointer-sized),
  sentinel 0xffffffff vs 0xffffffffffffffff, per-entry stride 5 vs 9 (4-byte int + 1-byte flag
  vs 8-byte value + 1-byte flag; the 64-bit side reads an undefined8 and splits it with
  `CONCAT44`), and the trimmed-length locals are int vs longlong. Width only.
- **lex_undefine_macro** - 149 lines each, identical after normalization.
- **calc_number_of_children** - 128 lines each. Three width hunks: kernel global `+0x5a8` vs
  `+0x668`; `(ulonglong)(uint)param_1[1]` vs `param_1[1]` (pointer-sized field truncation);
  `CONCAT44(...,(int)auStack_50[0])` vs `auStack_50[0]` (32-bit ABI artifact), plus a return
  value typed int vs longlong. Same calls and branches.
- **idcv_string** - 130 lines each, identical after normalization.
- **is_valid_typename** - 101 lines each. One hunk: a struct field tested as `+0x2e0`
  (ida32) vs `+0x388` (ida.dll) before `str2reg` - pointer-size layout shift. Same branches.

## Contribution to the running total

8 new unique exports (running total 995 -> 1,003). The logic-differing set stays at seven.

## Evidence

Under `zerg-work\ida32-w122\`: `decomp32\*_ida32.dll.c`, `decomp64\*_ida.dll.c`,
`normalized\*.txt`, `diffs\*.diff.txt`, `decomp32.log`, `decomp64.log`, `ranked.txt`,
`rank_candidates.py`, `normalize_diff.py`, `raw_counts.py`, `verify_exports.py`, Ghidra project
`proj\ida32w122`.
