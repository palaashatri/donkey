# procs-body-w56 - six deeper processor callees

Worker: procs-body-w56. Scope: notifier callees of **6502** (m65.dll), **8051** (i51.dll),
**6805/6800/6809** (mc8.dll) and **6812** (mc6812.dll) under
`C:\Program Files\IDA Professional 9.3\procs\`.
Private workspace: `C:\Users\palaa\code\zerg-work\procs-body-w56` (Ghidra 12.2, `-noanalysis`
imports, 8 GB heap, JDK 25.0.5.103). Every function was decompiled by address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`; the `.c` outputs are kept under
`zerg-work\procs-body-w56\decomp\`. Every chosen address was grepped over the report and all
`ida-re\evidence\*.md` before selection (collision notes per section).

**Note on the six "modules": only three DLLs are involved.** `m65.dll` = 6502, `i51.dll` = 8051,
`mc6812.dll` = 6812. `mc8.dll` registers ALL of 6800, 6801, 6803, 6805, 6808, 6809, 6811 and
HCS08 (CPU-name strings 6809/6808/hcs08/6805/6811/6801/6803/6800 with descriptions
"Motorola MC6809", "Motorola MC6805", "Motorola MC6800", ...), so 6805, 6800 and 6809 do **not**
ship as separate DLLs; the three sections below document three distinct callees of that one
shared notifier.

| # | Module (DLL) | Notifier | Chosen callee | Case | Role |
|---|--------------|----------|---------------|------|------|
| 1 | 6502 (m65.dll) | FUN_130002340 | **FUN_130002030** | 0x13 | operand-line printer / type resolver |
| 2 | 8051 (i51.dll) | FUN_130005150 | **FUN_1300064f0** | 0x5e | "Processor specific" modmerge registration |
| 3 | 6805 (mc8.dll) | FUN_130003840 | **FUN_130001f50** | 0xe | data/segment-directive line printer |
| 4 | 6800 (mc8.dll) | FUN_130003840 | **FUN_130001580** | 0xb | ana post-pass / operand applier |
| 5 | 6812 (mc6812.dll) | FUN_130006110 | **FUN_1300055d0** | 0x13 | operand printer, trap interr(0x2885) |
| 6 | 6809 (mc8.dll) | FUN_130003840 | **FUN_130002e50** | 0x13 | operand printer |

---

## 1. 6502 - m65.dll, notifier FUN_130002340, chosen **FUN_130002030 @ 0x130002030** (case 0x13)

- Notifier context: m65's slot-[0] notify (vtable 0x1300058b8, F472). Case 0x13 calls
  `func_0x000130002030(*(undefined8 *)param_3,*(undefined8 *)(param_3 + 2))`, i.e.
  (outctx, op).
- Avoided (already documented): FUN_130001460 (F534/w24), FUN_1300018e0 (w8),
  FUN_1300022e0 and FUN_130002340 (F472), FUN_130002200 (F450).
- Behavior: prints one operand, switching on the operand-type byte `op+1`:
  - type 0: returns 0 (nothing printed).
  - type 1: `out_line(ctx, UNK_130004ef4, 0x21)`, returns 1.
  - types 2/7: if `*(int *)(ctx+0xfc)` emit char 0x130000028; resolve the name offset
    (type 7: `func_0x130002649(ctx+0x1c, op+0x10, *op)`; else
    `func_0x130002643(ctx+0x1c, *op, -1)*0x10 + op+0x10`); call the name service at vtable
    +0x70(ctx, op, resolved, op+0x10); if it fails, `out_value` (vtable +0x10) with
    0x2a9 (types 2/7) or 0xa1 (type 4); if `ctx+0xfc` emit 0x29 and return 1.
  - type 4: sub-switch on u16 `op+6` - 1/2/7/8: out_value, char 0x2c, line with
    UNK_130004ef8 (op+6 == 1 or 7) or UNK_130004efc, return 1; 5: prefix 0x130000028,
    out_value, 0x2c, UNK_130004ef8, 0x29; 6: prefix, out_value, 0x29, 0x2c, UNK_130004efc.
  - type 5: `ctx vtable+0x18(0x130000023, type)`, out_value, return 1.
  - default: FUN_130001820(&UNK_130004f00, ctx[0x1e]) - a `callui(0x18, 2, msg, args)`
    UI message (body at 0x130001820), then return 1.
- Offsets: op_t - +0 byte (register class for the name lookup), +1 operand type, +6 u16
  index, +0x10 value. outctx_t - vtable at +0; +0xe0 object used by the name resolver;
  +0xfc int flag (non-zero = print suffixes); +0xf0 argument passed to the UI message.
  Vtable slots used: +0x10 (value), +0x18 (single token/char), +0x30 (line), +0x70 (name).
- Trap paths: **none** - no `interr`/`swi` in the body; the unknown-type path is the
  non-fatal callui message above.
- Collision check: 0x130002030 has no occurrence in the report or any evidence file.

## 2. 8051 - i51.dll, notifier FUN_130005150, chosen **FUN_1300064f0 @ 0x1300064f0** (case 0x5e)

- Notifier context: i51's slot-[0] notify (main table UNK_13000a1a8, F445). Case 0x5e calls
  `FUN_1300064f0(*param_3)`.
- Avoided (already documented): FUN_1300037a0 (F534/w24), FUN_130003e70 (F583/w40),
  FUN_1300042f0/FUN_130001010 (F445/F441 chain).
- Behavior: the module-merge handler registration, the same family as mc8 FUN_130006290
  (procs-body-w23) and m7700 FUN_1300049b0 (procs-body-w51). It allocates a 0x13-byte
  qstring buffer, copies the 0x12-byte string at UNK_13000a3c8 ("Processor specific") and
  terminates it at +0x12, then fills a 0x28-byte descriptor on the stack: caller argument
  at +0, a copy of the qstring `{ptr,len,cap}` at +8/+0x10/+0x18, -1 at +0x20, 2 at +0x24
  and 3 at +0x28. It then runs a TLS once-guard (`gs:[0x58] + __tls_index*8`, counter at +4
  compared with `iRam_13000c164`; lock FUN_130006a70, constructor FUN_130006e44(&UNK_130007b70),
  unlock FUN_130006a04) and finally `create_std_modmerge_handlers` through
  `func_0x130006886(&desc, uRam_13000c140, 0x13000c090, 0, 0)`.
- Offsets: descriptor +0/+8/+0x10/+0x18/+0x20/+0x24/+0x28; i51 module data 0x13000c140;
  handler table 0x13000c090; once-guard dword 0x13000c164.
- Trap paths: **none** - no `interr`/`swi`; only the allocation wrapper can fail on OOM.
- Collision check: 0x1300064f0 has no occurrence in the report or any evidence file.

## 3. 6805 - mc8.dll (no own DLL), notifier FUN_130003840, chosen **FUN_130001f50 @ 0x130001f50** (case 0xe)

- Notifier context: mc8's slot-[0] notify (main table 0x13000a040, F473). Case 0xe calls
  `FUN_130001f50(param_1, *param_3, param_3[1])`.
- Avoided (already documented): FUN_130004700 (F450/w8), FUN_130006290 (F532/w23),
  FUN_1300033d0 (F473); the three per-device instruction handlers were only *named* in
  F450 and are avoided as well.
- Behavior: the data/segment-directive line printer. `delta = outctx[2] - func_0x1300064ac(insn)`;
  a qstring of the item name is built with `func_0x1300064a6(&str, insn, 1)` and formatted
  through FUN_130001a70, selected by the u16 flag word of the processor object at
  `arg1+0x18`: bit 2 -> UNK_130008880; else bit 0x20 -> UNK_1300088a8; else bit 9 ->
  UNK_1300088b8; else bit 1 -> UNK_1300088f0; else UNK_130008900. The segment-type byte
  `insn+0xb8` picks the register text: UNK_1300088d4 for 9, UNK_1300088e4 default,
  UNK_1300088dc for 3. When `func_0x13000649a(0x2c)` bit 8 is set and delta != 0 it appends
  the delta: if proc+0x20 == 0, format a 0x88-byte buffer and print it with UNK_130008918
  (or bracket it with 0x1b when proc+0xa0 is set); otherwise emit 0x1b, proc+0x20, a space,
  the delta via vtable +0x60 and 0x1b. Ends with vtable +0x78(0xffff).
- Offsets: insn - +0xb8 segment type. Processor object - +4 u16 flags, +0x20, +0x30 name,
  +0xa0. outctx (param_2) - vtable at +0, current address at +0x10 (slot [2]), methods at
  +0x30/+0x38/+0x40/+0x58/+0x60/+0x78.
- Trap paths: **none** - no `interr`/`swi`; failures are empty-string defaults.
- Collision check: 0x130001f50 has no occurrence in the report or any evidence file.

## 4. 6800 - mc8.dll (no own DLL), notifier FUN_130003840, chosen **FUN_130001580 @ 0x130001580** (case 0xb)

- Notifier context: same mc8 notifier; case 0xb calls `FUN_130001580(param_1, *param_3)`.
- Avoided: same set as section 3.
- Behavior: the ana() post-pass / operand applier. It reads the per-itype descriptor from
  the processor object at `arg1+0x10`: u32 min itype +0x68, max +0x6c, table +0x70; the
  record is `table + 8 + (itype-min)*0x10` and its u32 mask selects operand slots. It
  stores `~mask & 1` into proc+0xbb4. For mask bits 8/9/10 it calls
  `FUN_130001280(proc, insn, op+0x28/0x50/0x78, func_0x13000643a(insn_ea, 0/1/2), 1)`;
  bits 4/8/0x10 repeat with 0. Opcode 0x5c: if op1 specflag `+0x2e` bit 0x80, proc+0xbb4 = 0.
  Opcode 0x8a: read a u32 at the insn EA (`func_0x13000642e(ea, 4)`); if bit 0xb is clear,
  fetch the disassembly line (`func_0x13000644c`), skip leading spaces and set it as a
  comment (`func_0x130006446(ea, text, 0)`). Mask bit 0xe calls
  `func_0x130006482(6, insn+0x10, 0)`. Returns 1.
- Offsets: descriptor table at ph+0x68/+0x6c/+0x70 (0x10-byte records, mask at +8);
  proc+0xbb4 display byte; operand slots op+0x28/+0x50/+0x78 (specflag +0x2e);
  insn +0x10 EA, +0x18 itype, +0x1a size.
- Trap paths: **none** - no `interr`/`swi`.
- Collision check: 0x130001580 has no occurrence in the report or any evidence file.

## 5. 6812 - mc6812.dll, notifier FUN_130006110, chosen **FUN_1300055d0 @ 0x1300055d0** (case 0x13)

- Notifier context: mc6812's slot-[0] notify (main table 0x13000cb68, F460). Case 0x13 calls
  `func_0x0001300055d0(*(undefined8 *)param_3,*(undefined8 *)(param_3 + 2))` (outctx, op).
- Avoided (already documented): FUN_130001960 (F517), FUN_130003bb0 (F537),
  FUN_130004100 (F605), FUN_130003e90 (F447/w7), FUN_130003550 (w25); FUN_130004a10 was
  only a call site in w18's notifier decompile and is avoided too.
- Behavior: operand printer switching on the type byte `op+1` (0..9):
  - **type > 9 or type == 6 traps** (case 6 jumps into the same block): when
    `under_debugger` is null it calls `func_0x1300074f8(0x2885)` (interr) and then
    `swi(3)`; under a debugger it executes `swi(3)` directly.
  - 0: return 0. 1: `out_line(regnames[u16 op+6], 0x21)`.
  - 2: if specflag +0x20 bit 0x20 and proc+0x158 set, print the saved name with a
    per-type length from `&UNK_13000559c`; falls into 7. 7: if itype (ctx+0xf8) is not
    0x27/0x70, `FUN_130003000(ctx+0x268, ctx+0xe0, op+0x10)` then
    `FUN_1300055e0(ctx, op, result)`; else `out_value(op, 0xa0)`.
  - 3: optional 0x5b bracket (specflag & 4), register name from `op+0x21`, 0x2c, register
    name from `u16 op+6`, then the shared tail.
  - 4: optional bracket; base-name class selected by helper calls on proc+0x2d0;
    out_value 0xa0/0xa4; 0x2c; sign 0x2b/0x2d from specflag bits 1/0x10; register name
    from `u16 op+6`; sign for bit 2.
  - 5: 0x23, out_value(op, 0), return 1.
  - 8: if no bracket and `u16 op+6 == 6`, compute the target with FUN_130003000 from
    `u16 ctx+0xfa + qword ctx+0xe8 + op+0x10` and print it via FUN_1300055e0; else out_value 0xa1;
    then 0x2c, register name, optional 0x5d, return 1.
  - 9: flags at op+0x22 - bit 1: 0x28 + register name; bit 2: 0x23 + out_value(0) + 0x29;
    else optional 0x2d (bit 0x10), register name, optional 0x2b (bit 8), 0x29.
  The shared tail (`DAT_1300053d0`) closes the bracket with 0x5d when specflag & 4.
- Offsets: op_t - +0 register class, +1 type, +6 u16 register, +0x10 value, +0x20
  specflag, +0x21 byte, +0x22 flags. outctx_t - vtable +0; u16 itype +0xf8; +0xe8;
  +0x118; +0x268; ph at +0x270 (register-name table at ph+0x38); proc object +0x278
  (flags +4, +0x158, +0xba8, u16 +0xfa); +0x2d0.
- Trap paths: **interr(0x2885)** + `swi(3)` for operand type 6 or >9; `swi(3)` alone when
  `under_debugger` is set. 0x2885 is a new code for the report's trap map (the 0x28xx
  processor-assertion range, after 0x2884 in w25).
- Collision check: 0x1300055d0 has no occurrence in the report or any evidence file.

## 6. 6809 - mc8.dll (no own DLL), notifier FUN_130003840, chosen **FUN_130002e50 @ 0x130002e50** (case 0x13)

- Notifier context: same mc8 notifier; case 0x13 calls
  `func_0x000130002e50(*param_3, param_3[1])` (outctx, op).
- Avoided: same set as sections 3/4.
- Behavior: the operand printer - the largest of the three mc8 bodies. It switches on the
  operand type `op[1]`:
  - 0: return 0.
  - 1/3: 0x21 begin, register name from `regnames[u16 op+6]`, optional `op[0x20] + '0'`,
    0x21 end; type 3 adds 0x2b.
  - 2/9: sign/bracket selection from proc flags +4 (bit 0xc, bit 2), with
    FUN_130001930 / FUN_1300022e0 fallbacks to out_value (vtable +0x10).
  - 4: register-pair printing via `UNK_130008781[byte]`, out_value and separators.
  - 5: itype-specific handling. itype 0x8a gets the disassembly line, trims it at the first
    space and rewrites the qstring. The 0xc / 0x22..0x26 (except 0x23) set walks the
    register list: byte table at (processor object +0xba8) indexed from `op[0x21]`,
    mask `op+8`, direction from the sign of `op[0x21]`, printing comma-separated names.
  - 7: branch-target formatting using proc+0xb8 and proc+0xfa.
  - 8: bitmask register expansion - `u16 op+6` mask, byte table at (processor object)
    +0xba8, comma-separated register names.
  - default: FUN_1300017d0(&UNK_130008790, proc+0xe8) - a `callui(0x18, 2, ...)` message
    (body at 0x1300017d0), no assertion.
- Offsets: op - +0 register class, +1 type, +6 u16 mask, +8 value, +0x10 value/EA,
  +0x18/+0x1c, +0x20 specflag, +0x21 index/direction. outctx - vtable +0; u16 itype +0xf8;
  +0xe8; +0x118; +0x268 object (byte table at +0xba8); +0x270 ph (register names at +0x38);
  +0x278 processor object (flags +4, +0xb8, +0x118, +0xfa); +0x2d0. Vtable slots used
  include +0x10, +0x18, +0x30, +0x38, +0x40, +0x58, +0x68.
- Trap paths: **none** - no `interr`/`swi` in the body or in its message helper.
- Collision check: 0x130002e50 is also a function address in m7700.dll (unrelated thunks
  cited by procs-body-w12/w15); this section documents the mc8.dll function, which was not
  documented before. All other chosen addresses are absent from the report and evidence.

---

## Summary

- Six callees, six modules: m65 0x130002030, i51 0x1300064f0, mc8 0x130001f50,
  mc8 0x130001580, mc6812 0x1300055d0, mc8 0x130002e50.
- 6805/6800/6809 do not ship as own DLLs - all are inside mc8.dll, which registers eight
  Motorola/Freescale CPU names; three distinct notifier callees document that module.
- One new trap code: **0x2885** (mc6812 FUN_1300055d0, operand type 6 or >9, with
  `swi(3)` fallback). The other five bodies have no `interr`/`swi`; their unknown-input
  paths go to `callui(0x18, 2, ...)` messages.
