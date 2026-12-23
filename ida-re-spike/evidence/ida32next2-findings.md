# ida32next2: 64-bit vs 32-bit comparison of four ida32.dll exports

Worker: ida32next2. Scope: `plan_and_wait`, `bin_search`, `init_database`, `getinf` only.

## Method

1. `ida32.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32next2\ida32next2` with `-noanalysis` (Ghidra PE loader,
   x86:LE:64:default:windows). `ida.dll` was imported the same way into the same private project
   as a control.
2. One `-process` run per program with `DecompileSelected.java` decompiled the four exports by name:
   - ida32: `plan_and_wait` @ `0x1000ed350`, `bin_search` @ `0x1001e3870`,
     `init_database` @ `0x1000557c0`, `getinf` @ `0x1001d9210`
   - ida.dll: `plan_and_wait` @ `0x1000f1d70`, `bin_search` @ `0x1001ecf30`,
     `init_database` @ `0x100056d00`, `getinf` @ `0x1001e2520`
   - The four fresh ida.dll decompilations are **byte-identical** to the evidence files in
     `ida-re\evidence\dll-decomp` (SHA-256 checked), and the fresh ida32 `getinf` is byte-identical
     to the existing ida32-side evidence `dll_getinf_1001d9210.c`, so this pipeline reproduces the
     established method exactly.
3. Diffed with `zerg-work\ida32next2\normalize_diff.py` (same rules as ida32core: address-bearing
   tokens -> `ADDR`, 3-line file header dropped). "Diff lines" = +/- lines in the unified diff,
   excluding headers.
4. Ground truth beyond pseudocode: `CallSeq.java` re-created each function body from the raw bytes
   and listed instruction/call counts and call targets in order; `MiniDump.java` disassembled
   entries. `plan_and_wait` is a thunk in both builds - ida32 `0x1000ed350` jmps to `0x1000eade0`,
   ida.dll `0x1000f1d70` jmps to `0x1000ef850` - and the pseudocode/ground-truth comparison covers
   the implementation, not the 6-instruction thunk.

## Summary

| export | ida32 address | ida.dll address | normalized-equal | diff lines | any difference NOT just 32-bit address sizing? |
|---|---|---|---|---|---|
| `plan_and_wait` | `0x1000ed350` (thunk) -> `0x1000eade0` | `0x1000f1d70` (thunk) -> `0x1000ef850` | no | 99 | no - all width/layout, incl. the 64-bit-only EA clamp (see below) |
| `bin_search` | `0x1001e3870` | `0x1001ecf30` | no | 619 | no |
| `init_database` | `0x1000557c0` | `0x100056d00` | no | 195 | **yes** - ida.dll has an `is_cvt64`-guarded 32->64-bit conversion/reopen block that ida32 lacks |
| `getinf` | `0x1001d9210` | `0x1001e2520` | no | 10 | no |

Raw ground truth (own project, bodies re-created from bytes):
`plan_and_wait` 200 insn/23 calls (ida32) vs 223/23 (ida.dll); `bin_search` 555/27 vs 554/27;
`init_database` 124/16 vs 216/31; `getinf` 45/9 vs 45/9.

## plan_and_wait (ida32 0x1000ed350 -> impl 0x1000eade0; ida.dll 0x1000f1d70 -> impl 0x1000ef850) - not equal, 99 diff lines

- Parameters/locals `uint` vs `ulonglong` (`ea_t`), `0xffffffff` vs `0xffffffffffffffff`
  (`BADADDR`), `0xfffffffe` vs `0xfffffffffffffffe`.
- Kernel global object fields `+0x5a8` (ida32) vs `+0x668` (ida.dll), same `-0xc0` shrink as in
  ida32core's exports; list index `plVar2 + 0x9e` vs `+0xa7`; `*(longlong *)(*plVar11 + 0x520)`
  vs `+0x5e0`; node number read as `*(undefined4 *)(plVar11 + 0x1c)` vs `plVar11[4]`; segment
  flag word at `+0x18` vs `+0x2c`; list sentinel allocation `0x20` vs `0x28`.
- The only structural difference is the **64-bit-only EA-limit clamp**, absent from ida32:
  ida.dll does `if (... && param_1 <= *(ulonglong *)(seg + 0x10)) { limit = (*(int *)(seg + 0x18)
  == 8) ? 0xffffffffffffffff : 0x100000000; if (limit < param_2) param_2 = limit; ... }` in both
  of the two getinf-gated blocks; ida32 has no equivalent code (no `0x100000000` constant can
  exist with 32-bit `ea_t`). The 23-instruction size delta between the implementations is
  consistent with this clamp (two copies) being compiled out of the 32-bit build.
