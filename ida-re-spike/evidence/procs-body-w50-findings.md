# procs-body-w50 findings - one deeper notifier callee for java, dalvik, cli, wasm, script, ia

Worker: procs-body-w50. Scope: for each of **java, dalvik, cli, wasm, script, ia** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's LPH[6] notifier
that no earlier wave documented as a subject, with behavior, offsets and trap paths. Nothing else.
All addresses are image-base-relative (PE base 0x130000000) and are per-DLL: an address that also
occurs in another procs DLL is a different function.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w50\ghidra-w50`
(project `proj-w50`), six DLLs imported `-noanalysis`, then analyzed per DLL and decompiled by
address with `ida-re\tools\ghidra-scripts\DecompileSelected.java` (8 GB heap, JDK 25). Output:
`zerg-work\procs-body-w50\decomp\<module>\`. Each chosen address was grepped case-insensitively
against the report and all `ida-re\evidence\*.md`; prior hits are listed per section and are all
in *other* DLLs.

| module | notifier | notify case | chosen callee | shape |
|---|---|---|---|---|
| java | FUN_1300080a0 | 0xb | **FUN_130001fc0** | post-decode instruction analyzer |
| dalvik | FUN_1300045d0 | 0xb | **FUN_130002370** | post-decode fixup / operand-slot walker |
| cli | FUN_13000a260 | 0x14, 0x16 | **FUN_1300021e0** | line-output helper with "$ cli" netnode read |
| wasm | FUN_13000af50 | 0x3b | **FUN_130006520** | branch-target namer over an RB-tree |
| script | FUN_1300020e0 | 0 (init path) | **FUN_130001070** | qstring assign |
| ia | FUN_130004330 | 0xb | **FUN_130003020** | operand applier over the slot counters |

## java - FUN_130001fc0 @ 0x130001fc0 (notify 0xb)

Post-decode analyzer for one instruction (`param_1` module, `param_2` insn_t).

- Looks up the opcode (`u16` insn+0x18) in the processor descriptor table via `ph = *(module+0x10)`:
  valid in `[ph+0x68, ph+0x6c)`, flags dword at `*(ph+0x70) + (opcode - ph+0x68)*0x10 + 8`; the
  result is cached at **module+0xc0** (0 when out of range).
- `insn+0x20 > 1` -> `remember_problem(0xc, ea, 0)` and, unless `get_flags_ex(ea,4)` bit 0xb is set
  (or ea == `*(module+0x811d)`), `append_cmt(ea, "Limited usage instruction", 0)`.
- opcode > 0xcd -> same problem report plus `"Undocumented instruction"`.
- operand type (`insn+0x29`) == 0 with `insn+0x48` != 0: negative -> `"Invalid local variable
  number"`; else `insn_add_dref(insn, insn+0x38, 0)` and, when `insn+0x48 & 2` and the target item
  is shorter than 2 bytes, a second dref to target+1.
- descriptor flag bits 0x100/0x200/0x400 apply operands at insn+0x28/+0x50/+0x78 through
  FUN_130001b30(...,1); bit 4 applies insn+0x28 with 0.
- `insn+0x49` (filler byte): negative -> invalid-local-variable comment; bit 0x40 -> `"Nonzero
  filler (warning)"`. Then the switch-target loop: count `insn+0x80`, base `insn+0x60`, case index
  from `insn+0x58 - 1`; opcode 0xab reads a dword base per case, else increments the index. Each
  target dword is added to `insn+8`, masked with `*(*(module+0x20)+0x10)`, and if it is below the
  code size at `module+0x8181`: `add_cref(ea, target + module+0x8185, 0x13)` and `"case %I64u"`
  comment at the target (0x20-byte buffer) when flags bit 0xb is clear.
- Fall-through `add_cref(ea, ea + insn+0x1a, 0x15)` when descriptor bit 0 is clear and (bit 1 is
  clear or `func_does_return(ea)`).
- Offsets: module `+0x10` ph, `+0x20` address-mask holder, `+0xc0` cached flags, `+0x811d` exempt
  EA, `+0x8181` code size, `+0x8185` code base; insn `+8`, `+0x10` ea, `+0x18` opcode, `+0x1a`
  length, `+0x20`, `+0x28/+0x50/+0x78` operand slots, `+0x29` operand type, `+0x38` operand
  value, `+0x48`, `+0x49`, `+0x58`, `+0x60`, `+0x80`.
