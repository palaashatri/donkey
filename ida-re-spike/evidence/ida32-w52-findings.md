# ida32-w52 findings: eight ida32.dll vs ida.dll export comparisons

Worker: ida32-w52 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w52/ghidra` (`ida32w52`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis`, 8 GB heap, decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w52/out/ida32` and `out/ida64`; ida side diffed from the canonical evidence in
`ida-re/evidence/dll-decomp` (my own ida.dll decompiles were byte-identical to those files);
normalized diffs in `zerg-work/ida32-w52/work/diffs/`.

Selection: each name was checked against every `ida32*findings.md` file, `ida32-ranking.md` and
the report's ida32 entries before being chosen - none was previously compared, and each ida.dll
twin has an evidence file in `dll-decomp`. (Sibling exports `str2ea_ex` and `demangle_name` were
already compared in earlier rounds; the chosen `str2ea`/`demangle` are different addresses, so
they are not duplicates.)

Normalization: strip `// requested/resolved` headers; replace address-like hex tokens,
`FUN_*`/`func_0x*`, data symbols (`lRam*`, `DAT_*`, ...), label names and stack/local name
suffixes. `diffA` = changed lines after address normalization only; `diffW` = residual after a
second pass that also unifies scalar widths (`undefined4/8`, `int/long`, `uint/ulong`,
`CONCAT44`, `& 0xffffffff`, ...). Every residual hunk was read by hand.

| export | ida32.dll | ida.dll | diffA | diffW | verdict |
|---|---|---|---|---|---|
| auto_recreate_insn | 0x1000ece90 | 0x1000f1820 | 81 | 77 | WIDTH-ONLY |
| str2ea | 0x101920a30 | 0x101938560 | 4 | 2 | WIDTH-ONLY |
| demangle | 0x100311640 | 0x10031ed50 | 6 | 6 | IDENTICAL (global data address only) |
| define_stkvar | 0x10024b8d0 | 0x100256950 | 35 | 33 | WIDTH-ONLY (inlining) |
| find_code | 0x1001e41c0 | 0x1001ed8c0 | 22 | 20 | WIDTH-ONLY |
| reanalyze_function | 0x100219200 | 0x1002242d0 | 10 | 6 | WIDTH-ONLY |
| create_switch_xrefs | 0x10013aca0 | 0x100148210 | 57 | 51 | WIDTH-ONLY |
| match_jpt | 0x10013b060 | 0x1001485e0 | 175 | 169 | WIDTH-ONLY |

## Per-function notes

### auto_recreate_insn (ida32 0x1000ece90 vs ida 0x1000f1820) - WIDTH-ONLY
Kernel base `+0x5a8` -> `+0x668` (known -0xc0 shift), internal offsets `+0x520`/`+0x50` ->
`+0x5e0`/`+0x70`, `0xffffffff` -> `0xffffffffffffffff` (BADADDR), local renames and one
pointer-field offset `+8` -> `+0x10`. One address-size specialization: ida.dll clamps
`param_1+1` to `inf.max_ea` and picks `BADADDR`/`0x100000000` from an address-width field
(`*(int *)(lVar8 + 0x18) == 8`), while ida32.dll (32-bit addressing compiled in) only tests
`param_1 != 0xffffffff`; same class as the previously documented `is_cvt64` guard sightings
(F436/F500/F513). The map-insert call renders two args in ida32 vs three in ida, but the raw
disassembly at 0x1000ecf79-0x1000ecf9a shows `MOV R8D,ESI / MOV R9D,0xfffffffe /
CMOVBE R8D,EDI / CMOVNZ R9D,EAX / CALL 0x1000ea6f0` - r8/r9 (range start/end) are passed in
both builds; the callee bodies (`FUN_1000ea6f0` vs `FUN_1000ef140`) are the same red-black map
insert with the key pair 2x4 bytes vs 2x8 bytes. No branch, constant or call-sequence change
beyond address width.

### str2ea (ida32 0x101920a30 vs ida 0x101938560) - WIDTH-ONLY
Five-line wrapper; the only change is the kernel base `+0x5a8` -> `+0x668` before tail-calling
the shared expression evaluator with the same four arguments. 2 residual lines after width
normalization.

