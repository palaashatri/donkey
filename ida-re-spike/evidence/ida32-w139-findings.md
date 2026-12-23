# ida32-w139: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w139` (swarm). Own scope: comparison of eight `ida32.dll` functions against
their `ida.dll` twins. Nothing else was touched; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`) were not used.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds (1,896 common of
`ida32-dll-exports.txt` 1,896 / `ida-dll-exports.txt` 1,897). The compared set was
rebuilt from:
- every `ida32*.md` findings file under `ida-re/evidence` present at pick time
  (143 files, including all `ida32-w13*` files: w13, w130-w137 - and w138's file, which
  appeared during this round at 01:58 and was re-read before the picks were finalized;
  no name overlaps),
- the 181 report F blocks that mention ida32 at all,
- `swarm-board.md`.

479 names survived the whole-token (word-boundary) search. Each of the eight chosen was
then verified individually:
- ZERO whole-token mentions anywhere in the corpus (and none in the seven-name
  logic-differing set: init_database, save_database, get_loader_name, init_plugins,
  set_processor_type, get_idp_name, get_loader_name_from_dll);
- an exact `dll_<name>_<addr>.c` ida.dll evidence file exists in `dll-decomp`
  (exact regex, so prefix traps like `netnode_supfirst_idx8` are rejected - that is
  why `netnode_supfirst` was dropped from the candidate shortlist);
- after decompilation, its `ida32.dll` address has ZERO occurrences in the corpus:
  `0x1003a09e0`, `0x10032e520`, `0x1003b4140`, `0x1003a8b70`, `0x1001467b0`,
  `0x1003ba470`, `0x1003abca0`, `0x1003b15d0`.

The other worker active on names during this round (`ida32-w138`) compared
take_memory_snapshot, swap_value, swap_idcvs, swap128, strrpl, stristr, strarray, stoa -
none of the eight below.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3) imported once each into the private
   Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w139\proj` (project
   `ida32w139`) with `-noanalysis`, `GHIDRA_HEADLESS_MAXMEM=8G`, JAVA_HOME =
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled all eight names by export name into `decomp32/` and `decomp64/`.
   All 16 resolved.
3. Each pair diffed with `work/diff_pairs.py` (same normalization as the preceding
   ida32 rounds: `lRam/puRam/uRam...`, `func_0x...`, `FUN/LAB/UNK/SUB/thunk_...`,
   `_?DAT_1...`, `code_r0x...`, `(ram,0x1...)` and bare `0x1........` -> ADDR; 3-line
   request header dropped). "Raw" = changed lines before normalization, "Norm" = +/-
   lines after normalization (diff headers excluded).
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles re-diffed
   against the stored `dll-decomp` evidence - 8/8 at 0 residual.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| `qstrftime64` | `0x1003a09e0` | `0x1003af830` | 8 | 2 | identical (address comment only) |
| `dirtree_getcwd` | `0x10032e520` | `0x10033be80` | 10 | 4 | width only (one EA-sized field) |
| `reg_delete_tree` | `0x1003b4140` | `0x1003c3160` | 8 | 2 | identical (unreachable-block warning address only) |
| `round_up_power2` | `0x1003a8b70` | `0x1003b7ba0` | 4 | 2 | identical (address comment only) |
| `get_nlist_idx` | `0x1001467b0` | `0x10014dc00` | 14 | 10 | width only (EA entries 4 vs 8 bytes) |
| `emovi` | `0x1003ba470` | `0x1003c9480` | 4 | 2 | identical (address comment only) |
| `fopenRT` | `0x1003abca0` | `0x1003bacc0` | 8 | 2 | identical (address comment only) |
| `cliopts_t_usage` | `0x1003b15d0` | `0x1003c05f0` | 44 | 2 | identical (address comment only) |

Total 100 raw / 26 normalized diff lines; **0 logic differences**.

## Per-export notes

- **qstrftime64** (`0x1003a09e0` vs `0x1003af830`) - same body: stack-cookie seed from
  the global, `param_4 >> 0x20` into a `time64_t`-shaped local, `_localtime64_s`, and on
  success `strftime(param_1,param_2,param_3,tm)`, then the cookie check. Only the
  address comment differs.
- **dirtree_getcwd** (`0x32e520` region in ida32) - identical call chain
  `FUN(dirnode, pathbuf, field(+0x60), 0)` then `FUN(out, pathbuf)` plus the
  free-if-allocated tail. The single real difference: the dirnode field at `+0x60` is
  `undefined4` in ida32 vs `undefined8` in ida.dll - one EA-sized member. Width only.
