# ida32-w114: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w114 (swarm worker). Scope: eight exports from `ida32-dll-exports.txt`, each
verified NOT already compared (no occurrence in any `ida-re/evidence/*.md` findings file and no
ida32 comparison mention in the report - the report references only their ida.dll-side
documentation, e.g. F22 for `term_plugins`, the callee list for `sha256_final`), and each with an
ida.dll twin evidence file in `ida-re/evidence/dll-decomp`.

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w114\proj` (`ida32w114`),
   ONE import each of `ida32.dll` and `ida.dll` with `-noanalysis` (PE loader,
   x86:LE:64:default:windows, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32\` / `decomp64\`.
3. Normalized unified diff (`normalize_diff.py`, same rules as the earlier rounds:
   `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
   `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders; 3-line file header dropped).
   Output: `diff-report.txt`. Diff lines = +/- lines excluding diff headers.
4. Second pass (`residual_check.py`) additionally normalized label/RVA comments
   (`code_r0x...`, `joined_r0x...`, `_UNK_1...`, `ram,0x...`, the `/* RVA n name */` header
   comment) and struct offsets (`+ 0xNN`), to expose any residual non-address difference.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `atob32` | `0x10191fde0` | `0x101937910` | 150 | width/offset only |
| `term_plugins` | `0x100115080` | `0x10011b260` | 8 | width/offset only |
| `num2str_uint64` | `0x1003aec60` | `0x1003bdc80` | 26 | identical after address normalization |
| `parse_pretty_size` | `0x1003c1f80` | `0x1003d2120` | 30 | width/offset only |
| `ediv` | `0x1003b9ab0` | `0x1003c8cc0` | 2 | identical after address normalization |
| `bf_set_key` | `0x1019257d0` | `0x10193d300` | 2 | identical after address normalization |
| `find_not_func` | `0x1001e4390` | `0x1001edab0` | 56 | width only (`ea_t`) |
| `sha256_final` | `0x1003c1260` | `0x1003d0290` | 6 | identical after address normalization |

None of the eight shows a logic difference. Every decompiled pair has the SAME line count in
both builds (253/253, 186/186, 140/140, 140/140, 87/87, 85/85, 79/79, 78/78) - the bodies are
isomorphic. After full address/offset normalization the residual diff is 0 lines for six of
eight; `term_plugins` leaves only one global-variable address, and `find_not_func` only
`ea_t`-width differences (below).

## Per-function notes

### atob32 (ida32 `0x10191fde0`, ida.dll `0x101937910`) - 150 diff lines
Every hunk is an address: control-flow labels (`code_r0x...`/`joined_r0x...`), the leading
`/* RVA size name */` comment, and the settings-block offset `lRam_ADDR + 0x410` (ida.dll) vs
`+ 0x368` (ida32) - a `-0xa8` struct shrink, the same field in both. All masks/values are
identical (`0x3000`, `0xe00`, `0xe0000`, `0x1c000`, ...). Residual after normalization: 0.

### term_plugins (ida32 `0x100115080`, ida.dll `0x10011b260`) - 8 diff lines
Kernel global `lRam_ADDR + 0x6b0` vs `+ 0x5f0` (`-0xc0`, the known kernel-struct shift), the
global-data address `uRam0000000101fddca8` vs `uRam0000000101fc2db8` (image layout), and the
header comment. Same 186-line body: identical plugin-list walk, mutex handling and calls.

### num2str_uint64 (ida32 `0x1003aec60`, ida.dll `0x1003bdc80`) - 26 diff lines
Only label addresses and the unreachable-block warning comments (addresses inside them).
Residual after normalization: 0 - the conversion loop is byte-for-byte the same source.

### parse_pretty_size (ida32 `0x1003c1f80`, ida.dll `0x1003d2120`) - 30 diff lines
Label addresses, one warning-comment address, and one global constant
`_UNK_10199d5e8` (ida.dll) vs `_UNK_101984d88` (ida32) - the same double constant at a
different image address. Residual after normalization: 0.

### ediv (ida32 `0x1003b9ab0`, ida.dll `0x1003c8cc0`) - 2 diff lines
Only the header comment (`/* 0x3c8cc0 385 ediv */` vs `/* 0x3b9ab0 384 ediv */`). Body
identical.

### bf_set_key (ida32 `0x1019257d0`, ida.dll `0x10193d300`) - 2 diff lines
Only the header comment. Body identical (same P-array/S-box mixing, same constant block use).

### find_not_func (ida32 `0x1001e4390`, ida.dll `0x1001edab0`) - 56 diff lines
Width-driven only:
- `uint find_not_func(uint param_1, uint param_2)` vs
  `ulonglong find_not_func(ulonglong param_1, uint param_2)` - `ea_t` is the first parameter
  and the return type; locals `uVar5`/`uVar7` are `uint` vs `ulonglong`.
- `callui(9,0,...)` out-parameters: two 4-byte slots (`auStackX_10`/`auStackX_8` as `uint[2]`)
  vs two 8-byte slots (`uStackX_18`/`uStackX_8`) - the same `ea_t` pair packed differently.
- BADADDR sentinels/comparisons `0xffffffff` vs `0xffffffffffffffff` (five sites).
- Kernel global `+0x5a8` vs `+0x668` (`-0xc0`) and function-table offset `+0x538` vs `+0x588`
  (`-0x50`).
- Local temp renumbering only (`uVar5`<->`uVar4`): the data flow is identical, including the
  final `return`.

### sha256_final (ida32 `0x1003c1260`, ida.dll `0x1003d0290`) - 6 diff lines
Only the header comment and one label address. Body identical.

## Cross-function pattern

The recurring `-0xc0` kernel-global shift (`term_plugins`, `find_not_func`), the per-struct
member shifts (`-0xa8` atob32 settings block, `-0x50` find_not_func function table), the
`ea_t`/BADADDR width changes and the 64-bit-only guards compiled out of the 32-bit build are
the same width-only signature established in F315/F341/F349 and later rounds. Running logic-
differing set stays at SEVEN: `init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`.

## Evidence

- Ghidra project: `C:\Users\palaa\code\zerg-work\ida32-w114\proj` (`ida32w114`)
- Decompilations: `zerg-work\ida32-w114\decomp32\` and `decomp64\` (16 .c files)
- Normalized diff: `zerg-work\ida32-w114\diff-report.txt`; residual check:
  `residual_check.py`; scripts `normalize_diff.py`, `pick_candidates.py`

[done] eight exports (atob32, term_plugins, num2str_uint64, parse_pretty_size, ediv, bf_set_key, find_not_func, sha256_final) compared: all width-only or identical, diff lines 150/8/26/30/2/2/56/6
