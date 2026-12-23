# ida32-w63 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w63 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w63/ghidra` (`ida32w63`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w63/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w63/work/diffs/` (driver `work/diff_pairs.py`, results in the console and
`work/diff-results.json`). Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`,
image base `0x100000000` in this project (the same convention as the report).

Selection: took the 1,896 names in `ida32-dll-exports.txt`, kept those with a named ida.dll
evidence file in `dll-decomp`, and removed every name appearing as a whole token in any
`ida32*` findings file in `ida-re/evidence` (the conservative already-compared list, 623 names
detected, wider than the 523 counted comparisons). Each of the eight chosen names was then
re-verified against the report: `get_loader_name_from_dll`, `netnode_lower_bound_idx8`,
`get_first_fcref_from`, `get_next_fchunk`, `get_vftable_ea`, `set_header_path`, `get_stroff0`
and `parse_decls_with_parser_ext` have no ida32 comparison section (their only report mentions
are ida.dll-only documentation, e.g. `netnode_lower_bound_idx8` in F246, `get_loader_name_from_dll`
in F20), and none is one of `init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000,
canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of the
un-normalized decompiles (unified diff), `diffA` = changed lines after address normalization,
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, 32/64-bit shift masks). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| netnode_lower_bound_idx8 | 0x1003567a0 | 0x1003642d0 | 130 | 130 | 128 | WIDTH-ONLY |
| set_header_path | 0x10034f150 | 0x10035cc10 | 30 | 14 | 14 | WIDTH-ONLY |
| get_stroff0 | 0x10007a230 | 0x10007cb20 | 108 | 38 | 30 | WIDTH-ONLY |
| get_vftable_ea | 0x10017d600 | 0x100184b80 | 43 | 37 | 37 | WIDTH-ONLY |
| parse_decls_with_parser_ext | 0x1002a8870 | 0x1002b43f0 | 6 | 4 | 4 | WIDTH-ONLY |
| get_loader_name_from_dll | 0x100253040 | 0x10025e4d0 | 15 | 11 | 11 | LOGIC DIFFERENT |
| get_next_fchunk | 0x100218e60 | 0x100223f70 | 12 | 12 | 10 | WIDTH-ONLY |
| get_first_fcref_from | 0x1000b1a60 | 0x1000b4dd0 | 22 | 22 | 20 | WIDTH-ONLY |

Totals: 366 raw diff lines, 268 after address normalization, 254 after width unification.
Seven of the eight are width-only; `get_loader_name_from_dll` carries the same genuine
trailing-"32" name-normalization branch already documented for `get_loader_name` (F404/F407)
and `get_idp_name` (F476) - it is the seventh export with a real logic difference. Running
total: 523 + 8 = 531 unique ida32.dll exports directly compared.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_netnode_lower_bound_idx8_1003642d0.c`, `dll_set_header_path_10035cc10.c`,
`dll_get_stroff0_10007cb20.c`, `dll_get_vftable_ea_100184b80.c`,
`dll_parse_decls_with_parser_ext_1002b43f0.c`, `dll_get_loader_name_from_dll_10025e4d0.c`,
`dll_get_next_fchunk_100223f70.c`, `dll_get_first_fcref_from_1000b4dd0.c`.
Provenance check (`work/provenance_check.py`): all eight fresh ida.dll decompiles are
normalized-identical to the recorded evidence (0 changed lines each).

## Per-function notes

### netnode_lower_bound_idx8 (ida32 0x1003567a0 vs ida 0x1003642d0) - WIDTH-ONLY
128 residual lines, the same width phenomenon already adjudicated for its sibling
`netnode_lower_bound` in F340: ida32 hardcodes the key length 10 (= 4*2+2), while ida.dll tests
`bVar1*2+2` where `bVar1` is the node-number width read from the netnode state; ida32 always
stores/reads a byte-swapped 4-byte node number, ida64 has a wide/narrow branch (bit 1 of a flag
at +0x1760) that reads an 8- or 4-byte node number and calls the 64-bit conversion helper for the
narrow case. Kernel slot +0x5e8 -> +0x6a8 (+0xc0); request header at +0x2d/+0x30/+0x34 vs
+0x35/+0x38/+0x3c (netnode_t grew by 8); BADADDR 0xffffffff vs 0xffffffffffffffff. No control-flow
or constant change beyond the width-driven wide/narrow branch.

### set_header_path (ida32 0x10034f150 vs ida 0x10035cc10) - WIDTH-ONLY
14 residual lines: three relocated globals (the init function pointer and the header-path mutex)
and two internal code labels; the entire path-parsing/tokenizing body is textually identical.

### get_stroff0 (ida32 0x10007a230 vs ida 0x10007cb20) - WIDTH-ONLY
30 residual lines. EA/pointer parameters are 4 vs 8 bytes, the two 8-byte stack slots become one
16-byte structure (`FUN(...,8)` vs `FUN(...,0x10)`) whose two 32-bit halves are compared as full
64-bit fields in ida64, and the output pointers are `undefined4*` vs `undefined8*`. Kernel slot
+0x5a8 -> +0x668. Same `get_udm_by_tid` call, same `& 0xf == 0xb` predicate, same final helper.

### get_vftable_ea (ida32 0x10017d600 vs ida 0x100184b80) - WIDTH-ONLY
37 residual lines. Return value is an EA (undefined4 vs ulonglong), the node number read from
the vftable global is 4 vs 8 bytes, kernel slots +0x660/+0x5e8 -> +0x720/+0x6a8 (+0xc0), and the
netnode value read repeats the same wide/narrow pattern as the netnode accessors: ida32 reads a
dword at +2, ida64 selects an 8-byte or 4-byte read from bit 1 of the flag at +0x1760.

### parse_decls_with_parser_ext (ida32 0x1002a8870 vs ida 0x1002b43f0) - WIDTH-ONLY
4 residual lines: one kernel global (+0x680 vs +0x740) and the plate comment. 1,275 vs 1,276
instructions, identical body.

### get_loader_name_from_dll (ida32 0x100253040 vs ida 0x10025e4d0) - LOGIC DIFFERENT
11 residual lines. Both builds truncate the DLL name at the last dot when the extlang lookup
fails, but ida32 additionally strips a trailing "32": it checks `dot > name+2 && dot[-2]=='3' &&
dot[-1]=='2'` and then writes `dot[-2] = 0`, so a base name like `pe32` becomes `pe`. ida.dll only
writes `*dot = 0`. Confirmed in raw assembly: ida32 has `CMP byte ptr [RBX + -0x2],0x33` and
`CMP byte ptr [RBX + -0x1],0x32` at 0x1002530b5/0x1002530bb; the ida.dll body has no such
compares. This is the same 32-bit name-normalization design difference already recorded for
`get_loader_name` (F404/F407) and `get_idp_name` (F476), not a width effect.

### get_next_fchunk (ida32 0x100218e60 vs ida 0x100223f70) - WIDTH-ONLY
10 residual lines: EA parameter 4 vs 8 bytes, kernel slot +0x5a8 -> +0x668, function container
+0x538 -> +0x588 and chunk tree +0x550 -> +0x5a8 (pointer fields grew); the chunk-walk body is
otherwise identical.

### get_first_fcref_from (ida32 0x1000b1a60 vs ida 0x1000b4dd0) - WIDTH-ONLY
20 residual lines: EA input/output 4 vs 8 bytes (int vs longlong), stack slots 4+1 vs 8+1, kernel
slot +0x5a8 -> +0x668 and the inner xref field +0x6d8 -> +0x730 (+0x58, pointer-sized member).
Same call, same -1 sentinel, same store.
