# procs-body-w26 findings - deeper init-chain callees for tms320c1, tms320c5, spc700, s390, hppa, pdp11

Worker: procs-body-w26. Scope: one notifier callee per module, chosen so it is not named in
F434/F440/F453/F468/F499/F502 or any earlier procs evidence file
(`C:\Program Files\IDA Professional 9.3\procs\`).

Method: one private Ghidra 12.2 project per module under
`C:\Users\palaa\code\zerg-work\procs-body-w26\ghidra-<module>` (w26), DLLs imported with
`-noanalysis` then analyzed, second pass `-process <dll> -noanalysis` with
`DecompileSelected.java` by address. Decompiled output under
`...\procs-body-w26\decomp\<module>\`, run logs under `...\logs\`. All addresses are
image-base-relative (PE base 0x130000000). "Avoided" lists the callees already documented for
that notifier by earlier waves.

## tms320c1.dll

- Notifier FUN_1300023d0 (vtable[0] of 0x130004890); notify case 0xa calls the chosen callee.
- **Chosen callee: FUN_130001030 @ 0x130001030** (`decomp\tms320c1\dll_0x130001030_130001030.c`).
  Avoided: FUN_130001c60 (F453/w9). Address collision: 78k0.dll has an unrelated
  FUN_130001030 (w23) - different DLL, different code.
- Behavior: the TMS320C1x instruction decoder. It fetches one opcode byte from
  `cs + ip` (`get_wide_byte`), increments the u16 ip, and classifies the encoding by the
  0xf000 / 0xfe00 / 0xff00 / 0xe000 masks: class 0x8xxx becomes an immediate form
  (itype 0x1e, 13-bit value), classes 0x0xxx/0x4xxx/0x48xx/0x58xx/0x10xx go through the
  operand-pair filler FUN_130001be0, 0x2xxx/0x3xxx/0x38xx through FUN_130001b20,
  and the 0x6xxx/0x7xxx/0xfxxx groups are a long per-opcode chain. It returns the new ip
  on success and 0 when the filler rejects the encoding.
- Offsets: insn `+0x10` code-segment base, `+0x1a` u16 ip, `+0x18` u16 itype;
  operand 1 at `+0x28` (type `+0x29`, subtype `+0x2d`, aux `+0x2e`, value `+0x30`);
  operand 2 at `+0x50` (type `+0x51`, aux `+0x55`, value `+0x58`).
- Trap paths: none - no `interr`/`swi` in the decoder; unsupported encodings return 0 and
  the notifier's case 0xa propagates that as the decode result.

## tms320c5.dll

- Notifier FUN_130003a90; notify case 0xa calls the chosen callee.
- **Chosen callee: FUN_130001010 @ 0x130001010** (`decomp\tms320c5\dll_0x130001010_130001010.c`).
  Avoided: FUN_130002c70 (F453/w9). Address collision: st20.dll (w23) and mc6812.dll (w18)
  have unrelated FUN_130001010 functions - different DLLs.
- Behavior: the TMS320C5x instruction decoder. It fetches one byte through
  `insn+0x10 + u16 insn+0x1a`, caches it at module `+0x80`, and switches on the high nibble.
  A device-index special case (`module+0x78 == 1`) goes to FUN_130001a30. Operand classes
  are resolved through 256-entry byte tables (DAT_130006478/130006480/1300064a0/1300064b0/
  1300064c0/1300064c8/1300064e0/130006520/130006530/130006534) and the "EFxyDG" mnemonic
  string; a populated operand goes through FUN_130002150, and the second operand is copied
  into the `+0x50` slot when the class needs two.
- Offsets: module `+0x78` device index, `+0x80` fetched word; insn `+0x10` cs,
  `+0x1a` ip, `+0x18` itype, operand 1 `+0x28` (type `+0x29`, `+0x2d`, `+0x2e`,
  value `+0x30`, `+0x38`, byte `+0x48`), operand 2 `+0x50` (type `+0x51`, flags byte
  `+0x54`, `+0x55`, `+0x56`, value `+0x58`, `+0x70`).
- Trap paths: none - no `interr`/`swi`; rejected encodings return 0.

## spc700.dll

- Notifier FUN_130002ec0; notify case 0xd calls the chosen callee.
- **Chosen callee: FUN_1300022c0 @ 0x1300022c0** (`decomp\spc700\dll_0x1300022c0_1300022c0.c`).
  Avoided: FUN_130002b40 (w9), FUN_1300020d0 (F512). Address collision: m740.dll has an
  unrelated FUN_1300022c0 (w7) - different DLL.
- Behavior: an instruction-annotation printer. It copies the mnemonic string at
  `sub+0x28` into a ~1 KB stack buffer (127 qwords + terminator), optionally appends the
  string at `sub+0x30` when flag bit 0x200 of the dword at `sub+4` is set, then appends a
  space and the name returned by `get_ea_name(...,3,0)` for `getinf(0x10)`, and finally emits
  the line through vtable `+0x80` (out_line) with 0xffff. `sub` is `ph+0x18`; the vtable
  `+0x98` call runs first.
- Offsets: ph `+0x18` sub-object; sub `+0x28` first string, `+0x30` second string,
  `+4` flags (0x200).
- Trap paths: `interr(0x208)` when the second string overflows the buffer, `interr(0x206)`
  when appending the space / EA name overflows; each is followed by an unconditional
  `swi(3)` (the `under_debugger` branch has the same `swi(3)`).

## s390.dll

- Notifier FUN_1300043e0; notify case 0x11 calls `thunk_FUN_130003df0`, which resolves to the
  chosen callee.
- **Chosen callee: FUN_130003df0 @ 0x130003df0** (`decomp\s390\dll_0x130003df0_130003df0.c`).
  Avoided: FUN_1300045a0 (w13), FUN_130001040 (F523), FUN_130004380 (F434), and
  FUN_130002650 / FUN_130002450 / thunk_FUN_130003fd0 / FUN_1300045d0 (listed by w4).
- Behavior: an operand-sequence printer over the context vtable. It calls slot `+0x120`
  once, then for operand index 0..5 calls slot `+0x128(ctx,index)` and, when the index's
  separator flag byte (bit 8) is set and its companion name char is non-zero, emits
  `", "` through `+0x18(0x2c)` / `+0x58(0x20)` before the next operand. It closes with
  `+0x138(ctx)` and end-of-line `+0x78(ctx,-1)`.
- Offsets: vtable slots `+0x120`, `+0x128`, `+0x18`, `+0x58`, `+0x138`, `+0x78`;
  checked flag bytes `+0x134`, `+0x15c`, `+0x184`, `+0x1ac`, `+0x1d4` and chars `+0x131`,
  `+0x159`, `+0x181`, `+0x1a9`, `+0x1d1` - a 0x28-stride array (the same stride as the
  s390 operand records). I record this layout as observed; I do not decode the array owner.
- Trap paths: none - no `interr`/`swi`.

## hppa.dll

- Notifier FUN_130008070; notify case 0xa calls the chosen callee.
- **Chosen callee: FUN_130001010 @ 0x130001010** (`decomp\hppa\dll_0x130001010_130001010.c`).
  Avoided: FUN_130007f00, FUN_130007f50, FUN_130008a40, FUN_130008ac0 (F428/w4).
  Address collision: st20.dll (w23) and mc6812.dll (w18) have unrelated FUN_130001010.
- Behavior: the PA-RISC 32-bit instruction decoder. It rejects a null insn or a byte at
  `insn+8` whose low 2 bits are set, fetches a dword with `insn_get_next_dword`, and uses the
  6-bit major opcode (`word>>26`) to index table DAT_13000b510 (stride 4: u16 mnemonic id
  stored at `insn+0x18`, u8 operand descriptor at +2). A switch over the major opcode fills
  up to five operand records and sets aux flags; branch / load-store / system forms also
  consult table DAT_13000b610. Module option bits at `ph+0x98` change it: bit 1 = PSW W
  (64-bit address reconstruction of load/store and branch fields), bit 0 = simplify
  (calls FUN_130002f70), bit 2 = mnemonic register names. On success it formats the
  mnemonic with FUN_130005640 and returns `insn+0x1a` (size).
- Offsets: insn `+8` alignment byte, `+0x10` ea, `+0x18` itype, `+0x1a` size,
  `+0x1c` aux flags (0x20 = base register present); op1 `+0x28` (type `+0x29`,
  dtyp `+0x2d`, reg `+0x2e`, value `+0x30`, disp `+0x38`, `+0x48`/`+0x49`),
  op2 `+0x50` (`+0x51`, `+0x55`, `+0x56`, `+0x58`, `+0x60`, `+0x70`),
  op3 `+0x78` (`+0x79`, `+0x7d`, `+0x7e`, `+0x80`), op4 `+0xa0` (`+0xa1`, `+0xa5`, `+0xa6`),
  op5 `+0xc8` (`+0xc9`, `+0xcd`), `+0xce`; ph `+0x98` option word.
- Trap paths: none in the decoder - no `interr`/`swi`; every invalid encoding returns 0.

## pdp11.dll

- Notifier FUN_1300031c0; notify case 0x14 calls the chosen callee.
- **Chosen callee: FUN_130002830 @ 0x130002830** (`decomp\pdp11\dll_0x130002830_130002830.c`).
  Avoided: FUN_1300019c0 (F519), FUN_1300030d0 (F468).
- Behavior: a data-directive printer. With `ea = insn+0x10`: if the address is in a segment
  whose `+0xb8` byte is not 0xc and `is_loaded(ea)` is false, it prints the item span length
  (`btoa64` into a 0x88 scratch buffer, then FUN_130002280 and out_line `+0x80`). Otherwise
  it inspects the flags at `insn+0x2d0`: with `0x600 == 0` it prints one byte (hex/char) and,
  for an even EA with a non-zero word, also the word in octal plus its RAD50 text; with
  `0x600 == 0x400` it decodes RAD50 groups sized by the type nibble 0x10000000..0x40000000
  (1/2/4/5 words, 2/4/8/10 bytes) as `.rad50  /TEXT/` or falls back to `.word` comma lists;
  all other types go to the default printer vtable `+0x150`.
- Offsets: insn `+0x10` ea, `+0x2d0` flags (0x600 class mask, 0xf0000000 type/radix);
  segment `+0xb8` byte; outctx vtable `+0x18` char, `+0x30` text, `+0x38`/`+0x40` value
  open/close, `+0x58` space, `+0x78` end-of-line, `+0x80` line, `+0x150` default.
- Trap paths: none - no `interr`/`swi`; unknown forms silently fall back to the default
  printer and the RAD50 loop stops on the first failed `get_bytes` or full line.
