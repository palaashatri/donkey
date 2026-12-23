# ida32-w67 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w67 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w67/ghidra` (`ida32w67`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w67/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w67/work/diffs/` (driver `work/diff_pairs.py`, results in
`work/diff-results.json`); thunk assembly cross-checks in `work/asm32.log` / `work/asm64.log`.
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project (same convention as the report).

Selection: verified against the already-compared record before choosing - each of the eight has
**zero whole-token mentions** in all 71 `ida32*findings.md` files and zero in every other
`*findings.md` file under `ida-re/evidence`, so it is outside the conservative 547-name compared
union; none is one of the seven known logic-differing exports (`init_database`, `save_database`,
`get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
`get_loader_name_from_dll`). Every chosen export exists in `ida32-dll-exports.txt` and has an
ida.dll evidence file in `dll-decomp`. Evidence-file note: `dll_get_entry_name_1002425b0.c` in
`dll-decomp` is actually an **ida32** decompile (kernel `+0x5a8`, `undefined4` ea parameter),
while the genuine ida.dll twin is `dll_get_entry_name_10024d820.c`; both match my fresh
decompiles exactly.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments,
`(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed
symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, ...) and `Stack`/`Var`
local-name suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second pass
unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift masks).

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| get_entry_name | 0x1002425b0 | 0x10024d820 | 8 | 8 | 6 | WIDTH-ONLY |
| del_dref | 0x1000abe80 | 0x1000af310 | 109 | 99 | 95 | WIDTH-ONLY |
| find_data | 0x1001e41e0 | 0x1001ed8e0 | 24 | 22 | 20 | WIDTH-ONLY |
| auto_get | 0x1000ecdc0 | 0x1000f1740 | 25 | 25 | 23 | WIDTH-ONLY |
| call_system | 0x1003aee30 | 0x1003bde50 | 10 | 10 | 10 | IDENTICAL (address-only) |
| reg_read_strlist | 0x1003b4340 | 0x1003c3360 | 6 | 2 | 2 | IDENTICAL |
| save_dirtree | 0x10032e9b0 | 0x10033c340 | 4 | 2 | 2 | IDENTICAL |
| bookmarks_t_mark | 0x1000fdd10 | 0x1001039e0 | 4 | 4 | 4 | WIDTH-ONLY |

