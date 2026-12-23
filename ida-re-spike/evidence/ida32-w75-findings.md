# ida32-w75 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w75 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w75/ghidra-project` (`ida32w75`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by
name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w75/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w75/normalized/` (driver `diff_pairs.py`; results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project (same convention as the report).

## Selection

`zerg-work/ida32-w75/pick_candidates.py` checked every one of the 1,896 names in
`ida32-dll-exports.txt` against whole-token mentions in all `ida32-*-findings.md` files
under `ida-re/evidence` (the already-compared list; 735 names matched, a conservative
over-approximation of the merged union) and required an ida.dll evidence file
`dll_<name>_<addr>.c` in `dll-decomp`: 1,000 candidates remained. Each of the eight below
was then re-checked with `verify_uncompared.py` against **all** 194 `*findings*.md` files in
`ida-re/evidence` for whole-token mentions: none appears in any ida32 comparison
write-up (the few mentions elsewhere - elf-core/loader-body for `base2file`,
ida-w5 for `del_segment_translations`, procs-body for `calc_dataseg`/`copy_sreg_ranges` -
are callee references from other modules' analysis, not ida32 comparisons). None of the
eight is among the seven known logic-differing exports (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`).

The eight form an address-space / segment-state core slice: file-offset <-> EA mapping
(`base2file`, `get_fileregion_ea`, `get_fileregion_offset`), segment translations, data
segment calculation, fixup size, sreg ranges and stack-pointer delta.

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`,
`code_r0x`, `func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames.
Numbers, struct offsets and C types are kept so width/layout differences stay visible.
`raw` = changed lines (both sides) of the un-normalized unified diff; `diffA` = after
address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long`, `uint/ulong`, dword/qword memory ops).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| base2file | 0x1002520f0 | 0x10025d5d0 | 30 | 16 | 8 | WIDTH-ONLY |
| get_fileregion_ea | 0x100252dc0 | 0x10025e260 | 22 | 18 | 14 | WIDTH-ONLY |
| get_fileregion_offset | 0x100252e80 | 0x10025e320 | 20 | 16 | 8 | WIDTH-ONLY |
| del_segment_translations | 0x100204b70 | 0x10020ed50 | 68 | 46 | 38 | WIDTH-ONLY (offsets + helper inlining) |
| calc_dataseg | 0x1000b9f70 | 0x1000bd600 | 29 | 15 | 15 | WIDTH-ONLY |
| calc_fixup_size | 0x10009a9e0 | 0x10009db10 | 8 | 4 | 4 | WIDTH-ONLY |
| copy_sreg_ranges | 0x100106a20 | 0x10010c960 | 14 | 4 | 4 | WIDTH-ONLY |
| get_spd | 0x10024bdb0 | 0x100256e20 | 10 | 8 | 6 | WIDTH-ONLY |

Totals: 201 raw diff lines, 127 after address normalization, 97 after width unification.
All eight are width-only; **no new logic difference** was found. The logic-differing set
stays at seven.

## Residual differences (all width/layout/inlining)

- Kernel object base offset `+0x5a8` (ida32) vs `+0x668` (ida.dll) everywhere - the known
  +0xc0 shift from 32-bit vs 64-bit pointer members (base2file, get_fileregion_ea,
  get_fileregion_offset, del_segment_translations, calc_dataseg, calc_fixup_size,
  copy_sreg_ranges, get_spd).
- Inner container offsets shift with it: file-region array `+0x878` vs `+0x940`
  (get_fileregion_ea/offset), fixup descriptor `+0x560` vs `+0x620` (calc_fixup_size),
  sreg range set `+0x608` vs `+0x6c8` (copy_sreg_ranges), journal flag `+0x1744` vs
  `+0x1764` (del_segment_translations).
- Address-valued struct fields are 4 bytes in ida32 and 8 in ida.dll: `param_1+8` vs
  `param_1+0x10` (calc_dataseg), `piVar5+2`/`plVar5[2]` region base, `*(VAR+4)` vs
  `*(VAR+8)` sp delta (get_spd), int vs longlong return of get_fileregion_ea.
- 32-bit vs 64-bit arithmetic/sign-extension: `(int)uVar5 < 1` vs `(longlong)uVar5 < 1`,
  `(uint)(VAR[1] - *VAR) * VAR` vs `(VAR[1] - *VAR) * VAR` (base2file,
  get_fileregion_ea/offset).
- del_segment_translations: ida32 inlines the netnode key builder (u16 length, byteswapped
  node number, tag 0x53), while ida.dll calls it out of line (`func_0x0001003b3bd0`) and
  carries its bounds-check `abort()/swi(3)` path; both then do the same must_journal
  branch, call the same worker with 0 or a journal buffer, and free it. Same logic.
- Stack frame sizes and stack-canary globals differ (`auStack_58[32]` vs
  `auStack_68[32]+auStack_48[32]`, `_DAT_101f9c240` vs `_DAT_101fb7140`).
- Control flow, branch structure, compared fields and all constants (0x10000, 0x50, 0x54,
  0x53, 0x7fff, 0xffff7fff, 0xf, 0x10, 0x14, 0x18, -1) are identical in every pair.

## Provenance

All eight ida.dll-side decompiles match their recorded `dll-decomp` evidence files: seven
byte-identical after the 2-line header, and `calc_dataseg` differs only in one symbol label
(`get_refinfo` in the evidence vs `func_0x0001000c3fe0` freshly; same target 0x1000c3fe0,
same body), confirming the same functions were compared.
