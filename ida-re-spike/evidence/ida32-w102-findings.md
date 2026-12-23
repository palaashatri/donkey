# ida32-w102: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w102. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt`, each verified absent
from the already-compared list (exact-token check over all `ida32-*findings.md` files - a 970-name
export-token set - and over the report's ida32 F-entry sections - an 833-name set; 0 hits each)
and each having an ida.dll evidence file in `ida-re/evidence/dll-decomp`:

`create_tinfo`, `load_til`, `get_custom_data_types`, `is_dbgmem_valid`, `get_view_options`,
`navstack_t_stack_jump`, `lex_define_macro`, `set_array_parameters`.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w102\ghidra-proj` with `-noanalysis`
   (Ghidra PE loader, x86:LE:64:default:windows, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM`).
2. One `-process` run per program, each with `DecompileSelected.java` decompiling the same
   eight exports by name into `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`parse_exports.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll exports).
   The ida.dll addresses also match the independent `ida_exports.json` from `zerg-work/ida32-w101`
   for all eight names.
4. Diffed with `zerg-work\ida32-w102\normalize_diff.py`: drop the 2-line header; address-bearing
   symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`, `_?DAT_1XXXXXXXX`,
   `lRam0000000101XXXXXXXX`, `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the
   `/* 0xADDR serial name */` metadata comment -> `...ADDR`; whitespace collapsed, blank lines
   dropped. "Diff lines" = +/- lines of the unified diff excluding hunk headers. Both raw and
   normalized counts are reported. Full diffs: `zerg-work\ida32-w102\diff-report-utf8.txt`.

## Summary

| export | ida32 address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `create_tinfo` | `0x1000ddb90` | `0x1000e17b0` | no | 4 | 2 | width only (kernel-offset) |
| `get_custom_data_types` | `0x1000a63f0` | `0x1000a98a0` | no | 12 | 10 | width only |
| `get_view_options` | `0x1001d9200` | `0x1001e2510` | no | 10 | 4 | width only (layout shift) |
| `is_dbgmem_valid` | `0x1000bd230` | `0x1000c0ad0` | no | 8 | 4 | width only (layout shift) |
| `lex_define_macro` | `0x10034e9c0` | `0x10035c480` | yes | 4 | 0 | identical |
| `load_til` | `0x100279ba0` | `0x1002857b0` | no | 4 | 2 | width only (kernel-offset) |
| `navstack_t_stack_jump` | `0x1000fe650` | `0x100104320` | no | 106 | 102 | width only (codegen shape) |
| `set_array_parameters` | `0x1001de4d0` | `0x1001e7bc0` | no | 21 | 15 | width only |

Total: 169 raw diff lines, 141 after normalization. No export shows a new export-level logic
difference; the seven-name logic-differing set (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll) is unchanged.

## Per-export adjudication

### create_tinfo (ida32 0x1000ddb90, ida.dll 0x1000e17b0) - width only, 2 diff lines

- Signature identical: `(undefined8, undefined1, undefined1, undefined8)`.
- Single tail call through the kernel singleton: `*(undefined8 *)(lRam... + 0x5a8)` (ida32) vs
  `+ 0x668` (ida64) - the established 32/64-bit kernel-struct shift, same vtable dispatch.
- Evidence: `work\decomp-ida32\dll_create_tinfo_1000ddb90_ida32.dll.c`,
  `work\decomp-ida64\dll_create_tinfo_1000e17b0_ida.dll.c`,
  ida.dll twin `dll-decomp\dll_create_tinfo_1000e17b0.c`.

### get_custom_data_types (ida32 0x1000a63f0, ida.dll 0x1000a98a0) - width only, 10 diff lines

- Signature `(longlong *param_1, uint param_2, uint param_3)` vs
  `(longlong *param_1, ulonglong param_2, ulonglong param_3)` - two pointer-sized range bounds.
- Local `uint uVar1` vs `ulonglong uVar1`; the per-entry field read
  `*(uint *)(*plVar5 + 0x38)` vs `*(ulonglong *)(*plVar5 + 0x38)` - same member, 4- vs 8-byte read.
- Registry singleton offset `+0x530` (ida32) vs `+0x5f0` (ida64); loop bounds, six-entry stride
  and all branches identical.
- Evidence: `dll_get_custom_data_types_1000a63f0_ida32.dll.c` /
  `dll_get_custom_data_types_1000a98a0_ida.dll.c`; twin `dll-decomp\dll_get_custom_data_types_1000a98a0.c`.

### get_view_options (ida32 0x1001d9200, ida.dll 0x1001e2510) - width only, 4 diff lines

- Identical control flow: `netnode_inited()` gate, then two option pointers.
- Static fallback objects differ only by build address (`0x101fc3190`/`0x101fc3180` vs
  `0x101fde088`/`0x101fde078`).
- Dynamic offsets into the options struct: `+0x198`/`+0x188` (ida32) vs `+0x1a0`/`+0x190`
  (ida64) - both +8, the usual pointer-member layout shift; kernel singleton `+0x5a8` vs `+0x668`.
