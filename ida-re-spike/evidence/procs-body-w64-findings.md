# procs-body-w64 findings - deeper notifier callees of six processor modules

Worker: procs-body-w64. Scope: mc68k, sparc, ppc, arm, mips, riscv
(`C:\Program Files\IDA Professional 9.3\procs\*.dll`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w64\ghidra\` (one project per DLL), decompiled output in
`...\procs-body-w64\decomp\`, copied for review to `ida-re\evidence\procs-body-w64-decomp\`.

Method: each DLL imported with `-noanalysis`, then fully analyzed; LPH table and primary vtable
re-dumped with DumpQwords.java; the notifier (`vtable[0]`) and candidate callees decompiled by
address with DecompileSelected.java. Collision check: each chosen address was searched against the
report and all evidence files (`.md/.txt/.tsv/.json/.c`); none documents it - it appears only as a
call target inside the previously decompiled notifier. All addresses are image-base-relative
(PE base 0x130000000).

Cross-check: LPH[6] re-dumped for all six matches earlier entries (mc68k 0x13000b320,
sparc 0x130008fb0, ppc 0x1300226d0, arm 0x1300223a0, mips 0x13001c8e0, riscv 0x130012590), and in
all six the notifier is `vtable[0]`: mc68k 0x13000bae0 (table 0x130012428), sparc 0x1300095b0
(0x130010008), ppc 0x130024720 (0x13005eeb8), arm 0x130024870 (0x130060658),
mips 0x13001e4c0 (0x1300451a0), riscv 0x1300136c0 (0x130022a30).

## mc68k - `procs\mc68k.dll`, notify FUN_13000bae0 -> **FUN_13000c590** (case 0x5e)

- Behavior: registers the module's merge/tag handlers. One-time TLS init (guard
  FUN_13000ce74 under SRW lock DAT_130016278 / condvar DAT_130016270) fills three descriptor
  globals and registers the atexit destructor LAB_13000e0c0; then
  `create_std_modmerge_handlers(desc, DAT_130016230, &PTR_PTR_130016090, 0, 0)` and
  `create_nodeval_merge_handler(..., "number of the frame pointer register", DAT_130016230,
  "$ frame pointers", 0x41, 0x61c0, &local_78, 1)` register the merge callbacks.
- Offsets: module data `DAT_130016230`; netnode `$ frame pointers` with altval tag **0x41** and
  merge dispatch tag **0x61c0**; merge callback FUN_13000c8d0, callback table
  `PTR_LAB_130012820`; std-merge descriptor `PTR_PTR_130016090 = &PTR_FUN_1300127a0`; TLS wait
  state `DAT_13001626c`; globals 0x130016098/0x1300160a0/0x1300160a8 (string pointers
  `s_mc68k_1300127ec`, `s___mc68k_130012628`, `PTR_s_analysis_unsigned_ops_130012660`) and
  dwords 0x1300160b0 = 1, 0x1300160b8 = 0x100.
- Trap paths: none (no interr/swi); the TLS guard blocks on `SleepConditionVariableSRW` with an
  infinite timeout if another thread owns initialization.
- Evidence: `decomp\dll_0x13000c590_13000c590_mc68k.dll.c` (+ notifier
  `dll_0x13000bae0_13000bae0_mc68k.dll.c`).

## sparc - `procs\sparc.dll`, notify FUN_1300095b0 -> **FUN_130008410** (case 0x13, via thunk)

- Behavior: operand printer for one `op_t`-like record (`param_2`). Switches on the optype byte
  `param_2[1]` (0..7): case 0 returns a table-derived immediate; case 1 prints a register name
  from `insn.ops[param_2+6]`; cases 2/3 print register/immediate operands, appending a `+`
  separator and, for op type 3 with `param_2[0x20]`, a second register; case 5 maps small
  read/write counts to `PTR_s__n_reads_13000ec70`; case 7 special-cases itype 0xc with a local
  offset < 0xd; default resolves the target name; if no name exists it emits an address
  literal, calls **remember_problem(2, cur_ea, 0)**, otherwise prints the resolved name. ASI
  operands are named from `PTR_s__ASI_NUCLEUS_13000e5f0` / `PTR_s__ASI_IUSER_13000e560`
  (selected by byte +0xa0 of `param_1[0x4d]`).
- Offsets: `param_2`: +0 type byte, +1 optype, +6 u16 register/field, +8 value, +0x10 target ea,
  +0x20 second register. `param_1` outctx: vtable slots +0x10/+0x18/+0x30/+0x38/+0x40/+0x60/
  +0x68/+0x70; `param_1[0x1e]` cur ea, `[0x1f]` itype, `[0x4d]` module state, `[0x4e]` insn,
  `[0x4f]` module data, `[0x5a]` insn helper; flag dword +0xfc bits 10/11 select the ASI path.
- Trap paths: none (no interr/swi); unresolved names go through remember_problem(2,...).
- Evidence: `decomp\dll_0x130008410_130008410_sparc.dll.c` (+ notifier
  `dll_0x1300095b0_1300095b0_sparc.dll.c`).

## ppc - `procs\ppc.dll`, notify FUN_130024720 -> **FUN_130021020** (case 0x11, via thunk)

- Behavior: closes an operand-output record. It calls six tracked-register slots (stride 0x28,
  first at +0x109): if the "changed" byte is set and mask bit 8 is present in the paired dword
  (+0x10c...), it announces the register change via vtable +0x128; consecutive announcements are
  separated by vtable +0x18(0x2c) and +0x58(0x20). Then it emits a frame/segment annotation:
  reads `netnode_altval(module_netnode, param_1[0x1e], tag 0x341)`; -1 with +0xfc bit 0x200
  falls back to vtable +0x170; a valid target with flags & 0xc000 == 0 is printed (address +
  name, with a name lookup through FUN_1300235f0), otherwise stored at `param_1[0x13]`;
  finally an optional offset pair from `param_1[0x4f]+0x30` and `+0x150` is printed and
  vtable +0x78(-1) terminates.
- Offsets: outctx object: six (byte flag, dword mask) pairs at +0x109/+0x10c, +0x131/+0x134,
  +0x159/+0x15c, +0x181/+0x184, +0x1a9/+0x1ac, +0x1d1/+0x1d4; flags dword +0xfc; slots
  `[10]`=+0x50, `[0x13]`=+0x98, `[0x1e]`=+0xf0, `[0x4d]`=+0x268 (module object, +0x78 netnode),
  `[0x4f]`=+0x278; vtable slots +0x18/+0x30/+0x58/+0x68/+0x78/+0x120/+0x128/+0x138/+0x170.
- Trap paths: none (no interr/swi).
- Evidence: `decomp\dll_0x130021020_130021020_ppc.dll.c` (+ notifier
  `dll_0x130024720_130024720_ppc.dll.c`).

## arm - `procs\arm.dll`, notify FUN_130024870 -> **FUN_130020ce0** (case 0xe)

- Behavior: emits the ARM assembler `AREA` directive for one segment. Gets segment name/class,
  skips special segments (`is_spec_segm`), validates the name (`validate_name(...,6,1)`), reads
  `netnode "$ arm segflags" altval(seg_start, tag 0x141)`, emits `AREA <name>, <CODE|DATA>`,
  then conditional attributes: `, READONLY` (type 3 with perm bits == 4), `, READWRITE`
  (type 2 without), `, ABS` (addressing byte 0), `, ALIGN=%d` (encoded bits 10..14, or a
  default per segment type), `, COMMON` / `, COMDEF`, `, BASED <reg name>`, `, PIC`,
  `, REENTRANT`, `, HALFWORD`, `, INTERWORK`. Finally, when `getinf(0x2c) & 0x100` is set and
  the segment has a non-zero origin, it prints the origin offset (btoa64).
- Offsets: segment object `param_3`: byte +5 addressing mode, char +0x17 segment type,
  byte +0x29 (== 6 means common), byte +0x2a permission bits (&6 == 4), u16 +0x2c flags
  (0x100 = comdef, low 4 bits = based register index). `"$ arm segflags"` value: bit 9 based,
  bits 10..14 alignment code, 0x10 PIC, 0x20 REENTRANT, 0x40 HALFWORD, 0x80 INTERWORK.
  `param_1+0x10/+0x18` = processor/inf objects; inf field +4 bit 0 selects the plain-name path,
  `+0x30` = assembler syntax string, `+0x20` = default origin string.
- Trap paths: none (no interr/swi).
- Evidence: `decomp\dll_0x130020ce0_130020ce0_arm.dll.c` (+ notifier
  `dll_0x130024870_130024870_arm.dll.c`).

## mips - `procs\mips.dll`, notify FUN_13001e4c0 -> **FUN_130024f90** (case 0xbbf)

- Behavior: appends one serialized register-change set to a byte vector (`param_2`): marker
  byte 1, `pack_dd(id)`, `pack_dw(count)`, then for each 0x20-byte record
  `pack_dq(field0 - base)`, `pack_dq(-field1)`, `pack_dq(field2)`, `pack_dw((short)field3)`.
  Packing uses FUN_1300248d0 (dd) / FUN_130024970 (dw); the vector grows through
  FUN_13000b740/qvector_reserve and an overflow clamps the size to 0x7fffffffffffffff.
- Offsets: record header `param_1`: +0 dword register id, +8 record pointer, +0x10 count
  (u16 packed / qword loop bound); each record 0x20 bytes (four qwords); output vector
  `param_2` = {data +0, size +8, capacity +0x10}; `param_3` is subtracted from record field 0.
- Trap paths: none (no interr/swi).
- Evidence: `decomp\dll_0x130024f90_130024f90_mips.dll.c` (+ notifier
  `dll_0x13001e4c0_13001e4c0_mips.dll.c`).

## riscv - `procs\riscv.dll`, notify FUN_1300136c0 -> **FUN_130016db0** (case 0xbbc)

- Behavior: serializes one register-change set with FUN_130016e30 into a stack vector and
  stores it with `netnode_setblob(node, blob, size, key, tag 0x173)` on the module netnode;
  the buffer is freed afterwards. FUN_130016e30 writes marker 1, `pack_dd(header[3] dword =
  id)`, `pack_dw(header[1] = count)`, then per 0x20-byte record `pack_dq(f0 - base)`,
  `pack_dq(-f1)`, `pack_dq(f2)`, `pack_dw((short)f3)` (helpers FUN_130016950 / FUN_1300169f0 /
  FUN_1300094d0). Same blob format as the MIPS serializer above, with a different header
  layout.
- Offsets: module netnode at `param_2 + 0x98` (`$ riscv`); blob tag **0x173**, key `param_3`;
  vector {ptr, size, capacity} at stack locals -0x28/-0x20/-0x18; record header:
  [0] record pointer, [8] count, [0x18] id.
- Trap paths: none (no interr/swi).
- Evidence: `decomp\dll_0x130016db0_130016db0_riscv.dll.c`,
  `decomp\dll_0x130016e30_130016e30_riscv.dll.c` (+ notifier
  `dll_0x1300136c0_1300136c0_riscv.dll.c`).

## Cross-checks and summary

- All six notifiers are vtable[0]; LPH[6] values match the previously reported descriptor entries.
- The register-change blob format (marker 1, packed id/count, then packed record fields) is
  shared by MIPS and RISC-V; only the header layout differs (MIPS id at +0, count at +0x10;
  RISC-V id at +0x18, count at +8).
- No chosen callee contains an interr/swi trap; the only trap seen among the broader candidate
  set was in riscv FUN_130016600 (sentinel compare against 0x0555555555555555 followed by
  swi(3)), which was not selected.
