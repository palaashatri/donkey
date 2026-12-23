# ida32-w41: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w41 (swarm coordinator zerg-20261222060908). Scope: eight core exports not
compared in any earlier round: `create_func_table`, `calc_func_size`, `calc_switch_cases`,
`get_entry_forwarder`, `apply_cdecl`, `guess_tinfo`, `get_64bit`, `get_flags_by_size`. All
eight are present in `ida32-dll-exports.txt`, none appears in any earlier `ida32*findings*.md`
(the 349-export compared set), and each ida.dll twin has an evidence file in `dll-decomp/`
(`dll_create_func_table_1001481d0.c`, `dll_calc_func_size_100223220.c`,
`dll_calc_switch_cases_1001480c0.c`, `dll_get_entry_forwarder_10024d7e0.c`,
`dll_apply_cdecl_1002707b0.c`, `dll_guess_tinfo_1002711a0.c`, `dll_get_64bit_10007c3a0.c`,
`dll_get_flags_by_size_100270ff0.c`).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w41\proj\ida32w41`, with ONE
   import each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, 8 GB heap, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normdiff.ps1`, same rules as earlier rounds:
   `0x1XXXXXXXX` addresses, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `func_0x...`, `_?DAT_...`,
   `xRam...`, `param_N`, `local_...`, `iStack_...` -> placeholders; whitespace collapsed;
   diff-report per function). "Diff lines" = +/- lines excluding diff headers.
4. Provenance: six of the eight fresh ida.dll decompilations are byte-identical to the stored
   `dll-decomp` evidence files; the other two differ only in thunk symbolization
   (`func_0x...` in the stored files vs resolved names `get_ph`, `get_flags_ex`, `get_item_end`
   in the fresh import) - no semantic difference.
5. Auxiliary callee decompiles (same project, `aux32/`/`aux64/`) adjudicate the two non-trivial
   diffs: `FUN_10006db80`/`FUN_10006ae20`/`FUN_10006b5f0`/`FUN_1001d1320` vs
   `FUN_10006d330`/`FUN_1001da1c0`, and `FUN_10012e840` vs `FUN_10013bc10`.

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `create_func_table` | `0x10013ac60` | `0x1001481d0` | 42 / 43 | 14 | width only |
| `calc_func_size` | `0x1002182f0` | `0x100223220` | 30 / 30 | 22 | width only |
| `calc_switch_cases` | `0x10013ab50` | `0x1001480c0` | 16 / 16 | 8 | width only |
| `get_entry_forwarder` | `0x100242570` | `0x10024d7e0` | 7 / 7 | 4 | width only |
| `apply_cdecl` | `0x100264c90` | `0x1002707b0` | 24 / 24 | 4 | width only |
| `guess_tinfo` | `0x100265630` | `0x1002711a0` | 184 / 183 | 17 | width only |
| `get_64bit` | `0x100079b30` | `0x10007c3a0` | 89 / 64 | 44 | width only |
| `get_flags_by_size` | `0x100265480` | `0x100270ff0` | 28 / 28 | 0 | identical |

