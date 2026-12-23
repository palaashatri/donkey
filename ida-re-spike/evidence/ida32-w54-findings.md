# ida32-w54 findings: eight ida32.dll vs ida.dll export comparisons

Worker: ida32-w54 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w54/ghidra` (`ida32w54`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w54/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w54/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`),
adjudication helpers in `out/ida32-extra` / `out/ida64-extra`.

Selection: each name was checked as an exact token against every `ida32*findings.md` file and the
report's ida32 entries before being chosen - none was previously compared (the 451-export compared
list). Each ida.dll twin has an evidence file in `dll-decomp` (listed per row below). Report
mentions of these names are all ida.dll-side coverage entries (e.g. `netnode_hashlast` in F246,
`netnode_qhashfirst` in F247, `netnode_valstr` in F77, `get_eah` in the F38 plugin-chain prose),
never an ida32 comparison.

Normalization: strip `// requested/resolved` headers; replace address-like hex tokens,
`FUN_*`/`func_0x*`/`code_r0x*`, data symbols (`lRam*`, `DAT_*`, ...) and stack/local name
suffixes. `diffA` = changed lines after address normalization; `diffW` = residual after a second
pass that also unifies scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, `CONCAT44`,
`& 0xffffffff`). Every residual hunk was read by hand.

| export | ida32.dll | ida.dll | diffA | diffW | verdict |
|---|---|---|---|---|---|
| netnode_hashlast | 0x1003565d0 | 0x100364100 | 6 | 4 | WIDTH-ONLY |
| netnode_qhashfirst | 0x100356850 | 0x100364380 | 124 | 124 | WIDTH-ONLY (64-bit node-number branch only in ida64) |
| netnode_valstr | 0x100356e30 | 0x100364970 | 70 | 68 | WIDTH-ONLY (same branch pattern) |
| rangeset_t_swap | 0x1003b6910 | 0x1003c5a10 | 160 | 154 | WIDTH-ONLY |
| get_eah | 0x10009c2f0 | 0x10009f480 | 4 | 4 | WIDTH-ONLY (data offset only) |
| get_idasgn_desc | 0x10021e8d0 | 0x100229b20 | 12 | 12 | WIDTH-ONLY |
| parse_json | 0x1003557b0 | 0x1003632e0 | 6 | 4 | WIDTH-ONLY |
| qgetline | 0x1003aca70 | 0x1003bba90 | 2 | 2 | IDENTICAL |

Running total: 451 + 8 = 459 unique ida32.dll core exports compared by this worker's count. None
of the eight differs logically; the six-export logic-differing set (init_database, save_database,
get_loader_name, init_plugins, set_processor_type, get_idp_name) is unchanged.

Canonical cross-check: my fresh ida.dll decompiles are byte-identical (body) to the canonical
`dll-decomp` evidence for 5/8 (`netnode_hashlast`, `netnode_qhashfirst`, `netnode_valstr`,
`get_eah`, `get_idasgn_desc`). The other three differ only by callee rendering, because
`-noanalysis` leaves callees unnamed: `qfree` (`rangeset_t_swap`, `qgetline`),
`lex_set_options` and `get_qerrno` (`parse_json`). No structural difference.

## Per-function notes

### netnode_hashlast (ida32 0x1003565d0 vs ida 0x100364100) - WIDTH-ONLY
Pure tail wrapper: `FUNC(*(undefined8 *)(DATA + 0x5e8), node, buf, len, param_4)` vs
`DATA + 0x6a8` - the same netnode kernel slot with the recurring +0xc0 shift. Only other change:
the node-number parameter is `undefined4` (ida32 ABI) vs `undefined8`.

