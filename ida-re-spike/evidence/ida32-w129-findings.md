# ida32-w129: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w129 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w129/proj/ida32w129`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates were restricted to exports of `ida32-dll-exports.txt` whose names start with
n, o, p, q, r or s (the d-g range belongs to ida32-w127 and h-m to ida32-w128). The
compared set was rebuilt from every `ida32*-findings.md` under `ida-re/evidence`
(including all `ida32-w12*` findings files present at selection time: w12, w120-w128)
plus all `Merged as F...` lines of the swarm board: 146 n-s names had ZERO token hits
and an ida.dll twin evidence file. Each candidate was then checked against the report
by splitting it into `### F<n>.` blocks and testing whether the name occurs in any
block that also mentions `ida32` (i.e. an ida32-vs-ida comparison entry). Nine names
were dropped that way (`qvprintf`, `read_tinfo_bitfield_value`,
`plugin_name_from_path_or_name`, `pack_idcobj_to_bv`, `new_license_manager`,
`process_zipfile_entry`, `qbasename`, `sha256_init`, `read_struc_path`); the remaining
137 have only plain ida.dll documentation mentions. None of the eight chosen is in the
seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names from
   each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`): `lRam/puRam/uRam00000001XXXXXXXX`,
   `func_0x...`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1...`, `code_r0x0*1...`,
   `(ram,0x1...)` and bare `0x1...` address literals -> ADDR; 3-line request header dropped.
   "Raw" = body diff before normalization; "Norm" = +/- lines after normalization.
3. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles were re-diffed
   against the stored `dll-decomp` evidence - 6/8 at 0 residual; `rangeset_t_print`
   (4 lines) and `quote_cmdline_arg` (2 lines) differ only in symbol rendering
   (`func_0x0001003afc60()` vs `qfree()`), same ida.dll address (`qfree` is exported at
   `0x1003afc60`, cf. `dll-decomp/dll_qfree_1003afc60.c`), same call and arguments.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| num2str_uint32 | 0x1003aea70 | 0x1003bda90 | 26 | 2 | effectively identical |
| rangeset_t_print | 0x1003b6410 | 0x1003c54f0 | 83 | 75 | width only |
| next_visea | 0x10007b290 | 0x10007dbc0 | 93 | 85 | width only |
| prev_visea | 0x10007bc60 | 0x10007e5e0 | 71 | 65 | width only |
| set_lzero | 0x10007bf80 | 0x10007e950 | 22 | 16 | width only |
| rotate_left | 0x1003a8a60 | 0x1003b7a90 | 41 | 39 | width only |
| peek_auto_queue | 0x1000ed330 | 0x1000f1d50 | 86 | 82 | width only |
| quote_cmdline_arg | 0x1003b2240 | 0x1003c1260 | 12 | 2 | effectively identical |

Total 434 raw / 366 normalized diff lines; **0 new logic differences**. No pair is
textually equal; every residual is EA/pointer width, the struct layout it implies, the
kernel singleton offset (0x5a8-block shift), or a decompiler rendering of the same
control flow.

## Per-export notes

- **num2str_uint32** (0x1003aea70 vs 0x1003bda90) - only the decompiler address comment
  differs. Same radix switch (2/8/10/16, default from get_default_radix), same
  0x80-strided digit-count table, same hex-digit stores (eleven chars + terminator).
- **rangeset_t_print** (0x1003b6410 vs 0x1003c54f0) - range elements are pairs of
  `undefined4` (two 4-byte EAs) vs pairs of `undefined8`; the empty-range sentinel is
  `0xffffffff` vs `0xffffffffffffffff`. Same comma separator, same `qsnprintf` format
  string, same `interr(0x206)`/`interr(0x207)` trap pairs with the `under_debugger` +
  `swi(3)` fallback, same qfree cleanup of both temporary strings. Width only.
- **next_visea** (0x10007b290 vs 0x10007dbc0) - parameter and return are `uint` vs
  `ulonglong` (EA); the cached-EA fields are `+0x4e4/+0x9d` vs `[0xa4]/[0xa5]` qwords
  (same EA slots); the btree key is read at `+0x1c` vs `+0x20`; the rangeset lives at
  `puVar2+0x65` vs `+0x66` words (one EA per word); the kernel singleton is `+0x5a8` vs
  `+0x668` with the tree root at `+0x4b8` vs `+0x4e8`; BADADDR is `0xffffffff` vs
  `0xffffffffffffffff`. The while/do-while and goto shapes are decompiler renderings of
  the same CFG. Width only.
