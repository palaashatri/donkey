# procs-body-w37 findings - one deeper notifier callee for 78k0, avr, h8, m16c, nds32, sh3

Worker: procs-body-w37. Scope: for each of six shipped processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`, one callee of the LPH[6] notifier that no earlier
wave documented, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w37\ghidra\w37`,
`-noanalysis` PE imports, 8 GB heap, `DecompileSelected.java` by address. Every chosen address was
grepped against the report and against every `ida-re\evidence\*.md` file: all six are absent.

| module | notifier (earlier F entry) | notify case | chosen callee | shape |
|---|---|---|---|---|
| 78k0 | FUN_1300043f0 (F458/F496) | 0xe | **FUN_130003520** | segment-name line printer |
| avr | FUN_130003920 (F416/F427) | 0x11 | **FUN_130002500** | operand-line emitter + vtable service sequence |
| h8 | FUN_13000dd40 (F435/F508) | 0xc | **FUN_13000cd10** | section-name normalizer/printer |
| m16c | FUN_130011050 (F435/F509) | 0xc | **FUN_13000fbf0** | processor/assembler banner dumper |
| nds32 | FUN_13000bad0 (F511) | 0x3b | **FUN_130011150** | aux map/set builder around FUN_1300107f0 |
| sh3 | FUN_130009040 (F468/F505) | 0xe | **FUN_130008260** | `.section` directive printer |

## 78k0.dll - FUN_130003520 @ 0x130003520 (notify 0xe)
- Called from the notifier as `FUN_130003520(state, *param_3, param_3[1])`; here param_2 is the line
  output context and param_3 the instruction record.
- Behavior: the byte at `insn+0xb8` selects a segment-name literal - 2 -> `CSEG` (0x1300079a0),
  3 -> `DSEG` (0x1300079a8), anything else -> `RSEG` (0x1300079b0). It builds the instruction name
  with `func_0x1300053d8(&buf, insn, 1)` (fallback literal `end of file`, 0x1300079d4) and prints
  `"%s %s "` (0x1300079b8) through `FUN_130003770(outctx, -1, fmt, name)`.
- Offsets: if the config probe `func_0x1300053d2(0x2c)` has bit 8 set and
  `*(outctx+0x10) - insn_len(insn)` (`func_0x1300053de`) is nonzero, the delta is formatted and a
  second line `"%s %s"` (0x1300079c0) is printed with `*(*(state+0x18)+0x20)`.
- Trap paths: none - no interr/swi in the body; stack cookie `_DAT_13000a0c0` checked by
  `FUN_130005580`.
- Evidence: `decomp\78k0\dll_0x130003520_130003520_78k0.dll.c` (entry
  `dll_0x1300043f0_1300043f0_78k0.dll.c`, strings `logs\78k0-strings.log`).

## avr.dll - FUN_130002500 @ 0x130002500 (notify 0x11)
- Called as `FUN_130002500(*param_3)`; param_1 is the instruction object as a qword array.
- Behavior: when `(*(uint *)(insn+0x2d0) & 0xc000) == 0` it looks up
  `func_0x130005372(*(*(insn+0x268)+0x78), *(insn+0xf0), 0x141)`; on a hit it renders operand text
  into a 0x400-byte stack buffer from `insn+0xe8`, saves the flag dword at `insn+0x90`, clears bits
  0x1890, emits it through `FUN_130002480` (a thunk to vtable+0x90) with the packed template
  `UNK_130008010 = "\x01\x1b%s %s\x02\x1b"` and `*(*(insn+0x278)+0x20)`, then restores the flags.
- Offsets: the tail is a vtable service sequence - `+0x120(insn)`, `+0x128(insn,0)`, and when
  `insn+0x131 != 0` also `+0x18(0x2c)`, `+0x58(0x20)`, `+0x128(1)`; then `+0x138(insn)` and
  `+0x78(insn, -1)`.
- Trap paths: none - no interr/swi; stack cookie `_DAT_13000b100` via `FUN_1300055c0`.
- Evidence: `decomp\avr\dll_0x130002500_130002500_avr.dll.c` (entry
  `dll_0x130003920_130003920_avr.dll.c`, strings `logs\avr-strings.log`).

## h8.dll - FUN_13000cd10 @ 0x13000cd10 (notify 0xe)
- Called as `FUN_13000cd10(state, outctx, param_3[1])`.
- Behavior: a stack table of seven section names - `.text`, `.rdata`, `.data`, `.lit8`, `.lit4`,
  `.sdata`, `.sbss` (0x1300138f4..0x130013924). If param_3 is non-null and
  `func_0x13000f12e(*(byte *)(param_3+0xb8)) == 0`, it builds two strings
  (`func_0x13000f13a(insn)`, `func_0x13000f140(insn)`); a match of the first against any of the seven
  prints `UNK_1300138b0 = "\x01\x1b%s\x02\x1b"` with that name via `FUN_13000c7e0(outctx, -1, ...)`.
- Offsets: otherwise it truncates the string to 6 chars and, if the second string equals `CODE`
  (0x13001392c), substitutes `.text`; it then prints `UNK_130013938` with the name,
  `*(*(state+0x18)+0x30)` and the truncated text.
- Trap paths: none - no interr/swi, and no stack cookie in this function.
- Evidence: `decomp\h8\dll_0x13000cd10_13000cd10_h8.dll.c` (entry
  `dll_13000dd40_13000dd40_h8.dll.c`, strings `logs\h8-strings.log`, `logs\h8-strings2.log`).

