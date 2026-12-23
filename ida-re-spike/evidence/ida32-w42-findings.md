# ida32-w42: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w42 (swarm worker under coordinator zerg-20261222060908). Scope: eight core
exports not compared in any earlier round: `save_tinfo`, `deserialize_tinfo`, `get_tinfo_pdata`,
`get_named_type_tid`, `get_type_by_tid`, `get_stock_tinfo`, `set_sreg_at_next_code`,
`get_frame_retsize`.

Selection was verified before use: each name is present in `ida32-dll-exports.txt`, each has an
exact-name ida.dll evidence file in `dll-decomp/`, and none appears in any `ida32-*findings.md`
or in any ida32 comparison section of the report (checked against the full compared set of
357 unique exports, including the coordinator-only rounds F42/F124/F332/F372/F381/F385 that
are not mirrored in findings files).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w42\proj\ida32w42`, ONE
   import each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, 8 GB heap, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normdiff.ps1`, same rules as earlier rounds: `0x1XXXXXXXX`
   addresses, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `func_0x...`, `_?DAT_...`, `xRam...`,
   `param_N`, `local_...`, `iStack_...` -> placeholders; whitespace collapsed; diff-report per
   function). "Diff lines" = +/- lines excluding diff headers.
4. Provenance: seven of the eight fresh ida.dll decompilations are byte-identical after
   normalization to the stored `dll-decomp` evidence files; `set_sreg_at_next_code` differs by
   one line only (`func_0x00010007c820` unresolved in the fresh import vs `get_item_end` in the
   stored file) - same target, no semantic difference.
5. Auxiliary callee decompiles (same project, `aux32/`/`aux64/`) adjudicate the one large diff:
   ida32 forwarder target `FUN_100105320`, its setter callee `FUN_1000ff420`, and ida.dll
   helpers `FUN_100107900` and `FUN_100105090`.

## Summary

| export | ida32.dll address | ida.dll address | non-empty lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `save_tinfo` | `0x1000de790` | `0x1000e23b0` | 21 / 21 | 6 | width only |
| `deserialize_tinfo` | `0x1000ddbe0` | `0x1000e1800` | 35 / 35 | 6 | width only |
| `get_tinfo_pdata` | `0x1000de1e0` | `0x1000e1e00` | 175 / 175 | 8 | width only |
| `get_named_type_tid` | `0x1001f6cd0` | `0x100200440` | 27 / 27 | 12 | width only |
| `get_type_by_tid` | `0x1001f6db0` | `0x100200520` | 38 / 40 | 24 | width only |
| `get_stock_tinfo` | `0x1000de0c0` | `0x1000e1ce0` | 19 / 19 | 2 | width only |
| `set_sreg_at_next_code` | `0x100106ff0` (forwarder -> `FUN_100105320`) | `0x10010cf50` | 9 / 57 | 51 naive | equivalent (inlining only) |
| `get_frame_retsize` | `0x10024bc40` | `0x100256cb0` | 17 / 17 | 0 | identical |

