# ida32-w119: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w119 (swarm worker, private workspace `zerg-work\ida32-w119`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

Every `ida32*findings*.md` in `evidence\`, the board, and all ida32 lines of the report were
searched for each candidate (exact-token match, `selection_check.py` -> `selection-check.txt`);
a hit anywhere in an ida32 comparison record would reject the name. All eight have zero hits in
that corpus (they are mentioned in the report only in plain ida.dll coverage lists, never in an
ida32 round), are not among the seven known logic-differing exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll), and each has exactly one ida.dll twin decompile in `dll-decomp`:

| export | ida.dll evidence file |
|---|---|
| http_request | dll_http_request_10193a230.c |
| get_prev_fixup_ea | dll_get_prev_fixup_ea_10009de60.c |
| func_has_stkframe_hole | dll_func_has_stkframe_hole_100270d70.c |
| get_next_planned_ea | dll_get_next_planned_ea_1000f1b80.c |
| get_array_parameters | dll_get_array_parameters_1001e7160.c |
| find_unknown | dll_find_unknown_1001ede90.c |
| init_plain_idati | dll_init_plain_idati_100271540.c |
| get_tinfo_attr | dll_get_tinfo_attr_1000e1d00.c |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w119\proj\ida32w119`, ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, x86:LE:64:default:windows, 8 GB heap via
   MAXMEM, JAVA_HOME jdk-25.0.5.103-hotspot; logs `import-ida32.log`, `import-ida.log`).
2. Two `-process` runs with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32\` and `decomp64\` (`decomp32.log`, `decomp64.log`).
3. Each fresh ida.dll decompile resolves to exactly the address in its stored evidence file
   name and is byte-identical to that evidence file (`stats.py` -> `stats.txt`), so the names
   really identify the ida.dll twins.
4. Normalized unified diff (`normalize_diff.py`, rules as in the earlier rounds:
   `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
   `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders; 3-line header dropped).
   "Diff lines" = +/- lines excluding diff headers (`diff-report.txt`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| http_request | `0x101922700` | `0x10193a230` | 122 | identical (address-only) |
| get_prev_fixup_ea | `0x10009ae30` | `0x10009de60` | 14 | width only |
| func_has_stkframe_hole | `0x100265250` | `0x100270d70` | 12 | width only |
| get_next_planned_ea | `0x1000ed180` | `0x1000f1b80` | 102 | width only |
| get_array_parameters | `0x1001ddb40` | `0x1001e7160` | 15 | width only |
| find_unknown | `0x1001e4750` | `0x1001ede90` | 26 | width only |
| init_plain_idati | `0x1002659c0` | `0x100271540` | 4 | identical (address-only) |
| get_tinfo_attr | `0x1000de0e0` | `0x1000e1d00` | 4 | identical (address-only) |

Total 299 normalized diff lines: 169 width-only, 130 address-only, 0 logic differences.

## Per-export notes

- **http_request** (ida32 `0x101922700`, ida `0x10193a230`) - 122 diff lines, all of them
  address, global-pointer or switch-label variants (`code_r0x...`, `_UNK_101e2c110` vs
  `_UNK_101e124a0`, `_UNK_101e2c118` vs `_UNK_101e124a8`). Same types, constants, calls and
  control flow; the WinINet request/response body is textually the same code.
- **get_prev_fixup_ea** (ida32 `0x10009ae30`, ida `0x10009de60`) - 14 diff lines: EA argument
  `uint` vs `ulonglong`, global-base offset `+0x5a8` vs `+0x668` (link-time layout, seen in
  every pair of this round), fixup-record key at `+0x1c` (u32) vs slot 4 (u64), BADADDR
  `0xffffffff` vs `0xffffffffffffffff`.
- **func_has_stkframe_hole** (ida32 `0x100265250`, ida `0x100270d70`) - 12 diff lines: frame
  argument `int` vs `longlong`, the same align-up expression evaluated in 32-bit
  (`iVar6 + -1 + (int)uVar11 + (int)lVar8 & -iVar6`) vs 64-bit arithmetic, member offsets
  `+0x18`/`+0x1c` vs `+0x28`/`+0x30` (shrunk EA/size members), global base `+0x5a8` vs `+0x668`.
- **get_next_planned_ea** (ida32 `0x1000ed180`, ida `0x1000f1b80`) - 102 diff lines: EA
  argument `int` vs `longlong`, BADADDR constant, global base, planner-object bitmask
  `+0x54` vs `+0x74` and table base `+0x70 + idx*0x48` vs `(idx+2)*0x48` (same 0x20 layout
  shift), B-tree node EA `+0x1c` (u32) vs slot 4 and `+0x20` (int) vs slot 5. The decompiler
  restructures the marker scan into a do/while with early return, but the predecessor search,
  `max(pred-1, ea)` clamp and BADADDR fallback are the same logic.
- **get_array_parameters** (ida32 `0x1001ddb40`, ida `0x1001e7160`) - 15 diff lines: EA
  argument `undefined4` vs `undefined8`, node number `undefined4` vs `undefined8`, netnode
  payload length `longlong` vs the same returned length used in pointer arithmetic; same
  netnode_supval(5) call and unpack_dd path.
- **find_unknown** (ida32 `0x1001e4750`, ida `0x1001ede90`) - 26 diff lines: EA argument
  `int` vs `longlong`, callui out-slots `int[4]`/`int` vs two `longlong`, and the swap of the
  two out values expressed with a temporary (verified equivalent: bit clear -> second value 0;
  bit set -> the two values are exchanged), global base `+0x5a8` vs `+0x668`.
- **init_plain_idati** (ida32 `0x1002659c0`, ida `0x100271540`) - 4 diff lines: address
  comment and global base `+0x5a8` vs `+0x668` only; same `new_til` call and store at `+8`.
- **get_tinfo_attr** (ida32 `0x1000de0e0`, ida `0x1000e1d00`) - 4 diff lines: address comment
  and global base only; the same five-argument tail call.

## Conclusion

No logic difference in any of the eight. Five pairs are width-only (EA/pointer/size fields,
their struct offsets and BADADDR constants), three are textually the same code modulo
addresses and the link-time global-base offset. Running total: 971 + 8 = 979 unique ida32
exports compared; the logic-differing set stays at seven.

Artifacts in `zerg-work\ida32-w119`: `select_candidates.py`, `selection_check.py`,
`selection-check.txt`, `normalize_diff.py`, `diff-report.txt`, `stats.py`, `stats.txt`,
`decomp32\`, `decomp64\`, `proj\`, and the import/decompile logs.
