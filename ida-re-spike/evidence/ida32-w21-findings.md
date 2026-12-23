# ida32-w21: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w21` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w21\proj\ida32w21` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w21\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set: a word-boundary check over the corpus of all 25
  `ida32*findings*.md` files in `ida-re\evidence` plus the coordinator-round names from the earlier
  rounds (F42's `get_license_manager`/`getinf` and the report-round names inherited from
  `zerg-work\ida32-w20\already_compared.txt`, e.g. F385's `get_sreg*`/`get_name_*`). The 224-name
  exclusion set is recorded in `zerg-work\ida32-w21\already_compared.txt`; all eight return
  `excluded=False` (0 overlap);
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

Chosen: `add_dref`, `apply_tinfo`, `find_selector`, `get_abi_name`, `get_fixup_desc`,
`get_frame_part`, `get_mapping`, `get_udm_by_tid`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace, same rules as ida32-w20) normalizes image addresses
  (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data
  symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels, `switchD_/caseD_` labels and
  `local_/in_stack_/extraout_/unaff_` temporaries. Numbers, hex struct offsets and C types are
  deliberately kept, so width/layout differences stay visible. Full diffs:
  `zerg-work\ida32-w21\diff-all.txt`.
- Provenance: seven of the eight `ida.dll` decompiles are body-identical to the recorded
  `dll-decomp` evidence files (byte comparison after dropping the 3-line header). The exception is
  `get_frame_part`: the only differing line is a symbol-resolution artifact - the recorded evidence
  project (fully analyzed) prints `get_ph()` where the fresh `-noanalysis` import prints
  `func_0x00010009f4e0()` for the same call target. No code difference.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `add_dref` | `0x1000abe60` | `0x1000af2f0` | 54 | WIDTH-ONLY (EA params, BADADDR, kernel +0x5a8 vs +0x668, kernel field +0x58, netnode tag base +0xa7 vs +0xb1, 8- vs 16-byte EA pair on stack) |
| `apply_tinfo` | `0x100264da0` | `0x1002708c0` | 40 | WIDTH-ONLY (EA param, 32-bit size_t masks, BADADDR, kernel shift, stack-slot widths, branch-structuring artifact around the `0x90000000` create_data) |
| `find_selector` | `0x100081830` | `0x100084320` | 12 | WIDTH-ONLY (int vs longlong param/pointers, kernel +0xc0, container fields +0x10 vs +0x18, +0x18 vs +0x20) |
| `get_abi_name` | `0x1002794f0` | `0x100285100` | 2 | WIDTH-ONLY (kernel global +0x5c8 vs +0x688) |
| `get_fixup_desc` | `0x10009abf0` | `0x10009dd30` | 38 | WIDTH-ONLY (param width, fixup_desc fields 4->8 bytes with +4/+8/+12 offsets, max_ea masking in the 64-bit build) |
| `get_frame_part` | `0x10024ba90` | `0x100256ad0` | 40 | WIDTH-ONLY (uint* vs ulonglong* params, frame_t fields +0x14/+0x18/+0x1c vs +0x20/+0x28/+0x30) |
| `get_mapping` | `0x10017e280` | `0x100185930` | 14 | WIDTH-ONLY (int* vs longlong* params, kernel +0xc0 and inner +0x770 vs +0x7e0) |
| `get_udm_by_tid` | `0x1001f6df0` | `0x100200560` | 4 | WIDTH-ONLY (param_3 undefined4 vs undefined8, kernel shift) |

204 normalized diff lines total; 0 logic differences.

## Details

### add_dref (ida32 0x1000abe60, ida.dll 0x1000af2f0) - 54 diff lines
- Parameters `int`/`uint` vs `ulonglong` (three EAs), BADADDR `0xffffffff` vs `0xffffffffffffffff`.
- Kernel object `+0x5a8` vs `+0x668` (the known `-0xc0` context shift); inside it a field at
  qword index `0xd5` vs `0xe0` (a consistent `+0x58` struct-size shift), then `[0xd9]` vs `[0xe4]`.
- Function record: `*(uint *)(VAR + 0x1c)` vs `(ulonglong)VAR[4]` (same 4- vs 8-byte field).
- Netnode tag base `+0xa7` vs `+0xb1`.
- Stack: an 8-byte EA pair (`CONCAT44`) vs two 8-byte slots; netnode get with size `8` vs `0x10`
  for the same 2x4- vs 2x8-byte buffer.
- `*(char *)(VAR + 0x6d9)` vs `+0x731` and netnode offsets `+0xb1`/`+0xba` vs `+0xbc`/`+0xc5`.

### apply_tinfo (ida32 0x100264da0 -> body 0x100258740, ida.dll 0x1002708c0 -> body 0x100263ed0) - 40 diff lines
- Both entries are jump thunks; the decompiler and the assembly comparison resolve the bodies.
- `undefined4 param_1` vs `undefined8` (EA), `IN` `ulonglong` vs `undefined8`, stack array
  `[36]` vs `[34]` dwords, kernel `+0x5a8` vs `+0x668`.
- `VAR & 0xffffffff` masks around `create_data`/`op_offset`/helper calls: the 32-bit build's
  `size_t`/pointer truncations; `0xffffffff` vs `0xffffffffffffffff` BADADDR arguments.
- The reordered `create_data(...,0x90000000,...)` block is a decompiler structuring artifact:
  ida.dll reaches it with `goto` from the `lVar9 == 8` case, ida32 nests it as `else if`; same
  branches, same calls.
- `op_offset(..., 0xffffffff, iVar6, in_stack_fffffffffffffea0 & 0xffffffff00000000)` vs
  `op_offset(..., 0xffffffffffffffff, lVar9, 0)`: checked in raw assembly (asm32/asm64_apply_tinfo_body.txt).
  Both builds write the sixth argument slot as 0 (`MOV dword ptr [RSP + 0x28],0x0` vs
  `MOV qword ptr [RSP + 0x28],0x0`); the ida32 decompiler merely folded the unwritten high dword of
  the 8-byte stack slot into the expression. Effective argument is 0 in both - no logic difference.

### find_selector (ida32 0x100081830, ida.dll 0x100084320) - 12 diff lines
- `int` vs `longlong` parameter and pointers; kernel `+0x5a8` vs `+0x668`; a container field at
  `+0x600` vs `+0x6c0`, `+0x10` vs `+0x18`, `+0x18` vs `+0x20`; the same `* 2` stride.

### get_abi_name (ida32 0x1002794f0, ida.dll 0x100285100) - 2 diff lines
- Kernel global `+0x5c8` vs `+0x688` only.

### get_fixup_desc (ida32 0x10009abf0, ida.dll 0x10009dd30) - 38 diff lines
- `undefined4 param_2` vs `undefined8`; kernel `+0x5a8`/`+0x560` vs `+0x668`/`+0x620`.
- `fixup_desc_t` fields read at byte offsets `+6/+8/+4/+0xa` (4-byte) vs `+8/+0xc/+4/+0x10`
  (8-byte): the same fields after an `ea_t` member widens from 4 to 8 bytes (offsets shift by
  +4, +8, +12 in field order).
- In ida.dll the values are additionally masked with
  `*(ulonglong *)(*(longlong *)(kernel + 0x18) + 0x10)` - the 64-bit max_ea/address mask that
  the 32-bit build needs no equivalent of (values are inherently 32-bit).

### get_frame_part (ida32 0x10024ba90, ida.dll 0x100256ad0) - 40 diff lines
- `uint *param_1` vs `ulonglong *`; locals `uint` vs `ulonglong`.
- `frame_t` members at `+0x14/+0x18/+0x1c` vs `+0x20/+0x28/+0x30` - each field moves by an
  increasing amount as earlier members widen 4 -> 8 bytes.

### get_mapping (ida32 0x10017e280, ida.dll 0x100185930) - 14 diff lines
- `int *` vs `longlong *` out-params; kernel `+0x5a8` vs `+0x668` and inner offset `+0x770` vs
  `+0x7e0`; the mapping record itself is read with the same member order (`*VAR`, `VAR[2]`,
  `VAR[1] - *VAR`).

### get_udm_by_tid (ida32 0x1001f6df0, ida.dll 0x100200560) - 4 diff lines
- `undefined4 param_3` vs `undefined8`; kernel global `+0x5a8` vs `+0x668`.

## Verdict

All eight are WIDTH-ONLY: every residual difference is a 4- vs 8-byte EA/pointer/tid, the known
`-0xc0` kernel-global shift (with the `+0x58` inner struct shift), a struct-member widening, a
BADADDR-width constant, a 32-bit-only truncation mask, or a decompiler structuring artifact. No
control-flow or semantic difference was found in any of the eight. Running unique ida32.dll total:
197 exports directly compared; the logic-differing set remains init_database, save_database,
get_loader_name, init_plugins and set_processor_type.
