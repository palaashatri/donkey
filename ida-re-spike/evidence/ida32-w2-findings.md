# ida32-w2: 64-bit vs 32-bit comparison of seven more ida32.dll exports

Worker: ida32-w2 (swarm zerg-20261222060908). Scope: the next unexamined entries of
`ida32-ranking.md`: `netnode_blobsize`, `set_name`, `get_ea_name`, `plan_and_wait`, `bin_search`,
`get_entry`, `switch_dbctx`. (`netnode_start`/`netnode_next` skipped - already claimed by
ida32-verdicts.)

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w2\ida32w2`, with ONE import
   each of `ida32.dll` and `ida.dll` (`-noanalysis`, PE loader, x86:LE:64:default:windows, 8 GB heap).
2. One `-process` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same seven names from each build.
3. Normalized unified diff (`normalize_diff.py` in this workspace), using exactly the earlier
   rounds' rules: `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`,
   `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders;
   3-line file header dropped. "Diff lines" = +/- lines excluding diff headers.
4. Where Ghidra structured the two decompilations differently, the raw instructions were dumped
   with `DumpRange.java` (`dump-ida32.log`, `dump-ida64.log`, `dump-ida32-impl.log`,
   `dump-ida64-impl.log`) and compared instruction by instruction.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `netnode_blobsize` | `0x100356330` thunk -> impl `0x10035f240` | `0x100363e60` thunk -> impl `0x10036e8b0` | 110 | width only (32-bit specialization) |
| `set_name` | `0x100095750` | `0x100098650` | 550 | width only |
| `get_ea_name` | `0x100094740` | `0x1000975b0` | 6 | width only |
| `plan_and_wait` | `0x1000ed350` thunk -> impl `0x1000eade0` | `0x1000f1d70` thunk -> impl `0x1000ef850` | 99 | width only |
| `bin_search` | `0x1001e3870` | `0x1001ecf30` | 619 | width only |
| `get_entry` | `0x100242530` -> tail `0x100072220` | `0x10024d7a0` -> tail `0x100074370` | 25 | width only |
| `switch_dbctx` | `0x10009c460` | `0x10009f5f0` | 12 | width only |

None of the seven shows a logic difference: every ida.dll-only line is an 8-byte EA/node/pointer
variant or a 64-bit-address guard that cannot exist in a 32-bit-address build, every ida32-only
line is its 4-byte counterpart, and every struct offset moves by the shrink of the 32-bit members.
Running total: 32 ida32 core exports compared; only `init_database` and `save_database` have shown
whole-code-path (logic) differences.

## netnode_blobsize (ida32 0x100356330 -> impl 0x10035f240, ida.dll 0x100363e60 -> impl 0x10036e8b0) - 110 diff lines

Both exports are 12-instruction thunks into the real body; the compared bodies are the
implementations above (ida32 0x116 bytes / 42 decompiled lines, ida.dll 0x16e bytes / 88 lines).
The whole difference is the address-size specialization of the blob request:

