# ida32-w43: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w43 (swarm worker under the coordinator). Scope: eight core exports not compared in
any earlier round: `perform_redo`, `register_undo_handler`, `get_numbered_type_name`,
`del_named_type`, `set_type_alias`, `get_fchunk_num`, `func_tail_iterator_set`,
`netnode_supstr`.

Selection was verified before use: each name is present in `ida32-dll-exports.txt`, each has an
exact-name ida.dll evidence file in `dll-decomp/`, and none appears in any `ida32-*findings.md`,
any `ida-w*-findings.md`, or any ida32 comparison F-entry of the report (checked against the full
compared set of 365 unique exports, including the coordinator-only rounds F42/F124/F132/F140/F177/
F332/F372/F381/F384/F385).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w43\proj\ida32w43`, ONE import
   each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, 8 GB heap via `MAXMEM=8G`, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize.py`, same rules as earlier rounds: `0x1XXXXXXXX` image
   addresses, metadata-comment addresses, `FUN/LAB/UNK/SUB/thunk_` names, `code_r0x...`,
   `func_0x...`, `_?DAT_...`, `*Ram...`, `xRam...`, `param_N`, `local_...`, `*Stack_...` ->
   placeholders; whitespace collapsed per line, empty lines dropped, line structure kept).
   "Diff lines" = +/- lines excluding diff headers, from `diffpair.py`.
4. Provenance: 7 of the 8 fresh ida.dll decompilations are byte-identical after normalization to
   the stored `dll-decomp` evidence files; `set_type_alias` differs by one line only
   (`FUNC_ADDR(0)` unresolved in the fresh import vs `qfree(0)` in the stored file) - same target,
   no semantic difference.
5. Auxiliary callee decompiles (same project, `aux32/`/`aux64/`) adjudicate the largest diff:
   the three callee pairs of `func_tail_iterator_set`.

## Summary

| export | ida32.dll address | ida.dll address | non-empty lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `perform_redo` | `0x100108c50` | `0x10010ed30` | 114 / 114 | 4 | width only |
| `register_undo_handler` | `0x100108c90` | `0x10010ed70` | 75 / 75 | 4 | width only |
| `get_numbered_type_name` | `0x100279ab0` | `0x1002856c0` | 18 / 18 | 4 | width only |
| `del_named_type` | `0x100279210` | `0x100284e20` | 29 / 29 | 4 | width only |
| `set_type_alias` | `0x100279fe0` | `0x100285bf0` | 109 / 109 | 4 | width only |
| `get_fchunk_num` | `0x100218ba0` | `0x100223c80` | 18 / 18 | 20 | width only |
| `func_tail_iterator_set` | `0x1002189b0` | `0x100223a90` | 47 / 57 | 54 | width only |
| `netnode_supstr` | `0x100356d00` | `0x100364840` | 8 / 8 | 6 | width only |

