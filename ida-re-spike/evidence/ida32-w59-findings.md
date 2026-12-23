# ida32-w59 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w59 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w59/ghidra` (`ida32w59`), one import each of `ida32.dll` and `ida.dll` with
`-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w59/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w59/work/diffs/` (driver `work/diff_pairs.py`, results `work/diff-results.json`).
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base `0x100000000`.

Selection: I intersected the 1,896 names in `ida32-dll-exports.txt` with the ida.dll twins that have
`dll-decomp` evidence (1,929 recorded files -> 1,218 candidates), then removed every name mentioned as
an exact token in any of the 63 `ida32*finding*.md` files (the already-compared list, 579 exports),
every name whose recorded twin address is cited in those files (ICF-alias guard), and every name
appearing within 400 characters of an `ida32` mention in the report (23 of the candidates). All
eight chosen names are clear of the 491-export compared list; none is in the six-export
logic-differing set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name).

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments
(`/* 0x... size name */`), `(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000,
canonical masks/sentinels kept), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`,
`lRam`, ...) and `Stack`/`Var` local-name suffixes. `raw` = changed lines of the un-normalized
decompiles (unified diff), `diffA` = changed lines after address normalization, `diffW` = residual
after a second pass unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, `CONCAT`,
`& 0xffffffff`). Every diffA hunk was read by hand.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| change_storage_type | 0x100079080 | 0x10007b840 | 222 | 218 | 216 | WIDTH-ONLY |
| check_flat_jump_table | 0x10013abb0 | 0x100148120 | 747 | 313 | 303 | WIDTH-ONLY |
| append_argloc | 0x1002559b0 | 0x100260ef0 | 311 | 309 | 307 | WIDTH-ONLY |
| create_filename_cmt | 0x1002523c0 | 0x10025d8b0 | 88 | 8 | 8 | WIDTH-ONLY |
| copy_debug_event | 0x1003bd940 | 0x1003cc950 | 95 | 67 | 67 | WIDTH-ONLY |
| code_highlight_block | 0x100351460 | 0x10035ef90 | 106 | 0 | 0 | IDENTICAL |
| convert_encoding | 0x1003a3bb0 | 0x1003b2bd0 | 190 | 2 | 2 | IDENTICAL (one global address; stored constant verified equal) |
| process_archive | 0x100253390 | 0x10025e810 | 341 | 11 | 9 | WIDTH-ONLY |

Totals: 2,100 raw diff lines, 928 after address normalization, 912 after width unification.
No new logic difference. Running total: 491 + 8 = 499 unique ida32.dll core exports compared; the
six-export logic-differing set is unchanged.

Evidence: each ida.dll twin has a recorded decompile in `ida-re/evidence/dll-decomp`:
`dll_change_storage_type_10007b840.c`, `dll_check_flat_jump_table_100148120.c`,
`dll_append_argloc_100260ef0.c`, `dll_create_filename_cmt_10025d8b0.c`,
`dll_copy_debug_event_1003cc950.c`, `dll_code_highlight_block_10035ef90.c`,
`dll_convert_encoding_1003b2bd0.c`, `dll_process_archive_10025e810.c`.
Canonical cross-check: my fresh ida.dll decompiles are normalized-identical to the recorded evidence
for seven of the eight. check_flat_jump_table differs in 4 normalized lines only by symbol naming:
the evidence renders two calls as `auto_mark_range(...)`, my fresh decompile as `func_0x...(...)` with
the same arguments and the same call sites - no code difference.

## Per-function notes

### change_storage_type (ida32 0x100079080 vs ida 0x10007b840) - WIDTH-ONLY
216 residual lines, all from the address-size split: kernel core base 0x5a8 -> 0x668; rangeset/
segment fields +0x65/+0x6f -> +0x66/+0x70 (one extra qword); range vector elements 8 -> 16 bytes
(`qvector_reserve(...,8)` vs `(...,0x10)`, `CONCAT44(end,start)` vs two 64-bit stores); a 4-byte
`0xffffffff` sentinel vs an 8-byte `-1`. One hunk is more than a pure offset: ida.dll computes the
address-validity bound from `kernel[3]+0x18 == 8` (ea_size; 0x100000000 for a 32-bit database,
BADADDR for a 64-bit one) before its second `get_flags(param_2)` test, while ida32 compares
`param_2 != 0xffffffff` directly - the same `is_loaded` test fully constant-folded for the
32-bit-only build, which cannot have an 8-byte ea. The rest of the two bodies mirrors: same
0x600/0x200 flag tests, same rangeset intersect/sub/add sequence, same 0x5f8 status return, same
cleanup; the goto-shaped ida32 loop and the duplicated ida64 blocks are decompiler structuring of
the same code (ida32 inlines an insn_t zero-init that ida64 calls as a helper).

