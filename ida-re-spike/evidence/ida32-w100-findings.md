# ida32-w100: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w100 (swarm zerg-20261222060908). Own scope: comparison of eight ida32.dll
functions against their ida.dll twins. Eight exports chosen from
`ida-re/evidence/ida32-dll-exports.txt`, each verified absent from the already-compared list
(all `ida32*-findings.md` rounds, w1-w99 included) and each having an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`append_to_flowchart`, `calc_reference_data`, `construct_macro`, `create_outctx`,
`apply_startup_sig`, `capture_process_output`, `vshow_hex`, `set_bpt_ui_interface`.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w100\ida32w100` with `-noanalysis`
   (Ghidra PE loader, x86:LE:64:default:windows, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM`).
2. One `-process` run per program, each with `DecompileSelected.java` decompiling the same
   eight exports by name into `decomp32\` and `decomp64\`.
3. Diffed with `zerg-work\ida32-w100\normalize_diff.py` using the same normalization rules as
   ida32core/ida32-w1: drop the 3-line header; `lRam/puRam00000001XXXXXXXX` -> `ADDR`;
   `func_0x0001XXXXXXXX` -> `func_ADDR`; `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX` and
   `_?DAT_1XXXXXXXX` -> `ADDR`; bare `0x1XXXXXXXX` -> `0xADDR`.
   "Diff lines" = +/- lines of the unified diff excluding hunk headers.
4. A second pass added two rules for symbols the standard set misses
   (`uRam00000001XXXXXXXX`, `code_r0x...` labels) to prove the residual lines of three pairs are
   address-only; both counts are reported below.

## Summary

| export | ida32 address | ida.dll address | normalized-equal | diff lines (std rules) | diff lines (extended rules) | verdict |
|---|---|---|---|---|---|---|
| `append_to_flowchart` | `0x100240100` | `0x10024b500` | no | 194 | 190 | width only |
| `calc_reference_data` | `0x1000c01f0` | `0x1000c3c80` | no | 8 | 8 | width only |
| `construct_macro` | `0x1000ba040` | `0x1000bd6e0` | no | 75 | 75 | width only |
| `create_outctx` | `0x1000ba080` | `0x1000bd720` | no | 4 | 4 | width only |
| `apply_startup_sig` | `0x10021e5b0` | `0x1002299c0` | no | 12 | 12 | width only |
| `capture_process_output` | `0x1003aa340` | `0x1003b9360` | no | 32 | 2 | width only (residual = plate comment) |
| `vshow_hex` | `0x1003bd1c0` | `0x1003cc1d0` | no | 2 | 2 | effectively identical (plate comment only) |
| `set_bpt_ui_interface` | `0x100172a60` | `0x100179e50` | no | 4 | 2 | effectively identical (plate comment only) |

Total: 331 diff lines with the standard rules, 295 after normalizing the two extra symbol
classes. No pair shows a logic difference; the seven-name logic-differing set
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll) is unchanged.

## Per-export adjudication

### append_to_flowchart (ida32 0x100240100, ida.dll 0x10024b500) - not equal, 194 diff lines

- **Signature:** `(longlong *param_1, uint param_2, uint param_3)` vs
  `(longlong *param_1, ulonglong param_2, ulonglong param_3)` - two `ea_t` arguments.
- **qflow_chart/span element width:** the span array indexed through `param_1[8]` (ida32) vs
  `param_1[9]` (ida.dll), and the element stride `0x38` vs `0x40`. Each element is a
  `{ea_t start, ea_t end}` pair: two 4-byte EAs (8 bytes less) in ida32.
- **std::map (RB-tree) of EA keys:** node allocation `0x28` vs `0x30`, key stored at `+0x1c`
  vs `+0x20`, payload int at `+0x20` vs `+0x28`. The key is `ea_t`, and the 64-bit build pads
  the key to its 8-byte alignment; the color byte at `+0x19` is unchanged in both.
- **Container max-size sentinel:** `0x666666666666666` vs `0x555555555555555` - exactly
  `0x0FFFFFFFFFFFFFFF / 0x28` vs `/ 0x30`, i.e. derived from the node size, not a hand-set
  constant.
- **Stack range_t:** `CONCAT44(param_3,param_2)` (one 8-byte slot) vs two separate
  `ulonglong` slots; the stack `range_t` shrinks the same way.
- **Kernel global:** `+0x5a8` vs `+0x668` (the usual `-0xc0`).
- **Unchanged:** every branch and call (`FUN(0x28/0x30)` allocation, tree insertion helper,
  the `0x101` magic, the `swi(3)` overflow trap, the cleanup loop and the `bVar` return).

### calc_reference_data (ida32 0x1000c01f0, ida.dll 0x1000c3c80) - not equal, 8 diff lines

- **Signature:** `param_3` and `param_5` are `undefined4` (ea_t) vs `undefined8`.
- **Kernel global:** `+0x5a8` vs `+0x668`.
- The body is one forwarding call with identical arguments in both.

### construct_macro (ida32 0x1000ba040, ida.dll 0x1000bd6e0) - not equal, 75 diff lines

- **Kernel global:** `+0x5a8` vs `+0x668`; the re-entrancy guard byte is `+0x4da` vs `+0x50a`
  and the macro/tinfo tree is at `+0x4f0` vs `+0x538` - internal offsets of the 32-bit object.
- **insn_t layout:** `param_2+0x8` (4-byte EA) vs `+0x10` (8-byte EA); the operand length
  `ushort` at `+0xe` vs `+0x1a`; the aux flag word `ushort` at `+0x16` vs `+0x22`. Same fields,
  same order, same masks (`& 2`, `| 1`).
- **EA arithmetic:** `(uint)*(ushort *)(param_2 + 0xe) + *(int *)(param_2 + 8)` vs
  `(ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10)` - identical
  expression at 32-bit width; the invalid-EA store is `0xffffffff` vs `0xffffffffffffffff`
  (BADADDR).
- **Unchanged:** the flag tests (`0x600`/`0x400`/`0x200`), the `(uVar >> 0xc) & 1` test, all
  call arguments and both guard set/reset paths.

### create_outctx (ida32 0x1000ba080, ida.dll 0x1000bd720) - not equal, 4 diff lines

- **Signature:** first argument `undefined4` (ea_t) vs `undefined8`.
- The body (`FUN(200)` allocation and initialization) is identical; only the address comment
  differs.

### apply_startup_sig (ida32 0x10021e5b0, ida.dll 0x1002299c0) - not equal, 12 diff lines

- **Signature:** first argument `undefined4` vs `undefined8`.
- **Tree node size:** allocation/free `0x20` vs `0x28` (the same EA-key map node as
  `append_to_flowchart`).
- **Kernel global:** `+0x5a8` vs `+0x668`.
- **Unchanged:** the `0x101` magic, the tree-walk loop and the return value.

### capture_process_output (ida32 0x1003aa340, ida.dll 0x1003b9360) - not equal, 32 diff lines

- All 32 lines are `code_r0x...` label names plus the plate comment; after mapping the labels
  to `code_ADDR` the only residual is the address comment. Control flow, Win32 calls
  (`GetExitCodeProcess`, `GetLastError`, `CloseHandle`), time arithmetic and error codes
  (`-1`, `0x102`, `-9`) are identical.

### vshow_hex (ida32 0x1003bd1c0, ida.dll 0x1003cc1d0) - not equal, 2 diff lines

- Only the plate comment differs (`0x3cc1d0  1883` vs `0x3bd1c0  1882`; the trailing counter
  is decompiler-internal). The body, including the `_DAT ^ stackcookie` canary check, is
  textually identical.

### set_bpt_ui_interface (ida32 0x100172a60, ida.dll 0x100179e50) - not equal, 4 diff lines

- `uRam0000000101f6c770 = param_1` vs `uRam0000000101f51770 = param_1`: the same global at a
  different address in the two builds (4 diff lines with the standard rules, 2 - the comment
  lines - once `uRam` is normalized).

## Cross-export note

`append_to_flowchart`, `construct_macro` and `apply_startup_sig` reproduce the standard
`+0x5a8` (ida32) vs `+0x668` (ida.dll) kernel-global shift and the `-0xc0` family of object
offsets. The std::map-of-EA node is `0x28` vs `0x30` bytes, and its `max_size` sentinel moves
with it (`0x666666666666666` vs `0x555555555555555`). Every difference across the eight pairs
is an address-width, struct-layout or address-literal artifact; none changes control flow,
compared constants or call arguments.

[done] eight new exports (append_to_flowchart, calc_reference_data, construct_macro, create_outctx, apply_startup_sig, capture_process_output, vshow_hex, set_bpt_ui_interface) compared: all width-only, no logic difference; logic-differing set stays seven.
