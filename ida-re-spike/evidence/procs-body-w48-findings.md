# procs-body-w48 findings - one fresh notifier callee for st7, st20, st9, z8, m740, m7700

Worker: procs-body-w48. Scope: **st7, st20, st9, z8, m740, m7700** (all under
`C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w48\ghidra-procs48` (project `procs48`, six DLLs imported with
`-noanalysis`, then analyzed once each with 8 GB heap, JDK 25). Decompiled output under
`...\procs-body-w48\decomp\<module>\` via `DecompileSelected.java` by address. All addresses are
image-base-relative (PE base 0x130000000) and meaningful only inside their own module.

Method: each slot-[0] notifier was decompiled first, then one direct callee from its switch that no
earlier wave documented was decompiled. Every chosen address was grepped (bare hex, catches `0x...`,
`FUN_...` and DLL decompile file names) over all of `ida-re` (`*.md/*.txt/*.c/*.log`) before selection.

| module | notifier | chosen callee | notify case | earlier evidence |
|---|---|---|---|---|
| st7 | FUN_130002d80 | **FUN_130001c40** @ 0x130001c40 | 0xb | absent |
| st20 | FUN_130002070 | **FUN_130001820** @ 0x130001820 | 0xd | absent |
| st9 | FUN_130006f80 | **FUN_130004980** @ 0x130004980 | 0x28 | absent |
| z8 | FUN_130003950 | **FUN_1300028c0** @ 0x1300028c0 | 0x10 | absent |
| m740 | FUN_130002780 | **FUN_130001ae0** @ 0x130001ae0 | 0xe | only call site in the old notifier dump |
| m7700 | FUN_130003930 | **FUN_130002400** @ 0x130002400 | 0x3c | only call site in the old notifier dump |

## st7 - FUN_130001c40 @ 0x130001c40 (notify case 0xb)

- Behavior: descriptor-table-driven operand analyzer for the ST7. `param_1` is the processor object,
  `param_2` the instruction record. It takes `opcode = u16@insn+0x18`, bounds-checks it against
  `procdesc+0x68` (base) / `+0x6c` (limit), and fetches the 0x10-byte record at
  `desc+0x70 + (opcode-base)*0x10`; `flags = dword@record+8`.
  - Out of range: `flags = 0` and `proc+0xe0 = 1`.
  - In range: `proc+0xe0 = ~flags & 1`.
  - `flags` bit 8 -> `FUN_130001950(proc, insn, insn+0x28, 1)`; bit 9 -> slot `+0x50`; bit 0xa -> slot `+0x78`.
    Then bit 2 -> slot `+0x28` with arg 0; bit 3 -> `+0x50`; bit 4 -> `+0x78`.
  - `segtype(insn+0x10) == 1` forces `proc+0xe0 = 0`.
  - If `proc+0xe0 != 0`: `add_cref(insn+0x10, insn+0x10 + u16@insn+0x1a, 0x15)` (code ref over the
    instruction).
- Offsets: procmod `+0x10` processor descriptor, `+0xe0` analyzer byte; `desc+0x68/+0x6c/+0x70`
  table; instruction `+0x10` EA, `+0x18` opcode u16, `+0x1a` size u16, operand slots
  `+0x28/+0x50/+0x78`. Same record shape as m740's analyzer (F517/w43).
- Trap paths: none - no `interr`/`swi`, no stack cookie; `FUN_130001950` is the per-operand
  apply helper.
- Evidence: `decomp\st7\dll_0x130001c40_130001c40_st7.dll.c`,
  `dll_0x130002d80_130002d80_st7.dll.c`.

## st20 - FUN_130001820 @ 0x130001820 (notify case 0xd)

- Behavior: name-annotation callback. `getinf(0x10)` supplies an address-like value, which is
  resolved with `get_ea_name(&qstr, value, 3, 0)` (flags 3, no demangling). It then reads the qword at
  `(*(param_1+0x18))+0x28` and, whichever branch that test selects, tail-calls
  `FUN_1300016d0(outctx)`; that helper is a bare `(*(*outctx + 0x90))()` line-printer slot, so the
  printed text is passed in registers the decompiler does not recover. The qstring is freed when
  non-empty.
- Offsets: qstring triple `{ptr,len,cap}`, sub-object pointer `param_1+0x18` with checked qword
  `+0x28`, outctx vtable slot `+0x90`.
- Trap paths: none - no `interr`/`swi`, no cookie check.
- Evidence: `decomp\st20\dll_0x130001820_130001820_st20.dll.c`,
  `dll_0x1300016d0_1300016d0_st20.dll.c`, parent `dll_0x130002070_130002070_st20.dll.c`.

## st9 - FUN_130004980 @ 0x130004980 (notify case 0x28)

- Behavior: switch-pattern recognizer wrapper. `param_1` is a `switch_info_t`-like destination
  (uint*), `param_2` the instruction record. It bails unless `u16@insn+0x18 == 0x4b`. It snapshots
  45 qwords (0x168 bytes) of the instruction record (two 16-qword copies then 13 qwords) onto the
  stack and calls `FUN_130004220(dest, snapshot, &snapshot[0x20], param_4)`.
  `FUN_130004220` (the GCC switch matcher) re-checks opcode 0x4b, `byte@+0x29 == 1` and `byte@+0x48`
  bit 0, then walks `decode_prev_insn`/`FUN_130003ae0` patterns, compares `u16@+0x2e` and
  `byte@+0x51` markers across the branch/table instructions, and on success:
  - prints `"SWITCH %a: gcc_switch"` through `FUN_130004450`;
  - clears dest flags `*dest &= 0xfffffa7b` and stores the previous insn at `dest+0x20`;
  - `set_op_type(prev, num_flag(), 1)` and `FUN_1300044c0(uVar3, 1, *insn << 4)`;
  - fills dest `+8` (switch table EA = `*insn*0x10 + insn[0xc]`), `+0x18`, `+4` (short index),
    `+0x40` (case value) and `+0x44` (byte from `insn+0x2d`), returning 1.
- Offsets: instruction `+0x10` EA, `+0x18` opcode, `+0x1c` int, `+0x29`/`+0x2d`/`+0x51` bytes,
  `+0x2e`/`+0x56` u16, `+0x48` flags, `+0x50` qword; dest `+0` flags, `+4` short, `+8` table EA,
  `+0x18`/`+0x20` qwords, `+0x40` dword, `+0x44` byte.
- Trap paths: none - no `interr`/`swi` in either function; `/GS` cookie check only
  (`DAT_1300120c0`).
- Evidence: `decomp\st9\dll_0x130004980_130004980_st9.dll.c`,
  `dll_0x130004220_130004220_st9.dll.c`, parent `dll_0x130006f80_130006f80_st9.dll.c`.

## z8 - FUN_1300028c0 @ 0x1300028c0 (notify case 0x10)

- Behavior: segment-register comment emitter. Gated on `getinf(0x2c)` bit 9 (the same "assumed"
  switch as st9's register-bank comment, F482/w16). `ea = outctx[2]` (`+0x10`), `seg = getseg(ea)`;
  bails when either the gate is off or no segment. It prints when `ea == *seg` and
  `byte@seg+0xb8 == 2` (segment type), or when the sreg 0x22 range at `ea` starts at `ea` and its
  value differs from the previous range's value:
  - `get_sreg_range(&triple, ea, 0x22)` -> `triple[0]` start, `triple[2]` value;
  - `get_prev_sreg_range(&triple2, ea, 0x22)` -> earlier value at `triple2[2]`;
  - value -1 is formatted as 0; `btoa64(buf, 0x88, value, 0)`;
  - `qsnprintf(buf2, 0x400, fmt@0x1300079f0, buf)` where the packed descriptor at 0x1300079f0 is
    `01 1b ".rp %s" 02 1b 00 00` (tag 01 literal 0x1b bytes, tag 02 0x1b, end - the same 01/02
    encoding as F442/F604);
  - prints through outctx vtable `+0x80(outctx, text, 0xffff)`.
- Offsets: outctx EA `+0x10`, vtable `+0x80`; segment record type byte `+0xb8`; sreg 0x22.
- Trap paths: none - no `interr`/`swi`; `/GS` cookie check (`DAT_13000a0c0`).
- Evidence: `decomp\z8\dll_0x1300028c0_1300028c0_z8.dll.c`,
  parent `dll_0x130003950_130003950_z8.dll.c`.

## m740 - FUN_130001ae0 @ 0x130001ae0 (notify case 0xe)

- Behavior: segment-relative address annotator. `param_2` is the outctx, `param_3` the segment EA.
  It builds the segment name with `get_segm_name(&qstr, seg, 1)`; reads `desc = *(param_1+0x18)` and
  `u16@desc+4`, and when bit 0 or bit 1 is set prints through `FUN_1300019a0(outctx)` (a bare
  `(*(*outctx + 0x90))()` line-printer slot). Then `delta = outctx[2] - get_segm_para(seg)`; when
  nonzero it formats the delta with `btoa64(buf, 0x88, delta, 0)` and prints again. Finally frees the
  qstring.
- Offsets: outctx EA `+0x10`, vtable `+0x90`; processor descriptor `param_1+0x18`, flags word
  `desc+4`; qstring triple.
- Trap paths: none - no `interr`/`swi`; `/GS` cookie check (`DAT_1300080c0`).
- Note: `0x130001ae0` appears elsewhere only as a call site inside the old notifier decompile
  `dll_0x130002780_130002780.c`; the callee itself was never documented.
- Evidence: `decomp\m740\dll_0x130001ae0_130001ae0_m740.dll.c`,
  `dll_0x1300019a0_1300019a0_m740.dll.c`, parent `dll_0x130002780_130002780_m740.dll.c`.

## m7700 - FUN_130002400 @ 0x130002400 (notify case 0x3c)

- Behavior: two-level instruction scan. The notifier calls `FUN_130002400(insn*)` and stores the
  returned int at the address held in `*param_3`. `FUN_130002400` returns 0 for a null pointer, otherwise calls
  `FUN_130002430(*insn)` and maps the low byte: 1 -> 2, 0 -> 3 (`((v & 0xff) ^ 1) + 2`).
  `FUN_130002430` initializes a decode state with `FUN_130001c20`, then loops `decode_insn(state, p)`:
  on a nonzero length it advances `p` by the decoded size (`u16 local_16e`), stops with 0 when the
  opcode (`u16 local_170`) is 0x47, and returns 1 (low byte, high byte = size>>8) when the opcode is
  0x46; any other opcode decodes the next instruction. So the pair answers "does the instruction
  stream hit 0x46 before 0x47", encoded as 2/3.
- Offsets: decode state is a local `{3 qwords, opcode u16, size u16}`; no processor-object fields
  are touched.
- Trap paths: none - no `interr`/`swi`; `/GS` cookie check in FUN_130002430 (`DAT_13000a0c0`).
- Note: `0x130002400` appears elsewhere only as a call site inside the old notifier decompile
  `dll_0x130003930_130003930.c`.
- Evidence: `decomp\m7700\dll_0x130002400_130002400_m7700.dll.c`,
  `dll_0x130002430_130002430_m7700.dll.c`, parent `dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six modules, six distinct fresh notify cases: 0xb (st7), 0xd (st20), 0x28 (st9), 0x10 (z8),
  0xe (m740), 0x3c (m7700). Four addresses are absent from all earlier `ida-re` evidence; the
  m740/m7700 ones occurred only as call sites in the earlier notifier decompiles (noted above).
- Trap survey: none of the six chosen callees contains `interr` or `swi`; this wave adds no trap
  code. The only non-returning/problem routes nearby are the notifier-level ones already documented
  (st20/st9/m7700 name-table `interr(0x2860)`) plus the `/GS` cookie checks listed per module.
- Recurring shapes reinforced: descriptor-table operand analyzer (st7 here, m740 F517), vtable
  `+0x90` line-printer helper (st20, m740), packed 01/02 format descriptors (z8 here, H8/500 F442,
  z8 F604), and the `getinf(0x2c)` bit-9 "assumed registers" gate (z8 here, st9 F482).