## m16c.dll - FUN_13000fbf0 @ 0x13000fbf0 (notify 0xc)
- Called as `FUN_13000fbf0(state, *param_3)`; param_2 is the output context.
- Behavior: fetches the active processor name with `func_0x13001265e(1, buf, 0x10)` and prints two
  banner lines through `FUN_13000f9c0`:
  `"%s Processor:       %s"` (0x130016580) and `"%s Target assembler: %s"` (0x130016598), with
  `*(*(state+0x18)+0x30)` as the first argument and the name / `*(*(state+0x18)+8)` as the second.
- Offsets: it then walks the null-terminated pointer list at `*(*(state+0x18)+0x18)` and calls
  `vtable+0x80(outctx, entry, 0)` for every entry.
- Trap paths: none - no interr/swi; stack cookie `_DAT_130024400` via `FUN_130012830`.
- Evidence: `decomp\m16c\dll_0x13000fbf0_13000fbf0_m16c.dll.c` (entry
  `dll_0x130011050_130011050_m16c.dll.c`, strings `logs\m16c-strings.log`).

## nds32.dll - FUN_130011150 @ 0x130011150 (notify 0x3b)
- Called as `FUN_130011150(ctx, *param_3, 0)`; returns bool.
- Behavior: with a non-null descriptor it stacks `{ctx, descriptor}` and builds an auxiliary map/set:
  `FUN_1300145c0(0x30)` allocates a node whose first three qwords are self-pointers (intrusive
  circular list), `+0x18` gets the marker word 0x101 and `+0x20` the count.
- Offsets: growth path - if the marker byte `+0x19` is set or the count at `+0x20` exceeds 0x1f, a
  stack slot is compared against the magic `0x0555555555555555`; on a match it calls
  `FUN_1300107d0`, which emits `map/set too long` (0x13001bf70) and then `swi(3)`. Otherwise a second
  0x30-byte node (count 0x1f) is linked via `func_0x130010570`.
- Trap paths: the `swi(3)` above is the only trap. The real worker `FUN_1300107f0(&aux, param_3)`
  walks the range `[*(ctx[1]), *(ctx[1]+8))`, decodes each insn, filters register classes against
  the 8-dword table `0x13001bf88 = {4, 8, 0x10, 0x20, 0x40, 0x80, 0x20000, 0x40000}` and the
  descriptor flags at `(*(*ctx+0x10)+0x70)+8+idx*0x10`, re-emits through
  `func_0x13001422f(*(*ctx+0x68), ...)`, and checks cookie `_DAT_130020240` via `FUN_130014520`.
- Evidence: `decomp\nds32\dll_0x130011150_130011150_nds32.dll.c`, plus the trap/worker bodies
  `dll_0x1300107d0_1300107d0_nds32.dll.c` and `dll_0x1300107f0_1300107f0_nds32.dll.c`
  (strings `logs\nds32-strings.log`, `logs\nds32-table.log`).

## sh3.dll - FUN_130008260 @ 0x130008260 (notify 0xe)
- Called as `FUN_130008260(state, outctx, param_3[1])`.
- Behavior: a predicate on `insn+0xb8` (`func_0x13000a5c8`) aborts early. Otherwise it builds the
  name `func_0x13000a5ce(&buf, insn, 0)` and prints a `.section` directive through
  `FUN_1300079c0(outctx, -1, ...)`. Two modes selected by bit 0 of `*(*(state+0x18)+4)`:
- Offsets/modes: flag clear - a second string `func_0x13000a5d4` is matched against
  `CODE`/`DATA`/`BSS`/`DUMMY` (0x13000ce8c/94/9c/a0), else `insn+0xb8` picks 2 -> `CODE`, 3 -> `DATA`,
  9 -> `BSS`, other -> `UNK` (0x13000cea8); the name is trimmed to 6 and printed with
  `"\x01\x1b.section %s, \x02\x1b"` (0x13000ceb0). Flag set - if the name is `.text`/`.data`/`.bss`
  (0x13000ce64/6c/74) it prints just the name (empty prefix 0x13000c8f0), else it prints
  `".section "` (0x13000ce58) plus the trimmed name via `"\x01\x1b%s%s\x02\x1b"` (0x13000ce80).
  Finally, if `insn+0x20 != 0`, an 0x88-byte number is formatted and printed with
  `"\x01\x1b%s %s\x02"` (0x13000cec8) against `*(*(state+0x18)+0x20)`.
- Trap paths: none - no interr/swi; stack cookie `_DAT_130011c40` via `FUN_13000a830`.
- Evidence: `decomp\sh3\dll_130008260_130008260_sh3.dll.c` (entry
  `dll_0x130009040_130009040_sh3.dll.c`, strings `logs\sh3-strings.log`).

## Summary
- Six modules, six previously undocumented notifier callees; each address is absent from the report
  and from all earlier `ida-re\evidence\*.md` files (cross-checked, no collisions).
- Notify-case spread: 0xc (h8, m16c), 0xe (78k0, sh3), 0x11 (avr), 0x3b (nds32).
- Trap inventory: only nds32 adds a trap path - `swi(3)` after the `map/set too long` message on the
  aux-container overflow guard; the other five are trap-free. Stack cookies are checked in 78k0,
  avr, m16c, sh3 and in nds32's worker FUN_1300107f0; h8's FUN_13000cd10 has none.
- Recurring shape at this depth: a line/directive printer that chooses a literal by an instruction
  byte (`insn+0xb8`) and emits through a helper with the `(outctx, -1, format, args)` convention
  (78k0 FUN_130003770, h8 FUN_13000c7e0, sh3 FUN_1300079c0).
