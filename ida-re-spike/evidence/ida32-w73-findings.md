# ida32-w73 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w73 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w73/ghidra` (`ida32w73`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w73/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w73/work/diffs/` (driver `work/diff_pairs.py`, results
`work/diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project
(same convention as the report).

## Selection

`work/pick_candidates.py` checked every one of the 1,896 names in `ida32-dll-exports.txt`
against whole-token mentions in all `*findings*.md` files under `ida-re/evidence` (the same
deliberately conservative over-approximation of the compared union used by earlier ida32
rounds) and required an ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`:
863 candidates remained. Each of the eight below has **zero whole-token mentions** in
every findings file, is not one of the seven known logic-differing exports
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`), and exists in `ida32-dll-exports.txt` with an
ida.dll evidence file. Their only report mentions were checked individually and are all
ida.dll-family coverage lists (F60/F113/F246-style groups, e.g. `get_tinfo_attrs` line 2713,
`dbg_appcall` line 2339, `dirtree_rename` line 2439, `gen_exe_file` line 2641,
`merge_handler_ctr` lines 1050-1102 ida.dll analysis) - never an ida32 comparison.

## Method

Normalization (same rules as the earlier rounds): strip `// requested/resolved` headers;
drop Ghidra plate comments; neutralize `(ram,0x...)` warning addresses, VA-like hex tokens
(value >= 0x100000000), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `uRam`, `lRam`, `Stack`, `Var`, ...) and stack-temporary renames. Numbers, struct
offsets and C types are kept so width/layout differences stay visible. `raw` = changed lines
(both sides) of the un-normalized unified diff; `diffA` = after address normalization;
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, 32/64-bit shift masks and qword/dword memory ops).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| merge_handler_ctr | 0x10012b350 | 0x100131bd0 | 158 | 0 | 0 | WIDTH-ONLY (fully identical after address normalization) |
| get_tinfo_attrs | 0x1000de110 | 0x1000e1d30 | 64 | 4 | 4 | WIDTH-ONLY |
| guess_func_cc | 0x100283480 | 0x10028f160 | 257 | 175 | 173 | WIDTH-ONLY |
| set_func_name_if_jumpfunc | 0x100219300 | 0x1002243d0 | 313 | 279 | 273 | WIDTH-ONLY (64-bit max_ea guard) |
| delete_wrong_frame_info | 0x10024ba50 | 0x100256a90 | 657 | 555 | 551 | WIDTH-ONLY |
| dbg_appcall | 0x100237950 | 0x100242d80 | 2606 | 2404 | 2442 | WIDTH-ONLY |
| gen_exe_file | 0x100252570 | 0x10025da60 | 370 | 318 | 318 | WIDTH-ONLY (helper outlined in ida.dll) |
| dirtree_rename | 0x10032e740 | 0x10033c0a0 | 243 | 216 | 216 | WIDTH-ONLY |

Totals: 4,668 raw diff lines, 3,951 after address normalization, 3,977 after width
unification. All eight are width-only; **no new logic difference** was found. The
logic-differing set stays at seven.

Provenance of the ida.dll side: five decompiles are byte-identical to their recorded
`dll-decomp` evidence file (after the 3-line header): merge_handler_ctr, get_tinfo_attrs,
delete_wrong_frame_info, gen_exe_file, dirtree_rename. The other three are identical modulo
resolved callee symbol names: in my -noanalysis project internal calls print as
`func_0x<addr>` where the evidence project (fully analyzed) prints the FID-resolved name;
each such address matches the named function's evidence file
(e.g. `func_0x000100260f20` = `dll_copy_argloc_100260f20.c`,
`func_0x000100363dd0` = `dll_netnode_altval_100363dd0.c`,
`func_0x000100204790` = `dll_get_tinfo_100204790.c`). No body statement differs.

## Per-function notes

### merge_handler_ctr (ida32 0x10012b350 vs ida 0x100131bd0) - WIDTH-ONLY, 0 normalized lines
All 158 naive diff lines are global-data addresses: the merge-handler registry
`0x101fdddf0` vs `0x101fc2f00`, its size counter `0x101fdde84` vs `0x101fc2f90`, and the lazy
dirtree singleton `0x101fddcd0`/`0x101fddcd8` vs `0x101fc2de0`/`0x101fc2de8`. Same
`create_dirtree` path, same `+0x28 == -1` id assignment, same 8-byte vector element stride
(`>> 3`), same `qvector_reserve(..., 8)` and same `+0x78` back-pointer store.