- Evidence: `dll_get_view_options_1001d9200_ida32.dll.c` / `dll_get_view_options_1001e2510_ida.dll.c`;
  twin `dll-decomp\dll_get_view_options_1001e2510.c`.

### is_dbgmem_valid (ida32 0x1000bd230, ida.dll 0x1000c0ad0) - width only, 4 diff lines

- Same predicate and return value (`CONCAT71(uVar1,1)` / `(ulonglong)uVar1 << 8`).
- Kernel singleton `+0x5a8` vs `+0x668`; db-memory object member `+0x280` vs `+0x288` and config
  flag byte `+0x29d` vs `+0x2a5` - both +8, pointer-width layout shift.
- Evidence: `dll_is_dbgmem_valid_1000bd230_ida32.dll.c` / `dll_is_dbgmem_valid_1000c0ad0_ida.dll.c`;
  twin `dll-decomp\dll_is_dbgmem_valid_1000c0ad0.c`.

### lex_define_macro (ida32 0x10034e9c0, ida.dll 0x10035c480) - identical, 0 diff lines

- Both decompile to a bare tail-call thunk `FUNADDR(); return;` (no arguments materialized);
  the only raw diff is the address comment. Fully identical after normalization.
- Evidence: `dll_lex_define_macro_10034e9c0_ida32.dll.c` / `dll_lex_define_macro_10035c480_ida.dll.c`;
  twin `dll-decomp\dll_lex_define_macro_10035c480.c`.

### load_til (ida32 0x100279ba0, ida.dll 0x1002857b0) - width only, 2 diff lines

- Same forwarder `(param_1, param_2, param_3, 1)`; kernel singleton `+0x5a8` vs `+0x668` and the
  TIL-manager vtable slot `+0x5c8` vs `+0x688` (0xc0 member shift inside the manager object).
- Evidence: `dll_load_til_100279ba0_ida32.dll.c` / `dll_load_til_1002857b0_ida.dll.c`;
  twin `dll-decomp\dll_load_til_1002857b0.c`.

### navstack_t_stack_jump (ida32 0x1000fe650, ida.dll 0x100104320) - width only, 102 diff lines

- Signature `int *param_1` vs `ulonglong *param_1` (navstack entry is address-sized); all field
  accesses `(*(byte *)(param_1 + 1) & 1)` vs `(param_1[1] & 1)` are the same member.
- Loop shape only: ida32 re-tests `for (uVar4 = iVar6+1; uVar4 < uVar5; uVar4++)` and keeps
  `uVar8 = min(uVar5, iVar6+1)`; ida64 computes `uVar8 = min(...)` up front and runs a count-down
  `do { ... } while (uVar9 != 0)` with `uVar9 = uVar5 - uVar8`. Same iteration range [min, max),
  same body (`func(...,0x53)` then `func(...,0x52)` per index).
- Pointer-size literal passed to the same helper: `4` (ida32) vs `8` (ida64); `param_2` stays in a
  register in ida32 but is spilled to `uStackX_18` in ida64 (stack-slot coalescing), and the
  `aiStackX_10 [2]` int pair becomes a single `uStackX_10` ulonglong - all width artifacts.
- Same call sequence (three FUN_ helpers around the loop, then the two conditional tail calls),
  same `interr(0x51c)` + `swi(3)` trap paths, same 0xffffffff00000000 masking idiom.
- Evidence: `dll_navstack_t_stack_jump_1000fe650_ida32.dll.c` /
  `dll_navstack_t_stack_jump_100104320_ida.dll.c`; twin `dll-decomp\dll_navstack_t_stack_jump_100104320.c`.

### set_array_parameters (ida32 0x1001de4d0, ida.dll 0x1001e7bc0) - width only, 15 diff lines

- Signature `(undefined4 param_1, undefined4 *param_2)` vs `(undefined8 param_1, undefined4 *param_2)` -
  `param_1` is an ea_t (node input).
- Local coalescing only: ida32 keeps `undefined8 uVar2` across three `pack_dd` calls; ida64 reuses
  `undefined8 uVar1` (same chain, same final length passed as `lVar3 - (longlong)auStack_28` vs
  `lVar2 - ...`).
- Same stack-canary setup (`_DAT... ^ auStack_58`), same `ea2node(param_1)`, same
  `netnode_supset(node, 5, auStack_28, len)` and same 0x53 tag store.
- Evidence: `dll_set_array_parameters_1001de4d0_ida32.dll.c` /
  `dll_set_array_parameters_1001e7bc0_ida.dll.c`; twin `dll-decomp\dll_set_array_parameters_1001e7bc0.c`.

## Conclusion

Eight previously uncompared ida32 exports: seven width-only (one with a codegen loop-shape
difference whose semantics are identical) and one fully identical. The running unique total is
843 compared exports (835 + 8); the coordinator maintains the official bookkeeping. No change to
the seven-name logic-differing set.
