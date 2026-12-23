# ida32-w76 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w76 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w76/ghidra-project` (`ida32w76`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by
name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w76/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w76/normalized/` (driver `diff_pairs.py`; results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project (same convention as the report).

## Selection

`pick_candidates.py` checked all 1,896 names in `ida32-dll-exports.txt` against whole-token
mentions in every `ida32-*-findings.md` under `ida-re/evidence` (the already-compared list;
743 names matched, a conservative over-approximation of the merged union) and required
an exact ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`: 992 candidates
remained. The eight below were then re-checked with `verify_uncompared.py` against all 195
`*findings*.md` files in `ida-re/evidence` for whole-token mentions: seven have zero
mentions anywhere; `netnode_charshift` has one mention in `macho-core-findings.md`
(a callee reference from the Mach-O loader analysis, not an ida32 comparison). None of the
eight is among the seven known logic-differing exports (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`). All eight also appear in the report's ida.dll-only coverage
entries (F245-F248 document their 64-bit twins), but none was ever part of an ida32-vs-ida.dll
comparison, which is what this round adds.

The eight form a coherent netnode sup/char accessor slice: three thin wrappers
(`netnode_charshift`, `netnode_qsupstr_idx8`, `netnode_supdel_range_idx8`) and five bodies
that read or delete the per-node indexed sup arrays (`netnode_charval_idx8`,
`netnode_supdel_idx8`, `netnode_suplast_idx8`, `netnode_supnext_idx8`,
`netnode_supprev_idx8`).

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames. Numbers,
struct offsets and C types are kept so width/layout differences stay visible.
`raw` = changed lines (both sides) of the un-normalized unified diff; `diffA` = after
address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long`, `uint/ulong`, dword/qword memory ops).

Export addresses below were independently re-read from the PE export directories with
pefile and match the Ghidra-resolved symbols exactly.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| netnode_charshift | 0x100356350 | 0x100363e80 | 8 | 6 | 4 | WIDTH-ONLY |
| netnode_charval_idx8 | 0x100356390 | 0x100363ec0 | 34 | 24 | 20 | WIDTH-ONLY (32-bit node values) |
| netnode_qsupstr_idx8 | 0x100356950 | 0x100364480 | 8 | 6 | 4 | WIDTH-ONLY |
| netnode_supdel_idx8 | 0x100356a90 | 0x1003645d0 | 66 | 46 | 40 | WIDTH-ONLY (key width + inlining) |
| netnode_supdel_range_idx8 | 0x100356af0 | 0x100364630 | 8 | 6 | 4 | WIDTH-ONLY |
| netnode_suplast_idx8 | 0x100356b80 | 0x1003646c0 | 136 | 128 | 120 | WIDTH-ONLY (32-bit node values) |
| netnode_supnext_idx8 | 0x100356bc0 | 0x100364700 | 93 | 79 | 73 | WIDTH-ONLY (32-bit node values) |
| netnode_supprev_idx8 | 0x100356c10 | 0x100364750 | 93 | 79 | 73 | WIDTH-ONLY (32-bit node values) |

Totals: 446 raw diff lines, 374 after address normalization, 338 after width unification.
All eight are width-only; **no new logic difference** was found. The logic-differing set
stays at seven.

## Residual differences (all width/layout/inlining)

- Kernel object base offset `+0x5e8` (ida32) vs `+0x6a8` (ida.dll) everywhere - the known
  `+0xc0` shift from 32-bit vs 64-bit pointer members (all eight).
- First parameters are 4-byte in ida32 and 8-byte in ida.dll (`undefined4`/`int`/`uint` vs
  `undefined8`/`longlong`): node numbers and EAs are `nodeidx_t`/`ea_t`, 32-bit in the ida32
  build (all eight).
- Inner netnode layout: the value-array pointer is field 0 in ida32 (`*puVar1`) but field 1
  with fallback to field 0 in ida.dll (`plVar1[1]`, `if (lVar5 == 0) lVar5 = *plVar1`);
  the key buffer sits at `+0x2d` vs `+0x35` (`+8`) and the journal flag at `+0x1744` vs
  `+0x1764` (charval_idx8, supdel_idx8, suplast/supnext/supprev_idx8).
- Per-node values are `nodeidx_t`-sized: ida32 always reads/writes a 4-byte value and
  byteswaps it, while ida.dll branches on the "8-byte values" flag `*(byte *)(node + 0x1760)
  & 2` and reads/writes 8 or 4 bytes accordingly, and uses an element-size byte at
  `+0x16f9` for its record-length check (charval_idx8, suplast/supnext/supprev_idx8).
- `netnode_supdel_idx8`: ida32 builds the key inline (tag 6/7, 4-byte node number,
  `+0x34/+0x35` fields); ida.dll sets tag 10, calls the out-of-line key builder
  `func_0x0001003b3bd0`, stores an 8-byte node number at `plVar2[7]`, then bumps the u16
  key length with an overflow `abort()/swi(3)` guard. Same delete logic and same
  `must_journal` branch with an optional journal buffer; the difference is the 8-byte key
  encoding plus inlining.
- Callee and global addresses differ by the usual image shift (e.g. `FUN_1015f1480` vs
  `FUN_101608c50`, `pcRam...101fcac40` vs `pcRam...101fe5b30`), and instruction-count
  comments differ by one - decompiler metadata, not code.
- Return type `char`/`uint` vs `ulonglong` and casts such as
  `(ulonglong)-(uint)((param_3 & 0x200) != 0)` vs `-(ulonglong)((param_3 & 0x200) != 0)`
  evaluate identically.

## Provenance

All eight ida.dll-side decompiles match their recorded `dll-decomp` evidence files after
the 2-line header: seven byte-identical and `netnode_supnext_idx8` differing only in one
symbol label (`FUN_101609580` in the evidence vs `func_0x000101609580` freshly; same target
0x101609580, same body), confirming the same functions were compared. `check_provenance.py`
records the check.
