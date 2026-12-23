# ida32-w106: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w106. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`next_addr`, `prev_addr`, `getn_fchunk`, `get_prev_fchunk`, `get_next_hidden_range`,
`getn_hidden_range`, `hide_name`, `show_name`.

## Selection check

- Conservative over-approximation (same method as ida32-w104/w105): every `ida32-*findings.md`
  file, every report section that mentions ida32, and the swarm board were tokenised; any
  ida32/ida.dll export name appearing as an exact token was treated as already compared -
  a 1,132-name set (the official count is 867, so the filter over-excludes). 692 of the 1,896
  ida32 exports remained candidates, each with an ida.dll twin evidence file whose filename
  address equals the ida.dll PE export address.
- Decisive check: the **ida32 address** of each of the eight (comparisons always cite it) appears
  0 times in every `ida32-*findings.md`, the report and the board:
  `0x10007b0a0`, `0x10007bac0`, `0x100219090`, `0x100218f20`, `0x100079fa0`, `0x10007a4a0`,
  `0x100094ad0`, `0x100095770` - all 0 hits.
- The only whole-report mentions of these names are ida.dll-side catalog lines (e.g.
  `next_addr 0x10007d9a0` in F249, `getn_hidden_range 0x10007cd40` in F115), not ida32
  comparisons.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w106\ghidra-proj` (project `ida32w106`, program names
   `ida32.dll` and `ida.dll`) with `-noanalysis` (Ghidra PE loader, x86:LE:64:default:windows,
   8 GB heap via `JAVA_TOOL_OPTIONS=-Xmx8g`, JDK 25).
2. One `-process` run per program, each with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`strict_select.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll exports).
   The Ghidra-resolved addresses match them exactly for all 16 decompiles.
4. Diffed with `zerg-work\ida32-w106\normalize_diff.py` (carried over from w105): drop the 2-line
   header; address-bearing symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`,
   `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the `/* 0xADDR serial name */`
   metadata comment -> `...ADDR`; whitespace collapsed, blank lines dropped. "Diff lines" = +/-
   lines of the unified diff excluding hunk headers. Both raw and normalized counts are
   reported. Full diffs: `zerg-work\ida32-w106\diff-report.txt`.
5. Cross-check: my ida64 decompiles were diffed against the existing `dll-decomp` evidence twins
   (`crosscheck64.py`). 7 of 8 are 0 residual diff lines. `show_name` has 4 residual lines
   (`func_0x000100364050` vs `netnode_get_name`, `func_0x000100285900` vs `mark_builtin_widgets`);
   the two addresses ARE ida.dll's export addresses of those functions (verified from the PE
   export table), so this is symbol rendering only, not code.

## Summary

| export | ida32.dll address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `next_addr` | `0x10007b0a0` | `0x10007d9a0` | no | 26 | 22 | width only (ea_t param/sentinel, kernel + rangeset offsets) |
| `prev_addr` | `0x10007bac0` | `0x10007e420` | no | 39 | 35 | width only (ea_t, sentinel, ida64 is_cvt64 guard) |
| `getn_fchunk` | `0x100219090` | `0x1002241b0` | no | 6 | 4 | width only (kernel and chunk-tree offsets) |
| `get_prev_fchunk` | `0x100218f20` | `0x100224030` | no | 12 | 10 | width only (kernel and chunk-tree offsets) |
| `get_next_hidden_range` | `0x100079fa0` | `0x10007c870` | no | 12 | 10 | width only (kernel and hidden-range offsets) |
| `getn_hidden_range` | `0x10007a4a0` | `0x10007cd40` | no | 6 | 4 | width only (kernel and hidden-range offsets) |
| `hide_name` | `0x100094ad0` | `0x100097970` | no | 12 | 4 | width only (name param, kernel offset) |
| `show_name` | `0x100095770` | `0x100098670` | no | 18 | 6 | width only (name param, kernel offset) |

Total: 131 raw diff lines, 85 after normalization. No export shows a new export-level logic
difference; the seven-name logic-differing set (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll) is unchanged.

Instruction counts from the Ghidra metadata comments (ida32 vs ida64): next_addr 1228/1229,
prev_addr 1299/1300, getn_fchunk 851/852, get_prev_fchunk 745/746, get_next_hidden_range 711/712,
getn_hidden_range 853/854, hide_name 891/892, show_name 1715/1716.

## Per-export adjudication

### next_addr (ida32 0x10007b0a0, ida.dll 0x10007d9a0) - width only, 22 diff lines

- Signature `uint next_addr(int param_1)` vs `ulonglong next_addr(longlong param_1)`, locals
  `uint` vs `ulonglong`, sentinel `0xffffffff` vs `0xffffffffffffffff`.
- Kernel singleton `+0x5a8` vs `+0x668` (the recurring -0xc0 shift) and the rangeset member
  `+0x328` vs `+0x330`.
- Same control flow: try `next head` via the kernel helper, accept it when it equals
  `param_1 + 1`, else take the rangeset answer and keep the smaller. Only the variable
  assignment order (uVar3/uVar4) differs - a decompiler naming artifact, same data flow.
- Evidence: `dll_next_addr_10007b0a0_ida32.dll.c` / `dll_next_addr_10007d9a0_ida.dll.c`;
  twin `dll-decomp\dll_next_addr_10007d9a0.c`.

### prev_addr (ida32 0x10007bac0, ida.dll 0x10007e420) - width only, 35 diff lines

- Signature `int param_1` vs `longlong param_1`, sentinel `0xffffffff` vs
  `0xffffffffffffffff`, result masks `& 0xffffffff` vs full width, rangeset `+0x328` vs `+0x330`,
  kernel `+0x5a8` vs `+0x668`.
