# procs-body-w35 findings - one deeper notifier callee for pdp11, java, cli, wasm, script, ia

Worker: procs-body-w35. Scope: for each of **pdp11, java, cli, wasm, script, ia** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's notifier that no
earlier procs-body wave documented, with its behavior, offsets and trap paths. Nothing else.
All addresses are image-base-relative (PE base 0x130000000).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w35\ghidra`
(project `procs-w35`); the six DLLs imported with `-noanalysis` in one batch, then analyzed per
DLL and decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`.
Decompiled output: `zerg-work\procs-body-w35\decomp\<module>\`. Each chosen address was checked
against the report and every `ida-re\evidence\*.md` findings file: **0 prior hits for all six**
(see Cross-checks at the end).

| module | notifier | notify case | chosen callee | role |
|---|---|---|---|---|
| pdp11 | FUN_1300031c0 | 0x11 | **FUN_1300022a0** | output routine with a register/PSW-mask operand |
| java | FUN_1300080a0 | 10 | **FUN_1300011f0** | Java bytecode instruction decoder |
| cli | FUN_13000a260 | 0xb | **FUN_1300014f0** | instruction-descriptor lookup + operand applier |
| wasm | FUN_13000af50 | 10 | **FUN_130003d90** | WebAssembly instruction decoder/analyzer |
| script | FUN_1300020e0 | 0 (fail) / 1 | **FUN_130001860** | processor-script state teardown |
| ia | FUN_130004330 | 10, 0x25 | **FUN_130001be0** | IA-64 bundle/slot decoder |

The notifiers were re-read in my own project at the LPH[6]-derived addresses already on record
(F468 pdp11, F528 java/cli/wasm/script/ia) and their shapes match those findings; the table above
only adds the callee that was not documented before.

## pdp11 - FUN_1300022a0 @ 0x1300022a0 (notify 0x11)

- Reached from notifier FUN_1300031c0 case 0x11 as `FUN_1300022a0((longlong *)*param_3)`;
  `param_1` is the outctx.
- Behavior: calls outctx vtable slot `+0x120` (no arguments), then, when the current itype
  (u16 at outctx `+0xf8`) is **0x6b**, prints a bracketed register mask:
  - mask = u16 at `+0x10e`; prints `'<'` via `+0x18(0x3c)`;
  - if mask > 0xf it works on `mask ^ 0x10`, prints the color-tagged literal at
    **0x130005dd0** when that value is 0, and starts the index-table cursor at 4;
  - for every set bit (LSB first): `','` (`+0x18(0x21)`) between entries, then the register name
    `*(u64 *)(*(u64 *)(outctx + 0x270) + 0x70) + table[cursor] * 0x10` with attribute 5 through
    `+0x30`; the cursor advances once per bit;
  - prints `'>'` (`+0x18(0x3e)`).
- Then `+0x128(outctx, 0)`; if byte `+0x131` is set it prints `','` (`+0x18(0x2c)`) and a space
  (`+0x58(0x20)`) and calls `+0x128(outctx, 1)`; finally `+0x138(outctx)` and the line end
  `+0x78(outctx, -1)`.
- Offsets: outctx `+0xf8` itype, `+0x10e` mask, `+0x131` trailing-operand flag, `+0x270`
  register-name table struct (name pointer array at `+0x70`). The index table
  **0x130005db0** holds eight dwords `0xd, 0xe, 0xf, 0x10, 0x12, 0x13, 0x14, 0x15`
  (register 0x11 is skipped).
- Trap paths: none - no `interr`/`swi` in this function.

## java - FUN_1300011f0 @ 0x1300011f0 (notify 10)

- Reached from notifier FUN_1300080a0 case 10 as `FUN_1300011f0(module, *param_3, ...)`;
  `param_2` is the insn_t.
- Preconditions: `FUN_1300138b0(module, ea=insn+0x10, 0, ...)` must return an object whose
  `+0x17` byte is 2, and the module dword at `+0x8181` must be greater than `insn+8`; otherwise it
  reports **"Can't decode non-code fragment!"** through FUN_130001af0 and returns 0.
- Initializes `insn+0x2d = 10`, `+0x48 = 0`, `+0x20 = 0`, reads the first opcode byte into
  `insn+0x18`. A **0xc4** prefix reads a second byte: when it is 0x84, 0xa9 or in a bitmask set
  (0x3b range) it sets `insn+0x20 = 1`; the wide opcode becomes `0x100c4` when the module flag at
  `+0x8240` is set.
- The switch on `insn+0x18` fills the instruction record:
  - `0x10` bipush (`+0x2d = 0`, signed byte to `+0x30`, u16 `+0x29 = 0x105`), `0x11` sipush
    (`+0x2d = 1`, word to `+0x30`), `0x12`/`0x13` ldc/ldc_w (immediate to `+0x40`);
  - loads `0x14..0x19`, stores `0x36..0x3a`, iinc `0x84`, ret `0xa9`: local/constant index at
    `+0x38`, second operand fields `+0x48/+0x51/+0x55/+0x58`;
  - `0xaa` tableswitch / `0xab` lookupswitch: pads with the current insn length, reads default and
    case targets as dwords, stores the case count (lookupswitch count / tableswitch high-low+1)
    at `+0x80` and the instruction end at `+0x60`, sets `+0x49` flag bits, validates every target
    against `module+0x8181` and bails out on a bad target;
  - `0xb2..0xb9` field/method/invoke, `0xba` invokedynamic (through FUN_130001000), `0xbc`
    newarray (type byte at `+0x42`, only 4..0xb accepted), `0xc5` multianewarray;
  - branch forms store `target = (insn_len + *(insn+8) + disp) & *(*(module+0x20)+0x10)` at
    `+0x38` with `+0x29 = 0x107`; case-target bases use `module+0x818d`, bounds use `module+0x8195`.
- Every path ends in FUN_130001000(module, insn, kind), whose 0 result is the failure return.
- Trap paths: none in this callee (no `interr`/`swi`); all failures are message + return 0.

## cli - FUN_1300014f0 @ 0x1300014f0 (notify 0xb)

- Reached from notifier FUN_13000a260 case 0xb as `FUN_1300014f0(module, *param_3)`; the second
  argument is the insn_t.
- Behavior: looks the opcode (`u16` at `insn+0x18`) up in the processor instruction-descriptor
  table reached through `ph = *(module+0x10)`: valid when `ph+0x68 <= opcode < ph+0x6c`, entry at
  `*(ph+0x70) + (opcode - ph+0x68) * 0x10`, flags dword at entry `+8`.
- Sets `module+0x289d = ~flags & 1` (inverted descriptor bit 0), reads
  `get_flags_ex(insn+0x10, 0)`, and:
  - if `(flags >> 8) & 1` -> `FUN_1300015f0(module, insn, insn+0x28, f, 1)`;
  - if `flags & 4` -> `FUN_1300015f0(module, insn, insn+0x28, f, 0)`;
  - if `segtype(insn+0x10) == 1` -> `module+0x289d = 0`;
  - if `module+0x289d != 0` -> `add_cref(ea, ea + u16(insn+0x1a), 0x15)` (code reference to the
    end of the instruction).
- Offsets: ph `+0x68`/`+0x6c` opcode bounds, `+0x70` descriptor base, stride 0x10, flags at `+8`;
  module `+0x289d`; insn `+0x10` EA, `+0x18` opcode, `+0x1a` length, `+0x28` operand slot.
- Trap paths: none (no `interr`/`swi`).

## wasm - FUN_130003d90 @ 0x130003d90 (notify 10)

- Reached from notifier FUN_13000af50 case 10 as `FUN_130003d90(module, *param_3, ...)`;
  `param_2` is the insn_t.
- Behavior: first calls FUN_13000af00; if that fails, if the opcode read FUN_1300094d0 fails, or if
  the opcode (`u16` stored at `insn+0x18`) is 0x21d it returns 0. It then indexes the jump table
  **0x130004334** with `opcode - 2` and executes one of the decodes: block-type read (the negative
  sentinels 0xfffffffc..0xffffffff are accepted, a positive value must be >= 0x80000000,
  otherwise the type is rejected), vector-size/vector-element
  reads for br_table (qvector_reserve + memset + per-element reader, then the default depth is
  appended), memarg/offset/align reads into `insn+0x30` with operand type `+0x29` and subtype
  `+0x2d`, call/local/global index reads, and `insn_get_next_byte/word/dword/qword` for the
  immediate forms. It ends with `construct_macro(&local_40, insn, getinf_flag(0xb,4))`, where the
  macro table is **PTR_FUN_13000e3a0** and `local_30 = module`.
- Offsets written: `+0x18` opcode, `+0x1a` length, `+0x29` operand type, `+0x2c` flag byte (bit 3
  cleared for some memory forms), `+0x2d` subtype, `+0x30` value, `+0x40` memory kind (9/10/0xb),
  `+0x51`/`+0x54`/`+0x55`/`+0x58` second operand, `+0x79`/`+0x7d`/`+0x80` third operand.
- Trap paths: the two vector-read failures go through **FUN_130004a00**, which is
  `verror(message)` followed by an unconditional **`swi(3)`** (deliberate breakpoint, no interr).
  Its callers are `"ana: couldn't read vector size"` and `"ana: couldn't read vector elem %u"`.
  Non-fatal diagnostics (`"0x%I64x: couldn't read block insn type"`, `"... br_table has no depth
  targets"`, `"... result type is not allowed"`) go through **FUN_130004ae0** =
  `callui(0x17, message, args)` - the same UI warning channel as hexarm's F30.

