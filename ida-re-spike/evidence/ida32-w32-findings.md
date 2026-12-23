# ida32-w32: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w32\proj` (`ida32w32`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap, decompiled by name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual addresses (image base
`0x100000000` for both builds).

## Selection check

Each name was taken from `ida32-dll-exports.txt`, intersected with the ida.dll twins that have
evidence files in `dll-decomp\`, and checked against the already-compared set (all `ida32*-findings.md`
files plus every backticked symbol in the report): none of the eight appears in that set
(report=0, findings=0 for each). For each, the twin evidence file exists, and this round's own
ida.dll decompilation is body-identical to the stored evidence file except one callee-resolution
line in `udt_type_data_t__deduplicate_members` (`func_0x0001003afc60` stored vs `qfree` now
resolved; same address) - provenance column below.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `declaration_compiler_t__compile` | `0x1002ef590` | `0x1002fbc30` | 18 | width-only | `dll_declaration_compiler_t__compile_1002fbc30.c` (body-identical) |
| `func_item_iterator_decode_prev_insn` | `0x100218690` | `0x1002235e0` | 49 | width-only | `dll_func_item_iterator_decode_prev_insn_1002235e0.c` (body-identical) |
| `func_item_iterator_succ` | `0x1002188e0` | `0x1002239c0` | 78 | width-only | `dll_func_item_iterator_succ_1002239c0.c` (body-identical) |
| `idaplace_t__makeplace` | `0x1000a26a0` | `0x1000a5a30` | 4 | width-only | `dll_idaplace_t__makeplace_1000a5a30.c` (body-identical) |
| `lochist_t_get_current` | `0x100048e20` | `0x100049680` | 12 | width-only (0 code diffs; alias of `is_control_tty`) | `dll_lochist_t_get_current_100049680.c` (body-identical) |
| `simpleline_place_t__serialize` | `0x1001177b0` | `0x10011db10` | 0 | identical | `dll_simpleline_place_t__serialize_10011db10.c` (body-identical) |
| `tiplace_t__toea` | `0x10004b930` | `0x10004c1d0` | 6 | width-only (alias of `simpleline_place_t__toea`) | `dll_tiplace_t__toea_10004c1d0.c` (body-identical) |
| `udt_type_data_t__deduplicate_members` | `0x1000df4f0` | `0x1000e3120` | 4 | width-only | `dll_udt_type_data_t__deduplicate_members_1000e3120.c` (one callee-name line) |

Total: 171 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), symbols
`FUN_*`/`func_0x*`/`...Ram*`/`UNK_*`/`DAT_*`/`LAB_*`/labels/`xVarN`/`param_N`/stack locals
collapsed, comments and `//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w32\diff-all.txt`; script `zerg-work\ida32-w32\normdiff.py`.

- **declaration_compiler_t__compile** (18): engine-context global `+0x748` vs `+0x688`, plus
  `code_r0x...` label names only; every statement, branch and call is identical.
- **func_item_iterator_decode_prev_insn** (49): same iterator algorithm with 32-bit layout:
  function-entry vector count/base at `+0x10`/`+0x88` with 0x10-byte elements (ida.dll) vs
  `+0x68`/`+0x1c` with 8-byte elements (ida32); element second field read at `+8` vs `+4`;
  index field is a 4-byte load at `+8` (ida.dll) vs an 8-byte `PARAM[1]` load whose low dword is
  used (ida32); the cached-EA field is 8 bytes at `+0x20` vs 4 bytes at `+0x18`; engine global
  `+0x668` vs `+0x5a8`. Same `decode_insn` call, same `(VAR & 0x600)` state tests, same
  break/return paths.
- **func_item_iterator_succ** (78): same class of 32-bit layout changes as above
  (`+0x668`/`+0x5a8` engine global, vector count/base `+0x10`/`+0x88` vs `+0x68`/`+0x1c`,
  element stride 0x10 vs 8, cached-EA field `+0x20` vs `+0x18`, BADADDR `0xffffffffffffffff`
  vs `0xffffffff`). The guarded element fetch (ida32 computes the element only when
  `-1 < idx < count` then dereferences it; ida.dll dereferences the object pointer when out of
  range and returns the element otherwise) is the same value expression for the element's first
  field - width-only, same short-circuit outcome.
- **idaplace_t__makeplace** (4): fourth parameter `undefined8` vs `undefined4` (EA width) and the
  EA store `VAR[2] = PARAM` (8-byte) vs `*(undefined4 *)(VAR + 2) = PARAM` (4-byte) at the same
  struct offset; the vtable store and the 4-byte field store above it are identical.
- **lochist_t_get_current** (12): both builds return 0. ICF alias: the export resolves to
  `is_control_tty` in both builds (shared address with lochist_t_current_index/size,
  qwait_timed, simpleline_place_t__enter). All 12 diff lines are decompiler comment lines
  carrying the address and export ordinals (each ida32 ordinal is one lower); 0 code diffs.
- **simpleline_place_t__serialize** (0): normalized decompilations are identical.
- **tiplace_t__toea** (6): ICF alias of `simpleline_place_t__toea` in both builds; the only code
  diff is the returned BADADDR constant `0xffffffffffffffff` vs `0xffffffff`, the other lines
  are address/ordinal comments.
- **udt_type_data_t__deduplicate_members** (4): `udm_t` element stride `0x90` (ida.dll) vs
  `0x80` (ida32) in the member-array walk (`base + index*stride` and the loop increment); the
  dedup loop body, comparisons and stores are identical.

## Evidence

- Workspace: `C:\Users\palaa\code\zerg-work\ida32-w32\` (proj, decomp32, decomp64, logs,
  normdiff.py, diff-all.txt).
- Import logs: `logs\import-ida32.log`, `logs\import-ida64.log`; decompile logs:
  `logs\decomp-ida32.log`, `logs\decomp-ida64.log`.
- Twin .c files under `ida-re\evidence\dll-decomp\` as listed in the table.
