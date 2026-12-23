# ida32-w82 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w82 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w82/ghidra-project` (`ida32w82`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w82/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w82/normalized/` (driver `scripts/diff_pairs.py`, results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project. Addresses are the Ghidra-resolved export symbols (read from the
PE export directories at import); they match the ida.dll evidence file names.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching **exactly** `dll_<name>_<hexaddr>.c` in
`dll-decomp` (exact regex, so `add_frame` cannot match `dll_add_frame_member_*.c`), drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop any
name with a whole-token mention in any `*findings*.md` file under `ida-re/evidence` or in any
report line outside the giant (>1000-char) ida.dll inventory lines. A final whole-token scan of
every evidence `.md` (including `ida32-ranking.md`) returns **zero mentions** for all eight chosen
names, so none had been compared before. 67 names survived the filter.

Chosen (core SDK exports, all address-width sensitive): `set_path`, `update_extra_cmt`,
`update_fpd`, `set_frame_member_type`, `set_regvar_cmt`, `set_notcode`, `trim_jtable`,
`write_tinfo_bitfield_value`.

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
ida.dll decompiles against them after address normalization shows no body differences; the only
residuals are external-call name resolution (`qfree`, `get_flags_ex`, `prev_not_tail` in the
shared file vs an unresolved `func_0x...` thunk at the same call sites in my import) for
`set_path`, `update_extra_cmt`, `set_regvar_cmt` and `trim_jtable`. Same call sites, same
sequence - both sides are the same functions as the existing evidence.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| set_path | 0x100201c10 | 0x10020bbe0 | 12 | 0 | 0 | IDENTICAL after address normalization |
| update_extra_cmt | 0x1002099c0 | 0x100214070 | 44 | 8 | 6 | WIDTH-ONLY (kernel offset 0x5a8->0x668, param cast) |
| update_fpd | 0x10024c190 | 0x100257220 | 12 | 10 | 8 | WIDTH-ONLY (kernel offset, func_t field offsets, BADADDR) |
| set_frame_member_type | 0x10024c100 | 0x100257190 | 4 | 4 | 2 | WIDTH-ONLY (kernel offset only) |
| set_regvar_cmt | 0x10024d450 | 0x100258600 | 18 | 12 | 12 | WIDTH-ONLY (kernel offset, regvar field offset) |
| set_notcode | 0x10007c020 | 0x10007ea00 | 22 | 16 | 14 | WIDTH-ONLY (kernel + btree node offsets) |
| trim_jtable | 0x10013b1f0 | 0x100148770 | 94 | 26 | 18 | WIDTH-ONLY (kernel offsets, array indexing, truncation) |
| write_tinfo_bitfield_value | 0x1000df920 | 0x1000e3590 | 10 | 2 | 2 | WIDTH-ONLY (kernel offset +0x640->+0x700) |

Totals: 216 raw diff lines, 78 after address normalization, 62 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven, and the running total of unique compared ida32 exports is
683 (675 + these 8).

## Per-export notes

### set_path (ida32 0x100201c10, ida 0x10020bbe0) - 12 raw, 0 diffA, 0 diffW
- Evidence: set_path: `decomp-ida32/dll_set_path_100201c10_ida32.dll.c` vs `decomp-ida/dll_set_path_10020bbe0_ida.dll.c`; diff `normalized/set_path.addr.diff` (empty), `normalized/set_path.raw.diff`.
- IDENTICAL after address normalization: same global accesses, same branches, same call
  sequence (including the `qfree` of the path buffer). The 12 raw lines are only differing
  address constants.

### update_extra_cmt (ida32 0x1002099c0, ida 0x100214070) - 44 raw, 8 diffA, 6 diffW
- Evidence: update_extra_cmt: `decomp-ida32/dll_update_extra_cmt_1002099c0_ida32.dll.c` vs `decomp-ida/dll_update_extra_cmt_100214070_ida.dll.c`; diff `normalized/update_extra_cmt.width.diff`.
- Kernel global struct read at `+0x5a8` (ida32) vs `+0x668` (ida) - the known 32-bit shift.
- Local declaration order differs (decompiler output order only, same variables).
- `netnode_supset(VAR,param_2,VAR,0,0x53)` vs `netnode_supset(VAR,(longlong)param_2,VAR,0,0x53)`:
  an explicit cast on the node number, same call. No logic change.

