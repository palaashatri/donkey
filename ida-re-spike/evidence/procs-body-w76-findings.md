# procs-body-w76 - six deeper init-chain callees (st7, st9, st20, z8, m740, m7700)

Scope: for each of the six modules the LPH[6] init body was re-read from the module's own LPH
table, the slot-[0] notifier re-decompiled, and one direct callee with no documented body was
documented. Private Ghidra 12.2 project `zerg-work/procs-body-w76/procsbodyw76` (6 programs,
`-noanalysis` import, 8 GB heap); decompiles in `zerg-work/procs-body-w76/decomp/<module>/`.
Import thunks were resolved from each DLL's own PE import table (`resolve_thunk.py`, pefile), so
`func_0x...` names below are the ida.dll imports they really are. All addresses are
image-base-relative (PE base 0x130000000).

## st7 - notifier FUN_130002d80, chosen FUN_130004020 @ 0x130004020 (notifier epilogue stack guard)

- Behavior: the MSVC security-cookie failure reporter (`__report_gsfailure`), called from the
  notifier epilogue at `FUN_130004020(uStack_38 ^ (ulonglong)auStack_178)` (notifier line 173).
  It returns immediately when the argument equals the global cookie `_DAT_13000a0c0` and its high
  word is 0. Otherwise it queries `IsProcessorFeaturePresent(0x17)` (PF_FASTFAIL_AVAILABLE): when
  true it executes the `int 0x29` fast-fail intrinsic with code 2
  (FAST_FAIL_STACK_COOKIE_CHECK_FAILURE). When fast-fail is unavailable it captures the context
  (`FUN_1300049b8`: RtlCaptureContext + two RtlVirtualUnwind frames), fills the process-wide
  exception record, and calls `FUN_1300048b0`, which does `SetUnhandledExceptionFilter(0)`,
  `UnhandledExceptionFilter(&descriptor)` and finally `TerminateProcess(GetCurrentProcess(),
  0xc0000409)`.
- Offsets: cookie 0x13000a0c0; second cookie-related global 0x13000a100 (read into the record
  area); exception record 0x13000a1d0 (code 0xc0000409 = STATUS_STACK_BUFFER_OVERRUN at +0, flags
  1 at +4, exception address at +0x10, NumberParameters = 1 at +0x18, ExceptionInformation[0] = 2
  at +0x20); context record 0x13000a270; EXCEPTION_POINTERS descriptor at 0x130007a28 =
  {0x13000a1d0, 0x13000a270, 0, 0x140}; capture helper 0x1300049b8; raise/terminate helper
  0x1300048b0. Uniform block layout: for cookie base X, second global X+0x40, record X+0x110,
  context X+0x1b0.
- Trap paths: the two explicit ones - `int 0x29` (__fastfail(2)) when fast-fail is available, else
  UnhandledExceptionFilter + TerminateProcess(0xc0000409). No `interr`/`swi`.
- Collision check: 0x130004020 appears once in the corpus (w71: "checker 0x130004020"); no
  section and no behavior was ever described.
- Evidence: `decomp/st7/dll_0x130004020_130004020_st7.dll.c`, `dll_0x1300048b0_..._st7.dll.c`,
  `dll_0x1300049b8_..._st7.dll.c`, parent `decomp/st7/dll_0x130002d80_130002d80_st7.dll.c`.

## st9 - notifier FUN_130006f80, chosen FUN_130006cc0 @ 0x130006cc0 + FUN_130007f40 @ 0x130007f40 (case 4)

- Behavior: the two helpers of the 64K bank-split case. FUN_130006cc0 is the format predicate:
  `getinf(5)` (the IDA filetype info field) is tested against `v == 2 || ((v-5) & 0xfffffff6) == 0
  && v != 0xe`, i.e. it returns 1 exactly for {2, 5, 6, 13} - the raw/record input formats
  (f_BIN/f_HEX/f_MEX/f_SREC by the standard filetype order; the enum names are inferred, the
  numeric set is exact). Only when it returns 1 does case 4 ask
  "Do you want to split the loaded file contents into 64K banks?" (yes/no prompt
  `FUN_130006bf0(1, 0x13000f2c8)`) and split the first segment into 0x10000-byte banks. FUN_130007f40 then
  persists the register print style: it takes the dword at proc+0x1244 and calls ida.dll
  `netnode_supset(*(proc+0x78), 0xffffffffffffffff, &value, 8, 0x41)` - an 8-byte value under
  supval tag 0x41 on the `$ st9` node (same call case 8 performs inline after the options dialog
  maps the choice 0/1/2 to style 1/2/4). Case 4 ends by re-applying the style with the
  register-table writer FUN_1300079e0.
