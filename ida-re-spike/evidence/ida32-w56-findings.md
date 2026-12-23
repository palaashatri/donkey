# ida32-w56 findings: eight ida32.dll vs ida.dll export comparisons

Worker: ida32-w56 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w56/ghidra` (`ida32w56`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w56/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w56/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs, image base `0x100000000`.

Selection: I intersected the 1,896 names in `ida32-dll-exports.txt` with the ida.dll twins that have
`dll-decomp` evidence (1,887 names), then removed every name mentioned as an exact token in any of
the 60 `ida32*finding*.md` files (and the ranking). 1,245 names remained; the eight below were
picked for spread across subsystems (merge, register parsing, ioport config, type system, thunk
analysis, register value finder, stack-var naming). All eight are clear of the 467-export compared
list. Each ida.dll twin has a `dll-decomp` evidence file (listed per row below).

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >=
0x100000000, canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`,
`code_r0x`, `func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of
the un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, `CONCAT`, `& 0xffffffff`). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| merge_handler_perform_diff | 0x10012b460 | 0x100131ce0 | 8 | 0 | 0 | IDENTICAL |
| parse_reg_name | 0x100233c10 | 0x10023efc0 | 10 | 2 | 2 | WIDTH-ONLY |
| choose_ioport_device2 | 0x101926b50 | 0x10193e680 | 30 | 8 | 8 | WIDTH-ONLY |
| set_vftable_ea | 0x10017d670 | 0x100184bf0 | 27 | 17 | 13 | WIDTH-ONLY |
| calc_thunk_func_target | 0x100218390 | 0x1002232d0 | 119 | 53 | 37 | WIDTH-ONLY |
| find_reg_value_info | 0x1015ec5c0 | 0x101603bb0 | 18 | 4 | 2 | WIDTH-ONLY |
| reg_finder_find | 0x1015ecca0 | 0x1016042b0 | 14 | 8 | 6 | WIDTH-ONLY |
| build_stkvar_name | 0x10024b860 | 0x1002568e0 | 127 | 51 | 47 | WIDTH-ONLY |

Totals: 353 raw diff lines, 143 after address normalization, 115 after width unification.
No new logic difference. Running total: 467 + 8 = 475 unique ida32.dll core exports compared; the
six-export logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name) is unchanged.

Canonical cross-check: my fresh ida.dll decompiles are body-identical to the recorded `dll-decomp`
evidence for 6/8; the other two differ only in callee rendering because `-noanalysis` leaves
callees unnamed (`qfree` appears as `func_0x0001003afc60` in `reg_finder_find`, `get_ph` as
`func_0x00010009f4e0` twice in `build_stkvar_name`). No structural difference.

## Per-function notes

### merge_handler_perform_diff (ida32 0x10012b460 vs ida 0x100131ce0) - IDENTICAL
All 8 raw diff lines are call targets/addresses; after address normalization the bodies are
line-for-line identical (47 lines each).

### parse_reg_name (ida32 0x100233c10 vs ida 0x10023efc0) - WIDTH-ONLY
Single hunk: kernel base +0xc0 shift (0x5a8 vs 0x668). Parameter and body otherwise identical.

### choose_ioport_device2 (ida32 0x101926b50 vs ida 0x10193e680) - WIDTH-ONLY
Kernel base shift, the config object fields +8 (0x28 -> 0x30, 0x20 -> 0x28 - one pointer wider),
and the stack canary global address. Same dispatch on the config entry count and same ioport
device callback chain.

### set_vftable_ea (ida32 0x10017d670 vs ida 0x100184bf0) - WIDTH-ONLY
BADADDR constant 0xffffffff vs 0xffffffffffffffff; kernel base 0x660 -> 0x720; the inttree node key
is 4 bytes at +0x1c in ida32 and 8 bytes at +0x20 in ida64 (rendered `plVar[4]`), with the memcpy
size 4 vs 8; param_2 uint -> ulonglong. Same tree walk, same two insert branches.

### calc_thunk_func_target (ida32 0x100218390 vs ida 0x1002232d0) - WIDTH-ONLY
func_t field read `param_1[0x1a]` (uint*, byte 0x68) vs `param_1[0x10]` (ulonglong*, byte 0x80) -
the same count field after wider pointer/ea members; kernel object field +0x538 vs +0x588;
BADADDR constants 0xffffffff vs 0xffffffffffffffff; `auStackX_XX[2]` uint pair vs a ulonglong pair.
The control flow (thunk walk, under_debugger trap, return BADADDR) is identical.

### find_reg_value_info (ida32 0x1015ec5c0 vs ida 0x101603bb0) - WIDTH-ONLY
param_2 undefined4 -> undefined8; global-data address; the nested field read `... + 8` vs
`... + 0x18` - an int field shifted 0x10 by wider pointer members in the same object. The size
switch (1/2/4/8 -> 0/0x20000000/0x40000000/0x60000000, 0x10000 default) and the reg-finder call are
identical.

### reg_finder_find (ida32 0x1015ecca0 vs ida 0x1016042b0) - WIDTH-ONLY
param_3/param_4 undefined4 -> undefined8: the ida32 call passes the pair as one 8-byte
`CONCAT44(param_4,param_3)`; in ida64 the same pair is a 16-byte stack struct passed by address
(two ea_t-width fields widen 4 -> 8). Save/restore of the rfop state, the `interr(0xcd2)` trap and
the qfree of the temporary vector are identical.

### build_stkvar_name (ida32 0x10024b860 vs ida 0x1002568e0) - WIDTH-ONLY
Kernel base shift; struc/member object fields 0x14/0x18/0x1c -> 0x20/0x28/0x30 (each 4 -> 8 bytes
plus one 2-byte ushort member); int vs longlong accumulators; param_3 int -> longlong. Same
'v'/'a' name-prefix logic, same negative-offset handling, same final formatter call.
