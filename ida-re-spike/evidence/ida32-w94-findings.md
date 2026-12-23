# ida32-w94 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w94 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w94/ghidra-project` (project `ida32w94`), one import each of `ida32.dll`
and `ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w94/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w94/normalized/diff-results.json` and `diffs-all.txt`
(driver `scripts/diff_pairs.py`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3` (image base `0x100000000`).

## Selection

The already-compared set was rebuilt independently (`scripts/pick_candidates.py`): every
ida32.dll export name mentioned in any `ida-re/evidence/*ida32*findings*.md` file plus every
retained `dll_<name>_<addr>_ida32.dll.c` artifact under `zerg-work/` gives **913 names** (a
deliberately conservative superset of the report's 771). Each of the eight chosen was
re-checked to be:

- absent from that 913-name set;
- absent from every one of the 104 report F-sections whose heading mentions an ida32
  comparison (F42, F315, F332, F341 ... F652), and absent from `swarm-board.md`;
- present in `ida32-dll-exports.txt`, with exactly one `dll-decomp` evidence file
  `dll_<name>_<hexaddr>.c` whose address equals the real `ida.dll` export address.

The eight are core engine surface: process launch/pipe plumbing, TIL header loading,
type printing, navigation stack, notification hooks, IDC-object packing and the graph
subsystem.

Address note: the shipped export tables are indexed by the raw ordinal (entry 0 of
AddressOfFunctions is unused although Base=1); Ghidra's PE loader and pefile both resolve
exports that way, and the dll-decomp evidence filenames follow it. The strict spec formula
(ordinal - Base) shifts every name by one and contradicts the evidence.

Addresses were resolved twice: from the Ghidra-resolved export symbols during
decompilation and independently from each PE export directory with pefile
(`scripts/verify_addresses.py`) - all 16 addresses MATCH. The eight ida.dll evidence twins
in `dll-decomp` were provenance-checked against the fresh ida.dll decompiles
(`scripts/check_twins.py`): 8/8 identical with 0 diff lines after normalization.

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`uRam`/
`puRam`/`plRam`/`off_`/`byte_`/`word_`/`dword_`/`qword_`, `0x`-prefixed and bare image-range
hex) replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */` comment folded
to `/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the unified diff
after that normalization.

## Results

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| launch_process | 0x1003aa820 | 0x1003b9840 | yes | 0 | identical |
| pipe_process | 0x1003c3e20 | 0x1003d12d0 | yes | 0 | identical |
| load_til_header | 0x100279be0 | 0x1002857f0 | no | 2 | width-only (kernel struct shift) |
| print_type | 0x100265c00 | 0x100271780 | no | 4 | width-only |
| navstack_t_init | 0x1000fe3a0 | 0x100104070 | no | 2 | width-only (kernel struct shift) |
| hook_to_notification_point | 0x1000e1390 | 0x1000e50a0 | no | 2 | width-only (kernel struct shift) |
| pack_idcobj_to_idb | 0x1002398c0 | 0x100244d10 | no | 38 | width-only (stack layout) |
| setup_graph_subsystem | 0x1002407a0 | 0x10024bbd0 | no | 2 | width-only |

**No new logic difference.** The logic-differing set stays at seven (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`).

## Per-export adjudication

- **launch_process** (0 lines; 617 decompiled lines on both sides): byte-for-byte equal
  after address normalization - the largest all-identical pair recorded in an ida32 round.
  Same calls, constants and control flow despite being 18 KB of ida.dll text.
- **pipe_process** (0 lines; 110 lines each): identical.
- **load_til_header** (2 lines): only the kernel global-object field
  `lRam + 0x668` -> `+0x5a8` and its target sub-field `+0x688` -> `+0x5c8` (the documented
  -0xc0 kernel-struct shift). Same calls and constants.
- **print_type** (4 lines): parameter 2 `undefined8` -> `undefined4` (pointer/ea width) and
  the kernel field `+0x668` -> `+0x5a8`. Control flow identical.
- **navstack_t_init** (2 lines): only the kernel field `+0x668` -> `+0x5a8` in the forwarded
  call. Same call, same arguments.
- **hook_to_notification_point** (2 lines): only `lRam + 0x690` -> `+0x5d0` (kernel shift
  with the sub-field delta). Same branches and calls.
- **pack_idcobj_to_idb** (38 lines): parameter 3 `undefined8` -> `undefined4`, and the
  0x50-byte stack record packs the same members at 4- vs 8-byte widths (`undefined8` ->
  `undefined4`/`undefined1`), so every local offset shifts (`uStack_50/48/40/38/30/28/20/18/
  10` vs `uStack_50/4c/48/40/38/30/28/20/18`); the two calls receive the shifted slot
  addresses (`&puStack_40` vs `&puStack_48`, `uStack_10` vs `uStack_18`). Same call count,
  same constants (`param_4 | 1`, 0), same branches.
- **setup_graph_subsystem** (2 lines): kernel field `+0x668` -> `+0x5a8` and sub-field
  `+0x638` -> `+0x578`. Same `qstrncpy` call and buffer size 0x400.

## Evidence

- `zerg-work/ida32-w94/decomp-ida/` and `decomp-ida32/` - the 16 fresh decompiles
  (`dll_<name>_<addr>_ida.dll.c`, `dll_<name>_<addr>_ida32.dll.c`).
- `zerg-work/ida32-w94/diffs-all.txt` and `normalized/diff-results.json` - normalized
  unified diffs and machine-readable results.
- `zerg-work/ida32-w94/scripts/` - selection (`pick_candidates.py`), addresses
  (`verify_addresses.py`), diff (`diff_pairs.py`), provenance (`check_twins.py`).
- `ida-re/evidence/dll-decomp/dll_<name>_<addr>.c` - the eight ida.dll evidence twins.
