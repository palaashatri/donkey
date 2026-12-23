# ida32-w53 findings: eight ida32.dll vs ida.dll export comparisons

Worker: ida32-w53 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w53/ghidra` (`ida32w53`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis`, 8 GB heap, decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w53/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w53/work/diffs/` (driver `work/diff_pairs.py`, results
`work/diff-results.json`).

Selection: each name was checked against every `ida32*findings.md` file and the report's ida32
entries before being chosen - none was previously compared (the 443-export compared list), and
each ida.dll twin has an evidence file in `dll-decomp`. Report mentions of these names are all
ida.dll-side coverage entries (e.g. `create_xrefs_from` 0x1000b4ab0 at report line 2334), never
an ida32 comparison.

Normalization: strip `// requested/resolved` headers; replace address-like hex tokens,
`FUN_*`/`func_0x*`, data symbols (`lRam*`, `DAT_*`, ...), label names and stack/local name
suffixes. `diffA` = changed lines after address normalization only; `diffW` = residual after a
second pass that also unifies scalar widths (`undefined4/8`, `int/long`, `uint/ulong`,
`CONCAT44`, `& 0xffffffff`, ...). Every residual hunk was read by hand.

| export | ida32.dll | ida.dll | diffA | diffW | verdict |
|---|---|---|---|---|---|
| parse_decls | 0x100265a80 | 0x100271600 | 2 | 2 | WIDTH-ONLY (kernel base only) |
| create_xrefs_from | 0x1000b1710 | 0x1000b4ab0 | 6 | 4 | WIDTH-ONLY |
| set_refinfo_ex | 0x1000c05f0 | 0x1000c40c0 | 14 | 10 | WIDTH-ONLY |
| get_first_fcref_to | 0x1000b1ac0 | 0x1000b4e30 | 18 | 16 | WIDTH-ONLY |
| get_next_dref_to | 0x1000ac0f0 | 0x1000af5b0 | 16 | 14 | WIDTH-ONLY |
| insn_create_stkvar | 0x1000bb2a0 | 0x1000be9a0 | 4 | 2 | WIDTH-ONLY |
| netnode_supval_idx8 | 0x100356dc0 | 0x100364900 | 4 | 2 | WIDTH-ONLY |
| get_op_tinfo | 0x1001fab80 | 0x1002046f0 | 15 | 13 | WIDTH-ONLY |

Running total: 451 unique ida32.dll core exports compared. Only six exports still differ
logically (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name); none of the eight here is among them.

Canonical cross-check: my fresh ida.dll decompiles are line-identical to the canonical
`dll-decomp` evidence for 6/8 (`create_xrefs_from`, `get_first_fcref_to`, `get_next_dref_to`,
`insn_create_stkvar`, `netnode_supval_idx8`, `get_op_tinfo`). `parse_decls` has no canonical
file under that exact name (only the sibling `parse_decls_for_srclang`/`parse_decls_with_parser*`
files exist). `set_refinfo_ex` differs from its canonical file only by one callee rendering
(`get_custom_refinfo()` vs `func_0x00010009dc40()`, the same address 0x10009dc40).

## Per-function notes

### parse_decls (ida32 0x100265a80 vs ida 0x100271600) - WIDTH-ONLY
Parser dispatcher: if the TIL/kernel printer is not ready it sets the header path, creates a
lexer, loads two config strings (indices 0x47/0x48) and calls the 10-argument parse worker with
a callback; otherwise it calls the alternate parser entry. The only changed line is the kernel
base `+0x5a8` -> `+0x668`. Same calls, same constants (`0x40a`/`0x400` debug-mask pair, `0x47`,
`0x48`), same argument lists.

### create_xrefs_from (ida32 0x1000b1710 vs ida 0x1000b4ab0) - WIDTH-ONLY
Kernel base `+0x5a8` -> `+0x668`; the trailing cursor reset is
`*(undefined4 *)(puVar1 + 0xd5) = 0xffffffff` in ida32 vs `puVar1[0xe0] = 0xffffffffffffffff`
in ida64. `puVar1` is a pointer to 8-byte slots in both builds, so the field is +0x6a8 vs
+0x700 - the same +0x58 kernel-struct shift seen in `get_first_fcref_to`/`get_next_dref_to`
(+0x6d8 -> +0x730), and the stored value is the address-width BADADDR sentinel. The two
`(uVar2 & 0x600)` branches and their calls are identical; only the address-sized parameter type
differs (`undefined4` vs `undefined8`).

### set_refinfo_ex (ida32 0x1000c05f0 vs ida 0x1000c40c0) - WIDTH-ONLY
Kernel base only, plus `uVar5 = param_3[3]` (int*) vs `*(uint *)(param_3 + 3)` (longlong*):
the refinfo_t flags field sits after three address-sized fields, so +0xc vs +0x18 is exactly
3 x (4 -> 8) bytes. `*param_3 == -1` is the same target-field test read at 4 vs 8 bytes. All
branches (`0x40` flag, `& 0x4f` class tests 1/2/9/10, the `0x18 & 1` callback gate, the 0xf
three-iteration loop with identical `iVar6` arithmetic, `param_2 < 9` tail) are the same.

### get_first_fcref_to (ida32 0x1000b1ac0 vs ida 0x1000b4e30) - WIDTH-ONLY
Return/parameter ea_t is 4 vs 8 bytes (`int` vs `longlong`), stack cursor slot is 8 vs 16 bytes,
kernel base `+0x5a8` -> `+0x668`, and the saved cursor byte at `+0x6d8` -> `+0x730` (same +0x58
shift). Same single call, same `-1` sentinel, same restore-on-success logic.

### get_next_dref_to (ida32 0x1000ac0f0 vs ida 0x1000af5b0) - WIDTH-ONLY
Same shape as `get_first_fcref_to`: ea_t parameter 4 vs 8 bytes, stack slot widths, kernel base,
and the `+0x6d8` -> `+0x730` cursor byte. Save-cursor, call, restore-on-success sequence is
identical.

### insn_create_stkvar (ida32 0x1000bb2a0 vs ida 0x1000be9a0) - WIDTH-ONLY
Pure tail wrapper: one call into the kernel with the same four arguments; only the third
argument is `undefined4` (ea_t) vs `undefined8`, and the kernel base shifts
`+0x5a8` -> `+0x668`.

### netnode_supval_idx8 (ida32 0x100356dc0 vs ida 0x100364900) - WIDTH-ONLY
Pure tail wrapper into the indexed sup-value worker with `param_5 | 0x800, 1`; the node-number
parameter is 4 vs 8 bytes and the kernel base is `+0x5e8` -> `+0x6a8` (the +0xc0 shift).

### get_op_tinfo (ida32 0x1fab80 vs ida 0x2046f0) - WIDTH-ONLY
RB-tree lookup keyed by (ea, op index) in the operand-type map. Node fields: key ea at +0x20
(read as `uint` vs `ulonglong`), op index at +0x24 vs +0x28 (int in both), value tinfo_t at
+0x28 vs +0x30 (`copy_tinfo_t(param_1, plVar6 + 5)` vs `+ 6`). The 0x8-byte key and value shift
is exactly the address-width change; the comparison logic (unsigned ea, signed op index, tree
descent with sentinel byte +0x19, `plVar6 == plVar2` empty test, return 0/1) is identical.
Only other change: kernel base `+0x5a8` -> `+0x668` and the inner `+0x638` -> `+0x6f8`.
