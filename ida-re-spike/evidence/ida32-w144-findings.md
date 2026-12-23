# ida32-w144: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w144` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time: `ida32-w14-findings.md` (F433), `ida32-w140-findings.md` (F755),
`ida32-w141-findings.md` (F756), `ida32-w142-findings.md` (F757). `ida32-w143` (names round) had
no findings file yet, so its workspace (`zerg-work\ida32-w143\decomp32|decomp64`) was checked
directly: it was decompiling `attach_custom_data_format`, `dirtree_findnext`, `fopenRB`,
`get_snippet_api`, `invalidate_regfinder_xrefs_cache`, `lookup_loc_converter`, `qftell`,
`qwait_for_handles` - none overlap this round.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (149 files, including all `ida32-w14*` files),
the 186 report `### F<n>.` blocks that mention ida32 at all (whole-token search) and
`swarm-board.md`. 405 names survived (`work/select.py`, `work/survivors.json`).

Each of the eight chosen was re-checked individually (`work/verify8.py`): present in both
export lists, ZERO whole-token hits anywhere in that corpus, not in the seven-name
logic-differing set (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), not picked by `ida32-w143`,
and exactly one exact `dll_<name>_<addr>.c` ida.dll evidence file each. After decompilation,
each ida32.dll address has ZERO occurrences in the corpus (`work/verify8.py` addr check).

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64 at image base
   `0x100000000`) imported once each into the private Ghidra 12.2 project
   `zerg-work\ida32-w144\proj` (`ida32w144`) with `-noanalysis`, 8 GB heap
   (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`.
   All 16 resolved; no decompile failed.
3. Normalized unified diff (`work/diff_pairs.py`, same rules as the earlier ida32 rounds):
   `Ram`-family globals, `FUN/LAB/UNK/SUB/DAT/thunk`, `func_0x...`, `code_r0x...`,
   `(ram,0x1...)` and bare `0x1...` address literals -> placeholders; the 3-line request
   header is dropped. "raw" = +/- lines before normalization; "norm" = after address
   normalization; "residual" = after also normalizing the `/* 0xADDR  ordinal  name */`
   address comment.
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance (`work/crosscheck64.py`): each fresh ida.dll decompile was re-diffed against
   the stored `dll-decomp` evidence - **8/8 at 0 residual**, so both sides of every diff
   come from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | residual | verdict |
|---|---|---|---|---|---|---|
| `bf_decrypt_ecb` | `0x101925720` | `0x10193d250` | 4 | 2 | 0 | identical (address comment only) |
| `btoa128` | `0x1000a7010` | `0x1000aa4c0` | 20 | 8 | 6 | width only |
| `cpu2ieee` | `0x1001e9920` | `0x1001f30a0` | 4 | 2 | 0 | identical (address comment only) |
| `ecmp` | `0x1003b9980` | `0x1003c8b90` | 2 | 2 | 0 | identical (address comment only) |
| `eetol64u` | `0x1003b9cd0` | `0x1003c8eb0` | 4 | 2 | 0 | identical (address comment only) |
| `hexplace_t__copyfrom` | `0x100117ba0` | `0x10011df40` | 6 | 6 | 4 | width only |
| `idaplace_t__adjust` | `0x1000a2170` | `0x1000a54b0` | 8 | 8 | 6 | width only |
| `ieee2cpu` | `0x1001e99c0` | `0x1001f3140` | 4 | 2 | 0 | identical (address comment only) |

Total 52 raw / 32 normalized / 16 residual diff lines. **No new logic difference.**

## Per-export notes

- **bf_decrypt_ecb** (`0x101925720` vs `0x10193d250`) - identical after normalization: same
  Blowfish-ECB loop structure, same block/word handling and same tail. Only the address
  comment differs.
- **btoa128** (`0x1000a7010` vs `0x1000aa4c0`) - identical body: same `FUN(param_4)` radix
  fetch, same `param_3[1] == 0` / radix `0x10` fast path, same `num2str_uint128` +
  `qsnprintf` slow path, same `isdigit` post-check and same stack-cookie epilogue. The only
  residual difference is the global struct slot `+0x368` (ida32) vs `+0x410` (ida.dll) -
  a `0xa8` layout shift of the same config/kernel object, read three times identically.
- **cpu2ieee** (`0x1001e9920` vs `0x1001f30a0`) - identical after normalization; address
  comment only.
- **ecmp** (`0x1003b9980` vs `0x1003c8b90`) - fully identical code (74 lines each); only the
  address comment differs.
- **eetol64u** (`0x1003b9cd0` vs `0x1003c8eb0`) - identical after normalization; address
  comment only.
- **hexplace_t__copyfrom** (`0x100117ba0` vs `0x10011df40`) - same three field copies at
  `+8`, `+0x10`, `+0x18`; the `+0x10`/`+0x18` members are copied as single 4-byte stores in
  ida32.dll but as 8-byte stores in ida.dll - pointer/EA-sized `place_t` members.
- **idaplace_t__adjust** (`0x1000a2170` vs `0x1000a54b0`) - same helper call on the field at
  `+0x10` and same store back; the helper argument/return is `undefined4` vs `undefined8`
  (EA-sized).
- **ieee2cpu** (`0x1001e99c0` vs `0x1001f3140`) - identical after normalization; address
  comment only.

## Cross-export note

No logic difference was found in any of the eight. Five pairs are code-identical once
addresses and the address comment are normalized (`bf_decrypt_ecb`, `cpu2ieee`, `ecmp`,
`eetol64u`, `ieee2cpu`); three (`btoa128`, `hexplace_t__copyfrom`, `idaplace_t__adjust`) show
only the standard width effects (4- vs 8-byte EA members/arguments and the `0xa8` global
struct shift). The logic-differing set stays at seven exports (init_database, save_database,
get_loader_name, init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 151+
rounds, 1,163+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w144\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/diffs/*.diff.txt` (normalized residual diffs),
`work/diff-summary.json`, `work/diff_pairs.py`, `work/select.py`, `work/survivors.json`,
`work/picks.json`, `work/verify8.py`, `work/crosscheck64.py`, `work/crosscheck64.json`,
`scripts/DumpRange.java`, Ghidra project `proj/ida32w144`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (bf_decrypt_ecb, btoa128, cpu2ieee, ecmp, eetol64u, hexplace_t__copyfrom, idaplace_t__adjust, ieee2cpu) compared: five identical, three width-only; 52 raw / 32 normalized / 16 residual diff lines, no new logic difference