None of the eight shows a logic difference: every ida.dll-only line is an 8-byte
EA/pointer variant, a wider struct field or a larger struct offset, a 64-bit-only EA mask,
an inlining difference, or a prototype-recovery artifact. No branch condition differs beyond
such width consequences. Running total: 357 ida32.dll exports compared across all rounds; the
logic-differing set is still six (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`).

## Per-function evidence

### create_func_table (ida32 0x10013ac60, ida.dll 0x1001481d0) - 14 diff lines
- EA parameter `undefined4` vs `undefined8`; kernel global `+0x5a8` vs `+0x668` (known `-0xc0` shift).
- `func_tail_iterator_t`-style stack sentinel `0xffffffff` (`undefined4`) vs
  `0xffffffffffffffff` (`undefined8`) - BADADDR width.
- Function-record field read `param_2[2]` (uint index, 4-byte element) vs
  `*(undefined8 *)(param_2 + 2)` (same byte offset 8, 8-byte read) in all three uses -
  pointer-width struct access.
- Identical guards (`*param_2 & 0x84000 == 0x4000`, `& 0x400180 != 0`), identical `0x100`
  argument to the naming call and identical control flow.

### calc_func_size (ida32 0x1002182f0, ida.dll 0x100223220) - 22 diff lines
- Return/variable type `int` vs `longlong`; iterator element `int *` vs `longlong *`.
- Iterator ctor sentinel `0xffffffff` vs `0xffffffffffffffff`.
- Count field `STACK[0x1a]` (dword units) vs `(int)STACK[0x10]` (qword units) - same field;
  chunk-vector base `STACK + 0x1c` (dword index) vs `STACK[0x11]` (qword index); chunk stride
  `* 8` vs `* 0x10` (4- vs 8-byte EAs).
- Kernel global shift in the release call. The ida32 call prints a second argument
  (`piStack_28`) that ida.dll omits - prototype-recovery artifact, not logic: the callees
  `FUN_10012e840` (ida32) and `FUN_10013bc10` (ida.dll) are the same two-argument
  refcount-decrement function (identical body including `interr(0x28)`; only the object field
  offset differs, `+0x18` vs `+0x20`).

### calc_switch_cases (ida32 0x10013ab50, ida.dll 0x1001480c0) - 8 diff lines
- Third parameter `undefined4` vs `undefined8` (EA width); stack EA sentinel
  `0xffffffff` vs `0xffffffffffffffff`.
- Kernel global shift. The single kernel call keeps the same arguments and the same
  `PARAM == 0` predicate.

### get_entry_forwarder (ida32 0x100242570, ida.dll 0x10024d7e0) - 4 diff lines
- Second parameter `undefined4` vs `undefined8` (EA width); kernel global shift.
- Vtable slot `+0xeb` vs `+0xf8` (struct-layout shift); the call keeps the same five-argument
  shape and the same trailing `0x46` constant.

### apply_cdecl (ida32 0x100264c90, ida.dll 0x1002707b0) - 4 diff lines
- Second parameter `undefined4` vs `undefined8` (EA width); kernel global shift.
- Body otherwise identical: same `0x10c` argument, same `param_4 | 1`, same two failure
  paths with `clear_tinfo_t`.

### guess_tinfo (ida32 0x100265630, ida.dll 0x1002711a0) - 17 diff lines
- Second parameter `int` vs `longlong`; kernel global shift.
- Struct field offsets all shift with pointer width: `+0x670` vs `+0x730`,
  `+0x10` vs `+0x1c` (flag byte), `+4` vs `+8` (`int` vs `longlong` field),
  `+0x590` vs `+0x650` (callback), `+0xc` vs `+0x18`, `+8` vs `+0x10`. Same call shape at
  each site.
- One `int` local is merged into another variable by the ida.dll decompiler - representation artifact.

### get_64bit (ida32 0x100079b30, ida.dll 0x10007c3a0) - 44 diff lines
- Branch structure on the processor-module value is identical (`iVar10 < 9`, `0x10 < iVar10`,
  equality checks against `puVar1[2]+0x10/+0x14`).
- The one substantive diff is inlining: ida32 has the 4-byte getter at `param_1+4` inlined as
  `FUN_10006db80` (word) plus two `FUN_10006ae20` byte reads at `+6`/`+7`; ida.dll calls the
  whole 4-byte getter `FUN_10006d330(..., param_1+4U, ...)`. Callee comparison confirms the
  same source function: `FUN_10006b5f0` (ida32) and `FUN_10006d330` (ida.dll) have the same
  structure (word getter + byte pair + two endianness decisions); likewise
  `FUN_1001d1320` vs `FUN_1001da1c0` are identical modulo offsets (`+0x514` vs `+0x5d0`,
  `+0x208` vs `+0x260`).
- 64-bit-only EA mask `*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 4U` in ida.dll vs plain
  `param_1 + 4` in ida32; final `CONCAT44` operand order is a decompiler representation artifact.

### get_flags_by_size (ida32 0x100265480, ida.dll 0x100270ff0) - 0 diff lines
- Identical after normalization. Raw text differs only in the address comments and one thunk
  address (`func_0x00010009c350` vs `func_0x00010009f4e0`) - the same `get_ph` helper.
