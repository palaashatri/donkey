# ida32-w86 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w86 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w86/ghidra-project` (`ida32w86`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w86/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w86/normalized/` (driver `scripts/diff_pairs.py`, results `diff-results.json`,
selection `scripts/select.py`, un-compared check `scripts/verify_uncompared.py`).
Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project. Addresses below are the Ghidra-resolved export symbols (read from
the PE export directories at import); every ida.dll address matches the shared evidence file name.

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching **exactly** `dll_<name>_<hexaddr>.c` in
`dll-decomp` (exact regex, so e.g. `set_qerrno` cannot match a longer name), drop the seven known
logic-differing exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop any name with a
whole-token mention in any `*findings*.md` file under `ida-re/evidence`, in any report line
outside the giant (>1000-char) ida.dll inventory lines, or in `swarm-board.md`.
35 names survived. A second, stricter check (`scripts/verify_uncompared.py`) re-scanned every
`.md` under `ida-re/evidence` recursively for the eight chosen names:

| export | in any findings/evidence .md | in board | in report (short lines) |
|---|---|---|---|
| hexplace_t__makeplace | none | no | none |
| lochist_t_init | none | no | none |
| set_qerrno | none | no | none |
| term_process | none | no | none |
| throw_idc_exception | none | no | none |
| til_next_macro | none | no | none |
| unlock_dbgmem_config | none | no | none |
| user2str | none | no | none |

The only report occurrences of these names are inside the giant ida.dll export-inventory lines
(never in an F entry), so none had been compared before. None is in the logic-differing set.
The eight chosen are core SDK exports: a decompiler place factory, the navigation-history
constructor, the qerrno accessor, process termination, IDC exception throwing, TIL macro
iteration, the dbgmem config lock, and user-string decoding.

## Method

Normalization: strip the `// requested`/`// resolved` headers and the decompiler's single-line
`/* 0x...  N  name */` banner; neutralize VA-like hex tokens (`0x1xxxxxxxx`, keeping
`0x100000000` itself), address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `LAB_`, `SUB_`, `PTR_`,
`thunk_FUN_`, `func_0x`, `code_r0x`, `*Ram`) and decompiler temporaries (`uVar1`, `iVar2`, ...).
Numbers, struct offsets, C types and stack-local offsets are kept so width/layout differences
stay visible. `raw` = changed lines (both sides) of the header-stripped unified diff; `diffA` =
after address normalization; `diffW` = residual after a second pass unifying scalar widths
(`undefined4/8`, `int/long/longlong`, `uint/ulong/ulonglong`, `dword/qword`, stack-local and
`local_` names). `prov` = residual between the shared `dll-decomp` ida.dll evidence file and my
ida.dll decompile after address normalization.

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | prov | verdict |
|---|---|---|---|---|---|---|---|
| hexplace_t__makeplace | 0x100119340 | 0x10011f7a0 | 12 | 10 | 8 | 0 | WIDTH-ONLY (4- vs 8-byte fields of the 0x20-byte place_t object) |
| lochist_t_init | 0x1000b4d90 | 0x1000b8570 | 16 | 16 | 16 | 0 | IDENTICAL logic (`return 0;`); all 16 lines are the ICF alias banner |
| set_qerrno | 0x1003a5070 | 0x1003b4090 | 0 | 0 | 0 | 0 | IDENTICAL |
| term_process | 0x1003ab950 | 0x1003ba970 | 0 | 0 | 0 | 0 | IDENTICAL |
| throw_idc_exception | 0x10004b9f0 | 0x10004c290 | 8 | 0 | 0 | 0 | IDENTICAL after address normalization |
| til_next_macro | 0x10027a170 | 0x100285d80 | 6 | 0 | 0 | 0 | IDENTICAL after address normalization |
| unlock_dbgmem_config | 0x1000bd3a0 | 0x1000c0c40 | 4 | 4 | 4 | 0 | WIDTH-ONLY (kernel -0xc0 shift, inner member +0x298 vs +0x2a0) |
| user2str | 0x100417180 | 0x1004260e0 | 0 | 0 | 0 | 0 | IDENTICAL |

Totals: 46 raw diff lines, 30 after address normalization, 28 after width unification
(16 of those are the alias banner of `lochist_t_init`, not code). All eight are width-only or
identical; **no new logic difference** was found. The logic-differing set stays at seven.
Eight new unique names; if merged the running total of unique compared ida32 exports becomes 715.

