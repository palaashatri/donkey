# ida32-w105: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w105. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`calc_min_align`, `calc_def_align`, `change_codepage`, `choose_ioport_device`,
`declaration_compiler_t__parse_decl`, `eval_idc_expr`, `h2ti`, `read_regargs`.

## Selection check

- Conservative over-approximation (same method as ida32-w104): every `ida32-*findings.md` file,
  every report section that mentions ida32, and the swarm board were tokenised; any ida32/ida.dll
  export name appearing as an exact token was treated as already compared - a 1,123-name set
  (the official count is 859, so the filter over-excludes). 701 of the 1,896 ida32 exports
  remained candidates, each with an ida.dll twin evidence file whose filename address equals the
  ida.dll PE export address.
- Direct `\bname\b` grep of all `ida32-*findings.md`: 0 hits for each of the eight.
- Decisive check: the **ida32 address** of each of the eight (comparisons always cite it) appears
  0 times in every `ida32-*findings.md`, the report and the board:
  `0x100079010`, `0x100078e80`, `0x1003a39b0`, `0x101926b10`, `0x1002ef650`, `0x10033ec20`,
  `0x100233b40`, `0x1002fb960` - all 0 hits.
- The only whole-report mentions of these names are ida.dll-side catalog lines (e.g.
  "`calc_min_align` `0x10007b7d0`" - the ida.dll address), not ida32 comparisons.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w105\ghidra-proj` (project `ida32w105`) with
   `-noanalysis` (Ghidra PE loader, x86:LE:64:default:windows, 8 GB heap via
   `GHIDRA_HEADLESS_MAXMEM`, JDK 25).
2. One `-process` run per program, each with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`select_candidates.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll
   exports). The Ghidra-resolved addresses match them exactly for all 16 decompiles.
4. Diffed with `zerg-work\ida32-w105\normalize_diff.py`: drop the 2-line header; address-bearing
   symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`, `_?DAT_1XXXXXXXX`,
   `lRam0000000101XXXXXXXX`, `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the
   `/* 0xADDR serial name */` metadata comment -> `...ADDR`; whitespace collapsed, blank lines
   dropped. "Diff lines" = +/- lines of the unified diff excluding hunk headers. Both raw and
   normalized counts are reported. Full diffs: `zerg-work\ida32-w105\diff-report.txt`.
5. Cross-check: my ida64 decompiles were diffed against the existing `dll-decomp` evidence twins
   (`crosscheck64.py`). 7 of 8 are 0 residual diff lines. `read_regargs` has one residual line:
   `func_0x0001003afc60();` (mine) vs `qfree();` (twin) - `0x1003afc60` IS ida.dll's `qfree`
   export address, so this is symbol rendering only, not code.

## Summary

| export | ida32.dll address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `calc_min_align` | `0x100079010` | `0x10007b7d0` | no | 4 | 2 | width only (ea_t parameter) |
| `calc_def_align` | `0x100078e80` | `0x10007b630` | no | 8 | 6 | width only (ea_t parameter, struct offsets) |
| `change_codepage` | `0x1003a39b0` | `0x1003b29d0` | yes | 22 | 0 | identical |
| `choose_ioport_device` | `0x101926b10` | `0x10193e640` | yes | 4 | 0 | identical |
| `declaration_compiler_t__parse_decl` | `0x1002ef650` | `0x1002fbcf0` | no | 12 | 2 | width only (kernel-global shift) |
| `eval_idc_expr` | `0x10033ec20` | `0x10034c680` | no | 10 | 6 | width only (idcv value width) |
| `h2ti` | `0x100233b40` | `0x10023eef0` | no | 14 | 10 | width only (kernel-global shift, stack frame) |
| `read_regargs` | `0x1002fb960` | `0x100309080` | no | 32 | 22 | width only (record/ea_t widths) |

Total: 106 raw diff lines, 48 after normalization. No export shows a new export-level logic
difference; the seven-name logic-differing set (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll) is unchanged.

