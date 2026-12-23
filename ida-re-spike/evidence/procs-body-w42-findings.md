# procs-body-w42 findings - one deeper notifier callee for arm, mips, z80, ppc, avr, 78k0

Worker: procs-body-w42. Scope: for each of six processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`, one callee of the LPH[6] notifier that no earlier
wave documented, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w42\ghidra` (project
`w42`), six DLLs imported with `-noanalysis`, analyzed, then decompiled with
`DecompileSelected.java` by address (8 GB heap). All addresses are image-base-relative
(PE base 0x130000000). Each chosen callee was grep-checked against the report and every
`*.md` under `ida-re\evidence`: zero occurrences. Direct local helpers needed to resolve a
behavior or trap were decompiled as well.

| module | notifier (earlier F entry) | notify case | chosen callee | shape |
|---|---|---|---|---|
| arm | FUN_130024870 (F438/F514) | 0x3f0 | **FUN_1300092f0** | register-name resolver + range-guarded table lookup, interr 0x27c3 |
| mips | FUN_13001e4c0 (F391/w3) | 0xb | **FUN_130011de0** | operand applier / analysis pass, interr 0x27bb via helper |
| z80 | FUN_130006160 (F412/w3) | 0xe | **FUN_130004e20** | segment-name line emitter |
| ppc | FUN_130024720 (F395/w3) | 0xc | **FUN_130020cc0** | processor/ABI/register summary printer |
| avr | FUN_130003920 (F416/w3) | 0x13 | **FUN_130002640** | operand emitter, swi(3) via helper on bad phrase |
| 78k0 | FUN_1300043f0 (F458/F496) | 0x5e | **FUN_1300051e0** | "Processor specific" modmerge handler registration |

## arm.dll - FUN_1300092f0 @ 0x1300092f0 (notify 0x3f0)

- Parent call: `FUN_1300092f0(proc, *param_3, param_3[1], param_3[2])`, result returned as
  `(ret & 0xff) * 2 - 1`.
- Behavior: computes an ABI-variant flag - true when `getinf_flag(3,4)` is set, else true when
  `(getinf(3) & 0x1006) == 0x1002` - and calls the register-name parser
  `FUN_130008da0(name, 1, flags_out, abi_flag)` (helper, also new). If the parser returns -1 the
  resolver returns 0. Otherwise the returned index `i` is used as `*param_2 = (&PTR_DAT_13005b210)[i]`
  and the function returns 1 - i.e. it maps an assembly register name to a register-descriptor
  pointer and a class-flags dword.
- Parser detail (FUN_130008da0): accepts `R0..R15`, `W0..W15` plus aliases `WS`/`WZ`/`WR`/`WL`/`WF`,
  `D0`/`D1`, `SP`/`FP`/`LR`/`PC`, VFP/NEON `S`/`D`/`Q` registers, and named system registers matched
  case-insensitively against `(&PTR_DAT_13005b210)[0x10..0x2c]` (skipping 0x14..0x16) and
  `PTR_DAT_13005b5f8..0x13005b610` (3 entries).
- Offsets: flags out (`*param_3`) is 0 for plain core names, high-word class tags 0x20 for W-names
  and 0x40 for X/VFP names, `0x400000 | ((n & 1) << 6)` for even/odd VFP D halves, 0x200000 for the
  0x10..0x2c name table and 0x10000 for the 3-entry table. Descriptor table at 0x13005b210.
- Trap paths: when the parser index is >= 0xc3 and no debugger is present it calls
  `interr(0x27c3)` (line 36); under a debugger the fallback is `swi(3)` and an indirect call. The
  parser's own bounds cap the index at 0xc2 in every branch traced, so this is a defensive table-bound
  assertion. Stack cookie `DAT_130078d00` is checked by `__security_check_cookie`.
- Evidence: `decomp\arm\dll_0x1300092f0_1300092f0_arm.dll.c`,
  `...\dll_0x130008da0_130008da0_arm.dll.c`, parent `...\dll_0x130024870_130024870_arm.dll.c`.

## mips.dll - FUN_130011de0 @ 0x130011de0 (notify 0xb)

