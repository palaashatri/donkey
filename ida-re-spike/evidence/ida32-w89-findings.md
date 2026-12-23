# ida32-w89 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w89 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w89/ghidra-project` (project `ida32w89`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w89/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w89/normalized/diff-results.json` (driver `scripts/diff_pairs.py`, selection
`scripts/select.py`, export-address verification `scripts/verify_export_addrs.py`,
evidence-twin check `scripts/check_evidence_twin.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000` in this project). Every ida.dll and ida32.dll address below was verified twice:
read from the Ghidra-resolved export symbols at import, and independently from the PE export
directories of both DLLs with a standalone reader (`verify_export_addrs.py`: all 16 matches).

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered (`scripts/select.py`): keep only names
with exactly one ida.dll evidence file matching exactly `dll_<name>_<hexaddr>.c` in `dll-decomp`,
where `<hexaddr>` equals that name's real address in ida.dll's PE export table; drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`); and drop any
name with a whole-token mention in any `*findings*.md` / `.md` under `ida-re/evidence`, in any
report line outside the giant (>1000-char) ida.dll inventory lines, or in `swarm-board.md`
(the already-compared list). 11 names survived; the eight picked are core SDK exports: a
netnode-backed flags sign toggler, five vault (license-vault) helpers and two vcred
(credential-registry) helpers.

## Results

Normalization: addresses (prefixed symbols `FUN_`/`UNK_`/`func_0x`/`lRam`/..., `0x`-prefixed and
bare image-range hex) replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */`
comment folded to `/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the
unified diff after that normalization.

| # | export | ida.dll addr | ida32.dll addr | diff lines | verdict |
|---|--------|-------------|----------------|-----------:|---------|
| 1 | toggle_sign | 0x10007ec10 | 0x10007c2d0 | 37 | width-only |
| 2 | vault_get_action_name | 0x10194ee80 | 0x1019374c0 | 0 | identical |
| 3 | vault_get_revision_postfix | 0x10194ef10 | 0x101937550 | 0 | identical |
| 4 | vault_is_valid_email | 0x10194ef40 | 0x101937580 | 6 | width-only |
| 5 | vault_is_valid_name | 0x10194f070 | 0x1019376b0 | 0 | identical |
| 6 | vcred_process_switch | 0x100374700 | 0x100365050 | 4 | width-only |
| 7 | vcred_reg_should_store_info | 0x100374860 | 0x1003651b0 | 0 | identical |
| 8 | vcred_write | 0x100374890 | 0x1003651e0 | 4 | width-only |

Totals: 51 changed diff lines across the eight; no non-width difference. The logic-differing
set stays at seven.

## Per-function evidence

1. **toggle_sign** (ida `0x10007ec10`, ida32 `0x10007c2d0`; 37 lines). Same body: read the
   kernel global, call the flags accessor pair, walk the netnode b-tree for the EA, and
   set/clear the `0x200000` aflag bit, then notify. Residual diffs: `param_1` declared
   `ulonglong` (ida) vs `uint` (ida32); kernel global `+0x668` vs `+0x5a8` and tree root
   `+0x4e8` vs `+0x4b8` (kernel-struct layout); b-tree key reads `plVar6[4]` (8-byte) vs
   `*(uint *)(plVar6 + 0x1c)` (4-byte) and the flags slot `plVar7[5]` vs `plVar7[4]`
   (pointer/EA-sized node fields); two internal code labels. All consistent with the 32-bit
   address-size build (F42), not logic.
2. **vault_get_action_name** (ida `0x10194ee80`, ida32 `0x1019374c0`; 0 lines). Fully identical:
   switch on the action byte with 9 named cases returning string pointers and a default.
3. **vault_get_revision_postfix** (ida `0x10194ef10`, ida32 `0x101937550`; 0 lines). Fully
   identical: picks a format string by `param_2 == param_3`, resets the qstring, then
   `qvsnprintf(0,0,...)` size probe + `qvector_reserve` + second `qvsnprintf`.
4. **vault_is_valid_email** (ida `0x10194ef40`, ida32 `0x101937580`; 6 lines). Same body:
   length/leading-dot checks, per-char class test via `strchr`, then the `-`/alnum bitmask and
   consecutive-dot rejection. All 6 residual lines are the same internal code label
   `code_r0x00010194f05b` vs `code_r0x00010193769b` (3 hunks, address only).
5. **vault_is_valid_name** (ida `0x10194f070`, ida32 `0x1019376b0`; 0 lines). Fully identical:
   first char must be a letter or `_`, then `[A-Za-z0-9-_]` bitmask loop, final length check.
6. **vcred_process_switch** (ida `0x100374700`, ida32 `0x100365050`; 4 lines). Same body:
   `-s` stores the string into the credential object and sets flag `0x100`; `-P` and other
   sub-switches set `0x402`/related bits, with `interr(0xa87)`/`interr(0xac4)`+`swi(3)` traps
   on malformed input. Only residual diff: global `_UNK_101e2c108` (ida) vs
   `_UNK_101e12498` (ida32) - a relocated data address, twice.
7. **vcred_reg_should_store_info** (ida `0x100374860`, ida32 `0x1003651b0`; 0 lines). Fully
   identical: `reg_int_op(&UNK_...,0,0,0) != 0`.
8. **vcred_write** (ida `0x100374890`, ida32 `0x1003651e0`; 4 lines). Same body: writes the
   credential strings to the registry via `reg_str_set`, calls a vtable slot `+0x10` twice on
   two QString/vector temporaries, frees them with `qfree`. Residual diffs: two internal code
   labels (`code_r0x000100372e0b` vs `code_r0x00010036375b`), address only.

## Evidence-twin check

For each of the eight, my independent ida.dll decompile was compared after normalization with
its `dll-decomp` evidence file at the same ida.dll address: 5 match at 0 diff lines; 3 differ
only in callee naming (`qfree` in the evidence vs `func_0x<ADDR>` in this project for the same
call sites: vault_get_revision_postfix 2 lines, vcred_process_switch 2, vcred_write 12). No
structural difference - the twins are genuine ida.dll evidence, not ida32 copies.
