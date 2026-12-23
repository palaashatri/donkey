# ida32-w147: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w147` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection

Each of the eight was verified (`work/select.py`, `work/verify.py`):

- present in both `ida-re\evidence\ida32-dll-exports.txt` and `ida-dll-exports.txt`;
- **not** in the already-compared set rebuilt from all 152 `ida32*.md` evidence files present at
  pick time (including `ida32-w14-findings.md` and `ida32-w140..w145-findings.md`), the 189
  ida32-mentioning `F` blocks of the report, and `swarm-board.md`: a word-boundary grep over
  that corpus returns **0 hits** for all eight;
- not in the seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
  `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`);
- no `name`-containing export, and none of the eight decompiled by the concurrent
  `ida32-w146` worker (its decomp32/decomp64 picks: `bookmarks_t_set_desc`, `bookmarks_t_size`,
  `calc_default_sizeof_ldbl`, `calc_idasgn_state`, `calc_tinfo_gaps`, `check_process_exit`,
  `cleanup_appcall`, `cliopts_t_add` - checked in its workspace; no overlap);
- exactly one `ida.dll` decompile evidence file exists in `ida-re\evidence\dll-decomp`.

The eight picks are the sorted tail of the 373 survivors (`work/survivors.json`), the end farthest
from w146's sorted-head picks.

## Method

- `ida32.dll` and `ida.dll` imported once each into the private Ghidra 12.2 project
  `zerg-work\ida32-w147\proj` (`ida32w147`) with `-noanalysis`, 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
- One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
  decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
  resolved; no decompile failed.
