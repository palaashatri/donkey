# procs-body-w16 - deeper callees for st7, st20, st9, unsp, xa, z8

Scope: one previously undocumented callee per processor module, all under `C:\Program Files\IDA Professional 9.3\procs\`.
Private workspace: `C:\Users\palaa\code\zerg-work\procs-body-w16\ghidra-procs` (Ghidra 12.2, `-noanalysis` import, 8 GB heap, JDK 25.0.5.103). Every function below was decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`; the `.c` outputs are kept under `zerg-work\procs-body-w16\decomp\`. Descriptors/LPH and notifier identities are from F455/F360/F367 and are not re-derived here. The six callees named in F455 (`FUN_130002990`, `FUN_1300014d0`, `FUN_1300079e0`, `FUN_1300024f0`, `FUN_130007620`, `FUN_130003090`) are avoided.

## st7.dll
- Chosen callee: **FUN_130002440 @ 0x130002440**, notify case `0xe` of the vtable[0] dispatcher `FUN_130002d80 @ 0x130002d80`.
- Behavior: segment-directive printer for an `outctx_t`. It is entered with `(outctx, segment_t *seg, ...)`; it skips specialized segments, maps the segment alignment/combination bytes to assembler text, fetches the segment name and class, prints them through the outctx vtable, then prints the class/name line and closes the directive. Cleanup frees the two `qstr` buffers.
- Offsets:
  - `seg+0x28` alignment code (switch 0..9; name pointer selected per code from `DAT_1300073a0`..`DAT_1300073cc`; code 0 also prints the segment base and `0x20`),
  - `seg+0x29` combination code (2/4 silent, 6 -> `"common"`, 7 silent, else diagnostic),
  - `seg+0xb8` byte tested by `is_spec_segm` (non-zero -> return without output),
  - `getinf(0x28)` selects the segment-prefix text (`FUN_130002190`),
  - outctx vtable slots used: `+0x40(0x1b)`, `+0x58(0x20)`, `+0x60(base,0)`, `+0x78(0)`.
- Trap paths: no `interr`. Unknown alignment -> message `"Segment alignment '%s' cannot be represented in assembly"` and fallback string `DAT_130006f94`; unknown combination -> `"Segment combination '%s' cannot be represented in assembly"`. Both messages go through `FUN_130001e80`, then the directive is still emitted.
- Evidence: `decomp\st7-cand\dll_0x130002440_130002440.c`.

## st20.dll
- Chosen callee: **FUN_130001740 @ 0x130001740**, notify case `0x13` of `FUN_130002070 @ 0x130002070`.
- Behavior: operand formatter. Switches on the operand type byte; type 5 prints a plain value, type 7 resolves a register name, prints it with the outctx `+0x70` slot, and on failure emits a `0x12`/address/`0x12` bracket around the operand and reports a problem. Type 0 returns 0 silently.
- Offsets:
  - `param_2+1` operand type byte; `param_2+0x10` operand value,
  - `param_1+0x1c` register-name table passed to `FUN_1300012f0`,
  - `param_1[0x1e]` (offset `0xf0`) current address handed to `remember_problem`,
  - outctx vtable slots: `+0x10` (value), `+0x38(0x12)`, `+0x40(0x12)`, `+0x60(addr,0x10)`, `+0x70` (operand).
- Trap paths: unknown operand type -> `interr(0x2889)` when no debugger is present, otherwise `swi(3)` (`int3`) - the classic IDA hard-trap pair. Unresolved register name -> `remember_problem(2, ea, 0)` (type-2 problem) instead of a trap.
- Evidence: `decomp\st20-extra\dll_0x130001740_130001740.c`.

## st9.dll
- Chosen callee: **FUN_1300060d0 @ 0x1300060d0**, notify case `0x10` of `FUN_130006f80 @ 0x130006f80`.
- Behavior: prints the ST9 "assumed" register-bank comment. It is gated on `getinf(0x2c)` bit 9 and a valid segment for the instruction address, then walks the seven segment-register ranges `0x220..0x226` (skipping `0x222`) and, when a range exists and (the instruction is at the segment start or its value differs from the previous range), prints one of three messages:
  - `0x220` -> `"Register window: (%d, %d)"` (value >> 8, value & 0xff),
  - `0x221` -> `"Register page: %d"`,
  - others -> `"assume %s: %s (page 0x%a)"` with the register name and a `btoa64` page string.
- Offsets:
  - `param_1+0x10` -> `ph`; `ph+0x38` register-name pointer array indexed by `sreg*8` (loop base `0x1100`),
  - local range record is 3 qwords (`start`, `end`, `value`); `get_prev_sreg_range` supplies the comparison range,
  - `param_2[2]` instruction address.
- Trap paths: none - missing ranges or value `-1` are silently skipped; only the stack-cookie check guards the frame.
- Evidence: `decomp\st9-extra\dll_0x1300060d0_1300060d0.c`.

## unsp.dll
- Chosen callee: **FUN_130001b90 @ 0x130001b90**, tail call after notify case `0xb` of `FUN_130002840 @ 0x130002840` (falls through the switch to the call).
- Behavior: per-opcode operand descriptor applier. It looks up the 16-bit opcode in a descriptor table, sets a display byte, adds/subtracts up to three operand references, flags problems, and records a code reference.
- Offsets:
  - `ph = *(param_1+0x10)`; `ph+0x68` lowest descriptor index, `ph+0x6c` limit, `ph+0x70` table base; entries are `0x10` bytes, flags dword at `entry+8`,
  - `param_2[3]` low 16 bits = opcode; `param_2[2]` = instruction ea; operand slots at `param_2+5`, `+10`, `+0xf` (qword indices -> `+0x28/+0x50/+0x78`),
  - display byte `param_1+0x7c` = `~(flags) & 1`.
- Trap paths: no `interr`. Out-of-range opcode -> flags 0 and display forced to 1 (no operands, reference still emitted). Table bit `0xe` -> `remember_problem(6, ea, 0)`. Bits `8/9/0xa` add operands, bits `2/3/4` subtract them; finally `add_cref(ea, ea + *(ushort*)(param_2+0x1a), 0x15)` when display is set.
- Evidence: `decomp\unsp-cand\dll_0x130001b90_130001b90.c`.

## xa.dll
- Chosen callee: **FUN_130005fe0 @ 0x130005fe0**, notify case `0x28` of `FUN_130007bb0 @ 0x130007bb0`.
- Behavior: compare/branch recognizer. It copies the 0x2d-qword `insn_t` into a local, gates on two copied type fields (`bStack_17f == 3`, `uStack_17a == 2`), then repeatedly `decode_prev_insn`s backwards and matches cmp/sub/add + branch idioms (including signed and "may start with 0" variants). On a match it fills the caller's operand record and marks the target as a code reference; on a mismatch it prints a diagnostic and returns 0.
- Offsets:
  - output record `param_1`: `+4` operand slot (ushort), `+8` instruction ea, `+0x10` compared value, `+0x18` branch target, `+0x20` end ea,
  - copied insn at `local_1a8` (0x2d qwords): itype word at `+0x18`, type bytes at `+0x29`/`+0x51`, 16-bit fields at `+0x2e`/`+0x56`, ea at `+0x10`,
  - `op_offset` is applied for the discovered 16-bit operand; `insn_add_cref(..., 0x15)` is emitted when the operand byte is `0xfe` (-2).
- Trap paths: no `interr`. Every failed `decode_prev_insn` (returns `-1`) exits 0; unrecognized idioms go through `FUN_130005c50` with `"%a: no cmp"`, `"%a: no bg, may be signed"` or `"no sub/add, may start with 0"` and return 0.
- Evidence: `decomp\xa-cand\dll_0x130005fe0_130005fe0.c`.

## z8.dll
- Chosen callee: **FUN_1300026a0 @ 0x1300026a0**, notify case `0x13` of `FUN_130003950 @ 0x130003950`.
- Behavior: operand formatter for the Z8. It switches on the operand-type byte and emits text through the outctx vtable: register names, values, `0x28`/`0x29`/`0x40`/`0x23` markers, and for the generic types it resolves the operand value with `FUN_130002370` and prints it with the `+0x70` slot. If that fails it tries `FUN_1300037e0` for a name; without one it prints a `0xa9` marker and reports a problem.
- Offsets:
  - `param_3+1` operand type; `param_3+6` 16-bit per-opcode index; `param_3+0x10` operand value,
  - register-name table at `(*(param_1+0x10))+0x38` indexed by `*(ushort*)(param_3+6)*8`,
  - outctx `param_2`: `[0x1e]` (offset `0xf0`) current ea, `[0x4d]` (offset `0x268`) module/handle passed to `FUN_130002370`/`FUN_1300037e0`, `param_2+0x1c` register cache,
  - vtable slots used: `+0x10`, `+0x18`, `+0x30`, `+0x70`.
- Trap paths: no `interr`. Operand type >= 10 -> `FUN_130002880("out: %a: bad optype %d", ea, type)` and the function still returns 1; unresolved generic operand -> `remember_problem(2, ea, 0)` after the `0xa9` marker. Case 9 deliberately falls through into case 1 (emits `0x40`, then the register), and case 8 emits `0x40` then falls into the generic default path.
- Evidence: `decomp\z8-cand\dll_0x1300026a0_1300026a0.c`.
