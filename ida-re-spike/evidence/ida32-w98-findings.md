# ida32-w98 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w98 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w98/ghidra-project` (project `ida32w98`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w98/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w98/normalized/diff-results.json` and `diffs-all.txt` (driver
`scripts/diff_pairs.py`). Independent capstone checks via `scripts/dis_export.py`
(`*-64.asm`/`*-32.asm` in the workspace; summaries in `asm-compare.txt` and
`cf-fingerprint.txt`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3` (image base `0x100000000`).

## Selection

The already-compared set was reconstructed conservatively: a name counts as compared if it is
mentioned (word-boundary match) in ANY `ida-re/evidence/*findings*.md` file, i.e. a superset of
the 803 directly compared ida32.dll exports (1,226 of the 1,896 ida32.dll export names are so
mentioned). The eight chosen were then checked with `scripts/verify_choice.py`:
- absent from `swarm-board.md`;
- absent from every report F-section that mentions ida32 (all eight occur in the report only in
  ida.dll-only sections: F197 get_enum_expr/get_enum_member_expr, F201 get_group_selector/
  get_idasgn_qty, F165 del_node_info, F195 get_debug_names, F192 get_auto_display,
  F193 get_compiler_abbr - confirmed by `scripts/report_hits.py`);
- exactly one `dll-decomp` ida.dll twin file, whose `// resolved:` address equals the installed
  ida.dll export address (pefile).

Address note: the shipped export tables are indexed by the raw ordinal (entry 0 of
AddressOfFunctions is unused although Base=1); Ghidra's PE loader and pefile both resolve
exports that way. Addresses below were resolved twice: from the Ghidra-resolved export symbols
during decompilation and independently from each PE export directory with pefile. All eight
names exist in `ida32-dll-exports.txt` (1,896 names = the installed ida32.dll export set;
ida.dll has 1,897).

Twin provenance check (`scripts/diff_pairs.py` "twins check"): each fresh ida.dll decompile is
normalized-equal (0 diff lines) to its retained `dll-decomp` evidence file, so the ida.dll side
of every pair is the same code the report already relies on.

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`uRam`/
`puRam`/`plRam`/`off_`/`byte_`/`word_`/`dword_`/`qword_`, `0x`-prefixed and bare image-range hex)
replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */` comment folded to
`/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the unified diff
after that normalization.

## Results

| export | ida32.dll address | ida.dll address | decompiled lines ida32/ida | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|---|
| get_enum_expr | 0x1000babc0 | 0x1000be280 | 12/12 | no | 2 | width-only (kernel 0x5a8->0x668) |
| get_enum_member_expr | 0x1000e5b30 | 0x1000e98b0 | 11/11 | no | 2 | width-only (kernel 0x5a8->0x668) |
| get_group_selector | 0x100173660 | 0x10017ab00 | 25/25 | no | 20 | width-only (selector entry 4 vs 8 bytes) |
| del_node_info | 0x100240290 | 0x10024b6a0 | 66/78 | no | 84 | width-only (netnode value 4 vs 8 bytes, struct fields; see notes) |
| get_idasgn_qty | 0x10021eb20 | 0x100229d70 | 33/40 | no | 35 | width-only (4- vs 8-byte idasgn value read) |
| get_debug_names | 0x100094720 | 0x100097590 | 93/91 | no | 116 | width-only (node key 4 vs 8 bytes, param ea width) |
| get_auto_display | 0x1000ed100 | 0x1000f1ae0 | 26/29 | no | 19 | width-only (display info struct fields) |
| get_compiler_abbr | 0x100233a80 | 0x10023ee30 | 24/24 | yes | 0 | identical (22/22 instructions, 0 operand diffs) |

**No new logic difference.** The logic-differing set stays at seven (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`). Eight previously uncompared core exports, 1 identical + 7
width-only, 278 normalized diff lines total.

Assembly cross-check (`asm-compare.txt`, `cf-fingerprint.txt`; capstone, export window only):

| export | insns ida/ida32 | mnemonic mismatches | operand diffs | branch fingerprint |
|---|---|---|---|---|
| get_enum_expr | 14/14 | 0 | 0 | same sequence, same targets |
| get_enum_member_expr | 10/10 | 0 | 0 | same sequence, same targets |
| get_group_selector | 23/23 | 0 | 5 | same sequence, same targets |
| del_node_info | 26/28 | 13 | 4 | thunk only; 4 branches each, `jae` vs inverted `jb` |
| get_idasgn_qty | 7/7 | 0 | 1 | same sequence, same targets |
| get_debug_names | 6/6 | 0 | 2 | same sequence, same targets |
| get_auto_display | 32/28 | 15 | 4 | same sequence, deltas differ (extra SSE stores) |
| get_compiler_abbr | 22/22 | 0 | 0 | same sequence, same targets |

## Per-function notes

- **get_compiler_abbr**: fully identical - 0 normalized diff lines and identical capstone streams
  (22/22 instructions, no operand differences after hex normalization).
- **get_enum_expr** / **get_enum_member_expr**: 2 diff lines each, only the kernel sub-object
  offset `0x668` (ida.dll) vs `0x5a8` (ida32.dll); same call target shape
  (`FUN_<ADDR>(*(undefined8 *)(lRam<ADDR> + kernel), args...)`). Capstone streams match exactly.
- **get_group_selector**: 20 diff lines; the selector map entry is a 8-byte pair in ida.dll
  (`longlong`, `plVar3 + 2`, `* 8`) vs a 4-byte pair in ida32.dll (`int`, `piVar3 + 2`, `* 4`),
  plus the kernel shift (0x668->0x5a8) and map header `+0x648` vs `+0x588`, count at `+0x88` vs
  `[0x12]`. 23/23 instructions, same branch skeleton (3 branches, same relative targets).
- **del_node_info**: 84 diff lines - largest verdict-relevant pair. Both exports are tail-jump
  thunks; the decompiler follows into the shared implementation, so the diff covers the real
  body. Same operation sequence in both builds: fetch kernel sub-object, compute the value-size
  bit pattern (`param_2 << 16` vs `-1`), fetch the `$ MAX` netnode handle, then loop writing the
  netnode value header and deleting each value, counting successes. Differences: netnode value
  field is 8 bytes in ida.dll (`plVar1[7]`, `+0x41`) vs 4 bytes in ida32.dll (`plVar1[6]`,
  `+0x35`); header/length fields at `+0x35`/`+8` vs `+0x2d`/`+0x34`; kernel slots `0x668`/
  `0x6a8` vs `0x5a8`/`0x5e8` and journal flag `+0x1764` vs `+0x1744`; the byte swap is a helper
  call (`func_0x<ADDR>`) in ida.dll but inlined in ida32.dll; and ida.dll has a 16-bit
  length-field overflow guard (`abort()`/`swi(3)`) that ida32.dll does not emit. Branch shape is
  the same four-branch if/else skeleton (the second test is inverted `jae` vs `jb` because of
  block order). All of this is 4- vs 8-byte value/pointer bookkeeping - no new semantic path.
- **get_idasgn_qty**: 35 diff lines; ida.dll returns `ulonglong` and, after fetching a 4/8-byte
  value, selects 8-byte vs 4-byte read on inf flag bit 2 (`*(byte *)(lVar5 + 0x1760) & 2`);
  ida32.dll returns `undefined4` and always reads 4 bytes - the two ida.dll arms collapse to
  one when the value is 32-bit. Kernel slot `[0x119]` vs `+0x804`, sub-object `+0x6a8` vs
  `+0x5e8`, netnode fields `+0x35` vs `+0x2d`, and a `-2` vs `0xfffffffe` constant. Same
  one-branch skeleton.
- **get_debug_names**: 116 diff lines; parameters are ea-width (`ulonglong` vs `uint`), the tree
  node key field is 8 vs 4 bytes (`plVar6[4]` vs `*(uint *)(plVar6 + 4)`), the id stored in the
  output vector element is 8 vs 4 bytes (`-1` vs `0xffffffff`, `(int)plVar9[4]`), and kernel
  slots shift (0x668->0x5a8, `+0x698` vs `+0x5d8`, `+0x40` vs `+0x38`). The vector element size
  is 0x20 in both and the red-black tree walk is instruction-for-instruction the same shape.
- **get_auto_display**: 19 diff lines; the returned display record is three 8-byte fields in
  ida.dll (`movups`/`movsd` stores) vs 4-byte fields in ida32.dll (`[rbx]`, `[rbx+4]`,
  `[rbx+8]`), and the source object is `+0x5e0` vs `+0x520`. Same three-branch skeleton; the
  relative-target deltas differ only because ida.dll materializes the record with SSE.

## Conclusion

Eight more ida32.dll exports directly compared against their ida.dll twins: 1 identical
(`get_compiler_abbr`), 7 width-only (278 normalized diff lines). No new logic difference was
found; the logic-differing set stays at seven. Running total: 811 ida32.dll exports directly
compared.