- **reg_delete_tree** (`0x1003b4140` vs `0x1003c3160`) - same registry-key stack object
  usage (`+0x60c` name store, `RegDeleteTreeA`, mutex at `[0x122..0x124]`,
  `RegCloseKey`, `ReleaseMutex`, `qmutex_unlock`), same null/empty-name guard. The only
  normalized line is the decompiler's unreachable-block warning, whose `(ram,0x...)`
  address differs (`0x0001003b3747` vs `0x0001003c2767` - the leading `0x0001` is why
  the address regex does not fold it). Identical.
- **round_up_power2** (`0x1003a8b70` vs `0x1003b7ba0`) - same classic bit-smear
  `x-1` -> `>>1|`, `>>2|`, `>>4|`, `>>8|`, `>>16|`, `+1` on a 32-bit `int`.
  Identical except the address comment.
- **get_nlist_idx** (`0x1001467b0` vs `0x10014dc00`) - same binary search over the
  name-list vector: same `FUN(kernel)` guard, same `[+0x2a0]`/`[+0x2a8]` begin/end and
  `>> 2` index-vector element count, same `[+0x70]` entry table, same midpoint
  `uVar4 = uVar3 >> 1`, same `lVar5 + uVar4*4 + 4` / `uVar3 + (-1 - uVar4)` update and
  `return lVar5 - lVar2 >> 2`. Differences: `param_1` is `uint` vs `ulonglong`; the
  kernel singleton is `+0x5e0` vs `+0x6a0` (the standard -0xc0 shift); the compared
  entry value and stride are `uint` at `*4` vs `ulonglong` at `*8` (the index vector
  itself stays 4-byte in both). Width only.
- **emovi** (`0x1003ba470` vs `0x1003c9480`) - same 80-bit extended -> 10-word
  buffer unpack: sign from `param_1[7] >> 0xf`, exponent `& 0x7fff`, zeroed words 2 and
  10, mantissa words copied 3..9 from `param_1[6]`..`param_1[0]`. Identical.
- **fopenRT** (`0x1003abca0` vs `0x1003bacc0`) - same `FUN(path, mode-global, 0x40)`
  and same `if (result == 0) FUN(1)` error path. Identical.
- **cliopts_t_usage** (`0x1003b15d0` vs `0x1003c05f0`) - same qvector-backed help text
  builder: per-option loop over `FUN(param_1)` entries from
  `FUN(param_1,i)`, same empty-name vs `'<char>' [=<value>]` formatting with
  `+0x20` required-flag choosing the two format globals, same description append from
  `+8`, same trailing newline, same custom-print callback `+0x48` defaulting to
  `FUN_1003b21e0`, same `argv[0]`/version lines, same `qexit(param_2)` + `swi(3)`.
  44 raw lines are all address-bearing lines that normalize to the same text; only
  the address comment remains. Identical.

## Cross-export note

None of these eight reaches the kernel database singleton except `get_nlist_idx`, which
shows only the standard `-0xc0` kernel shift (`+0x5e0` vs `+0x6a0`) plus 4- vs 8-byte
EA-bearing nlist entries. `dirtree_getcwd` has one EA-sized dirnode field. Six pairs are
code-identical after normalization. The logic-differing set stays at seven exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context:
1,123+ unique exports after 146+ rounds, before this round and ida32-w138).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w139\`:
- `decomp32/*_ida32.dll.c` and `decomp64/*_ida.dll.c` - the 16 decompiled files;
- `work/diffs/*.diff.txt`, `work/diff-summary.json` - normalized diffs;
- `work/diff_pairs.py`, `work/select.py`, `work/verify_picks.py`, `work/addr_check.py`,
  `work/check_candidates.py`, `work/crosscheck64.py`, `work/crosscheck64.json` -
  selection/diff/provenance scripts;
- `work/import32.log`, `work/import64.log`, `work/decompile32.log`,
  `work/decompile64.log` - import/decompile provenance;
- Ghidra project `proj/ida32w139`.

[done] eight exports (qstrftime64, dirtree_getcwd, reg_delete_tree, round_up_power2, get_nlist_idx, emovi, fopenRT, cliopts_t_usage) compared: six identical after normalization, two width-only (dirtree_getcwd, get_nlist_idx), 100 raw / 26 normalized diff lines, no logic difference