### get_tinfo_attrs (ida32 0x1000de110 vs ida 0x1000e1d30) - WIDTH-ONLY
4 lines: kernel global `+0x5a8` vs `+0x668`, and attribute-container slot
`puVar4[200]` vs `puVar4[0xe0]` - 0xc8 vs 0xe0 elements of 8 bytes, i.e. the same field
shifted by the known 0xc0 kernel-struct delta. Same `param_1 < 0x100` early-out.

### guess_func_cc (ida32 0x100283480 vs ida 0x10028f160) - WIDTH-ONLY
Same structure: same `param_1[9] == 0 && (*(byte *)(param_1 + 3) & 1) == 0` gate, same
0x50-byte record walk (`lVar16 = lVar16 + 0x50` in both), same `*piVar == 2` / `== 1`
branching, same 6-field element check, same cc-decision ladder (0x10/0x30/0x40/0x50/0x70/
0x80/0xd0/0xe0/0xf0). Differences: `int *` vs `longlong *` param (EA-sized fields at
indices 4/6/7), scalar widths (`uint` vs `ulonglong` for the alignment value), and the
align-up formula `((int)param_1[7] + (align-1)) & ~(align-1)` vs the same expression with
explicit int casts in ida64. Kernel `+0x5a8` vs `+0x668`; `getinf(0x58) < 0x398` in both.

### set_func_name_if_jumpfunc (ida32 0x100219300 vs ida 0x1002243d0) - WIDTH-ONLY
Same algorithm: lookup `0x10020c780`-style EA/name query, same flags tests
(`>> 0x1c & 1`, `>> 0xe & 1`, `>> 0x10 & 1`, `>> 0x1a & 1`, `>> 0x1b & 1`), same
`is_align_insn` path, same netnode sup-value bump (`+0x41`) and `netnode_supset`, same
`param_1[2] |= 0x40`, same `get_ea_name` calls and same `+0x80`/`+0x40` flag stores.
Differences: EA-sized `param_1` (`undefined4 *` vs `undefined8 *`), netnode number 4 vs 8
bytes, sup value 4 vs 8 bytes (`&STACK,4` vs `&lStack_1f8,8`), struct offsets `+0x570` vs
`+0x630` and `+8` vs `+0x10`, canary global, and insn_t initialization (inlined zeroing vs a
constructor call). One non-rename item is the 64-bit `max_ea` guard: ida64 sets
`uVar10 = 0x100000000` (32-bit db) or `0xffffffffffffffff` (address size 8) and tests
`uVar10 <= uVar8`, while ida32 tests the lookup result `iVar5 == -1`. Both are the same
"invalid EA" predicate in their own address domain - the same max_ea-guard class as
`get_word`/`get_forced_operand` (F436) and `plan_and_wait` (F341).

### delete_wrong_frame_info (ida32 0x10024ba50 vs ida 0x100256a90) - WIDTH-ONLY
Same frame-repair algorithm: same RB-tree bookkeeping (node alloc 0x20 vs 0x28, sentinel at
`+0x19`, payload at `+0x1c` uint vs `+0x20` ulonglong), same `func_tail_iterator_set`
/`_next` loop, same `decode_insn` + `is_stkvar` per operand, same `get_operand_aux`-style
`FUN(0x2e, ...)` with op_t stride `0x18` vs `0x28`, same udm walk with element stride
`0x80` vs `0x90` and flags field `+0x74` vs `+0x84`, same tid vector (`<< 3`), same
`get_tinfo_property(..., 0x135)` pass, same `set_tinfo_property4(&STACK,10,...)` at the
end. All other lines are stack-slot renames, inlined insn_t/argloc zeroing (ida64 calls the
constructors), and width changes.

