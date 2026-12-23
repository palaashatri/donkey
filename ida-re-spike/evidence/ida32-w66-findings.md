# ida32-w66 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w66 (subagent of the ida32 swarm). Private Ghidra 12.2 project at
`zerg-work/ida32-w66/ghidra` (`ida32w66`), one import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM`, JDK 25), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w66/out/ida32` and `out/ida64`; normalized diffs in
`zerg-work/ida32-w66/work/diffs/` (driver `work/diff_pairs.py`, results in
`work/diff-results.json`), assembly cross-checks in `work/asm32.log`, `work/asm64.log`,
`work/asm32helper.log`, `work/asm64helper.log`, `work/asm32create.log`, `work/asm64create.log`.
Both binaries are AMD64 PEs from `C:\Program Files\IDA Professional 9.3`, image base
`0x100000000` in this project (same convention as the report).

Selection: verified against the already-compared record before choosing - each of the eight
has **zero whole-token mentions** in all 71 `ida32*findings.md` files and zero in the report
(so it is outside the conservative 547-name compared union), and none is one of the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).
Evidence-file note: after 74 prior rounds only `lochist_t_deregister_live` and
`tiplace_t__id` still have an exact ida.dll evidence file (`dll_<name>_<hex>.c`) in
`dll-decomp`; for the other six the ida.dll twin was decompiled fresh from the ida.dll
import in this same private project.

