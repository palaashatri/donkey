# procs-body-w33 findings - one fresh deeper callee for sparc, hppa, s390, xtensa, tricore, ppc

Worker: procs-body-w33. Scope: second-level callees of the notifiers already documented for
sparc, hppa, s390, xtensa, tricore and ppc (F414/F428/F468/F523/F539/F549 and the w20/w26/w29
wave). Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w33\ghidra`
(procs-body-w33), decompiled output under `...\decomp\<module>\`. All addresses are
image-base-relative (PE base 0x130000000).

Method: the six DLLs were imported with -noanalysis, analyzed, then `DecompileSelected.java` by
address. Each chosen callee is a direct call in the notifier's own switch (case number quoted
below from my decompilation of that notifier). Every chosen address was grep-checked against the
report and every `*.md` under `ida-re\evidence`: zero hits before this file.

## SPARC - FUN_1300075e0 @ 0x1300075e0 (notifier FUN_1300095b0, case 0xb)

- Behavior: instruction post-processing. Reads the opcode feature dword from the module
  descriptor table (`ph = module+0x10`; entries 0x10 bytes, features at `+8+(opcode-ph+0x68)*0x10`)
  and derives the "hidden" byte at module+0x12c (`= ~bit0`).
- Memory-ordering comments: for itype 0x52 it appends a suffix per bit of the qword at insn+0x30 -
  bit 0 `#LoadLoad`, 1 `#StoreLoad`, 2 `#LoadStore`, 3 `#StoreStore`, 4 `#Lookaside`, 5 `#MemIssue`,
  6 `#Sync` - into a 127-qword stack buffer, then `set_cmt(ea, buffer, 0)`. Itypes 0x5d/0x5e take a
  comment from the 6-entry string table at 0x13000cc98 indexed by insn+0x58.
- Switch tables: itype 0x9e fills a 0x38-byte switch_info (flags 0x800000 first dword), calls
  `get_switch_info`, `FUN_1300067e0(0x28,...)` and `check_for_table_jump(..., &PTR_FUN_13000ce50, 1)`,
  then `set_switch_info` + `create_switch_table`. Itype 0xa3 is a peephole: the dwords 0x40000002
  at ea-4 / 0x40000003 at ea-8 trigger `FUN_130006810`.
- Operand pass: `FUN_1300059d0(module, insn, &opN, forced, mode)` for op1..op3 (records at
  insn+0x28/+0x50/+0x78), driven by descriptor bits 8..10 (mode 1) and 4..5 (mode 0).
- Stack: when `getinf_flag(10,0x1000)` and `get_auto_state()==0x28`, itypes 1/0x65/0x87/0xad/0xaf
  adjust the SP delta (decode_prev_insn + `FUN_130004790(insn, delta)`); when
  `getinf_flag(10,0x200)` itype 1 creates a stack variable (insn_create_stkvar on op2, then
  `op_stkvar(ea,1)`). Returns 1.
- Offsets: module+0x10 ph, +0x12c hidden; insn ea +0x10, itype +0x18, size +0x1a, flags +0x1c,
  aux +0x20, op records +0x28/+0x50/+0x78, fields +0x29/+0x2e, +0x51/+0x56, +0x79/+0x7e, +0x30,
  +0x58.
- Trap path: when the memory-ordering comment buffer overflows (`puVar13 >= local_39`), it calls
  `interr(0x208)` and then `swi(3)`; under a debugger the `swi(3)` is taken directly. Only trap in
  this batch.
- Evidence: `decomp\sparc\dll_0x1300075e0_1300075e0.c`,
  `decomp\sparc\dll_0x1300095b0_1300095b0.c`.

## HPPA - FUN_130003cb0 @ 0x130003cb0 (notifier FUN_130008070, case 0xb)

- Behavior: operand post-processing for the five HPPA operand records. If `segtype(ea)==1` (code)
  it returns 1 immediately. Otherwise the descriptor feature dword sets module+0xb0 (hidden =
  `~bit0`) and `FUN_130004da0(module, insn, &opN, forced, mode)` runs for op1..op5 (records at
  insn+0x28..+0xc8) on feature bits 8..0xc (mode 1) and bits 0..6 (mode 0); feature bit 0 clears
  hidden.
- Extra hidden checks on `get_dword(ea)`: if bit 1 is set and `FUN_130004990` succeeds but
  `FUN_130004ad0(ea) != 1`, hidden is cleared; and when `get_flags_ex` bit 0x10 is set and ea>3,
  `FUN_130004360(ea-4)` can clear it too. When hidden survives, `add_cref(ea, ea+size, 0x15)`.