### dbg_appcall (ida32 0x100237950 vs ida 0x100242d80) - WIDTH-ONLY
The largest pair (1,437 body lines each). Same debugger appcall machine throughout: same
`(*_callui)(0x3ec)` gate, same `getinf(0x44)` checks, same `get_tinfo_details(STACK,0xc,
...)`, same udt/vftable loops (udm stride 0x50 in both, argloc stride 0x20 in both), same
`for_all_arglocs`, same `(*_callui)(0x452/0x3f7/0x43a/0x440/0x453)` service sequence, same
error codes (0x5a/0x5b/0x5c/0x5e/0x612..0x619), same `free_debug_event` cleanup chains and
same `interr(0x44e)` traps. Every difference is one of: EA-sized parameter/scalar
(`int`/`uint` vs `longlong`/`ulonglong`, BADADDR `0xffffffff` vs `0xffffffffffffffff`),
kernel/sub-object offset shifts (`+0x1f8` vs `+0x250`, `+0xc0` deltas), struct field
offsets, stack-slot numbering, or inlined constructors vs calls.

### gen_exe_file (ida32 0x100252570 vs ida 0x10025da60) - WIDTH-ONLY (helper outlined in ida.dll)
Same EXE-generation body: `getinf(5) == 2` gate, `getinf(0x15)`/`getinf(0x16)` range,
`qfseek`/`nbits`/`qalloc`/`qfwrite` loop in 0x10000-EA chunks with the same bytes-per-address
computation, same `show_auto`, same `set_import_...`-style callback dispatch at
`lStack_160 + 0x38`, same `free_idcv`/`qvector` cleanup. Differences: getinf values are
`int` vs `longlong` and the loop count is `(int)`-tested in ida32 vs `(longlong)` in ida64
(32-bit int arithmetic vs 64-bit); BADADDR and EA widths; the canary-slot partial-store
mask artifact; and one netnode-supstr read that ida.dll outlines into the local helper
`FUN_10025c7d0` (decompiled: `netnode_check(&node,"$ ...",0,1,1)` + `netnode_qsupstr(...)`
+ error path `FUN_10004a6a0` + `swi(3)`), while ida32 inlines the same
`netnode_check`/`netnode_qsupstr` pair with the same failure path
(`FUN_100049e40` + `swi(3)`).

### dirtree_rename (ida32 0x10032e740 vs ida 0x10033c0a0) - WIDTH-ONLY
Same dirtree rename algorithm: same cursor entry (`{int,char}` vs `{longlong,char}`),
same `FUN(param_1, &cursor)` lookups, same BADADDR test (`0xffffffff` vs `-1`), same
0xc0-byte node stride, same `+0xb4` vs `+0xb8` dirty-flag set, same qstring copies, same
notify calls `FUN(0x44, ...)` carrying param_2/param_3 (kept in differently named stack
slots), same cleanup. All remaining lines are variable/stack renames.

## Cross-export notes

- The `-0xc0` kernel-global shift (`+0x5a8` -> `+0x668`, `+0x1f8` -> `+0x250`,
  `+0x570` -> `+0x630`) appears in every function that touches the engine context,
  matching all earlier ida32 rounds.
- EA-sized struct fields shrink 4 vs 8 bytes (function, segment, udm, op_t, argloc,
  cursor entries), producing the familiar field-offset and element-stride differences.
- The 64-bit-only `max_ea` guard appears once (set_func_name_if_jumpfunc), as in F341/F436.
- BADADDR is `0xffffffff` in ida32 vs `0xffffffffffffffff` in ida.dll throughout.
- Error/trap paths (`interr`, `swi(3)`, `under_debugger`) are identical in both builds.

## Evidence summary
- Decompiles: `zerg-work/ida32-w73/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the ones encoded in
  the `dll-decomp` evidence file names.
- Diffs: `zerg-work/ida32-w73/work/diffs/<name>.diff` (normalized), `<name>.raw.diff`,
  `<name>.width.diff`; selection `work/candidates.txt`; summary `work/diff-results.json`.
- No shared project, report or board file was modified.

[done] eight exports (merge_handler_ctr, get_tinfo_attrs, guess_func_cc, set_func_name_if_jumpfunc, delete_wrong_frame_info, dbg_appcall, gen_exe_file, dirtree_rename) compared: all width-only, 4,668 raw / 3,951 normalized diff lines, no logic difference
