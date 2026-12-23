# ida32-w14: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w14` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w14\proj\ida32w14` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w14\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the 22 ida32 rounds (F42/F124/F132/F177/F315/F340/
  F341/F349/F394/F396/F400/F404/F408/F411/F417/F424/F429 plus the `ida32*-findings.md` files):
  a word-boundary grep over every `ida32*-findings.md` returns **0 hits** for all eight;
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

## Method

- `ida32.dll` loads at image base `0x10000000` in this project; `ida.dll` at `0x100000000`.
- `normalize_diff.py` (this workspace) normalizes image addresses (`0x1........`), `FUN_*`/
  `func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/
  `joined_r0x*`/`LAB_*` labels and `local_/in_stack_/extraout_` stack temporaries. Numbers, hex
  struct offsets and C types are deliberately kept, so width/layout differences stay visible.
  Full diffs: `zerg-work\ida32-w14\diff-report.txt`.
- Non-width candidates were re-checked in raw disassembly with `scripts\DumpRange.java`
  (`asm*.log`, `asm_init_plugins_*.log`).
- Provenance: all eight `ida.dll` decompiles resolve to exactly the addresses of the recorded
  `dll-decomp` evidence files and are textually identical to them (only symbol resolution of
  globals/callees differs for `create_strlit`/`init_plugins`, e.g. `set_name` recorded vs
  `func_0x000100098650` here - same address).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `build_loaders_list` | `0x100252210` | `0x10025d700` | 0 | IDENTICAL after address normalization |
| `find_extlang` | `0x10033edb0` | `0x10034c810` | 0 | IDENTICAL after address normalization |
| `install_extlang` | `0x10033f0e0` | `0x10034cb40` | 0 | IDENTICAL after address normalization |
| `create_strlit` | `0x10002cc50` | `0x10002cd90` | 23 | WIDTH-ONLY (EA truncation to 32 bits, BADADDR 32 vs 64 bits, one symbol-resolution diff) |
| `init_plugins` | `0x100114f80` | `0x10011b160` | 24 | **NOT width-only**: kernel slot `-0xc0` shift plus an extra ~20-line relative-path matching loop that exists only in `ida32.dll` |
| `get_ida_subdirs` | `0x1003a73f0` | `0x1003b6420` | 0 | IDENTICAL after address normalization |
| `set_processor_type` | `0x1000a1c30` | `0x1000a4f30` | 200 | **NOT width-only**: all struct shifts/type widths, plus two 64-bit-only blocks present only in `ida.dll` (`is_cvt64` guard, `0x10002000` inf-flag guard + extra inf-bit call) |
| `visit_borrowed_licenses` | `0x100413630` | `0x100422570` | 0 | IDENTICAL after address normalization |

## Details

### build_loaders_list, find_extlang, install_extlang, get_ida_subdirs, visit_borrowed_licenses
After normalizing addresses and data symbols the normalized decompiles are equal
(`build_loaders_list` 93/93 lines, `find_extlang` 57/57, `install_extlang` 51/51,
`get_ida_subdirs` 107/107, `visit_borrowed_licenses` 85/85). The only raw differences are image
addresses of globals/string data and stack-cookie symbols. No code difference.

### create_strlit
23 diff lines, all width:
- `create_data(param_1,...)` becomes `create_data(param_1 & 0xffffffff,...)`, and every other EA
  argument is likewise masked to 32 bits;
- the `BADADDR` constant is `0xffffffffffffffff` in `ida.dll` and `0xffffffff` in `ida32.dll`;
- `FUN(param_1,param_3)` is printed as `set_str_type(param_1,param_3)` in the ida32 project
  (same callee, resolved symbol name only).

### init_plugins
24 diff lines.
- Kernel struct slot: `*(longlong *)(ctx + 0x6b0)` in `ida.dll` vs `ctx + 0x5f0` in `ida32.dll`
  (the known `-0xc0` 32-bit kernel shift).
- **Extra block in ida32 only** (real, confirmed in assembly). Both exports are 17-instruction
  stubs: `ida.dll` `0x10011b160` -> body `0x1001159c0`; `ida32.dll` `0x100114f80` -> body
  `0x10010f730`. In the body, right after the `qisabspath(path)` test:

  - `ida.dll` (`0x100115dac`..): only the absolute-path branch runs a linked-list loop with
    `_stricmp(entry[1], path)`.
  - `ida32.dll` (`0x10010f99d`..`0x10010f9e4`): the non-absolute branch additionally walks the
    same list comparing the entry path fields (`entry[0x14]`/`entry[0x15]`) with a full string
    compare (`0x1015e1702`, strcmp-like), then `_strnicmp(..., 9)` and `strncmp(..., 9, 2)`; the
    absolute branch then runs the same `_stricmp` loop as `ida.dll`.

  The ida32 body contains three extra call sites with no counterpart in `ida.dll` (verified by
  aligning the ordered call sequences of both bodies: 47 calls in ida32 vs 44 in ida.dll). This is
  an extra relative-path prefix-matching loop in the 32-bit build (possibly an inlined helper),
  not an address-width effect.

### set_processor_type
200 diff lines. Most are width/layout only:
- kernel/processor struct offsets shifted (`ctx + 0x668` -> `+0x5a8`, `+0x5d8` -> `+0x518`,
  `plVar2 + 0x731` -> `+0x6d9`), pointer-sized fields read as 4 bytes in ida32
  (e.g. `*(undefined8 **)(...+0x538)` vs `*(undefined4 *)(...+0x4f0)`);
- parameter/variable types (`undefined8` vs `undefined4`), stack-slot role swaps
  (`uStack_c0`/`uStack_98`) and variable coalescing differences.

Two differences are **real control flow**, verified in the raw disassembly of the shared body
(`ida.dll` `0x1000a3e20`, `ida32.dll` `0x1000a0c00`; both exports are 5-instruction stubs):
1. `ida.dll` at `0x1000a40fd` calls **`is_cvt64`** (`0x1003b6bc0`, returns the byte at
   `0x101fe63e4`), then `TEST AL,AL` / `JZ`; if set it clears the found-index and the info flag.
   `ida32.dll` has no such call in the equivalent block (`0x1000a0ee5` region).
2. `ida.dll` at `0x1000a430b` does `MOV EAX,[plVar2[2]+8]; AND EAX,0x10002000;
   CMP EAX,0x10002000; JZ ...` and then calls the info-bit helper `FUN_1001deb30(*plVar2,3,4,0)`
   at `0x1000a4328` before the shared `FUN_1001deb30(*plVar2,3,2,cond)`. `ida32.dll`
   (`0x1000a10d4`) goes straight to `AND EAX,6` and has only the single call `0x1001d5c40`.
   `FUN_1001deb30` was decompiled separately (`extra64\dll_0x1001deb30_1001deb30.c`): it reads/
   writes the inf descriptor table at `0x1019a58c0 + index*0x40` through the inf accessors
   `FUN_1001d9730`/`FUN_1001e1c60` and clears/sets the given mask bits.

Both missing blocks are 64-bit-mode-specific (the 32->64-bit database conversion flag and a
64-bit-related inf flag mask), the same class as the `is_cvt64`-guarded block that makes
`init_database` differ. They are genuine code differences, not type-width artifacts.

## Conclusion

Eight more `ida32.dll` exports compared (unique total 133 + 8 = 141). Six are identical or
width-only. Two show real non-width code differences: `init_plugins` (ida32 has an extra
relative-path matching loop) and `set_processor_type` (ida.dll has two extra 64-bit-only blocks).
With `init_database`, `save_database`, `get_loader_name` and these two, five of the compared
exports now differ in more than address width.
