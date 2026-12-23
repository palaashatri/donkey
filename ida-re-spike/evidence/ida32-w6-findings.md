# ida32-w6: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w6 (swarm coordinator zerg-20261222060908). Scope: eight core exports not
compared in any earlier round and not in flight elsewhere: `netnode_exist`,
`netnode_get_name`, `netnode_hashfirst`, `netnode_end`, `get_segm_by_name`,
`get_segm_para`, `get_func_qty`, `validate_idb_names`. All eight are present in
`ida32-dll-exports.txt`, and each ida.dll twin has an evidence file in `dll-decomp/`
(`dll_netnode_exist_100364030.c`, `dll_netnode_get_name_100364050.c`,
`dll_netnode_hashfirst_1003640d0.c`, `dll_netnode_end_100364010.c`,
`dll_get_segm_by_name_100084430.c`, `dll_get_segm_para_1000844f0.c`,
`dll_get_func_qty_100223e40.c`, `dll_validate_idb_names_10020bed0.c`).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w6\ida32w6`, with ONE import
   each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader x86:LE:64:default:windows, 8 GB heap,
   JDK 25).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize_diff.py` in this workspace, same rules as earlier rounds:
   `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
   `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders; 3-line file header dropped;
   `diff-report.txt`). "Diff lines" = +/- lines excluding diff headers.
4. Cross-check: seven of the eight ida.dll decompilations are byte-identical to the existing
   `dll-decomp` evidence files; `netnode_exist` differs only in a call-through symbol name
   (`FUN_101609580` vs `func_0x000101609580`), a decompiler symbolization artifact.

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `netnode_exist` | `0x100356500` | `0x100364030` | 30 / 36 | 42 | width only |
| `netnode_get_name` | `0x100356520` | `0x100364050` | 65 / 79 | 64 | width only |
| `netnode_hashfirst` | `0x1003565a0` | `0x1003640d0` | 9 / 9 | 6 | width only |
| `netnode_end` | `0x1003564e0` | `0x100364010` | 46 / 78 | 100 | width only |
| `get_segm_by_name` | `0x100081930` | `0x100084430` | 221 / 221 | 106 | width only |
| `get_segm_para` | `0x1000819f0` | `0x1000844f0` | 42 / 42 | 48 | width only |
| `get_func_qty` | `0x100218d50` | `0x100223e40` | 12 / 12 | 8 | width only |
| `validate_idb_names` | `0x100201f00` | `0x10020bed0` | 64 / 64 | 46 | width only |

None of the eight shows a logic difference: every ida.dll-only line is an 8-byte
EA/node/pointer variant, a 64-bit-database-only key path, or a larger struct offset; every
ida32-only line is its 4-byte counterpart. Running total: 48 ida32.dll exports compared
across all rounds; still only `init_database` and `save_database` differ logically.

## Per-function evidence

### netnode_exist (ida32 0x100356500, ida.dll 0x100364030) - 42 diff lines
- `undefined1 netnode_exist(uint *param_1)` vs `undefined8 netnode_exist(longlong *param_1)` - the node-number argument is 4 vs 8 bytes.
- **ida.dll builds a 10-byte key with an 8-byte converted node** (`*(undefined2 *)(puVar1 + 0x35) = 10; uVar2 = func_ADDR(lVar4); puVar1[7] = uVar2; ... + 0x35 -= 1`); ida32 always builds the 5-byte key directly with a BSWAP'd 4-byte node (`*(undefined2 *)((longlong)puVar1 + 0x2d) = 5; *(uint *)(puVar1 + 6) = bswap(uVar4)`). This is the same 32-bit-only key specialization documented for `netnode_blobsize` in F341 - the 8-byte node form exists only for 64-bit databases.
- Post-lookup comparison: `*(longlong *)(lVar5 + 4) == lVar4` (after re-converting the node) vs `*(uint *)(lVar3 + 4) == uVar4` (already swapped) - width only.
- Request struct 8 bytes smaller (`+0x35` vs `+0x2d`), kernel global `+0x6a8` vs `+0x5e8` (known `-0xc0`).

### netnode_get_name (ida32 0x100356520, ida.dll 0x100364050) - 64 diff lines
- `netnode_get_name(uint param_1, ...)` vs `(longlong param_1, ...)` - node number width.
- Same two-path vs one-path key setup as `netnode_exist`: ida.dll uses a 10-byte key with `func_ADDR(param_1)` when `plVar1[1] == 0`, else the 6-byte 4-byte-node form; ida32 always uses the 6-byte form (`+0x2d` len, `+0x30` node, `+0x34` tag 0x4e).
- **Special binary-name test constant 9 vs 5**: `if ((uStackX_10 == 9) && ((char)*puVar3 == '\0'))` vs `if ((uStackX_20 == 5) && ...)` - the marker for "value is a raw pointer-sized integer, not a string" is 1 + sizeof(void*): 1+8 in ida.dll, 1+4 in ida32. Same branch, same conversion call.
- Kernel global `+0x6a8` vs `+0x5e8`; return sentinel `0xffffffffffffffff` vs the same literal (unchanged - return is `ulonglong` in both).

### netnode_hashfirst (ida32 0x1003565a0, ida.dll 0x1003640d0) - 6 diff lines
- First parameter `undefined8` -> `undefined4` (node number).
- Kernel global `+0x6a8` -> `+0x5e8`; otherwise identical 3-line body forwarding to the hash manager.

