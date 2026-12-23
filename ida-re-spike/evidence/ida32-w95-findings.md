# ida32-w95 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w95 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w95/ghidra-project` (project `ida32w95`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w95/decomp-ida32` and `decomp-ida` (plus callee dirs
`decomp-ida32-callees`/`decomp-ida-callees`), normalized diffs in
`zerg-work/ida32-w95/normalized/diff-results.json` and `diffs-all.txt`
(driver `scripts/diff_pairs.py`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3` (image base `0x100000000`).

## Selection

The already-compared set was rebuilt independently (`scripts/pick_candidates.py`): every
ida32.dll export name mentioned in any `ida-re/evidence/*ida32*findings*.md` file plus every
retained `dll_<name>_<addr>_ida32.dll.c` artifact under `zerg-work/` gives **921 names** (a
deliberately conservative superset of the report's 779). Each of the eight chosen was
re-checked (`scripts/verify_choice.py`) to be:

- absent from that 921-name set;
- absent from every report F-section that mentions ida32, and absent from `swarm-board.md`;
- present in `ida32-dll-exports.txt`, with exactly one `dll-decomp` evidence file
  `dll_<name>_<hexaddr>.c` whose address equals the real `ida.dll` export address.

The eight cover bitrange operations, name formatting, jump-table register combining, IDC value
copying, try-block deletion, numbered-type compaction and probable-base calculation.

Address note: the shipped export tables are indexed by the raw ordinal (entry 0 of
AddressOfFunctions is unused although Base=1); Ghidra's PE loader and pefile both resolve
exports that way, and the dll-decomp evidence filenames follow it.

Addresses were resolved twice: from the Ghidra-resolved export symbols during decompilation
and independently from each PE export directory with pefile (`scripts/pick_candidates.py`).
The eight ida.dll evidence twins in `dll-decomp` were provenance-checked against the fresh
ida.dll decompiles: 8/8 identical with 0 diff lines after normalization.

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`uRam`/
`puRam`/`plRam`/`off_`/`byte_`/`word_`/`dword_`/`qword_`, `0x`-prefixed and bare image-range
hex) replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */` comment folded
to `/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the unified diff
after that normalization.

## Results

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| bitrange_t_extract_using_bitrange | 0x1003bd570 | 0x1003cc580 | yes | 0 | identical |
| bitrange_t_inject_using_bitrange | 0x1003bd6a0 | 0x1003cc6b0 | yes | 0 | identical |
| calc_c_cpp_name | 0x1001e98d0 | 0x1001f3050 | no | 2 | width-only (kernel struct shift) |
| combine_regs_jpt | 0x10013ac30 | 0x1001481a0 | no | 4 | width-only |
| deep_copy_idcv | 0x100338170 | 0x100345be0 | no | 12 | width-only (case merge) |
| del_tryblks | 0x1002a0460 | 0x1002acbc0 | no | 59 | width-only (inlining + 4-byte ea fields) |
| compact_numbered_types | 0x100279070 | 0x100284c80 | no | 2 | width-only (kernel struct shift) |
| calc_probable_base_by_value | 0x1000c01d0 | 0x1000c3c60 | no | 35 | width-only |

**No new logic difference.** The logic-differing set stays at seven (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`).

## Per-export adjudication

- **bitrange_t_extract_using_bitrange** (0 lines; 74 lines each): identical after address
  normalization.
- **bitrange_t_inject_using_bitrange** (0 lines; 103 lines each): identical.
- **calc_c_cpp_name** (2 lines; 10 lines each): only the kernel global-object field
  `lRam + 0x668` -> `+0x5a8` and its forwarded call target (the documented -0xc0
  kernel-struct shift). Same arguments, same call.
- **combine_regs_jpt** (4 lines; 10 lines each): parameter 4 `undefined8` -> `undefined4`
  (ea width) and the same `+0x668` -> `+0x5a8` kernel shift. Control flow identical.
- **deep_copy_idcv** (12 lines; 124 lines each): the switch-case grouping is reordered but
  semantically equal. Type 2 is pointer-sized: ida.dll copies 8 bytes for cases 2/8/9 and 4
  bytes for case 6; ida32.dll copies 4 bytes for cases 2/6 (type 2 is 4 bytes in the 32-bit
  build, so the compiler merges it with 6) and 8 bytes for cases 8/9. `break` vs `return 0`
  makes no difference: every `break` path falls through to the final `return 0`. The 0x58
  object allocation/copy prologue is line-for-line the same logic (only call addresses
  differ).
- **del_tryblks** (59 lines; 17 vs 60 lines): the ida32.dll export is a jump thunk
  (`0x1002a0460`: `mov rdx, rcx; mov rcx, [kernel+0x5a8]; jmp 0x10029bf30`), so its body is
  `FUN_10029bf30`. ida.dll keeps two helpers outlined (`FUN_1002a8180` first pass with
  callback + erase; `FUN_1002ab7c0` lower-bound + overlap erase), while ida32.dll inlines
  the second one; the first pass is ida32's `FUN_10029bda0`. Side-by-side callee comparison:
  `FUN_10006c370` vs `FUN_10006a710` are identical callback dispatchers
  (`invoke_callbacks(3, 0x2f, ...)`); `FUN_1002a8180` vs `FUN_10029bda0` run the same binary
  search, callback loop, journal and memmove erase with 8-byte vs 4-byte vector elements;
  the inlined ida32 erase loop equals `FUN_1002ab7c0` (0x10-byte vs 8-byte pair elements).
  Both callers really do pass the range pointer to the dispatcher (RDX): disassembly shows
  `mov rdx, rcx` in ida.dll and `mov rsi, rdx` (RDX untouched) before the call in ida32.dll -
  Ghidra printed the ida32 argument as omitted, which is a decompiler artifact. The final
  `+0x40`/`+0x48` writes in ida.dll are two 8-byte ea_t members; in ida32.dll one 8-byte
  store at `+0x40` covers both 4-byte fields (the `get_tryblks` round already established
  the 4-byte ea record layout), and the `start == 0xffffffff` early return mirrors
  `FUN_1002ab7c0`'s `!= -1` guard. No logic difference.
- **compact_numbered_types** (2 lines; 11 lines each): only the `+0x668` -> `+0x5a8`
  kernel shift in the forwarded call.
- **calc_probable_base_by_value** (35 lines; 38 vs 39 lines): return/parameter types are
  32-bit (`undefined4`/`int` vs `undefined8`/`longlong`), the kernel shift appears again, and
  two member offsets differ (`plVar1 + 0xa7` vs `+0x9e`, `*plVar1 + 0x3d4` vs `+0x32c`),
  consistent with the compressed 32-bit-address structures. Control flow is equivalent: the
  ida32 build keeps `iVar6 = -1` in a variable initialized before the branch, ida.dll
  returns -1 directly from each path; same calls, same conditions, same result.

## Conclusion

Eight previously uncompared core exports, 8/8 width-only or identical, 114 changed lines
total after normalization. No new logic difference; the seven-name logic-differing set is
unchanged. Running unique ida32 export total: 787 (coordinator count 779 + these 8).
