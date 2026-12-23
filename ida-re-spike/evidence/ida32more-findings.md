# ida32more: 64-bit vs 32-bit comparison of four ida32.dll exports

Worker: ida32more. Scope: `netnode_lower_bound`, `netnode_start`, `netnode_next`,
`netnode_blobsize` only (the next four unexamined entries of `ida32-ranking.md` after the
ida32core / ida32next / ida32next2 rounds).

## Method

1. `ida32.dll` (IDA Professional 9.3, `C:\Program Files\IDA Professional 9.3\ida32.dll`)
   imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32more\ida32more` with `-noanalysis` (Ghidra PE loader,
   x86:LE:64:default:windows).
2. One `-process` run with `DecompileSelected.java` decompiled all four exports by name:
   - `netnode_lower_bound` @ `0x100356780`
   - `netnode_start` @ `0x100356a30`
   - `netnode_next` @ `0x1003567d0`
   - `netnode_blobsize` @ `0x100356330`
3. Each was diffed against the ida.dll evidence in `ida-re\evidence\dll-decomp`
   (`dll_netnode_lower_bound_1003642b0.c`, `dll_netnode_start_100364570.c`,
   `dll_netnode_next_100364300.c`, `dll_netnode_blobsize_100363e60.c`) after normalizing with
   `zerg-work\ida32more\normalize_diff.py` - the exact same rules as ida32core:
   - `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
     `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> `ADDR` placeholders;
   - the 3-line file header (`// requested`, `// resolved`) is dropped.
   "Diff lines" = +/- lines in the unified diff of the normalized files, excluding headers.
4. Raw ground truth for the export entries was read with a range disassembler
   (`DumpRange.java`) in the same private project.

All four exports are tiny argument-shuffling thunks that load the netnode kernel object from
`[0x101fc2c48] + 0x5e8` and `JMP` to a shared implementation, and the decompiled body that is
compared is that implementation (the decompiler followed the jump):

| export | export entry | implementation jumped to |
|---|---|---|
| `netnode_lower_bound` | `0x100356780` | `0x10035db10` |
| `netnode_start` | `0x100356a30` | `0x1003617e0` |
| `netnode_next` | `0x1003567d0` | `0x1003616e0` |
| `netnode_blobsize` | `0x100356330` | `0x10035f240` |

## Summary

| export | ida32 address | ida.dll address | normalized-equal | diff lines | any difference NOT just 32-bit address sizing? |
|---|---|---|---|---|---|
| `netnode_lower_bound` | `0x100356780` (thunk) -> `0x10035db10` | `0x1003642b0` | no | 129 | no |
| `netnode_start` | `0x100356a30` (thunk) -> `0x1003617e0` | `0x100364570` | no | 83 | no |
| `netnode_next` | `0x1003567d0` (thunk) -> `0x1003616e0` | `0x100364300` | no | 85 | no |
| `netnode_blobsize` | `0x100356330` (thunk) -> `0x10035f240` | `0x100363e60` | no | 110 | no |

No pair is textually equal after address normalization. Every ida.dll-only line is the 8-byte
key/value variant of the netnode record code (or the runtime-width bookkeeping it needs), and
every ida32-only line is the 4-byte variant that also exists in ida.dll. No control-flow or
data-flow difference was found beyond that width/mode collapse.

## netnode_lower_bound (ida32 0x100356780 -> 0x10035db10, ida.dll 0x1003642b0) - not equal, 129 diff lines

- **4-byte vs 8-byte node number and result:** `uint netnode_lower_bound(uint,int,uint)` in
  ida32 vs `ulonglong netnode_lower_bound(longlong,longlong,uint)` in ida.dll; early exit
  `0xffffffff` vs `0xffffffffffffffff` (`BADADDR`), `nodeidx_t`/`ea_t` are 32-bit in ida32.
- **Kernel global field** `+0x5e8` (ida32) vs `+0x6a8` (ida.dll): the same `-0xc0` shrink the
  previous ida32 workers found.
- **Key buffer layout in the netnode kernel object:** u16 key length at `+0x2d` vs `+0x35`,
  byte-swapped node number at `+0x30` (4 bytes, inline `bswap` expression) vs `+0x38`
  (8 bytes via a bswap64 helper call), tag byte at `+0x34` vs `+0x40`. Key length written is
  6 vs 10 (= 2 + key size).
- **ida.dll carries both address-size modes at runtime, ida32 only the 4-byte one:**
  - the 10-byte key setup is guarded by `if (plVar2[1] == 0)` in ida.dll and the 6-byte setup
    is its `else` branch; ida32 has the 6-byte setup unconditionally;
  - the btree handle is `plVar2[1]` when non-null else `*plVar2` in ida.dll, while ida32 uses
    `*puVar1`;
  - record parsing checks the record length against `key_size*2+2` dynamically
    (`bVar1 = *(byte *)(btree + 0x16f9)`) and branches on `(*(byte *)(btree + 0x1760) & 2)`
    to read 8- or 4-byte node/value in ida.dll; ida32 folds both to the 4-byte variant
    (length == 10 = 2+4+4, 4-byte reads with `bswap32`).
  - the `+0x1760 & 2` flag is the idb address-size mode, not a data flag: the same test in
    `dll_netnode_altval_100363dd0.c` (evidence) selects an 8-byte vs 4-byte value read.
