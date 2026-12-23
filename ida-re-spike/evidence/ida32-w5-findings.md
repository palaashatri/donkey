# ida32-w5: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w5 (swarm zerg-20261222060908). Scope: eight core `ida32.dll` exports not yet
compared in any earlier `ida32*` round, each with an `ida.dll` twin already decompiled in
`ida-re/evidence/dll-decomp`: `netnode_rename`, `netnode_copy`, `netnode_kill`,
`netnode_altval`, `netnode_hashset`, `get_segm_qty`, `set_segm_name`, `set_selector`.
A name search of every `ida32*-findings.md` shows no earlier direct comparison of any of the
eight (mentions as callees do not count).

## Method

1. Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w5\ida32w5` (project dir
   `zerg-work\ida32-w5`), with ONE import each of `ida32.dll` and `ida.dll`
   (`C:\Program Files\IDA Professional 9.3\`, `-noanalysis`, 8 GB heap via
   `GHIDRA_MAXMEM`, JDK 25).
2. One `-process ... -noanalysis` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`), decompiling the same eight names from each build into
   `decomp32/` and `decomp64/`.
3. Normalized unified diff (`normalize_diff.py` in this workspace, same rules as earlier
   rounds: `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
   `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> placeholders; 3-line file header dropped;
   output in `diff-report.txt`). "Diff lines" = +/- lines excluding diff headers.
4. Provenance cross-check: each of my ida.dll decompilations is byte-identical (body) to its
   existing `dll-decomp` evidence file except `set_segm_name` and `set_selector`, which differ
   only in symbol resolution (`qfree` / `mark_builtin_widgets` named in dll-decomp, raw
   `func_0x...` in my project) - code text identical otherwise, so the project setup matches
   the earlier rounds. Both sides of every diff come from the same project/symbol set, so no
   symbol-name artifact enters the comparison.
