# procs-body-w54 findings - one deeper notifier callee for six processor modules

Worker: procs-body-w54. Scope: mc68k, sparc, riscv, tms320c6, tricore (native DLLs) and
msp430 (script module) under `C:\Program Files\IDA Professional 9.3\procs\`. Private Ghidra 12.2
project: `zerg-work\procs-body-w54\ghidra-project` (five `-noanalysis` PE imports, all at image base
0x130000000), decompiled output in `zerg-work\procs-body-w54\decomp\` and copied to
`ida-re\evidence\procs-body-w54-decomp\`.

Method: each module's main-vtable slot 0 dispatcher was decompiled (its behavior is summarized in
the per-module "Reached from" line; for riscv the dispatcher FUN_1300136c0 is itself newly
identified here), then ONE callee never documented before was chosen and decompiled with
DecompileSelected.java by address. Collision check per chosen address against the report and every
earlier `*-findings.md` / evidence file: 0 hits, except that mc68k 0x1300086c0 and tricore
0x1300190b0 occur only as call sites inside the already-captured notifier bodies themselves, and
riscv 0x13000d9a0 occurs only as a call site in an ARM notifier body (a different module's address
space - same RVA, unrelated function). All addresses are image-base-relative.

## mc68k.dll - FUN_1300086c0 @ 0x1300086c0

- Reached from: notifier FUN_13000bae0 (main vtable [0]) case 0x3ef, which forwards
  `(proc, *param_3, param_3[1], *(uint*)(param_3+2), param_3[4], param_3[5])` and returns the low byte.
- Behavior: per-operand decode/classify for operand index `param_4` (only 0..4 accepted). Builds an
  insn_t (FUN_130004750), decodes `param_3` with decode_insn; on success it fetches the instruction's
  flag dword from module metadata (`proc+0x10`: range +0x68/+0x6c, 0x10-byte entries at +0x70, flags
  at entry+8) and writes `*(bool*)param_2 = ((&DAT_13000f6c0)[param_4] & flags) != 0` (the same
  mask-table shape as the MIPS operand calculator documented in procs-body-w53). The operand
  record (0x28 bytes) type byte at +1 (minus 1)
  selects: 0 -> FUN_1300090d0 with the u16 register field at record+6; 1/2/3/6 -> FUN_130008ba0
  (record base); 4 -> copies the decoded value `auStack_188[param_4*5]`; 5 or type >= 0xc -> bail
  with 0. It stores the operand EA at param_2+8 (default -1), the value at param_2+0x18 and
  `get_dtype_size(record+5)` at param_2+0x34, then returns 1.
- Offsets: metadata proc+0x10 -> +0x68 base, +0x6c limit, +0x70 entry array (0x10 stride, +8 flags);
  operand record stride 0x28, +1 type, +5 dtype/class, +6 u16 reg; output +0 bool, +8 EA,
  +0x18 value, +0x34 dtype; mask table 0x13000f6c0.
- Trap paths: none - no interr/swi; every failure (operand index >= 5, decode failure, bad type)
  just returns 0.

## sparc.dll - FUN_130004ee0 @ 0x130004ee0

- Reached from: notifier FUN_1300095b0 (main vtable [0]) case 0x24; the notifier returns 100 when
  this callee returns a positive value.
- Behavior: delay-slot / branch-target resolver working on a stack copy of the insn_t (the body
  copies the first ~0xe0 bytes of `*param_3` into a local buffer, then inspects the copy). For
  opcode/itype (short at +0x18) == 0xa3 it captures the u16 at +0x56 and `-field@0x30`, and decodes
  the delay-slot instruction at `((qword@0x18 >> 16) & 0xffff) + field@0x10`. For itype 0x65 with
  both operand type words (+0x2e and +0x7e) equal to 0xe: if the byte at +0x51 is 1 it returns the
  captured `-field@0x30` only when the u16 at +0x56 matches the one captured for the 0xa3 case, else
  0; if the byte at +0x51 is 5 and no 0xa3 capture happened (sentinel 0xffffffff) it returns
  `-field@0x58`. Everything else returns 0.
- Offsets in the insn_t copy: +0x10 target/base, +0x18 itype plus upper 16 bits used as a
  displacement, +0x2e/+0x7e operand types, +0x30, +0x51, +0x56, +0x58.
- Trap paths: none - no interr/swi.

## riscv.dll - FUN_13000d9a0 @ 0x13000d9a0

- Reached from: notifier FUN_1300136c0 (main vtable [0]) case 0x7d4 (a register-set query),
  `(proc, *param_3, *(uint*)(param_3+1))`.
- Behavior: rebuilds the instruction's register-list descriptor `param_2` (a 0x38-byte structure
  with two growable u32 vectors). If the requested class is 0x80, or a class 0xb0/0x100 fails
  FUN_13000ec80, it resets: kind 0, frees both vectors, and sets the total (+4) to vector1 count,
  or vector1+vector2 counts when kind is 2/4/6. Classes below 0x11 are replaced by `getinf(99)`
  (the processor subtype). For classes 0x70/0x40 it consults the subtype dword at proc+0x78:
  subtype 0 or 4 -> kind 1 with registers 10..0x11 (8 entries); subtypes 1/2/5/6/7 ->
  kind 6 with 10..0x11 plus 0x2a..0x31 (0x10 entries). For class 0xb0 it appends fixed groups:
  vector1 = 10..0x17, 8, 9, 0x12..0x17; vector2 = 0x2a..0x31, 0x28, 0x29, 0x32..0x37, then
  kind 2 and total = count2 + count1.
- Offsets: descriptor +0x00 kind, +0x04 total, +0x08/+0x10/+0x18 vector1 data/count/capacity,
  +0x20/+0x28/+0x30 vector2 data/count/capacity; proc+0x78 subtype dword.
- Trap paths: none - no interr/swi; unknown classes return 0.

## tms320c6.dll - FUN_130006b60 @ 0x130006b60

- Reached from: notifier FUN_1300071e0 (main vtable [0]) case 0xe, `(proc, param_3[1])` - the
  segment event.
- Behavior: segment-name sanitizer. If the segment's special flag byte (+0xb8) is clear it reads the
  segment name into a qstring; names ".bss", ".text" and ".data" are left untouched, every other
  name goes through `validate_name(&name, 6, 1)`. Afterwards (for every non-".bss" name) it calls
  FUN_130005b40(proc) and frees the qstring.
- Offsets: segment_t special flag at +0xb8; qstring {ptr +0, len +8, capacity +0x10}.
- Trap paths: none - no interr/swi; validate_name only renames.

## tricore.dll - FUN_1300190b0 @ 0x1300190b0

- Reached from: notifier FUN_13001a480 (main vtable [0]) case 0xd, `(proc, *param_3, param_3, param_4)`.
- Behavior: second-operand output helper. If the context value at `*(proc+0x18)+0x28` is 0 it prints
  "end of file" via FUN_1300186f0 and returns. Otherwise it dispatches through the op_t vtable:
  +0x98 output start, +0x30 out_value with format 0x1b on that context value, then resolves a name
  for `getinf(0x10)` with `get_ea_name(&qstring, ea, 3, 0)`; if the name is non-empty it emits space
  (+0x58), the second context value at `+0x30` (format 0), space again and the name, then finishes
  with +0x78(0xffff) and frees the qstring.
- Offsets: proc+0x18 context, +0x28 and +0x30 value slots; op_t vtable slots 0x30, 0x58, 0x78, 0x98;
  qstring {ptr, len, capacity} on the stack.
- Trap paths: none - no interr/swi (same op_t output shape as z80's FUN_130004cc0 in procs-body-w53).

## msp430 - procs\msp430.py (no msp430 DLL ships; source-level init chain)

- There is no `msp430.dll` in this install - the module is the Python script `procs\msp430.py`, so
  there is no native LPH/notifier to decompile and no image-base address to name. The init chain is
  readable in the script itself: `PROCESSOR_ENTRY()` (line 1419) returns `msp430_processor_t()`;
  `__init__` (line 1411) calls `processor_t.__init__`, then `init_instructions` (line 1350) and
  `init_registers` (line 1368).
- Behavior/offsets: class constants at lines 124-150 (`id = PLFM_MSP430`, `flag` with PR_SEGS /
  PRN_HEX / PR_RNAMESOK / PR_WORD_INS / PR_USE32 / PR_DEFSEG32, `cnbits = dnbits = 8`,
  `psnames = ['msp430']`, `codestart = '\x0B\x12'`). init_instructions numbers the `instruc` table
  and creates `itype_*` attributes plus `instruc_end` and `icode_return = itype_reti`.
  init_registers defines 16 real registers (PC, SP, SR, R3..R15) plus fake segment registers CS/DS,
  creates `ireg_*` constants, and sets `reg_first_sreg`/`reg_last_sreg` to CS/DS and
  `reg_code_sreg`/`reg_data_sreg` to CS/DS.
- One level deeper: `ev_ana_insn` (line 1319) is the decode entry - it rejects odd addresses
  (line 1324-1325), fetches the first word, treats a leading `00011` field as an operand extension
  word, then dispatches on the opcode bits to `decode_format_II` (000100), `decode_430x_pushm`
  (000101), `decode_jump` (001), `decode_430x_mova` (0000) or `decode_format_I`, finishes with
  `simplify(insn)` and returns `insn.itype != itype_null`.
- Trap paths: none - no interr/swi; illegal encodings just return 0 (odd EA, an extension word on a
  format that cannot take one, or a null itype). The module does not use set_module_data or its own
  netnode; it only imports ida_netnode for switch_info support.

## Cross-module note

The five native notifiers keep the shared shape of F414/F435 (event 0 -> hooks + `$ <name>` netnode,
1 -> teardown + clr_module_data, 5/0x56 -> option reload, 0x60 -> cvt64_node_supval_for_event).
The chosen callees land in five different services: operand decode/classify (mc68k), delay-slot
target resolution (sparc), register-list construction (riscv), segment-name sanitizing
(tms320c6) and second-operand output (tricore, an op_t vtable printer like z80's). No new
interr/swi trap code was found in any of them.
