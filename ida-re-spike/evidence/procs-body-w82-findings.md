# procs-body-w82 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w82 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(`C:\Program Files\IDA Professional 9.3\procs\`), one callee of an already-documented body that has
no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `zerg-work/procs-body-w82/ghidra` (`procsbodyw82`; six programs
imported and analyzed, 8 GB heap, JDK 25.0.5.103), decompiled by address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work\procs-body-w82\decomp\<module>\`. Every chosen address was screened against an index of
all address-bearing lines of the report and every `ida-re\evidence` text file
(`zerg-work\procs-body-w82\scripts\corpus_index.py` + `query.py`). Addresses are image-base-relative
(PE base 0x130000000) and only meaningful inside their own module.

| module | documented parent | chosen callee |
|---|---|---|
| st7 | __security_check_cookie FUN_130004020 (F695) | **0x1300048e4** |
| st9 | GCC switch wrapper FUN_130004980 (F609) | **0x130004220** |
| st20 | __security_check_cookie FUN_130003310 (F695) | **0x130003bd4** |
| z8 | __security_check_cookie FUN_130004f20 (F698) | **0x1300057e4** |
| m740 | __security_check_cookie FUN_1300039f0 (F695) | **0x1300042b4** |
| m7700 | __security_check_cookie FUN_130004da0 (called by notifier FUN_130003930, F463) | **0x130005664** |

## st7 - FUN_130004020 (F695) -> chosen FUN_1300048e4 @ 0x1300048e4

- Behavior: the MSVC `__report_gsfailure` core. It first calls `IsProcessorFeaturePresent(0x17)`:
  when true it executes the `int 0x29` fast-fail intrinsic with code **2**
  (FAST_FAIL_STACK_COOKIE_CHECK_FAILURE). Otherwise it captures a context (helper
  `FUN_1300049b8` = `RtlCaptureContext` + two `RtlVirtualUnwind` frames into `&DAT_13000a270`),
  fills the process-wide exception record, and tail-calls `__raise_securityfailure`
  (`FUN_1300048b0`: `SetUnhandledExceptionFilter(0)`, `UnhandledExceptionFilter(descriptor)`,
  `TerminateProcess(GetCurrentProcess(), 0xc0000409)`).
- Offsets: cookie `0x13000a0c0`; companion global `0x13000a100`; exception record `0x13000a1d0`
  (code 0xc0000409 at +0, flags 1 at +4, exception address at +0x10, NumberParameters 1 at +0x18,
  ExceptionInformation[0] = 2 at +0x20); context `0x13000a270`; EXCEPTION_POINTERS descriptor
  `0x130007a28`; capture helper `0x1300049b8`; raise helper `0x1300048b0`.
- Trap paths: `int 0x29` (`__fastfail(2)`) when fast-fail is available, else
  `UnhandledExceptionFilter` + `TerminateProcess(0xc0000409)`.
- Refinement of F695: 0x130004020 resolves as `__security_check_cookie` (Ghidra library match,
  inline), not as the gsfailure reporter itself; 0x1300048e4 is the reporter it calls.
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/st7/dll_0x1300048e4_1300048e4_st7.dll.c`, `dll_0x1300048b0_..._st7.dll.c`,
  `dll_0x1300049b8_..._st7.dll.c`, parent `dll_0x130004020_130004020_st7.dll.c`.

## st9 - FUN_130004980 (F609) -> chosen FUN_130004220 @ 0x130004220

- Behavior: the GCC switch-table recognizer itself. The parent copies the 0x168-byte `insn_t` prefix
  into a stack copy and calls `FUN_130004220(param_1, copy, copy_end, param_4)`; the parent owns the /GS
  cookie `DAT_1300120c0`. The callee:
  - Requires opcode field (short at +0x18) == 0x4b, byte +0x29 == 1 and bit 0 of +0x48, saves the
    short at +0x2e, then `decode_prev_insn`; requires opcode 0x61, `FUN_130003ae0(2, insn)`
    success, +0x29 == 1, +0x2e unchanged and +0x51 == 4.
  - On success it clears bits 0x584 in the output flags (`*param_1 &= 0xfffffa7b`), stores the
    previous-instruction EA at output +8, marks the operand with `set_op_type(prev, num_flag(), 1)`,
    calls `FUN_1300044c0(...)` and prints `"SWITCH %a: gcc_switch"` (FUN_130004450).
  - A second branch (previous opcode 0x4a/0x49 with dword +0x1c == 0x13) builds a switch
    descriptor via `FUN_130003e40` into output +0x18, validates operand `FUN_130003ae0(0x16)`, and
    records byte +0x2d at output +0x44 and the u16 from +0x2e at output +0x40 before the same
    print/mark path.
- Offsets: insn `+0x18` opcode short, `+0x1c` dword, `+0x29` byte, `+0x2d` byte, `+0x2e` u16,
  `+0x48` flag byte, `+0x51` byte, `+0x56` u16, qwords [2] (+0x10), [0xb] (+0x58), [0xc] (+0x60);
  output `+0` flags dword, `+4` short, `+8` EA, `+0x18`, `+0x20`, `+0x40` dword, `+0x44` byte.
- Trap paths: none - no `interr`/`swi`, no stack cookie in this body (the parent's cookie is
  `DAT_1300120c0`). Failure returns the accumulator with its low byte cleared.
- Collision check: 4 hits, all in `procs-body-w48-findings.md` (lines 63/64/78) as call-site
  descriptions inside the parent's section; no section of its own.
