# ida32-w148: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w148` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*` findings file: `ida32-w14-findings.md`
(F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md` (F756),
`ida32-w142-findings.md` (F757), `ida32-w143-findings.md`, `ida32-w144-findings.md`,
`ida32-w145-findings.md` (names round) and `ida32-w146-findings.md`. The concurrent
`ida32-w147` (another names round) had no findings file yet, so every export whose name
contains `name` was excluded outright.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (153 files), the 190 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record), and `swarm-board.md`. 1,742 common exports have exactly one ida.dll evidence file;
372 names survived the whole-token sieve.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in
the corpus. The ida.dll addresses do occur in the report, but only in ida.dll-only
documentation blocks that do not mention ida32 (e.g. lines 2272-2294: the F44/F62 family
descriptions), i.e. never an ida32 comparison.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w148\proj` (`ida32w148`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
   resolved; no decompile failed.
3. Normalized unified diff (`scripts\normalize_diff.py`, same rules as the earlier ida32
   rounds): image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...`
   globals, `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and
   `local_/in_stack_/extraout_` stack temporaries are normalized, and the
   `/* 0xADDR ordinal name */` address comment is reduced to its name. Numbers, hex struct
   offsets and C types are deliberately kept, so width/layout differences stay visible.
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance: each fresh ida.dll decompile was re-diffed against the stored `dll-decomp`
   evidence file - 8/8 textually identical after normalization.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `cliopts_t_find_short` | `0x1003b15a0` | `0x1003c05c0` | 0 | identical after address normalization |
| `close_ids_file` | `0x101920f30` | `0x101938a60` | 0 | identical after address normalization |
| `closing_comment` | `0x1000a1aa0` | `0x1000a4dc0` | 4 | width only (kernel `+0x5a8` vs `+0x668`, sub-object `+0x518` vs `+0x5d8`) |
| `clr_lzero` | `0x100079200` | `0x10007b9c0` | 11 | width only (EA param, node key 4 vs 8 bytes, member offsets) |
| `clr_node_info` | `0x100240120` | `0x10024b520` | 60 | width only (record size `0x30` vs `0x38`, EA fields, stack layout) |
| `clr_op_type` | `0x100079290` | `0x10007ba60` | 14 | width only (EA param, kernel/member offsets, node key) |
| `compile_idc_file` | `0x100345460` | `0x100352f10` | 4 | width only (stack slot type, `-1` sentinel width) |
| `compile_idc_snippet` | `0x10033dec0` | `0x10034b910` | 0 | identical after address normalization |

Total 93 normalized diff lines. **No new logic difference.**

## Per-export notes

- **cliopts_t_find_short** (`0x1003b15a0` vs `0x1003c05c0`) - fully identical after address
  normalization (23/23 lines). Only raw difference: image addresses of globals.
- **close_ids_file** (`0x101920f30` vs `0x101938a60`) - fully identical after address
  normalization (20/20 lines).
- **closing_comment** (`0x1000a1aa0` vs `0x1000a4dc0`) - same body: kernel slot load, `+0x45`
  byte test, `+0x30`/`+0x45` byte stores, same call sequence. The kernel pointer is `+0x5a8`
  in ida32.dll vs `+0x668` in ida.dll (the standard `-0xc0` 32-bit shift) and the sub-object
  field is `+0x518` vs `+0x5d8` (same shift, pointer-sized member).
- **clr_lzero** (`0x100079200` vs `0x10007b9c0`) - same control flow: the `param_2 == 0xf`
  helper call, the RB-tree walk with the same key compare and the same `set_aflags(param_1)`
  success path. Width only: `param_1` is `uint` vs `ulonglong`; kernel slot `+0x5a8` vs
  `+0x668` and tree member `+0x4b8` vs `+0x4e8`; the node key is compared as a 4-byte field at
  node `+0x1c` vs an 8-byte field at `+0x20` (`plVar3[4]`), and the flags field follows at
  `+0x20` vs `+0x28` (`plVar4+4` vs `plVar4+5`), the same node-shrink pattern as earlier rounds.
  Mask `0xfffdffff` identical.
- **clr_node_info** (`0x100240120` vs `0x10024b520`) - same body: same stack record initializer,
  same `FUN(kernel,&record,param_1,param_2)` call, same `param_2`-overflow guard
  (`0xffff < 0xffffffff / param_2`), same `FUN(...,0x67)`, same five flag-bit tests
  (`!= -1` on the two halves of the EA field, `!= -1` on the second EA field, `< 2` on the
  count field, `!= 0` on the int field), same masked `FUN(kernel,param_1,param_2,&record,...)`,
  same trailing `FUN()`. Width only: `param_1` `undefined4` vs `undefined8`; the record is
  `0x30` vs `0x38` bytes (the second EA field is 4 vs 8 bytes, which also removes 4 bytes of
  padding); all field offsets shift accordingly. The `else { iVar4 = -1; }` in ida32 vs the
  pre-initialized `uVar4 = -1` in ida.dll is a decompiler structuring artifact of the same
  value - no branch or call differs.
- **clr_op_type** (`0x100079290` vs `0x10007ba60`) - same body: `FUN(kernel,param_1,0)` attribute
  read, the `>> 10 & 1` early-out, `FUN(0x10,param_1,param_2,0)`, the `0x60000` test, the same
  RB-tree walk and the same `0xfffdffff`-style flag extraction. Width only: `param_1` `uint`
  vs `ulonglong`, kernel `+0x5a8` vs `+0x668`, tree member `+0x4b8` vs `+0x4e8`, node key
  4 bytes at `+0x1c` vs 8 bytes at `+0x20`, flags at `+0x20` vs `+0x28`.
- **compile_idc_file** (`0x100345460` vs `0x100352f10`) - same body (same globals, same
  `lex_init_file(*(...,+0x20),param_1)` call, same `param_3 & 2` branch). Width only: the
  stack slot is `undefined4` vs `undefined8` and the `-1` sentinel stored into it is
  `0xffffffff` vs `0xffffffffffffffff`.
- **compile_idc_snippet** (`0x10033dec0` vs `0x10034b910`) - fully identical after address
  normalization (36/36 lines).

## Cross-export note

No logic difference was found in any of the eight. Three pairs are code-identical after address
normalization (`cliopts_t_find_short`, `close_ids_file`, `compile_idc_snippet`) and five are
width/layout only (`closing_comment`, `clr_lzero`, `clr_node_info`, `clr_op_type`,
`compile_idc_file`; 93 normalized diff lines). The logic-differing set stays at seven exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 155+ rounds,
1,195+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w148\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `scripts/normalize_diff.py`, `work/select.py`,
`work/survivors.json`, `work/import.bat`, `work/decompile.bat`, import/decompile logs, Ghidra
project `proj/ida32w148`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (cliopts_t_find_short, close_ids_file, closing_comment, clr_lzero, clr_node_info, clr_op_type, compile_idc_file, compile_idc_snippet) compared: three identical, five width-only; 93 normalized diff lines, no new logic difference
