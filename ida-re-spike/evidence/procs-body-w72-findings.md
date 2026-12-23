# procs-body-w72 findings - one deeper notifier callee for st7, st9, st20, z8, m740, m7700

Worker: procs-body-w72 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w72\ghidra-w72`
(project `proj-w72`), the six DLLs imported once each with `-noanalysis` (8 GB heap, JDK 25),
decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Decompiled output:
`zerg-work\procs-body-w72\decomp\<module>\`. Every candidate callee of each notifier was grepped
(bare hex, which also catches `FUN_...` and decompile file names) over the report and all
`ida-re\evidence` files before selection. Addresses are image-base-relative (PE base 0x130000000) and
meaningful only inside their own module.

| module | notifier | chosen callee | notify case | earlier evidence for this address |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130002410** @ 0x130002410 | 0xc | only f2mc's function at the same numeric address (F595/w27) + a w68 note that 78k0's copy was a rejected candidate |
| st9 | FUN_130006f80 | **FUN_130006bb0** @ 0x130006bb0 | 8 | none (zero hits) |
| st20 | FUN_130002070 | **FUN_130002f80** @ 0x130002f80 | 0x5e | only sam8's LPH[6] init at the same numeric address (w12/w15) |
| z8 | FUN_130003950 | **FUN_130002630** @ 0x130002630 | 0x11 | none (zero hits) |
| m740 | FUN_130002780 | **FUN_1300035b0** @ 0x1300035b0 | 8 | none (zero hits) |
| m7700 | FUN_130003930 | **FUN_130003850** @ 0x130003850 | 4 | only a call site in w18's notifier dump |

## st7 - FUN_130002410 @ 0x130002410 (notify case 0xc)

- Behavior: outctx operand helper. It calls outctx vtable `+0x168(ctx, 9, 0, 0)` - the generic
  emit slot already seen in F617 (`outctx+0x168(ctx,1,0,0)`) - then tail-calls vtable `+0x98(ctx)`.
  The argument is the outctx object itself; the id 9 selects what is emitted.
- Offsets: vtable slots `+0x168` (emit, id 9, two zero args) and `+0x98` (tail-called; the decompiler
  warns "could not recover jumptable at 0x130002438 - treating indirect jump as call").
- Trap paths: none - no `interr`/`swi`, only vtable dispatch.
- Note: the bare address 0x130002410 is f2mc's documented function (F595/w27) and 78k0's
  case-0x13 thunk target (w68) - different DLLs. st7's own copy was never documented. Also checked:
  st7's case-0x13 thunk 0x130002180 is `jmp 0x130001f80` (bytes `e9 fbfdffff`), i.e. it does NOT lead
  here.
- Evidence: `decomp\st7\dll_0x130002410_130002410_st7.dll.c`, parent
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st9 - FUN_130006bb0 @ 0x130006bb0 (notify case 8)

- Behavior: callui(0x1e) vararg wrapper - it spills its three varargs into a va block and forwards
  `callui_ex(0x1e, fmt, &va)`. Call site: `FUN_130006bb0(&UNK_13000f100, param_1 + 0x1248)`, where
  0x13000f100 is the ST9 options help text ("HELP\nST9 Related options :\n\n General registers print
  style ...", explaining the decimal/hexadecimal/binary register formats) and the va target is the
  u16 at proc `+0x1248`. The notifier then maps that u16 (0/1/2) to proc `+0x1244` = 1/2/4 and calls
  FUN_1300079e0 (the register-name writer of F455).
- Offsets: proc `+0x1248` (u16 style index written by the dialog), `+0x1244` (dword style class);
  callui id 0x1e.
- Trap paths: none - no `interr`/`swi`.
- Note: m32r's FUN_130003940 was already characterized as a callui(0x1e) dialog wrapper (w7); this is
  the same UI channel, first documented for ST9.
- Evidence: `decomp\st9\dll_0x130006bb0_130006bb0_st9.dll.c`, parent
  `dll_0x130006f80_130006f80_st9.dll.c`.

## st20 - FUN_130002f80 @ 0x130002f80 (notify case 0x5e)

- Behavior: Processor-specific modmerge registration. It builds the string "Processor specific"
  (0x12 chars + NUL at +0x12) in a temporary qstring, copies it (`qalloc_or_throw` + `memcpy`,
  len = cap = 0x13), fills a descriptor {first qword = the case-0x5e argument, qstring name,
  dword 0xffffffff, dword 2, dword 3} and calls ida.dll **create_std_modmerge_handlers**
  (&desc, 0x130009140, 0x130009090, 0, 0) - the import at thunk 0x130003274, resolved from the PE
  import table. Then a TLS once-init: FUN_1300033e0(0x130009164) waits; if the guard is -1 it calls
  FUN_130003834(&UNK_1300044d0) and publishes with FUN_130003374 (AcquireSRWLockExclusive,
  increment global, store to TLS, ReleaseSRWLockExclusive, WakeAllConditionVariable). Finally the
  copied string is freed.
- Offsets: descriptor `+0` argument, `+8`/`+0x10`/`+0x18` qstring, `+0x20` 0xffffffff, `+0x24` 2,
  `+0x28` 3; handler table 0x130009090; global 0x130009140; once guard 0x130009164, SRW lock
  0x130009170, condition variable 0x130009168; init callback 0x1300044d0.
- Trap paths: none - no `interr`/`swi`; allocation failure goes through `qalloc_or_throw`.
- Note: sam8's LPH[6] init sits at the same numeric address (w12/w15) - different DLL. This is
  st20's own copy of the "Processor specific modmerge" family (F546/F575/F604/F617), now with the
  exact ida.dll API name.
- Evidence: `decomp\st20\dll_0x130002f80_130002f80_st20.dll.c`, parent
  `dll_0x130002070_130002070_st20.dll.c`.

## z8 - FUN_130002630 @ 0x130002630 (notify case 0x11)

- Behavior: outctx operand-list separator helper. Sequence: vtable `+0x120()` (no args), then
  `+0x128(0)`; when outctx byte `+0x131` is nonzero it emits ',' via `+0x18(0x2c)`, ' ' via
  `+0x58(0x20)` and re-enables with `+0x128(1)`; finally `+0x138()` and a tail call `+0x78(-1)`.
- Offsets: outctx vtable slots `+0x120`, `+0x128`, `+0x18`, `+0x58`, `+0x138`, `+0x78`; outctx flag
  byte `+0x131` - the same prefix flag documented for m740/m7900/st7/st9 in F605/F617.
- Trap paths: none - no `interr`/`swi`.
- Note: zero prior hits for 0x130002630 across the report and all evidence.
- Evidence: `decomp\z8\dll_0x130002630_130002630_z8.dll.c`, parent
  `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_1300035b0 @ 0x1300035b0 (notify case 8)

