# ida32 vs ida64 verdicts - four pairs (add_func_ex, netnode_lower_bound, netnode_start, netnode_next)

Worker: @ida32-verdicts. Inputs: the paired .c files in `ida-re/evidence/dll-decomp`
(ida32 addresses from ida32.dll, 64-bit addresses from ida.dll). No shared Ghidra project was
opened; the decompiled evidence was sufficient, so no raw-disassembly check was needed.

Method: each pair was diffed after normalizing only *symbol names* (FUN_/func_/globals/
stack-locals/UNK labels); numbers, hex offsets and C types were deliberately kept so that
field offsets and constants are compared, not erased. Hunk counts below are from that diff.
The report's F332 counts are normalized *diff-line* counts with a different normalizer and are
quoted for context: add_func_ex 360, netnode_lower_bound 121, netnode_start 83, netnode_next 81.

Classification: **W** = width-only (field width, struct offset shift, 32-bit arithmetic,
address-size mode branch); **A** = decompiler artifact (inlining, stack-local splitting, variable
naming, return idiom, dropped/recovered argument); **C** = candidate logic difference (examined).

## Summary table

| pair | diff hunks (this pass; F332 line count) | width-only W | artifact A | logic candidates | genuine logic diff | final verdict |
|---|---|---|---|---|---|---|
| add_func_ex 0x1002182b0 / 0x1002231e0 | 30 (360) | 27 | 2 | 1 (BADADDR compare, hunk 15) | 0 | **WIDTH-ONLY** |
| netnode_lower_bound 0x100356780 / 0x1003642b0 | 15 (121) | 10 | 5 | 0 | 0 | **WIDTH-ONLY** |
| netnode_start 0x100356a30 / 0x100364570 | 12 (83) | 5 | 7 | 0 | 0 | **WIDTH-ONLY** |
| netnode_next 0x1003567d0 / 0x100364300 | 11 (81) | 6 | 4 | 1 (16-bit request-length abort, hunk 5) | 0 | **WIDTH-ONLY** |

Totals: 68 hunks, 2 candidates examined, both judged non-genuine (0 logic differences).
This independently reproduces F132 (`add_func_ex`: no behavior change) and F177 (the four netnode
comparisons: no non-width difference).

## Recurring width pattern (confirmed on all four pairs)

- Kernel/global slot shift **+0xc0** in ida.dll: `lRam0000000101fc2c48 + 0x5e8` ->
  `lRam0000000101fddb40 + 0x6a8` (netnode_next: ida32:14 vs dll:18; netnode_start: 15 vs 16;
  netnode_lower_bound: 18 vs 20) and `+0x5a8` -> `+0x668` (add_func_ex: 66 vs 39).
- Netnode node fields 4 -> 8 bytes: flags `+8` -> `+0x10`, child/owner `+0x10` -> `+0x18`
  (add_func_ex ida32:72-73 vs dll:45-46, 217-220 vs 167-170, 219-220 vs 169-171).
- `func_t` fields 4 -> 8 bytes: `param_1[1]` end EA cast `(uint)` -> `(ulonglong)`
  (add_func_ex ida32:80 vs dll:53); flags qword at byte +8 -> +0x10, i.e.
  `*(ulonglong *)(param_1 + 2)` -> `param_1[2]` (ida32:88,91 vs dll:61,64).
- Pointer-size offsets in the db_info/kernel struct: netnode tree `+0xa7` -> `+0xb1`
  (0x538 -> 0x588, +0x50), function tree `+0x9e` -> `+0xa7` (+0x48), object `+0x570` -> `+0x630`
  (+0xc0) (add_func_ex ida32:147-148,157,183,190 vs dll:97-98,107,133,140).
- 32-bit EA constants: `0xffffffff` written where ida.dll writes `-1` to an 8-byte field
  (add_func_ex ida32:160,162 vs dll:110,112); EA mask `(ulonglong)LOC & 0xffffffff` vs `LOC`
  (ida32:217 vs dll:167); `bswap32` inline vs the out-of-line `func_0x1003b3bd0` (bswap64/32).

## Pair 1 - add_func_ex (30 hunks, 27 W / 2 A / 1 C)

