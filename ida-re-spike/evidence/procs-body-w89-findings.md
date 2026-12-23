# procs-body-w89 findings - deeper callees of six processor modules

Worker: procs-body-w89. Scope: mc68k, sparc, ppc, arm, mips, riscv
(`C:\Program Files\IDA Professional 9.3\procs\*.dll`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w89\ghidra` (all six DLLs imported with
`-noanalysis`, then fully analyzed). Decompiled output in `...\procs-body-w89\decomp\`,
selected files copied for review to `ida-re\evidence\procs-body-w89-decomp\`.

Method: for each DLL the notify dispatcher was decompiled first (addresses from F656:
mc68k 0x13000bae0, sparc 0x1300095b0, ppc 0x130024720, arm 0x130024870, mips 0x13001e4c0,
riscv 0x1300136c0), then its direct callees, then ONE callee of a notifier callee per module.
Collision check: every chosen address was searched case-insensitively against the report and
ALL evidence files (`.md/.txt/.tsv/.json/.c`, including `dll-decomp`, `procs-w49` and every
`procs-body-wNN-decomp` folder). Five of the six chosen addresses have ZERO hits; the SPARC
pick appears only as a call target inside the already-decompiled notifier (w54/w64) and has no
section of its own. All addresses are image-base-relative (PE base 0x130000000).

## mc68k - `procs\mc68k.dll`: FUN_130009990 (510 bytes)

- Chain: notify FUN_13000bae0 case 0x14 -> FUN_130009f50 (F-line packed-decimal handler,
  410 bytes) -> **FUN_130009990**. Collision: 0x130009990 absent from report + evidence.
- Behavior: operand formatter for a packed-decimal (MC68881/68040 `FMOVE.P`) operand. It
  drives the outctx vtable: slot +0x38(tag 0xc) opens the operand, +0x58 emits one character,
  +0x40(tag 0xc) closes it. Text emitted: optional `-` (mantissa sign, bit 7 of byte 0), one
  decimal digit (`byte3 & 0xf`), `.`, the 16 BCD digits of bytes 4..0xb (high nibble first),
  then - only when the exponent is non-zero (`(byte0 & 0xf) | byte1`) - `e`, optional `-`
  (exponent sign, bit 6 of byte 0), and three exponent digits: byte0 low nibble, byte1 high
  nibble (skipped when both are zero), byte1 low nibble.
- Offsets: operand record `param_2`: +0 mantissa sign (0x80) | exponent sign (0x40) | exponent
  high digit, +1 exponent mid/low digits, +2 unused (caller requires 0), +3 leading mantissa
  digit in the low nibble (high nibble required 0), +4..+0xb eight BCD mantissa bytes. The
  caller FUN_130009f50 validates `byte0 & 0x30 == 0`, byte2 == 0, byte3 high nibble 0, all
  mantissa nibbles <= 9, byte0 low nibble <= 9 (or 0 when byte1 == 0) and byte1 high nibble
  < 0x91 / low nibble < 10 before calling it (only for opcode 0xa0000000 with ctx flags
  `& 0x600 == 0x400` and a module-state pointer at `*(param_1+0x18)+0x90`).
- Trap paths: none (no interr/swi). The decompiler flags an unrecovered jump table at
  0x130009b8a - that is the indirect tail call through the outctx vtable, not a trap.
- Evidence: `procs-body-w89-decomp/FUN_130009990_130009990.c` (+ caller
  `FUN_130009f50_130009f50.c`).

## sparc - `procs\sparc.dll`: FUN_130004c50 (436 bytes)

- Chain: notify FUN_1300095b0 case 0x3b -> **FUN_130004c50**. Collision: the address appears
  only as a call target in the w54/w64 notifier decompiles - no section of its own.
- Behavior: analyzer callback for one instruction container `param_1` (`param_1[0]` = ea,
  `param_1[2]` = flags, `param_1[3]` = -1 sentinel). It acts only when `param_1[3] == -1`:
  builds an insn_t with FUN_130001000, `decode_insn(insn, param_1[0])`, copies 0x158 bytes of it
  to a local, then examines the copy. If the opcode word (+0x188) is 0xa3 it takes a branch
  form: register from +0x1c6, target = (copy word >> 0x10) + base(+0x180), and a delta source
  at +0x1a0. Then a three-word pattern (+0x18 == 0x65, +0x2e == 0xe, +0x7e == 0xe) with kind
  byte +0x51 decides: kind 1 requires the register to equal the branch register, delta =
  -(+0x1a0); kind 5 requires register 0xffffffff, delta = -(+0x58). A positive delta sets
  flag 0x10 in `param_1[2]` and returns `add_frame(param_1, delta, 0, 0)`.
- Offsets: container: +0 ea, +0x10 flags dword (bit 0x10 = frame found), +0x18 sentinel.
  Decoded insn copy: +0x18/+0x2e/+0x7e pattern words, +0x51 kind byte (1 or 5), +0x56 register,
  +0x58 delta for kind 5, +0x180 target base, +0x188 opcode word, +0x1a0 delta for kind 1,
  +0x1c6 register for the branch form.
- Trap paths: none; the only abort path is the stack cookie DAT_1300130c0 checked by
  `__security_check_cookie` (fastfail 0xC0000409 on mismatch).
- Evidence: `procs-body-w89-decomp/FUN_130004c50_130004c50.c` (+ notifier
  `FUN_1300095b0_1300095b0.c`).

## ppc - `procs\ppc.dll`: FUN_130011250 (835 bytes)

- Chain: notify FUN_130024720 case 0x7d9 -> FUN_1300115b0 (435 bytes) -> **FUN_130011250**.
  Collision: 0x130011250 absent from report + evidence.
- Behavior: assigns stack offsets to the argument-location records of one call frame. It first
  computes the ABI class from a byte at `param_1+0x58` (high nibble; 0xc0 means use the dword at
  +0x1c instead; class < 0x11 falls back to `getinf(99)`), and if FUN_130016b50 accepts it,
  delegates to FUN_130010bd0. Otherwise, for each 0x50-byte record (`*param_1`, count
  `param_1[1]`): size the tinfo at record+0x40 (`get_tinfo_size`), return 0x...ff00 on failure,
  set record type dword to 1, align the running offset up to the argument size (original
  offset read from record+8), store the aligned qword back at +8 and accumulate in `param_1[7]`.
  Finally the frame tinfo property (`param_1[4]`, `& ~0x3f`) is tested: unless it is 1,
  `param_1[5] = 1` and `param_1[6] = align(total, param_2)`.
- Offsets: `param_1`: +0 record vector, +8 count, +0x20 frame tinfo, +0x28 dword flag,
  +0x30/+0x38 total/end qwords, +0x58 ABI class byte. Record: +0 type dword, +8 offset
  (dword read, qword written), +0x40 tinfo.
- Trap paths: **interr(0xb2a)** + `swi(3)` when a tinfo size is not a power of two (new code,
  absent from the report/evidence trap map); `swi(3)` is only reached without a debugger.
- Evidence: `procs-body-w89-decomp/FUN_130011250_130011250.c` (+ parent
  `FUN_1300115b0_1300115b0.c`).

## arm - `procs\arm.dll`: FUN_1300105f0 (191 bytes)

- Chain: notify FUN_130024870 case 0x2e -> FUN_130019220 (388 bytes) -> **FUN_1300105f0**.
  Collision: 0x1300105f0 absent from report + evidence.
- Behavior: reads back one packed register-change header from the module netnode:
  `netnode_supval(*(param_1+0xb0), param_2, buf, 0x12)`. If at least one byte was read it
  parses `[dd marker][dw value][dq]` with `unpack_dd`/`unpack_dw`/`unpack_dq` bounded by the
  buffer end, and returns the dw field as u16 when the dd marker validated, else 0xffff.
  This is the reader counterpart of the register-change blob serializers in F656 (marker 1,
  pack_dd(id), pack_dw(count), then packed record fields).
- Offsets: `param_1+0xb0` = netnode handle, `param_2` = key; 0x12-byte stack buffer; cursor
  {ptr, end}; result u16. The dword 0x146 stored in the frame is never read afterwards (dead
  store in the decompilation).
- Trap paths: none (no interr/swi); stack cookie DAT_130078d00 via `__security_check_cookie`.
- Evidence: `procs-body-w89-decomp/FUN_1300105f0_1300105f0.c` (+ parent
  `FUN_130019220_130019220.c`).

## mips - `procs\mips.dll`: FUN_13000ea90 (593 bytes)

- Chain: notify FUN_13001e4c0 case 0x7d8 -> FUN_13000fcd0 (934 bytes) -> **FUN_13000ea90**.
  Collision: 0x13000ea90 absent from report + evidence.
- Behavior: classifies a small struct/union argument for register passing. It only runs when
  `param_3 <= param_4*2` and `(get_tinfo_property(tinfo,2) & 0x3f)` is 0xd or 0x1d, then reads
  the type with `get_tinfo_details(tinfo, 0xd, udm array)` (0x90-byte records). One member of
  class 9 -> kind 3 with value 0x20 at +8 (one 0x20-byte register slot), return 2. Two members both
  class 9 -> builds a 0x18-byte argloc vector: each record type 3, register number from the
  constant table 0x130052000 (first two dwords), member byte offset (udm bit offset >> 3) at
  +0x10 and +0x12; installs it in `param_1` (kind 2, pointer at +8), return 2. Otherwise:
  `param_4 < param_3` -> return 3; else kind 3/value 2, return 1. Returns 4 for any other type.
- Offsets: `param_1`: +0 kind dword, +8 value/pointer. Udm records stride 0x90 with member
  tinfo at +0x40 and +0xd0 (second member), member bit offset at +0.
- Trap paths: none.
- Evidence: `procs-body-w89-decomp/FUN_13000ea90_13000ea90.c` (+ parent
  `FUN_13000fcd0_13000fcd0.c`).

## riscv - `procs\riscv.dll`: FUN_13000b810 (1141 bytes)

- Chain: notify FUN_1300136c0 case 0x7d8 -> FUN_13000c8a0 (351 bytes) / FUN_13000c660
  (572 bytes) -> **FUN_13000b810**. Collision: 0x13000b810 absent from report + evidence.
- Behavior: argument-location packer for one call frame, driven by the classifier
  FUN_13000d430. For each classified argument it consumes register slots: per-class limit
  bytes DAT_130021f18 (integer counter at `param_1+8`) and DAT_130021f1a (float counter at
  `param_1+0x10`), indexed by `*param_1 * 0x10`; counters must stay <= 8. It emits 0x18-byte
  argloc records {type 3, +8 register offset (10 integer / 0x2a float), +0x10 member offset,
  +0x12 member size}. The struct-return path (class 7) requires `param_1[4]+1 <= 8`, a
  non-empty member vector and first member offset 0.
- Offsets: `param_1` dwords: +0 register-class index, +8 integer counter, +0x10 float counter,
  +0x20 secondary counter. Input member records 0x10 bytes (tinfo at +8); output argloc 0x18
  bytes; per-class tables DAT_130021f18/1a.
- Trap paths: **interr(0x28ef)** (register counter overflow, two sites), **interr(0x28f0)**
  (unknown classifier code), **interr(0x28f5)** (inconsistent struct state), each followed by
  `swi(3)` when no debugger is active. Three new trap codes, none present in the
  report/evidence trap map.
- Evidence: `procs-body-w89-decomp/FUN_13000b810_13000b810.c` (+ parents
  `FUN_13000c8a0_13000c8a0.c`, `FUN_13000c660_13000c660.c`).

## Cross-checks and summary

- Five of six chosen addresses are absent from the report and from every evidence file (exact
  search over all text formats); the SPARC pick exists only as a notifier call target. Each
  is reachable from its module's notify dispatcher.
- Parent event codes: mc68k 0x14, sparc 0x3b, ppc 0x7d9, arm 0x2e, mips/riscv 0x7d8 - extends
  the notify map of F519.
- New trap codes contributed: 0xb2a (ppc), 0x28ef/0x28f0/0x28f5 (riscv). mc68k, sparc, arm
  and mips picks are trap-free.
- Two picks are adjacent to earlier F656 findings: arm FUN_1300105f0 is the read-back
  counterpart of the register-change blob serializers documented there, and riscv
  FUN_13000b810 consumes the classifier FUN_13000d430.
