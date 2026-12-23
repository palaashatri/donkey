# procs-body-w14 findings - dsp56k, i196, kr1878, rl78, m16c (deeper), m32r (deeper)

Worker: procs-body-w14. Scope: LPH[6] init bodies of processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`. **lx is not a processor module** - there is no `procs\lx.dll`
(it is the LX loader, already covered in F413) - so it was substituted with `rl78.dll`, another procs DLL from
the folder. Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w14\ghidra`
(procs-body-w14), decompiled output under `...\decomp\`, logs under `...\logs\`, private helpers
`...\scripts\DisasmRange.java` (+ copies of DecompileSelected/DumpQwords). All addresses are
image-base-relative (PE base 0x130000000).

Method: six DLLs imported with -noanalysis, analyzed, then DecompileSelected.java by address; LPH tables
dumped with DumpQwords.java in this project for all six; instruction listings with DisasmRange.java where
the decompiler dropped a qalloc constant.

Common result: LPH[6] is `(param_1, param_2) -> 0` unless `param_2 == 0x59`, then allocates the module state
object, constructs it inline (get_ph/get_ash/get_eah at +0x10/+0x18/+0x20, module vtable at +0), and normally
publishes it with set_module_data. All six modules confirmed on 0x59.

## DSP56K - LPH 0x13002f6b0, LPH[6] = 0x1300160f0 (FUN_1300160f0)

- LPH dump: [0] 0x0000001c00000384 (flags 0x1c), [1] 0x0000000200010800, [2] 0x0000001800000018
  (instruction-unit 0x18/0x18 - matches the DSP56K invariant), [3] PTR_s_dsp56k_13001e898,
  [4] PTR_s_Motorola_DSP_5600x:Motorola_DSP_5_13001e8f8, [5] PTR_DAT_13001e880, [6] FUN_1300160f0.
- Gate: `if (param_2 != 0x59) return 0;`. Object size: 0x260 (`MOV ECX,0x260` at 0x1300160ff, read from
  the listing because the decompiler dropped the qalloc argument).
- Vtable: 0x13001eb48 at +0 ([0]=FUN_130016b30 notifier, [1]=FUN_1300163b0); embedded string data
  ("DATA", "XMEMSIZE") follows the two entries. Sub-vtable 0x13001eaf8 at +0x80 ([0]=FUN_130016370).
- Layout: +0x10/+0x18/+0x20 handles; +0x68 = -1; +0x88 = self pointer (obj+0x78); +0x90 = sub-vtable
  0x13001eaf8; +0xd8/qword = obj; +0xe8 = -1; +0xf0 = -1; memset 0x140 at +0x110; dword +0x250 = 0x10000;
  dword +0x254 = 0x10000; dword +0x258 = -1; byte +0x25c = 0. Module data: set_module_data(&DAT_13003d9cc, obj).
- Callee FUN_130016b30 (vtable[0], notifier): netnode `"$ dsp56k"` at +0x78. Case 2 writes the processor
  type through FUN_130017930 or refuses with "Sorry, processor type cannot be changed after loading"
  (returns -1). Case 4/8 use choose_ioport_device2/choose_ioport_device over the device-name qstring at
  +0x88 and persist it via netnode_supset tag 0x53. Case 5/0x56 reload it with netnode_qsupstr and match
  the current processor name against the list at `*(*(param_1+0x10)+0x18)` (interr(0x2860)/swi(3) trap on
  exhaustion). Case 0x60 is the one-time TLS conversion descriptor + cvt64_node_supval_for_event.
  Evidence: `decomp\dsp56k\dll_0x1300160f0_1300160f0.c`, `...\dll_0x130016b30_130016b30.c`.
- Deeper callee FUN_130017930 (called from cases 2 and 5): processor-type setter. Stores the type at
  +0x258, programs the per-type instruction widths into the processor object (`*(ph+0x10)` = 0x18 or 0x10,
  `*(ph+0x14)` = 0x10 for types 1/3, else 0x18) and selects the register/SFR table pointer `*(ph+0x60)`
  = DAT_13001e3a0, or DAT_13001e3d0 for type 1. Evidence: `decomp\dsp56k\dll_0x130017930_130017930.c`.

## I196 - LPH 0x13000b000, LPH[6] = 0x130003b10 (FUN_130003b10)

- LPH dump: [0] 0x0000001000000384 (flags 0x10), [1] 0x000000000001000b, [2] 0x0000000800000008,
  [3] PTR_s_80196_1300073c0, [4] PTR_s_Intel_196_series:Intel_80196_130007418,
  [5] PTR_DAT_1300073b0, [6] FUN_130003b10.
- Gate: `if (param_2 != 0x59) return 0;`. Object size: 0xa0 (`qalloc_or_throw(0xa0)`).
- Vtable: 0x130008fd0 at +0 ([0]=FUN_130003e40 notifier, [1]=FUN_130003c30); the bytes after the table
  are "CODE" and the format string `%s` ("%s\0IN TM..." packed as qwords).
- Layout: +0x10/+0x18/+0x20 handles; +0x68 = -1; +0x78 = 0; dword +0x80 = 1; dword +0x84 = 2;
  dword +0x88 = 3; dword +0x8c = 4; qword +0x90 = 5; dword +0x98 = 5.
- **DEVIATION: no set_module_data** - the object is returned directly (joins S390, i860, ia, m65,
  tms320c1/c5, unsp, xa, sam8) **and no netnode at all** - the notifier has zero netnode calls
  (grep of the decompiled body: none), so I196 is the first module seen with neither a netnode namespace
  nor set_module_data.
- Callee FUN_130003e40 (vtable[0], notifier): a plain switch without netnode use. Case 2 selects a dword
  from a per-subtarget array at +0x80 indexed by the current config index; case 4 walks a 0x30-stride
  descriptor table at 0x130008d00, creating names/data for every mapped address of each entry
  (set_segm_class of the first segment, getinf(0xc) base, is_mapped check, create_data / set_name /
  set_cmt); case 0x19 writes getinf(0xc) into the selector table; case 0x56 maps the processor-name list
  index to +0x7c and toggles flag bit 1 of `*(ph+8)` when the index is 2. Evidence:
  `decomp\i196\dll_0x130003b10_130003b10.c`, `...\dll_0x130003e40_130003e40.c`.
- Deeper callee FUN_130003cf0 (called from cases 4 and 0x56): reads the current processor name with
  getinf_buf(1) and linearly matches it against the name list at `*(param_1+0x18)` (skipping a leading
  '-'), returning the index; a NULL list entry raises interr(0x2860), swi(3) under a debugger - the same
  processor-name-match idiom as dsp56k and m32r. Evidence: `decomp\i196\dll_0x130003cf0_130003cf0.c`.

## KR1878 - LPH 0x130009000, LPH[6] = 0x1300036b0 (FUN_1300036b0)

- LPH dump: [0] 0x0000002f00000384 (flags 0x2f), [1] 0x0000000200010801, [2] 0x0000000800000010
  (instruction-unit pair 16/8), [3] PTR_s_kr1878_130007478, [4] PTR_s_Angstrem_KR1878:Angstrem_KR1878_130007490,
  [5] PTR_DAT_130007460, [6] FUN_1300036b0.
- Gate: `if (param_2 != 0x59) return 0;`. Object size: 0xc8 (`qalloc_or_throw(200)` - decimal in source).
- Vtable: 0x1300074d0 at + ([0]=FUN_130003990 notifier, [1]=FUN_1300037e0); the qwords after it are the
  embedded source string "kr1878.c" and "g\0\0MEM".
- Layout: +0x10/+0x18/+0x20 handles; +0x68 = -1; +0x78 = 0 (sub-object used by the notifier); +0xa8 = -1
  (netnode); +0xb0 = -1; +0xb8 = 0; byte +0xc0 = 0. Module data: set_module_data(&DAT_13000a504, obj).
- Callee FUN_130003990 (vtable[0], notifier): netnode `"$ kr1878"` at **+0xa8** - a deviation from the
  usual +0x78 - also opened in case 0x5f and written by case 0x60 (netnode_supset tag 0x53 of the device
  name; netnode_supdel on reset). Case 0 additionally sets inf flag 0x400 via setinf_flag(0x2c,0x400,1).
  Case 4 adds entry points at getinf(0x13)+{0,1,2,3,6,7} named HRESET/STOVF/TIMER/PORTA/PORTB when loaded.
  Case 1 destroys the +0x78 sub-object (FUN_130004200 + qfree) and clears module data. Evidence:
  `decomp\kr1878\dll_0x1300036b0_1300036b0.c`, `...\dll_0x130003990_130003990.c`.
- Deeper callee FUN_130004110 (called when the device name is loaded or resupplied): `read_ioports(...,
  "kr1878.cfg", 0)` fills the ioport table at +0x78 (count +0x80, 0x58-byte records), then for each record
  it computes the address as base+offset, resolves the current name at that EA and rewrites it: the old
  name is renamed to a placeholder and the register name is applied (set_cmt fallback when set_name fails).
  Evidence: `decomp\kr1878\dll_0x130004110_130004110.c`.

## RL78 - LPH 0x13000d000, LPH[6] = 0x1300057e0 (FUN_1300057e0)

- LPH dump: [0] 0x0000004900000384 (flags 0x49), [1] 0x000000010002400b, [2] 0x0000000800000008,
  [3] PTR_DAT_13000a800, [4] PTR_s_Renesas_Electronics_RL78_series:_13000a818,
  [5] PTR_DAT_13000a7f0, [6] FUN_1300057e0.
- Gate: `if (param_2 != 0x59) return 0;`. Object size: 0xe8 (`MOV ECX,0xe8` at 0x1300057ef, from the listing).
- Vtable: 0x13000aa50 at + ([0]=FUN_130005f50 notifier, [1]=FUN_130005ac0); the next qword is the netnode
  name bytes "$ rl78". Sub-vtable 0x13000aa00 at +0x80 ([0]=FUN_130005a80).
- Layout: +0x10/+0x18/+0x20 handles; +0x68 = -1; +0x88 = self pointer (obj+0x78); +0x90 = sub-vtable
  0x13000aa00; +0xe0 = obj. Module data: set_module_data(&DAT_13000d230, obj).
- Callee FUN_130005f50 (vtable[0], notifier): netnode `"$ rl78"` at +0x78. Case 0 also clears inf flag
  0x20 (setinf_flag(3,0x20,0)); case 4 chooses the ioport device over the qstring at +0x88, persists it
  with netnode_supset tag 0x53 and maps 0xf1000..0x6ffff with add_mapping (SFR window); case 5/0x56
  reloads the name with netnode_qsupstr and re-applies it via FUN_130005b30; case 0x19 fills the selector
  table (three entries: 0xf, 0, 0). Evidence: `decomp\rl78\dll_0x1300057e0_1300057e0.c`,
  `...\dll_0x130005f50_130005f50.c`.
- Deeper callee FUN_130005b30 (called from cases 4/5/0x56): applies the chosen device. If the name is not
  "NONE" it fetches the device description through vtable+0x48 into a 0x104-byte buffer, clears the old
  ioport table (+0x20), stores the caller's flag word at +0x50 when vtable+0x10 says the device is usable,
  and reloads it with read_ioports(param_1+4, name, description, callback table PTR_FUN_13000a8b8). Same
  source shape as m16c FUN_130011e80 and m32r FUN_130003780. Evidence:
  `decomp\rl78\dll_0x130005b30_130005b30.c`.

## M16C (deeper) - LPH 0x130024330, LPH[6] = 0x130010950 (FUN_130010950)

- LPH dump: [0] 0x0000003e00000384 (flags 0x3e), [1] 0x0000000000000006, [2] 0x0000000800000008,
  [3] PTR_s_m16c60_130016e00, [4] PTR_s_Renesas_M16C_Series:Renesas_M16C_130016e80,
  [5] PTR_DAT_130016df0, [6] FUN_130010950.
- Entry re-read (F435 first recorded this object): gate 0x59; qalloc_or_throw(0x218); vtable 0x130017138
  at + ([0]=FUN_130011050 notifier, [1]=FUN_130010c90); sub-vtable 0x1300170e8 at +0x80; netnode name bytes
  "$ m16c" after the main table; set_module_data(&DAT_130024480, obj). Layout extras: memset 0x103 at +0xe9,
  dword +0x1ec, +0x1f0 = custom data type id, +0x1f4 = custom data format id, +0x1f8 = -1, dword +0x208 = -1,
  dword +0x210 = 0 (copied from +0xd0 at notifier entry), u16 +0x214 = 0.
- SECOND-LEVEL CALLEE (new): FUN_130011050 notifier - netnode `"$ m16c"` at +0x78; case 0 registers a custom
  data type (&DAT_130016ab0) and format (&DAT_130016b10) and attaches them; case 2 accepts subtargets 0..6
  into +0x1ec and otherwise interr(0x285f)/swi(3); case 4 creates the SFR segment (add_segm_ex with
  selector, 0x400 bytes, name at &DAT_130017150) when missing and then FUN_130011e80(plVar1,name,7);
  cases 0x22/0x23/0x26 gate opcode families by `*(*param_3+0x18)` ranges.
- Deeper callee FUN_130011e80 (SFR/device installer, called from case 4): stores the device name into the
  qstring at +0x88, netnode_supset tag 0x53, and unless the name is "NONE" fetches the description via
  vtable+0x48 and reloads the ioport table with read_ioports (callback table at local_148). Evidence:
  `decomp\m16c\dll_0x130010950_130010950.c`, `...\dll_0x130011050_130011050.c`,
  `...\dll_0x130011e80_130011e80.c`.

## M32R (deeper) - LPH 0x13000c000, LPH[6] = 0x130003420 (FUN_130003420)

- LPH dump: [0] 0x0000002500000384 (flags 0x25), [1] 0x000000020001000e, [2] 0x0000000800000008,
  [3] PTR_DAT_130009450, [4] PTR_s_Mitsubishi_32-BIT_family:Mitsubi_130009468,
  [5] PTR_DAT_130009440, [6] FUN_130003420.
- Entry re-read (F447/F462 first recorded this object): gate 0x59; qalloc_or_throw() -> 0xf8
  (`MOV ECX,0xf8` at 0x13000342f, from the listing); vtable 0x1300096c0 at + ([0]=FUN_130003d00
  notifier, [1]=FUN_130003710); sub-vtable 0x130009670 at +0x80; +0xe0 = obj; +0xe8 = 3; byte +0xf0 = 0;
  set_module_data(&DAT_13000c140, obj). The qwords after the main table are the help text "HELP\nMitsubishi ...".
- SECOND-LEVEL CALLEE (new): FUN_130003d00 notifier - netnode `"$ m32r"` at +0x78; case 0 sets inf flag 0x20
  (setinf_flag(3,0x20,1)); case 4 chooses "m32r.cfg" device, persists it (tag 0x53), calls FUN_130003780 and
  persists the option dword +0xe8 as tag 0x41, selecting the ph+0x38 table (PTR_DAT_1300090a0 synthetic
  vs PTR_DAT_130008ec0); case 8 runs the "Mitsubishi 32-Bit (m32r) related options" dialog
  (FUN_130003940) with callback FUN_130003a40 and stores the two option bits back into +0xe8; case 0x56
  matches the processor name list and interr(0x2860)/swi(3) traps on exhaustion.
- Deeper callee FUN_130003a40 (options-dialog callback, one level past F462's FUN_130003780): re-runs
  choose_ioport_device("m32r.cfg"), updates the device-name qstring, netnode_supset tag 0x53, then calls
  FUN_130003780(obj+0x80, 0) to reinstall the ioports. Evidence:
  `decomp\m32r\dll_130003420_130003420.c`, `...\dll_0x130003d00_130003d00.c`,
  `...\dll_0x130003780_130003780.c`, `...\dll_0x130003a40_130003a40.c`.

## Cross-checks and summary

- LPH[6] re-dumped from the tables in this private project for all six: dsp56k 0x1300160f0,
  i196 0x130003b10, kr1878 0x1300036b0, rl78 0x1300057e0, m16c 0x130010950, m32r 0x130003420.
- Gate 0x59 seen again in all six decompiled bodies (repeats for m16c/m32r; new for dsp56k, i196, kr1878,
  rl78).
- State sizes: dsp56k 0x260, i196 0xa0, kr1878 0xc8, rl78 0xe8, m16c 0x218 (re-confirmed), m32r 0xf8
  (re-confirmed).
- Notifier netnodes: dsp56k "$ dsp56k" (+0x78), i196 none, kr1878 "$ kr1878" (+0xa8 - deviation),
  rl78 "$ rl78" (+0x78), m16c "$ m16c" (+0x78), m32r "$ m32r" (+0x78).
- Deviations: i196 has no netnode and no set_module_data (returns the object); kr1878 puts the netnode at
  +0xa8 instead of +0x78.
- Traps: interr(0x2860)/swi(3) processor-name exhaustion in dsp56k, i196 and m32r; interr(0x285f)/swi(3)
  invalid m16c subtarget; dsp56k "processor type cannot be changed after loading" refusal.
- Deeper callees: dsp56k FUN_130017930 (processor-type setter), i196 FUN_130003cf0 (processor-name index),
  kr1878 FUN_130004110 (ioport names from kr1878.cfg), rl78 FUN_130005b30 (device apply), m16c
  FUN_130011e80 (SFR/device installer), m32r FUN_130003a40 (options callback -> FUN_130003780).
