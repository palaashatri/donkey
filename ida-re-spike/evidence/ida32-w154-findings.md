# ida32-w154: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w154` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was analyzed or modified; the shared Ghidra projects
(`ida-re/ghidra-dll-project`, `ida-re/ghidra-project`), the report and the board were not touched.

## Selection

Each of the eight was verified (`work/select.py`):

- present in both `ida-re\evidence\ida32-dll-exports.txt` and `ida-dll-exports.txt`;
- **not** in the already-compared set rebuilt from all 160 `ida32*.md` evidence files present at
  pick time - every `ida32-w14*` and `ida32-w15*` findings file included (read first) -, the 196
  ida32-mentioning `F` blocks of the report, and `swarm-board.md`: a word-boundary grep over
  that corpus returns **0 hits** for all eight;
- not in the seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
  `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`);
- not decompiled by any concurrent `ida32-w14x/w15x` workspace (their `decomp32/decomp64` file
  names; includes the then-finishing `ida32-w147`);
- exactly one `ida.dll` decompile evidence file exists in `ida-re\evidence\dll-decomp`.

The eight picks are the sorted head of the 340 survivors (`work/survivors.json`, `work/picks.json`).
Address check: each `ida32.dll` address below has ZERO occurrences in all `ida32*.md` evidence
files, the report and the board.

## Method

- `ida32.dll` and `ida.dll` imported once each into the private Ghidra 12.2 project
  `zerg-work\ida32-w154\proj` (`ida32w154`) with `-noanalysis`, 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
