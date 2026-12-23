# ida32-w124: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w124 (swarm worker, private workspace `zerg-work\ida32-w124`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

The corpus searched was every `*finding*.md` in `evidence\` (all findings files, not only the
`ida32*` ones, so the early rounds `ida3`-`ida8`, `ida32core`, `ida32next`, `ida32next2`,
`ida32more` are included) plus the swarm board, with an exact-token boundary regex per candidate
(`rank_candidates.py`). Result: 486 exports have an ida.dll twin in `dll-decomp` and zero hits
in that corpus. The eight chosen have zero hits and none is in the seven-name
logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name, get_loader_name_from_dll). The report was deliberately not
part of the token corpus (it documents all 1,897 ida.dll exports by name); each chosen name was
re-checked against the report's ida32 F-entries by hand - 13 report hits, every one ida.dll-side
documentation, never an ida32-vs-ida.dll comparison:

| export | report line(s) | nature |
|---|---|---|
| build_license_source_plugin_options | L2204 | ida.dll documentation |
| get_borrowed_license | L249 (F19), L2836, L2882 | ida.dll documentation |
| parse_timestamp | L2964 (F254) | ida.dll documentation |
| qstr2user | L2982 (F272), L3020 | ida.dll documentation |
| parse_borrow_date | L2962 (F252) | ida.dll documentation |
| qcleanline | L2973 (F263) | ida.dll documentation |
| rename_encoding | L2998 (F288), L3004 | ida.dll documentation |
| get_strid | L2710 | ida.dll documentation |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w124\proj\ida32w124`: ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM, JAVA_HOME
   jdk-25.0.5.103-hotspot).
2. Two `-process` runs with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, decompiling the
   same eight names from each build into `decomp32\` and `decomp64\`. Every name resolved in both
   builds.
3. Address verification (`verify_exports.py`, stdlib PE parser): all 16 resolved addresses match
   the PE export RVAs + image base 0x100000000, and the eight ida.dll addresses match the
   addresses in their stored dll-decomp evidence filenames.
4. Normalized unified diff (`normalize_diff.py`): FUN/DAT/UNK/LAB/SUB/thunk/code_r0x/func_0x
   symbols, `<x>Ram<addr>` globals and bare 0x1XXXXXXXX constants -> placeholders; decompiler
   address-annotation comment lines -> `/* ADDR */`; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization (diff headers
   excluded).
5. Provenance cross-check (`crosscheck64.py`): the eight ida.dll decompiles were re-diffed
   against the stored `dll-decomp` evidence. 7/8 at 0 residual; `rename_encoding` has 4 residual
   lines, all `qfree` rendered as an unresolved `func_X` thunk with identical call sites and
   arguments - symbol rendering only, not a body difference.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| build_license_source_plugin_options | `0x100412710` | `0x100421650` | 48 | 0 | identical (address-only) |
| get_borrowed_license | `0x100412b70` | `0x100421ab0` | 12 | 0 | identical (address-only) |
| parse_timestamp | `0x101605f90` | `0x10161d760` | 40 | 0 | identical (address-only) |
| qstr2user | `0x100416d80` | `0x100425ce0` | 22 | 6 | identical (address-only; residual is WARNING comment addresses) |
| parse_borrow_date | `0x100412d40` | `0x100421c80` | 52 | 0 | identical (address-only) |
| qcleanline | `0x1003b6d40` | `0x1003c5e60` | 26 | 0 | identical (address-only) |
| rename_encoding | `0x1001ccd50` | `0x1001d5940` | 28 | 2 | width only |
| get_strid | `0x10007a210` | `0x10007cb00` | 157 | 155 | width only |

Total 385 raw / 163 normalized diff lines; **0 logic differences**.

## Per-export notes

- **build_license_source_plugin_options** - 239 body lines each. Fully identical after address
  normalization: all 48 raw lines are function/global addresses and RAM-name renderings. The
  plugin option-set serializer has the same branches, calls and string operands in both builds.
- **get_borrowed_license** - 122 body lines each; identical after normalization (12 raw lines of
  addresses). Same license-record accessor.
- **parse_timestamp** - 131 body lines each; identical after normalization (40 raw lines). Same
  timestamp parser.
- **qstr2user** - 135 body lines each. The only residual lines are three
  `/* WARNING: Removing unreachable block (ram,0x...) */` comments per side. Their addresses are
  the same three blocks at the same entry-relative offsets in both builds (-0x135, -0x127,
  -0x123 from the function entry: 0x100416c4b/0x100425bab, 0x100416c59/0x100425bb9,
  0x100416c5d/0x100425bbd) - address rendering only. Same string-encoding conversion body.
- **parse_borrow_date** - 122 body lines each; identical after normalization (52 raw lines). Same
  borrow-date parser.
- **qcleanline** - 119 body lines each; identical after normalization (26 raw lines). Same
  line-normalization loop.
- **rename_encoding** - 114 body lines each. One residual pair: the kernel-singleton field is
  read at `+0x558` in ida32 and `+0x618` in ida.dll - the recurring 0xc0 kernel-object growth
  (same shift as indexer_match_all in F720). Pointer-sized field access; no branch or call
  difference.
- **get_strid** - 107 vs 118 body lines, the largest pair. Same skeleton in both builds: kernel
  singleton load, `netnode` value read (tag 0x1a), range check of the requested EA against the
  stored pair, `get_udm_by_tid` -> `get_tinfo_property(...,0x121)` -> `get_tinfo_tid` on success,
  the same two conditional tinfo destructor blocks, then the segment-offset adjustment
  (`FUN_X(*puVar1,0x1d)`), `func_X(...,3,0x2041)` lookup and `found - 1` result. Differences:
  return/parameter width (`int`/`uint` vs `longlong`/`ulonglong`), the netnode value read is 8
  bytes (two 32-bit EAs) vs 0x10 (two 64-bit EAs) with the same `[start,end)` test, sentinel
  `-1` vs `0xffffffffffffffff`, tinfo_t temporaries at wider slots (the 64-bit side's extra
  `clear_tinfo_t` calls are the same three objects whose 32-bit slots overlap), and the 64-bit
  side's is_cvt64 guard: when `inf +0x18 == 4` and the high half is 0 or -1 after adding the
  segment delta, the address is masked by `inf +0x10` (the same width-conversion machinery
  adjudicated width-only in prev_addr F693 and get_xrefpos F436). No branch or call-sequence
  difference beyond it.

## Contribution to the running total

8 new unique exports (running total 1,011 -> 1,019). The logic-differing set stays at seven.

## Evidence

Under `zerg-work\ida32-w124\`: `decomp32\*_ida32.dll.c`, `decomp64\*_ida.dll.c`,
`normalized\*.txt`, `diffs\*.diff.txt`, `rank_candidates.py`, `normalize_diff.py`,
`verify_exports.py`, `crosscheck64.py`, Ghidra project `proj\ida32w124`.
