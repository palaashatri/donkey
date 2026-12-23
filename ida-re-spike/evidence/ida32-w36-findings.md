# ida32-w36: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w36\proj` (`ida32w36`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`),
decompiled by name with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual
addresses (image base `0x100000000` for both builds).

## Selection check

Pool: `ida32-dll-exports.txt` (1,896 exports), restricted to names with an ida.dll twin evidence
file `dll_<name>_<addr>.c` in `dll-decomp\` (1,880 names). Each of the eight was then checked
against the already-compared set (all `ida32*-findings.md` files plus every report F-entry that
mentions ida32, whole-word matched; the coordinator-only ida32 rounds such as F385 are covered by
the report rule): **0 hits for each**. Names chosen (core database/analysis/state surface):
`get_original_byte`, `get_original_word`, `set_ida_state`, `get_next_dref_from`,
`get_next_fcref_to`, `auto_make_step`, `set_compiler`, `get_tryblks`.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `get_original_byte` | `0x1001dde00` | `0x1001e7460` | 14 | width-only | `dll_get_original_byte_1001e7460.c` (body-identical) |
| `get_original_word` | `0x1001dded0` | `0x1001e7540` | 6 | width-only (max_ea mask compiled out) | `dll_get_original_word_1001e7540.c` (body-identical) |
| `set_ida_state` | `0x1000ed4c0` | `0x1000f2070` | 6 | width-only | `dll_set_ida_state_1000f2070.c` (body-identical) |
| `get_next_dref_from` | `0x1000abff0` | `0x1000af4a0` | 32 | width-only | `dll_get_next_dref_from_1000af4a0.c` (body-identical) |
| `get_next_fcref_to` | `0x1000b1d10` | `0x1000b5020` | 10 | width-only | `dll_get_next_fcref_to_1000b5020.c` (body-identical) |
| `auto_make_step` | `0x1000ece50` | `0x1000f17e0` | 55 | width-only | `dll_auto_make_step_1000f17e0.c` (two callee-name lines) |
| `set_compiler` | `0x100266050` | `0x100271be0` | 52 | width-only (64-bit-only branch compiled out) | `dll_set_compiler_100271be0.c` (four callee-name lines) |
| `get_tryblks` | `0x1002a0510` | `0x1002accc0` | 46 | width-only | `dll_get_tryblks_1002accc0.c` (body-identical) |

Total: 221 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 309 + 8 = 317.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), RAM references
collapsed, `FUN_*`/`func_0x*`/`UNK_*`/`DAT_*`/`LAB_*`/labels collapsed, `xVarN`/`param_N`/stack
locals renamed, comments and `//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w36\diff-all.txt`; script `zerg-work\ida32-w36\normdiff.ps1`.

- **get_original_byte** (14): return `ulonglong` vs `undefined8`, EA parameter `undefined4` vs
  `undefined8`; kernel slot `+0x5a8` vs `+0x668` (the recurring -0xc0 shift). The object field is
  `puVar1 + 0xe6` vs `+0xf1` (qword index -> byte offsets 0x730 vs 0x788, a +0x58 layout shift of
  the same pointer-bearing db object); the same helper is called with the same constants
  (`0x1050`, `0x41`). The ida32 else-branch stores the helper's uint result through
  `uStackX_8 = (ulonglong)uVar4` where ida64 stores the helper's 8-byte return directly - return
  truncation, same call.
- **get_original_word** (6): EA parameter `int` vs `longlong`; kernel shift; second read is
  `FUN(VAR,PARAM + 1)` in ida32 vs
  `FUN(VAR,*(ulonglong *)(VAR[3] + 0x10) & PARAM + 1U)` in ida64. `VAR[3]+0x10` is the `max_ea`
  mask: in the 32-bit build `param_1 + 1` is already a 32-bit value so the mask is redundant and
  compiled out, while in the 64-bit build it truncates the 64-bit sum. The same mask-compiled-out
  pattern was adjudicated WIDTH-ONLY for `get_original_dword` and `get_wide_word` in F439.
- **set_ida_state** (6): kernel shift `+0x520` vs `+0x5e0`; the inner object field is `+0x10` vs
  `+0x18` (one 8-byte pointer). Same store of `PARAM` and same return of the old value.
- **get_next_dref_from** (32): EA parameters `uint` vs `ulonglong`; kernel shift; the xref-iterator
  object carries a uniform +0x58 layout shift (`+0x6d9` vs `+0x731`, `VAR[0xb8]` vs `VAR[0xc3]`);
  tree-node key fields read as 32-bit (`+0x1c`, `+4`) vs 64-bit (`VAR[4]`, `VAR[5]`); stack cursor
  `undefined4[2]` vs one qword. Same descent, same comparisons (`<`, `<=`), same `-1` sentinel and
  same cache-byte write.
- **get_next_fcref_to** (10): EA parameter/return `undefined4`/`int` vs `undefined8`/`longlong`;
  kernel shift; cached byte `+0x6d8` vs `+0x730` (the same +0x58 object shift); stack EA slot 4 vs
  8 bytes. Same iterator call and same cache update.
- **auto_make_step** (55): kernel shift `+0x520` vs `+0x5e0`; inf fields `+0x54`/`+0x58`/`+0x41`/
  `+0x3c` vs `+0x74`/`+0x78`/`+0x5d`/`+0x58`; 32-bit counter kept in a 4-byte stack array vs an
  8-byte slot (`CONCAT44` artifact of incrementing the low half); node number `0xffffffff` vs
  `0xffffffffffffffff`; the loop bound is `0xe` in both; same `netnode_check`/`netnode_inited`/
  `reg_int_op` sequence and same `0x3fff` flag masking.
- **set_compiler** (52): db_info fields uniformly shifted by 0xa4 (`+0x2be`->`+0x362`,
  `+0x2c0`->`+0x364`, `+0x2c1`->`+0x365`, `+0x2bd`->`+0x361`, `+0x2c4/5`->`+0x368/9`, `700`->
  `0x360`); one sub-field shifted 0xa8 (`+0x2e4`->`+0x38c`), i.e. one more EA field widened between
  them. Structural extra in ida64: it first probes `FUN(*plVar3,3,4)` (64-bit mode) and only on
  failure runs the shared `FUN(*plVar3,3,2)` 32-bit path, with a 64-bit-only arm calling
  `FUN(*plVar3,0x39)` and setting `+0x367`; `FUN_1001da1c0(db_core,3,0x20)` is the documented
  32-bit-mode-flag query (F114), so the ida64 arm is address-size-gated code with no 32-bit
  counterpart - the same compiled-out 64-bit pattern adjudicated width-only in F433/F436/F500/
  F503. Every value stored on the shared path maps one-to-one (2/4 and flags 2/3).
- **get_tryblks** (46): EA types `uint` vs `ulonglong`; BADADDR `0xffffffff` vs
  `0xffffffffffffffff`; kernel shift `+0x650` vs `+0x710`; try-block record stride `0x60` vs
  `0x68` (one 8-byte EA per record) with per-record fields `+0x59`/`+0x5a` vs `+0x61`/`+0x62`;
  the element vector is 4-byte vs 8-byte (`*4 >> 2` vs `*8 >> 3`). Same binary search, same
  zeroing loop, same returns.

Provenance: my ida.dll decompilations match the stored `dll-decomp` evidence after normalization
(0 diff lines for six; auto_make_step 2 and set_compiler 8 lines, all resolved-vs-unresolved callee
names only - e.g. `netnode_exist` vs `FUN`, `get_merge_state`/`add_encoding`/
`get_default_encoding_idx`/`qfree` vs `FUN` - same call sites).

[done]
