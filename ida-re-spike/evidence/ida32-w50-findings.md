# ida32-w50: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w50` (swarm worker under the coordinator). Own scope: comparison of eight
`ida32.dll` functions against their `ida.dll` twins; nothing else.

Private Ghidra 12.2 project `zerg-work\ida32-w50\proj\ida32w50` (ONE import each of `ida32.dll`
and `ida.dll`, `-noanalysis`, PeLoader, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- absent from the already-compared set: a whole-word search over every `ida32*-findings.md` and
  `ida-w*-findings.md` file returns no hit (candidate filter kept 1,208 of 1,896 exports);
- its `ida.dll` twin has an exact-name decompile evidence file in `ida-re\evidence\dll-decomp`,
  matched by resolved address against the PE export table (`pefile`) - needed because `dll-decomp`
  also contains 30 ida32-side files (e.g. `dll_del_segm_100204b50.c`,
  `dll_get_name_value_1000949e0.c`, `dll_get_selector_qty_100081a90.c`), so a name-only glob can
  return the wrong build's file.

Selected: `del_segm`, `get_name_value`, `get_first_fixup_ea`, `get_root_filename`,
`enumerate_files`, `get_selector_qty`, `del_frame`, `get_import_entry`.

## Method

1. `analyzeHeadless.bat <proj> ida32w50 -import "C:\Program Files\IDA Professional 9.3\ida32.dll" -noanalysis`
   and the same for `ida.dll` (one import each).
2. One `-process -noanalysis -readOnly` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) into `decomp32\` and `decomp64\`.
3. `normalize.py` (same rules as ida32-w49) maps image addresses (`0x1xxxxxxxx`), long hex constants,
   `FUN/LAB/UNK/SUB/DAT/PTR/off/unk` symbols, `func_0x*` thunks, `[a-z]*Ram*` globals, `param_N`,
   decompiler temporaries, stack locals and `in_/unaff_/extraout_` registers to placeholders,
   strips comment/metadata blocks, collapses whitespace and drops empty lines. Numbers, small
   struct offsets and C types are kept so width/layout differences stay visible.
4. `diffall.py` runs the normalized unified diff; "diff lines" = +/- lines excluding headers.
   Per-export diffs: `zerg-work\ida32-w50\diff_<export>.txt`.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `del_segm` | `0x100204b50` | `0x10020ed30` | 37 | WIDTH-ONLY (ea_t param `undefined4` -> `undefined8`; kernel global `+0x5a8` -> `+0x668`; nested object offsets 0x14/0x48 larger, `BADADDR` `0xffffffff` -> `0xffffffffffffffff`) |
| `get_name_value` | `0x1000949e0` | `0x100097880` | 5 | WIDTH-ONLY (param `longlong` and `(int)P + 1` vs `P + 1`; kernel global shift) |
| `get_first_fixup_ea` | `0x10009ab50` | `0x10009dc80` | 10 | WIDTH-ONLY (return `undefined4` -> `undefined8`, `0xffffffff` -> `0xffffffffffffffff`; kernel `+0x768` -> `+0x7d8`, table `+0x760` -> `+0x7d0`, entry `+0x1c` -> `+0x20`) |
| `get_root_filename` | `0x1002016f0` | `0x10020b6c0` | 2 | IDENTICAL logic (only stack-cookie global `_DAT_101f9c240` vs `_DAT_101fb7140`) |
| `enumerate_files` | `0x1003bf8b0` | `0x1003ce8e0` | 2 | IDENTICAL logic (same stack-cookie global difference) |
| `get_selector_qty` | `0x100081a90` | `0x1000845a0` | 2 | WIDTH-ONLY (kernel global `+0x600` -> `+0x6c0`; selector container field `+0x18` -> `+0x20`) |
| `del_frame` | `0x10024b9f0` | `0x100256a30` | 10 | WIDTH-ONLY (kernel global shift; `frame_t` member offsets `+8`/`+0x10`/`+0x14`/`+0x18` -> `+0x10`/`+0x18`/`+0x20`/`+0x28`, 4- vs 8-byte fields) |
| `get_import_entry` | `0x1002f6130` | `0x100302ad0` | 115 | WIDTH-ONLY (hash covers 4 vs 8 EA bytes; node number/vector stride 4 vs 8; bucket-object offsets +0xb; helper `FUN_1002f12d0` inlined in ida.dll) |

No export shows a behaviour logic difference. 183 normalized diff lines total
(107 additions, 76 deletions).

Running total if merged: 421 + 8 = 429 ida32.dll exports compared; the logic-differing set
remains six (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`).

## Per-function evidence

### del_segm (ida32 0x100204b50, ida.dll 0x10020ed30) - 37 diff lines
- Both: fetch the kernel object, look up a segment by `param_1`, then call the same sequence of
  notification/creation helpers before returning 1.
- ida32 parameter is `undefined4` (32-bit `ea_t`), ida.dll `undefined8`; kernel global
  `+0x5a8` vs `+0x668` is the established `-0xc0` shift; nested segment object fields move by
  +0x14 (`*(byte *)(VAR + 6)` = byte at +0x18 vs +0x2c; array slots `[7]` vs `[6]` = +0x1c vs
  +0x30; `VAR[3] + 8` vs `+0x18`) and a sub-object by +0x48 (`VAR + 0x9e` vs `+0xa7`).
