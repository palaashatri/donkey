# ida32-w101: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w101. Own scope: comparison of eight ida32.dll functions against their ida.dll
twins. Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt`, each verified absent
from the already-compared list (all 101 `ida32-*findings.md` files, w1-w100, plus
ida32core/more/next/next2/verdicts/ranking; exact-token check, 0 hits each) and each having an
ida.dll evidence file in `ida-re/evidence/dll-decomp`:

`eval_expr`, `extract_name`, `find_plugin`, `invoke_plugin`, `open_ids_file`, `read_ids_file`,
`gen_rand_buf`, `get_install_root`.

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w101\ghidra-proj` with `-noanalysis`
   (Ghidra PE loader, x86:LE:64:default:windows, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM`).
2. One `-process` run per program, each with `DecompileSelected.java` decompiling the same
   eight exports by name into `work\decomp-ida32` and `work\decomp-ida64`.
3. Addresses of both builds were independently confirmed against the PE export tables
   (ida32.dll parsed directly; ida.dll export map `ida_exports.json`) - all 16 addresses match.
4. Diffed with `zerg-work\ida32-w101\normalize_diff.py`: drop the 2-line header; symbol names
   carrying an address (`FUN/LAB/UNK/SUB/thunk/uRam/lRam/puRam/..._1XXXXXXXX`, `_?DAT_1XXXXXXXX`)
   -> `...ADDR`; `func_0x...` and `code_r0x...` -> `func_ADDR`/`code_ADDR`; bare `0x1XXXXXXXX` ->
   `ADDR`; whitespace collapsed, blank lines dropped. "Diff lines" = +/- lines of the unified
   diff excluding hunk headers. Both raw and normalized counts are reported.

## Summary

| export | ida32 address | ida.dll address | identical after normalization | diff lines raw | diff lines normalized | verdict |
|---|---|---|---|---|---|---|
| `eval_expr` | `0x10033e9b0` | `0x10034c400` | no | 24 | 14 | width only |
| `extract_name` | `0x100094400` | `0x100097270` | no | 30 | 10 | width only |
| `find_plugin` | `0x100114d90` | `0x10011af00` | no | 424 | 248 | equivalent (inlining + block reorder; callee note) |
| `gen_rand_buf` | `0x1003a02b0` | `0x1003af100` | yes | 4 | 0 | identical |
| `get_install_root` | `0x1003a7610` | `0x1003b6640` | yes | 10 | 0 | identical |
| `invoke_plugin` | `0x100114fc0` | `0x10011b1a0` | no | 16 | 2 | width only |
| `open_ids_file` | `0x101921350` | `0x101938e80` | yes | 4 | 0 | identical |
| `read_ids_file` | `0x1019213c0` | `0x101938ef0` | no | 52 | 4 | effectively identical (address only) |

Total: 564 raw diff lines, 278 after normalization. No export shows a new export-level logic
difference; the seven-name logic-differing set (init_database, save_database, get_loader_name,
init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll) is unchanged.

## Per-export adjudication

### eval_expr (ida32 0x10033e9b0, ida.dll 0x10034c400) - width only, 14 diff lines

- **Signature:** `(undefined1 *param_1, undefined4 param_2, undefined8 param_3, longlong param_4)`
  vs `(..., undefined8 param_2, ...)` - one pointer-sized (`ea_t`/`size_t`) argument.
- **Local:** `undefined4 uStack_28` vs `undefined8 uStack_28` (same stack slot holding param_2).
- **Field write:** `*(undefined4 *)(param_1 + 8) = 0` vs `*(undefined8 *)(param_1 + 8) = 0` -
  pointer-sized member of the idcv object cleared.
- Mutex/vector globals (`0x101fcabe0`/`0x101fcac00`/`0x101fcabf0` vs
  `0x101fe5ad0`/`0x101fe5af0`/`0x101fe5ae0`) and `FUN_` addresses differ only by build
  addresses. Control-flow structure is identical.

### extract_name (ida32 0x100094400, ida.dll 0x100097270) - width only, 10 diff lines

- **Singleton layout:** the same global object is at `0x101fc2c48` (ida32) vs `0x101fddb40`
  (ida.dll); a queried field sits at `+0x368` vs `+0x410` and is passed to the same predicate
  helper (`func_0x00010008e8c0` vs `func_0x000100091630`). The +0xa8 offset delta is the same
  class of 32/64-bit struct-layout shift as the established `0x668`->`0x5a8` kernel shift; in
  the same singleton another member shifts by +0xc0 (`0x5f0`->`0x6b0`, see find_plugin /
  invoke_plugin). Distinct members shifting by different amounts is expected for a struct with
  mixed pointer and non-pointer members.
- All other changes are global/callee/code-label addresses. No control-flow difference.

### find_plugin (ida32 0x100114d90, ida.dll 0x10011af00) - equivalent, 248 diff lines

- **Condition inverted, blocks reordered:** ida32 is
  `if (is_loaded() == 0 || (reg = *(inf + 0x5f0), reg == 0)) { fallback; return; } main-path`
  while ida64 is
  `if (is_loaded() != 0 && (reg = *(inf + 0x6b0), reg != 0)) { main-path; return; } fallback` -
  De Morgan equivalent with the fallback moved to the end.
- **Inlining:** the fallback plugin-list search is an out-of-line helper `FUN_1001120c0` in
  ida32 but inlined in ida64. Both walk the same list (head at registry `+8`, node fields
  `[0x14]/[0x15]` = name/length, `[1]` = name, result `[6]` = `+0x30`), under the same mutex
  (`0x101fc2d50` vs `0x101fddc40`), with the same absolute-path split (`qisabspath` ->
  `_stricmp(node[1])`, else name compare).
- **Callee note (not counted as an export-level difference):** ida32's `FUN_1001120c0`
  additionally accepts a trailing `"32"` suffix: after a case-insensitive prefix match it
  compares `name + strlen(param)` with `UNK_10197ff60` = `"32"` (bytes read from the DLL at
  RVA 0x197ff60: `32 00`). ida64's inlined loop (and its `FUN_100118210`) has no such match.
  This is the same 32-bit module-name normalization family as the get_loader_name /
  get_idp_name / get_loader_name_from_dll logic differences, but it lives in a non-exported
  helper.
- Remaining diff noise is Ghidra variable renumbering (uVar2/uVar3 swap, longlong vs
  undefined8 for the same slots).

### gen_rand_buf (ida32 0x1003a02b0, ida.dll 0x1003af100) - identical, 0 diff lines

Decompiled bodies are byte-identical after address normalization (raw 4 = the two header
address lines only).

### get_install_root (ida32 0x1003a7610, ida.dll 0x1003b6640) - identical, 0 diff lines

Only callee addresses (`func_0x0001015e16f0` vs `func_0x0001015f0e20` etc.) differ (raw 10).

### invoke_plugin (ida32 0x100114fc0, ida.dll 0x10011b1a0) - width only, 2 diff lines

- Registry member read from the same singleton: `*(longlong *)(inf + 0x5f0)` vs
  `*(longlong *)(inf + 0x6b0)` - struct-layout shift as in extract_name.
- Code labels and callee addresses only otherwise.

### open_ids_file (ida32 0x101921350, ida.dll 0x101938e80) - identical, 0 diff lines

Raw 4 = header address lines only.

### read_ids_file (ida32 0x1019213c0, ida.dll 0x101938ef0) - effectively identical, 4 diff lines

- The two residual lines are writes to the ids-file version flag global
  (`uRam0000000101fcb6a0 = 0/1` vs `uRam0000000101fe6590 = 0/1`) - same logic, different global
  base. The stack-canary global and all `code_r0x...` labels are address-only (extended
  normalization rules).

## Evidence

- Decompiles: `zerg-work\ida32-w101\work\decomp-ida32\dll_<export>_<ida32addr>_ida32.dll.c`,
  `work\decomp-ida64\dll_<export>_<idadlladdr>_ida.dll.c` (DecompileSelected.java).
- Full normalized diff: `zerg-work\ida32-w101\normalized-diffs.txt`
  (`normalize_diff.py`); per-pair counts from `count_diffs.py`.
- Ghidra runs: `import-ida64.log`, `import-ida32.log`, `decomp-ida64.log`, `decomp-ida32.log`
  in `zerg-work\ida32-w101`.
- Pre-existing twin evidence corroborates the ida.dll addresses: every one matches the name-based
  dll-decomp file (e.g. `dll_eval_expr_10034c400.c`, `dll_find_plugin_10011af00.c`); no pre-existing
  ida32 evidence file exists for any of the eight, consistent with them being uncompared.
