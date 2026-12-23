# ida32-w118: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w118 (swarm worker, private workspace `zerg-work\ida32-w118`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

The report's ida32 F-entries plus every `ida32*-findings.md` were searched for each candidate
(exact-token match); candidates appearing in any ida32 comparison were rejected. The eight below
do not appear in any ida32 round (see `select_candidates.py`: 673 of 1,896 exports remain
unpaired under this filter), are not among the seven known logic-differing exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll), and each has an ida.dll twin decompile in `dll-decomp`:

| export | ida.dll evidence file |
|---|---|
| get_utf8_char | dll_get_utf8_char_1003b2f10.c |
| skip_utf8 | dll_skip_utf8_1003b35c0.c |
| bookmarks_t_find_index | dll_bookmarks_t_find_index_100103460.c |
| search_path | dll_search_path_1003b6bd0.c |
| get_special_folder | dll_get_special_folder_1003b6730.c |
| unpack_dw | dll_unpack_dw_1003b8070.c |
| rangeset_t_prev_range | dll_rangeset_t_prev_range_1003c5450.c |
| navstack_t_set_current | dll_navstack_t_set_current_100104150.c |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w118\proj\ida32w118`, ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, x86:LE:64:default:windows, 8 GB heap
   via MAXMEM, JAVA_HOME jdk-25.0.5.103).
2. Two `-process` runs with `DecompileSelected.java` (scriptPath `ida-re\tools\ghidra-scripts`),
   decompiling the same eight names from each build. Outputs: `decomp32\`, `decomp64\`.
3. Normalized unified diff (`normalize_diff.py` in this workspace) with exactly the earlier
   rounds' rules: `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`,
   `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders;
   3-line file header dropped. "Diff lines" = +/- lines excluding diff headers.
4. All eight fresh ida.dll decompiles resolve to exactly the addresses in the stored evidence
   file names (e.g. get_utf8_char @ 0x1003b2f10), confirming the evidence files are ida.dll
   decompiles.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| get_utf8_char | `0x1003a3ef0` | `0x1003b2f10` | 2 | identical (comment/address line only) |
| skip_utf8 | `0x1003a45a0` | `0x1003b35c0` | 8 | width only |
| bookmarks_t_find_index | `0x1000fd7a0` | `0x100103460` | 32 | width only |
| search_path | `0x1003a7ba0` | `0x1003b6bd0` | 6 | width only |
| get_special_folder | `0x1003a7700` | `0x1003b6730` | 12 | width only |
| unpack_dw | `0x1003a9040` | `0x1003b8070` | 2 | identical (comment/address line only) |
| rangeset_t_prev_range | `0x1003b6370` | `0x1003c5450` | 22 | width only |
| navstack_t_set_current | `0x1000fe480` | `0x100104150` | 12 | width only |

Total 96 normalized diff lines. Every non-comment difference is an address-size effect; no
logic difference in any of the eight.

## Per-export notes

- **get_utf8_char** (ida32 0x1003a3ef0, ida 0x1003b2f10) - 2 diff lines: only the decompiler's
  `/* addr size name */` comment line (0x3a3ef0/833 vs 0x3b2f10/834). Code identical.
- **skip_utf8** (0x1003a45a0 vs 0x1003b35c0) - 8 diff lines: comment line plus the internal
  join label `code_r0x...` address (0x1003a46f7 vs 0x1003b3717) at three sites. Same UTF-8
  continuation-byte loop and same `(uint)bVar1` masking.
- **bookmarks_t_find_index** (0x1000fd7a0 vs 0x100103460) - 32 diff lines: stack-slot widths
  (`undefined8 uStackX_20` vs `undefined4 auStackX_20[2]`, `undefined8 uStack_88` vs
  `undefined4 uStack_88`), the flag byte moving from `bStack_7c` to `bStack_80` because the
  8-byte EA slot shrank to 4, the global data pointer (`uRam...101fc2c48` vs `uRam...101fddb40`),
  and join-label addresses. Copies `uStackX_20 = uStack_88` vs `auStackX_20[0] = uStack_88` are
  the same EA-sized element of the arguments struct passed to the same two callees with the
  same arguments (1, 0x41) and the same binary-search/`callui(0xbb,...)` flow.
- **search_path** (0x1003a7ba0 vs 0x1003b6bd0) - 6 diff lines: comment line plus the
  `code_r0x...` join label (0x1003a7cbf vs 0x1003b6cef) at two sites. Same stack cookie check
  and same `qfileexist` loop.
- **get_special_folder** (0x1003a7700 vs 0x1003b6730) - 12 diff lines: comment line, the lazy
  function-pointer global (`pcRam0000000101fcb650` vs `pcRam0000000101fe6540` - a data address),
  and join-label addresses. Same `0x103 < param_2` bound, same `LoadLibraryA`/`GetProcAddress`
  one-time init and same `(*fp)(0,param_3,0,0)` call.
- **unpack_dw** (0x1003a9040 vs 0x1003b8070) - 2 diff lines: comment line only. Code identical
  (same packed-dword loop over `*param_1`).
- **rangeset_t_prev_range** (0x1003b6370 vs 0x1003c5450) - 22 diff lines: the return type is
  `int` vs `longlong` and the search key `uint` vs `ulonglong` (EA-sized); rangeset entries are
  8-byte (two 4-byte EA fields) vs 0x10-byte (two 8-byte EA fields), so the index mask is
  `(<<3)>>3` vs `(<<4)>>4`, stride 8 vs 0x10, key at `+4` vs `+8`, cursor arithmetic `-8`/`-4`
  vs `-0x10`/`-8`, and the returned value `*(int *)(lVar4-4)-1` vs
  `*(longlong *)(lVar4-8)-1`. Same binary search over the sorted rangeset, same miss path.
- **navstack_t_set_current** (0x1000fe480 vs 0x100104150) - 12 diff lines: parameter pointer
  type `undefined4 *` vs `undefined8 *`, the stack temp `undefined4 auStackX_20[2]` vs
  `undefined8 uStackX_8`, the kernel global at `+0x5a8` (ida32) vs `+0x668` (ida.dll) - the
  known -0xc0 kernel-object shift - and the EA copy `auStackX_20[0] = *param_1` vs
  `uStackX_8 = *param_1`. Same `+0x38` null check, same callback invocation and same
  `param_3`-gated setter path.

## Artifacts

- Decompiles: `zerg-work\ida32-w118\decomp32\`, `decomp64\`
- Normalized diff log: `zerg-work\ida32-w118\diff-report.txt`
- Normalizer: `zerg-work\ida32-w118\normalize_diff.py`
- Candidate selection: `zerg-work\ida32-w118\select_candidates.py`
- Private Ghidra project: `zerg-work\ida32-w118\proj\ida32w118`
