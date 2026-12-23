# ida32-w96 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w96 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w96/ghidra-project` (project `ida32w96`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w96/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w96/normalized/diff-results.json` and `diffs-all.txt` (driver
`scripts/diff_pairs.py`). Independent assembly spot-checks with capstone via
`scripts/dis_export.py` (`*.asm` in the workspace). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3` (image base `0x100000000`).

## Selection

The already-compared set was rebuilt independently (`scripts/pick_candidates.py`): every
ida32.dll export name mentioned in any `ida-re/evidence/*ida32*findings*.md` file plus every
retained `dll_<name>_<addr>_ida32.dll.c` artifact under `zerg-work/` gives **930 names** (a
deliberately conservative superset of the report's 787). From the 1,742 export names with
exactly one matching `dll-decomp` ida.dll twin whose address equals the real export address,
881 were un-compared. Each of the eight chosen was re-checked (`scripts/verify_choice.py`) to
be absent from every report F-section that mentions ida32, absent from `swarm-board.md`, and
to have exactly one twin evidence file at the correct ida.dll address. A final manual grep
shows each name occurs exactly once in the report, only in an ida.dll-only F-section
(F270 `qopen`, F277 `rangeset_t_has_common`, F296 `set_immd`, F307 `tag_advance`, plus the
`call_idc_func`/`get_arg_addrs`/`get_compiler_name`/`is_valid_utf8` export-list sections) -
none is an ida32 comparison.

Address note: the shipped export tables are indexed by the raw ordinal (entry 0 of
AddressOfFunctions is unused although Base=1); Ghidra's PE loader and pefile both resolve
exports that way. Addresses were resolved twice: from the Ghidra-resolved export symbols
during decompilation and independently from each PE export directory with pefile.
All eight names exist in `ida32-dll-exports.txt` (1896 names = the installed ida32.dll
export set; ida.dll has 1897).

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`uRam`/
`puRam`/`plRam`/`off_`/`byte_`/`word_`/`dword_`/`qword_`, `0x`-prefixed and bare image-range
hex) replaced with `<ADDR>`, and the per-line `/* <addr>  <ordinal>  <name> */` comment folded
to `/* <ADDR>  <ORD>  <name> */`. Diff-line counts are changed (+/-) lines of the unified diff
after that normalization. (`PTR_`-prefixed data symbols are not normalized, which is why
`get_compiler_name` keeps a 2-line address-only diff.)

## Results

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| call_idc_func | 0x100337eb0 | 0x100345920 | yes | 0 | identical |
| get_arg_addrs | 0x100265370 | 0x100270ea0 | no | 47 | width-only (ea width; dead is_cvt64 branch) |
| get_compiler_name | 0x100233ad0 | 0x10023ee80 | no | 2 | effectively identical (table address only) |
| qopen | 0x1003a8390 | 0x1003b73c0 | yes | 0 | identical |
| is_valid_utf8 | 0x1003a4060 | 0x1003b3080 | yes | 0 | identical |
| tag_advance | 0x10009cc10 | 0x10009fe00 | no | 2 | width-derived constant (16 vs 8 address digits) |
| set_immd | 0x10007bf00 | 0x10007e8c0 | no | 4 | width-only (ea param + kernel shift) |
| rangeset_t_has_common | 0x1003b5b20 | 0x1003c4b80 | no | 26 | width-only (range_t fields 8 vs 4 bytes) |

**No new logic difference.** The logic-differing set stays at seven (`init_database`,
`save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`). Eight previously uncompared core exports, 3 identical + 5
width-only or effectively identical, 81 changed lines total after normalization. Running
unique ida32 export total: 795 (787 + these 8).

## Per-export adjudication

- **call_idc_func** (0 lines; 17 lines each): identical after address normalization - same
  0xa0-byte argument context, same constructor/destructor pair and same inner dispatcher call.
- **get_arg_addrs** (47 lines; 61 vs 50 lines): purely width. ida.dll takes `ulonglong ea`,
  tests `is_cvt64()` and on a 64-bit database unpacks an 8-byte delta with `unpack_dq`
  (falling back to `unpack_dd`), stores 8-byte elements and reserves with element size 8;
  ida32.dll takes `int ea`, has no `is_cvt64` call left (constant-folded away in the 32-bit
  build), always `unpack_dd`, stores 4-byte elements and reserves with element size 4.
  Assembly confirms both: `mov r9d, 8` / `mov qword ptr [rax+rcx*8], rdi` in ida.dll versus
  `mov r9d, 4` / `mov dword ptr [rax+rcx*4], edi` in ida32.dll, and the call to
  `is_cvt64` at 0x100270f48 exists only in ida.dll. Both return a bool (`mov al,1` on the
  success path); the retained twin's `void` return type is a decompiler artifact.
- **get_compiler_name** (2 lines; 24 lines each): same 7-entry, 0x18-byte-stride table scan on
  `param_1 & 0xf` with the same `Unknown` fallback; only the table base symbol differs
  (`PTR_s_Unknown_1019b01a0` vs `...101995ba0`) because the data lives at a different address.
- **qopen** (0 lines; 28 lines each): identical, including `_wsopen_s` with the same
  `| 0x8080` share flags, the `-1`/`set_qerrno(1)` failure path and the `qfree` cleanup.
- **is_valid_utf8** (0 lines; 73 lines each): identical - same 1/2/3/4-byte decoder, same
  overlong and surrogate-range rejections, same 0x100000 upper bound.
- **tag_advance** (2 lines; 69 lines each): the only constant difference in this batch. In
  the `tag[0]==1 && tag[1]=='('` skip loop the scan bound is `0x10` (16) in ida.dll at
  0x10009fe70 but `8` in ida32.dll at 0x10009cc80 (assembly: `cmp eax, 0x10; jb` vs
  `cmp eax, 8; jb`). That is the maximum hex-digit count of an address (16 for 64-bit,
  8 for 32-bit), i.e. the bound is derived from the ea width; the rest of the function is
  instruction-for-instruction the same, so this is width-derived, not a logic difference.
- **set_immd** (4 lines; 22 lines each): parameter is `ea_t` (`undefined8` vs `undefined4`)
  and the kernel global is read at `+0x668` in ida.dll but `+0x5a8` in ida32.dll (the
  documented -0xc0 kernel-struct shift); the flag tests `(x & 0x600) != 0x600`, the
  `0x40000000` call and the callback invocation are identical.
- **rangeset_t_has_common** (26 lines; 26 lines each): same intersection/containment logic
  (`param_3` selects contained-in versus any-overlap), same early `break`, same
  `CONCAT71(...) & 0xffffffffffffff00` false return; only the element type differs -
  `range_t` is two `ea_t` fields, so 8-byte `ulonglong` pairs in ida.dll versus 4-byte
  `uint` pairs in ida32.dll - plus parameter types and swapped variable names.

## Twin provenance check

The eight retained `dll-decomp` twins all resolve to the same addresses as the fresh
decompiles. `is_valid_utf8` and `rangeset_t_has_common` are 0-diff against the fresh ida.dll
decompiles. The other six differ only in symbol naming/typing from the earlier decompiler
session (e.g. `func_0x0001003b6bc0` vs `is_cvt64`, `UNK_` vs `DAT_`/`PTR_`, stack-variable
names, a `void` vs bool return type); no logic differences - verified line by line for
`call_idc_func`, `get_arg_addrs`, `get_compiler_name`, `qopen`, `tag_advance` and `set_immd`
(`normalized/twin-diffs.txt`).

## Conclusion

Eight previously uncompared core exports compared: call_idc_func, qopen and is_valid_utf8 are
identical; get_compiler_name is effectively identical (one data address); get_arg_addrs,
set_immd and rangeset_t_has_common are width-only; tag_advance differs only in an
address-width-derived scan bound (16 vs 8), confirmed in assembly. No new logic difference;
the seven-name logic-differing set is unchanged. Running unique ida32 export total: 795.
