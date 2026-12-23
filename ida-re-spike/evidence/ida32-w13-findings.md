# ida32-w13: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w13` (swarm). Own scope: comparison of eight ida32.dll functions against
their ida.dll twins. Private Ghidra 12.2 project `zerg-work\ida32-w13\ida32w13` (one
import each of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25). Decompiled
with `ida-re\tools\ghidra-scripts\DecompileSelected.java` by export name into
`zerg-work\ida32-w13\decomp32\` and `decomp64\`.

Selection: each of the eight was verified present in `ida32-dll-exports.txt`, absent
from the already-compared set of the 21 ida32 rounds (ida32core/more/next/next2/
verdicts/w1..w12 findings plus F42's `get_license_manager`/`getinf` and the coordinator
rounds F372/F381/F385/F424 - a word-boundary grep over every `ida32*-findings.md`
returns 0 hits for all eight), and its ida.dll twin verified to have an evidence file
in `ida-re\evidence\dll-decomp`.

Normalization: addresses in the `0x1........` image range -> `ADDR` (`0x100000000`
kept as `LIMIT`), `FUN_*`/`func_0x*`/`thunk_FUN_*` -> `FUN`, `uRam/lRam*` globals ->
`GLOBAL`, `code_r0x*`/`joined_r0x*`/`LAB_*` -> `LABEL`, Ghidra stack/local temporaries
-> `STACK`/`VAR`. Numbers, hex offsets and C types are deliberately kept. Script:
`zerg-work\ida32-w13\normalize_diff.py`; full diffs: `zerg-work\ida32-w13\diff-all.txt`.

Provenance: all eight ida.dll decompiles resolve to exactly the recorded addresses of
the `dll-decomp` evidence files. Five bodies are byte-identical to the recorded files;
`set_func_start`, `set_default_sreg_value` and `demangle_name` differ only in symbol
resolution (`netnode_delblob`/`qfree`/`get_ph`/`auto_mark_range` named in the recorded
files, raw `func_0x...` in this fresh project) - code text identical otherwise. Both
sides of every diff below come from the same project/symbol set, so no symbol-name
artifact enters the comparison.

## Summary

| export | ida32 addr | ida.dll addr | diff lines | verdict |
|---|---|---|---|---|
| `set_func_end` | `0x1002192e0` | `0x1002243b0` | 312 | WIDTH-ONLY |
| `set_func_start` | `0x100219320` | `0x1002243f0` | 171 | WIDTH-ONLY |
| `split_sreg_range` | `0x100107020` | `0x10010d100` | 6 | WIDTH-ONLY |
| `set_default_sreg_value` | `0x100106f00` | `0x10010ce50` | 20 | WIDTH-ONLY |
| `add_hidden_range` | `0x100078cc0` | `0x10007b460` | 17 | WIDTH-ONLY |
| `get_frame_size` | `0x10024bc90` | `0x100256d00` | 7 | WIDTH-ONLY |
| `demangle_name` | `0x10030ba50` | `0x100319160` | 2 | WIDTH-ONLY |
| `patch_dword` | `0x1001de130` | `0x1001e77d0` | 29 | WIDTH-ONLY |

Totals: 8/8 width-only, 0 genuine logic differences, 564 normalized diff lines. No
non-width difference survived examination; no control-flow or data-flow change found.
The logic-differing set remains three exports: `init_database`, `save_database`,
`get_loader_name`.

Recurring width pattern in every pair: the kernel global object is reached at
`+0x5a8`/`+0x5e8` in ida32 against `+0x668`/`+0x6a8` in ida.dll (**+0xc0**), EA
parameters are `int`/`uint`/`undefined4` (32-bit) in ida32 against
`longlong`/`ulonglong`/`undefined8` (64-bit) in ida.dll, `BADADDR` is `0xffffffff`
vs `0xffffffffffffffff`, and the stack-cookie global differs
(`_DAT_101f9c240` vs `_DAT_101fb7140`).

## Per-function evidence

### set_func_end (ida32 0x1002192e0, ida.dll 0x1002243b0) - 312 diff lines
Same body throughout: function-tree lookups, `interr(0x608/0x609/0x60a)` traps,
the range-chunk walk and the xref-block loop all map 1:1 with the same call order.
Residual differences are all width/layout:
- kernel `+0x5a8` -> `+0x668`; function-tree container `+0x538` -> `+0x588`
  (**+0x50**); range container `+0x4f0` -> `+0x538` (**+0x48**).
- `func_t` fields: flags `[2]` of a `uint*` (+8) vs `*(uint *)(puVar7 + 2)`
  (+0x10); child/owner `[4]` (+0x10) vs `[3]` (+0x18); range count `[0x1a]`
  (+0x68) vs `*(int *)(puVar7 + 0x10)` (+0x80, **+0x18**); range vector
  `+0x1c` (+0x70) vs `[0x11]` (+0x88, **+0x18**); range element 4 vs 8 bytes
  (stride `lVar17 += 8` vs `lVar18 += 0x10`, index scale `>> 3` vs `>> 4`).
- btree node record: count `[5]` (+0x14) vs `[4]` (+0x20), key array `+6`
  (+0x18) vs `[5]` (+0x28), element 4 vs 8 bytes.
- EA stores inside range records at `+4` vs `+8`; BADADDR `0xffffffff` vs `-1`;
  `CONCAT44(puStack_70._4_4_,puVar8[1])` vs plain 8-byte pointer store;
  `(ulonglong)puVar18 & 0xffffffff` truncation casts disappear in ida.dll.
- Artifacts only: ida.dll renders the second search as `FUN_10008d6c0`/
  `FUN_10021b810` calls where ida32 inlines the same helpers, and ida.dll resolves
  `xrefblk_t_first_to` by name where ida32 shows `func_0x0001000b2060`. No condition,
  constant or call order differs semantically.

### set_func_start (ida32 0x100219320, ida.dll 0x1002243f0) - 171 diff lines
Same body: early returns 3/1/2, the segment lookups, the `0x22` notification, the
bounded loop over the function's range vector, the regarg vector teardown, and the
final `FUN(1,0,...)`/`FUN(1,1,...)` sreg fixups in the same order. Differences:
- kernel `+0x5a8` -> `+0x668`; tree `+0xa7` -> `+0xb1` (0x538 vs 0x588);
  segment container `+0x9e` -> `+0xa7` (0x4f0 vs 0x538).
- `func_t` fields: flags +8 vs +0x10; child `[4]` (+0x10) vs `[3]` (+0x18);
  count `[5]` (+0x14) vs `[4]` (+0x20); range vector `+6` (+0x18) vs `[5]` (+0x28);
  regarg vector +0x60 vs +0x78, regarg count +0x58 vs +0x70, range count +0x68 vs
  +0x80, range vector +0x70 vs +0x88; element strides 4 -> 8 (`lVar12 += 8` ->
  `lVar12 += 0x10`).
- Inner btree record: flags +8 vs +0x10, child +0x10 vs +0x18; `[0x18]/[0x14]`
  (+0xa0/+0xb0 region) -> `[0x28]/[0x20]`; sorted-array element 4 -> 8 bytes.
- BADADDR `0xffffffff` vs `0xffffffffffffffff`; `puVar10[0x18]=0; puVar10[0x19]=0`
  (two 4-byte fields after `qfree`) vs `puVar10[0xf]=0` (one 8-byte field).
- The 8-byte flags read `*(ulonglong *)(puVar10 + 2)` vs `puVar10[2]` is the same
  field and same `>> 10 & 1` / `& 0xfffffffffffffbff` bit manipulation.

### split_sreg_range (ida32 0x100107020, ida.dll 0x10010d100) - 6 diff lines
Only `param_1`/`param_3` (`ea_t`-shaped, `undefined4` -> `undefined8`) and the kernel
global `+0x5a8` -> `+0x668`. The bounds checks against `+0x44`/`+0x48`/`+0x50`, the
forwarding call and the `& 0xffffffffffffff00` return are identical.

### set_default_sreg_value (ida32 0x100106f00, ida.dll 0x10010ce50) - 20 diff lines
Same body: range check, table lookup, compare/store, `update_segm`, `auto_mark_range`,
the recursive sreg call, then the tree walk. Differences: `param_1` element 4 -> 8
bytes (`param_1[iVar3 + 8]` vs `[iVar3 + 7]`), `param_3` (sreg value) `int` ->
`longlong`, kernel `+0x5a8` -> `+0x668`, sreg table field `+0x31c` -> `+0x3c4`
(**+0xa8**), tree `+0x9e` -> `+0xa7`.

### add_hidden_range (ida32 0x100078cc0, ida.dll 0x10007b460) - 17 diff lines
Two EA parameters 4 -> 8 bytes. The four cache initializations are the same four
address-sized fields with the same values in the same order: ida32 writes
`+0x4dc=0` (4B), `+0x4e0=-1` (8B covering two fields), `+0x4e8=-1` (4B); ida.dll
writes `+0x510=0`, `+0x518=-1`, `+0x528=-1`, `+0x520=-1` (each 8B; the 0x528/0x520
order is instruction scheduling). Hidden-range record fields are 4 vs 8 bytes
(`uStack_38`/`uStack_34` pair vs one `uStack_38`; `uStack_14` vs `uStack_c`), and the
container call is `+0x470` -> `+0x498` (**+0x28**).

### get_frame_size (ida32 0x10024bc90, ida.dll 0x100256d00) - 7 diff lines
Return `int` -> `longlong`, and the same three `frame_t` members are summed in the
same order at `+0x18`/`+0x1c`/`+0x14` (ida32) vs `+0x28`/`+0x30`/`+0x20` (ida.dll) -
each member is pointer-sized, so the offsets shift by +0x10/+0x14/+0xc. The
`FUN(0x3c,...)` call, the bitness fallback `1 << (cVar1 + 4 & 0x1f)` and both returns
are identical.

### demangle_name (ida32 0x10030ba50, ida.dll 0x100319160) - 2 diff lines
One line: the kernel global `+0x540` vs `+0x600` (**+0xc0**), loading the same
demangler object pointer. Everything else is identical.

### patch_dword (ida32 0x1001de130, ida.dll 0x1001e77d0) - 29 diff lines
`param_1` EA `uint` -> `ulonglong`; kernel `+0x5a8` -> `+0x668`; the first patch call,
the `dbnetnode` check and the second call at `param_1 + 2` are the same. The one
candidate hunk is the max-EA guard:
- ida32: `if (0xfffffffc < param_1) return bVar3;` - i.e. proceed only when
  `param_1 <= 0xfffffffc`, with BADADDR (0xffffffff) as the limit.
- ida.dll: `limit = 0xfffffffe; if (*(int *)(puVar1[3] + 0x18) == 8) limit =
  0xfffffffffffffffd; if (param_1 < limit) { ... }` - the limit is `max_ea - 2` with
  `max_ea = 0x100000000` for a 32-bit IDB or `-1` for a 64-bit IDB, and the runtime
  address-size check exists only in the 64-bit engine.
Judgment: **width-only**, the same 32-bit specialization class recorded for
get_16bit (ida32-w10), get_item_end (ida32-w9), plan_and_wait (ida32-w2) and
add_func_ex (ida32-verdicts): with a 32-bit `ea_t` the `max_ea` clamp is a compile-time
constant against BADADDR, so the db-width branch and the masked upper-word read cannot
exist. The boundary behavior can only differ for `param_1` in
{0xfffffffd,0xfffffffe,0xffffffff} - the top addresses at/above 32-bit BADADDR - not
for any ordinary EA.

## Cross-export note

The same shifts repeat and agree with earlier rounds: kernel `-0xc0`
(+0x5a8/+0x5e8 -> +0x668/+0x6a8), function-tree container +0x50, range container
+0x48, `func_t` range count/vector +0x18, sreg table +0xa8, hidden-range container
+0x28, element strides 4 -> 8 (range, btree key, sorted-array, xrefblk). Every pair
keeps an identical branch skeleton; no 64-bit-only whole code path appears here (no
analogue of init_database's `is_cvt64` block or save_database's guarded flush).

## Evidence
- `C:\Users\palaa\code\zerg-work\ida32-w13\decomp32\` and `decomp64\` - the 16 decompiled .c files.
- `C:\Users\palaa\code\zerg-work\ida32-w13\diff-all.txt` - full normalized unified diff (564 diff lines).
- `C:\Users\palaa\code\zerg-work\ida32-w13\normalize_diff.py` - normalization and pairing.
- `C:\Users\palaa\code\zerg-work\ida32-w13\import-ida32.log`, `import-ida64.log`, `decomp-ida32.log`, `decomp-ida64.log` - import/decompile provenance.
- ida.dll twins: `C:\Users\palaa\code\ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.

[done] eight exports (set_func_end, set_func_start, split_sreg_range, set_default_sreg_value, add_hidden_range, get_frame_size, demangle_name, patch_dword) compared: all width-only, 564 diff lines total, no logic difference
