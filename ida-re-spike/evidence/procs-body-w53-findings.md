# procs-body-w53 findings - one deeper notifier callee for six processor modules

Worker: procs-body-w53. Private Ghidra 12.2 project under
`zerg-work/procs-body-w53/ghidra-project` (noanalysis PE imports of z80, arm, ppc,
mips, avr and pc/x86, all at image base 0x130000000). Each module's notifier
(vtable slot 0, already documented earlier) was decompiled, then ONE callee never
documented by an earlier wave was chosen and decompiled.

Collision check per chosen address against the report and every
`*-findings.md` in `ida-re/evidence`: 0 report hits, 0 findings hits, and no
earlier decompile file is named after it (the address occurs only as a call
site inside the already-captured notifier body, which is expected for a
first-level callee). Evidence decompiles: `ida-re/evidence/procs-body-w53-decomp/`.

## x86 / pc.dll - FUN_130060ad0 @ 0x130060ad0

- Reached from: notifier FUN_13005d060 (x86 main table slot 0) case 0x3ea, twice.
- Behavior: growable 8-byte-element vector append with aliasing safety.
  `param_1` is the vector `{qword *data @+0x00, qword count @+0x08, qword
  capacity @+0x10}`; `param_2` points at the qword to append. If `param_2`
  lies OUTSIDE `[data, data+capacity)` the value is stored directly; if it
  aliases the vector's own storage the qword is read first, then stored after
  a possible growth. Growth (`capacity < count+1`) goes through the qrealloc
  thunk 0x1300612b0; the new element is written at `data[count]` and count is
  incremented. The caller (0x3ea) passes the instruction's operand-EA vector
  (`param_3[0]`) and a resolved EA on the stack.
- Offsets: vector +0x00 data, +0x08 count, +0x10 capacity.
- Trap paths: none - no interr/swi and no failure return; an allocation
  failure is not checked.

## arm.dll - FUN_130010540 @ 0x130010540

- Reached from: notifier FUN_130024870 case 0xbc2.
- Behavior: packed-operand field decoder. It reads at most 0x12 bytes from the
  stream/netnode handle at `proc+0xb0` for the address `param_3` into a stack
  buffer (thunk 0x130055bb0), then parses it with a moving cursor: parse
  element (0x130055b98, returns 1 on success), read u16 (0x130055b92), read
  value (0x130055b9e). On success and a non-NULL output pointer it writes the
  u16 tag to `param_2[1]` (byte offset +8) and the value plus `param_3` to
  `*param_2` (the address is stored as a delta from the input EA).
- Offsets: input stream handle proc+0xb0; output struct +0x00 qword address,
  +0x08 u16 type/tag.
- Trap paths: none - no interr/swi; short read or parse failure just returns
  without writing the outputs.

## ppc.dll - FUN_13001fdc0 @ 0x13001fdc0

- Reached from: notifier FUN_130024720 case 0x7df.
- Behavior: operand materializer over the instruction's 0x50-byte operand
  records. It constructs an insn_t (0x130005e30) and decodes `param_2`
  (0x1300316fb), builds a u32 array from the u16 field at record+8 for
  `param_3[1]` records (qvector via 0x130031503 + memset 0x130032db4), then
  calls FUN_13001f3a0(proc, insn, array, count) for an index. If the index is
  >= 0 it assigns the qstring at `records + 0x40 + idx*0x50` (0x13003179d),
  reads the qword at `records + 0x10 + idx*0x50`, and - only when the insn
  itype (insn+0x18) is 0x119 or 0x11d - calls FUN_13001d960 with the qstring.
  Temporaries are freed (0x1300317a3, 0x130031551).
- Offsets: operand record size 0x50; +0x08 u16 id; +0x10 qword value;
  +0x40 qstring. insn itype at +0x18.
- Trap paths: no interr/swi in FUN_13001fdc0 or its helper FUN_13001f3a0.
  FUN_13001f3a0 is the trap-relevant piece: it returns 0xffffffff when no
  match and 0xfffffffe as a SOFT ERROR when an operand id outside
  {0xd..0x12, 1, 2} is present (branch forms 0xd/0xe compare the target at
  insn+0x38/0x88 against the resolved EA first). FUN_13001d960 bails out when
  the size field at `param_6+8` exceeds 0x1000.

## mips.dll - FUN_130018000 @ 0x130018000

