# procs-body-w60 findings - one deeper notifier callee for pic16, pic18, hexagon, tms320c28, 78k0, mcs96

Worker: procs-body-w60 (swarm worker). Scope: the six modules named in the brief under
`C:\Program Files\IDA Professional 9.3\procs\`. What actually ships, checked first:

| brief name | ships as | note |
|---|---|---|
| pic16 | `pic16.dll` | but see below: it is the PIC24/30/33 (16-bit MCU) module |
| pic18 | nothing of its own | `PIC18Cxx` is family 2 inside `pic.dll` |
| hexagon | nothing | no file matching hexagon anywhere in the IDA 9.3 install |
| tms320c28 | `tms32028.dll` | `$ tms320c28x` namespace |
| 78k0 | `78k0.dll` | |
| mcs96 | nothing of its own | MCS-96/196 ships as `i196.dll` (80196, 80196NP, 8096, 8061, 8065) |

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w60\proj\procs-w60`
(five DLLs imported with `-noanalysis`, 8 GB heap via GHIDRA_HEADLESS_MAXMEM), decompiler
`C:\Users\palaa\code\ida-re\tools\ghidra-scripts\DecompileSelected.java` by address, import-thunk
names resolved from each DLL's own PE import table (local `thunks.ps1`). All addresses are
image-base-relative (PE base 0x130000000). Every chosen address was grepped against the report and
all `ida-re` evidence first; collisions are called out per section.

## pic16 - pic16.dll, chosen FUN_1300042c0 @ 0x1300042c0 (notifier FUN_130005790, case 0xe)

- What the DLL is: LPH[3]/[4] name the "Microchip PIC 16-bit" family - processor names PIC24 /
  PIC30 / PIC33 (LPH[3] array 0x130009390, LPH[4] 0x1300093c8). It is NOT the 8-bit PIC16Cxx line;
  that family (with PIC12/PIC18) lives in pic.dll.
- Prior coverage: init body F462, case-4 options form F478, family selector FUN_130006450,
  case-0x5e modmerge F546. `0x1300042c0` appears in no ida-re evidence or report file.
- Behavior: segment line printer. Called as `FUN_1300042c0(obj, outctx, record)`. It tests
  `is_spec_segm(*(u8*)(record+0xb8))` and does nothing for special segments. Otherwise it takes
  `get_segm_name(record,1)` and `get_segm_class(record)` qstrings, normalizes the class
  (".text" -> ".text", "BSS" -> ".bss", anything else -> ".data") and prints `%s %s (%s)` through
  the outctx printf FUN_1300037e0(outctx, 0xffff, ...), then, when the qword at record+0x20 is
  non-zero, renders it with `btoa64(buf,0x88,value,0)` and prints `%s %s`. Both qstrings are freed
  with qfree.
- Offsets: record +0x20 qword value, +0xb8 segment type byte; obj+0x18 -> string pointers used at
  +0x20/+0x30; stack cookie `_DAT_13000c0c0`.
- Trap paths: none - no interr/swi; the routine ends with the cookie check FUN_130006c60.
- Evidence: `zerg-work\procs-body-w60\decomp\pic16\dll_0x1300042c0_1300042c0_pic16.dll.c`,
  parent `...\dll_0x130005790_130005790_pic16.dll.c`, `logs\pic16-thunks.txt`.

## pic18 - does not ship as a DLL; PIC18Cxx = family 2 of pic.dll, chosen FUN_130001ce0 @ 0x130001ce0

- What ships: there is no pic18.dll in IDA 9.3. pic.dll registers PIC12Cxx / PIC16Cxx / PIC18Cxx
  (name "PIC18Cxx" at 0x13000a7f0). The family selector FUN_130006b90 (documented F450/w8) maps the
  device index through table 0x13000a770: family 2 installs descriptor table 0x13000a490, cfg name
  "pic16.cfg" @ 0x13000ae90, ph+0x10 = 8, ph+0x48 = 0xc, and clears ph flag bit 0x10 at +0xc (the
  only family that clears it; 0/1 set it). Families 0/1/2 are the 12/14/16-bit instruction sets =
  PIC12Cxx/PIC16Cxx/PIC18Cxx.
