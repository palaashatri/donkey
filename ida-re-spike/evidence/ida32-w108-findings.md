# ida32-w108: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w108. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`load_nonbinary_file`, `get_offset_expr`, `insn_add_off_drefs`, `gen_use_arg_tinfos`,
`parse_decls_for_srclang`, `import_module`, `print_decls`, `make_name_user`.

## Selection check

- Already-compared record: the 107 `ida32-w*` findings files (plus `ida32-verdicts`,
  `ida32core`, `ida32more`, `ida32next`, `ida32next2`), the report `ida-re/report/ida-pro-reverse-engineering.md`
  and the swarm board.
- Name check: each of the eight names appears 0 times in the `ida32-*findings.md` files except
  `parse_decls_for_srclang`, which occurs once in `ida32-w53-findings.md` only as a sibling-file
  note for the compared `parse_decls` (`parse_decls` itself is 0x100265a80, a different function) -
  so none of the eight was itself compared.
- Decisive address check: the ida32 address of each of the eight appears 0 times in every
  `ida32-*findings.md` file, the report and the board (comparisons cite the ida32 address, and
  the check was validated: the eight known compared pairs - init_database, save_database,
  get_loader_name, get_loader_name_from_dll, init_plugins, set_processor_type, get_idp_name,
  0x100266050 - all have their ida32 addresses present in the record).
- ida.dll twin evidence file exists for all eight in `dll-decomp` (see table).
- Note: many names also occur in ida.dll-side catalog sections of the report (F153/F242/F306/
  F310/F289 etc.); those are ida.dll documentation, not ida32 comparisons.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w108\ghidra-proj` (project `ida32w108`, program names
   `ida32.dll` and `ida.dll`) with `-noanalysis` (Ghidra PE loader, x86:LE:64:default:windows,
   8 GB heap via `JAVA_TOOL_OPTIONS=-Xmx8g`, JDK 25).
2. One `-process` run per program, each with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`pe_exports.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll exports).
   The Ghidra-resolved addresses match them exactly for all 16 decompiles.
4. Diffed with `zerg-work\ida32-w108\normalize_diff.py` (carried over from w107): drop the 2-line
   header; address-bearing symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`,
   `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the `/* 0xADDR serial name */`
   metadata comment -> `...ADDR`; whitespace collapsed, blank lines dropped. "Diff lines" = +/-
   lines of the unified diff excluding hunk headers. Both raw and normalized counts are
   reported. Full diffs: `zerg-work\ida32-w108\diff-report.txt`.
5. Cross-check: my ida64 decompiles were diffed against the existing `dll-decomp` evidence twins
   (`crosscheck64.py`). All 8 are 0 residual diff lines after normalization.

## Summary

| export | ida32.dll address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `load_nonbinary_file` | `0x100253130` | `0x10025e5b0` | no | 4 | 2 | width only (kernel struct offset 0x5c0 -> 0x680) |
| `get_offset_expr` | `0x1000c0430` | `0x1000c3ef0` | no | 8 | 6 | width only (kernel struct offset 0x5a8 -> 0x668, ea_t params) |
| `insn_add_off_drefs` | `0x1000b1fc0` | `0x1000b5370` | no | 8 | 6 | width only (kernel offset 0x5a8 -> 0x668, insn_t field +8 -> +0x10) |
| `gen_use_arg_tinfos` | `0x100265270` | `0x100270d90` | no | 30 | 20 | width only (kernel offset 0x590 -> 0x650, ea_t param/return, stack slots) |
| `parse_decls_for_srclang` | `0x1002a86b0` | `0x1002b4230` | no | 4 | 2 | width only (kernel struct offset 0x680 -> 0x740) |
| `import_module` | `0x1002f61c0` | `0x100302b60` | no | 6 | 2 | width only (third param undefined4 -> undefined8) |
| `print_decls` | `0x100279e50` | `0x100285a60` | no | 16 | 2 | width only (kernel struct offset 0x5a8 -> 0x668) |
| `make_name_user` | `0x1000953c0` | `0x1000982b0` | no | 18 | 4 | width only (kernel offset 0x5a8 -> 0x668, ea_t param) |

