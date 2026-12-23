# ida32-w49: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w49` (swarm worker under the coordinator). Own scope: comparison of eight
`ida32.dll` functions against their `ida.dll` twins; nothing else.
Private Ghidra 12.2 project `zerg-work\ida32-w49\proj\ida32w49` (ONE import each of `ida32.dll`
and `ida.dll`, `-noanalysis`, PeLoader, 8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25).

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- absent from the already-compared set: a whole-word search over every `ida32*-findings.md` and
  `ida-w*-findings.md` file returns no hit, and none appears in any `ida32 vs ida64` comparison
  F-entry of the report (the padded coverage lists mentioning the name are ida.dll analysis
  entries, not comparisons) - `derive_candidates*.py` / `verify_picks.py` in this workspace;
- its `ida.dll` twin has an exact-name decompile evidence file in `ida-re\evidence\dll-decomp`.

Selected: `netnode_altadjust2`, `set_module_data`, `get_str_type`, `qctime`,
`navstack_t_get_current`, `lochist_entry_t_serialize`, `set_auto_state`, `lochist_t_get`.

## Method

1. `analyzeHeadless.bat <proj> ida32w49 -import "C:\Program Files\IDA Professional 9.3\ida32.dll" -noanalysis`
   and the same for `ida.dll` (one import each).
2. One `-process -noanalysis -readOnly` run per DLL with `DecompileSelected.java` (scriptPath
   `ida-re\tools\ghidra-scripts`) into `decomp32\` and `decomp64\`.
3. `normalize.py` maps image addresses (`0x1xxxxxxxx`), long hex constants, `FUN/LAB/UNK/SUB/DAT/
   PTR/off/unk` symbols, `func_0x*` thunks, `[a-z]*Ram*` globals, `param_N`, decompiler temporaries,
   stack locals and `in_/unaff_/extraout_` registers to placeholders, strips comment/metadata
   blocks, collapses whitespace and drops empty lines. Numbers, small struct offsets and C types
   are kept so width/layout differences stay visible.
4. `diffall.py` runs the normalized unified diff; "diff lines" = +/- lines excluding headers.

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `netnode_altadjust2` | `0x100356220` | `0x100363d50` | 4 | WIDTH-ONLY (params `undefined4` -> `undefined8`; manager field `+0x5e8` -> `+0x6a8`, the known `-0xc0` shift) |
| `set_module_data` | `0x10009c440` | `0x10009f5d0` | 0 | IDENTICAL logic (only global/data addresses differ: db-context base, mutex, counter) |
| `get_str_type` | `0x10007a1f0` | `0x10007cae0` | 18 | WIDTH-ONLY (`ea_t` int -> ulonglong; kernel field `+0x5a8` -> `+0x668`; 64-bit `max_ea` mask branch compiled out in ida32, same pattern as w16's `get_32bit`) |
| `qctime` | `0x1003a0660` | `0x1003af4b0` | 0 | IDENTICAL |
| `navstack_t_get_current` | `0x1000fe2e0` | `0x100103fb0` | 6 | WIDTH-ONLY (out ptr `undefined4*` -> `undefined8*`, local width, kernel field `-0xc0` shift) |
| `lochist_entry_t_serialize` | `0x10002b230` | `0x10002b380` | 0 | IDENTICAL (both fold to the `_guard_check_icall` thunk; alias family at the address differs only by address/insn counts) |
| `set_auto_state` | `0x1000ed470` | `0x1000f2020` | 2 | WIDTH-ONLY/layout (kernel field `-0xc0` shift; object member offsets `+0x520` -> `+0x5e0`, `+0x50` -> `+0x70` follow the pointer-width layout) |
| `lochist_t_get` | `0x1000b4d90` | `0x1000b8570` | 0 | IDENTICAL (shared default stub `lochist_entry_t_deserialize` in both builds) |

No export shows a behaviour logic difference. 30 normalized diff lines total.
Running total if merged: 413 + 8 = 421 ida32.dll exports compared; the logic-differing set
remains six (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`).

## Per-function evidence

### netnode_altadjust2 (ida32 0x100356220, ida.dll 0x100363d50) - 4 diff lines
- Both: one-call wrapper `FUN_x(*(undefined8 *)(ctx + MANAGER), p1..p5)`.
- ida32 params are `undefined4` (32-bit node/index values), ida.dll `undefined8`; manager field
  `+0x5e8` vs `+0x6a8` is the established `-0xc0` kernel-global shift. No logic difference.
