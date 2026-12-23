# ida32-w47: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w47 (swarm worker under the coordinator). Scope: eight core exports not compared in
any earlier round: `simpleline_place_t__clone`, `simpleline_place_t__equals`,
`simpleline_place_t__adjust`, `simpleline_place_t__copyfrom`, `simpleline_place_t__ending`,
`idaplace_t__ending`, `idaplace_t__prev`, `tiplace_t__name`.

Selection was verified before use against the already-compared list derived from every
`ida32*findings.md`, every `ida-w*-findings.md` and the report
`ida-re/report/ida-pro-reverse-engineering.md` (whole-word search): each of the eight is present
in `ida32-dll-exports.txt`, has an exact-name ida.dll evidence file in `dll-decomp/`
(`dll_<name>_100xxxxx.c`), and appears in none of those sources (397 unique exports compared
before this round). The derivation script is `derive_compared.py` in the private workspace; an
independent PowerShell whole-word re-check of the eight names against those same files printed
`NOT PRESENT (ok)` for all eight.

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w47\proj\ida32w47`, ONE import
   each of `ida32.dll` and `ida.dll` from `C:\Program Files\IDA Professional 9.3\` (`-noanalysis`,
   PeLoader, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).
2. One `-process -noanalysis -readOnly` run per DLL with `DecompileSelected.java` (scriptPath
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
| `simpleline_place_t__clone` | `0x100117420` | `0x10011d780` | 17 / 17 | 0 | identical |
| `simpleline_place_t__equals` | `0x100117530` | `0x10011d890` | 9 / 9 | 0 | identical |
| `simpleline_place_t__adjust` | `0x1001173f0` | `0x10011d750` | 10 / 10 | 0 | identical |
| `simpleline_place_t__copyfrom` | `0x100117490` | `0x10011d7f0` | 8 / 8 | 0 | identical |
| `simpleline_place_t__ending` | `0x100117850` | `0x10011dbc0` | 8 / 8 | 0 | identical |
| `idaplace_t__ending` | `0x1000a22a0` | `0x1000a5620` | 9 / 9 | 6 | width-only (address size + known kernel shift) |
| `idaplace_t__prev` | `0x1000a2720` | `0x1000a5ab0` | 9 / 9 | 8 | width-only (address size) |
| `tiplace_t__name` | `0x1001210b0` | `0x1001275a0` | 6 / 6 | 0 | identical |

No export shows a behavior logic difference. 14 normalized diff lines total. Running total: 405
ida32.dll exports compared across all rounds; the logic-differing set is still six
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`).

## Per-function evidence

### simpleline_place_t__clone (ida32 0x100117420, ida.dll 0x10011d780) - 0 diff lines
- Both: `qalloc_or_throw(0x18)`, null check, install base vtable then overwrite with the
  simpleline vtable, copy 4 bytes from `+8` and 4 bytes from `+0x10`. Same 0x18 allocation size
  and same 4-byte line-number field in both builds (the line number is not address-sized).

### simpleline_place_t__equals (ida32 0x100117530, ida.dll 0x10011d890) - 0 diff lines
- Both: compare the 4-byte line number at `+0x10`; return `0xffffff00` when less, else
  `(a <= b)`. Same magic constant and same 4-byte field.

### simpleline_place_t__adjust (ida32 0x1001173f0, ida.dll 0x10011d750) - 0 diff lines
- Both: if `*(u64 *)(ctx + 8) <= (u64)*(u32 *)(place + 0x10)` then zero the 4-byte fields at
  `+0x10` and `+8`. Same 64-bit bound read, same 4-byte field writes.

### simpleline_place_t__copyfrom (ida32 0x100117490, ida.dll 0x10011d7f0) - 0 diff lines
- Both: copy 4 bytes `+0x10` and 4 bytes `+8` from source place to destination place.

### simpleline_place_t__ending (ida32 0x100117850, ida.dll 0x10011dbc0) - 0 diff lines
- Both: `uVar1 = *(longlong *)(param_2 + 8) - 1;` then return
  `CONCAT71(uVar1 >> 8, uVar1 <= *(uint *)(param_1 + 0x10))`. Same 64-bit line count, same 4-byte
  line field, same byte-assembly idiom.

### idaplace_t__ending (ida32 0x1000a22a0, ida.dll 0x1000a5620) - 6 diff lines
- Structure identical in both: `return next-helper(kernel_eas[i], *(ea_t *)(place + 0x10)) == -1;`
- Differences, all width/address related:
  - callee result `int iVar1` (ida32) vs `longlong lVar1` (ida.dll) - the helper returns an
    address-sized value;
  - the `+0x10` place field is read as `undefined4` (ida32) vs `undefined8` (ida.dll) - `ea_t`
    width;
  - the kernel-array base is `GLOBDAT + 0x5a8` (ida32) vs `GLOBDAT + 0x668` (ida.dll): exactly the
    documented `+0xc0` kernel-struct shift of the 32-bit build (0x668 - 0xc0 = 0x5a8).
- The metadata instruction count differs by one (907 vs 908), consistent with the extra
  wide-address instruction.

### idaplace_t__prev (ida32 0x1000a2720, ida.dll 0x1000a5ab0) - 8 diff lines
- Both: `uVar1 = helper(*(ea_t *)(place + 0x10)); *(ea_t *)(place + 0x10) = uVar1; return 1;`
- Differences, all width related: the `+0x10` field and the local are 4 bytes in ida32, 8 bytes in
  ida.dll; the decompiler-inferred return type is `undefined4` vs `undefined1` (both bodies return
  the constant 1, so this is a return-register inference artifact, not behavior).
- Metadata instruction count 916 vs 917 (one more instruction in the 64-bit build).

### tiplace_t__name (ida32 0x1001210b0, ida.dll 0x1001275a0) - 0 diff lines
- Both: a one-line body returning the address of a constant string object (`&UNK_...`; the two
  addresses are build-specific and normalized). Same shape in both builds.

## Provenance

- All eight fresh ida.dll decompilations are byte-identical after normalization to the stored
  `dll-decomp` evidence files (8/8 `identical`).
- All eight fresh ida32.dll decompilations resolved to the expected named exports
  (`OK <name> -> <name> @ <addr>` for 8/8).

## Artifacts

- Project: `zerg-work/ida32-w47/proj/ida32w47` (private).
- Decompiles: `zerg-work/ida32-w47/decomp32/`, `decomp64/`.
- Selection script: `zerg-work/ida32-w47/derive_compared.py`.
- Diff driver: `zerg-work/ida32-w47/diffall.py` + `normalize.py`; full diff text
  `zerg-work/ida32-w47/diff-report.txt`.
