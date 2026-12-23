# procs-body-w65 findings - one deeper notifier callee for st7, st9, st20, z8, m740, m7700

Worker: procs-body-w65 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w65\ghidra-w65`
(project `proj-w65`), the six DLLs imported and analyzed once each (8 GB heap, JDK 25), decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Decompiled output:
`zerg-work\procs-body-w65\decomp\<module>\`. Every candidate callee of each notifier was grepped (bare
hex, which also catches `FUN_...` and decompile file names) over the report and all `ida-re\evidence`
`*.md/*.txt/*.c/*.log` before selection. Addresses are image-base-relative (PE base 0x130000000) and
meaningful only inside their own module.

| module | notifier | chosen callee | notify case | earlier evidence for this module |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130001b60** @ 0x130001b60 | 0x20 | none (address absent everywhere) |
| st9 | FUN_130006f80 | **FUN_1300062b0** @ 0x1300062b0 | 0xd | none (address absent everywhere) |
| st20 | FUN_130002070 | **FUN_1300015b0** @ 0x1300015b0 | 0x2b | none (address absent everywhere) |
| z8 | FUN_130003950 | **FUN_130004b30** @ 0x130004b30 | 0x5e | none (address absent everywhere) |
| m740 | FUN_130002780 | **FUN_1300023d0** @ 0x1300023d0 | 5/0x56 and 8 | only call sites; same address is tms320c1's notifier (other DLL) |
| m7700 | FUN_130003930 | **FUN_1300026a0** @ 0x1300026a0 | 0x10 | only call site; same address is z8's operand formatter (other DLL) |

## st7 - FUN_130001b60 @ 0x130001b60 (notify case 0x20)

- Behavior: a zero-run probe on the instruction record. When the itype u16 at `insn+0x18` is `0x29` it
  reads words backwards from the instruction EA (`get_word(ea)`, `get_word(ea-2)`, ... in 2-byte steps)
  looking for the first non-zero word. If all eight words covering `ea-0xe .. ea` are zero it returns 0;
  the first non-zero word (or a different itype) returns 1.
- Offsets: `insn+0x18` itype u16 (gate `0x29`), `insn+0x10` instruction EA (backward scan base),
  scan span 0x10 bytes (loop bound `0xf < offset+2`).
- Trap paths: none - no `interr`/`swi`, no stack cookie. A read of unmapped memory is left to
  `get_word`'s own address check, not to a trap in this body.
- Evidence: `decomp\st7\dll_0x130001b60_130001b60_st7.dll.c`, parent
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st9 - FUN_1300062b0 @ 0x1300062b0 (notify case 0xd)

- Behavior: address-name operand annotator for the listing. `param_1` is the processor object and
  `param_2` the outctx. It first checks the current address-space name field
  `*(*(proc+0x18)+0x28)`: when it is null it emits the "end of file" message through
  `FUN_130004b10` and returns. Otherwise it opens the line with outctx vtable `+0x98`, prints the
  address-space name with tag `0x1b` through `+0x30`, resolves the current EA's name with
  `get_ea_name(&qstr, getinf(0x10), 3, 0)`, and when the name is non-empty emits a space (`+0x58`,
  0x20) followed by the symbol (`+0x30`); it closes with `+0x78(0xffff)` and frees the qstring.
- Offsets: processor `+0x18` address-space handle, AS record `+0x28` current name pointer; qstring
  triple `{ptr,len,cap}`; outctx vtable slots `+0x30`, `+0x58`, `+0x78`, `+0x98`.
- Trap paths: none - no `interr`/`swi`, no cookie check; the empty-name path is the graceful
  "end of file" message.
- Cross-module: the same line shape as m740's FUN_1300019d0 (F517/w18) - an ST/Mitsubishi-family
  printer template, but this st9 body is its own function.
- Evidence: `decomp\st9\dll_0x1300062b0_1300062b0_st9.dll.c`, parent
  `dll_0x130006f80_130006f80_st9.dll.c`.

## st20 - FUN_1300015b0 @ 0x1300015b0 (notify case 0x2b)

- Behavior: instruction-length probe. It initializes a local 0x168-byte `insn_t` (`FUN_1300011d0`)
  and decodes the instruction at the passed address with `decode_insn`. If the decode fails
  (result < 1) or the decoded mnemonic at `+0x18` is not `0x2b`, it returns 0; otherwise it returns
  the decoded instruction size u16 at `+0x1a`. I.e. "is this a 0x2b instruction, and if so how long".
- Offsets: local insn `+0x18` mnemonic, `+0x1a` size; stack cookie `DAT_1300090c0`.
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie check and the 0 return on mismatch.
- Evidence: `decomp\st20\dll_0x1300015b0_1300015b0_st20.dll.c`, parent
  `dll_0x130002070_130002070_st20.dll.c`.

## z8 - FUN_130004b30 @ 0x130004b30 (notify case 0x5e)

- Behavior: the "Processor specific" modmerge-handler registration. It reserves a 0x13-byte name
  buffer (`qvector_reserve`), writes `"Processor specific"` plus NUL (0x12 chars), and deep-copies
  it into a `qalloc_or_throw` buffer (len and cap both 0x13). It fills the registration record
  `{param_1, name{ptr,len,cap}, -1, 2, 3}`, frees the temporary, then runs the TLS once-guard
  `DAT_13000a164` (`FUN_130005070` wait routine, `atexit(FUN_1300060b0)`, `_Init_thread_footer`) and
  calls `create_std_modmerge_handlers(&record, DAT_13000a140, &PTR_PTR_13000a090, 0, 0)`. The copied
  name is freed at the end.
- Offsets: registration record `+0` = param_1, `+8/+0x10/+0x18` = name qstring, `+0x20` = 0xffffffff,
  `+0x24` = 2, `+0x28` = 3; module-data global `DAT_13000a140`; handler table `PTR_PTR_13000a090`;
  TLS guard `DAT_13000a164`; atexit target `FUN_1300060b0`.
- Trap paths: no `interr`/`swi`; the only abnormal route is `qalloc_or_throw` on allocation failure.
- Cross-module: the same registration family as m740/pic16 (F546), spc700 (F575), st7 (F604) and
  m7700 (F651) - z8 is another member, with its own atexit target.
- Evidence: `decomp\z8\dll_0x130004b30_130004b30_z8.dll.c`, parent
  `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_1300023d0 @ 0x1300023d0 (notify cases 5/0x56 and 8)

- Behavior: ioport configuration (re)loader for the +0x80 sub-object. If the device string
  (`+8` ptr, `+0x10` len) is `"NONE"` it returns 1. Otherwise it reads the cfg name through sub-object
  vtable `+0x48` into a 0x104 buffer, clears the enabled qword at `+0x40`, stores the mode argument at
  `+0x50` only when the vtable `+0x10` predicate passes (else 0), frees the old record vector
  (`FUN_130003020` + `qfree`, clearing `+0x20` and `+0x30`), and calls
  `read_ioports(&records, &device_string, cfg, {PTR_FUN_130006220, sub})`. When mode bit 0 is set and
  the record count is non-zero it walks the 0x58-byte records and registers each through vtable
  `+0x20(port, name, comment)`, substituting the empty string `DAT_130005cfa` for absent name/comment.
- Offsets: sub-object `+8` device ptr, `+0x10` device len, `+0x20` record vector, `+0x28` count,
  `+0x30` cleared with the vector, `+0x40` enabled qword, `+0x50` mode dword; vtable `+0x10`
  predicate, `+0x20` register device, `+0x48` get cfg name. Record (0x58 bytes): `+0` port,
  `+8`/`+0x10` name ptr/len, `+0x20`/`+0x28` comment ptr/len. Stack cookie `DAT_1300080c0`.
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie check and the `"NONE"` early return.
- Note: `0x1300023d0` is tms320c1's notifier in a different DLL (procs-body-w9, F452) - the address
  is module-relative; this section documents m740's own function.
- Evidence: `decomp\m740\dll_0x1300023d0_1300023d0_m740.dll.c`, parent
  `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_1300026a0 @ 0x1300026a0 (notify case 0x10)

- Behavior: "assume" annotator for the three virtual segment registers 9, 10 and 0xb (the fM/fX
  family). It is gated on `getinf(0x2c)` bit 9 and on the EA (`outctx[2]`) having a segment. For each
  of the three sregs it reads the range at the EA (`get_sreg_range`); when the value changed at this
  EA, or the EA is the segment start (sreg 9 only, and only when the value is not -1), it calls the
  print helper `FUN_130002670(outctx)`. For sregs 10/0xb a range that starts before the EA is
  accepted only when its start equals the EA and its value differs from the previous range's value
  (`get_prev_sreg_range`). Missing ranges are silently skipped (sreg 9) or end the function
  (sreg 0xb).
- Offsets: outctx EA `+0x10` (qword index 2); segment record `+0` segment start EA; sreg range
  triple `{start, end, value}` for sregs 9, 10, 0xb.
- Trap paths: none - no `interr`/`swi`, no cookie check.
- Note: `0x1300026a0` is z8's operand formatter (F482, other DLL) and appears in the report for z8;
  m7700's function at the same numeric address is different code and was never documented.
- Evidence: `decomp\m7700\dll_0x1300026a0_1300026a0_m7700.dll.c`, parent
  `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six fresh subjects: four addresses (`0x130001b60`, `0x1300015b0`, `0x1300062b0`, `0x130004b30`)
  are absent from every report/evidence file; `0x1300023d0` and `0x1300026a0` appear elsewhere only
  for different DLLs (tms320c1, z8), noted in their sections.
- Trap survey: none of the six chosen bodies contains `interr` or `swi`; the procs trap map is
  unchanged by this wave. Non-returning/problem routes nearby: z8's `qalloc_or_throw`; `/GS` cookie
  checks in st20 (`DAT_1300090c0`) and m740 (`DAT_1300080c0`).
- Recurring shapes reinforced: the outctx address-name printer (st9, twin of m740's F517 callee),
  the "Processor specific" modmerge family (z8 now a member), the ioport loader template (m740),
  and the sreg-changed "assume" annotator (m7700, sibling of mc6816's F537 callee).
