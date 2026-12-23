# procs-body-w44 findings - one deeper notifier callee for java, dalvik, cli, wasm, script, ia

Worker: procs-body-w44. Scope: for each of **java, dalvik, cli, wasm, script, ia**
(`C:\Program Files\IDA Professional 9.3\procs\`), one callee of the module notifier that
no earlier wave documented. Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w44\ghidra-w44` (proj-w44); decompiled output under
`...\procs-body-w44\decomp\<module>\`. All addresses are image-base-relative (PE base
0x130000000). Method: six DLLs imported with `-noanalysis`, then analyzed headlessly one at a
time, `DecompileSelected.java` by address (notifier + candidate callees), `DumpQwords.java` for
two data constants (ia pattern table, wasm color-format strings).

| module | notifier | case | **chosen callee** | role |
|---|---|---|---|---|
| cli | FUN_13000a260 | 0x11 | **FUN_1300069e0** | outctx-side per-instruction bookkeeping (netnode tags 0x71/0x75) |
| dalvik | FUN_1300045d0 | 0x3ea | **FUN_130001e40** | flow-target collector into a qvector |
| java | FUN_1300080a0 | 0x13 | **FUN_130009da0** | operand output routine (optype dispatch) |
| wasm | FUN_13000af50 | 99 (0x63) | **FUN_130009830** | colored operand annotation printer |
| script | FUN_1300020e0 | 1 (post-teardown) | **FUN_1300033b0** | probe of the extlang callback at iface+0x78 |
| ia | FUN_130004330 | 0x2b | **FUN_1300032d0** | 16-byte bundle-template recognizer |

Notifiers themselves match F528/F565/F590 shape (case numbers unchanged). Each chosen address
was checked against `ida-re\evidence\` and the report: zero prior occurrences, so no other
module's same-address function is being re-documented here.

## cli - FUN_1300069e0 @ 0x1300069e0 (notifier FUN_13000a260, case 0x11)

- Call site: `case 0x11: FUN_1300069e0((longlong *)*param_3); lVar4 = 1;` - the single argument
  is an `outctx_t` (output context), not the module state.
- Behavior: (1) clears bit 0x800 in the outctx flag dword; (2) zeroes the module's u32 at
  `+0x2898`; (3) looks up private-netnode altval tag **0x71** keyed by `outctx[2]` and, when
  nonzero, feeds the value to FUN_1300045f0; (4) asks FUN_130004530 for a small state; if it is
  not 2 it runs FUN_1300031b0, then vtable slots **+0x120** and **+0x128(0)**, bracketing the
  calls with module byte `+0x289c = 1/0`, and finally slot **+0x78(-1)**; (5) looks up
  private-netnode supval tag **0x75** with key `u16(outctx+0xfa) + outctx[0x1e]` and, if the
  result is >= 0, emits the 2-byte text at `DAT_13000e800` through slot **+0x80**.
- Offsets: `outctx_t` - module pointer `[0x4d]` = +0x268; flag dword `[0x12]` = +0x90 (bit 0x800);
  netnode key `[2]` = +0x10; current EA `[0x1e]` = +0xf0; `+0xfa` u16 operand offset.
  Module state - netnode handle +0x90, u32 +0x2898, byte +0x289c.
  Vtable slots by byte offset: +0x78, +0x80, +0x120, +0x128.
- Trap paths: no `interr`/`swi` in the body. The trap surface is indirect: four virtual calls and
  the netnode handle at module+0x90 (used unchecked for both netnode queries); a BADNODE handle
  would fault inside the netnode layer.
- Evidence: `decomp\cli\dll_0x1300069e0_1300069e0_cli.dll.c`,
  `decomp\cli\dll_0x13000a260_13000a260_cli.dll.c`.

## dalvik - FUN_130001e40 @ 0x130001e40 (notifier FUN_1300045d0, case 0x3ea)

- Call site: `case 0x3ea: uVar8 = FUN_130001e40(*(longlong **)param_3,
  *(longlong *)(param_3 + 2), (char)param_3[4]); return (longlong)(int)uVar8;`
  (qvector*, insn_t*, flag).
- Behavior: walks the DEX opcode space by group and appends the **flow target** `insn.ea +
  insn.size` (`u16` at `insn+0x1a` added to `insn+0x10`) to an 8-byte-element qvector. Appending
  is gated by the per-opcode descriptor flag bit 0: an opcode is collected when it is outside
  `[ph+0x68, ph+0x6c)` **or** its descriptor record's bit 0 is clear. Three opcode groups:
  a large list (0xf-0x12, 0x1f, 0x20, 0x28-0x2d, 0x33-0x3e, 0xe9) returns **-1**; the list
  0x1d, 0x69-0x72, 0xe8, 0xf0-0xf3 collects only when the flag argument is nonzero (else -1);
  every other opcode collects unconditionally. Returns 0 after a collect.
- Offsets: insn_t - EA +0x10, opcode u16 +0x18, size u16 +0x1a. Processor descriptor -
  `ph+0x68` first opcode, `ph+0x6c` last+1, `ph+0x70` record table, 0x10-byte stride, flags u32
  at record+8. qvector - [0] data, [1] count, [2] capacity (reserve grows to count+1).
- Trap paths: none explicit. `qvector_reserve` can fail on allocation; the descriptor read is
  bounds-checked before use.
- Evidence: `decomp\dalvik\dll_0x130001e40_130001e40_dalvik.dll.c`,
  `decomp\dalvik\dll_0x1300045d0_1300045d0_dalvik.dll.c`.

## java - FUN_130009da0 @ 0x130009da0 (notifier FUN_1300080a0, case 0x13 via thunk)

- Call site: `case 0x13: uVar12 = thunk_FUN_130009da0((longlong *)*param_3,
  (byte *)param_3[1], ...)` - the thunk target is FUN_130009da0; args are outctx_t* and op_t*.
- Behavior: operand printer. Saves module u32 `+0xa0` and sets it to `0xf000000` for the
  duration, then switches on `op_t.dtype` (`param_2[1]`):
  - 0/2/7: for 2 and 7, when `op_t+0x20 == 0`, resolves `(char)op_t[2] + outctx[0x1e]` through
    FUN_130009890 with module pointers `+0x818d` (type 2) or `+0x8185` (type 7) and the qword at
    `op_t+0x10`; on success returns 1, on a local failure falls through to a marker;
  - 5: chooses marker 0xc (when `+0x20 == 2` or 0) or 9;
  - 8: when `insn+0x18 == 0`, advances module counter `+0xb0` by 4 and prints `DAT_13001e648`
    (0x20 bytes); otherwise delegates to FUN_130008980;
  - 9: maps `op_t+0x1a` 4..0xb to type ids 0x5a/0x43/0x46/0x44/0x42/0x53/0x49/0x4a, looks each
    up with FUN_130017f10, and on a hit prints the name and advances `+0xb0` by its length;
    when `op_t+0x20 != 0` it prints a `"#BOGUST_TYPE-<n>"`-style marker (`FUN_130006900`
    "%c%s%u").
  Finally FUN_13000a6b0 emits the operand with the chosen marker; module `+0xa0` is restored on
  both exits.
- Offsets: module (key `DAT_130025260`) - option word +0xa0, output counter +0xb0, descriptor
  pointers +0x8185/+0x818d, flags byte at `[module+0x18]+4` bit 0. outctx - EA `[0x1e]` = +0xf0,
  `[0x1d]` = +0xe8 (printed as %a in the error), `[4]` = +0x20. op_t - dtype +1, +2 char,
  qword +0x10, u16 +0x18, byte +0x1a, flags +0x20. outctx vtable slots +0x30/+0x38/+0x40.
- Trap paths: no `interr`/`swi`; the unknown-dtype default calls
  `FUN_130001af0("out: %a: bad optype %d", ...)` - the module's formatted-error reporter.
- Evidence: `decomp\java\dll_0x130009da0_130009da0_java.dll.c`,
  `decomp\java\dll_0x1300080a0_1300080a0_java.dll.c`.

## wasm - FUN_130009830 @ 0x130009830 (notifier FUN_13000af50, case 99)

- Call site: `case 99: FUN_130009830(param_1, (longlong *)*param_3, param_3[1],
  param_3[2]); return 1;` - (module, qstring* out, operand/insn record, extra).
- Behavior: prints a colored `[name] (value)` annotation. Reads the wasm value-type byte at
  `param_3+0x40`: 9 -> id -2, 0x19 -> -3, 0x20 -> -4, 0x21 -> -5. For those four ids (and for
  0x11) it resolves a name pair with FUN_130009970(&id, local_28) and prints via FUN_13000a880
  with the **color-tagged** format at `DAT_13001b8c0`; the name operand is `param_3+0x10`
  (length `param_3+0x18`, empty string when length is 0) and the value operand is the resolved
  string (empty when unresolved). The default path (any other type byte, incl. 0x11) prints
  with the format at `DAT_13001b8d8` (name only). Resolved buffer freed with qfree.
- Offsets: operand record - type byte +0x40, name pointer +0x10, name length +0x18.
  qstring - [0] data, [1] length.
- Data: the two formats are IDA color-escape sequences, not plain text (dumped with
  DumpQwords): `DAT_13001b8c0` = `\1 0x19 "%s" \2 0x19 ' ' \1 9 "(" \2 9 \1 0x20 "%s" \2 0x20
  \1 9 ")" \2 9`, and `DAT_13001b8d8` = `\1 0x19 "%s" \2 0x19` - i.e. COLOR_ON/COLOR_OFF
  (`\1`/`\2`) pairs around the name (color 0x19) and the parenthesized value (colors 9/0x20).
- Trap paths: none (no `interr`/`swi`); allocation failure inside the qstring helpers is the
  only abort surface.
- Evidence: `decomp\wasm\dll_0x130009830_130009830_wasm.dll.c`,
  `decomp\wasm\dll_0x13000af50_13000af50_wasm.dll.c`, `log-wasm-dump1.txt`.

## script - FUN_1300033b0 @ 0x1300033b0 (notifier FUN_1300020e0, case 1 after teardown)

- Call site: in `case 1`, after FUN_130001860(teardown) and unhook:
  `cVar9 = FUN_1300033b0(param_1); if (cVar9 == '\0') FUN_1300011c0(param_1+0x338,
  0x1300061a0, ...)` - it decides whether a teardown complaint is reported.
- Behavior: if the extlang interface table `DAT_130008140` has a callback at **+0x78**, call it
  with the processor-script name (module+0x300 when the length at +0x308 is nonzero, else the
  empty string `DAT_1300052e2`); propagate its false result (return 0), otherwise return 1.
- Offsets: extlang interface global `DAT_130008140`, slot +0x78; module +0x300 (name data),
  +0x308 (name length).
- Trap paths: none; the single indirect call is null-guarded by the same test.
- Evidence: `decomp\script\dll_0x1300033b0_1300033b0_script.dll.c`,
  `decomp\script\dll_0x1300020e0_1300020e0_script.dll.c`.

## ia - FUN_1300032d0 @ 0x1300032d0 (notifier FUN_130004330, case 0x2b)

- Call site: `case 0x2b: uVar9 = FUN_1300032d0(*param_3); lVar13 = (longlong)(int)uVar9;`.
- Behavior: 16-byte template recognizer. Loops over the 2-entry pointer table
  `PTR_DAT_13001c7f8` and calls `equal_bytes(param_1, *ppuVar3, 0, 0x10, 1)`; returns **0x10**
  (the IA-64 bundle size) on the first match, 0 when neither matches.
- Data (dumped): `PTR_DAT_13001c7f8[0]` -> 0x13001c7d8 =
  `0c 00 00 00 01 00 00 00 00 02 00 00 00 00 04 04`; `[1]` -> 0x13001c7e8 = 16 zero bytes.
  So the recognizer accepts one fixed nonzero 16-byte bundle template or an all-zero bundle.
- Offsets: pattern table 0x13001c7f8 (2 qword pointers), each pattern 0x10 bytes; match length
  0x10. No module-state accesses.
- Trap paths: none (no `interr`/`swi`); it reads 16 bytes from the caller-supplied buffer, so a
  short buffer would be an over-read by contract.
- Evidence: `decomp\ia\dll_0x1300032d0_1300032d0_ia.dll.c`,
  `decomp\ia\dll_0x130004330_130004330_ia.dll.c`, `log-ia-dump.txt`, `log-ia-dump2.txt`.

## Summary

Six more deeper callees documented, each unique to its module's notifier in this address space:
cli outctx bookkeeping (netnode tags 0x71/0x75, module +0x2898/+0x289c), dalvik flow-target
collector (descriptor-gated qvector append), java operand printer (module +0xa0/+0xb0/+0x8185/
+0x818d), wasm colored annotation printer (color-escaped formats resolved from memory), script
extlang probe (iface+0x78), ia 16-byte bundle recognizer (nonzero template + all-zero). No new
`interr`/`swi` code appeared in any of the six bodies; trap surface is indirect calls and
unchecked netnode handles only.