- Evidence: `decomp/st9/dll_0x130004220_130004220_st9.dll.c`, parent
  `dll_0x130004980_130004980_st9.dll.c`.

## st20 - FUN_130003310 (F695) -> chosen FUN_130003bd4 @ 0x130003bd4

- Behavior: the same `__report_gsfailure` core as st7: `IsProcessorFeaturePresent(0x17)` ->
  `int 0x29` with code 2, else context capture `FUN_130003ca8` into `&DAT_130009270`, exception-record
  fill, then `__raise_securityfailure(&PTR_DAT_130007358)`.
- Offsets: cookie `0x1300090c0`; companion `0x130009100` (= cookie + 0x40); exception record
  `0x1300091d0` (= +0x110: code 0xc0000409, flags 1, NumberParameters 1, ExceptionInformation[0] 2);
  context `0x130009270` (= +0x1b0); descriptor `0x130007358`; capture helper `0x130003ca8`.
- Trap paths: `int 0x29` fast-fail code 2, or `TerminateProcess(0xc0000409)` via
  `__raise_securityfailure`.
- Refinement of F695: the documented parent 0x130003310 is `__security_check_cookie`; the chosen
  callee is the reporter.
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/st20/dll_0x130003bd4_130003bd4_st20.dll.c`, parent
  `dll_0x130003310_130003310_st20.dll.c`.

## z8 - FUN_130004f20 (F698) -> chosen FUN_1300057e4 @ 0x1300057e4

- Behavior: the same `__report_gsfailure` core: `IsProcessorFeaturePresent(0x17)` -> `int 0x29`
  code 2, else capture `FUN_1300058b8` into `&DAT_13000a270`, fill the record, then
  `__raise_securityfailure(&PTR_DAT_130008448)`.
- Offsets: cookie `0x13000a0c0`; companion `0x13000a100`; record `0x13000a1d0` (code/flags/
  NumberParameters/ExceptionInformation as above); context `0x13000a270`; descriptor `0x130008448`;
  capture helper `0x1300058b8`.
- Trap paths: `int 0x29` fast-fail code 2, or terminate with 0xc0000409.
- Note: F698 already described the parent's `swi(0x29)` fast-fail; this section documents the core
  body it calls, whose globals are listed here.
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/z8/dll_0x1300057e4_1300057e4_z8.dll.c`, parent
  `dll_0x130004f20_130004f20_z8.dll.c`.

## m740 - FUN_1300039f0 (F695) -> chosen FUN_1300042b4 @ 0x1300042b4

- Behavior: the same `__report_gsfailure` core: `IsProcessorFeaturePresent(0x17)` -> `int 0x29`
  code 2, else capture `FUN_130004388` into `&DAT_130008270`, fill the record, then
  `__raise_securityfailure(&PTR_DAT_130006498)`.
- Offsets: cookie `0x1300080c0`; companion `0x130008100` (+0x40); record `0x1300081d0` (+0x110);
  context `0x130008270` (+0x1b0); descriptor `0x130006498`; capture helper `0x130004388`.
- Trap paths: `int 0x29` fast-fail code 2, or terminate with 0xc0000409.
- Refinement of F695: parent 0x1300039f0 is `__security_check_cookie`; the callee is the reporter.
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/m740/dll_0x1300042b4_1300042b4_m740.dll.c`, parent
  `dll_0x1300039f0_1300039f0_m740.dll.c`.

## m7700 - __security_check_cookie FUN_130004da0 -> chosen FUN_130005664 @ 0x130005664

- Behavior: the same `__report_gsfailure` core: `IsProcessorFeaturePresent(0x17)` -> `int 0x29`
  code 2, else capture `FUN_130005738` into `&DAT_13000a270`, fill the record, then
  `__raise_securityfailure(&PTR_DAT_1300085b8)`.
- Offsets: cookie `0x13000a0c0`; companion `0x13000a100`; record `0x13000a1d0`; context
  `0x13000a270`; descriptor `0x1300085b8`; capture helper `0x130005738`.
- Parent chain: 0x130004da0 (`__security_check_cookie`, 0x1e bytes) is called directly by the
  documented notifier FUN_130003930 (F463) and by seven other m7700 bodies; it is not itself
  documented for m7700 (its only corpus hit is HPPA's same-numbered function).
- Trap paths: `int 0x29` fast-fail code 2, or terminate with 0xc0000409.
- Collision check: zero hits for 0x130005664 in the report and every evidence file.
- Evidence: `decomp/m7700/dll_0x130005664_130005664_m7700.dll.c`, parent
  `dll_0x130004da0_130004da0_m7700.dll.c`.

## Trap inventory

Five of the six chosen bodies add the /GS exception path to the trap map: `int 0x29`
(`__fastfail(2)`, FAST_FAIL_STACK_COOKIE_CHECK_FAILURE) or `TerminateProcess(0xc0000409)`
(st7, st20, z8, m740, m7700). st9's chosen body is trap-free. No `interr`/`swi` is present in any
of the six.

## Cross-module note

The `__report_gsfailure` core is one shared MSVC source template compiled into five of the six
modules with per-module globals: the cookie block X, companion X+0x40, exception record X+0x110 and
context X+0x1b0 for st7/z8/m7700 (X = 0x13000a0c0), st20 (X = 0x1300090c0) and m740
(X = 0x1300080c0); st9's copy (not chosen here) uses X = 0x1300120c0 with record X+0x130 and context
X+0x1d0. The descriptor and capture-helper addresses differ per module (listed above). This is one
more instance of the recurring cross-module shared-implementation pattern (F546, F575, F612).
