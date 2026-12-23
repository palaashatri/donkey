# procs-body-w31 findings - one deeper notifier callee for h8, m16c, nds32, sh3, pdp11, 78k0

Worker: procs-body-w31. Scope: for each of **h8, m16c, nds32, sh3, pdp11, 78k0** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's notifier that no
earlier procs-body wave documented, with its behavior, offsets and trap paths. All addresses are
image-base-relative (PE base 0x130000000).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w31\proj` (project
`procs-w31`); the six DLLs imported with `-noanalysis`, analyzed once each, then decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java` (h8's header printer additionally
disassembled with a private `DumpListing.java`). Outputs are under `zerg-work\procs-body-w31\decomp\`,
logs under `...\logs\`. Notifier identities (LPH[6] init -> vtable[0]) come from F435/F441/F447/F458/
F468/F496/F505/F508/F509 and are not re-derived. Every chosen address was checked against the report
and all earlier `procs-body-w*-findings.md` in both `FUN_<addr>` and bare-hex forms (0 hits each);
two otherwise attractive candidates (nds32 0x13000b690, pdp11 0x130003640) were dropped because the
same numbers already appear as vtable entries in arc.dll and mc6816.dll - different DLLs, but
zero-collision addresses were preferred.

| module | notifier | notify case | chosen callee | role |
|---|---|---|---|---|
| h8 | FUN_13000dd40 | 99 (0x63) | **FUN_13000cae0** | signed value/offset line printer (`.assign` or `=` form) |
| m16c | FUN_130011050 | 0x11 | **FUN_1300101a0** | instruction-line renderer (operand separators + 3 operand slots) |
| nds32 | FUN_13000bad0 | 0x1b, 0x2b | **FUN_130007be0** | 16/32-bit instruction length probe |
| sh3 | FUN_130009040 | 0x51 | **FUN_130004880** | operand immediate-value evaluator |
| pdp11 | FUN_1300031c0 | 0xe | **FUN_130002db0** | `.PSECT`/`.ASECT` segment directive printer + overlay address annotation |
| 78k0 | FUN_1300043f0 | 0xd | **FUN_1300033c0** | name-and-address operand line printer |

## h8 - FUN_13000cae0 @ 0x13000cae0 (notify 99)

- Behavior: prints one signed value. It formats `|param_4|` with `btoa64(buf,0x88,|v|,0)` (auto base)
  and picks `'-'` or `' '` as the sign character from the sign of `param_4`. If the processor config
  flag `(*(byte *)(ph+4) & 1)` is set it emits the `.assign` form
  `FUN_13000d500(ctx,"%s\t:\t .assign %c%s",name,sign,digits)`; otherwise it prints the name through
  vtable+0x30 (or an empty string), pads with `' '` (vtable+0x20) up to `getinf(0x28)` columns, then
  emits `FUN_13000d500(ctx,"\t=\t %c%s",sign,digits)`.
- Offsets: module `+0x18` (ph); `ph+4` flag byte, bit 0 selects the `.assign` style; value record
  `+0x10` name pointer, `+0x18` name length (name printed only when non-zero); outctx vtable `+0x20`
  (char fill) and `+0x30` (out line).
- Trap paths: none - no `interr`/`swi`/`under_debugger` reference in the body.
- Uniqueness: 0 occurrences of 13000cae0 in the report or any earlier procs-body evidence file.
- Evidence: `decomp\h8\dll_0x13000cae0_13000cae0.c` (entry `dll_0x13000dd40_13000dd40.c`).
  Resolved constants: 0x130013960 = `"%s\t:\t .assign %c%s"`, 0x130013988 = `"\t=\t %c%s"`.

## m16c - FUN_1300101a0 @ 0x1300101a0 (notify 0x11)

- Behavior: the tail of the instruction-line renderer. It clears the byte at `ctx[0x4d]+0x215`,
  calls the base printer FUN_130010640, then - only when flag bit 0x100 is set in `u16@ctx+0xfe` and
  `byte@ctx+0x109 == 5` - checks whether the first operand is numeric (`is_numop(get_flags_ex(ea,0),
  opnum)`); if not, there are exactly two operands (`byte@ctx+0x131 == 2`) and the instruction's
  segment has type byte 0xc, it sets `byte@(ctx[0x4d]+0x215) = 1`. It then prints operand 0
  (vtable+0x128, index 0), and for each of the two following 0x28-stride slots at `+0x131` and
  `+0x159` prints "," + " " (vtable+0x18 / vtable+0x58, skipped when the slot byte is 0xa) before
  operand 1 / operand 2. It ends with vtable+0x138 and vtable+0x78(ctx,-1).
- Offsets: ctx `+0xfe` flags word, `+0x109/+0x131/+0x159` three consecutive 0x28-stride bytes,
  `+0xf0` (`ctx[0x1e]`, first argument of `get_flags_ex`), `+0x108` (`ctx[0x21]`, the opnum passed
  to `is_numop`), `+0x140` (`ctx[0x28]`, address passed to `getseg`), `+0x268` (`ctx[0x4d]`) buffer
  pointer whose `+0x215` byte is the printed prefix flag; segment type byte at `seg+0xb8`; outctx
  vtable `+0x18`, `+0x58`, `+0x78`, `+0x128`, `+0x138`.
- Trap paths: none in this function.
- Uniqueness: 0 occurrences of 1300101a0 in the report or any earlier procs-body evidence file.
- Evidence: `decomp\m16c\dll_0x1300101a0_1300101a0.c` (entry `dll_0x130011050_130011050.c`).

## nds32 - FUN_130007be0 @ 0x130007be0 (notify 0x1b and 0x2b)

- Behavior: instruction-length probe at a given EA. It requires `is_loaded(ea)` and
  `is_loaded(ea+1)`, reads `get_word(ea)` and returns 2 when the halfword is 0 or 0x92 (the NDS32
  32-bit marker). Otherwise, only when `(ea & 3) == 0` and `is_loaded(ea+3)`, it reads
  `get_dword(ea)` and returns 4 when that dword is 0 or 0x920092. All other cases return 0.
  notify 0x1b uses the result as an alignment length before re-checking the same 0x92/0x920092
  magic, notify 0x2b uses it as the instruction length.
- Offsets: none - pure EA/byte logic (alignment mask 3, magic halfword 0x92, magic dword 0x920092).
- Trap paths: none.
- Uniqueness: 0 occurrences of 130007be0 in the report or any earlier procs-body evidence file.
- Evidence: `decomp\nds32\dll_0x130007be0_130007be0.c` (entry `dll_0x13000bad0_13000bad0.c`).

## sh3 - FUN_130004880 @ 0x130004880 (notify 0x51)

- Behavior: immediate-value evaluator over the decoded instruction operand records (stride 0x28,
  at most 8 records; record `+0x29` type byte, `+0x2e` register short, instruction `+0x18` itype).
  It scans for either (a) type 3 with register 0xf and a byte in {1,2} at
  `param_2 + idx*0x28 + 0x48` (as decompiled) - then for
  itype 0xa1/0xa2 it returns a scaled value from a ushort field: `4*v+4` for 0xa1 and `0x40-4*v`
  for 0xa2 (v reads record+0x56, or record+0x2e when record+0x2d is non-zero); or (b) type 1 with
  register 0xf on operand 1 while itype is 1 or 0x5e - then it returns operand 0's 64-bit value
  field (`insn+0x30`) for type 5, or copies the first nine operand records (0x168 bytes) and calls
  FUN_130005520(module,&out,copy,op0.reg,0), returning the evaluated value; the result is negated
  when itype == 0x5e. No pattern found -> 0.
- Offsets: insn `+0x18` itype, operand base `+0x28`, stride 0x28, `+0x29` type, `+0x2d` flag,
  `+0x2e` register, `+0x30` operand value qword; local copy 0x168 bytes.
- Trap paths: none.
- Uniqueness: 0 occurrences of 130004880 in the report or any earlier procs-body evidence file.
- Evidence: `decomp\sh3\dll_0x130004880_130004880.c` (entry `dll_0x130009040_130009040.c`).

## pdp11 - FUN_130002db0 @ 0x130002db0 (notify 0xe)

- Behavior: segment-directive printer. For segment type byte 0xc it prints `.ASECT` via
  vtable+0x80; otherwise it prints `.PSECT %s` with `get_segm_name(seg,1)` and, when
  `seg+0x20 != 0`, also `" %s Overlay Segment %s, Region %s"` with the processor name (`ph+0x30`)
  and that qword split into low/high 16-bit decimal halves via `btoa64(...,10)`. After the
  line end (vtable+0x78, 0) it checks `getinf(0x2c)` bit 8: if set, and
  `ctx[2] - get_segm_base(seg)` is non-zero and differs from the overlay base `u16@(module+0x88)`
  (loaded in notify 5/0x56 from netnode altval 0xffffffffffffffff), and `seg+0x2c` bit 0 is set,
  it appends a tab (vtable+0x38, 0x1b), prints `ph+0x20`, `ph+0xa8`, and for non-.ASECT segments
  again `ph+0x20` plus `'+'`, then the hex delta (vtable+0x60), closes with vtable+0x40(0x1b)
  and vtable+0x78(0xffff).
- Offsets: seg `+0xb8` type byte, `+0x20` qword, `+0x2c` flags bit 0; module `+0x18` ph, `+0x88`
  overlay base u16; ctx `+0x10` (`ctx[2]`, subtracted from the segment base); outctx vtable
  `+0x30`, `+0x38`, `+0x40`, `+0x58`, `+0x60`, `+0x78`, `+0x80`.
- Trap paths: none - no `interr`/`swi`; it is a plain printer (the float-conversion sibling
  0x130003640 returns -1/0xfffffffd/0xfffffffe error codes instead of trapping).
- Uniqueness: 0 occurrences of 130002db0 in the report or any earlier procs-body evidence file.
- Evidence: `decomp\pdp11\dll_0x130002db0_130002db0.c` (entry `dll_0x1300031c0_1300031c0.c`).
  Resolved constants: `.ASECT`, `.PSECT %s`, ` %s Overlay Segment %s, Region %s`.

## 78k0 - FUN_1300033c0 @ 0x1300033c0 (notify 0xd)

- Behavior: name-and-address operand line printer. When `ph+0x28` (the current name pointer) is
  null it prints `"end of file"` through FUN_130003740 and returns; otherwise it starts a line
  (vtable+0x98), prints the name (vtable+0x30, color/attr 0x1b), builds an EA name with
  `get_ea_name(buf,getinf(0x10),3,0)`, pads with `' '` (vtable+0x58) until column 8 counted from
  `strlen(name)`, prints the generated name, ends the line (vtable+0x78, 0xffff) and frees the
  generated string.
- Offsets: module `+0x18` ph; `ph+0x28` name pointer; outctx vtable `+0x30`, `+0x58`, `+0x78`,
  `+0x98`; `getinf(0x10)` supplies the address to name.
- Trap paths: none.
- Uniqueness: 0 occurrences of 1300033c0 in the report or any earlier procs-body evidence file.
- Evidence: `decomp\78k0\dll_0x1300033c0_1300033c0.c` (entry `dll_0x1300043f0_1300043f0.c`).

## Summary

- Six modules, six previously undocumented direct notifier callees: h8 value printer
  (0x13000cae0), m16c line renderer (0x1300101a0), nds32 length probe (0x130007be0), sh3
  immediate evaluator (0x130004880), pdp11 segment printer (0x130002db0), 78k0 operand printer
  (0x1300033c0).
- All six are trap-free; the only error paths seen nearby are return-code based (pdp11 float
  conversion). Operand-record stride 0x28 with type at +1 and register at +6 is consistent across
  the nds32 and sh3 decoders documented here.
- h8 and pdp11 string constants were resolved from `.rdata`, so the printed forms are exact, not
  inferred from the decompiler.
