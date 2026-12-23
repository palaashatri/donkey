# procs-body-w20 findings - one new deeper callee per notifier for ppc, sparc, riscv, tricore, xtensa, s390

Worker: procs-body-w20. Scope: second-level bodies of six processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`, going one level below the notifiers already
documented in F414/F428/F431/F434 and the w13 entries (F468). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w20\project` (w20); decompiled output under
`C:\Users\palaa\code\zerg-work\procs-body-w20\decomp\<module>\`. All addresses are
image-base-relative (PE base 0x130000000).

Method: the six DLLs were imported with `-noanalysis`, then `DecompileSelected.java` by address;
`DumpQwords.java` was used once (SPARC string table). Every chosen callee address was
grep-checked against all earlier `procs-body-w*-findings.md` files and against the report - zero
hits, so none was named by an earlier wave.

## PPC - FUN_130018ff0 @ 0x130018ff0 (notify FUN_130024720, case 0x37)

- Reached from case 0x37: the notify caches a four-dword request record at obj+0x158 and calls
  `FUN_130018ff0(obj, obj+0x158, obj+0x168, obj+0x170)`, then hands the two qword results back
  (or writes -1 into the cached key when it fails).
- Behavior: instruction target resolver. It switches on `FUN_130023620()` (instruction-form
  group 1..9; 3 and 7 share a path) and matches the candidate instruction word against
  mask/value dword tables in .rdata - group tables at 0x1300430a0, 0x1300430d0,
  0x1300430e8/0x1300430f8, 0x130043108/0x130043120/0x130043140, 0x130043158,
  0x130043178/0x130043198/0x1300431b8/0x1300431c8 and 0x1300431e8. Two wildcard conventions:
  an expected dword with `(v & 0x3fffffc) == 0x3fffffc` matches any target bits, and an expected
  low halfword 0xffff matches any low halfword.
- On a match it advances the request range param_2[0]/param_2[1] by 0xc/0x10/0x14/0x18/0x1c/0x20
  consumed bytes, resolves the branch base with FUN_130015750 and masks the sum with the EA mask
  `*(*(obj+0x20)+0x10)`. The absolute 24-bit form (group 4, second variant) takes bits 0x3fffffc
  of word +0x18, sign-extends through 0xfc000000 when bit 0x2000000 is set, adds the instruction
  address, masks, and passes the result to FUN_130010ac0 (address-to-name helper).
- Name decoration (groups 1/2): resolves the symbol at *param_3 or *param_4, inserts a '.'
  separator, sets the name (0x1800 flags or 0) and stores a one-byte netnode value 7 at the
  instruction address with tag 0x101.
- Offsets: obj+0x20 (ph) -> +0x10 EA mask; obj+0x78 netnode; obj+0x158 scratch record with
  outputs at +0x168/+0x170. Returns 1 on a recognized form, 0 otherwise.
- Trap paths: none in this callee (the notify's own interr(0x2860)/interr(0x280c) sit above it).

## SPARC - FUN_130008c30 @ 0x130008c30 (notify FUN_1300095b0, case 0xe)

- Behavior: segment-directive renderer. The two literals compared against are ".text"
  (0x13000ed44) and ".data" (0x13000ed4c) - confirmed by dumping the .rdata qwords. It builds
  the segment's name and class strings (qstring helpers func_0x00013000a66e /
  func_0x00013000a674), gated on the byte at param_3+0xb8, then prints through FUN_130008320:
  the plain coloured name when it equals .text/.data (template 0x13000ec64 =
  `\x01\x1b%s\x02\x1b`), otherwise the ".section %s ..." template at 0x13000ed58 with the class
  name and `*(*(obj+0x18)+0x30)`.
- Offsets: param_3+0xb8 (gate byte); obj+0x18 -> +0x30 (second name source); two local qstring
  temporaries.
- Trap paths: none.

## S390 - FUN_130001040 @ 0x130001040 (notify FUN_1300043e0, case 10)

- Behavior: instruction decoder. It reads the opcode with FUN_1300014f0 into insn+0x18; opcode 0
  returns 0. It indexes the 0xd-byte descriptor array `0x130012020 + opcode*0xd`, walks up to six
  operand-kind bytes and fills the 0x28-byte operand records (type byte at insn+0x29, then the
  next record every 0x28 up to +0xf1):
  - kinds 1..0x25: register operand - type byte 1 at op+1, register number extracted with the
    bitfield table at 0x130019050/0x130019058 and stored u16 at op+6; the value is biased by the
    descriptor flag bits (bit 1 -> +0, bit 2 -> +0x10, bit 4 -> +0x20, bit 8 -> +0x30,
    bit 0xb -> +0x40 or +0x50 depending on a bit of the extracted value).
  - kinds 0x2a..0x2c: FUN_130001b80(op, &count, descriptor, value); 0 returns 0.
  - kinds 0x30..0x4b: memory operand - type 5, displacement qword at op+8 (sign/zero extension
    from descriptor bit 8, mark byte 4 at op+0x20 when indirect), low bits cleared from
    descriptor bits 0xd/0xe/0xf.
  - kinds 0x4c..0x50: type 7; kinds 0x51..0x55: type 2; both store the extracted base register
    as `index*2 + *(obj+0x10)` at op+0x10.
- Tail: for each of the six non-empty operand slots it copies a per-opcode byte from
  0x130012027..0x13001202c into op+5 (register-class annotation). Returns the instruction
  length u16 at insn+0x1a.
- Trap paths: opcode > 0x8a0 calls interr(0x2862) then swi(3) when no debugger is attached;
  under a debugger the swi(3) is taken directly - a hard invalid-opcode trap, the only trap in
  this callee.

## TriCore - FUN_1300136f0 @ 0x1300136f0 (notify FUN_13001a480, case 10)

- Behavior: instruction decode. It reads the 16-bit opcode word (func_0x00013001c087); when bit 0
  is clear it truncates to 16 bits and sets insn+0x1a = 2. A debug print (format UNK_13001f6a0)
  runs only when `*debug_exref & 8`.
- Probe: for i = 0xff, 0x7f, ... >= 0x3f, the bucket `opcode & i` indexes a table at
  0x1300271f0 with 0x18-byte entries {entry list at +0, count at +8}; entries are scanned at
  0x20-byte stride and matched as `(mask & opcode) == value` with the mask dword at entry+4 and
  the value at entry+8. On a match it writes the u16 opcode id at insn+0x18, and entry bytes
  +2/+0xc/+0x10/+0x14/+0x18/+0x1c into insn+0x21/+0x4a/+0x72/+0x9a/+0xc2/+0xea, then calls
  FUN_130013890 five times for the operand records at insn+0x28/+0x50/+0x78/+0xa0/+0xc8; any
  failure returns 0, success returns the instruction length insn+0x1a. Exhausting the probe
  returns 0.
- Offsets: insn +0x18 opcode id, +0x1a length, +0x21/+0x4a/+0x72/+0x9a/+0xc2/+0xea field bytes,
  +0x28.. operand records; the .rdata decode table at 0x1300271f0.
- Trap paths: none.

## Xtensa - FUN_130005d30 @ 0x130005d30 (notify FUN_1300076f0, case 0xb)

- Behavior: analyzer/operand filler. It range-checks the opcode at insn+0x18 against
  ph+0x68/+0x6c and fetches a 0x10-byte descriptor from `*(ph+0x70) + (opcode - ph+0x68)*0x10`;
  out-of-range sets obj+0x258 = 1 with no descriptor. The descriptor low bit is stored negated
  at obj+0x258; bits 8/9/10/0xb call FUN_130003ea0(obj, insn, insn+0x28/0x50/0x78/0xa0, 1) and
  bits 4/8 repeat with 0 at the end.
- Opcode switch: 0x22/0x26/0x50 -> FUN_1300080b0, 0x23-0x29/0x2b/0x51/0x14b/0x14e ->
  FUN_1300080e0, both only when the mode predicate func_0x000130007630(obj) is true.
- Descriptor bit 0xe: emits fixup/name info - func_0x000130008b1e(6, insn+0x10, 0), a class byte
  from func_0x000130008b0c(opcode, 2), target resolution FUN_130003c60(obj, &target, insn+0x10,
  insn+0x2e), func_0x000130008adc(insn, target, sign byte insn+0x2a, (b^1)*2+0x11), then an
  expression built from insn+0x10/insn+0x28 (fallback literal UNK_13000d598) written back at the
  EA; obj+0x258 is recomputed from the target when set.
- Tail: when obj+0x258 is set it marks the range (ea, ea+len, 0x15). It then may clear a config
  flag path and, for opcodes 2/3/4/0x2b/0x68 with all operand types 1, negates the target taken
  from insn+0x7e/+0x80/+0x58 and calls FUN_1300037f0(insn, -target).
- Offsets: insn +0x10 EA, +0x18 opcode, +0x1a length, +0x28.. operand records, +0x29/+0x2e/
  +0x51/+0x56/+0x7e/+0x80/+0x58 fields; obj+0x10 ph, obj+0x258 mode byte.
- Trap paths: none.

## RISC-V - FUN_1300070c0 @ 0x1300070c0 (notify FUN_1300136c0, case 0x52)

- Behavior: instruction alignment/padding. It builds a 0x168-byte local instruction record
  (zeroed; eight slots 0x28 apart, each with a register id 1..7 at slot+0 and a type byte 8 at
  slot+0x24; a size value from the length query at record+0 and the address at record+0x10; a
  separate local holds param_3 + n*-0x10) and calls the module's format decoder
  FUN_130007340(obj, &record). obj+0x1f8 is set to the caller record {out_ptr, start} for the
  duration of the call and cleared after.
- If the decode advanced the EA past the saved start: when the record's byte flag is clear it
  either re-runs (advance below the u16 length field -> FUN_1300094d0) or, with a non-zero
  alignment granularity, TRAPS with interr(0x2877) and swi(3) when `(advanced - start) %
  granularity != 0`, otherwise nop-fills the gap (func_0x00013001a761 at that stride). In the
  second mode it walks the eight operand entries (0x28 stride, types 2/6/7) and either goes to
  the same alignment check or calls FUN_1300094d0(record, start).
- Returns the instruction length u16 through param_2 on success, 0 otherwise.
- Offsets: obj+0x1f8 (back-pointer to the caller record); record size 0x168 with the length at
  +0 and the address at +0x10; trap code 0x2877.
- Trap paths: interr(0x2877) then swi(3) on a misaligned instruction advance when no debugger
  is attached (under a debugger the swi(3) is taken directly).

## Cross-checks

- All six callees are first-level targets of their module's notifier switch (PPC 0x37,
  SPARC 0xe, S390 10, TriCore 10, Xtensa 0xb, RISC-V 0x52) and none was named in F414/F428/
  F431/F434, the w13 entries, any earlier procs-body evidence file, or the report.
- Trap paths found in this batch: S390 interr(0x2862) (invalid opcode > 0x8a0) and RISC-V
  interr(0x2877) (misaligned advance); the other four callees are trap-free.
