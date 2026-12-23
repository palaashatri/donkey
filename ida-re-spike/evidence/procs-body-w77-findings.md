# procs-body-w77 findings - six deeper init-chain callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w77 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(under `C:\Program Files\IDA Professional 9.3\procs\`), one function below the module's slot-[0]
LPH[6] notifier that no earlier wave documented as a subject, with behavior, offsets and trap
paths. Nothing else.

Method: private Ghidra 12.2 project `zerg-work/procs-body-w77/procsbodyw77` (six programs,
`-noanalysis` imports, 8 GB heap, JDK 25.0.5.103); decompiled by address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work\procs-body-w77\decomp\<module>\`. LPH[6] entries were independently re-read from the DLL
bytes with pefile (`read_lph.py`): st7 0x130002690, st9 0x1300065a0, st20 0x1300019c0, z8
0x130002d80, m740 0x1300020c0, m7700 0x130002f80 - all gate on param_2 == 0x59. Every candidate
address was screened against an index of all address-bearing lines of the report and every
`ida-re\evidence` text file (`corpus.py`; strict token-bounded match, cross-DLL numeric
collisions called out separately from same-DLL mentions). Addresses are image-base-relative (PE
base 0x130000000) and meaningful only inside their own module.

Direct-callee depth is exhausted for this module set (15+ earlier waves), so each subject is one
level below a documented case handler, reached from the notifier as noted per section.

## st7 - notifier FUN_130002d80 -> documented FUN_130001150 (ana, F532) -> chosen FUN_130001020 @ 0x130001020

- Behavior: operand-slot filler for an `op_t` during instruction analysis. `param_1` is the
  instruction record, `param_2` the operand record, `param_3` the operand variant and `param_4` a
  forced type. Variant 0: type byte `+1 = 2`, `+5 = 0`, `+2 = byte@insn+0x1a`, and the value at
  `+0x10` is the next instruction byte (`insn_get_next_byte`, thunk 0x130003df8). Variant 1: same
  fill, `+5 = 1`; when bit 1 of `insn+0x1c` is clear it sets bit 3, shifts the value left by 8,
  resets `+5 = 0` and ORs in a second byte, otherwise it sets bit 0 of `insn+0x1c`. Variant 2:
  `+1 = 3`, `+5 = 0` (no value). A nonzero `param_4`: unless variant 2 or `insn+0x1c` bit 1 is set,
  the type becomes 4; `insn+0x1c |= 4`; u16 at `+6` = `param_4`.
- Offsets: insn `+0x1a` size byte, `+0x1c` type-bit dword (bit 1 read; bits 0, 2 and 3 set);
  op_t `+1` type, `+2` flags byte, `+5` sub-type, `+6` u16 forced type, `+0x10` value qword.
- Trap paths: none - no `interr`/`swi`, no stack cookie; byte fetch is delegated to
  `insn_get_next_byte`.
- Collision check: 0x130001020 has one corpus hit (w23 call-site note "FUN_130001020 to fill
  operand slots"); no section and no body anywhere. Its sibling 0x130001100 (same parent,
  relative-address operand: `+1 = 7`, `+5 = 9`, value = `insn+8 + u16@insn+0x1a + next byte`) also
  has a single w23 call-site mention only.
- Evidence: `decomp/st7/dll_0x130001020_130001020_st7.dll.c`,
  `dll_0x130001100_130001100_st7.dll.c`, parent `dll_0x130001150_130001150_st7.dll.c`.

## st9 - notifier FUN_130006f80 -> documented FUN_130004510 (ana core, F681) -> chosen FUN_130003ed0 @ 0x130003ed0

- Behavior: per-operand data filler for the three operand slots (`op = insn+0x28/+0x50/+0x78`),
  switching on the operand type byte `op[1]`:
  - 0, 1, 3: nothing.
  - 2: `value = FUN_130003e40(insn, op)`; `insn_add_dref(insn, value, op[2], (param_4 ^ 1) + 2)`;
    `insn_create_op_data(insn, value, op[2], op[5])`.
  - 4 (memory): `set_immd(ea)`; `flags = get_flags_ex(ea, 0)`; if `op_adds_xrefs(flags, *op)` ->
    `insn_add_off_drefs(insn, op, 1, 0x80)`. Then, only when `getinf_flag(10, 0x200)`,
    `get_auto_state() == 0x28`, `!is_defarg(flags, *op)`, `u16@op+6 == 0x21e`, the instruction's
    `func_t` exists and its `+0x10` flags have bit 4 set: `insn_create_stkvar(insn, op, u16@op+0x10, 1)`,
    `op_stkvar(ea, *op)`, and when `insn+0x51 == 1` a regvar is looked up with
    `find_regvar(func, ea, ea+1, name_table[u16@insn+0x56])` (name table at `ph+0x38`); if found,
    `get_frame_var(...)`, `qsnprintf(buf, 0x14, &UNK_13000ad70, *(regvar+0x18))`,
    `set_tinfo_property4(...)`, `clear_tinfo_t(...)`.
  - 5: `set_immd(ea)`; `flags = get_flags_ex(ea, 0)`; `name = FUN_130006d00(proc, op+8)`; if a name
    was found and bit 0xb of the flags is clear -> `set_cmt(ea, name, 0)` (default text
    `&UNK_13000aecf`); if `op_adds_xrefs(flags, *op)` -> `insn_add_off_drefs(insn, op, 1, 0)`.
  - 6, 7 (near/far imm): `value = FUN_130003e40(insn, op)`; if `is_call_insn(insn)`: when
    `!func_does_return(...)` it clears `proc+0x124a`, cref type = `(op[1] == 7) + 0x10`; otherwise
    cref type = `(op[1] == 7) + 0x12`; `insn_add_cref(insn, value, op[2], type)`.
  - default: **`interr(0x275c)`** when `under_debugger` is not set, then **`swi(3)`** (INT3) in
    both branches.
  Epilogue: `FUN_1300087d0(cookie ^ frame)` = `__security_check_cookie`.
- Offsets: op_t `+1` type, `+2` flags, `+5`, `+6` u16 (0x21e check), `+8` name value,
  `+0x10` u16 stack offset; insn `+0x10` ea, `+0x51`, `+0x56` u16 register index; proc `+0x10`
  -> ph, `ph+0x38` register-name qword table, `proc+0x124a` flag byte; cookie `_DAT_1300120c0`
  (0x1300120c0).
- Trap paths: **`interr(0x275c)` + `swi(3)`** on an unknown operand type - 0x275c is absent from
  the report and all evidence, a NEW trap-map entry.
- Collision check: 0x130003ed0 has one corpus hit (w71 call-site note "calls FUN_130003ed0 with
  descriptor bits 2/3/4"); no section, no body.
- Evidence: `decomp/st9/dll_0x130003ed0_130003ed0_st9.dll.c`, parent
  `dll_0x130004510_130004510_st9.dll.c`.

## st20 - notifier FUN_130002070 -> documented FUN_1300014d0 (operand analyzer, F455) -> chosen FUN_130001300 @ 0x130001300

- Behavior: operand handler for one `op_t` slot. `param_1` is the processor object, `param_2` the
  instruction qword record, `param_3` the op_t and `param_4` a "defined" flag.
  - type `op[1] == 5` (immediate): when `param_4 == 0` it is fatal. Otherwise `set_immd(ea)`,
    `flags = get_flags_ex(ea, 0)`; when `!is_defarg(flags, *op)` and `(short)insn[3] == 4` it calls
    `set_op_type(ea, num_flag(), *op)`; finally when `op_adds_xrefs(flags, *op)` it calls
    `insn_add_off_drefs(insn, op, 1, 0)`.
  - any other type except 7 is fatal.
  - type 7 (near address): `target = *insn * 0x10 + qword@op+0x10`; cref type starts at 0x13; when
    `has_insn_feature((short)insn[3], 2)` it checks `func_does_return(target)` - a non-returning
    target clears `module+0xe4` and switches the cref type to 0x11; `insn_add_cref(insn, target,
    op[2], type)`.
- Offsets: op_t `+1` type, `+2` flags, `+0x10` displacement qword; insn record `[2]` ea, `[3]` itype
  u16 (low half); module `+0xe4` flag byte.
- Trap paths: **`interr(0x277e)` + `swi(3)`** for an immediate operand with the defined flag clear,
  and **`interr(0x2888)` + `swi(3)`** for any unsupported operand type - both only when
  `under_debugger` is unset, with the plain `swi(3)` otherwise. Neither code exists in the report
  or evidence: TWO NEW trap-map entries.
- Collision check: 0x130001300 has one corpus hit (w10 call-site note "emits operands through
  FUN_130001300 for bits 8 and 4"); no section, no body.
- Evidence: `decomp/st20/dll_0x130001300_130001300_st20.dll.c`, parent
  `dll_0x1300014d0_1300014d0_st20.dll.c`.

## z8 - notifier FUN_130003950 -> documented FUN_1300044d0 (ioport loader/SFR naming, F595/w43) -> chosen FUN_130003540 @ 0x130003540

- Behavior: interactive I/O-port and segment configuration prompter, called as
  `FUN_130003540(sub, 7, &mode)` from the ioport loader. It composes a menu in a 0x400-byte stack
  buffer - for each requested option (param_2 bits 0/1/2) one of
  `"\n<#Rename port and I/O registers#I/O ports:C>"`,
  `"\n<#Adjust the segments#Memory layout:C>"`,
  `"\n<#Create interrupt vectors and/or entry points#Interrupts:C>"`, then `">\n\n"` - seeded with
  the current answer mask from `*param_3`, and runs the dialog/parse helper FUN_130003410(text,
  &answers). Only when that returns nonzero it rewrites `*param_3`: bit 0 set or cleared from
  `answers & 1`, bit 1 from `answers & 2`, bit 2 from `answers & 4` (that last case stores
  `value | 4` and returns early); options not requested leave their bits untouched.
- Offsets: text buffer 0x400 bytes at `auStack_438`, write-end sentinel = address of the cookie
  slot `auStack_38`, answers u16 `auStack_448[0]`, `*param_3` option bitmask; `/GS` cookie
  `_DAT_13000a0c0`.
- Trap paths: any append past the cookie slot -> **`interr(0x208)`** + `swi(3)` (0x208 is the
  shared buffer-overflow code already in the trap map from sparc/pic16); epilogue
  `FUN_130004f20(cookie ^ frame)` - the module's check+`__report_gsfailure`, also decompiled here
  (`swi(0x29)` fast-fail with code 2, exception record 0x13000a1d0, context 0x13000a270,
  descriptor 0x130008448).
- Collision check: 0x130003540 has three corpus hits - a w43 call-site note for z8 and two
  decompiled copies of other DLLs' functions at the same numeric address (one is AVR's notifier
  FUN_130003920); no section, no body for z8.
- Evidence: `decomp/z8/dll_0x130003540_130003540_z8.dll.c`,
  `dll_0x130004f20_130004f20_z8.dll.c`, parent `dll_0x1300044d0_1300044d0_z8.dll.c`.

## m740 - notifier FUN_130002780 -> documented FUN_1300015a0 (operand analyzer, F595/w43) -> chosen FUN_1300016c0 @ 0x1300016c0

- Behavior: per-slot operand handler (`param_1` processor object, `param_2` instruction qword
  record, `param_3` op_t), with `flags = get_flags_ex(insn[2], 0)` fetched once. Switch on `op[1]`:
  - 0, 1: nothing.
  - 2: displacement class from `op+0x20`: 3 when bit 1 or bit 4 set, else 2 when bit 5 set, else 0;
    `target = *insn * 0x10 + qword@op+0x10` masked with the processor address mask
    `*(*(proc+0x20)+0x10)`; `insn_add_dref(insn, target, op[2], class)`, then
    `insn_create_op_data(insn, qword@op+0x10, op[2], op[5])`.
  - 4: `insn_add_off_drefs(insn, op, 1, 0x80)` when `op_adds_xrefs(flags, *op)`, then
    `insn_create_op_data` with the returned offset; silent return otherwise.
  - 5: `set_immd(insn[2])`; when `!is_defarg(flags, *op)` and the itype is 2 or 0x2c ->
    `set_op_type(insn[2], 0x11111101100000, *op)`; if `op_adds_xrefs(flags, *op)` ->
    `insn_add_off_drefs(insn, op, 1, 0)`.
  - 7: cref type 0x13; `target` masked as in case 2; when the itype is 0x24 and
    `func_does_return(target)` is false it clears `proc+0xe0` and uses type 0x11;
    `insn_add_cref(insn, target, op[2], type)`.
  - default: fatal.
- Offsets: op_t `+1` type, `+2` flags, `+5`, `+0x10` displacement qword, `+0x20` flag byte;
  insn record `[2]` ea, `[3]` itype; proc `+0x20` -> object with mask at `+0x10`, `+0xe0` flag.
- Trap paths: **`interr(0x2726)`** + `swi(3)` for any other operand type (plain `swi(3)` under the
  debugger). 0x2726 is absent from the report and all evidence - a NEW trap-map entry, joining the
  Mitsubishi family 0x2728/0x2729/0x272d/0x272e.
- Collision check: 0x1300016c0 has one corpus hit (w43 call-site note "it calls
  FUN_1300016c0(proc, insn, slot)"); no section, no body.
- Evidence: `decomp/m740/dll_0x1300016c0_1300016c0_m740.dll.c`, parent
  `dll_0x1300015a0_1300015a0_m740.dll.c`.

## m7700 - notifier FUN_130003930 -> documented FUN_130001010 (opcode fetch, F691/w75) -> chosen FUN_130001180 @ 0x130001180

- Behavior: descriptor operand decoder. Scans the 0x20-entry table at 0x130006f10 (8-byte
  entries: dword opcode, dword operand spec) for `u16@insn+0x18`; the matching spec dword (or 0
  when no entry matches) is handed with the entry pointer to the operand sub-decoder
  FUN_130001b90(insn, entry, spec). If that returns true, it records `insn+0x29 = 1`,
  `u16@insn+0x2e = (proc+0x104 != 0)` and `insn+0x2d = 1`. It then dispatches on the operand
  class (`param_3`, 0..0x1f) through the dword jump table at 0x1300017fc (offsets relative to
  the image base) to per-class handlers; a class >= 0x20 is fatal.
- Offsets: opcode table 0x130006f10 (0x20 x 8 bytes), jump table 0x1300017fc (0x20 dword
  entries), insn `+0x18` opcode word, `+0x29` op count, `+0x2d`/`+0x2e` operand flags; proc
  `+0x104` error flag byte.
- Trap paths: class >= 0x20 -> **`interr(0x272b)`** when `under_debugger` is not set, then
  **`swi(3)`**. 0x272b is absent from the report and all evidence - a NEW trap-map entry (sibling
  of m740's 0x2729 and m7700's own 0x272d/0x272e).
- Collision check: 0x130001180 has one corpus hit (w75 call-site note "FUN_130001180(proc, insn,
  descriptor+4) decodes the operands"); no section, no body. Sibling 0x130001880 (descriptor
  table lookup) likewise has one call-site mention only.
- Evidence: `decomp/m7700/dll_0x130001180_130001180_m7700.dll.c`, parent
  `dll_0x130001010_130001010_m7700.dll.c`.

## Cross-checks

- Six subjects, each one level below a documented case handler of its module's slot-[0] notifier
  (parents: st7 FUN_130001150 F532, st9 FUN_130004510 F681, st20 FUN_1300014d0 F455, z8
  FUN_1300044d0 F595/w43, m740 FUN_1300015a0 F595/w43, m7700 FUN_130001010 F691/w75). Direct
  callees of the notifiers themselves are exhausted for this module set after 15+ earlier waves.
- Collision screening: every chosen address has at most call-site-only mentions in the report and
  evidence corpus - st7 0x130001020 (w23), st9 0x130003ed0 (w71), st20 0x130001300 (w10), z8
  0x130003540 (w43; the other two hits are AVR decompiles at the same numeric address), m740
  0x1300016c0 (w43), m7700 0x130001180 (w75). None was ever a documented subject.
- Trap survey - five NEW interr codes in one wave: st9 0x275c, st20 0x277e and 0x2888, m740 0x2726,
  m7700 0x272b. All absent from the report and every evidence file (full-corpus token match,
  validated against the known codes 0x2729/0x272d as positive controls; the only 0x2888 look-alike
  is the longer data address 0x130022888). They extend the F696 trap-code index (61 distinct
  codes). z8's buffer guard uses the already documented shared code 0x208. The Mitsubishi trap
  family now spans 0x2726/0x2728/0x2729/0x272b/0x272d/0x272e.
- Shared templates: the st7/st9/st20/m740 subjects are all per-operand fillers switching on
  `op[1]` and calling the same ida.dll operand APIs (insn_create_op_data, insn_add_off_drefs,
  insn_add_dref/insn_add_cref, op_adds_xrefs, is_defarg) - four independent compilations of one
  operand-handling skeleton. z8's 0x130004f20 checker repeats the /GS block layout
  X / X+0x40 / X+0x110 / X+0x1b0 already documented for st7/st20/m740 (F695).