- **ida.dll has TWO request-setup paths selected by `[kernel_obj+8]`; ida32 has ONE.**
  ida.dll `CMP qword ptr [RBX + 0x8],0x0 / JZ 0x10036e967` (dump-ida64-impl.log); when
  `[RBX+8]` is non-null it builds a 6-byte key with a 4-byte byte-swapped node and a 4-byte
  (or 1-byte) index, and calls the tree at `[RBX+8]`. When it is null it builds a 10-byte key with
  an 8-byte converted node (`CALL 0x1003b3bd0`) and an 8-byte index, and calls `[RBX]`.
  ida32 has only the first form: `MOV word ptr [RBX + 0x2d],0x6 ... MOV dword ptr [RBX + 0x30],R14D`
  (BSWAP'd node), then 10-byte key with 4-byte index (`MOV dword ptr [RBX + 0x35],EDX`) or 7-byte
  key with 1 byte, and always `MOV RCX,qword ptr [RBX]`. This matches F81's model: the index is
  8 bytes only for 64-bit databases, which ida32.dll cannot host.
- **Same key layout, 8 bytes lower:** ida.dll writes length at `+0x35`, tag at `+0x3c`/`+0x40`,
  node at `+0x38`, index at `+0x3d`/`+0x41`; ida32 writes `+0x2d`, `+0x34`, `+0x30`,
  `+0x35` - the request struct is 8 bytes smaller.
- **Overflow abort folded away:** ida.dll re-reads the u16 length and checks
  `(uVar3 & 0xffff) != uVar3 -> abort()`; ida32 stores the compile-time constants 10/7 directly.
- **Kernel global:** `+0x6a8` (ida.dll thunk) vs `+0x5e8` (ida32 thunk) - the known `-0xc0` shift.

## set_name (ida32 0x100095750, ida.dll 0x100098650) - 550 diff lines

The count is dominated by wholesale local renumbering (`uVar5..uVar16` -> `uVar6..uVar17`,
`puVar8/puVar11/puVar13` -> `puVar9/puVar12/puVar14`, label renames) between two otherwise
isomorphic 444/442-line bodies. Substantive divergences:

- `undefined8 set_name(undefined8 param_1,...)` vs `set_name(uint param_1,...)` - `ea_t` is 32-bit.
- Kernel global `lRam_ADDR + 0x668` vs `+0x5a8`; db byte field `*(byte *)(uVar16 + 0x388)` vs
  `*(byte *)(uVar17 + 0x2e0)` (`-0xa8`, a struct-shrink offset).
- `-1` arguments in calls: `FUN_ADDR(puVar1,lVar7,0xffffffffffffffff,0xffffffffffffffff,0,...)` vs
  `FUN_ADDR(puVar1,lVar8,0xffffffff,0xffffffff,0,...)` - BADADDR width.
- Same masks/bit tests and the same branch skeleton in both (`uVar9 & 0xffffffffffff3fff`,
  `0xc000`, `0x8000`, `0x4000`, `0xfffffdff`, ...); only the carrier variable type differs
  (`ulonglong` vs `uint`, e.g. `uVar16 & 0xffffffffffff7fff` vs `uVar17 & 0xffffffffffff7fff`).
- `uStack_78 = (ulonglong)param_1;` (ida32) vs `uStack_78 = param_1;` (ida.dll) - a 32-bit EA
  zero-extended into an 8-byte slot; store order differs by one hunk, no branch differs.

## get_ea_name (ida32 0x100094740, ida.dll 0x1000975b0) - 6 diff lines

- `void get_ea_name(undefined8 param_1,undefined4 param_2,...)` vs
  `(undefined8 param_1,undefined8 param_2,...)` - the `ea_t` argument is 4 vs 8 bytes.
- Kernel global `+0x5a8` vs `+0x668`.
- One forwarding call, otherwise identical.

## plan_and_wait (ida32 0x1000ed350 -> impl 0x1000eade0, ida.dll 0x1000f1d70 -> impl 0x1000ef850) - 99 diff lines

Both exports are thunks; bodies compared at the implementations (132 vs 149 decompiled lines).

- **ida.dll clamps the EA request; ida32 does not** - raw bytes confirm it. ida.dll
  (dump-ida64-impl.log 0x1000ef941): `MOV RDX,[R13 + 0x18] / CMP RBX,[RDX + 0x10] / JA ... /
  CMP dword ptr [RDX + 0x18],0x8 / CMOVZ RAX,RCX(-1) / CMP RDI,RAX / CMOVA RSI,RAX` - i.e.
  `if (param_1 <= inf.max_ea) { limit = (inf.addr_size == 8) ? BADADDR : max_ea;
  param_2 = min(param_2, limit); }`. In ida32 the same spot is only
  `CMP EBX,-0x1 / JZ ...` (dump-ida32-impl.log 0x1000eaeaf) - with a 32-bit `ea_t` and
  `max_ea == 0xFFFFFFFF` the clamp is a no-op and the `addr_size == 8` case is impossible, so
  the compiler removed the whole block. This is the only non-rename divergence.
- Type widths: `plan_and_wait(ulonglong,ulonglong,char)` vs `(uint,uint,char)`;
  `FUN_ADDR(plVar2 + 0xa7, ...)` vs `plVar2 + 0x9e` (`0x538` vs `0x4f0`, `-0x48`);
  `FUN_ADDR(0x28)` vs `FUN_ADDR(0x20)` (8-byte smaller container node);
  `plVar11[4]` (8-byte element) vs `*(undefined4 *)((longlong)plVar11 + 0x1c)` (4-byte element);
  `*(ushort *)(lVar10 + 0x2c)` vs `+ 0x18` (`segment_t` shrink); `0xffffffffffffffff`/`0xADDR`
  vs `0xffffffff`/`0xfffffffe` constants; `*(*plVar11 + 0x5e0)` vs `*(*plVar11 + 0x520)`
  (`-0xc0`); kernel global `+0x668` vs `+0x5a8`.

## bin_search (ida32 0x1001e3870, ida.dll 0x1001ecf30) - 619 diff lines

Largest function of the round (426 vs 419 decompiled lines); the diff is long but uniformly
width-driven:

- `ulonglong bin_search(ulonglong,ulonglong,longlong*,uint,ulonglong*)` vs
  `uint bin_search(uint,uint,longlong*,uint,ulonglong*)` - both EA parameters and the return are
  `ea_t`, plus many locals `ulonglong` -> `uint`.
- BADADDR/invalid-node constants `0xffffffffffffffff` -> `0xffffffff` (return value, sentinel
  fills, `!=` tests).
- Kernel global `+0x668` -> `+0x5a8` (three call sites). The netnode entry stride `0x50` and the
  vector element size `8` are unchanged in both.
- 32-bit arithmetic where ida.dll does 64-bit: `lVar18 = uVar16 - uStack_68; if (lVar18 < 0) ...`
  vs `iVar3 = uVar7 - (int)uStack_80; if (iVar3 < 0) ...`; `(int)plStack_a8[i] + uVar6` vs
  `plStack_c0[i] + uVar7`; `uVar10 = (int)plVar12[1] + uVar4` vs `uVar17 = plVar11[1] + uVar20`.
- Stack packing: ida32 keeps the two EAs in one 8-byte slot `uStack_b8 = CONCAT44(param_2,param_1)`
  where ida.dll uses two 8-byte slots `uStack_60 = param_1; uStack_58 = param_2`; same for the
  `uStack_70`/`uStack_c0` pair (`& 0xffffffff00000002` mask identical in both).
- Decompiler-shape artifacts only (not source differences): extra `bVar23` temporaries in the
  max/min scans of ida32, `CONCAT71((uint7)(uint3)(param_1 >> 8),1)` vs `CONCAT71((int7)(...),1)`.
- Same control flow in both: same branch targets mapped 1:1 (e.g. `code_r0x0001001ed38d` ->
  `code_r0x0001001e3cb9`), same helper call sequence, same `show_auto`/`callui` usage.

## get_entry (ida32 0x100242530, ida.dll 0x10024d7a0) - 25 diff lines

Both are thin lookups that tail-jump into a node->EA helper, which Ghidra inlines into the
decompilation: ida32 `JMP 0x100072220`, ida.dll `JMP 0x100074370` (raw bytes in
dump-ida32.log / dump-ida64.log; helpers in dump-*-impl.log).

- **The ida.dll helper masks the EA for 32-bit databases; the ida32 helper does not.**
  ida.dll 0x100074370: after `CALL` (netnode value), `MOV RCX,[RDI+0x18] / SUB RBX,RAX /
  CMP dword ptr [RCX+0x18],0x4 / JNZ ... / MOV RAX,RBX / SHR RAX,0x20 / CMP EAX,-1 /
  CMP EAX,1 / AND RBX,[RCX+0x10]` (sign-extension check, then `ea &= max_ea`).
  ida32 0x100072220: `MOV EBX,EDX / CMP EDX,-0x1 / JZ ... / CALL ... / SUB EBX,EAX / MOV EAX,EBX`
  - the whole mask block is gone because `ea_t` is already 32-bit (the `SHR 0x20` high half
  cannot exist).
- Entry netnode: `LEA RCX,[RBX + 0x7c0]` vs `[RBX + 0x758]` (`-0x68`); kernel global
  `+0x668` vs `+0x5a8`; return `0xffffffffffffffff` vs `-1` (`-1` as int).

## switch_dbctx (ida32 0x10009c460, ida.dll 0x10009f5f0) - 12 diff lines

- Three global-data addresses move with the 32-bit image layout:
  mutex `uRam0000000101fddb50` vs `uRam0000000101fc2c58`, count `uRam...db60` vs `...2c68`,
  flag `uRam...db48` vs `...2c50`.
- `_dbg = *(undefined8 *)(lVar3 + 0x250)` vs `+ 0x1f8` (`-0x58`) - db struct member shrink.
- Same 37-line body otherwise (identical index arithmetic `param_1 * 8`).

## Cross-export note

Kernel-global accesses repeat the known `-0xc0` shift (`+0x5a8` vs `+0x668`); other struct
members shift by their own amounts (`-0xa8` set_name, `-0x68` entry netnode, `-0x58` `_dbg`,
`-0x48` plan_and_wait segment set). Two functions show the recurring "64-bit-only guard compiled
out of the 32-bit build" pattern already seen in F315: get_entry's `ea &= max_ea` masking and
plan_and_wait's EA clamp. Neither is a source-logic difference - both operate on the high half of
a 64-bit `ea_t`, which does not exist when `ea_t` is 32-bit.

[done] seven exports (netnode_blobsize, set_name, get_ea_name, plan_and_wait, bin_search, get_entry, switch_dbctx) compared: all width-only, diff lines 110/550/6/99/619/25/12
