# procs-body-w11 findings - init-chain bodies of six more processor modules

Worker: procs-body-w11. Scope: LPH[6] init bodies of **78k0, 78k0s, ad218x, c166, f2mc, fr**
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w11\ghidra-<module>`, decompiled output under
`...\procs-body-w11\decomp\<module>\`, run logs under `...\procs-body-w11\logs\`. All addresses are
image-base-relative (PE base 0x130000000).

Method: each DLL imported with `-noanalysis`, analyzed once, LPH[6] read from the LPH table with
DumpQwords.java (index 6), the init decompiled with DecompileSelected.java, the allocation size read
from the `MOV ECX,<size>` before the allocator call (DumpFunc.java), vtable slots dumped with
DumpQwords.java, the slot-[0] notifier decompiled, and one distinctive callee per module decompiled.
LPH[0]/[1]/[2] re-reads agree with F363/F365 for all six (0x384 low dword; flags 0x26/0x27/0x30/
0x1d/0x21/0x2b; ad218x LPH[2] = 0x0000001000000018).

## 78k0 - LPH 0x13000a000, LPH[6] = 0x130003cb0 (FUN_130003cb0)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xe8** (`MOV ECX,0xe8`), constructed inline.
- Vtable: **0x130007ee8** at +0; [0] = FUN_1300043f0 (notifier), [1] = FUN_130003f50, [2]/[3] = the
  inline format string "Bank%d_%s". Sub-table at +0x80 = 0x130007dc0.
- Module data: `set_module_data(&DAT_13000a140, obj)` (LPH+0x140).
- Notifier FUN_1300043f0: case 0 `setinf_flag(3,0x20,0)` + `setinf_flag(0x2c,0x80,1)`; case 0/0x5f
  `netnode_check(obj+0x78, "$ 78k0", 0, 1)`; case 1 closes the ioport sub-object and
  `clr_module_data`; case 4 ioport device select persisted with `netnode_supset(...,0x53)` then
  renames/comments 4x8 "Internal high-speed RAM" bank registers (Bank%d_%s); case 5/0x56 restore
  supstr tag 0x53; case 0xd out_insn; case 0x60 event conversion via `cvt64_node_supval_for_event`.
- One level deeper - **FUN_130003fc0**: ioport config loader. Bails when the device string is "NONE";
  asks the sub-object vtable +0x48 for the cfg name into a 0x104 buffer, clears +0x40, enables IO via
  +0x10, calls `read_ioports(obj+0x20, obj+0x08, cfg, &PTR_FUN_130007da0)`, then walks the 0x58-byte
  ioport records calling vtable +0x20(port, name, comment) per entry.
  Evidence: `decomp\78k0\dll_0x130003cb0*.c`, `dll_0x1300043f0*.c`, `dll_0x130003fc0*.c`, `logs\78k0-*.log`.

## 78k0s - LPH 0x13000a000, LPH[6] = 0x1300037c0 (FUN_1300037c0)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xe8** (`MOV ECX,0xe8`), constructed inline.
- Vtable: **0x130007d50** at +0; [0] = FUN_130003e90 (notifier), [1] = FUN_130003a60, [2] = the
  inline netnode name "$ 78k0s". Sub-table at +0x80 = 0x130007c28.
- Module data: `set_module_data(&DAT_13000a140, obj)` (LPH+0x140).
- Notifier FUN_130003e90: case 0 `setinf_flag(3,0x20,0)`; case 0/0x5f `netnode_check(obj+0x78,
  "$ 78k0s", 0, 1)`; case 1 closes the sub-object and `clr_module_data`; case 4 `setinf_flag(0x2c,
  0x80,0x130000001)` + ioport device select persisted at supstr tag 0x53; case 5/0x56 restore;
  case 0xd out_insn; case 0x60 event conversion.
- One level deeper - **FUN_130002b70**: operand analyzer. Takes the u16 opcode from `param_2+3`
  (= +0x18), bounds-checks it against the descriptor table at proc+0x10 (+0x68 base, +0x6c limit,
  +0x70 array, 0x10-byte records), stores `~flags & 1` at +0xe0, queries `is_forced_operand` for the
  three operand slots, emits each through FUN_130002d10 according to descriptor bits 8/9/10 (forced)
  and 2/3/4 (plain), calls `remember_problem(6, ...)` on bit 0xe, and when the flag stays set emits
  `add_cref(target, target + u16@+0x1a, 0x15)`.
  Evidence: `decomp\78k0s\dll_0x1300037c0*.c`, `dll_0x130003e90*.c`, `dll_0x130002b70*.c`, `logs\78k0s-*.log`.

## ad218x - LPH 0x13001a8a0, LPH[6] = 0x1300089c0 (FUN_1300089c0)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x2b0** (`qalloc_or_throw(0x2b0)`), constructed inline; zero-fills a 10x0x28 array
  at +0x110 and initializes the remaining fields (self pointer at +0xe0, dword +0xf0 = 0x4000,
  dword +0xf4 = -1).
- Vtable: **0x13000f040** at +0; [0] = FUN_1300094f0 (notifier), [1] = FUN_130008c80,
  [2]/[3] = inline "DATA"/"DMEMSIZE" names. Sub-table at +0x80 = 0x13000eff0.
- Module data: **`set_module_data(&DAT_13001aa0c, obj)` - LPH+0x16c**, not the usual +0x140.
- Notifier FUN_1300094f0: case 0 `netnode_check(obj+0x78, "$ ad218x", 0, 1)` +
  `setinf_flag(3,0x40,1)`; case 2 pins the processor type at +0xf4 and traps "Sorry, processor type
  cannot be changed after loading" on a later change; case 1 closes the sub-object and
  `clr_module_data`; case 4/8 ioport device select; case 5/0x56 restore supstr 0x53 and
  `netnode_supdel`; case 0x60 event conversion.
- One level deeper - **FUN_13000a040**: device-string applier (called with mode 6 from case 4, 4 from
  case 8). Copies the device string into the +0x88 vector, persists it with `netnode_supset(...,0x53)`,
  calls FUN_130008dd0(+0x80, mode), reloads the config (FUN_130009080), then walks the 0x58-byte
  ioport records: computes `get_name_ea(-1, name)`, and when it differs from base+offset renames the
  placeholder to "..." and names the real EA after the port (falling back to a comment).
  Evidence: `decomp\ad218x\dll_0x1300089c0*.c`, `dll_0x1300094f0*.c`, `dll_0x13000a040*.c`, `logs\ad218x-*.log`.

## c166 - LPH 0x13000e000, LPH[6] = 0x130004680 (FUN_130004680)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0x120** (`MOV ECX,0x120`), constructed inline.
- Vtable: **0x13000b6d8** at +0; [0] = FUN_130005960 (notifier), [1] = FUN_1300048b0, [2]/[3] = inline
  format text. Sub-table at +0x80 = 0x13000b688.
- Module data: `set_module_data(&DAT_13000e140, obj)` (LPH+0x140).
- Notifier FUN_130005960: case 0 `netnode_check(obj+0x78, "$ c166", 0, 1)` plus
  `register_custom_refinfo(&DAT_13000b1e8)` stored at +0x114 (unregistered in case 1); case 2 device
  change (compares against the device list, sets inf 1 name, `FUN_130006850(obj,5)`); case 4 offers to
  split the file into 64K banks and creates a 64K segment when none exists; case 5/0x56 config; case 8
  options dialog with a long HELP text naming c166.cfg/st10.cfg; case 0x60 event conversion.
- One level deeper - **FUN_1300029e0**: function-range scan. Walks `next_head` from func.start to
  func.end; for each head with `get_flags_ex(ea,4) & 0x600 == 0x600` it reads the first byte and, on
  0xdb or 0xfb, sets bit 2 in the function record and calls `update_func`.
  Evidence: `decomp\c166\dll_0x130004680*.c`, `dll_0x130005960*.c`, `dll_0x1300029e0*.c`, `logs\c166-*.log`.

## f2mc - LPH 0x130011000, LPH[6] = 0x1300046c0 (FUN_1300046c0)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xf8** (`MOV ECX,0xf8`), constructed inline; u16 +0xf2 = 1 (macro option on),
  byte +0xf4 = 0.
- Vtable: **0x13000e668** at +0; [0] = FUN_1300054c0 (notifier), [1] = FUN_130004940, [2] = inline
  "_%02X..." text. Sub-table at +0x80 = 0x13000e610.
- Module data: `set_module_data(&DAT_130011140, obj)` (LPH+0x140).
- Notifier FUN_1300054c0: case 0 `netnode_check(obj+0x78, "$ f2mc", 0, 1)` + `setinf_flag(3,0x40,1)`;
  case 2 selects f2mc16l.cfg or f2mc16lx.cfg from a subtype byte at +0xf0 (traps via
  `FUN_130002d00("interr: setprc")` on an invalid subtype); case 4 names the first segment, resets
  sregs 0x1a..0x21 and persists the macro word to netnode tag 0x41; case 8 options dialog
  (F2MC_MACRO checkbox); case 0x56 matches the device name against the processor table and
  `interr(0x2860)` when exhausted; case 0x60 converts two tags (0x53, 0x241).
- One level deeper - **FUN_130003170**: operand analyzer, same descriptor-table shape as 78k0s
  (proc+0x10: +0x68/+0x6c/+0x70, 0x10-byte records), emits operands through FUN_130003490 for
  descriptor bits 8/9/10 and 2/3/4, and special-cases an operand whose type byte is 1 and whose
  regnum is 0x1e: forces `set_op_type(...,0x66666606600000,1)` and resolves the sreg 0x1e base.
  Evidence: `decomp\f2mc\dll_0x1300046c0*.c`, `dll_0x1300054c0*.c`, `dll_0x130003170*.c`, `logs\f2mc-*.log`.

## fr - LPH 0x13000b000, LPH[6] = 0x130002c10 (FUN_130002c10)

- Gate: `if (param_2 != 0x59) return 0;`.
- Object size: **0xe8** (`MOV ECX,0xe8`), constructed inline.
- Vtable: **0x130008918** at +0; [0] = FUN_1300034b0 (notifier), [1] = FUN_130002fb0, [2]/[3] = the
  inline message "No devices are defined in the configuration file %s". Sub-table at +0x80 =
  0x1300087f0.
- Module data: `set_module_data(&DAT_13000b140, obj)` (LPH+0x140).
- Notifier FUN_1300034b0: case 0 `setinf_flag(3,0x20,0x130000001)`; case 0/0x5f
  `netnode_check(obj+0x78, "$ fr", 0, 1)` (the string at 0x13000895c); case 1 closes the sub-object
  and `clr_module_data`; case 4 ioport device select persisted at supstr 0x53; case 8 device dialog
  (warns when the device string is "NONE"); case 5/0x56 restore; case 0x60 event conversion.
- One level deeper - **FUN_130001ba0**: stack-frame detector. Loops `decode_insn` over the
  instruction stream; on entry opcode 0x32 with the right operand shape it accumulates 4 bytes, and
  when it lands on opcode 0x62 (or a 0x35 pattern with matching operand types) it sets flag 0x10 on
  the function record and calls `add_frame(func, size, delta, 0)`.
  Evidence: `decomp\fr\dll_0x130002c10*.c`, `dll_0x1300034b0*.c`, `dll_0x130001ba0*.c`, `logs\fr-*.log`.

## Cross-checks and summary

- LPH[6] read from the tables themselves: 78k0 0x130003cb0, 78k0s 0x1300037c0, ad218x 0x1300089c0,
  c166 0x130004680, f2mc 0x1300046c0, fr 0x130002c10.
- ALL SIX gate on `param_2 == 0x59`, extending the confirmed count from 48 to **54 processor
  modules** (78K0, 78K0S, AD218X, C166, F2MC, FR).
- State-object sizes: 78k0 0xe8, 78k0s 0xe8, ad218x 0x2b0, c166 0x120, f2mc 0xf8, fr 0xe8.
- Netnode namespaces from the slot-[0] notifiers: "$ 78k0", "$ 78k0s", "$ ad218x", "$ c166",
  "$ f2mc", "$ fr". All six call `set_module_data`; ad218x is the deviation, storing its module data
  at **LPH+0x16c** instead of LPH+0x140.
- c166 additionally installs a custom refinfo (&DAT_13000b1e8, id kept at +0x114).
- Recurring level-2 shapes: ioport config loader (78k0), descriptor-table operand analyzer (78k0s,
  f2mc), ioport name/comment applier (ad218x), function-range RET marker (c166), stack-frame
  detector (fr).