- Reached from: notifier FUN_13001e4c0 case 0x3ef.
- Behavior: operand value/address calculator for operand index `param_4`
  (only 0..4 accepted; larger indices return silently). It decodes the
  instruction at `param_3` (insn ctor 0x1300014d0 + decode 0x13002bcbb),
  looks up module metadata from `proc+0x10` (range +0x68/+0x6c, 0x10-byte
  entries at +0x70, flags dword at entry+8) and writes a bool to `*param_2`
  = `(mask_table[param_4] & flags) != 0`. It then switches on the operand
  record type byte at `record + param_4*0x28` (type +0, register field +5,
  aux +4): type 1/3/4 resolve register names through FUN_130013a20; 2/7 take
  a base/imm; 3 combines two 5-bit register fields (reg1+reg2) masked with the
  address mask at `proc+0x20 -> +0x10`; 4 is base+reg masked; 5 is an
  immediate. The result is stored at `param_2+8`; if it is not -1 the type is
  classified by 0x13002bcb5 (1 byte, 2 word, else dword), the value read by
  0x13002bbef/bb2f/bb35 into `param_2+0x18`, and the class into
  `param_2+0x34`.
- Aux (trap path source): FUN_130013a20 resolves MIPS register names from
  `*(*(proc+0x10)+0x38) + idx*8`, skipping a leading `$`, limit idx < 0x41;
  for idx < 0x20 it calls the callback passed in from the notifier and
  returns `*(reg_obj+8)`.
- Trap paths: FUN_130013a20 -> FUN_13001aa80 -> callui(0x18 = msg) with
  "Bad register number passed to mips.getr: %d" (a user-visible message, not
  interr/swi). No trap in FUN_130018000 itself.
- Offsets: output +0x00 bool, +0x08 EA/value, +0x18 resolved value,
  +0x34 dtype; operand record 0x28 bytes; module metadata +0x68/+0x6c/+0x70.

## avr.dll - FUN_1300021a0 @ 0x1300021a0

- Reached from: notifier FUN_130003920 case 0xd.
- Behavior: output-line helper. It allocates a 0x10-byte temporary
  (0x13000536c), formats a short text into a qstring (alloc 0x13000536c-style
  qstring via 0x13000539c with one format argument), then calls
  FUN_130002480(op, 0xffff, &UNK_130008048, *(proc+0x18+0x28),
  *(proc+0x18+0x30), text). FUN_130002480 is a one-line wrapper that
  tail-calls op_t vtable slot +0x90 (the variadic output method). The qstring
  is freed with 0x130005360.
- Offsets: 0x10-byte format buffer; `proc+0x18` is the insn/op context and
  +0x28/+0x30 are the two values forwarded to the output method.
- Trap paths: none - no interr/swi; the allocation result is not checked.

## z80.dll - FUN_130004cc0 @ 0x130004cc0

- Reached from: notifier FUN_130006160 case 0xd.
- Behavior: op_t output formatter. `param_2` is op_t*. If the second-operand
  value `*(*(proc+0x18)+0x28)` is 0 it dispatches to op_t vtable slot +0xa8
  with two constant data pointers (0x13000bd04, the z80 condition-name /
  "bad optype %x" string area, and 0x13000bdb8 = "end of file") plus
  {param_3, param_4}. Otherwise: vtable +0x98() (output start), vtable
  +0x30(op, second operand, 0x1b) (out_value with format 0x1b), then formats
  a 0x10-byte text buffer through 0x1300072ae (alloc) / 0x1300072de and, when
  the formatted length is > 0: if byte `(*(proc+0x18)+4) & 1` is set it emits
  vtable +0x58(op,' ') and +0x30(op, *(proc+0x18)+0x30, 0); then emits
  +0x58(op,' ') and +0x30(op, formatted, 0). It finishes with vtable
  +0x78(op, 0xffff) and frees the buffer (0x13000729c).
- Offsets: `proc+0x18` context: +0x04 flag byte, +0x28 first value,
  +0x30 second value; op_t vtable slots 0x30, 0x58, 0x78, 0x98, 0xa8.
- Trap paths: none - no interr/swi; only vtable dispatch and qstring/libc
  calls.

## Cross-module note

Cases 0xd (avr, z80, and ppc's `_guard_check_icall(*param_3)` dispatch) and
0x3ef (mips here; arm/ppc/z80/x86 handlers were already covered or rejected
for collisions) are consistently "operand output/value" services: each ends
in op_t vtable dispatch or writes an operand value/type record. This extends
the F519/F601 observation that notify 0xb/0x13 are operand-rendering
conventions to the 0xd/0x3ef codes. No new interr/swi trap code was found in
this wave.
