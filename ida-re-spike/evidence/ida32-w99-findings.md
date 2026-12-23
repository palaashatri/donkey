# ida32-w99 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w99 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w99/ghidra` (`ida32w99`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w99/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w99/work/diffs/` (selection `work/select.py`, diff driver `work/diff_pairs.py`,
results `work/diff-results.json`, provenance `work/provenance_check.py`). Both binaries are
AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project.

Selection: took the 1,896 names in `ida32-dll-exports.txt`, kept those with a named ida.dll
evidence file in `dll-decomp`, and removed every name appearing as a whole token in any
`ida32*` findings file in `ida-re/evidence` (the conservative already-compared list; 950 names
detected, wider than the 811 counted comparisons). Each of the eight chosen names was then
re-checked: `auto_cancel`, `auto_wait_range`, `chunk_size`, `dbg_load_exceptions`,
`dbg_save_exceptions`, `allocate_selector`, `del_sreg_range`, `copy_named_type` occur in no
ida32 findings file, in no ida32 section of `swarm-board.md`, and the only report mentions are
ida.dll-only documentation (F92, F98, F101, F144, F146, F153, F166, F157). None is one of the
seven logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >=
0x100000000, canonical masks/sentinels kept), and address-suffixed symbols (`FUN_`, `DAT_`,
`UNK_`, `code_r0x`, `func_0x`, `lRam`, ...). `raw` = changed lines of the un-normalized
decompiles (unified diff), `diffA` = changed lines after address normalization, `diffW` = after a
second pass unifying scalar widths (`undefined4/8`, `int/long/longlong`, `uint/ulong/ulonglong`).
Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| auto_cancel | 0x1000ecda0 | 0x1000f1720 | 55 | 53 | 47 | WIDTH-ONLY |
| auto_wait_range | 0x1000ed090 | 0x1000f1a70 | 154 | 152 | 152 | WIDTH-ONLY (inlining adjudicated) |
| chunk_size | 0x1000790a0 | 0x10007b860 | 36 | 24 | 20 | WIDTH-ONLY |
| dbg_load_exceptions | 0x100172a10 | 0x100179e00 | 159 | 127 | 125 | WIDTH-ONLY |
| dbg_save_exceptions | 0x100172a30 | 0x100179e20 | 98 | 6 | 6 | WIDTH-ONLY |
| allocate_selector | 0x100204ad0 | 0x10020ecb0 | 12 | 6 | 2 | WIDTH-ONLY |
| del_sreg_range | 0x100106ab0 | 0x10010c9f0 | 95 | 93 | 89 | WIDTH-ONLY |
| copy_named_type | 0x100279110 | 0x100284d20 | 14 | 0 | 0 | IDENTICAL |

Totals: 623 raw diff lines, 461 after address normalization, 441 after width unification.
Seven of the eight are width-only and one is identical; **no new logic difference**. The
logic-differing set stays at seven. Running total: 811 + 8 = **819 unique ida32.dll exports
directly compared**.

Provenance check (`work/provenance_check.py`): all eight fresh ida.dll decompiles are
normalized-identical (0 changed lines each) to the recorded evidence files, and their addresses
match the evidence file names exactly.

## Per-function notes

### auto_cancel (ida32 0x1000ecda0 vs ida 0x1000f1720) - WIDTH-ONLY
47 residual lines. EA pair parameters are `uint`/`uint` vs `ulonglong`/`ulonglong`; the -2/-1
sentinels are `0xfffffffe`/`0xffffffff` vs the 64-bit values; kernel slot +0x5a8 -> +0x668, the
analysis-queue object +0x520 -> +0x5e0, its two rangesets +0x450/+0x498 -> +0x470/+0x4b8, and the
netnode helper slots +0x2c/+0x38 -> +0x38/+0x50. The six-call cancel sequence (queue ids
1, 2, 3, 6 + two rangesets + two tag-0x41/0x50 netnode writes) and the `param_1 <= param_2`
swap are identical.

