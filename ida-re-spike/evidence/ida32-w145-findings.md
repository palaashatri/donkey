# ida32-w145: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w145` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection

Each of the eight was verified:

- present in both `ida-re\evidence\ida32-dll-exports.txt` and `ida-dll-exports.txt`;
- **not** in the already-compared set rebuilt from all 150 `ida32*.md` evidence files present at
  pick time (including `ida32-w14-findings.md`, `ida32-w140..w143-findings.md`), the
  ida32-mentioning `F` blocks of the report, and `swarm-board.md`: a word-boundary grep over that
  corpus returns **0 hits** for all eight;
- not in the seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
  `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`);
- no `name`-containing export (hedge against the names round) and none of the eight decompiled by
  the concurrent `ida32-w144` worker (its `decomp32`/`decomp64` picks: `bf_decrypt_ecb`, `btoa128`,
  `cpu2ieee`, `ecmp`, `eetol64u`, `hexplace_t__copyfrom`, `idaplace_t__adjust`, `ieee2cpu` - checked
  after its decompiles appeared; no overlap);
- exactly one `ida.dll` decompile evidence file exists in `ida-re\evidence\dll-decomp`.

The eight picks are the tail of the sorted survivor list (w143-style rounds take the sorted head),
which minimizes the chance of overlap with w144's remaining picks.

## Method

- `ida32.dll` and `ida.dll` imported once each into the private Ghidra 12.2 project
  `zerg-work\ida32-w145\proj` (`ida32w145`) with `-noanalysis`, 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
- One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
  decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
  resolved; no decompile failed.
- Normalized unified diff (`scripts\normalize_diff.py`, same rules as the earlier ida32 rounds):
  image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
  `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and
  `local_/in_stack_/extraout_` stack temporaries are normalized; numbers, hex struct offsets and
  C types are deliberately kept, so width/layout differences stay visible. The 3-line request
  header is dropped. Full diffs: `zerg-work\ida32-w145\diff-report.txt`.
- Provenance (`work\verify.py`): all eight `ida.dll` decompiles match the recorded `dll-decomp`
  evidence files. Six are byte-identical. `set_file_ext` and `set_error_string` differ only in
  callee naming (`qbasename`/`qfree` in the evidence run vs `func_0x...` in the fresh project);
  the addresses are the same - `func_0x0001003b49f0` = `dll_qbasename_1003b49f0.c` and
  `func_0x0001003afc60` = `dll_qfree_1003afc60.c`.
- Address check: each `ida32.dll` address below has ZERO occurrences in all 150 `ida32*.md`
  evidence files, the report and the board, so no earlier round touched them even unnamed.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `set_interr_throws` | `0x1003a5040` | `0x1003b4060` | 0 | IDENTICAL after address normalization |
| `set_idc_setattr` | `0x10033e620` | `0x10034c070` | 4 | WIDTH-ONLY (kernel bound global named `uRam` vs `_DAT`; 2 decompiler-warning lines) |
| `set_idc_method` | `0x10033e3d0` | `0x10034be20` | 0 | IDENTICAL after address normalization |
| `set_idc_getattr` | `0x10033e3c0` | `0x10034be10` | 4 | WIDTH-ONLY (same pattern as set_idc_setattr) |
| `set_group_selector` | `0x1001736b0` | `0x10017ab50` | 14 | WIDTH-ONLY (kernel `+0x668` vs `+0x5a8`, record `+0x648` vs `+0x588`, count `+0x88` vs `+0x48`, entry stride 8 vs 4) |
| `set_file_ext` | `0x1003b0720` | `0x1003bf740` | 0 | IDENTICAL after address normalization |
| `set_error_string` | `0x1003a4f30` | `0x1003b3f50` | 2 | IDENTICAL after address normalization (data byte `_UNK_10198fc08` vs `_UNK_101977bf8`) |
| `set_default_encoding_idx` | `0x1001ccd70` | `0x1001d5960` | 4 | WIDTH-ONLY (kernel `+0x618` vs `+0x558`, `BADADDR` `0xffffffffffffffff` vs `0xffffffff`) |

Total 28 normalized diff lines. **No new logic difference.**

## Details

### set_interr_throws, set_idc_method, set_file_ext
After normalizing addresses and data symbols the normalized decompiles are equal (18/18, 137/137
and 95/95 lines). `set_file_ext` is the `qstrncpy` + `qbasename` + trailing-separator trim loop;
`set_idc_method` is the idc-method record swap with the full `-1`/bounds/`0x28`-stride lookup.

### set_idc_setattr and set_idc_getattr
4 diff lines each. Two are a decompiler comment that only the 32-bit output carries
(`/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */`). The one
substantive line is the negative-index bound: `uRam0000000101f6c2b0` in `ida.dll` vs
`_DAT_101f4c000` in `ida32.dll` - the same table bound; the adjacent table pointer
(`lRam...2b8` vs `lRam...008`) and the `* 0x28` record stride are unchanged. The count field
(`+0x34` for setattr, `+0x30` for getattr) and all other lines are identical. Naming artifact,
no logic change.

### set_group_selector
14 diff lines, all width/layout: parameters are `undefined8` vs `undefined4`; the kernel-context
global is `+0x668` vs `+0x5a8` (the standard `-0xc0` shift); the selector-pair vector is at
`+0x648` vs `+0x588` (`-0xc0`); the used count is `+0x88` vs `+0x48` (two pointer-sized fields
ahead shrink); the pair entries are stored with stride 8 (`+8`/`+0x10`) vs stride 4 (`+8`/`+0xc`).
The guard `count < 8`, the increment, `FUN(0xaf,0,0)`, the notify call and `return 1` are 1:1.

### set_error_string
2 diff lines: a data byte read as `_UNK_10198fc08` vs `_UNK_101977bf8` - the same image-data
constant at each build's data-segment address (the leading underscore keeps it out of the
normalizer). Every control-flow and store line is identical, including the `+0x28`/`+0x30`
record fields.

### set_default_encoding_idx
4 diff lines: the encoding-service global is read at `+0x618` vs `+0x558` (`-0xc0`), and the
`BADADDR` sentinel passed to the flush callback is `0xffffffffffffffff` vs `0xffffffff`. The
`param_1 == 1` branches, `iVar6 = 2`, the stack array handoff and `return 1` are identical.

## Conclusion

Eight more `ida32.dll` exports compared: four are identical after address normalization
(`set_interr_throws`, `set_idc_method`, `set_file_ext`, `set_error_string`), and four are
width/layout only (`set_idc_setattr`, `set_idc_getattr`, `set_group_selector`,
`set_default_encoding_idx`; 28 normalized diff lines). No new logic difference: the
logic-differing set stays at seven exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w145\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `scripts/normalize_diff.py`, `work/select.py`,
`work/survivors.json`, `work/verify.py`, `work/import.bat`, `work/decompile.bat`, import/decompile
logs, Ghidra project `proj\ida32w145`. ida.dll twins also exist as
`ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.
