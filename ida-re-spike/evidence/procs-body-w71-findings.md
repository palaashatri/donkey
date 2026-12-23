# procs-body-w71 findings - one deeper notifier callee for st7, st9, st20, z8, m740, m7700

Worker: procs-body-w71 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w71\ghidra-w71`
(project `proj-w71`), the six DLLs imported once each with `-noanalysis` (8 GB heap, JDK 25),
decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java` plus local
`DumpListing.java` / `DumpBytes.java` where branch folding or string contents needed confirmation.
Decompiled output: `zerg-work\procs-body-w71\decomp\<module>\`, listings `...\listing\`. Every
candidate callee of each notifier was grepped (bare hex, which also catches `FUN_...` and decompile
file names) over the report and all `ida-re\evidence` `*.md/*.txt/*.c/*.log` before selection.
Addresses are image-base-relative (PE base 0x130000000) and meaningful only inside their own module.

| module | notifier | chosen callee | notify case | earlier evidence for this address |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130001d90** @ 0x130001d90 | 0x2b | only m740's function at the same numeric address (w25); rejected as a collision by w46 |
| st20 | FUN_130002070 | **FUN_130001460** @ 0x130001460 | 0x20 | only c166's function at the same numeric address (report, w24/w56); rejected by w46 |
| st9 | FUN_130006f80 | **FUN_130004510** @ 0x130004510 | 0xb | only alpha's sub-table slot at the same numeric address (w6) |
| z8 | FUN_130003950 | **FUN_130003190** @ 0x130003190 | 5 | only AVR's ioport loader at the same numeric address (w15/w21/w34/w43) |
| m740 | FUN_130002780 | **FUN_130002590** @ 0x130002590 | 8 | only a call site in m740's own notifier dump |
| m7700 | FUN_130003930 | **FUN_130002990** @ 0x130002990 | 0xc | only st7's ioport loader at the same numeric address (F455, w10/w16/w23/w50) |

## st7 - FUN_130001d90 @ 0x130001d90 (notify case 0x2b)

- Behavior: decode probe. It builds a temporary `insn_t` on the stack (constructor FUN_130001820),
  calls `decode_insn` (0x130003e58) on it with the single argument the notifier passes (`*param_3`),
  and returns the u16 at insn `+0x1a` (instruction size) only when the decode result is >= 1 AND the
  decoded itype (u16 at insn `+0x18`) is 0x29; otherwise it returns 0. So it answers "is the next
  instruction of itype 0x29, and how long is it".
- Offsets: temporary insn at RSP+0x20; itype `+0x18`, size `+0x1a`; `/GS` cookie DAT_13000a0c0,
  checker 0x130004020.
- Trap paths: none - no `interr`/`swi`; only the stack-cookie check.
- Note: 0x130001d90 is documented for m740's operand wrapper (w25) - different DLL; st7's own
  function was never documented.
- Evidence: `decomp\st7\dll_0x130001d90_130001d90_st7.dll.c`,
  `listing\listing_0x130001d90_130001d90_st7.dll.txt`, parent `dll_0x130002d80_130002d80_st7.dll.c`.

## st20 - FUN_130001460 @ 0x130001460 (notify case 0x20)

- Behavior: zero-run probe. Only when the insn itype (`+0x18`) is 0x2b does it scan eight 16-bit
  words backwards from the instruction EA (`+0x10`): `get_word(EA)`, `get_word(EA-2)`, ...
  `get_word(EA-0xe)`. It returns 1 as soon as one word is nonzero and 0 when all eight words are
  zero; for every other itype it returns 1. (Inference: it recognises an instruction embedded in a
  >= 16-byte zero run - data or alignment - so the caller can reject it.)
- Offsets: insn `+0x18` itype (u16), `+0x10` EA (qword).
- Trap paths: none - no `interr`/`swi`, no cookie.
- Note: 0x130001460 is documented for c166 (report + w24/w56) - different DLL; st20's own function
  was never documented.
- Evidence: `decomp\st20\dll_0x130001460_130001460_st20.dll.c`, parent
  `dll_0x130002070_130002070_st20.dll.c`.

## st9 - FUN_130004510 @ 0x130004510 (notify case 0xb, the ana handler)

- Behavior: the instruction-analysis core behind case 0xb (returns 1; the notifier maps nonzero to
  success -1). It reads the itype (insn `+0x18`), looks it up in a processor descriptor table
  (descriptor at proc `+0x10`; lower bound `+0x68`, upper `+0x6c`, array `+0x70`, 0x10-byte records,
  flags dword at record `+8`), derives the bank flag byte at proc `+0x124a` (`~bit0`), clears it for
  itypes 0x49/0x4a with insn `+0x1c` == 2, and for each present operand (insn `+0x29`/`+0x51`/`+0x79`,
  operand fields `+0x28`/`+0x50`/`+0x78`) calls FUN_130003ed0 with descriptor bits 2/3/4. When
  proc `+0x124a` is set it adds a code reference `add_cref(EA, EA+size, 0x15)`.
  Then register-bank tracking: itypes 0x56/0x57/0x58/0x59 update sreg 0x220/0x221 through
  `split_sreg_range` with values built from insn `+0x30` and the current sreg; 0x59 also comments the
  R240-R255 page switch. In the 0x56-0x58 path, when the range is not user-defined
  (`get_flags_ex(EA,4)` bit 0xb), it reads sreg 0x220 and sets a comment mapping r0..r15 to the
  R-register numbers computed from the low and high byte of the bank value (each x8). Finally, when
  `getinf_flag(10,4)` is set, itype is 0x4b and `get_auto_state()` is 0x28, it recovers a switch
  table: `get_switch_info` into a 0x58-byte local, then (depending on flags bit 0x17, bit 0x10 and
  ncases >= 2) deletes the old table and either installs/creates a new one via FUN_130004490(0x28,...)
  or calls `del_switch_info`.
- Offsets: proc `+0x10` descriptor ptr, `+0x124a` bank flag byte; descriptor `+0x68`/`+0x6c` bounds,
  `+0x70` array, 0x10-byte records with flags dword `+8`; insn `+0x10` EA, `+0x18` itype, `+0x1a`
  size, `+0x1c`, `+0x28`/`+0x50`/`+0x78` operands, `+0x29`/`+0x51`/`+0x79` presence bytes, `+0x30`
  operand value; sregs 0x220/0x221.
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie (DAT_1300120c0). Failure paths are
  return-based (`del_switch_info`, `qfree` of the switch-info vector).
- Note: 0x130004510 is slot [1] of alpha's +0x80 sub-table (w6) - different DLL; st9's own function
  was never documented.
- Evidence: `decomp\st9\dll_0x130004510_130004510_st9.dll.c`,
  `listing\listing_0x130004510_130004510_st9.dll.txt`, parent `dll_0x130006f80_130006f80_st9.dll.c`.

## z8 - FUN_130003190 @ 0x130003190 (notify case 5)

- Behavior: ioport configuration reload on the ioport sub-object at proc `+0x80`. Early exit when the
  device qstring (ptr `+8`, len `+0x10`) is "NONE". Otherwise it queries the cfg file name through
  vtable `+0x48` into a 0x104-byte buffer, clears the enabled qword `+0x40`, asks the predicate vtable
  `+0x10` and stores its result (0 when false) as the mode dword `+0x50`, frees the old 0x58-byte
  record vector (`+0x20`, capacity `+0x30`), calls `read_ioports(&vector, &device, cfg, callbacks)` with
  the callback table {PTR_FUN_130007f98, param_1}, and when mode bit 0 is set and count `+0x28` != 0
  walks the records calling vtable `+0x20(port, name, comment)`, substituting the empty string at
  0x1300079fb (verified byte 0) for absent name/comment.
- Offsets: object vtable `+0`; name ptr `+8`, len `+0x10`; vector `+0x20`, count `+0x28`, capacity
  `+0x30`, enabled `+0x40`, mode `+0x50`; record stride 0x58 with port `+0`, name `+8`/`+0x10`,
  comment `+0x20`/`+0x28`; vtable slots `+0x10` (predicate), `+0x20` (port callback), `+0x48`
  (cfg name query).
- Trap paths: none - no `interr`/`swi`; `/GS` cookie DAT_13000a0c0 only. `strcmp("NONE")` and a false
  predicate are the silent exits.
- Note: 0x130003190 is the AVR ioport/register config loader documented in w15/w21/w34/w43 -
  different DLL; z8's own function was never documented.
- Evidence: `decomp\z8\dll_0x130003190_130003190_z8.dll.c`, parent
  `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_130002590 @ 0x130002590 (notify case 8, device dialog)

- Behavior: qstring assignment helper. param_1 is a qstring `{ptr[0], len[1], cap[2]}`: when
  cap < n+1 it grows with `qvector_reserve`, then sets len = n+1, memmoves n bytes from the source and
  NUL-terminates at `ptr[n]`.
- Offsets: qstring fields `+0`/`+8`/`+0x10`.
- Trap paths: none - no `interr`/`swi`; the only failure route is the allocator inside
  `qvector_reserve`.
- Note: the identical decompiled body exists in st7 (0x130002b50), st20 (0x130001e80) and m7700
  (0x1300036a0) - one qstring helper compiled into many processor modules. 0x130002590 appears
  earlier only as a call site in m740's own notifier dump; no other module documents it.
- Evidence: `decomp\m740\dll_0x130002590_130002590_m740.dll.c`, parent
  `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_130002990 @ 0x130002990 (notify case 0xc)

- Behavior: device annotation with a trap. It emits the ioport device name through outctx vtable
  `+0x168` (id 0xb, 0, name), where name is the string at proc `+0x88` when its length (`+0x90`) is
  nonzero and the empty-string constant at 0x130007033 otherwise (verified byte 0). Then, only when
  bit 3 of the processor descriptor flags byte (descriptor at proc `+0x18`, byte `+4`) is set, it
  reads the MCU mode dword at proc `+0x100`: mode 0 prints ".MCU M37700" (0x1300078d0) and mode 1
  prints ".MCU M37750" (0x1300078e0) through FUN_130002670(outctx, 0xffff, string); any other value
  is a fatal inconsistency.
- Offsets: proc `+0x88` name ptr, `+0x90` name len, `+0x100` mode dword; procdesc `+0x18` from proc,
  flags byte `+4` bit 3; outctx vtable `+0x168`; strings 0x130007033 (empty), 0x1300078d0,
  0x1300078e0.
- Trap paths: mode not in {0,1} -> `interr(0x272d)`, or `swi(3)` (INT3) when `under_debugger`
  (global 0x1300063a0) is set. **0x272d is absent from the report and all evidence - a new
  trap-map entry.**
- Note: 0x130002990 is st7's ioport loader (F455) - different DLL; m7700's own function was never
  documented.
- Evidence: `decomp\m7700\dll_0x130002990_130002990_m7700.dll.c`,
  `listing\listing_0x130002990_130002990_m7700.dll.txt`, parent
  `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six fresh subjects: m740's 0x130002590 appears earlier only as a call site in m740's own notifier
  dump; the other five appear elsewhere only for different DLLs at the same numeric address (noted
  per section). No chosen address was a documented subject of an earlier wave.
- Trap survey: only m7700's chosen body contains a trap (new 0x272d + swi(3)); none of the other
  five has `interr`/`swi`, only `/GS` cookie checks in st7/st9/z8.
- Shared shapes seen while screening (all in this workspace): the qstring helper (st7/st20/m740/
  m7700, four identical bodies), the CRT once-init SRW-lock/condition-variable wait routine
  (st7 0x1300040f0, st20 0x1300033e0, z8 0x130005070, m740 0x130003ac0, m7700 0x130004ef0), and the
  ioport reload handler (z8 0x130003190, m7700 0x1300034e0) - the same cross-module template reuse
  already noted in F546/F575/F612.
