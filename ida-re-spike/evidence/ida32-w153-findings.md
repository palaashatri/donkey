# ida32-w153: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w153` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Read first, at pick time, every existing `ida32-w14*`/`ida32-w15*` findings file:
`ida32-w14-findings.md` (F433), `ida32-w140-findings.md` (F755), `ida32-w141-findings.md` (F756),
`ida32-w142-findings.md` (F757), `ida32-w143-findings.md`, `ida32-w144-findings.md`,
`ida32-w145-findings.md`, `ida32-w146-findings.md`, `ida32-w147-findings.md`,
`ida32-w148-findings.md`, `ida32-w149-findings.md`, `ida32-w150-findings.md` (F...),
`ida32-w151-findings.md`, `ida32-w152-findings.md` and `ida32-w15-findings.md` (F436).
None of the eight picks below appears in any of them.

Candidates were restricted to exports present in BOTH builds (`ida32-dll-exports.txt` 1,896 /
`ida-dll-exports.txt` 1,897). The compared set was rebuilt from every `ida32*.md` findings file
under `ida-re/evidence` present at pick time (159 files), the 195 report `### F<n>.` blocks that
mention ida32 at all (whole-token search; ida.dll-only documentation blocks are not a comparison
record) and `swarm-board.md`. 348 names survived these sieves (`work/select.py`,
`work/survivors.json`); the eight picks are the middle of the sorted survivor list.