Width/artifact hunks: 1-14, 16-30. Highlights:
- Stack-local split (A): ida32 inlines the request/`func_t` initializer as 28 scalar stores
  (ida32:99-127), ida.dll calls the constructor `func_0x000100048a90(auStack_1b8)` and then
  `FUN_1000b6a80(plVar1,lVar12,auStack_1b8)` (dll:72-73). Same accessor, same buffer role.
- Hunk 14/12-13: flags OR at +8 (32-bit) vs +0x10 (64-bit), same `| 4` / `| 0x40` bits.

Candidate C (hunk 15) - BADADDR guard:
```
ida32.c:142  if ((param_1[1] != -1) &&
dll.c:88     uVar8 = 0x100000000;
dll.c:89     if (*(int *)(plVar1[3] + 0x18) == 8) {
dll.c:90       uVar8 = 0xffffffffffffffff;
dll.c:91     }
dll.c:92     if (((ulonglong)param_1[1] < uVar8) &&
```
Judgment: **not genuine**. In ida32 `param_1[1]` is a 32-bit EA, so `!= 0xffffffff` is exactly
`< 0x100000000`; ida.dll just expresses the same test against the address-size-dependent BADADDR
(`< -1` == `!= -1` for the 64-bit IDB, `< 0x100000000` for the 32-bit IDB). The extra
`plVar1[3]+0x18 == 8` read is the dual-address-size mode check absent from the 32-bit-only build.
Verdict: **WIDTH-ONLY**.

## Pair 2 - netnode_lower_bound (15 hunks, 10 W / 5 A / 0 C)

- W: kernel slot +0xc0 (ida32:18 / dll:20); request buffer offsets +8
  (tag `+0x2d` -> `+0x35`, value `puVar1+6` -> `plVar2+7`, tag byte `+0x34` -> `+0x3c`;
  ida32:28-31 vs dll:37-40); `if (plVar2[1] == 0)` 8-byte-key branch and blob selection
  `lVar4 = plVar2[1]; if (lVar4 == 0) lVar4 = *plVar2;` exist only in ida.dll (dll:30-35, 46-49).
- W: entry validation. ida32 hardcodes the 4-byte-key form: `if (*psVar4 == 10)` (ida32:48),
  tag at `entry+7`, node at `entry+3`. ida.dll computes it from the blob's key length:
  `bVar1 = *(byte *)(lVar4 + 0x16f9), *(short *)(lVar8 + 1) == (ushort)((ushort)bVar1 * 2 + 2)`
  and `(int)*(char *)(lVar8 + 4 + (ulonglong)bVar1) == (param_3 & 0xff)` (dll:57-59).
  `10 == 4*2+2`, so ida32 is the same expression specialized to keylen 4.
- W: node/value reads are 4-byte unconditional in ida32 (ida32:53-60, 61-66) but conditional on
  the 64-bit-IDB flag `*(byte *)(lVar4 + 0x1760) & 2` in ida.dll (dll:58-68, 69-77).
- A: early `return 0xffffffffffffffff` vs `uVar8 = 0xffffffff` + `if (param_1 != 0xffffffff)`
  (dll:21-23 vs ida32:19-20); dropped call arguments (dll:51 vs ida32:38); trailing braces.
Verdict: **WIDTH-ONLY**.

## Pair 3 - netnode_start (12 hunks, 5 W / 7 A / 0 C)

- W (hunk 4): same dual-mode request build. ida32 has only the 4-byte form
  (tag 6 at `+0x2d`, tag byte `+0x34`, value `puVar1+6`, call `FUN_1015f1480(*puVar1, puVar1+0x2d)`;
  ida32:15-19). ida.dll branches on `plVar2[1] == 0` and in that case builds an 8-byte tag-10
  request (`*(ushort *)((longlong)plVar2 + 0x35) = 10; lVar3 = func_0x1003b3bd0(0); plVar2[7] = lVar3;`
  tag byte `+0x40`; dll:17-21), else the 4-byte form at `+0x35/+0x3c/+0x38` (dll:23-26), then
  `lVar3 = plVar2[1] ? plVar2[1] : *plVar2` (dll:28-31).
- W (hunk 8): value read again conditional on `*(byte *)(lVar3 + 0x1760) & 2` (dll:49-53);
  ida32 reads 4 bytes inline (ida32:33-36).
