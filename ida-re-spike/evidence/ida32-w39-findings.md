# ida32-w39: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w39\proj` (`ida32w39`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`),
decompiled by name with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual
addresses (image base `0x100000000` for both builds).

## Selection check

Pool: the 1,896 names in `ida32-dll-exports.txt`, restricted to names with an ida.dll twin evidence
file `dll_<name>_<addr>.c` in `dll-decomp\` (1,880 names). Each pool name was checked against the
already-compared corpus (all `ida32*.md` findings files plus the full report text, whole-word
matched): 48 names remain unmentioned. Each of the eight chosen names was then verified by a
whole-word search across every `.md`/`.txt` in `ida-re\evidence` (excluding the export tables and the
raw string dump): **NONE of them appears in any comparison document**. All eight are exported by both
builds. Names chosen (the remaining members of the three place_t families plus lochist_t):
`tiplace_t__adjust`, `tiplace_t__deserialize`, `tiplace_t__generate`, `tiplace_t__makeplace`,
`idaplace_t__compare2`, `idaplace_t__print`, `simpleline_place_t__makeplace`, `lochist_t_save`.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `tiplace_t__adjust` | `0x1001209d0` | `0x100126ed0` | 0 | identical | `dll_tiplace_t__adjust_100126ed0.c` (body-identical) |
| `tiplace_t__deserialize` | `0x100120d20` | `0x100127220` | 0 | identical | `dll_tiplace_t__deserialize_100127220.c` (body-identical) |
| `tiplace_t__generate` | `0x100120eb0` | `0x1001273b0` | 0 | identical | `dll_tiplace_t__generate_1001273b0.c` (body-identical) |
| `tiplace_t__makeplace` | `0x100121000` | `0x100127500` | 14 | width-only (`uint` vs `ulonglong` EA argument and its casts) | `dll_tiplace_t__makeplace_100127500.c` (body-identical) |
| `idaplace_t__compare2` | `0x1000a21f0` | `0x1000a5530` | 4 | width-only (`uint` vs `ulonglong` field at +0x10) | `dll_idaplace_t__compare2_1000a5530.c` (body-identical; resolves to the `idaplace_t__compare` alias in both) |
| `idaplace_t__print` | `0x1000a2740` | `0x1000a5ad0` | 8 | width-only (4- vs 8-byte EA, -0xc0 kernel-global shift, pointer-shrunk struct offsets) | `dll_idaplace_t__print_1000a5ad0.c` (body-identical) |
| `simpleline_place_t__makeplace` | `0x1001176c0` | `0x10011da20` | 0 | identical | `dll_simpleline_place_t__makeplace_10011da20.c` (body-identical) |
| `lochist_t_save` | `0x10002b230` | `0x10002b380` | 0 | identical (ICF-shared no-op stub in both) | `dll_lochist_t_save_10002b380.c` (body-identical) |

Total: 26 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 333 + 8 = 341.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), `FUN_*`/
`func_0x*`/`UNK_*`/`DAT_*`/`LAB_*`/`*Ram*` and `_DAT_*` names collapsed, `xVarN`/`param_N`/
stack locals renamed, comments and `//` headers dropped, whitespace and statement layout collapsed.
Full unified diffs in `C:\Users\palaa\code\zerg-work\ida32-w39\diffs\`; script
`C:\Users\palaa\code\zerg-work\ida32-w39\normdiff.ps1`.

- **tiplace_t__adjust** (0): identical body in both builds - the two early-outs on
  `param_2[2] == 0` / vtable `+0x18` count, the `interr(0xbb1)` + `swi(3)` trap when the type
  index is 0, the `0xfffffffffffffffe` / `0xffffffff` sentinels, and the `FUN_*` lookup and
  `uStackX_10` min-update. Only callee addresses differ.
- **tiplace_t__deserialize** (0): identical - `unpack_dd` into `+8`, `unpack_dd` into `+0x10`,
  `unpack_dq` into `+0x18`, cursor write-back, `return 1` / `return 0` on the
  `*param_2 < param_3` guard. Both builds already use the 8-byte `dq` for the third field.
- **tiplace_t__generate** (0): identical - `*param_4 = 6`, `*param_3 = 0`, the
  `FUN_10011fdf0` constructor from `param_6` and the 8-byte `+0x18` field, `FUN_100126180`
  formatting, the `param_6+0x38`/`+0x3b` branch selecting `FUN_100122510` or
  `FUN_100122940(mask 0x40000)`, the three `qfree` cleanups and the destructor. Only callee
  addresses differ; provenance shows one `qfree` vs `func_` symbol-name artifact (below).
- **tiplace_t__makeplace** (14): same `param_3 >> 0xc` index, same `qalloc_or_throw(0x20)`,
  same null return, same `param_2[2] == 0` / vtable-count branch, same `param_2[1] + index*4`
  element read, same `iVar1 = 0` fallback, same vtable store and fields at `+8`/`+0x10`/`+0x18`.
  The only differences are the parameter type (`uint` vs `ulonglong`) and the casts that
  follow from it (`(ulonglong)uVar3` vs `uVar3`, `uVar3 + 1` vs `(int)uVar3 + 1`,
  `param_3 & 0xfff` vs `(uint)param_3 & 0xfff`) - the 4- vs 8-byte EA argument.
- **idaplace_t__compare2** (4): both builds are the same two-branch comparator over the field at
  `+0x10`, returning `0` / `0xffffffff` / `1`; the field is read as `uint` in ida32 and
  `ulonglong` in ida.dll (EA width). `compare2` and `compare` are aliases at one address in
  both builds.
- **idaplace_t__print** (8): same call chain - `FUN_*(*db_info, 0x30)` then
  `FUN_10008cb30`/`FUN_10008f920` to render the address into the stack qstring, then the
  formatted `FUN_10002cae0`/`FUN_10002cc20(stream, fmt, width, ea, text)` and the conditional
  free. Differences: the EA local is `undefined4` vs `undefined8`; `db_info` is loaded from
  kernel global `+0x5a8` vs `+0x668` (the known -0xc0 kernel-struct shift, F315/F340); and the
  width argument reads `*(int *)(db_info[3] + 8)` vs `+0x18` - a member offset inside the
  pointer-shrunk 32-bit structure, the same struct-member-shrink class as F315/F341/F384. Same
  expression (`* 2`), same argument position.
- **simpleline_place_t__makeplace** (0): identical - `qalloc_or_throw(0x18)`, the null path
  writing `param_4`/`param_3` through the ICF stub globals, else vtable store and the
  `+8`/`+0x10` fields zeroed then set.
- **lochist_t_save** (0): both builds resolve to the same ICF-shared no-op stub
  (`_guard_check_icall` / `lochist_t_save` / `lochist_t_jump` / ... aliases at one address) whose
  only statement is `return;`. Same aliasing pattern in both builds.

## Provenance

My ida.dll decompilations match the stored `dll-decomp` evidence after normalization with
**0 diff lines for seven of eight**; `tiplace_t__generate` shows 6 lines that are purely a
symbol-resolution artifact of the `-noanalysis` import (my side renders the unresolved
`qfree` thunk as `func_0x...`, the stored evidence resolved it to `qfree`; same three call
sites, same arguments). Diffs under `zerg-work\ida32-w39\prov\`. Raw output is in
`zerg-work\ida32-w39\decomp32` / `decomp64`, headless logs in `logs\`.

[done]
