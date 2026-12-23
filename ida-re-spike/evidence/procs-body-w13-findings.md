# procs-body-w13 findings - pdp11, sh3, and deeper callees for xtensa/tricore/sparc/s390

Worker: procs-body-w13. Scope: LPH[6] init bodies of six processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w13\ghidra` (procs-body-w13), decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w13\decomp\`, logs under `...\logs\`, private helper
`...\scripts\DisasmRange.java`. All addresses are image-base-relative (PE base 0x130000000).

Method: six DLLs imported with -noanalysis, analyzed, then DecompileSelected.java by address;
LPH tables re-dumped with DumpQwords.java in this project for all six modules; instruction
listings with DisasmRange.java where the decompiler dropped a constant.

Common result: LPH[6] is `(param_1, param_2) -> 0` unless `param_2 == 0x59`, then allocates the
module state object, constructs it inline (API handles get_ph/get_ash/get_eah at +0x10/+0x18/+0x20,
module vtable at +0), and publishes it with set_module_data. All six modules confirmed on 0x59.

## PDP-11 - LPH 0x130008000, LPH[6] = 0x130002fc0 (FUN_130002fc0)

- LPH dump: [0] 0x0000000600000384 (flags 6), [1] 0x0000000200020140, [2] 0x0000000800000008,
  [3] PTR_s_PDP11_130006240, [4] PTR_s_DEC_series:DEC_PDP-11_130006258, [5] PTR_DAT_130006230,
  [6] FUN_130002fc0.
- Gate: `if (param_2 != 0x59) return 0;` Object size: 0x98 (`qalloc_or_throw(0x98)`).
- Vtable: 0x130006370 at +0; dumped entries [0]=FUN_1300031c0 (notifier), [1]=FUN_1300030d0
  (deleting dtor: resets vtable to 0x130006360, remove_event_listener, qfree unless flags&4),
  followed by string data ("$ pdp11- overlay translations").
- Layout: +0x10/+0x18/+0x20 = get_ph/get_ash/get_eah; +0x68 = -1; +0x78 = -1 (netnode);
  dword +0x80 = -1; dword +0x84 = 0; u16 +0x88 = 0; byte +0x8c = 0; dword +0x8e = -1.
  Module data: set_module_data(&DAT_130008140, obj).
- Callee FUN_1300031c0 (vtable[0], notifier): netnode `"$ pdp-11 overlay translations"` at +0x78.
  Cases 0/0x5f: netnode_check. Case 1: clr_module_data(DAT_130008140). Cases 5/0x56: restore
  options from altval tag 0x41, keys -1/-2/-3/-5 -> u16 +0x88/+0x84/+0x86 and dword +0x80.
  Case 3000: hands back the two interior object addresses (`*param_3 = obj+0x80`,
  `param_3[1] = obj+0x78`). Cases 10/0xb/0xc/0xd/0xe/0x11/0x12/0x13/0x14/0x19 are the usual
  assembler/disassembler/analyzer helpers (0x19 writes find_selector(getinf(0xe)) into the
  selector table at `*(get_ph()+0x44)`). Case 0x60: one-time TLS init of five supval conversion
  descriptors (tag 0x241 / 0x2241, keys -1..-5) then cvt64_node_supval_for_event(...,5).
  Evidence: `decomp\pdp11\dll_0x130002fc0_130002fc0.c`, `...\dll_0x1300031c0_1300031c0.c`,
  `...\dll_0x1300030d0_1300030d0.c`.

## SH3 - LPH 0x130011b40, LPH[6] = 0x130008560 (FUN_130008560)

- LPH dump: [0] 0x0000001200000384 (flags 0x12), [1] 0x0000000200804007,
  [2] 0x0000000800000008, [3] PTR_DAT_13000d8f0, [4] PTR_s_Renesas:Renesas_SH-3_(little_end_13000d940,
  [5] PTR_DAT_13000d868, [6] FUN_130008560.
- Gate: `CMP EDX,0x59; JNZ` -> 0 unless 0x59. Object size: 0xc68 (`MOV ECX,0xc68` at
  0x130008573, read from the listing because the decompiler dropped the argument).
- Vtables: main 0x13000dbe0 at +0 ([0]=FUN_130009040 notifier, [1]=FUN_130008910 deleting dtor,
  then "sh3.cfg"); sub-vtable 0x13000db80 at +0x78; sub-vtable 0x13000dbd0 at +0xe0.
- Layout: self pointers +0xd0 = obj+0xf8, +0xd8 = obj, +0xf0 = obj; +0x100 u16 = 0;
  dword +0x104 = 0, +0x108 = 1, +0x10c = 2, +0x110 = 3, +0x114 = 4, +0x118 = 1; dword +0xc60 = 0;
  memcpy of 0xb40 bytes from &PTR_DAT_130011000 to +0x120, then `*(get_ph()+0x70) = obj+0x120`.
  Module data: set_module_data(&DAT_130011d60, obj).
- Callee FUN_130009040 (vtable[0], notifier): netnode `"$ sh3 additional info"` at **+0xf8**
  (not +0x78 - a deviation from the usual base-class slot). Case 0 also does
  hook_event_listener(3, obj+0xe0, LPH, 0). Case 1: unhook, FUN_130008d90(obj+0x98),
  clr_module_data(DAT_130011d60). Case 2: stores the subtarget dword at +0x118, then
  FUN_13000a1e0 / FUN_130009de0(obj+0x78, 0). Case 4: device setup FUN_130008c10 ->
  FUN_130008c50 -> FUN_130009e30. Cases 5/0x56: altval tag 0x41 key -3 -> u16 +0x100, device
  name via netnode_qsupstr(**(obj+0xd0), obj+0x80, -1, 0x53) -> FUN_1300089a0. Case 8: options
  dialog (HELP text "SuperH specific analyzer options", SH3_INLINE_IMMVALS / SH3_DONT_INLINE_IMM,
  device chooser) persisted as supset tag 0x41 key -3. Case 0x56 additionally matches the
  processor name against the string list at `*(*(obj+0x10)+0x18)` and TRAPS with interr(0x2860),
  swi(3) under a debugger, when the list is exhausted. Case 0x60: one-time TLS init of four
  conversion descriptors (tags 0x53/-1, 0x241/-3, 0x2241/0, 0x2243/0) then
  cvt64_node_supval_for_event(...,4).
  Evidence: `decomp\sh3\dll_0x130008560_130008560.c`, `...\dll_0x130009040_130009040.c`,
  `...\dll_0x130008910_130008910.c`.

## Xtensa (deeper) - LPH 0x130013040, LPH[6] = 0x130007440 (FUN_130007440)

- LPH dump re-confirmed in this project: [0] 0x0000004700000384 (flags 0x47),
  [1] 0x000000020000002f, [2] 0x0000000800000008, [3] PTR_s_XTENSA_130010498,
  [4] PTR_s_Tensilica..., [5] PTR_DAT_130010488, [6] FUN_130007440.
- Entry (re-read here): gate 0x59; qalloc_or_throw(0x260); vtable 0x130010558;
  +0x10/+0x18/+0x20 handles; set_module_data(&DAT_130013180, obj). Notifier = vtable[0]
  FUN_1300076f0 (F428: "$ xtensa options" node; option mask at +0x254).
- SECOND-LEVEL CALLEE (new): FUN_130008110 - the case-8 options dialog, called from
  FUN_1300076f0. With param_2 == 0 it builds a three-entry qvector of instruction-set selector
  names ("NONE", "WINDOWED", "CALL0"), snapshots the four option dwords (+0x250 mask index,
  +0x254 mask, +0x259 windowed-registers, +0x25a), decodes the mask with FUN_130007df0 into four
  selection indices, and runs the dialog FUN_1300075f0 with the template "Xtensa Options" (region
  and memory protection, three floating-point variants, two groups of optional instructions) and
  callback FUN_130007bc0. On OK it rebuilds +0x254 bit by bit from the selections, clamps the
  config index +0x250 to >= 0, writes +0x259/+0x25a, reinstalls the instruction-format table
  (FUN_130008760) and persists with FUN_130007d20 when the changed flag is set. With param_2 != 0
  it returns 1. Evidence: `decomp\xtensa\dll_0x130007440_130007440.c`,
  `...\dll_0x1300076f0_1300076f0.c`, `...\dll_0x130008110_130008110.c`.

## TriCore (deeper) - LPH 0x130027000, LPH[6] = 0x1300192d0 (FUN_1300192d0)

- LPH dump re-confirmed: [0] 0x0000001b00000384 (flags 0x1b), [1] 0x0000000300004007,
  [2] 0x0000000800000008, [3] PTR_s_TRICORE_1300224d0, [4] PTR_s_TRICORE_series:Infineon...,
  [5] PTR_DAT_130022490, [6] FUN_1300192d0.
- Entry (re-read here): `CMP EDX,0x59; JNZ` gate; `MOV ECX,0x170` size; vtables 0x130022950 at +0,
  0x1300228f0 at +0x80, 0x130022940 at +0x100; set_module_data(&DAT_1300289f0, obj).
  Notifier = vtable[0] FUN_13001a480 (F428: "$ tricore" node, HIGHA16 fixup/refinfo).
- SECOND-LEVEL CALLEE (new): FUN_130019950 - the device ioport materializer, called from
  FUN_13001a480 cases 4/5/0x56 as FUN_130019950(obj+0x80, 0x80000007). If the device name
  (param_1[1]/[2]) is not "NONE" it fetches the device description through vtable+0x48 into a
  0x104-byte buffer, clears +0x40, asks vtable+0x10 whether the device is usable and stores the
  caller's flag word at +0x50 accordingly, frees the old ioport table (+0x20/+0x30), then
  read_ioports(param_1+4, param_1+1, description, &{&PTR_FUN_1300227a8, param_1}) reloads it.
  Finally it walks the param_1[5] ioport records (0x58 bytes each) and calls vtable+0x20 for
  each with the register name and port name, i.e. it installs the per-device register names into
  the processor module. Returns 1 in all paths. Evidence:
  `decomp\tricore\dll_0x1300192d0_1300192d0.c`, `...\dll_0x13001a480_13001a480.c`,
  `...\dll_0x130019950_130019950.c`.

## SPARC (deeper) - LPH 0x130013000, LPH[6] = 0x130008fb0 (FUN_130008fb0)

- LPH dump re-confirmed: [0] 0x0000001700000384 (flags 0x17), [1] 0x0000001201803806,
  [2] 0x0000000800000008, [3] PTR_s_sparcl_13000ff78, [4] PTR_s_SPARC_series:SPARC_little_endian,
  [5] PTR_DAT_13000fdf8, [6] FUN_130008fb0.
- Entry (re-read here): gate 0x59; qalloc_or_throw(0x130); vtable 0x130010008;
  set_module_data(&DAT_1300131e0, obj). Notifier = vtable[0] FUN_1300095b0 (F428: "$ sparc" node,
  LO10/HI22 fixups and refinfos, interr(0x2860) trap).
- SECOND-LEVEL CALLEE (new): FUN_13000a0c0 - the case-8 options handler, also reached from
  case 8 of FUN_1300095b0. With a NULL name it snapshots option bits +0xa0, folds in
  getinf_flag(0xb,4), and opens the dialog FUN_130009270 with the "SPARC specific options" HELP
  text (strict instruction formats / simplify instructions / architecture V8) and callback
  FUN_130009ef0; on OK it rewrites bits 0, 1 and 3 of +0xa0 and, when the changed flag is set,
  persists the u16 as netnode_supset(obj+0x78, -1, 8 bytes, tag 0x41). With a name it walks the
  three 5-qword cfgopt records at &PTR_s_SPARC_STRICT_13000fe10 ("SPARC_STRICT",
  "SPARC_SIMPLIFY", "SPARC_V8"), applies the matching one with cfgopt_t__apply3 and persists the
  result; unknown names return 1. Evidence: `decomp\sparc\dll_0x130008fb0_130008fb0.c`,
  `...\dll_0x1300095b0_1300095b0.c`, `...\dll_0x13000a0c0_13000a0c0.c`.

## S390 (deeper) - LPH 0x130028a10, LPH[6] = 0x130004290 (FUN_130004290)

- LPH dump re-confirmed: [0] 0x0000004600000384 (flags 0x46), [1] 0x0000000000022007,
  [2] 0x0000000800000008, [3] PTR_s_s390x_13001df60,
  [4] PTR_s_IBM_zSeries:System/390x_(64-bit)_13001df88, [5] PTR_DAT_13001df50,
  [6] FUN_130004290.
- Entry (re-read here): gate 0x59; qalloc_or_throw(0x80); vtable 0x13001dff0; NO set_module_data
  (the object is returned directly - the deviation first recorded in F414/F434).
  Notifier = vtable[0] FUN_1300043e0 (F428: no netnode; PC16BDL/PC32BDL fixups; UTF-32BE
  default encoding).
- SECOND-LEVEL CALLEE (new): FUN_1300045a0 - the case-0 registration helper. It registers the
  two custom fixup records &DAT_13001e010 and &DAT_13001e050 and stores the returned indices at
  u16 +0x78 and +0x7a (its case-1 counterpart FUN_1300045d0 unregisters them). This is the whole
  init-time work of the S390 notifier; the records themselves are the PC16BDL/PC32BDL field
  descriptors already described in F428. Also decompiled here: vtable[1] FUN_130004380 is the
  deleting destructor (vtable -> 0x13001dfe0, remove_event_listener, qfree unless flags&4).
  Evidence: `decomp\s390\dll_0x130004290_130004290.c`, `...\dll_0x1300043e0_1300043e0.c`,
  `...\dll_0x1300045a0_1300045a0.c`, `...\dll_0x130004380_130004380.c`.

## Cross-checks and summary

- LPH[6] re-dumped from the tables in this private project for all six: pdp11 0x130002fc0,
  sh3 0x130008560, xtensa 0x130007440, tricore 0x1300192d0, sparc 0x130008fb0, s390 0x130004290
  - all six match the descriptors in F352/F355 and the init entries in F414/F434.
- Gate 0x59 seen again in all six (0x59 total is now 57+6 module checks across the swarm, with
  repeats; the distinct-ISA count is unchanged since these six were already counted).
- State sizes confirmed here: pdp11 0x98 (new), sh3 0xc68 (new), xtensa 0x260, tricore 0x170,
  sparc 0x130, s390 0x80.
- Notifier netnodes: pdp11 "$ pdp-11 overlay translations" (+0x78), sh3 "$ sh3 additional info"
  (+0xf8 - deviation), xtensa "$ xtensa options" (+0x78), tricore "$ tricore" (+0x78), sparc
  "$ sparc" (+0x78), s390 none.
- New second-level callees: xtensa FUN_130008110 (options dialog + mask rebuild), tricore
  FUN_130019950 (device ioport/register materializer), sparc FUN_13000a0c0 (options dialog /
  cfgopt apply), s390 FUN_1300045a0 (fixup registration).
- Traps: only SH3's interr(0x2860)/swi(3) (processor-name list exhausted) in this batch.