- Prior coverage: `0x130001ce0` is mentioned once as a call (w38/F575) but its behavior, offsets
  and traps were never documented; the family decoder function containing it (FUN_130001210) is
  documented only in general.
- Call site: FUN_130001210, family byte `*(u8*)(proc+0xf6) == 2` branch:
  `word = insn_get_next_word(insn); FUN_130001ce0(insn, word);`.
- Behavior: the 16-bit PIC18 instruction decoder. It splits the word into top nibble
  (`word>>12`), `word>>4` and `word>>8` and fills the insn record: mnemonic id at +0x18 from the
  tables 0x1300095f0 / 0x130009610 / 0x130009680 / 0x130009690 / 0x130009630 / 0x130009660 /
  0x130009662, immediate at +0x30, operand type +0x29, +0x2d, u16 +0x2e, +0x51, +0x55, +0x56,
  +0x58, +0x79, +0x7d, +0x7e. Branches/calls compute targets from the current EA plus a scaled
  offset, stored as `(ea + off*2 + 2) & 0x1fffff` into +0x38 (PIC18's 2 MB PC range). Common operand
  post-processing goes through the shared FUN_130002500.
- Offsets: insn +0x10 EA, +0x18 mnemonic id, +0x29/+0x2d type bytes, +0x2e u16, +0x30 immediate,
  +0x38 target, +0x51/+0x55/+0x56, +0x58, +0x60, +0x79, +0x7d, +0x7e; proc +0xf6 family byte.
- Trap paths: `interr(0x2771)` + `swi(3)` and `interr(0x2772)` + `swi(3)` - both codes are new to
  the survey. Both are guard paths that the earlier range split makes unreachable for a 16-bit
  word (0x2772 needs top nibble >= 12, already handled by the >=0xc branch; 0x2771 needs
  `word & 0xfffffc00 > 0x5fff` inside the <=5 branch).
- Evidence: `...\decomp\pic\dll_0x130001ce0_130001ce0_pic.dll.c`,
  `...\dll_0x130001210_130001210_pic.dll.c`, `...\dll_0x130006b90_130006b90_pic.dll.c`,
  `logs\pic-thunks.txt`.

## hexagon - does not ship

- A recursive filename search of `C:\Program Files\IDA Professional 9.3` finds no hexagon DLL,
  plugin, loader or data file, and hexagon is absent from the 69-module procs inventory (F333).
  Nothing ships to document in IDA Pro 9.3; no callee can be chosen.

## tms320c28 - tms32028.dll, chosen FUN_130005d80 @ 0x130005d80 (notifier FUN_13000b010, case 0x3b)

- Prior coverage: init chain F453, analyzer FUN_1300062e0 F546, case-4 callee FUN_13000bf00
  (w9). `0x130005d80` appears in no ida-re evidence or report file.
- Behavior: automatic frame detector over an address range. `range = {start @+0, end @+8, sen-
  tinel @+0x18}`; it runs only when `range[3] == -1`. It initializes a local decoded-insn object
  (0x130004090), then decodes instructions with `decode_insn(&insn, ea)` while the opcode
  (`insn+0x18`) is 0x6d and the type byte (`insn+0x29`) is 1 or 8, accumulating
  `get_dtype_size(insn+0x2d)` and stepping by the instruction length (`insn+0x1a`). A second scan
  looks for the marker instruction (opcode 4 or 5, type 1, u16 +0x2e == 0x1b, +0x51 == 5) and
  keeps its +0x58 value as the frame size when positive. Finally, if `operand_bytes + frame != 0`,
  it calls `add_frame(range, frame, operand_bytes, 0)`.
- Offsets: range +0 start, +8 end, +0x18 sentinel; insn +0x18 opcode, +0x1a length, +0x29 type,
  +0x2d dtype, +0x2e u16, +0x51 byte, +0x58 value.
- Trap paths: none - no interr/swi; a failed decode or non-matching opcode just ends the scan.
- Evidence: `...\decomp\tms32028\dll_0x130005d80_130005d80_tms32028.dll.c`,
  parent `...\dll_0x13000b010_13000b010_tms32028.dll.c`, `logs\tms32028-thunks.txt`.

## 78k0 - 78k0.dll, chosen FUN_1300034d0 @ 0x1300034d0 (notifier FUN_1300043f0, case 0xc)

- Prior coverage: init F458, main table F496, and deeper callees F543/F555/F573/F583/F593 etc.
  `0x1300034d0` was decompiled as a candidate in earlier private workspaces but never documented,
  and appears in no ida-re evidence or report file.
- Behavior: outctx printer helper. It resolves two qstrings on the module object - device string
  (data +0x88, length +0x90) and a second string (data +0xb8, length +0xc0) - each defaulting to
  the empty string constant 0x1300079d4 - and forwards both to outctx vtable slot +0x168 as
  `(+0x168)(outctx, 0xb, qs1, qs2)`.
- Offsets: module +0x88/+0x90 and +0xb8/+0xc0 qstring pairs; outctx service slot +0x168;
  argument id 0xb.
- Trap paths: none in this body.
- Cross-check: notifier case 0x13 calls the thunk 0x130003ca0 (`E9 7B FB FF FF` -> 0x130003820),
  which agrees with the body documented as FUN_130003820 in F583.
- Evidence: `...\decomp\78k0\dll_0x1300034d0_1300034d0_78k0.dll.c`,
  parent `...\dll_0x1300043f0_1300043f0_78k0.dll.c`, `logs\78k0-thunks.txt`.

## mcs96 - does not ship as mcs96.dll; MCS-96/196 = i196.dll, chosen FUN_130001760 @ 0x130001760

- What ships: i196.dll with LPH[4] `"Intel 196 series:Intel 80196"` @ 0x130007418 naming 80196,
  80196NP, 8096, 8061 and 8065 - the Intel MCS-96/196 family. There is no mcs96.dll.
- Prior coverage: init body F471 (0xa0 object, no netnode and no set_module_data) and the
  processor-name index FUN_130003cf0. `0x130001760` appears in no ida-re evidence or report file.
- Behavior: the MCS-96/196 instruction decoder, notifier case 0xa (`FUN_130001760(obj, insn)`).
  It clears insn+0x2d/+0x55/+0x7d, fetches the opcode with `insn_get_next_byte`, splits it into
  high nibble and low nibble, and dispatches over them. The subtarget index `*(int*)(obj+0x7c)`
  (values 1, 2, 4, 5 tested) selects 16-bit vs 20-bit address arithmetic (`& 0xffff` vs
  `& 0xfffff`) and which opcodes are legal; illegal ones return 0. It fills opcode id +0x18,
  operand type +0x29, operand slots +0x30/+0x38/+0x58/+0x60, type bytes +0x51/+0x55, lengths
  +0x2d, u16 +0x2e, +0x56, +0x79, +0x7d, +0x80 and the computed target +0x88 (for jumps/calls),
  then returns the instruction length from +0x1a.
- Offsets: insn +0x10 EA field, +0x18 opcode, +0x1a length, +0x29/+0x2d/+0x51/+0x55/+0x79/+0x7d
  type/count bytes, +0x2e/+0x56 u16, +0x30/+0x38/+0x58/+0x60/+0x80/+0x88 values; proc +0x7c
  subtarget index.
- Trap paths: none - no interr/swi; every invalid encoding returns 0.
- Evidence: `...\decomp\i196\dll_0x130001760_130001760_i196.dll.c`,
  parent `...\dll_0x130003e40_130003e40_i196.dll.c`, `logs\i196-thunks.txt`.

## Cross-checks

- Chosen callees: pic16 0x1300042c0, pic18 0x130001ce0 (mentioned once, never documented),
  tms32028 0x130005d80, 78k0 0x1300034d0, i196 0x130001760 - all grep-checked against the report
  and every ida-re evidence file; no behaviour collisions.
- Three of the six brief names are not separate DLLs: pic18 (family of pic.dll), mcs96 (i196.dll)
  and hexagon (not shipped). Only pic16, tms32028 and 78k0 ship under the brief's name.
- New trap codes: 0x2771 and 0x2772 (pic family-2 decoder). The other chosen bodies are trap-free.