- Trap paths: none - no `interr`/`swi`; all diagnostics go through remember_problem/append_cmt.
  Stack cookie DAT_130025140. Returns 1.
- Uniqueness: the only prior occurrence is unsp's notifier case 0x11 call line in w10 - a
  different DLL. Evidence: `decomp\java\dll_0x130001fc0_130001fc0_java.dll.c`.

## dalvik - FUN_130002370 @ 0x130002370 (notify 0xb)

Post-decode fixup for one instruction (`param_1` insn_t); returns 2.

- Descriptor flags of opcode (`insn+0x18`) at `ph+0x70`, stride 0x10; when none of `0x4001` is set,
  a fall-through cref `add_cref(ea, ea+len, 0x15)` is added.
- Opcode switch (range 0xb..0xe9): 0xb/0xc/0xd call FUN_1300027b0(ea, 2/4/1, table-base); 0xf, 0x10,
  0x11, 0x12, 0xe9 `set_name(ea, "locret", 0x13a1)`; 0x27 (fill-array-data) turns `insn+0x60` into
  data - `insn_add_dref`, name `arraydata_%a`, `create_data(target,0x10000000,2)`, and when the
  first word is 0x300 also the element-size word at +2, count dword at +4, comments
  `"Array definition; %u elements, each %u bytes"` and `"Array Contents"`, and
  `create_data(target+8, get_flags_by_size(width), width)`; 0x2c/0x2d call FUN_130002990 /
  FUN_130002b80.
- Eight operand slots at `insn+0x38 + i*0x28`: type byte at slot+0x29, 0 stops the walk; type 7 or
  0xc -> `add_cref(ea, slot value)`; type 9 or 0xb -> `insn_add_dref(insn, value, 0, 3)`.
- Opcode 0x2a/0x2b/7 with nonzero `insn+0x49` and flags bit 0xb clear: `"nonzero filler %X"`
  comment (0x400-byte buffer).
- Offsets: insn `+0x10` ea, `+0x18` opcode, `+0x1a` length, `+0x38` first operand slot (stride
  0x28), `+0x49`, `+0x60` array-data target. Stack cookie DAT_1300150c0.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: same relative address is documented for f2mc (w27, ana wrapper), z8 (w16, operand
  formatter) and spc700's vtable (w9) - all different DLLs. Evidence:
  `decomp\dalvik\dll_0x130002370_130002370_dalvik.dll.c`.

## cli - FUN_1300021e0 @ 0x1300021e0 (notify 0x14 and 0x16)

Called as FUN_1300021e0((longlong *)*param_3, (char)param_3[1]) for 0x14 and with 0 for 0x16;
`param_1` is the outctx.

- Clears bit 0x800 in the outctx dword at **+0x90**.
- Reads the private **"$ cli"** netnode through `*(outctx[0x4d] + 0x90)` (outctx+0x268 = module,
  module+0x90 = node): `netnode_altval(node, ea, 0x71)`; a nonzero value is passed to
  FUN_1300045f0(outctx, value).
- If FUN_130004530 returns 0 and the instruction word seen through outctx[0x5a] (insn pointer,
  +0x2d0) has `(word & 0x600) == 0x400` and `(word & 0xf0000000) == 0xb0000000` (Ghidra folds the
  insn read into the pointer value), calls vtable **+0xa0** with 0.
- `FUN_130002c10(outctx, get_item_end(ea))`: on failure, if `is_loaded(ea)` calls vtable
  **+0x150(outctx, param_2)**, else prints `DAT_13000dec0` via vtable **+0x80(..., -1)**.
- Offsets: outctx `+0x10` ea, `+0x90` flag dword, `+0x268` module, `+0x2d0` insn; vtable slots
  +0x80, +0xa0, +0x150; module `+0x90` netnode; netnode tag 0x71.
- Trap paths: none - no `interr`/`swi`; the unrecovered jumptable is an indirect call warning.

## wasm - FUN_130006520 @ 0x130006520 (notify 0x3b)