No export shows a logic difference. Running total: 365 ida32.dll exports compared across all
rounds; the logic-differing set is still six (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`).

## Per-function evidence

### save_tinfo (ida32 0x1000de790, ida.dll 0x1000e23b0) - 6 diff lines
- Return/local type `int` vs `longlong` (tid width).
- Kernel context global `+0x5a8` vs `+0x668` (the known `-0xc0` shift), twice; the call shape
  and all six arguments to the worker are otherwise the same, including `300` (0x12c) and the
  `CONCAT44(VAR, PARAM)` sixth argument (a 32-bit tid in the ida32 build).

### deserialize_tinfo (ida32 0x1000ddbe0, ida.dll 0x1000e1800) - 6 diff lines
- Type-system object at kernel `+0x640` vs `+0x700` (same `-0xc0` shift), read and used twice.
- Kernel global shift in the worker call; all seven arguments identical.

### get_tinfo_pdata (ida32 0x1000de1e0, ida.dll 0x1000e1e00) - 8 diff lines
- Kernel global `+0x5a8` vs `+0x668` and type-system object `+0x640` vs `+0x700`.
- One struct-stride line: `VAR = VAR + 0x80` vs `VAR = VAR + 0x90` - the `udm_t` element
  stride (32-bit udm_t is 0x80 bytes, 64-bit is 0x90), the same stride seen in
  `udt_type_data_t__get_best_fit_member` (F497). Same loop bounds and same member access.

### get_named_type_tid (ida32 0x1001f6cd0, ida.dll 0x100200440) - 12 diff lines
- Return type `ulonglong` vs `undefined8` with `return VAR & 0xffffffff` vs `return VAR` - the
  tid is a 32-bit value in the ida32 build.
- `undefined4 *` vs `undefined8 *` local (type payload pointer) and kernel global shift.
- Same arguments to the type lookup (`*VAR, VAR, 0, 0`) and same call sites.

### get_type_by_tid (ida32 0x1001f6db0, ida.dll 0x100200520) - 24 diff lines
- Second parameter `uint` vs `ulonglong` (tid width); pointer locals `undefined4 *` vs
  `undefined8 *`; kernel global shift twice.
- The one structural hunk is the address-range buffer: ida32 reads an **8-byte** range as two
  dwords in one stack slot (`FUNC(*VAR, 0x1a, &uStackX_8, 8)` then
  `(uint)uStackX_8 <= PARAM && PARAM < uStackX_8._4_4_`), while ida.dll passes a **0x10-byte**
  buffer (`FUNC(*VAR, 0x1a, &STACK, 0x10)`) holding two 8-byte endpoints. This is `range_t`
  being 8 bytes (2 x 4) in ida32 and 16 bytes (2 x 8) in ida.dll - the same range-width
  consequence already documented for `rangeset_t_contains` (F446), not a logic change: both
  compare start <= tid < end.

### get_stock_tinfo (ida32 0x1000de0c0, ida.dll 0x1000e1ce0) - 2 diff lines
- Only the type-system object offset `+0x640` vs `+0x700`. Body otherwise identical.

### set_sreg_at_next_code (ida32 0x100106ff0, ida.dll 0x10010cf50) - 51 naive diff lines, adjudicated equivalent
- The ida32 export is a two-instruction forwarder:
  `FUN_100105320(*(undefined8 *)(lRam... + 0x5a8), param_1..4)` - it passes the database-info
  object (at kernel `+0x5a8`) into `FUN_100105320` @ `0x100105320`, which holds the whole body.
  In ida.dll the body is emitted directly in the export (no forwarder).
- Implementation-vs-implementation comparison of `FUN_100105320` (ida32) against the ida.dll
  export body: the same sequence - guard byte (`+0x78` vs `+0x80`), sreg-range resolution,
  `guard resolved != new_value`, the segment-range predicate (`+0x44/+0x48/+0x50`), the setter
  call, then the `0x600` flags test, `decode_insn`, `get_item_end`, and the
  `param_1 + 1, 0x28` mark call. Residual differences are the kernel shift and 4- vs 8-byte
  EAs.
- The resolution block is inlined in ida32 but is the out-of-line `FUN_100107900` in ida.dll;
  `FUN_100107900`'s body matches the ida32 inline block hunk for hunk (segment range test,
  `(seg[8] & 1)`/`+0x50` split, netnode tree at `+0x9e` vs `+0xa7` with 4- vs 8-byte elements,
  the inverted accept/fallback predicates, and the same `-1` sentinel). The setter callees are
  twins: `FUN_1000ff420` (ida32) vs `FUN_100105090` (ida.dll) share the same structure,
  `0x539` error message, `+0x310` vs `+0x3b8` container, and `0x11` vs `0x21` element stride.
- Verdict: same source, different inlining between builds; no behavioral difference.

### get_frame_retsize (ida32 0x10024bc40, ida.dll 0x100256cb0) - 0 diff lines
- Identical after address normalization (the stored ida.dll evidence is also identical).