Instruction counts from the Ghidra metadata comments (ida32 vs ida64): calc_min_align 136/136,
calc_def_align 126/126, change_codepage 159/159, choose_ioport_device 166/166, parse_decl
264/265, eval_idc_expr 413/414, h2ti 861/862, read_regargs 1496/1497.

## Per-export adjudication

### calc_min_align (ida32 0x100079010, ida.dll 0x10007b7d0) - width only, 2 diff lines

- Only residual line: signature `int calc_min_align(uint param_1)` vs
  `int calc_min_align(ulonglong param_1)` - the `ea_t`/size parameter is 4 bytes in ida32.
- Body is identical: same bit-counting loop (`for (; param_1 != 0; param_1 >>= 1) iVar1++`),
  same return.
- Evidence: `work\decomp-ida32\dll_calc_min_align_100079010_ida32.dll.c`,
  `work\decomp-ida64\dll_calc_min_align_10007b7d0_ida.dll.c`,
  twin `dll-decomp\dll_calc_min_align_10007b7d0.c`.

### calc_def_align (ida32 0x100078e80, ida.dll 0x10007b630) - width only, 6 diff lines

- Signature `undefined4 param_1` vs `undefined8 param_1` (ea_t).
- Kernel singleton `+0x5a8` vs `+0x668` (the recurring -0xc0 shift), and the field inside the
  pointed-to object `+0x4f0` vs `+0x538` (object layout grows by pointer-sized members).
- Record field read `*(char *)(lVar2 + 0x17)` vs `+0x2b` - the same field at a shifted offset.
- Same control flow and constants (2, 1, 3, 4, 5, `'\x02'` test), same return paths.
- Evidence: `dll_calc_def_align_100078e80_ida32.dll.c` / `dll_calc_def_align_10007b630_ida.dll.c`;
  twin `dll-decomp\dll_calc_def_align_10007b630.c`.

### change_codepage (ida32 0x1003a39b0, ida.dll 0x1003b29d0) - identical, 0 diff lines

- All 22 raw diff lines carry only build addresses (globals, call targets, UNK data refs, the
  `code_r0x` label); after normalization both decompilations are identical.
- Same MultiByteToWideChar / WideCharToMultiByte sequence, same qvector reserve/grow logic,
  same fallback copy and cleanup.
- Evidence: `dll_change_codepage_1003a39b0_ida32.dll.c` / `dll_change_codepage_1003b29d0_ida.dll.c`;
  twin `dll-decomp\dll_change_codepage_1003b29d0.c`.

### choose_ioport_device (ida32 0x101926b10, ida.dll 0x10193e640) - identical, 0 diff lines

- The only raw difference is the address of the UNK data object (`&UNK_101e0f070` vs
  `&UNK_101e28ce0`) - normalized.
- Same local struct `{&UNK, param_3}`, same null-guard on `param_3`, same tail call
  `choose_ioport_device2(param_1, param_2, ppuVar1)`.
- Evidence: `dll_choose_ioport_device_101926b10_ida32.dll.c` /
  `dll_choose_ioport_device_10193e640_ida.dll.c`; twin `dll-decomp\dll_choose_ioport_device_10193e640.c`.

### declaration_compiler_t__parse_decl (ida32 0x1002ef650, ida.dll 0x1002fbcf0) - width only, 2 diff lines

- Only residual line: kernel singleton `+0x5a8` vs `+0x668` in the `param_3 == 0` default path.
- Same mask translation of the public flag word (`(param_5 & 2) << 10 | 0x420 | (param_5 & 0x1f0) << 8`,
  then bits 0x11, 10, 0xb, 0xc, 0xe OR-ing 0x1000000/0x20000/0x40000/0x80000/0x200000), same
  clear of bit 8, same call sequence and same `& 0xffffffffffffff00` return mask.
