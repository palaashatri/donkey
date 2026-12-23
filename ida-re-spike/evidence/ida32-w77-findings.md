# ida32-w77 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w77 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w77/ghidra-project` (`ida32w77`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled
by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w77/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w77/normalized/` (driver `diff_pairs.py`; results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project (same convention as the report).

## Selection

`pick_candidates.py` checked all 1,896 names in `ida32-dll-exports.txt` against whole-token
mentions in every `ida32*findings*.md` under `ida-re/evidence` (the already-compared list;
757 names matched, a conservative over-approximation of the merged union) and required an
exact ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`: 955 candidates remained.
The eight below were re-checked with `verify_uncompared.py` against all 197 `*findings*.md`
files in `ida-re/evidence`: seven have zero mentions anywhere; `reg_finder_ctr` has three
mentions (`procs-body-w15/w4/w8-findings.md`) as a callee of processor-module register-finder
construction, not as an ida32 comparison. None of the eight is among the seven known
logic-differing exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`). All eight appear in the
report's ida.dll-only coverage entries (F283/F284 document their 64-bit twins at
0x10160xxxx), but none was ever part of an ida32-vs-ida.dll comparison - this round adds it.

The eight form one coherent slice of the register-value finder (`reg_finder_*`), the
constant-tracking engine behind `op_stkvar`/`recalc_spd`: object lifecycle (`ctr`, `dtr`),
resolution (`can_resolve_mem`), one-instruction emulation (`emulate_mem_read`), cache
control (`invalidate_cache`, `invalidate_xrefs_cache`), operand construction (`make_rfop`)
and stack-variable modification guard (`may_modify_stkvar`).

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames. Numbers,
struct offsets and C types are kept so width/layout differences stay visible.
`raw` = changed lines (both sides) of the un-normalized unified diff; `diffA` = after
address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long`, `uint/ulong`, dword/qword memory ops).

Export addresses below were independently re-read from the PE export directories with
pefile (`pe_addr_check.py`) and match the Ghidra-resolved symbols exactly.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| reg_finder_can_resolve_mem | 0x1015ec9e0 | 0x101603fe0 | 8 | 4 | 2 | WIDTH-ONLY |
| reg_finder_ctr | 0x1015eca30 | 0x101604030 | 20 | 14 | 14 | WIDTH-ONLY (layout) |
| reg_finder_dtr | 0x1015ecb40 | 0x101604140 | 30 | 18 | 18 | WIDTH-ONLY (layout) |
| reg_finder_emulate_mem_read | 0x1015ecc60 | 0x101604260 | 359 | 221 | 205 | WIDTH-ONLY (layout + inlining) |
| reg_finder_invalidate_cache | 0x1015ecd90 | 0x1016043a0 | 62 | 48 | 46 | WIDTH-ONLY (layout) |
| reg_finder_invalidate_xrefs_cache | 0x1015ecda0 | 0x1016043b0 | 28 | 22 | 20 | WIDTH-ONLY (layout) |
| reg_finder_make_rfop | 0x1015eceb0 | 0x1016044c0 | 6 | 2 | 2 | EFFECTIVELY IDENTICAL (comment only) |
| reg_finder_may_modify_stkvar | 0x1015ecee0 | 0x1016044f0 | 16 | 6 | 6 | WIDTH-ONLY (layout) |

Totals: 529 raw diff lines, 335 after address normalization, 313 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven.

## Per-export notes

### reg_finder_can_resolve_mem (ida32 0x1015ec9e0, ida 0x101603fe0) - 4 diffA lines
- Signature only: `undefined4 param_2` vs `undefined8 param_2` (an EA). Body is one
  indirect call `FUN_ADDR(param_2)` and a char return in both. Everything else matches
  after address normalization, including the instruction-count comment (1516 vs 1517).

### reg_finder_ctr (ida32 0x1015eca30, ida 0x101604030) - 14 diffA lines
- Stored fields `param_1+0xa0/0xa8/0xc8` (ida32) vs `+0xc0/0xc8/0xe8` (ida.dll): each is
  `+0x20`, the two-pointer widening of the sub-objects in front of them.
- Allocation sizes `FUN_ADDR(0x38)` vs `(0x40)` and `FUN_ADDR(0x28)` vs `(0x30)` - the
  same node types with one pointer-sized member more in the 64-bit build (+8 each).
- Same sequence of `qalloc_or_throw(0x20)`/`FUN_ADDR(0x10)` allocations, same null checks,
  same initialization of every node (`*VAR = VAR; VAR[1] = 0; ... *(undefined2 *)(VAR + 0x18) = 0x101`).

### reg_finder_dtr (ida32 0x1015ecb40, ida 0x101604140) - 18 diffA lines
- Same fields as ctr: `+0xa0/+0xa8/+0xc8` vs `+0xc0/+0xc8/+0xe8`.
- Three identical teardown blocks in the same order in both builds (free nested object,
  free node with `func_ADDR(VAR,0x10)`, zero the field); only the field offsets and the
  decompiler's context alignment differ.

### reg_finder_emulate_mem_read (ida32 0x1015ecc60, ida 0x101604260) - 221 diffA / 205 diffW lines
The largest pair; all differences are width/layout/inlining:
- Input record array `param_3`: stride `param_3[1] * 4` dwords (ida32) vs `* 3` qwords
  (ida.dll); the record is 0x10 bytes in ida32 and 0x18 in ida.dll (three pointer-sized
  fields, 12 -> padded 16 vs 24). Loop step `piVar14 + 4` vs `plVar16 + 3`.
