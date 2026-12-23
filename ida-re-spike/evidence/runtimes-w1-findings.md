# runtimes-w1 findings: libz3.dll (Z3 4.15.3) and its IDA consumers

Target: `C:\Program Files\IDA Professional 9.3\libz3.dll` (17,326,592 bytes on disk).
Tools: pefile 2024.8.26 + Python struct/regex parsing. No Ghidra needed.
Scripts: `zerg-work\runtimes-w1\z3_pe_facts.py`, `z3_usage.py`, `z3_sweep.py`, `z3_goomba.py`, `z3_version_context.py`.

## 1. PE facts

| Field | Value |
|---|---|
| Machine | 0x8664 (PE32+, x86-64) |
| Optional magic | 0x020b (PE32+) |
| ImageBase | 0x180000000 |
| TimeDateStamp | 0x68a71d5b = 2025-08-21 13:21:31 UTC |
| Characteristics | 0x2022 (EXECUTABLE_IMAGE, LARGE_ADDRESS_AWARE, DLL) |
| Subsystem | 2 (GUI) |
| Linker | 14.43 (MSVC) |
| CheckSum | 0 (not set) |
| VS_VERSIONINFO resource | **absent** (no `VS_VERSION_INFO` string in the file; pefile finds no FileInfo) |

Sections:

| Name | VA | Virtual size | Raw ptr | Raw size |
|---|---|---|---|---|
| .text | 0x1000 | 0xd8d43b | 0x400 | 0xd8d600 |
| .rdata | 0xd8f000 | 0x24a494 | 0xd8da00 | 0x24a600 |
| .data | 0xfda000 | 0x2ae90 | 0xfd8000 | 0x29e00 |
| .pdata | 0x1005000 | 0x7a6f4 | 0x1001e00 | 0x7a800 |
| .reloc | 0x1080000 | 0x9ab8 | 0x107c600 | 0x9c00 |

libz3.dll's own imports: MSVCP140, KERNEL32, VCRUNTIME140, VCRUNTIME140_1 and the
api-ms-win-crt-* set (no z3 imports, as expected for the solver itself).

## 2. Exports

- Export directory name `libz3.dll`; **786 exports, all named `Z3_*`**, ordinal base 1, ordinals 1..786, no unnamed ordinals.
- Sample: `Z3_ast_vector_get`, `Z3_dec_ref`, `Z3_del_config`, `Z3_get_full_version`, `Z3_inc_ref`, `Z3_mk_bv_sort`, `Z3_mk_config`, `Z3_mk_context_rc`, `Z3_mk_fpa_rne`, `Z3_mk_solver`, `Z3_model_get_const_interp`, `Z3_params_set_uint`, `Z3_set_error_handler`, `Z3_solver_assert`, `Z3_solver_check`, `Z3_solver_get_model`.
- Full name list: `zerg-work\runtimes-w1\z3-facts.txt`.

## 3. Which z3 functions IDA actually uses

### How determined (and what was checked)

1. Parsed the IMPORT **and** DELAY_IMPORT directories of every "main" IDA binary in the install: `ida.dll`, `ida32.dll`, `ida.exe`, `idat.exe`, `idalib.dll`, `idalib32.dll`, `hv.exe`, `idapyswitch.exe`, `upg32.exe`, `plugins\idapython3.dll`. (`idapro.dll` does not exist in this install - the core is `ida.dll`.) **None imports or delay-imports libz3, and none contains the string `libz3`.**
2. Since imports were absent there, ran a recursive sweep of all **271 PE files** (.dll/.exe/.pyd) under `C:\Program Files\IDA Professional 9.3` for import/delay-import entries naming a z3 DLL, plus ASCII/UTF-16 string scans for `libz3` and for every exact `Z3_*` export name.
3. Exactly **one importer in the whole install: `plugins\goomba.dll`** (gooMBA plugin for the Hex-Rays decompiler - strings "gooMBA plugin for Hex-Rays decompiler", "Attempt to simplify Mixed Boolean Arithmetic-obfuscated expressions using gooMBA"). It imports **102 functions from libz3.dll by ordinal** (no import names). The names below were recovered by mapping each imported ordinal through libz3's export ordinal table (export ordinal == name index, base 1; 102/102 resolved, 0 unresolved).

### The 102 z3 C-API functions goomba.dll imports

Context/params: `Z3_mk_config`, `Z3_del_config`, `Z3_mk_context_rc`, `Z3_del_context`, `Z3_mk_params`, `Z3_params_inc_ref`, `Z3_params_dec_ref`, `Z3_params_set_uint`, `Z3_set_error_handler`, `Z3_get_error_code`, `Z3_get_error_msg`, `Z3_set_ast_print_mode`.