## script - FUN_130001860 @ 0x130001860 (notify 0 failure / 1)

- Reached from notifier FUN_1300020e0 as `FUN_130001860(param_1)` after a failed initialization
  (case 0) and in case 1 (teardown).
- Behavior: releases everything the processor-script config installed, in order:
  - if byte `+0x388`: FUN_130002b70(&PTR_DAT_130005330, module+0x120) then `+0x388 = 0`
    (the "assembler" block);
  - if byte `+0x389`: FUN_130002b70(&PTR_DAT_130005b60, module+0x78) then `+0x389 = 0`
    (the processor-field block);
  - if `+0xd0`: FUN_130002af0(module+0x2d0), `+0xd0 = 0`; same for `+0xd8` with `module+0x2e8`;
  - if `+0xe8`: walks the vector at `+0x108` (count `+0x110`, 2-qword stride) and qfree()s each
    element, then `+0xe8 = 0`;
  - `free_idcv(module+0x318)`, clears `+0x350`/`+0x358` (extlang notifier entry points), clears the
    18 qwords `+0x78..+0x100` (the callback table copied into `*ph` at notify 0) and memsets
    `module+0x120` for **0x1a0** bytes.
- Offsets: module `+0x78` processor fields, `+0x120` assembler block, `+0x2d0`/`+0x2e8` idcv
  storage, `+0x300`/`+0x308`/`+0x310` extlang name, `+0x318` idcv, `+0x350`/`+0x358` notifier
  pointers, `+0x388`/`+0x389` initialized bytes.
