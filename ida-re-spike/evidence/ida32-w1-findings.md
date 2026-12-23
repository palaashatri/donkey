# ida32-w1: 64-bit vs 32-bit comparison of eight ida32.dll exports

Worker: ida32-w1 (swarm zerg-20261222060908). Scope: the next eight unexamined entries of
`ida32-ranking.md` after the ida32core / ida32next / ida32next2 / ida32more rounds:
`get_func`, `get_segm_name`, `get_tinfo`, `set_tinfo`, `setinf`, `getinf_buf`, `setinf_buf`,
`netnode_getblob`.

## Method

1. `ida32.dll` (IDA Professional 9.3, `C:\Program Files\IDA Professional 9.3\ida32.dll`)
   imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w1\ida32w1` with `-noanalysis` (Ghidra PE loader,
   x86:LE:64:default:windows, 8 GB heap).
2. One `-process` run with `DecompileSelected.java` decompiled all eight exports by name:
   - `get_func` @ `0x100218bf0`
   - `get_segm_name` @ `0x1000819b0`
   - `get_tinfo` @ `0x1001fac20` (thunk -> implementation `0x1001f9d90`)
   - `set_tinfo` @ `0x1001fac60`
   - `setinf` @ `0x1001d9580`
   - `getinf_buf` @ `0x1001d92c0`
   - `setinf_buf` @ `0x1001d9640`
   - `netnode_getblob` @ `0x100356540`
3. Each was diffed against the ida.dll evidence in `ida-re\evidence\dll-decomp`
   (`dll_get_func_100223cd0.c`, `dll_get_segm_name_1000844b0.c`, `dll_get_tinfo_100204790.c`,
   `dll_set_tinfo_1002047d0.c`, `dll_setinf_1001e28a0.c`, `dll_getinf_buf_1001e25d0.c`,
   `dll_setinf_buf_1001e2970.c`, `dll_netnode_getblob_100364070.c`) after normalizing with
   `zerg-work\ida32-w1\normalize_diff.py` - the exact same rules as ida32core:
   - `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
     `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> `ADDR` placeholders;
   - the 3-line file header (`// requested`, `// resolved`) is dropped.
   "Diff lines" = +/- lines in the unified diff of the normalized files, excluding headers
   (144 total for the eight pairs).
4. Key field offsets were checked against the raw instructions with a range disassembler
   (`DumpRange.java`) in the same private project: `dump-ranges.txt` (get_func body and the
   get_tinfo thunk) and `dump-get_tinfo-impl.txt` (get_tinfo implementation at `0x1001f9d90`).

## Summary

| export | ida32 address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| `get_func` | `0x100218bf0` | `0x100223cd0` | no | 42 | width only |
| `get_segm_name` | `0x1000819b0` | `0x1000844b0` | no | 20 | width only |
| `get_tinfo` | `0x1001fac20` (thunk) -> `0x1001f9d90` | `0x100204790` | no | 40 | width only |
| `set_tinfo` | `0x1001fac60` | `0x1002047d0` | no | 6 | width only |
| `setinf` | `0x1001d9580` | `0x1001e28a0` | no | 10 | width only |
| `getinf_buf` | `0x1001d92c0` | `0x1001e25d0` | no | 10 | width only |
| `setinf_buf` | `0x1001d9640` | `0x1001e2970` | no | 10 | width only |
| `netnode_getblob` | `0x100356540` | `0x100364070` | no | 6 | width only |

No pair is textually equal after address normalization, and no pair shows a logic difference:
every ida.dll-only line is an 8-byte EA / node / pointer-sized field variant, every ida32-only
line is its 4-byte counterpart, and every struct offset moves by the shrink caused by those
32-bit members. Neither of the two whole-code-path differences previously found
(`init_database`'s `is_cvt64` conversion block, `save_database`'s guarded flush block) has an
analogue here.

## get_func (ida32 0x100218bf0, ida.dll 0x100223cd0) - not equal, 42 diff lines

- **Signature:** `uint * get_func(undefined4 param_1)` vs `ulonglong * get_func(undefined8 param_1)`
  (`func_t *` whose EA members are 4 vs 8 bytes).
