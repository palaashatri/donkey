# ida32-w84 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w84 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w84/ghidra-project` (`ida32w84`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w84/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w84/normalized/` (driver `scripts/diff_pairs.py`, results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project. Addresses are the Ghidra-resolved export symbols (read from the
PE export directories at import); the ida.dll addresses match the shared evidence file names.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching **exactly** `dll_<name>_<hexaddr>.c` in
`dll-decomp` (exact regex, so `set_error_data` cannot match `set_error_string_*.c`), drop the
seven known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop any
name with a whole-token mention in any `*findings*.md` file under `ida-re/evidence`, in any
report line outside the giant (>1000-char) ida.dll inventory lines, or in `swarm-board.md`.
51 names survived the filter. All eight chosen names have **zero mentions** in every evidence
`.md` and in the board, so none had been compared before.

Chosen (core SDK exports, all address-width sensitive): `set_filesys_callbacks`,
`unhook_from_notification_point`, `unregister_custom_callcnv`, `unregister_post_event_visitor`,
`set_error_data`, `vqmakepath`, `utf8_utf16`, `verify_argloc`.

## Method

Normalization: strip the `// requested`/`// resolved` headers and the decompiler's
`/* 0x...  N  name */` banner; neutralize VA-like hex tokens (`0x1xxxxxxxx`, keeping
`0x100000000` itself), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `LAB_`, `SUB_`, `PTR_`,
`thunk_FUN_`, `func_0x`, `code_r0x`, `*Ram`) and decompiler temporaries (`uVar1`, `iVar2`, ...).
Numbers, struct offsets, C types and stack-local offsets are kept so width/layout differences
stay visible. `raw` = changed lines (both sides) of the header-stripped unified diff; `diffA` =
after address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long/longlong`, `uint/ulong/ulonglong`, `dword/qword`, stack-local and
`local_` names).

Provenance: the shared `dll-decomp` ida.dll evidence file exists for all eight, and my ida.dll
decompiles match them exactly after address normalization (`provenance_diff=0` for all eight).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| set_filesys_callbacks | 0x101935240 | 0x10194cc00 | 0 | 0 | 0 | IDENTICAL (fully identical, no normalization needed) |
| unhook_from_notification_point | 0x1000e1820 | 0x1000e5530 | 12 | 4 | 4 | WIDTH-ONLY (kernel struct offset) |
| unregister_custom_callcnv | 0x100133b20 | 0x100140d80 | 4 | 4 | 4 | WIDTH-ONLY (kernel struct offset) |
| unregister_post_event_visitor | 0x1000e18d0 | 0x1000e55e0 | 12 | 4 | 4 | WIDTH-ONLY (kernel struct offset) |
| set_error_data | 0x1003a4ee0 | 0x1003b3f00 | 0 | 0 | 0 | IDENTICAL (fully identical) |
| vqmakepath | 0x1003a6510 | 0x1003b5530 | 10 | 0 | 0 | IDENTICAL after address normalization |
| utf8_utf16 | 0x1003a4930 | 0x1003b3950 | 4 | 0 | 0 | IDENTICAL after address normalization |
| verify_argloc | 0x100283a50 | 0x10028f730 | 2 | 2 | 2 | WIDTH-ONLY (kernel struct offset) |

Totals: 44 raw diff lines, 14 after address normalization, 14 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven, and the running total of unique compared ida32 exports is
699 (691 + these 8).

## Per-export notes

### set_filesys_callbacks (ida32 0x101935240, ida 0x10194cc00) - 0 raw, 0 diffA, 0 diffW
- Evidence: `decomp-ida32/dll_set_filesys_callbacks_101935240_ida32.dll.c` vs
  `decomp-ida/dll_set_filesys_callbacks_10194cc00_ida.dll.c`; shared
  `dll-decomp/dll_set_filesys_callbacks_10194cc00.c`; diff `normalized/set_filesys_callbacks.raw.diff` (empty).
- Fully identical: same two guarded slots at `param_1 + 0x10`/`+0x18`, same vtable calls
  (`*puVar1` and `*(*plVar2 + 0x18)`), same replacement stores.

### unhook_from_notification_point (ida32 0x1000e1820, ida 0x1000e5530) - 12 raw, 4 diffA, 4 diffW
- Evidence: `decomp-ida32/dll_unhook_from_notification_point_1000e1820_ida32.dll.c` vs
  `decomp-ida/dll_unhook_from_notification_point_1000e5530_ida.dll.c`; diff
  `normalized/unhook_from_notification_point.width.diff`.
- Only residual: kernel global struct offset `+0x5d0` (ida32) vs `+0x690` (ida), read twice
  (test and `+8` argument of the same forward call). Same `func(...)` gate, same mutex
  lock/unlock and list-unlink loop. The +0xc0 shift is the known 32-bit kernel layout
  difference. No logic change.

### unregister_custom_callcnv (ida32 0x100133b20, ida 0x100140d80) - 4 raw, 4 diffA, 4 diffW
- Evidence: `decomp-ida32/dll_unregister_custom_callcnv_100133b20_ida32.dll.c` vs
  `decomp-ida/dll_unregister_custom_callcnv_100140d80_ida.dll.c`; diff
  `normalized/unregister_custom_callcnv.width.diff`.
- Only residual: the same kernel-registry pointer at `+0x538` (ida32) vs `+0x5f8` (ida), used
  both to find the record and as the first argument of the removal call. Same index/flag checks
  and return value (`VAR != 0`). No logic change.

### unregister_post_event_visitor (ida32 0x1000e18d0, ida 0x1000e55e0) - 12 raw, 4 diffA, 4 diffW
- Evidence: `decomp-ida32/dll_unregister_post_event_visitor_1000e18d0_ida32.dll.c` vs
  `decomp-ida/dll_unregister_post_event_visitor_1000e55e0_ida.dll.c`; diff
  `normalized/unregister_post_event_visitor.width.diff`.
- Same shape as `unhook_from_notification_point`: only `+0x5d0` vs `+0x690`, with the final
  `1` argument instead of `0` (same in both builds). No logic change.

### set_error_data (ida32 0x1003a4ee0, ida 0x1003b3f00) - 0 raw, 0 diffA, 0 diffW
- Evidence: `decomp-ida32/dll_set_error_data_1003a4ee0_ida32.dll.c` vs
  `decomp-ida/dll_set_error_data_1003b3f00_ida.dll.c`; diff `normalized/set_error_data.raw.diff` (empty).
- Fully identical TLS-indexed slot write (`param_1 < 4` -> `base + param_1*8 + 0x10`) and the
  same `interr(0x1e0)`/`swi(3)` failure path guarded by `under_debugger`.

### vqmakepath (ida32 0x1003a6510, ida 0x1003b5530) - 10 raw, 0 diffA, 0 diffW
- Evidence: `decomp-ida32/dll_vqmakepath_1003a6510_ida32.dll.c` vs
  `decomp-ida/dll_vqmakepath_1003b5530_ida.dll.c`; diff `normalized/vqmakepath.addr.diff` (empty after normalization).
- All raw lines are addresses only: one called helper thunk, one internal goto label, one
  `DAT_` label (twice). Same path-join loop, same separator handling and `interr(0x206)` guard.

### utf8_utf16 (ida32 0x1003a4930, ida 0x1003b3950) - 4 raw, 0 diffA, 0 diffW
- Evidence: `decomp-ida32/dll_utf8_utf16_1003a4930_ida32.dll.c` vs
  `decomp-ida/dll_utf8_utf16_1003b3950_ida.dll.c`; diff `normalized/utf8_utf16.addr.diff` (empty after normalization).
- Only difference is one internal `code_r0x` label address. Same surrogate-pair handling,
  `0x10000` threshold and output writes.

### verify_argloc (ida32 0x100283a50, ida 0x10028f730) - 2 raw, 2 diffA, 2 diffW
- Evidence: `decomp-ida32/dll_verify_argloc_100283a50_ida32.dll.c` vs
  `decomp-ida/dll_verify_argloc_10028f730_ida.dll.c`; diff `normalized/verify_argloc.width.diff`.
- Single forward call; only residual is the kernel struct offset `+0x5a8` vs `+0x668`. Same
  three arguments forwarded and the same trailing `0`. Effectively identical.
