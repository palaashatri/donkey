# ida32-w83 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w83 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w83/ghidra-project` (`ida32w83`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w83/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w83/normalized/` (driver `scripts/diff_pairs.py`, results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project. Addresses are the Ghidra-resolved export symbols (read from the
PE export directories at import); the ida.dll addresses match the shared evidence file names.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching **exactly** `dll_<name>_<hexaddr>.c` in
`dll-decomp` (exact regex, so `add_frame` cannot match `dll_add_frame_member_*.c`), drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop any
name with a whole-token mention in any `*findings*.md` file under `ida-re/evidence` or in any
report line outside the giant (>1000-char) ida.dll inventory lines. 59 names survived the filter.
A final whole-token scan of every evidence `.md` and of `swarm-board.md` returns **zero mentions**
for all eight chosen names, so none had been compared before.

Chosen (core SDK exports, all address-width sensitive): `xrefchar`, `visit_patched_bytes`,
`set_moved_jpt`, `set_stroff0`, `til_add_macro`, `tinfo_t__build_anon_type_name`,
`unbind_event_handler`, `unmake_linput`.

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

Provenance: the shared `dll-decomp` ida.dll evidence file exists for all eight. Comparing my
ida.dll decompiles against them after address normalization shows no body differences
(`provenance_diff=0` for seven). For `tinfo_t__build_anon_type_name` the residual 10 lines are
external-call name resolution only: `func_0x0001003afc60`/`func_0x0001000e1e00` in my import vs
`qfree`/`get_tinfo_pdata` at the same call sites in the shared file (no analysis = unresolved
thunks). Both sides are the same functions as the existing evidence.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| xrefchar | 0x1000b20c0 | 0x1000b56d0 | 0 | 0 | 0 | IDENTICAL (fully identical, no normalization needed) |
| visit_patched_bytes | 0x1001def00 | 0x1001e8620 | 36 | 12 | 8 | WIDTH-ONLY (EA parameter, kernel/struct offsets) |
| set_moved_jpt | 0x10013b0a0 | 0x100148620 | 80 | 12 | 12 | WIDTH-ONLY (record size 0x18 vs 0x28, extra copy words) |
| set_stroff0 | 0x10007c1c0 | 0x10007eb50 | 4 | 4 | 2 | WIDTH-ONLY (kernel offset only) |
| til_add_macro | 0x10027a090 | 0x100285ca0 | 8 | 2 | 2 | WIDTH-ONLY (kernel offset only) |
| tinfo_t__build_anon_type_name | 0x100283910 | 0x10028f5f0 | 18 | 2 | 2 | WIDTH-ONLY (kernel offset only) |
| unbind_event_handler | 0x1003bb8f0 | 0x1003ca900 | 4 | 0 | 0 | IDENTICAL after address normalization |
| unmake_linput | 0x1003b0630 | 0x1003bf650 | 2 | 2 | 2 | IDENTICAL logic (only a jumptable-warning address in a comment) |

Totals: 152 raw diff lines, 34 after address normalization, 28 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven, and the running total of unique compared ida32 exports is
691 (683 + these 8).

## Per-export notes

### xrefchar (ida32 0x1000b20c0, ida 0x1000b56d0) - 0 raw, 0 diffA, 0 diffW
- Evidence: xrefchar: `decomp-ida32/dll_xrefchar_1000b20c0_ida32.dll.c` vs `decomp-ida/dll_xrefchar_1000b56d0_ida.dll.c`; diff `normalized/xrefchar.raw.diff` (empty).
- Fully identical: the same `switch(param_1 & 0x1f)` returning the xref-type characters
  `o w r t i s ? P p J j u ^` with default `?`. No address appears in the body at all.

### visit_patched_bytes (ida32 0x1001def00, ida 0x1001e8620) - 36 raw, 12 diffA, 8 diffW
- Evidence: visit_patched_bytes: `decomp-ida32/dll_visit_patched_bytes_1001def00_ida32.dll.c` vs `decomp-ida/dll_visit_patched_bytes_1001e8620_ida.dll.c`; diff `normalized/visit_patched_bytes.width.diff`.
- First parameter is `int` in ida32 vs `longlong` in ida (32- vs 64-bit EA), and the locals that
  hold it are `uint`/`undefined4` vs `ulonglong`.
- Kernel global struct read at `+0x5a8` (ida32) vs `+0x668` (ida), and the
  patched-bytes/dirtree sub-object reached as `puVar1 + 0xe6` vs `puVar1 + 0xf1` (qword
  indexing) - same field, shifted by the 32-bit struct layout.
