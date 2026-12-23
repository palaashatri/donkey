# ida32-w37: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w37\proj` (`ida32w37`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`),
decompiled by name with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual
addresses (image base `0x100000000` for both builds).

## Selection check

Pool: `ida32-dll-exports.txt` (1,896 exports), restricted to names with an ida.dll twin evidence
file `dll_<name>_<addr>.c` in `dll-decomp\` (1,772 names; the rest are ida32-only exports or exports
with no stored twin decompilation). Each pool name was then checked against the already-compared
set (all `ida32*.md` findings files plus the full report text, whole-word matched): 65 names remain
unmentioned. Each of the eight chosen names was additionally verified by a whole-word search across
every `.md`/`.txt` in `ida-re\evidence`: the only hits are the export tables (`ida-dll-exports.txt`,
`ida32-dll-exports.txt`, `gmcp-imports.txt`) and the string dump - i.e. **no comparison document
mentions any of them**. Names chosen (remaining core SDK surface - location types, declaration
compiler, merge handler, config options, instruction iterators):
`merge_handler_dump_merge_results`, `cfgopt_t__apply2`, `declaration_compiler_t__ctor`,
`declaration_compiler_t__dtor`, `declaration_compiler_t__set_pp_callbacks`,
`func_item_iterator_decode_preceding_insn`, `hexplace_t__compare2`, `hexplace_t__touval`.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `merge_handler_dump_merge_results` | `0x10002b230` | `0x10002b380` | 0 | identical (ICF-shared no-op stub `_guard_check_icall` in both) | `dll_merge_handler_dump_merge_results_10002b380.c` (body-identical) |
| `cfgopt_t__apply2` | `0x10030afb0` | `0x1003186c0` | 0 | identical | `dll_cfgopt_t__apply2_1003186c0.c` (body-identical) |
| `declaration_compiler_t__ctor` | `0x1002ef5b0` | `0x1002fbc50` | 0 | identical (callee addresses only) | `dll_declaration_compiler_t__ctor_1002fbc50.c` (body-identical) |
| `declaration_compiler_t__dtor` | `0x1002ef5f0` | `0x1002fbc90` | 0 | identical (callee addresses only) | `dll_declaration_compiler_t__dtor_1002fbc90.c` (body-identical) |
| `declaration_compiler_t__set_pp_callbacks` | `0x1002efad0` | `0x1002fc170` | 0 | identical (callee/guard-global addresses only) | `dll_declaration_compiler_t__set_pp_callbacks_1002fc170.c` (body-identical) |
| `func_item_iterator_decode_preceding_insn` | `0x100218660` | `0x1002235b0` | 2 | width-only (kernel slot shift) | `dll_func_item_iterator_decode_preceding_insn_1002235b0.c` (body-identical) |
| `hexplace_t__compare2` | `0x100049920` | `0x10004a190` | 4 | width-only (`uint` vs `ulonglong` field) | `dll_hexplace_t__compare2_10004a190.c` (body-identical) |
| `hexplace_t__touval` | `0x10004b920` | `0x10004c1c0` | 4 | width-only (4-byte vs 8-byte EA) | `dll_hexplace_t__touval_10004c1c0.c` (body-identical) |

Total: 10 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 317 + 8 = 325. (Raw decompiled line
counts are equal for six pairs; `hexplace_t__compare2` is 515 vs 535 chars.)

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), `FUN_*`/
`func_0x*`/`UNK_*`/`DAT_*`/`LAB_*`/`*Ram*` and `_DAT_*` names collapsed, `xVarN`/`param_N`/
stack locals renamed, comments and `//` headers dropped, whitespace and statement layout collapsed.
Full unified diffs in `C:\Users\palaa\code\zerg-work\ida32-w37\diffs\`; script
`C:\Users\palaa\code\zerg-work\ida32-w37\normdiff.ps1`.

- **merge_handler_dump_merge_results** (0): both builds resolve the export to the same ICF-shared
  `_guard_check_icall` stub whose only statement is `return;`. The decompiler's export-list comment
  names the same set of aliases in both builds, with every ordinal index shifted by +1 in the
  64-bit build (e.g. merge_handler 1124 vs 1125) - a build-wide export-ordering artifact, not code.
  Same no-op body, same aliasing pattern in both builds.
- **cfgopt_t__apply2** (0): one call `cfgopt_t__apply3(param_1, 0, param_2, param_3, param_4)`,
  identical argument order and the same literal `0` in both.
- **declaration_compiler_t__ctor** (0): allocates `0x2e8` bytes, stores the result through
  `param_1 + 0x20` after a null check, else calls the compiler ctor with `(object, param_1)`. Same
  size, same offset, same control flow; only the allocator/ctor addresses differ.
- **declaration_compiler_t__dtor** (0): loads `param_1 + 0x20`, returns after zeroing it if null,
  otherwise runs the destructor and frees with the same `0x2e8` size, then zeroes the field. Same
  calls, same order, same constant.
- **declaration_compiler_t__set_pp_callbacks** (0): same stack-guard cookie check (the cookie global
  address differs), same `+0x1f0` interface copy, same two `+0x230`/`+0x270` callback installs,
  same three `vtable + 0x20` release loops with `ptr != owner` argument and field zeroing, same
  guard re-check at exit. Only callee and global addresses differ.
- **func_item_iterator_decode_preceding_insn** (2): one-line wrapper forwarding four args to the
  kernel routine reached through `GRAM + 0x5a8` (ida32) vs `GRAM + 0x668` (ida64) - the recurring
  0xc0 engine-context layout shift; same routine role, same four parameters.
- **hexplace_t__compare2** (4): alias of `hexplace_t__compare` in both builds. Identical
  comparisons (`==`, `<`) on the field at `+0x10` and identical returns (`0`, `0xffffffff`, `1`);
  the field is read as `uint` in ida32 and `ulonglong` in ida64 (EA width).
- **hexplace_t__touval** (4): alias of `hexplace_t__toea` in both builds. Single statement
  returning the field at `+0x10`; ida32 returns `undefined4`, ida64 `undefined8` (EA width).

Provenance: my ida.dll decompilations match the stored `dll-decomp` evidence after normalization
with **0 diff lines for all eight** (checked file-by-file against
`dll_<name>_<addr>.c`; diffs under `zerg-work\ida32-w37\prov\`).

[done]
