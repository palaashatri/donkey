# ida32-w29: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w29` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w29\proj\ida32w29` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25),
decompiled by export name with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into
`zerg-work\ida32-w29\decomp32\` and `decomp64\`, normalized and diffed with
`zerg-work\ida32-w29\scripts\normalize_diff_w29.py` (same rules as ida32-w22..w28: image
addresses, `FUN_*`/`func_0x*`/`thunk_*`, globals, `UNK_/DAT_/PTR_`, labels and temporaries
replaced; numbers, hex struct offsets and C types kept). Full normalized diffs:
`zerg-work\ida32-w29\diff-all.txt` and `impl-diff.txt`. Raw instruction sweeps:
`zerg-work\ida32-w29\logs\sweep32.log` / `sweep64.log` (SweepFunc.java linear sweep).

Provenance: four fresh `ida.dll` decompiles (`apply_callee_tinfo`, `find_func_bounds`,
`get_refinfo`, `getn_sreg_range`) are body-identical to the recorded
`dll-decomp\dll_<name>_<addr>.c` evidence file (byte comparison after dropping the 3-line
header). The other four (`add_tryblk`, `get_udm_by_fullname`, `insn_add_cref`, `rangeset_t_add`)
differ from the evidence only in symbol naming: the evidence shows `func_0x<addr>(...)` where
this project resolves the same call target to an export name (`get_ph`, `get_idati`,
`get_name_base_ea`, `getseg`, `auto_mark_range`, `qfree`); the target addresses match.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set (`zerg-work\ida32-w25\already_compared.txt`, the 256-name
  base list from the 34 prior rounds, plus the 8 names of round w26, the 8 of w27 and the 8 of
  w28 - 280 names total, checked programmatically, all unique);
- zero mentions in the `ida32*findings*.md` corpus (33 files);
- its `ida.dll` twin has an exact-name decompile evidence file `dll_<name>_<addr>.c` in
  `ida-re\evidence\dll-decomp`.

Chosen as core engine surface: exception try-block creation (`add_tryblk`), callee type
application (`apply_callee_tinfo`), function-bound analysis (`find_func_bounds`), refinfo
accessor (`get_refinfo`), type-member lookup by full name (`get_udm_by_fullname`), segment
register range accessor (`getn_sreg_range`), instruction code-xref creation (`insn_add_cref`) and
the range-set primitive (`rangeset_t_add`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `add_tryblk` | `0x1002a0440` (thunk -> `0x10029ac60`) | `0x1002acba0` (thunk -> `0x1002a6d80`) | 475 (471 impl) | WIDTH-ONLY |
| `apply_callee_tinfo` | `0x100264c70` (thunk -> `0x100257460`) | `0x100270790` (thunk -> `0x100262cb0`) | 164 (162 impl) | WIDTH-ONLY |
| `find_func_bounds` | `0x100218560` (thunk -> `0x10020e910`) | `0x1002234b0` (thunk -> `0x100219590`) | 338 (339 impl) | WIDTH-ONLY |
| `get_refinfo` | `0x1000c0520` (thunk -> `0x1000bf550`) | `0x1000c3fe0` (thunk -> `0x1000c2e30`) | 4 (2 impl) | WIDTH-ONLY |
| `get_udm_by_fullname` | `0x1001f6dd0` (thunk -> `0x1001ef9a0`) | `0x100200540` (thunk -> `0x1001f8ed0`) | 6 (2 impl) | WIDTH-ONLY |
| `getn_sreg_range` | `0x100106dc0` | `0x10010cd10` | 9 | WIDTH-ONLY |
| `insn_add_cref` | `0x1000b1df0` | `0x1000b5190` | 184 | WIDTH-ONLY |
| `rangeset_t_add` | `0x1003b5770` | `0x1003c47b0` | 4 | WIDTH-ONLY |

**Total 1,184 naive normalized diff lines; 8 width-only, 0 identical, 0 logic
differences.** Running total: the report's 253 unique exports plus these 8 = 261 (subject to the
bookkeeping caveat noted in earlier rounds). The logic-differing set stays at six:
`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`.

Five of the eight exports are 4-6 instruction forwarding thunks **on both builds**
(`JMP <impl>`; e.g. `add_tryblk` `0x1002a0440` -> `0x10029ac60` in ida32 and
`0x1002acba0` -> `0x1002a6d80` in ida.dll). For those five the table's diff counts are the
export-level decompiles (decompiler follows the thunk) and the parenthesised counts are the
direct implementation-vs-implementation diffs (`impl-diff.txt`).

## Per-pair notes

### add_tryblk - 475 export-level / 471 impl diff lines
Both exports are thunks; the implementations are the same try-block builder. All hunks are
one of: pointer-width declarations (`uint` vs `ulonglong`, `uint*` vs `longlong*`), kernel
global `+0x5a8` vs `+0x668`, or struct offsets/indices that shift by exactly the pointer growth:
tryblk element stride `0x28` -> `0x38`, dword index stride `0xc` -> `0xd`, `+0x59` -> `+0x61`,
`+0x2e4` -> `+0x38c`, node stride `0x60` -> `0x68`, `+0x650` -> `+0x710`. The same RB-tree
insert/cleanup chunks appear on both sides but in a different order in the decompiler output
(block reordering), with identical call roles (vector ctor/dtor `FUN_10023c080`/`FUN_100247430`,
`qfree`, event calls `0x2d`/`0x2e` with tag `0xaa`). No ida32-only or ida.dll-only logic.

### apply_callee_tinfo - 164 / 162
Both thunks. Differences: EA parameter `uint` vs `longlong`; `CONCAT44`/register-pair packing
artifacts on the 64-bit side vs separate 32-bit stack slots; kernel `+0x590` -> `+0x650`; the
same vector loop emitted as `while(true)` + post-loop cleanup in ida32 vs `for(...)` with the
cleanup folded into the `0xfffffffe` branch in ida.dll (same blocks, same calls
`FUN_1000c1980`/`FUN_1000c54f0`, `FUN_100256d80`/`FUN_1002625d0`, `FUN_10004b450`/`FUN_10004bce0`,
`func_0x0001015e1696`/`func_0x0001015f0dc6`); one 4-byte member compared against a 64-bit
reconstruction (`piVar12[2] == iVar7` vs `*(longlong *)(piVar14 + 2) == lVar11 - lVar15`), the
same field at +8 with the value split across 32-bit halves.

### find_func_bounds - 338 / 339
Both thunks. Dominated by the `func_t`/tree-node structure: allocation `FUN(0x20)` -> `FUN(0x28)`
and member at `+0x1c` (4-byte) -> `+0x20` (8-byte, printed `VAR[4]`). The apparent constant
difference is resolved: `lStack_1f0 == 0x7ffffffffffffff` vs `lStack_280 == 0x666666666666666`
are `(size_t)-1 / sizeof(node)` sentinels - `(2^64-1)/0x20 = 0x7ffffffffffffff` and
`(2^64-1)/0x28 = 0x666666666666666` - i.e. the same expression over the 0x20- vs 0x28-byte node.
Other hunks: kernel `+0x4f0`/`+0x538` -> `+0x538`/`+0x588` (one pointer width), `0xffffffff` ->
`0xffffffffffffffff` sentinels, `VAR - VAR` vs `VAR - (int)VAR`, and decompiler variable
coalescing. No ida32-only or ida.dll-only logic.

### get_refinfo - 4 / 2
Both thunks; implementations differ only in parameter `param_3` `undefined4` vs `undefined8`
(the refinfo value widened with ea_t). Same body otherwise.

### get_udm_by_fullname - 6 / 2
Both thunks; implementations differ only in the `udm_t` array stride `0x80` (ida32) vs `0x90`
(ida.dll) - the 64-bit `udm_t` is 0x10 bytes larger (two pointer-width members). The export-level
diff additionally shows the kernel offset `+0x5a8` vs `+0x668` and an unreachable-block comment
with the respective image address.

### getn_sreg_range - 9
No thunk. Kernel `+0x5a8` -> `+0x668`, sreg-range sub-object `+0x608` -> `+0x6c8` (0xc0 shift),
element stride `0x11` -> `0x21` (sreg_range_t: 4 ea_t-width words -> 8), and ida.dll has two
extra output-slot stores (`param_1[2]`/`param_1[3]` get `VAR[2]`/`VAR[3]`) because the returned
struct has more pointer-width fields. Same range bounds check and same fallback.

### insn_add_cref - 184
Real function on both sides. All hunks are width-driven: EA parameter `uint` -> `ulonglong`;
kernel `+0x5a8` -> `+0x668`; `insn_t`/`func_t` fields `+8` -> `+0x10`, `+0x18` -> `+0x2c`,
`+0x1c` -> `+0x30`, `+0xd5`/`+0xd6`/`+0xd8` -> `+0xe0`/`+0xe1`/`+0xe3`, `+0x9e` -> `+0xa7`,
`+0x60` -> `+0xb8`; `0xffffffff` -> `0xffffffffffffffff`. The one ida.dll-only block is the
explicit address-space limit check `if (VAR <= param_2) goto LABEL` with `VAR = 0x100000000`
(normalized `LIMIT`) when the address size is 8 - the same direct bitness branch documented for
other exports (`add_segm_ex` etc.), absent in ida32 where every EA fits in 32 bits. The
`insn_t` stack object is initialized field-by-field in ida32 vs a constructor call plus fewer
stores in ida.dll (decompiler inlining), and `decode_insn` receives the same object on both
sides.

### rangeset_t_add - 4
Real function on both sides. Only the range element type: `uint *param_2` vs
`ulonglong *param_2` and `IN = (ulonglong)param_2[1]` vs `IN = param_2[1]` - `range_t` is a pair
of ea_t. Same empty/invalid check, same return `IN & 0xffffffffffffff00`.

## Method note

Same two traps as the prior rounds were handled explicitly: (1) five of the pairs are thunks on
*both* builds, so the export-level decompile can differ from the implementation for decompiler
reasons; every large diff was re-diffed implementation-vs-implementation after resolving the
thunk target with a linear sweep, and each was checked hunk-by-hunk for a counterpart on the
other side. (2) The recorded `dll-decomp` evidence files may name a call target as `func_0x...`
where this project resolves the export name; provenance checks compare the call target address,
not just the text. The `find_func_bounds` sentinel constants were proven identical in meaning by
arithmetic on the respective struct sizes rather than assumed.

[done] eight exports compared (add_tryblk, apply_callee_tinfo, find_func_bounds, get_refinfo, get_udm_by_fullname, getn_sreg_range, insn_add_cref, rangeset_t_add): all width-only, no logic difference; the six-name logic set is unchanged
