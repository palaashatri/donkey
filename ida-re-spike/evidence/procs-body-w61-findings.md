# procs-body-w61 findings - deeper notifier callees for s390 and 78k0s; pcf, m8c, pic24, st10 do not ship as DLLs

Worker: procs-body-w61. Scope: the six processor modules named in the brief (s390, pcf, m8c,
78k0s, pic24, st10) under `C:\Program Files\IDA Professional 9.3\procs\`. Private Ghidra 12.2
project: `C:\Users\palaa\code\zerg-work\procs-body-w61\ghidra` (`procs-body-w61`), decompiled
output under `...\procs-body-w61\decomp\`, run logs under `...\procs-body-w61\logs\`. All
addresses are image-base-relative (PE base 0x130000000).

Method: s390.dll and 78k0s.dll imported with `-noanalysis`, analyzed headless once, the LPH[6]
notifier decompiled by address (DecompileSelected.java), its direct callees listed, every
candidate checked against the report and all evidence files **module-scoped** (all procs DLLs
share the image base, so an address mention in another module is not a collision), and one
novel callee per module decompiled. For the other four names: a recursive file-name search of
the whole install plus an ASCII-string sweep of all 69 procs modules established that no such
processor DLL exists (see each section for what does ship).

## s390 - notifier FUN_1300043e0, chosen callee FUN_130003a70 @ 0x130003a70 (notify case 0x24)

- Collision check: 0x130003a70 occurs in the report/evidence only for **c166** (F583,
  procs-body-w40) - zero S390-scoped mentions. Already-documented S390 notifier callees
  avoided: FUN_1300045a0 (w13), FUN_130001040 (F523), FUN_130003df0 (F539),
  FUN_130003c40 (F549), FUN_130003d70 (F570), FUN_130003140 (F590), FUN_130002ce0 (w33).
- Behavior: leaf predicate on the insn record. Loads the u16 itype at insn+0x18 and returns 0
  unless itype is 0x551 or 0x550. For those two it reads the u16 at insn+0x7e and returns
  100 (0x64) when that word equals 0xf, else 0. Notify case 0x24 is `ev_may_be_func` in the
  IDA 9 event numbering (ida_idp.py attribute order; corroborated elsewhere in this report at
  0x28 = ev_is_switch and 0x60 = ev_cvt64_supval), which is consistent with the 0..100
  probability return: a function-start (prologue-shape) heuristic.
- Offsets: insn +0x18 itype (u16). +0x7e = op3+6: operand records start at +0x28 with 0x28
  stride (geometry documented by procs-body-w23), so op3 is at +0x78 and +0x7e is its register
  byte plus the adjacent byte; == 0xf means register 15 with the adjacent byte 0. On S390 %r15
  is the stack pointer.
- Trap paths: none - 0x2b-byte leaf, no interr/swi, no calls, no stack cookie
  (`MOVZX EAX,[RCX+0x18]; CMP AX,DX; JZ; XOR EAX,EAX; RET; ... CMOVZ EAX,EDX; RET` in
  `logs\dis-s390-3a70.log`).
- Evidence: `decomp\s390\dll_0x1300043e0_1300043e0_s390.dll.c`,
  `decomp\s390\dll_0x130003a70_130003a70_s390.dll.c`.

## 78k0s - notifier FUN_130003e90, chosen callee FUN_130003ad0 @ 0x130003ad0 (notify cases 4 and 5/0x56)

- Collision check: 0x130003ad0 has no hits anywhere in the report or evidence files. The
  notifier's case-0xb callee FUN_130002b70 was already documented (F458, procs-body-w11).
- Behavior: the ioport sub-object's reconfigure/apply method. `param_1` is the sub-object at
  module+0x80; `param_2` is a mode dword - 7 from case 4 after a device was chosen, 0 from
  case 5/0x56 after the device string was restored from netnode supstr tag 0x53. Device string
  = {ptr +0x08, len +0x10}; if it equals "NONE" the body is skipped. Otherwise: fetch the cfg
  file name through vtable +0x48 into a 0x104 stack buffer; clear +0x40; ask vtable +0x10 and
  store the mode at +0x50 (param_2 when the slot returns true, else 0); free the old ioport
  vector via FUN_130004730+qfree and zero +0x20/+0x30 (+0x28 count is left and refilled by the
  reload); call `read_ioports(&vec, &device, cfg, {&PTR_FUN_130007c08, sub-object})`; when
  mode&1 and count != 0, walk the records and call vtable +0x20(port, name, comment) for each,
  name = record+8 (fallback pointer DAT_130007874 when the +0x10 length is 0) and comment =
  record+0x20 (same fallback when +0x28 is 0).
- Offsets: sub-object +0x08 name ptr, +0x10 name len, +0x20 vector ptr, +0x28 count, +0x30
  capacity, +0x40 cleared flag, +0x50 mode dword; vtable slots +0x10, +0x48, +0x20. Ioport
  record stride 0x58: +0x08/+0x10 name ptr/len, +0x20/+0x28 comment ptr/len.
- Trap paths: none - no interr/swi; the only check is the `__security_check_cookie` stack
  guard (the function has a stack buffer).
- Evidence: `decomp\78k0s\dll_0x130003e90_130003e90_78k0s.dll.c`,
  `decomp\78k0s\dll_0x130003ad0_130003ad0_78k0s.dll.c`.

## pcf - does not ship as a processor DLL

- No `pcf.dll` and no `pcf.cfg` anywhere in the install (recursive name search). The only
  "pcf" artifact is `tools\flair\pcf.exe` (405,504 bytes), the FLAIR pattern compiler - its
  strings are "Usage: %s [-switch or @file or $env_var] file [pattern-file]", "pattern length
  (default: 32)", "append to output file", "Can't open input/output file '%s'" - i.e. a
  signature-building tool, not a processor module.
- The x86 processor ships as `procs\pc.dll` (1,437,696 bytes; covered elsewhere, e.g. F549);
  no "pcf" token occurs in it (the only case-insensitive hit is the incidental substring in
  the member name `tpcFlags`). There is no init chain to go deeper on.

## m8c - does not ship

- No `m8c.dll`, no `m8c.cfg`, and the string "M8C" occurs in **no** procs module
  (case-insensitive sweep of all 69 DLLs). `mc8.dll` (50,176 bytes) ships but is the Motorola
  68xx family module (6800/6805/6809, with mc6812 alongside - F450/F635), not M8C.
  `msp430.py` and `spu.py` are the only non-DLL processor modules.

## pic24 - does not ship as its own DLL

- No `pic24.dll`; PIC24 is a device family of `pic16.dll` (47,104 bytes), per F645. Strings
  in pic16.dll: "PIC24", "PIC30", "PIC33" in the device-name table, "Microchip PIC24 - 24 bit
  instructions", cfg names "pic24.cfg"/"pic30.cfg"/"pic33.cfg", netnode "$ pic".
  `cfg\pic24.cfg` (22,557,598 bytes) ships as the device database. The init chain already
  documented for pic16 (F462, procs-body-w12) is the chain that covers it; "PIC24" occurs in
  no other procs module.

## st10 - does not ship as its own DLL

- No `st10.dll`; ST10 is a device family of `c166.dll` (54,272 bytes). Strings in c166.dll:
  the device list "...c166...st10...super10", "Siemens C166 family", "SGS-Thomson ST10",
  "Siemens Super10", and the help text "... in the configuration file c166.cfg (or
  st10.cfg)". `cfg\st10.cfg` (800,753 bytes) ships. c166's init chain is documented in F458
  (procs-body-w11); "ST10" occurs in no other procs module.

## Summary

- Two shipping modules deepened by one novel notifier callee each: **s390 FUN_130003a70**
  (ev_may_be_func prologue heuristic: itype 0x550/0x551 + op3 register 0xf -> 100) and
  **78k0s FUN_130003ad0** (ioport sub-object reconfigure/apply with mode gating and
  0x58-byte record naming).
- Four of the six named modules do not ship as processor DLLs; what ships instead is
  documented above (FLAIR pcf.exe + pc.dll, mc8.dll, pic16.dll + pic24.cfg, c166.dll +
  st10.cfg) - extending the non-shipping list of F627/F629/F637/F642/F645.
- No new trap codes: neither chosen callee contains interr/swi.