Normalization: strip `// requested/resolved` headers; neutralize Ghidra plate comments,
`(ram,0x...)` warning addresses, VA-like hex tokens (value >= 0x100000000), address-suffixed
symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`, `func_0x`, `uRam`, ...) and `Stack`/`Var`
local-name suffixes. `raw` = changed lines of the un-normalized decompiles (unified diff),
`diffA` = changed lines after address normalization, `diffW` = residual after a second pass
unifying scalar widths (`undefined4/8`, `int/long`, `uint/ulong`, 32/64-bit shift masks).
Every `diffA` hunk was read by hand; the non-obvious ones were checked in assembly.

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| create_insn | 0x1000ba060 (body 0x1000b3220) | 0x1000bd700 (body 0x1000b6a80) | 219 | 135 | 117 | WIDTH-ONLY |
| serialize_insn | 0x1003bedc0 | 0x1003cdde0 | 60 | 34 | 32 | WIDTH-ONLY |
| serialize_dynamic_register_set | 0x1003be5e0 | 0x1003cd600 | 102 | 14 | 14 | WIDTH-ONLY |
| l_compare | 0x10012b900 | 0x100138ab0 | 2 | 2 | 2 | IDENTICAL |
| lochist_t_deregister_live | 0x10002b230 | 0x10002b380 | 36 | 36 | 36 | IDENTICAL |
| tiplace_t__id | 0x100120ff0 | 0x1001274f0 | 4 | 4 | 4 | IDENTICAL |
| type_flag | 0x10007c2f0 | 0x10007ec30 | 32 | 32 | 32 | WIDTH-ONLY |
| str2user | 0x100416da0 | 0x100425d00 | 8 | 2 | 2 | IDENTICAL |

Totals: 363 raw diff lines, 257 after address normalization, 239 after width unification.
Five are width-only and three are identical; no new logic difference was found.
Running total: 547 + 8 = 555 unique ida32.dll exports directly compared (the coordinator's
bookkeeping is authoritative for the report).

## Per-function notes

### create_insn (ida32 0x1000ba060 vs ida 0x1000bd700) - WIDTH-ONLY
Both exports are 7-instruction thunks into the real body: ida32
`MOV R8,RDX; MOV EDX,ECX; MOV RCX,[kernel]; MOV RCX,[RCX+0x5a8]; JMP 0x1000b3220`
vs ida  `MOV R8,RDX; MOV RDX,RCX; MOV RCX,[kernel]; MOV RCX,[RCX+0x668]; JMP 0x1000b6a80`.
The only thunk difference is `MOV EDX,ECX` vs `MOV RDX,RCX` - the first parameter is ea_t
(4 vs 8 bytes). In the body every hunk is insn_t / processor_t layout growth: insn flags
byte at +0x16 -> +0x22, ea at +0xe -> +0x1a (read as `int` vs `longlong`), the second field
`puVar11+1` (offset 4) -> `puVar11+0x10` (offset 0x10), the processor callback slot
[obj+0x48] -> [obj+0x50] (asm: `MOV R9,[RAX+0x48]` at 0x1000b33f3/0x1000b342f vs
`MOV R9,[RAX+0x50]` at 0x1000b6be7/0x1000b6c22, same call sites and same three arguments),
kernel slot +0x5a8 -> +0x668, and switch_info_t stack fields 4 vs 8 bytes wide
(`GLOBAL._4_4_ == -1` vs `GLOBAL == -1`, asm `CMP dword [RSP+0x54],-1` vs
`CMP qword [RSP+0x50],-1`). The long run of `GLOBAL = 0;` lines in ida32 is emitted as a
single `FUN(auStack_1b8)` constructor call in ida64 - decompiler inlining artifact.

### serialize_insn (ida32 0x1003bedc0 vs ida 0x1003cdde0) - WIDTH-ONLY
Same serializer call sequence. insn_t offsets shift with ea_t growth: +0xe -> +0x1a,
+0x15 -> +0x21, +0x16 -> +0x22, +0x1a -> +0x2a, record stride +0x18 -> +0x28, and the
`pack_dq` length argument is a 32-bit zero-extended read in ida32 vs a 64-bit read in ida64
(`(ulonglong)*(uint *)(puVar6 + 6)` vs `*(longlong *)(puVar6 + 6)` etc., same offsets
0x18/0x28/0x38 within the record). Plus the stack-cookie global address and code-label names.

### serialize_dynamic_register_set (ida32 0x1003be5e0 vs ida 0x1003cd600) - WIDTH-ONLY
14 residual lines: plate comment, stack-cookie global, four `code_r0x` labels, and one field
read `pack_dq(...,(ulonglong)(uint)puVar15[4] + 1)` vs `pack_dq(...,*(longlong *)(puVar15 + 4) + 1)`
- same offset 0x10 in the same 0x20-byte record, 4- vs 8-byte field (puVar15 stays
`undefined4 *` and the stride stays 8 dwords in both).

### l_compare (ida32 0x10012b900 vs ida 0x100138ab0) - IDENTICAL
2 changed lines = the Ghidra plate comment only. The whole function
(null check -> BADADDR, vtable call +0x28, `(int)param_1[1]` vs `*(int *)(param_2 + 8)`
three-way compare) is textually identical.

### lochist_t_deregister_live (ida32 0x10002b230 vs ida 0x10002b380) - IDENTICAL
Both exports are ICF-folded onto `_guard_check_icall` (CFG guard stub, body is just
`return;`); the long plate comment lists 18 aliases at the same address in each build
(same alias family, shifted by one ordinal). No code difference at all.

### tiplace_t__id (ida32 0x100120ff0 vs ida 0x1001274f0) - IDENTICAL
4 changed lines: plate comment and the returned global's address
(`uRam0000000101f51710` vs `uRam0000000101f6c710`) - the same place-class id counter at its
new location. Single load, same type.

### type_flag (ida32 0x10007c2f0 vs ida 0x10007ec30) - WIDTH-ONLY (equivalent after inlining)
Both compute `(base & ~mask) | (mask & param_3)` with
`mask = 0xf << (((1 < flags) + 5 + flags) * 4 & 0x3f)` (or `0xffffff0ff00000` when
`flags & 0xf == 0xf`). In ida32 the mask arithmetic and the `base & ~mask` are in the caller
and the helper call `FUN(manager, param_1, param_4, param_2)` (0x1000683f0) has its void
result ignored. In ida64 the same helper (0x100074200, same is_off/is_enum/is_stroff/
is_manual/is_custfmt chain) additionally computes `param_2 & ~mask` and returns it
(asm: `MOV RBP,R8` at entry, `AND RAX,RBP` before `__security_check_cookie`), and the caller
uses that return (`MOV RDX,RAX`), yielding the identical expression. The helper's declared
parameter order differs (ida32 `(ea, type, tif)`, ida64 `(ea, tif, type)`) with the callers
passing accordingly - i.e. the same call by meaning (manager, ea, tif, type). Remaining
lines are parameter-width and stack-cookie/global-address differences.

### str2user (ida32 0x100416da0 vs ida 0x100425d00) - IDENTICAL
8 raw lines collapse to the plate comment only. Same `param_3 < 0` interr(0x4c9) path,
same zero-length early return, same `FUN(&buf, src, ADDR, len)` + `qstrncpy` +
conditional free.

## Evidence summary
- ida.dll evidence files in `dll-decomp`: `dll_lochist_t_deregister_live_10002b380.c`,
  `dll_tiplace_t__id_1001274f0.c` (both match the ida.dll addresses above).
- Other six ida.dll twins decompiled fresh in this project at the addresses in the table;
  their ida32 counterparts likewise (files named `dll_<name>_<addr>_<program>.c` in
  `out/ida32` and `out/ida64`).
- Assembly cross-checks: create_insn thunk + body (asm32create.log / asm64create.log),
  type_flag and its helper (asm32.log, asm64.log, asm32helper.log, asm64helper.log).
