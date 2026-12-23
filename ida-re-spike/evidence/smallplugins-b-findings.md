# smallplugins-b - six small IDA plugins: PLUGIN descriptors and init chains

Targets (all in `C:\Program Files\IDA Professional 9.3\plugins`): `makesig.dll`, `makeidt.dll`, `comhelper.dll`, `tds.dll`, `samaout.dll`, `uiswitch.dll`.
Image base for all six: `0x180000000`. Method: pefile dump of the `PLUGIN` export (`dump_plugin_struct2.py`), then Ghidra 12.2 headless decompilation in private projects under `C:\Users\palaa\code\zerg-work\smpb\` (`DecompileSelected.java`).
The packed qword 0 splits as `(flags << 32) | version`; in every DLL here the low dword is `0x384` (SDK version 900) and the high dword is the plugin flags.

## makesig.dll

PLUGIN export VA: `0x18001a000`.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x11000000384` | **version `0x384` (900), flags `0x11`** |
| 1 | `0x180001150` | init (code) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x180014d60` | comment -> "Creates a signature (and pattern) file from the database" |
| 5 | `0x180014da0` | help -> same string |
| 6 | `0x180014de0` | wanted_name -> "Create signature from database" |
| 7 | `0x0` | wanted_hotkey = NULL |

Init chain: `init 0x180001150` allocates the plugmod object and installs
- `+0x00` main plugmod vtable `0x1800150c0`: first entry `0x180004240` (run wrapper), `[1] 0x180001930` (destructor).
- `+0x68` action-handler vtable `0x1800150a8`: first entry `0x180001ca0` (activate), `[1] 0x180004570`, `[2] 0x1800018f0`, `[3] 0x180004240`, `[4] 0x180001930`.
It then registers action `"makesig:create_signature"` (label "Create ~S~IG file...", hotkey "Ctrl-Shift-F12", owner = plugmod) and attaches it to menu path `"File/Produce file/Create HTML file..."` (that literal string is really in the DLL). Plugmod is stored in `DAT_18001a2e0`.

Behavior: wrapper `0x180004240` derives output names from the input path (`.sig`/`.pat` via `DAT_180015064`/`DAT_18001505c`) and calls the two generators `FUN_1800029e0` then `FUN_1800030f0`; the activate entry `0x180001ca0` asks for an output file (`ask_file`), confirms overwrite ("%s already exists. Do you want to overwrite it?"), then calls the same two generators. Net effect: writes signature and pattern files from the current database.

## makeidt.dll

PLUGIN export VA: `0x180008000`.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x14000000384` | **version `0x384` (900), flags `0x14`** |
| 1 | `0x180001000` | init (code) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x180005340` | comment -> "Create .IDT file" |
| 5 | `0x180005360` | help -> "Create .IDT file from the current disassembly\n\nThe current disassembly should be a .DLL disassembly" |
| 6 | `0x1800053c8` | wanted_name -> "Create IDT file" |
| 7 | `0x1800053d8` | wanted_hotkey -> "Alt-F6" |

Init chain: `init 0x180001000` first gates on `getinf(5)==0xb` and `get_entry_qty()>=2`, allocates a `0x88` object and installs
- `+0x00` main vtable `0x180005448`: first entry `0x180003140` (run wrapper), `[1] 0x180001700` (destructor), `[2] 0x180003060`, `[3] 0x180001660`.
- `+0x68` event-listener vtable `0x180005458`: first entry `0x180003060` (event callback), `[1] 0x180001660`.
If plugin option `"makeidt"` equals `"auto"` it calls `hook_event_listener(3, object+0x68, object, 0)`.

Behavior: run wrapper `0x180003140` writes an `.IDT` file via `FUN_180002350` - in auto mode (arg 2) the name is derived from the root filename, otherwise it prompts with `"*.idt"`. Event callback `0x180003060` does the same on event 3 and then calls `qexit(0)`, so auto mode writes the IDT and exits IDA.

## comhelper.dll

PLUGIN export VA: `0x180007000`.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x10000000384` | **version `0x384` (900), flags `0x10`** |
| 1 | `0x180001010` | init (code) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x180005390` | comment -> "Automation of COM analysis" |
| 5 | `0x18000538a` | help -> "" (empty) |
| 6 | `0x1800053b0` | wanted_name -> "COM Helper" |
| 7 | `0x18000538a` | wanted_hotkey -> "" (empty) |

Init chain: `init 0x180001010` gates on `getinf(5)==0xb` and `*(int*)(get_ph()+4)==0`, probes netnode `"$ comhelper"` (or the presence of `CoCreateInstance`), allocates a `0x110` object and installs
- `+0x00` main vtable `0x180005440`: first entry `0x1800034c0` (run wrapper), `[1] 0x180002610` (destructor), `[2] 0x18000250c`, `[3] 0x180002ad0`.
- `+0x68` vtable `0x180005450`: first entry `0x18000250c` (destructor thunk), `[1] 0x180002ad0`.
- action-handler vtable `0x180005408` (`0x1800027d0`, `0x1800037c0`, ...) for action `"comhelper:scan_for_clsids"` ("Scan for CLSIDs"); a second handler vtable `0x180005420`; event-listener vtable `0x180005430` (first entry `0x180003380`) hooked via `hook_event_listener(0, ...)`.
`set_module_data(&DAT_180007140, object)` records the instance.

Behavior: run wrapper `0x1800034c0` toggles the state byte at `+0x108`, shows "This is a COM HELPER plugin" text ("It watches for the GUID variables and renames them ... adds the corresponding vtable to the list of structures") and persists the state to netnode `"$ comhelper"` (supval tag `0x41`). The action's first entry `0x1800027d0` forwards to `FUN_180003570`, the CLSID scan.

## tds.dll

PLUGIN export VA: `0x180008000`.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x11900000384` | **version `0x384` (900), flags `0x119`** |
| 1 | `0x180001000` | init (code) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x180006380` | comment -> "Load debug information from a TDS file" |
| 5 | `0x1800063b0` | help -> (data pointer) |
| 6 | `0x180006448` | wanted_name -> "Load TDS file" |
| 7 | `0x180006456` | wanted_hotkey -> "" (empty) |

Init chain: `init 0x180001000` returns NULL unless netnode `"$ PE header"` exists, allocates a `0xa8` object and installs
- `+0x00` main vtable `0x180006478`: first entry `0x180003c60` (run wrapper), `[1] 0x180001200` (destructor), `[2] 0x180003b40`, `[3] 0x1800011b0`.
- `+0x68` vtable `0x180006488`: first entry `0x180003b40` (event callback), `[1] 0x1800011b0`.
It also stores the `"$ PE header"` netnode at `+0x98` and hooks event 0.

Behavior: run wrapper `0x180003c60` loads TDS debug information into the database: it checks the netnode altval, parses the TDS stream sections ("global symbols", "modules", "linenumbers", "local symbols") with progress "Loading TDS information", applies them to functions/symbols and ends with `callui(0x18,10,0)`. Event callback `0x180003b40` on event `0x5f` re-checks the `"$ PE header"` netnode.

## samaout.dll

PLUGIN export VA: `0x180005000`.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x10000000384` | **version `0x384` (900), flags `0x10`** |
| 1 | `0x180001000` | init (code) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x1800032f0` | comment -> "SAMA ASM generator" |
| 5 | `0x180003310` | help -> "SAMA ASM generator\n\nThis module allows .ASM files to be saved from SAM8 disassemblies in SAMA format" |
| 6 | `0x180003378` | wanted_name -> "Save SAMA .ASM file" |
| 7 | `0x18000338c` | wanted_hotkey -> "Alt-Z" |

Init chain: `init 0x180001000` gates on `*(int*)(get_ph()+4)==0x8020` (SAM8 processor), allocates a `0x68` object and installs main vtable `0x180003458`: first entry `0x180001700` (run wrapper), `[1] 0x1800011b0` (destructor).

Behavior: run wrapper `0x180001700` asks for an output `.asm` name (default from the root filename), offers Append/Overwrite/Cancel when it exists, generates the SAMA assembly with `FUN_180001320` (up to 0x10000 lines), and reports "SAMA Assembler file created, total %i lines."

## uiswitch.dll

PLUGIN export VA: `0x180005000`.

| idx | value | interpretation |
|----:|-------|----------------|
| 0 | `0x11000000384` | **version `0x384` (900), flags `0x11`** |
| 1 | `0x180001000` | init (code) |
| 2 | `0x0` | term = NULL |
| 3 | `0x0` | run = NULL |
| 4 | `0x180003c84` | comment -> "" (empty) |
| 5 | `0x180003c83` | help -> "" (empty) |
| 6 | `0x180003c88` | wanted_name -> "Specify switch idiom" |
| 7 | `0x180003c9d` | wanted_hotkey -> "" (empty) |

Init chain: `init 0x180001000` allocates the plugmod object and installs
- `+0x00` main vtable `0x180003cf0`: first entry `0x180001f30` (run wrapper), `[1] 0x180001320` (destructor).
- `+0x70` action-handler vtable `0x180003cd8`: first entry `0x180001400` (activate), `[1] 0x180001f40`, `[2] 0x1800013b0`, `[3] 0x180001f30`, `[4] 0x180001320`.
It registers action `"uiswitch:SpecSwitchIdiom"` ("Specify switch idiom..."), attaches it to menu `"Edit/Other/Create"` (removing it again if the attach fails), and opens netnode `"$ ignore micro"`.

Behavior: run wrapper `0x180001f30` and action first entry `0x180001400` both forward to `FUN_180001460`, the manual switch-idiom declaration: it requires the cursor to be on a table jump instruction, reads `get_switch_info`, fills a dialog ("Manual switch declaration" - jump table address, element count, element size, shift, base, idiom start, input register, default jump, separate value table), validates it and commits with `set_switch_info` + `create_switch_table` + `create_insn`, ending with "Switch information has been stored".

## Summary

| DLL | PLUGIN VA | qword0 | version | flags | init |
|-----|-----------|--------|---------|-------|------|
| makesig.dll | `0x18001a000` | `0x11000000384` | `0x384` | `0x11` | `0x180001150` |
| makeidt.dll | `0x180008000` | `0x14000000384` | `0x384` | `0x14` | `0x180001000` |
| comhelper.dll | `0x180007000` | `0x10000000384` | `0x384` | `0x10` | `0x180001010` |
| tds.dll | `0x180008000` | `0x11900000384` | `0x384` | `0x119` | `0x180001000` |
| samaout.dll | `0x180005000` | `0x10000000384` | `0x384` | `0x10` | `0x180001000` |
| uiswitch.dll | `0x180005000` | `0x11000000384` | `0x384` | `0x11` | `0x180001000` |
