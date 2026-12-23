# ida32-w19: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w19` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w19\proj\ida32w19` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w19\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the earlier ida32 rounds (F42/F124/F132/F177/F315/F332/
  F340/F341/F349/F372/F381/F384/F385/F394/F396/F400/F404/F408/F411/F417/F424/F429/F433/F436/F439/
  F444/F446, plus every `ida32*-findings.md` file in `ida-re\evidence`): a word-boundary check over
  that corpus returns no ida32 comparison for any of the eight. The report-only coordinator rounds
  (F42/F124/F132/F177/F332/F372/F381/F384/F385) were read directly from the report and added to the
  exclusion set; `already_compared.py`/`already_compared.txt` in the workspace record the explicit
  names and the extracted table names (0 overlap with the eight);
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

Chosen: `get_segment_combination`, `get_segment_translations`, `set_segment_translations`,
`set_default_dataseg`, `get_item_flag`, `set_op_type`, `get_zero_ranges`, `get_data_elsize`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace, same rules as ida32-w18) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs:
  `zerg-work\ida32-w19\diff-all.txt`.
- Provenance: all eight `ida.dll` decompiles are body-identical to the recorded `dll-decomp`
  evidence files (byte comparison after dropping the 3-line header; 8 of 8 true).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `get_segment_combination` | `0x100081a70` | `0x100084580` | 0 | IDENTICAL |
| `get_item_flag` | `0x100094770` | `0x1000975e0` | 5 | WIDTH-ONLY (EA/pointer parameters 4 vs 8 bytes, kernel shift) |
| `set_op_type` | `0x10007c0f0` | `0x10007ead0` | 4 | WIDTH-ONLY (EA parameter, kernel shift) |
| `set_default_dataseg` | `0x100106e50` | `0x10010cda0` | 12 | WIDTH-ONLY (EA parameter, pointer local, kernel shift, netnode tag base) |
| `get_data_elsize` | `0x100079ca0` | `0x10007c520` | 18 | WIDTH-ONLY (EA parameter, tid field 4 vs 8 bytes, EA field at +4 vs +8) |
| `get_zero_ranges` | `0x10007a3d0` | `0x10007cc60` | 19 | WIDTH-ONLY (range_t element 8 vs 16 bytes) |
| `get_segment_translations` | `0x100204b90` | `0x10020ed70` | 25 | WIDTH-ONLY (EA parameter, supval buffer and vector element 4 vs 8 bytes) |
| `set_segment_translations` | `0x100204e10` | `0x10020f000` | 28 | WIDTH-ONLY (EA parameter, vector element 4 vs 8 bytes, width-specialized copy threshold) |

111 normalized diff lines total; 0 logic differences.

## Details

### get_segment_combination (ida32 0x100081a70, ida.dll 0x100084580) - 0 diff lines
- Fully IDENTICAL after address normalization.

### get_item_flag (ida32 0x100094770, ida.dll 0x1000975e0) - 5 diff lines
- Parameters `undefined4` vs `undefined8` for the EA (`param_1`) and the pointer (`param_3`);
  one local is `undefined4` vs `undefined8`.
- Kernel object `+0x5a8` vs `+0x668` (the known `-0xc0` shift). The single forwarding call
  `FUN(kernel, param_3, 0)` is identical in both.

### set_op_type (ida32 0x10007c0f0, ida.dll 0x10007ead0) - 4 diff lines
- EA parameter `undefined4` vs `undefined8`.
- Kernel object `+0x5a8` vs `+0x668`. Same call `FUN(kernel, param_1, 4)` with the same arguments.

### set_default_dataseg (ida32 0x100106e50, ida.dll 0x10010cda0) - 12 diff lines
- Parameter and pointer local `undefined4`/`undefined4 *` vs `undefined8`/`undefined8 *`.
- Kernel object `+0x5a8` vs `+0x668`; netnode tag base `+0x9e` vs `+0xa7` (9-byte netnode
  layout shrink). Same loop and same calls.