- Parent call: `FUN_130011de0(proc, *param_3, &IMAGE_DOS_HEADER_130000000, param_4)`.
- Behavior: the MIPS operand applier/analysis pass.
  1. Reads `ph = *(proc+0x10)` and `opcode = *(u16*)(insn+0x18)`; the per-opcode descriptor flags
     dword is `0` outside `[ph+0x68, ph+0x6c)`, else `*(ph+0x70) + 8 + (opcode-ph+0x68)*0x10`.
  2. Adds a relative code xref `add_cref(ea, ea + *(u16*)(insn+0x1a), 0x15)` when the 16-byte
     signature matcher `FUN_130016060(ea)` matches, or when descriptor bit 0 is clear and none of the
     suppressors applies (segtype==1, `FUN_130011900`, opcode 0xca with `insn+0x21 & 4`, or opcode
     0x74 with op1 type 1/reg 0x19 and a matching signature at `ea-0xc`).
     `FUN_130016060` (helper, new) compares 4 dwords against `DAT_130034918` then `DAT_130034928`
     (0xFF wildcard; at byte 3 a pattern `$` also accepts input `4`) and returns 1 on a full match.
  3. Special opcodes 0xcc/0x346/0xcd/0x1ef/0x87/0x1f/0x21: op1 type 1 and op1 register 0x1c ->
     `FUN_1300101f0`; opcode 0xcc with bit 4 of `insn+0x21` -> `FUN_130011160`.
  4. Auto-analysis under `getinf_flag(10,...)` and auto_state 0x28/200: function lookup,
     `recalc_spd_for_basic_block` -> `FUN_13001a6c0`; switch-info rebuild for opcodes 0x74/0x223
     (`switch_info_t` initialized with flags 0x800000, a count field 2, -1 sentinels; `delete_switch_table`
     -> `FUN_1300191d0(0x28,...)`: -1 -> `del_switch_info`, 1 -> `set_switch_info` +
     `create_switch_table`); opcodes 0x222/0x72/0x205/0x343/0x344 (field 0x56, flag 1) and
     0x74/0x206/0x223 (field 0x2e, flag 0) -> `FUN_130013a80` when no switch exists.
  5. Opcode 0x77 (unless bit 0xb): sets the comment `"%s (%s cache)"` built from `DAT_130034c64` or
     `PTR_s_Index_Invalidate_130034b70[field>>2]` via `set_cmt`.
  6. Operand loop: descriptor bits 0x100..0x1000 -> operands 0..4 in mode 1, bits 4..0x40 ->
     operands 0..4 in mode 0; each is `is_forced_operand(ea,n)` then
     `FUN_130013e90(proc, insn, &op[n], forced, mode)`.
  7. `$`-offset / stack-var handling: opcodes 0x1f/0x21 (op2 type 1, field 0x40, op3 type 5) and
     0x83/0x84/0x7e (op1 type 4, field 0x40) -> `op_offset(ea, n, 0x82, -1)` (after `prev_not_tail`
     when it created a tail) or `clr_op_type`; opcodes 0x1e..0x21 in auto_state 0x28 ->
     `insn_create_stkvar` + `op_stkvar(ea,2)`.
  8. `proc+0x158 == 1` and auto_state 200: 12-byte pattern table `DAT_130034ac0` (3 dwords, 0xFF
     wildcard, `$`/`4` special) -> on a full match `FUN_13000fb60(CONCAT22(word(ea), word(ea+8)))`
     -> `FUN_13001d1f0(...,1)` -> `set_name(ea, name, 0x1800)` and `set_op_type` on `ea`/`ea+4`.
  9. Returns 1.
- Offsets: proc +0x10 ph, +0x20 API handle (mask +0x10), +0x98 `$ mips` netnode, +0x104, +0x158,
  +0x260; insn +0x10 ea, +0x18 opcode, +0x1a imm16, +0x1c/+0x21 flag bytes, +0x28/+0x50/+0x78/+0xa0/+0xc8
  operands (0x28 stride), +0x29 op1 type, +0x2e op1 register, +0x51 op2 type, +0x56 op2 field,
  +0x79 op3 type; ph +0x68/+0x6c/+0x70 opcode descriptor.
- Trap paths: none in FUN_130011de0 itself. Its per-operand helper `FUN_130013e90` traps in case 5
  (operand class 5) when its last argument is 0: `interr(0x27bb)` (line 156), or `swi(3)` under a
  debugger. FUN_130011de0 passes 0 for the low descriptor-bit group (bits 4..0x40), so a low-group
  descriptor entry selecting operand class 5 reaches that trap. Stack cookie `DAT_130052180`.
- Evidence: `decomp\mips\dll_0x130011de0_130011de0_mips.dll.c`,
  `...\dll_0x130013e90_130013e90_mips.dll.c`, `...\dll_0x130016060_130016060_mips.dll.c`,
  parent `...\dll_0x13001e4c0_13001e4c0_mips.dll.c`.

## z80.dll - FUN_130004e20 @ 0x130004e20 (notify 0xe)