- Behavior: callui(0x18, 2) message wrapper - spills its varargs to a va block and calls
  `callui_ex(0x18, 2, fmt, &va)` (0x18 is the UI message channel per w28/w39/w40/w56). Call site:
  `FUN_1300035b0(&UNK_130006368, auStack_138)` where 0x130006368 = "No devices are defined in the
  configuration file %s" and auStack_138 is the 0x104-byte cfg-path buffer read via the +0x80
  sub-object vtable `+0x48`. It fires when the configured device name equals "NONE" (0x130006350).
- Offsets: va block of four qwords on the stack; format string 0x130006368; compared constant
  "NONE" at 0x130006350.
- Trap paths: none - no `interr`/`swi`.
- Note: zero prior hits for 0x1300035b0.
- Evidence: `decomp\m740\dll_0x1300035b0_1300035b0_m740.dll.c`, parent
  `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_130003850 @ 0x130003850 (notify case 4)

- Behavior: callui(0x18, 1) message wrapper. Called at the end of case 4 with fmt 0x130007ab0, the
  long help text "AUTOHIDE REGISTRY\nYou have loaded a file for the Mitsubishi 7700 family
  processor... two different 'length modes' ... fM ... fX ... Alt-G", i.e. the fM/fX virtual-segment
  explanation shown after the device setup / sreg 9,10,0xb reset loop. Its sibling FUN_130004900
  @ 0x130004900 uses the same id 0x18 with argc 2 for "No devices are defined in the configuration
  file %s" (string 0x130008468, case 8), and FUN_130004900 is byte-identical in shape to m740's
  wrapper above.
- Offsets: callui argc field 1 (help text) vs 2 (message with one %s); fmt pointers 0x130007ab0 and
  0x130008468.
- Trap paths: none - no `interr`/`swi`.
- Note: 0x130003850 appears earlier only as a call site in w18's notifier dump - this closes it into
  a documented function.
- Evidence: `decomp\m7700\dll_0x130003850_130003850_m7700.dll.c`,
  `dll_0x130004900_130004900_m7700.dll.c`, parent `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six fresh subjects: st9/st20/z8/m740 addresses had zero or cross-DLL-only hits; st7's had a
  cross-DLL hit plus a rejected-candidate note; m7700's appeared only as a call site. No chosen
  address was a documented subject of an earlier wave.
- Trap survey: none of the six chosen bodies contains `interr`/`swi`; the notifiers' remaining trap
  entries were all documented before (0x288b st7 F595, 0x275d/0x275e st9 F512, 0x2889 st20 F482,
  0x2728 m740 F537, 0x272d m7700 F681).
- Shared shapes seen while screening: the callui(0x18) message wrapper (m740 0x1300035b0, m7700
  0x130003850/0x130004900), the outctx emit helper (st7 0x130002410, z8 0x130002630), the mode
  predicate FUN(5) in {2 | mask 0xfffffff6} (st9 0x130006cc0 and z8 0x1300034d0 are two identical
  copies), and the CRT once-init setter (st20 0x130003374, m740 0x130003a54) - more instances of the
  cross-module template reuse already noted in F546/F575/F612.
