# ida32-w17: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w17` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w17\proj\ida32w17` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w17\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the earlier ida32 rounds (F42/F124/F132/F177/F315/F332/
  F340/F341/F349/F372/F381/F384/F385/F394/F396/F400/F404/F408/F411/F417/F424/F429/F433/F436/F439,
  i.e. every `ida32*-findings.md` file in `ida-re\evidence`): a word-boundary grep over that
  corpus returns no ida32 comparison for any of the eight;
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

Chosen: `netnode_hashval`, `netnode_qgetblob`, `update_func`, `rebase_program`,
`get_segm_by_sel`, `segtype`, `set_tail_owner`, `func_item_iterator_prev`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace, same rules as ida32-w16) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and `local_/in_stack_/extraout_` stack
  temporaries. Numbers, hex struct offsets and C types are deliberately kept, so width/layout
  differences stay visible. Full diffs: `zerg-work\ida32-w17\diff-all.txt`.
- Provenance: 7 of the 8 `ida.dll` decompiles are body-identical to the recorded `dll-decomp`
  evidence files (byte comparison after dropping the 3-line header). `rebase_program` differs only
  in two callee names (`invalidate_dbgmem_config`, `qfree`) that the shared project had
  user-named; the body is otherwise identical.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `netnode_hashval` | `0x100356700` | `0x100364230` | 4 | WIDTH-ONLY (node parameter 4 vs 8 bytes, kernel shift) |
| `netnode_qgetblob` | `0x100356810` | `0x100364340` | 4 | WIDTH-ONLY (node + EA parameters 4 vs 8 bytes, kernel shift) |
| `update_func` | `0x1002194b0` | `0x100224580` | 6 | WIDTH-ONLY (kernel/function-tree offset shrink) |
| `rebase_program` | `0x100207b00` | `0x100212110` | 41 | WIDTH-ONLY (EA parameter, max_ea guard compiled out, db-object field shrink) |
| `get_segm_by_sel` | `0x100081950` | `0x100084450` | 6 | WIDTH-ONLY (EA parameter, kernel shift) |
| `segtype` | `0x100081c90` | `0x100084810` | 6 | WIDTH-ONLY (EA parameter, segment_t field shrink) |
| `set_tail_owner` | `0x1002193c0` | `0x100224490` | 15 | WIDTH-ONLY (EA parameter, func_t field shrink) |
| `func_item_iterator_prev` | `0x1002187c0` | `0x100223880` | 45 | WIDTH-ONLY (iterator struct EA fields, func_t chunk array 8 vs 16-byte elements) |

127 normalized diff lines total; 0 logic differences.

## Details

### netnode_hashval (ida32 0x100356700, ida.dll 0x100364230) - 4 diff lines
- Node parameter `undefined4` vs `undefined8` (netnode number).
- Kernel object `+0x5e8` vs `+0x6a8` (the known `-0xc0` shift).
- The body is one forwarding call with identical remaining arguments (..., 1) in both.

### netnode_qgetblob (ida32 0x100356810, ida.dll 0x100364340) - 4 diff lines
- Node parameter and the 4th parameter (EA) `undefined4` vs `undefined8`.
- Kernel object `+0x5e8` vs `+0x6a8`.
- One forwarding call with identical remaining arguments (..., 0) in both.

### update_func (ida32 0x1002194b0, ida.dll 0x100224580) - 6 diff lines
- Kernel global `+0x5a8` vs `+0x668`, function-tree container `+0x538` vs `+0x588` - the same
  pair seen in `get_func`/`get_segm_name` (ida32-w1) and `set_tail_owner` below.
- Same three calls (lookup, notify `0x21`, lookup) with the same arguments.

### rebase_program (ida32 0x100207b00, ida.dll 0x100212110) - 41 diff lines
- EA parameter `uint` vs `ulonglong`.
- `ida.dll` has an extra range guard `if (max_ea < abs(param_1)) return 0xfffffff5;`
  (`*(ulonglong *)(VAR[3] + 0x10)` is `max_ea`): with a 32-bit `ea_t` the absolute value of a
  `uint` is at most `0xffffffff` = `max_ea`, so the check is provably false and folded away
  in ida32 - the same "max_ea guard compiled out" class as ida32-w16/w15.
- The trailing `0xffffffff` vs `0xffffffffffffffff` is `BADADDR`, and the last call loses the
  `& max_ea` mask in ida32 for the same reason.
- db-object fields `+0x119`/`+0x53` vs `+0x133`/`+0x54`, container `+0x9e` vs `+0xa7` - the
  `-0xc0` kernel shift plus the shrunk object layout.
- The rest is decompiler typing of the same operations. One call prints as `FUN()` in ida32 but
  `FUN(db)` in ida.dll; the raw callee prologues settle it: ida32 `0x10007f200` starts
  `push rbx; sub rsp,0x20; mov rbx,rcx` and ida.dll `0x100081cf0` starts identically - both take
  the db pointer in RCX, so this is a decompiler display artifact, not a logic difference.

### get_segm_by_sel (ida32 0x100081950, ida.dll 0x100084450) - 6 diff lines
- Parameter `undefined4` vs `undefined8` (EA-sized key), local `int` vs `longlong`.
- Kernel global `+0x5a8` vs `+0x668`; the same call with the same arguments.

### segtype (ida32 0x100081c90, ida.dll 0x100084810) - 6 diff lines
- EA parameter `undefined4` vs `undefined8`.
- Kernel `+0x5a8` vs `+0x668`, segment container `+0x4f0` vs `+0x538`; segment_t field read at
  `+0x60` vs `+0xb8` (segment_t EA members shrink).

### set_tail_owner (ida32 0x1002193c0, ida.dll 0x100224490) - 15 diff lines
- EA parameter `param_2` `undefined4` vs `undefined8`; func_t field `+0x10` vs `+0x18`.
- Kernel `+0x5a8` vs `+0x668` (three times), container `+0x538` vs `+0x588` (three times).
- Same lookup, save/restore of the old owner and same notification (`0x21`) sequence.

### func_item_iterator_prev (ida32 0x1002187c0, ida.dll 0x100223880) - 45 diff lines
- Iterator object: inline EA range at `+0xc` vs `+0x10`, saved EA slot `+0x18` vs `+0x20`;
  the saved EA at `+8` is a 4-byte field in both, but ida32 reads it through an 8-byte
  `longlong *` slot and truncates - the struct shrinks by EA-sized members.
- func_t chunk data: chunk count `+0x68` vs `+0x80`, tail-chunk array `+0x70` vs `+0x88`,
  8- vs 16-byte chunk elements and the end-EA read at `+4` vs `+8` - exactly the `get_func_chunknum`
  layout (ida32-w16).
- Kernel global `+0x5a8` vs `+0x668`; the three helper calls keep the same arguments.

## Cross-export notes

- The `-0xc0` kernel-global shift (`+0x5a8`/`+0x5e8` -> `+0x668`/`+0x6a8`) appears in all eight.
- `rebase_program` adds a `max_ea` range guard compiled out of ida32 (same class as ida32-w15/w16).
- The func_t chunk-array layout (`+0x68`/`+0x70` with 8-byte elements vs `+0x80`/`+0x88` with
  16-byte elements) seen in `func_item_iterator_prev` matches ida32-w16's `get_func_chunknum`
  independently; `set_tail_owner` confirms the same function-tree container shift (`+0x538`/`+0x588`).

## Conclusion

Eight more `ida32.dll` exports compared (unique total 157 + 8 = 165). All eight are width-only.
The logic-differing set is unchanged at five: `init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`.
