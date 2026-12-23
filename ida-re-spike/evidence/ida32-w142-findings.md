# ida32-w142: eight more ida32.dll exports compared against their ida.dll twins

Worker: `ida32-w142` (swarm). Scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds
(`ida32-dll-exports.txt` 1,896 / `ida-dll-exports.txt` 1,897). The compared set was rebuilt from:

- every `ida32*.md` findings file under `ida-re/evidence` present at pick time (147 files),
- the 184 report `### F<n>.` blocks that mention ida32 at all (whole-token search),
- `swarm-board.md`.

447 names survived. At pick time `ida32-w141` had no findings file yet (`ida32-w14-findings.md`
and `ida32-w140-findings.md` were read; both are in the corpus above). The eight chosen were
re-checked individually (`work/verify8.py`): present in both builds, ZERO whole-token hits
anywhere in that corpus, none in the seven-name logic-differing set, and exactly one exact
`dll_<name>_<addr>.c` ida.dll evidence file each. After decompilation, each ida32.dll address
below has ZERO occurrences in the corpus (`work/addr_check.py`); the one substring hit,
`0x10007c240`, is a per-build coincidence - it is ida.dll's address of the already-compared
`enable_flags` (F467), while ida32's `set_wide_value` lives there.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, AMD64 PEs) imported once each into the
   private Ghidra 12.2 project `zerg-work\ida32-w142\proj` (`ida32w142`) with `-noanalysis`,
   8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
   resolved; no decompile failed. Export-table entry points were also read directly from both
   PEs (pefile) and match every resolved address below.
3. Normalized unified diff (`work/diff_pairs.py`, same rules as the earlier ida32 rounds):
   `Ram`-family globals, `FUN/LAB/UNK/SUB/DAT/thunk`, `func_0x...`, `code_r0x...`,
   `(ram,0x1...)` and bare `0x1...` address literals -> placeholders; the 3-line request header
   is dropped. "raw" = +/- lines before normalization; "norm" = after address normalization;
   "residual" = after also normalizing the `/* 0xADDR  ordinal  name */` address comment.
4. Every residual line was adjudicated by reading the surrounding decompiled code, and the one
   non-width candidate (`set_wide_value`) was checked in raw disassembly (`scripts\DumpRange.java`,
   `work/asm_set_wide_value_*.log`).
5. Provenance (`work/crosscheck64.py`): each fresh ida.dll decompile was re-diffed against the
   stored `dll-decomp` evidence - 7/8 at 0 residual; `std_out_segm_footer` differs only by
   symbol resolution (`func_0x0001003afc60()` vs `qfree()`, and qfree is 0x1003afc60 in the
   ida.dll export table). Effectively 8/8 from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | residual | verdict |
|---|---|---|---|---|---|---|
| `std_out_segm_footer` | `0x100081e80` | `0x100084a20` | 30 | 20 | 18 | width only |
| `sort_til` | `0x10027a000` | `0x100285c10` | 8 | 4 | 2 | width only |
| `skip_spaces` | `0x1003b6f70` | `0x1003c6090` | 2 | 2 | 0 | identical (address comment only) |
| `setup_lowcnd_regfuncs` | `0x10004b9d0` | `0x10004c270` | 4 | 4 | 2 | width only |
| `set_wide_value` | `0x10007c240` | `0x10007ebd0` | 27 | 27 | 25 | width only (see note) |
| `set_undo_param` | `0x100108d30` | `0x10010ee10` | 14 | 4 | 2 | width only |
| `set_type_choosable` | `0x1001f6f50` | `0x1002006c0` | 20 | 20 | 18 | width only |
| `set_tinfo_property` | `0x1000de8c0` | `0x1000e24e0` | 4 | 4 | 2 | width only |

Total 109 raw / 85 normalized / 69 residual diff lines. **No new logic difference.**

## Per-export notes

