# procs-body-w51 findings - one deeper notifier callee for st7, st20, st9, z8, m740, m7700

Worker: procs-body-w51. Scope: for each of **st7, st20, st9, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths.
Nothing else.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w51\ghidra-w51`
(project `proj-w51`), six DLLs imported with `-noanalysis`, then analyzed once per DLL and
decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java` (8 GB heap, JDK 25).
Output: `zerg-work\procs-body-w51\decomp\<module>\`. Every chosen address was grepped (bare hex)
over the report and all `ida-re\evidence` `*.md/*.txt/*.c/*.log` before selection. Addresses are
image-base-relative (PE base 0x130000000) and meaningful only inside their own module.

| module | notifier | chosen callee | notify case | earlier evidence |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130001ee0** @ 0x130001ee0 | 0x11 | absent |
| st20 | FUN_130002070 | **FUN_130001900** @ 0x130001900 | 0xc | absent |
| st9 | FUN_130006f80 | **FUN_130005ba0** @ 0x130005ba0 | 0x11 | absent |
| z8 | FUN_130003950 | **FUN_130002bf0** @ 0x130002bf0 | 0xc | absent |
| m740 | FUN_130002780 | **FUN_130001ab0** @ 0x130001ab0 | 0xc | only call site in the old notifier dump |
| m7700 | FUN_130003930 | **FUN_1300049b0** @ 0x1300049b0 | 0x5e | only call sites in old notifier decompiles |

## st7 - FUN_130001ee0 @ 0x130001ee0 (notify case 0x11)

- Behavior: outctx line-prologue helper that emits the two prefix groups of an instruction before
  the instruction itself. It calls outctx vtable `+0x120()` (no arguments), then `+0x128(ctx,0)`.
  It tests byte `ctx+0x131` and byte `ctx+0x159`; for each set flag it emits `','` (0x2c) through
  slot `+0x18`, a space (0x20) through `+0x58`, and then `+0x128(ctx,1)` resp. `+0x128(ctx,2)` -
  i.e. flag 1 is prefix group 1, flag 2 is prefix group 2. Finally `+0x138(ctx)` and the indirect
  instruction printer `+0x78(ctx,0xffffffff)` (tail call, the decompiler flags the jumptable).
- Offsets: outctx fields `+0x131`, `+0x159` (the same two prefix flags as m740's emitter, F605);
  vtable slots `+0x18`, `+0x58`, `+0x78`, `+0x120`, `+0x128`, `+0x138`.
- Trap paths: none - no stack frame, no `/GS` cookie, no `interr`/`swi`.
- Cross-module: the first 20 decompiled lines are identical to st9's FUN_130005ba0 (below), a
  shared ST-family source template.
- Evidence: `decomp\st7\dll_0x130001ee0_130001ee0_st7.dll.c`, parent
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st20 - FUN_130001900 @ 0x130001900 (notify case 0xc)

- Behavior: the case-0xc outctx helper. It calls outctx vtable `+0x168(ctx,1,0,0)` - selector 1,
  no text - and then `+0x98(ctx)` (tail).
- Offsets: outctx vtable slots `+0x168`, `+0x98`.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Cross-module: the same `+0x168` slot carries the per-module mode constant for case 0xc in three
  modules: st20 selector 1, z8 selector 7, m740 selector 0xb (below).
- Evidence: `decomp\st20\dll_0x130001900_130001900_st20.dll.c`, parent
  `dll_0x130002070_130002070_st20.dll.c`.

## st9 - FUN_130005ba0 @ 0x130005ba0 (notify case 0x11)

- Behavior: the st7 prefix prologue (same slots `+0x120`, `+0x128(0)`, flags `+0x131`/`+0x159`,
  `+0x18`/`+0x58`/`+0x128(1|2)`, `+0x138`), extended by a pending-value emitter: when
  `*(state + 0x1238) != 0` (state reached as `param_1[0x4d]`) it prints a space, then
  `+0x30(value, 4)` for `*(param_1[0x4f] + 0x30)`, a space, `+0x30(*(state + 0x1238), 4)`, and -
  if `*(param_1[0x4f] + 0x150) != 0` - a space plus that value; finally it clears `+0x1238` and
  tail-calls the instruction printer `+0x78(ctx,0xffffffff)`.
- Offsets: pointer slots `param_1[0x4d]` = `+0x268` (processor state), `param_1[0x4f]` = `+0x278`;
  state fields `+0x1238` (pending operand) and the sub-object fields `+0x30`, `+0x150`; outctx
  vtable `+0x18/+0x30/+0x58/+0x78/+0x120/+0x128/+0x138`.
- Trap paths: none in this callee - no `interr`/`swi`, no cookie. The warning at 0x130005ce0 is
  the unrecovered indirect tail call, not a trap.
- Evidence: `decomp\st9\dll_0x130005ba0_130005ba0_st9.dll.c`, parent
  `dll_0x130006f80_130006f80_st9.dll.c`.

## z8 - FUN_130002bf0 @ 0x130002bf0 (notify case 0xc)

- Behavior: the case-0xc outctx helper: a single tail call `+0x168(ctx,7,0,0)` (selector 7, no
  text). Same vtable slot as st20 and m740's case-0xc helpers with a different mode constant.
- Offsets: outctx vtable slot `+0x168`.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Evidence: `decomp\z8\dll_0x130002bf0_130002bf0_z8.dll.c`, parent
  `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_130001ab0 @ 0x130001ab0 (notify case 0xc)

- Behavior: the case-0xc outctx helper with text: it takes the configured device name from the
  processor object (`ptr` at `+0x88`, `len` at `+0x90`), falls back to `DAT_130005cfa` when the
  length is 0, and tail-calls `+0x168(ctx,0xb,0,name)`.
- Offsets: proc `+0x88`/`+0x90` (qstring); outctx vtable `+0x168`. `DAT_130005cfa` resolves to an
  empty string - a NUL byte in `.rdata` at RVA 0x5cfa immediately after the packed format
  descriptor `01 1b "%s %s" 02 1b 00 00`, so the "default name" is literally the empty string.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Note: 0x130001ab0 appears elsewhere only as a call site inside the old notifier dump
  `dll_0x130002780_130002780.c`; the callee itself was never documented.
- Evidence: `decomp\m740\dll_0x130001ab0_130001ab0_m740.dll.c`, parent
  `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_1300049b0 @ 0x1300049b0 (notify case 0x5e)

- Behavior: the modmerge-handler registration. It builds the qstring `"Processor specific"`
  (0x12 chars + NUL, capacity 0x13), copies it into a registration record, fills the record with
  `{param_1, name, 0xffffffff, 2, 3}`, runs a TLS-guarded one-time `atexit(FUN_130005f30)`
  (guard `DAT_13000a164`), calls
  `create_std_modmerge_handlers(&record, DAT_13000a140, &PTR_PTR_13000a090, 0, 0)` and frees the
  qstring.
- Offsets: record `+0` = param_1, `+8/+0x10/+0x18` = name qstring `{ptr,len,cap}`, `+0x20` =
  0xffffffff, `+0x24` = 2, `+0x28` = 3.
- Trap paths: none explicit - no `interr`/`swi`, no cookie; the atexit/TLS guard is the same
  pattern as st7's F604 registration.
- Note: fourth module in the shared `"Processor specific"` registration family after m740/pic16
  (F546), spc700 (F575) and st7 (F604).
- Evidence: `decomp\m7700\dll_0x1300049b0_1300049b0_m7700.dll.c`, parent
  `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six fresh addresses: four are ABSENT from all `ida-re` evidence; m740 0x130001ab0 and m7700
  0x1300049b0 occur only as call sites in earlier notifier decompiles and are now closed into
  documented functions.
- Recurring shapes reinforced: the notify-0xc `outctx+0x168` call with a per-module mode constant
  (st20 1, z8 7, m740 0xb), the st7/st9 notify-0x11 prefix prologue twin reading `+0x131`/`+0x159`,
  and the `"Processor specific"` modmerge registration family (m7700 now the fourth member).
- Trap survey: none of the six chosen callees contains `interr` or `swi`; the procs trap map is
  unchanged by this wave.