No export shows a logic difference (100 normalized diff lines total). Running total: 373
ida32.dll exports compared across all rounds; the logic-differing set is still six
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`).

Every pair also carries the same metadata-comment instruction-count delta (+1 in the 64-bit
build), listed once per function below rather than repeated as a logic change.

## Per-function evidence

### perform_redo (ida32 0x100108c50, ida.dll 0x10010ed30) - 4 diff lines
- Kernel context global `+0x658` vs `+0x718` (the known `-0xc0` shift), read once at entry and
  used for the undo-journal object.
- Metadata comment instruction count 1291 vs 1292.
- Body otherwise identical: same calls (`FUN(*puVar4)`, the `unpack_dd`/`unpack_ds` sequence,
  `interr(0x68d)`/`interr(0x6df)` traps), same branch structure, same `CONCAT71` return.

### register_undo_handler (ida32 0x100108c90, ida.dll 0x10010ed70) - 4 diff lines
- Kernel context global `+0x658` vs `+0x718`; handler vector at `+0x30` from that object in both.
- Instruction count 1549 vs 1550.

### get_numbered_type_name (ida32 0x100279ab0, ida.dll 0x1002856c0) - 4 diff lines
- Kernel context global `+0x5a8` vs `+0x668`; the `+8` inner field and the type-system lookup
  call are identical.
- Instruction count 723 vs 724.

### del_named_type (ida32 0x100279210, ida.dll 0x100284e20) - 4 diff lines
- Kernel context global `+0x5a8` vs `+0x668`; same `RAM_ADDR & 0xffffffffffffff00` failure
  return and same calls.
- Instruction count 292 vs 293.

### set_type_alias (ida32 0x100279fe0, ida.dll 0x100285bf0) - 4 diff lines
- Kernel context global `+0x5a8` vs `+0x668`; same `puVar5[1]` access and same body afterwards.
- Instruction count 1697 vs 1698.

### get_fchunk_num (ida32 0x100218ba0, ida.dll 0x100223c80) - 20 diff lines
- Parameter `uint` vs `ulonglong` (EA width).
- Function-tree handle at kernel `+0x550` vs `+0x5a8` (the `-0xc0` kernel shift plus a struct
  field shift).
- EA element reads `*(uint *)*puVar3` / `((uint *)*puVar3)[1]` vs the `ulonglong` equivalents.
- Same walk in both: entry != base+count*0x10, `lower <= EA < upper`, `return (entry-base)>>4`
  (chunk element 0x10 in both builds), `0xffffffff` fallback.
- Instruction count 600 vs 601.

### func_tail_iterator_set (ida32 0x1002189b0, ida.dll 0x100223a90) - 54 diff lines
- EA/parameter widths (`uint` vs `ulonglong`) and the BADADDR sentinel `0xffffffff` vs
  `0xffffffffffffffff`.
- Kernel context global `+0x5a8` vs `+0x668`; instruction count 507 vs 508.
- The two container/method fields used by the release/lookup/release calls sit at kernel
  `+0x538`/`+0x4f0` (ida32) vs `+0x588`/`+0x538` (ida.dll) - pointer-array layout shrink; the
  three call roles and their single-argument shape are the same.
- Iterator field init: ida32 does one 8-byte store `0xffffffff00000000` at `+0xc` (two 4-byte
  fields set to 0 and -1); ida.dll stores the two 8-byte fields `+0x10 = 0`, `+0x18 = -1`.
- Range copy: ida32 copies 8 bytes (two 4-byte EAs) into `+0xc`; ida.dll copies 16 bytes (two
  8-byte EAs) into `+0x10`/`+0x18`, emitted as four dword stores.
- Index computation `(int)(lVar4 - base >> 3)` vs `(int)((lVar7 - base) >> 4)`: element stride
  8 vs 0x10; base field `param_2 + 0x1c` (uint* = +0x70) vs `param_2[0x11]` (ulonglong* = +0x88),
  a func_t layout shrink.
- Aux callee decompiles: release pair 0x10012e840 vs 0x10013bc10 = 8 diff lines
  (`undefined4 *` vs `undefined8 *` parameter, struct field `+0x18` vs `+0x20`); lookup pair
  0x10012d770 vs 0x10013ab00 = 24 lines (same predicate - 32-bit nests the `*puVar2 <= PARAM &&
  PARAM < puVar2[1]` test, 64-bit merges it into one condition with a comma expression - plus EA
  width and `+0x18` vs `+0x20`); final release pair 0x10012db80 vs 0x10013af10 = 8 lines (same
  as the first). All twins; no behavioral difference.

### netnode_supstr (ida32 0x100356d00, ida.dll 0x100364840) - 6 diff lines
- First two parameters `undefined4` vs `undefined8` (node number / tag widths).
- Netnode handle global `+0x5e8` vs `+0x6a8` (the `-0xc0` kernel shift).
- Instruction count 1218 vs 1219; the shared sup-str worker call has the same five arguments.
