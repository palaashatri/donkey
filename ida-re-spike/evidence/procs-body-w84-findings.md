# procs-body-w84 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w84 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(`C:\Program Files\IDA Professional 9.3\procs\`), one function below an already-documented
body that has no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `procsbodyw84` under
`zerg-work/procs-body-w84/ghidra` (the six DLLs imported with `-noanalysis`, then analyzed
with full auto-analysis, 8 GB heap, JDK 25.0.5.103), decompiled by address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work/procs-body-w84/decomp/<module>/`. Every chosen address was collision-checked
against an address index of the report and all `ida-re\evidence` text files
(3,089 files, 3,412 distinct `1300xxxxx` addresses). Addresses are image-base-relative
(PE base 0x130000000) and only meaningful inside their own module; numeric collisions
across procs DLLs are common and are called out per section.

| module | documented parent | chosen callee |
|---|---|---|
| st7 | call site 0x130002d17 + table 0x13000b24c (no attributed parent) | **FUN_130003310 @ 0x130003310** (with callee FUN_130003900) |
| st9 | decoder FUN_130001010 (named in F718) | **FUN_1300034f0 @ 0x1300034f0** |
| st20 | init-installed +0x80 vtable 0x130007130, slot [0] FUN_130001bb0 | **FUN_130001ac0 @ 0x130001ac0** |
| z8 | code/data table 0x13000b2d0 (also holds 0x130004390, 0x1300044d0) | **FUN_130003ee0 @ 0x130003ee0** |
| m740 | main decoder FUN_130001010 (F679) | **FUN_130001190 @ 0x130001190** |
| m7700 | main decoder FUN_130001010 (F691) | **FUN_130001880 @ 0x130001880** |

## st7 - area-directive parser, chosen FUN_130003310 @ 0x130003310 (0x4aa bytes)

- Chain: the parser is referenced from the code/data table at `0x13000b24c` (the table
  region that also holds the qstring helper FUN_130003900 at `0x13000b264`); the only code
  call site is `0x130002d17` (Ghidra attributes it to no function - it lies in the gap
  between FUN_130002c90 and FUN_130002d30). Its formatting callee is FUN_130003900 @ 0x130003900
  (0x9b: qstring printf-assign - frees the old buffer, `qvsnprintf(0,0,...)` for the length,
  `qvector_reserve` for capacity, second vsnprintf to fill).
- Behavior: parses one `area <name> <class> <start>:<end>` configuration line
  (`qsscanf(param_3, "area %1023s %1023s %a:%a", ...)` must return 4). It then builds the
  format string `RAM=%zu ROM=%zu EPROM=%zu ` plus the device name from the module vtable
  (`(*param_1)[1]`) and re-scans the class string with it to recover four region bases.
  The region keyword selects which base is shifted by the segment length (`end-start`):
  `RAM` (string at 0x1300078b4) -> base 1, device name -> base 2, `EPROM` -> base 3,
  `ROM` (0x1300078c0) -> base 4. If all four are zero the comment qstring length is
  cleared (`param_2[1] = 0`); otherwise FUN_130003900 formats the comment.
- Offsets: `param_2` = qstring {ptr +0, len +8, cap +0x10}; `param_1+0x50` flags byte, bit 2
  enables segment creation; the 1024-byte name/class buffers and the qstring work buffer
  live on the stack. When the flag is set and a segment exists, it calls vtable `+0x38` and
  `+0x40`; if both decline it fills a local segment record (start/end pair, `setup_selector(0)`,
  type from `getinf_flag(3,4)` and `ph+8 & 0x10000000` for 32-bit, attribute template
  `_DAT_130007940/_UNK_130007948`) and calls `add_segm_ex(...,is_loaded() ? 1 : 0x21)`.
  Returns 0 on success or the literal `"syntax error"` (also for `;`-comment lines).
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie (DAT_13000a0c0).
- Collision check: 0x130003310 has 1 hit - the st20 section of procs-body-w76-findings.md,
  where a DIFFERENT st20 function lives at the same RVA; no st7 documentation. 0x130003900
  has 1 hit (w25 line 146, call-site mention "adds a code cref via FUN_130003900").
- Evidence: `decomp/st7/dll_0x130003310_130003310_st7.dll.c`,
  `dll_0x130003900_130003900_st7.dll.c`.

## st9 - register/operand-type selector, chosen FUN_1300034f0 @ 0x1300034f0 (0x134 bytes)

- Chain: FUN_1300034f0 is called from ~40 sites of the ST9 decoder FUN_130001010
  (named "st9's 0x1f64 decoder" in F718); a data reference from `0x13001303c` also exists.
  The caller stores the return value back into `insn+0x18` after each call.
- Behavior: reads the operand type word at `insn+0x18` (0x67 or 0x68), takes the register
  nibble `(param_2 >> 4) & 0xf` of the operand byte and returns a per-register type code.
  For 0x67: 0->0x11, 1->0xf, 2->0xd, 3->9, 4->7, 5->0xb, 6->0x13, 8/9->0x15, 0xa->0x17,
  0xf->1. For 0x68 the same table shifted by +1: 0->0x12, 1->0x10, 2->0xe, 3->0xa, 4->8,
  5->0xc, 6->0x14, 8/9->0x16, 0xa->0x18, 0xf->2. Registers 7, 0xb-0xe return 0.
- Offsets: `insn+0x18` = type word read (and rewritten by the caller); `param_2` = fetched
  operand byte; return = replacement type word.
- Trap paths: `interr(0x272f)` (no return) when the type word is neither 0x67 nor 0x68 and
  no debugger is attached, otherwise `swi(3)` - the only trap in this wave's st9 body.
- Collision check: 0x1300034f0 has 5 hits - report F718 (line 3572) and
  procs-body-w83-findings.md lines 58/63/118, all notes that the trap was left for a future
  wave; no section of its own.
- Evidence: `decomp/st9/dll_0x1300034f0_1300034f0_st9.dll.c`, parent
  `dll_0x130001010_130001010_st9.dll.c`.

## st20 - ioport sub-object teardown, chosen FUN_130001ac0 @ 0x130001ac0 (0x85 bytes)

- Chain: init FUN_1300019c0 (F455) stores `&PTR_FUN_130007130` at `obj+0x80`; slot [0] of that
  sub-vtable is the deleting-destructor wrapper FUN_130001bb0 @ 0x130001bb0, which calls
  FUN_130001ac0 and then `free` when bit 0 of its flag is set. The main-table [1] method
  FUN_130001c50 (F493) calls it too.
- Behavior: destructor of the ioport-vector owner. Re-installs the vtable
  `PTR_FUN_130007130`, then frees three owned blocks in order: the record vector at `+0x38`
  (count `+0x40`, capacity `+0x48`), the sub-vector at `+0x20` (through FUN_130002ae0, then
  `qfree`, clearing `+0x28`/`+0x30`), and the qstring at `+8` (len `+0x10`, cap `+0x18`).
- Offsets: object `+0` vtable, `+8/+0x10/+0x18` qstring, `+0x20/+0x28/+0x30` vector,
  `+0x38/+0x40/+0x48` second vector.
- Trap paths: none - no `interr`/`swi`, only `qfree`/`free`.
- Collision check: 0x130001ac0 has 4 hits - procs-body-w17-findings.md line 62 (call site),
  procs-body-w78-findings.md lines 62/71 (call-site mention + decompile listing); no section.
- Evidence: `decomp/st20/dll_0x130001ac0_130001ac0_st20.dll.c`,
  `dll_0x130001bb0_130001bb0_st20.dll.c`.

## z8 - area-directive parser, chosen FUN_130003ee0 @ 0x130003ee0 (0x4aa bytes)

- Chain: referenced from the 3-dword-record table at `0x13000b2d0` (records also point at
  documented z8 handlers 0x130004390 of F686 and 0x1300044d0 of F595) and called from
  `0x1300038e7`, a fragment Ghidra leaves unattributed (just past FUN_130003860's body).
  Sibling FUN_130003860 @ 0x130003860 (0x7a, zero hits) is referenced from data
  `0x13000b258/0x130008dd8/0x130008dec/0x130007fa0`; it calls the vtable at `[proc+8]+0x18`,
  maps NULL to 1 and -1 to the message `SKIP device (logic error):`, appends the returned
  text via FUN_130003450 and clears the low result byte.
- Behavior: the same `area` parser as st7 FUN_130003310 (see above): sscanf
  `area %1023s %1023s %a:%a`, rebuild the `RAM=%zu ROM=%zu EPROM=%zu ` format with the
  device name, re-scan the class string, shift the matching region base by `end-start`,
  format the comment, and create the segment via `add_segm_ex` when `proc+0x50 & 2`.
- Offsets: as st7; z8-specific constants: empty string `0x1300079fb`, `RAM` `0x130008064`,
  `ROM` `0x130008070`, segment attribute template `_DAT_130008360/_UNK_130008368`.
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie (DAT_13000a0c0).
- Collision check: 0 hits for 0x130003ee0 and 0x130003860 in the report and every evidence
  file.
- Evidence: `decomp/z8/dll_0x130003ee0_130003ee0_z8.dll.c`,
  `dll_0x130003860_130003860_z8.dll.c`.

## m740 - operand-format sub-decoder, chosen FUN_130001190 @ 0x130001190 (0x3bc bytes)

- Chain: called from the m740 main decoder FUN_130001010 (F679) at `0x1300010d3`,
  `0x1300010f2`, `0x13000117e`; data references from `0x130006a7c`, `0x130006a8c`,
  `0x13000900c`.
- Behavior: `switch(param_2)` (operand format class 0..0x12) fills the `op_t` fields of the
  instruction at `param_1`. Formats: 0 imm8 -> `+0x30`, type 5; 1 empty operand; 2 special
  two-operand form when itype `+0x18 == 0x26`, else imm8 -> `+0x38` type 2; 3/4 imm8 ->
  `+0x38` type 4 with insn flag bits |4 / |8 and size `+0x2e` = 1/2; 5 imm16, type 9/7 when
  itype is 0x23/0x24 else type 2; 6/7 imm16 type 4 with flags |0x10 / |0x20; 9 pc-relative
  byte -> `+0x38 = byte + insn+0x10 + 2`, type 7; 0xa/0xb imm8 type 4 with flags |1 / |2;
  0xc/0xd imm16/imm8 type 2 with `+0x48 |= 2`; 0xe imm8 | 0xff00 type 7; 0xf second-operand
  immediate; 0x10 empty second operand; 0x11/0x12 second operand with pc-relative target at
  `+0x88 = byte + insn+0x10 + (2 or 3)`.
- Offsets: first op `+0x18` itype, `+0x1c` insn flags (bits 1/2/4/8/0x10/0x20), `+0x29` op
  type, `+0x2d`, `+0x2e`, `+0x30`, `+0x38` value/address, `+0x48`, `+0x51`, `+0x55`,
  `+0x56`, `+0x60`, `+0x70`; second op `+0x79`, `+0x7d`, `+0x88`.
- Trap paths: default (class > 0x12) -> `interr(0x2729)` (no return) unless a debugger is
  attached, then `swi(3)`. F679 recorded the same 0x2729 from this function; this section
  documents the full switch behind it.
- Collision check: 0x130001190 has 8 hits - report F679 and procs-body-w70-findings.md,
  all call-site level; no section of its own.
- Evidence: `decomp/m740/dll_0x130001190_130001190_m740.dll.c`, parent
  `dll_0x130001010_130001010_m740.dll.c`.

## m7700 - MCU register descriptor lookup, chosen FUN_130001880 @ 0x130001880 (0xcd bytes)

- Chain: called from the m7700 main decoder FUN_130001010 (F691) at line 29:
  `pcVar4 = FUN_130001880(param_1,uVar5);` where `uVar5` is the opcode byte, or a 16-bit
  code for prefix bytes 0x42/0x89. The decoder then copies `*(u16*)pcVar4` to `insn+0x18`
  and calls FUN_130001180 with `*(int*)(pcVar4+4)`.
- Behavior: looks up a 16-bit MCU/SFR code in a 0x12d-entry table of 8-byte descriptors
  (key u16 at `0x130006462`, i.e. entry base `0x130006460 + idx*8`), returning
  `base + 0x6460 + idx*8` on a match. If not found and `*(int*)(proc+0x100) == 1`, searches
  a second 0x28-entry table (keys `0x130006dd2`, results `0x130006dd0 + idx*8`). If the
  code's high byte is 0x42, sets `*(byte*)(proc+0x104) = 1` and retries with the low byte;
  otherwise returns NULL.
- Offsets: descriptor = {u16 type at +0, u32 operand-format id at +4}; `proc+0x100` =
  table selector, `proc+0x104` = prefix flag (cleared by the parent on entry).
- Trap paths: none - no `interr`/`swi`. Note: the neighbouring FUN_1300010d0 @ 0x1300010d0
  (0xa7, zero corpus hits, four callers) is a 1/2/3-byte immediate fetcher whose default arm
  is `interr(0x272a)` + `swi(3)` - 0x272a has no other occurrence in the corpus and is left
  here for the trap map.
- Collision check: 0x130001880 has 2 hits - procs-body-w75-findings.md line 102 and
  procs-body-w77-findings.md line 172, both "no section, no body" call-site notes; no
  section of its own.
- Evidence: `decomp/m7700/dll_0x130001880_130001880_m7700.dll.c`, parent
  `dll_0x130001010_130001010_m7700.dll.c`, `dll_0x1300010d0_1300010d0_m7700.dll.c`.

## Trap inventory

- `interr(0x272f)` + `swi(3)`: st9 FUN_1300034f0 - new to the report (F718 noted it only).
- `interr(0x2729)` + `swi(3)`: m740 FUN_130001190 - reconfirmed (F679 / w70).
- `interr(0x272a)` + `swi(3)`: m7700 FUN_1300010d0 (adjacent, not the chosen body) - new
  code, no other corpus occurrence.
- st7 FUN_130003310, z8 FUN_130003ee0, st20 FUN_130001ac0, m7700 FUN_130001880: no traps.

## Cross-module note

The `area` segment-directive parser exists as one source template in st7 (0x130003310) and
z8 (0x130003ee0) with only the string/table constants differing (another shared-template
twin in the F546/F575/F612/F714 family). The +0x80 sub-vtable installed by each init body
(st7 0x1300077f8, st20 0x130007130, z8 0x1300082a8, m740 0x130006230, m7700 0x1300083f8,
st9 0x13000f048) is the repeating init-chain shape: a small {method, data} table with one
destructor slot and thin per-notification wrappers.