- 4 of the 129 lines are only global-address layout (`pcRam...101fe5b28` vs `pcRam...101fcac38`
  - the same callback slot at a different .data address).
- No non-width difference.

## netnode_start (ida32 0x100356a30 -> 0x1003617e0, ida.dll 0x100364570) - not equal, 83 diff lines

- **Output parameter width:** `ulonglong netnode_start(uint *param_1)` vs
  `undefined8 netnode_start(ulonglong *param_1)` - the returned node number is 4 vs 8 bytes.
- Same dual-mode collapse as above: ida.dll sets up a 10-byte key (8-byte bswapped node) when
  `plVar2[1] == 0` and a 6-byte key otherwise, selects the btree as `plVar2[1]` or `*plVar2`,
  and reads the record as 8 or 4 bytes depending on `btree+0x1760 & 2`; ida32 contains only
  the 6-byte setup, the `*puVar1` handle and the 4-byte read.
- Same kernel-object shift (`+0x6a8` -> `+0x5e8`) and key-buffer offsets (`+0x35`/`+0x3c` vs
  `+0x2d`/`+0x34`).
- The tail differences (`return 1` vs `return CONCAT71((uint7)(uint3)(uVar2 >> 8),1)` and
  `return 0` vs `return uVar4 & 0xffffffffffffff00`) are decompiler renderings of the same
  boolean: on that path `uVar4` is 0 or 1, so the masked value is 0 exactly when ida.dll
  returns 0.
- No non-width difference.

## netnode_next (ida32 0x1003567d0 -> 0x1003616e0, ida.dll 0x100364300) - not equal, 85 diff lines

- Same signature width difference (`uint *` vs `ulonglong *` output node number).
- Same dual-mode collapse: ida.dll has the `plVar1[1] == 0` 10-byte setup with an 8-byte value
  slot at `+0x41`, the `*plVar1`/`plVar1[1]` btree selection and the `+0x1760 & 2` 8/4-byte
  read; ida32 has the 6-byte setup with a 4-byte value slot at `+0x35` and the 4-byte read.
- **Overflow check / abort only in ida.dll's runtime-width path:** ida.dll tests the u16 key
  length after `+8` and calls `abort()`/`swi(3)` on overflow; this check is absent from ida32.
  It is a consequence of the width: ida.dll's length arithmetic is on runtime sizes and a
  bswap64 helper call sits between the store and the re-read (so the compiler must re-read),
  while ida32's sizes are compile-time constants (2+4+4) and the `bswap` is inlined, so the
  check is provably false and folds away.
- The tail `return 0` vs `return uVar3 & 0xffffffffffffff00` is a return-type rendering artifact,
  not a value difference: the function returns a 1-byte boolean (see the found path, printed as
  `CONCAT71(...,1)`), and the masked expression is the decompiler showing the upper bits of the
  last call result with `AL = 0` - i.e. `false`, the same as ida.dll's `return 0`.
- No non-width difference.

## netnode_blobsize (ida32 0x100356330 -> 0x10035f240, ida.dll 0x100363e60) - not equal, 110 diff lines

- **Signature width:** `longlong netnode_blobsize(uint,uint,uint)` vs
  `longlong netnode_blobsize(longlong,ulonglong,uint)` (`nodeidx_t`/`ea_t` 32-bit).
- Same dual-mode collapse: ida.dll duplicates the key setup for the two modes (10-byte key +
  8-byte or 1-byte value, or 6-byte key + 4-byte or 1-byte value, each with the u16-overflow
  abort check); ida32 has one merged 4-byte path with the lengths constant-folded
  (10 = 6+4, 7 = 6+1) and no abort check (same constant-folding reason as `netnode_next`).
- **Callback width:** ida.dll calls `(*pcRam...)(param_2 & 0xffffffff)` and zero-extends the
  result into `param_2`; ida32 calls `(*pcRam...)(param_2)` directly (already 32-bit).
- Kernel object `+0x5e8` vs `+0x6a8`; key-buffer offsets `+0x2d`/`+0x34`/`+0x35` vs
  `+0x35`/`+0x3c`/`+0x3d`/`+0x41`.
- Record traversal and blob-size accumulation (`*puVar2 + 2 + puVar2`, summing the u16 sizes)
  are identical in both.
- No non-width difference.

## Cross-export note

These four netnode exports show the same pattern again: the ida.dll build supports both idb
address sizes at runtime, so its netnode code contains an 8-byte mode and a 4-byte mode,
selected by `plVar[1]` and by the `btree+0x1760 & 2` flag. The 32-bit-only ida32 build contains
just the 4-byte mode, so the mode branches, the 64-bit bswap helper, the runtime length checks
and the 8-byte netnode fields all disappear. The `+0x6a8`/`+0x5e8` (`-0xc0`) kernel-object shift
matches ida32core, ida32next and ida32next2 exactly.

[done] four exports compared; all differences are 32-bit address sizing / dual-mode support compiled out, no behavior difference