### check_flat_jump_table (ida32 0x10013abb0 vs ida 0x100148120) - WIDTH-ONLY
303 residual lines: kernel base 0x5a8 -> 0x668, stack-cookie global, +0x4f0 -> +0x538 service
slots, jump-table `param_1` fields 4-byte -> 8-byte (index 4 -> *(param_1+6), index 6 -> 10,
index 8 -> 0xe), insn_t size 0x20-array -> 0x28, and 32-bit vs 64-bit ea compares (`uVar ==
param_1[4]` vs `uVar == *(ulonglong *)(param_1+6)`). The two nontrivial hunks are width too: the
ida.dll 4th argument of the final decoder call masks the ea with `kernel[0x18]+0x10` (the database
ea mask, absent in the 32-bit build), and its loop bound is the same `i < n` rendered as a
`do/break` loop. Same 0x600/0x400 flag tests, same jpt members, same interr paths.

### append_argloc (ida32 0x1002559b0 vs ida 0x100260ef0) - WIDTH-ONLY
307 residual lines, all hunk-level reordering or width: the same type switch (cases 0/2/5/6, the
case 1 empty-member check, 3/4 low-byte cases, default interr(1099)), the same length-prefix
writer, the same case 2 type-member loop and the same 0x44c interr; `param_2[2]` 4-byte reads
become 8-byte reads (`*(longlong *)(param_2+2)`), and the two 4-byte writes at the end of the
case 5/6 paths in ida32 (value then 0) are a single 8-byte write in ida.dll. Block order differs
because the ida.dll decompiler hoisted the `is_valid` guard and merged the final returns.

### create_filename_cmt (ida32 0x1002523c0 vs ida 0x10025d8b0) - WIDTH-ONLY
8 residual lines: kernel base 0x5a8 -> 0x668, stack-cookie global, one stack slot
`undefined4` -> `undefined8`, and the cached filename pointer 0x398 -> 0x440 (wider members ahead
of it). Same `get_encoding_name`/qsnprintf/comment-store sequence.

### copy_debug_event (ida32 0x1003bd940 vs ida 0x1003cc950) - WIDTH-ONLY
67 residual lines: every field index of `debug_event_t` shifts (code at [4] -> [5], [5] -> [6],
[7] -> [8], [9] -> [10], [0xb] -> [0xc], [0xd] -> [0x10]) because the ea-sized members double;
8-byte field copies in ida32 become 16-byte multiword copies in ida.dll in the case-5 path. Same
`set_debug_event_code` dispatch, same 0x902 bitmask test, same interr codes 0xcdf/0xce1/0xce2/0xce3.

### code_highlight_block (ida32 0x100351460 vs ida 0x10035ef90) - IDENTICAL
0 changed lines after address normalization (106 raw lines are callee/global addresses, plate
comments and data references). 381 lines each.

### convert_encoding (ida32 0x1003a3bb0 vs ida 0x1003b2bd0) - IDENTICAL
348 lines each; the only normalized change is one 2-byte constant load: `_UNK_1019b0520` in
ida32 vs `_UNK_1019c90a0` in ida.dll. DumpQwords on both programs shows the qword at those
addresses is 0x80c0 in both images, so the stored value is identical; only the data address moved.

### process_archive (ida32 0x100253390 vs ida 0x10025e810) - WIDTH-ONLY
9 residual lines: stack-cookie global, one stack slot `uint` -> `ulonglong`, and one
`(uint)` cast / `(ulonglong)` extension pair around an idcv element index. Same archive walk,
same callbacks and error paths.
