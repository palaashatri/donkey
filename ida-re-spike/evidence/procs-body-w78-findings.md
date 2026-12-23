# procs-body-w78 findings - six deeper init-chain callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w78 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(under `C:\Program Files\IDA Professional 9.3\procs\`), one or two functions with no section of
their own, reached from a documented body, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `zerg-work/procs-body-w78/procsbodyw78` (six programs,
`-noanalysis` imports, 8 GB heap, JDK 25.0.5.103), analyzed once per program, decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work\procs-body-w78\decomp\<module>\`. LPH[6] entries were re-confirmed (st7 0x130002690,
st9 0x1300065a0, st20 0x1300019c0, z8 0x130002d80, m740 0x1300020c0, m7700 0x130002f80, all
gating on param_2 == 0x59 in the earlier waves). Every chosen address was screened against an
index of all address-bearing lines of the report and every `ida-re\evidence` text file
(`corpus.py`); cross-DLL numeric collisions are called out per section. Addresses are
image-base-relative (PE base 0x130000000) and meaningful only inside their own module.

## st7 - notifier 0x130002d80 -> documented FUN_130001c40 (operand analyzer, F609) -> FUN_130001950 -> chosen FUN_130001bd0 @ 0x130001bd0

- Behavior: immediate-operand type marker used by the per-operand helper FUN_130001950 in its
  cases 4 and 5. It calls `set_immd(insn.ea)`, reads
  `get_flags_ex(ea, 0)`, and when `is_defarg(flags, opnum)` is false and the instruction itype is
  5, 6, 7 or 8, it calls `set_op_type(ea, 0x22222202200000, opnum)` - i.e. it forces the operand
  into an immediate/data type with a fixed flag mask for those four itypes only.
- Offsets: insn record `+0x10` = ea, `+0x18` = itype u16; `param_2` = operand number. Fixed
  set_op_type mask `0x22222202200000`.
- Trap paths: none - no `interr`/`swi`, no stack cookie; the enclosing parent FUN_130001950 has
  the module's `interr(0x277f)` path but this callee does not.
- Collision check: 0x130001bd0 has zero hits in the report and all evidence files.
- Evidence: `decomp/st7/dll_0x130001bd0_130001bd0_st7.dll.c`, parent
  `dll_0x130001950_130001950_st7.dll.c`.

## st9 - notifier 0x130006f80 -> documented FUN_130005d70 (operand printer, w17/F512) -> FUN_130006010 -> chosen FUN_130004b70 @ 0x130004b70

- Behavior: the SFR name resolver - `(processor object, 16-bit SFR address)` returns a constant
  name string or NULL. Ranges:
  - 0x1e0..0x1ef (special): 0x1ec "User Stack Pointer", 0x1ee "System Stack Pointer".
  - 0xe0..0xef: fixed core registers (Port 0-5 data, "Central Interrupt Control Register",
    Flag, Pointer 0/1, Page Pointer, Mode, USR/SSR high/low; 0xe0-0xe3 are page-dependent
    "Port N Data Register (EMR2.5 == 0) or Data Page Register N (EMR2.5 == 1)").
  - 0xf0..0xff: page-dependent, selected by `get_sreg(*(proc+0xf0), 0x221)` (the ST9 register
    page number). Cases: 0 = core/timer/watchdog/SPI; 2 = Port 0-2 config; 3 = Port 4-7;
    8/0xa/0xc = capture/compare/timer blocks; 9 = DMA ("DMA Counter Pointer Register",
    "DMA Address Pointer Register", "Interrupt Vector Register", "Interrupt/DMA Control
    Register", "I/O Connection Register"); 0xb = standard timer; 0xd shares the page-9 DMA
    labels; 0x15 = data-page registers/CSR/EMR1-2/ISR/DMSR; 0x18/0x19 = SCI serial block;
    0x2b = Port 8/9; 0x37 = clock/PLL; 0x3f = analog comparator channels/thresholds.
- Offsets: `proc+0xf0` = context value passed as the EA argument to `get_sreg`; sreg 0x221 =
  register page; `param_2` = SFR address. Multi-page aliases are resolved by the switch on the
  page value, not by address arithmetic.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Collision check: 0x130004b70 has zero hits in the report and all evidence files.
- Evidence: `decomp/st9/dll_0x130004b70_130004b70_st9.dll.c`, parent
  `dll_0x130006010_130006010_st9.dll.c`.

## st20 - notifier 0x130002070 -> documented FUN_130001cc0 (ioport config loader, F595) -> chosen FUN_130002ae0 @ 0x130002ae0

- Behavior: shrink/destroy of the ioport record vector at the sub-object `proc+0x80`. For every
  record index in `[param_2, count)`: frees the 0x30-stride sub-array at record `+0x38` (count
  `+0x40`) - each entry frees its two owned strings - then the record's comment qstring at
  `+0x20` and its name qstring at `+8`; finally stores the new count. A no-op store when
  `param_2 >= count`. Called from the config loader and from the ioport teardown
  FUN_130001ac0.
- Offsets: vector `{records @0, count @8}`; record = 0x58 bytes: name ptr `+8` / len `+0x10` /
  cap `+0x18`, comment ptr `+0x20` / len `+0x28` / cap `+0x30`, sub-array ptr `+0x38` / count
  `+0x40` / cap `+0x48`; sub-entry stride 0x30: ptr `+0`, len `+8`, cap `+0x10`, ptr `+0x18`,
  len `+0x20`, cap `+0x28`.
- Trap paths: none - only `qfree`; no `interr`/`swi`.
- Collision check: 0x130002ae0 has one hit, a w43 call-site note inside the FUN_130001cc0
  section ("FUN_130002ae0 then qfree, length at +0x30 cleared"); no section or body anywhere.
- Evidence: `decomp/st20/dll_0x130002ae0_130002ae0_st20.dll.c`, parents
  `dll_0x130001cc0_130001cc0_st20.dll.c`, `dll_0x130001ac0_130001ac0_st20.dll.c`.

## z8 - notifier 0x130003950 -> documented FUN_130002420 (notify 0xb operand applier, F512) -> chosen FUN_130002120 @ 0x130002120

- Behavior: per-operand applier for one `op_t`, switching on the operand type byte `op[1]`:
  - 1/2/8/9: value = qword@op+0x10 for types 2/8, else u16@op+6 (minus 0x10 when > 0xf);
    `target = FUN_130002370(proc, insn, value, opnum, 1)`; `insn_create_op_data`;
    `insn_add_dref(insn, target, op[2], (param_4 & 0xff) + 2)`. Then, when the target is not an
    offset (`get_flags_ex(target,4) & 0xc000 != 0x4000`) and lies above the cached segment start
    `proc+0xe0`, it auto-names the target: delta < 0x100 -> short format (DAT_1300074a8),
    < 0x1000 -> `"ERF_%X_%d"`, else `"R%d_%X"` (4-bit-nibble fold), via
    `qsnprintf(buf, 10, ...)` + `set_name(target, buf, 0x1101)`.
  - 3/6: nothing.
  - 4/5: when `op_adds_xrefs(flags, *op)`, `insn_add_off_drefs(insn, op, 1, type==5 ? 4 : 0xa4)`.
  - 7: `target = map_code_ea(insn, qword@op+0x10, opnum)`; `feature = has_insn_feature(itype,2)`;
    `insn_add_cref(insn, target, op[2], (feature^1)*2 + 0x11)`; when `proc+0xe8` is set and
    feature is set, `proc+0xe8 = func_does_return(target)`.
- Offsets: op_t `+1` type, `+2` flags, `+5`, `+6` u16, `+0x10` qword value; insn `+0x18` itype;
  processor `+0xe0` cached segment start, `+0xe8` returns-flag byte; name buffer 10 bytes.
- Trap paths: `/GS` cookie `DAT_13000a0c0 ^ frame` at exit through the module checker documented
  in procs-body-w77 (FUN_130004f20); no `interr`/`swi`.
- Collision check: 0x130002120 has one hit, a w17 call-site/behavior note inside the
  FUN_130002420 section; no section or body.
- Evidence: `decomp/z8/dll_0x130002120_130002120_z8.dll.c`, parent
  `dll_0x130002420_130002420_z8.dll.c`.

## m740 - documented FUN_1300023d0 (ioport reloader, F659) -> read_ioports callback table PTR_FUN_130006220 entry [7] FUN_130002710 -> chosen FUN_130002b70 @ 0x130002b70 (+ qstring helper FUN_1300032c0 @ 0x1300032c0)

- Behavior: the "area" memory-layout directive parser of the ioport config file. FUN_130002710
  is the callback wrapper: `FUN_130002b70(ctx, ctx+0x38, line)`. The parser skips nothing for a
  line starting with `;` (it falls through to the `"syntax error"` return) and otherwise
  `qsscanf(line, "area %1023s %1023s %a:%a", name, attr, &start, &end)`; only 4 fields proceed.
  It rebuilds the current size string `"RAM=%zu ROM=%zu EPROM=%zu "` from the existing device
  text (vtable `+8` getter), re-parses it, computes `delta = end - start`, then finds the area
  name in the device string with `stristr` against "RAM", the device name, "EPROM", "ROM" and
  adds `delta` to the matching size. If all four sizes are zero it clears the qstring;
  otherwise it rewrites it via FUN_1300032c0. When `ctx[0x50] & 2` and a segment already
  exists, it tries the ctx vtable `+0x38` then `+0x40`; if both fail it fills a segment
  descriptor (start/end, selector `setup_selector(0)`, class = area name, align/comb from
  `is_loaded`) and calls `add_segm_ex`.
- Offsets: line buffer 1023+1 bytes; start/end at local_920/local_918[0]; size fields
  local_928/930/938/940 (RAM/ROM/EPROM...); ctx vtable `+8` device-name getter, `+0x38`/`+0x40`
  segment-create attempts, `+0x50` flag dword (bit 1); qstring `{data, len, cap}`; helper
  FUN_1300032c0 frees the old buffer, sizes with `qvsnprintf(0,0,fmt,args)`, grows with
  `qvector_reserve` only when capacity < needed, stores the length and formats.
- Trap paths: `/GS` cookie `DAT_1300080c0 ^ frame` at exit (shared __report_gsfailure template,
  F695); no `interr`/`swi`.
- Collision check: 0x1300032c0 has zero corpus hits. 0x130002b70 has five hits but ALL are for
  the different 78k0s function at the same numeric address (F458/w11: operand analyzer taking
  the opcode from `param_2+3`; m740.dll's function is the area parser above) - a cross-DLL
  numeric collision, not same-module coverage.
- Evidence: `decomp/m740/dll_0x130002710_130002710_m740.dll.c`,
  `dll_0x130002b70_130002b70_m740.dll.c`, `dll_0x1300032c0_1300032c0_m740.dll.c`.

## m7700 - notifier 0x130003930 -> documented FUN_130001e80 (operand analyzer, F595) -> FUN_130002110 -> chosen FUN_130002090 @ 0x130002090

- Behavior: immediate-operand type marker called from the operand applier FUN_130002110 in its
  cases 5 and 8. `set_immd(insn.ea)`; when `is_defarg(flags, opnum)` is false and the itype is
  2 or 0x2d it calls `set_op_type(ea, 0x11111101100000, opnum)`. Same skeleton as st7's
  FUN_130001bd0 with a different itype set and mask (independent compilation of one template).
- Offsets: insn `+0x10` ea, `+0x18` itype u16; op_t byte 0 = operand number. Fixed mask
  `0x11111101100000`.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Collision check: 0x130002090 has zero hits in the report and all evidence files.
- Evidence: `decomp/m7700/dll_0x130002090_130002090_m7700.dll.c`, parent
  `dll_0x130002110_130002110_m7700.dll.c`.

## Cross-checks

- Six modules, six subjects (m740 has two documented addresses). Call chains: st7
  notifier -> FUN_130001c40 -> FUN_130001950 -> 0x130001bd0; st9 notifier -> FUN_130005d70 ->
  FUN_130006010 -> 0x130004b70; st20 notifier -> FUN_130001cc0 -> 0x130002ae0; z8 notifier ->
  FUN_130002420 -> 0x130002120; m740 via the read_ioports callback table (FUN_130002710 ->
  0x130002b70 -> 0x1300032c0); m7700 notifier -> FUN_130001e80 -> FUN_130002110 ->
  0x130002090. Every subject sits at least one level below a documented body.
- Collision screening: 0x130001bd0, 0x130004b70, 0x130002090 and 0x1300032c0 have zero hits;
  0x130002ae0, 0x130002120 and 0x130002710 have one call-site mention each; 0x130002b70's five
  hits are all 78k0s evidence at the same numeric address. None was ever a documented subject.
- Trap survey: no new `interr`/`swi` codes (the F696 trap index is unchanged). Two `/GS` cookie
  sites, both the already-documented shared template (z8's checker in procs-body-w77, m740's in
  F695). st7's parent FUN_130001950 carries `interr(0x277f)` but the chosen callee is trap-free.
- Shared templates: st7 0x130001bd0 and m7700 0x130002090 are the same immediate-type-marker
  skeleton; st20 0x130002ae0 and m740 0x1300032c0 both manipulate IDA qstring/vector triples
  (`{ptr, len, cap}`), consistent with the procs DLLs being built from a small set of source
  templates.
