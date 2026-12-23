# ida32-w128: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w128 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w128/proj/ida32w128`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates were restricted to exports of `ida32-dll-exports.txt` whose names start with
h, i, j, k, l or m (278 names; the d-g range belongs to ida32-w127). The compared set was
rebuilt from every `ida32*-findings.md` under `ida-re/evidence` (summary tables and bullet
lines) plus all `Merged as F...` lines of the swarm board: 1,012 ida32 names already
compared, leaving 187 open h-m names. Each of the eight chosen is additionally:

- absent from all `ida32-w12*` findings files (w12, w120-w126 present at selection time);
- present in the report only inside the plain ida.dll documentation lists
  ("Decompiled from the saved project: ..."), never in an ida32-vs-ida comparison entry
  and never followed by an F number;
- not one of the seven logic-differing exports (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names from
   each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`): `lRam/puRam/uRam00000001XXXXXXXX`,
   `func_0x...`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1...`, `code_r0x0*1...`,
   `(ram,0x1...)` and bare `0x1...` address literals -> ADDR; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization.
3. Provenance (`work/crosscheck64.py`): the seven fresh ida.dll decompiles that have stored
   evidence in `dll-decomp` were re-diffed against it - 6/7 at 0 residual; `make_name_weak`
   has 2 residual lines that are only a symbol rendering (`netnode_get_name` vs its
   unresolved thunk name), same call and arguments.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| hexplace_t__compare | 0x100049920 | 0x10004a190 | 10 | 8 | width only |
| hexplace_t__generate | 0x100117e20 | 0x10011e240 | 6 | 4 | width only |
| hexplace_t__serialize | 0x100119580 | 0x10011f9f0 | 24 | 20 | width only |
| idaplace_t__toea | 0x1000a2920 | 0x100095900 | 11 | 9 | width only |
| linearray_t_ctr | 0x10012ba60 | 0x100138c10 | 4 | 2 | effectively identical |
| ltype_info_t__fill | 0x1001581a0 | 0x10015f380 | 4 | 2 | effectively identical |
| is_suspop | 0x10007aef0 | 0x10007d7e0 | 8 | 6 | width only |
| make_name_weak | 0x1000953e0 | 0x1000982d0 | 28 | 8 | width only |

Total 95 raw / 59 normalized diff lines; **0 new logic differences**. No pair is textually
equal; every residual is pointer/EA width, the struct layout it implies, the kernel
singleton offset (0x5a0-block shift), or a decompiler rendering of the same control flow.

## Per-export notes

- **hexplace_t__compare** (0x100049920 vs 0x10004a190) - the compared place field at
  `+0x10` is read as `uint` in ida32 vs `ulonglong` in ida.dll in both the equality and the
  less-than test. Same two comparisons, same return values. The ida32 decompile comments
  show `hexplace_t__compare2` folded onto the same address (ICF in the 32-bit build).
- **hexplace_t__generate** (0x100117e20 vs 0x10011e240) - kernel singleton pointer read at
  `+0x5a8` (ida32) vs `+0x668` (ida.dll), same call with the same five arguments. The
  0xc0-block offset shift is the one seen in earlier rounds.
- **hexplace_t__serialize** (0x100119580 vs 0x10011f9f0) - `pack_dd`/`pack_dq` for the
  two address words, the `+0x18` field read as `undefined4` vs `undefined8`, and stack
  slots `auStack_38[32]/auStack_18[5]/auStack_13[3]/uStack_10` vs
  `auStack_48[32]/auStack_28[10]/auStack_1e[6]/uStack_18`. Same pack calls, same stack
  canary xor.
- **idaplace_t__toea** (0x1000a2920 vs 0x100095900) - a single `return *(T *)(param_1+0x10)`
  with `T` = `undefined4` vs `undefined8` (EA width; return type `undefined4` vs
  `undefined8`). ida32 ICF-folds `idaplace_t__touval` and `simpleline_place_t__touval` onto
  the same address; ida.dll only folds `idaplace_t__touval`.
- **linearray_t_ctr** (0x10012ba60 vs 0x100138c10) - only the decompiler address comment
  differs; the body is identical.
- **ltype_info_t__fill** (0x1001581a0 vs 0x10015f380) - only the decompiler address comment
  differs; the body is identical.
- **is_suspop** (0x10007aef0 vs 0x10007d7e0) - `param_1` is `undefined4` (EA) vs
  `undefined8`; kernel singleton `+0x5a8` vs `+0x668`; same call with same arguments.
- **make_name_weak** (0x1000953e0 vs 0x1000982d0) - `param_1` and local `uVar3` are
  `undefined4` vs `undefined8` (EA and name-node handle), kernel singleton `+0x5a8` vs
  `+0x668`. Same netnode_get_name call path.

## Verdict

Eight more exports compared; all width-only or effectively identical. The logic-differing
set remains the seven names above. Unique ida32 exports compared now stand at the
coordinator's running total plus these eight (this worker does not maintain the total).