- Call sequences correspond 1:1 (`get_merge_state` x2, `getinf` x2, `callui` x3, `update_segm`,
  etc.), so there is no other code difference.

## bin_search (ida32 0x1001e3870, ida.dll 0x1001ecf30) - not equal, 619 diff lines

- The largest diff is dominated by decompiler local renaming (`uVar16` -> `uVar18`, `plVar11` ->
  `plVar12`, ...) and stack-slot renumbering caused by the smaller 32-bit frame.
- Width differences throughout: `ulonglong`/`undefined8` -> `uint`/`undefined4`, `BADADDR`
  `0xffffffffffffffff` -> `0xffffffff`, `CONCAT71((int7)..., 1)` -> `CONCAT71((uint7)(uint3)..., 1)`,
  `CONCAT44` high halves, an added `bVar23` boolean temp, `(int)` casts on segment sizes.
- Same struct shift: `+0x668` -> `+0x5a8` (5 occurrences each, the only constant-set difference
  besides entry addresses and one `0xffffffff00000000` 64-bit clear mask that has no 32-bit
  counterpart).
- Ground truth confirms the same function: 27 calls in the same order on both sides
  (`qvector_reserve`, `nbits`, `getinf_flag`, `bitcount` x2, `is_mapped` x2, `next_addr`,
  `prev_addr`, `callui` x2, `qalloc_or_throw` x2, `toupper` x2, `show_auto`, `qfree` x2, ...) and
  555 vs 554 instructions. No non-width difference found.

## init_database (ida32 0x1000557c0, ida.dll 0x100056d00) - not equal, 195 diff lines

Width/layout differences (expected):
- `int` -> `undefined4` return, mutex/global addresses, `+0x1d9` -> `+0x1d1` batch-context field,
  stack frame `0x148` -> `0x118` (dbctx locals 8-byte -> 4-byte), `qfree` destructor blocks
  renumbered.

**Non-width difference (ground-truth confirmed, not a decompiler artifact):**
- ida32's `init_database` is 124 instructions / 16 calls / body `0x1000557c0..0x100055978`;
  ida.dll's is 216 instructions / 31 calls / body `0x100056d00..0x100057044`.
- ida.dll contains a conversion block guarded by `is_cvt64()` (called at `0x100056e17`) that is
  entirely absent from ida32: two message prints (`FUN_10004bc80`), two ask/check calls
  (`FUN_100053d00`), `term_database()`, `set_database_flag(...)`, the runtime flag setter
  (`0x1003b6410`), `FUN_10029f7e0(db_ctx + 0x28, ...)`, `callui(0xb4)` and a second
  `FUN_100054ff0` (database open) call, plus the extra cleanup `FUN_100052240` and one more
  `qfree` block.
- This is the 32->64-bit database conversion/reopen path, which only exists in the 64-bit build;
  it is bitness-driven but it is an entire conditional code path, not a width change of a value.

## getinf (ida32 0x1001d9210, ida.dll 0x1001e2520) - not equal, 10 diff lines

- Only: `undefined8 uStack_20` -> `undefined4`, `0xffffffffffffffff` -> `0xffffffff` (`BADADDR`),
  `lRam + 0x260` -> `+0x208`, `*(undefined8 *)(lStack_28 + 0x5d0)` ->
  `*(undefined4 *)(lStack_28 + 0x514)`.
- Ground truth: 45 instructions / 9 calls on both sides, same call order. This corroborates F42:
  purely 32-bit address sizing.

## Notes for the coordinator

- ida32 `0x1000ed350` and ida.dll `0x1000f1d70` are 6-instruction thunks; the compared bodies are
  `0x1000eade0` and `0x1000ef850`.
- The number shown in the decompiler header comment (`/* 0x557c0  947  init_database */`) is not
  an instruction count of the function - raw body instruction counts are 124 vs 216 - so it must
  not be used to compare function sizes.

[done] four exports compared: getinf and bin_search differ only by 32-bit address sizing; plan_and_wait differs only by width plus the removed 64-bit EA clamp; init_database has an is_cvt64-guarded conversion block present only in ida.dll