### auto_wait_range (ida32 0x1000ed090 vs ida 0x1000f1a70) - WIDTH-ONLY (inlining adjudicated)
152 residual lines, but the difference is an inlining split, not logic. In ida32 the whole
analysis-engine body is inlined into the export: 0xe-phase scan loop with the 0x3fff mask,
`netnode_check`, `must_journal`, the `batch`/`callui(0x15)` step, `FUN(3)`/`FUN(4)` phase
notification, `callui(0x1b)` cancellation (returns -1) and the final queue reset. In ida.dll the
export only drives that engine through `FUN_1000eeda0(db, ea1, ea2, 3)` in a loop between
`callui(0x19)` and `callui(0x1b)`. The helper was decompiled in this project
(`out/ida64/dll_0x1000eeda0_1000eeda0_ida.dll.c`) and contains the same statements
phase-for-phase (0xe phases, 0x3fff, same netnode checks, same journal/batch block), with the
queue busy byte at +0x5c (ida64) vs +0x40 (ida32) and the queue object at +0x5e0 vs +0x520
(-0xc0 / -0x20 layout shifts). The ida32 engine step `FUN_1000e9f30(queue, ea1, ea2, &phase, 3)`
plays the role of ida64's `FUN_1000ee960`. No ida32-only or ida64-only branch remains after
equating the inlined body with the helper.

### chunk_size (ida32 0x1000790a0 vs ida 0x10007b860) - WIDTH-ONLY
20 residual lines. EA parameter `undefined4` vs `undefined8`; the range entry pointer is
`int *` vs `longlong *` and the size local `uint` vs `ulonglong` (the `(uint)uVar6` casts in
ida32 are the 32-bit truncation of the same comparisons). Kernel +0x5a8 -> +0x668, rangeset
+0x378 -> +0x380, sub-tree +0x310 -> +0x318, entry data +0x30 -> +0x38.

### dbg_load_exceptions (ida32 0x100172a10 vs ida 0x100179e00) - WIDTH-ONLY
125 residual lines: kernel slot +0x5a8 -> +0x668, node-number/vector fields `undefined4 *` vs
`undefined8 *`, and local renumbering. The netnode_qgetblob(...,1,0,0x45) header, the
`unpack_dd`/`unpack_ds` sequence, the 0x38-byte exception-record stride, the 0xe-dword vector
entry stride and all constants are identical in both builds.

### dbg_save_exceptions (ida32 0x100172a30 vs ida 0x100179e20) - WIDTH-ONLY
Only 6 residual lines: kernel +0x5a8 -> +0x668, the stack-cookie global `_DAT_101f9c240` vs
`_DAT_101fb7140` (address-only, same role), and `netnode_setblob(*(undefined4 *)puVar4,...)` vs
`netnode_setblob(*puVar4,...)` - a 4- vs 8-byte node number. The serialization body
(record count | 0x80000000 header, pack_dd/pack_ds per 0x38-byte record) is textually identical.

### allocate_selector (ida32 0x100204ad0 vs ida 0x10020ecb0) - WIDTH-ONLY
2 residual lines after width unification: return/parameter `undefined4` vs `undefined8` and the
intermediate local, plus kernel +0x5a8 -> +0x668. Same three calls
(`FUN(manager)`, `FUN(manager, value, arg)`, return value).

### del_sreg_range (ida32 0x100106ab0 vs ida 0x10010c9f0) - WIDTH-ONLY
89 residual lines. EA parameter `uint` vs `ulonglong`; kernel +0x5a8 -> +0x668; sreg container
+0x608 -> +0x6c8 with busy byte +0x70 -> +0x78 and a field at +0x9e -> +0xa7; the rangeset entry
stride is `0x11` (16+1) vs `0x21` (32+1) and entry pointers `uint *` vs `ulonglong *`. The
`interr(0x537/0x538)` traps, the swi(3) fallbacks and the whole control flow are identical.

### copy_named_type (ida32 0x100279110 vs ida 0x100284d20) - IDENTICAL
0 residual lines. The 14 raw lines are only `FUN_`/`func_` address changes and the resolved-address
plate comment; the body (0x40-byte allocation, same field stores `+8/+0x18`, same
`FUN(param_1,param_2,param_3,&local,0)` call, same walk loop and frees) is textually identical.

[done] eight exports (auto_cancel, auto_wait_range, chunk_size, dbg_load_exceptions, dbg_save_exceptions, allocate_selector, del_sreg_range, copy_named_type) compared: seven width-only (auto_wait_range's difference is an inlining split, verified against FUN_1000eeda0), copy_named_type identical, no new logic difference; unique total 819