- The one structural-looking difference is the ida64 runtime address-size adaptation:
  `lVar6 = 0x100000000; if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) lVar6 = -1;`
  then `param_1 != lVar6`. ida32 hard-codes the 32-bit BADADDR `-1`. This is the recurring
  is_cvt64 guard (ida.dll supports both 32- and 64-bit databases; ida32.dll is 4-byte-only),
  i.e. width-driven, not a logic change.
- Same helper calls and same min/max selection of the rangeset answer.
- Evidence: `dll_prev_addr_10007bac0_ida32.dll.c` / `dll_prev_addr_10007e420_ida.dll.c`;
  twin `dll-decomp\dll_prev_addr_10007e420.c`.

### getn_fchunk (ida32 0x100219090, ida.dll 0x1002241b0) - width only, 4 diff lines

- Identical body apart from kernel `+0x5a8` vs `+0x668`, the function-chunk tree member
  `+0x550` vs `+0x5a8`, and the helper object passed to the notify callback `+0x538` vs
  `+0x588`.
- Same bounds check `*(uint *)(plVar2 + 1) <= param_1`, same `idx * 0x10` element stride,
  same callback. `param_1` is `uint` in both.
- Evidence: `dll_getn_fchunk_100219090_ida32.dll.c` / `dll_getn_fchunk_1002241b0_ida.dll.c`;
  twin `dll-decomp\dll_getn_fchunk_1002241b0.c`.

### get_prev_fchunk (ida32 0x100218f20, ida.dll 0x100224030) - width only, 10 diff lines

- Signature `undefined4 param_1` vs `undefined8 param_1` (ea_t), kernel `+0x5a8` vs `+0x668`,
  chunk tree `+0x550` vs `+0x5a8`, notify object `+0x538` vs `+0x588`.
- Same probe on the chunk tree, same clamp to tree capacity, same callback.
- Evidence: `dll_get_prev_fchunk_100218f20_ida32.dll.c` /
  `dll_get_prev_fchunk_100224030_ida.dll.c`; twin `dll-decomp\dll_get_prev_fchunk_100224030.c`.

### get_next_hidden_range (ida32 0x100079fa0, ida.dll 0x10007c870) - width only, 10 diff lines

- Signature `undefined4 param_1` vs `undefined8 param_1`, kernel `+0x5a8` vs `+0x668`,
  hidden-range tree `+0x488` vs `+0x4b8`, helper object `+0x470` vs `+0x498` (twice).
- Same `lower_bound`-style probe, same clamp to tree size, same notify callback with the
  same five arguments.
- Evidence: `dll_get_next_hidden_range_100079fa0_ida32.dll.c` /
  `dll_get_next_hidden_range_10007c870_ida.dll.c`; twin
  `dll-decomp\dll_get_next_hidden_range_10007c870.c`.

### getn_hidden_range (ida32 0x10007a4a0, ida.dll 0x10007cd40) - width only, 4 diff lines

- `param_1` is `uint` in both; only kernel `+0x5a8` vs `+0x668`, hidden-range tree
  `+0x488` vs `+0x4b8` and notify object `+0x470` vs `+0x498` differ.
- Same capacity clamp and same callback.
- Evidence: `dll_getn_hidden_range_10007a4a0_ida32.dll.c` /
  `dll_getn_hidden_range_10007cd40_ida.dll.c`; twin `dll-decomp\dll_getn_hidden_range_10007cd40.c`.

### hide_name (ida32 0x100094ad0, ida.dll 0x100097970) - width only, 4 diff lines

- Signature `undefined4 param_1` vs `undefined8 param_1` (ea_t), kernel `+0x5a8` vs `+0x668`.
- The first call is the same virtual call through the kernel vtable (`(**vtable)(param_1)`);
  ida32 renders it as `FUN_100145560`, ida64 as `func_0x00010014ccd0` - an unresolved-indirect
  rendering artifact, both internal (non-export) targets.
- The rest is byte-identical after address normalization: `(2,0,param_1)` event, the
  `{1, 0}` stack pair and the same two tail calls.
- Evidence: `dll_hide_name_100094ad0_ida32.dll.c` / `dll_hide_name_100097970_ida.dll.c`;
  twin `dll-decomp\dll_hide_name_100097970.c`.

### show_name (ida32 0x100095770, ida.dll 0x100098670) - width only, 6 diff lines

- Signature `undefined4 param_1` vs `undefined8 param_1`, `ea2node` result `undefined4` vs
  `undefined8`, kernel `+0x5a8` vs `+0x668`.
- All call targets correspond one-to-one; the only cross-check residue is Ghidra rendering
  `netnode_get_name` and `mark_builtin_widgets` by name in the stored twin but as
  `func_0x...` in my fresh decompile (verified: `0x100364050` = netnode_get_name,
  `0x100285900` = mark_builtin_widgets in ida.dll's export table).
- Evidence: `dll_show_name_100095770_ida32.dll.c` / `dll_show_name_100098670_ida.dll.c`;
  twin `dll-decomp\dll_show_name_100098670.c`.

## Conclusion

Eight previously uncompared ida32 exports: all eight are width-only after address
normalization (ea_t/value_t parameters and sentinels, pointer-sized tree members and kernel
object layout shifts, the ida64 is_cvt64 address-size guard, stack/variable naming artifacts).
No export changes the seven-name logic-differing set. Running unique total: 875 compared
exports (867 + 8); the coordinator maintains the official bookkeeping.
