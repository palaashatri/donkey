# smallplugins-a findings: strings / unpack / uunp / nextfix / callee / bdescr

Worker: @smallplugins-a (swarm). DLLs from `C:\Program Files\IDA Professional 9.3\plugins`.
Descriptor dumped with `ida-re/tools/dump_plugin_struct2.py` (pefile), decompilation with a
private Ghidra 12.2 project (`zerg-work/smpa`, headless + `DecompileSelected.java`).

Packed descriptor qword [0] splits as `(flags << 32) | version`; both dwords reported below.
Flag bit names (IDA SDK plugin flags): 0x1 PLUGIN_MOD, 0x2 PLUGIN_DRAW, 0x4 PLUGIN_SEG,
0x100 PLUGIN_MULTI.

---

## strings.dll

- PLUGIN descriptor VA: **0x180005000** (image base 0x180000000)
- Packed qword [0]: **0x10000000384** -> **version = 0x384 (900)**, **flags = 0x1** (PLUGIN_MOD)
- Descriptor slots: [1] init = **0x180001000**; [2] term = 0; [3] run = 0;
  [4] = 0x1800031e0 "This is a sample plugin. It does nothing useful";
  [5] = 0x180003210 (data ptr); [6] = 0x1800032c0 "Sample plugin"; [7] = 0x1800032ce (data ptr);
  [8] = 0xffffffff; [9]-[13] = 0
- Init chain: init **0x180001000** -> object vtable **0x1800032f0** -> first entry **0x180001270** (run);
  subobject at +0x68 vtable **0x180003300** -> first entry **0x180001240** (ui_callback)
- Behavior: SDK sample "vcsample" plugin. Init returns 0 when getinf(5) == 0x12, otherwise allocates a
  0x88-byte plugmod (stores get_ph/get_ash/get_eah), reads option string "vcsample" and logs
  "command line options: %s". The first callback entry prints
  "vcsample plugin has been called with arg %zu" and returns 1; the ui_callback logs
  "ui_callback %td" for every event except 0x17/0xe; the destructor calls remove_event_listener.

## unpack.dll

- PLUGIN descriptor VA: **0x180004000**
- Packed qword [0]: **0x384** -> **version = 0x384 (900)**, **flags = 0x0**
- Descriptor slots: [1] init = **0x180001070**; [2] term = **0x1800010e0**; [3] run = **0x180001000**;
  [4]/[5]/[6] = 0x180003218/0x180003208/0x180003228 "ELF unpacker" (comment/help/name);
  [7] = 0x180003235 (data ptr); [8] = 0x2b992ddfa232; [9]-[13] = 0
- Init chain: init **0x180001070** -> detect wrapper **0x1800013f0** -> unpack worker **0x1800010f0**
  (run entry **0x180001000** reuses the same wrapper). This DLL has no plugmod vtable (plain plugin).
- Behavior: packed-file detector/unpacker despite the "ELF unpacker" descriptor strings. The wrapper
  compares 0x46 bytes at getinf(0x10) against a signature table (0x1800031c0, 0xFF = wildcard) and
  the worker XOR-decodes the payload with a CRC-like rolling keystream, then setinf(0xf)/setinf(0x10)
  to the new entry point and adds entry "start". The user is asked
  "A packed file is detected. Do you want to unpack it automatically?" (or
  "The input file is not packed with a known method. Continue anyway?") with enable_auto saved/restored.

## uunp.dll

- PLUGIN descriptor VA: **0x18000a000**
- Packed qword [0]: **0x10000000384** -> **version = 0x384 (900)**, **flags = 0x1** (PLUGIN_MOD)
- Descriptor slots: [1] init = **0x180001010**; [2]/[3] = 0; [4]/[5]/[6] = 0x180006450
  "Universal PE unpacker"; [7] = 0x180006466 (data ptr); [8] = 0x1800073d8 "PG";
  [9] = 0x1800073d0 "uunp"; [10] = 0x180006b68 "$ uunp"; [11] = 0x180007220 (data);
  [12] = 0x5; [13] = 0x100
- Init chain: init **0x180001010** -> object-filling wrapper **0x1800011b0** -> main vtable
  **0x1800064d8** -> first entry **0x180003060** (run); listener subobject at +0x80 vtable
  **0x1800064c8** -> first entry **0x180003000** (event callback)