- **prev_visea** (0x10007bc60 vs 0x10007e5e0) - as next_visea (kernel `+0x5a8/+0x668`,
  root `+0x4b8/+0x4e8`, key `+0x1c/+0x20`, cached EA `+0x4dc/+0x9c` vs `[0xa2]/[0xa3]`).
  Two width-derived details: the align-down is `uVar5 & -(uint)bVar4` vs
  `uVar5 & ~((ulonglong)bVar4 - 1)` (same operation at 32/64-bit width), and the
  "bad address" input test is the constant `0xffffffff` in ida32.dll while ida.dll
  computes it from the address size: `uVar9 = 0x100000000; if (*(int *)(puVar2[3] +
  0x18) == 8) uVar9 = 0xffffffffffffffff;` (inf_is_64bit check - ida.dll can serve
  32-bit databases, ida32.dll cannot). Width only.
- **set_lzero** (0x10007bf80 vs 0x10007e950) - param_1 is `uint` vs `ulonglong` (EA);
  the btree key is at `+0x1c` vs `+0x20`, the aflags dword at `+4` vs `+5` qwords
  (0x20 vs 0x28); kernel `+0x5a8` vs `+0x668`, tree `+0x4b8` vs `+0x4e8`. Same
  `param_2 & 0xf` switch, same `0x20000` flag mask, same `set_aflags` call and
  `return 1`.
- **rotate_left** (0x1003a8a60 vs 0x1003b7a90) - the same rotate-mask algorithm
  parameterized by bit width: default width `0x20` vs `0x40`, mask `0x1f` vs `0x3f`,
  `1 <<` vs `1L <<`, return `uint` vs `ulonglong`. Both compute the same masked
  rotate for their respective word size. Width only.
- **peek_auto_queue** (0x1000ed330 vs 0x1000f1d50) - param_1 is `uint` vs `ulonglong`.
  The queue-name table scan finds the same 14 int entries in both (ida32 bound
  `0x10197ec58` = start `0x10197ec20` + 0x38; ida.dll compares against `0x101997317`,
  the same 14-entry end for a 4-byte-stepping pointer). The slot bitfield is at `+0x54`
  vs `+0x74` and the slot array base at `+0x70` vs `+0x90` (0x20 struct growth), the
  slot stride 0x48 in both, the tree key at `+0x1c` vs `+0x20`, and BADADDR
  `0xffffffff` vs `0xffffffffffffffff`. Same `interr(0x2c)` + `under_debugger` +
  `swi(3)` trap; the do-while-with-trailing-trap vs while-with-in-loop-bounds-test is
  the same set of exits. Width only.
- **quote_cmdline_arg** (0x1003b2240 vs 0x1003c1260) - only the decompiler address
  comment differs. Identical quoting algorithm: same strpbrk trigger set, same
  qvector_reserve growth loop, same backslash escaping of `"`, same final
  swap-and-free, same 0/1 return.

## Cross-export notes

The established 0xc0 growth of the 64-bit kernel singleton appears in every pair that
reaches it (`+0x5a8` vs `+0x668`; fields read through it move by 0xc0 as well:
`+0x4b8/+0x4e8`, `+0x4e4/+0xa4` qword index, `+0x4dc/+0xa2`), and a separate 0x20
struct growth appears in the auto-queue slot record (`+0x54/+0x74`, `+0x70/+0x90`).
Pointer-sized fields are 8 bytes in both builds (both are AMD64 PEs); only EA-sized
members shrink, which explains the btree key `+0x1c` vs `+0x20` and the aflags
`+4` vs `+5` qword index.

## Contribution to the running total

8 new unique exports (context running total 1,043 -> 1,051). The logic-differing set
stays at seven.

## Evidence

Under `zerg-work/ida32-w129/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diffs/*.diff.txt`, `work/diff-summary.json`, `work/candidates.json`,
`work/rank_candidates.py`, `work/check_report.py`, `work/diff_pairs.py`,
`work/crosscheck64.py`, Ghidra project `proj/ida32w129`.

[done] eight exports (num2str_uint32, rangeset_t_print, next_visea, prev_visea, set_lzero, rotate_left, peek_auto_queue, quote_cmdline_arg) compared: all width-only or effectively identical, 434 raw / 366 normalized diff lines, no new logic difference
