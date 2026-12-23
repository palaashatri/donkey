# ida32-w31: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w31\proj` (`ida32w31`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap, decompiled by name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual addresses (image base
`0x100000000` for both builds).

## Selection check

Each name was taken from `ida32-dll-exports.txt`, intersected with the ida.dll twins that have
evidence files in `dll-decomp\`, and checked against the already-compared set (all `ida32*-findings.md`
files plus every backticked symbol in the report): none of the eight appears in that set
(report=0, findings=0 for each). For each, the twin evidence file exists, and this round's own
ida.dll decompilation is body-identical to the stored evidence file except for two callee
resolution lines in `plan_to_apply_idasgn` (provenance column below).

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `parse_command_line` | `0x1003b1740` | `0x1003c0760` | 16 | width-only | `dll_parse_command_line_1003c0760.c` (body-identical) |
| `parse_config_value` | `0x10030b220` | `0x100318930` | 36 | width-only | `dll_parse_config_value_100318930.c` (body-identical) |
| `perform_undo` | `0x100108c70` | `0x10010ed50` | 2 | width-only | `dll_perform_undo_10010ed50.c` (body-identical) |
| `print_tinfo` | `0x10028eed0` | `0x10029abf0` | 2 | width-only | `dll_print_tinfo_10029abf0.c` (body-identical) |
| `netnode_hashdel` | `0x100356580` | `0x1003640b0` | 96 | width-only (inlining split) | `dll_netnode_hashdel_1003640b0.c` (body-identical) |
| `patch_byte` | `0x1001de110` | `0x1001e77b0` | 25 | width-only | `dll_patch_byte_1001e77b0.c` (body-identical) |
| `put_bytes` | `0x10007bcb0` | `0x10007e630` | 86 | width-only | `dll_put_bytes_10007e630.c` (body-identical) |
| `plan_to_apply_idasgn` | `0x10021eb70` | `0x100229dc0` | 31 | width-only | `dll_plan_to_apply_idasgn_100229dc0.c` (2 callee-name lines differ) |

Total: 294 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), symbols
`FUN_*`/`func_0x*`/`...Ram*`/`UNK_*`/`DAT_*`/`LAB_*`/labels/`xVarN`/`param_N`/stack locals
collapsed, comments and `//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w31\diff-all.txt`.

- **parse_command_line** (16): all eight hunks are `code_r0x<address>` label names only
  (e.g. `code_r0x0001003c0acd` vs `code_r0x0001003b1aad`); every statement, branch and call is
  identical.
- **parse_config_value** (36): the six idcv_t fields copied out of `param_3` are the same
  short/byte/dword/byte sequence at shifted struct offsets (64-bit `+0x20`, `+0x28`, `+0x38`,
  `+0x3c`, `+0x30` vs 32-bit `+0x1c`, `+0x10`, `+0x18`, `+0x34`, `+0x14`); the idcv value store
  is `*(longlong *)(param_1 + 8)` vs `*(int *)(param_1 + 8)`; remaining hunks are label names.
  Same switch cases, same error codes (0x552/0x548), same free/store sequence.
- **perform_undo** (2): one engine-context global offset (`+0x718` vs `+0x658`); the called
  function and the `VAR[4]` walk are identical.
- **print_tinfo** (2): one engine-context global offset (`+0x700` vs `+0x640`); the same
  callback is invoked with the same argument pattern.
- **netnode_hashdel** (96): a mirror-image inlining split. In ida.dll the name-buffer preparation
  (name length at object `+0x35`, node-name lookup, `strlen`, 0x204 clamp, `memcpy` to `+0x37`) is
  inlined while the post-update routine `FUN_101609c30(root,name_len_ptr,0)` is an out-of-line
  call; in ida32.dll the name-buffer hunk is the out-of-line call `FUN_1003615b0()` and the
  post-update routine is inlined (interr codes 0x12/0x13/0x15, field clears at `+0x30`/`+0x40`/
  `+0x64c`/`+0x662`/`+0x107c`, `*pcVar1` flag at root `+0x16ac`). The inlined block reads the same
  name-length field (`+0x2d` in ida32 vs `+0x35` in ida.dll, the same 8-byte layout delta seen
  elsewhere). The journal path is statement-for-statement identical; the early-invalid return is
  the usual `in_RAX & ~0xff` vs `(uint3)((uint)param_3 >> 8) << 8` decompiler idiom for
  "return false". No source-level logic difference.
- **patch_byte** (25): the restructured `if` is provably equivalent. ida.dll returns 1 iff
  `(read_failed || old != new) && changed != 0`; ida32 returns 0 iff
  `(read_ok && old == new) || changed == 0` and 1 after patching - the same predicate with the
  same short-circuit order. Patch guard `(uVar3 & 1)`, cleanup call `FUN(0x35,ea,old)` and return
  paths match. Other diffs: return type `undefined4` vs `undefined8`, engine-context global,
  member offset `+0xf1` vs `+0xe6`, and `uVar5 & 0xffffffff` truncation of the old value.
- **put_bytes** (86): all differences are 32- vs 64-bit width/layout: `uint` EA parameter and
  4-byte `uint *` range entries (stride 2/4/2 vs 2/3/2 with entry sizes 16 vs 24 bytes), container
  indices `[0x6f]/[0x70]/[0x62]` vs `[0x70]/[0x71]/[99]`, `0xffffffff` vs `0xffffffffffffffff`
  sentinels, `(int)param_3` truncation feeding `(param_1 + size) - 1` and the `ea + size <= ea`
  overflow test (held in `uVar17` and reused for the callback end, the clamp and the final
  check - all identical to ida.dll recomputing `param_1 + param_3`). Callback sequence, the
  under_debugger/interr(0x3c) path and the jump table dispatch are statement-for-statement
  identical.
- **plan_to_apply_idasgn** (31): kernel-struct member `+0x119` vs `+0x804`, `0xffffffff` vs
  `0xffffffffffffffff` BADADDR, and an 8- vs 4-byte idasgn index (`lStackX_10` stored with size 8
  vs `aiStackX_10[0]` with size 4). The two `FUN(...,0x5a)` calls get exactly the same arguments:
  ida.dll `FUN(iVar5, iVar5+1)` and `FUN(iVar5+1, iVar5+2)` vs ida32
  `FUN(iVar5, iVar14)` and `FUN(iVar14, iVar5+2)` with `iVar14 = iVar5+1`; the rest is
  decompiler expression shape and label names.

## Evidence

- Workspace: `C:\Users\palaa\code\zerg-work\ida32-w31\` (proj, decomp32, decomp64, logs,
  normdiff.py, diff-all.txt).
- Import logs: `logs\import-ida32.log`, `logs\import-ida64.log`.
- Twin .c files under `ida-re\evidence\dll-decomp\` as listed in the table.
