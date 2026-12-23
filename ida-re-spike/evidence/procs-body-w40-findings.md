# procs-body-w40 findings - one deeper notifier callee for 78k0, c166, fr, h8500, i51, i960

Worker: procs-body-w40. Scope: for each of **78k0, c166, fr, h8500, i51, i960** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's LPH[6] notifier
that no earlier procs-body wave documented, with its behavior, offsets and trap paths. All addresses
are image-base-relative (PE base 0x130000000).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w40\ghidra`
(project `w40`); the six DLLs imported with `-noanalysis` and analyzed once, then every function
below decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`.
Outputs are kept under `zerg-work\procs-body-w40\decomp\<module>\`, run logs under
`...\procs-body-w40\logs\`. Notifier identities (LPH[6] init -> vtable[0]) come from earlier
entries (F458, F441, F435, F442, F445, F502) and are not re-derived. Every chosen address was
grepped against the report and against every `ida-re\evidence\*.md` file: all six are absent.
Where the same numeric address exists in an unrelated procs DLL this is noted (each procs DLL has
its own address space).

| module | notifier | notify case | chosen callee | role |
|---|---|---|---|---|
| 78k0 | FUN_1300043f0 | 0x13 | **FUN_130003820** | operand-output engine |
| c166 | FUN_130005960 | 0x11 | **FUN_130003a70** | operand-line printer with special annotation |
| fr | FUN_1300034b0 | 0xe | **FUN_130002460** | segment-name + paragraph-delta printer |
| h8500 | FUN_130003db0 | 0xe | **FUN_130003180** | section-name mapper/printer |
| i51 | FUN_130005150 | 0x13 | **FUN_130003e70** | operand-output engine |
| i960 | FUN_1300031f0 | 0x13 | **FUN_130002300** | operand-output engine |

## 78k0 - FUN_130003820 @ 0x130003820 (notify 0x13)

- Called from the notifier as `thunk_FUN_130003820(*param_3, param_3[1])`; the byte result is mapped
  to 1/-1 by `(x & 0xff) * 2 - 1`, the out-operand bool convention.
- Behavior: operand-output engine. It switches on the operand type byte `param_2[1]`:
  type 1 prints a register name from the table at `*(outctx[0x4e] + 0x38)` indexed by the u16 at
  `param_2+6` (slot `+0x30(...,0x21)`), bracketed/keyworded 0x5b/0x2b according to flag bits 2/4 of
  `param_2[0x20]`, and for bit 8 either prints an offset name (`FUN_1300036d0`) or falls back to
  `+0x10(param_1,param_2,0)`; bit 0x10 prints a second table entry indexed by `param_2[0x21]`
  (slot `+0x30(...,0x20)`). Type 7 maps the code EA (`map_code_ea(outctx+0x1c, qword@+0x10,
  *param_2)`), calls slot `+0x70`, and on failure prints `+0x10(...,0xa8)` plus
  `remember_problem(2, outctx[0x1e], 0)`. Type 8 is the descriptor printer: byte `param_2[0x20]`
  selects 4 (brackets 0x5b/0x5d and keyword 0x2e), 8 (a table of seven literals
  DAT_13000797c..99c selected by `qword@param_2+8`), 0x10 (literal DAT_130007970 then the generic
  printer) or 0x20/0x40 (generic print + `FUN_1300043a0(outctx[0x4d], ...)`). At the end, flag bit 2
  emits keyword 0x5d.
- Offsets: operand `+1` type, `+6` register/table index, `+8`/`+0x10` values, `+0x20` flag byte,
  `+0x21` second index; outctx `+0x1c` map context, `+0x1e` ea, `+0x4d`, `+0x4e` processor handle,
  `+0x5a`; vtable service slots `+0x10`, `+0x18`, `+0x30`, `+0x70`.
- Trap paths: an operand type above 8 does not return - `interr(0x2792)` when no debugger is
  attached, otherwise `swi(3)` (`under_debugger_exref`). 0x2792 is not in the procs trap-code
  survey of F543.
- Uniqueness: no prior occurrence of 0x130003820 in the report or any procs-body evidence file.
- Evidence: `decomp\78k0\dll_0x130003820_130003820_78k0.dll.c` (entry
  `dll_0x1300043f0_1300043f0_78k0.dll.c`).

## c166 - FUN_130003a70 @ 0x130003a70 (notify 0x11)

- Behavior: operand-line printer driven entirely through the outctx vtable. It takes
  `lVar1 = outctx[0x4d]`, starts the line with slot `+0x120()`, stores -1 at `lVar1+0x108`, prints
  operand 0 with `+0x128(0)`, then for each of the presence bytes `outctx+0x131` and `outctx+0x159`
  emits `+0x18(0x2c)` (comma), `+0x58(0x20)` (space) and `+0x128(1)` / `+0x128(2)`. It flushes with
  `+0x138()` and, when `lVar1+0x108` is no longer -1, appends an annotation: space,
  `+0x30(*(outctx[0x4f]+0x30), 4)`, space, `+0x38(0x12)`, the hex value
  `+0x60(*(lVar1+0x108), 0x10)` and `+0x40(0x12)`. It tail-jumps to `+0x78(-1)`.
- Offsets: outctx `+0x131`/`+0x159` operand-presence bytes, `+0x4d` line state, `+0x4f` info block;
  line state `+0x108` (annotated address, -1 = none); info block `+0x30` (register name string);
  vtable slots `+0x18`, `+0x30`, `+0x38`, `+0x40`, `+0x58`, `+0x60`, `+0x78`, `+0x120`, `+0x128`,
  `+0x138`.
- Trap paths: none - no `interr`/`swi`, no stack cookie in this body.
- Uniqueness: no prior occurrence of 0x130003a70 in the report or any procs-body evidence file.
- Evidence: `decomp\c166\dll_0x130003a70_130003a70_c166.dll.c` (entry
  `dll_0x130005960_130005960_c166.dll.c`).

## fr - FUN_130002460 @ 0x130002460 (notify 0xe)

- Called as `FUN_130002460(param_1, *param_3, param_3[1])`; param_1 (the module state) is not used
  in the body, param_2 is the output record and param_3 the segment/address object.
- Behavior: gets the segment name with `get_segm_name(&local_e8, param_3, 1)`; if the name is
  non-empty it prints one line through `FUN_1300025a0(param_2)`, then compares `param_2[2]`
  (= `*(param_2+0x10)`, the address being printed) with `get_segm_para(param_3)`: on a difference
  it formats the delta with `btoa64(local_c8, 0x88, delta, 0)` and prints a second line carrying
  that 64-bit offset. The name vector is freed at the end.
- Offsets: output record `+0x10` current value; segment object consumed by
  `get_segm_name`/`get_segm_para`; 0x88-byte btoa64 buffer.
- Trap paths: none - no `interr`/`swi`; stack cookie `DAT_13000b0c0` checked by
  `__security_check_cookie`.
- Uniqueness: no prior occurrence of 0x130002460 in the report or any procs-body evidence file.
- Evidence: `decomp\fr\dll_0x130002460_130002460_fr.dll.c` (entry
  `dll_0x1300034b0_1300034b0_fr.dll.c`).

## h8500 - FUN_130003180 @ 0x130003180 (notify 0xe)

- Called as `FUN_130003180(param_1, *param_3, param_3[1])`; param_1 is the module state, param_2
  the output record, param_3 the instruction/segment record.
- Behavior: section-name mapper. A local table holds eight names
  `.text .rdata .data .lit8 .lit4 .sdata .sbss .bss`. It returns immediately for a special segment
  (`is_spec_segm(*(param_3+0xb8))`). Otherwise it fetches the segment name and class
  (`get_segm_name(&local_150,param_3,0)`, `get_segm_class(&local_138,param_3)`), linear-searches the
  eight names and, on a match, prints the directive through `FUN_130002e60(param_2)`. On a miss it
  truncates the name (`validate_name(&local_150,6,1)`) and prints name, state string
  (`*(*(param_1+0x18)+0x30)`) and class (with CODE/BSS special-casing). Finally, if
  `*(param_3+0x20)` is non-zero it formats the value with `btoa64(local_d8,0x88,...)` and prints it
  as an offset annotation.
- Offsets: instruction record `+0xb8` segment/instruction kind, `+0x20` offset value; module
  `+0x18` -> `+0x30` state string; output record passed to FUN_130002e60.
- Trap paths: none - no `interr`/`swi`; stack cookie `DAT_13000a0c0`.
- Uniqueness: no prior occurrence of 0x130003180 in the report or any procs-body evidence file.
  Note: i51.dll has an unrelated function at the same numeric address (called from i51's operand
  engine below) - different DLL, different code.
- Evidence: `decomp\h8500\dll_0x130003180_130003180_h8500.dll.c` (entry
  `dll_0x130003db0_130003db0_h8500.dll.c`).

## i51 - FUN_130003e70 @ 0x130003e70 (notify 0x13)

- Called from the notifier as `thunk_FUN_130003e70(*param_3, param_3[1], ...)`; the byte result is
  mapped to 1/-1 by `(x & 0xff) * 2 - 1`.
- Behavior: operand-output engine. It switches on the operand type byte `param_2[1]`:
  type 1 prints a register from the table at `*(outctx[0x4e]+0x38)`; types 2/7 resolve the operand
  (7 via `map_code_ea`, 2 via a call to the module's FUN_130003180), call
  `get_name_expr(&name, char@param_2[2] + outctx[0x1e], *param_2, value, qword@+0x10, 1)` and on
  failure report `+0x10(...,0xc9)` + `remember_problem(2, outctx[0x1e], 0)`, else print the name
  (tag-stripped and with tag 0x21 when the operand is a far data reference `qword@+0x10 > 0x7f`);
  type 3 prints SFR names from `PTR_DAT_130008b80[u16@+6]` (index 5 through the processor table);
  type 4 prints `0x40`, a register and `0x2b` then `+0x10(...,0xa0)`; type 5 prints keyword 0x23
  plus 0x30/0x31 according to flag bits 1/2 of `outctx+0xfc`; types 8/9/10 resolve a register
  number (`u16@+6 & 0xf8` mapped to `+0x20`, low 3 bits as bank), print it via `+0x48`, then either
  a resolved special name or a `get_name_expr` result (`+0x68` hex fallback, `+0x30` for low
  registers, tag 0x21 above 0x80), followed by keyword 0x2e (or 0x5f when `*(outctx[0x4f]+4)` bit 3)
  and the bank digit `+0x30`.
- Offsets: operand `+1` type, `+2`, `+6` register word, `+0x10` value, `+0x20`, `+0x21`; outctx
  `+0x1c` map context, `+0x1e` ea, `+0x4d`, `+0x4e` processor handle, `+0x4f` info block, `+0x5a`,
  `+0xfc` flag byte; vtable slots `+0x10`, `+0x18`, `+0x30`, `+0x48`, `+0x50`, `+0x68`.
- Trap paths: none - no `interr`/`swi`. An unrecognized operand type calls
  `FUN_130003350("out: %a: bad optype %d", outctx[0x1e], type)`, which is a `callui(0x18, 2, ...)`
  message box, not a process trap (the same helper prints the notifier's "cannot change processor
  mode" message).
- Uniqueness: no prior occurrence of 0x130003e70 in the report or any procs-body evidence file.
- Evidence: `decomp\i51\dll_0x130003e70_130003e70_i51.dll.c` and the message helper
  `dll_0x130003350_130003350_i51.dll.c` (entry `dll_0x130005150_130005150_i51.dll.c`).

## i960 - FUN_130002300 @ 0x130002300 (notify 0x13)

- Called from the notifier as `thunk_FUN_130002300(*param_3, param_3[1])`; the byte result is
  mapped to 1/-1 by `(x & 0xff) * 2 - 1`.
- Behavior: operand-output engine. It switches on the operand type byte `param_2[1]`:
  type 1 prints a register (`FUN_1300026a0(param_1, u16@+6)`); types 2/7 resolve `param_2[2]` with
  `FUN_130001950` and call `FUN_1300025e0(param_1, param_2, value, 1)`; type 4 first checks whether
  the operand is `is_off`/`is_stkvar`/`is_enum`/`is_stroff` (or has a non-zero `param_2[2]`) and if
  so reports `+0x10(...,0xc4)`, then falls through to type 3; type 3 prints `(` `)` around the
  register word at `+6` (slot `+0x18(0x28/0x29)`), and when `char@param_2+4` is not -1 prints
  `+0x18(0x5b)`, the register, and for a non-unit `param_2[0x21]` a scaled displacement
  (`+0x38(9)`, `+0x58(0x2a)`, `+0x60(x,10)`, `+0x40(9)`) before `+0x18(0x5d)`; type 5 (only for
  `*(param_1+0xf8) == 0x43`) tries slot `+0x70` with a copied descriptor and, on failure, prints
  `FUN_130002e70(outctx[0x4d])` with tag 0x22 when non-empty, else the generic printer.
- Offsets: operand `+1` type, `+4`, `+6` register word, `+0x10`, `+0x20`, `+0x21` scale; outctx
  `+0x1c`, `+0xf8`, `+0x268` (index 0x4d), `+0x270` (0x4e), `+0x2d0` (0x5a); vtable slots `+0x10`,
  `+0x18`, `+0x30`, `+0x38`, `+0x40`, `+0x58`, `+0x60`, `+0x70`.
- Trap paths: an operand type outside the handled set does not return - `interr(0x287d)` when no
  debugger is attached, otherwise `swi(3)`. 0x287d is not in the procs trap-code survey of F543
  (distinct from 0x2877, riscv, F523).
- Uniqueness: no prior occurrence of 0x130002300 in the report or any procs-body evidence file.
- Evidence: `decomp\i960\dll_0x130002300_130002300_i960.dll.c` (entry
  `dll_0x1300031f0_1300031f0_i960.dll.c`).

## Summary

- Six modules, six previously undocumented notifier callees: 78k0 operand-output engine
  (0x130003820, `interr(0x2792)`), c166 operand-line printer (0x130003a70), fr segment-name printer
  (0x130002460), h8500 section-name mapper (0x130003180), i51 operand-output engine (0x130003e70,
  message-box fallback), i960 operand-output engine (0x130002300, **new trap code 0x287d**).
- Trap inventory: 78k0 `interr(0x2792)`/`swi(3)` and i960 `interr(0x287d)`/`swi(3)` - both codes
  are new to the procs trap survey of F543. c166, fr, h8500 and i51 have no process trap in these
  bodies; i51 reports a bad operand type through a `callui` message box instead.
- Recurring shape at this depth: an outctx-vtable operand engine that dispatches on `op_t+1` and
  prints through `+0x18`/`+0x30` service slots (78k0, i51, i960), plus out-data printers that map a
  record byte at `+0xb8` or a segment name to a directive and append a `btoa64` offset (fr, h8500).
