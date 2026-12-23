# ida32-w120: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w120 (swarm worker, private workspace `zerg-work\ida32-w120`). Scope: eight
NOT-yet-compared core exports from `ida32-dll-exports.txt`, each with an ida.dll decompile
already present in `evidence\dll-decomp`.

## Selection check (against the already-compared record)

All `ida32*findings*.md` in `evidence\`, the swarm board and every ida32 line of the report were
searched with an exact-token regex for each candidate (`select_candidates.py`; 621 unrecorded
exports have exactly one ida.dll twin in `dll-decomp`). The eight chosen all have **zero hits**
in that corpus, i.e. they were never compared before, and none is in the seven-name
logic-differing set (init_database, save_database, get_loader_name, init_plugins,
set_processor_type, get_idp_name, get_loader_name_from_dll):

| export | ida.dll evidence file |
|---|---|
| check_spoiled_jpt | dll_check_spoiled_jpt_100148180.c |
| score_tinfo | dll_score_tinfo_1002718d0.c |
| append_abi_opts | dll_append_abi_opts_100270780.c |
| get_custom_data_type_ids | dll_get_custom_data_type_ids_1000a9880.c |
| invalidate_regfinder_cache | dll_invalidate_regfinder_cache_101603de0.c |
| lex_print_token | dll_lex_print_token_10035c8b0.c |
| tag_remove | dll_tag_remove_10009ffe0.c |
| display_gdl | dll_display_gdl_10024b710.c |

## Method

1. Private Ghidra 12.2 project `zerg-work\ida32-w120\proj\ida32w120`: ONE import each of
   `ida32.dll` and `ida.dll` (`-noanalysis`, 8 GB heap via MAXMEM, JAVA_HOME
   jdk-25.0.5.103-hotspot; logs `import-ida32.log`, `import-ida.log`).
2. Two `-process` runs with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, decompiling the
   same eight names from each build into `decomp32\` and `decomp64\` (`decomp32.log`,
   `decomp64.log`). Every name resolved in both builds.
3. Provenance: each fresh ida.dll decompile resolved to exactly the address in its stored
   evidence file name. Five are byte-identical to the evidence file; for score_tinfo,
   invalidate_regfinder_cache and tag_remove the stored file has a few callee names resolved
   (get_tinfo_pdata, get_fchunk, qfree) where the fresh decompile shows `func_0x...` - same
   addresses, naming only. Both sides of this round were decompiled by the same pipeline, so the
   comparison is internally consistent.
4. Normalized unified diff (`normalize_diff.py`): lRam/puRam/... globals, FUN/DAT/LAB/UNK/SUB/
   thunk/code_r/func_ symbols and bare `0x1XXXXXXXX` constants -> placeholders; 3-line header
   dropped. "Diff lines" = +/- lines excluding diff headers (`diff-report.txt`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| check_spoiled_jpt | `0x10013ac10` | `0x100148180` | 54 | width only |
| score_tinfo | `0x100265d40` | `0x1002718d0` | 34 | identical (address-only) |
| append_abi_opts | `0x100264c60` | `0x100270780` | 8 | identical (address-only) |
| get_custom_data_type_ids | `0x1000a63d0` | `0x1000a9880` | 177 | width only |
| invalidate_regfinder_cache | `0x1015ec7e0` | `0x101603de0` | 67 | width only |
| lex_print_token | `0x10034edf0` | `0x10035c8b0` | 78 | width only |
| tag_remove | `0x10009cdf0` | `0x10009ffe0` | 57 | width only |
| display_gdl | `0x1002402e0` | `0x10024b710` | 14 | identical (address-only/layout) |

Total 489 normalized diff lines; 0 logic differences.

## Per-export notes

- **check_spoiled_jpt** (ida32 `0x10013ac10`, ida `0x100148180`) - 54 diff lines: the same
  eight bitmask tests (`4, 8, 0x10, 0x20, 0x40, 0x80, 0x11, 0x12`) drive the same callback
  `(**(code **)(*param_1 + 8))` over the same entry count `param_2[1]`. Everything that differs
  is pointer-size layout: element stride `0x18` vs `0x28` (0x18=24=4 ptr+8, 0x28=40=4*8+8), the
  per-element flag bytes `+0x25/+0x3d/...` vs `+0x39/+0x61/...` (same 8-entry array, stride
  0x18 vs 0x28), the sub-record pointers `+0x24` vs `+7` and `+0x5a8` vs `+0x668` global base.
- **score_tinfo** (ida32 `0x100265d40`, ida `0x1002718d0`) - 34 diff lines, all of them
  `code_r0x...` basic-block labels (same gotos, same call sites, same switch cases 1..0xd and
  the same score constants +10/+0xf/+0x14/+0x32/+0x3c/+0x3d/+5).
- **append_abi_opts** (ida32 `0x100264c60`, ida `0x100270780`) - 8 diff lines, only
  `code_r0x...` labels; same `set_compiler(&uStack_88,(uint)param_2 << 3 | 4,puVar5)` call.
- **get_custom_data_type_ids** (ida32 `0x1000a63d0`, ida `0x1000a9880`) - 177 diff lines, the
  largest of the round, all width: the tid pair read from netnode tag 0x1a is two 32-bit halves
  (`uint param_2`, 8 bytes, compared `uStack_e8 <= param_2 < uStack_e8._4_4_`) vs two 64-bit
  pointers (`byte *param_2`, 0x10 bytes), the stack frame is 0x10 larger, stack slots shift
  (`auStack_118` vs `auStack_128`, `uStack_90` vs `uStack_a0`, ...), the `CONCAT44(hi,uVar4)`
  store is just a 32-bit result written into an 8-byte slot, and the canary global is
  `_DAT_101f9c240` vs `_DAT_101fb7140`. Same netnode tags (0x1a, 0x1c), same `unpack_dw` bit
  sequence 1,2,4,8,0x10,0x20,0x40,0x80 and the same `param_1[0..8]` writes.
- **invalidate_regfinder_cache** (ida32 `0x1015ec7e0`, ida `0x101603de0`) - 67 diff lines:
  EA argument `uint` vs `ulonglong`, BADADDR `0xffffffff` vs `0xffffffffffffffff`, regfinder
  object slots `0x14/0x15/0x17/0x1a` vs `0x18/0x19/0x1b/0x1e` (pointer-size shift), B-tree node
  element size `0x38` vs `0x40`, node EA field `*(uint *)(node+4)` vs `node[4]`, and one ABI
  artifact: the 0x10-byte struct handed to the callback is an incoming stack argument
  (`in_stack_00000008`) in the 32-bit build but is copied from its spill slots
  (`uStack_28` -> `uStack_18`) in the 64-bit build. Same predicates
  (`param_3 - 0x12 & 0xfffffffc) == 0 && param_3 != 0x14`), same cache invalidation sequence.
- **lex_print_token** (ida32 `0x10034edf0`, ida `0x10035c8b0`) - 78 diff lines: token struct
  offsets shift (`param_2[4]` vs `param_2[5]`, `param_2 + 5` vs `+ 6`, `+0x1c` vs slot 4),
  stack slots shift by 0x10, and the integer-to-hex helper is the same idiom generalized to
  the word size: sign-extended-byte test selects 4 vs 8 bytes and the shift mask is `0x1f`
  vs `0x3f`. Same switch cases 1..8, same `str2user(...,0x400)` and `realtoasc(...,0x32)`.
- **tag_remove** (ida32 `0x10009cdf0`, ida `0x10009ffe0`) - 57 diff lines: the skip loop after
  the `\x01(` marker is the same non-null scan with a word-size limit - 8 characters in the
  32-bit build (`if (7 < uVar6) break; ... if (uVar6 != 8)`) vs 16 in the 64-bit build
  (unrolled in pairs, `if (0xf < uVar6) break; ... if (uVar6 != 0x10)`), i.e. max hex digits of
  an EA. Remaining lines are `code_r0x...` labels; the vector reserve and the return path are
  the same.
- **display_gdl** (ida32 `0x1002402e0`, ida `0x10024b710`) - 14 diff lines: canary global
  `_DAT_101f9c240` vs `_DAT_101fb7140`, global-base offset `+0x578` vs `+0x638` (link-time
  layout) and four `_UNK_` data addresses. Same GD. `qflow`/graph output calls.

## Conclusion

No logic difference in any of the eight. Five pairs are width-only (EA/pointer/size fields,
their struct offsets, strides and BADADDR constants) and three are textually the same code
modulo addresses and link-time global layout. Running total: 979 + 8 = **987** unique ida32
exports compared; the logic-differing set stays at **seven**.

Artifacts in `zerg-work\ida32-w120`: `select_candidates.py`, `candidates.txt`,
`normalize_diff.py`, `diff-report.txt`, `stats.json`, `decomp32\`, `decomp64\`, `proj\`, and
the import/decompile logs.
