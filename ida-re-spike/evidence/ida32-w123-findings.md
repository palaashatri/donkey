# ida32-w123: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w123 (swarm worker, private workspace `zerg-work\ida32-w123`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

The corpus searched was every `*finding*.md` in `evidence\` (all findings files, not only the
`ida32*` ones, so the early rounds `ida3`-`ida8`, `ida32core`, `ida32next`, `ida32next2`,
`ida32more` are included) plus the swarm board, with an exact-token boundary regex per candidate
(`rank_candidates.py`, reused from ida32-w122). Result: 494 exports have an ida.dll twin in
`dll-decomp` and zero hits in that corpus. The eight chosen have zero hits and none is in the
seven-name logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name, get_loader_name_from_dll). The report was deliberately not part
of the token corpus (it documents all 1,897 ida.dll exports by name); each chosen name was
re-checked against the report's ida32 F-entries by hand - every hit is ida.dll-side
documentation, never an ida32-vs-ida.dll comparison:

| export | report line(s) mentioning it | nature |
|---|---|---|
| parse_license_source_plugin_options | L2963 (F253) | ida.dll documentation |
| reg_value_info_vals_union | L2995 (F285) | ida.dll documentation |
| dirtree_bulk_remove | L2417 | ida.dll documentation |
| get_mac_addresses | L2683 | ida.dll documentation |
| indexer_match_all | L2910 | ida.dll documentation |
| expand_vault_cmdline_macros | L2565 (F96) | ida.dll documentation |
| dbg_restore_manual_regions | L2340 | ida.dll documentation |
| prev_idcv_attr | L2966 (F256) | ida.dll documentation |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w123\proj\ida32w123`: ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM, JAVA_HOME
   jdk-25.0.5.103-hotspot).
