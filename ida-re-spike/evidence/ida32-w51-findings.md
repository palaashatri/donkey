# ida32-w51 findings: eight ida32.dll vs ida.dll export comparisons

Worker: ida32-w51 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w51/ghidra` (`ida32w51`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis`, 8 GB heap, decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w51/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w51/work/diffs/`.

Selection: each name was checked against every `ida32*findings.md` file, the report's ida32
entries, `swarm-board.md`, `ida32-ranking.md` and `coverage-now.txt` before being chosen - none
was previously compared, and each ida.dll twin has an evidence file in `dll-decomp`.

Normalization: strip `// requested/resolved` headers and comments; replace address-like hex
tokens, `FUN_*`/`func_0x*`, data symbols (`lRam*`, `DAT_*`, ...), label names and stack/local
name suffixes. `diffA` = changed lines after address normalization only; `diffW` = residual after
a second pass that also unifies scalar widths (`undefined4/8`, `int/long`, `uint/ulong`,
`CONCAT44`, `& 0xffffffff`, ...). Every residual hunk was read by hand.

| export | ida32.dll | ida.dll | diffA | diffW | verdict |
|---|---|---|---|---|---|
| find_free_selector | 0x1000817b0 | 0x1000842a0 | 40 | 36 | WIDTH-ONLY |
| del_selector | 0x1000816b0 | 0x1000841a0 | 4 | 2 | WIDTH-ONLY |
| enumerate_selectors | 0x100081740 | 0x100084230 | 24 | 22 | WIDTH-ONLY |
| create_32bit_data | 0x100079370 | 0x10007bb40 | 12 | 10 | WIDTH-ONLY |
| calc_max_item_end | 0x100078f10 | 0x10007b6c0 | 30 | 26 | WIDTH-ONLY |
| del_stkpnt | 0x10024ba10 | 0x100256a50 | 41 | 27 | WIDTH-ONLY |
| find_jtable_size | 0x10013af30 | 0x1001484b0 | 91 | 91 | WIDTH-ONLY |
| delete_imports | 0x1002f6030 | 0x1003029d0 | 180 | 180 | WIDTH-ONLY |

## Per-function notes

### find_free_selector (ida32 0x1000817b0 vs ida 0x1000842a0) - WIDTH-ONLY
Selector table access shifts from `+0x10`/`+0x18` to `+0x18`/`+0x20` (pointer fields grow), kernel
base `+0x5a8` -> `+0x668` (known -0xc0 kernel-struct shift); remaining lines are local-variable
naming (`uVar`/`lVar` swaps) and a redundant parenthesis around the return expression. Same
control flow, same calls.

### del_selector (ida32 0x1000816b0 vs ida 0x1000841a0) - WIDTH-ONLY
Only two changed lines: kernel base `+0x5a8` -> `+0x668` and dispatch-table offset `+0x600` ->
`+0x6c0` (both +0xc0). Parameter renders `undefined4` vs `undefined8`. Everything else identical.

### enumerate_selectors (ida32 0x100081740 vs ida 0x100084230) - WIDTH-ONLY
Same iterator: array pointer at `+0x10` -> `+0x18`, count at `+0x18` -> `+0x20`, kernel base
+0xc0; local naming only otherwise.

### create_32bit_data (ida32 0x100079370 vs ida 0x10007bb40) - WIDTH-ONLY
Kernel base +0xc0 and the "all ones" length argument `0xffffffff` vs `0xffffffffffffffff`
(32-bit vs 64-bit -1); a label address differs. Same call sequence.

### calc_max_item_end (ida32 0x100078f10 vs ida 0x10007b6c0) - WIDTH-ONLY
Kernel base +0xc0, sub-object `+0x4f0` -> `+0x538`, one field `+4` -> `+8` (element width) and
`+0x280` -> `+0x288`; local naming only otherwise.

### del_stkpnt (ida32 0x10024ba10 vs ida 0x100256a50) - WIDTH-ONLY
Stack-delta vector: element stride `>>3`/`*8` vs `>>4`/`*0x10` (8-byte pair vs 16-byte pair),
count/pointer/capacity fields move with the 32- vs 64-bit container layout
(`param_1[10]`/`[0xc]`/`[0xd]` vs `+0x44`/`[9]`), kernel base +0xc0, `0xffffffff` vs
`0xffffffffffffffff`. The single extra line in ida32 (`param_1[0xd] = 0`) is the capacity field of
the 32-bit container layout, not a branch or call difference: identical calls, identical
`interr(0x5e0)`/`swi(3)` traps, identical return paths.

### find_jtable_size (ida32 0x10013af30 vs ida 0x1001484b0) - WIDTH-ONLY
Same loop over jump-table entries. Differences: kernel base +0xc0; struct fields
`param_1[2]/[3]/[6]` vs byte-offset reads at `+2/+4/+0x50` (field width); the 64-bit build masks
the entry offset with `*(lVar1 + 0x18) + 0x10` (address-size mask absent when addresses are
inherently 32-bit); variable renaming. No branch, constant or call-sequence change.

### delete_imports (ida32 0x1002f6030 vs ida 0x1003029d0) - WIDTH-ONLY
Largest pair (130/138 lines). The only semantic-looking change is the FNV hash key length: ida32
hashes four key bytes (`+2,+0x11,+0x12,+0x13`), ida hashes eight (`+2,+0x11..+0x17`) - the hash key
is an ea_t, 4 bytes vs 8 bytes. All other hunks are the +0xc0 kernel base, a uniform +0x58 shift
inside the imports sub-object (0x6e0/0x6f0/0x6f8/0x700/0x708/0x718/0x720 -> 0x738/0x748/0x750/
0x758/0x760/0x770/0x778), and local-variable renaming. The red-black-tree erase/update paths are
line-for-line identical.

## Summary
8/8 WIDTH-ONLY, 0 logic differences, 0 identical. Total address-normalized diff lines: 422
(252 after width normalization). This is 8 more unique ida32 exports (running total for the
swarm: 435 by this worker's count); the six known logic-differing exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name)
are unchanged.