### demangle (ida32 0x100311640 vs ida 0x10031ed50) - IDENTICAL (global data address only)
All six changed lines are one static guard byte at a different data address
(`0x101fcaaf0` in ida32 vs `0x101fe59e0` in ida): set to 1 around the demangler call and reset
to 0 after. Same call, same arguments, same control flow; my address normalizer does not cover
`cRam*` symbols, so this shows as 6 diff lines rather than 0.

### define_stkvar (ida32 0x10024b8d0 vs ida 0x100256950) - WIDTH-ONLY (inlining)
ida32.dll inlines the stack-offset computation that ida.dll factors into the helper
`FUN_1002506a0(uVar1,param_1,0,0,param_3)` (decompiled in `work/helpers-ida64`): the helper
contains the same sequence - nbits-style lookup with `(short)`/`(int)`/full-width dispatch on
`param_5`, the `& 0x8000` frame flag, the `FUN_10004bce0(0x3c,...)` callback query,
`get_func_bitness` and the `(iVar3 + (iVar3 >> 0x1f & 7U)) >> 3` byte-width arithmetic - plus
the final `+ *(param_2+0x20)` addition and an address-width truncation
(`if (*(int *)(*(longlong *)(param_1 + 0x18) + 0x18) != 8) lVar5 = (longlong)(int)lVar5;`) that
the 32-bit build does not need. The ida32 callback dispatcher `FUN_10004b450` is the same
function as ida's `FUN_10004bce0` (already documented as a pure callback dispatcher in F261).
All other hunks are the kernel base, `param_3` int vs ea_t, frame-struct offsets
(`+0x14`/`+0x1c` vs `+0x20`/`+0x30`) and the `0xffffffff` vs `-1` sentinels. Same calls, same
traps, same result path.

### find_code (ida32 0x1001e41c0 vs ida 0x1001ed8c0) - WIDTH-ONLY
Kernel base +0xc0; stack-layout names (`aiStackX_18/20` vs `alStack_18/lStackX_20`); the
`-((param_2 & 1) != 0)` vs `((param_2 & 1) ^ 1) - 1` pair is the same value (0 / -1) written by
two decompiler renderings. Same `callui(9,0,...)` call, same final call with the same five
arguments.

### reanalyze_function (ida32 0x100219200 vs ida 0x1002242d0) - WIDTH-ONLY
Kernel base +0xc0 and one stack local at `uStack_14` vs `uStack_10` (stack frame layout). Same
single delegated call with the same argument list.

### create_switch_xrefs (ida32 0x10013aca0 vs ida 0x100148210) - WIDTH-ONLY
Kernel base +0xc0; every `switch_info_t` field shifts by the pointer-width growth
(`param_2[5]`/`[4]`/`[2]` at +0x14/+0x10/+8 vs +0x20/+0x18/+0x10); `0xffffffff` sentinel;
`interr(0x5f)`/`swi(3)` trap paths identical; `uStack_30 = 0xffffffff` ->
`0xffffffffffffffff`. The jump-table element-size helper is byte-for-byte identical in both
builds (`FUN_100138580` vs `FUN_1001457c0`, both `uint *param_1`, same 0x404 mask switch
returning 2/4/8/1); ida32 renders the call without the argument but the function and its
behavior are the same.

### match_jpt (ida32 0x10013b060 vs ida 0x1001485e0) - WIDTH-ONLY
Largest pair (116/123 lines). All hunks are layout: object fields shift by pointer growth
(`+0xf0`..`+0x210` -> `+0x180`..`+0x2e8`), array element stride `0x18` -> `0x28` with the zeroed
field at element+1 in both (`-0x17` vs `-0x27`), `0xffffffff` -> `0xffffffffffffffff`
sentinels, and a nested field `+0x14` -> `+0x20`. The five-way unrolled min-search
(`puVar10[-1]`, `[0]`, `[1]`, `[2]`, `[3]`, stride 5, bound 0x10) and the final stored maximum
are line-for-line the same logic; no branch, constant or call-sequence change.

## Summary
7 WIDTH-ONLY + 1 IDENTICAL (global data address only); 0 logic differences. Total
address-normalized diff lines: 390 (364 after width normalization). These are 8 more unique
ida32 exports, bringing the swarm's count to 443 by this worker's count (435 + 8); the six
known logic-differing exports (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name) are unchanged.