- SP delta: `getinf_flag(10,0x1000)` + auto_state 0x28: itype 0x37 (op2 type 0x1e), 0x39 (first word
  mask 0xfc000000 == 0x4c000000) and 99 (0x6c000000) compute a delta handed to
  `FUN_130003670(insn, delta)`; otherwise `recalc_spd(ea)`.
- Name recovery for itype 0x8c: with ea>7 and flags bit 0xb clear, the two preceding dwords
  0x20200801 / 0xe420e008 identify a special sequence; it decodes the previous instruction and when
  that mirrors (itype 0x8c, op2 type 0x16, value >= 0) `FUN_130007ec0(module, value)` yields a name
  string: `append_cmt(ea, name, 0)`, and when flags bit 0xc is set and `(flags & 0xc000) != 0x4000`
  also `set_name(ea-8, name, 0x1101)`.
- Offsets: module+0x10 ph, +0xb0 hidden; insn ea +0x10, itype +0x18, size +0x1a, op records
  +0x28..+0xc8, fields +0x2e/+0x56, +0x38, +0x58, +0x60.
- Trap path: none (no interr/swi in this callee).
- Evidence: `decomp\hppa\dll_0x130003cb0_130003cb0.c`,
  `decomp\hppa\dll_0x130008070_130008070.c`.

## S390 - FUN_130002ce0 @ 0x130002ce0 (notifier FUN_1300043e0, case 0x37)

- Behavior: fixed-pattern reference extractor over a 14-byte instruction window. `param_1` is a
  pair `{start, end}`; `param_2` is the qword output, initialized to -1. It only proceeds when
  `end-start == 0xe`, then matches all 14 bytes against the mask table `&DAT_130011ff0` and value
  table `&DAT_130011fe0` (`(mask[i] & byte) == value[i]`).
- On a full match it reads the dword at start+2, computes an index with `FUN_130001000(dword, 0x20)`
  and returns the qword at `start + index*2` through `*param_2`, returning 1. Any length mismatch,
  byte mismatch or the no-match fall-through returns 0 with `*param_2` left at -1.
- Offsets: param_1[0] start, param_1[1] end; instruction field dword +2; table stride 2 bytes;
  output sentinel -1.
- Trap path: none.
- Evidence: `decomp\s390\dll_0x130002ce0_130002ce0.c`,
  `decomp\s390\dll_0x1300043e0_1300043e0.c`.

## Xtensa - FUN_130005a20 @ 0x130005a20 (notifier FUN_1300076f0, case 0x3b)

- Behavior: function-frame detector. `param_2` is a caller record `{start, end, flag word, ...}`.
  It walks instructions from `*param_2` to `param_2[1]`, decoding each into a local insn; a zero
  size field stops the scan.
- Patterns tracked: prologue itype 0x42 with op1 type 1 - depending on module+0x250 (config index
  1 expects field 7, index 2 expects 0xf) plus a matching operand type/value, it marks the frame
  "windowed" (two booleans); itypes 3/4 with matching registers and a negative displacement
  accumulate into the SP-adjust total; itype 0x2b with op2 type 5 records a size candidate; itype
  0x68 calls `FUN_130003c60` and adopts its first output as the candidate when it resolves.
- When a candidate size is positive and the adjust total is non-zero (or windowed), it sets
  0x110 in `param_2[2]` (or clears it when not windowed) and returns
  `add_frame(param_2, size + adjust, 0, 0)`; otherwise it returns 0.
- Offsets: param_2[0] start, [1] end, [2] flags (0x110 frame bit); module+0x250 config index;
  per-instruction size at insn+0x1a is the scan step.
- Trap path: none.
- Evidence: `decomp\xtensa\dll_0x130005a20_130005a20.c`,
  `decomp\xtensa\dll_0x1300076f0_1300076f0.c`.

## TriCore - FUN_130015000 @ 0x130015000 (notifier FUN_13001a480, case 0xb)

- Behavior: instruction post-pass. Descriptor features set module+0x16a (`~bit0`) and
  `FUN_130015820` is applied to the five operand records (param_2+5/10/0xf/0x14/0x19 = insn
  +0x28/+0x50/+0x78/+0xa0/+0xc8), with feature bit 2 passed for op1 only; when hidden,
  `add_cref(ea, ea+size)`.
- Stack: with `getinf_flag(10,0x200)` and auto_state 0x28, itype 5 (op3 type 5 at +0x79, op2 type
  1 at +0x51, op2 value 0x1a at +0x56) creates a stack variable (`insn_create_stkvar` on op3 with
  the qword at insn+0x80, then `op_stkvar(ea,2)`); other encodings walk backwards with
  decode_prev_insn looking for the mirrored 0x6b/0x6c instruction.
