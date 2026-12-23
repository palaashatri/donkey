# ida32-w113: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w113 (swarm, private Ghidra 12.2 project `zerg-work\ida32-w113\ghidra-proj\ida32w113`,
one import each of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25). Scope: eight
`ida32.dll` exports NOT yet compared in the 120-round ida32 record (923 unique exports, ending at
F703), each with an `ida.dll` twin decompile already in `ida-re/evidence/dll-decomp`.

## Candidate selection and verification

Candidates were drawn from `ida-re/evidence/ida32-dll-exports.txt` (1,896 exports) intersected
with the exports that have an `ida.dll` twin evidence file (`dll_<name>_<addr>.c` in `dll-decomp`
whose resolved address is in the ida.dll image range, i.e. >= `0x100000000`; 1,772 names
qualify). Each of the eight chosen names was then verified NOT to be in the already-compared
record:

- zero whole-token mentions (`(?<![A-Za-z0-9_])name(?![A-Za-z0-9_])`) across ALL ida32 record
  files in `ida-re/evidence` (`ida32-w*-findings.md` w1-w112, `ida32core/ida32more/ida32next/
  ida32next2-findings.md`, `ida32-verdicts-findings.md`, `ida32-ranking.md`; the exports list
  itself excluded);
- zero mentions of the name on any `ida32` line of the report
  `ida-re/report/ida-pro-reverse-engineering.md`;
- zero mentions of the name on any `ida32` line of `swarm-board.md`.

Selection was computed with `zerg-work\ida32-w113\work\select_candidates.py` and re-checked
per-name with `work\verify_choice.py`.

| export | ida32 entry | ida.dll twin evidence |
|---|---|---|
| `get_config_value` | `0x100295d00` | `dll_get_config_value_1002a1b00.c` |
| `get_cp_validity` | `0x100094660` | `dll_get_cp_validity_1000974d0.c` |
| `get_dbctx_qty` | `0x10009c2b0` | `dll_get_dbctx_qty_10009f440.c` |
| `get_debug_name_ea` | `0x100094700` | `dll_get_debug_name_ea_100097570.c` |
| `get_default_reftype` | `0x1000c0410` | `dll_get_default_reftype_1000c3ed0.c` |
| `del_aflags` | `0x1000795d0` | `dll_del_aflags_10007bdd0.c` |
| `get_error_string` | `0x1003a4d50` | `dll_get_error_string_1003b3d70.c` |
| `get_hidden_range_qty` | `0x100079ec0` | `dll_get_hidden_range_qty_10007c760.c` |

## Method