- `FUN_x(VAR,VAR,0xffffffff)` vs `0xffffffffffffffff`: `BADADDR` width. No control-flow change.
- Instruction count 298 vs 299.

### get_name_value (ida32 0x1000949e0, ida.dll 0x100097880) - 5 diff lines
- Both: one call `FUN_x(*(kernel + GLOBAL), name, name + len + 1, out, value)`.
- `(int)P + 1` vs `P + 1` and parameter declaration `undefined8` vs `longlong`: the length
  argument is 32-bit in ida32. Kernel global `+0x5a8` vs `+0x668`. No logic difference.
- Instruction count 698 vs 699.

### get_first_fixup_ea (ida32 0x10009ab50, ida.dll 0x10009dc80) - 10 diff lines
- Both: if the fixup table pointer is null return BADADDR, else return the `ea_t` stored at
  `entry + 0x1c/0x20` of the first record.
- Return type `undefined4` vs `undefined8`; sentinel `0xffffffff` vs `0xffffffffffffffff`;
  kernel global `+0x768` vs `+0x7d8`, table pointer `+0x760` vs `+0x7d0`, record field
  `+0x1c` vs `+0x20`. All pointer-width layout. Instruction count 68 vs 69.

### get_root_filename (ida32 0x1002016f0, ida.dll 0x10020b6c0) - 2 diff lines
- Both: `__security_cookie ^ stack` then a bounded copy via `FUN_x` and a `-1 < result` test.
- Only the cookie global address differs (`_DAT_101f9c240` vs `_DAT_101fb7140`) - same data
  item in the two images. Instruction count 218 vs 219.

### enumerate_files (ida32 0x1003bf8b0, ida.dll 0x1003ce8e0) - 2 diff lines
- Same pattern: only the `__security_cookie` global address differs. Instruction count 1235 vs 1236.

### get_selector_qty (ida32 0x100081a90, ida.dll 0x1000845a0) - 2 diff lines
- Both: `return *(qword *)(*(qword *)(kernel_global + G) + F)` - the selector count field.
  Kernel global `+0x600` vs `+0x6c0`; container field `+0x18` vs `+0x20`. No logic difference.
- Instruction count 779 vs 780.

### del_frame (ida32 0x10024b9f0, ida.dll 0x100256a30) - 10 diff lines
- Both: kernel object fetch, null-frame guard, notification, then clearing five fields of the
  `frame_t` and freeing members.
- Kernel global shift; `frame_t` fields at `+8`/`+0x10`/`+0x14`/`+0x18` (ida32) vs
  `+0x10`/`+0x18`/`+0x20`/`+0x28` (ida.dll) with `undefined4`/`undefined2` vs `undefined8`
  writes and `0xffffffff` vs `0xffffffffffffffff`. Pointer-width layout only.
- Instruction count 763 vs 764.

### get_import_entry (ida32 0x1002f6130, ida.dll 0x100302ad0) - 115 diff lines
- Both: FNV-style hash of the EA (salt `0xcbf29ce484222325`, prime `0x100000001b3`) -> bucket in
  a hash object -> walk the bucket chain comparing the stored node number -> if absent, scan the
  import directory entries in reverse, collect matching node numbers into a vector, and fill the
  output descriptor.
- ida32 hashes only the low 4 bytes of the EA (`>>0,8,0x10,0x18`); ida.dll hashes 8 bytes
  (`>>0x20,0x28,0x30,0x38` extra) - `ea_t` is 32-bit. Node number and the collected vector use
  4-byte elements in ida32 vs 8-byte in ida.dll (`qvector_reserve(...,4)` vs `(...,8)`).
- Hash-object fields are uniformly +0xb qwords larger in ida.dll (`0xdc/0xde/0xe0/0xe3/0xe5` ->
  `0xe7/0xe9/0xeb/0xee/0xf0`), the same object with pointer members widened.
- The output-fill helper is out-of-line in ida32 (`FUN_1002f12d0(param, &local_struct)`) and
  inlined in ida.dll (`if (param_1 != &local) {...} FUN_x(param_1 + 3, ...);
  *(int *)(param_1 + 6) = ...`). Verified by decompiling ida32 `FUN_1002f12d0` @ `0x1002f12d0`
  (`decomp32-extra\`): it performs exactly the string assign, vector assign and `+6` field copy
  that appear inline in the ida.dll body. Inlining only, no semantic difference.
- Instruction count 662 vs 663.

## Provenance

- All eight fresh `ida.dll` decompilations are body-identical (after the 3-line header) to the
  stored `dll-decomp` ida.dll-side evidence files: 8/8 `identical-body`.
- All eight ida32.dll decompilations resolved by export name in the private project
  (`OK <name> -> <name> @ <addr>` for 8/8, no folded aliases this round).
- Instruction-count metadata differs by exactly one (ida32 one less) in all eight pairs.

## Artifacts

- Project: `zerg-work/ida32-w50/proj/ida32w50` (private).
- Decompiles: `zerg-work/ida32-w50/decomp32/`, `decomp64/`, `decomp32-extra/` (`FUN_1002f12d0`).
- Selection: `ida-re/evidence/ida32-dll-exports.txt` + `dll-decomp` address cross-check.
- Diff driver: `normalize.py` + `diffall.py`; per-export diffs `diff_<export>.txt`.