Totals: 190 raw diff lines, 172 after address normalization, 162 after width unification.
Five are width-only and three are identical; no new logic difference was found.
Running total: 547 + 8 = 555 unique ida32.dll exports in the record before this round;
555 + 8 = 563 after it (the coordinator's bookkeeping is authoritative for the report).

## Per-function notes

### get_entry_name (ida32 0x1002425b0 vs ida 0x10024d820) - WIDTH-ONLY
One-line forwarder to the kernel entry table. Differences: ea parameter `undefined4` vs
`undefined8`; kernel slot `+0x5a8` vs `+0x668`; table offset `+0xeb` vs `+0xf8` (32-bit vs
64-bit entry stride growth); global address. Same five call arguments, same 0x53 length.

### del_dref (ida32 0x1000abe80 vs ida 0x1000af310) - WIDTH-ONLY
Thunks (asm cross-checked): ida32 `MOV R8D,EDX; MOV EDX,ECX; MOV RCX,[kernel]; MOV
RCX,[RCX+0x5a8]; JMP 0x1000a96f0` vs ida64 `MOV R8,RDX; MOV RDX,RCX; MOV RCX,[kernel]; MOV
RCX,[RCX+0x668]; JMP 0x1000acbc0` - the parameters are ea_t (4 vs 8 bytes). In the body:
reference-tree key read is 32-bit at node `+0x1c` vs 64-bit at `+0x20` (the same node, key
field grown by 4 bytes; the color byte stays at `+0x19` in both), the -1 sentinel is
`0xffffffff` vs `0xffffffffffffffff` (normalized to ADDR), kernel sub-object offsets shift
(+0xd5/+0xd9/+0xb1/+0xba -> +0xe0/+0xe4/+0xbc/+0xc5, flag +0x6d9 -> +0x731), stack temporaries
are 4- vs 8-byte, and the helper's result is `undefined4` vs `undefined8`. Identical netnode
tag constants (0x1a/0x1c flags, 0x1064/0x1044 calls) and identical control flow.

### find_data (ida32 0x1001e41e0 vs ida 0x1001ed8e0) - WIDTH-ONLY
ea parameter `int` vs `longlong`; kernel slot +0x5a8 vs +0x668. The `callui(9,...)` out-params
are two `int[2]` slots vs two `longlong` slots - same stack pair, 4- vs 8-byte elements. The
alleged expression difference is equivalent:
`aiStackX_18[0] = -(uint)((param_2 & 1) != 0)` (int -1/0) vs
`lStackX_20 = ((ulonglong)(param_2 & 1) ^ 1) - 1` (64-bit -1/0) - same -1/0 value at each
width, followed by the same conditional swap of the two slots and the same final calls.

### auto_get (ida32 0x1000ecdc0 vs ida 0x1000f1740) - WIDTH-ONLY
Thunks (asm cross-checked) differ only in 32- vs 64-bit parameter moves (`MOV R9D,R8D` vs
`MOV R9,R8`, `MOV R8D,EDX` vs `MOV R8,RDX`, `MOV EDX,ECX` vs `MOV RDX,RCX`) and the kernel
slot (+0x5a8 vs +0x668). Body: return/params `int` vs `longlong`; auto-state fields read at
`+0x520`/`+0x54`/`+0x3c` vs `+0x5e0`/`+0x74`/`+0x58` (layout growth of the same object);
the `param_1 == 0` early-return in ida32 and the `if (param_1 != 0) store` in ida64 are the
same semantics (both return the found value). Loop bound 0xe and all constants identical.

### call_system (ida32 0x1003aee30 vs ida 0x1003bde50) - IDENTICAL (address-only)
All 10 residual lines are stores of global addresses (`_UNK_101977980/988`, `_UNK_101999100/108`
vs `_UNK_10198f990/998`, `_UNK_1019a14c0/c8`) into the same local command structure; the
structure size constants (0x50, 0x88), zero fields and the parameter store are identical.

### reg_read_strlist (ida32 0x1003b4340 vs ida 0x1003c3360) - IDENTICAL
Only the Ghidra plate comment (address + function size 1529 vs 1530) remains after
normalization. Same `FUN(apuStack_18,0,param_2,4)` + `FUN(apuStack_18,param_1)` sequence and
the same `apuStack_18[0][0x123]` test.

### save_dirtree (ida32 0x10032e9b0 vs ida 0x10033c340) - IDENTICAL
Only the plate comment differs (size 1584 vs 1585). Both decompile to the same unrecovered
jumptable warning and the same virtual call `(**(code **)(*param_1 + 0x38))()`.

### bookmarks_t_mark (ida32 0x1000fdd10 vs ida 0x1001039e0) - WIDTH-ONLY
One-line forwarder: kernel slot `+0x5a8` vs `+0x668` and the kernel global address differ;
same six arguments and the same 0x106-byte function size.

## Evidence summary
- Decompiles: `zerg-work/ida32-w67/out/ida32/dll_<name>_<addr>_ida32.dll.c` and
  `zerg-work/ida32-w67/out/ida64/dll_<name>_<addr>_ida.dll.c`; all ida.dll addresses equal the
  ones encoded in the `dll-decomp` evidence file names except the get_entry_name duplicate
  noted above (which is an ida32 decompile).
- ida.dll evidence files in `dll-decomp`: `dll_get_entry_name_10024d820.c`,
  `dll_del_dref_1000af310.c`, `dll_find_data_1001ed8e0.c`, `dll_auto_get_1000f1740.c`,
  `dll_call_system_1003bde50.c`, `dll_reg_read_strlist_1003c3360.c`,
  `dll_save_dirtree_10033c340.c`, `dll_bookmarks_t_mark_1001039e0.c` - all match my fresh
  ida.dll decompiles.
- Assembly cross-checks: del_dref and auto_get thunks on both builds
  (`work/asm32.log`, `work/asm64.log`); other offset differences are the established
  kernel-object layout growth (+0x5a8 -> +0x668) seen in every prior round.
