# procs-body-w74 findings - one level deeper in the init chains of st7, st9, st20, z8, m740, m7700

Worker: procs-body-w74 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one function below the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths.

Method: one private Ghidra 12.2 project under `C:\Users\palaa\code\zerg-work\procs-body-w74\proj`
(project `procs-body-w74`); the six DLLs imported once with `-noanalysis` (8 GB heap, JDK 25) and
decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Decompiled output:
`zerg-work\procs-body-w74\decomp\`. Before selection every candidate was grepped (bare hex, which also
catches `FUN_...` and decompile file names) over the report and all `ida-re\evidence` files
(2,508 files). Addresses are image-base-relative (PE base 0x130000000) and meaningful only inside
their own module.

| module | parent notifier | chosen callee | how reached | earlier evidence for this address |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130004084** @ 0x130004084 | notify 0x60 | none (zero hits) |
| st9 | FUN_130006f80 | **FUN_130006bf0** @ 0x130006bf0 | notify 4 | none (zero hits) |
| st20 | FUN_130002070 | **FUN_1300016d0** @ 0x1300016d0 | notify 0xd -> FUN_130001820 | cross-DLL numeric only (script.dll, w22) |
| z8 | FUN_130003950 | **FUN_130005004** @ 0x130005004 | notify 0x60 | none (zero hits) |
| m740 | FUN_130002780 | **FUN_130001d90** @ 0x130001d90 | notify 0x13 -> FUN_130001c90 | cross-DLL numeric only (st7 F681) |
| m7700 | FUN_130003930 | **FUN_130004900** @ 0x130004900 | notify 8 | call-site only in a notifier decompile |

## st7 - FUN_130004084 @ 0x130004084 (notify 0x60, TLS once-init completion)

- Behavior: completes the module's thread-safe one-time initialization. Takes a pointer to the once
  flag, locks, increments a global counter, stores the counter both through the caller's pointer and
  into the calling thread's TLS init slot, unlocks and wakes all waiters.
- Offsets: global counter `0x13000a108`; once flag passed in (`0x13000a160` at the notifier call
  site); SRW lock `0x13000a170`; condition variable `0x13000a168`; per-thread state =
  `*(TEB:0x58 + __tls_index*8) + 4`. Notifier case 0x60 first checks that TLS value against the
  once flag, calls the acquire half FUN_1300040f0(0x13000a160) and proceeds only if the flag is
  still -1; it then stores the 24-byte record {proc+0x78, -1, 0x53} at
  `0x13000a148/0x13000a150/0x13000a158` and calls this function - the record is then fetched with
  `func_0x130003f84(param_3, 0x13000a148, 1)`.
- Trap paths: none - no `interr`/`swi`. The "could not recover jumptable" warnings at 0x1300040e6/
  0x130005066 are decompiler artifacts of the IAT-indirect WakeAllConditionVariable call.
- Note: z8 FUN_130005004 (below) has an identical decompiled body, and both DLLs use the same
  global addresses - one shared source template laid out identically in each module.
- Evidence: `decomp\dll_0x130004084_130004084_st7.dll.c`, parent
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st9 - FUN_130006bf0 @ 0x130006bf0 (notify 4, callui(0x1c) dialog wrapper)

- Behavior: UI-dialog forwarder used while loading the module configuration. It spills its last two
  arguments into a vararg home area and calls the ida.dll `callui` pointer with
  `(0x1c, 0, 0, 0, param_1, param_2, &va)`: dialog code **0x1c** (a new code in the documented
  callui space), three zero arguments, then the two caller values and the varargs. It returns
  callui's result in EAX (the decompiled signature is void; the caller tests the value).
- Offsets: callui code 0x1c; varargs stored at stack `-0x18`/`-0x20`; `callui_exref` is the IAT
  pointer. At the notifier call site: `iVar5 = FUN_130006bf0(1, &UNK_13000f2c8)` and only
  `iVar5 == 1` proceeds to reload the ioport vector (FUN_130007f40 persists proc+0x1244 through the
  netnode tag 0x41, then FUN_1300079e0).
- Trap paths: none - no `interr`/`swi`; a cancelled dialog just skips the reload.
- Evidence: `decomp\dll_0x130006bf0_130006bf0_st9.dll.c`, parent
  `dll_0x130006f80_130006f80_st9.dll.c`.

## st20 - FUN_1300016d0 @ 0x1300016d0 (notify 0xd chain, op_t output dispenser)

- Behavior: every direct callee of FUN_130002070 is already covered by F455/F532/F595/F604/F609/
  F617/F659/F679/F681/F684/F686, so this is the first undocumented function one level below: the
  case-0xd handler FUN_130001820 builds a qstring name (allocator thunks 0x13000317e/0x130003190)
  from `ph+0x28`/`ph+0x30` and passes a format (`UNK_130006cc0` when `ph+0x28 == 0`, else
  `UNK_130006cd0`) into FUN_1300016d0. The body is a single virtual dispatch:
  `(**(code **)(*param_1 + 0x90))()` - the op_t/outctx vtable slot **+0x90** (the output-line
  helper; the same slot was documented for AVR in F625 and for st9 in w73's FUN_130004b40). The
  decompiler cannot recover the forwarded arguments; the call site shows the qstring and format
  are consumed there.
- Offsets: vtable slot +0x90; caller-side name pair `ph+0x28`/`ph+0x30` with `ph = *(proc+0x18)`.
- Trap paths: none - no `interr`/`swi`, no globals.
- Evidence: `decomp\dll_0x1300016d0_1300016d0_st20.dll.c`, `dll_0x130001820_130001820_st20.dll.c`,
  parent `dll_0x130002070_130002070_st20.dll.c`.

## z8 - FUN_130005004 @ 0x130005004 (notify 0x60, TLS once-init completion)

- Behavior: identical twin of st7's FUN_130004084 - lock `0x13000a170`, increment `0x13000a108`,
  publish the counter through the once-flag pointer and into the TLS state dword at
  `*(TEB:0x58 + __tls_index*8) + 4`, unlock, `WakeAllConditionVariable(0x13000a168)`.
- Offsets: as st7: counter 0x13000a108, once flag 0x13000a160 (call-site), lock 0x13000a170,
  condvar 0x13000a168; the notifier's wait half is FUN_130005070 (already named in w65's evidence as
  the wait routine) and the 24-byte record {proc+0x78, -1, 0x53} again sits at
  0x13000a148/0x13000a150/0x13000a158 before `func_0x130004e84(param_3, 0x13000a148, 1)`.
- Trap paths: none - no `interr`/`swi`; same WakeAllConditionVariable jumptable artifact.
- Evidence: `decomp\dll_0x130005004_130005004_z8.dll.c`, parent
  `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_130001d90 @ 0x130001d90 (record dispatcher case 2/7, operand printer)