- Normalized unified diff (`scripts\normalize_diff.py`, same rules as the earlier ida32 rounds):
  image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
  `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and
  `local_/in_stack_/extraout_` stack temporaries are normalized; numbers, hex struct offsets and
  C types are deliberately kept, so width/layout differences stay visible. The 3-line request
  header is dropped. Full diffs: `zerg-work\ida32-w147\diff-report.txt`.
- Provenance (`work/verify.py`): all eight `ida.dll` decompiles match the recorded `dll-decomp`
  evidence files. Five are textually identical. `reset_dirtree`, `revert_metadata` and
  `set_auto_spd` differ only in callee naming (`qfree`/`netnode_delblob`/`get_aflags` in the
  evidence run vs `func_0x...` in the fresh no-analysis project); the addresses are the same -
  `func_0x0001003afc60` = `dll_qfree_1003afc60.c`, `func_0x000100363fd0` =
  `dll_netnode_delblob_100363fd0.c`, `func_0x00010007c440` = `dll_get_aflags_10007c440.c`.
- Address check (`work/verify.py`): each `ida32.dll` address below has ZERO occurrences in all
  `ida32*.md` evidence files, the report and the board, so no earlier round touched them even
  unnamed.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `reset_dirtree` | `0x10032e9a0` | `0x10033c330` | 17 | WIDTH-ONLY (inner object field `+0xb8` vs `+0xb4`, 8- vs 4-byte stores, `0xffffffffffffffff` vs `0xffffffff` sentinel) |
| `retrieve_custom_argloc` | `0x100255bb0` | `0x1002610f0` | 4 | WIDTH-ONLY (kernel `+0x668` vs `+0x5a8`, argloc vector `+0x8d8`/`+0x8e0` vs `+0x810`/`+0x818`) |
| `revert_metadata` | `0x1003710b0` | `0x100380780` | 26 | WIDTH-ONLY (return `undefined1` vs `undefined4`, pointer-sized vs 32-bit locals/netnode handle) |
| `round_down_power2` | `0x1003a8b40` | `0x1003b7b70` | 0 | IDENTICAL after address normalization |
| `score_metadata` | `0x10038ad40` | `0x100399a40` | 0 | IDENTICAL after address normalization |
| `select_parser_by_srclang` | `0x1002a8990` | `0x1002b4510` | 2 | WIDTH-ONLY (parser-list global `+0x740` vs `+0x680`, standard `-0xc0`) |
| `set_auto_spd` | `0x10024c050` | `0x1002570e0` | 34 | WIDTH-ONLY (EA-sized params; kernel `+0x668` vs `+0x5a8`; record field read at `+8` vs `+4`) |
| `set_custom_data_type_ids` | `0x1000a6670` | `0x1000a9b20` | 10 | WIDTH-ONLY (EA param; kernel `+0x668` vs `+0x5a8`; stack argloc slot 8 vs 4 bytes) |

Total 93 normalized diff lines. **No new logic difference.**

## Details

### round_down_power2, score_metadata
After normalizing addresses and data symbols the decompiles are equal (14/14 and 30/30 lines).
`round_down_power2` is the bit-smear `v |= v >> 1/2/4/8/16` sequence returning `v - (v >> 1)`;
`score_metadata` is the metadata-scoring loop reading the same record fields in both builds.

### select_parser_by_srclang
2 diff lines: the parser-list global is read at kernel-context `+0x740` in `ida.dll` vs `+0x680`
in `ida32.dll` - the standard `-0xc0` 32-bit kernel shift. The `qmutex_lock(*(uVar4))`/loop/select
lines are identical.

### retrieve_custom_argloc
4 diff lines: kernel context `+0x668` vs `+0x5a8` (`-0xc0`), the argloc table pointer at `+0x8d8`
vs `+0x810` and its bound at `+0x8e0` vs `+0x818` (both `-0xc8`). The guard
`(param_1 - 7) < bound`, the `-0x38 + param_1 * 8` indexing and the `return 0` path are 1:1.

### revert_metadata
26 diff lines, all type/layout: the return value is `undefined1` vs `undefined4` (decompiler
inference), the locals are `undefined8*`/`longlong` vs `undefined4*`/`longlong`, and `ea2node`
returns `undefined8` vs `undefined4`. The body is identical: `get_func()` null check,
`netnode_qgetblob(node, &buf, 1, 0x109000, 0x53)`, the `len != 0 && 1 < size` guard, the same
parser call, `apply_metadata(ea, parser, 0x10001)` only when the whole blob was consumed, and the
same `netnode_delblob(node, 0x109000, 0x53)` cleanup.

### set_custom_data_type_ids
10 diff lines: `param_1` is EA-sized (`undefined8` vs `undefined4`), the kernel global is `+0x668`
vs `+0x5a8`, and the stack slot holding the first call's result is `undefined8 uStack_38` vs
`undefined4 auStack_38[0]` - the same argument to the same `FUN(..., *puVar1, 0x1c, auStack_30)`
call. The `param_2 != 0` guard, stack cookie, `FUN(auStack_30, 0x1a, param_2)` and epilogue match.

### reset_dirtree
17 diff lines, all width/layout. Every `param_1` offset is identical between builds
(`+0x28`, `+0x30`, `+0x40`, `+0x48`, `+0x50`, `+0x58`, `+0x60`, `+0x70`, `+0x78`, `+0x80`,
`+0x88`): the two container clears, the `FUN(param_1 + 0x30)` lookup, the `& 4` global-flag sync
with the same bit toggle, the notify call and the `| 1` set are 1:1. The differing lines are the
inner object's cached field at `+0xb8` (read/written as `uint`) vs `+0xb4`, the adjacent
`+0xb0` store (`undefined8` vs `undefined4`), the small init block written as 4+2+1 bytes at
`0x68/0x6c/0x6e` vs 2+1 at `0x68/0x6a`, and the final sentinel `0xffffffffffffffff` vs
`0xffffffff` at `+0x88`. In ida32.dll the export at `0x10032e9a0` is a `JMP 0x10032c320` thunk;
the decompiler follows it and decompiles the real body.

### set_auto_spd
34 diff lines - every line is renamed or retyped but the structure is 1:1: `param_2` is
`undefined8` vs `undefined4`, `param_3` `longlong` vs `int`, the kernel global is `+0x668` vs
`+0x5a8`, and the looked-up record's field is `*(longlong *)(rec + 8)` vs `*(int *)(rec + 4)`
(a pointer-sized member precedes it). The call sequence is identical: the aflags getter, the
`(flags & 2) != 0` early-out, the record lookup, the `field == param_3` compare, the second
lookup and the apply call with `delta = param_3 - field`; the return-value masking with
`& 0xffffffffffffff00` matches.

## Conclusion

Eight more `ida32.dll` exports compared: two are identical after address normalization
(`round_down_power2`, `score_metadata`) and six are width/layout only (`reset_dirtree`,
`retrieve_custom_argloc`, `revert_metadata`, `select_parser_by_srclang`, `set_auto_spd`,
`set_custom_data_type_ids`; 93 normalized diff lines). No new logic difference: the
logic-differing set stays at seven exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w147\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `asm32/asm64` (partial raw-listing dumps),
`scripts/normalize_diff.py`, `scripts/DumpRange.java`, `work/select.py`, `work/survivors.json`,
`work/picks.json`, `work/verify.py`, `work/verify.json`, `work/import.bat`,
`work/decompile.bat`, import/decompile logs, Ghidra project `proj/ida32w147`. ida.dll twins also
exist as `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.
