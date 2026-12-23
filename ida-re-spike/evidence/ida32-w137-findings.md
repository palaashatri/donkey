# ida32-w137: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w137` (swarm). Own scope: comparison of eight ida32.dll functions against
their ida.dll twins. Nothing else was touched; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`) were not used.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds (1,896 common of
`ida32-dll-exports.txt` 1,896 / `ida-dll-exports.txt` 1,897). The compared set was
rebuilt from:
- every `ida32*.md` findings file under `ida-re/evidence` present at pick time
  (142 files, including every `ida32-w13*` file that existed then: w13, w130-w136 -
  w136's file appeared during this round and was re-read before the picks were fixed),
- the 180 report F blocks that mention ida32 at all,
- `swarm-board.md`.

A whole-token (word-boundary) grep over that corpus left 489 survivors. Each of the
eight chosen was then verified individually:
- ZERO whole-token mentions anywhere in the corpus (and none in the seven-name
  logic-differing set: init_database, save_database, get_loader_name, init_plugins,
  set_processor_type, get_idp_name, get_loader_name_from_dll);
- an exact `dll_<name>_<addr>.c` ida.dll evidence file exists in `dll-decomp`
  (exact regex, so prefix traps like `netnode_supfirst_idx8` are rejected);
- after decompilation, its `ida32.dll` address has ZERO occurrences in the corpus:
  `0x1003ba0f0`, `0x1003b9ca0`, `0x1003b6150`, `0x10032e320`, `0x1000fe610`,
  `0x100339c10`, `0x100355b10`, `0x1003a5a80`.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3) imported once each into the private
   Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w137\proj` (project
   `ida32w137`) with `-noanalysis`, `GHIDRA_HEADLESS_MAXMEM=8G`, JAVA_HOME =
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled all eight names by export name into `decomp32/` and `decomp64/`.
   All 16 resolved.
3. Each pair diffed with `work/diff_pairs.py` (same normalization as the preceding
   ida32 rounds: `lRam/puRam/uRam...`, `func_0x...`, `FUN/LAB/UNK/SUB/thunk_...`,
   `_?DAT_1...`, `code_r0x...`, `(ram,0x1...)` and bare `0x1........` -> ADDR; 3-line
   request header dropped). "Raw" = changed lines before normalization, "Norm" = +/-
   lines after normalization (diff headers excluded).
4. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles re-diffed
   against the stored `dll-decomp` evidence. 7/8 at 0 residual. `parse_json_string`
   has 2 residual lines that are only a symbol rendering:
   `func_0x00010035c540` (fresh `-noanalysis` import) vs `lex_get_file_line` (stored
   file) - `lex_get_file_line` is exported at `0x10035c540`
   (`dll-decomp/dll_lex_get_file_line_10035c540.c`), same call and arguments.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| `emdnorm` | `0x1003ba0f0` | `0x1003c9100` | 72 | 18 | identical (relocated data table; constants verified equal) |
| `eetol64` | `0x1003b9ca0` | `0x1003c8e80` | 9 | 5 | identical (ida.dll aliases eetol64 to eetol) |
| `rangeset_t_next_addr` | `0x1003b6150` | `0x1003c51f0` | 40 | 38 | width only |
| `dirtree_get_dir_size` | `0x10032e320` | `0x10033bc80` | 12 | 8 | width only |
| `navstack_t_stack_index` | `0x1000fe610` | `0x1001042e0` | 10 | 6 | width only (EA pointer + 32-byte EA local) |
| `print_idcv` | `0x100339c10` | `0x100347660` | 14 | 2 | identical (address comment only) |
| `parse_json_string` | `0x100355b10` | `0x100363640` | 16 | 2 | identical (address comment only) |
| `qdirname` | `0x1003a5a80` | `0x1003b4aa0` | 14 | 2 | identical (address comment only) |

Total 187 raw / 81 normalized diff lines; **0 logic differences**.

## Per-export notes