- Same visitor dispatch (`pcVar3 == FUN_1001dd240` fast path), same `0x50`/`0x41` arguments,
  same loop. No logic change.

### set_moved_jpt (ida32 0x10013b0a0, ida 0x100148620) - 80 raw, 12 diffA, 12 diffW
- Evidence: set_moved_jpt: `decomp-ida32/dll_set_moved_jpt_10013b0a0_ida32.dll.c` vs `decomp-ida/dll_set_moved_jpt_100148620_ida.dll.c`; diff `normalized/set_moved_jpt.width.diff`.
- The record copied at `code_r0x...156` is 0x18 bytes in ida32 (three qword moves) vs 0x28
  bytes in ida (five qword moves); the loop stride is `lVar + 0x18` vs `lVar + 0x28`. This is
  the same structure (a jpt entry) whose 32-bit layout is 0x10 smaller - the copy count and
  stride follow the struct size.
- Extra `undefined8`/`UINT` locals in ida are decompiler temporaries for the two extra copied
  words (same variables, different count).
- Everything else equal: `param_5 == 10` byte fetch, `param_5 == 2 -> 7` promotion, the same
  0xfa thresholds and byte tags, same return value semantics. No logic change.

### set_stroff0 (ida32 0x10007c1c0, ida 0x10007eb50) - 4 raw, 4 diffA, 2 diffW
- Evidence: set_stroff0: `decomp-ida32/dll_set_stroff0_10007c1c0_ida32.dll.c` vs `decomp-ida/dll_set_stroff0_10007eb50_ida.dll.c`; diff `normalized/set_stroff0.width.diff`.
- One forward call of six arguments; only residual is the kernel struct offset `0x5a8` vs
  `0x668`. The `0xf` selector argument is equal. Effectively identical.

### til_add_macro (ida32 0x10027a090, ida 0x100285ca0) - 8 raw, 2 diffA, 2 diffW
- Evidence: til_add_macro: `decomp-ida32/dll_til_add_macro_10027a090_ida32.dll.c` vs `decomp-ida/dll_til_add_macro_100285ca0_ida.dll.c`; diff `normalized/til_add_macro.width.diff`.
- Only residual is the kernel struct offset `0x5a8` vs `0x668` in the
  `**(undefined8 **)(...)` allocation call. Same `param_1 != 0 && param_2 != 0 && param_3 != 0`
  guard, same `+0x48` tinfo read, same length computation, `qstpncpy` sequence and `| 0x40`
  flag set at `param_1 + 0x20`.

### tinfo_t__build_anon_type_name (ida32 0x100283910, ida 0x10028f5f0) - 18 raw, 2 diffA, 2 diffW
- Evidence: tinfo_t__build_anon_type_name: `decomp-ida32/dll_tinfo_t__build_anon_type_name_100283910_ida32.dll.c` vs `decomp-ida/dll_tinfo_t__build_anon_type_name_10028f5f0_ida.dll.c`; diff `normalized/tinfo_t__build_anon_type_name.width.diff`.
- Only residual after address normalization is the kernel global `+0x5a8` vs `+0x668`.
- The remaining raw lines are global addresses (`lRam...`) and unresolved helper thunks that
  normalize away (see provenance note above: `qfree`/`get_tinfo_pdata` in the shared evidence).

### unbind_event_handler (ida32 0x1003bb8f0, ida 0x1003ca900) - 4 raw, 0 diffA, 0 diffW
- Evidence: unbind_event_handler: `decomp-ida32/dll_unbind_event_handler_1003bb8f0_ida32.dll.c` vs `decomp-ida/dll_unbind_event_handler_1003ca900_ida.dll.c`; diff `normalized/unbind_event_handler.raw.diff`.
- The only raw difference is the address of a called helper (`func_0x0001015e1696` vs
  `func_0x0001015f0dc6`); call arguments and both list-unlink loops are identical. IDENTICAL.

### unmake_linput (ida32 0x1003b0630, ida 0x1003bf650) - 2 raw, 2 diffA, 2 diffW
- Evidence: unmake_linput: `decomp-ida32/dll_unmake_linput_1003b0630_ida32.dll.c` vs `decomp-ida/dll_unmake_linput_1003bf650_ida.dll.c`; diff `normalized/unmake_linput.width.diff`.
- Both bodies are exactly `free(param_1, 0x38); return;`. The only differing line is the
  decompiler warning comment `Could not recover jumptable at 0x0001015e171a` vs
  `0x0001015f0e4a` (a zero-padded address my VA regex does not rewrite). IDENTICAL logic.
