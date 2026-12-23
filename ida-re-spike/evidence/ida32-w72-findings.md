# ida32-w72 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w72 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w72/ghidra` (`ida32w72`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w72/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w72/work/diffs/` (driver `work/diff_pairs.py`, results
`work/diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection

`work/pick_candidates.py` checked every one of the 1,896 names in `ida32-dll-exports.txt`
against whole-token mentions in all `*findings.md` files under `ida-re/evidence`
(the same deliberately conservative over-approximation of the compared union used by the
earlier ida32 rounds) and required an ida.dll evidence file `dll_<name>_<addr>.c` in
`dll-decomp`: 873 candidates. Each of the eight below has **zero whole-token mentions** in
every findings file (`work/verify_not_compared.py`: findings_hits=0), is not one of the
seven known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and
exists in `ida32-dll-exports.txt` with an ida.dll evidence file. Their only report mentions
were checked individually and are all ida.dll-family coverage lists (F60/F113/F246 groups),
never an ida32 comparison:

- apply_idasgn_to - line 2149 `0x1002299a0` (F113 FLIRT group)
- choose_named_type - line 2260 `0x100270a50` (F60 TIL helpers)
- compact_til - line 2297 `0x100284cb0` (F60 TIL compaction)
- del_numbered_type - line 2375 `0x100284f00` (F60)
- deref_ptr - line 2408 `0x100270b80`
- get_struct_operand - line 2713 (type-detail accessor group)
- get_tid_name - line 2713 (same group)
- netnode_hashval_long - line 2956 `0x100364270` (F246 hash getters)

No ida32-side evidence file existed for any of them before this round.

## Method

Normalization: strip `// requested/resolved` headers; drop Ghidra plate comments;
neutralize `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000),
address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, `lRam`,
`Stack`, `Var`, ...) and stack-temporary renames. Numbers, struct offsets and C types are
kept so width/layout differences stay visible. `raw` = changed lines (both sides) of the
un-normalized unified diff; `diffA` = after address normalization; `diffW` = residual
after a second pass unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`,
32/64-bit shift masks and qword/dword memory ops).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| apply_idasgn_to | 0x10021e590 | 0x1002299a0 | 48 | 28 | 26 | WIDTH-ONLY |
| choose_named_type | 0x100264f30 | 0x100270a50 | 4 | 4 | 4 | WIDTH-ONLY (effectively identical) |
| compact_til | 0x1002790a0 | 0x100284cb0 | 10 | 4 | 4 | WIDTH-ONLY (effectively identical) |
| del_numbered_type | 0x1002792f0 | 0x100284f00 | 34 | 24 | 24 | WIDTH-ONLY |
| get_struct_operand | 0x100094a30 | 0x1000978d0 | 12 | 12 | 10 | WIDTH-ONLY (struct layout shift) |
| get_tid_name | 0x1001f6d50 | 0x1002004c0 | 132 | 132 | 132 | WIDTH-ONLY |
| netnode_hashval_long | 0x100356740 | 0x100364270 | 22 | 22 | 22 | WIDTH-ONLY (ida64-only 32-bit-value branch) |
| deref_ptr | 0x100265060 | 0x100270b80 | 79 | 79 | 77 | WIDTH-ONLY (default-arg materialization) |

Totals: 341 raw diff lines, 305 after address normalization, 299 after width
unification. All eight are width-only; **no new logic difference** was found. The
logic-differing set stays at seven.

## Per-function notes

### apply_idasgn_to (ida32 0x10021e590 vs ida 0x1002299a0) - WIDTH-ONLY
Identical FLIRT signature-application body: same kernel lookup (`+0x5a8` vs `+0x668`), same
signature-table base (`+0x610` vs `+0x6d0`), same two match attempts against the
`+0x30/+0x38` and `+0x48/+0x50` string pairs, same `FUN(&name, ea)` name resolution, same
`error("...")` on failure, same loader lookup, same `set_loader(...)`-style callback store at
`+0x58`, same slot choice `1 - iVar11` / `(slot0 != 0)`, same `free_idasgn` + slot store at
`+0x20 + i*8`, same per-signature record `(i+2)*0x18`, same strdup and same final
`FUN(plVar2, lVar6, ea, flag)`. Only differences: kernel/sub-object offsets, call targets,
code-label addresses, and `param_2` EA `undefined4` vs `undefined8`. Table layout
(8-byte pointer slots, 0x18-byte records) is unchanged.

### choose_named_type (ida32 0x100264f30 vs ida 0x100270a50) - WIDTH-ONLY (effectively identical)
One-line forwarder: `FUN(*(kernel + 0x5a8/0x668), param_1..param_5)`. Only the kernel slot
and the handle load width differ.

### compact_til (ida32 0x1002790a0 vs ida 0x100284cb0) - WIDTH-ONLY (effectively identical)
Same `param_1 == 0` default to `*(kernel_sub + 8)` (kernel `+0x5a8` vs `+0x668`), then the
same calls on `param_1 + 0x38` and `param_1 + 0x40`. Only the kernel slot differs.

