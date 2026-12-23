# ida32-w103: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w103. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt`, each verified absent
from the already-compared list and each having an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`get_idcv_attr`, `find_error`, `auto_unmark`, `get_predef_insn_cmt`, `next_not_tail`,
`fc_calc_block_type`, `set_op_tinfo`, `calc_retloc`.

Selection check (over-approximation of the compared list): every `ida32-*findings.md` file plus
every report section that mentions ida32 (143 sections) was tokenised, and every ida32/ida.dll
export name appearing as an exact token was treated as already compared - a 1,075-name set
(official count is 843; the excess is contextual mention, so the filter is conservative). None of
the eight names is in that set (0 hits each), and each has exactly one ida.dll twin evidence file
whose filename address equals the ida.dll PE export address.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w103\ghidra-proj` (project `ida32w103`) with `-noanalysis`
   (Ghidra PE loader, x86:LE:64:default:windows, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM`,
   JDK 25).
2. One `-process` run per program, each with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`select_candidates.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll
   exports). The ida.dll addresses also match the existing `dll-decomp` evidence filenames.
4. Diffed with `zerg-work\ida32-w103\normalize_diff.py`: drop the 2-line header; address-bearing
   symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`, `_?DAT_1XXXXXXXX`,
   `lRam0000000101XXXXXXXX`, `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the
   `/* 0xADDR serial name */` metadata comment -> `...ADDR`; whitespace collapsed, blank lines
   dropped. "Diff lines" = +/- lines of the unified diff excluding hunk headers. Both raw and
   normalized counts are reported. Full diffs: `zerg-work\ida32-w103\diff-report-utf8.txt`.
5. Cross-check: my ida64 decompiles equal the existing `dll-decomp` evidence after
   normalization for all eight (set_op_tinfo differs only in unresolved call names - `func_ADDR`
   vs `clr_abits`/`set_abits`/`qfree` - because the no-analysis project cannot resolve callees).

## Summary

| export | ida32.dll address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `get_idcv_attr` | `0x1003385f0` | `0x100346060` | yes | 90 | 0 | identical |
| `find_error` | `0x1001e4340` | `0x1001eda60` | no | 131 | 101 | width only |
| `auto_unmark` | `0x1000ed040` | `0x1000f1a20` | no | 178 | 176 | width only (record layout shift) |
| `get_predef_insn_cmt` | `0x1002963f0` | `0x1002a2210` | no | 170 | 158 | width only (insn_t layout) |
| `next_not_tail` | `0x10007b240` | `0x10007db70` | no | 174 | 164 | width only |
| `fc_calc_block_type` | `0x100240300` | `0x10024b730` | no | 250 | 238 | width only (codegen shape) |
| `set_op_tinfo` | `0x1001fac40` | `0x1002047b0` | no | 51 | 29 | width only |
| `calc_retloc` | `0x100282d60` | `0x10028ea40` | yes | 42 | 0 | identical |

Total: 1,086 raw diff lines, 866 after normalization. No export shows a new export-level logic
difference; the seven-name logic-differing set (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll) is unchanged.

## Per-export adjudication

### get_idcv_attr (ida32 0x1003385f0, ida.dll 0x100346060) - identical, 0 diff lines

- Every raw diff line carries a build address only (globals, call targets, metadata comments);
  after normalization both decompilations are byte-identical.
- Evidence: `work\decomp-ida32\dll_get_idcv_attr_1003385f0_ida32.dll.c`,
  `work\decomp-ida64\dll_get_idcv_attr_100346060_ida.dll.c`,
  twin `dll-decomp\dll_get_idcv_attr_100346060.c`.

### calc_retloc (ida32 0x100282d60, ida.dll 0x10028ea40) - identical, 0 diff lines

- Same: all 42 raw diff lines are addresses; normalized diff empty.
- Evidence: `dll_calc_retloc_100282d60_ida32.dll.c` / `dll_calc_retloc_10028ea40_ida.dll.c`;
  twin `dll-decomp\dll_calc_retloc_10028ea40.c`.

### set_op_tinfo (ida32 0x1001fac40, ida.dll 0x1002047b0) - width only, 29 diff lines

- Signature `(uint, uint, char *)` vs `(ulonglong, uint, char *)` - first arg is an ea_t.
- Kernel singleton `+0x5a8` vs `+0x668`; operand-type tree object `+0x638` vs `+0x6f8`.
- Tree node key read as 4-byte `*(uint *)(node + 4)` vs 8-byte `node[4]`, and the paired
  opnum field at `+0x24` vs `+0x28` - same two members, pointer-sized key.
- The 8-byte `{ea, opnum}` pair is one 8-byte stack local in ida32 (`uStackX_8`/`uStackX_c`)
  and a `ulonglong` + `uint` in ida64 (`uStack_68`/`uStack_60`); both are passed to the same
  helper calls (tags 0x9d/0x9c) and the final `FUNADDR(0xf, ...)` is unchanged.
- Evidence: `dll_set_op_tinfo_1001fac40_ida32.dll.c` / `dll_set_op_tinfo_1002047b0_ida.dll.c`;
  twin `dll-decomp\dll_set_op_tinfo_1002047b0.c`.

### find_error (ida32 0x1001e4340, ida.dll 0x1001eda60) - width only, 101 diff lines

- Return type `uint` vs `char *` (ea_t) and `0xffffffff` vs `0xffffffffffffffff`
  (BADADDR) sentinels throughout; kernel singleton `+0x5a8` vs `+0x668`.
- The two `callui(9,0,...)` output slots are `uint[2]` pairs in ida32 and pointer locals in
  ida64; the swap under `param_2 & 1` is identical.
- In the backward scan the bookkeeping variables are assigned in the opposite order
  (`uVar4/param_1` vs `param_1/pcVar6`), but the call arguments agree: `FUN(0, ea-1, 0, 0x14)`
  backward and `FUN(ea+1, ~(ea+1), 0, 4)` forward. Same callui codes 9/0x19/0x1b, same masks
  (0x20000, -0x10000, 0x600, 0x200) and the same 0x12/0x29..0x30 switch.
- Evidence: `dll_find_error_1001e4340_ida32.dll.c` / `dll_find_error_1001eda60_ida.dll.c`;
  twin `dll-decomp\dll_find_error_1001eda60.c`.

### get_predef_insn_cmt (ida32 0x1002963f0, ida.dll 0x1002a2210) - width only, 158 diff lines

- Kernel singleton `+0x5a0` vs `+0x660`; stack frame shifts of 0x10; canary base renamed.
- `insn_t` field offsets for the seven comment sources grow monotonically (+0x10 per entry:
  `+0xc/+0x20/+0x38/+0x50/+0x68/+0x80/+0x98/+0xb0/200` vs
  `+0x18/+0x30/+0x58/+0x80/+0xa8/+0xd0/+0xf8/+0x120/+0x148`) - the insn_t operand array
  element is 8 bytes in ida32 and 0x10 in ida64.
- The ea output slot is a 4-byte `uStack_488` (+ adjacent `uStack_484` view) vs one 8-byte
  `uStack_498`; `case 0x68` reads the same 4-byte field at `+4` (ida64 adds a cast); `case 0x69`
  is the same call with an extra cast. Same constants 0x53/0x400/0x41/0xf0000000, same
  `interr(0xc34)` and `FUNADDR(0x4de)`.
- Evidence: `dll_get_predef_insn_cmt_1002963f0_ida32.dll.c` /
  `dll_get_predef_insn_cmt_1002a2210_ida.dll.c`; twin `dll-decomp\dll_get_predef_insn_cmt_1002a2210.c`.

### next_not_tail (ida32 0x10007b240, ida.dll 0x10007db70) - width only, 164 diff lines

- Signature `(uint)` vs `(ulonglong)`; kernel singleton `+0x5a8` vs `+0x668`; BADADDR
  sentinels `0xffffffff` vs `0xffffffffffffffff`.
- All netnode-tree member offsets shift by +8 (`+0x300/+0x318/+0x320` vs
  `+0x308/+0x320/+0x328`, `+0x328` rangeset vs `+0x330`) and the entry fields `+0x20/+0x24`
  (ida32) vs `+0x28/+0x30` (ida64); the 0x600/0x200 mask, `interr(0x48)` and the
  `swi(3)` trap are identical.
- The tail formula `*(int *)(node+0x1c) + -1 + (int)node[4]` vs `node[4] + -1 + node[5]`
  is the same `ea - 1 + val`; ida32's node base points 4 bytes into the entry (extra dword
  member), so its ea/val pair is `+0x1c/+0x20` where ida64 has `+0x20/+0x28`.
- The final index branch is the same condition: ida32's `(int)(idx-1) < 0` is rendered in
  ida64 as `(idx & 0xfff) == 0` (equivalent; dead in both after the earlier `idx == 0` return),
  and `(cur_ea-1)+idx` vs `ea + (idx-1)` compute the same next ea. Same constants 0x14, 0xfff,
  0x600/0x200.
- Evidence: `dll_next_not_tail_10007b240_ida32.dll.c` / `dll_next_not_tail_10007db70_ida.dll.c`;
  twin `dll-decomp\dll_next_not_tail_10007db70.c`.

### auto_unmark (ida32 0x1000ed040, ida.dll 0x1000f1a20) - width only, 176 diff lines

- ea_t parameters `(uint, uint, int)` vs `(longlong *, longlong *, int)`; kernel singleton
  `+0x5a8` vs `+0x668` and the auto-queue object `+0x520` vs `+0x5e0`; sentinel `0xfffffffe`
  vs `0xfffffffffffffffe` (BADADDR-1); `interr(0x2c)` and the `swi(3)` path identical.
- The auto-queue record stride is 0x48 in both builds, but every field used inside the record
  is +0x20 in ida64 (`+0x68/+0x70/+0x78/+0x80/+0x88` vs `+0x88/+0x90/+0x98/+0xa0/+0xa8`),
  i.e. a uniform base shift of the record, not a different member; the tree-node fields are
  `+0x1c/+0x20` (ida32) vs `+0x20/+0x28` (ida64), again one pointer-sized entry shift.
- The stack buffer `uStackX_8` is a single 8-byte local in ida32 (ea + high dword passed
  separately as `CONCAT44`) and two pointer locals in ida64 (`plStack_38`, `puStack_30`) - same
  two arguments to the same helper calls.
- Evidence: `dll_auto_unmark_1000ed040_ida32.dll.c` / `dll_auto_unmark_1000f1a20_ida.dll.c`;
  twin `dll-decomp\dll_auto_unmark_1000f1a20.c`.

### fc_calc_block_type (ida32 0x100240300, ida.dll 0x10024b730) - width only, 238 diff lines

- `segment_t` stride `0x38` vs `0x40`; container member `param_1[8]` vs `param_1[9]` and count
  `param_1[0xb]` vs `param_1[0xc]`; the segment ea field is read as `int` at `+4` vs `ulonglong`
  at `+8`; kernel singleton `+0x5a8` vs `+0x668`.
- The 0x238-byte stack noise is the initialisation of two `insn_t` objects: ida32 shows dozens
  of inlined zero stores plus three sentinels, ida64 shows two init-helper calls plus two
  sentinels - same two insn objects, same 0xffffffff/0xffffffffffffffff sentinel values.
- The "ea is valid" guard is `iVar1 != -1` in ida32 and
  `uVar7 < (*(int *)(*(kernel+0x18)+0x18) == 8 ? -1 : 0x100000000)` in ida64 - the same
  max-ea bound test, where 0x100000000 is the 32-bit address limit and -1 is BADADDR; it is a
  no-op bound in both modes.
- Same `decode_insn` pair, same vtable slot `+0x58`, same masks 0x800000/0x600/0x200, same
  `is_indirect_jump_insn`/`is_call_insn` sequence and same else-branch guard
  `(uVar5 >> 0x16 & 1) == 0` (ida32) / `(uVar4 >> 0x16 & 1) == 0` (ida64) - the same test on
  the same value, only the local name differs - followed by `FUNADDR(kernel, ea)` in both.
- Evidence: `dll_fc_calc_block_type_100240300_ida32.dll.c` /
  `dll_fc_calc_block_type_10024b730_ida.dll.c`; twin `dll-decomp\dll_fc_calc_block_type_10024b730.c`.

## Conclusion

Eight previously uncompared ida32 exports: two are fully identical after address
normalization and six are width-only (pointer/ea_t width, BADADDR sentinels, kernel and record
layout shifts, inlining/codegen shape). No export changes the seven-name logic-differing set.
The running unique total is 851 compared exports (843 + 8); the coordinator maintains the
official bookkeeping.
