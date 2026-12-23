# ida32-w135: 64-bit vs 32-bit comparison of eight ida32.dll exports

Worker: ida32-w135 (spawned by the coordinator; own slice, no other worker's files touched).
Scope: eight `ida32.dll` exports not yet compared anywhere, chosen after checking every
`ida-re\evidence\ida32-w*-findings.md` file present at pick time (133 files), the older
`ida32core/ida32next/ida32next2/ida32more/ida32-verdicts` findings, `ida32-ranking.md`, the
report's ida32 list, and the swarm board. Names starting with d, e, f or g were excluded
(ida32-w127's slice). Verified picks: `create_qflow_chart`, `hexplace_t__out_one_item`,
`indexer_match_all_async`, `linearray_t_copy_from`, `merge_handler_perform_merging`,
`navstack_t_perform_move`, `parse_plugin_options`, `visit_snapshot_tree`.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3) imported once each into the private
   Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w135\proj` (project `ida32w135`)
   with `-noanalysis`, 8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME =
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled all eight names. Outputs: `zerg-work\ida32-w135\decomp32\` and `decomp64\`.
3. Each pair diffed with `zerg-work\ida32-w135\work\diff_pairs.py` (same normalization rules as
   ida32core/ida32-w1/ida32-w134): `lRam/puRam/uRam...`, `func_0x...`, `FUN/LAB/UNK/SUB/thunk_...`,
   `_?DAT_1...`, `code_r0x...`, `(ram,0x1...)` and bare `0x1XXXXXXXX` become `ADDR`; the 3-line
   file header is dropped. "Diff lines" below = +/- lines of the address-normalized unified diff,
   excluding headers. Raw counts (before normalization) are given too.
4. Every remaining offset/width change was checked against the surrounding decompiled code; the
   EA-width explanation is stated per pair.

## Summary

| export | ida32 address | ida.dll address | normalized-equal | diff lines (raw) | verdict |
|---|---|---|---|---|---|
| `create_qflow_chart` | `0x100240270` | `0x10024b680` | no | 392 (410) | width only |
| `hexplace_t__out_one_item` | `0x100119630` | `0x10011faa0` | no | 4 (6) | width only |
| `indexer_match_all_async` | `0x100149640` | `0x1001509c0` | no | 12 (16) | width only |
| `linearray_t_copy_from` | `0x10012ba50` | `0x100138c00` | yes | 0 (12) | identical after normalization |
| `merge_handler_perform_merging` | `0x10012b550` | `0x100131dd0` | no | 24 (54) | width only |
| `navstack_t_perform_move` | `0x1000fe3d0` | `0x1001040a0` | no | 4 (6) | width only |
| `parse_plugin_options` | `0x1003b1ef0` | `0x1003c0f10` | no | 2 (26) | identical code; only the address comment differs |
| `visit_snapshot_tree` | `0x100201f20` | `0x10020bef0` | no | 2 (4) | identical code; only the address comment differs |

No pair shows a whole-code-path (logic) difference. The seven known logic-differing exports
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`) are untouched by this round.

## create_qflow_chart (ida32 0x100240270, ida.dll 0x10024b680) - not equal, 392 diff lines

The largest pair, but every difference is the 32-bit address model:

- **Kernel global:** `+0x5a8` (ida32) vs `+0x668` (ida.dll), twice each (the `flags & 8` path and
  the tail-iterator reset path) - the standard `-0xc0` shift.
- **Basic-block record stride:** `lVar15 = lVar15 + 0x38` (ida32) vs `+ 0x40` (ida.dll): the
  record holds start/end EAs (4 vs 8 bytes each) plus a pointer, so it grows by 8.
- **Basic-block fields:** start EA at `+0` and end EA at `+4` (ida32) vs `+0` and `+8`
  (ida.dll) - e.g. `*(uint *)(lVar3 + 4 + lVar15)` vs `*(longlong *)(*pauVar19 + 8)`; the
  comparison `(int)uVar14 == *(int *)(...)` vs `lVar15 == *(longlong *)*pauVar19` is the same
  start/end test.
- **EA-pair vector:** element stride `8` (one packed `ulonglong`) with `qvector_reserve(...,8)`
  in ida32 vs stride `0x10` (four dwords = two 8-byte EAs) with `qvector_reserve(...,0x10)` in
  ida.dll - the same vector of {start, end} EA pairs.
- **qflow_chart_t layout:** start_ea/end_ea at `0x28`/`0x2c` (ida32) vs `0x28`/`0x30`
  (ida.dll); fields after them shift by +8 (`param_1[8]`/`[10]`/`+0xb` vs
  `param_1[9]`/`[0xb]`/`+0xc`, flags byte at `+0x38` vs `+0x40`). The start EA is at the same
  offset in both; each EA before a field adds 4 in the 64-bit build.
- **Intrusive-list sentinel:** allocated `0x28` (ida32) vs `0x30` (ida.dll) bytes, and the
  operator-delete size in the teardown loop is `0x28` vs `0x30`; the sentinel contents written
  are identical (`self` at +0, +8, +0x10 and `0x101` at +0x18).
