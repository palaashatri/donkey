# procs-body-w70 findings - one deeper notifier callee for st7, st9, st20, z8, m740, m7700

Worker: procs-body-w70 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w70\ghidra-w70`
(project `proj-w70`), the six DLLs imported and analyzed once each (8 GB heap, JDK 25), decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java` plus a local `DumpListing.java` /
`DumpBytes.java` for the two bodies whose branches the decompiler folds. Decompiled output:
`zerg-work\procs-body-w70\decomp\<module>\`, listings `...\listing\`. Every candidate callee of each
notifier was grepped (bare hex, which also catches `FUN_...` and decompile file names) over the report
and all `ida-re\evidence` `*.md/*.txt/*.c/*.log` before selection. Addresses are image-base-relative
(PE base 0x130000000) and meaningful only inside their own module.

| module | notifier | chosen callee | notify case | earlier evidence for this module |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130002330** @ 0x130002330 | 0xd | none (address absent everywhere) |
| st20 | FUN_130002070 | **FUN_130001700** @ 0x130001700 | 0x11 | only m65816's function at the same numeric address (w24, other DLL) |
| st9 | FUN_130006f80 | **FUN_130005cf0** @ 0x130005cf0 | 0x12 | none (address absent everywhere) |
| z8 | FUN_130003950 | **FUN_130002b90** @ 0x130002b90 | 0xd | none (address absent everywhere) |
| m740 | FUN_130002780 | **FUN_130001010** @ 0x130001010 | 10 | only other DLLs' functions at the same numeric address (st20 F532, tms32054, avr...) |
| m7700 | FUN_130003930 | **FUN_130002b40** @ 0x130002b40 | 0x11 | only spc700's function at the same numeric address (w9, F453) |

## st7 - FUN_130002330 @ 0x130002330 (notify case 0xd)

- Behavior: address-name annotation. `getinf(0x10)` (current EA) is resolved with
  `get_ea_name(&qstr, ea, 3, 0)` into a local qstring. It then takes the two address-space string
  fields at `AS+0x28`/`AS+0x30` (`AS = *(proc+0x18)`) and prints through outctx slot `+0x90`
  (a variadic print; the decompiler folds the wrapper FUN_130001eb0, which is a bare tail call to
  `+0x90`). When `AS+0x28` is null it uses format `\x01\x04%s end %s\x02\x04` with arg1 `AS+0x30`
  and arg2 the resolved name (default `DAT_130007499` when the qstring is empty); otherwise format
  `\x01\x1b%s\x02\x1b \x01\x04%s %s\x02\x04` with arg1 the AS name, arg2 `AS+0x30`, arg3 the
  resolved name. Tag argument is 0xffff in both. The qstring is freed at the end.
- Offsets: proc `+0x18` address-space handle; AS `+0x28` name, `+0x30` second string field;
  outctx vtable `+0x90` variadic print; qstring triple `{ptr,len,cap}` on the stack; formats at
  0x130007478 (null-name) and 0x130007488 (named).
- Trap paths: none - no `interr`/`swi`, no stack cookie; the null-name case is handled inline.
- Evidence: `decomp\st7\dll_0x130002330_130002330_st7.dll.c`, listing
  `listing\st7\listing_0x130002330_130002330_st7.dll.txt`, parent
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st20 - FUN_130001700 @ 0x130001700 (notify case 0x11)

- Behavior: a complete outctx line finalizer, four vtable slots in fixed order:
  `+0x120(ctx)`, `+0x128(ctx,0)`, `+0x138(ctx)`, then an indirect tail jump
  `+0x78(ctx,0xffffffff)` - the last call is a `JMP`, so this function never returns to its caller.
  No processor state is read; the whole body is the vtable sequence (the only "jumptable" warning
  in the decompile is the tail jump itself, confirmed in the listing).
- Offsets: outctx vtable only: `+0x120`, `+0x128` (arg 0), `+0x138`, `+0x78` (arg 0xffffffff).
- Trap paths: none - no `interr`/`swi`, no cookie, no memory reads.
- Note: `0x130001700` is documented for m65816 (procs-body-w24) - different DLL; st20's own
  function was never documented.
- Evidence: `decomp\st20\dll_0x130001700_130001700_st20.dll.c`, listing
  `listing\st20\listing_0x130001700_130001700_st20.dll.txt`, parent
  `dll_0x130002070_130002070_st20.dll.c`.

## st9 - FUN_130005cf0 @ 0x130005cf0 (notify case 0x12)

- Behavior: register-name emitter. If the u16 at outctx `+0xf8` is 0x49 or 0x4a (two specific
  instruction opcodes), a 5-byte register name is copied with `qstrncpy` from the pointer table
  `PTR_s_UNKNOWN_13000c880` indexed by the u32 at outctx `+0xfc` (entry 0 is the literal "UNKNOWN");
  otherwise the 8-byte buffer stays empty. It then calls outctx vtable `+0x110(outctx, 8, buffer)` -
  slot 8 with the name (or an empty string).
- Offsets: outctx `+0xf8` u16 opcode gate (0x49/0x4a), `+0xfc` u32 name-table index; table
  0x13000c880; vtable `+0x110` with args (8, name); stack cookie `DAT_1300120c0`.
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie check. Out-of-range index is not
  bounds-checked here (the table lookup is unchecked).
- Evidence: `decomp\st9\dll_0x130005cf0_130005cf0_st9.dll.c`, parent
  `dll_0x130006f80_130006f80_st9.dll.c`.

## z8 - FUN_130002b90 @ 0x130002b90 (notify case 0xd)

- Behavior: end-of-address annotation. It opens the line with outctx `+0x98`, prints the current
  address-space name (`*(AS+0x28)`, `AS = *(proc+0x18)`) through `+0x30` with tag 0x1b, terminates
  the line with `+0x78(0xffff)`, then tail-calls FUN_130002600(ctx, "end of file") which invokes
  outctx `+0xa8(ctx, 4, msg, va_list)` - the color-4 message emitter. Unlike st9's F659 annotator
  there is no null-name test in this body: the AS name print and the "end of file" message are both
  unconditional here.
- Offsets: proc `+0x18` AS, AS `+0x28` name; outctx vtable `+0x98` (open), `+0x30` (print, tag
  0x1b), `+0x78` (arg 0xffff), `+0xa8` (color 4, via FUN_130002600); message at 0x1300079a0.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Evidence: `decomp\z8\dll_0x130002b90_130002b90_z8.dll.c` and
  `dll_0x130002600_130002600_z8.dll.c`, listing `listing\z8\listing_0x130002b90_130002b90_z8.dll.txt`,
  parent `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_130001010 @ 0x130001010 (notify case 10, the main decoder)

- Behavior: the opcode decoder. It reads one byte from the instruction stream
  (`insn_get_next_byte(insn)`) and first matches it (mask 0x1f) against the 8-entry dword table
  `DAT_130005702`; on a match it takes the itype from `DAT_130005700[index*4]`, sets
  `insn+0x18` (itype), ORs 4 into `insn+0x48`, stores `(byte & 0xe0) >> 5` at `insn+0x30`, sets
  `insn+0x29 = 5`, `insn+0x2d = 0`, looks the itype up in the 0x1f-entry mnemonic map
  `DAT_130005680` and calls the operand sub-decoder FUN_130001190(insn, sub-code, class).
  Otherwise it exact-matches the byte against the 0xa7-entry dword table `DAT_1300053e2`; a found
  entry sets `insn+0x18` from `DAT_1300053e0[index*4]` and calls
  FUN_130001190(insn, `DAT_1300053e3[index*4]`, class-or-0). Unmatched bytes return 0 (decode
  failure); success returns `insn+0x1a` (instruction size).
- Sub-decoder FUN_130001190 (0x130001190, ABSENT from the corpus): a 0x13-case switch on the
  operand kind that fills the operand fields - `+0x29` op count, `+0x2d`/`+0x2e` operand flags,
  `+0x30`/`+0x38`/`+0x60` operand values, `+0x1c` type bits (4/8/0x10/0x20/1/2), `+0x48` flags,
  `+0x51`/`+0x55`/`+0x56` second-operand fields, `+0x70` class byte, `+0x88` relative target
  (EA+2+disp in case 0x11, EA+3+disp in case 0x12), `+0x18` itype gates 0x23/0x24/0x26.
- Offsets: insn `+0x18` itype, `+0x1a` size, `+0x1c` type bits, `+0x29` op count, `+0x2d/+0x2e`
  flags, `+0x30/+0x38/+0x60` values, `+0x48` flags, `+0x51/+0x55/+0x56`, `+0x70`, `+0x88`.
- Trap paths: the chosen body is trap-free. The sub-decoder's default case reaches
  **`interr(0x2729)`**, or **`swi(3)`** when `under_debugger` is set - 0x2729 is absent from the
  report and all evidence, so it is a new trap-map entry (a sibling of m740's 0x2728, F537).
- Note: `0x130001010` collides textually with st20's documented decoder (F532) and other DLLs -
  different DLL; m740's own function was never documented.
- Evidence: `decomp\m740\dll_0x130001010_130001010_m740.dll.c` and
  `dll_0x130001190_130001190_m740.dll.c`, parent `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_130002b40 @ 0x130002b40 (notify case 0x11)

- Behavior: prefix/operand separator emitter. It runs the fixed prologue
  `+0x120(ctx)` then `+0x128(ctx,0)`. If flag byte `+0x131` is set it emits `,` (`+0x18(ctx,0x2c)`),
  a space (`+0x58(ctx,0x20)`) and `+0x128(ctx,1)`; if flag byte `+0x159` is set it repeats the same
  trio with `+0x128(ctx,2)`. It closes with `+0x138(ctx)` and the indirect tail jump
  `+0x78(ctx,0xffffffff)`. This is the two-flag superset of z8's one-flag FUN_130002630.
- Offsets: outctx `+0x131`/`+0x159` flag bytes; vtable `+0x120`, `+0x128` (args 0/1/2), `+0x18`
  (char 0x2c), `+0x58` (char 0x20), `+0x138`, `+0x78` (arg 0xffffffff).
- Trap paths: none - no `interr`/`swi`, no cookie.
- Note: `0x130002b40` is documented for spc700 (w9, F453) - different DLL; m7700's own function
  was never documented.
- Evidence: `decomp\m7700\dll_0x130002b40_130002b40_m7700.dll.c`, parent
  `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six fresh subjects: three addresses (0x130002330 st7, 0x130005cf0 st9, 0x130002b90 z8) are absent
  from every report/evidence file; 0x130001700 (st20), 0x130001010 (m740) and 0x130002b40 (m7700)
  appear elsewhere only for different DLLs, noted in their sections. The m740 sub-decoder
  0x130001190 is fully absent.
- Trap survey: none of the six chosen bodies contains `interr` or `swi`; the one new trap code is
  m740's `interr(0x2729)` in the operand sub-decoder (with `swi(3)` under a debugger), absent from
  the report and all evidence. `/GS` cookies seen in st9's chosen body (`DAT_1300120c0`).
- Recurring shapes reinforced: the outctx line finalizer template (st20 four slots; z8/m7700/st9
  variants with flag bytes +0x131/+0x159), the address-name annotator (st7 with two colored format
  strings, z8 unconditional end-of-file), and the table-driven Mitsubishi decoder (m740) sharing its
  notifier skeleton with st20/z8.
