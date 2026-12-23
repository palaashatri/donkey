# ida32-w40: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w40 (swarm coordinator zerg-20261222060908). Scope: eight core exports not
compared in any earlier round: `get_nice_colored_name`, `calc_func_metadata`,
`append_func_tail`, `set_idcv_slice`, `extract_argloc`, `same_value_jpt`,
`deserialize_dynamic_register_set`, `reanalyze_callers`. All eight are present in
`ida32-dll-exports.txt`, none appears in any earlier `ida32*-findings.md` (the 341-export
compared set), and each ida.dll twin has an evidence file in `dll-decomp/`
(`dll_get_nice_colored_name_1000978b0.c`, `dll_calc_func_metadata_10037fc60.c`,
`dll_append_func_tail_100223200.c`, `dll_set_idcv_slice_100347910.c`,
`dll_extract_argloc_100260f40.c`, `dll_same_value_jpt_1001485f0.c`,
`dll_deserialize_dynamic_register_set_1003ccbd0.c`, `dll_reanalyze_callers_1000f1f40.c`).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w40\proj\ida32w40`, with ONE
   import each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, 8 GB heap, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normdiff.ps1`, same rules as earlier rounds:
   `0x1XXXXXXXX` addresses, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `func_0x...`, `_?DAT_...`,
   `xRam...`, `param_N`, `local_...`, `iStack_...` -> placeholders; whitespace collapsed;
   diff-report per function). "Diff lines" = +/- lines excluding diff headers.
4. Provenance: the fresh ida.dll decompilations were checked against the stored `dll-decomp`
   evidence files. Four are byte-identical; the other four differ only in thunk symbolization
   (`func_0x...` in the stored files vs resolved names such as `qfree`, `getseg`,
   `get_flags_ex`, `get_aflags`, `get_merge_state`, `get_tinfo` in the fresh import) - no
   semantic difference.

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `get_nice_colored_name` | `0x100094a10` | `0x1000978b0` | 576 / 594 | 176 | width only |
| `calc_func_metadata` | `0x100370600` | `0x10037fc60` | 517 / 546 | 369 | width only |
| `append_func_tail` | `0x1002182d0` | `0x100223200` | 255 / 262 | 172 | width only |
| `set_idcv_slice` | `0x100339ec0` | `0x100347910` | 719 / 704 | 766 | width only |
| `extract_argloc` | `0x100255a00` | `0x100260f40` | 565 / 566 | 246 | width only |
| `same_value_jpt` | `0x10013b070` | `0x1001485f0` | 242 / 347 | 350 | width only |
| `deserialize_dynamic_register_set` | `0x1003bdbc0` | `0x1003ccbd0` | 306 / 305 | 3 | width only |
| `reanalyze_callers` | `0x1000ed3b0` | `0x1000f1f40` | 280 / 304 | 168 | width only |

