# procs-body-w73 findings - one deeper notifier callee for st7, st9, st20, z8, m740, m7700

Worker: procs-body-w73 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's slot-[0] LPH[6]
notifier that no earlier wave documented as a subject, with behavior, offsets and trap paths.

Method: six private Ghidra 12.2 projects, one per module, under
`C:\Users\palaa\code\zerg-work\procs-body-w73\ghidra-<module>` (project `proj-<module>`); each DLL
imported once with `-noanalysis` (8 GB heap, JDK 25) and decompiled by address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`. Decompiled output:
`zerg-work\procs-body-w73\decomp\<module>\`. Before selection every candidate direct callee of each
notifier was grepped (bare hex, which also catches `FUN_...` and decompile file names) over the report
and all `ida-re\evidence` files. Addresses are image-base-relative (PE base 0x130000000) and
meaningful only inside their own module.

| module | notifier | chosen callee | notify case | earlier evidence for this address |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130001b50** @ 0x130001b50 | 0x37 | none (zero hits) |
| st9 | FUN_130006f80 | **FUN_1300063b0** @ 0x1300063b0 | 0xe | none (zero hits) |
| st20 | FUN_130002070 | **FUN_130001450** @ 0x130001450 | 0x37 | none (zero hits) |
| z8 | FUN_130003950 | **FUN_130003510** @ 0x130003510 | 1 | none (zero hits) |
| m740 | FUN_130002780 | **FUN_130003160** @ 0x130003160 | 4 | only w7's decompile artifact `decomp\m740\dll_0x130003160_130003160.c`; no findings entry or F-number |
| m7700 | FUN_130003930 | **FUN_130002c10** @ 0x130002c10 | 0x13 | cross-DLL numeric only: fr LPH[6] (F458/w11), w46 rejected list, nec850 (w55) |

## st7 - FUN_130001b50 @ 0x130001b50 (notify case 0x37)

- Behavior: minimal "no value" handler for the case-0x37 notifier event. The notifier calls
  `func_0x000130001b50(*param_3, param_3[1])`; the function ignores its first argument, writes the
  BADADDR sentinel `-1` to the second event argument (the caller's output qword) and returns 0.
  Nothing else is read or written - no vtable calls, no globals.
- Offsets: output slot `param_2[0]` = `0xffffffffffffffff`; return value 0.
- Trap paths: none - no `interr`/`swi`, no calls at all.
- Note: the identical decompiled body exists in st20 at 0x130001450 (section below) - one more
  cross-module template copy.
- Evidence: `decomp\st7\dll_0x130001b50_130001b50_st7.dll.c`, parent
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st9 - FUN_1300063b0 @ 0x1300063b0 (notify case 0xe)

- Behavior: segment-header annotation for the listing. `param_1` is the processor object,
  `param_2` the outctx and `param_3` a segment. It calls **get_segm_name**(&qstr, seg, 1), strips one
  leading `_` from the name, and picks a format from the processor-descriptor flags:
  `"\x01\x1bSEGMENT %s\x02\x1b"` (0x13000c7e8) when `(*(byte *)(ph + 4) & 1) != 0`, else
  `"\x01\x1b.section .%s\x02\x1b"` (0x13000c7f8), where `ph = *(proc + 0x18)`. The line is emitted
  through FUN_130004b40 (a thin varargs forwarder to outctx vtable slot `+0x90`, the out_printf-style
  emitter; the call site passes 0xffff, the format and the name).
  Then `delta = *(qword *)(outctx + 0x10) - get_segm_para(seg)`; when nonzero, **btoa64**(buf, 0x88,
  delta, 0) formats it and a second line `"\x01\x1b%s %s\x02\x1b"` (0x13000c810) is emitted with the
  qword at `ph + 0x20` in the register argument slot and the btoa64 buffer on the stack (the
  decompiler only shows the latter as the local `puStack_f8` assignment).
- Offsets: `ph = proc + 0x18`; ph flags byte `+4` bit 0 (format selector); `ph + 0x20` (first `%s`,
  register slot); `outctx + 0x10` (minuend of the delta); local qstring triple `{ptr, len, cap}`;
  0x88-byte btoa64 buffer; outctx vtable slot `+0x90`.
- Trap paths: none - no `interr`/`swi`; the only guard is the `/GS` cookie check (FUN_1300087d0).
- Note: the two import thunks were resolved from st9's own PE import table:
  0x13000859e -> ida.dll `get_segm_name`, 0x1300085a4 -> ida.dll `get_segm_para`,
  0x1300085aa -> ida.dll `btoa64`.
- Evidence: `decomp\st9\dll_0x1300063b0_1300063b0_st9.dll.c`,
  `dll_0x130004b40_130004b40_st9.dll.c`, parent `dll_0x130006f80_130006f80_st9.dll.c`.

## st20 - FUN_130001450 @ 0x130001450 (notify case 0x37)

- Behavior: minimal "no value" handler for the case-0x37 notifier event. Called as
  `func_0x000130001450(*param_3, param_3[1])`: writes `-1` (BADADDR) to the second event argument and
  returns 0. No other state is touched.
- Offsets: output slot `param_2[0]` = `0xffffffffffffffff`; return value 0.
- Trap paths: none - no `interr`/`swi`, no calls.
- Note: same body as st7's 0x130001b50 - the case-0x37 handler of both ST processors is this
  sentinel writer. The st20 notifier's other remaining local callee 0x1300014c0 is a bare
  `return 0` stub (case 0x24), so this event pair is exhausted at this depth.
- Evidence: `decomp\st20\dll_0x130001450_130001450_st20.dll.c`, parent
  `dll_0x130002070_130002070_st20.dll.c`.

## z8 - FUN_130003510 @ 0x130003510 (notify case 1)

- Behavior: release of the ioport record vector, called with `proc + 0xa0` during notifier case 1.
  If `*vec != 0`: FUN_130004390(vec, 0), then **qfree**(*vec) (ida.dll, thunk
  0x130004d3a), `*vec = 0`, `vec[2] = 0`.
- Deeper callee FUN_130004390 @ 0x130004390 (also decompiled): truncates the vector to index
  `param_2`. For each of the `count - param_2` records of **stride 0x58** it frees the record's nested
  allocations: the sub-vector at `rec + 0x38` (count at `+0x40`, items of stride 0x30, each item's two
  qstring triples at `+0x18/+0x20/+0x28` and `+0/+8/+0x10` freed with qfree), then `+0x38` itself;
  then the qstring triples at `rec + 0x20` and `rec + 8`. Finally the count field is set to
  `param_2`.
- Offsets: vector `{ptr +0, count +8, cap +0x10}`; record stride 0x58; record fields `+8`, `+0x20`,
  `+0x38` (pointer) / `+0x40` (count) / `+0x48` (cap); sub-item stride 0x30.
- Trap paths: none - no `interr`/`swi`; only qfree.
- Note: the 0x58-byte records are the same ioport-config records documented on the loading side in
  F455/F595/F679 - this is their teardown.
- Evidence: `decomp\z8\dll_0x130003510_130003510_z8.dll.c`,
  `dll_0x130004390_130004390_z8.dll.c`, parent `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_130003160 @ 0x130003160 (notify case 4)

