# procs-body-w4 findings - one level deeper in six processor init chains

Worker: procs-body-w4. Scope: the LPH[6]-init callees recorded in F414 for hppa, s390, sparc,
xtensa, tricore, riscv (all under `C:\Program Files\IDA Professional 9.3\procs\`). Private
Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w4\ghidra` (procs-body-w4),
decompiled output under `C:\Users\palaa\code\zerg-work\procs-body-w4\decomp\` and logs
`...\log2-*.log` / `...\log3-*.log`.

Method: all six DLLs imported with -noanalysis into one private project, analyzed, then
DecompileSelected.java by address for the target and its callees; data tables dumped with
DumpQwords.java. All addresses are image-base-relative (PE base 0x130000000).

Common result: every target is the module's event/option machinery. The notify dispatchers
switch on the same event-code contract seen in F416 (`case 0` registers the module netnode and
its fixup/refinfo or encoding tables, `case 1` reverses that, `case 4` handles segment/device
setup, `case 8` the options dialog, `case 0x60` the netnode-supval event conversion), and each
0x38-byte fixup record in the tables has the shape
`{len 0x38, format-string ptr, {dword width, dword mask}, {dword 0x40, 0}, callback pair}`
with the registered refinfo index ORed with 0x40 written back into the record.

## SPARC - fixup FUN_130009470 (plus init FUN_130008fb0, notify FUN_1300095b0, dtor FUN_1300091d0)

- FUN_130009470 is the apply callback of the fixup record at obj+0xb0 (spec
  "LO10low-order 10 bits", &DAT_13000ff58): `u = get_dword(ea); put_dword(ea,
  ((ctx+0x20)+(ctx+0x18)) & 0x3ff | u & 0xffffe000); return 1` - a 10-bit PC-relative field
  patcher that keeps the upper 22 bits.
- Registration (notify case 0): record at +0xe8 registered first -> u16 +0x120; record at +0xb0
  second -> u16 +0x122; register_custom_refinfo(&DAT_13000feb8) -> dword +0x124;
  register_custom_refinfo(&DAT_13000ff20) -> +0x128; then +0x100 = fe b8 index|0x40 and
  +0xc8 = ff20 index|0x40.
- Record A (+0xb0): {0x38, "LO10", {6, 0xd04}, {0x40, 0}, 0, 0, FUN_130009470}.
  Record B (+0xe8): {0x38, "HI22high-order 22 bits of low-order word", {6, 0xa2004},
  {0x40, 0}, {0x30009360, 1}, {0, 0}, 0} - no apply callback of its own.
  Refinfo &DAT_13000feb8 = {0x38, &DAT_13000fef0, "high-order 22 bits of low-order word", 0, 0,
  LAB_130008ed0, LAB_130008f20}; &DAT_13000ff20 = {0x38, &DAT_13000ff58, ...}.
- Notify FUN_1300095b0 (vtable[0]): netnode "$ sparc" at obj+0x78. Case 0 registers the tables;
  case 1 unregisters them, frees the ioports object at +0x80 and clr_module_data(DAT_1300131e0);
  case 2 stores the subtarget at +0xac and mirrors it into setinf_flag(3,0x20,...); case 4
  set_name()s mapped addresses from the ioports table (0x58-byte records); cases 5/0x56 restore
  altval tag 0x41 (option flags -> u16 +0xa0) and supval tag 0x53 (ioports config filename ->
  read_ioports); 0x56 additionally matches the processor name against the string list at
  *(*(obj+0x10)+0x18) and TRAPS: interr(0x2860) when the list is exhausted, swi(3) instead
  under a debugger; case 3000 netnode_supset(obj+0x78, -1, filename, 0) then re-reads the
  ioports; case 0x60 one-time TLS init of two conversion descriptors (tags 0x53, 0x241) then
  cvt64_node_supval_for_event(...,2).
- vtable[1] FUN_1300091d0 is the destructor: vtable -> PTR_LAB_13000fff8, remove_event_listener,
  qfree unless flags&4. Init fields not in F414: u16 +0xa0 = 2, qword +0xa8 = 1, +0xac = 0,
  dword +0x108 = 0x30009360, +0x10c = 1.

## HPPA - notify FUN_130008070

- Netnode "$ hppa" at obj+0x78 (case 0 and 0x5f). Case 0: netnode_check; setinf_flag(3,0x20,1);
  read_ioports(obj+0x80, 0, "hpux.cfg", 0); builds a 0x80-byte fixup block holding two 0x38-byte
  records. Record A (+0): {0x38, "L21", {6,4}, {0x40,0}, {0,0}, FUN_130007f00,
  FUN_130007f50}. Record B (+0x38): {0x38, "R11low-order 11 bits", {6,4}, {0x40,0}, {0,0},
  FUN_130008a40, FUN_130008ac0}. register_custom_fixup(A) -> u16 +0x70, (B) -> +0x72;
  register_custom_refinfo(&DAT_13000d298) -> +0x74; (&DAT_13000d300) -> +0x78; then record
  dwords +0x18 and +0x50 = refinfo|0x40.
- Callback semantics: FUN_130007f00 extracts HPPA's split branch field (bits 0x3000, 0xffe,
  0xc000, 0x7c000) and FUN_130007f50 writes it back as (target) with the 0xffe00000 upper bits
  preserved; FUN_130008a40 extracts the 14-bit load/store displacement (sign-extends unless
  the PSW W bit - bit 1 of module flags +0x98 - is on, where it XORs bits [0xe:0xd] with 3) and
  FUN_130008ac0 writes it back, masking 0xffffc000 or 0xffff0000 depending on the same W bit.
  Both apply callbacks read the module object via get_module_data(DAT_1300111e0).
- Refinfo records: &DAT_13000d298 = {0x38, "L21", "right-justified, high-order 21 bits", 0, 0,
  LAB_130007b50, LAB_130007ba0}; &DAT_13000d300 = {0x38, "R11", "low-order 11 bits", 0, 0,
  LAB_130007bc0, LAB_130007c10}.
- Case 1 unregisters both fixups/refinfos, frees the block and the ioports object, then
  clr_module_data(DAT_1300111e0). Case 4 selects the register-name table PTR_DAT_13000dc40 vs
  PTR_DAT_13000d360 from bit 2 of +0x98 and stores option flags as netnode_supset(obj+0x78, -1,
  &flags, 8, 0x41). Case 5/0x56 restores them with netnode_altval(...,0x41) then calls
  FUN_130008c70, which resolves the DP register: netnode_check("$ got") -> altval(node,0) ->
  node2ea(v-1) -> +0xa0, else get_name_ea("_GLOBAL_OFFSET_TABLE_"), else the ".got" segment,
  printing "DP is assumed to be %08a". Case 8 parses HPPA_SIMPLIFY (bit 0), HPPA_PSW_W (bit 1),
  HPPA_MNEMONIC (bit 2). Case 0x60 TLS-inits one supval conversion descriptor (node obj+0x78,
  tag 0x241, -1 sentinel) and calls cvt64_node_supval_for_event(...,1).
  No trap path in this dispatcher.

## S390 - notify FUN_1300043e0

- The one dispatcher with NO netnode of its own: it never calls netnode_check/supset. Case 0
  calls FUN_1300045a0, which registers two custom fixups from &DAT_13001e010 and &DAT_13001e050
  (indices stored at u16 +0x78/+0x7a); case 1 calls FUN_1300045d0, which unregisters them.
  The two 0x38-byte records: A = {0x38, "PC16BDL", {8, 0x11102}, {2, 0}, 0, 0, 0};
  B = {0x38, "PC32BDL", {8, 0x12104}, {9, 0}, 0, 0, 0} - pure field mask/bit descriptors with
  no encode/decode callbacks (the refinfo-style data words DAT_130028b50/DAT_130028bf0 follow
  the "PC32BDL" string).
- Case 4 adds the UTF-32BE encoding and makes it the default: `idx = add_encoding("UTF-32BE");
  set_default_encoding_idx(4, idx)` (vtable string "UTF-32BE").
- Remaining events are all assembler/disassembler/analyzer helpers: 10, 0xb (assembler
  FUN_130002650), 0x11, 0x13 (disassembler thunk_FUN_130003fd0), 0x24, 0x28, 0x2b, 0x2e, 0x37,
  0x3b (analyzer FUN_130002450). No case-8 options dialog, no case 0x60, no trap path.

## TriCore - notify FUN_13001a480

- Netnode "$ tricore" at obj+0x78. Case 0: netnode_check; copies the format record
  &DAT_130022550 = {0x38, "HIGHA16", {0,2}, {0x40,0}, FUN_130019430, FUN_130019550,
  FUN_130019570} and its continuation qwords 0x130022560..0x130022580 into obj+0x118..+0x148
  (dword +0x130 later becomes refinfo|0x40); register_custom_fixup() -> u16 +0x150;
  register_custom_refinfo(&DAT_130022518) -> +0x154;
  hook_event_listener(3, obj+0x100, &LPH, 0); FUN_13001bb70 -> obj+0x160 (a 0xf8-byte
  register-finder object: vtable PTR_FUN_130022e08, reg_finder_ctr, then vtable
  PTR_FUN_130022e58).
- Refinfo &DAT_130022518 = {0x38, "HIGHA16", "high adjusted 16 bits of 32-bit o...", 0, 0,
  FUN_1300195c0, LAB_1300192b0}.
- Case 1 reverses everything: unregister refinfo/fixup, FUN_130019fe0(obj+0xa0),
  unhook_event_listener(3, obj+0x100), clr_module_data(DAT_1300289f0),
  FUN_13001bd90(obj+0x160).
- Case 4: device setup via choose_ioport_device2(obj+0x88, "tricore.cfg", desc
  {PTR_FUN_1300227b8, obj+0x80}); the device name is stored as netnode supval tag 0x53 in the
  node at **(obj+0xd8) (obj+0xd8 points at obj+0x78), then FUN_130019950(obj+0x80, 0x80000007);
  also setinf_flag(3,4,0), setinf_flag(3,2,1), setinf(0x10, getinf(0x13)) and
  auto_mark_range(getinf(0x13), +1, 0x14).
- Case 5/0x56: refresh_regfinder_cache; migrates the device-name supval 0x53; reads option bits
  with netnode_altval(obj+0x78, -1, 0x41) -> u16 +0x158. Case 8: dialog with
  TRICORE_REGISTER_TRACKING (bit 0 of +0x158), TRICORE_DEVICE, TRICORE_IORESP (+0xd0).
- Case 0x60: TLS-inits three supval conversion descriptors (tags 0x53/-1, 0x241/-1, 0x53/1 on
  obj+0x78) then cvt64_node_supval_for_event(param_3, &DAT_130028a00, 3). Case 99 dispatches
  through (&PTR_FUN_1300224b0)[getinf(8)] when the index is < 4; the table is
  {FUN_130019010, 0, 0, 0}. No trap path in this dispatcher.

## Xtensa - notify FUN_1300076f0

- Netnode "$ xtensa options" at obj+0x78. Case 0: netnode_check then FUN_130008760, which
  copies the 0x118-byte instruction-format table at PTR_DAT_13000ff80 into obj+0x80 and, when
  the windowed-register option byte +0x25a is set, overrides entries 0/1 with &DAT_13001022c /
  &DAT_130010230 and entry FUN_130003c30(obj) with &DAT_130010234; finally it publishes the
  table at *(*(obj+0x10)+0x38).
- Case 2: setinf_flag(3,0x20, *param_3 != 0). Case 4: FUN_130007d20. Cases 5/0x56: restore the
  option mask with altval tag 0x41 at key -1 -> +0x254; when 0 reset mask 0x3f7fb7ff, u16
  +0x259 = 0x101, +0x250 = 0, else keys -2 -> +0x259, -3 -> +0x25a, -4 -> +0x250, then
  FUN_130008760 again. Case 8: options dialog FUN_130008110.
- FUN_130007d20 persists the four option dwords back into the netnode as supsets with tag 0x41
  at keys -1..-4 (+0x254, +0x259, +0x25a, +0x250) - the init defaults and the option dispatcher
  are one mechanism.
- Case 0x60: only when the event's node is obj+0x78, the tag is 'A' and the index is -4..-1
  does it call FUN_130007d20. No trap path in this dispatcher.

## RISC-V - constructor FUN_1300127c0 (plus the five fixup handlers)

- Builds the 0x200-byte object: API handles +0x10/+0x18/+0x20 (get_ph/get_ash/get_eah), zero
  block, -1 at +0x68 and +0x98, vtable PTR_FUN_130022a30 at +0, second PTR_FUN_130022a20 at
  +0x80, self pointer +0x90, dword +0x78 = 8, u16 +0x1d4 = 199. Then FIVE 0x38-byte fixup
  records: +0xa0 {0x38, "HI20high-order 20 bits of low-order word", {0x12,4}, {0x40,0},
  FUN_130014500, 0, FUN_130013130}; +0xd8 {0x38, "GOT20", {0x12,4}, {0x40,0}, FUN_130014500, 0,
  FUN_130013130}; +0x110 {0x38, "LO12I", {0x12,4}, {0x40,0}, FUN_130014500, 0, FUN_130013480};
  +0x148 {0x38, "LO12S", {0x12,4}, {0x40,0}, FUN_130014500, 0, FUN_1300134d0}; +0x180
  {0x38, "CALLcall relocation handle" (+"riscv"), {0x12,4}, {0x40,0}, FUN_130014500, 0,
  FUN_130013000}.
- FUN_130014500 (apply for all five): resolves the target as
  `((ctx.flags&1) ? *(ctx+8) : sel != -1 ? sel2para(sel)<<4 : 0) + *(ctx+0x18)`, keeps
  *(ctx+0x20), and when the in-macro flag is set reads get_fixup(..., ea+4); if the fixup type
  equals module dword +0x1bc or +0x1be it calls handle_fixups_in_macro(&target, ea, type, 2);
  finally op_offset_ex(ea, field, &target) writes the resolved offset into the instruction.
- Field handlers: FUN_130013130 = U-type hi20 with rounding, `(t+0x800)&0xfffff000 | old&0xfff`;
  FUN_130013480 = I-type low 12, `t<<20 | old&0xfffff`; FUN_1300134d0 = S-type split,
  `((t&0xfe0)<<0xd | t&0x1f)<<7 | old&0x1fff07f`; FUN_130013000 = PC-relative pair for the
  anonymous "CALLcall relocation handle" record: U-type at ea with
  `(*(ctx+0x18)-ea + *(ctx+0x20) + 0x800)&0xfffff000` and the I-type low 12 at ea+4.
- No netnode or trap path in the constructor; the module's "$ riscv"/"$ golang"/"$ attributes"
  nodes and riscv.cfg are handled by its notify dispatcher (vtable entry, not this function).

## Cross-checks and summary

- All six targets match F414's addresses: sparc fixup 0x130009470, hppa notify 0x130008070,
  s390 notify 0x1300043e0, tricore notify 0x13001a480, xtensa notify 0x1300076f0, riscv
  constructor 0x1300127c0.
- Netnode names touched at this level: "$ sparc", "$ hppa" (+ "$ got" consumer), "$ tricore",
  "$ xtensa options", and none for S390. Supval tags seen: 0x53 (config/device string),
  0x241 (event conversion), 0x41 (option bits), plus RISC-V's riscv.cfg handled outside these
  functions.
- The only trap path at this level is SPARC's interr(0x2860) (swi(3) under a debugger) when
  the processor-name list is exhausted.
- Refinfo/fixup records are 0x38 bytes; the refinfo index is registered once and ORed with
  0x40 into the record (HPPA +0x18/+0x50, SPARC +0xc8/+0x100, TriCore +0x130).