- Parent call: `FUN_130004e20(proc, *param_3, param_3[1], param_4)`; param_3 is the segment handle.
- Behavior: segment-name line emitter. It fetches `get_segm_name(&vec, segm, 0)` into a 3-qword
  qvector {ptr, count, cap}, then reads the module sub-object flags u16 at `*(proc+0x18)+4`:
  - bit 10 (0x400): `validate_name(vec,6,1)`; `segtype(ea) == 2` selects `CODE` else `DATA`;
    flushes through vtable +0x90.
  - bit 9 (0x200) clear and bit 7 (sign) set: `validate_name`; prints `segment '%s'` through
    vtable +0xa8 with selector 4 and the format arguments; flushes.
  - bit 9 set: if the name is `.text`/`.data`/`.bss` it frees the name and prints nothing; otherwise
    `validate_name` and a bare flush.
  - tail: when `getinf(0x2c)` bit 8 is set and `ea - get_segm_base(segm)` is non-zero, formats the
    delta with `btoa64(buf, 0x88, delta, 0)` and flushes it as a second line.
- Offsets: proc +0x18 sub-object, u16 flags at +4 (bit 7, bit 9, bit 10); object param_2: vtable at
  +0, current EA at +0x10; vtable slots +0x90 (flush) and +0xa8 (printf-style, selector 4); segment
  handle used by `get_segm_name`/`get_segm_base`; `getinf(0x2c)` bit 8.
- Trap paths: none - no `interr`/`swi` in the body, and the two vtable thunks it calls
  (`FUN_130004c90` -> vtable+0x90, `FUN_130004c60` -> vtable+0xa8) are trap-free. Stack cookie
  `DAT_1300100c0`.
- Evidence: `decomp\z80\dll_0x130004e20_130004e20_z80.dll.c`,
  `...\dll_0x130004c60_130004c60_z80.dll.c`, parent `...\dll_0x130006160_130006160_z80.dll.c`.

## ppc.dll - FUN_130020cc0 @ 0x130020cc0 (notify 0xc)

- Parent call: `FUN_130020cc0(proc, *param_3)`.
- Behavior: processor summary printer on the instruction/output object.
  - vtable +0x168(obj, 7, 0, 0); if `proc+0x1b8 != -1` prints
    `MMIO Base        : 0x%0*a` with the field width `*(int*)(*(proc+0x20)+0x18) * 2`.
  - SIMD selection from `proc+0x1cc & 0xf`: 0 `AltiVec`, 1 `SPE`, 2 `VMX128`, 3 `Paired Singles`,
    4 `LSP` (other values print nothing).
  - `Processor Profile: Server` when bit 0x20 of the byte at `proc+0x1cc` is set, else `Embedded`.
  - `get_abi_name` > 0 -> `ABI              : %s`.
  - vtable +0x160(obj); when the module sub-object u16 at `*(proc+0x18)+4` equals 1, dumps the
    register-alias table: `*(proc+0x180)` records of 0x58 bytes at `*(proc+0x178)`, record fields
    +0 value, +8 name pointer, +0x10 name length; each is formatted as `.set %s, %I64d` into a
    0x400-byte line buffer, flushed through vtable +0x80 every 4 entries and at the end, then
    vtable +0x98(obj).
  - If `proc+0x120` is in 1..9, is set in the mask 0x316, and `proc+0x1a8 != -1`: resolves
    `get_name_expr(getinf(0x13), 0, ea)` (fallback `btoa64`) and flushes via `FUN_130020bb0`
    (vtable +0x90).
- Offsets: proc +0x18 sub-object (u16 +4), +0x20 (address width dword at +0x18), +0x120 subtarget,
  +0x178 register records, +0x180 count, +0x1a8 expression EA, +0x1b8 MMIO base, +0x1cc options
  (low nibble SIMD, bit 0x20 profile). Object vtable +0x80/+0x98/+0x160/+0x168.
- Trap paths: none - no `interr`/`swi` in the body; the helpers `FUN_130020b80`/`FUN_130020bb0` are
  vtable thunks (+0xa8 with selector 4, +0x90). Stack cookie `DAT_130067140`.
- Evidence: `decomp\ppc\dll_0x130020cc0_130020cc0_ppc.dll.c`,
  `...\dll_0x130020b80_130020b80_ppc.dll.c`, `...\dll_0x130020bb0_130020bb0_ppc.dll.c`,
  parent `...\dll_0x130024720_130024720_ppc.dll.c`.

## avr.dll - FUN_130002640 @ 0x130002640 (notify 0x13)

- Parent call: `thunk_FUN_130002640(*param_3, param_3[1])`, result returned as
  `(ret & 0xff) * 2 - 1`.