- Behavior: device-configuration refresh. It is the same logic block as the notifier's case 8,
  factored into a helper and called from case 4 as `FUN_130003160(param_1, 0, 0, 0)` after a local
  flag byte is set to 1. When the second argument is 0 it reads the cfg path through the ioport
  sub-object (`proc + 0x80`) vtable `+0x48` into a 0x104 stack buffer, then calls
  **choose_ioport_device**(proc+0x88 qstring, path, 0):
  - chooser failed: when the device string equals `"NONE"` (**strcmp**, 0x130006350) it shows
    `"No devices are defined in the configuration file %s"` (0x130006368) via FUN_1300035b0 - the
    callui(0x18, 2) wrapper of F684;
  - chooser succeeded: qstring assign (FUN_130002590, F681), **netnode_supset**(*(proc+0xd8), -1,
    name, 0), then the ioport reload FUN_1300023d0(proc+0x80, 7) (F659).
- Offsets: `proc + 0x80` ioport sub-object; `proc + 0x88/+0x90` device qstring; `proc + 0xd8` netnode
  handle; 0x104-byte path buffer; strings 0x130005cfa (empty), 0x130006350 (`"NONE"`), 0x130006368
  (message). Import thunks: 0x13000393c choose_ioport_device, 0x1300049e0 strcmp, 0x1300049e6 strlen,
  0x1300038be netnode_supset.
