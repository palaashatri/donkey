# procs-body-w8 findings - init-chain bodies of six more processor modules

Worker: procs-body-w8. Scope: LPH[6] init bodies of **m65, m65816, mc8, nds32, nec850 (deeper), pic**
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w8\ghidra-<module>` (one per module), decompiled output
under `...\procs-body-w8\decomp\<module>\`. All addresses are image-base-relative (PE base
0x130000000).

Method: each DLL imported with -noanalysis, then processed (analysis on) and probed with the private
LphDeep.java (dumps LPH qwords 0-7, full init disassembly, decompiles LPH[6], dumps every referenced
table and decompiles slot [0]). One distinctive callee per module was then decompiled with
DecompileSelected.java. Descriptor re-reads agree with F358/F359 in all six (LPH[0] flags/LPH[1]
capability identical).

## m65 - LPH 0x130007000, LPH[6] = 0x130002200 (FUN_130002200)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x80** (`MOV ECX,0x80`).
- Vtable: **0x1300058b8** at +0; [0] = FUN_130002340 (notifier), [1] = FUN_1300022e0,
  [3] = DAT_130007150, [4] = DAT_1300071f0, [7] = 0x140.
- **Deviation**: no `set_module_data` (init just returns the object) and no netnode field - the
  object has no `+0x78` netnode at all, so m65 exposes no netnode namespace.
- One level deeper - FUN_130002340 is not a notify switch but a method dispatcher
  (cases 2, 10, 0xb, 0xc, 0xd, 0xe, 0x11, 0x13, 0x56). Its case-0xd handler
  **FUN_1300018e0** builds an output line: it bails with "end of file" (FUN_130001af0) when the
  address-space field `*(ash+0x28)` is empty, otherwise calls a vtable method (+0x98) on the
  argument object, copies the text at `ash+0x28` (and at `ash+0x30` when segment flag 0x200 is
  set), appends the name from `get_ea_name(getinf(0x10))`, and emits the buffer through
  vtable +0x80 with length 0xffff. Case 0x56 does the usual processor-name match
  (`interr(0x2860)` on exhaustion).
  Evidence: `decomp\m65\fn_FUN_130002200_130002200.c`, `fn_FUN_130002340_130002340.c`,
  `dll_0x1300018e0_1300018e0.c`, `chain.txt`.

## m65816 - LPH 0x13000f000, LPH[6] = 0x1300033e0 (FUN_1300033e0)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x110** (`MOV ECX,0x110`).
- Init is a thin wrapper: qalloc, then constructor **FUN_130003420(obj)** (which sets the vtables
  and handles), then `set_module_data(&DAT_13000f1e0, obj)` - module data at LPH+0x1e0.
- Vtable: **0x13000b9e0** at +0 (set by the constructor); [0] = FUN_130003ec0 (notifier),
  [1] = FUN_1300037b0; [2..] the cartridge type-name strings TypeNormal / TypeBxSlotted /
  TypeBxBios / TypeBx / TypeSufamiTurboBios. Sub-table +0x80 = 0x13000b978 ([0] = FUN_130003710, ...); +0xf8 =
  0x13000b9d0 ([0] = FUN_130003df0, [1] = FUN_1300036d0) which is the main vtable seen from -0x10
  (interior view).
- One level deeper - notifier **FUN_130003ec0**: case 0 `hook_event_listener(3, obj+0xe0, &LPH, 0)`;
  case 1 unhooks and `clr_module_data`; case 4 is the SNES-style cartridge mapper setup:
  FUN_130004d00 reads the ROM header, FUN_130003880 validates it, "Unsupported mapper: %s" is
  reported on failure, and a long cascade of coprocessor names is selected (dsp1..dsp4, obc1,
  epsonrtc, sharprtc, sdd1, st010/st011/st018, ...); the mapper state is kept in the
  **"$ m65816"** netnode as hash values `"device"` and `"rommode_t"` (tag 0x48) plus supstr tag
  0x53; case 0x56 re-reads the device supstr.
  Evidence: `decomp\m65816\fn_FUN_1300033e0_1300033e0.c`, `dll_0x130003420_130003420.c`,
  `dll_0x130003ec0_130003ec0.c`, `chain.txt`, `logs\m65816-tables.log`.

## mc8 - LPH 0x13000c940, LPH[6] = 0x130002f50 (FUN_130002f50)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xbc8** (`MOV ECX,0xbc8`).
- Vtable: **0x13000a040** at +0; [0] = FUN_130003840 (notifier), [1] = FUN_1300033d0; [2..] are
  the strings "dp.unused2" and "$ mc68xx" (the netnode name). Sub-table +0x80 = 0x130009f20
  ([0] = FUN_130003360; slots 10/11 are "EEPROM"/"SKIP device" strings).
- Handles +0x10/+0x18/+0x20 = get_ph/get_ash/get_eah; module data:
  `set_module_data(&DAT_13000ca80, obj)` (LPH+0x140).
- One level deeper - notifier **FUN_130003840**: case 0 `setinf_flag(3,0x20,0x130000001)` +
  `netnode_check(obj+0x78, "$ mc68xx", 0, 1)` and wires processor-handle fields
  (+0x18/+0x20/+0x38/+0x70) to obj+0x118/+0x170/+0x1c8/+0x268; case 1 `clr_module_data`;
  case 2 maps the device index into +0xe0 (`interr(0x27cb)` if out of range); case 3 selects the
  instruction-set handler by device - FUN_130005b70 (index 1), FUN_130004c00 (2-4),
  FUN_130005460 (5-10) - and traps `interr(0x27cc)` on an unknown device; case 3000 persists the
  option word at supval -1; case 5 migrates the legacy **"$ flex"** netnode; case 0x56 is the
  processor-name match; case 0x5f re-opens "$ mc68xx"; case 0x60 converts event supvals
  (tags 0x53 and 0x241).
  Deeper callee **FUN_130004700** (cases 3/0x56) is the per-device config: it reads the
  descriptor table PTR_DAT_130009dd0[device] (u16 flags at +4), sets processor fields +0x38,
  +0x200, +0x240 ("dp" or "dpr" register name), +0x248 and +0xbab (0x11 or 0xf), and a
  +0x268-indexed table entry.
  Evidence: `decomp\mc8\fn_FUN_130002f50_130002f50.c`, `fn_FUN_130003840_130003840.c`,
  `dll_0x130004700_130004700.c`, `chain.txt`.

## nds32 - LPH 0x130020150, LPH[6] = 0x13000a960 (FUN_13000a960)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xb8** (`MOV ECX,0xb8`).
- Vtable: **0x13001ae30** at +0; [0] = FUN_13000bad0 (notifier), [1] = FUN_13000aa90; [2..] are
  "$ nds32", "@got", "ta...cpr" and the "HELP\nNDS32 specific options..." text. +0x90 =
  sub-table 0x13001ae20 ([0] = FUN_13000c820, [1] = FUN_13000ab10, [2..] alias the main vtable =
  interior view at -0x10).
- Handles +0x10/+0x18/+0x20; +0x88 register-finder, +0xa0 self pointer, u16 +0xa8 = 0x1f,
  +0xb0 = -1; module data: `set_module_data(&DAT_130020360, obj)` (LPH+0x210).
- One level deeper - notifier **FUN_13000bad0**: case 0 `netnode_check(obj+0x78, "$ nds32", 0, 1)`,
  creates the register finder FUN_130012550 and stores it at +0x88, then
  `hook_event_listener(3, obj+0x90, &LPH, 0)`; case 1 unhooks, destroys the finder through its
  vtable and `clr_module_data`; case 4 restores saved options from altval tag 0x41 (key -2 ->
  +0x80 and sreg 0x22, key -3 -> +0xb0 and sreg 0x23), sets inf field sizes 0x3b..0x41, then walks
  the name list and rebuilds every "@got" instruction (decode_insn -> FUN_130007af0 ->
  del_items/create_insn -> FUN_13000ab50); case 8 is the options dialog FUN_13000c9a0; case 0x56
  invalidates the register-finder cache; case 0x5f re-opens "$ nds32"; case 0x62 returns +0x88.
  Deeper callee **FUN_130012550** is the register-finder constructor: a 0xf8-byte object
  (FUN_1300145c0) with back-pointer at +8, provisional vtable PTR_FUN_13001bfa8,
  `reg_finder_ctr(obj)`, final vtable PTR_FUN_13001bff8, u16 +0xf0 = 0x100.
  Evidence: `decomp\nds32\fn_FUN_13000a960_13000a960.c`, `fn_FUN_13000bad0_13000bad0.c`,
  `dll_0x130012550_130012550.c`, `chain.txt`.

## nec850 (deeper) - LPH 0x130021100, LPH[6] = 0x1300093b0 (FUN_1300093b0)

- Re-read confirms F435: gate `param_2 == 0x59`, size **0x110**, vtable **0x13001c540**,
  notifier FUN_130009dc0, module data 0x130021480 (LPH+0x380).
- New this pass: sub-table +0x80 = **0x13001c530** ([0] = FUN_13000a9a0, [1] = FUN_1300095d0,
  [2..] alias the main vtable - interior view at -0x10).
- Deeper callee **FUN_13000af50** - the sreg-event helper behind notifier cases 0xbb9-0xbc0:
  called as (proc, &saved, mask, sreg, event_args); when `what == 1` it stores the event value,
  when `what == 2` it ORs the mask into the status word at +0xb8, otherwise it clears the mask
  bits; a changed value is written with `set_default_sreg_value(0, sreg, value)` and the state is
  refreshed by FUN_13000ae20. The case groups feed sreg pairs 0x84 (width 2), 0x85 (width 4) and
  0x87 (width 8).
  Evidence: `decomp\nec850\chain.txt` (re-read), `dll_0x13000af50_13000af50.c`; baseline
  `ida-re\evidence\procs-body-w5-findings.md`.

## pic - LPH 0x13000e000, LPH[6] = 0x1300049c0 (FUN_1300049c0)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x120** (`MOV ECX,0x120`).
- Vtable: **0x13000ac48** at +0; [0] = FUN_130005c60 (notifier), [1] = FUN_130004ce0; [2..] are
  "add_mapping a- %a>", "DATA", "FSR" and the "HELP\nPIC specific options..." text.
  +0x78 = 0x13000abf8 ([0] = FUN_130004ca0...); +0xd0 = obj+0xe0; +0xd8 = self;
  +0xf8 = "pic12.cfg"; u16 +0xf4 = 1; family byte +0xf6 = 0.
- Module data: `set_module_data(&DAT_13000e140, obj)` (LPH+0x140).
- One level deeper - notifier **FUN_130005c60**: cases 0/0x5f `netnode_check(obj+0xe0, "$ pic", 0, 1)`;
  case 1 cleanup (FUN_1300058c0, FUN_1300053a0 on +0x98) and `clr_module_data`; case 2 first-time
  device selection; case 4 names the first segment and creates a 0x200-byte config segment
  (find_free_chunk + FUN_130004d80) whose address is kept at +0xe8, then zeroes sregs 8/0xb/0xc;
  case 8 is the "PIC specific options" dialog (simplify-instructions flag +0xf4 via cfgopt
  PIC_SIMPLIFY and device selection); case 0x56 is the processor-name match; case 0x60 converts
  event supvals with three tags (0x53, 0x241, 0x2241); the tail reads altval -1 (option word),
  altval 0 (config segment, node2ea) and supstr 0x53 from "$ pic".
  Deeper callee **FUN_130006b90** is the PIC family selector: family byte from table
  0x13000a770[device] stored at +0xf6, instruction width `proc+0x10 = n*2+0xc`; family 0 ->
  table 0x13000a360 + "pic12.cfg", family 1 -> 0x13000a420 + "pic14.cfg", family 2 ->
  0x13000a490 + "pic16.cfg" (width 8, proc+0x48 = 0xc); `interr(0x2847)` otherwise; bit 0x10 of
  the processor flags is set or cleared accordingly.
  Evidence: `decomp\pic\fn_FUN_1300049c0_1300049c0.c`, `fn_FUN_130005c60_130005c60.c`,
  `dll_0x130006b90_130006b90.c`, `chain.txt`.

## Cross-checks and summary

- LPH[6] read from the tables themselves for all six: m65 0x130002200, m65816 0x1300033e0,
  mc8 0x130002f50, nds32 0x13000a960, nec850 0x1300093b0 (matches F435), pic 0x1300049c0.
- ALL SIX gate on `param_2 == 0x59` - five new modules/ISAs (65xx m65, 65816, MC68xx/HCS08, NDS32,
  PIC) plus the nec850 re-confirmation, so the shared selector now covers 36 processor modules.
  F369's reading (0x59 is a mode/phase selector, not a processor id) holds again.
- State-object sizes: m65 0x80 (joint smallest with S390/i860), nds32 0xb8, m65816 0x110,
  nec850 0x110, pic 0x120, mc8 0xbc8. The procs range stays 0x80 .. 0x15e8 (ia).
- Netnode namespaces exposed by the slot-[0] notifiers: "$ mc68xx" (mc8), "$ nds32",
  "$ m65816", "$ pic", "$ prog pointers" (nec850, F435). **m65 is a new deviation**: no netnode
  and no `set_module_data` at all.
- `set_module_data` module-data globals are NOT at a fixed offset: mc8/pic LPH+0x140,
  m65816 LPH+0x1e0, nds32 LPH+0x210, nec850 LPH+0x380, and m65 has none. The earlier
  "LPH+0x140 invariant" (F447) is therefore a common case, not universal.