### get_data_elsize (ida32 0x100079ca0, ida.dll 0x10007c520) - 18 diff lines
- EA parameter `int` vs `longlong`; kernel `+0x5a8` vs `+0x668`; stack canary global differs by
  image layout.
- The stack buffer is 144 vs 272 bytes (`0x90` vs `0x110`) - a local struct with EA-sized members.
- The type id read from the out-parameter is `*(undefined4 *)param_3` vs `*(undefined8 *)param_3`,
  and the netnode tag base is `+0x9e` vs `+0xa7`.
- The callback delta is the same field at different width: ida32 reads the 32-bit EA at `+4`
  (`*(int *)(lVar5 + 4) - param_1`) where ida.dll reads the 64-bit EA at `+8`
  (`*(longlong *)(lVar4 + 8) - param_1`). ida.dll's decompiler hoisted the shared indirect call
  out of the if/else while ida32 duplicates it inside both arms - same call, same arguments
  modulo width.

### get_zero_ranges (ida32 0x10007a3d0, ida.dll 0x10007cc60) - 19 diff lines
- `param_2` is `uint *` vs `ulonglong *`: a `range_t` is two 4-byte EAs (8 bytes) in ida32 vs two
  8-byte EAs (16 bytes) in ida.dll.
- Kernel `+0x5a8` vs `+0x668`; the inner object offset `+0x3a0` vs `+0x3a8` (field layout).
- `qvector_reserve` element size 8 vs `0x10`; ida32 copies the packed range in one 8-byte store,
  ida.dll stores start and end separately into the 16-byte element. Same range set built, same
  `rangeset_t_intersect` call.

### get_segment_translations (ida32 0x100204b90, ida.dll 0x10020ed70) - 25 diff lines
- EA parameter `undefined4` vs `undefined8`; locals 4 vs 8 bytes; kernel `+0x5a8` vs `+0x668`;
  canary global by image layout.
- `netnode_supval(..., &buf, 0x104)` vs `0x208`: the buffer is `(0x40 + 1) * sizeof(ea_t)`. The
  length bound `0x40` is the same in both; the decompiler just kept the read length in a
  temporary in ida32.
- `qvector_reserve` element size 4 vs 8 and element store `*(undefined4 *)` vs
  `*(undefined8 *)`; the do-while compares the same length value in both.

### set_segment_translations (ida32 0x100204e10, ida.dll 0x10020f000) - 28 diff lines
- EA parameter `int` vs `longlong`; pointer/EA locals widened; kernel field `+0x4ec` vs `+0x530`
  (0x44 shift); canary global by image layout.
- Stack array `int [68]` vs `ulonglong [66]`; the `netnode_supset` length is `n*4 + 4` vs
  `n*8 + 8`, the copy size `n*4` vs `n*8`, and the element store is 4 vs 8 bytes.
- The only numeric constant that changes is the inlined-copy guard: `3 < uVar1` in ida32 vs
  `1 < uVar1` in ida.dll. This is the element-size specialization of one byte-size threshold
  (`n*4` and `n*8` crossing the same byte count: `n >= 4` vs `n >= 2`); the fallback loop copies
  the same `n` elements, so behavior is identical either way. No control-flow difference.

## Cross-export notes

- The `-0xc0` kernel-global shift appears in seven of the eight (`+0x5a8`/`+0x668`);
  `get_segment_combination` is identical.
- The netnode tag-base shift `+0x9e`/`+0xa7` appears in `get_data_elsize` and
  `set_default_dataseg`.
- The element-size specialization (4-byte EAs in vectors/supval buffers vs 8-byte) dominates
  `get_segment_translations`, `set_segment_translations` and `get_zero_ranges`.

## Conclusion

Eight more `ida32.dll` exports compared (unique total 173 + 8 = 181). Seven are width-only and
one (`get_segment_combination`) is fully identical. The logic-differing set is unchanged at five:
`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`.