- Trap paths: none - no `interr`/`swi`; only the `/GS` cookie check (FUN_1300039f0).
- Note: w7 dumped this function but never wrote it up; no report entry covers it.
- Evidence: `decomp\m740\dll_0x130003160_130003160_m740.dll.c`, parent
  `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_130002c10 @ 0x130002c10 (notify case 0x13)

- Behavior: operand-output dispatcher. `param_1` is the outctx, `param_2` an `op_t *`. It switches
  on the operand type byte at `op + 1`:
  - 0: emits nothing, returns 1.
  - 1: outctx vtable `+0x30`(outctx, the 8-byte entry selected by the ushort at `op + 6` in the
    descriptor array at `*(qword *)(outctx + 0x270) + 0x38`, 0x21).
  - 2 and 7: FUN_130002d80(outctx, op, 1) - the address/memory printer. That body (also decompiled)
    emits `(`/`)` (0x28/0x29) around the operand when `op + 0x20` bit 2 is set, and for bit 0x40 set
    with an sreg-9 lookup of BADADDR it prints descriptor entry 9 (`+0x48`) and `:` (0x3a); it calls
    vtable `+0x70`(outctx, op, `op + 0x10 + outctx[0x1c]*0x10`) and on failure emits 0x12, vtable
    `+0x10`(op, 0xc1), 0x12.
  - 4: FUN_130002e80(outctx) - a further outctx-only helper (not decompiled here).
  - 5: if `(*(byte *)(outctx[0x4f] + 4) & 0x10)` and FUN_130002540(outctx) -> return 1; if
    `op + 0x20` bit 0 is set, jump straight to the fallback printer.
  - 8: when `*op == 0` and `outctx + 0x131` is 7 or 2, a lookup FUN_130003760(outctx[0x4d],
    outctx[0x28], *(op + 8)) returning a record with `record[1] > 1` is printed through vtable
    `+0x30` with colour 0x22.
  - any other type: **interr(0x272e)** followed by `swi(3)`, or a bare `swi(3)` when
    `under_debugger` is set.
  Fallback: vtable `+0x18`(outctx, 0x23) then vtable `+0x10`(outctx, op, 0).
- Offsets: op_t type `+1`, register ushort `+6`, value `+8`, address `+0x10`, flags byte `+0x20`
  (bit 1 = bracket pair, bit 0x40 = sreg-9 prefix test, bit 0 = skip the 0x23 emit); outctx fields
  `+0x131` (flag byte), `+0xe0` (`[0x1c]`), `+0x140` (`[0x28]`), `+0x268` (`[0x4d]`),
  `+0x270` (`[0x4e]`, descriptor-array object), `+0x278` (`[0x4f]`); outctx vtable slots `+0x10`,
  `+0x18`, `+0x30`, `+0x70`.
- Trap paths: `interr(0x272e)` + `swi(3)` for unknown operand types (direct `swi(3)` under the
  debugger). 0x272e appears in the corpus only once before, as a passing cross-check line in
  procs-body-w25 ("...but trap code interr(0x272e); not documented here") - this section is its
  first documentation. The neighbouring Mitsubishi traps 0x2728, 0x2729 and 0x272d are already
  documented.
- Note: w25 already observed this function as the m7700 sibling of m740's case-0x13 dispatcher
  (same switch on the record type byte and the same 0x270/0x38 descriptor array) and left it
  undocumented. 0x130002c10 is also fr's LPH[6] init (procs-body-w11, merged as F458), was on
  w46's rejected list and is a nec850 function (w55) - different DLLs; m7700's own copy was never
  documented. z8's notifier case 0xf calls its own 0x130002c10, a different function.
- Evidence: `decomp\m7700\dll_0x130002c10_130002c10_m7700.dll.c`,
  `dll_0x130002d80_130002d80_m7700.dll.c`, parent `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six fresh subjects: st7/st9/st20/z8 addresses have zero hits across the report and all evidence;
  m740's appears only as a w7 decompile file path; m7700's appears elsewhere only for other DLLs at
  the same numeric address. No chosen address was a documented subject of an earlier wave.
- Screened and rejected (already covered or already named as copies): st7 0x130002c10 (fr LPH[6]
  F458/w11, w46 rejected list), st7 0x130002b50 / st20 0x130001e80 / m7700 0x1300036a0 (the qstring
  helper family documented at m740 0x130002590, F681/w71), st9 0x130006cc0 (mode predicate named in
  F684), st9 0x130007f40 and z8 0x130004740 (w46 rejected list), st9 0x130003920 (AVR notify
  dispatcher F427), z8 0x130002a30 (m7700 F517), z8 0x1300034d0 (mode predicate F684).
- Trap survey: only m7700's chosen body contains a trap (0x272e + swi(3), now documented after
  w25's passing mention); the other five have no `interr`/`swi`, only `/GS` cookie checks.
- Cross-module twins seen: the case-0x37 sentinel writer (st7 0x130001b50 = st20 0x130001450), and
  the 0x58-record vector release (z8 0x130003510/0x130004390 vs st7's screened 0x130002c10) - the
  same template reuse noted in F546/F575/F612.
