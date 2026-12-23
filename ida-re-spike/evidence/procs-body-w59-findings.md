# procs-body-w59 findings - sh, st62, tlcs900, z180, ez80, st8

Worker: procs-body-w59. Scope: **sh, st62, tlcs900, z180, ez80, st8** (all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w59\w59` (sh3.dll and z80.dll imported with `-noanalysis`); decompiles under `...\procs-body-w59\out\<module>\`. All addresses are image-base-relative (PE base 0x130000000) and only meaningful inside their own module.

Method: the shipped set was checked first - IDA 9.3 ships 69 processor DLLs plus ebc.py/msp430.py/spu.py, and FOUR of the six assigned names have no module at all (byte search of every procs DLL, ASCII and UTF-16LE forms, for st62, tlcs900, ez80, st8). `sh` ships as **sh3.dll** (SuperH) and `z180` as a **subtarget inside z80.dll**; for those two the slot-[0] notifier was re-decompiled and one direct callee that no earlier wave documented was decompiled with DecompileSelected.java. Every chosen address and function name was grepped over the report and all `ida-re\evidence\*.md` (0 hits).

Summary table:

| module | ships as | chosen callee |
|---|---|---|
| sh | sh3.dll (SuperH) | **FUN_130008180** @ 0x130008180 (notify 0xd) |
| st62 | does not ship | - |
| tlcs900 | does not ship | - |
| z180 | z80.dll subtarget | **FUN_130003f70** @ 0x130003f70 (notify 0x3ef) |
| ez80 | does not ship | - |
| st8 | does not ship | - |

## sh -> sh3.dll - FUN_130008180 @ 0x130008180 (notify 0xd, line printer)

- There is no `sh.dll`. The SuperH processor ships as **sh3.dll** (LPH 0x130011b40, F355; strings "Renesas SH-3 (big endian)" ... "SH-2A", "SuperH specific analyzer options"). Notifier: FUN_130009040 (F468/F505).
- Direct callee of FUN_130009040 case 0xd: `FUN_130008180(param_1,*param_3);` (`param_1` = module, `param_2` = outctx).
- Behavior: takes `uVar1 = func_0x00013000a5c2(0x10)` (import thunk supplying the source text), builds a 3-character qstring with `func_0x00013000a5ec(&str, uVar1, 3, 0)` (local qstring = {data 0, length 0, capacity 0}), then selects the data pointer when the length is non-zero and the empty-string constant `0x13000cee9` otherwise. It fetches `ph = *(param_1 + 0x18)` and prints through FUN_1300079c0 with the packed format at `0x13000ced8`, passing the two ph qwords and the 3-char string.
- FUN_1300079c0 is the shared line-printer helper (`(*(*outctx + 0x90))(outctx, ...)`, already named in procs-body-w37): the effective call is `(outctx vtable +0x90)(outctx, 0xffff, fmt, ph[0x28], ph[0x30], str)`.
- Packed format at `0x13000ced8` (18 bytes): `01 1b 25 73 02 1b 20 01 04 25 73 20 25 73 02 04` = escaped segment `"%s"`, one space, escaped segment `"%s %s"` - three conversions in total, matching the three arguments.
- Offsets: module `+0x18` = ph; ph `+0x28` and `+0x30` = the two printed qwords; local qstring `+0` data, `+8` length, `+0x10` capacity; outctx vtable `+0x90` (inside FUN_1300079c0).
- Trap paths: none - no interr/swi; the temporary string buffer is freed on both paths.
- Uniqueness: 0 occurrences of FUN_130008180 / 0x130008180 in the report or any earlier evidence file.
- Evidence: `out\sh3\dll_0x130008180_130008180_sh3.dll.c` (notifier `out\sh3\dll_0x130009040_130009040_sh3.dll.c`, printer helper `out\sh3\dll_0x1300079c0_1300079c0_sh3.dll.c`).

## st62 - does not ship

- No `st62.dll` exists in IDA 9.3, and the term `st62` (and `ST6`) occurs in none of the 69 procs DLLs or the three Python processors (ASCII + UTF-16LE search). The only `st6` byte hits are incidental substrings inside unrelated DLLs (pc.dll, ppc.dll, tms32054.dll), not processor names.
- What does ship for the STMicroelectronics/SGS-Thomson family: **st7.dll** ("SGS-Thomson ST7:SGS-Thomson ST7"), **st9.dll** ("ST9 Family:SGS-Thomson ST9"), **st20.dll** ("SGS-Thomson ST20:SGS-Thomson ST20/C1", "SGS-Thomson ST20/C2-C4"). ST62 support is not present, so there is no notifier or init chain to document.

## tlcs900 - does not ship

- No `tlcs900.dll` exists and `tlcs` occurs in none of the 69 procs DLLs (ASCII + UTF-16LE search). The Toshiba TLCS-900 family is not supported in IDA 9.3. The m7x00 modules that do ship are Mitsubishi/Renesas families, not TLCS: **m740.dll** ("Mitsubishi 8-BIT 740 family"), **m7700.dll** ("Mitsubishi 16-BIT 7700 family", 7750 series), **m7900.dll** ("Mitsubishi 7700 Family / 7900 Series"). Nothing to document.

## z180 -> z80.dll - FUN_130003f70 @ 0x130003f70 (notify 0x3ef, operand register classifier)

- There is no `z180.dll`; the Z180 is a subtarget inside **z80.dll** (LPH 0x130010000, F339; strings "Z80 processors:Intel 8085" and "Zilog Z180"; `$ z180` netnode and the notify-case-4 processor-name `strcmp(name,"z180")` switch documented in F416 / procs-body-w3). Notifier: FUN_130006160 (F416/F421).
- Direct callee in the high notify range: `if (param_2 == 0x3ef) { ... FUN_130003f70(param_1,*param_3,param_3[1],(int)param_3[2]); }` with `param_3[4]`/`param_3[5]` passed as the fifth/sixth (stack) arguments. The high events 0x3e9/0x3ef/0x3f0 are the assembler/disassembler/analyzer helpers (w3); 0x3f0 -> FUN_130004160 and 1000 -> FUN_130004770 were already documented (F564/F558), 0x3ef was not.
- Behavior (only when the operand slot `param_4 < 3`): parses the operand text `param_3` into a 0x170-byte stack value record initialised by FUN_130003d00 (all fields -1/0); `func_0x000130007284(&record, param_3)` must return > 0 or nothing is written. It then reads `ph = *(module + 0x10)` and looks up the parsed 16-bit register id (record `uStack_1a0`) in the sorted descriptor vector `ph+0x68` (first) .. `ph+0x6c` (last), 0x10-byte entries with the data pointer at `ph+0x70`: entry `+8` is a register-class mask (0 when the id is outside the range, i.e. the `(id-0x68)` index is bounds-checked on both sides).
- It writes the class flag `*(bool *)param_2 = (maskTable[param_4] & regmask) != 0`; maskTable `0x13000a598` = {4, 8, 0x10, 0x20} (dwords, indexed by the operand slot).
- Then it reads the operand descriptor at `auStack_18f` (0x28-byte stride, selected by `param_4`): `+0` type byte, `+4` byte argument, `+5` u16 register-name index (bound 0x32 = 50), followed by value qwords. Switch on the type: 1 -> extra = resolve(name[idx]); 2/7 -> `*(qword *)(param_2+8)` = record value qword `[param_4*5+1]`; 3 -> `*(param_2+8)` = resolve(name[idx]) or 0 when idx >= 0x32; 4 -> `*(param_2+8)` = resolve(name[idx]) + value qword, or the value qword alone when idx >= 0x32; 5 -> extra = value qword `[param_4*5]`. Finally `*(param_2+0x18) = extra` and `*(dword *)(param_2+0x34) = func_0x00013000727e(descriptor[+4])`.
- Helper FUN_130004670 @ 0x130004670 (decompiled for the writeup): the Z80 register-name resolver. It walks the static 0x120-byte table at `0x13000a5d0`, 12 records of 0x18 bytes with three name pointers each, matched case-insensitively with `_stricmp`: af/a/f, bc/b/c, de/d/e, hl/h/l, af'/a'/f', bc'/b'/c', de'/d'/e', hl'/h'/l', ix, iy, sp, pc. On a match it invokes the callback `(*param_3)(record_first_name, param_4)` and extracts a bitfield from the returned register description: `(*(qword *)(ret+8) >> shift) & ((1 << width) - 1)` with (shift 0, width 0x10) for the 16-bit name, (shift 8, width 8) for the high-byte name and (shift 0, width 8) for the low-byte name.
- Offsets: module `+0x10` = ph; ph `+0x38` = register-name pointer table; ph `+0x68/+0x6c/+0x70` = register descriptor vector {begin, end, data} (0x10-byte entries, `+8` mask); output record `param_2`: `+0` bool class flag, `+8` value qword, `+0x18` resolved extra, `+0x34` dword; local value record 0x170 bytes; stack cookie `_DAT_1300100c0`.
- Trap paths: none - no interr/swi in FUN_130003f70 or FUN_130004670.
- Uniqueness: 0 occurrences of FUN_130003f70 / 0x130003f70 in the report or any earlier evidence file.
- Evidence: `out\z80\dll_0x130003f70_130003f70_z80.dll.c` (helper `out\z80\dll_0x130004670_130004670_z80.dll.c`, record ctor `out\z80\dll_0x130003d00_130003d00_z80.dll.c`, notifier `out\z80\dll_0x130006160_130006160_z80.dll.c`).

## ez80 - does not ship

- No `ez80.dll` exists and `ez80` occurs in none of the 69 procs DLLs (ASCII + UTF-16LE search, so "eZ80" would have matched). What does ship for Zilog in **z80.dll**: "Z80 processors:Intel 8085" and "Zilog Z180" (see the z180 section above for a deeper callee in that module). eZ80 is not present in IDA 9.3.

## st8 - does not ship

- No `st8.dll` exists; no `ST8` processor string occurs in any procs DLL (the `st8` byte hits in ia.dll and sparc.dll are incidental substrings). The shipped ST family is ST7 / ST9 / ST20 (st7.dll, st9.dll, st20.dll - see the st62 section). ST8 support is not present.

## Notes
- Six assigned names, two shipped subjects: `sh` = sh3.dll and `z180` = a sub-target of z80.dll. Four names (st62, tlcs900, ez80, st8) have no module in IDA 9.3 at all - consistent with the earlier F627/F629 absence pattern (msp430 Python processor, mn103/m70k not shipped).
- Two new notifier callees documented: sh3 FUN_130008180 (notify 0xd, packed-format line printer over two ph fields) and z80 FUN_130003f70 (notify 0x3ef, operand register classifier + class-mask test, with the Z80 register-name/bitfield resolver FUN_130004670).
- No new interr/swi trap codes: both bodies are trap-free; the only fault-path change is none.