- SP delta: for itypes 5/0x58/0xb4 it takes the displacement from op fields (sign-extended to int
  only when `ph+0x18 != 8`, negated for 0xb4) and calls `add_auto_stkpnt` when non-zero. Then
  `FUN_1300173b0` runs the operand output for slots 0 and 1.
- Switch tables: itype 0x48 fills a 0x38-byte switch_info, `FUN_130017370(0x28,...)`,
  `check_for_table_jump(..., &PTR_FUN_13001fb30, 2)`, then set_switch_info + create_switch_table.
- Segment mapping: itypes 0x20/0x48/0xcf with module+0x158 bit 0 and op1 type 1 resolve a mapping
  via `FUN_130015be0`, then `use_mapping`/`is_mapped` and `add_cref(ea, mapping, 0x10 or 0x12)`.
- Offsets: module+0x10 ph, +0x158 option bit, +0x16a hidden; insn ea param_2[2], size +0x1a,
  itype param_2[3], fields +0x21, +0x29/+0x2e, +0x51/+0x56, +0x79; ph+0x18 pointer size,
  ph+0x68/0x6c/0x70 descriptor table.
- Trap path: none.
- Evidence: `decomp\tricore\dll_0x130015000_130015000.c`,
  `decomp\tricore\dll_0x13001a480_13001a480.c`.

## PPC - FUN_13001c370 @ 0x13001c370 (notifier FUN_130024720, case 0xb)

- Behavior: full instruction post-pass with six operand records (param_2+5..+0x19 = insn
  +0x28..+0xf0). The descriptor feature dword drives `FUN_13000e9f0` per operand (bits 8..0xd with
  mode 1, bits 4..0x40 and the sign bit with mode 0).
- Branch/noret: for itype 0xd/0x140 with op target type 7 it masks the target with the EA mask at
  `*(*(module+0x20)+0x10)`, maps it (`use_mapping`), calls `insn_add_cref`, then `func_does_return`;
  when the target does not return it clears the hidden flag and `set_noret_insn(ea)`.
- Jump tables: for itype 0x140 with insn+0x1c bit 9 it calls the target resolver FUN_130018ff0
  (documented by w20). On success it checks netnode supval tag 0x41 key 1 and marks range
  0x14/0x1e when absent. On failure it collects targets with `FUN_13002e670(...,0x119,...)`,
  dedupes them into a qvector, and for each mapped target > 0x20 adds cref 0x11, calls
  FUN_13001f8f0 and FUN_130018bd0, and when the "table" flag is set auto-applies the type and
  stores the target in netnode tag 0x341; with no mapped target it deletes tag 0x141.
- Then `FUN_130012f70`, and the SP pass: `recalc_spd_for_basic_block` -> FUN_13001f710; with
  `getinf_flag(10,0x200)` and auto_state 0x28 it walks operand type bytes +0x29/+0x51/+0x79/+0xa1/
  +0xc9/+0xf1 (kind 4, op type 1) calling FUN_130013540. Returns 1.
- Offsets: module+0x10 ph, +0x20 -> +0x10 EA mask, +0x78 netnode; insn ea param_2[2], itype +0x18,
  size +0x1a, flags +0x1c, operand type bytes as above, value fields +0x2e/+0x56/..., +0x30,
  +0x38.
- Trap path: none in this callee (the notifier's own interr(0x2860) / interr(0x280c) sit above it).
- Evidence: `decomp\ppc\dll_0x13001c370_13001c370.c`,
  `decomp\ppc\dll_0x130024720_130024720.c`.

## Cross-checks

- Uniqueness: the six chosen addresses (0x1300075e0, 0x130003cb0, 0x130002ce0, 0x130005a20,
  0x130015000, 0x13001c370) have zero occurrences in the report and in every `*.md` file under
  `ida-re\evidence` before this file. Module-local name collisions in other DLLs were checked and
  avoided where they existed.
- The six notifiers match their earlier documentation: SPARC FUN_1300095b0, HPPA FUN_130008070,
  S390 FUN_1300043e0, Xtensa FUN_1300076f0, TriCore FUN_13001a480, PPC FUN_130024720.
- Recurring idiom seen in four of six (SPARC, HPPA, TriCore, PPC): the descriptor-table feature
  dword (`ph+0x68/0x6c/0x70`, 0x10-byte entries) drives a per-operand callback over the fixed
  operand records, plus a "hidden" byte that gates the `add_cref(ea, ea+size, 0x15)` fall-through
  cref.
- Trap paths in this batch: only SPARC's interr(0x208)/swi(3) on the memory-ordering comment
  overflow; the other five callees contain no interr/swi.