Solver core: `Z3_mk_solver`, `Z3_solver_set_params`, `Z3_solver_inc_ref`, `Z3_solver_dec_ref`, `Z3_solver_assert`, `Z3_solver_check`, `Z3_solver_get_model`.

Model extraction: `Z3_model_inc_ref`, `Z3_model_dec_ref`, `Z3_model_get_num_consts`, `Z3_model_get_const_decl`, `Z3_model_get_const_interp`, `Z3_model_get_num_funcs`, `Z3_model_get_func_decl`, `Z3_get_decl_name`, `Z3_get_symbol_string`, `Z3_ast_to_string`, `Z3_get_sort`, `Z3_get_sort_kind`, `Z3_get_bv_sort_size`.

AST plumbing: `Z3_mk_ast_vector`, `Z3_ast_vector_inc_ref`, `Z3_ast_vector_dec_ref`, `Z3_ast_vector_get`, `Z3_ast_vector_push`, `Z3_ast_vector_size`, `Z3_inc_ref`, `Z3_dec_ref`.

Term constructors: `Z3_mk_const`, `Z3_mk_string_symbol`, `Z3_mk_bv_sort`, `Z3_mk_unsigned_int64`, `Z3_mk_int`, `Z3_mk_eq`, `Z3_mk_distinct`, `Z3_mk_ite`, `Z3_mk_xor`, `Z3_mk_and`, `Z3_mk_or`, `Z3_mk_add`, `Z3_mk_mul`, `Z3_mk_sub`, `Z3_mk_unary_minus`, `Z3_mk_div`, `Z3_mk_mod`, `Z3_mk_lt`, `Z3_mk_gt`.

Bitvectors: `Z3_mk_bvnot`, `Z3_mk_bvand`, `Z3_mk_bvor`, `Z3_mk_bvxor`, `Z3_mk_bvneg`, `Z3_mk_bvadd`, `Z3_mk_bvsub`, `Z3_mk_bvmul`, `Z3_mk_bvudiv`, `Z3_mk_bvsdiv`, `Z3_mk_bvsmod`, `Z3_mk_bvult`, `Z3_mk_bvslt`, `Z3_mk_bvule`, `Z3_mk_bvsle`, `Z3_mk_bvuge`, `Z3_mk_bvsge`, `Z3_mk_bvugt`, `Z3_mk_bvsgt`, `Z3_mk_concat`, `Z3_mk_extract`, `Z3_mk_sign_ext`, `Z3_mk_zero_ext`, `Z3_mk_bvshl`, `Z3_mk_bvlshr`, `Z3_mk_bvashr`.

Floating point: `Z3_mk_fpa_rna`, `Z3_mk_fpa_rne`, `Z3_mk_fpa_rtp`, `Z3_mk_fpa_rtn`, `Z3_mk_fpa_rtz`, `Z3_mk_fpa_neg`, `Z3_mk_fpa_add`, `Z3_mk_fpa_sub`, `Z3_mk_fpa_mul`, `Z3_mk_fpa_div`, `Z3_mk_fpa_lt`, `Z3_mk_fpa_gt`.

Strings/sequences: `Z3_mk_seq_concat`, `Z3_is_seq_sort`, `Z3_mk_re_concat`, `Z3_mk_re_union`, `Z3_is_re_sort`.

Profile: a property-directed/solver-backed MBA simplifier - builds bitvector/FPA/seq terms, asserts them to one solver, asks for a model to test candidate equivalences (timeouts controlled by `MBA_Z3_TIMEOUT` / `MBA_Z3_ASSUME_TIMEOUTS_CORRECT` config strings in goomba).

No other module in the install references libz3 in any form (0 of the other 270 PEs).

## 4. Version string inside libz3.dll

- Embedded version: **"Z3 4.15.3.0"** (in .rdata, e.g. @0xda036b inside a type-error message block and @0xde90f3 before "Please file an issue with this message"; this is the string `Z3_get_full_version` returns).
- Strongest provenance: PDB path in .rdata @0xe2a962 - `C:\repos\third_party\z3\z3-z3-4.15.3\build\win32_x64\libz3.pdb` (Microsoft build of upstream Z3, version tag `z3-4.15.3`).
- Two internal printer strings also contain "Z3 version" but describe AST print modes, not the release: "Z3 version 1.x pretty printer", "Z3 version 2.x (x <= 16) pretty printer".
- No VS_VERSIONINFO resource, so the version is only recoverable from these strings.