- Instruction count 1155 vs 1156.

### set_module_data (ida32 0x10009c440, ida.dll 0x10009f5d0) - 0 diff lines
- Both: null-argument check -> `interr(0xa62)`/`swi(3)`; lazy id allocation under a mutex
  (counter), vector grow via `qvector_reserve` on `ctx+0xa0/+0xa8/+0xb0`, duplicate-slot check ->
  `interr(0x71b)`/`swi(3)`.
- Only data addresses differ (context base `0x101fc2c48` vs `0x101fddb40`, mutex/counter pair).

### get_str_type (ida32 0x10007a1f0, ida.dll 0x10007cae0) - 18 diff lines
- Both: get db object, `FUN_x(*VAR, 0x1d)`, add segment delta to the EA, build a 4-byte stack key,
  call `FUN_x(key, *VAR, 0x10, out, 4, 0x41)`, return `-1` on failure else `value - 1`.
- ida.dll adds the 64-bit-only `max_ea` masking branch (`db address size == 4` and high dword
  `-1`/`1` -> `P &= max_ea`); with a 32-bit `ea_t` the mask is a no-op and folded away in ida32.
  Parameter and stack slot are `int`/`undefined4` in ida32 vs `ulonglong` in ida.dll.
- Instruction count 797 vs 798.

### qctime (ida32 0x1003a0660, ida.dll 0x1003af4b0) - 0 diff lines
- Both: `_ctime64_s(P, P, &local)` wrapper. Instruction count 1346 vs 1347.

### navstack_t_get_current (ida32 0x1000fe2e0, ida.dll 0x100103fb0) - 6 diff lines
- Both: read `*P`, then the db-context global, then initialise two locals and return a byte.
- Out parameter `undefined4 *` vs `undefined8 *`, one local `undefined4` vs `undefined8`, kernel
  field `+0x5a8` vs `+0x668` (`-0xc0` shift). Instruction count 1140 vs 1141.

### lochist_entry_t_serialize (ida32 0x10002b230, ida.dll 0x10002b380) - 0 diff lines
- Both resolve to the ICF-folded `_guard_check_icall` thunk (`return;` after the metadata comment).
  The alias lists at the two addresses name the same family (`lochist_entry_t_serialize`,
  `lochist_t_clear/deregister_live/jump/register_live/save/set`, `simpleline_place_t__leave`,
  `tiplace_t__leave`, ...) with only address/instruction-count values differing.
- Instruction count 90 vs 90.

### set_auto_state (ida32 0x1000ed470, ida.dll 0x1000f2020) - 2 diff lines
- Both: fetch a state pointer from the db-context kernel object and write the new state through
  it (`*VAR = ...`), then a local array receives the parameter.
- Global field `+0x5a8` vs `+0x668` (`-0xc0`), object member `+0x520` vs `+0x5e0` and sub-field
  `+0x50` vs `+0x70` - pointer-width layout shifts, no logic difference. Instruction count
  1605 vs 1606.

### lochist_t_get (ida32 0x1000b4d90, ida.dll 0x1000b8570) - 0 diff lines
- Both resolve to the shared default stub exported under `lochist_entry_t_deserialize` (body
  `return 0;`), with the same alias family (`lochist_t_back/fwd/get/init/seek`,
  `simpleline_place_t__rebase`, `tiplace_t__rebase`) at one address per build.
- Instruction count 1077 vs 1078.

## Provenance

- All eight fresh `ida.dll` decompilations are body-identical (after the 3-line header) to the
  stored `dll-decomp` evidence files: 8/8 `identical-body`.
- All eight ida32.dll decompilations resolved by export name in the private project
  (`OK <name> -> <name or folded alias> @ <addr>` for 8/8); the folded aliases are
  `lochist_entry_t_serialize` (= `_guard_check_icall`) and `lochist_t_get`
  (= `lochist_entry_t_deserialize`), both in BOTH builds.
- Instruction-count metadata differs by exactly one (ida32 one less) in seven pairs;
  `lochist_entry_t_serialize` is 90 vs 90.

## Artifacts

- Project: `zerg-work/ida32-w49/proj/ida32w49` (private).
- Decompiles: `zerg-work/ida32-w49/decomp32/`, `decomp64/`.
- Selection: `derive_candidates.py`, `derive_candidates2.py`, `derive_candidates3.py`,
  `derive_candidates4.py`, `verify_picks.py`.
- Diff driver: `normalize.py` + `diffall.py`; per-export diffs `diff_<export>.txt`.
