# ida32-w16: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w16` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w16\proj\ida32w16` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w16\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the earlier ida32 rounds (F42/F124/F132/F177/F315/F332/
  F340/F341/F349/F372/F381/F384/F385/F394/F396/F400/F404/F408/F411/F417/F424/F429/F433/F436 plus
  every `ida32*-findings.md` file): a word-boundary grep over that corpus returns no ida32
  comparison for any of the eight (the only hits are ida.dll-family findings - getfam, ida-w6 -
  and coverage-list mentions in the report, e.g. F282/F299);
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace) normalizes image addresses (`0x1........`), `FUN_*`/
  `func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/
  `joined_r0x*`/`LAB_*` labels and `local_/in_stack_/extraout_` stack temporaries. Numbers, hex
  struct offsets and C types are deliberately kept, so width/layout differences stay visible.
  Full diffs: `zerg-work\ida32-w16\diff-all.txt`.
- Provenance: all eight `ida.dll` decompiles are body-identical to the recorded `dll-decomp`
  evidence files (byte comparison after dropping the 3-line header; all eight true).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `get_32bit` | `0x100079a90` | `0x10007c300` | 15 | WIDTH-ONLY (max_ea masks compiled out) |
| `get_original_dword` | `0x1001dde20` | `0x1001e7480` | 11 | WIDTH-ONLY (max_ea masks compiled out) |
| `get_wide_word` | `0x10007a390` | `0x10007cc20` | 6 | WIDTH-ONLY (max_ea mask compiled out) |
| `netnode_prev` | `0x1003567f0` | `0x100364320` | 50 | WIDTH-ONLY (dual 8/4-byte netnode mode collapsed to 4-byte) |
| `netnode_delvalue` | `0x1003564c0` | `0x100363ff0` | 20 | WIDTH-ONLY (10- vs 6-byte key, kernel shift) |
| `get_func_bitness` | `0x100218c40` | `0x100223d20` | 8 | WIDTH-ONLY (func_t/segment_t EA shrink) |
| `get_func_chunknum` | `0x100218c80` | `0x100223d60` | 8 | WIDTH-ONLY (tail array element 8 vs 16 bytes) |
| `set_segm_addressing` | `0x100204bd0` | `0x10020edb0` | 20 | WIDTH-ONLY (segment_t EA shrink) |

138 normalized diff lines total; 0 logic differences.

## Details

### get_32bit (ida32 0x100079a90, ida.dll 0x10007c300) - 15 diff lines
- EA parameter `int` vs `longlong`; extra locals for the wider value.
- Kernel global `+0x5a8` vs `+0x668` (the known `-0xc0` shift).
- Address masking present only in ida.dll: `param_1 + 2U & *(ulonglong *)(VAR[3] + 0x10)`
  (`max_ea` from the db context) before the read call - ida32 passes `param_1 + 2` directly.
  Same at `+3` and `+1`. With a 32-bit `ea_t`, `max_ea` is `0xffffffff`, so the mask is a no-op
  and the compiler folds it away.

### get_original_dword (ida32 0x1001dde20, ida.dll 0x1001e7480) - 11 diff lines
- EA parameter `int` vs `longlong`; kernel global shift as above.
- The three reads `param_1 + 2`, `param_1 + 2`, `param_1 + 3` in ida32 carry the same
  `max_ea` masks in ida.dll (`& *(ulonglong *)(VAR[3] + 0x10)`), compiled out in the 32-bit build.

### get_wide_word (ida32 0x10007a390, ida.dll 0x10007cc20) - 6 diff lines
- EA parameter `int` vs `longlong`; kernel global shift.
- Second read: `param_1 + 1` vs `*(ulonglong *)(VAR[3] + 0x10) & param_1 + 1U` - the same
  `max_ea` mask, a no-op with 32-bit EAs.

### netnode_prev (ida32 0x1003567f0, ida.dll 0x100364320) - 50 diff lines
- 4-byte vs 8-byte node number: `uint *param_1` vs `ulonglong *param_1`.
- ida.dll carries both netnode key modes: a 10-byte key with an 8-byte byte-swapped node
  (`func_0x0001003b3bd0`, bswap64) when `btree[1] == 0`, else the 6-byte key with an inline
  `bswap` of the 4-byte node; ida32 has only the 6-byte / 4-byte setup.
- Key-buffer fields `+0x2d`/`+0x34` (ida32) vs `+0x35`/`+0x3c` (ida.dll); kernel object
  `+0x5e8` vs `+0x6a8`.
- Record read: ida.dll tests `*(byte *)(btree + 0x1760) & 2` and reads 8 bytes via the bswap64
  helper or 4 bytes with the inline swap; ida32 always does the 4-byte inline swap.
- Loop shape: `while(true) { ... break; }` in ida32 vs `do { ... } while (value == *param_1)`
  in ida.dll. Same behavior: invalid key -> return 0 (ida32 returns `uVar3 & ~0xff`, which is 0
  exactly on the break paths); a different value -> store into `*param_1` and return 1
  (`CONCAT71(...,1)` is the 1-byte boolean); equal -> continue.

### netnode_delvalue (ida32 0x1003564c0, ida.dll 0x100363ff0) - 20 diff lines
- Node parameter `uint` vs `longlong`; `BADADDR` test `0xffffffff` vs `-1`.
- Key length 6 vs 10 and 4-byte inline `bswap` vs 8-byte node through the bswap64 helper; key
  buffer `+0x2d`/`+0x34` vs `+0x35`/`+0x3c`; kernel `+0x5e8` vs `+0x6a8`.
- Journal flag byte read at btree `+0x1744` (ida32) vs `+0x1764` (ida.dll) - a 0x20 shift inside
  the larger 64-bit btree object, same field.
- Return temp `IN` vs `VAR` is decompiler register naming only.

### get_func_bitness (ida32 0x100218c40, ida.dll 0x100223d20) - 8 diff lines
- `undefined4 *` vs `undefined8 *` func parameter (EA-sized element).
- Kernel `+0x5a8` vs `+0x668`; function-tree container base `+0x4f0` vs `+0x538`.
- Bitness byte in the segment record at `+0x17` vs `+0x2b` (segment_t fields shrink).

### get_func_chunknum (ida32 0x100218c80, ida.dll 0x100223d60) - 8 diff lines
- `uint *`/`uint` vs `ulonglong *`/`ulonglong` (EA and BADADDR `0xffffffff` vs
  `0xffffffffffffffff`); kernel shift.
- Tail-chunk arithmetic: `(VAR - *(longlong *)(param_1 + 0x1c) >> 3) + 1` in ida32
  (array at func+0x70, 8-byte elements) vs `((longlong)(VAR - param_1[0x11]) >> 4) + 1` in
  ida.dll (array at func+0x88, 16-byte elements) - same chunk number, width-scaled.

### set_segm_addressing (ida32 0x100204bd0, ida.dll 0x10020edb0) - 20 diff lines
- `undefined4 *` vs `undefined8 *` segment parameter (EA-sized fields).
- Kernel global shift `+0x5a8`/`+0x668`.
- segment_t fields: addressing-mode byte `+0x17` vs `+0x2b`, flag word `+0x18` (`param_1 + 6`)
  vs `+0x2c`; segment tree container `+0x9e` vs `+0xa7`. Same call sequence
  (`update_segm`-style call, two tree lookups, setter, `getinf(4)` path).

## Cross-export notes

- The `-0xc0` kernel-global shift (`+0x5a8`/`+0x5e8` -> `+0x668`/`+0x6a8`) appears in all eight,
  matching every earlier ida32 round.
- Three exports show the 64-bit-only `max_ea` mask compiled out of ida32 (same class as
  `get_word`, `get_forced_operand` in F436, and the `plan_and_wait` EA clamp in F341).
- The two netnode exports show the same dual-mode collapse as F177 (ida32more): ida.dll supports
  both idb address sizes at runtime, ida32 only the 4-byte mode.

## Conclusion

Eight more `ida32.dll` exports compared (unique total 149 + 8 = 157). All eight are width-only:
4- vs 8-byte EA/node/pointer fields, the `-0xc0` kernel-global shift, struct-element shrink,
BADADDR width, and 64-bit-only `max_ea` guards with no 32-bit counterpart. The logic-differing
set is unchanged at five: `init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`.

[done] eight exports (get_32bit, get_original_dword, get_wide_word, netnode_prev, netnode_delvalue, get_func_bitness, get_func_chunknum, set_segm_addressing) compared: all width-only, 138 diff lines total, no logic difference
