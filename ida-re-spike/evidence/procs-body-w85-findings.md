# procs-body-w85 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w85 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(`C:\Program Files\IDA Professional 9.3\procs\`), one function called by an already-documented
body that has no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `procsbodyw85` under `zerg-work/procs-body-w85/ghidra`
(six DLLs imported `-noanalysis`, then auto-analyzed, 8 GB heap, JDK 25.0.5.103), call graph
dumped with a local `W85Edges.java`, decompiles by address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`, retained under
`zerg-work/procs-body-w85/decomp/<module>/`. Every chosen address was collision-checked
against an address index of the report and all `ida-re\evidence` text files (3,092 files,
3,435 distinct `1300xxxxx` addresses). Addresses are image-base-relative (PE base 0x130000000)
and only meaningful inside their own module; numeric collisions across procs DLLs are common
and are called out per section.

| module | documented parent | chosen callee |
|---|---|---|
| st7 | operand analyzer FUN_130001c40 (F609) | **FUN_130001950 @ 0x130001950** |
| st9 | prologue reconstruction FUN_130003b20 (F595) | **FUN_130003970 @ 0x130003970** |
| st20 | gsfailure core FUN_130003bd4 (F714) | **FUN_130003ca8 @ 0x130003ca8** |
| z8 | message emitters FUN_130002b90 (F679), FUN_130002c10 (F691), FUN_130002c90 (F604) | **FUN_130002600 @ 0x130002600** |
| m740 | record dispatcher FUN_130001c90 (F537) | **FUN_130001e70 @ 0x130001e70** |
| m7700 | operand analyzer FUN_130001e80 (F595) | **FUN_130002110 @ 0x130002110** |

## st7 - per-operand reference processor, chosen FUN_130001950 @ 0x130001950 (0x1d8)

- Chain: the only caller in this analysis is the documented operand analyzer
  FUN_130001c40 (F609), which calls it six times at the three op slots `insn+0x28`,
  `insn+0x50`, `insn+0x78` - once with `param_4 = 1` for each of itype-table flag bits
  8/9/0xa and once with `param_4 = 0` for bits 2/3/4.
- Behavior: `switch (op[1])` on the operand type byte, with `param_3` = op_t and
  `param_2` = insn_t:
  - types 1/3: nothing.
  - type 2 (memory): if `is_forced_operand(insn+0x10, op[0])` is false it builds the target
    `insn[0]*0x10 + *(u64*)(op+0x10)`, calls `insn_create_op_data(insn, target, op[2], op[5])`
    and `insn_add_dref(insn, target, op[2], 2/3)` (3 when `param_4 != 0` or `insn+0x1c & 2`).
  - type 4: calls FUN_130001bd0 (documented by procs-body-w78 as the immediate-operand type
    marker), then when `op_adds_xrefs(flags, op[0])` and the operand is not forced calls
    `insn_add_off_drefs(insn, op, param_4 + 2, 0x80)`.
  - type 5: when `param_4 == 0` it traps; otherwise same as type 4 with
    `insn_add_off_drefs(insn, op, 1, 0)`.
  - type 7 (near): builds the target and adds a code cref of type 0x13, or 0x11 when the
    instruction has feature 2 and `func_does_return(target)` is false (then `proc+0xe0 = 0`).
  - default: traps.
- Offsets: op_t `+0` operand number, `+1` type byte, `+2` dtype, `+5`, `+0x10` address/value;
  insn_t `+0` ea, `+0x10` segment/ea argument to get_flags_ex, `+0x18` itype,
  `+0x1c` flags, `+0x28/+0x50/+0x78` op slots; `proc+0xe0` operand/cref flag.
- Trap paths: `interr(0x277f)` (type 5 with `param_4 == 0`) and `interr(0x288a)`
  (default type) - both guarded by `under_debugger`, which falls back to `swi(3)`.
  0x288a is new to the corpus; 0x277f was only named as a parent trap by procs-body-w78.
- Collision check: 0x130001950 has zero report hits. Evidence mentions: w40:144, w48:31/39,
  w78:17/19/26/30/141/151 - all chain/call-site notes (w78's heading names it only as a
  node of the section about FUN_130001bd0). No section of its own.
- Evidence: `decomp/st7/dll_0x130001950_130001950_st7.dll.c`,
  `dll_0x130001c40_130001c40_st7.dll.c`.

## st9 - insn_t constructor, chosen FUN_130003970 @ 0x130003970 (0x113)

- Chain: called twice by the documented prologue/argument reconstruction FUN_130003b20
  (F595): once on `&local_338` before `decode_prev_insn`, once on `local_1c8` before
  `decode_insn`; the decoded records feed the add_regvar loop.
- Behavior: in-place aggregate initializer for a 0x168-byte insn_t (the insn_t size stated
  in procs-body-w25). Writes sentinel `-1` to qwords +0/+8/+0x10, zero to +0x18, then a
  repeating 0x28-byte group from +0x20: a 4-byte zero store followed by four 8-byte zero
  stores; the four bytes after every 4-byte store are left untouched. The 4-byte stores sit
  at +0x20, +0x48, +0x70, +0x98, +0xc0, +0xe8, +0x110, +0x138, +0x160 (the last group has
  only the 4-byte store); returns its argument.
- Offsets: byte span 0x168; sentinel qwords +0/+8/+0x10; zero block +0x18.
- Trap paths: none.
- Collision check: 0x130003970 has one evidence mention, w25:153 - but that is pic.dll's
  function at the same numeric address (w25's PIC chain), a cross-DLL collision only.
  Zero report hits; no st9 section.
- Evidence: `decomp/st9/dll_0x130003970_130003970_st9.dll.c`,
  `dll_0x130003b20_130003b20_st9.dll.c`.

## st20 - gsfailure context capture, chosen FUN_130003ca8 @ 0x130003ca8 (0x74)

- Chain: called from FUN_130003bd4, the documented st20 `__report_gsfailure` core (F714),
  after `IsProcessorFeaturePresent(0x17)` selects the `int 0x29` path or not:
  `FUN_130003ca8((PCONTEXT)&DAT_130009270)`.
- Behavior: `RtlCaptureContext()` on the global CONTEXT, then a two-iteration unwind walk -
  `ControlPc = ctx->Rip`; loop: `RtlLookupFunctionEntry(ControlPc, &imageBase, NULL)`, return
  when no entry, `RtlVirtualUnwind(0, imageBase, ControlPc, entry, ctx, &handlerData,
  &establisherFrame, NULL)`. It fills the CONTEXT later consumed by the exception record of
  the parent.
- Offsets: CONTEXT at global 0x130009270; walks two frames from Rip.
- Trap paths: none (Windows unwind APIs only).
- Collision check: 0x130003ca8 is named as "capture helper" in w76:68 and w82:73/77;
  zero report hits; no section of its own.
- Evidence: `decomp/st20/dll_0x130003ca8_130003ca8_st20.dll.c`,
  `dll_0x130003bd4_130003bd4_st20.dll.c`.

## z8 - color-4 message emitter, chosen FUN_130002600 @ 0x130002600 (0x2b)

- Chain: called from three documented z8 bodies - FUN_130002b90 (F679, AS-name and
  'end of file'), FUN_130002c10 (F691, 'end of %s') and FUN_130002c90 (F604, packed
  segment/offset annotator, two call sites incl. `"%s %s"`).
- Behavior: variadic forwarder - it stores the register varargs into a local save area and
  tail-calls outctx vtable slot `+0xa8` with `(ctx, 4, format, &va_list)`, i.e. the colored
  printf channel (color 4) used by all z8 message text.
- Offsets: outctx vtable slot +0xa8; color argument 4; format = param_2.
- Trap paths: none.
- Collision check: 0x130002600 is mentioned as a helper in w46:73, w70:76/81/84,
  w75:66/79; zero report hits; no section of its own.
- Evidence: `decomp/z8/dll_0x130002600_130002600_z8.dll.c`,
  `dll_0x130002c90_130002c90_z8.dll.c`.

## m740 - operand printer, chosen FUN_130001e70 @ 0x130001e70 (0x249)

- Chain: case 4 of the documented record dispatcher FUN_130001c90 (F537):
  `uVar2 = FUN_130001e70(param_1);` returning through the 0x130001d64 jump table.
- Behavior: outctx-based operand printer, `ctx` = param_1, driven by the flag dword
  `ctx+0xfc`:
  - bit 0: emit '#' via vtable+0x18; op-flag byte `ctx+0x128` bit 2 emits a second '#';
    bit 1 emits '\' and selects 8-bit size else 0x10; then
    `vtable+0x10(ctx, ctx+0x108, 0xa1)` (0x91 when the size is 8), '+' , ',',
    `vtable+0x58(ctx, ' ')` when `(*(byte*)(ctx+0x278)+4 & 4) == 0`, then
    `vtable+0x30(ctx, *(*(ctx+0x270)+0x38) + u16(ctx+0x10e)*8, '!')`, and a final '+'.
  - bit 1: same body without the leading '#'.
  - bits 2/4/8/0x10/0x20: value-only forms through the parent's switch table.
  - none of bits 1/2/4/8/0x10/0x20: trap.
- Offsets: `ctx+0xfc` flag dword, `ctx+0x128` op flags, `ctx+0x108` value, `ctx+0x10e`
  u16 register index, `ctx+0x270` register-name-table owner (+0x38 names), `ctx+0x278`
  pointer with a flags byte at +4; vtable slots +0x10 (out_value), +0x18 (out_symbol),
  +0x30 (out_name_expr), +0x58.
- Trap paths: `interr(0x2727)` with the `swi(3)` fallback under a debugger - reconfirming
  the note in procs-body-w25 (it called this the type-4 callee's own trap).
- Collision check: 0x130001e70 appears in w25:27/38/41 (call-site note + decompile
  listing); zero report hits; no section of its own.
- Evidence: `decomp/m740/dll_0x130001e70_130001e70_m740.dll.c`,
  `dll_0x130001c90_130001c90_m740.dll.c`.

## m7700 - operand applier, chosen FUN_130002110 @ 0x130002110 (0x2c6)

- Chain: called three times by the documented operand analyzer FUN_130001e80 (F595) for
  the op slots `insn+0x28/+0x50/+0x78` when the op number bytes `+0x29/+0x51/+0x79` are
  non-zero.
- Behavior: `switch (op[1])`:
  - types 0/1: nothing.
  - type 2 (memory): skip when `op+0x20 & 0x40` and `get_sreg(insn+0x10, 9) == -1`;
    target = `insn[0]*0x10 + *(u64*)(op+0x10)`; range mask = `*(*(proc+0x20)+0x10)`;
    if target equals the mask the target is used as-is, else `target & mask`;
    `insn_add_dref` with dref type 0/2/3 from `op+0x20` bits 2/0x10/0x20, then
    `insn_create_op_data`.
  - type 4: when `op_adds_xrefs` -> `insn_add_off_drefs(insn, op, 1, 0xc0)`.
  - type 5: FUN_130002090 (documented by procs-body-w78), then off-drefs with flags 0.
  - type 7 (near): same target/mask math; cref type `0x10/0x11 + (1-(insn+0x1c&1))` for
    itype 0x22 (clearing `proc+0x105` when the target does not return) else `0x12/0x13`;
    when `is_loaded(target)` it splits sreg 10 and 0xb with their current values (type 3).
  - type 8: FUN_130002090; when op number is 0 and the previous op type is 7 or 2 and
    `FUN_130003760(proc)` returns a table with count > 1 and `(flags >> 0xb & 1) == 0`,
    it sets a comment from the table name (default `DAT_130007033`); then off-drefs.
  - default: traps.
- Offsets: op_t `+0` number, `+1` type, `+2` dtype, `+0x10` address, `+0x20` flags;
  insn_t `+0x18` itype, `+0x1a` length, `+0x1c` flags, `+0x28/+0x50/+0x78` op slots;
  `proc+0x20` (+0x10 mask), `proc+0x105`.
- Trap paths: `interr(0x272c)` with the `swi(3)` fallback - a code new to the corpus.
- Collision check: 0x130002110 appears in w43:115 (call-site note) and w78:125 (heading
  that names it only as a chain node of the section about FUN_130002090), w78:127/136/144;
  zero report hits; no section of its own.
- Evidence: `decomp/m7700/dll_0x130002110_130002110_m7700.dll.c`,
  `dll_0x130001e80_130001e80_m7700.dll.c`.

## Trap inventory

- `interr(0x288a)` + `swi(3)`: st7 FUN_130001950 (default operand type) - NEW.
- `interr(0x272c)` + `swi(3)`: m7700 FUN_130002110 (default operand type) - NEW.
- `interr(0x277f)` + `swi(3)`: st7 FUN_130001950 (type 5, `param_4 == 0`) - previously only
  named by procs-body-w78, body now documented.
- `interr(0x2727)` + `swi(3)`: m740 FUN_130001e70 - reconfirmed from procs-body-w25's note.
- No traps: st9 0x130003970, st20 0x130003ca8, z8 0x130002600.

## Cross-module note

The qstring printf-assign helper exists as one template in st20 FUN_130002c20 and z8
FUN_1300047f0 (identical 786-byte decompiles: free the old buffer, `qvsnprintf(0,0,...)` for
the length, `qvector_reserve` for capacity, second fill), the same helper procs-body-w84
documented as st7 FUN_130003900. Likewise the st20 area parser at 0x130002630 is the same
7,071-byte body as z8's F722 parser 0x130003ee0 (only names/addresses/string constants
differ). Evidence: `decomp/st20/dll_0x130002c20_130002c20_st20.dll.c`,
`decomp/z8/dll_0x1300047f0_1300047f0_z8.dll.c`,
`decomp/st20/dll_0x130002630_130002630_st20.dll.c`.
