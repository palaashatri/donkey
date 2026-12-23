# procs-body-w47 findings - one deeper notifier callee for six processor modules

Worker: procs-body-w47. Scope: **m740, m7700, m7900, mc6812, mc6816, pic** (all under
`C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w47\ghidra-w47` (project `proj-w47`, six DLLs imported with
`-noanalysis`). Decompiled output under `...\procs-body-w47\decomp\<module>\`, run logs under
`...\procs-body-w47\logs\`. All addresses are image-base-relative (PE base 0x130000000, each DLL's own
preferred base) and are only meaningful inside their own module.

Method: the slot-[0] notifier of each module was decompiled first, then a direct callee that no earlier
wave documented was decompiled with DecompileSelected.java. Every chosen address was grepped over all of
`ida-re` (report, evidence, old decompiles) before it was picked and has **zero prior hits**. Each section
records the notify case, behavior, offsets and trap paths.

## m740 - notifier FUN_130002780, chosen **FUN_130001bf0 @ 0x130001bf0** (notify case 0x11)

- Behavior: instruction-prefix emitter for the outctx. `param_1` is the outctx (not the processor).
  It opens the instruction with vtable `+0x120()`, selects prefix slot 0 with `+0x128(0)`, then for each
  set prefix flag byte emits comma `+0x18(0x2c)`, space `+0x58(0x20)` and `+0x128(1)` / `+0x128(2)`.
  Finally it prints the mnemonic/rest with `+0x138()` and terminates the line with `+0x78(0xffffffff)`.
- Offsets: outctx flag bytes `+0x131` and `+0x159` (two prefixes); outctx vtable slots `+0x18` (char),
  `+0x58` (char), `+0x78` (end line), `+0x120` (begin), `+0x128` (prefix index), `+0x138` (mnemonic).
- Trap paths: none - no `interr`/`swi`; every branch is a flag test.
- Evidence: `decomp\m740\dll_0x130002780_130002780_m740.dll.c`,
  `dll_0x130001bf0_130001bf0_m740.dll.c`.

## m7700 - notifier FUN_130003930, chosen **FUN_130002890 @ 0x130002890** (notify case 0xd)

- Behavior: address-operand printer (out_operand). `param_1` is the processor, `param_2` the outctx.
  If the insn's value field `*(*(proc+0x18)+0x28)` is 0 it prints `"end of file"` through
  `FUN_130002640` and stops. Otherwise: outctx `+0x98()` (begin value), `+0x30(value, 0x1b)` (emit the
  value with size/radix code 0x1b), then `getinf(0x10)` -> `get_ea_name`; when a name was produced it
  emits a space `+0x58(0x20)`, an optional `"+"` when flag bit 4 of `*(*(proc+0x18)+4)` is set, and the
  name via `+0x30`. Ends with `+0x78(0xffff)` and frees the qstring.
- Offsets: insn object `proc+0x18`; value `+0x28`, flags word `+4`; outctx vtable `+0x30`, `+0x58`,
  `+0x78`, `+0x98`; local qstring triple `{ptr,len,cap}`.
- Trap paths: none - no `interr`/`swi`; zero value is the graceful `"end of file"` path.
- Evidence: `decomp\m7700\dll_0x130003930_130003930_m7700.dll.c`,
  `dll_0x130002890_130002890_m7700.dll.c`.

## m7900 - notifier FUN_13000d080, chosen **FUN_13000bf90 @ 0x13000bf90** (notify case 0x11)

- Behavior: the same prefix emitter as m740's FUN_130001bf0 but extended to **four** prefix flags.
  Opens with vtable `+0x120()`, `+0x128(0)`, then for each set flag at `+0x131`, `+0x159`, `+0x181`,
  `+0x1a9` emits `+0x18(0x2c)`, a space `+0x58(0x20)` - **skipped when bit 0 of `*(*(outctx+0x4f*8)+4)`
  is set** - and `+0x128(1..4)`. Ends with `+0x138()` then `+0x78(0xffffffff)`.
- Offsets: outctx flag bytes `+0x131/0x159/0x181/0x1a9`; processor pointer at outctx qword index 0x4f
  (byte `+0x278`), its flags byte `+4`; same vtable slots as m740.
- Trap paths: none - no `interr`/`swi`.
- Cross-module note: m740/m7900 confirm a shared Mitsubishi prefix emitter, m7900 the 4-flag variant.
- Evidence: `decomp\m7900\dll_0x13000d080_13000d080_m7900.dll.c`,
  `dll_0x13000bf90_13000bf90_m7900.dll.c`.

## mc6812 - notifier FUN_130006110, chosen **FUN_130004100 @ 0x130004100** (notify 1000)

- Behavior: conditional-branch evaluator. Decodes the instruction at EA `param_2` into a local insn
  (`FUN_130002e90` init + `decode_insn`; decode failure returns -1). Invokes the caller-supplied
  callback `param_3(&DAT_130009dec, param_4)` and reads the flag/register byte at `+8` of its result.
  A switch on the decoded opcode (`local_1b0`) maps each opcode to a flag test (e.g. 0x13/0x1b/0x61/0x67
  -> `!bit0`, 0x15/0x1f/0x62/0x69 -> `bit0`, 0x17/100 -> `(b>>6&0xfe)==(b&2)`, 0x26/0x28/0x3f/0x40/0x55/
  0x56/0xbf/0xc1 -> re-evaluate the insn with `FUN_130003e90` and compare the machine-state qword
  `local_170` against `local_1e8`). When the branch is taken it scans up to 3 operand records at
  `local_19f` (stride 0x28) for type 7 and returns `FUN_130003000(proc, insn, operand_value)`; when not
  taken it returns -1. The notifier stores the result into `*param_3[0]`.
- Offsets: local insn opcode at stack `local_1b0`; operand array `local_19f` stride 0x28; operand value
  array `auStack_190` stride 5 qwords; machine-state qword `local_170`; callback result flag at `+8`.
- Trap paths: none - no `interr`/`swi`; failures are the -1 returns (decode failure, condition false).
- Evidence: `decomp\mc6812\dll_0x130006110_130006110_mc6812.dll.c`,
  `dll_0x130004100_130004100_mc6812.dll.c`.

## mc6816 - notifier FUN_130003dd0, chosen **FUN_1300017f0 @ 0x1300017f0** (notify case 0xa)

- Behavior: the `ana()` front-end. Null insn returns 0. If the processor's error flag
  `*(char *)(proc+0xe0)` is non-zero it calls `FUN_130001890("interr: ana: ana()")`. Otherwise it loads
  the decoder table descriptor `PTR_LAB_130007490`, initialises a decode state with `FUN_130004b90`,
  clears the insn's opcode field `*(u16 *)(insn+0x18) = 0`, runs `FUN_130004f20(&table, insn, state)`
  and, when the opcode field is now non-zero, returns the instruction length `*(u16 *)(insn+0x1a)`
  (else 0).
- Offsets: processor error flag `+0xe0`; insn `+0x18` opcode/itype, `+0x1a` length; decoder table
  descriptor `0x130007490`.
- Trap paths: `proc+0xe0 != 0` -> `FUN_130001890` -> `verror(msg)` then `swi(3)` - never returns
  (FUN_130001890 at 0x130001890 is only verror followed by swi(3)). The same flag is set by the notifier's case 2
  from the per-device table `DAT_130033ef1[device_index]`, so a bad device selection makes every later
  `ana()` trap.
- Evidence: `decomp\mc6816\dll_0x130003dd0_130003dd0_mc6816.dll.c`,
  `dll_0x1300017f0_1300017f0_mc6816.dll.c`, `dll_0x130001890_130001890_mc6816.dll.c`.

## pic - notifier FUN_130005c60, chosen **FUN_130003f80 @ 0x130003f80** (notify case 0x13)

- Behavior: a 0..7 sub-code dispatcher reached through `thunk_FUN_130003f80` from the notifier's 0x13
  case. Sub-code is `*(byte *)(param_2+1)`; values >7 fall into the default trap.
  - 0: returns 0.
  - 1: register-name emitter. Register index `*(u16 *)(param_2+6)` indexes the sreg name array
    `*(*(*(outctx[0x4d])+0x10)+0x38) + idx*8`. Operand kind at `param_2+0x20`: 0 -> plain name; 1/2 ->
    emit the 9-byte constants `DAT_13000a2b0` / `DAT_13000a2b4` then the name; 3 -> name then
    `DAT_13000a2b0`; 4 -> name then `DAT_13000a2b4`; other -> `interr(0x2849)`.
  - 2: prints `*(proc+0xe8) + FUN_130005c10(proc, *(param_2+0x10))` through `+0x48`, then the device name
    from `FUN_130005880(proc)` with `+0x30(...,0x22)`; falls back to the `+0x70` generic printer.
  - 4: bracketed register operand `+0x10(param_2,0x90)`, `'['`, name, `']'`.
  - 5: if the current opcode `*(u16 *)(outctx+0xf8)` is in 0x13..0x16 or 0x5e..0x62 and
    `FUN_1300057c0(proc, outctx[0x23], *(int*)(param_2+8))` yields a name, print it; else emit the
    `param_2+5` kind (0 -> 0x10, 1 -> 0x20, other -> `interr(0xf9)`).
  - 7: computes `outctx[0x1c]*0x10 + *(param_2+0x10)`, calls `+0x70`; on failure wraps the value in
    `[0x12 ... 0x12]` and calls `remember_problem(2, outctx[0x1e], 0)`.
- Offsets: outctx processor pointer qword `0x4d` (byte +0x268), current EA qword `0x1e` (+0xf0),
  opcode `u16 +0xf8`, index qword `0x23` (+0x118), qword `0x1c` (+0xe0); processor `+0xe8` (ioport
  base), `+0xf6`; inf `+0x38` sreg names; param_2 `+1` sub-code, `+5` operand kind, `+6` register index,
  `+8`, `+0x10`, `+0x20` operand type; outctx vtable `+0x10/+0x18/+0x30/+0x48/+0x58/+0x70/+0x120/
  +0x128/+0x138/+0x78`.
- Trap paths: `interr(0x284a)` + `swi(3)` for sub-code >7 or 3/6; `interr(0x2849)` + `swi(3)` for operand
  kind >4 in sub-code 1; `interr(0xf9)` + `swi(3)` for `param_2+5` not 0/1 in sub-code 5. These add
  0x2849, 0x284a and 0xf9 to the procs trap map (F537 documented pic's 0x2846).
- Evidence: `decomp\pic\dll_0x130005c60_130005c60_pic.dll.c`,
  `dll_0x130003f80_130003f80_pic.dll.c`.
