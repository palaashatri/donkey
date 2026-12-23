# ida32-w78 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w78 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w78/ghidra-project` (`ida32w78`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w78/decomp-ida32` and `decomp-ida` (logs `decomp-ida32.log`,
`decomp-ida.log`, `import-*.log`); normalized diffs in `zerg-work/ida32-w78/normalized/`
(driver `diff_pairs.py`; results `diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project (same
convention as the report).

## Selection

Checked all 1,896 names in `ida32-dll-exports.txt` against whole-token mentions in every
`ida32*findings*.md` under `ida-re/evidence` **and** the report's 113 ida32 F-entry blocks
(a conservative over-approximation of the merged union: 921 names covered), and required an
exact ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`: 907 candidates remained.
The eight below were then re-checked with `verify_uncompared.py` against all 199
`*findings*.md` files in `ida-re/evidence`: **zero mentions** for every one of the eight.
None is among the seven known logic-differing exports (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`).

The eight span four independent subsystems: base64 codec (`base64_decode`,
`base64_encode`), IDC expression evaluator (`eval_expr_long`, `eval_idc_snippet`), lexer
lifecycle (`create_lexer`, `destroy_lexer`), event loop (`event_source_dispatch`) and time
formatting (`format_timestamp`).

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames. Numbers, struct
offsets and C types are kept so width/layout differences stay visible. `raw` = changed lines
(both sides) of the un-normalized unified diff; `diffA` = after address normalization;
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, dword/qword memory ops).

Export addresses below were independently re-read from the PE export directories with
pefile (`pe_addr_check.py`) and match the Ghidra-resolved symbols exactly.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| base64_decode | 0x101611a40 | 0x101629220 | 10 | 0 | 0 | IDENTICAL after address normalization |
| base64_encode | 0x101611b60 | 0x101629340 | 8 | 0 | 0 | IDENTICAL after address normalization |
| eval_expr_long | 0x10033eac0 | 0x10034c520 | 35 | 13 | 9 | WIDTH-ONLY (32-bit long / pointer size) |
| eval_idc_snippet | 0x10033e080 | 0x10034bad0 | 34 | 4 | 4 | EFFECTIVELY IDENTICAL (addresses: cookie, strings, callees) |
| create_lexer | 0x10034e650 | 0x10035c110 | 8 | 0 | 0 | IDENTICAL after address normalization |
| destroy_lexer | 0x10034e6c0 | 0x10035c180 | 30 | 2 | 2 | EFFECTIVELY IDENTICAL (instruction-count comment only) |
| event_source_dispatch | 0x1003bb880 | 0x1003ca890 | 4 | 2 | 2 | EFFECTIVELY IDENTICAL (instruction-count comment only) |
| format_timestamp | 0x101605e60 | 0x10161d630 | 16 | 4 | 4 | EFFECTIVELY IDENTICAL (addresses: cookie, strings, callee) |

Totals: 145 raw diff lines, 25 after address normalization, 21 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven.

## Per-export notes

### base64_decode (ida32 0x101611a40, ida 0x101629220) - 0 diffA lines
- Same decode loop, same alphabet lookup `*(uint *)(&UNK_... + bVar4 * 4)` with the
  `< 0` skip test and `uVar7 = uVar7 << 6 | ...` accumulation; only the alphabet-table
  address (`UNK_101d4d140` vs `UNK_101d66db0`), the code label and the resolved address
  differ. Byte-identical after address normalization.

### base64_encode (ida32 0x101611b60, ida 0x101629340) - 0 diffA lines
- Same two alphabet lookups with identical shift/mask expressions
  (`>> ((byte)lVar7 & 0x3f) & 0x3f`, `<< (6U - (char)iVar9 & 0x1f) & 0x3f`); only the
  alphabet-table address and the output-append callee address differ
  (`FUN_10002e720` vs `FUN_10002e830`, same signature). Byte-identical after address
  normalization.

### eval_expr_long (ida32 0x10033eac0, ida 0x10034c520) - 13 diffA / 9 diffW lines
- Signature `undefined4 *param_1, undefined4 param_2` vs `longlong *param_1,
  undefined8 param_2`: the out-value pointer and the EA argument are pointer-sized
  (4 vs 8 bytes).
- idcv union payload on the stack: ida32 pre-masks the 8-byte slot
  `uStack_38 = uStack_38 & 0xffffffff00000000` because its `long` member is 4 bytes and the
  following store `uStack_48 = param_2` fills only the low half; ida.dll assigns the whole
  8-byte member `lStack_38 = lVar3` (0). Same variant initialization (`auStack_40[0] = 2`).
- Result store `*param_1 = (undefined4)uStack_38` (4-byte long) vs `*param_1 = lStack_38`
  (8-byte long).
- Everything else matches: same mutex lock/unlock, same plugin-table bounds check, same
  vtable call at `+0x40`, same `eval_idc_snippet` call, same `idcv_long`/`free_idcv`, same
  branches and returns.

### eval_idc_snippet (ida32 0x10033e080, ida 0x10034bad0) - 4 diffA lines
- Same body: same mutex global (`uRam_...`), same `qsnprintf(auStack_68,0x10,...)`, same
  two `FUN_...` calls that append name/value, same second lock/unlock, same
  `qmutex_lock`/`qmutex_unlock` sequence.
- Residual after normalization: the instruction-count comment (414 vs 415) and the stack
  cookie line `_DAT_101f9c240 ^ (ulonglong)auStack_b8` vs `_DAT_101fb7140 ^ ...` - the
  `__security_cookie` global lives at a different address in each image. All other
  differences are string-constant and callee addresses.

### create_lexer (ida32 0x10034e650, ida 0x10035c110) - 0 diffA lines
- Same allocation size `0x2e0` and same five-argument initializer call
  (`FUN_100346da0` vs `FUN_100354860`, same signature); only callee addresses differ.
  Byte-identical after address normalization.

### destroy_lexer (ida32 0x10034e6c0, ida 0x10035c180) - 2 diffA lines
- Same teardown order and same eight calls (each just relocated: `FUN_10034be30`/
  `FUN_10034e5c0`/`FUN_1000627f0`/`FUN_1003473a0`/`FUN_1000364e0`/`FUN_1003472f0`/
  `FUN_100347420`/`func_0x0001015e02a4` vs their ida.dll twins), same field offsets
  `+0x2a8`, `+0x298`, `+0xf8`, `+0x70`, `+0x60`, `+0x38` and same `0x2e0` free size.
  Residual is the instruction-count comment (328 vs 329) only.

### event_source_dispatch (ida32 0x1003bb880, ida 0x1003ca890) - 2 diffA lines
- One-line body in both builds; residual is the instruction-count comment (415 vs 416)
  only.

### format_timestamp (ida32 0x101605e60, ida 0x10161d630) - 4 diffA lines
- Same `qsnprintf` calls with the same format semantics (`iStack_54 + 0x76c` for the year,
  `(param_3 & 0xffffffff) / 1000` for milliseconds), same static format strings at
  different addresses, same stack-cookie check/restore with the cookie global at a
  different address, same epilogue callee relocated (`FUN_1015e03c0` vs `FUN_1015efaf0`).
  Residual: the instruction-count comment (488 vs 489) and the cookie-address line.

## Provenance

Each fresh ida.dll decompile was normalized and matched against the recorded `dll-decomp`
evidence file `dll_<name>_<addr>.c`: all eight are identical to their evidence file after
normalization (`diff-results.json`, `provenance: identical`). Same functions, same bodies.

## Justification of verdicts

Every residual non-width line was one of: (a) a relocated callee or data address
(`FUN_`/`UNK_`/string/alphabet table/cookie global), (b) the decompiler's instruction-count
comment, or (c) a pointer-sized signature/union/store in `eval_expr_long` (4- vs 8-byte
`long`, EA and out-pointer). No branch, call, constant or memory access is present in one
build and missing in the other.

[done] eight exports compared (base64_decode, base64_encode, eval_expr_long,
eval_idc_snippet, create_lexer, destroy_lexer, event_source_dispatch, format_timestamp):
7 effectively identical/width-only; no new logic difference; logic-differing set stays at
seven.
