# ida32-w3: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w3 (swarm zerg-20261222060908). Scope: the "just below the cut" list of
`ida32-ranking.md` - `getinf_str`, `getinf_flag`, `setinf_flag`, `get_hexdsp`, `set_hexdsp`,
`load_binary_file`, `init_kernel`, `process_config_directive`. None of the eight appears as a
compared target in any earlier `ida32*` findings file (the only mention, `getinf_flag` in
ida32next2-findings.md, is a call inside another function), so all eight were compared.

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w3\ida32w3`, with ONE import
   each of `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap, JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize_diff.py` in this workspace, same rules as earlier rounds:
   `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
   `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders; 3-line file header dropped;
   `diff-report.txt`). "Diff lines" = +/- lines excluding diff headers.
4. Cross-check: my ida.dll decompilations resolve to exactly the addresses of the existing
   `dll-decomp` evidence files (e.g. `getinf_str` @ `0x1001e2770`), so the project setup matches
   earlier rounds.

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `getinf_str` | `0x1001d9450` | `0x1001e2770` | 48 / 48 | 10 | width only |
| `getinf_flag` | `0x1001d9390` | `0x1001e26a0` | 51 / 51 | 10 | width only |
| `setinf_flag` | `0x1001d9710` | `0x1001e2a50` | 49 / 49 | 10 | width only |
| `get_hexdsp` | `0x10009c300` | `0x10009f490` | 11 / 11 | 4 | width only (image layout) |
| `set_hexdsp` | `0x10009c400` | `0x10009f590` | 22 / 22 | 4 | width only (image layout) |
| `load_binary_file` | `0x1002530e0` | `0x10025e560` | 11 / 11 | 6 | width only |
| `init_kernel` | `0x100056630` | `0x100057c40` | 189 / 189 | 16 | width only |
| `process_config_directive` | `0x100295db0` | `0x1002a1bb0` | 56 / 56 | 10 | width only |

None of the eight shows a logic difference: every ida.dll-only line is an 8-byte inf value /
EA-sized parameter / BADADDR-width sentinel / larger struct offset, every ida32-only line is its
4-byte counterpart, and the only other divergences are instruction-count comments, code-label and
global-data addresses. Running total: 40 ida32.dll exports compared; still only `init_database`
and `save_database` differ logically.

## Per-function evidence

### getinf_str (ida32 0x1001d9450, ida.dll 0x1001e2770) - 10 diff lines
- `undefined8 uStack_20` (ida.dll) vs `undefined4 uStack_20` (ida32) - the inf value slot is pointer-sized (`uval_t`), 8 vs 4 bytes.
- `uStack_20 = 0xffffffffffffffff` vs `0xffffffff` - BADADDR-width sentinel.
- `lStack_18 = lRam_ADDR + 0x260` vs `+ 0x208` - inf-table shift `-0x58` (same as F315).
- `uStack_20 = *(undefined8 *)(lStack_28 + 0x5d0)` vs `*(undefined4 *)(lStack_28 + 0x514)` - db field shift `-0xbc` and 8- vs 4-byte read (same as F315).
- Header comment `/* 0x1e2770 851 getinf_str */` vs `/* 0x1d9450 850 getinf_str */` - address + instruction count (1 fewer in ida32, the recurring artifact).

### getinf_flag (ida32 0x1001d9390, ida.dll 0x1001e26a0) - 10 diff lines
Same five-line pattern as `getinf_str`: `undefined8` -> `undefined4 uStack_20`; `0xffffffffffffffff` -> `0xffffffff`; inf table `+0x260` -> `+0x208`; `*(undefined8 *)(lStack_28 + 0x5d0)` -> `*(undefined4 *)(lStack_28 + 0x514)`; comment `850` vs `849`.

### setinf_flag (ida32 0x1001d9710, ida.dll 0x1001e2a50) - 10 diff lines
Same five-line pattern again: `undefined8` -> `undefined4 uStack_20`; `0xffffffffffffffff` -> `0xffffffff`; inf table `+0x260` -> `+0x208`; `*(undefined8 *)(lStack_28 + 0x5d0)` -> `*(undefined4 *)(lStack_28 + 0x514)`; comment `1708` vs `1707`.

### get_hexdsp (ida32 0x10009c300, ida.dll 0x10009f490) - 4 diff lines
- `if (cRam0000000101fddb48 == '\0')` vs `if (cRam0000000101fc2c50 == '\0')` - global-data address only; delta `-0x1aef8`, the same data-section layout shift already recorded for `switch_dbctx`'s globals in ida32-w2-findings.md (0x101fddb50 vs 0x101fc2c58), i.e. image layout, not a different object.
- Header comment `/* 0x9f490 642 get_hexdsp */` vs `/* 0x9c300 641 get_hexdsp */`.
- Body otherwise identical (same test, same `return 0`, same table pointer).

### set_hexdsp (ida32 0x10009c400, ida.dll 0x10009f590) - 4 diff lines
- `if (cRam0000000101fddb48 != '\0')` vs `if (cRam0000000101fc2c50 != '\0')` - same `-0x1aef8` layout shift.
- Header comment `/* 0x9f590 1638 set_hexdsp */` vs `/* 0x9c400 1637 set_hexdsp */`.
- The store `*(undefined8 *)(lRam_ADDR + 0x60) = param_1;` is identical in both; only one global address line differs.

### load_binary_file (ida32 0x1002530e0, ida.dll 0x10025e560) - 6 diff lines
- Signature `...,undefined8 param_5,undefined8 param_6,undefined8 param_7)` vs `...,undefined4 param_5,undefined4 param_6,undefined8 param_7)` - two address-sized parameters are 4 bytes in the 32-bit build.
- `FUN_ADDR(*(undefined8 *)(lRam_ADDR + 0x680),...)` vs `*(undefined8 *)(lRam_ADDR + 0x5c0),...` - kernel-global slot shift `-0xc0` (the known shift).
- Header comment `/* 0x25e560 1071 load_binary_file */` vs `/* 0x2530e0 1070 load_binary_file */`.

### init_kernel (ida32 0x100056630, ida.dll 0x100057c40) - 16 diff lines
- `uRam0000000101fddab0 = (*_callui)(0x35);` vs `uRam0000000101fc2bb8 = ...` - global-data address, same `-0x1aef8` layout shift.
- Code labels `code_r0x000100058049` vs `code_r0x000100056a39` (two occurrences: definition and `goto`) - address-derived label names only; same branch structure.
- Four struct-member reads shift by 8: `*(undefined8 *)(lVar8 + 0x210)` vs `+0x208`; `+0x218` vs `+0x210`; `+0x220` vs `+0x218`; `*(longlong *)(lVar8 + 0x238)` vs `+0x230` - consecutive fields each 8 lower in the 32-bit struct (member shrink), same field sequence and same calls.
- Header comment `/* 0x57c40 949 init_kernel */` vs `/* 0x56630 948 init_kernel */`.
- Bodies are 189 lines each with identical control flow.

### process_config_directive (ida32 0x100295db0, ida.dll 0x1002a1bb0) - 10 diff lines
- `lVar3 = *(longlong *)(lRam_ADDR + 0x668) + 0x28;` vs `*(longlong *)(lRam_ADDR + 0x5a8) + 0x28;` - kernel-global shift `-0xc0`.
- `dto_copy_to_inf(lVar3 + 0x168);` vs `lVar3 + 0x160;` - struct member shift `-8`.
- Code label `code_r0x0001002a1cc7` vs `code_r0x000100295ec7` (two occurrences) - address-derived names only.
- Header comment `/* 0x2a1bb0 1322 process_config_directive */` vs `/* 0x295db0 1321 process_config_directive */`.

## Cross-export note

The three `inf`-family functions reproduce the F315 shift set exactly (inf table `+0x260` ->
`+0x208`, db field `+0x5d0` -> `+0x514`) and the pointer-sized inf value (`undefined8` ->
`undefined4`). The `-0x1aef8` global-data delta in `get_hexdsp`/`set_hexdsp`/`init_kernel` matches
the one in `switch_dbctx` (ida32-w2), confirming it is the 32-bit image's data layout. No
64-bit-only guard was compiled out here (no branch differs in any of the eight).

[done] eight exports (getinf_str, getinf_flag, setinf_flag, get_hexdsp, set_hexdsp, load_binary_file, init_kernel, process_config_directive) compared: all width-only, diff lines 10/10/10/4/4/6/16/10