- **db-object fields (32-bit EA shrink):** kernel global `+0x5a8` vs `+0x668`; function-tree
  container `+0x538` vs `+0x588`; tail-chunk netnode `+0x550` vs `+0x5a8`.
- **func_t element width:** the tail flag test reads 4 bytes at `[func+0x8]` (ida32) vs 4 bytes
  of an 8-byte field at `[func+0x10]` (ida.dll); the EA read after it is `[func+0x10]` vs
  `[func+0x18]`. Raw ida32 (`dump-ranges.txt`):
  `100218c17 MOV EDX,dword ptr [RAX + 0x8] / 100218c1a BT RDX,0xf / 100218c21 MOV EDX,dword ptr [RAX + 0x10]`.
  Same flag bit (0xf), same field order - only the element layout is 8 bytes smaller.
- **Unchanged:** the xref-block stride (`plVar[1] * 0x10 + *plVar`) and the EA-bounds test
  `*puVar <= ea && ea < puVar[1]` are identical in both; `FUN(plVar + 8, db + tree)` keeps the
  same `+0x40` second argument in both.

## get_segm_name (ida32 0x1000819b0, ida.dll 0x1000844b0) - not equal, 20 diff lines

- **Signature:** `longlong get_segm_name(undefined8 *param_1, undefined4 *param_2, uint param_3)`
  vs `(undefined8 *param_1, undefined8 *param_2, uint param_3)` - `param_2` is the cached
  `segment_t *` and `param_2[2]` is read at `+0x8` (ida32) vs `+0x10` (ida.dll).
- **Segment container index:** `plVar2[0xe]`/`plVar2[0xd]` (`+0x70` count / `+0x68` array) vs
  `plVar1[0xf]`/`plVar1[0xe]` (`+0x78` / `+0x70`) - exactly one 8-byte element lower in ida32.
  The entry size (`* 0x38`) is unchanged in both.
- **Cast:** ida32 prints `(ulonglong)plVar2[0xe] <= (ulonglong)uVar1` where ida.dll prints
  `(ulonglong)plVar1[0xf] <= uVar2` - the explicit zero-extension of the 32-bit count.
- **db chain:** `*(longlong *)(*plVar + 0x5a8) + 0x4f0` (ida32) vs `+ 0x668` / `+ 0x538`
  (ida.dll); kernel global `+0x5a8` vs `+0x668` as everywhere.
- **Unchanged:** the whole control flow (null check, `return -1`, the `0x34` name-type byte test,
  `puVar6[1] < 2` test, the `FUN(param_1, &UNK, uVar4)` call).

## get_tinfo (ida32 0x1001fac20 -> impl 0x1001f9d90, ida.dll 0x100204790) - not equal, 40 diff lines

- The ida32 export is a 5-instruction thunk: `MOV R8D,EDX; MOV RDX,RCX;
  MOV RCX,[0x101fc2c48]; MOV RCX,[RCX+0x5a8]; JMP 0x1001f9d90` (`dump-ranges.txt`); the
  compared body is the implementation at `0x1001f9d90`.
- **Signature:** `undefined8 get_tinfo(undefined8 *param_1, uint param_2)` vs
  `(undefined8 *param_1, ulonglong param_2)` (`ea_t`).
- **Tree node compare (same offset, narrower access):** ida32
  `CMP dword ptr [RAX + 0x20],EBX` (`dump-get_tinfo-impl.txt`) vs ida.dll
  `(ulonglong)plVar5[4] < param_2` - an 8-byte read at the same `+0x20`.
- **Netnode tag 0x1a read:** ida32 `MOV R9D,0x8 / LEA R8,[RBP+0x67]` and compares the start/end
  EA pair as `CMP dword ptr [RBP+0x67],EBX` / `CMP dword ptr [RBP+0x6b],EBX`; ida.dll passes
  `0x10` and holds the pair in `uStack_a8`/`uStack_a0`, comparing `param_2 < uStack_a8` and
  `uStack_a0 <= param_2`. Two 32-bit EAs (8 bytes) vs two 64-bit EAs (16 bytes).
