# ida32-w26: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w26` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w26\proj\ida32w26` (one import each of
`ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap `MAXMEM=8G`, JDK 25), decompiled by export name
with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w26\decomp32\` and
`decomp64\`, normalized and diffed with `zerg-work\ida32-w26\scripts\normalize_diff_w26.py` (same
rules as ida32-w22..w25: image addresses, `FUN_*`/`func_0x*`/`thunk_*`, globals, `UNK_/DAT_/PTR_`,
labels and temporaries replaced; numbers, hex struct offsets and C types kept). Full normalized
diff: `zerg-work\ida32-w26\diff-all.txt`.
Provenance: every fresh `ida.dll` decompile is **body-identical** to the recorded
`dll-decomp\dll_<name>_<addr>.c` evidence file (byte comparison after dropping the 3-line header).

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set (`zerg-work\ida32-w25\already_compared.txt`, 256 names
  inherited from the 34 prior rounds) - also zero mentions in the `ida32*findings*.md` corpus and
  in the ida32 section of the report;
- its `ida.dll` twin has an exact-name decompile evidence file `dll_<name>_<addr>.c` in
  `ida-re\evidence\dll-decomp`.

Chosen as remaining core engine surface: netnode manager state and storage
(`netnode_inited`, `netnode_altshift`, `netnode_qvalstr`), EA/segment arithmetic
(`segm_adjust_ea`, `segm_adjust_diff`), pattern parsing (`parse_binpat_str`) and two analysis
consumers (`create_switch_table`, `func_does_return`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `create_switch_table` | `0x10013ac80` | `0x1001481f0` | 88 | WIDTH-ONLY |
| `func_does_return` | `0x100218580` | `0x1002234d0` | 24 | WIDTH-ONLY |
| `netnode_altshift` | `0x100356260` | `0x100363d90` | 4 | WIDTH-ONLY |
| `netnode_inited` | `0x100358e70` | `0x100367740` | 2 | WIDTH-ONLY |
| `netnode_qvalstr` | `0x100356980` | `0x1003644c0` | 32 | WIDTH-ONLY (32-bit specialization) |
| `parse_binpat_str` | `0x1001e47d0` | `0x1001edf20` | 4 | WIDTH-ONLY |
| `segm_adjust_diff` | `0x100081c80` | `0x100084790` | 14 | WIDTH-ONLY (64-bit truncation compiled out) |
| `segm_adjust_ea` | `0x100081c80` (same stub as `segm_adjust_diff`) | `0x1000847d0` | 13 | WIDTH-ONLY (64-bit truncation compiled out) |

**Total 181 normalized diff lines, 0 logic differences.** Running total: 237 ida32.dll exports
directly compared (229 + these 8); the logic-differing set is unchanged at five
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`).

## Per-pair notes

### create_switch_table - 88 diff lines
The largest pair, but every hunk is a width/struct consequence:
- `switch_info_t` field offsets in `param_2` shift monotonically with the index because EA fields
  widen 4 -> 8 bytes: `param_2[2]` (0x8) -> `param_2+2` (0x8) shift 0; `[3]` (0xc) -> `+4`
  (0x10) shift +4; `[4]` (0x10) -> `+6` (0x18) shift +8; `[5]` (0x14) -> `+8` (0x20) shift +0xc;
  `[6]` (0x18) -> `[10]` (0x28) shift +0x10. Exactly one 4-byte widening per intervening field.
- `param_1` is `uint` vs `ulonglong` (ea_t), BADADDR `0xffffffff` vs `-1`.
- Kernel shifts `+0x5a8` vs `+0x668`, and the db-address-size field `+8` vs `+0x18` inside the
  kernel struct (the same field as F34's 8-bit-address check).
- Decompiler structuring: the element size is kept in a stack local `iStackX_20` in ida64 but in
  `iVar8` in ida32; `uVar5` still holds `uVar1` at the `200 <` check in both (the ida32 `uVar6 =
  uVar1*4` assignment writes a different variable).
- The `CONCAT44(high,0xffffffff)` vs `0xffffffffffffffff` argument was checked against the callee:
  `FUN_100066760`'s 5th parameter is `uint param_5` in ida32 (`FUN_100068080`'s is `ulonglong` in
  ida.dll), so only the low 32 bits are consumed and the high half is dead. Artifact, not logic.