- **std_out_segm_footer** (`0x100081e80` vs `0x100084a20`) - same body: same segment-record
  lookup, same `interr(0x4ed)` path under the debugger, same address-render helper calls and
  same tail. Differences are layout only: `param_2` is `undefined4 *` vs `undefined8 *` (the
  EA-sized member of the segment descriptor), kernel global `+0x5a8` vs `+0x668` (standard
  `-0xc0`), container member `+0x600` vs `+0x6c0`, base/vtable `+0x4f0` vs `+0x538` (the known
  `+0x48`), and the record pointer array index `0xe` vs `0xf` (8-byte elements) with the same
  `0x38` record stride.
- **sort_til** (`0x10027a000` vs `0x100285c10`) - identical body; only the default kernel
  pointer fetch `+0x5a8` vs `+0x668`.
- **skip_spaces** (`0x1003b6f70` vs `0x1003c6090`) - fully identical code; the only normalized
  difference is the address comment (`0x3b6f70` vs `0x3c6090`).
- **setup_lowcnd_regfuncs** (`0x10004b9d0` vs `0x10004c270`) - identical body; one global slot
  `+0x568` vs `+0x628` (the standard `0xc0` shift), same two field stores.
- **set_wide_value** (`0x10007c240` vs `0x10007ebd0`) - 25 residual lines. Width/layout:
  `param_1` `int` vs `ulonglong`, BADADDR `-1` vs `0xffffffffffffffff`, kernel `+0x5a8` vs
  `+0x668`, and the stack EA slot is 4 bytes (`aiStackX_8`) vs 8 (`uStackX_8`). **One
  ida.dll-only block** (asm `0x100077ef5..0x100077f09`, export is a 5-insn stub to the shared
  body `0x100077ec0`): if `*(int *)(puVar1[3] + 0x18) == 4` (4-byte-address database) and the
  high dword of the computed EA is `-1` or `1`, the EA is masked with `*(qword *)(puVar1[3] + 0x10)`.
  Its ida32 counterpart is the native 32-bit arithmetic (`ADD EBX,EAX`, dword store at
  `0x10007c275`/`0x10007c29b`), which wraps to the same 32-bit EA automatically; the block
  cannot execute in the 32-bit build because a 32-bit EA has no high dword. The same
  "64-bit-only EA sign-extension guard for 4-byte databases" was already recorded as
  width-only for `end_ea2node` (F467) and `get_forced_operand` (F436).
- **set_undo_param** (`0x100108d30` vs `0x10010ee10`) - identical body; one global slot
  `+0x658` vs `+0x718`, same writes to `+0x60` and same branch structure.
- **set_type_choosable** (`0x1001f6f50` vs `0x1002006c0`) - same call sequence (three helper
  calls with identical arguments) and same two flag branches (`| 8` / `& 0xfffffff7`).
  Differences are layout only: kernel `+0x5a8` vs `+0x668`, vtable `+0x670` vs `+0x730`,
  record flag field `+0x14` vs `+0x1c` (record grows by 8), and local types.
- **set_tinfo_property** (`0x1000de8c0` vs `0x1000e24e0`) - identical body; only the kernel
  global `+0x5a8` vs `+0x668`.

## Cross-export note

No logic difference was found in any of the eight. One pair (`skip_spaces`) is fully identical
after address-comment normalization; the other seven show only the standard width effects
(`+0x5a8` vs `+0x668` kernel, `+0x48`/`+0xc0` container and global shifts, 4- vs 8-byte EA
parameters/returns/members and the record growth they imply), plus the documented 64-bit-only
EA normalization block in `set_wide_value`. The logic-differing set stays at seven exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 149+ rounds,
1,147+ unique exports).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w142\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/diffs/*.diff.txt` (normalized residual diffs),
`work/diff-summary.json`, `work/diff_pairs.py`, `work/crosscheck64.py`, `work/crosscheck64.json`,
`work/select.py`, `work/survivors.json`, `work/verify8.py`, `work/alias_check.py`,
`work/addr_check.py`, `work/asm_set_wide_value_32.log`, `work/asm_set_wide_value_64body.log`,
Ghidra project `proj/ida32w142`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (std_out_segm_footer, sort_til, skip_spaces, setup_lowcnd_regfuncs, set_wide_value, set_undo_param, set_type_choosable, set_tinfo_property) compared: one identical, seven width-only; 109 raw / 85 normalized / 69 residual diff lines, no new logic difference