- **Stack/canary:** `auStack_48[2]` vs `auStack_58[4]`, `auStack_4e8[32]` vs `auStack_508[32]`
  and the 0x400-byte name buffer - same frame shape, different offsets.
- **Same call sequence, 1:1:** `qvector_reserve` x3, the helper that consumes the EA-pair
  vector, the free, `func_tail_iterator_set(...,-1)`, `get_ea_name`, the `".."` name append
  (`func_...6f0` = qstrlen, `func_...696` = memcpy), the list-walk/free pair, and the
  canary check all appear exactly once each in both builds with the same arguments.
- **Unchanged:** all control flow (flags test, `param_1[3] < 2` gates, `interr(0x208)` +
  `swi(3)` overflow guard, `under_debugger` check), all constants, and both function-pointer
  calls through `*param_1 + 0x30`.

## hexplace_t__out_one_item (ida32 0x100119630, ida.dll 0x10011faa0) - not equal, 4 diff lines

- One forwarding call: `FUN(*(undefined8 *)(lRam... + 0x5a8),param_1,...,param_5)` (ida32) vs
  the same call with the kernel global at `+0x668` (ida.dll); the callee address also differs
  (normalized). The only residual diff lines are the kernel offset and the address comment.

## indexer_match_all_async (ida32 0x100149640, ida.dll 0x1001509c0) - not equal, 12 diff lines

- Kernel global `+0x5a8` vs `+0x668`.
- Indexer field `*(undefined8 *)(*plVar2 + 0x678)` vs `+ 0x738` - exactly `-0xc0`, the same
  shift as the kernel pointer (the indexer object is reached through the kernel global).
- Callee address differs (normalized); three unreachable-block WARNING comments carry
  different code addresses only.

## linearray_t_copy_from (ida32 0x10012ba50, ida.dll 0x100138c00) - equal after normalization, 0 diff lines

- All 12 raw diff lines are callee/global addresses (`func_0x...`, `FUN_...`), normalized to
  `ADDR`; the normalized texts are identical. Fully identical pair.

## merge_handler_perform_merging (ida32 0x10012b550, ida.dll 0x100131dd0) - not equal, 24 diff lines

- **Global data addresses** differ (`bRam...101fc2dd0`/`cRam...101fc2ef0`/`cRam...101fc2ef1`/
  `iRam...101fc2f8c` vs `...101fddcc0`/`...101fddde0`/`...101fddde1`/`...101fdde80`); the
  relative layout is the same (counter 4 bytes after a +0x1bc / +0x1c0 span). Same code
  addresses elsewhere are normalized.
- **One struct field shifts by 4:** `*(byte *)(param_1 + 0x12)` = `+0x90` (ida32, param_1 is
  `longlong *`) vs `*(byte *)((longlong)param_1 + 0x94)` (ida.dll); the same field is later
  written as `*(uint *)` in both. An EA member before it grows 4 bytes in the 64-bit build.
- Everything else is line-for-line the same: the `param_1[0xf] == lRam...` guard, the
  `(param_3 == 0) && (param_4 == -1)` test, the `bVar3` branch selecting between two data
  pointers, the counter increment pair, and the `param_1[0xd]` clamp.

## navstack_t_perform_move (ida32 0x1000fe3d0, ida.dll 0x1001040a0) - not equal, 4 diff lines

- One forwarding call with the kernel global at `+0x5a8` vs `+0x668`; callee address differs
  (normalized). Nothing else.

## parse_plugin_options (ida32 0x1003b1ef0, ida.dll 0x1003c0f10) - identical code, 2 diff lines

- After normalization every statement matches; the residual two lines are the function address
  comment (`/* 0x3b1ef0 1280 ... */` vs `/* 0x3c0f10 1281 ... */`). Raw diffs are all
  callee/global addresses (qstrtok separator `UNK_10199f430` vs `UNK_1019bfa64`, etc.).
- Minor observation: the 64-bit instance has 1,281 instructions vs 1,280 - the same function.

## visit_snapshot_tree (ida32 0x100201f20, ida.dll 0x10020bef0) - identical code, 2 diff lines

- Raw diff is only `// resolved` plus the function address comment; the normalized body is
  identical. The 64-bit instance has 1,877 instructions vs 1,876.

## Cross-export note

The kernel global is reached at `+0x5a8` (ida32) vs `+0x668` (ida.dll) in five places across
four of these exports, and the indexer field inside it shows the same `-0xc0` shift
(`+0x678` vs `+0x738`) already reported by ida32core/ida32-w1/ida32-w134. The only other
structural change is merge_handler's `+0x90` vs `+0x94` field, a plain EA-width shift inside
the handler object. All eight pairs are width-only or identical, so the logic-differing set
stays at seven exports.

[done] 8 new ida32 exports compared (create_qflow_chart, hexplace_t__out_one_item, indexer_match_all_async, linearray_t_copy_from, merge_handler_perform_merging, navstack_t_perform_move, parse_plugin_options, visit_snapshot_tree): all width-only or identical, no logic difference
