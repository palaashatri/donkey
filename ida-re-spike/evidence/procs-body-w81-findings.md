# procs-body-w81 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w81 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(`C:\Program Files\IDA Professional 9.3\procs\`), one callee of an already-documented body that has
no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `zerg-work/procs-body-w81/ghidra` (`procsbodyw81`; six programs
imported with `-noanalysis`, then one analysis pass each, 8 GB heap, JDK 25.0.5.103), decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work\procs-body-w81\decomp\<module>\`. Every chosen address was screened against an index of
all address-bearing lines of the report and every `ida-re\evidence` text file, and each parent was
checked to be documented for its own module. Addresses are image-base-relative (PE base
0x130000000) and only meaningful inside their own module.

| module | documented parent | chosen callee |
|---|---|---|
| st7 | FUN_130002790 (F708/w80) | **0x1300037c0** |
| st9 | FUN_1300079e0 (F455) | **0x130006c40** |
| st20 | init FUN_1300019c0 (F455), +0x80 table 0x130007130 | **0x130001f00** |
| z8 | FUN_1300044d0 (F595) | **0x130003450** |
| m740 | init FUN_1300020c0 (F447), +0x80 table 0x130006230 | **0x130002650** |
| m7700 | FUN_130003450 / FUN_130003410 / FUN_130003370 (F463) | **0x130003240** |

## st7 - FUN_130002790 (F708) -> chosen FUN_1300037c0 @ 0x1300037c0

- Behavior: tail-release for a vector of 0x58-byte records. `(vec, newcount)`: when
  `newcount < vec[1]` it walks records `newcount .. vec[1]-1` (`record = *vec + i*0x58`) and frees:
  the sub-vector at `record+0x38` (entry count `+0x40`; each 0x30-stride entry frees its qword at
  `+0x18` - zeroing `+0x20`/`+0x28` - and its qword at `+0` - zeroing `+8`/`+0x10`), then the
  sub-vector itself (`qfree(+0x38)`, zeroing `+0x38`, `+0x40`, `+0x48`); the qword at `record+0x20`
  (zeroing `+0x28`, then `+0x20`/`+0x30`); and the qword at `record+8` (zeroing `+0x10`, then
  `+8`/`+0x18`). Finally `vec[1] = newcount` (both branches only update the count).
- Offsets: vector head `[0]` data / `[1]` count; 0x58-byte record fields `+8`, `+0x20`, `+0x38`;
  nested entry stride 0x30 with 3-qword (data/length/capacity) triples at `+0` and `+0x18`.
- Call site: three direct calls - 0x1300027d5 (inside the parent destructor FUN_130002790),
  0x130002a26 (inside the ioport loader FUN_130002990, F455) and 0x130002c21 (inside
  FUN_130002c10, 45 bytes) - plus one data reference at 0x13000b258 (a table entry).
- Trap paths: none - no `interr`/`swi`, no stack cookie.
- Collision check: 4 hits, all about other DLLs or a call site: procs-body-w11-findings.md line 34
  documents **78k0s's** LPH[6] at the same numeric address (different DLL); procs-body-w80-findings.md
  line 108 names it only as the sub-destructor called by FUN_130002790. No section anywhere.
- Evidence: `decomp/st7/dll_0x1300037c0_1300037c0_st7.dll.c`; parent FUN_130002790 is documented in F708
  (its decompile is not retained in this workspace).

## st9 - FUN_1300079e0 (F455) -> chosen FUN_130006c40 @ 0x130006c40

- Behavior: qstring assign `(qstr, src, len)`. If capacity `qstr[2] < len+1`, it grows with
  `qvector_reserve(qstr, *qstr, len+1, 1)` and stores the new data pointer; then sets length
  `qstr[1] = len+1` (the stored length **includes** the terminator), `memmove(data, src, len)` and
  `data[len] = 0`.
- Offsets: qstring triple at `[0]` data, `[1]` length (with NUL), `[2]` capacity.
- Call site: inside the parent's 256-entry register loop, `FUN_130006c40(record, &name, strlen(name))`
  stores each formatted register name (`R%d`, `R0x%X` or 8-bit binary) into the 0x18-stride record
  array at `+0x1220`; the parent then publishes the name table at `+0xe8`.
- Trap paths: none in this body. The parent FUN_1300079e0 owns the trap `interr(0x275f)` + `swi(3)`
  for a bad register print style (already covered by F455).
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/st9/dll_0x130006c40_130006c40_st9.dll.c`, parent
  `decomp/st9/dll_0x1300079e0_1300079e0_st9.dll.c`.

## st20 - init FUN_1300019c0 (F455) -> chosen FUN_130001f00 @ 0x130001f00

- Behavior: file-format predicate. Reads `getinf(5)` (F35 catalog: `input.file_format`) and returns
  1 when the format is one of **{2, 5, 6, 13}** (the expression `iVar1 == 2 || ((iVar1-5 & 0xfffffff6)
  == 0 && iVar1 != 0xe)`), else 0. The EEPROM sub-interface uses it as a format gate (inferred from
  its slot in the table).
- Offsets: INF field index 5 only.
- Call site: the documented init installs `&PTR_FUN_130007130` at object `+0x80` (`puVar1[0x10]`);
  the EEPROM sub-table 0x130007130 has this function at slot [2] (`[10]` is the "EEPROM" literal,
  followed by "SKIP device (logic error...").
