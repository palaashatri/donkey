# procs-body-w83 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w83 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(`C:\Program Files\IDA Professional 9.3\procs\`), one callee (or callee-of-callee) of an
already-documented body that has no section of its own, with behavior, offsets and trap paths.
Nothing else.

Method: private Ghidra 12.2 project under `zerg-work/procs-body-w83/ghidra` (project
`procsbodyw83`; the six DLLs imported with `-noanalysis`, then analyzed, 8 GB heap, JDK
25.0.5.103), decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`;
decompiles retained under `zerg-work/procs-body-w83/decomp/<module>/`. Every chosen address was
screened against an address index of the report and all `ida-re\evidence` text files (3,080 files,
13,401 address occurrences; `zerg-work\procs-body-w83\scripts\corpus_index.py` + `query.py`).
Addresses are image-base-relative (PE base 0x130000000) and only meaningful inside their own
module; numeric collisions across the procs DLLs are common and are called out below.

| module | documented parent | chain to chosen callee |
|---|---|---|
| st7 | FUN_130003c60 modmerge registration (F604) | -> atexit 0x130004544 -> **_onexit 0x130004508** |
| st9 | FUN_130003b20 prologue reconstruction (F595) | -> __security_check_cookie 0x1300087d0 -> **FUN_130009014** |
| st20 | FUN_130002f80 modmerge registration (F684) | -> atexit 0x130003834 -> **_onexit 0x1300037f8** |
| z8 | FUN_130004b30 modmerge registration (F659) | -> atexit 0x130005444 -> **_onexit 0x130005408** |
| m740 | FUN_130003660 modmerge registration (F546) | -> atexit 0x130003f14 -> **_onexit 0x130003ed8** |
| m7700 | FUN_1300049b0 modmerge registration (F617) | -> atexit 0x1300052c4 -> **_onexit 0x130005288** |

## st7 - FUN_130003c60 (F604) -> atexit 0x130004544 -> chosen **_onexit @ 0x130004508**

- Behavior: the parent's TLS once-init (guard `DAT_13000a164`) calls `atexit(FUN_1300051e0)`;
  the 0x17-byte `atexit` wrapper calls `_onexit` and returns `(result != 0) - 1`. `_onexit`
  registers `_Func` in the CRT onexit table: if the table global is still -1 it calls
  `_crt_atexit()` (table already initialized), otherwise `_register_onexit_function(&DAT_13000a198)`
  (initializes/extends the table under the CRT lock); returns `_Func` on success, 0 on failure.
- Offsets: onexit table global `DAT_13000a198`; atexit target (modmerge finalizer) `FUN_1300051e0`;
  parent guard `DAT_13000a164`, module data `DAT_13000a140`, handler table `PTR_PTR_13000a090`.
- Trap paths: none - no `interr`/`swi`; failure is a 0 return (registration failure propagates
  back to the parent, which ignores it).
- Collision check: 0 hits for both 0x130004544 and 0x130004508 in the report and every evidence file.
- Evidence: `decomp/st7/dll_0x130004508_130004508_st7.dll.c`,
  `dll_0x130004544_130004544_st7.dll.c`, parent `dll_0x130003c60_130003c60_st7.dll.c`.

## st9 - FUN_130003b20 (F595) -> __security_check_cookie 0x1300087d0 -> chosen **FUN_130009014 @ 0x130009014**

- Behavior: the `__report_gsfailure` core behind st9's `/GS` cookie check. 0x1300087d0
  (`__security_check_cookie`, inlined, named in the st9 sections of w73/w77) compares the cookie
  and calls this body on mismatch. `FUN_130009014` first calls `IsProcessorFeaturePresent(0x17)`;
  when true it executes the `swi(0x29)` fast-fail with code 2
  (FAST_FAIL_STACK_COOKIE_CHECK_FAILURE). Otherwise it captures a context with
  `FUN_1300090e8(&DAT_130012290)`, fills the process exception record and calls
  `__raise_securityfailure(&PTR_DAT_13000f598)`.
- Offsets: cookie `DAT_1300120c0`; companion `DAT_130012100`; exception record
  `0x1300121f0` = cookie + 0x130 (code 0xc0000409 at +0, flags 1 at +4, exception address at
  +0x10, NumberParameters 1 at +0x18, ExceptionInformation[0] = 2 at +0x20); context
  `0x130012290` = cookie + 0x1d0; EXCEPTION_POINTERS descriptor `0x13000f598`; context-capture
  helper `0x1300090e8`.
- Trap paths: `swi(0x29)` fast-fail(2) when fast-fail is available, else
  `UnhandledExceptionFilter` + `TerminateProcess(0xc0000409)`.
- Note: w82's family note listed st9's copy as "not chosen here" and predicted record X+0x130 and
  context X+0x1d0 - both confirmed exactly. Separately, adjacent `FUN_1300034f0` (0x134, no
  section, zero hits), called by st9's 0x1f64 decoder `FUN_130001010`, adds a not yet documented
  trap `interr(0x272f)` + `swi(3)` fallback; left for a future wave.
- Collision check: 0 hits for 0x130009014 and 0x1300090e8 in the report and every evidence file.
- Evidence: `decomp/st9/dll_0x130009014_130009014_st9.dll.c`,
  `dll_0x1300087d0_1300087d0_st9.dll.c`, `dll_0x1300034f0_1300034f0_st9.dll.c`.

## st20 - FUN_130002f80 (F684) -> atexit 0x130003834 -> chosen **_onexit @ 0x1300037f8**

- Behavior: same CRT pattern as st7. The parent's TLS once-init (guard `DAT_130009164`) calls
  `atexit(FUN_1300044d0)`; `atexit` calls `_onexit`; `_onexit` either calls `_crt_atexit()` (when
  the table global is -1) or `_register_onexit_function(&DAT_130009198)`, and returns the function
  pointer on success, 0 on failure.
- Offsets: onexit table global `DAT_130009198`; atexit target `FUN_1300044d0`; parent guard
  `DAT_130009164`, module data `DAT_130009140`, handler table `PTR_PTR_130009090`.
- Trap paths: none - no `interr`/`swi`; failure is a 0 return.
- Collision check: 0 hits for 0x1300037f8; the intermediate atexit 0x130003834 has 1 hit - a
  call-site mention in the st20 section of `procs-body-w72-findings.md` (line 63), no section.
- Evidence: `decomp/st20/dll_0x1300037f8_1300037f8_st20.dll.c`,
  `dll_0x130003834_130003834_st20.dll.c`, parent `dll_0x130002f80_130002f80_st20.dll.c`.

## z8 - FUN_130004b30 (F659) -> atexit 0x130005444 -> chosen **_onexit @ 0x130005408**

- Behavior: same CRT pattern. Parent guard `DAT_13000a164`; `atexit(FUN_1300060b0)`; `_onexit`
  uses table global `DAT_13000a198` (`_crt_atexit()` or `_register_onexit_function`).
- Offsets: onexit table global `DAT_13000a198`; atexit target `FUN_1300060b0`; parent module data
  `DAT_13000a140`, handler table `PTR_PTR_13000a090`.
- Trap paths: none - no `interr`/`swi`; failure is a 0 return.
- Collision check: 0 hits for both 0x130005444 and 0x130005408 in the report and every evidence file.
- Evidence: `decomp/z8/dll_0x130005408_130005408_z8.dll.c`,
  `dll_0x130005444_130005444_z8.dll.c`, parent `dll_0x130004b30_130004b30_z8.dll.c`.

## m740 - FUN_130003660 (F546) -> atexit 0x130003f14 -> chosen **_onexit @ 0x130003ed8**

- Behavior: same CRT pattern. Parent guard `DAT_130008164`; `atexit(FUN_130004b80)`; `_onexit`
  uses table global `DAT_130008198`.
- Offsets: onexit table global `DAT_130008198`; atexit target `FUN_130004b80`; parent module data
  `DAT_130008140`, handler table `PTR_PTR_130008090`.
- Trap paths: none - no `interr`/`swi`; failure is a 0 return.
- Collision check: 0 hits for 0x130003ed8; the intermediate atexit 0x130003f14 has 2 hits, both
  call-site mentions in m740 sections (`procs-body-w28-findings.md:108`,
  `procs-body-w75-findings.md:91`), no section.
- Evidence: `decomp/m740/dll_0x130003ed8_130003ed8_m740.dll.c`,
  `dll_0x130003f14_130003f14_m740.dll.c`, parent `dll_0x130003660_130003660_m740.dll.c`.

## m7700 - FUN_1300049b0 (F617) -> atexit 0x1300052c4 -> chosen **_onexit @ 0x130005288**

- Behavior: same CRT pattern. Parent guard `DAT_13000a164`; `atexit(FUN_130005f30)`; `_onexit`
  uses table global `DAT_13000a198`.
- Offsets: onexit table global `DAT_13000a198`; atexit target `FUN_130005f30`; parent module data
  `DAT_13000a140`, handler table `PTR_PTR_13000a090`.
- Trap paths: none - no `interr`/`swi`; failure is a 0 return.
- Collision check: 0 hits for both 0x1300052c4 and 0x130005288 in the report and every evidence file.
- Evidence: `decomp/m7700/dll_0x130005288_130005288_m7700.dll.c`,
  `dll_0x1300052c4_1300052c4_m7700.dll.c`, parent `dll_0x1300049b0_1300049b0_m7700.dll.c`.

## Trap inventory

Only st9's chosen body adds a trap: the `/GS` fast-fail `swi(0x29)` code 2 or
`TerminateProcess(0xc0000409)`. The five `_onexit` bodies are trap-free (`interr`/`swi` count: 0).
The adjacent st9 `FUN_1300034f0` (not merged) would add `interr(0x272f)`.

## Cross-module note

The `_onexit` body is one shared MSVC source template compiled into every module with per-module
table globals: `0x13000a198` (st7, z8, m7700), `0x130009198` (st20), `0x130008198` (m740), matching
the per-module cookie/record layout offsets seen in the `__report_gsfailure` family (one more
instance of the recurring shared-template pattern, F546/F575/F612/F714). The atexit wrappers are
3-line tails of the same template.
