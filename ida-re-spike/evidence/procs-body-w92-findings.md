# procs-body-w92 findings - six deeper callees (m65, i51, mc8, z80, avr, tricore)

Worker: procs-body-w92 (swarm worker). Scope: for each of **m65, i51, mc8, z80, avr, tricore**
(`C:\Program Files\IDA Professional 9.3\procs\`) one callee of the documented notifier (or of an
already-documented body) that has no section of its own - with behavior, offsets and trap paths.
Nothing else.

Method: private Ghidra 12.2 project `ProcsW92` under `zerg-work\procs-body-w92\ghidra-procs` (six
DLLs imported and auto-analyzed, 8 GB heap, JDK 25.0.5.103). LPH[6] init pointers dumped with
`DumpQwords.java`; notifiers and chosen callees decompiled by address with
`DecompileSelected.java`; decompiles retained under `zerg-work\procs-body-w92\decomp\<module>\` and
copied to `ida-re\evidence\procs-body-w92-decomp\`. Every chosen address was grepped over the
report and every file under `ida-re\evidence`: 0 section hits; call-site-only occurrences and
cross-DLL numeric collisions are listed per module. Addresses are image-base-relative (PE base
0x130000000) and only meaningful inside their own module. `procs-body-w90-findings.md` did not
exist when this worker started; it landed before this file was finalized and its z80/avr picks
(FUN_130003e20, FUN_130002260) do not overlap the z80/avr functions chosen here (the in-flight
decompile list in `zerg-work\procs-body-w90\decomp` was checked too: z80 0x130003e20,
0x130004dd0, 0x1300050f0, 0x130006160; avr 0x130001b30, 0x130002130, 0x130002260, 0x130003190,
0x130003920, 0x130004af0 - none chosen).

| module | LPH[6] init | notifier (main table [0]) | chosen callee | role |
|---|---|---|---|---|
| m65 | FUN_130002200 | FUN_130002340 (F472) | **FUN_130001d50 @ 0x130001d50** | operand-output body (behind F635's thunk) |
| i51 | FUN_1300042f0 (F445) | FUN_130005150 | **FUN_1300048a0 @ 0x1300048a0** | ioport/device config reloader |
| mc8 | FUN_130002f50 | FUN_130003840 (F473) | **FUN_130005460 @ 0x130005460** | 6809/HCS08-family instruction decoder |
| z80 | FUN_130005770 (F412) | FUN_130006160 (F421) | **FUN_130005170 @ 0x130005170** | operand-output dispatcher |
| avr | FUN_130002d50 (F354) | FUN_130003920 (F427) | **FUN_130002290 @ 0x130002290** | segment line/annotation emitter |
| tricore | FUN_1300192d0 | FUN_13001a480 (F428) | **FUN_130017c70 @ 0x130017c70** | per-operand decode/classify for notify 0x3ef |

## m65 - FUN_130001d50 @ 0x130001d50

- Chain: LPH[6] FUN_130002200 -> main table 0x1300058b8 [0] notifier FUN_130002340 (F472), case
  0x13 calls `thunk_FUN_130001d50`. F635's documented "operand-line printer" FUN_130002030 **is
  that thunk**: w88's `fn_thunk_FUN_130001d50_130002030.c` resolves 0x130002030 to
  `thunk_FUN_130001d50`. This section documents the real body.
- Behavior (operand output; shape = ev_out_operand, inference): reads op type at op+1 and presets
  a reftype value - type 2 or 7 -> 0x2a9, type 4 -> 0xa1, else 0 (the same constant pair F738
  recorded for FUN_130001cb0). For type < 8:
  - type 0: jump-table dispatch returning `(e_magic + switchdata[idx]) & ~0xff`;
  - type 1: `out_name(outctx, &DAT_130004ef4, 0x21)` via vtable+0x30, returns 1;
  - types 3/6: fall through to the bad-optype message;
  - types 2/4/5/7 (default): if the flag dword at outctx+0xfc is non-zero, emit the symbol
    0x130000028 through +0x18. EA = op.value (+0x10); type 7 -> `map_code_ea(modules, value, *op)`,
    else `calc_dataseg(modules, *op, -1) * 0x10 + value`. Then vtable+0x70 (out_ea); if it returns
    0, vtable+0x10 (out_operand fallback). With the flag set, emit symbol 0x29 and return 1;
  - type 4: switch on the u16 register field at op+6: 1/2/7/8 -> out_operand, symbol 0x2c and
    name DAT_130004ef8 (reg 1 or 7) or DAT_130004efc; 5 -> symbol 0x130000028, out_operand,
    symbol 0x2c, name DAT_130004ef8, symbol 0x29; 6 -> symbol 0x130000028, out_operand,
    symbol 0x29, symbol 0x2c, name DAT_130004efc;
  - type 5: symbol 0x130000023 then out_operand.
- Bad-optype path: `FUN_130001820("out: %a: bad optype %d", ea, type)`; FUN_130001820 is a vararg
  wrapper for `callui(0x18, 2, fmt, va)` (w88 decompile) - a UI warning, not a trap.
- Offsets: op_t +0 segment, +1 type, +6 u16 register, +0x10 value; outctx vtable slots
  +0x10/+0x18/+0x30/+0x70; outctx +0xf0 current EA (`param_1[0x1e]`), +0xfc flag dword.
- Trap paths: **none** - no interr/swi in the body.
- Collision check: absent from the report. One evidence hit, a call site inside mc6812's notifier
  decompile (`procs-body-w18-decomp\dll_0x130003dd0_130003dd0.c`) - cross-DLL numeric collision,
  no section. Evidence: `procs-body-w92-decomp\dll_0x130001d50_130001d50_m65.dll.c`.

## i51 - FUN_1300048a0 @ 0x1300048a0

- Chain: LPH[6] FUN_1300042f0 (F445) -> notifier FUN_130005150. Called from case 4 (after
  `choose_ioport_device2(...,"i51.cfg",...)`), case 8 (options dialog, `local_78[0]=5`) and cases
  5/0x56 (after the netnode device string is restored). Its first argument is the ioport
  sub-object at module+0x80.
- Behavior: if the object's name is not "NONE": vtable+0x48 fills a 0x104-byte device-name
  buffer; resets obj[8]; if vtable+0x10 returns true the second argument (device index) is stored
  in the dword at obj+0x50; the old ioport record vector is destroyed (FUN_130005ec0 + qfree,
  zeroing obj[4] and obj[6]); `read_ioports(obj+4, obj+1, name, {&PTR_FUN_130009e28, obj})`
  repopulates it; when flags byte & 1 and count > 0, walks the records (stride 0x58) calling
  vtable+0x20(ea, name1, name2) for each.
- Offsets: obj = module+0x80; obj+0 vtable, +8 name ptr, +0x10 name len, +0x20 record vector
  data, +0x28 count, +0x30 capacity, +0x40 count reset, +0x50 flags dword; record stride 0x58:
  +0 ea, +8/+0x10 name1 ptr/len, +0x20/+0x28 name2 ptr/len; vtable slots +0x10/+0x20/+0x48.
- Trap paths: **none** - no interr/swi.
- Collision check: absent from the report. One evidence hit in `procs-body-w67-findings.md` line
  33 - tms32055's same-named extension-byte fetcher, a cross-DLL numeric collision, no i51
  section. Not in w88's scratch.
- Cross-module: z80 FUN_130005a80 (`dll_0x130005a80_130005a80_z80.dll.c`, decompiled here for
  comparison but not documented) is the same template with z80 constants. Evidence:
  `procs-body-w92-decomp\dll_0x1300048a0_1300048a0_i51.dll.c`.

## mc8 - FUN_130005460 @ 0x130005460

- Chain: LPH[6] FUN_130002f50 -> notifier FUN_130003840 (F473). Case 3 switches on the device
  index at module+0xe0: 1 -> FUN_130005b70, 2-4 -> FUN_130004c00, **5-10 -> FUN_130005460**
  (installed at `*(obj+0xbb8)`); any other index is the notifier's `interr(0x27cc)+swi(3)`. The
  chosen function is the instruction decoder for the 6809/6811/HCS08 group of the shared
  MC68xx module (inferred from the record fields it fills).
- Behavior: fetches the opcode with the import thunks insn_get_next_byte/insn_get_next_word
  (0x1300065cc/0x1300065d2), dispatches on the opcode high nibble through six byte tables
  (UNK_13000a0e8, a0f8, a108, a118, a128, a138), validates the decoded form against the device
  index, fills the insn operand fields and fetches extension bytes for multi-byte forms. Returns
  the instruction length (u16 insn+0x1a) or 0.
- Offsets: module +0xe0 device index; insn +0x18 itype (u16), +0x1a opcode/length (u16), +0x20
  operand-count byte, +0x29/+0x2a/+0x2c/+0x2d operand kind bytes, +0x2e u16, +0x30/+0x38 op
  values, +0x48, +0x51/+0x52/+0x54 flags, +0x56 u16, +0x58, +0x60, +0x79/+0x7a, +0x88; table
  bases listed above.
- Trap paths: **none** - no interr/swi in the body; every failure is `return 0`. The module's
  `interr(0x27cb)`/`interr(0x27cc)` traps live in the notifier.
- Collision check: absent from the report. Mentioned only as a handler pointer name in F450/w8
  (line 68) and `procs-body-w23-findings.md` line 112 ("named in F450") - no section, body never
  documented. Decompiled in w56 scratch only. Evidence:
  `procs-body-w92-decomp\dll_0x130005460_130005460_mc8.dll.c`.

## z80 - FUN_130005170 @ 0x130005170

- Chain: LPH[6] FUN_130005770 (F412) -> notifier FUN_130006160 (F421), case 0x13 calls
  `thunk_FUN_130005170`. This is the Z80 operand-output dispatcher (ev_out_operand, inferred).
- Behavior: returns early unless op flag byte (op+4) bit 0x8 is set. Switches on op type (op+1):
  - 1: register name via FUN_130004b90(u16 at op+6);
  - 2/7: when the CPU flags indicate the alternate bank (module+0xe0 & 0x3b non-zero and the
    byte at *(module+0x18)+4 has bit 0x40 clear), emit 0x28 or 0x5b; compute EA
    (`map_code_ea` for type 7, else
    `calc_dataseg*0x10 + value`). If EA equals the current EA and processor_t+0xb8 holds a name,
    print that name; otherwise call out_ea (+0x70); on failure: color on (+0x38, 0x12), out value
    (+0x60, width 0x10), color off (+0x40, 0x12) and `remember_problem(2, ea, 0)`; close with
    symbol 0x29/0x5d;
  - 3: register name with optional bank prefix symbols;
  - 4: emit 0xa0 if a processor flag, register name, optional offset expression
    (`is_off` + `get_offset_expression`);
  - 5: itype-specific (0x1b, 0x30, 0xe6, 0xe7, 0x41, 0x52, 0x60, 0x73, 0x83, 0x8b, 0x91) selecting
    name/value output;
  - 8: 3-char register name from table PTR_DAT_13000bcd0 (`qstrncpy(...,3)`, `qstrupr` when the
    uppercase flag is set), out_name(...,0x20);
  - default: `FUN_130002ce0("bad optype %x", type)`.
- Offsets: outctx `param_1[0x4d]` module, [0x4f] processor_t, [0x5a] database handle, [0x1e]
  current EA, [0x1f] itype (short); vtable slots
  +0x10/+0x18/+0x30/+0x38/+0x40/+0x60/+0x68/+0x70; op_t +1 type, +2 segment, +4 flags byte, +6 u16
  register, +0x10 value; module +0xe0 CPU flags byte; register table 0x13000bcd0.
- Trap paths: **none**. The "bad optype" path goes through FUN_130002ce0, decompiled here: a
  vararg wrapper for `callui(0x18, 2, fmt, va)` - UI warning only.
- Collision check: absent from the report; call-site-only in the w3 and w53 notifier decompiles.
  Not in w90's in-flight set. Evidence:
  `procs-body-w92-decomp\dll_0x130005170_130005170_z80.dll.c`.

## avr - FUN_130002290 @ 0x130002290

- Chain: LPH[6] FUN_130002d50 (F354) -> notifier FUN_130003920 (F427), case 0xe.
- Behavior: segment-line annotation. Skips special segments (`is_spec_segm(segm+0xb8)`); fetches
  the segment name and class as qstrings and compares the class with "CODE" and "DATA" (only the
  first strcmp result is used - the second result is discarded in the decompiled code, recorded
  as observed). Emits text through FUN_130002480, a one-line `vtable[+0x90]` dispatcher whose
  caller preloads name/base locals (the target consumes more than the one declared argument -
  decompiler prototype is incomplete, marked as inference): once with the segment name, once
  with the segment base formatted by `btoa64(buf, 0x88, segm+0x20, 0)`. Both qstrings are freed.
- Offsets: segm +0xb8 special-segment index, +0x20 segment base; qstring triples {ptr, len, cap};
  outctx dispatch through FUN_130002480 -> vtable+0x90.
- Trap paths: **none** - no interr/swi.
- Collision check: absent from the report; call-site-only in the w3 and w53 avr notifier
  decompiles. The numeric address is also tms320c1's LPH[6] (`procs-body-w9-findings.md` line 53)
  - cross-DLL numeric collision, no avr section. Not in w90's in-flight set. Evidence:
  `procs-body-w92-decomp\dll_0x130002290_130002290_avr.dll.c`.

## tricore - FUN_130017c70 @ 0x130017c70

- Chain: LPH[6] FUN_1300192d0 -> notifier FUN_13001a480 (F428), case 0x3ef:
  `FUN_130017c70(module, out, ea, operandIndex, callback, ctx)` with operandIndex <= 5.
- Behavior: initializes a local insn record (FUN_1300144d0) and decodes at the EA; looks up the
  instruction's descriptor flags (processor_t +0x68 base, +0x6c limit, +0x70 array stride 0x10,
  flags dword at entry+8); writes `out[0] = (maskTable[operandIndex] & flags) != 0` (mask table
  DAT_13001f6f0); reads the operand record at insn+0x28*index and switches on (type byte at
  record+1)-1 (0..8):
  - type 1: value from FUN_130017790 masked with `*(*(module+0x20)+0x10)`; out+0x18 = value;
    out+0x34 = size class >> 3 - 0x10 when record byte & 3, 8 when record byte & 0x3c, else
    0x20/0x40/0x80 for `get_dtype_size < 8 / < 0x10 / >= 0x10`;
  - types 2/7: out+8 = record qword at index*5+1;
  - type 4: value stored to out+8; when record byte & 0x26 == 0x20 a second record field is added;
  - types 5/9: out+8 = record qword at index*5;
  - anything else: return 0.
  Common tail: out+0x18 = 0 (except the type-1 path), out+0x34 = get_dtype_size(record byte).
- Offsets: insn operand array +0x28 stride 0x28 (type at +1, dtype byte at +0, fields at +0/+8);
  out record +0 bool, +8 EA, +0x18 value, +0x34 dtype size; module +0x10 processor_t, +0x20
  address handle; processor_t +0x68/+0x6c/+0x70 descriptor; mask table 0x13001f6f0.
- Trap paths: **none** - no interr/swi; invalid operand index or type returns 0.
- Collision check: absent from the report; call-site-only in the w2 and w54 notifier decompiles.
  Evidence: `procs-body-w92-decomp\dll_0x130017c70_130017c70_tricore.dll.c`.

## Cross-module notes

- m65 FUN_130001d50 and z80 FUN_130005170 are two ISA-specific implementations of the same
  operand-output interface: identical op_t field use (+1 type, +6 u16 register, +0x10 value) and
  the same "bad optype" warning through `callui(0x18, 2, ...)` (helpers FUN_130001820 /
  FUN_130002ce0 have identical bodies).
- The ioport/device config reloader template appears in i51 0x1300048a0 and z80 0x130005a80:
  same 0x104-byte device-name buffer, 0x58-byte record stride, vtable slots +0x10/+0x20/+0x48 and
  a {&handler_table, object} callback pair passed to read_ioports.
- m65's reftype constants (2/7 -> 0x2a9, 4 -> 0xa1) are the same mapping F738 recorded inside
  FUN_130001cb0, consistent with one out-operand source family in m65.

## Trap inventory

No `interr`/`swi` in any of the six chosen bodies: m65 0x130001d50, i51 0x1300048a0, mc8
0x130005460, z80 0x130005170, avr 0x130002290, tricore 0x130017c70. The only abnormal path in
them is the UI warning `callui(0x18, 2, ...)` for a bad operand type (m65, z80). Notifier traps
remain where already documented: mc8 `interr(0x27cb)` (case 2) and `interr(0x27cc)` (case 3
default), m65/i51/z80 `interr(0x2860)` in the processor-name loop.