- A: `- 1` vs `+ -1`; `goto code_r0x...` vs early `return 0`; `CONCAT71(...,1)` vs `return 1`;
  inconsistent blob-argument recovery at call sites: `func_0x1015f1db0()` with no arg
  (ida32:25,39) vs `func_0x101609580(lVar3)` (dll:38,59), while elsewhere the reverse happens
  (ida32 lower_bound:38 passes it, dll lower_bound:51 does not) - the same callee is rendered
  with and without the argument in both builds, so this is decompiler noise, not ABI logic.
Verdict: **WIDTH-ONLY**.

## Pair 4 - netnode_next (11 hunks, 6 W / 4 A / 1 C)

- W: kernel slot +0xc0 (ida32:14 / dll:18); request offsets +8 (tag `+0x2d` -> `+0x35`, tag byte
  `+0x34` -> `+0x3c`, value `puVar1+6` -> `plVar1+7`, length `+0x35` -> `+0x3d`);
  `if (plVar1[1] == 0)` 8-byte-key branch (dll:19-37).
- W (hunk 8): loop read conditional on `*(byte *)(lVar8 + 0x1760) & 2` in ida.dll (dll:58-65) vs
  the plain 4-byte `bswap32` in ida32 (ida32:30-31).
- A: in-loop return vs do/while + `return 1` (ida32:32-34 vs dll:66-68); `CONCAT71` vs `1`;
  dropped second argument `FUN_1015f1480(*puVar1)` vs `FUN_101608c50(lVar8, (longlong)plVar1 + 0x35)`
  (ida32:22 vs dll:48; the same callee shows 2 args in ida32's netnode_start:19 but 1 arg in
  ida.dll's netnode_start:32, so argument recovery is inconsistent in both builds).

Candidate C (hunk 5) - the open question, 16-bit request-length abort:
```
dll.c:24     lVar4 = func_0x1003b3bd0(uVar7);      // 8-byte bswap of the node number
dll.c:25     plVar1[7] = lVar4;
dll.c:26     *(undefined1 *)(plVar1 + 8) = 0xff;
dll.c:27     uVar3 = *(ushort *)((longlong)plVar1 + 0x35) + 8;
dll.c:28     if ((uVar3 & 0xffff) != uVar3) {
dll.c:29       abort();
...
dll.c:35     uVar5 = func_0x1003b3bd0(0xffffffffffffffff);
dll.c:36     *(undefined8 *)((longlong)plVar1 + 0x41) = uVar5;
   (ida32 counterpart, ida32.c:16-21)
ida32.c:16   *(undefined2 *)((longlong)puVar1 + 0x2d) = 6;
ida32.c:19   *(uint *)(puVar1 + 6) = bswap32(uVar2);
ida32.c:20   *(undefined2 *)((longlong)puVar1 + 0x2d) = 10;
ida32.c:21   *(undefined4 *)((longlong)puVar1 + 0x35) = 0xffffffff;
```
Judgment: **not genuine**. The abort is a compiler u16-overflow guard on `len += 8` after an
**8-byte** key value is stored into the 16-bit request-length field; it exists only in ida.dll's
8-byte-key mode branch. In ida32 the key value is 4 bytes (`puVar1 + 6` = one u32) and the length
field is written directly as a 32-bit `0xffffffff`, so there is no 16-bit length arithmetic to
guard - the same source line collapses to the 4-byte form. The `plVar1[7]` / `+0x41` sentinel and
the `+8` length field are 8 bytes up from ida32's `puVar1+6` / `+0x35`, i.e. the known +8 request
shift. This answers F332's open question: width consequence, not logic.
Verdict: **WIDTH-ONLY**.

## Residual uncertainty

- Only the .c decompilations were compared; no raw disassembly was consulted (the binaries are
  not on disk in this workspace and the shared Ghidra projects are coordinator-only).
- add_func_ex hunk 14: the 64-bit constructor `func_0x000100048a90` is an unresolved thunk, so its
  body is not in evidence; the classification as an out-of-line copy of the inlined initializer is
  based on argument and usage identity (both feed the same accessor and `FUN_100216f50`).