### update_fpd (ida32 0x10024c190, ida 0x100257220) - 12 raw, 10 diffA, 8 diffW
- Evidence: update_fpd: `decomp-ida32/dll_update_fpd_10024c190_ida32.dll.c` vs `decomp-ida/dll_update_fpd_100257220_ida.dll.c`; diff `normalized/update_fpd.width.diff`.
- Kernel global `+0x5a8` vs `+0x668`; func_t field `+8` vs `+0x10` (flags dword) and `+0x20` vs
  `+0x38` (frame-pointer/EA slot) - 32-bit struct layout.
- Sentinel `0xffffffff` vs `0xffffffffffffffff` (all-ones BADADDR). Same body otherwise.

### set_frame_member_type (ida32 0x10024c100, ida 0x100257190) - 4 raw, 4 diffA, 2 diffW
- Evidence: set_frame_member_type: `decomp-ida32/dll_set_frame_member_type_10024c100_ida32.dll.c` vs `decomp-ida/dll_set_frame_member_type_100257190_ida.dll.c`; diff `normalized/set_frame_member_type.width.diff`.
- One forward call of six arguments; only residual is the kernel struct offset `0x5a8` vs
  `0x668`. Effectively identical.

### set_regvar_cmt (ida32 0x10024d450, ida 0x100258600) - 18 raw, 12 diffA, 12 diffW
- Evidence: set_regvar_cmt: `decomp-ida32/dll_set_regvar_cmt_10024d450_ida32.dll.c` vs `decomp-ida/dll_set_regvar_cmt_100258600_ida.dll.c`; diff `normalized/set_regvar_cmt.width.diff`.
- Kernel global `+0x5a8` vs `+0x668`; a regvar record field at `+0x18` (ida32) vs `+0x20`
  (ida), read/written in three places (compare, free, store) - pointer-sized field.
- Same control flow, same `qstrdup` path, same `FUN_...(...,param_1,1)` update call.

### set_notcode (ida32 0x10007c020, ida 0x10007ea00) - 22 raw, 16 diffA, 14 diffW
- Evidence: set_notcode: `decomp-ida32/dll_set_notcode_10007c020_ida32.dll.c` vs `decomp-ida/dll_set_notcode_10007ea00_ida.dll.c`; diff `normalized/set_notcode.width.diff`.
- Kernel global `+0x5a8` vs `+0x668`; netnode/btree manager at `+0x4b8` vs `+0x4e8` (a pointer
  field 8 bytes later).
- Node value field read at `+0x1c` in ida32 vs `VAR[4]` (= `+0x20`) in ida, and `+0x10` vs
  `VAR[5]` (= `+0x14`) - the 4-byte shift from the wider pointer/EA fields in the node.
- Same tree walk, same `set_aflags(param_1,uVar5)` logic, same `0x600` flag test.

### trim_jtable (ida32 0x10013b1f0, ida 0x100148770) - 94 raw, 26 diffA, 18 diffW
- Evidence: trim_jtable: `decomp-ida32/dll_trim_jtable_10013b1f0_ida32.dll.c` vs `decomp-ida/dll_trim_jtable_100148770_ida.dll.c`; diff `normalized/trim_jtable.width.diff`.
- Kernel globals `+0x5a8` vs `+0x668` and `+0x4f0` vs `+0x538`.
- Array/struct indexing differs with element width: `param_1[2]`/`param_1[4]` vs
  `*(uint *)(param_1 + 2)`/`+ 6`, and `param_1[8]` vs `*(undefined8 *)(param_1 + 0xe)` - same
  switch-info fields reached through 4- vs 8-byte elements.
- Sentinel `0xffffffff` vs `0xffffffffffffffff`; final size division is `(uint)(a - b) / c` in
  ida32 vs `(a - b) / c` in ida (32-bit arithmetic is already truncated). No logic change.

### write_tinfo_bitfield_value (ida32 0x1000df920, ida 0x1000e3590) - 10 raw, 2 diffA, 2 diffW
- Evidence: write_tinfo_bitfield_value: `decomp-ida32/dll_write_tinfo_bitfield_value_1000df920_ida32.dll.c` vs `decomp-ida/dll_write_tinfo_bitfield_value_1000e3590_ida.dll.c`; diff `normalized/write_tinfo_bitfield_value.width.diff`.
- Kernel global deref `+0x5a8` vs `+0x668` and the tinfo/type field at `+0x640` vs `+0x700`.
- Everything else (the `0xff < param_1` guard, bitfield byte test `& 0x70 == 0x70`) is equal.