Branch-target namer (`param_1` module, `param_2` points at two qwords: range start, range end).

- Walks the RB-tree at **module+0x168** twice to get the lower bound of `param_2[0]` and the upper
  bound of `param_2[1]`, then iterates that node range. For every node whose key `node+0x20` is
  >= `param_2[0]` it builds the qstring `"L"` (byte 0x4c) + formatted value `*(uint *)(node+0x28)`
  (FUN_130006420, format DAT_13000e524) and calls `set_name(key, name, 0xa00)`; empty qstrings fall
  back to the empty literal DAT_13000e662. The qstring is freed after each name.
- Offsets: module `+0x168` tree head; node `+0x19` _Isnil byte, `+0x20` key EA, `+0x28` value.
  qstring record `+0` data, `+8` length, `+0x10` capacity.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: the address appears once in w26 only inside a data/jump-table address list for
  another DLL. Returns 1. Evidence: `decomp\wasm\dll_0x130006520_130006520_wasm.dll.c`.

## script - FUN_130001070 @ 0x130001070 (used by notify 0)

qstring assign (`param_1` qvector, `param_2` source, `param_3` length).

- Grows the vector when capacity `param_1[2]` < length+1 (`qvector_reserve(param_1, data,
  length+1, 1)`, data pointer stored back), sets **length `param_1[1] = length+1`** (the stored
  length includes the terminating NUL - unlike a plain string length), memmoves the bytes and
  writes the NUL at `data[length]`.
- Call sites in the notifier: case 0 stores the extlang error text into the qstring at
  **module+0x338** (`"This extlang cannot be used..."`, 0x6a bytes) and the script file name into
  **module+0x300**. FUN_1300010e0 also uses it to marshal a name into the type-7 idcv passed to
  the extlang.
- Offsets: qvector `+0` data, `+8` length (incl. NUL), `+0x10` capacity.
- Trap paths: none - no `interr`/`swi`; allocation failure is qvector_reserve / qalloc_or_throw,
  not a processor assertion.
- Uniqueness: zero prior occurrences in the report and evidence. Evidence:
  `decomp\script\dll_0x130001070_130001070_script.dll.c`.

## ia - FUN_130003020 @ 0x130003020 (notify 0xb)

Operand applier (`param_1` module, `param_2` insn_t); returns the final helper's value or 0.

- `FUN_1300031c0(module, &insn)` reads the first slot record and returns false when the insn has
  nothing to apply -> return 0. Descriptor flags of opcode `insn+0x18` (ph+0x68/0x6c/0x70, stride
  0x10) are inverted into **module+0x1470 = ~flags & 1**.
- Loops over up to five operand slots while the three type counters at **module+0xa0..0xa8** are
  nonzero: slot records for index < 3 are `insn + (index+1)*0x28`; for index >= 3 a synthetic
  record is built (`0: 2`, others 0) and filled by FUN_130001410. Each slot is applied with
  `FUN_130002c40(module, insn, record, index < *(int *)(module+0x8c))`, then the next slot is read
  with FUN_1300031c0 and the loop stops on failure.
- Finishes with `FUN_130002710(module, insn, record, param_4)` whose value is returned.
- Offsets: module `+0x10` ph, `+0x8c` slot limit, `+0xa0/+0xa4/+0xa8` type counters, `+0x1470`
  flag; insn `+0x18` opcode, operand records at stride 0x28.
- Trap paths: none - no `interr`/`swi`.
- Uniqueness: same relative address is z8's vtable method [1] (F457) - a different DLL. Evidence:
  `decomp\ia\dll_0x130003020_130003020_ia.dll.c`.

## Summary

Six previously undocumented notifier callees, one per module: java post-decode analyzer (module
+0xc0 descriptor cache, switch-case crefs), dalvik post-decode fixup (8 operand slots, array-data
materializer), cli line-output helper ("$ cli" altval tag 0x71), wasm branch-target namer
(module+0x168 RB-tree), script qstring assign (length includes NUL), ia operand applier (module
+0xa0 counters, +0x1470 flag). None of the six bodies contains an `interr` or `swi`; the only
diagnostics are remember_problem/append_cmt/set_cmt and printed messages.
