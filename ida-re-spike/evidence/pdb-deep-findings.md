# pdb.dll core loading chain - function-level deep dive

Binary: `C:\Program Files\IDA Professional 9.3\plugins\pdb.dll` (PE64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\pdb-deep\proj` (one import,
`-noanalysis`), decompilation with `DecompileSelected.java`; retained C in
`C:\Users\palaa\code\zerg-work\pdb-deep\decomp\`, import-name map in `thunkmap.txt`/`importmap.txt`.
Everything below is from the decompiled code, not from IDA SDK assumptions; where a call's exact
IDA-side meaning is not provable from the DLL alone it is described by behavior.

## 0. Registration and option parsing (extends F47)

- `PLUGIN` @0x18006d000 (v900, flags 0x111). init `0x180001010`.
- `0x180001010` (init): `qalloc_or_throw(0x200)` -> ctor `FUN_1800035c0` -> `FUN_1800146d0(obj,&status)`
  -> if status==0: `callui(0x449, obj+0x1e8)`, `set_module_data(0x18006d280, obj)`, keep object;
  else release through vtable slot 1 (`obj->vtbl[1](obj,1)`) and return 0.
- `FUN_1800146d0` @0x1800146d0 - option parser. Reads `get_plugin_options("pdb")` (string at
  0x180058b10 = "pdb"), splits on `:`, `strcmp`s each token:
  - `"off"`      (0x1800540e4)  -> status byte = 1 (plugin disabled; caller releases object)
  - `"msdia"`    (0x18005a918)  -> dword@+0x1cc = 1
  - `"pdbida"`   (0x18005a920)  -> dword@+0x1cc = 2
  - `"fallback"` (0x18005a928)  -> dword@+0x1d0 = 1
  - `"nofallback"` (0x18005a938) -> dword@+0x1d0 = 0
  - anything else -> `FUN_18000c880(message)` then `swi(3)` (trap). Message at 0x18005a95e:
    "Wrong option for the PDB plugin." plus the valid-option list ("pdbida  use PDBIDA provider",
    "msdia   use MSDIA provider"). On entry dword@+0x1cc=0, +0x1d0 stays as ctor left it (-1).
- `FUN_1800035c0` @0x1800035c0 - ctor of the 0x200-byte loader object (see layout below).

## 1. Loader object layout (0x200 bytes) - from `FUN_1800035c0`

| offset | contents |
|---|---|
| +0x000 | vtable A = 0x180054110 (4 slots: 0x180026670, 0x180005390, 0x180013ac0, 0x180004fdc) |
| +0x008/+0x010/+0x018 | `get_ph()` / `get_ash()` / `get_eah()` handles |
| +0x068 | vtable B = 0x180054120 (2 slots: 0x180013ac0, 0x180004fdc) - event-listener sub-interface |
| +0x090..+0x188 | zeroed (0xf8 bytes) |
| +0x188 | dword 0x5d8a |
| +0x18c | dword -1 |
| +0x1c0 | dword 2 (default provider; checked before loading) |
| +0x1c4 | byte 0 |
| +0x1c8 | dword 1 |
| +0x1cc | dword provider override from option (0/1/2) |
| +0x1d0 | dword MSDIA fallback (-1/0/1) |
| +0x1d8 | list head (sentinel node, 0x40 bytes: self-linked, u16@+0x18 = 0x101) |
| +0x1e0 | qword 0 |
| +0x1e8 | pointer to 0x58-byte sub-object, vtable 0x180059cc0, back-pointer at sub+0x28 |
| +0x1f0 | dword 3 |
| +0x1f4 | dword -1 |
| +0x1f8 | word 0 |

Ctor also calls `hook_event_listener(0, obj+0x68, obj, 0)` (import 0x18004e994) so the object at
+0x68 with vtable B is registered as an event listener.

## 2. Load entry - `FUN_180026670` @0x180026670 (vtable A slot 0)

Dispatch on `param_2` (load reason/mode), with the loader in `param_1`:

- **case 4**: builds qstring from 0x18005a908 ("$ dbg_params"), `netnode_supval(str,0,&buf,0x18)`;
  on short read: if not `under_debugger` -> `interr(0x7777)` + `swi(3)`, else `swi(3)`.
  Copies the 0x18-byte record, ORs flag 8 into the record flags, calls `FUN_1800078b0(loader, rec)`.
- **case 3**: `netnode_check(&node,"$ pdb",0,1)`; `netnode_altval(node,0,0x41)`;
  `netnode_qsupstr(node,&str,0,0x53)`; splits the string at ':' and compares the first field with
  "pdb" (`_stricmp`); sets record[0]/record[3] path qstrings accordingly; `netnode_altval(node,2,0x41)`
  toggles record flag 0x10; on invalid data prints message 0x18005a4c0 ("...called without a
  filename") or 0x18005a470 ("...without an imagebase").
- **case 0**: `FUN_180008c30(rec)` (locate PDB from PE header path / directory enumeration).
- **case 1**: `FUN_18000eb90(rec)` (alternate locator).
- Then `FUN_1800078b0(loader, rec)` (apply).

## 3. PDB file location - `FUN_180008c30` @0x180008c30

- `netnode_check(&n,"$ PE header",0,0)` (0x18005a2c0), `netnode_altval(n,-2,'A')` -> rec+0x60.
- Picks the input-file path (rec[0] or rec[3] qstring), `qstrncpy` into a 0x104 buffer.
- `FUN_180008bf0("Load PDB file", FUN_18000c4a0, pathbuf, rec+0x60)` - thin wrapper over
  `callui(0x1e, title, &args)`, i.e. IDA's file enumeration service with a callback.
- `FUN_18000c4a0` @0x18000c4a0 (enumeration callback): for handled codes it queries attributes
  0x14 and 0x1e through the callback context vtable (`(*ctx)[0]`), then
  `(*ctx)[0x10](ctx, 10, bool)`; bool = `(attr14==0 || attr1e!=0)`.
- The resulting name is compared by `get_file_ext` + `_stricmp(...,"pdb")`: a match is stored in
  rec[0..2], anything else in rec[3..5]; flags bit 1 (found) and bit 4 (via search) updated.

## 4. Apply a located PDB record - `FUN_1800078b0` @0x1800078b0

- Opens the `$ pdb` netnode (`netnode_check(&n,"$ pdb",0,1)`) and takes a global lock/qstring
  (imports 0x18004ea18 / 0x18004ea1e).
- `FUN_180012370(loader)` then copies loader+0x78 qstring into rec+9.
- Chooses provider branch: if `*(int*)(loader+0x1c8)==1` -> use rec flags bit 8; if ==2 -> forced;
  else based on flags. Logs "PDB: symbol servers will be used" (0x180054130) or
  "PDB: local directories search only" (0x180054158) when `debug` bit 0x400000 is set.
- Sets/clears rec flags bit 0x100.
- **PDBIDA branch** (when loader+0x1c0==2 or rec flag 8): logs "PDB: using PDBIDA provider"
  (0x180059988); loops `FUN_18002a800(&desc)` -> `FUN_180009b60(loader,&desc)` -> release
  `FUN_18002a010(&desc)` -> `FUN_180008b20(rec,0)` (next file) until exhausted.
- **MSDIA branch**: logs "PDB: using MSDIA provider" (0x1800599c0); loop allocates a 0x68-byte
  object, `FUN_180014060(obj, rec)` (open PDB), `FUN_180009b60(loader, obj[2])`, release
  `FUN_1800046d0(&obj)`; maps negative status codes to message pointers through table 0x180053b80
  (PDB error range 0x8009xxxx) and prints "PDB: could not process file ... with DIA: %s"
  (0x18005a858); special case -0x7fffbffe ("MS DIA SDK is not installed", messages 0x180058d18/0x180058d50).
- On error, computes a compiler id from the input file's machine type and calls
  `FUN_180029ab0(...)`; final `netnode_supset(node,0,&result,8,0x41)` stores the result byte.
- Trap path: `FUN_180006d50()` + `swi(3)` in the map-insert helpers if node count limit reached.

## 5. Per-file apply wrapper - `FUN_180009b60` @0x180009b60

```
get_idati()                                   // import 0x18004ea72
FUN_1800038c0(ctx, loader, idati, file_desc)   // 0x90-byte context, vtable 0x1800591c8
ctx.vtbl[0] = 0x18005a150                      // slot 0 overwritten before use with 0x18005a150
status = (*file_desc->vtbl[0x58/8])(file_desc) // descriptor method at +0x58
sym = FUN_18000b5e0(file_desc, status)         // std::map lookup by id
res = FUN_180009190(ctx, sym)                  // type/symbol import
if (sym) (*sym->vtbl[0x120/8])(sym,1)          // release
FUN_180004980(ctx)                            // context dtor
return res
```

## 6. Type-import context - `FUN_1800038c0` @0x1800038c0

Builds a 0x90-byte object: vtable 0x1800591c8; +0x08 loader; +0x10/+0x20/+0x30/+0x40/+0x50/+0x60
five self-linked list sentinels (0x40/0x30/0x20/0x40/0x20/0x88-byte allocations, u16 marker 0x101 at
+0x18 of each); +0x78 idati; +0x80 file descriptor; +0x88 byte 0.
Vtable 0x1800591c8 slots: 0x1800059c0, 0x180005ed0 (returns 0), 0x180005ed0, 0x18000c8b0,
0x180010070, 0x180011f80, guard, 0x180010d80.

## 7. Import driver - `FUN_180009190` @0x180009190

- `status = (*ctx->vtbl[1])()` (init).
- If descriptor flags (`*(desc+8)+0x70`) bit 2: logs "Handling types ..." (0x180059920) and asks the
  provider (ctx+0x80) for type classes 0xc, 0xb, 0x11 via its vtable slot +8; logs
  "PDB: loaded %d type%s" (0x180059908).
- If flags bit 0x10: logs "Handling symbols ..." (0x180059938); provider slot +0x10 is called in a
  loop while ctx slot +0x18 returns true - the symbol/name apply loop; then classes 7 and 10.
- If ok: logs "Creating virtual function tables ..." (0x180059950), `FUN_18000bd80(ctx)`
  (finalize: merges compiland/file names into idati, builds vftables), closes progress.
- With vtable 0x18005a150 installed by `FUN_180009b60`, the slots used here are: slot 1 =
  `FUN_180008f10` (init), slot 3 = `FUN_180012e10` (per-symbol callback), slot 2 = `FUN_180005ed0`
  (returns 0, called once after the loop).

## 8. Open PDB file - `FUN_180014060` @0x180014060 (file object +0x10 gets the session)

- `CoInitialize(0)` guarded by global 0x18006d288.
- `FUN_18000ad30(obj, &version)` - load MSDIA (see below).
- If a direct .pdb path is present: copy it, `LoadLibraryA("symsrv.dll")` (0x180058e58),
  `GetProcAddress(SymbolServerGetOptionData)` (0x180058e68), `GetProcAddress(SymbolServerSetOptions)`
  (0x180058e88); option data 0x800/1 saved and restored around the load; then
  `FUN_180013130(obj, rec, path)` and `FreeLibrary(symsrv.dll)`.
- Else: `FUN_1800094f0(obj+0x18, path, rec+6, fallback)`; on -0x7f92fffa/-0x7f92fff9 (PDB open errors)
  bail out; `FUN_180004c60(obj+0x50, rec)`.
- `(*session->vtbl[0x40/8])(session,&pdb)` then `(*pdb->vtbl[0x20/8])(pdb, rec[0xc])` when imagebase
  known (logs "PDB: using load address %a"), `(*pdb->vtbl[0x28/8])(pdb,&sym)`.
- Allocates the 0x40-byte "PDB source" object (vtable 0x180058a90) stored at obj+0x10 with fields:
  +0x08 rec, +0x10 dword -1, +0x14 dword 0, +0x18 qword -1, +0x20 dword -1, +0x28 session ptr,
  +0x30 provider, +0x38 symbol ptr.
- Machine type from `(*sym->vtbl[0x2f0/8])` -> compiler id written at src+0x10: 0x14c->0x44,
  0x1f1->0x44, 0x1c0/0x1c2->0x65, 0x1c4->0x68, 0x1f0->0x43, 0x1f2->0x45, 0x200->0x80,
  0x8664->0xd0, 0xaa64->0xf6, otherwise 3. src+0x14 = version dword; src+0x20 = machine.

## 9. DIA/msdia loading - `FUN_18000ad30` @0x18000ad30

- Tries `CoCreateInstance(CLSID_table[i], 0, 1, IID 0x180059158)` for entries at 0x18006d040.
- On failure tries `LoadLibraryA(name)` with the msdia DLL name table at 0x180053ff8
  (strings 0x180054030..0x180054090: msdia140/120/110/100/90/80/71.dll), `GetProcAddress` of
  DllGetClassObject (0x180063f98), `(*f)(clsid, iid, &obj)`, then `(*obj->vtbl[0x18])(obj,0,IID,out)`.
- Stores the DIA interface at loader+0x18, version at *param_2 (table 0x180053fd8), logs
  "PDB: using DIA dll \"%s\"" (0x180059180) and "PDB: DIA interface version %d.%d" (0x1800591a0).

## 10. Provider selection - `FUN_180013130` @0x180013130 and `FUN_180012eb0` @0x180012eb0

`FUN_180013130` builds the ordered provider list (from `callui(0x3ec)` config; bit 1 of dbg+0x20 adds
the fallback) and calls `FUN_180012eb0(loader, rec, provider_id)` for each until success or
-0x7f92fffb.

`FUN_180012eb0`:
- id 0 -> 0x18-byte object, vtable 0x180058ba0, +0x08 path qstring, +0x10 = -1 (open by PDB path).
- id 1 -> 8-byte object, vtable 0x180058bb8 (open by executable).
- ids 1/3 use `rec+0x60` as image base (returns 0x80004005 if -1).
- Calls provider `(*vtbl[0x10])()` (open), then the session at loader+0x18
  `(*session->vtbl[0x30])(session, path, exe_path, &cb_struct)` where cb_struct =
  {0x180058bd0, 0x180058c30, 0x180058c50, 1, base, provider, loader}.
- Provider vtables: 0x180058ba0 = {0x180005200, 0x180023e80, 0x180026d20, 0x180005260, 0x180023f00,
  0x180011f80, 0x180005c40, 0x180005a60}; 0x180058bb8 = {0x180005260, 0x180023f00, 0x180011f80,
  0x180005c40, 0x180005a60, 0x180005ea0, 0x180005a90, 0x180005ac0}.

## 11. Session open - `FUN_1800094f0` @0x1800094f0

- Builds the magic string (0x180058ea0 with GUID text) and calls `(*session->vtbl[0x28])`
  (loadAndValidateDataFromPdb) with (path, clsid, sig, age); logs
  "PDB: Trying to load PDB \"%S\" (guid %s, sig 0x%08X, age 0x%08X)" (0x180058ed0) and
  "PDB: loadAndValidateDataFromPdb(\"%S\"): %s" (0x180058f10).
- If signature/age mismatch prompts via `FUN_180008e10(0,msg)` -> retry with `(*vtbl[0x20])`
  (loadDataFromPdb), logging 0x180058fc0.
- Error strings map through the same 0x8009xxxx range check, table at 0x180053b80.
- Returns HRESULT; 0 = success.

## 12. Symbol enumeration into the module map

- `FUN_18000cb40` @0x18000cb40 (sub-object vtable 0x180059cc0 slot 6) and `FUN_18000cf30`
  @0x18000cf30 (slot 7): both call `FUN_18000ca40(loader, ea)` to resolve the owning module, then
  `(*session->vtbl[0x28 or 0x20/0x30])(session, &entries, ..., ea, mode)`; entries are 0x28-byte
  records copied into per-key vectors of a std::map (key = dword at +0x14). Modes: 2 -> 5,
  3/4 -> 0 with an extra query, 6 -> 7. Traps: `FUN_180006d50` + `swi(3)` on map overflow,
  `swi(3)` (with optional `interr(0x75db)`) on provider failure.
- `FUN_180007370` @0x180007370 (slot 2): inserts a module range into the map at loader+0x30
  (key = start EA); node 0x90 bytes: +0x20 start, +0x28 name qstring, +0x58 size, +0x60 limit,
  +0x68 byte "loaded". Trap: `FUN_180006d50` + `swi(3)` when node count == 0x1c71c71c71c71c7.
- `FUN_18000c400` @0x18000c400 (slot 3): red-black tree erase helper (`FUN_180006180(map, node)`).
- `FUN_18000ca40` @0x18000ca40: lower_bound(ea) over the module map; on a hit lazily loads the
  module (`FUN_180013b80(range+0x28, name, path, size, ...)`, logs "PDBSRC: loading symbols for '%s'..."
  0x180059d28), marks node+0x68 = 1, returns range+0x28; on load failure erases the node and returns 0.

## 13. Event listener and destructor

- `FUN_180013ac0` @0x180013ac0 (vtable B slot 0, registered via hook_event_listener):
  event 0x5e -> `FUN_18004e720(*va_arg)`; event 0x60 -> qstring from 0x18005a45c, TLS-guarded
  initialization of global 0x18006d080 (4 qwords, SRW lock at 0x18006d2f8), then
  `cvt64_node_supval_for_event(va, 0x18006d080, 4)`. Other events ignored (returns 0).
- `FUN_180005390` @0x180005390 (vtable A slot 1): resets vtables, `callui(0x44a, subobj)`,
  releases sub-object via slot 0x60, `clr_module_data(0x18006d280)`, removes listener
  (`remove_event_listener`), frees the three list sentinels and qstrings, sets vtable 0x1800540f8
  then optionally frees the 0x200 block (guard-checked icall).

## 14. Reader-path evidence (strings)

- dbghelp path: "dbghelp.dll" 0x18005a9f0, "SymEnumSymbols" 0x18005aa58, "EnumSymbols" 0x18005aad8,
  "PDB plugin: Essential DBGHELP.DLL functions are missing" 0x18005aa90.
- MSDIA path: msdia DLL list 0x180054030..0x180054090, "PDB: using MSDIA provider" 0x1800599c0,
  "MSDIA: pdb file \"%S\" matched" 0x180058cf8.
- Native raw-MSF path (PDBIDA provider): "Microsoft C/C++ MSF 7.00" 0x18005b8a0,
  "Invalid PDB stream size" 0x18005b8f0, "Unsupported PDB stream version %d" 0x18005b908,
  "Could not find PDB stream" 0x18005b930, "PDB: deleted names bitset is not empty, unsupported"
  0x18005b990, "PDB: DebugInfo stream is empty" 0x18005b9e8, "PDB: DbgTokenRidMap is not
  implemented yet" 0x18005ba08, "PDB: failed to read section headers" 0x18005ba70,
  "PDB: /NAMES is absent" 0x18005bab0. "PDB: using PDBIDA provider" 0x180059988.
- Symbol-server path: symsrv.dll + SymbolServerGetOptionData/SetOptions (0x180058e58/e68/e88),
  "_NT_SYMBOL_PATH" 0x1800539c8, "*http://msdl.microsoft.com/download/symbols" 0x180053b48,
  "Downloading pdb..." 0x180058e10.

## 15. Trap/assert paths seen

| site | condition | action |
|---|---|---|
| 0x1800146d0 | unknown "pdb" option token | message + `swi(3)` |
| 0x180026670 | netnode supval short read | `interr(0x7777)` + `swi(3)` (or bare `swi(3)` under debugger) |
| 0x180007370 | map node count == 0x1c71c71c71c71c7 | `FUN_180006d50` + `swi(3)` |
| 0x18000cf30 | map node count == 0x3ffffffffffffff | `FUN_180006d50` + `swi(3)` |
| 0x18000cf30 | provider call failed, not `param_5==6` | `interr(0x75db)` + `swi(3)` if under debugger, else `swi(3)` |
| 0x18000cf30 | type id not in switch (0xc/0xd/0xf/0x12/0x1f) | compiler id default 3 |

## 16. Open points

- Exact meaning of loader+0x1c0 vs +0x1c8 vs +0x1cc (provider selection precedence) - only partially
  resolved: 0x1cc is the command-line override, 0x1c0 is checked ==2 before the PDBIDA branch.
- The 0x28-byte per-symbol record fields (only the +0x14 dword key is proven).
- Sub-object vtable 0x180059cc0 slot 0/1 semantics (`FUN_18000c610` calls `FUN_180012b80` /
  `FUN_180012370`; `FUN_18000f930` returns 1).
