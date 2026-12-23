# IDA 9.3 Python extension modules (_ida_*.pyd) - runtime survey

Worker: `runtimes-w11` (swarm). Scope: the 49 `_ida_*.pyd` files shipped in `C:\Program Files\IDA Professional 9.3`. Method: pure-stdlib PE parser (`zerg-work/runtimes-w11/survey.py`), reading the COFF timestamp, export directory (`PyInit_*`) and import descriptors (symbol count per DLL); no delay-load imports exist in any of the 49. Raw data: `zerg-work/runtimes-w11/ida_pyd_survey.json`.

## Summary

- **49 files**, all in `python\lib-dynload\`, all x64 (`machine 0x8664`).
- Each file exports **exactly one** symbol: `PyInit__ida_<module>`, always matching its filename.
- **Total size: 21,007,872 B (20.03 MiB)**.
- **ida.dll imports: 1,783 total** (range 0-180 per file); **python3.dll imports: 4,165 total** (range 45-113).
- All 49 import `python3.dll` (CPython stable ABI); 42 of 49 also import `idapython3.dll` (1-37 symbols), plus KERNEL32, VCRUNTIME140(_1), MSVCP140 and the api-ms-win-crt-* set.
- `_ida_allins.pyd` is the only module with **zero** ida.dll imports (pure instruction-table data); it still imports 45 python3.dll symbols.
- `idautils` has no C extension: it is pure Python (`python\idautils.py`).

## The 49 files (sorted by ida.dll import count)

| # | Module (.pyd) | Size (B) | PE timestamp (raw hex / UTC) | PyInit export | ida.dll imports | python3.dll imports |
|---|---|---|---|---|---|---|
| 1 | `_ida_typeinf.pyd` | 2,423,296 | `0xE0B0BE43` / 2089-06-15 13:10:27Z | `PyInit__ida_typeinf` | 180 | 102 |
| 2 | `_ida_bytes.pyd` | 493,056 | `0x0AE95586` / 1975-10-20 19:05:42Z | `PyInit__ida_bytes` | 173 | 97 |
| 3 | `_ida_nalt.pyd` | 370,688 | `0x6ACAAE33` / 2026-10-10 21:29:23Z | `PyInit__ida_nalt` | 78 | 87 |
| 4 | `_ida_funcs.pyd` | 259,584 | `0xBD28BF37` / 2070-07-26 01:36:55Z | `PyInit__ida_funcs` | 77 | 92 |
| 5 | `_ida_kernwin.pyd` | 1,529,856 | `0xAF22B0A9` / 2063-02-09 22:37:29Z | `PyInit__ida_kernwin` | 75 | 113 |
| 6 | `_ida_segment.pyd` | 182,784 | `0xCC5AA543` / 2078-08-23 15:03:31Z | `PyInit__ida_segment` | 68 | 89 |
| 7 | `_ida_netnode.pyd` | 325,632 | `0x8CFA42FA` / 2044-12-13 03:09:46Z | `PyInit__ida_netnode` | 65 | 83 |
| 8 | `_ida_name.pyd` | 214,016 | `0x36B41566` / 1999-01-31 08:33:42Z | `PyInit__ida_name` | 54 | 89 |
| 9 | `_ida_expr.pyd` | 258,048 | `0x6E77EBD8` / 2028-09-23 20:15:20Z | `PyInit__ida_expr` | 51 | 89 |
| 10 | `_ida_dirtree.pyd` | 396,800 | `0xE8CC40CA` / 2093-10-06 20:40:42Z | `PyInit__ida_dirtree` | 46 | 88 |
| 11 | `_ida_frame.pyd` | 245,760 | `0xE1D794D8` / 2090-01-25 04:32:24Z | `PyInit__ida_frame` | 46 | 83 |
| 12 | `_ida_idp.pyd` | 1,066,496 | `0xBB9C81E3` / 2069-09-28 12:17:39Z | `PyInit__ida_idp` | 43 | 107 |
| 13 | `_ida_loader.pyd` | 231,936 | `0x26197040` / 1990-04-04 03:55:44Z | `PyInit__ida_loader` | 40 | 88 |
| 14 | `_ida_hexrays.pyd` | 4,333,568 | `0x6A0685F0` / 2026-05-15 02:33:20Z | `PyInit__ida_hexrays` | 37 | 102 |
| 15 | `_ida_xref.pyd` | 166,400 | `0x174DE4DC` / 1982-05-23 05:47:08Z | `PyInit__ida_xref` | 37 | 81 |
| 16 | `_ida_ua.pyd` | 378,880 | `0x7856A67B` / 2033-12-23 09:57:15Z | `PyInit__ida_ua` | 36 | 93 |
| 17 | `_ida_pro.pyd` | 646,144 | `0x0B0E6CAE` / 1975-11-17 22:18:22Z | `PyInit__ida_pro` | 34 | 86 |
| 18 | `_ida_idd.pyd` | 663,040 | `0xCCF72713` / 2078-12-20 08:10:59Z | `PyInit__ida_idd` | 33 | 100 |
| 19 | `_ida_idc.pyd` | 56,832 | `0x6E52142A` / 2028-08-26 03:21:14Z | `PyInit__ida_idc` | 32 | 71 |
| 20 | `_ida_moves.pyd` | 240,640 | `0x16CC49D8` / 1982-02-13 22:23:20Z | `PyInit__ida_moves` | 32 | 89 |
| 21 | `_ida_lines.pyd` | 124,416 | `0x4C86E864` / 2010-09-08 01:35:32Z | `PyInit__ida_lines` | 31 | 90 |
| 22 | `_ida_auto.pyd` | 88,064 | `0x97D33E9F` / 2050-09-19 12:35:43Z | `PyInit__ida_auto` | 30 | 73 |
| 23 | `_ida_diskio.pyd` | 123,904 | `0xD81AC8C1` / 2084-11-21 08:33:05Z | `PyInit__ida_diskio` | 29 | 93 |
| 24 | `_ida_lumina.pyd` | 1,192,448 | `0x5DA22FF6` / 2019-10-12 19:56:38Z | `PyInit__ida_lumina` | 29 | 94 |
| 25 | `_ida_dbg.pyd` | 676,352 | `0x4AA141BF` / 2009-09-04 16:35:11Z | `PyInit__ida_dbg` | 26 | 103 |
| 26 | `_ida_range.pyd` | 245,760 | `0x39D42010` / 2000-09-29 04:52:32Z | `PyInit__ida_range` | 26 | 75 |
| 27 | `_ida_fixup.pyd` | 108,544 | `0x847D18D1` / 2040-06-08 17:54:25Z | `PyInit__ida_fixup` | 24 | 83 |
| 28 | `_ida_ieee.pyd` | 131,072 | `0xBBB44524` / 2069-10-16 12:52:52Z | `PyInit__ida_ieee` | 24 | 89 |
| 29 | `_ida_ida.pyd` | 461,312 | `0x542ADC7E` / 2014-09-30 16:38:22Z | `PyInit__ida_ida` | 23 | 84 |
| 30 | `_ida_gdl.pyd` | 208,896 | `0xD2560AD3` / 2081-10-28 05:17:07Z | `PyInit__ida_gdl` | 21 | 85 |
| 31 | `_ida_offset.pyd` | 81,920 | `0x89E63815` / 2043-04-25 09:17:09Z | `PyInit__ida_offset` | 21 | 72 |
| 32 | `_ida_registry.pyd` | 110,080 | `0xDDAC5B0E` / 2087-11-07 16:17:18Z | `PyInit__ida_registry` | 21 | 80 |
| 33 | `_ida_fpro.pyd` | 82,432 | `0xA653B020` / 2058-06-05 11:33:52Z | `PyInit__ida_fpro` | 20 | 82 |
| 34 | `_ida_idaapi.pyd` | 93,696 | `0x04DEA548` / 1972-08-03 14:29:28Z | `PyInit__ida_idaapi` | 20 | 91 |
| 35 | `_ida_graph.pyd` | 653,312 | `0x8AA379F7` / 2043-09-15 22:36:39Z | `PyInit__ida_graph` | 19 | 104 |
| 36 | `_ida_regfinder.pyd` | 202,240 | `0xB7B81F92` / 2067-09-03 17:40:34Z | `PyInit__ida_regfinder` | 19 | 78 |
| 37 | `_ida_segregs.pyd` | 76,288 | `0xE75E952F` / 2093-01-02 11:51:11Z | `PyInit__ida_segregs` | 19 | 75 |
| 38 | `_ida_search.pyd` | 65,024 | `0x0424B419` / 1972-03-15 13:31:05Z | `PyInit__ida_search` | 18 | 77 |
| 39 | `_ida_merge.pyd` | 245,760 | `0x441E54CF` / 2006-03-20 07:07:59Z | `PyInit__ida_merge` | 16 | 90 |
| 40 | `_ida_srclang.pyd` | 68,096 | `0xC1D0B97D` / 2073-01-15 04:54:21Z | `PyInit__ida_srclang` | 16 | 71 |
| 41 | `_ida_entry.pyd` | 66,048 | `0x8B6F81A3` / 2044-02-17 16:51:47Z | `PyInit__ida_entry` | 15 | 77 |
| 42 | `_ida_tryblks.pyd` | 206,336 | `0xD19419EB` / 2081-06-03 02:41:47Z | `PyInit__ida_tryblks` | 14 | 76 |
| 43 | `_ida_problems.pyd` | 66,560 | `0x2CADF473` / 1993-10-02 21:36:51Z | `PyInit__ida_problems` | 13 | 75 |
| 44 | `_ida_undo.pyd` | 55,296 | `0xD3872647` / 2082-06-16 15:35:35Z | `PyInit__ida_undo` | 13 | 70 |
| 45 | `_ida_strlist.pyd` | 75,264 | `0x3AF14673` / 2001-05-03 11:52:19Z | `PyInit__ida_strlist` | 12 | 82 |
| 46 | `_ida_bitrange.pyd` | 88,064 | `0x1AA810EF` / 1984-03-04 04:19:59Z | `PyInit__ida_bitrange` | 9 | 76 |
| 47 | `_ida_libfuncs.pyd` | 83,456 | `0x3B58EB42` / 2001-07-21 02:38:58Z | `PyInit__ida_libfuncs` | 9 | 77 |
| 48 | `_ida_mergemod.pyd` | 54,272 | `0x20E3CE86` / 1987-06-27 13:54:14Z | `PyInit__ida_mergemod` | 9 | 69 |
| 49 | `_ida_allins.pyd` | 789,504 | `0x64166A0E` / 2023-03-19 01:49:02Z | `PyInit__ida_allins` | 0 | 45 |

PE timestamps are hash-derived (they span 1972-08-03 to 2093-10-06), so they are reproducible-build artifacts, not real build dates. They are listed as found.

## Grouping by ida.dll subsystem wrapped

Each `.pyd` wraps exactly one IDA SDK module, named by its file: `_ida_X.pyd` -> `ida_X` (with `_ida_idaapi` -> `idaapi`, `_ida_idc` -> `idc`, `_ida_ida` -> `ida`). `idautils` is pure Python (`python\idautils.py`) and has no C extension. Grouped into functional families:

| Family | Files | ida.dll imports | python3.dll imports | Total size (B) |
|---|---|---|---|---|
| database & model (bytes, nalt, name, netnode, segment, segregs, funcs, frame, fixup, xref, entry, offset, search, auto, loader, mergemod, merge, lumina, libfuncs, tryblks, moves, bitrange, fpro, regfinder) | 24 | 922 | 1,977 | 5,371,392 |
| core/kernel & UI (idaapi, idc, ida, kernwin, graph, gdl, lines, dirtree, registry, problems, range, strlist, undo, pro, diskio, expr) | 16 | 466 | 1,376 | 5,106,176 |
| disassembly & processor (ua, idd, idp, allins, ieee, srclang) | 6 | 152 | 505 | 3,097,088 |
| type system (typeinf) | 1 | 180 | 102 | 2,423,296 |
| decompiler (hexrays) | 1 | 37 | 102 | 4,333,568 |
| debugger (dbg) | 1 | 26 | 103 | 676,352 |
| **Total** | **49** | **1,783** | **4,165** | **21,007,872** |

Largest ida.dll surface: **`_ida_typeinf.pyd` (180 imports)** by a single module; the **database & model** family carries the most overall (922). `_ida_hexrays.pyd` is the largest file (4.33 MB) but a comparatively thin ida.dll consumer (37).

## Top 10 by ida.dll import count

| Rank | Module | ida.dll imports | python3.dll imports |
|---|---|---|---|
| 1 | `_ida_typeinf.pyd` | 180 | 102 |
| 2 | `_ida_bytes.pyd` | 173 | 97 |
| 3 | `_ida_nalt.pyd` | 78 | 87 |
| 4 | `_ida_funcs.pyd` | 77 | 92 |
| 5 | `_ida_kernwin.pyd` | 75 | 113 |
| 6 | `_ida_segment.pyd` | 68 | 89 |
| 7 | `_ida_netnode.pyd` | 65 | 83 |
| 8 | `_ida_name.pyd` | 54 | 89 |
| 9 | `_ida_expr.pyd` | 51 | 89 |
| 10 | `_ida_dirtree.pyd` | 46 | 88 |

(`_ida_frame.pyd` ties at 46; the cutoff is arbitrary between the two.) Highest python3.dll consumers are `_ida_kernwin.pyd` (113), `_ida_idp.pyd` (107), `_ida_graph.pyd` (104), `_ida_dbg.pyd` (103).

## Cross-checks

- Consistent with F671: 49 `_ida_*.pyd`, all importing `python3.dll` (stable ABI), no versioned `python3NN.dll`, no `python3*.dll` shipped in the install.
- Each module is a single-export extension (`PyInit__ida_<module>`), so the Python import name and the wrapped SDK subsystem are unambiguous.
