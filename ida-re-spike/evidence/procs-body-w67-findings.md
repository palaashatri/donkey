# procs-body-w67 findings - six deeper notifier callees (tms32055, i960, spc700, nec850, h8, m16c)

Worker: procs-body-w67 (swarm worker). Scope: init-chain bodies of **tms32055, i960, spc700,
nec850, h8, m16c** (all under `C:\Program Files\IDA Professional 9.3\procs\`). For each module one
callee of its notifier was chosen that no earlier wave documented; every chosen address was grepped
over the report and all `ida-re\evidence\*.md` first (all six: zero hits).

Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w67` (project `w67proj`; all
six DLLs imported with `-noanalysis`, then analysed once, and decompiled per address with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`). Decompiled output:
`zerg-work\procs-body-w67\decomp\dll_<addr>_<addr>_<dll>.c`; the parent notifiers are in the same
directory. Addresses are image-base-relative (PE base 0x130000000) and only comparable within one DLL.

- Shipping check: ALL SIX ship as DLLs - `tms32055.dll` (177,664 B; this is the C55x module, there
  is no `tms320c55.dll`), `i960.dll` (41,472), `spc700.dll` (38,912), `nec850.dll` (138,240; the
  V850 core), `h8.dll` (92,672), `m16c.dll` (148,992). Nothing in this scope is a non-DLL module.

## tms32055 (C55x) - chosen FUN_130003690 @ 0x130003690 (notifier case 10)

- Parent: notifier FUN_1300080f0 (LPH[6] init FUN_1300075b0). F651 documented the 0x108-byte module
  object, the `interr: setprc` trap and case 0x3b (FUN_130005220); F654 documented case 0x10
  (sreg assume printer FUN_130005e80). Case 10 calls `FUN_130003690(module, insn)`.
- Behavior: the C55x instruction decoder. It sets module byte `+0x104 = 0xff`, clears a 0x88-byte
  opcode buffer, seeds it with `get_byte(insn+0x10)` (count at index 0x20, cursor at 0x21), and reads
  one netnode altval from the module netnode (`+0x78`; index/tag not visible in the decompile).
  - altval == 0 (normal decode): `insn+0x18 = 0x10000` (sentinel), then walks the descriptor table
    `DAT_13000b4b0` (stride **0x108**: qword mask +0, qword value +8, byte length +0x10, u16 opcode
    id +0x12; terminated by a zero mask). A record matches when for every byte i of its length:
    `((value >> sh) & ((mask >> sh) ^ opbyte[i])) == 0`, `sh = (len-i)*8-8`. On a match it stores the
    opcode id at `+0x18`, the matched length at `+0x1a`, rebuilds the value big-endian, and runs up
    to 15 operand handlers `FUN_130004560(module, insn, record, value, i, &scratch)`.
  - no match (length or opcode id 0) and first byte `& 0xf8 == 0x88` (C55x prefix): fetches the
    extension bytes with `FUN_1300048a0(ea, &buf, 0)`, re-runs the same table through
    `FUN_130004380(module, insn, &DAT_13000b4b0, 0, &insn_copy, 8)`; if it matches and the length
    equals the fetched length it finalizes with `FUN_130003d10(insn)`, **caches** the length with
    `netnode_supset(netnode, ea+len, &len, 8)` and returns it.
  - altval != 0 (cached): re-decodes from `ea - altval` with the cached bytes, matches the same
    table, and on an equal length finalizes and sets `insn+0x1c |= 1`; else returns 0.
  - normal path also does `netnode_supdel(netnode, ea+len, 0x132)` (stale cache) and
    `FUN_130003d10(insn)`.
  - post-fixups on the byte after the instruction (`ea+len`): 0x98 (parallel form, when operand
    count `+0x1d` != 0) rewrites the last operand record; 0x99/0x9a set kind-specific operand
    fields; 0x9c/0x9d set aux bits 2/4 at `insn+0x1c`; `insn+0x1a` is then incremented.
  - returns 0 when `insn+0x18 == 0`, else `insn+0x1a` (length).
- Offsets: module `+0x78` netnode, `+0x104` byte; insn `+0x10` ea, `+0x18` opcode id (u16),
  `+0x1a` length (u16), `+0x1c` aux flags byte, `+0x1d` operand count; operand records at `+0x28`
  stride 0x28 (kind +1, u16 +6/+8/+10, qword +0x10, bytes +0x21/+0x23).
- Trap paths: none in this callee - no `interr`, no `swi`; every failure is `return 0` (only the
  stack cookie). The module's `interr: setprc` trap lives in the notifier (case 2).

## i960 - chosen FUN_130002230 @ 0x130002230 (notifier case 0x11)

- Parent: notifier FUN_1300031f0. F435/F462 documented the 0xad0-byte object; F534 documented case
  0xa (decoder FUN_130001060); F637 documented case 0x56 (device matcher FUN_130002f90, traps
  `interr(0x2860)`/`swi(3)` in the notifier). Case 0x11 calls `FUN_130002230(*param_3)`.
- Behavior: output-text emitter on the outctx object. It calls vtable `+0x120`, then
  `+0x128(this, 0)`; if outctx byte `+0x131` != 0 it emits `+0x18(this, 0x2c)`, `+0x58(this, 0x20)`
  and `+0x128(this, 1)`; if byte `+0x159` != 0 it repeats with `+0x128(this, 2)`; it ends with
  `+0x138(this)` and `+0x78(this, 0xffffffff)`. (Inferred: base text plus two optional operand
  fields gated by per-instruction flags, then a line terminator/flush.)
- Offsets: outctx vtable slots `+0x18`, `+0x58`, `+0x78`, `+0x120`, `+0x128`, `+0x138`; flag bytes
  `+0x131`, `+0x159`.
- Trap paths: none.

## spc700 - chosen FUN_130001810 @ 0x130001810 (notifier case 0xb)

- Parent: notifier FUN_130002ec0. F453 documented the 0xf0-byte object; F539 documented case 0xd
  (FUN_1300022c0); procs-body-w17 documented case 0x10 (sreg-change printer FUN_1300020d0). Case
  0xb calls `FUN_130001810(module, insn)` and maps non-zero to 1, else -1.
- Behavior: operand pass. `ph = module+0x10`; opcode id = u16 `insn+0x18`. Out of range
  (`< ph+0x68` or `>= ph+0x6c`) sets `module+0xe8 = 1`; else it reads the flags dword at entry+8 of
  the descriptor array `ph+0x70` (stride 0x10), stores `module+0xe8 = ~flags & 1`, and for flags
  bit 8/9 calls `FUN_1300015c0(module, insn, insn+0x28 / +0x50, 1)`, for bits 2/3 the same slots
  with 0, and for bit 0xe calls `remember_problem(6, ea, 0)`. It then looks up the first raw byte
  (`FUN_130001010(get_byte(ea))`) and calls `remember_problem(6, ea, 0)` again when the descriptor
  is `{0x40, 3}`. If `module+0xe8` != 0 it adds a problem span `add_cref(ea, ea+len, 0x15)`.
  Finally it splits sreg 9 ranges by instruction type: 0x2a -> `split_sreg_range(ea+1, 9, 0, 3, 0)`;
  0x65 -> same with value 1; 0x1f/0x40 -> target `insn+0x40` (return when 0) and value
  `get_sreg(ea, 9)`; all other types return 1 unchanged.
- Offsets: module `+0x10` ph, `+0xe8` flag; ph `+0x68`/`+0x6c`/`+0x70` descriptor bounds/array;
  insn `+0x10` ea, `+0x18` itype/opcode (u16), `+0x1a` length, `+0x28`/`+0x50` operand slots,
  `+0x40` target.
- Trap paths: none - no `interr`, no `swi`; it reports through `remember_problem`.

## nec850 (V850) - chosen FUN_130007390 @ 0x130007390 (notifier case 1000 / 0x3e8)

- Parent: notifier FUN_130009dc0. F435 documented the 0x110-byte object; F517 documented case 8
  (options/cfgopt FUN_13000b030); F629 documented case 0xa (width dispatcher FUN_130005050). Case
  1000 calls `FUN_130007390(module, param_3[1], param_3[3], param_3[4])` and stores the result
  through `*param_3`; param_3[1] is an EA, param_3[3] a lookup callback, param_3[4] its context.
- Behavior: operand-value resolver. It initializes a local insn record (`FUN_130001000`) and
  `decode_insn(insn, ea)`, returning -1 when the decode fails. It switches on itype (`insn+0x18`):
  - itype 0x34 or 0x35..0x43 (condition-code forms): calls `callback(&DAT_130017d14, ctx)` and reads
    the flags dword at record+8. Its bits 0/1/2/3 are combined per type (0x35 -> bit 3, 0x36 ->
    bit 0, 0x37 -> !bit 3, 0x38 -> bit 1, 0x3a -> bit 2 != bit 1, 0x3b/0x43 -> bit 1 == bit 2 with
    extra bit-0 checks, 0x3c -> !bit 2, 0x3d/0x3f -> !bit 3, 0x40 -> !bit 1, 0x41 -> (flags>>4)&1,
    0x42 -> !(bit 2 != bit 1)); on success it returns `insn+0x38` (branch target), else -1.
  - 0x1c: callback(&DAT_130017d14); flags & 0x40 -> the shared 0x70 path (key `0x130017d18`);
    if bit 7 of the low flags byte is set -> `callback(&DAT_130017d20)+8`.
  - 0x2b: returns `insn+0x38`. 0x2c: `FUN_1300077b0(module, &insn, cb, ctx) + insn+0x38`.
  - 0x2d: if operand kind (`insn+0x29`) == 1 returns `FUN_1300077b0(...)`, else `insn+0x38`.
  - 0x4e: `FUN_1300077b0(module, insn+0x78, cb, ctx)`. 0x4f: kind == 7 -> `insn+0x38`.
  - 0x52: `callback(&DAT_130017d28)+8`. 0x70: `callback(&DAT_130017d18)+8`.
  - 0x71: `callback(&DAT_130017d20)+8`. 0xce: `FUN_1300077b0(module, &insn, ...)`; if != 1 ->
    `insn+0x60`. Anything else: -1.
- Offsets: insn `+0x18` itype, `+0x29` operand kind, `+0x38` target, `+0x60`, operand slot
  `+0x78`; callback key strings at `0x130017d14`/`0x130017d18`/`0x130017d20`/`0x130017d28`;
  callback record flags dword at +8.
- Trap paths: none - no `interr`, no `swi`; errors are the -1 return. The module's
  `interr(0x2860)`/`swi(3)` path is the notifier's case 0x56 processor-name loop.

## h8 - chosen FUN_130009e60 @ 0x130009e60 (notifier case 0x3b)

- Parent: notifier FUN_13000dd40. F435/F462 documented the 0xe8-byte object; F519 documented case
  0xb (operand applier FUN_130009fd0); F543 case 0x10 (FUN_13000c860); F601/F604/F622/F573 more
  deeper callees. Case 0x3b calls `FUN_130009e60((ulonglong *)*param_3)` - a bounds object
  {start +0, end +8, flags dword +0x10, sentinel +0x18}.
- Behavior: stack-frame size analyzer. It returns 0 unless `bounds+0x18 == -1`. It initialises a
  local insn record (`FUN_1300095e0`) and walks instructions from `bounds+0` to `bounds+8` with
  `decode_insn`, advancing by the length at `insn+0x1a` and accumulating a size:
  - itype 0x41: `get_dtype_size(insn+0x2d)`;
  - itype 0x4e when `(insn+0x56 - 7) & 0xffdf == 0`: `get_dtype_size(insn+0x2d) * (char)insn+0x48`;
  - itype 0x36 stops the walk, recording `insn+0x29 == 1`, `(insn+0x2e - 7) & 0xffdf == 0`,
    `insn+0x51 == 1`, and `bVar1 = ((insn+0x56 - 6) & 0xffdf) == 0`;
  - any other itype stops the walk immediately.
  If the accumulated size is non-zero or bVar1 is set, it sets (bVar1) or clears bit 0x10 of the
  flags dword at `bounds+0x10` and calls `add_frame(bounds, 0, size & 0xffff, 0)`.
- Offsets: bounds `+0`/`+8` range, `+0x10` flags, `+0x18` sentinel; insn `+0x18` itype, `+0x1a`
  length, `+0x29` operand kind, `+0x2d` dtype id, `+0x2e` operand encoding, `+0x48` element count,
  `+0x51`, `+0x56` (the same h8 operand-record fields documented in F519).
- Trap paths: none - no `interr`, no `swi`.

## m16c - chosen FUN_13000f280 @ 0x13000f280 (notifier case 0x28)

- Parent: notifier FUN_130011050. F435/F471 documented the 0x218-byte object and the notifier;
  F519 documented case 0xb (FUN_13000e460); F534 case 0xd (FUN_13000fa60); F543 case 0xa
  (FUN_130005f60, `interr(0x2861)`); F604 documented the case 0x12/0x13 operand printers. Case
  0x28 calls `FUN_13000f280(*param_3, param_3[1])` (ea, insn) and maps the low byte to -1/1.
- Behavior: jump-table probe. Only when itype (`insn+0x18`) == 0x45 it calls
  `check_for_table_jump(ea, insn, &PTR_FUN_130015440, 3, 0, 0)` and returns its result; every other
  instruction returns 0 (the high RAX bytes are cleared).
- Offsets: insn `+0x18` itype; callback table `PTR_FUN_130015440` with 3 entries.
- Trap paths: none - no `interr`, no `swi`. The module's traps (`interr(0x285f)` in the
  subtarget switch, `interr(0x2860)`/`interr(0x2861)` elsewhere) are all in other paths.

## Summary

| module | parent notifier | chosen callee | case | role |
|---|---|---|---|---|
| tms32055 | FUN_1300080f0 | **FUN_130003690** | 10 | C55x instruction decoder (table match + cache + parallel fixups) |
| i960 | FUN_1300031f0 | **FUN_130002230** | 0x11 | outctx text emitter (2 optional operand fields) |
| spc700 | FUN_130002ec0 | **FUN_130001810** | 0xb | operand pass + sreg-9 range split |
| nec850 | FUN_130009dc0 | **FUN_130007390** | 1000 | operand-value resolver with lookup callback |
| h8 | FUN_13000dd40 | **FUN_130009e60** | 0x3b | stack-frame size analyzer |
| m16c | FUN_130011050 | **FUN_13000f280** | 0x28 | jump-table probe via check_for_table_jump |

All six are function entries in their DLLs, all six were collision-free (no occurrence of the
chosen address in the report or any earlier evidence file), and none of them contains an `interr` or
`swi` trap path - the traps seen in these modules live in the parent notifiers or in other callees.