5. Raw-byte disassembly cross-check (`DumpAsm.java`, this workspace's `scripts/`) for
   `netnode_altval`, the only pair whose diff contained a non-obvious hunk.

## Summary

| export | ida32.dll address | ida.dll address | decompiled lines (ida32 / ida.dll) | diff lines | verdict |
|---|---|---|---|---|---|
| `netnode_rename` | `0x1003569a0` | `0x1003644e0` | 9 / 9 | 6 | width only |
| `netnode_copy` | `0x100356420` | `0x100363f50` | 9 / 9 | 6 | width only |
| `netnode_kill` | `0x100356760` | `0x100364290` | 79 / 79 | 96 | width only |
| `netnode_altval` | `0x1003562a0` (thunk -> impl `0x100358ed0`) | `0x100363dd0` (thunk -> impl `0x1003677a0`) | 35 / 45 | 32 | width only |
| `netnode_hashset` | `0x100356680` | `0x1003641b0` | 11 / 11 | 6 | width only |
| `get_segm_qty` | `0x100081a00` | `0x100084510` | 14 / 14 | 4 | width only |
| `set_segm_name` | `0x100204dd0` | `0x10020efc0` | 130 / 129 | 81 | width only |
| `set_selector` | `0x100081dc0` | `0x100084950` | 24 / 24 | 6 | width only |

None of the eight shows a logic difference: every ida.dll-only line is an 8-byte
EA/node/pointer-sized value, a larger struct offset, a wider BADADDR/-1 constant, or a
runtime width dispatch that the 32-bit build compiles away because `node_t` and altval
values are always 4 bytes there. Running total: 74 ida32.dll exports directly compared, and
still only `init_database` and `save_database` differ logically.

Recurring shifts re-confirmed: kernel-global slot `-0xc0` (`+0x6a8`/`+0x668` -> `+0x5e8`/`+0x5a8`),
netnode-tree name buffer `+0x35` -> `+0x2d` (`-8`), and `+0x443`/`+0x446`/`+0x442` ->
`+0x43b`/`+0x43e`/`+0x43a`.

## Per-function evidence

### netnode_rename (ida32 0x1003569a0, ida.dll 0x1003644e0) - 6 diff lines
- Tail-call wrapper in both: `FUN(*(undefined8 *)(lRam + 0x6a8), param_1, param_2, param_3, 0)`
  vs `FUN(*(undefined8 *)(lRam + 0x5e8), ...)` - kernel global `-0xc0`.
- `param_1` (the netnode handle/node number) `undefined8` vs `undefined4`.
- Instruction-count comment 1199 vs 1198.

### netnode_copy (ida32 0x100356420, ida.dll 0x100363f50) - 6 diff lines
- Same wrapper pattern: three node/index parameters `undefined8` vs `undefined4/undefined8`
  mix (`param_1..param_3`), kernel global `+0x6a8` -> `+0x5e8`.
- Instruction-count comment 1166 vs 1165.

### netnode_kill (ida32 0x100356760, ida.dll 0x100364290) - 96 diff lines
- `param_1` node handle `longlong *` vs `uint *`; `lVar2 = *param_1` (8-byte) vs
  `uVar1 = *param_1` (4-byte); sentinel `-1` vs `0xffffffff` (also at the final
  `*param_1 = -1` / `= 0xffffffff`).
- Name-blob handling: ida.dll tests `lStack_58 == 9` and copies `*(undefined8 *)pcVar6` +
  `cStack_48 = pcVar6[8]`; ida32 tests `lStack_58 == 5` and copies `*(undefined4 *)pcVar7` +
  `cStack_4c = pcVar7[4]` - node(8)+tag(1) vs node(4)+tag(1).
- Name-buffer length field `*(short *)(plVar1 + 0x35) = 9` vs `+0x2d = 5`; journal buffer
  `+0x446` vs `+0x43e`; length slot `+0x443` vs `+0x43b`; lookup key `+0x442` vs `+0x43a`.
- Node-number conversion: ida.dll calls a helper (`lVar7 = func(lVar2); plVar1[7] = lVar7`
  at `+0x38`); ida32 inlines the 32-bit byte swap
  (`*(uint *)(plVar2 + 6) = uVar1 >> 0x18 | ...`, at `+0x30`).
- Manager-object fields shifted: `+0x1764` vs `+0x1744` (`-0x20`), and the final compare
  `lVar2 == *(longlong *)(*plVar1 + 0x1710)` vs `uVar1 == *(uint *)(*plVar2 + 0x16f8)`
  (`-0x18`, 8- vs 4-byte value).
- Stack-local shifts (`lStack_38` -> `lStack_40`, `uStack_30` -> `uStack_38`) and one
  instruction fewer (1185 vs 1184).

### netnode_altval (ida32 0x1003562a0 -> impl 0x100358ed0, ida.dll 0x100363dd0 -> impl 0x1003677a0) - 32 diff lines
- Both entries are tail-jump thunks (ida32 `0x1003562a0`: `MOV R9D,R8D; MOV R8D,EDX;
  MOV EDX,ECX; MOV RCX,[kernel]; JMP 0x100358ed0`; ida.dll `0x100363dd0` -> `0x1003677a0`).
- Parameters: `netnode_altval(longlong, undefined8, uint)` vs `(int, undefined4, uint)`;
  kernel global `+0x6a8` -> `+0x5e8`; name buffer `+0x35` -> `+0x2d`.
- Value read: ida.dll branches on `*(byte *)(node + 0x1760) & 2` and reads either 8 bytes
  (`*(ulonglong *)(lVar3 + 2)`) or 4 bytes (`*(uint *)(lVar3 + 2)`); ida32 always reads
  `*(uint *)(lVar3 + 2)` - the altval value is a `size_t`, always 4 bytes in the 32-bit
  build, so the 8-byte branch does not exist. The "not found" result `-(ulonglong)(...)`
  vs `(ulonglong)-(uint)(...)` and the callback argument `uVar4 - 1` vs
  `*(uint *)(lVar3 + 2) - 1` are the same truncation.
- Examined non-obvious hunk (asm): ida.dll's implementation does
  `MOV RDI,[RSI+8]; TEST; JNZ; MOV RDI,[RSI]` before the name lookup (a node-cache
  select), and its prepare helper `0x100367aa0` tests `[RCX+8]` to choose a 4-byte-node
  fast path (name length 6) vs the generic path (length 0xa). The ida32 implementation
  (`0x100358ed0`) and prepare helper (`0x100359140`) have no `[+4]` test: node numbers
  are always 4 bytes, so the width dispatch is compiled out (ida32 prepare unconditionally
  writes length 6 and `BSWAP ESI`). This is a width specialization, not a whole-code-path
  difference; 10 decompiled lines fewer in ida32 (45 vs 35).

### netnode_hashset (ida32 0x100356680, ida.dll 0x1003641b0) - 6 diff lines
- Wrapper: `FUN(*(undefined8 *)(lRam + 0x6a8), ...)` vs `+0x5e8`; node handle
  `undefined8` vs `undefined4`; instruction-count comment 1179 vs 1178.

### get_segm_qty (ida32 0x100081a00, ida.dll 0x100084510) - 4 diff lines
- `lVar1 = *(longlong *)(*(longlong *)(lRam + 0x668) + 0x558)` vs kernel global `+0x5a8`
  and container field `+0x508` (`-0x50`). Same test and return.
- Instruction-count comment 774 vs 773.

### set_segm_name (ida32 0x100204dd0, ida.dll 0x10020efc0) - 81 diff lines
- `param_1` segment record `undefined8 *` vs `undefined4 *`; kernel global `+0x668` vs
  `+0x5a8`.
- Middle block has identical logic with different decompiler variable scheduling: both
  compute `x = lStack_38 ? puStack_40 : &UNK` and `y = lStack_50 ? puStack_58 : &UNK`
  and call the comparator on the two; only the naming/order of the temporaries differs
  (`puVar9,puVar10` vs `puVar10,puVar11` in reversed assignment order).
- `param_1[2] = (longlong)iVar5` vs `param_1[2] = uVar6` and
  `FUN(*puVar2, *param_1, (int)param_1[2])` vs `FUN(*puVar2, *param_1, param_1[2])` - the
  64-bit build casts the int-typed field, the 32-bit build needs no cast (pointer field is
  4 bytes).
- Return-local rename (`uVar8` vs `uVar9`), `goto` target address, one extra decompiled
  line in ida32 (130 vs 129), instruction-count comment 1680 vs 1679.

### set_selector (ida32 0x100081dc0, ida.dll 0x100084950) - 6 diff lines
- `param_1`/`param_2` `longlong` vs `int` (selector index and its value).
- `uVar1 = *(undefined8 *)(**(longlong **)(lRam + 0x668) + 0x6c0)` vs global `+0x5a8`
  and container field `+0x600` - both `-0xc0`.
- Instruction-count comment 1684 vs 1683.
