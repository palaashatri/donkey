# ida32-w133: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w133 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w133/proj/ida32w133`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds whose names start with
a-c or h-z (d-g belongs to ida32-w127). The compared set was rebuilt from the report's
`### F<n>.` blocks: only blocks that mention ida32 at all were treated as comparison
records (175 such blocks), and a candidate counts as compared if its exact name token
appears in any of them. Every `ida32*.md` findings file under `ida-re/evidence`
(137 files at pick time, including all `ida32-w1*` files present: w1, w10-w19,
w100-w126, w128-w132; w127 is still in flight and its file does not exist) was
searched as a whole token for every candidate name; any mention excludes the name.
390 names survived.

The eight chosen were then re-checked individually:

- Their `ida32.dll` addresses (`0x10007bee0`, `0x1003569d0`, `0x10024c140`,
  `0x100253280`, `0x1002834f0`, `0x1000a2700`, `0x1003b3ee0`, `0x10012ba80`) have
  ZERO occurrences in all `ida32*.md` evidence files and the report. The `ida.dll`
  addresses occur only in the report's 64-bit export-documentation lines, never in
  an ida32-vs-ida64 F block.
- Each name has ZERO hits in `swarm-board.md` (included in the corpus).
- None is in the seven-name logic-differing set (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names
   from each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`), same normalization as the
   preceding ida32 rounds: `lRam/puRam/uRam00000001XXXXXXXX`, `func_0x...`,
   `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1...`, `code_r0x0*1...`, `(ram,0x1...)`
   and bare `0x1...` address literals -> ADDR; request header dropped. "Raw" = +/-
   lines of the full decompiled text before normalization (so it includes the one
   differing `// resolved:` header line per pair); "Norm" = +/- lines after
   normalization (diff headers excluded).
3. Inlining adjudication: where one side calls a helper the other inlines, the
   helper was itself decompiled and compared (`set_cmt` below).

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| set_cmt | 0x10007bee0 | 0x10007e8a0 | 121 | 107 | width only (inlining; 64-bit-only max-EA mask) |
| netnode_set | 0x1003569d0 | 0x100364510 | 32 | 22 | width only (4- vs 8-byte node number in inline key) |
| set_frame_size | 0x10024c140 | 0x1002571d0 | 8 | 6 | width only |
| mem2base | 0x100253280 | 0x10025e700 | 43 | 39 | width only |
| print_argloc | 0x1002834f0 | 0x10028f1d0 | 6 | 4 | width only |
| idaplace_t__next | 0x1000a2700 | 0x1000a5a90 | 12 | 10 | width only (EA member 4 vs 8 bytes) |
| reg_bin_op | 0x1003b3ee0 | 0x1003c2f00 | 8 | 2 | effectively identical (residual = address comment) |
| linearray_t_down | 0x10012ba80 | 0x100138c30 | 10 | 0 | identical after normalization |

Total 240 raw / 190 normalized diff lines; **0 new logic differences**. Every residual
is pointer/EA width, the struct layout it implies, a 64-bit-only address-space guard,
or a helper-inlining split.

## Per-export notes

- **set_cmt** (0x10007bee0 vs 0x10007e8a0) - same structure: same early-out
  (`param_2 == NULL`, rangeset lookup at `+0x328` vs `+0x330`, `func_0x...` pair),
  same comment copy through `qvector_reserve`/`strncpy`-style calls, same
  `FUN_10006a710(0x36/0x37,...)` notification pair, same `param_3 == 0` final
  `func_0x100065e10`-style call. Widths: `param_1` (EA) `int` vs `ulonglong`,
  kernel singleton `+0x5a8` vs `+0x668`, stack comment vector shifted
  (`pcStack_48`/`lStack_40` vs `pcStack_38`/`lStack_30`), callback global
  `0x101fc2bc0` vs `0x101fddab8`. Inlining: the first `supset` branch is
  inlined in ida32 but ida.dll calls `FUN_100069e30`/`FUN_100069ea0`; both were
  decompiled and contain exactly the inlined sequence (same `!= -1` test,
  node-index add, max-EA mask and btree set). ida.dll additionally applies the
  max-EA mask (`puVar1[3]+0x18 == 4` then `& *(puVar1[3]+0x10)`) in the second
  branch too - the recurring 64-bit-only address-space guard.
- **netnode_set** (0x1003569d0 vs 0x100364510) - same entry checks
  (`node == -1 || blob == NULL`) and same journal/buffer flush call sites. The
  inline key record differs only by the address-sized node number: ida32 writes a
  6-byte record (u16 length 6 at `+0x2d`, byte-swapped u32 node at `+0x30`, tag
  `0x56` at `+0x34`), ida.dll a 10-byte record (u16 length 10 at `+0x35`, u64 node
  at `+0x38`, tag at `+0x40`); kernel singleton `+0x5e8` vs `+0x6a8`.
- **set_frame_size** (0x10024c140 vs 0x1002571d0) - one-line forwarder into the
  kernel singleton (`+0x5a8` vs `+0x668`); `param_2`/`param_4` are `undefined4`
  vs `undefined8` (address-sized arguments).
- **mem2base** (0x100253280 vs 0x10025e700) - same body: same range check, same
  `mem2base`-worker call, same `show_auto`, same `nbits` rounding, same
  `+0x60` vs `+0x68` kernel byte save/restore around the second call, same
  `+0x5c0` vs `+0x680` container dereference. ida32 truncates to 32 bits
  (`(uint)param_3 < (uint)param_2`, `(uint)param_3 - (uint)param_2`,
  `nbits(param_2 & 0xffffffff)`, `show_auto(param_2 & 0xffffffff)`); the byte-count
  multiplier is the same value on both sides (kept in `iVar6` in ida32,
  recomputed as `param_3 - param_2` in ida.dll).
- **print_argloc** (0x1002834f0 vs 0x10028f1d0) - one-line forwarder to the kernel
  singleton (`+0x5a8` vs `+0x668`) with identical arguments.
- **idaplace_t__next** (0x1000a2700 vs 0x1000a5a90) - same
  `next_addr()`-style call and store-back at `+0x10`; the EA member is 4 vs 8
  bytes and the return type `undefined4` vs `undefined1`. Host is AMD64 in both
  builds, so only the `ea_t`-sized member shrinks.
- **reg_bin_op** (0x1003b3ee0 vs 0x1003c2f00) - effectively identical: same
  two registry helper calls, same `RegCloseKey`/`ReleaseMutex`/`qmutex_unlock`
  bookkeeping at the same handle/mutex fields (`+0x123`/`+0x124`/`+0x122` qwords).
  The only residual lines are the differing `/* 0x... reg_bin_op */` comments.
- **linearray_t_down** (0x10012ba80 vs 0x100138c30) - identical after
  normalization (0 norm lines): same bounds/loop control, same 0x18-byte entry
  stride, same `+0x50`/`+0x40` vtable calls, same `linearray_t` field layout.

## Cross-export notes

The established layout growth is visible again everywhere the kernel singleton is
reached: `+0x5a8` vs `+0x668` (set_cmt, set_frame_size, print_argloc), `+0x5e8` vs
`+0x6a8` (netnode_set), `+0x5c0`/`+0x5a8` vs `+0x680`/`+0x668` (mem2base). The
`ea_t`-sized fields are the only semantic members that shrink; netnode node numbers
in inline keys shrink from 8 to 4 bytes with the record length (10 -> 6). The
64-bit-only max-EA masking path appeared once more (set_cmt, second branch and in
its out-of-line ida.dll helpers) as did an inlining split (ida32 inlines what
ida.dll keeps as two helpers).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context:
1,075+ unique exports after 140+ rounds). The logic-differing set stays at seven.

## Evidence

Under `zerg-work/ida32-w133/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diffs/*.diff.txt`, `work/diff-summary.json`, `work/diff_pairs.py`,
`work/select.py`, `work/survivors.json`, `work/addr_check.py`,
`work/import32.log`, `work/import64.log`, `work/decompile32.log`,
`work/decompile64.log`, Ghidra project `proj/ida32w133`.

[done] eight exports (set_cmt, netnode_set, set_frame_size, mem2base, print_argloc, idaplace_t__next, reg_bin_op, linearray_t_down) compared: all width-only/identical, 240 raw / 190 normalized diff lines, no new logic difference
