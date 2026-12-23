# ida32-w138: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w138 (swarm worker). Scope: comparison of eight `ida32.dll` functions against
their `ida.dll` twins (ida32 built with a 32-bit address size, both PEs AMD64). Nothing else
was analyzed or modified; the shared Ghidra projects were not used.

## Selection check (against the already-compared record)

Candidates came from the intersection of `ida32-dll-exports.txt` and `ida-dll-exports.txt`
(1,896 common exports) after removing everything that has comparison context anywhere in the
record. The compared set was rebuilt from the report's `### F<n>.` blocks (only the 180
blocks that mention ida32 at all, searched as exact name tokens), every `ida32*.md` findings
file under `ida-re/evidence` present at pick time (142 files), and `swarm-board.md`. 489
names survived; the eight chosen were then re-checked individually:

- Each name has no token hit in any ida32-mentioning report block or any `ida32*.md` file
  (word-boundary regex), and no hit in the swarm board.
- Each `ida32.dll` address (`0x100081fc0`, `0x1003a9410`, `0x100337c30`, `0x10039fc40`,
  `0x1003a5500`, `0x1003b0690`, `0x1003b0640`, `0x1000dffd0`) has ZERO occurrences in all
  `ida32*.md` evidence files and the report, so no earlier round touched them even unnamed.
- Each name has an exact `dll_<name>_<addr>.c` evidence file for its ida.dll twin in
  `ida-re/evidence/dll-decomp`.
