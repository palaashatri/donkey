# ida32-w48: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w48 (swarm worker under the coordinator). Scope: eight exports not compared in any
earlier round: `lochist_t_seek`, `idaplace_t__touval`, `idaplace_t__id`, `idaplace_t__name`,
`simpleline_place_t__beginning`, `simpleline_place_t__touval`, `simpleline_place_t__name`,
`simpleline_place_t__id`.

Selection was verified before use against the already-compared list derived from every
`ida32*findings.md`, every `ida-w*-findings.md` and the report
`ida-re/report/ida-pro-reverse-engineering.md` (whole-word search, `derive_compared.py`): each of
the eight is present in `ida32-dll-exports.txt`, has an exact-name ida.dll evidence file in
`dll-decomp/` (`dll_<name>_100xxxxx.c`), and appears in none of those sources (405 unique exports
compared before this round). An independent PowerShell whole-word re-check of the eight names
against those same files printed `previously-mentioned=False` for all eight. Raw PE export-table
addresses for both DLLs were also parsed directly and agree with the Ghidra symbol resolution.

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w48\proj\ida32w48`, ONE import
   each of `ida32.dll` and `ida.dll` from `C:\Program Files\IDA Professional 9.3\` (`-noanalysis`,
   PeLoader, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).
2. One `-process -noanalysis -readOnly` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize.py`/`diffall.py`, same rule family as earlier rounds:
   image addresses, long hex constants, metadata-comment lines, `FUN/LAB/UNK/SUB/DAT/Ram/lRam`
   symbol names, `param_N`, stack locals, decompiler temp names -> placeholders; whitespace
   collapsed, empty lines dropped). "Diff lines" = +/- lines excluding diff headers.

## Summary

| export | ida32.dll address | ida.dll address | non-empty lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `lochist_t_seek` | `0x1000b4d90` | `0x1000b8570` | 13 / 13 | 0 | identical |
| `idaplace_t__touval` | `0x1000a2920` | `0x100095900` | 8 / 7 | 7 | width-only (ea_t read 4 vs 8 bytes) |
| `idaplace_t__id` | `0x1000a25f0` | `0x1000a5980` | 6 / 6 | 2 | identical logic (same .data slot; layout shift only) |
| `idaplace_t__name` | `0x1000a26f0` | `0x1000a5a80` | 6 / 6 | 0 | identical |
| `simpleline_place_t__beginning` | `0x10117410` | `0x1011d770` | 6 / 6 | 0 | identical |
| `simpleline_place_t__touval` | `0x1000a2920` | `0x1011dba0` | 8 / 6 | 6 | identical body (ICF-folded in ida32, separate in ida.dll) |
| `simpleline_place_t__name` | `0x10117720` | `0x1011da80` | 6 / 6 | 0 | identical |
| `simpleline_place_t__id` | `0x101176b0` | `0x1011da10` | 6 / 6 | 2 | identical logic (same .data slot; layout shift only) |

No export shows a behavior logic difference. 17 normalized diff lines total. Running total if
merged: 413 ida32.dll exports compared across all rounds; the logic-differing set remains six
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`).

## Per-function evidence

### lochist_t_seek (ida32 0x1000b4d90, ida.dll 0x1000b8570) - 0 diff lines
- Both bodies are the shared `return 0;` stub named `lochist_entry_t_deserialize`; the metadata
  comment shows the same alias family at one address in both builds (`lochist_t_back/fwd/get/
  init/seek`, `simpleline_place_t__rebase`, `tiplace_t__rebase`). No code difference.

### idaplace_t__touval (ida32 0x1000a2920, ida.dll 0x100095900) - 7 diff lines
- Both: `return *(ea_t *)(param_1 + 0x10);` - the only real difference is the width of the
  `+0x10` place field, `undefined4` in ida32 vs `undefined8` in ida.dll (`ea_t`).
- The remaining diff lines are the metadata name list: ida32 lists `idaplace_t__toea`,
  `idaplace_t__touval` and `simpleline_place_t__touval` at the one address, ida.dll only the
  first two (see next entry). Instruction count 920 vs 921.

### idaplace_t__id (ida32 0x1000a25f0, ida.dll 0x1000a5980) - 2 diff lines
- Both: `return <undefined4 global>;` - ida32 `0x101f51698`, ida.dll `0x101f6c698`.
- PE section mapping shows both slots are at the SAME `.data` section offset `0x5698`; the
  `.data` virtual base differs by `0x1b000` between the two images. Same object, layout only.
  Instruction count 911 vs 912.

### idaplace_t__name (ida32 0x1000a26f0, ida.dll 0x1000a5a80) - 0 diff lines
- Both: one-line `return &<constant string object>;` (build-specific address, normalized).
  Same shape, same return type. Instruction count 914 vs 915.

### simpleline_place_t__beginning (ida32 0x10117410, ida.dll 0x1011d770) - 0 diff lines
- Both: `return *(int *)(param_1 + 0x10) == 0;` - same 4-byte line-number field (not
  address-sized), same comparison. Instruction count 1717 vs 1718.

### simpleline_place_t__touval (ida32 0x1000a2920, ida.dll 0x1011dba0) - 6 diff lines
- Body identical in both: `return *(undefined4 *)(param_1 + 0x10);` (4-byte line number).
- All 6 diff lines come from naming/metadata: in ida32 this export is ICF-folded onto
  `idaplace_t__toea`/`idaplace_t__touval` at `0x1000a2920` (the 32-bit bodies are byte-identical),
  while in ida.dll it is a separate function at `0x1011dba0` (where `idaplace_t__toea` reads 8
  bytes, so they are not foldable). The resolved function name therefore differs
  (`idaplace_t__toea` vs `simpleline_place_t__touval`). Width-driven folding difference, no
  logic difference.

### simpleline_place_t__name (ida32 0x10117720, ida.dll 0x1011da80) - 0 diff lines
- Both: one-line `return &<constant string object>;`. Instruction count 1730 vs 1731.

### simpleline_place_t__id (ida32 0x101176b0, ida.dll 0x1011da10) - 2 diff lines
- Both: `return <undefined4 global>;` - ida32 `0x101f516c8`, ida.dll `0x101f6c6c8`.
- Both slots at the same `.data` offset `0x56c8` (section base shift `0x1b000`, as above). Same
  object, layout only. Instruction count 1727 vs 1728.

## Provenance

- All eight fresh ida.dll decompilations are byte-identical after normalization to the stored
  `dll-decomp` evidence files (8/8 `identical`).
- All eight fresh ida32.dll decompilations resolved to the expected export address
  (`OK <name> -> <name or folded alias> @ <addr>` for 8/8); the only folded aliases are
  `idaplace_t__touval` (= `idaplace_t__toea`) and `simpleline_place_t__touval` (same address in
  ida32), both explained above.
- Instruction-count metadata differs by exactly one in all eight pairs (ida32 one less),
  consistent with the extra wide-address instruction in the 64-bit build.

## Artifacts

- Project: `zerg-work/ida32-w48/proj/ida32w48` (private).
- Decompiles: `zerg-work/ida32-w48/decomp32/`, `decomp64/`.
- Selection: `zerg-work/ida32-w48/derive_compared.py`; PE export check: `peexp.py`.
- Diff driver: `zerg-work/ida32-w48/diffall.py` + `normalize.py`; full diff text
  `zerg-work/ida32-w48/diff-report.txt`.
