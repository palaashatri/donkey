# procs-body-w41 findings - one deeper notifier callee for pdp11, s390, hppa, sparc, xtensa, tricore

Worker: procs-body-w41. Scope: for each of **pdp11, s390, hppa, sparc, xtensa, tricore** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's LPH[6] notifier
that no earlier procs-body wave documented, with its behavior, offsets and trap paths. All
addresses are image-base-relative (PE base 0x130000000, so the same numeric address in another
procs DLL is unrelated code).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w41\ghidra`
(project `w41`); the six DLLs imported with `-noanalysis` in one batch, then analyzed per DLL and
decompiled by entry address with a private `DeepOne.java` (entry plus every direct callee).
Outputs under `zerg-work\procs-body-w41\decomp\<module>\`, logs under `...\logs\`. The HPPA
call-site offsets below were additionally checked against raw disassembly (`DisasmRange.java`).

| module | notifier | notify case | chosen callee | role |
|---|---|---|---|---|
| pdp11 | FUN_1300031c0 | 0x4b | **FUN_130003640** | PDP-11 F/D float <-> 80-bit extended converter |
| s390 | FUN_1300043e0 | 0x2e | **FUN_130003140** | operand predicate (type 0xf field, kinds 3/4) |
| hppa | FUN_130008070 | 0x3b | **FUN_1300038b0** | prologue frame auto-detector (+ netnode tag 0x141) |
| sparc | FUN_1300095b0 | 3000, 5/0x56 | **FUN_130009f40** | ioport-record vector truncate/free |
| xtensa | FUN_1300076f0 | 10 | **FUN_130002ca0** | instruction decode front-end (format classes) |
| tricore | FUN_13001a480 | 0x3f0 | **FUN_130017e50** | register-name -> value/dtype/size resolver |

## pdp11 - FUN_130003640 @ 0x130003640 (notifier FUN_1300031c0, case 0x4b)

- Call site: case 0x4b - `uVar6 = FUN_130003640((ushort *)*param_3, (undefined8 *)param_3[1],
  *(ushort *)(param_3 + 2)); return (longlong)(int)uVar6;` - (input words, output record,
  format word). The result is returned as the notify result verbatim.
- Behavior: PDP-11 F/D floating-point <-> extended conversion, dispatched on the format word:
  - cases 0/1/3 (PDP-11 float -> extended): `uVar5 = *param_1` (first PDP-11 word); sign =
    `(short)uVar5 >> 0xf`; exponent field `uVar5 & 0x7f80`. Zero exponent with the sign bit set
    writes the constant pair at 0x130006220/0x130006228 (dumped:
    0x0000000000000000 / 0xffffc00000000000) into the 16-byte output and returns 1. Zero exponent
    with a clean sign scans the `param_3` following words (first masked 0x7fff, then 0xffff) and
    returns `0xfffffffd` (-3) if any bit is set. A non-zero exponent builds the 24-bit mantissa
    `CONCAT22(uVar5, ((uVar5 & 0x7f80) >> 7) + 0x3f7e) & 0x7fffff | 0x800000` (the PDP-11 exponent
    rebased by +0x3f7e), copies the remaining words after the mantissa and calls
    `eshift(&local_38, 0xfffffff8)`. Both paths finish with `emovo(&local_38, param_2)` and
    return 1.
  - cases 8/9/0xb (extended -> PDP-11 float): `emovi(param_2)` splits the extended input into the
    internal record (sign at `local_38`, mantissa at `local_36`, exponent word); `param_3 & 3` is
    the number of extra PDP-11 words. Exponent 0x7fff is the infinity/NaN marker: the target is
    cleared and only the sign word 0x8000 is written. Otherwise `local_48 = 0x38` (56-bit
    precision) and `emdnorm(&local_38, 0, 0, exp - 0x3f7e)` normalizes; a failed normalize or
    exp > 0xfe returns `0xfffffffe` (-2). On success it packs `*param_1 =
    -(ushort)(local_38 != 0) & 0x8000 | exp << 7`, shifts 8 bits, ORs the low 7 mantissa bits and
    copies up to `param_3 & 3` more words; returns 1.
  - any other format word returns `0xffffffff` (-1).
- Offsets: `param_1` = u16 PDP-11 words (word 0 carries sign/exponent/mantissa-high bits);
  `param_2` = the 16-byte 80-bit extended record (the format of the ida.dll helpers, F179);
  `param_3` = format selector (0/1/3 float in, 8/9/0xb extended in, low 2 bits extra-word count
  out). Internal record: sign short at `local_38`, 8-byte mantissa at `local_36` (+2), precision
  control `local_48 = 0x38`.
- Cross-link: the extended-precision primitives are NOT local - pdp11.dll imports them from
  `ida.dll`: local thunks `emovo` 0x130003bbd, `emovi` 0x130003bc3, `eshift` 0x130003bc9,
  `emdnorm` 0x130003bcf (external symbols in namespace `IDA.DLL`). Their engine
  bodies are already in the report (F179: `emdnorm` 0x1003c9100, `emovi` 0x1003c9480,
  `emovo` 0x1003c94f0; F181: `eshift` 0x1003c96f0). This converter is the PDP-11 format adapter
  around the engine's shared IEEE extended arithmetic.
- Trap paths: no `interr`/`swi`; the only fault path is the stack cookie `DAT_1300080c0`
  (`__security_check_cookie`). Numeric failures are the return codes -1/-2/-3.
- Uniqueness: 0x130003640 was named once in procs-body-w31 only as a **rejected candidate**
  (dropped because it returns error codes instead of trapping) - no behavior documented there.
  The other numeric mention (w7, `Sub-table 0x130033f78 ... [0] = FUN_130003640`) is a different
  procs DLL. No prior behavioral entry.
- Evidence: `decomp\pdp11\dll_130003640_FUN_130003640.c` (entry
  `dll_1300031c0_FUN_1300031c0.c`).

## s390 - FUN_130003140 @ 0x130003140 (notifier FUN_1300043e0, case 0x2e)

- Call site: case 0x2e - `puVar1 = (undefined4 *)*param_3; uVar3 = FUN_130003140(param_3[1],
  param_3[2]); *puVar1 = (int)uVar3; return 1;` - the boolean is stored through the first argument
  and the notifier always returns 1.
- Behavior: operand predicate. Returns 1 only when the operand record's u16 field at `+6` equals
  0xf AND its type byte at `+1` is 3 or 4; otherwise 0. The first argument (the module object) is
  not used. In S390 terms it recognizes the register-field operand form with field value 15.
- Offsets: operand record `+1` type byte, `+6` u16 register/field word; result dword written
  through `param_3[0]`.
- Trap paths: none - straight-line compares with two return values, no `interr`/`swi`.
- Uniqueness: no prior occurrence of 0x130003140 in the report or any `ida-re\evidence` file.
- Evidence: `decomp\s390\dll_130003140_FUN_130003140.c` (entry `dll_1300043e0_FUN_1300043e0.c`).

## hppa - FUN_1300038b0 @ 0x1300038b0 (notifier FUN_130008070, case 0x3b)

- Call site: case 0x3b (analyzer service) - `FUN_1300038b0(param_1, (longlong *)*param_3); break;`
  (result unused).
- Behavior: prologue frame auto-detector. Starting at `*param_2` (the function EA) it decodes up
  to 16 dwords at 4-byte stride (`decode_insn` into a 0x150-byte insn record). For each word: if
  the instruction is itype 0x8d with the op1 u16 field equal to 0x1e, it records the op2 u16 field
  as a size candidate. It stops when the raw dword matches `(d & 0xfc000000) == 0x6c000000` (the
  HPPA gate/branch dword class); otherwise it advances and, after 16 words, returns 0 (the
  decompiler's odd `(uVar1 & 0xfc000000) >> 8 << 8` return is an artifact - the raw code is
  `XOR AL,AL; JMP epilogue`).
  On a gate: if the candidate is non-zero it writes it as an 8-byte value to the module netnode
  `*(param_1 + 0x78)` keyed by the EA with tag 0x141 (`netnode_supset`); then
  `add_frame(param_2, <op2 value qword>, 0, 0)`.
- Offsets (verified in disassembly): decoded insn base at `RSP+0x40`; itype `+0x18`; op1 u16
  field `+0x2e` (op1+6); op2 u16 field `+0x56` (op2+6); op2 value qword `+0x60` (op2+0x10);
  module netnode handle `+0x78`; netnode tag `0x141`; gate mask/constant `0xfc000000` /
  `0x6c000000`.
- Trap paths: no `interr`/`swi`; the only fault path is the stack cookie `DAT_1300110c0`.
- Uniqueness: no prior occurrence of 0x1300038b0 in the report or any `ida-re\evidence` file.
- Evidence: `decomp\hppa\dll_1300038b0_FUN_1300038b0.c` (entry
  `dll_130008070_FUN_130008070.c`; raw disassembly `logs\hppa-disasm.log`).

## sparc - FUN_130009f40 @ 0x130009f40 (notifier FUN_1300095b0, cases 3000 and 5/0x56)

- Call sites: case 3000 (`device-name netnode_supset ... FUN_130009f40(module+0x80, 0) ...
  read_ioports(...)`) and case 5/0x56 (same reset before re-reading the ioports config). In both,
  the vector at `module+0x80` is emptied and then refilled from the configuration.
- Behavior: truncating destructor of the ioports record vector `{data +0, count +8, cap +0x10}`
  (function shape `param_1 = vector, param_2 = new count`). For every record from `param_2` to the
  current count it frees the three owned sub-vectors and then sets `count = param_2` (both
  branches just store `param_2`; when it is >= count nothing is freed).
  A record is 0x58 bytes: owned vector at `+8` (data/len/cap at +8/+0x10/+0x18), at `+0x20`
  (+0x20/+0x28/+0x30) and at `+0x38` (+0x38 data, +0x40 count, +0x48 cap). The `+0x38` vector's
  elements are 0x30 bytes and each owns two more vectors: at element `+0` (+0/+8/+0x10) and at
  element `+0x18` (+0x18/+0x20/+0x28). Every non-null pointer is freed and all three fields of
  its triple are zeroed.
- Offsets: vector header as above; record stride 0x58; sub-record stride 0x30; the same record
  stride 0x58 matches the ioports table documented in F428's SPARC notify notes.
- Trap paths: none - no `interr`/`swi`, no stack cookie in this body.
- Uniqueness: no prior occurrence of 0x130009f40 in the report or any `ida-re\evidence` file.
- Evidence: `decomp\sparc\dll_130009f40_FUN_130009f40.c` (entry
  `dll_1300095b0_FUN_1300095b0.c`).

## xtensa - FUN_130002ca0 @ 0x130002ca0 (notifier FUN_1300076f0, case 10)

- Call site: case 10 (instruction decode/ana) - `uVar4 = FUN_130002ca0(param_1, *param_3);
  return (longlong)(int)CONCAT62(extraout_var_00, uVar4);` - returns the decoded instruction
  size (or 0).
- Behavior: decode front-end.
  1. Fetches the first byte (`insn_get_next_byte`). If `getinf_flag(3,0x20)` is set the format
     class is the high nibble of that byte, else the low nibble.
  2. Looks the class up in the 16-dword table at `&DAT_130013000`: class value 2 = two-byte
     opcode (reads one more byte, opcode = `CONCAT11(second, first)`); class 3 = three-byte
     opcode (reads two more, `CONCAT21(CONCAT11(third,second), first)`); any other class
     returns 0.
  3. Finds the opcode descriptor with `FUN_130002ef0(table, opcode, module+0x254)` - table
     `&DAT_13000a3c0` for class 2, `&DAT_13000a580` for class 3; `module+0x254` is the option
     mask (F428/F468). A null descriptor returns 0.
  4. If `getinf_flag(3,0x20)` it normalizes the opcode with `FUN_130002a50(opcode, desc[6], 1)`.
  5. Writes `desc[0]` (itype) to `insn+0x18` and calls the descriptor callback `desc[0xc]`
     (qword at record +0x18) as `callback(*(module+0x20), insn, opcode)`.
  6. Windowed-register fixups, only when `module+0x259` != 0: itype 0x2e becomes 0x73 (when the
     qword at `+0x80` - op3+8 - is 0, taking the byte at `+0xa8` - op4+8); itype 0xad becomes 0x74
     the same way; itype 0x4f becomes 0x4e when the u16 fields at `+0x2e`/`+0x56`/`+0x7e` are all
     equal (and clears the type bytes `+0x29`/`+0x51`/`+0x79`), or 0x42 when only `+0x56` ==
     `+0x7e` (clears `+0x79`). For 0x2e/0xad it then sets `+0x79 = 5`, `+0x7d = 1`,
     `+0x80 = (1 << (byte & 0x1f)) - 1` and `+0xa1 = 0` - the windowed call/return forms.
  7. Returns the instruction size at `insn+0x1a`.
- Offsets: insn `+0x18` itype, `+0x1a` size, `+0x29`/`+0x51`/`+0x79` op type bytes,
  `+0x2e`/`+0x56`/`+0x7e` op u16 fields, `+0x80` op3+8, `+0xa1` op4+1, `+0xa8` op4+8 (op records
  at +0x28/+0x50/+0x78/+0xa0); module `+0x20` API handle (F414: get_eah), `+0x254` option mask,
  `+0x259` windowed-register option; descriptor `+0` itype u16, `+0xc` u16, `+0x18` callback
  qword.
- Trap paths: none - no `interr`/`swi`; every failure is a 0 return.
- Uniqueness: no prior occurrence of 0x130002ca0 for xtensa; the only numeric hit (w22) is the
  script module's extlang resolver - a different DLL.
- Evidence: `decomp\xtensa\dll_130002ca0_FUN_130002ca0.c` (entry
  `dll_1300076f0_FUN_1300076f0.c`).

## tricore - FUN_130017e50 @ 0x130017e50 (notifier FUN_13001a480, case 0x3f0)

- Call site: `if (param_2 == 0x3f0) { uVar15 = FUN_130017e50(param_1, (ulonglong *)*param_3,
  (uint *)param_3[1], (char *)param_3[2]); return (uVar15 & 0xff) * 2 - 1; }` - 0x3f0 is a high
  notify code, extending the wide-code space already seen with 0x7d1/0xbba/0x7df (F570).
- Behavior: register-name resolver. Given a name it walks the static table
  `PTR_DAT_13001fb80 .. DAT_13001fcd0` (0x150 bytes, 0x10-byte records) with `_stricmp`:
  record `+0` name pointer, `+8` dword register index/value, `+0xc` dtype byte. On a match:
  if `param_3` (out size mask) is non-null it calls `get_dtype_size(dtype)` and writes
  0x200000 (< 8 bytes), 0x400000 (8..0xf) or 0x800000 (>= 0x10); if `param_2` (out qword) is
  non-null it writes the register-name pointer `ph[0x38][index]`; returns 1.
  Fallback when the name is non-empty: linear `_stricmp` over the ph register-name array
  (`ph+0x38`, count `ph+0x40`); on a match dtype is 2 and the same output code runs.
  Returns 0 when nothing matches.
- Offsets: module `+0x10` = ph; ph `+0x38` name array, `+0x40` name count; static record stride
  0x10 with `+0`/`+8`/`+0xc` fields; out parameters `param_2` (value) and `param_3` (size mask).
- Trap paths: none - no `interr`/`swi` (only `_stricmp` and `get_dtype_size`).
- Uniqueness: no prior occurrence of 0x130017e50 in the report or any `ida-re\evidence` file.
- Evidence: `decomp\tricore\dll_130017e50_FUN_130017e50.c` (entry
  `dll_13001a480_FUN_13001a480.c`).

## Summary

- Six modules, six previously undocumented notifier callees: pdp11 float converter
  (0x130003640, error-code returns, imports the ida.dll ES/EM helpers), s390 operand predicate
  (0x130003140), hppa frame auto-detector (0x1300038b0, netnode tag 0x141), sparc ioport-vector
  truncating destructor (0x130009f40), xtensa decode front-end (0x130002ca0), tricore
  register-name resolver (0x130017e50, notify 0x3f0).
- Trap inventory: none of the six contains `interr`/`swi`; the only fault paths are stack cookies
  (pdp11 `DAT_1300080c0`, hppa `DAT_1300110c0`) and the pdp11 converter's numeric return codes
  (-1/-2/-3).
- Cross-links: pdp11's converter ties the procs module to the engine's extended-precision float
  exports (F179/F181); sparc's record layout (0x58) matches the ioports records of F428; tricore's
  0x3f0 extends the notify-code map of F519/F570.