Each of the eight chosen was re-checked individually: present in both export lists, ZERO
whole-token hits anywhere in that corpus, not in the seven-name logic-differing set
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exactly one exact `dll_<name>_<addr>.c` ida.dll
evidence file each. After decompilation, each ida32.dll address below has ZERO occurrences in the
corpus (`work/diff_pairs.py` address check), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, both PE32+ x86-64) imported once each into
   the private Ghidra 12.2 project `zerg-work\ida32-w153\proj` (`ida32w153`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   (via `-scriptPath`) decompiled the same eight names by export name into `decomp32\` and
   `decomp64\`. All 16 resolved; no decompile failed.
3. Normalized unified diff (`work/diff_pairs.py`, same rules as the earlier ida32 rounds):
   image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
   `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and `caseD_`/
   `switchD_` labels are normalized, and the `/* 0xADDR ordinal name */` address comment is
   reduced to its name. Numbers, hex struct offsets and C types are deliberately kept, so
   width/layout differences stay visible. Full diffs: `work/*.diff.txt`.
4. Every residual line was adjudicated by reading the surrounding decompiled code.
5. Provenance: each fresh ida.dll decompile was re-diffed against the stored `dll-decomp`
   evidence file - **8/8 at 0 residual** after the same normalization (`work/provenance.json`),
   so both sides of every diff come from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | normalized | verdict |
|---|---|---|---|---|---|
| `insn_get_next_byte` | `0x1000bb2d0` | `0x1000be9d0` | 10 | 8 | width only (insn_t EA field +8 vs +0x10, byte counter +0xe vs +0x1a; max_ea mask compiled out; kernel `-0xc0`) |
| `insn_get_next_dword` | `0x1000bb310` | `0x1000bea20` | 10 | 8 | width only (same insn_t pattern) |
| `insn_get_next_qword` | `0x1000bb340` | `0x1000bea60` | 10 | 8 | width only (same insn_t pattern) |
| `insn_get_next_word` | `0x1000bb370` | `0x1000beaa0` | 10 | 8 | width only (same insn_t pattern) |
| `install_custom_argloc` | `0x100255a20` | `0x100260f60` | 22 | 20 | width only (kernel `+0x5a8` vs `+0x668`; argloc vector `+0x810/+0x818/+0x820` vs `+0x8d8/+0x8e0/+0x8e8`) |
| `install_srclang_parser` | `0x1002a8690` | `0x1002b4210` | 8 | 2 | width only (parser-list global `+0x680` vs `+0x740`, standard `-0xc0`) |
| `install_user_defined_prefix` | `0x100051520` | `0x100051ef0` | 6 | 2 | width only (global `+0x580` vs `+0x640`, standard `-0xc0`) |
| `internal_register_place_class` | `0x1000fe050` | `0x100103d20` | 10 | 0 | identical after address normalization |

Total 86 raw / 56 normalized diff lines. **No new logic difference.**

## Per-export notes

- **insn_get_next_byte/dword/qword/word** (`0x1000bb2d0/310/340/370` vs
  `0x1000be9d0/a20/a60/aa0`) - four variants of the same "read the next N bytes of the
  current instruction" helper. Identical body: a `get_db_byte`-style call into the kernel
  reader with the EA computed from the instruction record, then the byte counter advanced
  by 1/4/8/2 and (for byte) the value returned. Width only: the EA member is 4 bytes at
  `param_1 + 8` in ida32.dll vs 8 bytes at `+0x10` in ida.dll and the counter is a `short`
  at `+0xe` vs `+0x1a` (the insn_t record is address-sized). ida.dll additionally masks the
  EA with `max_ea` (`& *(ulonglong *)(*(longlong *)(kernel + 0x18) + 0x10)`); in ida32 the
  32-bit EA arithmetic makes that mask a no-op and it is compiled out - the same
  max_ea-mask-compiled-out class recorded for `get_word` and `get_forced_operand` in
  ida32-w15 (F436). Kernel slot `+0x5a8` vs `+0x668` (standard `-0xc0`).
- **install_custom_argloc** (`0x100255a20` vs `0x100260f60`) - identical body: same
  scan of the argloc pointer vector for the first null slot, same
  `qvector_reserve(plVar4, *plVar4, uVar1, 8)` growth when the count is full, same
  append + count increment, same in-place replace in the else branch. Width only: kernel
  `+0x5a8` vs `+0x668` (`-0xc0`) and the vector base/count/capacity members `+0x810`,
  `+0x818`, `+0x820` vs `+0x8d8`, `+0x8e0`, `+0x8e8` (all `-0xc8`, pointer-sized fields
  ahead of them) - the same table already seen in `retrieve_custom_argloc` (ida32-w147).
- **install_srclang_parser** (`0x1002a8690` vs `0x1002b4210`) - the only residual is the
  parser-list global read at kernel `+0x680` vs `+0x740` (standard `-0xc0`); the whole
  registration body (63 lines) is otherwise identical, including the same `param_1`
  field tests at `+0xc`/`+0x20` and the `-1` failure path.
- **install_user_defined_prefix** (`0x100051520` vs `0x100051ef0`) - the only residual is
  the user-prefix object global `+0x580` vs `+0x640` (standard `-0xc0`); the field stores
  `plVar2[3] = plVar2[3] + param_1` and the rest of the 54-line body are identical.
- **internal_register_place_class** (`0x1000fe050` vs `0x100103d20`) - fully identical
  after address normalization (52/52 lines); only the address comment differs.

## Cross-export note

No logic difference was found in any of the eight. One pair is code-identical after address
normalization (`internal_register_place_class`) and seven show only the standard width effects
(the `-0xc0` kernel shift in all seven, insn_t record shrink with the max_ea mask compiled out
in the four `insn_get_next_*`, and the argloc-vector member shift in `install_custom_argloc`);
56 normalized diff lines. The logic-differing set stays at seven exports (init_database,
save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 160+ rounds,
1,235+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w153\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/*.diff.txt` (normalized residual diffs),
`work/diff-summary.json`, `work/diff_pairs.py`, `work/provenance.json`, `work/select.py`,
`work/survivors.json`, `work/picks.json`, `work/import.bat`, `work/decompile.bat`,
import/decompile logs, Ghidra project `proj/ida32w153`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (insn_get_next_byte, insn_get_next_dword, insn_get_next_qword, insn_get_next_word, install_custom_argloc, install_srclang_parser, install_user_defined_prefix, internal_register_place_class) compared: one identical, seven width-only; 86 raw / 56 normalized diff lines, no new logic difference