1. Both DLLs imported once each into the private project (`C:\Program Files\IDA Professional 9.3\`),
   `-noanalysis`.
2. One `-process -noanalysis` run per program with
   `ida-re\tools\ghidra-scripts\DecompileSelected.java` decompiling the eight exports by name.
   Fresh decompiles in `zerg-work\ida32-w113\decomp-ida32\` and `decomp-ida64\`.
3. Pairs diffed with `zerg-work\ida32-w113\work\diff_pairs.py` (same normalization lineage as the
   ida32core/ida32-w112 rounds): drop the generated header; strip comments; collapse
   `FUN/func/DAT/UNK/LAB/..._<addr>` symbols, `func_0x...` names, `*Ram<addr>` globals,
   `(ram, 0x...)`, stack temporaries and any hex constant >= `0x100000000` (and image-range
   `0x10000000..0x1fffffff` values) to placeholders; then a "width" pass that also collapses C
   integer type keywords, BADADDR forms, `CONCAT31/44/22` and `pack_*`. "Diff lines" = +/- lines
   of the unified diff, headers excluded.
4. Provenance: each fresh ida.dll decompile was compared with the stored `dll-decomp` evidence
   under the same normalization - 7 of 8 are 0 diff lines; `get_default_reftype` differs by 2
   lines only because the stored evidence resolves the callee `0x10007c520` as
   `get_data_elsize` while the fresh run prints `func_0x00010007c520` (same address, symbol
   resolution only). All ida64 addresses match the stored evidence file names exactly.

## Summary

| export | ida32 address | ida.dll address | normalized equal | diff lines (std) | raw diff | verdict |
|---|---|---|---|---|---|---|
| `get_config_value` | `0x100295d00` | `0x1002a1b00` | no | 2 | 4 | width only (context pointer 0x5a8 -> 0x668) |
| `get_cp_validity` | `0x100094660` | `0x1000974d0` | YES | 0 | 4 | identical |
| `get_dbctx_qty` | `0x10009c2b0` | `0x10009f440` | YES | 0 | 8 | identical |
| `get_debug_name_ea` | `0x100094700` | `0x100097570` | no | 16 | 38 | width only (BADADDR, context/struct offsets) |
| `get_default_reftype` | `0x1000c0410` | `0x1000c3ed0` | no | 48 | 54 | width only (EA width, offsets, CONCAT71 junk) |
| `del_aflags` | `0x1000795d0` | `0x10007bdd0` | no | 26 | 45 | width only (key width 4 vs 8, offsets, De Morgan) |
| `get_error_string` | `0x1003a4d50` | `0x1003b3d70` | YES | 0 | 2 | identical |
| `get_hidden_range_qty` | `0x100079ec0` | `0x10007c760` | no | 2 | 4 | width only (context/struct offsets) |

Total: 94 normalized diff lines (159 raw). No pair shows a logic difference. The
logic-differing set stays at SEVEN (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Per-export notes

### get_config_value (ida32 0x100295d00, ida.dll 0x1002a1b00) - 2 std diff lines

- One thunk line: `*(longlong *)(ctx + 0x5a8) + 0x28` in ida32 vs `+ 0x668` in ida64 - the
  standard engine-context shift. Same callee shape `(param_1,param_2,ctx+0x28,&UNK,0x77)`.

### get_cp_validity (ida32 0x100094660, ida.dll 0x1000974d0) - IDENTICAL

- 0 normalized diff lines. Only image addresses of the global context and the helper callee
  differ (`FUN_1001c98b0` vs `FUN_1001d24a0`). Same loop over the codepage rangeset
  (`+0x30`/`+0x38` fields), same `0xffffffff` sentinel handling.

### get_dbctx_qty (ida32 0x10009c2b0, ida.dll 0x10009f440) - IDENTICAL

- 0 normalized diff lines; only the context global address differs.

### get_debug_name_ea (ida32 0x100094700, ida.dll 0x100097570) - 16 std diff lines

- BADADDR returns `0xffffffff` vs `-1` (width).
- Context pointer `+0x5a8` -> `+0x668`; struct offsets `+0x5d8` -> `+0x698` and `+0x48` -> `+0x50`
  (the debug-name map grows by pointer-sized members).
- Two `code_r0x...` label addresses differ (image addresses, same control flow); final return
  `(T)plVar10[7]` vs `plVar10[7]` is a cast rendering only.

### get_default_reftype (ida32 0x1000c0410, ida.dll 0x1000c3ed0) - 48 std diff lines

- Parameter EA is `undefined4` in ida32 vs `undefined8` in ida64; context `+0x5a8` -> `+0x668`;
  struct offsets `+0x4f0` -> `+0x538` and `+0x17` -> `+0x2b`.
- The recovered arithmetic is the same: `(bits + 7 + sign-adjust) >> 3` times the element size
  from `get_data_elsize`; ida32 keeps the product in one `uint`, ida64 splits it into
  `uVar3` (bytes) and `uVar8` (bytes * elsize). Comparisons `== 1`, `== 2`, `< 5`, `< 9` are on
  that same product in both builds.
- The only constant-level residual is the high part of `CONCAT71`: ida32 uses
  `(uint3)(uVar4 >> 8)`, ida64 `(uint3)(iVar2 >> 0xb)` (iVar2 = bit count). This is the
  decompiler's model of uninitialized upper bits of the return register - the meaningful low
  byte is identical in every branch (returns 10, 1, 2, 9). Not a logic difference.

### del_aflags (ida32 0x1000795d0, ida.dll 0x10007bdd0) - 26 std diff lines

- B-tree key compare: ida32 reads the 4-byte key `*(uint *)(node + 0x1c)` and takes
  `uint param_1`; ida64 reads the 8-byte key `node[4]` (`+0x20`) and takes `ulonglong param_1` -
  same comparison on the same value, width of `ea_t`/aflags.
- Context `+0x5a8` -> `+0x668`; tree root `[0x97]` -> `[0x9d]`; rangeset `+0x65` -> `+0x66`.
- Stack: ida32 passes a 16-byte `auStackX_18` directly; ida64 materializes `uStackX_10 = 0` and
  `uStackX_8 = param_1` and passes `&uStackX_8` - the same call `(key, tree, node, 0xd)` with
  different stack-slot rendering (4-byte vs 8-byte key argument).
- Final condition is De Morgan-inverted (`if ((c==0 && lVar5==0) || cb==0) return; call;` vs
  `if ((c!=0 || lVar5!=0) && cb!=0) call; return;`) - logically equivalent.

### get_error_string (ida32 0x1003a4d50, ida.dll 0x1003b3d70) - IDENTICAL

- 0 normalized diff lines; only the context global address differs.

### get_hidden_range_qty (ida32 0x100079ec0, ida.dll 0x10007c760) - 2 std diff lines

- Context pointer `+0x5a8` -> `+0x668` and the hidden-range container field `+0x488` ->
  `+0x4b8` (pointer-sized members). Same null check and return.

## Verdict

All eight pairs are width-only or identical. Unique ida32.dll exports directly compared:
923 + 8 = **931**. Logic-differing set unchanged at seven.
