# ida32-w45: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w45 (swarm worker under the coordinator). Scope: eight core exports not compared in
any earlier round: `idaplace_t__enter`, `idaplace_t__leave`, `idaplace_t__rebase`,
`tiplace_t__beginning`, `tiplace_t__prev`, `tiplace_t__print`,
`simpleline_place_t__deserialize`, `lochist_t_fwd`.

Selection was verified before use: each name is present in `ida32-dll-exports.txt`, each has an
exact-name ida.dll evidence file in `dll-decomp/` (`dll_<name>_<hex>.c`), and none appears
(whole-word) in any `ida32-*findings.md`, `ida-w*-findings.md` or in the report
`ida-re/report/ida-pro-reverse-engineering.md` (derived compared set, 381 unique exports before
this round).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w45\proj\ida32w45`, ONE import
   each of `ida32.dll` and `ida.dll` from `C:\Program Files\IDA Professional 9.3\` (`-noanalysis`,
   PE loader, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize.py`, same rule family as earlier rounds: image addresses,
   long hex constants, metadata-comment address+instruction-count lines, `FUN/LAB/UNK/SUB/DAT/
   Ram/lRam` symbol names, `param_N`, stack locals, decompiler temp names -> placeholders;
   whitespace collapsed, empty lines dropped). "Diff lines" = +/- lines excluding diff headers.
4. Provenance: 7 of the 8 fresh ida.dll decompilations are byte-identical after normalization to
   the stored `dll-decomp` evidence files. `idaplace_t__rebase` differs in one call display only
   (`correct_address` in the stored analyzed file vs `FUNCREF` in the fresh no-analysis import) -
   same target, no semantic difference.

## Summary

| export | ida32.dll address | ida.dll address | non-empty lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `idaplace_t__enter` | `0x1000a22b0` | `0x1000a5630` | 50 / 50 | 28 | width only |
| `idaplace_t__leave` | `0x1000a2600` | `0x1000a5990` | 30 / 30 | 12 | width only |
| `idaplace_t__rebase` | `0x1000a2810` | `0x1000a5ba0` | 29 / 29 | 22 | width only |
| `tiplace_t__beginning` | `0x100120b00` | `0x100127000` | 37 / 37 | 0 | identical |
| `tiplace_t__prev` | `0x100121280` | `0x100127770` | 79 / 79 | 2 | width only |
| `tiplace_t__print` | `0x1001213e0` | `0x1001278d0` | 76 / 75 | 7 | width only |
| `simpleline_place_t__deserialize` | `0x1001174a0` | `0x10011d800` | 16 / 16 | 0 | identical |
| `lochist_t_fwd` | `0x1000b4d90` | `0x1000b8570` | 13 / 13 | 0 | identical (ICF alias in both builds) |

No export shows a behavior logic difference. 71 normalized diff lines total. Running total: 389
ida32.dll exports compared across all rounds; the logic-differing set is still six
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`).

## Per-function evidence

### idaplace_t__enter (ida32 0x1000a22b0, ida.dll 0x1000a5630) - 28 diff lines
- Locals/params widen (`undefined4` -> `undefined8`, `int *` -> `longlong *`, `int` -> `longlong`).
- Kernel context global `+0x5a8` vs `+0x668` (known `-0xc0` shift); segment-structure lookups
  `+0x9e` -> `+0xa7` and `+0xa7` -> `+0xb1`, segment field `+6` -> `+0x2c`; function-record field
  `+8` -> `+5` (pointer-size struct growth).
- Same call sequence (`update_segm`, getinf(0x2d), place-class virtual calls at +0x80/+0x10) and
  same flags set (1/2/4).

### idaplace_t__leave (ida32 0x1000a2600, ida.dll 0x1000a5990) - 12 diff lines
- `undefined4` -> `undefined8` load from the place object `+0x10`; kernel global `+0x5a8` vs
  `+0x668`; segment lookup base `+0x4f0` vs `+0x538`; segment field `+0x18` -> `+0x2c`;
  function-record field `+0x20` -> `+0x28`. Same three flag-gated branches (2/1/4) and calls.

### idaplace_t__rebase (ida32 0x1000a2810, ida.dll 0x1000a5ba0) - 22 diff lines
- Return/EA types widen (`undefined4` -> `undefined8`, `uint *` -> `ulonglong *`).
- Same address-range loop: `if (range.start <= ea && ea < range.end + range.start)` with the index
  counter compared against `param_2[1]`. The only structural change is the array stride:
  `puVar4 = puVar4 + 4` (dwords = 16-byte entries) in ida32 vs `puVar4 = puVar4 + 3`
  (qwords = 24-byte entries) in ida.dll - the entry is three pointer-sized fields
  (start/end-ish fields read at `[0]`, `[1]`, `[2]`), so the record grows with pointer width.
- Same call to `correct_address` (`func_0x000100204b20` / `func_0x00010020ed00`) with the same
  five arguments, same result store to `param_1+0x10`, same return 1/0.

### tiplace_t__beginning (ida32 0x100120b00, ida.dll 0x100127000) - 0 diff lines
- Identical after normalization.

### tiplace_t__prev (ida32 0x100121280, ida.dll 0x100127770) - 2 diff lines
- Only the kernel context global `+0x598` vs `+0x658` on one lookup line; the rest of the 79-line
  body (place navigation, flag tests, address store) is identical.

### tiplace_t__print (ida32 0x1001213e0, ida.dll 0x1001278d0) - 7 diff lines
- One local disappears in the 64-bit build (a narrowed `undefined4` temp is gone); kernel global
  `+0x598` vs `+0x658`; a `(undefined4)` truncation of a pointer-derived value disappears
  (`VAR >> 3` is naturally 64-bit). Same printf/navigation calls and same control flow.

### simpleline_place_t__deserialize (ida32 0x1001174a0, ida.dll 0x10011d800) - 0 diff lines
- Identical after normalization.

### lochist_t_fwd (ida32 0x1000b4d90, ida.dll 0x1000b8570) - 0 diff lines
- In BOTH builds the export resolves to the same function as `lochist_entry_t_deserialize`
  (ICF-folded alias, confirmed by the decompiler's resolved name on both sides), and the bodies
  are identical after normalization.

## Artifacts
- Project: `zerg-work/ida32-w45/proj/ida32w45` (private).
- Decompiles: `zerg-work/ida32-w45/decomp32/`, `decomp64/`.
- Diff driver: `zerg-work/ida32-w45/diffall.py` + `normalize.py`; full diff text
  `zerg-work/ida32-w45/diff-report.txt`.
