# procs-body-w23 - one deeper callee for tms320c6, st7, st20, z8, mc8, 78k0

Worker: procs-body-w23. Scope: for each of the six processor modules, one direct callee of the
module's notifier that no earlier procs-body wave documented, with its behavior, offsets and trap
paths. All DLLs are under `C:\Program Files\IDA Professional 9.3\procs\`; all addresses are
image-base-relative (PE base 0x130000000).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w23` (project
`procs-w23`); the six DLLs imported with `-noanalysis`, then analyzed once; every function below was
decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Outputs are kept
under `zerg-work\procs-body-w23\decomp\<module>\`. Notifier identities come from F435/F457/F473/F474/
F490/F493/F496/F512 and are not re-derived. Each choice was checked against the report and every
earlier `procs-body-w*-findings.md`; where the same address exists in an unrelated module this is
noted explicitly (each procs DLL has its own address space).

## tms320c6.dll
- **Chosen callee: FUN_130004bd0 @ 0x130004bd0** - notify case `0xb` of the notifier FUN_1300071e0
  (the per-opcode operand-applier event, same case role as z8's FUN_130002420 in F512).
  Avoided (already documented): FUN_130006ee0 (F474), FUN_130006fe0/FUN_130006ea0 (F435),
  thunk_FUN_1300063a0 @ 0x1300068d0 (F512).
- Behavior: reads the 16-bit itype at `insn+0x18`, bounds-checks it against the processor-handle
  descriptor table, and sets the module display byte `obj+0x98 = ~flags & 1` (flags dword at
  `record+8` of the 0x10-byte descriptor record). The display byte is forced to 0 when
  `segtype(insn.ea) == 1`. Unless the opcode is 0x136 or bit 0 of `insn+0x1d` is set, it walks the
  instruction stream backwards (`prev_not_tail`, `get_flags_ex` code mask 0x600,
  `get_dword((prev & ~0x1f) + 0x1c)` to recognize the `0xe0000000` long-opcode pattern), re-decodes
  with `decode_insn`,
  and for a preceding branch (itype 0x5e) resolves the target with FUN_1300052a0. Finally
  descriptor bits 8/9/0xa apply operands 1/2/3 as "plus" and bits 4/8/0x10 as "minus" through
  FUN_130005370; when display is set it emits `add_cref(ea, ea + size, 0x15)`. Returns 1.
- Offsets: insn `+0x10` ea, `+0x18` itype, `+0x1a` size, `+0x1d` flag byte; operand slots
  `+0x28`/`+0x50`/`+0x78`; processor object `+0x10` handle, `+0x20` extended-address helper
  (current ea at `+0x10`), `+0x98` display byte; handle `+0x68` first descriptor index, `+0x6c`
  limit, `+0x70` descriptor array.
- Trap paths: none - no `interr`/`swi`. Failures are early exits: out-of-range itype yields
  flags 0 and forces display (operand treated as unknown), a broken backward walk just stops, and
  the cref is still emitted when display is set.
- Evidence: `decomp\tms320c6\dll_0x130004bd0_130004bd0.c` (entry
  `decomp\tms320c6\dll_0x1300071e0_1300071e0.c`).

## st7.dll
- **Chosen callee: FUN_130001150 @ 0x130001150** - notify case `10` (ana) of FUN_130002d80.
  Avoided: FUN_130002920 (vtable[1]), FUN_130002990 (F455), FUN_130002440 (F482).
- Behavior: the ST7 instruction decoder. It reads the first opcode byte; for the prefix bytes
  0x90/0x91/0x92 it reads a second byte and binary-searches a sorted 8-byte-stride table (100
  entries `DAT_130006540`, 0x32 entries `DAT_130006860`, 0x89 entries `DAT_1300069f0`) with
  comparator FUN_130001010, and 0x91/0x92 also set bit 1 of `insn+0x1c` (two-byte opcode).
  Otherwise it maps the byte through the 256-byte table `DAT_130006440`. The mnemonic id is stored
  at `+0x18`; if it is 0 the decoder returns 0 (instruction rejected). A switch on the opcode high
  nibble then fills the operand descriptors (immediate/register/memory forms, further operand
  bytes via `insn_get_next_byte`, relative targets), using FUN_130001100 on the `+0x78` operand
  and FUN_130001020 to fill operand slots. Returns the instruction size at `+0x1a`.
- Offsets: insn `+0x18` itype, `+0x1a` size, `+0x1c` flags (bit 1 two-byte opcode, bit 2), op1 at
  `+0x28` (type `+0x29`, byte `+2` = `+0x2a`, specflag `+0x2d`, reg `+0x2e`, value `+0x38`), op2 at
  `+0x50` (type `+0x51`, specflag `+0x55`, reg `+0x56`, value `+0x58`/`+0x60`).
- Trap paths: none - no `interr`/`swi`; an unknown opcode produces mnemonic 0 and the 0 return.
- Evidence: `decomp\st7\dll_0x130001150_130001150.c`.

## st20.dll
- **Chosen callee: FUN_130001010 @ 0x130001010** - notify case `10` (ana) of FUN_130002070.
  Avoided: FUN_130001c50 (vtable[1]), FUN_1300014d0 (F455), FUN_130001740 (F482).
  Address collision: mc6812.dll has an unrelated FUN_130001010 documented in procs-body-w18
  (different DLL, different code).
- Behavior: the ST20 instruction decoder. It selects one of two table banks
  (`PTR_DAT_1300057c0`, or `PTR_DAT_1300057e8` when the mode word at `proc+0xe0 == 1`), reads the
  first opcode byte, and looks up the mnemonic id with the high nibble (`u16` table indexed by
  `b>>4`) into `insn+0x18`, keeping the low nibble as the operand value. While
  `itype-1 < 0x59` it dispatches through a second jump table: cases 0/3/0x12/0x1c-0x20/0x41/0x42
  store the nibble at `+0x30` and set op1 type 5 / specflag 2; cases 0xc/0x14/0x19/0x58 set op1
  type 7 / specflag 9 and a relative target `+0x38 = size + address(+8) + nibble`; cases
  0x29/0x30 consume a second opcode byte (0x29 complements the nibble, 0x30 shifts it left 4 and
  ORs the next byte's low nibble) and re-look up itype; case 0x2c handles the operand: if mode 1
  and the value is 0x17c the itype is forced to 0x89, otherwise the value is sign-extended and
  range checked against the bank's positive table/limit (`[1]`/`[2]`) or negative table/limit
  (`[3]`/`[4]`) before rewriting itype. Returns the size at `+0x1a`.
- Offsets: insn `+8` address field, `+0x18` itype, `+0x1a` size, `+0x29` op1 type, `+0x2d` op1
  specflag, `+0x30` (op1+8) nibble value, `+0x38` (op1+0x10) address; processor object `+0xe0`
  mode/subtarget word;
  bank struct `[1]` positive table, `[2]` positive limit, `[3]` negative table, `[4]` negative
  limit.
- Trap paths: none - no `interr`/`swi`; an out-of-range bank index returns 0.
- Evidence: `decomp\st20\dll_0x130001010_130001010.c` (entry
  `decomp\st20\dll_0x130002070_130002070.c`).

## z8.dll
- **Chosen callee: FUN_1300011e0 @ 0x1300011e0** - notify case `10` (ana) of FUN_130003950.
  Avoided: FUN_130003020 (F457), FUN_130003090 (F455), FUN_1300026a0 (F482),
  FUN_130002420 (F512).
- Behavior: the Z8 instruction decoder. It reads the first opcode byte, splits it into nibbles,
  and picks the mnemonic id from nibble tables: `DAT_130007470` (low nibble 0xf),
  `DAT_130007488` (high-nibble switch default), `DAT_130007498` (low nibble < 2), with a final
  fall-through overwrite from `DAT_130007478`, storing it at `+0x18`. Almost every form then reads the Z8
  register pointer from `get_sreg(insn+0x10, 0x22)` and folds it into a linear address: for a
  banked RP (`(rp&0xf)==0 && (rp&0xf00)!=0`) `addr = (bank*0x10 + 0xff + high)*0x10 + nibble`,
  otherwise `addr = (rp&0xf0) + nibble + (rp&0xf)*0x100`; the result goes to op1 value `+0x38` or
  op2 value `+0x58`/`+0x60`. Opcode-specific paths: 0x30 (extra E-page byte), 0x31 (itype forced
  to 0x29), 0x82/0x92/0xc2/0xd2 (two-operand forms), 0xd4/0xd6/0xd7, 0xc7, and the nibble-5/
  high-nibble-f form that swaps the five qwords `+0x28..+0x48` with `+0x50..+0x70`. Nibbles 8/9 are
  finished by FUN_130001010 (z8's operand filler). Returns 0 when itype became 0, else the size
  at `+0x1a`.
- Offsets: insn `+0x10` ea (sreg query), `+0x18` itype, `+0x1a` size; op1 at `+0x28` (type
  `+0x29`, specflag `+0x2d`, reg `+0x2e`, value `+0x38`); op2 at `+0x50` (type `+0x51`, specflag
  `+0x55`, reg `+0x56`, value `+0x58`, `+0x60`); the swap covers `+0x28..+0x48` and
  `+0x50..+0x70`.
- Trap paths: none - no `interr`/`swi`; itype 0 returns 0.
- Evidence: `decomp\z8\dll_0x1300011e0_1300011e0.c` (entry
  `decomp\z8\dll_0x130003950_130003950.c`).

## mc8.dll
- **Chosen callee: FUN_130006290 @ 0x130006290** - notify case `0x5e` of FUN_130003840.
  Avoided: FUN_1300033d0 (F473), FUN_130004700 (F450/w8), the device instruction-set handlers
  FUN_130005b70/FUN_130004c00/FUN_130005460 (named in F450).
- Behavior: the module-merge handler registration. It builds the qstring "Processor specific"
  (0x13-byte buffer, 0x12 bytes copied, terminating NUL), copies it into a `qalloc_or_throw`
  buffer, and fills a local descriptor: the caller's argument at `+0`, the qstring
  `{ptr,len,cap}` at `+8/+0x10/+0x18`, then `-1` at `+0x20`, `2` at `+0x24`, `3` at `+0x28`. It
  then ensures a process-wide once-guard (thread-local `DAT_13000cabc`, locked by
  FUN_1300067d0, `_Init_thread_footer`) and registers `atexit(FUN_130007830)` before calling
  `create_std_modmerge_handlers(&desc, DAT_13000ca80, &PTR_PTR_13000c9d0, 0, 0)`.
- Offsets: local descriptor as listed; mc8 module data `DAT_13000ca80`; handler pointer table
  `PTR_PTR_13000c9d0`; once-guard `DAT_13000cabc`.
- Trap paths: none - no `interr`/`swi`; the only abnormal path is `qalloc_or_throw` on
  allocation failure.
- Evidence: `decomp\mc8\dll_0x130006290_130006290.c` (entry
  `decomp\mc8\dll_0x130003840_130003840.c`).

## 78k0.dll
- **Chosen callee: FUN_130001030 @ 0x130001030** - notify case `10` (ana) of FUN_1300043f0.
  Avoided: FUN_130003f50 (F496), FUN_130003fc0 (F458/w11).
- Behavior: the 78K0 instruction decoder. It fetches the first opcode byte and dispatches through
  the 256-byte case-index table `DAT_1300020f0`; each case fills the insn fields directly and
  often fetches further bytes with `insn_get_next_byte`. A few cases delegate to dedicated
  sub-decoders FUN_1300021f0 (case 0x26), FUN_1300025f0 (0x39) and FUN_130002840 (0x40), and
  many share operand fillers: FUN_130002e20 (10 call sites), FUN_130002f60 (5), FUN_130002be0
  (4), FUN_130002cb0/FUN_130002ee0/FUN_130002e70/FUN_130002d70 (3 each),
  FUN_130002d20/FUN_130002ce0 (2 each), FUN_130002c50 (1). Returns 0 for a null insn, otherwise
  the size at `+0x1a`.
- Offsets: insn `+0x18` itype (written by nearly every case), `+0x1a` size (return); op1 at
  `+0x28` (type `+1` = `+0x29`, byte `+2` = `+0x2a`, byte `+5` = `+0x2d`, reg `+6` = `+0x2e`,
  value `+0x10` = `+0x38`, specflag `+0x20` = `+0x48`); op2 at `+0x50` (type `+1` = `+0x51`,
  byte `+5` = `+0x55`, reg `+6` = `+0x56`, value `+8` = `+0x58` and `+0x10` = `+0x60`,
  specflag `+0x20` = `+0x70`).
- Trap paths: none - no `interr`/`swi`, and no `get_sreg`/bank handling in the whole body; an
  unknown opcode simply falls through with itype 0.
- Evidence: `decomp\78k0\dll_0x130001030_130001030.c` (entry
  `decomp\78k0\dll_0x1300043f0_1300043f0.c`).

## Summary
- Six modules, six previously undocumented notifier callees: tms320c6 operand applier
  (0x130004bd0), st7 decoder (0x130001150), st20 decoder (0x130001010), z8 decoder
  (0x1300011e0), mc8 modmerge registration (0x130006290), 78k0 decoder (0x130001030).
- Trap paths: none of the six bodies contains `interr` or `swi(3)`; failures are early returns,
  and the only abnormal path is mc8's `qalloc_or_throw`.
- Four of the six are the architecture's ana/decoder body, each with a distinct style: ST7 sorted
  prefix tables + byte opcode table, ST20 nibble table banks with a mode-dependent second bank,
  Z8 nibble tables plus repeated sreg 0x22 register-pointer folding, and 78K0 a 256-entry case
  table with shared operand fillers.
- Address collisions with unrelated modules were checked: only st20's 0x130001010 also exists in
  mc6812.dll (already documented in w18); all other chosen addresses are absent from the report
  and from every earlier procs-body findings file.