- Behavior: the operand printer reached from the case-0x13 record dispatcher FUN_130001c90 (F537)
  for record types 2 and 7 (`FUN_130001d90(param_1, param_2, 1)`). Reads the operand flags byte,
  emits an opening token for each set flag, optionally resolves and prints an address expression,
  prints the operand value with a width-dependent type, then closes the tokens.
- Offsets: operand flags byte `param_2 + 0x20` (bit 1 -> open 0x28, closed later with 0x29;
  bit 0 -> emit 0x5c and force width 8, else width 0x10); operand displacement qword
  `param_2 + 0x10`; address argument = `param_1[0x1c] * 0x10 + disp` (field at +0xe0 of the printer
  object scaled by a 16-byte record stride) passed to vtable slot **+0x70**; on a zero result vtable **+0x38**(0x12)
  opens a bracket that **+0x40**(0x12) closes; the value itself goes through vtable **+0x10** with
  type **0xa1** (or **0x91** when the width was reduced to 8); opening/closing tokens go through
  vtable **+0x18**.
- Trap paths: none in this body - no `interr`/`swi`; the 0x2728+swi(3) trap documented for the
  dispatcher in F537 lives in the parent, not here.
- Note: numeric collision only - st7 also has a FUN_130001d90, the decode probe of F681; different
  DLL, unrelated body.
- Evidence: `decomp\dll_0x130001d90_130001d90_m740.dll.c`, `dll_0x130001c90_130001c90_m740.dll.c`,
  parent `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_130004900 @ 0x130004900 (notify 8, callui(0x18,2) message wrapper)

- Behavior: message-box forwarder for the "no device" diagnostic. It homes its trailing arguments
  and calls `callui(0x18, 2, param_1, &va)` - dialog code **0x18** with second argument **2** (the
  same pair as m740's "No devices defined" wrapper, F684), the text in param_1 and the varargs
  after it.
- Offsets: callui code 0x18, second argument 2; varargs at stack `-0x10`/`-0x18`/`-0x20`. At the call site
  (notifier case 8, after the config-name compare fails):
  `FUN_130004900(&UNK_130008468, &UNK_130007a98)` with the literal `m7700.cfg`, i.e. the text
  `No devices are defined in the configuration file %s`.
- Trap paths: none - no `interr`/`swi`; the option-string parse in the same notifier case is what
  carries the 0x2860 trap (documented previously).
- Note: only hit in the corpus is the call-site line in an earlier notifier decompile
  (`dll_0x130003930_130003930.c`); no findings entry documents the function itself.
- Evidence: `decomp\dll_0x130004900_130004900_m7700.dll.c`, parent
  `dll_0x130003930_130003930_m7700.dll.c`.
