# ida32-w121: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w121 (swarm worker, private workspace `zerg-work\ida32-w121`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

All 126 `ida32*finding*.md` files in `evidence\` plus the swarm board were searched with an
exact-token regex for each candidate (`select_candidates.py`; 648 unrecorded exports have an
ida.dll twin in `dll-decomp`). The eight chosen all have **zero hits** in that corpus, i.e. they
were never compared before, and none is in the seven-name logic-differing set (init_database,
save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll). The only near-hit in the report is `tinfo_t__build_anon_type_name`
(F634, ida32-w83) - a different export; the token-boundary search excludes it.

| export | ida.dll evidence file |
|---|---|
| get_merging_database_title | dll_get_merging_database_title_100131b50.c |
| create_numbered_type_name | dll_create_numbered_type_name_10028eda0.c |
| build_anon_type_name | dll_build_anon_type_name_10028e990.c |
| get_tinfo_by_edm_name | dll_get_tinfo_by_edm_name_100200500.c |
| dstr_tinfo | dll_dstr_tinfo_10029a8b0.c |
| parse_json_file | dll_parse_json_file_100363570.c |
| set_dbg_pointer | dll_set_dbg_pointer_1000c0bf0.c |
| bookmarks_t_get_dirtree_id | dll_bookmarks_t_get_dirtree_id_100103930.c |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w121\proj\ida32w121`: ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM, JAVA_HOME
   jdk-25.0.5.103-hotspot).
2. Two `-process` runs with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, decompiling the
   same eight names from each build into `decomp32\` and `decomp64\` (`decomp32.log`,
   `decomp64.log`). Every name resolved in both builds.
3. Address verification: the PE export tables of both DLLs were parsed independently
   (`verify_exports.py`, stdlib only). All 16 resolved addresses match the export RVAs +
   image base 0x100000000, and the eight ida.dll addresses also match the addresses in their
   stored dll-decomp evidence filenames.
4. Normalized unified diff (`normalize_diff.py`): FUN/DAT/UNK/LAB/SUB/thunk/code_r0x/func_0x
   symbols, `[a-z]Ram<addr>` globals and bare `0x1XXXXXXXX` constants -> placeholders;
   decompiler address-annotation comment lines -> `/* ADDR */`; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization (diff
   headers excluded). Both sides of this round were decompiled by the same pipeline, so the
   comparison is internally consistent, and all eight pairs have equal normalized line counts.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| get_merging_database_title | `0x10012b2d0` | `0x100131b50` | 6 | 0 | identical (address-only) |
| create_numbered_type_name | `0x1002830c0` | `0x10028eda0` | 14 | 0 | identical (address-only) |
| build_anon_type_name | `0x100282cb0` | `0x10028e990` | 18 | 2 | width only |
| get_tinfo_by_edm_name | `0x1001f6d90` | `0x100200500` | 26 | 2 | width only |
| dstr_tinfo | `0x10028eb90` | `0x10029a8b0` | 44 | 2 | width only |
| parse_json_file | `0x100355a40` | `0x100363570` | 14 | 0 | identical (address-only) |
| set_dbg_pointer | `0x1000bd350` | `0x1000c0bf0` | 6 | 2 | width only |
| bookmarks_t_get_dirtree_id | `0x1000fdc60` | `0x100103930` | 10 | 0 | identical (address-only) |

Total 138 raw / 8 normalized diff lines; **0 logic differences**.

## Per-export notes

- **get_merging_database_title** - 24 normalized lines each. Same guard (`2 < param` ->
  `interr(0xa8a)` + `swi(3)`), same 0x18-stride table read with a `< 2` empty check; only the
  table's global address differs.
- **create_numbered_type_name** - 43 lines each, all differences are global/code addresses
  (qstring appends and a `create_tinfo`/type-name helper call chain).
- **build_anon_type_name** - 66 lines each. One hunk: the kernel global field is `+0x5a8`
  (ida32) vs `+0x668` (ida.dll), the already-documented kernel-struct shift (F315/F340/F636;
  e.g. `ida32-w1-findings.md`). Same `swi(3)` failure path, same control flow.
- **get_tinfo_by_edm_name** - 95 lines each. One hunk: the same `+0x5a8` vs `+0x668` kernel
  field; the rest of the function (named-type lookup, `param_2` defaulting to `*(lVar3 + 8)`) is
  identical.
- **dstr_tinfo** - 94 lines each. One hunk: addresses of the kernel global and of two adjacent
  counters differ, and the inner field is `+0x640` (ida32) vs `+0x700` (ida). Same call with
  the same arguments (`..., 0, 0, 0x114`).
- **parse_json_file** - 30 lines each. Fully identical after address normalization
  (lexer/parser calls, error-report path, `code_r0x` label).
- **set_dbg_pointer** - 13 lines each. One hunk: inner pointer field `+0x1f8` vs `+0x250`;
  the assignment `*(undefined8 *)(...) = param_1; _dbg = param_1;` is the same.
- **bookmarks_t_get_dirtree_id** - 25 lines each, identical after normalization.

The four non-zero pairs differ only in struct-field offsets/global addresses caused by 32- vs
64-bit pointer sizes; no branch, call or arithmetic difference remains.

## Contribution to the running total

8 new unique exports (running total 987 -> 995 per the brief). The logic-differing set stays
at seven.

## Evidence

Under `zerg-work\ida32-w121\`: `decomp32\*_ida32.dll.c`, `decomp64\*_ida.dll.c`,
`normalized\*.txt`, `diffs\*.diff.txt`, `decomp32.log`, `decomp64.log`,
`select_candidates.py`, `normalize_diff.py`, `verify_exports.py`, Ghidra project
`proj\ida32w121`.