- None is in the seven-name logic-differing set (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).
- Re-read at pick time: `ida32-w13`, `ida32-w130`..`ida32-w136` findings files (w137's file
  did not exist yet); none of the eight appears in any of them.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3) imported once each into the private
   Ghidra 12.2 project `zerg-work\ida32-w138\proj` (`ida32w138`) with `-noanalysis`, 8 GB
   heap (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `zerg-work\ida32-w138\decomp32\` and
   `decomp64\`. All 16 names resolved.
3. Normalized unified diff (`work\diff_pairs.py`, same rules as the earlier ida32 rounds):
   Ram-family globals, `FUN/LAB/UNK/SUB/thunk/switchD/caseD`, `_?DAT_`, `func_0x...`,
   `code_r0x`, `(ram,0x1...)` and bare `0x1...` address literals -> placeholders; the 3-line
   request header is dropped. "norm" = +/- lines after normalization; "raw" = before.
4. `work\residual.py` additionally normalizes the `/* 0xADDR  ordinal  name */` address
   comment so only real code differences remain. Every residual line was adjudicated by
   reading the surrounding decompiled code.
5. Provenance (`work\crosscheck64.py`): each fresh ida.dll decompile was re-diffed against
   the stored `dll-decomp` evidence - 7/8 at 0 residual. `swap_value` has 6 residual lines
   that are only symbol rendering (`swap64` resolved in the stored file, unresolved
   `func_0x...` thunk in the fresh `-noanalysis` project); same calls and arguments. Both
   sides of every diff below come from the same project/symbol set, so no symbol-name
   artifact enters the comparison.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | residual after comment norm | verdict |
|---|---|---|---|---|---|---|
| `take_memory_snapshot` | `0x100081fc0` | `0x100084b60` | 30 | 24 | 22 | width only |
| `swap_value` | `0x1003a9410` | `0x1003b8430` | 8 | 2 | 0 | identical (address comment only) |
| `swap_idcvs` | `0x100337c30` | `0x100345690` | 2 | 2 | 0 | identical (address comment only) |
| `swap128` | `0x10039fc40` | `0x1003aea90` | 6 | 2 | 0 | identical (address comment only) |
| `strrpl` | `0x1003a5500` | `0x1003b4520` | 6 | 2 | 0 | identical (address comment only) |
| `stristr` | `0x1003b0690` | `0x1003bf6b0` | 4 | 2 | 0 | identical (address comment only) |
| `strarray` | `0x1003b0640` | `0x1003bf660` | 4 | 2 | 0 | identical (address comment only) |
| `stoa` | `0x1000dffd0` | `0x1000e3cd0` | 18 | 18 | 16 | width only |

Total 76 raw / 54 normalized diff lines; 38 residual lines after address-comment
normalization, all in `take_memory_snapshot` (22) and `stoa` (16). **No new logic
difference.**

## Per-export notes

- **take_memory_snapshot** (`0x100081fc0` vs `0x100084b60`) - same body: same
  `(kernel->field == 0 || 2 < param_1)` guard, same `callui(0xb)` EA query, same tree lookup
  of the segment, same `param_1 == 2` / else branch, same `callui(0x2d)`,
  `FUN_100056c60`, `show_auto` + `FUN_100066740` per segment, same `callui(0x1b)` cancel
  test, same `callui(0x18,10,0,&callui)` / `callui(0x2e)` tail and the same `uVar4 = 1`
  result. Differences:
  - kernel singleton `+0x668` -> `+0x5a8` (the standard `-0xc0` shift); the checked member
    `+0x288` -> `+0x280` (8 bytes earlier, one EA-sized member less);
  - segment tree container `+0x538` -> `+0x4f0` (the known `-0x48` container shift);
  - the `callui(0xb)` EA output is `undefined8` -> two `undefined4` (`auStackX_10[0]` is
    passed on), and `puVar3` is `undefined8 *` -> `undefined4 *`;
  - the segment flags byte read is `+0x2c` vs `puVar3 + 6` = `+0x18` (the 0x14 layout
    difference already recorded for segment records, e.g. F429's hexplace_t__enter).
  Same `& 0x10` test, same call order. Width only.
- **swap_value** (`0x1003a9410` vs `0x1003b8430`) - identical after normalization: same
  1/2/4/8/0x10 size dispatch, same `param_1 != param_2` guard in the 0x10 case, same
  `swap64` thunk calls (rendered unresolved in the fresh project on both sides), same
  half-swap stores.
- **swap_idcvs** (`0x100337c30` vs `0x100345690`) - identical: same null pair check, same
  four-qword exchange, same `under_debugger` / `interr(0xa61)` / `swi(3)` fallback.
- **swap128** (`0x10039fc40` vs `0x1003aea90`) - identical: two `swap64` thunk calls with
  the same cross-store (`*param_1 = uVar2; param_1[1] = uVar1`).
- **strrpl** (`0x1003a5500` vs `0x1003b4520`): identical loop
  `for (p = strchr(...); p != NULL; p = strchr(p, param_2)) *p = param_3;` with the same
  `param_2 != param_3 && param_1 != 0` guard and `return param_1`.
- **stristr** (`0x1003b0690` vs `0x1003bf6b0`) - identical: same `toupper(*param_2)`,
  `strlen(param_2+1)`, per-position `toupper` compare and `_strnicmp` confirmation.
- **strarray** (`0x1003b0640` vs `0x1003bf660`) - identical, including the 16-byte
  `{int key; int pad; char *value; ...}` record stride (`param_1 + uVar1 * 4 + 2` dword
  indices) and the `param_1[param_2*4-4] == 0` sentinel fallback returning
  `&UNK_10198f3cf`-style default. The record shape is address-size independent here.
- **stoa** (`0x1000dffd0` vs `0x1000e3cd0`) - same `FUN_100080f70(kernel, param_1, param_2,
  param_3, param_3)` call, same `lVar1 < 0` error path, same final `param_1+8` length
  minus one / zero clamp. Differences:
  - `param_2`/`param_3` are `undefined4` (EA and max-EA) vs `undefined8`/`ulonglong`;
  - kernel singleton `+0x668` -> `+0x5a8`;
  - ida.dll masks the printed value with the runtime max-EA
    (`*(ulonglong *)(*(longlong *)(lVar2 + 0x18) + 0x10) & param_3`), ida32 passes
    `param_3` directly - with a 32-bit `ea_t` the mask is a no-op and is compiled out, the
    same 64-bit-only address-space guard class recorded for patch_dword (ida32-w13),
    set_cmt (ida32-w133), get_item_end (ida32-w9) and others.

## Cross-export note

No logic difference was found in any of the eight. Six pairs are code-identical once
addresses and the address comment are normalized; `take_memory_snapshot` and `stoa` show
only the standard width effects (`+0x5a8` vs `+0x668` kernel, `+0x4f0` vs `+0x538` segment
tree, 4- vs 8-byte EA parameters and EA-bearing records, compiled-out max-EA mask). The
logic-differing set stays at seven exports (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context: 1,115+
unique exports after 145+ rounds).

## Evidence

Under `zerg-work/ida32-w138/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diff-all.txt` (full normalized unified diff), `work/residual.txt`,
`work/diff_pairs.py`, `work/residual.py`, `work/crosscheck64.py`, `work/select.py`,
`work/verify8.py`, `work/survivors.json`, `work/import32.log`, `work/import64.log`,
`work/decompile32.log`, `work/decompile64.log`, Ghidra project `proj/ida32w138`.
ida.dll twins also exist as `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (take_memory_snapshot, swap_value, swap_idcvs, swap128, strrpl, stristr, strarray, stoa) compared: 6 identical, take_memory_snapshot and stoa width-only; 76 raw / 54 normalized diff lines, no logic difference
