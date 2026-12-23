# ida32-w46: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w46 (swarm worker under the coordinator). Scope: eight core exports not compared in
any earlier round: `tiplace_t__leave`, `tiplace_t__ending`, `tiplace_t__compare`,
`tiplace_t__copyfrom`, `tiplace_t__clone`, `simpleline_place_t__print`,
`simpleline_place_t__next`, `simpleline_place_t__prev`.

Selection was verified before use against the already-compared list derived from every
`ida32*findings.md` (46 files), every `ida-w*-findings.md` and the report
`ida-re/report/ida-pro-reverse-engineering.md` (whole-word search): each of the eight is
present in `ida32-dll-exports.txt`, has an exact-name ida.dll evidence file in `dll-decomp/`
(`dll_<name>_<hex>.c`), and appears in none of those sources (389 unique exports compared
before this round).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w46\proj\ida32w46`, ONE import
   each of `ida32.dll` and `ida.dll` from `C:\Program Files\IDA Professional 9.3\` (`-noanalysis`,
   PeLoader, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize.py`, same rule family as earlier rounds: image addresses,
   long hex constants, metadata-comment address+instruction-count lines,
   `FUN/LAB/UNK/SUB/DAT/Ram/lRam` symbol names, `param_N`, stack locals, decompiler temp names
   -> placeholders; whitespace collapsed, empty lines dropped). "Diff lines" = +/- lines
   excluding diff headers.

## Summary

| export | ida32.dll address | ida.dll address | non-empty lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `tiplace_t__leave` | `0x10002b230` | `0x10002b380` | 23 / 23 | 0 | identical (ICF alias, see below) |
| `tiplace_t__ending` | `0x100120db0` | `0x1001272b0` | 43 / 43 | 0 | identical |
| `tiplace_t__compare` | `0x100120be0` | `0x1001270e0` | 15 / 15 | 0 | identical |
| `tiplace_t__copyfrom` | `0x100120d00` | `0x100127200` | 9 / 9 | 0 | identical |
| `tiplace_t__clone` | `0x100120b90` | `0x100127090` | 18 / 18 | 0 | identical |
| `simpleline_place_t__print` | `0x100117760` | `0x10011dac0` | 30 / 30 | 0 | identical |
| `simpleline_place_t__next` | `0x100117730` | `0x10011da90` | 12 / 12 | 0 | identical |
| `simpleline_place_t__prev` | `0x100117750` | `0x10011dab0` | 12 / 12 | 0 | identical |

No export shows a behavior logic difference. 0 normalized diff lines total. Running total: 397
ida32.dll exports compared across all rounds; the logic-differing set is still six
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`).

## Per-function evidence

### tiplace_t__leave (ida32 0x10002b230, ida.dll 0x10002b380) - 0 diff lines
- Both exports resolve to the same ICF-folded one-line function, `_guard_check_icall`, whose body
  is `return;`. The decompiler's alias comment lists ~19 exports sharing it in each build
  (e.g. `lochist_t_clear`, `lochist_t_set`, `lochist_t_register_live`, `begin_type_updating`,
  `qcontrol_tty`). Identical after normalization.

### tiplace_t__ending (ida32 0x100120db0, ida.dll 0x1001272b0) - 0 diff lines
- 43-line body: early outs on `*(int *)(place+0x10) == 0` and `*(longlong *)(place+0x18) != -1`,
  then a virtual call through `*(place->vtbl + 0x18)`, a bounds test of the line index against
  `param_2[5]` with the line-array stride `* 4`, and a final `uVar4 < lVar5 - 1` range check.
  Same types, same offsets, same constants in both builds.

### tiplace_t__compare (ida32 0x100120be0, ida.dll 0x1001270e0) - 0 diff lines
- 15-line body: pure virtual base method - if `under_debugger` is false call `interr(0xb94)`,
  then `swi(3)`; otherwise `swi(3)` directly. Same interr code and control flow.

### tiplace_t__copyfrom (ida32 0x100120d00, ida.dll 0x100127200) - 0 diff lines
- 9-line body: copies field `+8` (4 bytes), `+0x10` (4 bytes) and `+0x18` (8 bytes) from source
  place to destination. Same field widths and offsets.

### tiplace_t__clone (ida32 0x100120b90, ida.dll 0x100127090) - 0 diff lines
- 18-line body: `qalloc_or_throw(0x20)`, install a vtable pointer (overwritten from the base-class
  table to the tiplace vtable), copy `+8`/`+0x10` (4 bytes each) and `+0x18` (8 bytes). The 0x20
  allocation size is equal in both builds, i.e. the place object layout does not grow.

### simpleline_place_t__print (ida32 0x100117760, ida.dll 0x10011dac0) - 0 diff lines
- 30-line body: caches the 4-byte line number at `+0x10`, clears the qstring (`qfree` + zero
  fields), sizes with `qvsnprintf(0,0,fmt,...)`, reserves via `qvector_reserve` and formats again.
  Same format pointer, same 4-byte line field, same qstring fields.

### simpleline_place_t__next (ida32 0x100117730, ida.dll 0x10011da90) - 0 diff lines
- 12-line body: compares the 4-byte line number at `+0x10` against `*(longlong *)(param_2 + 8)`,
  increments it and returns 1, else returns 0.

### simpleline_place_t__prev (ida32 0x100117750, ida.dll 0x10011dab0) - 0 diff lines
- 12-line body: returns 0 when the 4-byte line number is 0, otherwise decrements it and returns 1.

## Provenance

- 7 of the 8 fresh ida.dll decompilations are byte-identical after normalization to the stored
  `dll-decomp` evidence files.
- `simpleline_place_t__print` differs from its stored evidence in 2 normalized lines only:
  the stored analyzed file shows `qfree();` where the fresh no-analysis import shows
  `FUNCREF();` (same call target, unnamed in an unanalyzed import) - no semantic difference.

## Artifacts
- Project: `zerg-work/ida32-w46/proj/ida32w46` (private).
- Decompiles: `zerg-work/ida32-w46/decomp32/`, `decomp64/`.
- Selection script: `zerg-work/ida32-w46/derive_compared.py`.
- Diff driver: `zerg-work/ida32-w46/diffall.py` + `normalize.py`; full diff text
  `zerg-work/ida32-w46/diff-report.txt`.