- Trap paths: none (no `interr`/`swi`).

## ia - FUN_130001be0 @ 0x130001be0 (notify 10, 0x25)

- Reached from notifier FUN_130004330 case 10 (`FUN_130001be0(module, *param_3)`) and case 0x25
  (same call on a stack-built insn). `param_2` is the insn_t.
- Behavior: IA-64 bundle template decode from `insn+8 & 0xf`:
  - template 0: `insn+0x1a = 6`, slot 0;
  - template 6: requires `get_flags_ex(insn+0x10 & ~0xf, 4) & 0x600 == 0x600`, else return 0;
    `insn+0x1a = 6`, slot 1;
  - template 0xc: same flags check, `insn+0x1a = 4`, slot 2;
  - any other template: return 0.
- Stores `module+0xd8 = -1` and `module+0xd0 = slot`; reads the slot descriptor with
  `FUN_130001a30(insn, module+0xb8)` into `module+0xd4`; if `(kind & 0xfffffffe) == 4` and slot 0,
  the bundle length becomes 0xc. It then indexes the 0x18-stride descriptor table
  **DAT_13001a714** with `(kind >> 1) * 0x18 + slot * 4`, maps the non-zero entry to an operand
  class (1 default, 2..6 for entries 1..6, -1 otherwise - skipped when the `uVar5 >> 0x25` nibble
  is >= 8 and the entry is 1 or 2), and calls `FUN_130001de0(module, insn, slot_value, class)`.
  On success it records `module+0xd8 = insn+0x10` and fills up to three operand records with
  `FUN_130001410(module, insn, i, insn + (i+1) * 0x28)` while the type counters at `module+0xa0`
  (three dwords) are non-zero.
- Returns the instruction length `u16` at `insn+0x1a`, or 0 when the template/flags/descriptor
  checks reject the encoding.
- Offsets: insn `+8` template nibble, `+0x10` EA, `+0x1a` length; module `+0xa0` operand type
  counters, `+0xb8` slot values, `+0xd0` slot, `+0xd4` kind, `+0xd8` last EA.
- Trap paths: none (no `interr`/`swi`); rejection is by return 0.

## Cross-checks

- Six new callees, one per module, none named in the report or any earlier `procs-body-*`
  findings file (checked by address search over the report and all evidence Markdown).
- Two chosen addresses also occur as callee mentions for *other* DLLs in earlier evidence
  (cli 0x1300014f0 in a s390 section of w20, ia 0x130001be0 in an hppa section of w26). Those are
  different binaries at the same per-DLL image-base-relative address - not the same function, and
  neither was documented as a subject. This is expected because every procs DLL is based at
  0x130000000.
- New trap fact: wasm's non-returning error helper FUN_130004a00 is `verror()` + unconditional
  `swi(3)`; the warning helper FUN_130004ae0 is `callui(0x17, ...)`.
- The six LPH[6] init functions behind these notifiers keep the shared `param_2 == 0x59` gate
  documented since F369 (re-read in F468/F528).
