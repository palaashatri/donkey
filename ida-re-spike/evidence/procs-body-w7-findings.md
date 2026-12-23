# procs-body-w7 findings - init-chain bodies of six more processor modules

Worker: procs-body-w7. Scope: LPH[6] init bodies of **mc6812, mc6816, m740, m7700, m7900, m32r**
(all under `C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 projects:
`C:\Users\palaa\code\zerg-work\procs-body-w7\ghidra-<module>` (one per module), decompiled
output under `...\procs-body-w7\decomp\<module>\`. All addresses are image-base-relative
(PE base 0x130000000).

Method: each DLL imported with -noanalysis, then processed (analysis on) and probed with the
private LphDeep.java: it dumps LPH qwords 0-7, the full init disassembly (recovers size args the
decompiler drops), decompiles LPH[6], resolves every PTR_/DAT_ table it references, dumps those
tables and decompiles their slot [0]. One distinctive callee per module was then decompiled with
DecompileSelected.java. Descriptor re-reads agree with F358/F365/F366 (LPH[0] flags and LPH[1]
capability identical in all six).

## mc6812 - LPH 0x13000f000, LPH[6] = 0x130005820 (FUN_130005820)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x160** (`MOV ECX,0x160`).
- Vtable: **0x13000cb68** at +0; [0] = FUN_130006110 (notifier), [1] = FUN_130005b80; [2]/[3] are
  the strings "tribyte"/"byte3" and [4] "$ mc6812". Sub-table 0x13000ca30 at +0x80
  ([0] = FUN_130005b10); third table 0x13000cb58 at +0xe0 ([0] = FUN_1300060a0,
  [1] = FUN_130005ad0; its [2..] alias the main vtable - interior view).
- Handles +0x10/+0x18/+0x20 come from three adjacent ida.dll import thunks (IAT ordinals
  0xe594/0xe59e/0xe5a8); module data: `set_module_data(&DAT_13000f140, obj)`.
- One level deeper - FUN_130006110 (notify switch): case 0 `hook_event_listener(3, obj+0xe0, &LPH, 0)`,
  `netnode_check(obj+0x78, "$ mc6812", 0, 1)`, `setinf_flag(3,0x20,1)`,
  `register_custom_data_type(obj+0x100)` stored at +0x150 and `register_custom_data_format(&DAT_13000c720)`
  stored at +0x154 then attached; case 1 unregisters both, unhooks and `clr_module_data`; cases 4/8
  run the device dialog persisted at supval 0x53; case 0x5f re-opens "$ mc6812"; case 0x60 converts
  event supvals. Its 0x3ef handler FUN_130003e90 builds an insn_t, calls `decode_insn` and switches
  on the operand-type byte (8 kinds, `get_dtype_size`) to derive operand offsets/types.
  Evidence: `decomp\mc6812\fn_FUN_130005820_130005820.c`,
  `decomp\mc6812\fn_FUN_130006110_130006110.c`, `decomp\mc6812\dll_0x130003e90_130003e90.c`,
  `decomp\mc6812\chain.txt`.

## mc6816 - LPH 0x130036000, LPH[6] = 0x130003440 (FUN_130003440)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xe8** (`MOV ECX,0xe8`).
- Vtable: **0x1300340a0** at +0; [0] = FUN_130003dd0 (notifier), [1] = FUN_1300036e0; [2..] embed
  the "MC6816 specific options\n%*\n <~C~hoose device name:B:0::>" dialog text and [10] "$ mc6816".
  Sub-table 0x130033f78 at +0x80 ([0] = FUN_130003640).
- Handles +0x10/+0x18/+0x20 = the three import thunks; module data:
  `set_module_data(&DAT_130036140, obj)`.
- One level deeper - FUN_130003dd0 (notify switch): case 0 `netnode_check(obj+0x78, "$ mc6816", 0, 1)`
  and `setinf_flag(3,0x20,1)`; case 1 `clr_module_data`; case 2 stores the mode byte at +0xe0;
  case 4 resets default sregs 7..0xc and persists the device at supval 0x53; case 8 is the
  "MC6816 specific options" device dialog; case 0x5f re-opens the netnode; case 0x60 converts
  event supvals. Its dialog callback FUN_130003a10 does `choose_ioport_device(+0x88, "6816.cfg", 0)`,
  persists the device name at supval 0x53 and flushes the +0x80 table.
  Evidence: `decomp\mc6816\fn_FUN_130003440_130003440.c`,
  `decomp\mc6816\fn_FUN_130003dd0_130003dd0.c`, `decomp\mc6816\dll_0x130003a10_130003a10.c`,
  `decomp\mc6816\chain.txt`.

## m740 - LPH 0x130008000, LPH[6] = 0x1300020c0 (FUN_1300020c0)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xe8** (`MOV ECX,0xe8`).
- Vtable: **0x130006358** at +0; [0] = FUN_130002780 (notifier), [1] = FUN_130002360; [2..] are
  strings ("No device are defined in the configuration file %s", "$ m740 ...").
  Sub-table 0x130006230 at +0x80 ([0] = FUN_1300022c0; it mixes code pointers with the
  "EEROM"/"SKIP device" strings).
- Handles +0x10/+0x18/+0x20 = the three import thunks; module data:
  `set_module_data(&DAT_130008140, obj)`.
- One level deeper - FUN_130002780 (notify switch): cases 0 and 0x5f share one body
  (`netnode_check(obj+0x78, "$ m740", 0, 1)`); case 1 `clr_module_data`; case 4 calls
  FUN_130003160(obj,0,0,0); case 8 is the device dialog; case 0x56 maps the processor name to the
  mode; case 0x60 converts event supvals. FUN_130003160 (the case-4 target) returns 1 when its
  second arg is non-zero, else re-runs `choose_ioport_device(+0x88)`, persists the device at
  supval 0x53 and flushes the +0x80 table.
  Evidence: `decomp\m740\fn_FUN_1300020c0_1300020c0.c`, `decomp\m740\fn_FUN_130002780_130002780.c`,
  `decomp\m740\dll_0x130003160_130003160.c`, `decomp\m740\chain.txt`.

## m7700 - LPH 0x13000a000, LPH[6] = 0x130002f80 (FUN_130002f80)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x108** (`MOV ECX,0x108`).
- Vtable: **0x130008458** at +0; [0] = FUN_130003930 (notifier), [1] = FUN_130003450; [2..] are
  the "No device are defined ..." string, " %s" and "$ m7700". +0x80 = 0x1300083f8
  ([0] = FUN_130003410); +0xe8 = 0x130008448 ([0] = FUN_1300038f0, [1] = FUN_130003330) which is
  the main vtable seen from -0x10 (interior view).
- Handles +0x10/+0x18/+0x20 = the three import thunks; module data:
  `set_module_data(&DAT_13000a140, obj)`.
- One level deeper - FUN_130003930 (notify switch): case 0 `hook_event_listener(3, obj+0xe8, &LPH, 0)`
  then falls through to case 0x5f `netnode_check(obj+0x78, "$ m7700", 0, 1)`; case 1 unhooks and
  `clr_module_data`; case 4 reads **m7700.cfg** ioports, sets the fM/fX virtual sregs on every
  segment and shows the "AUTOHIDE REGISTRY ... 8-bit and 16-bit length modes" box; case 8 is the
  device dialog. FUN_1300034e0 (case-4 helper) reads the ioport file with `read_ioports` into
  obj+4 using callback table 0x1300082c0, then walks 0x58-byte device records registering each
  through vtable +0x20.
  Evidence: `decomp\m7700\fn_FUN_130002f80_130002f80.c`, `decomp\m7700\fn_FUN_130003930_130003930.c`,
  `decomp\m7700\dll_0x1300034e0_1300034e0.c`, `decomp\m7700\chain.txt`.

## m7900 - LPH 0x130014000, LPH[6] = 0x13000c900 (FUN_13000c900)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0x100** (`MOV ECX,0x100`).
- Vtable: **0x130012018** at +0; [0] = FUN_13000d080 (notifier), [1] = FUN_13000cbf0; [2..] the
  "No device are defined ..." string, "__RESET", "RESET" and "$ m7900". +0x80 = 0x130011ee0
  ([0] = FUN_13000cb80); +0xe0 = 0x130012008 ([0] = FUN_13000d070) - the main vtable seen from
  -0x10 (interior view).
- Handles +0x10/+0x18/+0x20 = the three import thunks; module data:
  `set_module_data(&DAT_130014140, obj)`.
- One level deeper - FUN_13000d080 (notify switch): case 0 `hook_event_listener(3, obj+0xe0, &LPH, 0)`
  then case 0x5f `netnode_check(obj+0x78, "$ m7900", 0, 1)`; case 1 unhooks and `clr_module_data`;
  case 4 reads the ioport device and, when none is configured, synthesizes the **RESET vector**:
  `create_data(0xfffe)`, `get_word(0xfffe)`, `add_entry(reset)`, `set_cmt(0xfffe, "RESET")`, then
  resets the 7900 register set (sregs 5,6,7,0xb,0xe,0xf,0x10..0x16) over every segment and shows
  the "AUTOHIDE REGISTRY ... Mitsubishi 7900 family" box; case 8 is the device dialog; cases 5/0x56
  reload the device supstr; case 0x60 converts event supvals. FUN_13000d740 (the RESET helper) is a
  thin `get_default_reftype()` + `op_offset()` wrapper.
  Evidence: `decomp\m7900\fn_FUN_13000c900_13000c900.c`, `decomp\m7900\fn_FUN_13000d080_13000d080.c`,
  `decomp\m7900\dll_0x13000d740_13000d740.c`, `decomp\m7900\chain.txt`.

## m32r - LPH 0x13000c000, LPH[6] = 0x130003420 (FUN_130003420)

- Gate: `CMP EDX,0x59; JNZ -> return 0`.
- Object size: **0xf8** (`MOV ECX,0xf8`).
- Vtable: **0x1300096c0** at +0; [0] = FUN_130003d00 (notifier), [1] = FUN_130003710; [2..] embed
  the long "HELP\nM32R instructions ..." help text. Sub-table 0x130009670 at +0x80
  ([0] = FUN_1300036d0; its [10]/[11] alias the main vtable).
- Handles +0x10/+0x18/+0x20 = the three import thunks; module data:
  `set_module_data(&DAT_13000c140, obj)`.
- One level deeper - FUN_130003d00 (notify switch): case 0 `netnode_check(obj+0x78, "$ m32r", 0, 1)`
  and `setinf_flag(3,0x20,1)`; case 1 flushes +0xa0 and clears module data; case 4 reads
  **m32r.cfg** ioports, persists the device at supval 0x53 and selects the register-alias table
  stored at processor+0x38 (0x1300090a0 with aliases vs 0x130008ec0 without), option word at
  altval 0x41; case 8 is the M32R options dialog (synthetic instructions, register aliases);
  case 0x56 matches the processor name and traps `interr(0x2860)` on exhaustion; case 0x60 converts
  event supvals (tags 0x53 and 0x241). FUN_130003940 (the dialog display helper) is a
  `callui(0x1e, ...)` wrapper.
  Evidence: `decomp\m32r\fn_FUN_130003420_130003420.c`, `decomp\m32r\fn_FUN_130003d00_130003d00.c`,
  `decomp\m32r\dll_0x130003940_130003940.c`, `decomp\m32r\chain.txt`.

## Cross-checks and summary

- LPH[6] read from the tables themselves for all six: mc6812 0x130005820, mc6816 0x130003440,
  m740 0x1300020c0, m7700 0x130002f80, m7900 0x13000c900, m32r 0x130003420.
- ALL SIX gate on `param_2 == 0x59` (`CMP EDX,0x59`) - six more distinct ISAs (6812, 6816, M740,
  M7700, M7900, M32R), bringing the modules confirmed on the shared selector to 31. F369's
  reading (0x59 is a mode/phase selector, not a processor id) holds again.
- State-object sizes: mc6816 0xe8, m740 0xe8, m32r 0xf8, m7900 0x100, m7700 0x108, mc6812 0x160.
  The procs range stays 0x80 (S390/i860) .. 0x15e8 (ia).
- All six publish via `set_module_data`, and the module-data global is at **LPH+0x140** in every
  one (DAT_13000f140, DAT_130036140, DAT_130008140, DAT_13000a140, DAT_130014140, DAT_13000c140) -
  a consistent layout invariant, no deviation.
- Netnode namespaces exposed by the slot-[0] notifiers: **"$ mc6812"**, **"$ mc6816"**,
  **"$ m740"**, **"$ m7700"**, **"$ m7900"**, **"$ m32r"** - each `netnode_check(obj+0x78, ...)`
  in case 0 and re-opened in case 0x5f.
- All six notifiers are full notify switches (cases 0/1/4/8 plus 0x56 processor-name matching and
  0x60 event-supval conversion); all six persist the selected device at supval tag 0x53 (m32r also
  stores its option word at altval 0x41) and three hook extra event-listener tables (+0xe0 for
  mc6812/m7900, +0xe8 for m7700).
