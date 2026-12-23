# ida32-w33: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w33\proj` (`ida32w33`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap, decompiled by name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual addresses (image base
`0x100000000` for both builds).

## Selection check

Each name was taken from `ida32-dll-exports.txt`, intersected with the ida.dll twins that have
evidence files in `dll-decomp\`, and checked against the already-compared set (all `ida32*-findings.md`
files plus every mention in the report, whole-word matched, plus `ida32-ranking.md`): none of the
eight appears in that set (0 hits for each). For each, the twin evidence file exists, and this
round's own ida.dll decompilation is body-identical to the stored evidence file except two
callee-name lines in `udt_type_data_t__get_best_fit_member` (stored `qfree()` vs `FUN()` now
unresolved; same call sites) - provenance column below.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `cfgopt_t__apply3` | `0x10030afd0` | `0x1003186e0` | 25 | width-only | `dll_cfgopt_t__apply3_1003186e0.c` (body-identical) |
| `declaration_compiler_t__compile2` | `0x1002ef5a0` | `0x1002fbc40` | 26 | width-only | `dll_declaration_compiler_t__compile2_1002fbc40.c` (body-identical) |
| `declaration_compiler_t__parse_decl2` | `0x1002ef660` | `0x1002fbd00` | 8 | width-only | `dll_declaration_compiler_t__parse_decl2_1002fbd00.c` (body-identical) |
| `declaration_compiler_t__set_smart_pointers` | `0x1002efbe0` | `0x1002fc280` | 0 | identical | `dll_declaration_compiler_t__set_smart_pointers_1002fc280.c` (body-identical) |
| `enum_type_data_t__set_value_repr` | `0x100180c20` | `0x100188340` | 0 | identical | `dll_enum_type_data_t__set_value_repr_100188340.c` (body-identical) |
| `idaplace_t__generate` | `0x1000a2410` | `0x1000a5790` | 34 | width-only | `dll_idaplace_t__generate_1000a5790.c` (body-identical) |
| `tiplace_t__next` | `0x1001210c0` | `0x1001275b0` | 20 | width-only | `dll_tiplace_t__next_1001275b0.c` (body-identical) |
| `udt_type_data_t__get_best_fit_member` | `0x1000df650` | `0x1000e3290` | 32 | width-only | `dll_udt_type_data_t__get_best_fit_member_1000e3290.c` (two callee-name lines) |

Total: 145 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 285 + 8 = 293.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), symbols
`FUN_*`/`func_0x*`/`...Ram*`/`UNK_*`/`DAT_*`/`LAB_*`/labels/`xVarN`/`param_N`/stack locals
collapsed, comments and `//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w33\diff-all.txt`; script `zerg-work\ida32-w33\normdiff.py`.

- **cfgopt_t__apply3** (25): `param_4` typed `uint *` (ida32) vs `int *` (ida.dll); case 2 reads
  the value as a 4-byte load vs an 8-byte load truncated to `uint` (same low dword); the
  0x2000000 store re-reads `*param_4` in ida.dll but reuses the already-loaded value in ida32
  (no call or write intervenes, so the value is provably the same); the case-6 indirect call's
  third argument is at byte `+0x40` (ida32, `param_4+0x10`) vs `+0x48` (ida.dll, `param_4+0x12`)
  - one 8-byte field difference in the caller struct; remaining lines are code labels. Same
  switch cases, calls and returns.
- **declaration_compiler_t__compile2** (26): four exception-state constants are full code
  addresses stored as low dword + `1` high dword: `0x1002bfc8e`/`0x1002cb83e`,
  `0x1002bfcd7`/`0x1002cb887`, `0x1002bfce8`/`0x1002cb898`, `0x1002bfd0b`/`0x1002cb8bb`. Each
  RVA lies in `.text` and the code at that RVA is the same instruction sequence in both DLLs
  (three are byte-identical over 16 bytes; the second differs only in a call displacement,
  checked with pefile), so the constants name the same code locations under different layout;
  plus engine context `RAM+0x748` vs `+0x688` (0xc0 kernel shift) and code labels.
- **declaration_compiler_t__parse_decl2** (8): four pairs of code-label names only; every
  statement, branch and call identical.
- **declaration_compiler_t__set_smart_pointers** (0): normalized decompilations identical. Raw
  text differs only in address/ordinal comment lines, unresolved callee addresses and one
  `.rdata` constant reference (`UNK_10197b730` vs `UNK_101993de0` - same object, shifted build
  address).
- **enum_type_data_t__set_value_repr** (0): normalized decompilations identical; raw text
  differs only in the address/ordinal comment lines.
- **idaplace_t__generate** (34): EA load 8 vs 4 bytes (`*(undefined8*)` vs `*(undefined4*)`);
  engine context `RAM+0x668` vs `+0x5a8`; place sub-object `+0x538` vs `+0x4f0`; fields `+0xb8`
  vs `+0x60`, `+0x110/+0x114/+0x118` vs `+0x108/+0x10c/+0x110`, `+0x2c/+0x40/+0xbc` vs
  `+0x24/+0x24/+0x64`; netnode handle read 8 vs 4 bytes; one global at `RAM+0x258` vs `RAM+0x200`
  (0x58 shift). Same calls (`generate_disassembly`, `netnode_charval`, `get_item_color`) and
  same branch structure.
- **tiplace_t__next** (20): engine context `RAM+0x658` vs `+0x598` (0xc0 kernel shift); all
  other lines are code labels. Iterator logic, comparisons and returns identical.
- **udt_type_data_t__get_best_fit_member** (32): `udm_t` element stride `0x90` (ida.dll) vs
  `0x80` (ida32) - the same stride difference recorded for `udt_type_data_t__deduplicate_members`
  in F494; the signed-division-by-0x90 magic sequence collapses to a plain `>> 7` (division by
  0x80) in ida32; EA parameter `ulonglong` vs `uint` (with `(ulonglong)` casts on `PARAM * 8`);
  engine context `RAM+0x668` vs `+0x5a8` and `RAM+0x700` vs `+0x640`. Same loop body,
  comparisons, `interr(0xbd7)` call and returns.

## Evidence

- Workspace: `C:\Users\palaa\code\zerg-work\ida32-w33\` (proj, decomp32, decomp64, logs,
  normdiff.py, provcheck.py, constprobe.py, diff-all.txt).
- Import logs: `logs\import-ida32.log`, `logs\import-ida64.log`; decompile logs:
  `logs\decomp-ida32.log`, `logs\decomp-ida64.log`.
- Twin .c files under `ida-re\evidence\dll-decomp\` as listed in the table.
