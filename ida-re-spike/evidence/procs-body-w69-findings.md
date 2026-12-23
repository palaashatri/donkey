# procs-body-w69 findings - one deeper notifier callee for java, dalvik, wasm, cli, script, ia

Worker: procs-body-w69. Scope: for each of **java, dalvik, wasm, cli, script, ia** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's LPH[6] notifier
that no earlier wave documented as a subject, with behavior, offsets and trap paths. Nothing else.
All addresses are image-base-relative (PE base 0x130000000) and per-DLL: an address that also
occurs in another procs DLL is a different function.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w69\ghidra-w69`
(project `proj-w69`), six DLLs imported `-noanalysis`, analyzed per DLL, then decompiled by address
with `ida-re\tools\ghidra-scripts\DecompileSelected.java` (8 GB heap, JDK 25). Notifier bodies were
re-decompiled first to read the call sites; output under `zerg-work\procs-body-w69\decomp\<module>\`.
Each chosen address was grepped case-insensitively against the report and every
`ida-re\evidence\*.md`; prior hits are listed per section and are all in *other* DLLs (or noted).

| module | notifier | notify case | chosen callee | shape |
|---|---|---|---|---|
| java | FUN_1300080a0 | 0xd | **FUN_1300097b0** | conditional outctx message emitter |
| dalvik | FUN_1300045d0 | 0x33 | **FUN_130004050** | qstring vformat helper |
| wasm | FUN_13000af50 | 0x35 | **FUN_130009090** | opcode-name -> qstring resolver |
| cli | FUN_13000a260 | 0x2b | **FUN_130001990** | decode-and-return-length probe for opcode 0xb1 |
| script | FUN_1300020e0 | 0 (init) / 1 (term) | **FUN_130002ca0** | extlang idcv call wrapper |
| ia | FUN_130004330 | 0xc | **FUN_130003460** | two-slot vtable command pair |

## java - FUN_1300097b0 @ 0x1300097b0 (notify 0xd)

Call site: notifier `FUN_1300080a0` case 0xd - `FUN_1300097b0(module, *param_3)`; return ignored.

- Behavior: reads the sub-object at **module+0x18**, then its flag byte at **+4**: when bit 0 is
  **clear**, calls vtable slot **+0x80** of the object `param_2` with
  `(param_2, &DAT_13001e5b4, 0)` (the outctx-style print slot with a data literal and a 0 flag -
  the same +0x80 slot other modules use for line output); when bit 0 is set it prints nothing.
  Pure output gate, no state change, no allocation.
- Offsets: module `+0x18` sub-object, sub-object `+4` flag byte bit 0; callee object vtable
  `+0x80`; literal `DAT_13001e5b4`.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: zero occurrences of 0x1300097b0 in the report and all evidence. (The sibling case
  0x12 callee FUN_1300068c0 was also checked and is likewise undocumented.)
- Evidence: `decomp\java\dll_0x1300097b0_1300097b0_java.dll.c`.

## dalvik - FUN_130004050 @ 0x130004050 (notify 0x33)

Call site: notifier `FUN_1300045d0` case 0x33 - `FUN_130004050(qvec, &DAT_130010de0, param_3[2]-2,
param_4)` on either a stack qvector or `*param_3`; then `len-1` (0 when empty) is returned.

- Behavior: qstring formatter (`qvector` at param_1). If the vector already owns data
  (`*param_1 != 0`) it zeroes length, `qfree`s the data, clears data/length/capacity. Then
  `qvsnprintf(0, 0, fmt, va)` computes the required length; when non-zero it reserves
  `length+1` bytes (`qvector_reserve`), stores **length = n+1 (the NUL is included)** and
  formats into the buffer with a second `qvsnprintf`. Returns the vector.
- Offsets: qvector `+0` data, `+8` length (incl. NUL), `+0x10` capacity.
- Trap paths: none - no `interr`/`swi`; allocation failure is qvector_reserve/qalloc_or_throw.
- Uniqueness: zero occurrences of 0x130004050 in the report and all evidence. The same
  length-includes-NUL convention is documented for script's FUN_130001070 (w50).
- Evidence: `decomp\dalvik\dll_0x130004050_130004050_dalvik.dll.c`.

## wasm - FUN_130009090 @ 0x130009090 (notify 0x35)

Call site: notifier `FUN_13000af50` case 0x35 - `FUN_130009090(module, *param_3,
param_3[1])`; its int result is returned to the kernel.

- Behavior: opcode-name resolver. Looks the opcode up with
  `strarray(&DAT_130012f70, 0x227, *(u16 *)(insn + 0x18))` - a **551-entry** name table; if the
  name exists and is non-empty it assigns it to the qstring `param_2` (`FUN_130006290`,
  data/length from `strlen`), otherwise it only zeroes the qstring length (`param_2[1] = 0`).
  Returns 1 when `param_2` is non-null and its length is at least 2, else 0.
- Offsets: insn `+0x18` opcode (u16); qstring `+0` data, `+8` length; name table
  `DAT_130012f70` with count 0x227.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: zero occurrences of 0x130009090 in the report and all evidence.
- Evidence: `decomp\wasm\dll_0x130009090_130009090_wasm.dll.c`.

## cli - FUN_130001990 @ 0x130001990 (notify 0x2b)

Call site: notifier `FUN_13000a260` case 0x2b - `FUN_130001990(*param_3)`; the 16-bit result is
returned as the notifier's value.

- Behavior: decodes the instruction at the given EA into a local `insn_t` (`FUN_1300013c0`
  initializer, then `decode_insn`). If the decode fails (`< 1`) or the decoded opcode field is not
  **0xb1**, returns 0; otherwise returns the 16-bit field right after the opcode - the instruction
  **length at insn+0x1a**. So the notification yields the instruction size only for CIL opcode
  0xb1, else 0. (The same opcode 0xb1 is separately special-cased by the notifier's case 0x20
  callee FUN_1300018f0, which scans back over up to 8 zero words from the EA.)
- Offsets: local insn record based at `local_188`, opcode checked at `+0x18`, returned field at
  `+0x1a`; stack cookie `DAT_1300110c0`.
- Trap paths: none - no `interr`/`swi`; a failed decode is a silent 0.
- Uniqueness: zero occurrences of 0x130001990 in the report and all evidence.
- Evidence: `decomp\cli\dll_0x130001990_130001990_cli.dll.c`.

## script - FUN_130002ca0 @ 0x130002ca0 (notify 0 init and 1 term)

Call site: notifier `FUN_1300020e0` - four times in case 0 for `_get_idp_notifier_addr`,
`_get_idp_notifier_ud_addr`, `_get_idb_notifier_addr`, `_get_idb_notifier_ud_addr` (context
`module+0x318`, output `module+0x338`, scratch idcv) and once in case 1 for `notify_term`.

- Behavior: extlang idcv call wrapper `(ctx, name, out_idcv, arg, extra, scratch_idcv)`. When the
  global extlang object **DAT_130008140** is null it traps. It prepares a local idcv
  (`type = 2`, remaining fields zeroed) or uses the caller's scratch idcv, then dispatches by
  context: `ctx == 0` -> vtable slot **+0x38(0, name, extra, arg, out_idcv)**; otherwise
  **+0x68(idcv, ctx, name, extra, arg, out_idcv)**. The local idcv is freed and the callee's byte
  result returned.
- Offsets: global extlang `DAT_130008140`, vtable slots `+0x38`/`+0x68`; idcv `+0` type byte,
  `+8/+0x10/+0x18` value fields; module `+0x318` ctx, `+0x338` out idcv.
- Trap paths: `interr(0xfd)` when DAT_130008140 is null, with the usual `under_debugger` branch
  (attached -> `swi(3)`). 0xfd is a new code for the trap survey and a sibling of 0xfb in
  FUN_130002c20 (w30) - the small-code extlang trap family.
- Uniqueness: no section ever documented it. Prior mention: procs-body-w22 line 118 lists the
  four call sites of 0x130002ca0 by name only (no behavior/offsets). The only other numeric hit is
  xtensa's decode front-end at the same relative address in w41 - a different DLL.
- Evidence: `decomp\script\dll_0x130002ca0_130002ca0_script.dll.c`.

## ia - FUN_130003460 @ 0x130003460 (notify 0xc)

Call site: notifier `FUN_130004330` case 0xc - `FUN_130003460(*param_3)`; return ignored.

- Behavior: two fixed vtable operations on the object: first slot **+0x168(obj, 0xf, 0, 0)** -
  a command-style call with the constant 0xf and two nulls - then slot **+0x98(obj)** (a
  one-argument call; Ghidra could not recover the jumptable behind it and treats the indirect
  jump as a call). No fields of the object are read or written directly here; the effect lives in
  the two virtual methods.
- Offsets: vtable `+0x168` (args 0xf, 0, 0), `+0x98`.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: zero occurrences of 0x130003460 in the report and all evidence.
- Evidence: `decomp\ia\dll_0x130003460_130003460_ia.dll.c`.

## Summary

Six previously undocumented notifier callees, one per module: java conditional outctx message
emitter (module+0x18 flag bit), dalvik qstring vformat (length includes NUL), wasm opcode-name to
qstring resolver over a 551-entry table, cli decode-and-return-length probe for opcode 0xb1,
script extlang idcv call wrapper (trap 0xfd), ia fixed two-slot vtable command pair. Only the
script wrapper carries a trap (`interr(0xfd)` + `swi(3)` under a debugger); the other five are
trap-free.