- Offsets: style dword proc+0x1244; style choice u16 proc+0x1248; netnode handle proc+0x78; tag
  0x41; question string 0x13000f2c8; `$ st9` name 0x13000f2bc.
- Trap paths: none - no `interr`/`swi` in either helper.
- Collision check: 0x130006cc0 is only named as a "mode predicate" in w72/w73 (and coincidentally
  as a data address in w74); 0x130007f40 is named in w46's rejected list and a w74 side note.
  Neither has a section or a documented body.
- Evidence: `decomp/st9/dll_0x130006cc0_130006cc0_st9.dll.c`, `dll_0x130007f40_..._st9.dll.c`,
  parent `decomp/st9/dll_0x130006f80_130006f80_st9.dll.c`.

## st20 - notifier FUN_130002070, chosen FUN_130003310 @ 0x130003310 (notifier epilogue stack guard)

- Behavior: the same `__report_gsfailure` template as st7 (above), reached from the notifier
  epilogue `FUN_130003310(uStack_48 ^ (ulonglong)auStack_a8)` (line 211) and also from the ioport
  config loader FUN_130001cc0 (line 69). Same checks: cookie compare, PF_FASTFAIL_AVAILABLE
  (0x17) -> `int 0x29` with code 2, else context capture + exception record +
  UnhandledExceptionFilter + TerminateProcess(0xc0000409).
- Offsets: cookie 0x1300090c0; second cookie-related global 0x130009100; record 0x1300091d0;
  context 0x130009270; descriptor 0x130007358; capture helper 0x130003ca8; raise/terminate helper
  0x130003ba0 (same X/X+0x40/X+0x110/X+0x1b0 block layout with X = 0x1300090c0).
- Trap paths: `int 0x29` (__fastfail(2)) or UnhandledExceptionFilter +
  TerminateProcess(0xc0000409); no `interr`/`swi`.
- Collision check: 0x130003310 has zero hits in the report and every evidence file.
- Evidence: `decomp/st20/dll_0x130003310_130003310_st20.dll.c`, parent
  `decomp/st20/dll_0x130002070_130002070_st20.dll.c`.

## z8 - notifier FUN_130003950, chosen FUN_130004740 @ 0x130004740 (default arm)

- Behavior: the device-segment locator run at the end of the notifier switch for every notify code
  that has no case of its own (line 144). It converts a segment name to a selector with
  ida.dll `atos` (thunk 0x130004e2a), trying "INTMEM" first and "RAM" second, then looks the
  segment up with `get_segm_by_sel` (thunk 0x130004dd6). If neither name resolves to a segment it
  stores -1 in proc+0xe0 and returns. Otherwise, if the segment's byte at +0xb8 is not 0xc, it
  writes 0xc there and calls `update_segm` (thunk 0x130004dee); finally it caches the segment start
  EA (`*segm`) in proc+0xe0.
- Offsets: proc+0xe0 cached segment start (-1 = none); segment_t+0xb8 attribute byte set to 0xc;
  names "INTMEM" at 0x130008344 and "RAM" at 0x130008064.
- Trap paths: none - no `interr`/`swi`; failure is silent (returns -1 in the cache).
- Collision check: named only in w43 ("SFR name/INTMEM fixups") and w46's rejected list; its body
  was never documented.
- Evidence: `decomp/z8/dll_0x130004740_130004740_z8.dll.c`, parent
  `decomp/z8/dll_0x130003950_130003950_z8.dll.c`.