- **Kernel field:** `*(longlong *)(*plVar2 + 0x638) + 8` vs `+ 0x6f8` (the `-0xc0` shift).
- **Stack struct:** the same four initialized values appear - `1`, `0xffffffff`, `0`, `0` - in
  `uStack_38/uStack_30/uStack_28/uStack_20` (ida32) vs `uStack_28/uStack_20/uStack_18/uStack_10`
  (ida.dll); only the frame offsets and the merged 4+4-byte `uStackX_8` (vs two 8-byte
  `uStack_a8`/`uStack_a0`) differ.
- **Unchanged:** all branching (the `[+0x19]` tree-null byte, the `plVar8 != plVar1` test, the
  get/set calls `FUN(plVar2,0,...)`), and the `code_r0x...` label is the same instruction at a
  different address.

## set_tinfo (ida32 0x1001fac60, ida.dll 0x1002047d0) - not equal, 6 diff lines

- **Signature:** `void set_tinfo(undefined4 param_1, undefined8 param_2)` vs
  `(undefined8 param_1, undefined8 param_2)` (`ea_t` first argument).
- **Kernel field:** `+0x5a8` vs `+0x668`.
- The body is one forwarding call with identical arguments `(db, ea, tif, 1, 1)` in both
  (ida32 raw: `1001fac60 SUB RSP,0x38 ... 1001fac7f CALL 0x1001fa920`).

## setinf (ida32 0x1001d9580, ida.dll 0x1001e28a0) - not equal, 10 diff lines

- **Slot width:** `undefined4 uStack_20` initialized to `0xffffffff` (ida32) vs
  `undefined8 uStack_20` initialized to `0xffffffffffffffff` (ida.dll).
- **Descriptor table address:** `lRam_ADDR + 0x208` vs `+ 0x260` (`-0x58`, the same shift as
  `getinf` in ida32next2).
- **db field:** `*(undefined4 *)(lStack_28 + 0x514)` vs `*(undefined8 *)(lStack_28 + 0x5d0)`
  (`-0xbc`).
- The wrapper shape (`func_ADDR()` context resolve, fallback `inf`/table, call through a
  function pointer) is identical.

## getinf_buf (ida32 0x1001d92c0, ida.dll 0x1001e25d0) - not equal, 10 diff lines

Same three changes as `setinf`: `uStack_20` 4 vs 8 bytes (`0xffffffff` vs
`0xffffffffffffffff`), table `+0x208` vs `+0x260`, db field `+0x514` vs `+0x5d0`. Everything
else identical.

## setinf_buf (ida32 0x1001d9640, ida.dll 0x1001e2970) - not equal, 10 diff lines

Same three changes as `setinf`/`getinf_buf` (it shares the identical wrapper):
`uStack_20` 4 vs 8 bytes, table `+0x208` vs `+0x260`, db field `+0x514` vs `+0x5d0`.

## netnode_getblob (ida32 0x100356540, ida.dll 0x100364070) - not equal, 6 diff lines

- **Signature:** `void netnode_getblob(undefined4 param_1, undefined8 param_2,
  undefined8 param_3, undefined4 param_4, undefined4 param_5)` vs
  `(undefined8, undefined8, undefined8, undefined8, undefined4)` - the node number
  (`param_1`) and EA (`param_4`) are 32-bit.
- **Kernel field:** `+0x5e8` vs `+0x6a8`.
- The body is one forwarding call with identical arguments `(..., param_5, 0)` in both.

## Cross-export note

The kernel global object is reached at `+0x5a8` (ida32) vs `+0x668` (ida.dll) in `get_func`,
`get_segm_name`, `get_tinfo` and `set_tinfo`, and at `+0x5e8` vs `+0x6a8` in `netnode_getblob` -
the same `-0xc0` shift ida32core/ida32next/ida32next2/ida32more reported. The inf wrappers
reproduce `getinf`'s `+0x208`/`+0x260` table shift. Together with the earlier rounds, 25 of
ida32.dll's core exports now have a direct 32-bit-vs-64-bit comparison, and only
`init_database` and `save_database` have shown whole-code-path (logic) differences; all other
pairs differ purely by address width and the struct layout it implies.

[done] eight exports (get_func, get_segm_name, get_tinfo, set_tinfo, setinf, getinf_buf, setinf_buf, netnode_getblob) compared: all width-only, no logic difference
