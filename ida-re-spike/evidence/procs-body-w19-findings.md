# procs-body-w19 findings - six deeper notifier callees (m32r, m16c, nds32, h8, sh3, pdp11)

Worker: procs-body-w19. Scope: one previously undocumented callee of the notifier in each of
m32r, m16c, nds32, h8, sh3, pdp11 (all under `C:\Program Files\IDA Professional 9.3\procs\`).
Each callee was checked against every earlier procs-body evidence file: 0 prior hits for all six.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w19\project` (w19); DLLs
imported with `-noanalysis`, functions decompiled with `DecompileSelected.java` by address.
Copies of the notifier and callee decompilations: `procs-body-w19-decomp\<module>\`.

| module | notifier (from report) | new callee | notify case | role |
|---|---|---|---|---|
| m32r | FUN_130003d00 | **FUN_1300011a0** | 10 | instruction decoder / operand filler |
| m16c | FUN_130011050 | **FUN_13000e460** | 0xb | operand applier |
| nds32 | FUN_13000bad0 | **FUN_130005990** | 0xb | operand applier + branch/call fixups |
| h8 | FUN_13000dd40 | **FUN_130009fd0** | 0xb | operand applier |
| sh3 | FUN_130009040 | **FUN_130004c90** | 0xb | operand applier + reference fixups |
| pdp11 | FUN_1300031c0 | **FUN_1300019c0** | 0xb | operand applier |

## m32r - FUN_1300011a0 @ 0x1300011a0 (notify 10)

- Called as `FUN_1300011a0(module, insn)`; it is the m32r instruction decoder that fills the
  `insn_t` from the opcode words (also recurses into itself for a 0x7000 prefix word).
- Reads the first halfword (`func_0x000130004ef4`); if >0x7fff and `(insn+0x10 & 3) != 0` it is
  masked to 15 bits. The 0xd0xx extended format reads a second halfword and indexes the u16 table
  at **0x1300080a0** with `((w2 & 0xf0) | (w2 >> 12))`, writing opcode `+0x18` and operand slots
  `+0x29/+0x2e/+0x2d/+0x51/+0x55/+0x56`; if the entry has bit 0x400 it also fills `+0x79/+0x7d/+0x7e`.
- The 0x5000 family maps bits 5-7 to opcodes 0x4b/0x48/0x45 and stores the immediate at `+0x58`.
  When `module+0xec == 1` a register/immediate path emits opcodes 0x6a/0x6b.
- Regular path: `FUN_130001910(module, word)` descriptor lookup; class from
  `func_0x000130001840(desc)` is 0x10 or 0x20. Class 0x10 scans 8 (opcode, next-word) pairs at
  **0x1300082a2** and remaps 0x19->0x5a, 0x6e->0x6c, 0x6c->0x6d. Operand descriptor words at
  desc `+0xc/+0x10/+0x14` are applied by `FUN_130001a60` into `insn+0x28/+0x50/+0x78`.
- Opcode switch: 9/0xe/0x11/0x14/0x21 set `insn+0x20` bit 0x10 or 0x20; 0x1d/0x4c remap to
  0x3c/0x3b when `insn+0x70` is 1/3 and `+0x56 == 0xf`, picked by `module+0xe8` bit 0; 0x35 first
  swaps the `+0x28..+0x48` and `+0x50..+0x70` blocks then remaps `+0x56` (0->0x10, 1->0x11,
  2->0x12, 3->0x13, 6->0x14, 7->0x1a, else 0xffff); 0x5d..0x69 set `+0x79=1, +0x7e=0x17, +0x7d=2`.
- Tail: for class 0x10 and aligned ea it probes the next word. Negative word: -0x1000 ->
  `+0x1a += 2`, `+0x20 |= 1`; 0x7000 -> recursive decode, `+0x20 |= 2`; otherwise decode at that
  address and `+0x20 |= 4` when the decoded field is 2.
- **Trap:** descriptor class neither 0x10 nor 0x20 -> `interr(0x27dc)` then `swi(3)`
  (debugger attached: straight to `swi(3)`).
- Offsets: module `+0x10` (ph), `+0xe8` (options), `+0xec` (mode/arg count); insn `+0x10, +0x18,
  +0x1a, +0x20, +0x28/+0x50/+0x78, +0x29, +0x2d, +0x2e, +0x51, +0x55, +0x56, +0x58, +0x70,
  +0x79, +0x7d, +0x7e`. Stack cookie `FUN_130005120`.

## m16c - FUN_13000e460 @ 0x13000e460 (notify 0xb)

- Called as `FUN_13000e460(module, insn)`; standard operand applier. Descriptor entry from
  `get_ph()+0x68/0x6c/0x70` (stride 0x10, field +8) keyed by `insn+0x18`.
- Stores `~bit0` of the entry in `module+0x214`. If `(insn+0x1e & 0x100) == 0`: bits 8/9/10 add
  operands at `+0x28/+0x50/+0x78`, bits 4/8/0x10 remove them, all through `FUN_13000e690`.
  If `insn+0x1e` bit 0x100 is set: only bit 8 adds to `+0x50` and bit 4 removes from `+0x50`.
- Entry bit 0xe -> `func_0x00013001261c(6, insn+0x10, 0)`. If `module+0x214 != 0` ->
  `func_0x0001300125e6(ea, ea+len, 0x15)` (problem span over the instruction).
- If `func(10,0x1000)` and `func() == 0x28`: with the flag set `FUN_13000f440(module, insn)`;
  otherwise `func_0x00013001263a(ea)`. No interr trap in this callee.

## nds32 - FUN_130005990 @ 0x130005990 (notify 0xb)

- Called as `FUN_130005990(module, insn)`; the largest of the six (~650 decompiled lines), an
  operand applier plus NDS32 branch/call fixups.
- **Deviation:** the per-instruction descriptor table is read through globals
  **0x1300201b8** (base), **0x1300201bc** (limit) and **0x1300201c0** (entries) instead of
  `get_ph()+0x68/0x6c/0x70` as in the other five modules. Entry stride 0x10, field +8;
  `uStack_540 = entry & 1`; bits 8/9/10 and 4/8 apply operands at `+0x28/+0x50/+0x78`
  via `FUN_130006ba0`.
- Opcode-keyed fixups follow: opcode 0x5d with operand kind 5/2 corrects register use
  (`func_0x000130014265/4277`); 0x1df / 0x72 / 0x47 resolve a name with `FUN_1300137f0`, compare
  the computed target with the stored netnode supval (tags 0x22/0x23/0x364) and rewrite it with
  `FUN_13000c970` when they differ; 0x61 builds a 0x28-byte struct at insn `+0x80..` and runs
  `FUN_13000e770` then a name lookup that may rewrite the operand.
- Netnode `module+0x78`; reads/writes supval tags 0x22, 0x23, 0x364, 0x41; `module+0xa8` u16
  (0x1f default, saved via `FUN_13000c930` in case 4), `module+0xb0` (altval -3 -> sreg 0x23).
- End: if entry bit0 == 0 -> `func_0x000130014289(ea, ea+len, 0x15)` (problem span).
  No interr trap in this callee; stack cookie `FUN_130014520`.

## h8 - FUN_130009fd0 @ 0x130009fd0 (notify 0xb)

- Called as `FUN_130009fd0(module, insn)`; standard operand applier. Descriptor entry from
  `get_ph()+0x68/0x6c/0x70`; reads the three operand bytes with
  `func_0x00013000f06e(insn+0x10, 0/1/2)`; stores `~bit0` in `module+0xe5`.
- Bits 8/9/10 add operands at `+0x28/+0x50/+0x78` and bits 4/8/0x10 remove them via
  `FUN_13000ab10(module, insn, slot, operand_byte, add)`.
- Special case: `module+0xe0` bit 8, opcode `+0x18 == 0x32`, `+0x51 == 1`, `+0x56` in
  {0x2f,0x30} -> `FUN_13000a5a0(module, &val, insn, insn+0x28)` then
  `func_0x00013000f0f8(ea, +0x56, val, ((char)result+1)*2, 0)`.
- `func_0x00013000f03e(ea) == 1` clears `+0xe5`; while set -> `func_0x00013000f08c(ea, ea+len, 0x15)`
  (problem span). If `func(10,0x1000)` and `func() == 0x28`: flag clear ->
  `func_0x00013000f0f2(ea)`, else `FUN_13000c4b0(module, insn)`. No interr trap in this callee.

## sh3 - FUN_130004c90 @ 0x130004c90 (notify 0xb)

- Called as `FUN_130004c90(module, insn)`; operand applier plus reference fixups.
  Descriptor entry from `get_ph()+0x68/0x6c/0x70`; three operand bytes read from `insn[2]`
  (ea) with `func_0x00013000a51a(ea, 0/1/2)`; `module+0xc60 = ~bit0` (dword).
- Clears netnode supval (`module+0xf8`, ea, tag **0x143**) with `func_0x00013000a4c0`, then
  applies `FUN_130003ac0` to `+0x28` (insn+5 qwords), `+0x50` (+10) and `+0x78` (+0xf) for
  bits 8/9/10 (add) and 4/8/0x10 (remove).
- If `func_0x00013000a4d8(ea) == 1` -> `+0xc60 = 0`. While `+0xc60 != 0`: copies the 0xe0-byte
  insn to the stack and re-decodes it at the instruction ea with
  `func_0x00013000a574(copy, ea)`; when the copy's opcode has 0x8000 set the target is either
  `(insn[0]*0x10 + *(insn+0x38))` masked by `*(*(module+0x20)+0x10)` (when `copy+0x29 == 7`) or
  `func_0x00013000a4c6(func_0x00013000a4ba(module+0xf8, ..., 0x143))`; an
  unresolvable target (`func_0x00013000a538 == 0`) clears `+0xc60`.
- If `func(10,0x1000)` and `func() == 0x28`: while the flag is set `FUN_130007610(module, insn)`
  runs and `func_0x00013000a59e(ea)` is called if the flag got cleared.
- Relocation block for opcode `+0x18` in {0x23, <0x25 with mask 0x1000000a00, 0x9d}: copies the
  insn, `FUN_130005520(module, &out, copy, u16(+0x2e))`; on success target = `out[0]` (plus 4 for
  opcode 9/0xb) masked by `*(*(module+0x20)+0x10)`; if `func_0x00013000a4f0(target)` the target is
  saved with `func_0x00013000a478(module+0xf8, ea, ..., 0x143)` and a cref added with
  `func_0x00013000a53e(ea, target, 0x13)` for opcode 0x23/9 else `0x11`; failure clears the supval.
- Opcode 1/0x5e when `+0x118 == +0x114`: a special insn at `+0xa0` matched as opcode 0xa0 with
  byte `+0x51 == 1` and word `+0x56` equal to the operand -> `func_0x00013000a592(ea, 0, 0x82 or 0x182, -1)`.
- End: while `+0xc60 != 0` -> `func_0x00013000a53e(ea, ea+len, 0x15)` (problem span).
  No interr trap in this callee; stack cookie `FUN_13000a830`.

## pdp11 - FUN_1300019c0 @ 0x1300019c0 (notify 0xb)

- Called as `FUN_1300019c0(module, insn)`; standard operand applier. Two operand bytes read from
  `insn+0x10` with `func_0x000130003b0f(ea, 0/1)`; descriptor entry from `get_ph()+0x68/0x6c/0x70`;
  `module+0x8c = ~bit0` (or 1 when the opcode is outside the table).
- Bits 8/9 add operands at `+0x28/+0x50` via `FUN_130001b70`, bits 4/8 remove them; entry bit
  0xe -> `func_0x000130003b5d(6, insn+0x10, 0)`.
- Special opcode 0x49 (PDP-11 SOB) with operand value `+0x30 == 0xfe`:
  `func_0x000130003b15(ea, 0, 2, -1)` then the instruction is still marked as a problem
  (`func_0x000130003b39(ea, end, 0x15)` with end = ea+len+2).
- Otherwise: flag clear -> return 1; opcode 0x49 with `+0x30 == 0xe8` -> return 1 without a
  problem; `+0x29 == 5` and `+0x48 != 0` -> end += 2; `+0x51 == 5` and `+0x70 != 0` -> end += 2;
  then `func_0x000130003b39(ea, end, 0x15)` marks the problem span.
- Offsets: module `+0x8c`; insn `+0x10, +0x18, +0x29, +0x30, +0x48, +0x51, +0x70`. No interr trap
  in this callee; stack cookie `FUN_130003d30`.