None of the eight shows a logic difference: every ida.dll-only line is an 8-byte
EA/node/pointer variant, a wider struct field or a larger struct offset, a 64-bit-only EA
mask or `is_cvt64` guard, or a decompiler representation artifact (variable splitting,
operand reordering, inlining). No branch condition differs beyond such width consequences.
Running total: 349 ida32.dll exports compared across all rounds; the logic-differing set is
still six (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`).

## Per-function evidence

### get_nice_colored_name (ida32 0x100094a10, ida.dll 0x1000978b0) - 176 diff lines
- Kernel object through `+0x5a8` vs `+0x668` (known `-0xc0` shift), also `+0x5d8` vs `+0x698`
  and `+0x1f8` vs `+0x200`.
- Struct field offsets: `+0x17` vs `+0x2b`, tree-link `+8` vs `+0x18` (`VAR[3] + 8` vs
  `VAR[3] + 0x18`), `+0x38` vs `+0x40`, `+0xb0` vs `+0xc0`.
- `b2a32` vs `b2a64` - the address-to-string helper pair.
- ida.dll adds the 64-bit EA clamp (`& 0x100000000` / `-1` selected by the 8-byte-EA inf
  flag) before `b2a64`; ida32 has no mask because its EAs are 32-bit by construction.
- `*(undefined1 *)(* PARAM + 1 + VAR) = 0` vs `*(undefined1 *)(VAR + 1 + * PARAM) = 0`
  (commutative operand order, 8 occurrences).
- Type inference only: ida.dll's decompiler types the `ea_t` argument as
  `IMAGE_DOS_HEADER *`, ida32 as `uint`.

### calc_func_metadata (ida32 0x100370600, ida.dll 0x10037fc60) - 369 diff lines
- func_t record size `0x118` (ida32) vs `0x1a0` (ida.dll) in every qvector reserve; field
  indices `0x1a`/`0x1c`/`0x41` (dword units) vs `0x10`/`0x22`/`0x5c` (qword units); chunk
  vector base `PARAM + 0x1c` vs `PARAM + 0x22`.
- `func_tail_iterator_t` members are 4-byte in ida32 (`int STACK`, `STACK[0x1a]`) and
  8-byte in ida.dll (`CONCAT44(...)`, `STACK[0x10]`, `STACK[0x11]`); BADADDR sentinel
  `0xffffffff` vs `0xffffffffffffffff`.
- Kernel global `_UNK_101e12498` vs `_UNK_101e2c108` (same kernel object, shifted layout).
- Destructor calls on three stack temporaries: three `FUNC(&STACK)` in ida32 vs
  `FUNC(STACK + 6)`, `FUNC(STACK + 3)`, `FUNC(STACK)` in ida.dll - the 64-bit build keeps
  them as sub-objects of one larger stack object; same destructors.
- A qstring-assign call is printed with arguments in ida32 but argless in ida.dll (same
  callee pair `FUN_10002b380` / `FUN_10002b4d0`, a prototype-recovery artifact, cf. F481).

### append_func_tail (ida32 0x1002182d0, ida.dll 0x100223200) - 172 diff lines
- Kernel `+0x5a8` vs `+0x668`; func_t fields `+0x4f0` vs `+0x538`, indices `0x1a` vs `0x10`
  and `0x1c` vs `0x11`.
- Tail vector element stride 8 vs 0x10 bytes: `qvector_reserve(...,8)` vs
  `(...,0x10)`, binary-search midpoint `>> 3` vs `>> 4`, memmove counts `* 8` vs `* 0x10`.
- Qword fields are written as two dword stores in ida32 (`[0x1c]=0; [0x1d]=0`) but as one
  qword store in ida.dll (`[0x11]=0`).
- Overflow guards are the same expression scaled by element size (`x*8 < x` vs
  `x<<4 < x`); branch conditions otherwise identical.

### set_idcv_slice (ida32 0x100339ec0, ida.dll 0x100347910) - 766 diff lines
- Largest count of the round, but almost entirely decompiler variable splitting: the ida32
  decompiler reuses one stack slot for several temporaries while ida.dll tracks separate
  `longlong *****` chains - the pointer type has more indirection levels only because
  embedded struct fields widen.
- Real width consequences: idcv container end is an int index in ida32 (`PARAM[2]`,
  `*(longlong *)(PARAM + 0x10)`) and an end pointer in ida.dll (`PARAM[2]` as pointer,
  `ppppplVar14[1]`, `[2]`); bounds comparisons are the int vs pointer forms of the same
  test.
- Allocation sizes are identical (`FUNC(0x48)`, `FUNC(0x58)`); RB-tree node walks use the
  same `+0x19` field offsets and the same rotations/links in both builds.

### extract_argloc (ida32 0x100255a00, ida.dll 0x100260f40) - 246 diff lines
- ida.dll calls `is_cvt64()` - verified by decompiling the callee: `is_cvt64` resolves to
  `0x1003b6bc0` - and an inf query helper `FUN_1001da1c0`; ida32 constant-folds the
  `is_cvt64` guard (a 32-bit database is never a 32->64 conversion target). This is the
  same guard pattern recorded in F433/F436/F513.
- `argloc_t` union member is stored as 4 bytes in ida32 (`PARAM[2] = ...`) and 8 bytes in
  ida.dll (`*(ulonglong *)(PARAM + 2) = CONCAT44(...)`).
- qvector element size 8 vs 0x10 for argloc part vectors; kernel `+0x5a8` vs `+0x668`;
  table base `+0x810`/`+0x818` vs `+0x8d8`/`+0x8e0`.

### same_value_jpt (ida32 0x10013b070, ida.dll 0x1001485f0) - 350 diff lines
- jpt entry stride `0x18` vs `0x28`; base index `PARAM[0x41]` vs `PARAM[0x5c]`; field
  offsets `+0x1c9`/`+0x1cc` vs `+0x299`/`+0x54`; allocation `FUNC(0x28)` vs `FUNC(0x30)`.
- The 0x30-byte entry copies that ida.dll prints as explicit 16-byte pair moves are the
  same copies ida32 prints field by field (4-byte halves), including the same `0xd4`/`0xdc`
  tail fields.
- All branch conditions match (`(VAR & 0x600) != 0x600`, `decode_insn(...) == 0`,
  `STACK == -1`, `*(char *)... == '\0'`), only offsets/widths differ.

### deserialize_dynamic_register_set (ida32 0x1003bdbc0, ida.dll 0x1003ccbd0) - 3 diff lines
- The only difference: the field at `+0x18` of the 0x20-byte dynamic-register record is
  stored as a 4-byte `int` in ida32 (`*(int *)(...) = iVar11 + -1`) and as an 8-byte
  `longlong` in ida.dll (`*(longlong *)(...) = lVar14 + -1`), plus the corresponding
  variable declaration.
- Everything else is identical: all record strides (`0x20`), all inner vector strides
  (`0x18`), all kernel offsets and all branch structure.

### reanalyze_callers (ida32 0x1000ed3b0, ida.dll 0x1000f1f40) - 168 diff lines
- Kernel `+0x5a8` vs `+0x668`, `+0x520` vs `+0x5e0`; `xrefblk_t` fields `+8` vs `+0x10`;
  `+0x460` vs `+0x480`.
- EA width: `0xffffffff` vs `0xffffffffffffffff` sentinels, `uint` vs `longlong` bounds
  (`*(uint *)(VAR + 0x1c)` vs `VAR[4]`), `param_1` int vs longlong.
- One inlining difference: the block ida32 has inlined appears in ida.dll as the
  out-of-line helper `FUN_1000edaf0`. Decompiled it directly: it reproduces the ida32
  inlined block (getinf(10) check, `UNK_...` flags table, `0xfffffffffffffffe` clamp,
  `FUN_10006d8f0`/`FUN_1000ef140` pair) and is called with `0x1e`, matching the ida32
  `FUN_1000ea1b0(0x1e)` inline. Same logic, different inlining.
