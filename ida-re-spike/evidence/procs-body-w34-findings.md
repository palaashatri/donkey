# procs-body-w34 findings - one fresh deeper callee for pc, arm, mips, z80, avr, riscv

Worker: procs-body-w34. Scope: one callee per notifier for the six processor modules assigned to me
(x86/pc, arm, mips, z80, avr, riscv), each chosen to be absent from the report and from every earlier
evidence file. Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w34\ghidra`
(procs-body-w34), decompiled output under `...\decomp\<module>\`. All addresses are
image-base-relative (procs PE image base 0x130000000).

Method: the six DLLs were imported with `-noanalysis`, analyzed, and then `DecompileSelected.java`
was run by address. Each parent notifier was decompiled first and the chosen callee is a direct
call in its switch (case number quoted below). `DumpQwords.java`/`DumpStrings.java` were used only
to resolve the register-name pointer tables quoted under Offsets. Every chosen address was
grep-checked against the report and every `*.md` under `ida-re\evidence` before this file: zero
hits (two initial picks, 0x130001b30 and 0x13000d010, were discarded when that check hit them).

## x86/pc - FUN_13005ffc0 @ 0x13005ffc0 (notifier FUN_13005d060, case 0x3f0; also case 0x34)

- Behavior: register-name resolver, the inverse of the x86 register-name formatter documented by
  an earlier wave. `FUN_13005ffc0(byte *name, int *spec)` returns a register index or -1 and,
  when `spec` is non-NULL, writes a 32-bit register-spec word.
  - NULL or empty name returns -1 immediately.
  - The first character is uppercased. An `E` prefix is always accepted; an `R` prefix only when
    `getinf_flag(3,4)` (REX/64-bit mode) is set. With the prefix stripped, the name is matched
    against T1[0..7] = ax,cx,dx,bx,sp,bp,si,di; the literal `ip` maps to index 0x1c. A hit returns
    that index (spec 0x200000 for `E`, spec left 0 for `R`); a miss falls through to the plain path.
  - `R` followed by a number: `strtol(name+1)` must be in [8,16) and the trailing letter must be
    B, W or D (accepted through mask 0x200005); spec = size << 16 (B=8, W=0x10, D=0x20).
  - Plain scan of T1[0x10..0x17], extended to 0x1b when `getinf_flag(3,4)` is set:
    al,cl,dl,bl,ah,ch,dh,bh[,spl,bpl,sil,dil]. Spec = 0x00080000, plus 8 for the high-byte
    half-registers ah..bh (indices 0x14..0x17).
  - Scan of T2[0x1d..0x22] (6 entries): spec = ((getinf_flag(3,2)+1) * 0x10) << 16.
  - Scan of T3[0x23..0xac] (138 entries): spec class by index: 0x23-0x2b -> 0x10000;
    0x2c -> 0x200000; 0x2d-0x34 -> 0x500000; 0x35-0x37 -> 0x100000; 0x38-0x3f -> 0x400000;
    0x51-0x60 and 0x75-0x84 -> 0x1000000; 0x85-0xa4 -> 0x2000000; 0x40-0x4f and 0x65-0x74
    -> 0x800000; other indices keep the previous spec (0x100000 from the plain path).
- Offsets: T1 at 0x13014e6d0 - [0..7] 16-bit names, [8..15] r8-r15, [0x10..0x1b] 8-bit names (the
  strings themselves live at 0x13014ec38+). T2 at 0x13014e7b8 (6 pointers, ends 0x13014e7e1).
  T3 at 0x13014e7e8 (138 pointers, ends 0x13014ec38). The case 0x3f0 caller indexes the same T1
  array with the returned index to fetch the display name; for indices < 8 it instead uses
  0x13014f0f0 in REX mode or 0x13014f090 otherwise, and maps index 0x1c to DAT_130150384 ("rip").
- Trap path: no interr/swi. Failure is the -1 return (NULL/empty name, R-number outside 8..15 with
  a bad suffix falling into the generic scans, or no table match). No exception path.

## ARM - FUN_130013600 @ 0x130013600 (notifier FUN_130024870, case 0x22)

- Behavior: itype-driven operand/address helper returning a byte truth value. itype is at
  insn+0x18.
  - itype 0x29: takes the op1 register-number field (insn+0x2e) - 0xe; if the result is 0 or 1
    returns 0, otherwise calls FUN_1300159d0.
  - itype 3: calls FUN_1300159d0.
  - itype 4: target = cs(insn+0x00) * 0x10 + op1.addr(insn+0x38); it is masked with the EA mask
    (*(module+0x20)+0x10), with the BADADDR sentinel rules (if target equals the mask the unmasked
    value is kept). Returns FUN_130013980(module, insn, target) as a bool.
  - itypes 0x17/0x19/0x1f/0x50: only when the op1 register number (+0x2e) == 0xf (pc). Reads
    netnode_charval(*(module+0x68), insn+0x10, 0x100); if the tag value is not 3 and not
    (op2 type byte(insn+0x51) == 1 and op2 register(insn+0x56) == 0xe) it calls FUN_1300159d0, else 0.
  - itypes 0x2e/0x2f/0x1d7 return 1 directly; everything else returns 0.
- Offsets: insn +0x00 cs, +0x10 ea, +0x18 itype, +0x2e op1 register number, +0x38 op1 operand
  address, +0x51 op2 type byte, +0x56 op2 register number; module +0x20 -> +0x10 EA mask;
  module +0x68 netnode handle; netnode tag 0x100.
- Trap path: none (no interr/swi). The fall-through returns 0 with the low byte cleared.

## MIPS - FUN_130009bd0 @ 0x130009bd0 (notifier FUN_13001e4c0, case 0x2d)

- Behavior: `FUN_130009bd0(module, ushort itype, byte bit)` classifies an instruction type for the
  branch/operand walk. It returns 0 (blocked), 1 (always), or `bit ^ 1` (invert). If
  module+0x104 == 2 it returns 0 up front.
  - Returns 1 for itypes {0x73, 0x74} and {0x206, 0x23e, 0x23f, 0x240, 0x241}.
  - Returns `bit ^ 1` for itypes 0x52-0x62, 0x65-0x6a, 0x6d-0x71, 0xc6-0xca, 0x1b7, 0x1b8,
    0x5e5, 0x5e6 and 0x607-0x60e.
  - Returns 0 for every other itype.
- Offsets: module +0x104 is a config dword (also returned by notify 0xbc7 and reloaded from
  netnode altval key -3 / tag 0x41 in notify 0x56). No instruction memory is read.
- Trap path: none.

## z80 - FUN_130004160 @ 0x130004160 (notifier FUN_130006160, case 0x3f0)

- Behavior: register-name resolver over the z80 register groups.
  `FUN_130004160(module, char **name_out, uint *spec_out, char *input)` walks 12 groups of three
  alias pointers (stride 0x18) and matches the input case-insensitively against all three aliases.
  On a hit: `*name_out` = the group's canonical name; `*spec_out` = 0x100000 for alias 0 (the pair),
  0x80008 for alias 1 (the low half) or 0x80000 for alias 2 (the high half). The return low byte is
  1 on success (the full return is 0x100001 / 0x80001 / 1 respectively); the caller in case 0x3f0
  only keeps `(ret & 0xff) * 2 - 1`. NULL/empty input returns 0.
- Offsets: table at 0x13000a5d0, 12 groups x 3 qwords = 0x120 bytes. Groups in order:
  af/a/f, bc/b/c, de/d/e, hl/h/l, af'/a'/f', bc'/b'/c', de'/d'/e', hl'/h'/l', ix, iy, sp, pc - the
  last four have only the canonical name (their two alias pointers are NULL). The name strings sit
  at 0x13000a6f0-0x13000a75c.
- Trap path: none.

## AVR - FUN_130004af0 @ 0x130004af0 (notifier FUN_130003920, case 4)

- Behavior: device-configuration applier, run when the AVR_MCPU setting changes or config loading
  fails. `choose_ioport_device(module+0x88, "avr.cfg", 0)` fills the device string; on failure it
  returns immediately. The string is normalized into the module+0x88 qvector, stored in netnode
  (**(module+0xd8), key -1, tag 0x53), and FUN_130003190(module+0x80, device_index) refreshes the
  sub-object.
- Segment pass: `auto_mark_range(0, BADADDR, 0x28)`; the first segment is found from
  netnode_altval(module+0x78, -1, 0x41) via node2ea (fallback: first segment). If its size is
  smaller than module+0x154 (ROM size) it warns "The input file is bigger than the ROM size of the
  current device" (FUN_130002070), then sets the segment end to start + ROM size.
- EEPROM pass: if no segment named DAT_1300086f4 exists and module+0x150 (EEPROM size) is non-zero,
  it creates one at the 0x100000-aligned getinf(0x14) address named DAT_1300086f4 with class
  DAT_13000802c. module+0x148 is set to -1 and then to the EEPROM segment start, whose end is set
  to start + EEPROM size. When device index module+0x140 < 100 it names the 0x20 I/O locations from
  the PTR_DAT_130008060 table (set_name ...,0x1000, only where get_flags_ex & 0xc000 == 0).
- Finally it walks the module+0xa0 table (module+0xa8 entries, 0x58-byte stride): set_name on
  entry[0] with entry[1], and set_cmt with entry[4], both at the EEPROM base - the AVR
  register/bit name and comment binding.
- Offsets: module +0x78 netnode, +0x80 sub-object, +0x88/+0x90 device string vector, +0xa0 table,
  +0xa8 count, +0xd8 netnode-handle pointer, +0x140 device index, +0x148 EEPROM segment start,
  +0x150 EEPROM size, +0x154 ROM size.
- Trap path: none (no interr/swi); the only early exit is the failed device selection.

## RISC-V - FUN_13000ca00 @ 0x13000ca00 (notifier FUN_1300136c0, case 0x51)

- Behavior: signed branch/jump displacement calculator, `FUN_13000ca00(module, insn)`, returning a
  displacement or 0. itype is at insn+0x18; op type bytes are at +0x29/+0x51/+0x79/+0xa1, op
  register-number fields at +0x2e/+0x56/+0x7e, op addresses at +0x60/+0x80.
  - itype 0x13: requires op1 (ra: type 1, register 2) and op2 (ra: type 1, register 2); if op3 type
    is 5 it returns op3 addr (+0x80), else 0.
  - itype 0x1c/0x1d: requires op1 ra. If op2 is ra it reads the op3 record (base 0x78); otherwise it
    requires op3 ra and reads op2 (base 0x50). Calls FUN_130019120(module, out, ea(+0x10),
    register(+base+6)); failure returns 0. When pointer size (*(module+0x20)+0x18) is not 8 the
    result is truncated to int. Returns +result for 0x1c and -result for 0x1d.
  - itype 0x1bb: when op2 register == 2, returns op4 addr (+0x80), or op4 addr << (op4 qword at +0xa8
    & 0x3f) when op4 type (+0xa1) is non-zero.
  - odd itypes 0x1bd..0x1cf follow the 0x1bb path; even itypes 0x1bc..0x1d0 return op2 addr (+0x60)
    when op2 register == 2 and op2 type != 3.
- Offsets: insn +0x10 ea, +0x18 itype, +0x29/+0x51/+0x79/+0xa1 type bytes, +0x2e/+0x56/+0x7e register
  fields, +0xa8 op4 qword, +0x60/+0x80 addresses, records at +0x50/+0x78; module +0x20 -> +0x18
  pointer size.
- Trap path: none; every rejection returns 0.

## Cross-checks

- Uniqueness: the six chosen addresses (0x13005ffc0, 0x130013600, 0x130009bd0, 0x130004160,
  0x130004af0, 0x13000ca00) have zero occurrences in the report and in every `*.md` file under
  `ida-re\evidence` before this file.
- Parents confirmed as documented notifiers: FUN_13005d060 (pc main table [0], F415),
  FUN_130024870 (arm main table [0], F419), FUN_13001e4c0 (MIPS notifier, F422), FUN_130006160
  (z80 notifier, F421), FUN_130003920 (AVR notifier, F427). The RISC-V parent FUN_1300136c0 was
  resolved here from vtable 0x130022a30 ([0] FUN_1300136c0, [1] FUN_130012b30, then the
  mode-selection strings).
- Recurring idiom: the pc and z80 resolvers share one contract (name -> index + spec bits, 1-byte
  success flag) with per-ISA tables, and the AVR/RISC-V notifier callees both use the same
  descriptor feature bits 8..0xb for mode-1 operand passes and bits 2..5 for mode 0 that w33
  recorded for sparc/hppa/tricore/ppc.
