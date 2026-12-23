# procs-body-w27 findings - one deeper notifier callee for 78k0, c166, f2mc, fr, m16c, h8

Worker: procs-body-w27. Scope: for each of **78k0, c166, f2mc, fr, m16c, h8** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's notifier that no
earlier procs-body wave documented, with its behavior, offsets and trap paths. All addresses are
image-base-relative (PE base 0x130000000).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w27\proj`
(project `procs-w27`); the six DLLs imported with `-noanalysis`, then analyzed once each; every
function below decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`.
Outputs are kept under `zerg-work\procs-body-w27\decomp\<module>\`, run logs under
`...\procs-body-w27\logs\`. Notifier identities (LPH[6] init -> vtable[0]) come from F458, F462,
F496, F508 and F509 and are not re-derived. Each chosen address was checked against the report and
every earlier `procs-body-w*-findings.md`; where the same address exists in an unrelated module this
is noted explicitly (each procs DLL has its own address space).

| module | notifier | notify case | chosen callee | role |
|---|---|---|---|---|
| 78k0 | FUN_1300043f0 | 0xb | **FUN_130002fb0** | two-slot operand applier |
| c166 | FUN_130005960 | 5 / 0x56 | **FUN_130005690** | processor-name apply (command line) |
| f2mc | FUN_1300054c0 | 0xa | **FUN_130002370** | ana wrapper with subtype trap |
| fr | FUN_1300034b0 | 0x11 | **FUN_1300025d0** | multi-operand line printer |
| m16c | FUN_130011050 | 0xa | **FUN_130005f60** | instruction decoder (ana body) |
| h8 | FUN_13000dd40 | 0x10 | **FUN_13000c860** | sreg-change "assume" printer |

## 78k0 - FUN_130002fb0 @ 0x130002fb0 (notify 0xb)

- Behavior: the 78k0 operand applier, narrower than the m16c/h8 versions of F519. It takes the
  opcode word `insn+0x18`, bounds-checks it against the processor-handle descriptor table
  (`ph+0x68` first index, `ph+0x6c` limit, `ph+0x70` array, 0x10-byte records, flags dword at
  record+8) and stores `~flags & 1` in the module display byte `module+0xe0`. It queries
  `is_forced_operand(ea, 0/1)` for the two operand slots only, adds an operand through
  `FUN_1300030f0(module, slot, forced, 1, insn)` for descriptor bits 8/9 (slots `insn+0x28` and
  `insn+0x50`), removes it (add=0) for bits 4/8, calls `remember_problem(6, ea, 0)` on bit 0xe, and
  when the display byte stays set emits `add_cref(ea, ea + u16@insn+0x1a, 0x15)`. Always returns 1.
- Offsets: module `+0x10` (ph), `+0xe0` display byte; insn `+0x10` ea, `+0x18` itype, `+0x1a` size,
  `+0x28` op1, `+0x50` op2; ph `+0x68`/`+0x6c`/`+0x70`.
- Trap paths: none - no `interr`/`swi`; an out-of-range opcode just yields flags 0.
- Uniqueness: in 78k0 context new; the address appears previously only as fr.dll's vtable[1]
  (procs-body-w11) - a different DLL.
- Evidence: `decomp\78k0\dll_0x130002fb0_130002fb0.c` (entry `dll_0x1300043f0_1300043f0.c`).

## c166 - FUN_130005690 @ 0x130005690 (notify 5/0x56)

- Behavior: applies a processor name given on the command line. It reads the 16-byte current
  processor name with `getinf_buf(1, buf, 0x10)`, copies it into a qvector and linear-searches the
  processor name table reached through `ph+0x18` (array of char*). On a match (after skipping a
  leading `-`) it stores the index at `module+0x110`, deletes supstr tag 0x53 from the module
  netnode at `module+0xd8`, reloads the device string at supstr 0x53 into the `module+0x88`
  vector, refreshes the `module+0x80` sub-object (`FUN_130004a40` when the string is non-empty),
  calls `FUN_1300058c0(module, 0)` and sets the "device set" flag `module+0x118 = 1`.
- Offsets: module `+0x10` ph, `+0x80` sub-object, `+0x88`/`+0x90` device string vector, `+0xd8`
  netnode, `+0x110` device index, `+0x118` device-set flag; ph `+0x18` name array; netnode tag 0x53.
- Trap paths: when the name matches no table entry the routine does not return -
  `interr(0x2860)` when no debugger is attached, otherwise `swi(3)` (`under_debugger_exref`).
- Uniqueness: no prior occurrence of 0x130005690 in the report or any procs-body evidence file.
- Evidence: `decomp\c166\dll_0x130005690_130005690.c` (entry `dll_0x130005960_130005960.c`).

## f2mc - FUN_130002370 @ 0x130002370 (notify 0xa)

- Behavior: the ana wrapper that selects the f2mc variant before decoding. It reads the subtype
  byte `module+0xf0`: 0 -> `FUN_130002410(module, insn)` and then clears the itype for the opcodes
  0x2a..0x30 (a bare `setw insn+0x18 = 0` switch); 1 -> plain `FUN_130002410`. If itype
  (`insn+0x18`) ends non-zero it returns the instruction size (`insn+0x1a`), else 0.
- Offsets: module `+0xf0` subtype; insn `+0x18` itype, `+0x1a` size.
- Trap paths: an invalid subtype does not return - `FUN_130002d00("interr: ana: ana()", subtype,
  ...)`, which is a `verror(fmt, va_list)` followed by `swi(3)` (decompiled separately; it is a
  fatal printf-style trap, not a plain `interr`).
- Uniqueness: in f2mc context new; the address previously appears only in other modules'
  evidence (z8 operand formatter, F478/w16; another module's vtable[1], w9).
- Evidence: `decomp\f2mc\dll_0x130002370_130002370.c` and `dll_0x130002d00_130002d00.c`
  (entry `dll_0x1300054c0_1300054c0.c`).

## fr - FUN_1300025d0 @ 0x1300025d0 (notify 0x11)

- Behavior: the multi-operand line printer (outctx-based, receives only the outctx pointer). It
  first calls vtable slot `+0x120` (line/instruction start), then for each of the four operand
  presence bytes at `outctx+0x109`, `+0x131`, `+0x159`, `+0x181` prints the operand: the first
  through `+0x128(0)`; each later one prefixed with `+0x18(0x2c)` (comma) and `+0x58(0x20)`
  (space) then `+0x128(index)`. It finishes with slot `+0x138` (flush/end) and tail-jumps to
  `+0x78(0xffffffff)`.
- Offsets: outctx `+0x109`, `+0x131`, `+0x159`, `+0x181` operand flags; vtable slots
  `+0x18`, `+0x58`, `+0x78`, `+0x120`, `+0x128`, `+0x138`.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: no prior occurrence of 0x1300025d0 in the report or any procs-body evidence file.
- Evidence: `decomp\fr\dll_0x1300025d0_1300025d0.c` (entry `dll_0x1300034b0_1300034b0.c`).

## m16c - FUN_130005f60 @ 0x130005f60 (notify 0xa)

- Behavior: the m16c instruction decoder (ana body). It dispatches on the subtarget index
  `module+0x1ec`: 4/5 read a prefix byte (9/0x41/0x49 set `insn+0x1d` to 2/1/3 and read a second
  byte), then the top two bits of the opcode byte route to `FUN_1300084e0`, a mnemonic table
  `UNK_1300150c0`, `FUN_130008740` or `FUN_130008fb0`; 6 delegates to `FUN_130006dd0`; any other
  value to `FUN_130006560`. The mnemonic index selects a 0x48-byte record in one of three banks
  (`DAT_13001d350` for 4/5, `DAT_130020e20` for 6, `DAT_13001a020` otherwise); itype and flags
  come from record `+0`/`+0x40`, and the record's callback/offset pairs at `+0x10` (count byte
  `+0xc`) are invoked with the module base, keeping phase, record and insn in
  `module+0x208`/`+0x1f8`/`+0x200`. For opcodes 0x35/9/0x8f it adds the displacement of the first
  operand whose type byte is 0xa to itype. It then normalizes operands (op1 `+0x28`, op2 `+0x50`)
  and walks up to `insn+0x168` in 0x28-byte steps validating operand types/registers (type 1
  requires reg 0x16/0x17 unless subtarget 6; type 4 allows 0x16/0x17/0x19/0x1a/0x1c..0x1e).
- Offsets: module `+0x1ec` subtarget, `+0x1f8` record, `+0x200` insn, `+0x208` phase; insn
  `+0x18` itype, `+0x1a` size, `+0x1d` prefix flags, `+0x1e` flags word, `+0x29+i*0x28` operand type,
  `+0x2e+i*0x28` operand register, `+0x30+i*0x28` operand displacement; record `+0xc` callback
  count, `+0x10` callback pairs, `+0x40` flag bits.
- Trap paths: `interr(0x2861)` when an operand's register field is -1 (attached debugger:
  `swi(3)` instead). This trap code is new - it is absent from the report and all evidence.
- Uniqueness: 0x130005f60 appears previously only as a call inside w19's retained copy of the
  m16c notifier; it was never documented.
- Evidence: `decomp\m16c\dll_0x130005f60_130005f60.c` (entry `dll_0x130011050_130011050.c`).

## h8 - FUN_13000c860 @ 0x13000c860 (notify 0x10)

- Behavior: the sreg-change annotation printer. Gated by `getinf(0x2c)` bit 9 (sreg display on);
  for the current segment it walks the sreg range `ph+0x44`..`ph+0x48` (skipping the special
  indices `ph+0x50` and `ph+0x54`), calls `get_sreg_range(entry, ea, index)` and, when the range
  starts at the current ea, `get_prev_sreg_range` to detect a value change. It prints through
  `FUN_13000c7b0(outctx, "%-*s assume %s: %a", width, &DAT_13001319f)` where
  width = `getinf(0x28) & 0xff - strlen(line prefix at module+0x18 -> +0x30) - 2`.
- Offsets: module `+0x10` ph, `+0x18` -> `+0x30` line prefix; ph `+0x44` first sreg, `+0x48` last,
  `+0x50`/`+0x54` skipped; outctx `param_2[2]` ea.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: 0x13000c860 appears previously only as a call inside w19's retained copy of the h8
  notifier; it was never documented. The same "assume %s" printer template exists in c166
  FUN_130003280 and f2mc FUN_130003b30 (documented nowhere yet; h8 is the one covered here).
- Evidence: `decomp\h8\dll_0x13000c860_13000c860.c` (entry `dll_0x13000dd40_13000dd40.c`).

## Summary

- Six modules, six previously undocumented notifier callees: 78k0 operand applier
  (0x130002fb0), c166 processor-name apply (0x130005690), f2mc ana wrapper (0x130002370),
  fr multi-operand printer (0x1300025d0), m16c decoder (0x130005f60), h8 sreg assume printer
  (0x13000c860).
- Trap paths: c166 `interr(0x2860)`/`swi(3)` on an unknown processor name; f2mc
  `verror("interr: ana: ana()")` + `swi(3)` on an invalid subtype; m16c `interr(0x2861)`/`swi(3)`
  on a bad operand register - **0x2861 is a new trap code**. 78k0, fr and h8 have no trap in
  these bodies.
- Three distinct level-2 shapes: operand/record processing (78k0, m16c), device/processor-name
  application (c166), and outctx text generation (fr, h8, plus the f2mc ana dispatch wrapper).
