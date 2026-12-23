# ida32-w140: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w140 (swarm worker). Scope: comparison of eight `ida32.dll` functions against
their `ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`) were not used.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds (1,896 common of
`ida32-dll-exports.txt` 1,896 / `ida-dll-exports.txt` 1,897). The compared set was rebuilt from:

- every `ida32*.md` findings file under `ida-re/evidence` present at pick time (144 files,
  including every `ida32-w13*` file that existed then: w13 and w130-w138 - w139 had not
  produced a findings file yet),
- the 182 report `### F<n>.` blocks that mention ida32 at all (whole-token search; the rest
  of the report is ida.dll-only documentation and is not a comparison record),
- `swarm-board.md`.

463 names survived. Each of the eight chosen was then re-checked individually
(`work/verify8.py`):

- `in32=True in64=True`, ZERO whole-token hits anywhere in that corpus, and none in the
  seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
  `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`);
- an exact `dll_<name>_<addr>.c` ida.dll evidence file exists in `dll-decomp`
  (exact regex, so prefix traps are rejected);
- after decompilation, each `ida32.dll` address (`0x101925580`, `0x1000a20b0`,
  `0x1003274c0`, `0x1000e5aa0`, `0x1001e41b0`, `0x100117a90`, `0x1003a1550`,
  `0x1003b3f80`) has ZERO occurrences in all `ida32*.md` evidence files, the report and
  the board (`work/addr_check.py`), so no earlier round touched them even unnamed.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3, AMD64 PEs, image base
   `0x100000000` in this project) imported once each into the private Ghidra 12.2
   project `zerg-work\ida32-w140\proj` (`ida32w140`) with `-noanalysis`, 8 GB heap
   (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled the same eight names by export name into `decomp32\` and `decomp64\`.
   All 16 resolved; no decompile failed.
3. Normalized unified diff (`work/diff_pairs.py`, same rules as the earlier ida32
   rounds): `Ram`-family globals, `FUN/LAB/UNK/SUB/thunk/switchD/caseD`, `_?DAT_`,
   `func_0x...`, `code_r0x...`, `(ram,0x1...)` and bare `0x1...` address literals ->
   placeholders; the 3-line request header is dropped. "raw" = +/- lines before
   normalization; "norm" = after address normalization; "residual" = after also
   normalizing the `/* 0xADDR  ordinal  name */` address comment.
4. Every residual line was adjudicated by reading the surrounding decompiled code
   (all eight pairs have matching line counts 1:1).
5. Provenance (`work/crosscheck64.py`): each fresh ida.dll decompile was re-diffed
   against the stored `dll-decomp` evidence - **8/8 at 0 residual** after the same
   normalization, so both sides of every diff come from the same symbol set.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | residual | verdict |
|---|---|---|---|---|---|---|
| `bf_decrypt_cbc` | `0x101925580` | `0x10193d0b0` | 4 | 2 | 0 | identical (address comment only) |
| `calc_prefix_color` | `0x1000a20b0` | `0x1000a53e0` | 18 | 14 | 12 | width only |
| `dirtree_chdir` | `0x1003274c0` | `0x100334c80` | 16 | 16 | 14 | width only |
| `enum_type_data_t__get_max_serial` | `0x1000e5aa0` | `0x1000e9820` | 8 | 2 | 0 | identical (address comment only) |
| `find_byter` | `0x1001e41b0` | `0x1001ed8b0` | 74 | 72 | 72 | width only |
| `hexplace_t__beginning` | `0x100117a90` | `0x10011de30` | 10 | 10 | 8 | width only |
| `qvfscanf` | `0x1003a1550` | `0x1003b0570` | 26 | 2 | 0 | identical (address comment only) |
| `reg_data_type` | `0x1003b3f80` | `0x1003c2fa0` | 4 | 2 | 0 | identical (address comment only) |

Total 160 raw / 120 normalized / 106 residual diff lines. **No new logic difference.**

## Per-export notes

- **bf_decrypt_cbc** (`0x101925580` vs `0x10193d0b0`) - identical after normalization:
  same Blowfish-CBC loop (`(param_3 - 1U >> 3) + 1` blocks), same byte-swap assembly of
  the two cipher words, same `FUN_101925050` decrypt call, same output/XOR/IV-update
  sequence. Only the address comment differs.
- **calc_prefix_color** (`0x1000a20b0` vs `0x1000a53e0`) - same body: same segment-tree
  lookup, same early `return 8`, same `FUN_10006bbf0(kernel, ea, 0)` flags getter with the
  same `0x600` tests (returns 0x406/7), same second lookup and same `& 4` / `>> 0xd & 8 | 4`
  tail. Differences are layout only: EA `param_1` `undefined4` vs `undefined8`; kernel
  `+0x5a8` vs `+0x668` (the standard `-0xc0`); segment container `+0x4f0` vs `+0x538`
  (the known `+0x48`); looked-up record byte `+0x60` vs `+0xb8` (the same `+0x58` record
  growth already recorded for calc_bg_color in F744: `+0x64` vs `+0xbc`); and the
  func/segment record flags qword `+8` vs `+0x10` (one EA-sized member more).
- **dirtree_chdir** (`0x1003274c0` vs `0x100334c80`) - identical body: same
  `FUN(param_1, &local, param_2)` resolve call, same `bool` test -> 3, same `-1` -> 2,
  same vtable call `(**(code **)(*param_1 + 0x60))(param_1, param_1[0xc], inode)`, same
  store back to `param_1[0xc]`, same `return 0`. Widths: the resolved inode is a 4-byte
  `int` local (`iStackX_18`, with `(int)param_1[0xc]` cast) vs an 8-byte `longlong`
  (`lStack_18`, no cast), and the stored field is written as `*(int *)` vs
  `longlong` - the dirtree inode/cursor number is address-sized.
- **enum_type_data_t__get_max_serial** (`0x1000e5aa0` vs `0x1000e9820`) - identical:
  same `+0x34 & 0x10` early-out calling `FUN(param_1, param_2, 0, -1)`, same 0x20-byte
  visitor context on the stack (`&UNK` vtable, buffer pointer, self pointer, `param_1`,
  `param_2`), same `FUN_10004a070(param_1, &ctx, 0)` and same `return buffer[0]`.
  Only the address comment differs.
- **find_byter** (`0x1001e41b0` vs `0x1001ed8b0`) - the largest pair but all differences
  are width/renaming: EA parameters `int` vs `longlong`, return `undefined4` vs
  `undefined8`; the two adjacent 4-byte stack EAs `{iStack_58 = param_1; iStack_54 =
  param_1 + param_2}` passed as `&iStack_58` vs the two 8-byte `{lStack_58 = param_1;
  lStack_50 = param_1 + param_2}` passed as `&lStack_58` (same EA-pair range struct);
  kernel `+0x5a8` vs `+0x668`; and the multi-level local naming differs throughout
  (`lStack_50/lStack_48/uStack_40/lStack_38/lStack_30/uStack_28` vs
  `lStack_48/lStack_40/uStack_38/lStack_30/lStack_28/uStack_20`). The two
  `qvector_reserve(..., 0x50)` / `qvector_reserve(..., 8)` sequences, the 0x50-byte record
  init, both teardown branches (including the empty `ADDR()` call inside each) and the
  single final `return` are 1:1.
- **hexplace_t__beginning** (`0x100117a90` vs `0x10011de30`) - identical body: same
  helper call on the place's EA member at `+0x18`, same `(result == -1 || result ==
  member)` -> 1 else 0. Widths only: the member is read as `undefined4` vs `undefined8`
  (and compared `int` vs `longlong`), and the return type is `undefined4` vs
  `undefined1` (bool rendering).
- **qvfscanf** (`0x1003a1550` vs `0x1003b0570`) - identical after normalization: same
  stack-cookie prologue (`_DAT_101f9c240` xor), same SEH scope-table stores of the
  `&UNK_...` handlers, same `func_0x...`/`FUN_1015e0c20` calls, same
  `__stdio_common_vfscanf(uVar1, param_1, uVar3, 0)`, same cookie epilogue. Only the
  address comment differs. Note: the ida.dll address `0x1003b0570` equals the ida32
  address of `qlread` compared in ida32-w134; that is a per-build address coincidence,
  not an overlap - ida32's `qvfscanf` is at `0x1003a1550`, which is clean.
- **reg_data_type** (`0x1003b3f80` vs `0x1003c2fa0`) - identical: same
  `FUN_1003b29a0()` registry-credential state fetch, same `RegQueryValueExA` on
  `puStack_18[0x123]` with name `+0x50c`, same 1/3/4 type filter storing into
  `*param_1`, same `RegCloseKey`/refcount/`ReleaseMutex`/`qmutex_unlock` teardown. Only
  the address comment differs.

## Cross-export note

No logic difference was found in any of the eight. Four pairs are code-identical once
addresses and the address comment are normalized; four (`calc_prefix_color`,
`dirtree_chdir`, `find_byter`, `hexplace_t__beginning`) show only the standard width
effects (`+0x5a8` vs `+0x668` kernel, `+0x4f0` vs `+0x538` segment container, 4- vs
8-byte EA parameters/returns/members and the record growth they imply). The
logic-differing set stays at seven exports (init_database, save_database,
get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context:
1,131+ unique exports after 147+ rounds).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w140\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `work/diffs/*.diff.txt` (normalized residual diffs),
`work/diff-summary.json`, `work/diff_pairs.py`, `work/crosscheck64.py`,
`work/crosscheck64.json`, `work/select.py`, `work/survivors.json`, `work/verify8.py`,
`work/addr_check.py`, Ghidra project `proj/ida32w140`. ida.dll twins also exist as
`ida-re/evidence/dll-decomp/dll_<name>_<addr>.c`.

[done] eight exports (bf_decrypt_cbc, calc_prefix_color, dirtree_chdir, enum_type_data_t__get_max_serial, find_byter, hexplace_t__beginning, qvfscanf, reg_data_type) compared: four identical after normalization, four width-only; 160 raw / 120 normalized / 106 residual diff lines, no logic difference