## Per-function notes

- **hexplace_t__makeplace** (0x100119340 / 0x10011f7a0; evidence
  `dll-decomp/dll_hexplace_t__makeplace_10011f7a0.c`). Both builds allocate the same 0x20-byte
  object with `qalloc_or_throw(0x20)`, store 0 at +8, the vtable-like `&UNK_...` at +0, install
  `param_4` at +8, and run the same `(*param_2[0]+0x40)` / `+0x48` virtual calls with the same
  `-1` fallback and the same `-iVar1 & param_3` result. The only residual diff is field width:
  ida32 writes 4-byte sentinels `0xffffffff` at +0x10/+0x18 and 4-byte values there, while ida
  writes 8-byte `-1` and 8-byte values at the same logical fields (and takes `param_3` as
  `ulonglong` instead of `uint`) - the address-sized members of `place_t`.
- **lochist_t_init** (0x1000b4d90 / 0x1000b8570; evidence
  `dll-decomp/dll_lochist_t_init_1000b8570.c`). Both bodies are exactly `return 0;`. The
  function is ICF-folded with the same seven exports in both builds (lochist_entry_t_deserialize,
  lochist_t_back, lochist_t_fwd, lochist_t_get, lochist_t_seek, simpleline_place_t__rebase,
  tiplace_t__rebase) - the multi-line alias banner is the only diff text (module offsets
  `0xb4d90` vs `0xb8570` and export ordinals each +1 in ida.dll); the normalizer strips only
  single-line banners, so these 16 lines survive as an artifact, not a code difference.
- **set_qerrno** (0x1003a5070 / 0x1003b4090; evidence `dll-decomp/dll_set_qerrno_1003b4090.c`).
  Zero diff lines: same TLS indirection (`GS:[0x58]`, `__tls_index`, slot +0x108), same
  get/set split on `param_1 == -1`, same return values.
- **term_process** (0x1003ab950 / 0x1003ba970; evidence `dll-decomp/dll_term_process_1003ba970.c`).
  Zero diff lines: `TerminateProcess(handle, 0xff)`, on failure `GetLastError()` with the
  `error == 6` early return, else `CloseHandle`, same return values.
- **throw_idc_exception** (0x10004b9f0 / 0x10004c290; evidence
  `dll-decomp/dll_throw_idc_exception_10004c290.c`). All 8 raw lines are addresses (the
  `find_idc_class` callee, one `func_0x...` stub, one `FUN_...` callee); the body is
  one-to-one: `idcv_object`, `free_idcv`, same idcv tag bytes (2 then 7), same
  `set_idcv_attr(..., &UNK_..., auStack, 0)`, same `set_qerrno(0x5a)`, same second `free_idcv`.
- **til_next_macro** (0x10027a170 / 0x100285d80; evidence
  `dll-decomp/dll_til_next_macro_100285d80.c`). All 6 raw lines are `func_0x...` stub
  addresses; identical logic with the same struct offsets (+0x48, +0x20, +0x14), same
  bounds test `uVar3 < in_RAX`, same out-parameters and `CONCAT71` boolean return.
- **unlock_dbgmem_config** (0x1000bd3a0 / 0x1000c0c40; evidence
  `dll-decomp/dll_unlock_dbgmem_config_1000c0c40.c`). Kernel global `+0x5a8` vs `+0x668`
  (the known `-0xc0` shift) at both read and write, and the counter member `+0x298` vs
  `+0x2a0` (8-byte shift inside the dbgmem config struct); same `0 < n` guard, same
  decrement, same `void` return.
- **user2str** (0x100417180 / 0x1004260e0; evidence `dll-decomp/dll_user2str_1004260e0.c`).
  Zero diff lines: same negative-length trap
  (`interr(0x4c9)` + `swi(3)`, `under_debugger` branch), same `\`-escape handling through
  `back_char`, same truncation/termination tail.

## Provenance

My ida.dll decompiles were checked against the shared `dll-decomp` evidence files (all eight
exist - see the Selection survivor list). `prov = 0` for all eight: after address
normalization my ida.dll decompiles are line-identical to the shared evidence files, so the
evidence corroborates the ida side of every pair. The ida32-side addresses come from
`ida32.dll`'s own export directory in my private project; the ida-side addresses match the
shared evidence file names exactly.