2. Two `-process` runs with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, decompiling the
   same eight names from each build into `decomp32\` and `decomp64\` (`decomp32.log`,
   `decomp64.log`). Every name resolved in both builds.
3. Address verification (`verify_exports.py`, stdlib PE parser): all 16 resolved addresses match
   the PE export RVAs + image base 0x100000000, and the eight ida.dll addresses match the
   addresses in their stored dll-decomp evidence filenames.
4. Normalized unified diff (`normalize_diff.py`, same rules as ida32-w122): FUN/DAT/UNK/LAB/SUB/
   thunk/code_r0x/func_0x symbols, `<x>Ram<addr>` globals and bare 0x1XXXXXXXX constants ->
   placeholders; decompiler address-annotation comment lines -> `/* ADDR */`; 3-line request
   header dropped. "Raw" = body diff before normalization; "Norm" = +/- lines after
   normalization (diff headers excluded).
5. Provenance cross-check (`crosscheck64.py`): the eight ida.dll decompiles were re-diffed
   against the stored `dll-decomp` evidence. 7/8 at 0 residual; `reg_value_info_vals_union` has
   4 residual lines, all `qfree` rendered as an unresolved `func_X` thunk with identical call
   sites and arguments - symbol rendering only, not a body difference.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| parse_license_source_plugin_options | `0x100412fd0` | `0x100421f10` | 106 | 0 | identical (address-only) |
| reg_value_info_vals_union | `0x1015ed080` | `0x101604690` | 419 | 413 | width only |
| dirtree_bulk_remove | `0x10032df60` | `0x10033b8c0` | 219 | 215 | width only |
| get_mac_addresses | `0x101927c10` | `0x10193f5d0` | 22 | 0 | identical (address-only) |
| indexer_match_all | `0x100149610` | `0x100150990` | 22 | 4 | width only |
| expand_vault_cmdline_macros | `0x10192cd00` | `0x1019446c0` | 60 | 0 | identical (address-only) |
| dbg_restore_manual_regions | `0x1000bd110` | `0x1000c09b0` | 135 | 129 | width only |
| prev_idcv_attr | `0x100339a40` | `0x100347490` | 20 | 0 | identical (address-only) |

Total 1,003 raw / 761 normalized diff lines; **0 logic differences**.

## Per-export notes

- **parse_license_source_plugin_options** - 308 body lines each. Fully identical after address
  normalization: all 106 raw lines are function/global addresses and RAM-name renderings. The
  license-source option parser has the same branches, calls and string operands in both builds.
- **reg_value_info_vals_union** - 256 vs 253 body lines, the largest pair. Same merge/union
  state machine (`uVar17`/`uVar18` states 0..3, transitions `-2 < 2`, `(x != 0)+2`, `==0 -> 1`,
  `==2 -> 3`), same interr traps 0xb5b/0xb5c/0xb5d, same `under_debugger` + `swi(3)` failure
  exits, same `FUN_X` merge calls. Differences: the element record grows 0x10 -> 0x18 bytes
  (`qvector_reserve(...,0x10)` vs `0x18`), 32-bit members become 64-bit (`(int)uVar14` split into
  `*puVar3`/`puVar3[1]`, qword at +8 split into `puVar3[2]`/`puVar3[3]`, plus an extra qword at
  +0x10 on the 64-bit side), the sort comparisons in ida32 are narrowed to the 32-bit field
  (`(uint)puVar18[1] <= (uint)puStackX_20[1]`) where ida64 compares the full qword, and the
  index arithmetic `>> 4` becomes `/ 0x18` with the usual signed-division correction. The
  element-count expressions are algebraically the same. No branch or call-sequence difference.
- **dirtree_bulk_remove** - 145 vs 156 lines. Same dirtree traversal: +0x38 entry count, +0x30
  entry array, entry stride 0xc0, per-entry array at +0x18 with stride 5 vs 9 (4-byte value +
  1-byte flag vs 8-byte value + 1-byte flag, the 64-bit side splitting a qword with CONCAT44),
  same `0xffffffff` vs `0xffffffffffffffff` empty sentinel, same qvector reserve/append pair with
  element size 0x10 vs 0x18, same reverse-pending loop and final 3-qword swap into `param_3`.
  The 64-bit pending entry carries a third qword; the flag byte moves +9 -> +0x11 with the
  element growth. Width only.
- **get_mac_addresses** - 124 body lines each, identical after normalization (22 raw lines of
  addresses/globals). Same host-interface enumeration.
- **indexer_match_all** - 133 body lines each. Only 4 normalized lines: the kernel singleton
  `+0x5a8` vs `+0x668`, the indexer object at `+0x678` vs `+0x738`, and the enabled byte at
  `+0x1f9` vs `+0x201` - the recurring -0xc0 chain plus pointer-grown sub-object offsets.
- **expand_vault_cmdline_macros** - 138 body lines each, identical after normalization (60 raw
  lines of addresses). Same macro-expansion loop.
- **dbg_restore_manual_regions** - 87 vs 116 lines; companion of ida32-w122's
  dbg_save_manual_regions. Same skeleton: kernel global load (`+0x5a8` vs `+0x668`),
  `netnode_check`, `FUN_X(..., 0x52)` record read, then a record loop. Differences: record
  stride 0x40 vs 0x50; per-field offsets move by 8 per pointer-sized member (`+0x38` vs `+0x40`,
  `+0x10` vs `+0x18`, `+0x20` vs `+0x28`, byte fields `+0x3d`/`+0x3c` vs `+0x49`/`+0x48`); and the
  64-bit build uses the is_cvt64 guard around each unpack (`unpack_dq` for converted 32-bit
  databases, else `unpack_dd` with `0xffffffff -> 0xffffffffffffffff` sign extension) while the
  32-bit build always unpacks 4-byte values into 4-byte fields. Same is_cvt64 width-conversion
  machinery already adjudicated width-only in prev_addr (F693) and get_xrefpos (F436). No
  branch or call-sequence difference beyond it.
- **prev_idcv_attr** - 113 body lines each, identical after normalization (20 raw lines). Same
  backward attribute walk.

## Contribution to the running total

8 new unique exports (running total 1,003 -> 1,011). The logic-differing set stays at seven.

## Evidence

Under `zerg-work\ida32-w123\`: `decomp32\*_ida32.dll.c`, `decomp64\*_ida.dll.c`,
`normalized\*.txt`, `diffs\*.diff.txt`, `decomp32.log`, `decomp64.log`, `ranked.txt`,
`rank_candidates.py`, `normalize_diff.py`, `raw_counts.py`, `verify_exports.py`,
`crosscheck64.py`, Ghidra project `proj\ida32w123`.
