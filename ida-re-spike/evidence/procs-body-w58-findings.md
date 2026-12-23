# procs-body-w58 findings - one level deeper in six processor-module bodies

Worker: procs-body-w58. Scope: `mipsb`, `mipsr`, `mipsrl`, `ppc_common`, `arm_common`, `riscv_common`.
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w58\ghidra` (programs `mips.dll`,
`ppc.dll`, `arm.dll`, `riscv.dll`, each imported with `-noanalysis` and analyzed in place); decompiled
output under `...\decomp\<module>\`. All addresses are image-base-relative (procs PE base
`0x130000000`).

## Shipping check (what exists)

`C:\Program Files\IDA Professional 9.3\procs` contains 69 DLLs. There is **no** `mipsb.dll`,
`mipsr.dll`, `mipsrl.dll`, `ppc_common.dll`, `arm_common.dll` or `riscv_common.dll`, and the strings
`ppc_common`/`arm_common`/`riscv_common` occur nowhere in the shipped procs binaries (the only
`_common` string in procs is the compiler helper `__ARM_common_switch8` in `arm.dll`).

- `mipsb`, `mipsr`, `mipsrl` are **subtargets of one module**, `procs\mips.dll` (single LPH at
  `0x130052010`, F347). LPH[3] `0x130043810` is the subtarget short-name pointer array and LPH[4]
  `0x1300438d0` the display-name array; index order is
  `0 mipsl, 1 mipsb, 2 mipsrl, 3 mipsr, 4 r5900l, 5 r5900b, 6 octeonl, 7 octeonb, 8 psp, 9 tx19al,
  10 tx19ab` (NULL-terminated at 11). Display names: 0 "MIPS series:MIPS little endian",
  1 "MIPS big endian", 2 "MIPS & RSP little endian", 3 "MIPS & RSP big endian". The current
  subtarget index is kept at processor `+0xb8` (notifier case 0x56, after matching `getinf_buf(1)`
  against `*(ph+0x18)`).
- `ppc_common` does not ship; `procs\ppc.dll` is the module (LPH `0x130067000`, LPH[4]
  "PowerPC big-endian").
- `arm_common` does not ship; `procs\arm.dll` is the module (LPH `0x130077770`, LPH[3]
  "-ARM710a", LPH[4] "ARM processors:ARM 710A").
- `riscv_common` does not ship; `procs\riscv.dll` is the module (LPH `0x130028000`, LPH[3]
  "riscv", LPH[4] "Risc-V").

Every chosen callee below was checked against the report and all `ida-re\evidence` files: none of the
six addresses occurs anywhere in them.

## mipsb (mips.dll subtarget 1) - callee FUN_13001d810 @ 0x13001d810

- Reached from the MIPS notify dispatcher `FUN_13001e4c0` (F416): case 2 at line 252
  (`uVar24 = FUN_13001d810((ulonglong)(uint)uVar24); setinf_flag(3,0x20,uVar24 & 0xff);`) and
  case 0x56 at line 610 (after `*(int *)(param_1 + 0xb8) = (int)uVar24;`).
- Behavior: **subtarget endianness predicate**. It switches on the subtarget index and returns 1
  for indices **1, 3, 5, 7, 10** (`mipsb`, `mipsr`, `r5900b`, `octeonb`, `tx19ab` - exactly the
  big-endian rows of the LPH[3] table) and 0 otherwise (`mipsl`, `mipsrl`, `r5900l`, `octeonl`,
  `psp`, `tx19al`). The result is stored as `inf_flag(3, 0x20)`, i.e. the database "big endian"
  flag, so mipsb and mipsr set it and mipsrl clears it.
- Offsets: input = subtarget index (processor `+0xb8`); output = `inf` flag `(3, 0x20)`.
- Trap path: index >= 0xb -> `interr(0x2761)` unless a debugger is attached, in which case
  `swi(3)` (NEW trap number, not in the report or any evidence file).
- Evidence: `decomp\mips\dll_0x13001d810_13001d810_mips.dll.c`,
  `dll_0x13001e4c0_13001e4c0_mips.dll.c`.

## mipsr (mips.dll subtarget 3) - callee FUN_13001cda0 @ 0x13001cda0

- Reached from `FUN_13001e4c0` case 4 line 266:
  `FUN_13001cda0(*param_3, (longlong)puVar27, 0, param_4);` with `puVar27 = *(ph)` at `+0x10`.
- Behavior: **16/32/64-bit addressing-mode selector** run after a binary file is loaded. It
  returns immediately unless `getinf(5) == 2` (input.file_format = binary) and a last segment
  exists. It tests capability bit `0x2000` of the ph dword at `+8` (64-bit addressing support):
  - flag argument 0: acts only when the bit is set - asks "The loaded binary file can be
    disassembled in two modes: 1. 64-bit mode 2. 32-bit mode ... as 64-bit code?", applies
    `setinf_flag(3,4, answer)` and `set_segm_addressing(seg, answer+1)` for every segment;
  - flag argument != 0 and bit clear: asks the 16/32-bit variant, applies
    `setinf_flag(3,4,0)`, `setinf_flag(3,2, answer)` and `set_segm_addressing(seg, answer)`;
  - flag argument != 0 and bit set: a three-way dialog
    `FUN_13001cfd0("~6~4-bit mode","~3~2-bit mode","~1~6-bit mode",1,...)` maps the choice to the
    same two inf flags and segment addressing bytes.
- Offsets: ph `+8` capability bit 0x2000; inf flags `(3,4)` = 64-bit, `(3,2)` = 32-bit; segment
  addressing byte via `set_segm_addressing`.
- Trap path: an unmapped mode value -> `interr(0xadd)` unless under a debugger, then `swi(3)`
  (0xadd is used by other modules' runtimes too, but this is its first procs-module sighting).
- Evidence: `decomp\mips\dll_0x13001cda0_13001cda0_mips.dll.c`,
  `dll_0x13001e4c0_13001e4c0_mips.dll.c`.

## mipsrl (mips.dll subtarget 2) - callee FUN_1300202d0 @ 0x1300202d0

- Reached from `FUN_13001e4c0` case 8 line 311:
  `FUN_1300202d0(param_1,(char *)*param_3,(uint)param_3[1],(ulonglong *)param_3[2],(char)param_3[4])`.
- Behavior: **MIPS options/cfg handler** (both the `-o` config path and the options dialog).
  It first builds the compact-ASE name list `MIPS16e`, `microMIPS`, `nanoMIPS`. For a named
  option it walks the 8-row cfgopt table `PTR_s_MIPS_STRICT_130044f90` (stride 5 qwords) and calls
  `cfgopt_t__apply3(row,0,value,out,proc)`; the special rows are:
  - `MIPS_DEFAULT_ABI` -> `FUN_13001fa30(proc, current_abi, ...)`, sets `+0x138 = 1` on success;
  - `MIPS_ENCODING` -> compares the encoding name and sets `+0x104` to 0 (MIPS16e), 1 (microMIPS)
    or 2 (nanoMIPS);
  - `MIPS_GP` -> `FUN_130020250(proc, value, flag)` (gp value at `+0x160`).
  With no name it builds the "MIPS specific options" dialog (HELP text; checkboxes for mnemonic
  register names, strict instruction formats, simplify instructions, prudent `lui` search,
  hidden `$at` modifications, simplify `$gp`) through `FUN_13001d010(..., FUN_13001f9d0,
  bitmask, &gp)`. On OK it rewrites the option bitfield at `+0xbc` (bits 0,1,2,4,5,6), restores
  `+0x78` (ABI/subtarget dword) and `+0x104` (encoding), sets the dirty byte `+0x138`, and installs
  the output format table at `*(ph+0x10)+0x38` (nanoMIPS table `PTR_DAT_130044320`, else by
  encoding/ABI). It also special-cases the "MIPSpro assembler" name (ash `+8`) to install
  `PTR_DAT_130044a18` at ash `+0x18`.
- Offsets: `+0xbc` option bits, `+0x78` ABI/subtarget dword, `+0x104` encoding, `+0x138` options
  dirty, `+0x160` gp; ph `+0x10` and `+0x38`; ash `+8`/`+0x18`.
- Trap paths: none in this body (no interr/swi; a cancelled dialog simply returns 0).
- Evidence: `decomp\mips\dll_0x1300202d0_1300202d0_mips.dll.c`,
  `dll_0x13001e4c0_13001e4c0_mips.dll.c`.

## ppc_common (does not ship; ppc.dll) - callee FUN_1300274b0 @ 0x1300274b0

- Reached from the PPC notify dispatcher `FUN_130024720` case 8 line 447:
  `FUN_1300274b0(param_1,(char *)*param_3,(ulonglong)*(uint *)(param_3 + 1),(ulonglong *)param_3[2],(char)param_3[4])`.
- Behavior: **PPC options handler** for the `PPC_*` cfg names.
  - `PPC_LISOFF` -> `+0x1d8` bit 0; `PPC_CREATE_SUBI` -> `+0x1d8` bit 1 (with `FUN_130027020`);
  - `PPC_ISA_SUPPORT` -> `+0x1cc` low nibble (SIMD family) and bit 0x20 (SPE); a bad nibble prints
    "Bad SIMD flags in ida.cfg; assuming AltiVec decoding.\n" (`FUN_13001bc60`);
  - `PPC_TOC` -> `FUN_130027aa0(proc, value, ...)` (TOC base, r2), `PPC_SDA_BASE` ->
    `FUN_1300279c0` (SDA base, r13), `PPC_MMIO_BASE` -> `FUN_130027930` (MMIO base);
  - `PPC_SDAREFS` -> int `+0x1d4`; `PPC_FIX_GNU_VLEADRELOC_BUG` -> byte `+0x22c`.
  With no name it shows the "PowerPC specific analyzer options" dialog: TOC/SDA/MMIO base
  (18 columns), AltiVec/SPE/VMX128/Paired-Singles radio group, ISA server checkbox, device
  chooser; the dialog result is written back to `+0x1cc`/`+0x1d8` and the bases through the three
  `FUN_130027*` appliers, then `inf(0x42)` is updated from `*(ph+0x78)`. Choosing more than one
  SIMD extension prints "AltiVec, SPE, VMX128, and Paired Singles extensions are mutually
  exclusive. Please choose one.".
- Offsets: `+0x1cc` ISA/SIMD flags dword, `+0x1d4` SDAREFS, `+0x1d8` u16 option bits, `+0x22c`
  VLE-reloc byte, `+0x1a8/+0x1b0/+0x1b8` TOC/SDA/MMIO bases; ph `+0x78`.
- Trap paths: none (warnings only, no interr/swi).
- Evidence: `decomp\ppc\dll_0x1300274b0_1300274b0_ppc.dll.c`,
  `dll_0x130024720_130024720_ppc.dll.c`.

## arm_common (does not ship; arm.dll) - callee FUN_130035dd0 @ 0x130035dd0

- Reached from the ARM notify dispatcher `FUN_130024870` case 0xbc3 line 225:
  `FUN_130035dd0((longlong *)param_3[2], (longlong *)*param_3, param_3[1]);`.
- Behavior: **record-vector serializer** into a byte qvector. A sibling accessor
  `FUN_130035b40` reads a blob from the `"$arm"` netnode at processor `+0xb0` (tag `0x173`) and
  hands it to `FUN_130035100`. The serializer writes a type
  byte 2, a dword `param_1[3]` and a short `param_1[1]` (record count), then for every 0x20-byte
  record at `*param_1`: a `pack_dq` delta of field `+0`, a delta of field `+8` against the previous
  record's field (reset to 0 when `param_1[3] & 0x10`), the type byte `field +0x18 + 1`, and a
  delta of field `+0x10`, with the running base advanced to the record's `+0`. Afterwards it
  appends five scalar qwords (`+0x40`, `+0x50`, `+0x58`, `+0x60`, `+0x68`), a short count from
  `+0x30` and that many qwords from the array at `+0x28`, each delta-packed against the running
  base. All appends go through `FUN_130006750` (capacity growth) + memcpy.
- Offsets: record array `+0`, record count `+8`, flags dword `+0x18` (bit 4), second array
  `+0x28`, second count `+0x30`, scalars `+0x40/+0x50/+0x58/+0x60/+0x68`; record stride 0x20 with
  fields `+0/+8/+0x10/+0x18`.
- Trap paths: none (no interr/swi).
- Evidence: `decomp\arm\dll_0x130035dd0_130035dd0_arm.dll.c`,
  `dll_0x130024870_130024870_arm.dll.c`, `dll_0x130035b40_130035b40_arm.dll.c`.

## riscv_common (does not ship; riscv.dll) - callee FUN_130014620 @ 0x130014620

- Reached from the RISC-V notify dispatcher `FUN_1300136c0` (vtable[0] of `PTR_FUN_130022a30`,
  F627): case 4 line 181 `FUN_130014620(param_1,'\x01',uVar11,param_4)` and case 5/0x56 line 314
  `FUN_130014620(param_1,'\0',pIVar17,param_4)`.
- Behavior: **ABI-name applier**. `get_abi_name()` is compared against the 8-row table at
  `0x130021f10` (stride 0x10): names `ilp32`, `ilp32f`, `ilp32d`, NULL, `lp64`, `lp64f`, `lp64d`,
  `lp64q`. On a match the row index is stored at processor `+0x78`; if the row's bitness byte
  (`+9`: 4 for rows 0-3, 8 for rows 4-7) equals the IDA bitness `*(*(ph+0x20)+0x18)` and the
  "apply" argument is set, it writes `setinf(0x40, row[+0xb])`, `setinf(0x41,8)`,
  `setinf(0x42,0x10)` and `setinf_flag(0x43,4,1)`. A bitness mismatch prints
  "ABI name '%s' is incompatible with IDA bitness, ignored\n"; no match prints "No ABI name\n"
  (name shorter than 2) or "ABI name '%s' is unknown, ignored\n", then falls back to
  `set_compiler(&local, 4, table_row_for_bitness)`.
- Offsets: processor `+0x78` ABI/subtarget index; ph `+0x20` -> bitness dword at `+0x18`;
  inf fields `0x40`, `0x41`, `0x42` and flag `(0x43,4)`.
- Trap paths: none (no interr/swi; all failures are formatted messages via FUN_1300135c0).
- Evidence: `decomp\riscv\dll_0x130014620_130014620_riscv.dll.c`,
  `dll_0x1300136c0_1300136c0_riscv.dll.c`, `dll_0x130012590_130012590_riscv.dll.c`,
  `dll_0x1300127c0_1300127c0_riscv.dll.c`.

## Cross-checks

- LPH[6] re-dumped in this project: mips `0x13001c8e0`, ppc `0x1300226d0`, arm `0x1300223a0`,
  riscv `0x130012590` - all match F347/F352/F344/F350.
- All four DLLs re-confirm the `param_2 == 0x59` init gate.
- New trap number: `0x2761` (mipsb endianness predicate). No other new trap; the remaining
  five callees contain no interr/swi.