### netnode_end (ida32 0x1003564e0, ida.dll 0x100364010) - 100 diff lines
- `ulonglong netnode_end(uint *param_1)` vs `undefined8 netnode_end(ulonglong *param_1)` - the returned node is 4 vs 8 bytes.
- **ida.dll key setup for the null-tree case uses a 10-byte key with `func_ADDR(0xffffffffffffffff)`, tag 0xff, then lengthens the key by 8 (`uVar3 = len + 8`, overflow abort) for the 8-byte index; ida32 sets a 6-byte key (4-byte node 0xffffffff) then a 10-byte key with a 4-byte index 0xffffffff** - no overflow check is possible since the length is a compile-time constant. Same request, index width only.
- **ida.dll loop tests the wide-node flag**: `if ((*(byte *)(lVar4 + 0x1760) & 2) == 0) { uVar7 = func_ADDR(*(undefined8 *)(lVar8 + 4)); *param_1 = uVar7; return 1; }` before the BSWAP fallback; ida32 has no such branch (4-byte nodes only) and always BSWAPs `*(uint *)(lVar4 + 4)`.
- Request struct offsets 8 lower (`+0x41`->`+0x35`, `+0x3c`->`+0x34`), kernel global `+0x6a8` -> `+0x5e8`; return value `undefined8` 1 vs `CONCAT71(...,1)`.

### get_segm_by_name (ida32 0x100081930, ida.dll 0x100084430) - 106 diff lines
- 24 `WARNING: Removing unreachable block` lines differ only by address (the image layout shift).
- `undefined4 *` vs `undefined8 *` return/vector element, `uint uVar3` vs `ulonglong uVar3`.
- Kernel global `+0x668` -> `+0x5a8`; segment container `+0x6c0` -> `+0x600`; segment-set accessors `plVar5 + 0xa7` -> `+0x9e`; btree fields `+0x48`->`+0x40`, `+0x78`->`+0x70`, `+0x70`->`+0x68`; array slot `0xf`->`0xe`, `0xe`->`0xd`; `*plVar5 + 0x6c0` -> `+0x600`.
- `uVar3 = puVar9[2]` - element 2 of a pointer array, offset 0x10 vs 8.
- `segment_t` element stride stays `0x38` in the btree index, and the same `(uVar3 == 0) || (count <= uVar3)` test and same `interr(0x4e2)` trap appear in both. Same branch skeleton (code labels mapped 1:1).

### get_segm_para (ida32 0x1000819f0, ida.dll 0x1000844f0) - 48 diff lines
- `uint get_segm_para(...)` vs `ulonglong` - the para value is address-sized.
- `uVar6 = *(uint *)(param_1 + 0x1c)` vs `uVar5 = *(ulonglong *)(param_1 + 0x30)` - `segment_t.para` in the shrunken 32-bit segment struct (ida.dll segment_t is 0x38 bytes; the 32-bit one is smaller), same field.
- Para cache struct: key `+8` (4 vs 8 bytes), cached value `+0xc` vs `+0x10`, pair array `+0x10` vs `+0x18`, count `+0x18` vs `+0x20`; element stride `* 8 >> 3` vs `* 0x10 >> 4` (both = count of 2-unit pairs, units 4 vs 8 bytes).
- Address mask `*(uint *)(plVar1[3] + 4)` vs `*(ulonglong *)(plVar1[3] + 0x10)`, both `>> 4`; sentinel `0xffffffff` vs `0xffffffffffffffff`. Same binary search and same `&`/`>> 4` expression in both.

### get_func_qty (ida32 0x100218d50, ida.dll 0x100223e40) - 8 diff lines
- Kernel global `+0x668` -> `+0x5a8`; function container `+0x630` -> `+0x570`; count field `+0x20` -> `+0x18`. Same two lines of body.

### validate_idb_names (ida32 0x100201f00, ida.dll 0x10020bed0) - 46 diff lines
- Global-data address `uRam0000000101fddb40` vs `uRam0000000101fc2c48` (the recurring `-0x1aef8` image-layout shift).
- Stack packing only: ida.dll keeps two pointer-sized return slots (`undefined8 uStack_38; undefined8 uStack_30;`) where ida32 packs the two 4-byte values into one 8-byte slot (`undefined4 uStackX_20; undefined4 uStackX_24;`), then passes `&uStack_38` vs `&uStackX_20` to the same callee. The `lStack_28`/`uStack_20`/`uStack_18` locals map to `lStack_38`/`uStack_30`/`uStack_28`.
- Qvector element stride `0x18` and the cleanup loop (`do { ... lVar5 += 0x18 } while (iVar3 < count)`) are identical; only the count variable's width differs.

## Cross-export note

The four netnode functions reproduce the F341/F81 model exactly: the ida.dll side carries an
extra 8-byte-node key path (and, in `netnode_end`, the wide-node flag test at `+0x1760`) that
the 32-bit build cannot execute, while the 4-byte path is line-for-line equivalent. Kernel
global `+0x668`/`+0x6a8` -> `+0x5a8`/`+0x5e8` and the `-0x1aef8` data-section shift repeat as
established. No branch computes a different result in any of the eight.

[done] eight exports (netnode_exist, netnode_get_name, netnode_hashfirst, netnode_end, get_segm_by_name, get_segm_para, get_func_qty, validate_idb_names) compared: all width-only, diff lines 42/64/6/100/106/48/8/46