- One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
  decompiled the same eight names by export name into `decomp32\` and `decomp64\`. All 16
  resolved; no decompile failed.
- Normalized unified diff (`scripts\normalize_diff.py`, same rules as the earlier ida32 rounds):
  image addresses (`0x1........`), `FUN_*`/`func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals,
  `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/`LAB_*` labels and
  `local_/in_stack_/extraout_` stack temporaries are normalized; numbers, hex struct offsets and
  C types are deliberately kept, so width/layout differences stay visible. The 3-line request
  header is dropped. Full diffs: `zerg-work\ida32-w154\diff-report.txt`.
- Provenance: all eight `ida.dll` decompiles match the recorded `dll-decomp` evidence files.
  Six are textually identical; `del_item_color` and `del_source_linnum` differ only in callee
  naming (`clr_abits` in the evidence run vs `func_0x00010007b9a0` in the fresh no-analysis
  project) - the address is the same.
- Non-trivial diffs (`del_mapping`, `del_source_linnum`, `del_str_type`) were re-checked in raw
  disassembly with `scripts\DumpRange.java` (`asm32\`, `asm64\`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `create_bytearray_linput` | `0x1003affa0` | `0x1003befc0` | 4 | IDENTICAL after address normalization (only two `_UNK_` global data addresses) |
| `del_debug_names` | `0x1000942b0` | `0x100097120` | 24 | WIDTH-ONLY (EA params `uint` vs `ulonglong`, sentinel `0xffffffff` vs `0xffffffffffffffff`, kernel `-0xc0`, pointer members `-8`, node key read 4 vs 8 bytes) |
| `del_idcv_attr` | `0x1003382b0` | `0x100345d20` | 0 | IDENTICAL after address normalization |
| `del_item_color` | `0x1001dd960` | `0x1001e6f10` | 4 | WIDTH-ONLY (EA param and local `undefined4` vs `undefined8`) |
| `del_mapping` | `0x10017e220` | `0x1001858c0` | 87 | WIDTH-ONLY (kernel `-0xc0`, pointer/layout shifts; the 64-bit-only max_ea/mask clamp block is dead code in the 32-bit build - see below) |
| `del_qatexit` | `0x1003a0220` | `0x1003af070` | 0 | IDENTICAL after address normalization |
| `del_source_linnum` | `0x1001dd9f0` | `0x1001e6fb0` | 51 | WIDTH-ONLY (EA param, netnode record fields 4 vs 8 bytes, inlined netnode helper differences - see below) |
| `del_str_type` | `0x100079770` | `0x10007bf80` | 21 | WIDTH-ONLY (kernel `-0xc0`; the 64->32 EA high-dword normalization branch exists only in ida.dll) |

Total 191 normalized diff lines. **No new logic difference.**

## Details

### del_idcv_attr, del_qatexit
After normalizing addresses and data symbols the decompiles are equal (51/51 and 31/31 lines).

### create_bytearray_linput
4 diff lines, all data-symbol addresses: `_UNK_1019c8610` vs `_UNK_1019afb20` (a callback
pointer read and called in both builds). Same control flow, same constants - no code difference.

### del_item_color
4 diff lines: `param_1` and the local result are `undefined8` vs `undefined4` (EA-sized). The
body `uVar1 = FUN(); clr_abits(param_1,0x40000); return ...` is 1:1.

### del_debug_names
24 diff lines, all width/layout: parameters `ulonglong` vs `uint`, the `0xffffffffffffffff` vs
`0xffffffff` empty-range sentinel, kernel context `+0x668` vs `+0x5a8` (`-0xc0`), the debug-name
containers at `+0x40`/`+0x50` vs `+0x38`/`+0x48` (pointer-sized members), the stack buffer name,
and the tree key compared as `ulonglong` (`plVar4[4]`) vs `*(uint *)(plVar4 + 4)`. Same
lower-bound/erase/iterate structure in both.

### del_mapping
87 diff lines (66-line ida64 vs 57-line ida32 body). Both exports are small stubs that
tail-jump into the real body (`ida.dll 0x1001858c0 -> JMP 0x1000f1800`, `ida32.dll
0x10017e220 -> JMP 0x1000ece70`); the decompiler followed the jump. After discarding the
24 `Removing unreachable block` warning comments the remaining diff is width/layout:

- EA parameter `undefined8` vs `undefined4`; kernel `+0x668` vs `+0x5a8`; mapping container
  `+0x7e0` vs `+0x770`; record pointer `+0x5e0` vs `+0x520`; sentinel and variable types
  (`ulonglong` vs `uint`, `0xffffffffffffffff` vs `0xffffffff`).

One block exists only in ida.dll:

```c
if ((((uVar7 & 2) == 0) && (uVar9 != 0xffffffffffffffff)) &&
   (lVar1 = plVar3[3], uVar9 <= *(ulonglong *)(lVar1 + 0x10))) {
  uVar7 = 0x100000000;                       // max_ea
  if (*(int *)(lVar1 + 0x18) == 8) {         // inf field width
    uVar7 = 0xffffffffffffffff;
  }
  if (uVar7 < uVar8) { uVar8 = uVar7; }
```

In ida32.dll the condition is just `((flags & 2) == 0) && (uVar7 != 0xffffffff)` and the clamp
is absent. All three sub-checks are no-ops when EAs are 32-bit: the mask bound is always
satisfied (`uVar9` is `uint`), the inf field width can never be 8, and `max_ea` clamp against
0x100000000 cannot change a 32-bit value. This is compiler dead-code elimination of 64-bit-only
logic (same class as the max_ea mask compiled out in `get_word`/`get_forced_operand`), not a
behavior difference.

### del_source_linnum
51 diff lines (72-line ida64 vs 61-line ida32 body; both exports are direct bodies ending in a
tail-jump to their netnode-set helper, `ida.dll -> 0x100364590`, `ida32.dll -> 0x100356a50`,
which the decompiler inlined). Differences:

- EA parameter `undefined8` vs `undefined4`; `ea2node` result `longlong` vs `uint`; invalid-node
  sentinel `-1` vs `0xffffffff` and the returned mask `0xffffffffffffff00` vs `0`.
- Kernel struct member `+0x6a8` vs `+0x5e8` (`-0xc0`) and the journal flag at `+0x1764` vs
  `+0x1744` (layout shift).
- Netnode record (inlined helper): tag byte at `+0x35` vs `+0x2d`, node number stored as
  8 bytes at `+0x38` vs byte-swapped 4 bytes at `+0x30`, type byte at `+0x40` vs `+0x34`,
  payload 8 bytes at `+0x41` vs fixed dword `0x09000000` at `+0x35`.
- The 64-bit helper has `uVar6 = tag + 8; if ((uVar6 & 0xffff) != uVar6) { abort(); ... swi(3) }`
  - the 16-bit tag-length overflow check for the 8-byte EA payload. The 32-bit payload needs
  no addition, so the check and its trap path do not exist there.

All differences follow from the EA being 8 vs 4 bytes; no behavioral divergence beyond that.

### del_str_type
21 diff lines (25-line ida64 vs 20-line ida32). Kernel `+0x668` vs `+0x5a8`; parameter
`ulonglong` vs `int`; the stack slot holding the EA is 8 vs 4 bytes. ida.dll additionally
normalizes a 64-bit EA into the 32-bit space:

```c
if ((*(int *)(puVar1[3] + 0x18) == 4) &&
    ((iVar2 = (int)(param_1 >> 0x20), iVar2 == -1 || (iVar2 == 1)))) {
  param_1 = param_1 & *(ulonglong *)(puVar1[3] + 0x10);
}
```

Raw asm confirms the ida32 body only does `CMP ECX,-0x1 / JZ`, `ADD EBX,EAX` and the
`FUN(&stack, *puVar1, 0x10, 0x41)` call (`asm32\del_str_type.asm.txt`, 32 insns) - no high-dword
test - while the ida.dll export is a stub (`JMP 0x10006a220`) into a body that contains it.
The branch cannot trigger with 32-bit EAs; width-only (same class as `is_forced_operand`).

## Conclusion

Eight more `ida32.dll` exports compared: three are identical after address normalization
(`create_bytearray_linput`, `del_idcv_attr`, `del_qatexit`) and five are width/layout only
(`del_debug_names`, `del_item_color`, `del_mapping`, `del_source_linnum`, `del_str_type`;
191 normalized diff lines). No new logic difference: the logic-differing set stays at seven
exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).

## Evidence

Under `C:\Users\palaa\code\zerg-work\ida32-w154\`: `decomp32/*_ida32.dll.c`,
`decomp64/*_ida.dll.c`, `diff-report.txt`, `asm32/`, `asm64/`, `scripts/normalize_diff.py`,
`scripts/DumpRange.java`, `work/select.py`, `work/survivors.json`, `work/picks.json`,
`work/import.bat`, `work/decompile.bat`, `work/dumpasm.bat`, import/decompile/asm logs,
Ghidra project `proj/ida32w154`. ida.dll twins also exist as
`ida-re\evidence\dll-decomp\dll_<name>_<addr>.c`.