### netnode_qhashfirst (ida32 0x100356850 vs ida 0x100364380) - WIDTH-ONLY
ida32 inlines the whole hash-entry probe (tag length 6, u32 key at tag+3, tag char at tag+7,
byte-swapped 32-bit node number, value copy via FUN_100358280 / FUN_100358340). ida64 keeps a
general worker FUN_100370950 that first checks the netnode's altval index (`plVar1[1]`):
non-zero -> tag length 10 with `swap64(node)` (0x1003b3bd0 = swap64), zero -> the 6-byte/32-bit
path with the same byte swap. This branch cannot exist in the 32-bit ABI, where the node number
parameter is `uint`. I decompiled the callees to prove the rest is the same algorithm:
FUN_100370950's value-copy calls FUN_100366ab0 / FUN_100366b70 are line-for-line the ida32
FUN_100358280 / FUN_100358340 (same interr(0x4c9) guard, same vector reserve, same swap-in), and
the entry checks (tag char, key compare, length = u16 taglen - header) are the 32-bit
specialization of the same code. Kernel slot +0x5e8 vs +0x6a8.

### netnode_valstr (ida32 0x100356e30 vs ida 0x100364970) - WIDTH-ONLY
Same pattern as netnode_qhashfirst: ida32 unconditionally writes tag length 6 and the
byte-swapped 32-bit node number, ida64 has the `plVar2[1] == 0` branch (tag 10 + swap64 vs
tag 6 + u32 swap). After that branch both bodies are the same value-string copy:
`interr(0x4c9)`/`swi(3)` guard, `min(param_3-1, taglen)` loop, NUL terminate, return
`uVar-1` when the copied byte was NUL. Kernel slot +0x5e8 vs +0x6a8.

### rangeset_t_swap (ida32 0x1003b6910 vs ida 0x1003c5a10) - WIDTH-ONLY
Same five phases in both: `must_journal()` gate, temp vector built from `param_1`
(rangevec element 0xc vs 0x18 - exactly 2x, three address-sized fields - and input range_t
stride 8 vs 0x10), journal-on merge loop with the same `(&elem < vec) || (vec + n*size <= &elem)`
containment test, the same `qvector_reserve(...,0x1,0xc/0x18)` + element copy + `qfree`, and the
final field-by-field swap of param_1/param_2. The ida32 copy is one qword + one dword per
element, ida64 four dwords + one qword - the same 3 address-sized fields at 4 vs 8 bytes.
No branch exists in one build only.

### get_eah (ida32 0x10009c2f0 vs ida 0x10009f480) - WIDTH-ONLY
Two-line getter: `return lRam... + 0x508` vs `+ 0x5b0`. Same shape (address of a field of the
kernel database global); the offset change is struct layout (address-sized fields before it),
not logic.

### get_idasgn_desc (ida32 0x10021e8d0 vs ida 0x100229b20) - WIDTH-ONLY
Signature descriptor reader. Kernel slot +0x5a8 -> +0x668; the embedded netnode is
`(char*)puVar1 + 0x804` vs `puVar1 + 0x119` (0x8c8 bytes - same struct, wider fields); the
`0xffffffff`/`0xfffffffe` key sentinels become `0xffffffffffffffff`/`...fe`; `param_3` is cast to
`longlong` at the call. Both bodies: optional desc read with the same failure cleanup
(zero [1], qfree, zero [0] and [2]), `max` query, same `param_3 < max` guard, same
`0xffffffff` failure return. Callee addresses differ only.

### parse_json (ida32 0x1003557b0 vs ida 0x1003632e0) - WIDTH-ONLY
All locals shift by one 8-byte slot because `jvalue_t` is 0x38 in ida32 vs 0x40 in ida64 (one
address-sized union member wider); the cleanup loop stride is `+0x38` vs `+0x40`. The switch
(cases 0-7, 2/3/4 cleanup, default), the lexer save/restore (`lex_set_options(param_2,0)` then
`|0x10` then restore), `jvalue_t_copy`, the error path via `get_qerrno`, and every call are the
same. Residual diffW is only the function comment line and the 0x38/0x40 stride.

### qgetline (ida32 0x1003aca70 vs ida 0x1003bba90) - IDENTICAL
Only the function comment line (`0x3aca70 1377` vs `0x3bba90 1378`) differs; all code labels
are the same after label normalization (diff is 2 lines = that comment). Same `fgets`/`qstrlen`
loop, same buffer growth and `-1` failure return.