- Evidence: `dll_declaration_compiler_t__parse_decl_1002ef650_ida32.dll.c` /
  `dll_declaration_compiler_t__parse_decl_1002fbcf0_ida.dll.c`;
  twin `dll-decomp\dll_declaration_compiler_t__parse_decl_1002fbcf0.c`.

### eval_idc_expr (ida32 0x10033ec20, ida.dll 0x10034c680) - width only, 6 diff lines

- Signature `undefined4 param_2` vs `undefined8 param_2` (the idcv value is pointer-sized), stack
  slot `undefined4 uStack_10` vs `undefined8 uStack_10`, and the store
  `*(undefined4 *)(param_1 + 8) = 0` vs `*(undefined8 *)(param_1 + 8) = 0` (zeroing a
  pointer-sized field of the idcv record at the same offset +8).
- Same `free_idcv()`, same `*param_1 = 2`, same `&UNK` snippet descriptor setup, same
  `eval_idc_snippet(param_1, param_3, param_4, &puStack_18)` call.
- Evidence: `dll_eval_idc_expr_10033ec20_ida32.dll.c` / `dll_eval_idc_expr_10034c680_ida.dll.c`;
  twin `dll-decomp\dll_eval_idc_expr_10034c680.c`.

### h2ti (ida32 0x100233b40, ida.dll 0x10023eef0) - width only, 10 diff lines

- Signature is identical. Kernel singleton `+0x5a8` vs `+0x668` (twice), and the local exit
  object `auStack_2a8 [672]` vs `auStack_2b8 [688]` - the 0x10 frame growth expected when
  pointer-sized members widen.
- Same three calls with the same 11/3/1 arguments, same `param_3 == 0 -> 0xfffffffb` early
  return, same result variable.
- Evidence: `dll_h2ti_100233b40_ida32.dll.c` / `dll_h2ti_10023eef0_ida.dll.c`;
  twin `dll-decomp\dll_h2ti_10023eef0.c`.

### read_regargs (ida32 0x1002fb960, ida.dll 0x100309080) - width only, 22 diff lines

- Signature `undefined4 *param_1` vs `undefined8 *param_1` - the argument record holds
  pointer/ea-sized members. Kernel singleton `+0x5a8` vs `+0x668`.
- Field accesses are the same logical fields at pointer-scaled offsets:
  `(uint)param_1[2]` (byte 8) vs `*(uint *)(param_1 + 2)` (byte 0x10) - flags;
  `param_1[0x16]` (0x58) vs `*(uint *)(param_1 + 0xe)` (0x70) - count;
  `*(longlong *)(param_1 + 0x18)` (0x60) vs `param_1[0xf]` (0x78) - array pointer.
- Stack slot `undefined4 auStackX_8[2]` vs `undefined8 uStackX_8` is the same 8-byte
  by-address buffer in both.
- Same calls in the same order: probe of the kernel object, netnode read
  `(..., 0x6000, 0x53)`, `qcalloc(count, 0x18)`, same OOM path ending in `swi(3)`, same
  `unpack_dd`/two `unpack_ds` per record and same 0x18-byte record stride (`puVar6 += 3`
  qwords in both). Cleanup is `qfree` in both builds (`0x1003a0e10` vs `0x1003afc60`, the
  only line the twin cross-check renders differently).
- Evidence: `dll_read_regargs_1002fb960_ida32.dll.c` / `dll_read_regargs_100309080_ida.dll.c`;
  twin `dll-decomp\dll_read_regargs_100309080.c`.

## Conclusion

Eight previously uncompared ida32 exports: two are fully identical after address normalization
(`change_codepage`, `choose_ioport_device`) and six are width-only (ea_t/value_t parameters,
pointer-sized record fields, kernel and object layout shifts, stack-frame sizes). No export
changes the seven-name logic-differing set. Running unique total: 867 compared exports
(859 + 8); the coordinator maintains the official bookkeeping.
