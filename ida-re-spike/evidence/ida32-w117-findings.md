# ida32-w117: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w117 (swarm worker, private workspace `zerg-work\ida32-w117`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

The report's ida32 F-entries plus every `ida32*-findings.md` were searched for each candidate
(exact-token match); candidates appearing in any ida32 comparison were rejected. The eight below
do not appear in any ida32 round, are not among the seven known logic-differing exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll), and each has an ida.dll twin decompile in `dll-decomp`:

| export | ida.dll evidence file |
|---|---|
| get_basic_file_type | dll_get_basic_file_type_10025dfb0.c |
| get_std_dirtree | dll_get_std_dirtree_100112250.c |
| first_named_type | dll_first_named_type_100285050.c |
| get_undo_state | dll_get_undo_state_10010ecd0.c |
| get_vftable_ordinal | dll_get_vftable_ordinal_100184ba0.c |
| get_current_config | dll_get_current_config_1002a1b30.c |
| get_server_connection | dll_get_server_connection_10037d2e0.c |
| revert_ida_decisions | dll_revert_ida_decisions_1000f1f60.c |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w117\proj\ida32w117`, ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, x86:LE:64:default:windows, 8 GB heap,
   JAVA_HOME jdk-25.0.5.103).
2. Two `-process` runs with `DecompileSelected.java` (scriptPath `ida-re\tools\ghidra-scripts`),
   decompiling the same eight names from each build. Outputs: `decomp32\`, `decomp64\`.
3. Normalized unified diff (`normalize_diff.py` in this workspace) with exactly the earlier
   rounds' rules: `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`,
   `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders;
   3-line file header dropped. "Diff lines" = +/- lines excluding diff headers.
4. My fresh ida.dll decompiles match the stored evidence files body-for-body for 7/8 exports;
   the only difference was `revert_ida_decisions`, where the evidence had the callee resolved
   as `get_flags_ex` and my unanalyzed import shows `func_0x00010007c630`. A cross-check
   decompile confirmed `get_flags_ex` resolves to 0x10007c630 (ida.dll) and 0x100079db0
   (ida32.dll), so the callee is the same function in both builds.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| get_basic_file_type | `0x100252b10` | `0x10025dfb0` | 2 | identical (comment/address line only) |
| get_std_dirtree | `0x10010bfc0` | `0x100112250` | 4 | width only |
| first_named_type | `0x100279440` | `0x100285050` | 4 | width only |
| get_undo_state | `0x100108bf0` | `0x10010ecd0` | 4 | width only |
| get_vftable_ordinal | `0x10017d620` | `0x100184ba0` | 14 | width only |
| get_current_config | `0x100295d30` | `0x1002a1b30` | 4 | width only |
| get_server_connection | `0x10036dc80` | `0x10037d2e0` | 2 | identical (comment/address line only) |
| revert_ida_decisions | `0x1000ed3d0` | `0x1000f1f60` | 28 | width only |

Total 62 normalized diff lines. Every non-comment difference is an address-size effect; no
logic difference in any of the eight.

## Per-export notes

- **get_basic_file_type** (ida32 0x100252b10, ida 0x10025dfb0) - 2 diff lines: only the
  decompiler's `/* addr  size  name */` comment line (0x252b10/535 vs 0x25dfb0/536). Code is
  identical, including the stack-cookie `_DAT_` check.
- **get_std_dirtree** (0x10010bfc0 vs 0x100112250) - 4 diff lines: the comment line plus the
  kernel global at `+0x550` (ida32) vs `+0x610` (ida.dll) - the known -0xc0 kernel-object shift.
  Same `param_1 < 7` bound and same 8-byte slot indexing of the dirtree array.
- **first_named_type** (0x100279440 vs 0x100285050) - 4 diff lines: comment line plus the kernel
  global `+0x5a8` vs `+0x668` (-0xc0). Same null-argument fallback to `[kernel->types+8]`.
- **get_undo_state** (0x100108bf0 vs 0x10010ecd0) - 4 diff lines: comment line plus kernel global
  `+0x658` vs `+0x718` (-0xc0). Same predicate call and same `+0x74` state field read.
- **get_vftable_ordinal** (0x10017d620 vs 0x100184ba0) - 14 diff lines: the parameter is a
  32-bit EA (`uint`) vs 64-bit (`ulonglong`); the RB-tree node's EA key is a 4-byte field at
  `+0x1c` vs an 8-byte field at `+0x20` (`plVar3[4]`), and the returned ordinal moves from `+0x28`
  (`plVar4[5]`) to `+0x20` (`plVar4[4]`) because the EA member shrank by 4; kernel global
  `+0x660` vs `+0x720` (-0xc0). Search/comparison logic is the same (strict `<` descent, `<=`
  final check, 0 on miss).
- **get_current_config** (0x100295d30 vs 0x1002a1b30) - 4 diff lines: comment line plus kernel
  global `+0x5a8` vs `+0x668` (-0xc0). Same `netnode_inited` guard and same `+0x28` field result.
- **get_server_connection** (0x10036dc80 vs 0x10037d2e0) - 2 diff lines: only the comment line.
  Code identical.
- **revert_ida_decisions** (0x1000ed3d0 vs 0x1000f1f60) - 28 diff lines: parameters and EA
  locals are 32-bit (`undefined4`/`uint`) vs 64-bit (`undefined8`/`ulonglong`); the callee
  `get_flags_ex` differs only by address (0x100079db0 vs 0x10007c630, confirmed by
  decompiling it in both builds). Both loops (problem types 0xd and 0xe, forget_problem +
  del_items on flags 0x400 of mask 0x600) are structurally identical.

## Artifacts

- Decompiles: `zerg-work\ida32-w117\decomp32\`, `decomp64\`
- Normalized diff log: `zerg-work\ida32-w117\diff-report.txt`
- Normalizer: `zerg-work\ida32-w117\normalize_diff.py`
