# procs-body-w32 findings - one level deeper in six processor modules

Worker: procs-body-w32. Scope: **avr, arm, mips, z80, riscv, ppc** under
`C:\Program Files\IDA Professional 9.3\procs\`, one callee per notifier that no earlier wave documented.
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w32\ghidra` (project `w32`, six
programs imported with `-noanalysis`, 8 GB heap), decompiled output under `...\decomp\<module>\`, logs
under `...\logs\`. All addresses are image-base-relative (PE base 0x130000000).

Method: each program fully analyzed on `-process`, then the notifier and the chosen callee decompiled
with DecompileSelected.java by address. Every chosen callee was checked against the report and against
every `procs-body-w*` evidence file and decompile directory (1,111-address avoid set) - each is new.
Recurring fact used below: in avr/riscv/z80 the op_t pointer passed to these callbacks has
`+0x10` ea, `+0x18` itype (u16), `+0x1a` instruction length (u16), operand slots at `+0x28/+0x50/+0x78/+0xa0`,
each operand with a type byte at slot+1, a u16 register at slot+6 and a qword value at slot+0x10.

## avr - FUN_130001b30 @ 0x130001b30

- Reached from: notify `FUN_130003920` case 0xb, `FUN_130001b30(proc, *param_3)` (the op_t just decoded).
- Behavior: per-instruction post-processing driven by the opcode descriptor table.
  - Looks up itype `op+0x18` in the table object at `proc+0x10` (range `+0x68`..`+0x6c`, records
    0x10 bytes at `+0x70`, flags dword at record+8); out-of-range opcodes get flags 0.
  - Sets `proc+0x15e = ~flags & 1`.
  - For flag bits 0x100/0x200/0x400 it calls `FUN_130001d30(proc, op, operand, forced, 1)` on the three
    operand slots (`+0x28/+0x50/+0x78`) with `forced = is_forced_operand(op+0x10, n)`; for bits 4/8/0x10 it
    calls the same helper with last argument 0 (second pass).
  - If `proc+0x15e` survives, it checks the preceding instruction at `op+0x10 - 1` (flags via
    `get_flags_ex(..,4)`, only when both 0x600 code bits are set), reads its opcode and classifies the
    0xfc00 mask: 0x1000 and 0xfc00 families -> mark, 0x9800 family -> bit 8 of the opcode. (The
    decompiler emits `get_wide_byte`, but the 0xfc00 mask implies a 16-bit read.) The mark is
    cleared when `segtype(op+0x10) == 1` (SEG_XTRN, an external segment).
  - When marked, it adds a code reference `add_cref(ea, ea + op+0x1a, 0x15)` (0x15 = branch target).
- Offsets: proc +0x10 descriptor table, +0x15e mark byte; op_t +0x10 ea, +0x18 itype, +0x1a length,
  +0x28/+0x50/+0x78 operands.
- Trap paths: none (no interr/swi); an unmarked instruction simply returns 1.

## arm - FUN_130008a50 @ 0x130008a50

- Reached from: notify `FUN_130024870` case 0x3ef (assembler event),
  `FUN_130008a50(proc, *param_3, param_3[1], param_3[2], .., param_3[4], param_3[5])`; the byte result is
  returned to the caller.
- Behavior: single-instruction decode/dispatch helper.
  - Only when `param_4 < 4`: constructs an op_t on the stack at `-0x1a8` with `FUN_130001c80` and calls
    `decode_insn(op, param_3)`.
  - On a successful decode it builds a printer context `{ &PTR_FUN_13005be58 at -0x1b8, param_6 at -0x1b0 }`
    and computes a thumb/segment predicate: true when `proc+0xd4 == 0`, otherwise
    `get_sreg(ea, 0x14)` must be neither 0 nor -1 (`v-1 < 0xfffffffffffffffe`).
  - Calls `FUN_130008b30(op, param_4, predicate, param_2, param_7, &ctx)` and returns its result.
- Offsets: proc +0xd4 mode flag; segment register 0x14; op_t at stack -0x1a8; context at -0x1b8/-0x1b0.
- Trap paths: none; `param_4 >= 4` or a failed decode returns 0.

## mips - FUN_130009110 @ 0x130009110

- Reached from: notify `FUN_13001e4c0` case 0x25 (`FUN_130009110(proc, local_1f8, ea, 0)`) and case 0x2d
  (`FUN_130009110(proc, local_1f8, *puVar5, 0)` after a decode at that ea).
- Behavior: find the instruction that ends exactly at a given ea by re-decoding backwards.
  - Requires flag bit 0x10000 at the ea (`get_flags_ex(ea,4) >> 0x10 & 1`), a `prev_not_tail(ea)`
    result != -1 whose flags also carry 0x600, then decodes it with `FUN_1300085c0(proc, out, prev, &len)`.
  - If `prev + len == ea` it returns the decoder's u16 result and stores `prev` in `*param_4`
    (when non-null).
  - If `prev + len < ea` it decodes once more at `prev + len` and accepts only if that instruction also
    ends exactly at `ea`, storing its start.
- Offsets: item flags word (bit 0x10000 tested, 0x600 code bits); `len` is the u16 the decoder writes
  into `local_28[0]`.
- Trap paths: none; on failure it zeroes the caller's byte at `param_2` and returns 0.

## z80 - FUN_130004770 @ 0x130004770

- Reached from: notify `FUN_130006160` event 1000 (0x3e8),
  `FUN_130004770(proc, param_3[1], param_3[3], param_3[4])`; the qword result is stored to `*param_3`.
- Behavior: decode one instruction and derive a target/stack value for call- and ret-like opcodes.
  - Builds an op_t with `FUN_130003d00` and calls `decode_insn`; a failed decode returns -1.
  - Switches on itype `op+0x18`:
    - 0x53/0x66/0x67: calls `FUN_130003eb0(proc, op+0x2e, ..)`; on success, if op2 type (`+0x51`) is 7
      returns op2 value (`+0x60`); if it is 3 and op2 register (`+0x56`) < 0x32, resolves the register
      through the 8-byte entry table at `*(*(proc+0x10)+0x38) + reg*8` and calls `FUN_130004670`.
    - 0x5c: calls `FUN_130004670(proc, "B", ..)`; unless it returns 1, returns op1 value (`+0x38`).
    - 0x74: calls `FUN_130003eb0`; failure returns -1, else falls into 0x75/0x76: calls
      `FUN_130004670(proc, "SP", ..)` and returns the 16-bit word read at the resulting address.
- Offsets: op_t +0x18 itype, +0x2e, +0x38, +0x51, +0x56, +0x60; proc +0x10 -> +0x38 register table.
- Trap paths: none; unknown opcodes keep the initial -1.

## riscv - FUN_13000d010 @ 0x13000d010

- Reached from: notify `FUN_1300136c0` case 0xb, `FUN_13000d010(proc, *param_3, &IMAGE_DOS_HEADER_130000000, param_4)`.
- Behavior: per-instruction analysis callback (the module's `ana` core).
  - itype/opcode `op+0x18` looked up in the `proc+0x10` descriptor table (same +0x68/+0x6c/+0x70,
    0x10-byte records, flags at record+8).
  - 0x3/0xa3: when `op+0x2e != 0`, `add_cref(ea, op+0x60, 0x11)` (call) and, if `func_does_return(target)`
    is false, `set_noret_insn(ea, 1)`.
  - 0x4/0x8d: `FUN_13000df30(proc, op)`.
  - default: for itype 0x79, length 4, ea > 0xb, a `FUN_13000d840(ea-0xc)` hit suppresses the automatic cref.
  - When the instruction is not suppressed, `add_cref(ea, ea + length, 0x15)`.
  - Then it applies descriptor flags to the four operands via `FUN_13000e480(proc, op, operand, second)`
    (bits 0x100/0x200/0x400/0x800 as second pass, 4/8/0x10/0x20 as first pass).
  - If `proc+0x1d4 & 4`, `FUN_130019eb0(proc, op, &ea_out)` can annotate the instruction end via
    `FUN_130014850`.
  - Auto-analysis hooks: with `getinf_flag(10,0x1000)` and auto state 0x28, a failed
    `recalc_spd_for_basic_block` calls `FUN_130011030`; with `getinf_flag(10,0x200)`, auto state 0x28,
    itype 0x13, `op+0x51 == 1`, and (`op+0x29 != 1` or `op+0x2e != 2`), it calls
    `FUN_1300101a0(proc, op, op+0x78, op+0x56, op+0x80)`.
- Offsets: proc +0x10 table, +0x1d4 flags; op_t +0x10, +0x18, +0x1a, +0x28/+0x50/+0x78/+0xa0 operands,
  +0x29, +0x2e, +0x51, +0x56, +0x60, +0x80.
- Trap paths: none in the body (no interr/swi).

## ppc - FUN_13001d0a0 @ 0x13001d0a0

- Reached from: notify `FUN_130024720` case 0x7dc,
  `FUN_13001d0a0(proc, *param_3, param_3[1])`; the caller returns `(result & 0xff) + 1`.
- Behavior: scans a type-record collection and returns whether any record has a special type.
  - `FUN_13001b4d0(proc, param_3[4])`; when it succeeds, 0xffffffff is appended to the 4-byte vector
    `param_2` (qvector_reserve growth, count at `param_2[1]`, capacity at `param_2[2]`).
  - Walks `param_3[1]` records, stride 0x50 (record type code int at +0, tinfo at +0x40):
    - with `getinf_flag(0x43,0x20)` set and record type 3 or 4 and `get_tinfo_property(tinfo,2) & 0x3f == 9`:
      `copy_tinfo_t(record_tinfo, &tmp)` with `tmp = 0x19`, then `clear_tinfo_t(&tmp)` and the function
      returns 1;
    - with `getinf_flag(3,4)` clear, when the tinfo property is 0xd or 0x1d and either `proc+0x120` is not
      5/6 or `get_tinfo_size(tinfo) > 0x20`, the record index is appended to the vector.
- Offsets: proc +0x120 mode dword; record +0 type code, +0x40 tinfo; vector element 4 bytes.
- Trap paths: none (no interr/swi).

## Cross-checks and summary

- Six new first-level notifier callees: avr 0xb `FUN_130001b30`, arm 0x3ef `FUN_130008a50`,
  mips 0x25 `FUN_130009110`, z80 event 1000 `FUN_130004770`, riscv 0xb `FUN_13000d010`,
  ppc 0x7dc `FUN_13001d0a0`. All absent from the report and from every earlier `procs-body-*`
  evidence file and decompile directory.
- Recurring op_t layout confirmed independently in avr/riscv/z80: +0x10 ea, +0x18 itype,
  +0x1a length, operands at +0x28/+0x50/+0x78/+0xa0 with type byte at slot+1, u16 register at slot+6,
  qword value at slot+0x10.
- Recurring opcode descriptor table (avr/riscv): object at proc+0x10, first opcode +0x68,
  end +0x6c, 0x10-byte records at +0x70, flags dword at record+8.
- No interr/swi in any of the six chosen bodies; failure outcomes are plain return values
  (0, -1, or false).
