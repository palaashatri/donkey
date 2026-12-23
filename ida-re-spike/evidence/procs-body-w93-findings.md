# procs-body-w93 findings - deeper callees in six modules

Worker: procs-body-w93. Private Ghidra 12.2 project: `zerg-work\procs-body-w93\proj` (project `w93`),
full analysis on six DLLs from `C:\Program Files\IDA Professional 9.3\procs\`.
Image base of every procs DLL is `0x130000000`.
Method: decompile the LPH[6] notifier, walk its vtable(s) and direct callees, descend until a
function is found whose address occurs nowhere in the report or any evidence file.
Collision set: `zerg-work\procs-body-w93\addrset.txt` - 4,178 distinct `0x1300xxxxx` address tokens
extracted from `ida-re\report\ida-pro-reverse-engineering.md` and every file under `ida-re\evidence\`.
Every chosen address below was additionally grepped (with and without the `0x` prefix) against the
report plus all evidence files: zero hits. Each DLL was imported with `-noanalysis` and analyzed in a
second `-process` pass; decompiles are under `zerg-work\procs-body-w93\decomp\`.

## sh3.dll - chosen FUN_130007a00 @ 0x130007a00 (0x29b bytes / 667)

- Chain: LPH `0x130011b40`, LPH[6] notifier FUN_130008560 -> vtable `0x13000dbe0` slot [0]
  FUN_130009040 -> notify case 0x11 -> thunk -> **FUN_130007a00**.
- Behavior: operand/address output helper on an `outctx_t` (param_1). It first opens an operand via
  vtable slots +0x120() and +0x128(ctx,0); when flag bytes ctx+0x134 bit 3 and ctx+0x131 are set it
  emits up to two operand parts (+0x128(ctx,1), +0x128(ctx,2)) with separators +0x18(ctx,0x2c) and
  +0x58(ctx,0x20); then +0x138(ctx). For the operand ea (qword at ctx+0xf0) it has two modes:
  - if `(*(byte*)(ctx[0x4d]+0x100) & 1)` and FUN_130005da0(ctx[0x4d], ea) resolves an item and
    `(get_flags_ex(ea,4) & 0x600) == 0x400` (data-item class): the data type bits
    `flags & 0xf0000000` select get_byte (0), get_word (0x10000000) or get_dword (0x20000000) -
    anything else emits nothing. The value is put in the local op's value field (op+8), ctx+0x10
    (current ea) is temporarily swapped to the item, the formatted text is emitted through
    FUN_130008150 with `" %s "` (0x13000ce38) and then either out_operand(+0x10(ctx,&op,0x40))
    or, if FUN_130008dc0 returns a node with qword +0x10 >= 2, +0x30(ctx, *(qword*)(node+8), 0x22).
    ctx+0x10 is restored afterwards.
  - otherwise FUN_130005d20(ctx[0x4d], ea) must resolve; it builds a name with get_ea_name and
    prints `" %s %s"` (0x13000ce48) with *(qword*)(ctx[0x4f]+0x30). get_ea_name flags are 0x43 when
    ea is inside a function chunk (get_func + get_func_chunknum >= 0), else 3; the name buffer is
    qfree'd. Always ends with +0x78(ctx, -1).
- Offsets: ctx+0x10 (current ea), +0xf0 (operand ea, qword 0x1e), +0x268 (qword 0x4d), +0x278
  (qword 0x4f, field +0x30 used), flag bytes +0x10c/+0x131/+0x134/+0x159; vtable slots +0x10,
  +0x18, +0x30, +0x58, +0x78, +0x120, +0x128, +0x138. Local op: zeroed, byte +4 set to 8, value
  at +8.
- Trap paths: none - no interr/swi, no security cookie in this callee; unresolved ea or unnamed
  address just prints nothing. Decompiler could not recover the jumptable at 0x130007c97
  (indirect jump warning), which is the +0x78 tail call.
- Evidence: `decomp\notify-sh3\dll_0x130009040_130009040_sh3.dll.c`,
  `decomp\pick-sh3\dll_0x130007a00_130007a00_sh3.dll.c`.

## i960.dll - chosen FUN_130002cf0 @ 0x130002cf0 (0x31 bytes / 49)

- Chain: LPH `0x13000b000`, LPH[6] notifier FUN_130002720 -> sub-table `0x130008bb8` installed at
  module+0x80 (state[0x10]) -> slot [2] -> **FUN_130002cf0**.
- Behavior: input-format predicate. `ft = getinf(5)` (the IDA file-type info field); it returns a
  true low byte exactly for `ft == 2 || (((ft - 5) & 0xfffffff6) == 0 && ft != 0xe)`, i.e. the set
  **{2, 5, 6, 0xd}**. Accepted: `(ft & 0xffffff00) | 1` (CONCAT31); rejected: low byte 0 (the
  decompiler renders the upper bits through a 24-bit truncation and `<< 8`, i.e. they are leftover
  register bits of ft, not part of the contract).
- Cross-check: the identical formula is already documented for tms320c3 FUN_130003d30
  (procs-body-w9 / F453) and st9 FUN_130006cc0 (procs-body-w86 / F725); this is a third module.
- Offsets: none (no object state). Callee: getinf thunk @ 0x1300042b4.
- Trap paths: none - no interr/swi; getinf cannot fail.
- Evidence: `decomp\L3-i960\dll_0x130002cf0_130002cf0_i960.dll.c`.

## spc700.dll - chosen FUN_130001a50 @ 0x130001a50 (0x69 bytes / 105)

- Chain: LPH `0x13000b000`, LPH[6] notifier FUN_1300027e0 -> vtable `0x130008390` slot [0]
  FUN_130002ec0 (notify) -> notify case 4 -> **FUN_130001a50(&module+0x88, device_name, len)**;
  a second caller is FUN_130002dd0.
- Behavior: qstring assign. param_1 is `{char *data; size_t len; size_t cap;}`: need = param_3+1;
  if cap < need then `param_1[0] = qvector_reserve(&param_1[0], param_1[0], need, 1)`; then
  len = need, `memmove(data, src, param_3)` and `data[param_3] = 0`.
- Offsets: qstring +0x00 data, +0x08 length (NUL included), +0x10 capacity. In the spc700 module
  object the string lives at +0x88/+0x90/+0x98 (case 4 clears only +0x90 when strlen is 0).
- Context (case 4): netnode_hashstr(ph+0x78, "device", buf, 0x400) with default "spc700" is stored
  here, then netnode_supset(*(module+0xd8), -1, string, 0) with tag 0x53 and FUN_130002b40
  (&module+0x80, 7).
- Trap paths: none in the callee (no interr/swi); the only allocation path is qvector_reserve.
- Evidence: `decomp\L3-spc700\dll_0x130001a50_130001a50_spc700.dll.c`,
  `decomp\L2-spc700\dll_0x130002ec0_130002ec0_spc700.dll.c`.

## h8500.dll - chosen FUN_130002b30 @ 0x130002b30 (0x9c bytes / 156)

- Chain: LPH `0x13000a000`, LPH[6] notifier FUN_130003b40 -> vtable `0x1300073b0` slot [0]
  FUN_130003db0 (notify) -> notify case 0x2b -> **FUN_130002b30(ea)**.
- Behavior: instruction-size probe with a type whitelist. It constructs an insn_t
  (FUN_130001c30), calls `size = decode_insn(&insn, ea)`; if size < 1 the returned size is 0.
  Otherwise it switches on itype (insn+0x18): types 1..6, 0x21 and 0x22 are accepted only when
  operand 0 and operand 1 agree in the byte at op+1 and the word at op+6; type 0x56 is accepted
  unconditionally; everything else is rejected (0). It returns the size word at insn+0x1a.
- Offsets: insn_t +0x18 itype (u16), +0x1a size (u16); op[0] at +0x28, op[1] at +0x50
  (op_t stride 0x28); compared operand fields op+1 (byte) and op+6 (u16). Stack cookie
  DAT_13000a0c0 -> __security_check_cookie.
- Trap paths: none - no interr/swi; decode failure and type mismatch both return 0.
- Evidence: `decomp\L3-h8500\dll_0x130002b30_130002b30_h8500.dll.c`,
  parent `decomp\L2-h8500\dll_0x130003db0_130003db0_h8500.dll.c` (call site at case 0x2b).

## s390.dll - chosen FUN_130004340 @ 0x130004340 (0x3f bytes / 63)

- Chain: LPH `0x130028a10`, LPH[6] notifier FUN_130004290 -> object vptr `0x13001dff0`
  (table base `0x13001dfe0` + 0x10) -> sibling slot [1] of the same table,
  **FUN_130004340**; its callees are the fresh import thunks remove_event_listener @
  0x1300046e6 (6 bytes) and free @ 0x130004704 (5 bytes).
- Table at 0x13001dfe0: [0] _purecall, [1] FUN_130004340, [2] FUN_1300043e0 (the notify
  dispatcher installed by the notifier), [3] FUN_130004380.
- Behavior: deleting destructor. `*this = &0x13001dfe0; remove_event_listener();
  if (flags & 1) free(this); return this;` (FUN_130004380 is its sibling: same vptr reset, then
  remove_event_listener and qfree only when bit 0 is set and bit 2 is clear, plus a
  guard_check_icall).
- Offsets: vptr at +0; deleting flag = bit 0 of param_2.
- Context: s390 is the one module that never calls set_module_data (F414), so the module object
  returned by the notifier is managed through this descriptor vtable instead of the module-data
  registry; the destructor slots are its cleanup path.
- Trap paths: none - no interr/swi; the two callees are IAT thunks with no body of their own.
- Evidence: `decomp\final-s390\dll_0x130004340_130004340_s390.dll.c`,
  `decomp\final-s390\dll_0x1300046e6_1300046e6_s390.dll.c`,
  `decomp\final-s390\dll_0x130004704_130004704_s390.dll.c`.

## tms320c3.dll - chosen FUN_1300032f0 @ 0x1300032f0 (0x2e1 bytes / 737)

- Chain: LPH `0x130019000`, LPH[6] notifier FUN_130003790 -> vtable `0x130016d58` slot [0]
  FUN_130004200 (notify) -> notify case 0x13 -> thunk -> **FUN_1300032f0(outctx*, op_t*)**.
- Behavior: operand printer. It switches on the operand's dtype byte (op+1); values > 7 are
  impossible:
  - 0: no output, returns a value from the case table (low byte cleared).
  - 1: register name: +0x30(ctx, *(qword*)(*(qword*)(ctx[0x4e]+0x38) + (u16)(op+6)*8), 0x21).
  - 2: r = FUN_130002210(ctx+0xe0, op); if r == -1 -> +0x38(ctx,0x12), +0x10(ctx,op,0xa0),
    +0x40(ctx,0x12); else FUN_130002f20(ctx, r, op, 1).
  - 3: indirect operand. n = (u16)(op+6); if n < 0x1a: copy op fields (+0,+8,+0x10,+0x18,
    dword +0x1c, +0x20) into a local op; bPrint = n < 8; bReg = 5 < n; if n == 0x18 and is_off /
    is_stkvar / is_enum / is_stroff on the op type byte: bPrint = 1, bReg = 0, field +0x10 = 0,
    qword +0 masked to 0xffffffffffff. Then FUN_130002f00(); +0x50(ctx,&buf); if bPrint:
    +0x18(ctx,0x28), +0x10(ctx,&local_op,0xc0), +0x18(ctx,0x29); if bReg: +0x18(ctx,0x25).
    For n >= 0x1a: +0x30(ctx, "<bad indirect>", 0x12).
  - 5: if itype (short ctx[0x1f], +0xf8) != 0x55 -> +0x18(ctx,0x23). If flag bit 0x40 at
    ctx+0xfc is clear: +0x10(ctx,op,0); else the low 16 bits of op[1] are formatted with
    print_fpval(buf,0x400,&v,2) (a leading space is skipped) and emitted by +0x30(ctx,name,0xc).
  - 7: FUN_130002f20(ctx, FUN_130002200(ctx+0xe0, op), op, 0).
- Offsets: op_t +0 type, +1 dtype, +6 reg (u16), +0x18, +0x1c (dword), +0x20; outctx +0xe0 (base
  object passed to helpers), +0xf8 (itype word, qword 0x1f), +0xfc (flags dword, bit 0x40),
  +0x270 (qword 0x4e: register-name table object, pointer at +0x38), +0x2d0 (qword 0x5a:
  reg_finder used by is_off/is_stkvar/is_enum/is_stroff).
- Trap paths: **interr(0x2815)** for dtype > 7 (default case), behind the usual under_debugger
  gate with `swi(3)` fallback - a NEW trap code: 0x2815 is absent from the report and from every
  evidence file (the documented interr list jumps 0x280c -> 0x2846). No trap on any other path.
- Related data: the condition-name table at 0x1300161f0 (32 qword pointers, index = dword at
  ctx+0xfc & 0x1f) resolves at 0x130016298 to "u","lo","ls","hi","hs","e","ne","lt","le","gt",
  "ge","?","nv","v","nuf","uf","nlv","lv","nluf","luf","zuf"; a "d" suffix (0x130016318) is
  appended when bit 0x80 is set. The notifier case 0xc helper FUN_130002eb0 emits `||%s`
  (0x13001631c) through the outctx.
- Evidence: `decomp\pick-tms320c3\dll_0x1300032f0_1300032f0_tms320c3.dll.c`,
  `decomp\notify-tms320c3\dll_0x130004200_130004200_tms320c3.dll.c`,
  `decomp\pick-tms320c3\dll_0x130002eb0_130002eb0_tms320c3.dll.c`.

## Summary table

| module | chosen callee | size | reached from | trap |
|---|---|---|---|---|
| sh3 | FUN_130007a00 | 0x29b | notifier case 0x11 (thunk) | none |
| i960 | FUN_130002cf0 | 0x31 | module+0x80 sub-table slot [2] | none |
| spc700 | FUN_130001a50 | 0x69 | notify case 4 via vtable[0] FUN_130002ec0 | none |
| h8500 | FUN_130002b30 | 0x9c | notify case 0x2b | none |
| s390 | FUN_130004340 | 0x3f | sibling slot [1] of vptr table 0x13001dfe0 | none |
| tms320c3 | FUN_1300032f0 | 0x2e1 | notify case 0x13 (thunk) | interr(0x2815) + swi(3) |
