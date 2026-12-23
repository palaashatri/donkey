# ida32-w143: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w143` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection

Each of the eight was verified:

- present in both `ida-re\evidence\ida32-dll-exports.txt` and `ida-dll-exports.txt`;
- **not** in the already-compared set rebuilt from all 148 `ida32*.md` evidence files present at
  pick time (including `ida32-w14-findings.md`, `ida32-w140-findings.md` and
  `ida32-w141-findings.md`), the ida32-mentioning `F` blocks of the report, and `swarm-board.md`:
  a word-boundary grep over that corpus returns **0 hits** for all eight;
- not in the seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
  `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`);
- not among the exports decompiled by the concurrent `ida32-w142` worker (its workspace picks:
  `std_out_segm_footer`, `sort_til`, `skip_spaces`, `setup_lowcnd_regfuncs`, `set_wide_value`,
  `set_undo_param`, `set_type_choosable`, `set_tinfo_property`), and no `name`-containing export
  (hedge against that worker's names round). `ida32-w142-findings.md` appeared after the pick;
  it lists no overlap with this round;
- exactly one `ida.dll` decompile evidence file exists in `ida-re\evidence\dll-decomp`.

Selection script: `zerg-work\ida32-w143\work\select.py` (405 survivors remained after these
filters).

## Method

- `ida32.dll` and `ida.dll` imported once each into the private Ghidra 12.2 project
  `zerg-work\ida32-w143\proj` (`ida32w143`) with `-noanalysis`, 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
- One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
  decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
  resolved; no decompile failed.
- Normalized unified diff (`scripts\normalize_diff.py`, same rules as the earlier ida32 rounds):
  image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
  `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and
  `local_/in_stack_/extraout_` stack temporaries are normalized; numbers, hex struct offsets and
  C types are deliberately kept, so width/layout differences stay visible. The 3-line request
  header is dropped. Full diffs: `zerg-work\ida32-w143\diff-report.txt`.
- Provenance: all eight `ida.dll` decompiles resolve to exactly the addresses of the recorded
  `dll-decomp` evidence files and are textually identical to them (8/8, checked after the run).
- Address check: each `ida32.dll` address below has ZERO occurrences in all `ida32*.md` evidence
  files, the report and the board, so no earlier round touched them even unnamed.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `attach_custom_data_format` | `0x1000a60f0` | `0x1000a95a0` | 2 | WIDTH-ONLY (kernel sub-object offset `+0x14c` vs `+0x17c`) |
| `dirtree_findnext` | `0x10032e250` | `0x10033bbb0` | 24 | WIDTH-ONLY (dirtree entry stride 5 vs 9, 4- vs 8-byte fields) |
| `fopenRB` | `0x1003abc60` | `0x1003bac80` | 0 | IDENTICAL after address normalization |
| `get_snippet_api` | `0x10017a070` | `0x100181810` | 2 | WIDTH-ONLY (kernel `+0x618` vs `+0x6d8`, standard `-0xc0`) |
| `invalidate_regfinder_xrefs_cache` | `0x1015ec880` | `0x101603e80` | 22 | WIDTH-ONLY (EA param/key 4 vs 8 bytes, node 0x28 vs 0x30, member offsets) |
| `lookup_loc_converter` | `0x1000fe160` | `0x100103e30` | 0 | IDENTICAL after address normalization |
| `qftell` | `0x1003ac0d0` | `0x1003bb0f0` | 0 | IDENTICAL after address normalization |
| `qwait_for_handles` | `0x1003c4220` | `0x1003d16d0` | 2 | IDENTICAL after normalizing the jumptable-warning comment address |

Total 52 normalized diff lines. **No new logic difference.**

## Details

### fopenRB, lookup_loc_converter, qftell
After normalizing addresses and data symbols the normalized decompiles are equal (15/15, 15/15
and 23/23 lines). The only raw differences are image addresses of globals/string data and
stack-cookie symbols. `fopenRB` is `FUN(param_1,&UNK,0x40)` plus the `func_0x...(1)` failure path;
`lookup_loc_converter` is the converter lock/lookup/unlock trio; `qftell` is the null-argument
errno path plus `_ftelli64`.

### qwait_for_handles
2 diff lines, address-only: the decompiler warning comment
`/* WARNING: Could not recover jumptable at 0x0001003d173b. Too many branches */` names the
corresponding address in each build (`0x1003c428b` in ida32.dll). The body is the same:
`WaitForMultipleObjects(param_3,param_2,0,param_5)`, the `0x102` timeout path writing
`*param_1 = 0xffffffff`, the `uVar2 < param_3` path writing the index, the `GetLastError` fallback
and the `interr(0x1da)`/`swi(3)` under-debugger split.

### attach_custom_data_format
2 diff lines: the kernel-context field read is `*(longlong **)(ctx + 0x17c)` in `ida.dll` vs
`ctx + 0x14c` in `ida32.dll` (a 0x30 layout shift from pointer-sized members ahead of it). Every
other line is identical: same attach-index 0xc-stride table probe (`plVar1[1]`, `plVar1[0xb]`,
`plVar1[10]`, `*plVar1` with `uVar5 * 0xc`), same `FUN(plVar1,1)` growth for the empty case, same
0x30-stride record (`+0x18` vector, `+0x20` count, `+0x28` capacity), same dedup scan and
`qvector_reserve` append returning 1. Width effect, no logic change.

### get_snippet_api
2 diff lines: `*(longlong *)(ctx + 0x6d8) + 0x70` vs `ctx + 0x618 + 0x70` - the standard
`-0xc0` 32-bit kernel shift. Same `func_0x...()` availability test and same 0 early-out.

### dirtree_findnext
24 diff lines, all width: a dirtree entry is 9 bytes in `ida.dll` (8-byte name/inode pointer +
1 flag byte at `+8`) and 5 bytes in `ida32.dll` (4-byte pointer + flag at `+4`), so the stride
`uVar7 * 9` becomes `uVar7 * 5` (also in the compaction length math `/9` -> `/5` and the
`lVar8 + 9` increment), the cursor counters `param_2[3]`/`param_2[4]` are read as pointer-sized
vs 32-bit (`*(uint *)(param_2 + 3)`), the entry value is `undefined8` vs `undefined4`, and the
child-record index `*(longlong *)(lVar3 + lVar8)` is masked to `uint`. The vtable calls
(`+8` resolve, `+0x68` callback), the `memmove` compaction, the count decrement and the
`return 1`/`return 0` paths are 1:1.

### invalidate_regfinder_xrefs_cache
22 diff lines, all width/layout: the EA parameter and the `BADADDR` sentinel are 8- vs 4-byte
(`0xffffffffffffffff` vs `0xffffffff`); the RB-tree root pointer field is `+0xe8` vs `+0xc8`
(0x20 shift); the node free size is `0x30` vs `0x28` (an EA-sized key plus pointer-sized links
shrink); the search key is read as `plVar4[4]` (offset 0x20) vs `*(uint *)(plVar4 + 0x1c)`, and
the mark byte set on a `param_2 == 2` hit is `*(plVar6 + 5)` vs `*(plVar6 + 4)` - the same byte
field at the corresponding node offset. The sentinel path (reset root links, count 0), the
lower-bound walk, the `plVar6 != plVar3` test and the erase call are structurally identical.

## Conclusion

Eight more `ida32.dll` exports compared: three are identical after address normalization
(`fopenRB`, `lookup_loc_converter`, `qftell`), one is identical once the warning-comment address
is normalized (`qwait_for_handles`), and four are width/layout only
(`attach_custom_data_format`, `dirtree_findnext`, `get_snippet_api`,
`invalidate_regfinder_xrefs_cache`; 52 normalized diff lines). No new logic difference: the
logic-differing set stays at seven exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w143\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `scripts/normalize_diff.py`, `work/select.py`,
`work/survivors.json`, `work/import.bat`, `work/decompile.bat`, import/decompile logs, Ghidra
project `proj\ida32w143`. ida.dll twins also exist as
`ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.