- Trap paths: none - no `interr`/`swi`, no stack cookie.
- Twin: byte-identical body in st7 FUN_130002bd0 (st7 +0x80 sub-table 0x1300077f8 slot [2]) - one
  shared source template across ST7/ST20.
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/st20/dll_0x130001f00_130001f00_st20.dll.c`, parent
  `decomp/st20/dll_0x1300019c0_1300019c0_st20.dll.c`.

## z8 - FUN_1300044d0 (F595) -> chosen FUN_130003450 @ 0x130003450

- Behavior: the same qstring assign template as st9 FUN_130006c40 - grow to `len+1` via
  `qvector_reserve(qstr, *qstr, len+1, 1)`, store `len+1`, `memmove`, NUL-terminate.
- Offsets: qstring triple `[0]` data, `[1]` length (with NUL), `[2]` capacity.
- Call site: the parent calls it twice - `FUN_130003450(param_1 + 0x88, &DAT_1300080c8, 4)` on the
  `choose_ioport_device` failure path and `FUN_130003450(param_1 + 0x88, name, strlen(name))` to
  normalize the device name before the `netnode_supset` at line 58.
- Trap paths: none in this body (no `interr`/`swi`, no cookie); the parent's cookie is F595's.
- Twin: identical to st9 FUN_130006c40 documented above.
- Collision check: 2 hits, both **m7700's** FUN_130003450 (main table [1], F463 and
  procs-body-w7-findings.md line 79) - cross-DLL numeric collision only; no z8 section.
- Evidence: `decomp/z8/dll_0x130003450_130003450_z8.dll.c`, parent
  `decomp/z8/dll_0x1300044d0_1300044d0_z8.dll.c`.

## m740 - init FUN_1300020c0 (F447) -> chosen FUN_130002650 @ 0x130002650

- Behavior: device-name helper `(this, name, maxlen)`. Calls `getinf_buf(1)` (INF 1 =
  `target.processor`, return ignored), lowercases `name` (`qstrlwr`) and appends the literal
  `".cfg"` (at 0x1300062a4) with `qstrncat(name, ".cfg", maxlen)` - it builds the configuration
  file name of an EEPROM device.
- Offsets: literal `".cfg"` at 0x1300062a4 inside the sub-table's string block; `maxlen` is the
  third argument passed straight to `qstrncat`.
- Call site: the documented init installs `&PTR_FUN_130006230` at object `+0x80`; this function is
  slot [9] of that EEPROM sub-table (same table shape as st7 0x1300077f8 / st20 0x130007130).
- Trap paths: none - no `interr`/`swi`, no stack cookie.
- Twin: st20 FUN_130001f40 has the same shape (qstrlwr + bounded qstrncat of a literal).
- Collision check: all hits are **s390's** FUN_130002650 (F654 / procs-body-w63-findings.md line 74
  documents it as the operand applier) plus call-site lines in w4/w26/w63 - cross-DLL only, no
  m740 section.
- Evidence: `decomp/m740/dll_0x130002650_130002650_m740.dll.c`, parent
  `decomp/m740/dll_0x1300020c0_1300020c0_m740.dll.c`.

## m7700 - FUN_130003450 (F463) -> chosen FUN_130003240 @ 0x130003240

- Behavior: sub-object destructor. Stores vtable `PTR_FUN_1300082d0` at `+0`, then releases three
  member groups with `qfree`: `[7]` (also zeroing `[8]`/`[9]`), `[4]` after running
  `FUN_1300044d0(param_1 + 4, 0)` (also zeroing `[6]`), and `[1]` (also zeroing `[2]`/`[3]`). Each
  group is skipped when its head qword is already NULL.
- Offsets: vtable `+0`; member groups at qword indices 1-3 (`+8..+0x1f`), 4-6
  (`+0x20..+0x37`), 7-9 (`+0x38..+0x4f`).
- Call site: three direct calls - 0x130003482 inside the documented main-table [1] FUN_130003450
  (which passes `param_1 + 0x10`, i.e. the `+0x80` sub-object, after `remove_event_listener`), and
  0x13000337f / 0x13000341f inside the two deleting destructors FUN_130003370 / FUN_130003410 -
  plus one data reference at 0x13000b204 (vtable entry).
- Trap paths: none - no `interr`/`swi`, no stack cookie.
- Twin: the same MSVC deleting-destructor template as st7 FUN_130002790, st9 FUN_1300068e0 and
  m740 FUN_1300021d0 (procs-body-w80 findings) - four processor DLLs now share it.
- Collision check: zero hits in the report and every evidence file.
- Evidence: `decomp/m7700/dll_0x130003240_130003240_m7700.dll.c`, parents
  `decomp/m7700/dll_0x130003450_130003450_m7700.dll.c`, `dll_0x130003410_130003410_m7700.dll.c`,
  `dll_0x130003370_130003370_m7700.dll.c`.

## Trap inventory

None of the six chosen bodies contains `interr`, `swi` or a `/GS` cookie - this wave adds no trap
codes. Trap paths that exist one level up stay with their parents (st9 `interr(0x275f)` + `swi(3)`
in FUN_1300079e0, F455).

## Cross-module note

Three shared templates show up again: the qstring assign (st9 0x130006c40 = z8 0x130003450), the
file-format predicate (st20 0x130001f00 = st7 0x130002bd0) and the MSVC deleting-destructor family
(m7700 0x130003240 = w80's st7/st9/m740 picks). The 0x80 sub-interface tables of st7/st20/m740 are
one EEPROM device interface with per-module string blocks ("EEPROM", "SKIP device (logic error").