- Output vector element `uval_t`: 4-byte `int` (ida32, `piStack_58[idx] = iVar9`) vs 8-byte
  `undefined8` (ida.dll, `*(undefined8 *)(lStack_58 + idx * 8) = uVar12`); the
  `qvector_reserve` calls show 2 vs 4 explicit arguments because the template helper is
  inlined to a different depth.
- Output record written at stride 0x10 (ida32: `{u64 at +0, int at +8, short at +0xc,
  u16 at +0xe}`) vs 0x18 in ida.dll (fields at `+8/+0x10/+0x14`); in ida.dll this
  fill/dedup loop is the out-of-line call `FUN_1015fb0f0(param_2,&lStack_58,param_6)` while
  ida32 inlines it (FUN_1001e9d00 + local sort).
- RB-tree node size 0x28 vs 0x30: allocation `FUN_1015e0268(0x28)` vs
  `FUN_1015ef998(0x30)`, size-overflow sentinel `0x666666666666666` (=(2^64-1)/0x28) vs
  `0x555555555555555` (=(2^64-1)/0x30), field `+0x1c` vs `[4]` (0x20), flag byte `[4]` vs `[5]`.
- Address-space clamp: ida.dll truncates the EA to the database address width
  (`uVar15 = *(...+0x10); ... & uVar14`, with `0x100000000` vs `-1` chosen by the
  `+0x18 == 8` 8-byte-address flag) and bounds-checks `lVar9 - param_4`; ida32 (always
  32-bit) checks `~param_4 < uVar18` and passes `param_4` straight to
  `get_data_value(dest, ea, size)`. Same guard semantics in a 2^32 address space.
- Same control flow otherwise: same `FUN(param_1,uVar18)` vtable call at `+0x20`, same
  `param_1+0x14 & 2` branch, same tree lookup/insert, same `extend_sign(dest, param_4,
  param_5)`, same early-outs and `return 0/1`.

### reg_finder_invalidate_cache (ida32 0x1015ecd90, ida 0x1016043a0) - 48 diffA lines
- Signature `uint param_2, int param_3` vs `ulonglong param_2, longlong param_3` (EA width).
- Object fields `param_1[0x17]/[0x15]/[0x14]` vs `[0x1b]/[0x19]/[0x18]` (each +0x20 bytes),
  byte fields `+0x1a` vs `+0x1e`, tree key `*(uint *)(VAR+4)` vs `VAR[4]` (0x20), record
  index `VAR[5]` vs `VAR[6]`, member `+0x24` vs `[5]` (0x28).
- The short-circuit `(A != 2) && (call(...), ret != 0)` is printed nested (`if (A != 2) {
  call; if (ret != 0) ... }`) in ida.dll - same condition, same call arguments.
- Stack temp `undefined8 uStackX_8` vs eight `undefined4 STK` slots - the same 8-byte
  buffer holding the union written by the vtable call.

### reg_finder_invalidate_xrefs_cache (ida32 0x1015ecda0, ida 0x1016043b0) - 22 diffA lines
- Signature `uint param_2` vs `ulonglong param_2`.
- Field `param_1+0xc8` vs `+0xe8` (+0x20), tree key `+0x1c` vs `[4]`, flag byte `VAR+4`
  vs `[5]`; node teardown `func_ADDR(VAR,0x28)` vs `(VAR,0x30)` (node size +8).
- Same predicate `(char at +0x19 == 0 && key <= param_2) && node != root`, same
  `param_3 == 2` early return, same calls.

### reg_finder_make_rfop (ida32 0x1015eceb0, ida 0x1016044c0) - 2 diffA lines
- Byte-identical after address normalization except the decompiler's instruction-count
  comment (1525 vs 1526). EFFECTIVELY IDENTICAL.

### reg_finder_may_modify_stkvar (ida32 0x1015ecee0, ida 0x1016044f0) - 6 diffA lines
- Operand record field `param_4+0xc` vs `+0x18`, and the per-entry stride in the same
  record `* 0x18` vs `* 0x28` (+0x10); same bounds `[VAR+0x68]/[VAR+0x6c]`, same bitmask
  test `&UNK_ADDR + VAR*4`, same two calls and `!= 2` check.

## Provenance

Fresh ida.dll decompiles were matched against the recorded `dll-decomp` evidence files
(`dll_reg_finder_*_10160*.c`): five are byte-identical after the 2-line header, and three
(`reg_finder_dtr`, `reg_finder_emulate_mem_read`, `reg_finder_invalidate_cache`) differ only
in imported-call names (`qfree`/`get_fchunk`/`get_data_value` in the full-analysis evidence
vs `func_ADDR` in my `-noanalysis` decompiles). The addresses are proven equal through the
ida.dll export table: qfree 0x1003afc60, get_fchunk 0x100223c60, get_data_value 0x10007c540
(`pe_check.py`). Same functions, same bodies.

## Justification of verdicts

Every residual non-width line was one of: (a) a struct field offset moved by a multiple of
4/8 bytes because pointer/EA-sized members widened (all pairs), (b) an allocation size,
node stride or tree-overflow sentinel derived from the same struct (ctr, dtr, emulate_mem_read,
invalidate_*, may_modify_stkvar), (c) the 32-bit build's compile-time 2^32 address bound vs
the 64-bit build's runtime address-width clamp (emulate_mem_read), or (d) decompiler
inlining/shape of the same template helper (emulate_mem_read, invalidate_cache). No branch,
call, constant or memory access is present in one build and missing in the other.

[done] eight reg_finder_* exports compared (all width-only or identical; no new logic difference; seven logic-differing exports unchanged)
