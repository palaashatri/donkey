# runtimes-w12: shipped IDA plugin DLL inventory (plugins\ root, non-recursive)

Worker: runtimes-w12. Date: 2026-12-23. Source directory: `C:\Program Files\IDA Professional 9.3\plugins\`
Scope: every `*.dll` directly under `plugins\` (51 files). Subdirectories `platforms\`, `imageformats\`, `styles\`, `iconengines\` are excluded here (already covered by F668-F670).

Method: PE headers parsed directly (PowerShell `inventory.ps1`, cross-checked with an independent Python `struct` read for TimeDateStamp). Exports from the export directory name table; ida.dll import count = non-null entries in the ida.dll import thunk array. Report status from a case-insensitive grep of `ida-re\report\ida-pro-reverse-engineering.md` for each base name (`name.dll` occurrences, plus word-boundary occurrences as a fallback).

## Summary

- 51 plugin DLLs, total 31,434,752 bytes (29.98 MiB). Sorted by size descending below.
- Every one of the 51 exports exactly one `PLUGIN` descriptor export - there is no export literally named `PLUGIN_*` in this set. `idapython3.dll` is the only exception with more: 86 exports total (`PLUGIN` plus 85 `PyW_*` CPython wrapper helpers).
- All 51 import from `ida.dll` (min 8 in `nextfix.dll`, max 512 in `hexx64.dll`, total 7,116 imported ida.dll entries).
- PE `TimeDateStamp` values are non-monotonic and span 1971-2098, so they are clearly not real build dates (synthetic/randomized values, likely for reproducibility); the on-disk mtimes are uniformly 2026-02-13 11:01:07, consistent with the shipped 9.3.0.260213 version string.
- Report status: 50 of 51 base names appear somewhere in the report; `svdimport.dll` never appears (inventory-only). Many of the 50 are mentioned only as a name in the F131 plugin list, not documented at code level.

## Table (sorted by size descending)

| # | DLL | Size (bytes) | PE TimeDateStamp (UTC) | Exports | PLUGIN entry export | ida.dll imports | Report status (covered / inventory-only) |
|---|-----|-------------:|------------------------|--------:|---------------------|----------------:|------------|
| 1 | `hexarm.dll` | 3562496 | 2000-04-28 06:41:45 | 1 | `PLUGIN` | 507 | covered (6 `name.dll` refs) |
| 2 | `hexx64.dll` | 3557376 | 2040-01-18 10:29:44 | 1 | `PLUGIN` | 512 | covered (10 `name.dll` refs) |
| 3 | `hexppc.dll` | 3507200 | 2049-09-02 10:30:02 | 1 | `PLUGIN` | 503 | covered (26 `name.dll` refs) |
| 4 | `hexmips.dll` | 3470336 | 2038-09-29 16:19:49 | 1 | `PLUGIN` | 504 | covered (4 `name.dll` refs) |
| 5 | `hexv850.dll` | 3428864 | 2055-09-14 12:09:01 | 1 | `PLUGIN` | 504 | covered (1 `name.dll` refs) |
| 6 | `hexrv.dll` | 3423744 | 1981-04-20 20:37:20 | 1 | `PLUGIN` | 503 | covered (1 `name.dll` refs) |
| 7 | `hexarc.dll` | 3414528 | 1982-02-28 11:29:55 | 1 | `PLUGIN` | 501 | covered (1 `name.dll` refs) |
| 8 | `dwarf.dll` | 580608 | 2033-01-29 12:32:07 | 1 | `PLUGIN` | 187 | covered (13 `name.dll` refs) |
| 9 | `pdb.dll` | 461312 | 2067-12-14 23:37:33 | 1 | `PLUGIN` | 152 | covered (7 `name.dll` refs) |
| 10 | `eh34.dll` | 449024 | 2055-08-19 17:14:14 | 1 | `PLUGIN` | 86 | covered (36 `name.dll` refs) |
| 11 | `xnu_user.dll` | 440320 | 2061-05-29 22:32:50 | 1 | `PLUGIN` | 185 | covered (26 `name.dll` refs) |
| 12 | `ios_user.dll` | 416256 | 2090-07-28 14:03:58 | 1 | `PLUGIN` | 163 | covered (name listed, 1 word refs) |
| 13 | `dalvik_user.dll` | 389120 | 2038-04-04 02:18:07 | 1 | `PLUGIN` | 146 | covered (36 `name.dll` refs) |
| 14 | `bochs_user.dll` | 337920 | 2035-09-24 16:42:19 | 1 | `PLUGIN` | 134 | covered (1 `name.dll` refs) |
| 15 | `gdb_user.dll` | 318464 | 2060-06-02 19:22:21 | 1 | `PLUGIN` | 151 | covered (37 `name.dll` refs) |
| 16 | `xref_graph.dll` | 261120 | 2063-08-16 21:42:00 | 1 | `PLUGIN` | 38 | covered (4 `name.dll` refs) |
| 17 | `windbg_user.dll` | 207360 | 2050-01-25 14:43:04 | 1 | `PLUGIN` | 89 | covered (37 `name.dll` refs) |
| 18 | `mac_stub.dll` | 204288 | 1976-07-06 06:55:44 | 1 | `PLUGIN` | 125 | covered (name listed, 2 word refs) |
| 19 | `arm_mac_stub.dll` | 203264 | 1987-08-30 03:21:26 | 1 | `PLUGIN` | 127 | covered (name listed, 2 word refs) |
| 20 | `win32_user.dll` | 191488 | 2000-01-17 11:15:47 | 1 | `PLUGIN` | 88 | covered (37 `name.dll` refs) |
| 21 | `objc.dll` | 188928 | 2072-05-12 11:22:44 | 1 | `PLUGIN` | 156 | covered (6 `name.dll` refs) |
| 22 | `goomba.dll` | 175616 | 2016-08-25 23:23:35 | 1 | `PLUGIN` | 35 | covered (1 `name.dll` refs) |
| 23 | `pin_user.dll` | 171008 | 2068-05-04 07:19:17 | 1 | `PLUGIN` | 98 | covered (name listed, 1 word refs) |
| 24 | `win32_stub.dll` | 165888 | 2017-11-14 23:58:45 | 1 | `PLUGIN` | 99 | covered (1 `name.dll` refs) |
| 25 | `linux_stub.dll` | 158720 | 2084-04-01 13:29:16 | 1 | `PLUGIN` | 90 | covered (2 `name.dll` refs) |
| 26 | `armlinux_stub.dll` | 154112 | 2097-11-25 12:52:40 | 1 | `PLUGIN` | 87 | covered (1 `name.dll` refs) |
| 27 | `eh_parse.dll` | 150528 | 2001-10-12 11:27:28 | 1 | `PLUGIN` | 152 | covered (name listed, 1 word refs) |
| 28 | `swift.dll` | 135680 | 2067-06-19 02:24:47 | 1 | `PLUGIN` | 112 | covered (7 `name.dll` refs) |
| 29 | `golang.dll` | 134656 | 2077-05-30 13:00:02 | 1 | `PLUGIN` | 114 | covered (7 `name.dll` refs) |
| 30 | `idapython3.dll` | 130560 | 2070-02-23 16:05:38 | 86 | `PLUGIN` | 73 | covered (31 `name.dll` refs) |
| 31 | `idaclang.dll` | 129536 | 2056-09-29 02:56:04 | 1 | `PLUGIN` | 66 | covered (4 `name.dll` refs) |
| 32 | `makesig.dll` | 106496 | 1993-08-16 18:37:37 | 1 | `PLUGIN` | 79 | covered (1 `name.dll` refs) |
| 33 | `dscu.dll` | 99840 | 2037-04-07 05:23:42 | 1 | `PLUGIN` | 63 | covered (name listed, 1 word refs) |
| 34 | `replay_user.dll` | 98816 | 1971-04-18 18:12:46 | 1 | `PLUGIN` | 58 | covered (name listed, 1 word refs) |
| 35 | `svdimport.dll` | 93696 | 2035-06-13 16:43:05 | 1 | `PLUGIN` | 52 | **inventory-only** |
| 36 | `patfind.dll` | 72704 | 2001-03-10 12:21:00 | 1 | `PLUGIN` | 29 | covered (name listed, 1 word refs) |
| 37 | `rtti.dll` | 71680 | 2055-01-27 12:59:10 | 1 | `PLUGIN` | 53 | covered (name listed, 8 word refs) |
| 38 | `dbg.dll` | 67584 | 2056-02-07 02:28:18 | 1 | `PLUGIN` | 84 | covered (39 `name.dll` refs) |
| 39 | `picture_search.dll` | 47104 | 2017-08-16 10:14:10 | 1 | `PLUGIN` | 38 | covered (name listed, 2 word refs) |
| 40 | `uunp.dll` | 36352 | 2006-08-26 19:04:32 | 1 | `PLUGIN` | 62 | covered (1 `name.dll` refs) |
| 41 | `rust.dll` | 31232 | 2043-01-05 06:33:55 | 1 | `PLUGIN` | 48 | covered (3 `name.dll` refs) |
| 42 | `tds.dll` | 29184 | 1991-03-15 04:57:27 | 1 | `PLUGIN` | 56 | covered (1 `name.dll` refs) |
| 43 | `comhelper.dll` | 27648 | 2038-04-04 01:55:02 | 1 | `PLUGIN` | 38 | covered (1 `name.dll` refs) |
| 44 | `makeidt.dll` | 27136 | 2098-07-28 03:23:01 | 1 | `PLUGIN` | 37 | covered (1 `name.dll` refs) |
| 45 | `bdescr.dll` | 22016 | 2001-06-17 20:03:01 | 1 | `PLUGIN` | 21 | covered (1 `name.dll` refs) |
| 46 | `uiswitch.dll` | 18944 | 2067-02-24 12:55:59 | 1 | `PLUGIN` | 25 | covered (1 `name.dll` refs) |
| 47 | `samaout.dll` | 15872 | 2009-10-19 22:02:00 | 1 | `PLUGIN` | 41 | covered (1 `name.dll` refs) |
| 48 | `unpack.dll` | 12800 | 2004-01-24 05:37:30 | 1 | `PLUGIN` | 10 | covered (1 `name.dll` refs) |
| 49 | `callee.dll` | 12800 | 2064-10-27 17:28:46 | 1 | `PLUGIN` | 18 | covered (1 `name.dll` refs) |
| 50 | `strings.dll` | 11776 | 2068-11-26 23:02:00 | 1 | `PLUGIN` | 9 | covered (1 `name.dll` refs) |
| 51 | `nextfix.dll` | 10752 | 2088-11-01 18:06:57 | 1 | `PLUGIN` | 8 | covered (1 `name.dll` refs) |

## Notes

- `svdimport.dll` is the only DLL whose base name does not occur anywhere in the report. F131 mentions "SVD import" as a component of the thirteen-plugin group and F333's `dll-inventory.tsv` lists the file, but no finding names the DLL itself - it is inventory-only by the grep criterion.
- Covered does not imply analysed: several entries (e.g. `ios_user`, `mac_stub`, `arm_mac_stub`, `pin_user`, `replay_user`, `eh_parse`, `dscu`, `patfind`, `picture_search`) appear only as bare names in the F131 list. Deeper plugin-chain findings exist for a subset (e.g. eh34 F118/F432, dalvik_user F117/F334/F426, gdb_user F116/F430, dwarf/swift/xref_graph/idapython3 F420/F432, dbg/idaclang/rust F426, win32/windbg/xnu debuggers F430, hexx64 F392/F432, hexmips F514, golang/objc F418/F514, pdb F327).
- The `PLUGIN` export is the descriptor entry point consumed by IDA's plugin loader; its presence in all 51 confirms every DLL in this directory is an IDA plugin module.
- Raw per-DLL data incl. all export names and import-DLL counts: `zerg-work\runtimes-w12\plugin-inventory.tsv`.