Total normalized diff lines: 44 (raw 94). No is_cvt64 guard and no genuine logic difference in
this batch; the logic-differing set stays at seven (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

Every kernel-struct slot touched shifts by exactly -0xc0 (32 pointers x 4 bytes), the known
width delta: 0x590 -> 0x650, 0x5a8 -> 0x668, 0x5c0 -> 0x680, 0x680 -> 0x740.

## Per-export notes

- `load_nonbinary_file` (0x100253130 / 0x10025e5b0): thin forwarder through the kernel vtable -
  `FUNADDR(*(undefined8 *)(lRam + 0x5c0), ...)` vs `lRam + 0x680`. Difference is the
  kernel-struct offset only, i.e. width.
- `get_offset_expr` (0x1000c0430 / 0x1000c3ef0): forwarder through `lRam + 0x5a8` vs `+0x668`;
  parameters 2, 5 and 6 render as `undefined4` in ida32 vs `undefined8` in ida64 (ea_t-sized
  arguments passed through unchanged). Same single call.
- `insn_add_off_drefs` (0x1000b1fc0 / 0x1000b5370): kernel offset 0x5a8 vs 0x668; the operand
  address field of the insn record is read as `*(undefined4 *)(param_1 + 8)` in ida32 vs
  `*(undefined8 *)(param_1 + 0x10)` in ida64 - the ea_t field widened and everything after it
  shifted. Same two vtable calls with the same argument order.
- `gen_use_arg_tinfos` (0x100265270 / 0x100270d90): ea_t parameter (`undefined4` vs
  `undefined8`); `get_spd` returns `int` vs `longlong`; the local slot `iStack_18` is 4 bytes in
  ida32 vs 8 bytes in ida64, shifting the neighbouring counter `iStack_14` -> `iStack_10`. The
  operand loop walks `param_3[1]` entries with stride 0x14 in both builds, tests `*piVar4 == 1`
  and counts identically. Kernel offset 0x590 vs 0x650. Same control flow.
- `parse_decls_for_srclang` (0x1002a86b0 / 0x1002b4230): the TIL parser object is fetched at
  `lRam + 0x680` vs `+0x740`, then the same mutex lock and parse path. Width only.
- `import_module` (0x1002f61c0 / 0x100302b60): body identical; only the third parameter renders
  as `undefined4` vs `undefined8` (a size/count argument). Width only.
- `print_decls` (0x100279e50 / 0x100285a60): default printer argument fetched from
  `*(longlong *)(lRam + 0x5a8) + 8` vs `+0x668`; the rest of the printing path is unchanged.
- `make_name_user` (0x1000953c0 / 0x1000982b0): ea_t parameter (`undefined4` vs `undefined8`);
  kernel offset 0x5a8 vs 0x668; same `FUNADDR(vtable, ea, 4)` call and the same flag test
  `(uVar3 >> 0xe & 1) == 0`.

## Evidence

- Decompiles: `zerg-work\ida32-w108\work\decomp-ida32\dll_<name>_<addr>_ida32.dll.c` and
  `zerg-work\ida32-w108\work\decomp-ida64\dll_<name>_<addr>_ida.dll.c` (16 files; also copied
  into `ida-re\evidence\dll-decomp`).
- Diffs: `zerg-work\ida32-w108\diff-report.txt` (full unified diffs, all 8 pairs).
- Cross-check vs canonical ida.dll evidence: `zerg-work\ida32-w108\crosscheck64.txt`
  (0 residual lines for all 8).
- Address tables: `zerg-work\ida32-w108\ida32-exports-addr.txt` and `ida-exports-addr.txt`
  (from `pe_exports.py`).
