# ida32-w112: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w112 (swarm, private Ghidra 12.2 project). Scope: eight ida32.dll exports NOT yet
compared in the 120-round ida32 record (915 unique exports, ending at F701), each with an ida.dll
twin decompile already in `ida-re/evidence/dll-decomp`.

## Candidate selection and verification

Candidates were drawn from `ida-re/evidence/ida32-dll-exports.txt` (1,896 exports) intersected
with the exports that have an ida.dll twin evidence file (`dll_<name>_<addr>.c` in
`dll-decomp`; 1,775 names qualify). Each of the eight chosen names was then verified NOT to be in
the already-compared record:

- zero whole-token mentions (`(?<![A-Za-z0-9_])name(?![A-Za-z0-9_])`) across ALL 117 ida32
  record files in `ida-re/evidence` at selection time (111 `ida32-w*-findings.md`,
  `ida32core/more/next/next2`, `ida32-verdicts-findings.md`, `ida32-ranking.md`; the exports
  list itself excluded);
- zero occurrences of the ida32 entry address in the same record;
- zero mentions on any `ida32` line of the report.

| export | ida32 entry | ida.dll twin evidence |
|---|---|---|
| `realtoasc` | `0x1003ba8b0` | `dll_realtoasc_1003c98c0.c` |
| `format_c_number` | `0x1003ae170` | `dll_format_c_number_1003bd190.c` |
| `lexcompare_tinfo` | `0x1000de5c0` | `dll_lexcompare_tinfo_1000e21e0.c` |
| `find_tinfo_udt_member` | `0x1000de0a0` | `dll_find_tinfo_udt_member_1000e1cc0.c` |
| `for_all_srclang_parsers` | `0x1002a8090` | `dll_for_all_srclang_parsers_1002b3c10.c` |
| `get_ids_string` | `0x101920f80` | `dll_get_ids_string_101938ab0.c` |
| `gen_fix_fixups` | `0x10009aaf0` | `dll_gen_fix_fixups_10009dc20.c` |
| `zip_extract_archive_entry` | `0x1003bc800` | `dll_zip_extract_archive_entry_1003cb810.c` |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w112\ghidra-proj\ida32w112`, one import each of
   `ida32.dll` and `ida.dll` (`C:\Program Files\IDA Professional 9.3\`), `-noanalysis`, 8 GB heap
   (`GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).
