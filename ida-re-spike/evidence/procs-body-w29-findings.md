# procs-body-w29 findings - deeper notifier callees for arm, mips, pc, sparc, s390, hppa

Worker: procs-body-w29. Scope: one notifier callee per module for **arm, mips, pc (x86), sparc, s390, hppa**
under `C:\Program Files\IDA Professional 9.3\procs\`, chosen so no earlier wave documented it.
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w29\ghidra` (project `w29`,
six DLLs imported with `-noanalysis`, then analyzed on first `-process`); decompiled output under
`...\procs-body-w29\decomp\<module>\`, logs under `...\logs\`, private helper
`...\scripts\DumpQwords.java`. All addresses are image-base-relative (PE base 0x130000000).

Method: each notifier was decompiled with DecompileSelected.java by address, its case switch read, and
one callee picked; each chosen callee name **and** bare address was grep-checked against every
`procs-body-w*-findings.md` (plus the other evidence .md files) and the report - zero hits for all six.
The callee was then decompiled in the same project. Nothing already named in F345/F370/F391/F415/F419/
F421/F422/F431/F434/F440 or the w13/w20/w21/w26 callee lists is repeated here.

## arm.dll - FUN_130035100 @ 0x130035100

- Reached from: notifier FUN_130024870 case 0xbc4 (custom event; `param_3[0]` = output vector,
  `param_3[1]` = input byte stream `{cur, end}`, `param_3[2]` = base address).
- Behavior: serialized record-table parser. It reads a leading count byte (0 -> returns 0), a dword
  header, then a u16 record count and fills a vector of 0x20-byte records from the stream with
  self-relative delta accumulation; a second vector of 8-byte addresses accumulates deltas from the
  base address, then two trailing scalars are read and, when the stream still has data and a header
  condition holds, four more values are unpacked with FUN_130035640. Every field read goes through
  the IDA SDK unpackers `unpack_dd`/`unpack_dw`/`unpack_dq`; in a 32-bit database (`is_cvt64()` false)
  addresses are 64-bit deltas, in a 64-bit database they are 32-bit truncated with 0xffffffff
  saturated to -1.
- Offsets: context struct (param_1, qword-indexed): +0x00/+0x08/+0x10 = first vector data/count/
  capacity, +0x18 = flags dword, +0x20 = scalar, +0x28/+0x30/+0x38 = second vector data/count/
  capacity, +0x40 = scalar, +0x48 = threshold compared with 0x6f, +0x50..+0x68 = four optional
  values. Record: +0x00 address, +0x08 second address, +0x10 value, +0x18 dword count-1. Flags
  dword: bit 8 toggled from the stream header, bit 0x10 resets the second-address accumulator.
- Trap paths: none - no `interr`/`swi` in the body; only the qvector_reserve growth (which can throw
  on allocation failure). Evidence: `decomp\arm\dll_0x130024870_130024870.c`,
  `...\dll_0x130035100_130035100.c`.

## mips.dll - FUN_13001df80 @ 0x13001df80

- Reached from: notifier FUN_13001e4c0 case 4 (new-asm setup), `FUN_13001df80(proc,'\x01',
  *(size_t *)(proc+0x160), param_4)`.
- Behavior: ABI/compiler materializer. It takes `get_abi_name()`, tries FUN_13001fa30(proc, name,
  size, ctx); on failure it either reloads the ABI index from the `$ mips` netnode (supval tag 0x41,
  key -2, 8 bytes; values >5 or flagged by the table's low bit are rejected via FUN_13001d470) or
  rebuilds the ABI name by appending the feature strings selected by the 0x20-byte descriptor at
  DAT_130044eb8 to the name at PTR_DAT_130044eb0, separated by the constant at DAT_1300453b4, then
  calls `set_compiler(&name, 4, abiName)`. On success it sets proc+0x138 = 1 and, when asked, programs
  inf fields from the ABI index (0/3/4/5 -> 0x40=4, 0x41=8, 0x42=8; 1 -> 4/8/0x10; 2 -> 8/8/0x10),
  sets inf flag 0x43 bit 4, and for a 32-bit ARM-style compiler class creates/saves
  `__builtin_va_list` (special ABI 3 builds a 0x3d pointer type from get_idati(), others use
  get_stock_tinfo(7)) via save_tinfo(...,5).
- Offsets: proc +0x78 ABI index dword, +0x98 `$ mips` netnode, +0x138 initialized flag, +0x20 ->
  +0x18 pointer size, +0x160 saved size. ABI tables: 0x130044eb0 (name pointers, stride 4 qwords),
  0x130044eb8 (0x20-byte descriptors, bit 0 = "not on this pointer size"), 0x130044ec0 (feature
  record pointers), 0x130044ec8 (feature counts). netnode tag 0x41 key -2.
- Trap paths: none - no `interr`/`swi`; an unknown ABI value only formats "Unexpected ABI value %d!"
  through FUN_13001aa80, which is a `callui(0x18)` message (verified: no interr in it). Evidence:
  `decomp\mips\dll_0x13001e4c0_13001e4c0.c`, `...\dll_0x13001df80_13001df80.c`,
  `...\dll_0x13001aa80_13001aa80.c`.

## pc.dll (x86) - FUN_13005f720 @ 0x13005f720

- Reached from: notifier FUN_13005d060 case 0x33 (register-name lookup), called twice to build a
  `reg:subreg` name; first argument is the output qstring (or NULL for a pure test).
- Behavior: register-name formatter. It rejects register numbers outside 0..0xac; for numbers
  outside 0x2d-0x34, 0x40-0x4f and 0x65-0x74 it also requires the size to be a power of two no
  larger than the range's class size (0x20 for 0x51-0x60/0x75-0x84, 0x40 for 0x85-0xa4, 0x10 for
  0x61-0x64, else 8). It then switches: numbers 0..7 and 0x1c..0x22 with size 1 are the byte names
  (no affixes); the generic path takes the name from the pointer table at 0x13014e6d0, adds an `e`
  prefix for 32-bit or an `r` prefix for 64-bit forms of numbers <8/0x1c, and a `b`/`w`/`d` suffix
  (size 1/2/other, none for size 8) for 8..0xf forms when param_4 (allow-suffix) is set. With a NULL
  output it only reports whether the name is non-empty;
  otherwise it appends prefix, name and suffix to the vector and returns "more than one char".
- Offsets: name tables PTR_DAT_13014e6d0 (indexed by register number) and PTR_DAT_13014e750/
  0x758/0x760/0x768/0x790/0x798/0x7a0/0x7a8 (0..7 byte names); output vector {data,count,cap}.
- Trap paths: none - no `interr`/`swi`; an unknown register/size combination just returns false.
  Evidence: `decomp\pc\dll_0x13005d060_13005d060.c`, `...\dll_0x13005f720_13005f720.c`.

## sparc.dll - FUN_130008350 @ 0x130008350

- Reached from: notifier FUN_1300095b0 case 0x11, `FUN_130008350((longlong *)*param_3)` where the
  pointer is the output context.
- Behavior: operand-sequence printer over the output-context vtable. It calls `+0x120` (begin),
  prints operand 0 with `+0x128(ctx,0)`, then: if the flag byte at ctx+0x131 is set, emit ", " through
  `+0x18(0x2c)` and a space through `+0x58(0x20)` (only if operand 0 printed) and print operand 1;
  if the flag byte at ctx+0x159 is set, emit ", " and print operand 2; finally `+0x138(ctx)` (end)
  and `+0x78(ctx,-1)` (end of line). It is the SPARC analogue of the S390 printer documented in
  procs-body-w26 - same vtable protocol and same 0x28-stride operand array with per-index flag bytes.
- Offsets: output-context vtable slots +0x120, +0x128, +0x18, +0x58, +0x138, +0x78; operand-array
  flag bytes +0x131 (index 0) and +0x159 (index 1), stride 0x28.
- Trap paths: none - no `interr`/`swi`. Evidence: `decomp\sparc\dll_0x1300095b0_1300095b0.c`,
  `...\dll_0x130008350_130008350.c`.

## s390.dll - FUN_130003c40 @ 0x130003c40

- Reached from: notifier FUN_1300043e0 case 0x28, `FUN_130003c40(*param_3,param_3[1])` (ea, insn);
  the caller folds the result with `(r & 0xff) * 2 - 1`.
- Behavior: switch/jump-table recognizer. It reads the itype u16 at insn+0x18: for itype 0x7d or
  0x42 it delegates to the ida.dll `check_for_table_jump(ea, insn, &PTR_FUN_130011fd0, 2, 0, 0)`,
  i.e. it validates the candidate table against the module's two-entry validator table; for any
  other itype it returns the itype's high byte shifted back into the high byte
  (`(byte)(itype >> 8) << 8`) - a type hint, 0 when the high byte is 0.
- Offsets: insn +0x18 itype. Validator table 0x130011fd0 (dumped in this project): entry [0] =
  FUN_130002f70, entry [1] = FUN_130002da0; the qwords at 0x130011fe0 lie beyond the two-entry table.
- Trap paths: none - no `interr`/`swi` in this callee (the table validators were not entered).
  Evidence: `decomp\s390\dll_0x1300043e0_1300043e0.c`, `...\dll_0x130003c40_130003c40.c`,
  `logs\s390-table.log`.

## hppa.dll - FUN_1300070a0 @ 0x1300070a0

- Reached from: notifier FUN_130008070 case 0xe, `FUN_1300070a0(param_1,(longlong *)*param_3,
  param_3[1])` (processor, output context, segment).
- Behavior: segment-directive name printer. It returns immediately when
  `is_spec_segm(*(byte *)(seg+0xb8))` says the segment is special. Otherwise it builds the segment
  name and class qstrings and compares the name against the four literals ".text", ".data",
  ".rdata", ".comm": on a match it prints the name through FUN_130006e80; on no match it first
  sanitizes the name with `validate_name(&name,6,1)` and then prints it. Both qstrings are freed
  afterwards. So ordinary code/data sections print their plain name while unusual sections get a
  validated name.
- Offsets: segment +0xb8 (special-segment byte); qstring temporaries {data,count,cap}.
- Trap paths: none - no `interr`/`swi`. Evidence: `decomp\hppa\dll_0x130008070_130008070.c`,
  `...\dll_0x1300070a0_1300070a0.c`.

## Cross-checks

- All six chosen callees are first-level targets of their notifier's case switch (arm 0xbc4,
  mips 4, pc 0x33, sparc 0x11, s390 0x28, hppa 0xe) and none was named in F345/F370/F391/F415/
  F419/F421/F422/F431/F434/F440, the w13/w20/w21/w26 callee lists, any earlier procs-body evidence
  file or the report - checked by both FUN name and bare address.
- Trap paths found in this batch: none. All six bodies are `interr`/`swi`-free; the only non-return
  path is the MIPS ABI-mismatch message (callui), and allocation failure can throw through
  qvector_reserve/qalloc_or_throw.
- Recurring cross-module idiom: the SPARC operand printer FUN_130008350 matches the S390 one from
  w26 (same vtable slots and 0x28-stride operand array), and the ARM record parser shows the
  32/64-bit database branch (`is_cvt64`) already seen across procs and ida32.
