# procs-body-w2 findings - init-chain bodies of six processor modules

Worker: procs-body-w2. Scope: LPH[6] init bodies of sparc, hppa, s390, riscv, tricore, xtensa
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w2\ghidra` (procs-body-w2), decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w2\decomp\`.

Method: each DLL imported with -noanalysis, then processed (analysis on) and decompiled with
DecompileSelected.java by address; LPH tables re-dumped with DumpQwords.java to confirm LPH[6]
matches the report (F350/F352/F355); raw instruction listings via a private DisasmRange.java where
the decompiler lost a constant. All addresses are image-base-relative (PE base 0x130000000).

Common shape (confirms the F345/F369/F391/F395/F409 pattern): LPH[6] is
`(param_1, param_2) -> 0` unless `param_2 == 0x59`; on 0x59 it allocates a state object, stores
`get_ph()/get_ash()/get_eah()` at +0x10/+0x18/+0x20, writes a module vtable at +0, -1 sentinels at
+0x68/+0x78, and publishes the object. With these six (SPARC, HPPA, S390, TriCore, Xtensa new;
RISC-V re-confirmed) ten processor modules are now gate-checked, all on 0x59.

## SPARC - LPH 0x130013000, LPH[6] = 0x130008fb0 (FUN_130008fb0)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x130 (`qalloc_or_throw(0x130)`).
- Vtable: 0x130010008 at +0; entries [0]=FUN_1300095b0, [1]=FUN_1300091d0, followed by string data
  ("HELP\nSPARC specifications...").
- Handles: +0x10/+0x18/+0x20 = get_ph/get_ash/get_eah (same in all six modules).
- Distinctive fields: [+0x14] u16 = 2, [+0x15] = 1, [+0xa4] = 0, [+0x10c] dword = 1,
  [+0x108] dword = 0x30009360; two 0x38/0x40-byte opcode-table descriptors at +0xb0 and +0xd8
  (`{len 0x38, ptr &DAT_13000ff58, mask 0xd0400000006, len 0x40}` and
  `{len 0x38, ptr &DAT_13000fef0, mask 0xa200400000006, len 0x40}`), plus a stored callback
  FUN_130009470 at +0xe0. Module data: set_module_data(&DAT_1300131e0, obj).
- One level deeper - FUN_130009470 (stored fixup callback): reads a dword at the target and
  rewrites it as `((*(int*)(ctx+0x20) + *(int*)(ctx+0x18)) & 0x3ff) | (old & 0xffffe000)`, i.e. a
  displacement/relocation patcher that keeps the upper bits, returns 1. Evidence:
  `decomp\dll_0x130008fb0_130008fb0.c`, `decomp\dll_0x130009470_130009470.c`.

## HPPA - LPH 0x130011000, LPH[6] = 0x130007c30 (FUN_130007c30)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0xc8 (decompiled as `qalloc_or_throw(200)`).
- Vtable: 0x13000e3e0 at +0; entries [0]=FUN_130008070 (notify dispatcher), [1]=FUN_130007d70,
  then format data and the strings "_GLOBAL_OFFSET_TABLE_" / ".got".
- Handles: +0x10/+0x18/+0x20.
- Distinctive fields: -1 at +0x68, +0x78, +0xa0, +0xb8; u16 [+0x98] = 1; [+0x9c] = 0;
  [+0xc0] dword = 0xffffffff. Module data: set_module_data(&DAT_1300111e0, obj).
- One level deeper - FUN_130008070 (vtable[0], notify switch): case 0 does
  `netnode_check(param_1+0x78, "$ hppa", 0, 1)`, `read_ioports(...,"hpux.cfg",...)`, registers two
  custom fixups and two custom refinfos (&DAT_13000d298/&DAT_13000d300); case 1 unregisters them
  and calls `clr_module_data(DAT_1300111e0)`; case 8 handles the HPPA_SIMPLIFY / HPPA_MNEMONIC /
  HPPA_PSW_W options and prints "HP PA-RISC specific options"; case 0x60 converts netnode
  supvals for events. Evidence: `decomp\dll_0x130007c30_130007c30.c`,
  `decomp\dll_0x130008070_130008070.c`.

## S390 - LPH 0x130028a10, LPH[6] = 0x130004290 (FUN_130004290)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x80 (`MOV ECX,0x80; CALL ...` in the listing; `qalloc_or_throw(0x80)`).
- Vtable: 0x13001dff0 at +0; entries [0]=FUN_1300043e0 (notify dispatcher), [1]=FUN_130004380,
  followed by the string "UTF-32BE" and a pointer to "PC16BDL" data.
- Handles: +0x10/+0x18/+0x20.
- Distinctive fields: -1 at +0x68, dword [+0x78] = 0xffffffff, byte [+0x7c] = 0.
- DISTINCTIVE DEVIATION: S390 does NOT call set_module_data. The listing at 0x13000430d-0x130004319
  shows `MOV RAX,RBX; ...; RET` - LPH[6] returns the constructed object directly to its caller
  (all five other modules in this batch publish through set_module_data). Only module of the six
  with this shape.
- One level deeper - FUN_1300043e0 (vtable[0], notify switch): case 0/1 init/term hooks, case 4
  `add_encoding("UTF-32BE")` + `set_default_encoding_idx(4, idx)` (matches the vtable string),
  case 0xb assembler, case 0x13 disassembler, case 0x37 etc. Evidence:
  `decomp\dll_0x130004290_130004290.c`, `decomp\dll_0x1300043e0_1300043e0.c`.

## RISC-V - LPH 0x130028000, LPH[6] = 0x130012590 (FUN_130012590)

- Gate: `if (param_2 != 0x59) return 0;` (re-confirms F409)
- Object size: 0x200 (`qalloc_or_throw(0x200)`).
- Constructor: FUN_1300127c0(obj) - this is the one-level deeper callee; module data:
  set_module_data(&DAT_130028220, obj).
- Constructor details (extends F409): vtable 0x130022a30 at +0; second vtable 0x130022a20 at
  +0x80; self pointer at +0x90; dword [+0x78] = 8; u16 [+0x1d4] = 199; sentinel -1 at +0x68 and
  +0x98. Five 0x38-byte fixup-descriptor records, each followed by a 0x40-byte record and a
  handler: +0xa0 (&DAT_1300228c0, apply FUN_130014500, handler FUN_130013130 at +0xd0),
  +0xd8 ("GOT20", handler FUN_130013130 at +0x108), +0x110 ("LO12I", handler FUN_130013480 at
  +0x140), +0x148 ("LO12S", handler FUN_1300134d0 at +0x178), +0x180 (&DAT_1300229e8, handler
  FUN_130013000 at +0x1b0). Evidence: `decomp\dll_0x130012590_130012590.c`,
  `decomp\dll_0x1300127c0_1300127c0.c`.

## TriCore - LPH 0x130027000, LPH[6] = 0x1300192d0 (FUN_1300192d0)

- Gate: `CMP EDX,0x59; JNZ ...` -> returns 0 unless 0x59.
- Object size: 0x170 (`MOV ECX,0x170; CALL 0x13001c1ad` in the listing - the decompiler dropped
  the argument, so the size was read from the instruction stream).
- Vtables (three sub-objects in one allocation): +0 = 0x130022950 ([0]=FUN_13001a480 notify
  dispatcher, [1]=FUN_130019890); +0x80 = 0x1300228f0 (8 entries: FUN_130019830, LAB_130019dc0,
  FUN_1300173a0, LAB_13001a270, FUN_130019b00, FUN_13001a0e0, LAB_130015700, FUN_130019b60);
  +0x100 = 0x130022940 ([0]=FUN_13001a3a0, [1]=FUN_1300197f0).
- Handles: +0x10/+0x18/+0x20. Distinctive: self-references +0xd8 = obj+0x78, +0xe0 = obj,
  +0x110 = obj; -1 at +0x78 and +0x88; u16 [+0x158] = 1; dword [+0x168] = 0.
  Module data: set_module_data(&DAT_1300289f0, obj).
- One level deeper - FUN_13001a480 (primary vtable[0], notify switch): case 0
  `netnode_check(param_1+0x78, "$ tricore", 0, 1)`, register_custom_fixup and
  register_custom_refinfo(&DAT_130022518), `hook_event_listener(3, param_1+0x100, &LPH, 0)`,
  device config "tricore.cfg"; case 4 device selection; case 8 options TRICORE_REGISTER_TRACKING /
  TRICORE_DEVICE / TRICORE_IORESP ("Tricore options" help); case 99 dispatches through
  `(&PTR_FUN_1300224b0)[getinf(8)]`. Evidence: `decomp\dll_0x1300192d0_1300192d0.c`,
  `decomp\dll_0x13001a480_13001a480.c`.

## Xtensa - LPH 0x130013040, LPH[6] = 0x130007440 (FUN_130007440)

- Gate: `if (param_2 != 0x59) return 0;`
- Object size: 0x260 (`qalloc_or_throw(0x260)`).
- Vtable: 0x130010558 at +0; entries [0]=FUN_1300076f0 (notify dispatcher), [1]=FUN_130007590,
  followed by an instruction-format template string ("<~A~BI:9:0:::>:" style).
- Handles: +0x10/+0x18/+0x20.
- Distinctive fields: -1 at +0x68, +0x78, +0x248; dword [+0x250] = 0;
  dword [+0x254] = 0x3f7fb7ff (option mask); u16 [+0x258] = 0x100; byte [+0x25a] = 1.
  Module data: set_module_data(&DAT_130013180, obj).
- One level deeper - FUN_1300076f0 (vtable[0], notify switch): case 0
  `netnode_check(param_1+0x78, "$ xtensa options", 0, 1)` + FUN_130008760; cases 5/0x56 restore
  the default mask 0x3f7fb7ff and read option altvals -2/-3/-4 into +0x259/+0x25a/+0x250 - the
  same fields the init sets, so the init defaults and the option dispatcher are one mechanism.
  Evidence: `decomp\dll_0x130007440_130007440.c`, `decomp\dll_0x1300076f0_1300076f0.c`.

## Cross-checks and summary

- LPH[6] re-verified from the tables themselves for all six: sparc 0x130008fb0,
  hppa 0x130007c30, s390 0x130004290, riscv 0x130012590, tricore 0x1300192d0,
  xtensa 0x130007440 - all match F352/F355/F350. LPH[0] flags seen: 0x17, 0x19, 0x46, 0x48,
  0x1b, 0x47; LPH[2] = 0x0000000800000008 everywhere.
- Gate 0x59 now seen in ten distinct processor modules (ARM, x86, MIPS, PPC, RISC-V + these
  five new ones; RISC-V re-confirmed here).
- State-object sizes so far: S390 0x80, HPPA 0xc8, SPARC 0x130, TriCore 0x170, RISC-V 0x200,
  Xtensa 0x260, MIPS 0x278, ARM 0x2b0, x86 0x6f8.
- Pattern is uniform: base class fields at +0..+0x78 (vtable, API handles, zero block, -1
  sentinels), then module-specific tables/sub-vtables. S390 is the only observed exception to
  set_module_data publishing (returns the object instead).
