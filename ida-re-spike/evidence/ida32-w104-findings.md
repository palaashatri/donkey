# ida32-w104: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w104. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt`, each verified absent
from the already-compared list and each having an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`hook_event_listener`, `register_cfgopts`, `get_strlist_item`, `find_reg_access`,
`get_possible_item_varsize`, `set_debug_names`, `get_tinfo_by_flags`, `get_offset_expression`.

Selection check (over-approximation of the compared list): every `ida32-*findings.md` file,
the swarm board and every report section that mentions ida32 were tokenised, and every
ida32/ida.dll export name appearing as an exact token was treated as already compared - a
1,114-name set (official count is 851; the excess is contextual mention, so the filter is
conservative). 709 of the 1,896 ida32 exports remained candidates; none of the eight chosen
names is in the mentioned set (0 hits each), and each has exactly one ida.dll twin evidence
file whose filename address equals the ida.dll PE export address.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w104\ghidra-proj` (project `ida32w104`) with
   `-noanalysis` (Ghidra PE loader, x86:LE:64:default:windows, 8 GB heap via
   `GHIDRA_HEADLESS_MAXMEM`, JDK 25).
2. One `-process` run per program, each with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`select_candidates.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll
   exports). The ida.dll addresses also match the existing `dll-decomp` evidence filenames.
4. Diffed with `zerg-work\ida32-w104\normalize_diff.py`: drop the 2-line header; address-bearing
   symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`, `_?DAT_1XXXXXXXX`,
   `lRam0000000101XXXXXXXX`, `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the
   `/* 0xADDR serial name */` metadata comment -> `...ADDR`; whitespace collapsed, blank lines
   dropped. "Diff lines" = +/- lines of the unified diff excluding hunk headers. Both raw and
   normalized counts are reported. Full diffs: `zerg-work\ida32-w104\diff-report.txt`.
5. Cross-check: my ida64 decompiles equal the existing `dll-decomp` evidence after
   normalization for all eight (0 residual diff lines each; `crosscheck64.py`).

## Summary

| export | ida32.dll address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `hook_event_listener` | `0x1000e1210` | `0x1000e4f20` | no | 32 | 2 | width only (kernel-global shift) |
| `register_cfgopts` | `0x10030b830` | `0x100318f40` | yes | 6 | 0 | identical |
| `get_strlist_item` | `0x1002db170` | `0x1002e7740` | no | 31 | 29 | width only (strlist record layout) |
| `find_reg_access` | `0x1001e4500` | `0x1001edc30` | no | 6 | 4 | width only (kernel-global shift) |
| `get_possible_item_varsize` | `0x10007a030` | `0x10007c900` | no | 22 | 20 | width only (ea_t width/sentinel) |
| `set_debug_names` | `0x1000956b0` | `0x1000985b0` | no | 20 | 18 | width only (loop codegen shape) |
| `get_tinfo_by_flags` | `0x1002655f0` | `0x100271160` | no | 4 | 2 | width only (kernel-global shift) |
| `get_offset_expression` | `0x1000c0480` | `0x1000c3f40` | no | 34 | 30 | width only (stack layout) |

Total: 155 raw diff lines, 105 after normalization. No export shows a new export-level logic
difference; the seven-name logic-differing set (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll) is unchanged.

## Per-export adjudication

### hook_event_listener (ida32 0x1000e1210, ida.dll 0x1000e4f20) - width only, 2 diff lines

- The only residual normalized line is the kernel singleton: `+0x5d0` (ida32) vs `+0x690`
  (ida.dll) - the recurring -0xc0 kernel-global shift. All 30 other raw diff lines are call
  targets, globals and metadata comments removed by normalization.
- Same arguments, same branch structure, same returns.
- Evidence: `work\decomp-ida32\dll_hook_event_listener_1000e1210_ida32.dll.c`,
  `work\decomp-ida64\dll_hook_event_listener_1000e4f20_ida.dll.c`,
  twin `dll-decomp\dll_hook_event_listener_1000e4f20.c`.

### register_cfgopts (ida32 0x10030b830, ida.dll 0x100318f40) - identical, 0 diff lines

- All 6 raw diff lines carry only build addresses (globals, call targets, metadata comments);
  after normalization both decompilations are byte-identical.
- Evidence: `dll_register_cfgopts_10030b830_ida32.dll.c` / `dll_register_cfgopts_100318f40_ida.dll.c`;
  twin `dll-decomp\dll_register_cfgopts_100318f40.c`.

### get_strlist_item (ida32 0x1002db170, ida.dll 0x1002e7740) - width only, 29 diff lines

- Kernel singleton `+0x628` vs `+0x6e8` (the -0xc0 shift). The strlist global's record layout
  shifts by one pointer-sized field: count at `+0x10` vs `+0x18` and item array at `+8` vs
  `+0x10`; the item record stride is `0xc` (qstring + 4-byte field) vs `0x10` (qstring + 8-byte
  field), and the second output field is stored as a 4-byte value at `param_1+8` in ida32 vs a
  full 8-byte value in ida64.
