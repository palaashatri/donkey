# ida32-w107: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w107. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`check_for_table_jump`, `find_suspop`, `get_spoiled_reg`, `reanalyze_noret_flag`,
`handle_fixups_in_macro`, `extract_module_from_archive`, `move_segm_strerror`,
`strdiff_t_serialize`.

## Selection check

- Already-compared record: every `ida32-*findings.md` file (115 rounds), every report section
  that mentions ida32, and the swarm board were tokenised; any ida32/ida.dll export name
  appearing as an exact token was treated as already compared - a 1,140-name set from
  1,896 ida32 exports (the official count is 875, so the filter over-excludes).
- After also requiring an ida.dll twin evidence file in `dll-decomp` at the ida.dll PE export
  address, 674 exports remained (conservative over-approximation: this only removes names,
  never adds a compared one).
- Decisive check: the **ida32 address** of each of the eight (comparisons always cite it)
  appears 0 times in every `ida32-*findings.md`, the report and the board:
  `0x10013abd0`, `0x1001e4540`, `0x1000baf80`, `0x100219240`, `0x10009afb0`, `0x100201510`,
  `0x100207a40`, `0x10015a4a0` - all 0 hits.
- The only whole-report mentions of these names are ida.dll-side catalog lines (e.g.
  `check_for_table_jump 0x100148140` in F153's catalog, `move_segm_strerror 0x100212050` in
  F242, `strdiff_t_serialize 0x100161680` in F306), not ida32 comparisons.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w107\ghidra-proj` (project `ida32w107`, program names
   `ida32.dll` and `ida.dll`) with `-noanalysis` (Ghidra PE loader, x86:LE:64:default:windows,
   8 GB heap via `JAVA_TOOL_OPTIONS=-Xmx8g`, JDK 25).
2. One `-process` run per program, each with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds independently confirmed with an own PE export-table parser
   (`final_select.py`; image base `0x100000000`, 1,896 ida32 exports, 1,897 ida.dll exports).
   The Ghidra-resolved addresses match them exactly for all 16 decompiles.
4. Diffed with `zerg-work\ida32-w107\normalize_diff.py` (carried over from w106): drop the 2-line
   header; address-bearing symbols (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`,
   `func_0x...`, `code_r0x...`), bare `0x1XXXXXXXX` addresses and the `/* 0xADDR serial name */`
   metadata comment -> `...ADDR`; whitespace collapsed, blank lines dropped. "Diff lines" = +/-
   lines of the unified diff excluding hunk headers. Both raw and normalized counts are
   reported. Full diffs: `zerg-work\ida32-w107\diff-report.txt`.
5. Cross-check: my ida64 decompiles were diffed against the existing `dll-decomp` evidence twins
   (`crosscheck64.py`). 6 of 8 are 0 residual diff lines. `get_spoiled_reg` and
   `handle_fixups_in_macro` have 2 residual lines each, all symbol rendering only:
   `func_0x00010009f4e0` vs `get_ph`, `func_0x00010007c820` vs `get_item_end` - the two
   addresses ARE ida.dll's export addresses of those functions (verified from the PE export
   table), so this is not code.

## Summary

