# procs-body-w52 findings - one deeper notifier callee for pdp11, sh3, m16c, h8, nds32, m32r

Worker: procs-body-w52. Scope: **pdp11, sh3, m16c, h8, nds32, m32r** (all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w52\w52` (six DLLs imported with `-noanalysis`); decompiled output under `...\procs-body-w52\out\<module>\`. All addresses are image-base-relative (PE base 0x130000000) and only meaningful inside their own module.

Method: the slot-[0] notifier of each module was decompiled first (from the LPH[6] table documented in the report), then one direct callee from its switch that no earlier wave documented was decompiled with DecompileSelected.java. Every chosen address was grepped over the report and all `ida-re\evidence\*.md`; the one collision found while screening (m16c `0x130011e80`, documented in procs-body-w14) was rejected for that reason. `0x130001010` is reused as a function address by several unrelated DLLs (cli, hppa, st20, mc6812, tms320c5, z8 in prior evidence), so the pdp11 section below documents the pdp11 function at that address, which was not documented before. Two call sites were additionally checked in raw assembly with a private DumpInsns.java because the decompiler dropped a stack-passed vararg.

Summary table:

| module | notifier | earlier doc | notify case | chosen callee |
|---|---|---|---|---|
| pdp11 | FUN_1300031c0 | F468/F499 | 10 | **FUN_130001010** |
| sh3 | FUN_130009040 | F468/F505 | 0x5e | **FUN_13000a2d0** |
| m16c | FUN_130011050 | F441/F509 | 0xe | **FUN_13000fd50** |
| h8 | FUN_13000dd40 | F435/F508 | 0xc | **FUN_13000cc20** |
| nds32 | FUN_13000bad0 | F450/F511 | 0x7d8 (extension) | **FUN_13000edd0** |
| m32r | FUN_130003d00 | F447/F477 | 0x29 | **FUN_130002910** |

## pdp11 - FUN_130001010 @ 0x130001010 (notify case 10, instruction decoder)

- Direct callee of the notifier FUN_1300031c0 case 10: `iVar5 = FUN_130001010(param_1, *param_3); return iVar5;` (`param_1` = module object, `*param_3` = insn_t).
- Behavior: the full PDP-11 instruction decoder. It reads the 16-bit opcode word (`func_0x000130003aeb(insn)`), returns 0 immediately if `*(byte *)(insn+8) & 1` (already-decoded flag), sets `insn+0x55 = 1` and `insn+0x2d = 1`, and splits the word as `bits 15..12 = major class` (switch), `bits 11..6 = field hi` (`bVar10`), `bits 5..0 = field lo` (`bVar15`).
- Offsets written in insn_t: `+0x18` itype (short, one of ~40 token values), `+0x1a` size (ushort, returned; incremented/decremented for word operands), `+0x1c` aux flag byte (0/1/4), `+0x29` optype of op1 (1/2/4/5/7/8/9), `+0x2e` register/field of op1, `+0x30` immediate value of op1, `+0x38` computed operand offset (`op.offb*2 + insn+0x1a + insn+8`), `+0x48`, `+0x50` op2 base, `+0x51` optype of op2, `+0x55`, `+0x56` register of op2, `+0x60`/`+0x68` op2 value/offset, `+0x70` op2 extra. Operand records are 0x28 bytes apart (`op1 +0x28`, `op2 +0x50`, extra slot `+0x78`).
- Opcode aux tables (single-byte mnemonic/format ids) live in .rdata at `0x130005410`, `0x13000541f`, `0x1300053bf`, `0x1300053d0`, `0x1300053d3`, `0x1300053d8`, `0x1300053de`, `0x1300053ef`, `0x1300053f8`, `0x1300053fc`, `0x1300053a0`; helper FUN_130001730 fills an operand slot, FUN_130001800 copies operand records.
- Trap paths: in the FP class (switch case 0xf) two hard assertions - `interr(0x2764)` when the FP opcode field is out of range and `interr(0x2765)` when the register field is 0 or > 6, each followed by `swi(3)`; both are guarded by `under_debugger_exref` (skip interr when a debugger is attached, swi(3) always). All other rejects are plain `return 0` (no trap).
- Evidence: `out\pdp11\dll_0x130001010_130001010_pdp11.dll.c` (notifier `dll_0x1300031c0_1300031c0_pdp11.dll.c`).

## sh3 - FUN_13000a2d0 @ 0x13000a2d0 (notify case 0x5e, "Processor specific" merge registration)

- Direct callee of FUN_130009040 case 0x5e: `FUN_13000a2d0(*param_3);`.
- Behavior: builds the 0x12-char name **"Processor specific"** (bytes at `0x13000df38`; the 0x13-byte heap vector is zero-terminated at `+0x12`) and a temp copy, fills a stack descriptor and registers a processor-specific merge handler through `func_0x00013000a6ca(desc, *(qword *)0x130011d60, 0x130011c00, 0x130011bd0, 2)` - two handler records (count 2), table pointers 0x130011c00 and 0x130011bd0, keyed by the global handle at 0x130011d60 (the same handle the notifier case 1 tears down via `func_0x00013000a68e`).
- Stack descriptor offsets (base = first qword): `+0` = module object (param_1), `+8` = name pointer, `+0x10` = name length, `+0x18` = capacity, `+0x20` = -1, `+0x24` = 2, `+0x28` = 3.
- One-time init: the guard global `0x130011dd4` is initialized under an SRW lock (`FUN_13000a924` acquire / `FUN_13000a8b8` release) with initializer `FUN_13000acf8(0x13000bb10)`; the same TLS-index + under_debugger pattern as the pdp11/m16c case 0x60 handlers.
- Trap paths: none - no interr/swi in this body; only null-checked allocation failures (temp vectors freed on all paths).
- Evidence: `out\sh3\dll_0x13000a2d0_13000a2d0_sh3.dll.c` (notifier `dll_0x130009040_130009040_sh3.dll.c`).

## m16c - FUN_13000fd50 @ 0x13000fd50 (notify case 0xe, segment directive printer)

- Direct callee of FUN_130011050 case 0xe: `FUN_13000fd50(param_1, *param_3, param_3[1])` (`param_2` = outctx, `param_3` = segment/operand).
- Behavior: converts the segment name (`func_0x000130012664(&qstr, param_3, 1)`, empty-string constant `0x1300165eb` when the length is 0) and prints the packed format at `0x1300165b0` = `01 1b ".segment %s" 02 1b` through the line printer FUN_13000f9f0(outctx, 0xffff, fmt, name).
- Second line: when `getinf` flags (`func_0x000130012658(0x2c)`) have bit 8 set, it computes `delta = *(longlong *)(outctx + 0x10) - func_0x00013001266a(param_3)` (current EA minus the operand's address); if non-zero it formats the delta into a 0x88-byte stack buffer with `func_0x000130012676(buf, 0x88, delta, 0)` and prints the packed format at `0x1300165c0` = `01 1b "%s %s" 02 1b`. Assembly check: the buffer is passed as the fifth argument on the stack (`[RSP+0x20]`), the decompiler omits it; the other argument is `*(qword *)(*(param_1+0x18) + 0x20)` (ph field +0x20).
- Offsets: outctx `+0x10` (current EA), module `+0x18` (ph pointer), ph `+0x20`.
- Trap paths: none - no interr/swi; stack cookie `_DAT_130024400`.
- Evidence: `out\m16c\dll_0x13000fd50_13000fd50_m16c.dll.c` (notifier `dll_0x130011050_130011050_m16c.dll.c`).

## h8 - FUN_13000cc20 @ 0x13000cc20 (notify case 0xc, CPU-directive header printer)

- Direct callee of FUN_13000dd40 case 0xc: `FUN_13000cc20(param_1, *param_3)` (`param_2` = outctx).
- Behavior: prints the GAS-style CPU directive for the configured H8 variant. It first calls outctx method `[+0x168](outctx, 0xf, 0, 0)`, then reads the 16-bit device/feature word `*(ushort *)(module + 0xe0)`: if it is 1 the header is skipped entirely; otherwise it selects a model suffix ("n" at `0x130013998` when `(word & 0xf000) == 0`, the empty string at `0x13001319f` when any family bit is set) and a mode letter ("sx" at `0x13001399c` if bit 3, else "s" at `0x1300139a0` when bits 1/2 are set, else "h" at `0x1300139a4`), formats with `func_0x00013000f11c(buf, 0x400, ".h8300%s%s", ...)` with the format at `0x1300139a8` (assembly: mode in R9, model on the stack at `[RSP+0x20]`, dropped by the decompiler), calls outctx method `[+0x98]`, and emits the buffer with FUN_13000c7e0(outctx, 0xffff, "%s", buf).
- Offsets: module `+0xe0` (device/feature word), outctx vtable `+0x168` and `+0x98`.- Trap paths: none - no interr/swi; stack cookie `_DAT_1300170c0`.
- Evidence: `out\h8\dll_0x13000cc20_13000cc20_h8.dll.c` (notifier `dll_0x13000dd40_13000dd40_h8.dll.c`).

## nds32 - FUN_13000edd0 @ 0x13000edd0 (notify 0x7d8, relocation-record builder)

- Direct callee of FUN_13000bad0 extension case 0x7d8: `FUN_13000edd0(param_1, *param_3, param_3[1], (int)param_3[2])` (`param_2` = output record array, `param_3` = fixup source info).
- Behavior: classifies a relocation by type: `type = func_0x0001300143df(0, *param_3, 0)`; returns 0 when type is -1. If type < 5 it resets the record and stores a simple record `{*param_2 = 3; param_2[2] = 0}`, returning 1. If type == 8 it allocates a 0x18-byte zeroed element vector (`func_0x000130014319`), builds two elements with FUN_13000f090 and tags them 0x40000 and 0x40004. Otherwise it reads the instruction word (`func_0x0001300143e5(*param_3, 2)`) and only continues when `(word & 0x3f)` is 0xd or 0x1d or `(word & 0xf)` is 0xb (an nds32 16-bit/32-bit branch form); for types <= 8 it builds elements tagged 0x40000 plus a 4/short record with `size = type - 4` at element `+0x10` and `+0x12`. Final record: `*puVar5 = 3; puVar5[2] = 1`, then the accumulated element vector is published as `*param_2 = 2; *(void **)(param_2 + 2) = puVar4`.
- Offsets in the record: dword `+0` type (2 or 3), dword `+8` count/flag (0 or 1), qword `+0x10` element-vector pointer. Element records are 4-byte fields (`[4]` tag, `[2]` count, short at `+0x10`, short at `+0x12`).
- Trap paths: none - no interr/swi; allocation failure is handled by a null element vector.
- Evidence: `out\nds32\dll_0x13000edd0_13000edd0_nds32.dll.c` (notifier `dll_0x13000bad0_13000bad0_nds32.dll.c`).

## m32r - FUN_130002910 @ 0x130002910 (notify case 0x29, multi-word operand collector)

- Direct callee of FUN_130003d00 case 0x29: `FUN_130002910(*param_3, param_3[1], param_3[2], param_3[3])` (`param_1` = vector of 0x18-byte records, `param_2` = flat u64 vector, `param_3` = instruction EA, `param_4` = instruction record).
- Behavior: only acts when `*param_4 & 0x4000` (multi-word instruction flag) is set. It reads `count = *(ushort *)(param_4 + 4)` and the first sub-instruction address `*(qword *)(param_4 + 8)`, decodes each sub-instruction with `func_0x000130004efa(insn_t, ea)` into a stack insn_t, and per iteration: pushes one value into the flat vector - `insn+0x38` when `insn+0x18 (itype) == 0x14` and `insn+0x29 (optype) == 7`, else `insn+0x10`; and when the record vector is requested, builds a temp qword vector holding the iteration index and appends a record `{temp_ptr, temp_len, temp_len}` (stride 0x18, fields +0/+8/+0x10) with `realloc`-style capacity growth (`capacity < size+1` -> `func_0x000130004f0c`). The EA advances by the decoded size `insn+0x1a` each iteration.
- Vector layout (both): `+0` data pointer, `+8` size, `+0x10` capacity.
- Trap paths: none - no interr/swi; stack cookie `_DAT_13000c0c0`; temp vectors freed on all paths.
- Evidence: `out\m32r\dll_0x130002910_130002910_m32r.dll.c` (notifier `dll_0x130003d00_130003d00_m32r.dll.c`).

## Notes
- Six modules, six previously undocumented notifier callees: a full decoder (pdp11), a registration record (sh3), two line/header printers (m16c, h8), a relocation-record builder (nds32) and an operand-vector collector (m32r).
- New trap sites: none beyond the pdp11 decoder's `interr(0x2764)`/`interr(0x2765)` pair (already in the trap map as numbers, but now tied to concrete opcode conditions: invalid FP opcode field, and FP register field 0 or > 6).
- All six callees are reached directly from their module's slot-[0] notifier; the six notifier addresses were reconfirmed from the decompiles (pdp11 0x1300031c0, sh3 0x130009040, m16c 0x130011050, h8 0x13000dd40, nds32 0x13000bad0, m32r 0x130003d00).
