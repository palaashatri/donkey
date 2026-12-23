# ida32-w18: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w18` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w18\proj\ida32w18` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w18\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the earlier ida32 rounds (F42/F124/F132/F177/F315/F332/
  F340/F341/F349/F372/F381/F384/F385/F394/F396/F400/F404/F408/F411/F417/F424/F429/F433/F436/F439/
  F444, plus every `ida32*-findings.md` file in `ida-re\evidence`): a word-boundary check over that
  corpus returns no ida32 comparison for any of the eight. The report-only coordinator rounds
  (F332/F372/F381/F385) were read directly from the report and added to the exclusion set;
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

Chosen: `netnode_hashstr`, `netnode_altval_idx8`, `rangeset_t_contains`, `get_first_dref_to`,
`get_next_fcref_from`, `iterate_func_chunks`, `get_prev_sreg_range`, `qstrcmp`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace, same rules as ida32-w17) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs:
  `zerg-work\ida32-w18\diff-all.txt`.
- Provenance: all eight `ida.dll` decompiles are body-identical to the recorded `dll-decomp`
  evidence files (byte comparison after dropping the 3-line header; 8 of 8 true).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `netnode_hashstr` | `0x1003566c0` | `0x1003641f0` | 4 | WIDTH-ONLY (node parameter 4 vs 8 bytes, kernel shift) |
| `netnode_altval_idx8` | `0x1003562c0` | `0x100363df0` | 24 | WIDTH-ONLY (dual 8/4-byte netnode record mode collapsed to 4-byte) |
| `rangeset_t_contains` | `0x1003b59e0` | `0x1003c4a20` | 41 | WIDTH-ONLY (range_t element 8 vs 16 bytes; bool-return upper bits) |
| `get_first_dref_to` | `0x1000abfa0` | `0x1000af440` | 16 | WIDTH-ONLY (EA parameter/stack struct, kernel shift) |
| `get_next_fcref_from` | `0x1000b1cb0` | `0x1000b4fb0` | 18 | WIDTH-ONLY (EA return/parameter, kernel shift) |
| `iterate_func_chunks` | `0x1002191a0` | `0x100224270` | 2 | WIDTH-ONLY (kernel shift only) |
| `get_prev_sreg_range` | `0x100106ad0` | `0x10010ca10` | 9 | WIDTH-ONLY (EA parameter, sreg_range_t copy 2 vs 4 qwords) |
| `qstrcmp` | `0x1004169b0` | `0x100425910` | 0 | IDENTICAL |

114 normalized diff lines total; 0 logic differences.

## Details

### netnode_hashstr (ida32 0x1003566c0, ida.dll 0x1003641f0) - 4 diff lines
- Node parameter `undefined4` vs `undefined8` (netnode number).
- Kernel object `+0x5e8` vs `+0x6a8` (the known `-0xc0` shift).
- The body is one forwarding call with identical remaining arguments in both.

### netnode_altval_idx8 (ida32 0x1003562c0, ida.dll 0x100363df0) - 24 diff lines
- Node parameter `int` vs `longlong`; kernel object `+0x5e8` vs `+0x6a8`.
- Key buffer at `+0x2d` vs `+0x35` (netnode object layout shrink).
- The dual record-read mode exists only in ida.dll: it selects the btree root
  (`VAR[1]`, or `*VAR` when null) and tests bit 2 of the byte at btree `+0x1760` to read
  either an 8-byte value (`*(ulonglong *)(VAR + 2)`) or the 4-byte one. ida32 always
  reads the 4-byte value. Same class as `netnode_prev`/`netnode_delvalue` (F439) and
  `netnode_lower_bound` (F340): the 32-bit build is the 4-byte-mode specialization.
- Return synthesis `-(uint)...` vs `-(ulonglong)...` is the same BADADDR value.
- The "could not recover jumptable" comment names different code addresses
  (`0x100358f47` vs `0x10036783e`) - comments only.

### rangeset_t_contains (ida32 0x1003b59e0, ida.dll 0x1003c4a20) - 41 diff lines
- `range_t` element: 8 bytes `{start4, end4}` in ida32 vs 16 bytes `{start8, end8}` in ida.dll;
  every read is `+4`/stride 8 vs `+8`/stride 0x10.
- The three rejection conditions are the same in both: `R.end == R.start`,
  `r.start < R.start`, `R.end - 1 < r.end - 1` (the last one is where ida32 zero-extends
  the 32-bit end before the compare). The ida32 `goto`-shared failure epilogue
  (`return uVar5 & 0xffffffffffffff00`) corresponds one-for-one to ida.dll's inline
  `return 0` paths.
- The success return `CONCAT71((int7)(uVar5 >> 8),1)` vs `1` differs only in the upper bits
  of the bool result: on the first-iteration exit `uVar5` is the range count (0 there), so it
  is exactly 1; on later exits the upper bits come from the 32-bit count while the API
  result is a bool consumed via AL. No behavioral difference.

### get_first_dref_to (ida32 0x1000abfa0, ida.dll 0x1000af440) - 16 diff lines
- EA parameter `undefined4` vs `undefined8`; the stack struct `{ea_t; bool}` is
  `int iStackX_10 + undefined1 uStackX_14` vs `longlong STACK + undefined1 STACK`.
- Kernel global `+0x5a8` vs `+0x668`; the saved state byte in the kernel object is at
  `+0x6d8` vs `+0x730` (0x58 struct shrink).
- Same single call and same save/restore logic.

### get_next_fcref_from (ida32 0x1000b1cb0, ida.dll 0x1000b4fb0) - 18 diff lines
- Return `int` vs `longlong` and parameter `int` vs `longlong` (EA); first parameter
  `undefined4` vs `undefined8`.
- Kernel `+0x5a8` vs `+0x668`; state byte `+0x6d8` vs `+0x730`.
- Same save of the state byte, same call, same restore and return.

### iterate_func_chunks (ida32 0x1002191a0, ida.dll 0x100224270) - 2 diff lines
- Only the kernel global `+0x5a8` vs `+0x668`; an identical single forwarding call.

### get_prev_sreg_range (ida32 0x100106ad0, ida.dll 0x10010ca10) - 9 diff lines
- EA parameter `undefined4` vs `undefined8`.
- Kernel `+0x5a8` vs `+0x668`; the inner object is `+0x608` vs `+0x6c8` (another `-0xc0`),
  its flag byte `+0x70` vs `+0x78`.
- The output copy is two qwords in ida32 vs four in ida.dll: `sreg_range_t` is 16 bytes with
  32-bit EAs and 32 bytes with 64-bit EAs, and both are a whole-struct assignment
  `*out = *found`. Same `interr(0x537/0x538)` traps, same index computation and same
  0x40-byte element stride.

### qstrcmp (ida32 0x1004169b0, ida.dll 0x100425910) - 0 diff lines
- Fully IDENTICAL after address normalization - a second fully identical pair (after the
  five in F433).

## Cross-export notes

- The `-0xc0` kernel-global shift appears in seven of the eight (`+0x5a8`/`+0x668` for the
  general kernel accessors, `+0x5e8`/`+0x6a8` for the netnode ones); `qstrcmp` is identical.
- The `+0x6d8`/`+0x730` state-byte pair (0x58 shrink inside the kernel object) is shared by
  both xref accessors here.
- `netnode_altval_idx8` re-confirms the dual-mode netnode collapse seen in F177/F340/F439.

## Conclusion

Eight more `ida32.dll` exports compared (unique total 165 + 8 = 173). Seven are width-only and
one (`qstrcmp`) is fully identical. The logic-differing set is unchanged at five: `init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`.