- Behavior: operand emitter switching on the operand-record type byte at `op[1]`:
  - 0: returns 0 (nothing emitted).
  - 1: `FUN_1300029e0(insn, op)`.
  - 2: data operand: `calc_dataseg(insn+0x1c, op[0], -1)`, then
    vtable+0x70(insn, op, value + dseg*0x10, value); on failure `FUN_1300024b0(insn, value)`.
  - 3/4: phrase emitter `FUN_1300028d0(insn, *(u16*)(op+6), 0x5a4d + switchdata[type], table)`;
    type 4 additionally vtable+0x10(insn, op, 0xc2).
  - 5: immediate: opcode at `insn+0xf8` in {0x52,0x26,0x27,0x51} -> `FUN_1300035d0(table)` and
    vtable+0x30(insn, name, 0x21) when non-empty; otherwise if `op[0x20]` and
    `(insn+0x2d0 & 0xf000000) == 0x5000000` and `!is_invsign(insn+0xf0, insn+0x2d0, 1)` ->
    vtable+0x18(insn, 0x2d) then vtable+0x10(insn, op, 0x10).
  - 7: memory operand: vtable+0x70(insn, op, `insn+0xe0`*0x10 + op+0x10); on failure
    `FUN_1300024b0`.
  - 8: `FUN_130003610(table)`; when the result has count > 1 -> vtable+0x30(insn, entry+8, 0x21),
    else `FUN_1300024b0`.
  - 6 or >=9: error `out: %a: bad optype %d` via `FUN_130002070(..., insn+0xf0, optype, table)`
    (a `callui(0x18, 2, ...)` thunk).
- Offsets: insn vtable at +0, +0xe0 (multiplier), +0xf0, +0xf8 (opcode), +0x268 (table), +0x2d0
  (flags); operand record +0 operand number, +1 type, +6 u16 phrase number, +0x10 value, +0x20 flag.
- Trap paths: no `interr`/`swi` in FUN_130002640 itself, but cases 3/4 call `FUN_1300028d0`, whose
  default branch prints `%a: bad phrase number` and then executes `swi(3)` unconditionally (no
  `interr`) - reachable when the phrase number at `op+6` is outside 0..8. The bad-optype path is a
  UI message, not a trap.
- Evidence: `decomp\avr\dll_0x130002640_130002640_avr.dll.c`,
  `...\dll_0x1300028d0_1300028d0_avr.dll.c`, `...\dll_0x130002070_130002070_avr.dll.c`,
  parent `...\dll_0x130003920_130003920_avr.dll.c`.

## 78k0.dll - FUN_1300051e0 @ 0x1300051e0 (notify 0x5e)

- Parent call: `FUN_1300051e0(*param_3)`.
- Behavior: registers the module's standard merge handlers for the "Processor specific" family.
  It builds the qstring `Processor specific` (0x12 bytes, reserve 0x13, NUL-terminated), copies it
  into a second vector with `qalloc_or_throw` + `memcpy`, and fills a descriptor:
  name vector at local_40, then -1, 2, 3 (local_20/local_1c/local_18). A per-thread once guard
  (`DAT_13000a164`) is then initialized: `FUN_130005650` takes the SRW lock `DAT_13000a170`, sets the
  guard to -1 and records the TLS epoch `DAT_13000a108`, waiting on the condition variable
  `DAT_13000a168` while another thread initializes; the first thread also registers
  `atexit(LAB_130006720)` and `_Init_thread_footer`. Finally
  `create_std_modmerge_handlers(&descriptor, DAT_13000a140, &PTR_PTR_13000a090, 0, 0)` and the
  temporary vector is freed.
- Offsets: descriptor fields local_20 = -1, local_1c = 2, local_18 = 3; TLS guard `DAT_13000a164`,
  SRW lock `DAT_13000a170`, condition variable `DAT_13000a168`, TLS epoch `DAT_13000a108`, handler
  table `DAT_13000a140`, pointer table `PTR_PTR_13000a090`.
- Trap paths: none - no `interr`/`swi` in the body or in the once helper `FUN_130005650`; the only
  fault is `qalloc_or_throw` on OOM.
- Evidence: `decomp\78k0\dll_0x1300051e0_1300051e0_78k0.dll.c`,
  `...\dll_0x130005650_130005650_78k0.dll.c`, parent `...\dll_0x1300043f0_1300043f0_78k0.dll.c`.

## Summary

- Six modules, six previously undocumented notifier callees (arm 0x3f0, mips 0xb, z80 0xe,
  ppc 0xc, avr 0x13, 78k0 0x5e), each verified absent from the report and all earlier evidence.
- Trap inventory: arm `interr(0x27c3)` (defensive register-index bound, `swi(3)` fallback); mips
  `interr(0x27bb)` reachable through the operand helper for low-group operand class 5; avr
  unconditional `swi(3)` in the phrase helper after `bad phrase number`. z80, ppc and 78k0 are
  trap-free.
- Recurring shape at this depth: a printer/emitter that reads a processor-state field and emits
  through the instruction object's vtable (z80 +0x90/+0xa8, ppc +0x80/+0x98/+0xa8, avr +0x30/+0x70),
  plus two non-printer paths - the MIPS operand/analysis pass and the 78k0 modmerge registration.