- The differing `CONCAT71` high parts (`uVar1 >> 8` vs `lVar3 >> 8`) are decompiler modelling
  of unspecified upper bits of a bool return (only the low byte is 1); the two builds simply
  leave different values in rax. Not a logic difference.
- Evidence: `dll_get_strlist_item_1002db170_ida32.dll.c` / `dll_get_strlist_item_1002e7740_ida.dll.c`;
  twin `dll-decomp\dll_get_strlist_item_1002e7740.c`.

### find_reg_access (ida32 0x1001e4500, ida.dll 0x1001edc30) - width only, 4 diff lines

- Signature `(undefined8, undefined4, undefined4, undefined8, undefined4)` vs
  `(undefined8, undefined8, undefined8, undefined8, undefined4)` - ea_t parameters are 4 bytes
  in ida32 and 8 in ida.dll. Kernel singleton `+0x5a8` vs `+0x668`.
- Single tail-dispatch call with the same 5 arguments and same callee resolution.
- Evidence: `dll_find_reg_access_1001e4500_ida32.dll.c` / `dll_find_reg_access_1001edc30_ida.dll.c`;
  twin `dll-decomp\dll_find_reg_access_1001edc30.c`.

### get_possible_item_varsize (ida32 0x10007a030, ida.dll 0x10007c900) - width only, 20 diff lines

- Return type `ulonglong` vs `longlong`, ea_t parameter `int` vs `longlong`, and the sentinel
  `0xffffffff` vs `-1` (BADADDR). `uVar3 - 1 < 0xfffffffffffffffe` and `lVar2 - 1U <
  0xfffffffffffffffe` are the same unsigned compare (the `U` suffix only promotes the literal).
- Same calls (`get_tinfo_property(...,0x11e)`, 3-argument helper, `copy_tinfo_t`, `get_udm_by_tid`,
  `get_max_strlit_length`, `clear_tinfo_t`), same arithmetic `base + param_1 + len`, and the
  success return is the 32-bit truncation (`& 0xffffffff`) in ida32 vs the full 64-bit value.
- Evidence: `dll_get_possible_item_varsize_10007a030_ida32.dll.c` /
  `dll_get_possible_item_varsize_10007c900_ida.dll.c`;
  twin `dll-decomp\dll_get_possible_item_varsize_10007c900.c`.

### set_debug_names (ida32 0x1000956b0, ida.dll 0x1000985b0) - width only, 18 diff lines

- Parameter `undefined4 *` vs `undefined8 *` (ea_t array element width), kernel singleton
  `+0x5a8` vs `+0x668`.
- Loop is the same iteration over `param_3` entries of two parallel arrays: ida32 counts an
  index up (`lVar4 < param_3`) reading `*(param_2 + lVar4*8)`; ida64 rebases `param_2 -
  param_1` and counts down (`lVar4 != 0`) reading `*(param_1 + param_2)`. Same entries in the
  same order, same `iVar3` success counter.
- Evidence: `dll_set_debug_names_1000956b0_ida32.dll.c` / `dll_set_debug_names_1000985b0_ida.dll.c`;
  twin `dll-decomp\dll_set_debug_names_1000985b0.c`.

### get_tinfo_by_flags (ida32 0x1002655f0, ida.dll 0x100271160) - width only, 2 diff lines

- The only residual line is the kernel singleton `+0x5a8` vs `+0x668`; same tail-dispatch call
  `FUNADDR(kernel, param_1, param_2, 0, 0, 0)`.
- Evidence: `dll_get_tinfo_by_flags_1002655f0_ida32.dll.c` / `dll_get_tinfo_by_flags_100271160_ida.dll.c`;
  twin `dll-decomp\dll_get_tinfo_by_flags_100271160.c`.

### get_offset_expression (ida32 0x1000c0480, ida.dll 0x1000c3f40) - width only, 30 diff lines

- Signature `(undefined8, undefined4, undefined4, undefined4, undefined4, undefined4)` vs
  `(undefined8, undefined8, undefined4, undefined8, undefined8, undefined4)` - ea_t/opnum
  parameters are pointer-sized in ida64. Kernel singleton `+0x5a8` vs `+0x668`; stack frame
  `auStack_88`/`puStack_68`... vs `auStack_98`/`puStack_78`... (a uniform 0x10 shift), with the
  same block layout `{param_6, param_5, param_4, pointer}` and the same canary check
  `uStack_38 ^ (ulonglong)auStack_X`.
- Same two calls (the `(kernel, auStack_X, param_2, param_3)` probe and the
  `(kernel, param_1, param_2, param_3)` writer under the same `cVar2 != 0` guard).
- Evidence: `dll_get_offset_expression_1000c0480_ida32.dll.c` /
  `dll_get_offset_expression_1000c3f40_ida.dll.c`;
  twin `dll-decomp\dll_get_offset_expression_1000c3f40.c`.

## Conclusion

Eight previously uncompared ida32 exports: one is fully identical after address normalization
and seven are width-only (pointer/ea_t width, BADADDR sentinels, kernel and record layout
shifts, stack-frame and loop codegen shape). No export changes the seven-name logic-differing
set. The running unique total is 859 compared exports (851 + 8); the coordinator maintains the
official bookkeeping.
