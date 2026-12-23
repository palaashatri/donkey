# procs-body-w24 findings - one deeper notifier callee for h8500, i51, i960, m16c, m65816, m65

Worker: procs-body-w24. Scope: init-chain bodies of **h8500, i51, i960, m16c, m65816, m65**
(all under `C:\Program Files\IDA Professional 9.3\procs\`). All six are already documented at
level 2 (F441/F451/F455/F472/F496/F502/F509 and their main tables). This file goes one level
deeper: for each module, **one callee of the notifier that no earlier evidence file documents**
(checked by address against the report and every `ida-re/evidence/*.md` before selection).

Method: private Ghidra 12.2 project `zerg-work\procs-body-w24` (`procs-w24.gpr`); the six DLLs
were imported with `analyzeHeadless ... -noanalysis` and decompiled by address with
`DecompileSelected.java`. Addresses are module-relative VAs: every procs DLL is linked at
`0x130000000`, so the *same numeric VA in two DLLs is not the same function*. Decompiled
evidence is retained under `zerg-work\procs-body-w24\decomp\<module>\`.

| module | notifier (prior wave) | call site | chosen callee | address | role |
|---|---|---|---|---|---|
| h8500 | FUN_130003db0 (F441/F442) | case 0x10 | **FUN_130002e90** | 0x130002e90 | sreg-range change annotation printer |
| i51 | FUN_130005150 (F441/F445) | case 0xe | **FUN_1300037a0** | 0x1300037a0 | operand text printer |
| i960 | FUN_1300031f0 (F435/F441/F502) | case 0xa | **FUN_130001060** | 0x130001060 | instruction decoder |
| m16c | FUN_130011050 (F435/F441/F509) | case 0xd | **FUN_13000fa60** | 0x13000fa60 | segment-name line printer |
| m65816 | FUN_130003ec0 (F450/F451) | case 0xd | **FUN_130002310** | 0x130002310 | segment-name + offset line printer |
| m65 | FUN_130002340 (F450/F472) | case 0xb | **FUN_130001460** | 0x130001460 | descriptor-table instruction decoder |

## h8500 - FUN_130002e90 @ 0x130002e90 (notify 0x10)

- Call site: notifier FUN_130003db0 case 0x10 -> `FUN_130002e90(param_1, *param_3)`.
- Behavior: prints segment-register-change annotations. Guarded by an engine setting query
  (`func_0x1300048dd(0x2c)`, proceeds only when bit 9 is set) plus a non-null lookup on the
  instruction object (`func_0x1300048e9`). Then loops `i = ph[+0x44] .. ph[+0x48]` inclusive
  (skipping `i == ph[+0x50]`), where `ph = *(param_1 + 0x10)` is the same processor handle the
  decoder uses: for each sreg it does two lookups, and when the first matches (or the second
  differs) emits one line through the output vtable: `+0x38(4)` (mark/indent),
  `+0x30(*(insn + 0x30))`, fixed text `UNK_130006fb8` (or `UNK_130006fc4` when the out-object
  field at `+0x20` is >= 2), `+0x30(sreg name)`, `+0x58(':')`, then either `UNK_130006fc8`
  (when the value is -1) or `+0x60(value, 0x10)` (hex number). Closes with `+0x40(4)` and
  `+0x78(0xffff)` when `+0x20 > 1`.
- Offsets: module object `+0x10` -> processor; `ph+0x38` sreg name array (8-byte entries),
  `ph+0x44` first sreg, `ph+0x48` last sreg, `ph+0x50` skipped sreg; instruction record
  `+0x30`; output vtable slots `+0x30/+0x38/+0x40/+0x58/+0x60/+0x78`, out-object `+0x20`.
- Trap paths: none - no `interr`/`swi` in this callee; it just returns early when the setting
  bit is clear or the sreg range is empty.
- Evidence: `decomp\h8500\dll_0x130002e90_130002e90.c` (entry from
  `dll_0x130003db0_130003db0.c`).

## i51 - FUN_1300037a0 @ 0x1300037a0 (notify 0xe)

- Call site: notifier FUN_130005150 case 0xe -> `FUN_1300037a0(param_1, *param_3, param_3[1])`.
- Behavior: operand text printer. Builds a temporary string from the instruction record
  (`func_0x130006754(&tmp, insn, 1)`), reads `insn = *(param_1 + 0x18)` and its flags word at
  `insn+4`:
  - flag bit 1 clear: bit 2 clear -> `FUN_1300035a0(out, 0xffff, UNK_130008cd8, tmp)`; bit 2 set
    -> `FUN_1300035a0(out, 0xffff, UNK_130008cc0, *(insn+0x30))`; bit 0x10 -> raw emit through
    vtable `+0x80(tmp, 0xffff)`; bit 0x80 -> raw emit `UNK_130008cf8` (`UNK_130008ce8` when the
    byte at `insn+0xb8` is 0xc).
  - flag bit 1 set: `insn+0xb8 != 0xc` -> `FUN_1300035a0(out, 0, UNK_130008ca8, tmp)`, else raw
    emit `UNK_130008ca0`.
- Then a delta comment: when the engine query `func_0x130006748(0x2c)` has bit 9 set and
  `out[+0x10] != func_0x13000675a(insn)`, it formats the difference into a 0x400 stack buffer
  (`func_0x130006772`) and prints `UNK_130008d04` with `*(insn+0x20)` and that buffer. Frees tmp.
- Offsets: module `+0x18` -> instruction record; insn `+4` flags, `+0x20`, `+0x30`, `+0xb8`;
  output object vtable `+0x80` and field `+0x10`.
- Trap paths: none inside this callee (the notifier's `interr(0x2860)` on processor-name
  exhaustion is in the caller, not here).
- Evidence: `decomp\i51\dll_0x1300037a0_1300037a0.c`.

## i960 - FUN_130001060 @ 0x130001060 (notify 0xa)

- Call site: notifier FUN_1300031f0 case 10 -> `FUN_130001060(param_1, *param_3)`. Return value
  is the instruction length (`insn+0x1a`) or 0 to reject the instruction.
- Behavior: instruction decoder. Rejects when `*(insn+8) & 3` is non-zero, then fetches the
  instruction word (`func_0x13000424e(insn)`) and switches on its top nibble:
  - nibble 0/1: index = `word >> 0x18` (<= 0x1f), strict-mode check `*(module+0xe8) & 1`
    against the word's low bit; opcode from u16 table `0x130006440[index]` stored at
    `insn+0x18`; for index >= 0xf, `insn+0x1c |= ((word & 2) != 0) + 1`. Descriptor table
    `0x130007278 + opcode*0x10`, flag 0x100 -> immediate operand (kind 7 at `+0x29`, 9 at
    `+0x2d`, sign-extended value at `+0x38` masked with `*(*(module+0x20)+0x10)`).
  - nibble 2/3: index = `(word >> 0x18) - 0x20`, opcode table `0x130006480`,
    `insn+0x1c |= ...`, reg = `(word >> 0xe) & 0x1f`, second field `(word >> 0x13) & 0x1f`.
    Bit 0xd clear -> operand kind 1 at `+0x29`, `+0x2d = 2`, short value at `+0x2e`; set ->
    kind 5, register at `+0x30`, and index < 8 is rejected. Descriptor flag 0x208 -> branch
    operand at `+0x51/+0x55/+0x56/+0x79/+0x7d`, sign-extended displacement at `+0x88`.
  - nibble 5/6/7: `FUN_1300015a0(param_1, insn, word)`; reject if it returns 0.
  - nibble 8..0xc: table `0x1300064e0`, stride 4 (u16 opcode + two bytes), index =
    `(word >> 0x18) - 0x80` (<= 0x4a); special forms -2 (operand 1 plus FUN_130001360 on
    `+0x50`), 1/2 (operand at `+0x28`); opcode 0x43 with `+0x29 == 2` is rewritten to kind 5,
    `+0x30 = +0x38`, `+0x2d = 2`. Other nibbles -> reject.
- Offsets: instruction record `+8` address field, `+0x18` opcode, `+0x1a` length, `+0x1c` aux
  flags, operand slots `+0x28/+0x50`, kinds `+0x29/+0x2d/+0x55/+0x7d`, values
  `+0x2e/+0x30/+0x38/+0x56/+0x88`, `+0x51`; module `+0xe8` strict flag, `+0x20` address-mask
  handle; tables `0x130006440`, `0x130006480`, `0x1300064e0`, `0x130007278`.
- Trap paths: none - every failure is a `return 0` rejection (no `interr`/`swi`).
- Evidence: `decomp\i960\dll_0x130001060_130001060.c`.

## m16c - FUN_13000fa60 @ 0x13000fa60 (notify 0xd)

- Call site: notifier FUN_130011050 case 0xd -> `FUN_13000fa60(param_1, *param_3)`.
- Behavior: segment-name line printer. When the name pointer `*(*(param_1+0x18) + 0x28)` is
  null it prints a fixed fallback (`FUN_13000f9c0(out, UNK_1300165d0)`). Otherwise it calls
  output vtable `+0x98` (preparation), copies the name into a **0x400-byte stack buffer**
  char by char (always null-terminated, max index 0x3ff), builds a temporary 16-byte string
  (`func_0x130012658(0x10)` + `func_0x13001267c(&tmp, size, 3, 0)`), and when that string is
  non-empty appends `' '` + the temp text - with a bounds check: if the buffer is already full
  it raises **interr(0x206)** and executes **swi(3)** (under a debugger it only executes
  swi(3)). Finally emits the buffer through vtable `+0x80(buf, 0xffff)` and frees the temp.
- Offsets: module `+0x18` -> segment record; segment `+0x28` name pointer; output vtable
  `+0x98` and `+0x80`; local buffer 0x400 bytes.
- Trap paths: `interr(0x206)` + `swi(3)` on buffer overflow, `under_debugger`-guarded.
- Evidence: `decomp\m16c\dll_0x13000fa60_13000fa60.c`.

## m65816 - FUN_130002310 @ 0x130002310 (notify 0xd)

- Call site: notifier FUN_130003ec0 case 0xd -> `FUN_130002310(param_1, *param_3)`.
- Behavior: the same segment-name line-printer template as m16c, extended: after copying the
  name from `*(*(param_1+0x18) + 0x28)`, when the flags word at `seg+4` has bit 0x200 it also
  appends the string at `seg+0x30`; then appends `' '` + a 16-byte temp string
  (`func_0x130006dfc(0x10)` / `func_0x130006e20`). Two independent overflow checks:
  **interr(0x208)** for the `+0x30` append and **interr(0x206)** for the temp append, each
  followed by **swi(3)** (swi(3) alone under a debugger). Emits through vtable
  `+0x80(buf, 0xffff)`.
- Offsets: module `+0x18` -> segment record; segment `+0x28` name, `+4` flags word, `+0x30`
  second name; output vtable `+0x98` and `+0x80`; local buffer 0x400 bytes.
- Trap paths: `interr(0x208)` then `interr(0x206)`, both `under_debugger`-guarded swi(3).
- Evidence: `decomp\m65816\dll_0x130002310_130002310.c`.

## m65 - FUN_130001460 @ 0x130001460 (notify 0xb)

- Call site: notifier FUN_130002340 case 0xb -> `FUN_130001460(param_1, *param_3)`.
- Behavior: descriptor-table instruction decoder. `ph = *(param_1+0x10)`; opcode =
  `*(insn+0x18)`. If the opcode is outside `[ph+0x68, ph+0x6c)` it sets the "no operands"
  byte to 1; otherwise it reads a 32-bit descriptor from
  `*(ph+0x70) + 8 + (opcode - ph+0x68)*0x10` and dispatches on its bits: bit 8 -> build
  operand at `insn+0x28` (direction 1), bit 9 -> `insn+0x50`, bit 2 -> `insn+0x28`
  (direction 0), bit 3 -> `insn+0x50`, bit 0xe -> `func_0x130002655(6, *(insn+0x10), 0)`;
  all through `FUN_1300015a0(param_1, slot, dir, insn, &flag)`, where the flag byte is
  `~descriptor & 1`. If the flag is set it marks the instruction range
  (`func_0x130002625(insn_ea, insn_ea + length, 0x15)`). Returns 1.
- Offsets: module `+0x10` -> processor; `ph+0x68/+0x6c` opcode range, `ph+0x70`
  descriptor array (stride 0x10, descriptor dword at `+8`); instruction record `+0x18`
  opcode, `+0x1a` length, `+0x10` address, `+0x28`/`+0x50` operand slots.
- Trap paths: none - no `interr`/`swi` in this callee.
- Evidence: `decomp\m65\dll_0x130001460_130001460.c`.

## Cross-module notes

- The descriptor-table decoder shape (`ph+0x68/+0x6c` opcode range, `ph+0x70` array of
  0x10-byte entries whose dword at +8 is a bitmask of operand slots) appears here in m65 and
  also in h8500 FUN_130001fa0 and m65816 FUN_130001700 - the same source template compiled
  into the 65xx/H8-500/65816 modules with different tables.
- The segment-name line printer with a 0x400-byte buffer and interr(0x206)/0x208 traps is
  shared between m16c and m65816; m65816 adds the `+0x30` append behind flag 0x200.
- All six modules were already known to gate on `param_2 == 0x59`; nothing here changes that.