- Behavior: Universal PE unpacker. Init gates on procnum 0 and getinf(5) == 0xb, allocates a 0x270-byte
  plugmod, hooks an event listener and calls set_module_data(&DAT_18000a1a0). First entry (run): with
  arg 2 it shows a "Reconstruction parameters" dialog (original entrypoint, code start/end, IAT
  start/end) persisted in netnode "$ uunp" altval 0x41; otherwise it warns that execution will be
  started and suspended after the packer, launches the program under the debugger (win32), hooks
  notification point 2 and asks for the OEP range plus output resource file name. Event callback
  0x180003000 reacts to event 0x5e by calling FUN_180004780.

## nextfix.dll

- PLUGIN descriptor VA: **0x180003000**
- Packed qword [0]: **0x10000000384** -> **version = 0x384 (900)**, **flags = 0x1** (PLUGIN_MOD)
- Descriptor slots: [1] init = **0x180001000**; [2]/[3] = 0;
  [4] = 0x1800021c0 "Find the next fixup in the code"; [5] = 0x1800021e0 (data ptr);
  [6] = 0x180002250 "Jump to next fixup"; [7] = 0x180002263 (data ptr); [8] = 0xffffffff; [9]-[13] = 0
- Init chain: init **0x180001000** -> object vtable **0x180002278** -> first entry **0x1800010d0** (run)
- Behavior: init allocates a 0x68-byte plugmod (no filetype gate). First entry gets the current
  address via callui 0xb, calls get_item_end + get_next_fixup_ea and jumps there via callui 0x73 with
  (-1, 1). Second vtable entry 0x180001080 is the destructor.

## callee.dll

- PLUGIN descriptor VA: **0x180005000**
- Packed qword [0]: **0x10000000384** -> **version = 0x384 (900)**, **flags = 0x1** (PLUGIN_MOD)
- Descriptor slots: [1] init = **0x180001000**; [2]/[3] = 0;
  [4] = 0x180003220 "Change the callee address"; [5] = 0x180003240 (data ptr);
  [6] = 0x180003338 "Change the callee address"; [7] = 0x180003358 "Alt-F11";
  [8] = 0x2b992ddfa232; [9]-[13] = 0
- Init chain: init **0x180001000** -> object vtable **0x180003370** -> first entry **0x180001190** (run)
- Behavior: init gates on procnum: allowed only 0, 0xc (mips) or 0xd (arm), then allocates a 0x68-byte
  plugmod. First entry lets the user change the address of an indirectly called function (e.g.
  "call esi", Alt-F11): it picks netnode "$ mips" / " $arm" / "$ vmm functions" by processor, and for
  the current code ea asks for a callee address or function name (HELP text included), then
  stores/deletes altval 0x141 in that netnode and marks the range for autoanalysis (0x28).

## bdescr.dll

- PLUGIN descriptor VA: **0x180007000**
- Packed qword [0]: **0x10700000384** -> **version = 0x384 (900)**, **flags = 0x107**
  (= PLUGIN_MULTI 0x100 | PLUGIN_SEG 0x4 | PLUGIN_DRAW 0x2 | PLUGIN_MOD 0x1)
- Descriptor slots: [1] init = **0x180001000**; [2]/[3] = 0;
  [4] = 0x180004280 "Create/delete/view Borland's RTTI descriptors";
  [5] = 0x1800042b0 (data ptr); [6] = 0x180004270 "Borland RTTI";
  [7] = 0x18000427d (data ptr); [8] = 0x2b992ddfa232; [9]-[13] = 0
- Init chain: init **0x180001000** -> object vtable **0x180004dd8** -> first entry **0x180001c80** (run)
- Behavior: init gates on procnum 0, (getinf(3) & 6) == 2, getinf(5) in {0xb, 0xc} and
  (getinf(0x39) & 0xf) in {2, 8}, then allocates a 0x70-byte multi-instance plugmod
  (word fields at +0x68/+0x6c). First entry shows the "Borland RTTI descriptors" dialog (list
  descriptors/problems, delete lists, create C++/Pascal descriptors, RTTI type radio buttons) using
  netnodes 0xbc1/0xbc2/0xbc3; it also accepts plugin arguments 1-6 from plugins.cfg to run one action
  non-interactively. Remaining vtable entries include 0x1800011b0 (destructor) and further handlers.
