# ida32-w85 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w85 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w85/ghidra-project` (`ida32w85`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w85/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w85/normalized/` (driver `scripts/diff_pairs.py`, results `diff-results.json`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project. Addresses below are the Ghidra-resolved export symbols (read from
the PE export directories at import); every ida.dll address matches the shared evidence file name.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching **exactly** `dll_<name>_<hexaddr>.c` in
`dll-decomp` (exact regex, so `set_error_data` cannot match `set_error_string_*.c`), drop the
seven known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop any
name with a whole-token mention in any `*findings*.md` file under `ida-re/evidence`, in any
report line outside the giant (>1000-char) ida.dll inventory lines, or in `swarm-board.md`.
43 names survived. The eight chosen are core SDK exports:

`set_dummy_name`, `set_merge_state`, `set_outfile_encoding_idx`, `set_parser_argv`,
`set_parser_option`, `set_stroff1`, `tinfo_errstr`, `value_repr_t__parse_value_repr`.

Each has **zero mentions** in every evidence `.md` and in the board, so none had been compared
before. None is in the logic-differing set.

## Method

Normalization: strip the `// requested`/`// resolved` headers and the decompiler's
`/* 0x...  N  name */` banner; neutralize VA-like hex tokens (`0x1xxxxxxxx`, keeping
`0x100000000` itself), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `LAB_`, `SUB_`, `PTR_`,
`thunk_FUN_`, `func_0x`, `code_r0x`, `*Ram`) and decompiler temporaries (`uVar1`, `iVar2`, ...).
Numbers, struct offsets, C types and stack-local offsets are kept so width/layout differences
stay visible. `raw` = changed lines (both sides) of the header-stripped unified diff; `diffA` =
after address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long/longlong`, `uint/ulong/ulonglong`, `dword/qword`, stack-local and
`local_` names).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| set_dummy_name | 0x100095730 | 0x100098630 | 75 | 19 | 17 | WIDTH-ONLY (EA param, kernel -0xc0 shift, inner struct member, 4- vs 8-byte loads) |
| set_merge_state | 0x10012b560 | 0x100131de0 | 6 | 0 | 0 | IDENTICAL after address normalization |
| set_outfile_encoding_idx | 0x1001ccd90 | 0x1001d5980 | 4 | 4 | 4 | WIDTH-ONLY (kernel -0xc0 shift) |
| set_parser_argv | 0x1002a8a40 | 0x1002b45c0 | 4 | 2 | 2 | WIDTH-ONLY (kernel -0xc0 shift) |
| set_parser_option | 0x1002a8b20 | 0x1002b46a0 | 8 | 2 | 2 | WIDTH-ONLY (kernel -0xc0 shift) |
| set_stroff1 | 0x10007c200 | 0x10007eb90 | 4 | 4 | 2 | WIDTH-ONLY (param widths, kernel -0xc0 shift) |
| tinfo_errstr | 0x100283730 | 0x10028f410 | 24 | 0 | 0 | IDENTICAL after address normalization |
| value_repr_t__parse_value_repr | 0x100180d20 | 0x100188440 | 68 | 8 | 8 | WIDTH-ONLY (value_repr_t field layout) |

Totals: 193 raw diff lines, 39 after address normalization, 35 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven. Eight new unique names; if merged the running total of
unique compared ida32 exports becomes 707.

## Per-function notes

- **set_dummy_name** (0x100095730 / 0x100098630; evidence
  `dll-decomp/dll_set_dummy_name_100098630.c`). Signature widens `undefined4/uint` ->
  `undefined8/ulonglong` (EA parameter). Kernel global `+0x5a8` vs `+0x668` (the known `-0xc0`
  shift) at three sites, the inner netnode-struct member `+0x38` vs `+0x40`, 4- vs 8-byte loads
  at the same `+0x20` element offset (`*(uint *)(VAR + 4)` vs `(ulonglong)VAR[4]`), and the
  stack-cookie global address (`_DAT_101f9c240` vs `_DAT_101fb7140`). Control flow, tree walk
  and all call targets correspond one-to-one.
- **set_merge_state** (0x10012b560 / 0x100131de0; evidence
  `dll-decomp/dll_set_merge_state_100131de0.c`). All six raw lines are addresses: the state
  global (`0x101fc2dd0` vs `0x101fddcc0`), the notifier callee, and the argument global; the
  guard `param_1 != state`, the `& 0xfffffffb` test and the store are identical.
- **set_outfile_encoding_idx** (0x1001ccd90 / 0x1001d5980; evidence
  `dll-decomp/dll_set_outfile_encoding_idx_1001d5980.c`). Two lines: kernel global `+0x558` vs
  `+0x618` (`-0xc0`); same negative/bounds check, same `0xb4` byte copy, same return values.
- **set_parser_argv** (0x1002a8a40 / 0x1002b45c0; evidence
  `dll-decomp/dll_set_parser_argv_1002b45c0.c`). One line: kernel global `+0x680` vs `+0x740`;
  the mutex lock/unlock and list handling are identical (the other raw line is a callee
  address).
- **set_parser_option** (0x1002a8b20 / 0x1002b46a0; evidence
  `dll-decomp/dll_set_parser_option_1002b46a0.c`). One line: kernel global `+0x680` vs `+0x740`;
  the rest of the raw diff is callee/goto-label addresses. Same lock, same compare callback,
  same refcount +-1.
- **set_stroff1** (0x10007c200 / 0x10007eb90; evidence
  `dll-decomp/dll_set_stroff1_10007eb90.c`). Signature `undefined4,undefined8,undefined4,
  undefined4` vs `undefined8,undefined8,undefined4,undefined8`, and the single forwarding call
  reads the kernel global at `+0x5a8` vs `+0x668` (`-0xc0`); same call, same `0x10` argument.
- **tinfo_errstr** (0x100283730 / 0x10028f410; evidence
  `dll-decomp/dll_tinfo_errstr_10028f410.c`). All 24 raw lines are addresses (switch cases and
  string-setup callees); after normalization the bodies are identical, including the buffer
  handling and the `qfree` path.
- **value_repr_t__parse_value_repr** (0x100180d20 / 0x100188440; evidence
  `dll-decomp/dll_value_repr_t__parse_value_repr_100188440.c`). Only one non-address hunk: in
  the `plVar12[2] == 9` branch both builds store the same four values (`uVar7` = 2 or 9,
  `0`, `-1`, `0`) into adjacent `value_repr_t` members, but ida32 uses 4-byte stores at
  `+0x14`/`+0xc`/`+4`/`+8` while ida uses 8-byte stores at `+0x10`/`+8`/`+4`/`+0xc` - the
  struct member layout differs between the 32- and 64-bit builds. Everything else in the
  68-line raw diff is call-target addresses.

## Provenance

My ida.dll decompiles were checked against the shared `dll-decomp` evidence files (all eight
exist). After address normalization the only differences are callee symbol names: the shared
files come from a project where internal callees carry names (`qfree`, `netnode_get_name`,
`get_aflags`), while my `-noanalysis` project shows them as `FUN_xxx`. There is no structural
difference - same calls, same arguments - so the evidence corroborates the ida side of every
pair.