### del_numbered_type (ida32 0x1002792f0 vs ida 0x100284f00) - WIDTH-ONLY
Same til-object walk: same `0x7ffffffe` sentinel, same `+0x20` record array, `+0x0c` count,
`+0x28` second array, same `qvector_reserve` growth and insertion at `lVar6`, same
`FUN(record + 1, 0)` lookup and same final `FUN(*puVar4, 2, ...)` commit. Differences are
kernel slot, call targets, code-label addresses and stack-slot names only.

### get_struct_operand (ida32 0x100094a30 vs ida 0x1000978d0) - WIDTH-ONLY (struct layout shift)
Same single struct fetch `*(*(kernel + 0x5a8/0x668) + 0x5d8/0x698)`, same field writes:
`+0x20` (8-byte) = operand buffer, `+0x18` = 0, `+0x1c` = param_5, then an EA-sized field
zeroed at `+0x2c` vs `+0x30`; same `generate_disasm_line(0, buf, 0)`; same two EA reads at
`+0x2c/+0x30` vs `+0x30/+0x38`; same restore `+0x1c = 0xfffffffb`, `+0x20 = 0`; same
`+0x18 == 0` failure and `+0x28 + 1` result. The 4/8-byte out-param and field offsets are
the EA-width layout shift (both trailing fields are EAs: +4 then +8 cumulative).

### get_tid_name (ida32 0x1001f6d50 vs ida 0x1002004c0) - WIDTH-ONLY
Same tid-range query `FUN(handle, 0x1a, &range, 8 vs 0x10)` - the inf value pair is two
EA-sized values (4+4 vs 8+8 bytes) - same range test, same `FUN(handle, param_2)` ordinal
lookup, same `FUN(&ord, *handle, &name_vec)` btree-name lookup, same `"..."`-prefix
(`strncmp(name, ..., 3)`) handling, same qvector build of `name + 3` (`qvector_reserve`,
memcpy, NUL), same 3-field vector swap with the caller's vector and same free, same return
1/0 and same final free of the name vector. All other diff lines are variable/stack-slot
renames and call-target addresses.

### netnode_hashval_long (ida32 0x100356740 vs ida 0x100364270) - WIDTH-ONLY (ida64-only 32-bit-value branch)
Same guard `(num != -1 && idx != 0)`, same hash-setter call, same btree lookup with the key
buffer inside the netnode object (`+0x2d` vs `+0x35`), same `entry = *puVar2 + entry + 2` and
same 0 on miss. Two differences, both 32/64-value related:
- ida64 picks the lookup object as `plVar1[1] ? plVar1[1] : *plVar1`; ida32 always uses
  `*plVar1` (the 64-bit netnode object carries a second pointer that the 32-bit one does
  not need);
- ida64 has an extra `if ((*(byte *)(obj + 0x1760) & 2) == 0) return qword; else return
  (uint)dword;` while ida32 always returns the 32-bit value. The two ida64 branches read the
  same stored field, differing only in 8- vs 4-byte read - the same 32-bit-value
  compatibility class as the `max_ea` guards (create_align, delete_all_xrefs_from), reached
  only when the 64-bit engine opens a 32-bit database. The 32-bit engine's domain is always
  4-byte, so no source-level behavior difference.

### deref_ptr (ida32 0x100265060 vs ida 0x100270b80) - WIDTH-ONLY (default-arg materialization)
Same algorithm: property test (`get_tinfo_property(*param_2, 2) & 0xf) == 10` = pointer),
same `getinf(0x3a)` address-size switch (1/2/3 -> offsets 1/2/4 and sizes 2/4/6), same
`getinf(0x3b)` 16-bit check with the early `*param_1 = FUN(*param_1); return 1;`, same
`0x30`-mask branches setting `bVar9`, same `FUN(&ea, *param_1, delta)` read, same optional
second `FUN(&sel, ea + delta, size - delta)` and `sel2para`-based `para*0x10 + ea`
combination, same `*param_3 = BADADDR` (`0xffffffff` vs `0xffffffffffffffff`). Differences:
EA/pointer widths (`int *` vs `longlong *`), stack layout, and the `get_tinfo_property`
call showing 5 arguments in ida32 but 2 in ida64 - the extra arguments are defaulted
parameters that the 32-bit build materializes in registers and the 64-bit build does not
(the property getter's observable result is the same low-nibble test in both). The dead
`uStackX_20 = 1` store in ida64 is a decompiler artifact of that elided argument setup.

## Evidence summary
- Decompiles: `zerg-work/ida32-w72/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the ones encoded in
  the `dll-decomp` evidence file names.
- Provenance: `work/diff_pairs.py` compares each ida.dll decompile with its recorded
  `dll-decomp` evidence file after dropping the 3-line header - all eight byte-identical.
- Selection logs: `work/pick_candidates.py`, `work/verify_not_compared.py`,
  `work/candidates.txt`; diff driver `work/diff_pairs.py`, `work/diff-results.json`,
  per-pair diffs in `work/diffs/`.