### func_does_return - 24 diff lines
Width-only: `undefined4` vs `undefined8` EA parameter; kernel `+0x5a8`/`+0x668`; tree
`+0x570`/`+0x630`; netnode request tag `+0xa7`/`+0xb1`; func_t element fields `+8`/`+0x10`,
`+0x10`/`+0x18` and the recursion counter `+0x2c`/`+0x34`.

### netnode_altshift - 4 diff lines
Parameter widths (`undefined4` x4 vs `undefined8` x4) and the netnode-manager kernel slot
`+0x5e8` vs `+0x6a8`. One-call wrapper in both.

### netnode_inited - 2 diff lines
Only the netnode-manager kernel slot `+0x5e8` vs `+0x6a8`; both test "engine ready && manager
tree non-null".

### netnode_qvalstr - 32 diff lines
ida.dll has the two-mode node-number dispatch (F340/F341 pattern): `if (plVar1[1] == 0)` writes an
8-byte key (length 10) via the out-of-line 64-bit bswap `func_0x1003b3bd0`, else a 4-byte key
(length 6) with inline bswap32. ida32 contains only the 4-byte specialization: length 6, inline
bswap32, tag 0x56. Request-buffer offsets are the known +8 shift (`+0x2d`/`+0x34`/`puVar1+6` vs
`+0x35`/`+0x3c`/`plVar1+7`). The `FUN(*puVar1)` vs `FUN(plVar1[1] ?: *plVar1)` argument difference
is the same argument-recovery artifact documented for `netnode_next` in `ida32-verdicts-findings.md`
(the callee is rendered with inconsistent argument counts in both builds).

### parse_binpat_str - 4 diff lines
Two parameter widths (`undefined4` vs `undefined8`) and the kernel slot `+0x5a8` vs `+0x668`.
One-call wrapper in both.

### segm_adjust_diff / segm_adjust_ea - 14 / 13 diff lines
In ida.dll these are two distinct functions that truncate an EA to 32 bits when the database
address size (`db_info+0x18->+0x18 != 8`) or segment bitness (`+0x2b` == 0/1) is 32-bit, and
`segm_adjust_ea` additionally masks with `max_ea` for `param_1 == 0`. In ida32 the address size is
already 32-bit, so `(int)param_2 == param_2` and `max_ea & param_2 == param_2`: the whole body
collapses to `return param_2;` and both export names resolve to the one 2-line stub at
`0x100081c80` (ida.dll has them at separate addresses). Same class as the 64-bit-only guards
compiled out elsewhere.

## Evidence

- Decompilations: `zerg-work\ida32-w26\decomp32\`, `zerg-work\ida32-w26\decomp64\`
- Normalized diff: `zerg-work\ida32-w26\diff-all.txt` (per-pair headers with addresses)
- Ghidra logs: `zerg-work\ida32-w26\logs\import-ida32.log`, `import-ida64.log`, `decomp32.log`,
  `decomp64.log`, `help32.log`, `help64.log`
- Callee check for the `CONCAT44` hunk: `help32\dll_0x100066760_100066760.c` (`uint param_5`) vs
  `help64\dll_0x100068080_100068080.c` (`ulonglong param_5`)
- Provenance: fresh ida.dll decompiles body-identical to
  `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c` for all eight exports.

[done] eight ida32.dll exports compared against ida.dll twins (create_switch_table, func_does_return, netnode_altshift, netnode_inited, netnode_qvalstr, parse_binpat_str, segm_adjust_diff, segm_adjust_ea): all WIDTH-ONLY, 181 diff lines, 0 logic differences; evidence in ida32-w26-findings.md
