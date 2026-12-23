# ida32-w55 findings: eight ida32.dll vs ida.dll export comparisons

Worker: ida32-w55 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w55/ghidra` (`ida32w55`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w55/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w55/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs, image base `0x100000000`.

Selection: each name was checked as an exact token against every `ida32*findings.md` file and
against all 62 ida32 comparison F-entries of the report (F42, F177, F315, F332, F340, F341, F349,
F372, F381, F384, F385, F394, F396, F400, F404, F407, F408, F411, F417, F424, F429, F433, F436,
F439, F444, F446, F449, F452, F456, F459, F461, F464, F467, F470, F476, F481, F485, F488, F491,
F494, F497, F500, F503, F506, F510, F513, F516, F520, F522, F525, F529, F531, F533, F536, F540,
F542, F545, F548, F551, F554, F557, F560). All eight are clear of the 459-export compared list.
Each ida.dll twin has a `dll-decomp` evidence file (listed per row below). Report mentions of these
names are ida.dll-side coverage only (e.g. `build_snapshot_tree` in F34/F62/F63), never an ida32
comparison.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >=
0x100000000, canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`,
`code_r0x`, `func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of
the un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, `CONCAT`, `& 0xffffffff`). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| diff_metadata | 0x100389510 | 0x100398210 | 935 | 33 | 33 | WIDTH-ONLY |
| build_snapshot_tree | 0x1002008f0 | 0x10020a8b0 | 196 | 6 | 6 | WIDTH-ONLY |
| tinfo_get_innermost_udm | 0x1000de9a0 | 0x1000e25c0 | 467 | 149 | 149 | WIDTH-ONLY |
| declaration_compiler_t__parse_decls | 0x1002efac0 | 0x1002fc160 | 162 | 6 | 6 | WIDTH-ONLY |
| get_idcv_slice | 0x100338b90 | 0x100346600 | 348 | 80 | 48 | WIDTH-ONLY |
| resolve_typedef | 0x10018d290 | 0x100194a30 | 78 | 2 | 2 | WIDTH-ONLY |
| store_til | 0x10027a070 | 0x100285c80 | 68 | 4 | 4 | WIDTH-ONLY |
| register_custom_refinfo | 0x10009b1c0 | 0x10009e200 | 56 | 10 | 10 | WIDTH-ONLY |

Totals: 2,310 raw diff lines, 290 after address normalization, 258 after width unification.
No new logic difference. Running total: 459 + 8 = 467 unique ida32.dll core exports compared; the
six-export logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name) is unchanged.

Canonical cross-check: my fresh ida.dll decompiles are body-identical to the recorded `dll-decomp`
evidence for 5/8 (`diff_metadata`, `build_snapshot_tree`,
`declaration_compiler_t__parse_decls`, `get_idcv_slice`, `store_til`); the other three differ only
in callee rendering because `-noanalysis` leaves callees unnamed (`qfree` appears as
`func_0x0001003afc60` in `tinfo_get_innermost_udm`, `resolve_typedef`, `register_custom_refinfo`).
No structural difference.

## Per-function notes

### diff_metadata (ida32 0x100389510 vs ida 0x100398210) - WIDTH-ONLY
Kernel base +0xc0 shift (0x5a8 vs 0x668). Metadata record strides shrink in the 32-bit build:
frame-desc array element 0x30 -> 0x28, index scale 0x110 -> 0x88 (exactly 2x), 0x890 -> 0x450,
0x1a0 -> 0x118 (qvector reserve element size 0x18 is the same in both). The extracted frame count
is `ulonglong` in ida32 but a pointer-typed stack slot in ida64; one `lVar = 0` dead-store
scheduling artifact; canary `_DAT_` address is image-layout. No logic change.

### build_snapshot_tree (ida32 0x1002008f0 vs ida 0x10020a8b0) - WIDTH-ONLY
Six lines: canary address, kernel +0xc0 shift with an adjacent struct field at +0x128 vs +0x130,
and a kernel member read at +0x528 vs +0x5e8 (the recurring +0xc0 shift). Same control flow.

### tinfo_get_innermost_udm (ida0x1000de9a0 vs ida 0x1000e25c0) - WIDTH-ONLY
All hunks are layout or decompiler artifacts: kernel +0xc0 shifts (0x5a8/0x668, 0x640/0x700);
`udm_t` stride 0x80 -> 0x90 (element iterator advances 0x10 vs 0x12 ulonglong units, index
division `>>7` vs `/0x90`); loop rotation (struct init + internal tinfo call at the loop bottom in
ida32 vs the top in ida64, the object rendered as split scalars vs `auStack_XX[6]`); running-EA
variable coalesced into `param_3` in ida32 vs a local in ida64 (the `%` target follows it); and the
interr blocks are printed in a different order with the identical code multiset
{0x36e x2, 0x396, 0xcd7}. The one extra printed call argument (0x80000002) in ida32 is an
unproven-argument rendering artifact - the shared callee is called with seven arguments elsewhere
in both builds and both sides prove the same first three here.

### declaration_compiler_t__parse_decls (ida32 0x1002efac0 vs ida 0x1002fc160) - WIDTH-ONLY
Six lines: kernel +0xc0 shifts (0x5a8/0x668, 0x688/0x748) and the canary data address.

### get_idcv_slice (ida32 0x100338b90 vs ida 0x100346600) - WIDTH-ONLY
Parameters `param_3`/`param_4` are `uint` in ida32 vs `ulonglong` in ida64 (EA/size width). The
min/max clamp chain was traced with real variable names: both builds compute
`max(second_min, first_min) - first_min`, the only difference being `<=` vs `<` forms of the same
`min` and the schedule of the comparisons (driven by 32- vs 64-bit signed tests). The qvector
length is uint in ida32 vs longlong in ida64, and ida64 has the extra `len+1 != 0` overflow guard
(the 64-bit-only guard class). The subtraction result is assigned to a uint vs a longlong local.

### resolve_typedef (ida32 0x10018d290 vs ida 0x100194a30) - WIDTH-ONLY
Two lines: kernel base +0xc0 shift only (0x5a8 vs 0x668). Bodies otherwise identical.

### store_til (ida32 0x10027a070 vs ida 0x100285c80) - WIDTH-ONLY
Four lines: canary data address and the kernel +0xc0 shift.

### register_custom_refinfo (ida32 0x10009b1c0 vs ida 0x10009e200) - WIDTH-ONLY
The netnode node-number buffer is `undefined4[2]` in ida32 vs `undefined8` in ida64
(0xffffffff vs 0xffffffffffffffff, value vs address at `netnode_check`, `auStackX[0]` vs
`uStackX` at `netnode_hashset`) - the 32- vs 64-bit node number. Otherwise the kernel +0xc0 shift
(0x5a8/0x668, member 0x560/0x620).