- **emdnorm** (`0x1003ba0f0` vs `0x1003c9100`) - the long-double normalize body is the
  same; the only normalized difference besides the address comment is the source of
  eight `ushort` constants: `_UNK_1019afee0..eee` (ida32) vs `_UNK_1019c89d0..de`
  (ida.dll), loaded in the same order into the same variables (uVar19, uVar11..uVar17).
  `DumpQwords` in both programs returned `0x0001000100010001` twice for each 16-byte
  table, i.e. eight `0x0001` u16 constants with identical values, only relocated.
- **eetol64** (`0x1003b9ca0` vs `0x1003c8e80`) - the ida.dll export `eetol64` resolves
  to the symbol `eetol` (both names share `0x1003c8e80`, ordinals 386/387); the body is
  the same three-argument wrapper `iVar1 = FUN(&local,param_2,0x3f,param_3);
  if (iVar1 == 1) *param_1 = local;` in both builds. Only the name and address
  comment differ.
- **rangeset_t_next_addr** (`0x1003b6150` vs `0x1003c51f0`) - same binary search over
  the range vector and same `param_1[3]` cursor update. Widths: `param_2`/return
  `uint` vs `ulonglong`, `-1` sentinel `0xffffffff` vs `0xffffffffffffffff`, and the
  range element is two 4-byte words in ida32 vs two 8-byte words in ida.dll (byte
  count `param_1[1] * 8 >> 3` vs `* 0x10 >> 4` - both reduce to the element count;
  index `[i * 2 + 1]`, stride `+2` words). The cursor field is an 8-byte pointer in
  both builds.
- **dirtree_get_dir_size** (`0x10032e320` vs `0x10033bc80`) - same cursor bounds check
  (sentinel or `count <= cursor` at `+0x38`), same `cursor * 0xc0 + base(+0x30)` entry
  lookup with the SAME 0xc0 record stride. Only `param_2` is `uint` (with a
  `(ulonglong)` cast) vs `ulonglong` in ida.dll, and the sentinel is `0xffffffff` vs
  `0xffffffffffffffff`.
- **navstack_t_stack_index** (`0x1000fe610` vs `0x1001042e0`) - identical body; the
  only differences are the parameter type (`undefined4 *` vs `undefined8 *`) and the
  32-byte local EA buffer rendered as `undefined4[8]` vs `undefined8[4]` (same size),
  plus the address comment.
- **print_idcv** (`0x100339c10` vs `0x100347660`) - identical after normalization; the
  only normalized line is the function address comment (1,312 vs 1,313 instructions).
- **parse_json_string** (`0x100355b10` vs `0x100363640`) - identical after
  normalization; only the address comment differs (see the provenance note above for
  the one symbol-rendering residual against the stored evidence).
- **qdirname** (`0x1003a5a80` vs `0x1003b4aa0`) - identical after normalization; only
  the address comment differs (1,349 vs 1,350 instructions).

## Cross-export note

None of these eight functions reaches the kernel database singleton, so this round
shows no `+0x5a8`/`+0x668` shift; the only structural change is the address-sized
data in `rangeset_t_next_addr`/`dirtree_get_dir_size`/`navstack_t_stack_index` and a
relocated constant table in `emdnorm`. Five pairs are code-identical after
normalization. The logic-differing set stays at seven exports.

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context:
1,107+ unique exports after 144+ rounds, before this round and ida32-w136).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w137\`:
- `decomp32/*_ida32.dll.c` and `decomp64/*_ida.dll.c` - the 16 decompiled files;
- `work/diffs/*.diff.txt`, `work/diff-summary.json` - normalized diffs;
- `work/diff_pairs.py`, `work/select.py`, `work/verify_picks.py`, `work/addr_check.py`,
  `work/crosscheck64.py`, `work/crosscheck64.json` - selection/diff/provenance scripts;
- `work/import32.log`, `work/import64.log`, `work/decompile32.log`,
  `work/decompile64.log` - import/decompile provenance;
- Ghidra project `proj/ida32w137`.

[done] eight exports (emdnorm, eetol64, rangeset_t_next_addr, dirtree_get_dir_size, navstack_t_stack_index, print_idcv, parse_json_string, qdirname) compared: five identical after normalization, three width-only (rangeset_t_next_addr, dirtree_get_dir_size, navstack_t_stack_index), 187 raw / 81 normalized diff lines, no logic difference