| export | ida32.dll address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `check_for_table_jump` | `0x10013abd0` | `0x100148140` | no | 4 | 2 | width only (kernel struct offset 0x5a8 -> 0x668, the known -0xc0 shift) |
| `find_suspop` | `0x1001e4540` | `0x1001edc70` | no | 40 | 28 | width only (ea_t param + BADADDR, stack slots, kernel struct offset) |
| `get_spoiled_reg` | `0x1000baf80` | `0x1000be680` | no | 14 | 8 | width only (insn_t/op_t field offsets and op_t stride 0x18 -> 0x28) |
| `reanalyze_noret_flag` | `0x100219240` | `0x100224310` | no | 30 | 22 | width only (ea_t param, func_t field layout, kernel vtable offset) |
| `handle_fixups_in_macro` | `0x10009afb0` | `0x10009dfe0` | no | 113 | 109 | width only (ea_t map key, RB-node layout, kernel offset, x64 varargs artifacts) |
| `extract_module_from_archive` | `0x100201510` | `0x10020b4d0` | no | 4 | 2 | width only (kernel struct offset 0x528 -> 0x5e8) |
| `move_segm_strerror` | `0x100207a40` | `0x100212050` | yes | 28 | 0 | identical (all 28 raw lines are address/string-table constants) |
| `strdiff_t_serialize` | `0x10015a4a0` | `0x100161680` | no | 16 | 2 | effectively identical (only the "Could not recover jumptable" warning address 0x10015a562 -> 0x100161742) |

Total normalized diff lines: 173. No is_cvt64 guard and no genuine logic difference in this
batch; the logic-differing set stays at seven (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll).

## Per-export notes

- `check_for_table_jump` (0x10013abd0 / 0x100148140): a thin forwarder through the kernel
  vtable - `FUNADDR(*(undefined8 *)(lRam + 0x5a8), ...)` vs `lRam + 0x668`. Difference is the
  kernel-struct offset only (-0xc0 = 32 pointers x 4 bytes), i.e. width.
- `find_suspop` (0x1001e4540 / 0x1001edc70): signature `uint` vs `ulonglong` (ea_t) and
  `uint *` stack outputs vs 8-byte slots; BADADDR `0xffffffff` vs `0xffffffffffffffff`;
  `callui(9,0,...)` writes the same two values into wider slots and the two consumers are
  swapped in the same way in both builds; kernel offset 0x5a8 vs 0x668. Same control flow.
- `get_spoiled_reg` (0x1000baf80 / 0x1000be680): field offsets into the insn/op record shift
  by the ea_t width: `+0xc -> +0x18` (op count), `+0x19 -> +0x29`, `+0x1e -> +0x2e`, and the
  per-operand stride `0x18 -> 0x28` (op_t is 0x18 bytes in ida32, 0x28 in ida64). The loop
  bound 8 and the bitmask test are unchanged.
- `reanalyze_noret_flag` (0x100219240 / 0x100224310): ea_t parameter (`undefined4` vs
  `undefined8`); function lookup via kernel vtable `+0x538` vs `+0x588` and `puVar3[4]` vs
  `puVar3[3]` (next pointer field moved by func_t layout); flag word read/written at
  `puVar3+2` as 4-byte index in ida32 vs 8-byte index in ida64 (same bit 0xf / mask
  0xfffffffffffffbff / 0x200), kernel offset 0x5a8 vs 0x668. Same logic.
- `handle_fixups_in_macro` (0x10009afb0 / 0x10009dfe0): ea_t parameter (`uint` vs
  `undefined8 *`); the lower_bound-style RB-tree walk is the same; node key read at `+0x1c`
  vs `+0x20` and node value at `+0x20` vs `+0x28` (node payload holds an ea_t key);
  `interr(0x60b)` vs `interr(0x60b,...)` shows the x64 register-argument convention (the
  extra operands are decompiler-visible varargs, not new arguments); the `auVar9` shuffle at
  entry is the x64 aggregate-passing artifact. Kernel offset 0x5a8 vs 0x668.
- `extract_module_from_archive` (0x100201510 / 0x10020b4d0): thin forwarder, kernel offset
  0x528 vs 0x5e8 only.
- `move_segm_strerror` (0x100207a40 / 0x100212050): identical after address normalization; the
  28 raw diff lines are error-message string addresses.
- `strdiff_t_serialize` (0x10015a4a0 / 0x100161680): the single normalized difference is the
  decompiler warning comment "Could not recover jumptable at 0x00010015a562" vs
  "0x000100161742" (a 16-digit address form the normalizer keeps); the emitted code is the
  same.