## m740 - notifier FUN_130002780, chosen FUN_1300039f0 @ 0x1300039f0 (notifier epilogue stack guard)

- Behavior: the same `__report_gsfailure` template, from the notifier epilogue
  `FUN_1300039f0(uStack_28 ^ (ulonglong)auStack_168)` (line 122): cookie compare,
  PF_FASTFAIL_AVAILABLE (0x17) -> `int 0x29` code 2, else context capture + exception record +
  UnhandledExceptionFilter + TerminateProcess(0xc0000409).
- Offsets: cookie 0x1300080c0; second cookie-related global 0x130008100; record 0x1300081d0;
  context 0x130008270; descriptor 0x130006498; capture helper 0x130004388; raise/terminate helper
  0x130004280 (same X/X+0x40/X+0x110/X+0x1b0 layout with X = 0x1300080c0).
- Trap paths: `int 0x29` (__fastfail(2)) or UnhandledExceptionFilter +
  TerminateProcess(0xc0000409); no `interr`/`swi`.
- Collision check: 0x1300039f0 appears once (w73: "only the /GS cookie check"); its body was never
  documented.
- Evidence: `decomp/m740/dll_0x1300039f0_1300039f0_m740.dll.c`, parent
  `decomp/m740/dll_0x130002780_130002780_m740.dll.c`.

## m7700 - notifier FUN_130003930, chosen FUN_130004ef0 @ 0x130004ef0 + FUN_130004e84 @ 0x130004e84 (case 0x60)

- Behavior: the wait/publish halves of the module's one-time init (CRT `Init_thread_header` /
  `Init_thread_footer` template). Wait (0x130004ef0): takes the SRW lock, then loops - once-flag 0
  -> set -1 and return; once-flag != -1 -> copy the global counter into this thread's TLS slot and
  return; once-flag == -1 -> SleepConditionVariableSRW. Publish (0x130004e84): takes the lock,
  increments the global counter, writes it both through the caller's once-flag pointer and into the
  TLS slot, releases the lock and WakeAllConditionVariable. The notifier's case 0x60 calls them as
  `if (TLS_slot < counter && (wait(0x13000a160), counter == -1)) { record = {proc+0x78, 0x53, -1};
  publish(0x13000a160); }` and then `cvt64_node_supval_for_event(param_3, &record, 1)`.
- Offsets: once flag 0x13000a160; global counter 0x13000a108; condition variable 0x13000a168; SRW
  lock 0x13000a170; 24-byte event record at 0x13000a148 (node) / 0x13000a150 (tag 0x53) /
  0x13000a158 (-1); per-thread slot `*(TEB:0x58 + __tls_index*8) + 4`.
- Trap paths: none - no `interr`/`swi`; the "could not recover jumptable" warning is the usual
  IAT-indirect WakeAllConditionVariable artifact.
- Collision check: 0x130004ef0 is only listed in w71's family note and 0x130004e84 only as a
  call site in w74's m7700 section; neither body was documented for m7700.
- Evidence: `decomp/m7700/dll_0x130004ef0_130004ef0_m7700.dll.c`,
  `dll_0x130004e84_..._m7700.dll.c`, parent `decomp/m7700/dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- LPH[6] re-read in this project: st7 0x130002690, st9 0x1300065a0, st20 0x1300019c0, z8
  0x130002d80, m740 0x1300020c0, m7700 0x130002f80 - all gate on param_2 == 0x59, consistent with
  the earlier procs waves.
- Notifiers (vtable slot [0]): st7 0x130002d80, st9 0x130006f80, st20 0x130002070, z8 0x130003950,
  m740 0x130002780, m7700 0x130003930.
- Every chosen address was screened against the report and all evidence .md files (token-bounded,
  case-insensitive, `0x`-prefixed and bare hex). Only st20 0x130003310 has zero hits; the others
  have at most one hit and those are name-only mentions, listed per section.
- Three of the six subjects (st7, st20, m740) are the same MSVC `__report_gsfailure` template -
  the last undocumented common notifier callee in those modules - with identical block layout
  (X, X+0x40, X+0x110, X+0x1b0) at module-specific cookie bases.
