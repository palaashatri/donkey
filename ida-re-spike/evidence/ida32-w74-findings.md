# ida32-w74 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w74 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w74/ghidra-project` (`ida32w74`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by
name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w74/decomp-ida32` and `decomp-ida` (`decomp-extra` for the late swap-in);
normalized diffs in `zerg-work/ida32-w74/normalized/` (drivers `normalize_diff.py`,
`normalize2.py`, `diff_pairs.py`; results `diff-results.json`). Both binaries are the AMD64
PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection

`zerg-work/ida32-w74/pick_candidates.py` checked every one of the 1,896 names in
`ida32-dll-exports.txt` against whole-token mentions in all `ida32-*-findings.md` files
under `ida-re/evidence` (the already-compared list; 727 names matched, a conservative
over-approximation of the 611-unique-export union) and required an ida.dll evidence file
`dll_<name>_<addr>.c` in `dll-decomp`: 1,008 candidates remained. Each of the eight below
was then re-checked against **all** `*findings*.md` files in `ida-re/evidence` (zero
whole-token mentions) and against the seven known logic-differing exports
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`). Its only report mentions are ida.dll-family
coverage lists (e.g. `append_snprintf` line 2134, `basic_parser_parse` line 2165,
`cliopts_t_apply` line 2265, `compare_bpt_locs` line 2296), never an ida32 comparison.

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`,
`code_r0x`, `func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames.
Numbers, struct offsets and C types are kept so width/layout differences stay visible.
`raw` = changed lines (both sides) of the un-normalized unified diff; `diffA` = after
address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long`, `uint/ulong`, dword/qword memory ops).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| append_snprintf | 0x1003a13c0 | 0x1003b03e0 | 6 | 0 | 0 | WIDTH-ONLY (fully identical after address normalization) |
| basic_parser_parse | 0x100350340 | 0x10035de70 | 30 | 0 | 0 | WIDTH-ONLY (fully identical after address normalization) |
| cliopts_t_apply | 0x1003b1390 | 0x1003c03b0 | 28 | 0 | 0 | WIDTH-ONLY (fully identical after address normalization) |
| can_define_item | 0x100079020 | 0x10007b7e0 | 8 | 6 | 4 | WIDTH-ONLY |
| create_memory_linput | 0x1002523e0 | 0x10025d8d0 | 20 | 10 | 8 | WIDTH-ONLY |
| decorate_name | 0x1002831b0 | 0x10028ee90 | 8 | 2 | 2 | WIDTH-ONLY (code-size comment 272 vs 273 only) |
| del_extra_cmt | 0x1002098c0 | 0x100213f50 | 40 | 12 | 6 | WIDTH-ONLY |
| compare_bpt_locs | 0x100172940 | 0x100179d30 | 31 | 13 | 11 | WIDTH-ONLY |

Totals: 171 raw diff lines, 43 after address normalization, 31 after width unification.
All eight are width-only; **no new logic difference** was found. The logic-differing set
stays at seven.

## Residual differences (all width/layout)

- Pointer-width type changes: `undefined4`/`uint`/`int` in ida32 vs `undefined8`/
  `longlong`/`ulonglong` in ida.dll (can_define_item, create_memory_linput, del_extra_cmt,
  compare_bpt_locs).
- Global/struct offset shifts caused by 32-bit vs 64-bit pointer members: kernel object at
  `+0x5a8` vs `+0x668` (the known 0xc0 shift; can_define_item, del_extra_cmt), and
  `+0x1f8` vs `+0x250` in create_memory_linput.
- 4-byte vs 8-byte memory ops and sign-extension casts: `*(undefined4 *)(puVar2 + 4) =
  param_1` vs `puVar2[4] = param_1`, `(longlong)param_2` vs `param_2` (del_extra_cmt),
  `param_1[2]` vs `*(int *)((longlong)param_1 + 0xc)` (compare_bpt_locs).
- Function-size plate comments differ by one byte in decorate_name (272 vs 273) and
  del_extra_cmt (280 vs 281).
- Control flow, branch structure, compared fields and all constants (0x53, 1000, 2000,
  0x2000, 0x3a, 0x50, 0xffffffff) are identical in every pair.

## Provenance

All eight ida.dll-side decompiles are byte-identical to their recorded `dll-decomp`
evidence file after the 2-line header (append_snprintf, basic_parser_parse,
can_define_item, cliopts_t_apply, create_memory_linput, decorate_name, del_extra_cmt,
compare_bpt_locs), confirming the same functions were compared.