2. One `-process -noanalysis` run per program with `DecompileSelected.java` decompiling the eight
   exports by name. Fresh decompiles retained in `zerg-work\ida32-w112\decomp-ida32\` and
   `decomp-ida64\`.
3. Pairs diffed with `zerg-work\ida32-w112\work\diff_pairs.py` (same normalization rules as the
   ida32core/ida32-w1 lineage): drop the 3-line generated header; strip comments; collapse
   `FUN/func/DAT/UNK/LAB/..._<addr>` symbols, `func_0x...` names, `*Ram<addr>` globals,
   `(ram, 0x...)` and any hex constant >= 0x100000000 to placeholders; then a "width" pass that
   also collapses C integer type keywords, BADADDR forms and CONCAT31/44.
   "Diff lines" = +/- lines of the unified diff, headers excluded.
4. For the two pairs whose residual diff contained a call rendered with a different argument
   count, the call sites were disassembled from the same private project with a range dumper
   (`work\DumpRange.java`) to check the actual argument registers - see notes.

## Summary

| export | ida32 address | ida.dll address | normalized equal | diff lines (std) | raw diff | verdict |
|---|---|---|---|---|---|---|
| `realtoasc` | `0x1003ba8b0` | `0x1003c98c0` | no | 50 | 234 | width only (all residuals are global data addresses) |
| `format_c_number` | `0x1003ae170` | `0x1003bd190` | no | 2 | 146 | width only (one global data address) |
| `lexcompare_tinfo` | `0x1000de5c0` | `0x1000e21e0` | no | 10 | 110 | width only (context/struct offsets) |
| `find_tinfo_udt_member` | `0x1000de0a0` | `0x1000e1cc0` | no | 106 | 160 | width only (stack layout, struct offsets, array size) |
| `for_all_srclang_parsers` | `0x1002a8090` | `0x1002b3c10` | no | 157 | 179 | width only (asm-confirmed) |
| `get_ids_string` | `0x101920f80` | `0x101938ab0` | YES | 0 | 22 | identical |
| `gen_fix_fixups` | `0x10009aaf0` | `0x10009dc20` | no | 308 | 322 | width only (asm-confirmed) |
| `zip_extract_archive_entry` | `0x1003bc800` | `0x1003cb810` | no | 2 | 100 | width only (one global data address) |

Total: 635 normalized diff lines. No pair shows a logic difference. The logic-differing set stays
at SEVEN (`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`).

## Per-export notes

### realtoasc (ida32 0x1003ba8b0, ida.dll 0x1003c98c0) - 50 std diff lines

- All 50 residual lines are global data references that move between images:
  `_DAT_101f9c240` -> `_DAT_101fb7140` (stack-cookie constant) and the repeated
  `_UNK_1019afcb0/.../b4/b8/bc` extended-real constant table -> `_UNK_1019c87a0/.../a4/a8/ac`
  (same offsets +0,+4,+8,+0xc, read as 16-bit halves in both builds).
- No control-flow, constant or call difference remains after normalization. This is the
  extended-precision real-to-ASCII formatter; identical code, different data placement.

### format_c_number (ida32 0x1003ae170, ida.dll 0x1003bd190) - 2 std diff lines

- The single residual pair is `_DAT_101f9c240` vs `_DAT_101fb7140` (stack cookie), twice.
- Same logic.

### lexcompare_tinfo (ida32 0x1000de5c0, ida.dll 0x1000e21e0) - 10 std diff lines

- `*(longlong **)(Ram + 0x5a8)` vs `Ram + 0x668`: the engine context pointer field
  (0x5a8 in the 32-bit build, 0x668 in the 64-bit build - the standard shift seen in every
  prior round).
- `*plVar5 + 0x640` vs `+0x700` (twice) and `*plVar5 + 0x5a8` vs `+0x668` (twice): struct field
  offsets shifted by the smaller EA/pointer members. Same accessor chain, same call shape.

### find_tinfo_udt_member (ida32 0x1000de0a0, ida.dll 0x1000e1cc0) - 106 std diff lines

- Stack-frame differences only: local names/offsets change (`lStack_e8` -> `lStack_f8`,
  `alStack_b8[12]` -> `alStack_c8[14]`, `uStack_c0` -> `uStack_d0`, ...). The array declaration
  grows 12 -> 14 qwords while the body uses the same first ten slots - the decompiler's stack
  region declaration, not a source change.
- Context field 0x5a8 -> 0x668; struct offsets `+0x640` -> `+0x700`, `+0x74` -> `+0x84`
  (byte flag with the same `& 0x20` test), `uVar11 * 0x80` -> `* 0x90` (element stride of an
  address-bearing record). Every line has an exact 1:1 counterpart with the same operator and
  constants; only offsets/names/types differ.

### for_all_srclang_parsers (ida32 0x1002a8090, ida.dll 0x1002b3c10) - 157 std diff lines

- Context field `Ram + 0x680` -> `+0x740`; offsets `*plVar1 + 0x5a8` -> `+0x668` (and `+0xb8` ->
  `+0xc0`, `+0xc0` -> `200`); the netnode handle local is `int[2]` in ida32 and `longlong` in
  ida64; mutex/netnode locals are renamed consistently.
- `netnode_qsupstr(..., 0xffffffff, 0x53)` -> `(..., 0xffffffffffffffff, 0x53)`: BADADDR width.
- One call renders with 6 args in ida32 and 8 in ida64. **Asm check** (`work\for_all_srclang_parsers.ida32.asm`
  @ `0x1002a822e`, `.ida64.asm` @ `0x1002b3db0`): both builds set RCX=&node, RDX=tree,
  R8=BADADDR (`0xffffffff` vs `-0x1`), R9=name, `[RSP+0x20]`, `[RSP+0x28]=0x53` - the same
  argument registers. The extra args in the ida64 rendering are a decompiler artifact for a
  prototype-less callee, not a call difference.
- The `param_2` spill through `aiStackX_10[0]` (ida32) vs `uStackX_20` (ida64) is register-spill
  placement: in ida32 the 4-byte parameter shares a slot with the 4-byte netnode handle; in
  ida64 it does not. The `if (param_2 != '\0')` gate and all branches match.

### get_ids_string (ida32 0x101920f80, ida.dll 0x101938ab0) - IDENTICAL

- 0 normalized diff lines (22 raw lines are only symbol/address renames). Same code in both
  builds.

### gen_fix_fixups (ida32 0x10009aaf0, ida.dll 0x10009dc20) - 308 std diff lines (304 width)

- Both exports are tail-jump wrappers: ida32 shifts args in R9D/R8D/EDX, loads the context
  (`[0x101fc2c48] + 0x5a8`) and JMPs to `0x1000981a0`; ida64 does the same with 64-bit moves,
  `[0x101fddb40] + 0x668`, JMP `0x10009b1c0`. The decompiled body therefore covers the shared
  implementation each wrapper jumps to.
- Residual differences are the 32-vs-64-bit address model throughout: BADADDR `0xffffffff` vs
  `0xffffffffffffffff`; address arithmetic masked with the address-space mask
  (`& *(ulonglong *)(*(longlong *)(ctx + 0x18) + 0x10)`) in ida64 but plain 32-bit wrap in
  ida32; B-tree keys read as `uint` at `+0x1c` in ida32 vs `longlong` at `+0x20` (element 4) in
  ida64; context offsets `+0x5a8` -> `+0x668`, `+0x4f0` -> `+0x538`, `+0x560` -> `+0x620`,
  `+0x760` -> `+0x7d0` (2000), `+0x768` -> `+0x7d8`; stack layout and CONCAT44/pack_dw/pack_dd
  packing of the address-sized fields (the `pack_*` calls kept in ida32 are inlined field writes
  in ida64, e.g. `uStack_58 = (uStack_58 >> 0x10 & 0xffff) << 0x10;`).
- The `if (*(int *)(*(longlong *)(ctx + 0x18) + 0x18) != 8) lVar8 = (longlong)(int)lVar8;` guard
  appears only in ida64 because in the 32-bit build the truncation is a no-op and is eliminated -
  a width effect, not a missing check.
- Inlining difference (adjudicated): ida32 inlines the body of the function ida64 keeps outlined
  as `FUN_10009d090` - at three matching sites (ida32 `0x1000984ff`, `0x100099169`,
  `0x10009a13f` vs ida64 `0x10009b487`, `0x10009c242`, `0x10009c8aa`). Decompiled `FUN_10009d090`
  shows exactly the ida32 fragment: `FUN_1000993f0(obj + 0xfa, ..., 0xa9)`, netnode store
  `func_0x0001003639d0(obj + 0xf9, *obj, ea, buf)` with `0x153`, `func_0x000100131b40()`, and
  `if ((flags & 2) == 0)`. ida32's remainder of that branch is outlined as `FUN_100099b70`, so
  the split differs but the operations are the same.
- The same two trap sites survive in both builds (`interr(0x60b)` + `swi(3)` guarded by
  `under_debugger`, and an unconditional `swi(3)` after an ordering assertion).
- Asm check of the prototype-less helper (ida32 `0x100202a90` @ `0x100098391`,
  ida64 `0x10020cb50` @ `0x10009b3dd`): both set RCX, RDX, R8, R9 and three stack slots
  (`[RSP+0x20/0x28/0x30]`) before the call - the ida32 decompiler just prints three of them.
  No call difference.

### zip_extract_archive_entry (ida32 0x1003bc800, ida.dll 0x1003cb810) - 2 std diff lines

- The single residual pair is `_DAT_101f9c240` vs `_DAT_101fb7140` (stack cookie), twice.
- Same logic.

## Provenance

Fresh ida.dll decompiles were diffed against the stored evidence in `dll-decomp` after the same
normalization: 7 of 8 are byte-identical (0 diff lines). `zip_extract_archive_entry` differs by
2 lines - `*(undefined **)(...) = &is_control_tty;` (fresh) vs `*(code **)(...) = is_control_tty;`
(stored) - a decompiler type-rendering difference (address-of vs symbol of the same function),
not a semantic one. All ida32 addresses above are export entry RVA+base values from the private
project; ida.dll addresses match the stored evidence file names exactly.

## Verdict

All eight pairs are width-only or identical. Unique ida32.dll exports directly compared:
915 + 8 = **923**. Logic-differing set unchanged at seven.
