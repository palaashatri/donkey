# runtimes-w13: svdimport.dll - the last inventory-only plugin (F674)

Worker: runtimes-w13. Date: 2026-12-23. Target: `C:\Program Files\IDA Professional 9.3\plugins\svdimport.dll`
Scope: this one DLL only (own workspace `C:\Users\palaa\code\zerg-work\runtimes-w13\`). Private Ghidra 12.2 project `zerg-work\runtimes-w13\ghidra-project` (`svdimport`), decompiles via `ida-re\tools\ghidra-scripts\DecompileSelected.java`.

Method: PE headers with pefile 2024.8.26 plus a raw `struct` cross-read; descriptor/pointers resolved from file bytes by RVA mapping; decompilation in the private Ghidra project (fully analyzed, 13 s). Field layout of `plugin_t` was cross-checked against two report-documented descriptors (eh34: +0x08 = documented init 0x180051800; gdb_user: +0x08 = documented init 0x1800011e0, +0x30 = "Remote GDB debugger", +0x20 = "Remote GDB debugger plugin"), because the 9.3 layout differs from the naive SDK order.

## 1. PE facts

| Property | Value |
|---|---|
| File size | 93,696 bytes (0x16E00) |
| SHA-256 | `dbe1b201750ff0487d2526df7e023f679ea532446329aa75ba39b262df705925` |
| Machine | 0x8664 (AMD64), DLL, characteristics 0x2022 |
| ImageBase / entry RVA | 0x180000000 / 0x10F00 |
| PE TimeDateStamp | 0x7B1AFB19 = 2035-06-13 16:43:05 UTC (synthetic, same convention as F674; on-disk mtime 2026-02-13) |
| Checksum | 0 (not set) |
| DllCharacteristics | 0x0160 (HIGH_ENTROPY_VA, DYNAMIC_BASE, NX_COMPAT) |
| Subsystem | 2 (GUI) |

Sections: `.text` va 0x1000 vsize 0x11020; `.rdata` va 0x13000 vsize 0x44E8; `.data` va 0x18000 vsize 0x7D8; `.pdata` va 0x19000 vsize 0xC24; `.reloc` va 0x1A000 vsize 0x17C. Data directories: export, import, exception, basereloc, debug (RSDS CodeView: GUID 4D1CA758-E44E-7D95-5A68-4B218F511F87, age 1, `svdimport.pdb`; plus PDB-checksum/repro entries, all with the same timestamp), load-config, IAT.

Version resource: NONE - the DLL has no RT_VERSION resource (no FileDescription/ProductName strings; consistent with it being a plugin, the identity lives in the PLUGIN descriptor and the `SVDImport2` string).

## 2. Exports

Exactly one export, ordinal 1: `PLUGIN` -> RVA 0x18010, VA **0x180018010** (in `.data`, file offset 0x15C10). Like every other plugin in F674 it is a **data descriptor** (`plugin_t`), not a function - decompiling the export address as code produces garbage, which is the expected artifact.

## 3. PLUGIN descriptor (`plugin_t` @ 0x180018010)

| Offset | Qword | Meaning |
|---|---|---|
| +0x00 | 0x0000010800000384 | version 0x384 (900), flags **0x108** (= PLUGIN_MULTI 0x100 \| PLUGIN_UNL 0x8) - MULTI matches init returning a plugmod object |
| +0x08 | 0x180001010 | **init** (the only code pointer; the plugin has no separate run) |
| +0x10 | 0 | term = NULL |
| +0x18 | 0 | run = NULL |
| +0x20 | 0x180013468 | comment = "This plugin is designed to load SVD files" |
| +0x28 | 0x180013440 | help = empty string (bytes there are an unrelated {int,int,str} table) |
| +0x30 | 0x180013498 | name = "SVD file management" |
| +0x38 | 0x1800134B0 | hotkey = "Ctrl+Shift+F11" |

Nearby string `SVDImport2` @ 0x180013458 is the plugin's short name (not referenced from the descriptor qwords).

## 4. ida.dll imports (52 by name)

| Family | APIs |
|---|---|
| kernel objects | get_ph, get_ash, get_eah (3) |
| naming | set_name, get_ea_name (2) |
| segments | add_segm_ex, get_segm_qty, getnseg, is_mapped (4) |
| data / comments | create_data, set_cmt (2) |
| dirtree | create_dirtree, delete_dirtree, dirtree_mkdir, dirtree_link_inode, dirtree_resolve_path (5) |
| UI / errors | callui, under_debugger, interr (3) |
| files and paths | qfopen, qfclose, qfwrite, qfseek, qftell, fopenWB, qfindfirst, qfindnext, qfindclose, qfileexist, qfilesize, qisdir, qmkdir, qmakepath, qmove, qtmpnam, get_file_ext, set_file_ext, get_user_idadir (19) |
| registry config | reg_read_strlist, reg_update_strlist (2) |
| JSON | parse_json_file, jvalue_t_clear (2) |
| HTTP | http_get_file (1) |
| memory / strings | qalloc_or_throw, qfree, qvector_reserve, qstrerror, qstrncpy, qvsnprintf, qsscanf, qstrtok, qstrdup (9) |

Notably absent: any `netnode_*`, `tinfo/struct/enum`, `xref`, `fixup` or `debugger` API. The plugin only touches segments, names, data items, comments, files, registry lists, JSON and HTTP - i.e. it is a register-map importer, not a database/type plugin.

## 5. Interesting strings (file offsets)

- Identity/UI: `SVDImport2` (0x11A58), `This plugin is designed to load SVD files` (0x11A68), `SVD file management` (0x11A98), `Ctrl+Shift+F11` (0x11AB0), `SVD selection` (0x11F08), `SVD form files` (0x12108), `Select a file to load...` (0x12120), `SVD files|*.svd|XML files|*.xml` (0x12140), `Import SVD file` (0x12160), `Import and apply register information from an SVD file` (0x12171).
- Form spec: `Import SVD file\n\n%/%*Import and apply register information from an SVD file\n<Open local file:R> <load from a Github repository:R>1>\n<File:b10:1:1::><...:B11::::> <Repository:b20:1:1::>\n<:E30::60::>` (0x121AC), default repository `https://github.com/cmsis-svd/cmsis-svd-data/tree/main/data` (0x12238).
- SVD XML model (tag names parsed): `device` 0x124D4, `peripheral` 0x124E0, `size` 0x124EC, `derivedFrom` 0x124F8, `cluster` 0x12508, `register` 0x12510, `baseAddress` 0x12520, `description` 0x12530, `prependToName` 0x12540, `dimIncrement` 0x12558, `dimIndex` 0x12568, `addressOffset` 0x12578, `<none_name_reg>` 0x12588, `field` 0x12598, `access` 0x125A0, `enum` 0x125B0, `bitOffset` 0x125B8, `bitWidth` 0x125C8, `value` 0x125D4.
- Diagnostics: `Unknown derivedFrom %s in peripheral %s` (0x125E0), `Circular derivedFrom on peripheral %s` (0x12610), `Unknown derivedFrom %s in %s` (0x12640), `Applied svd file, renamed %d, failed on %d addresses` (0x12470), `%s: no such file` (0x124A8), `%s: cannot parse` (0x124C0), `Renamed bad file %s => %s` (0x126A8).
- Register materialization: `IOPORTS` (0x11D50), `ADD SEGMENT %s(%a->%a) FAILED` (0x11D58), `RESIZE SEGMENT %s (%a->%a) (%a->%a)` (0x11D78), `CREATE DWORD %a: %s FAILED` (0x11DA0), `CREATE WORD %a: %s FAILED` (0x11DC0), `CREATE BYTE %a: %s FAILED` (0x11DE0), `SET NAME %a: %s FAILED` (0x11E00), `NOT RENAMED %a: %s => %s` (0x11E20), `SET NAME %a %s: not mapped` (0x11E40), `RO: ` 0x12684 / `read-only` 0x12678, `RW: ` 0x1269C / `read-write` 0x12690.
- GitHub mode: `application/json` (0x11C70), `Failed parsing JSON data` (0x11C88), `HTTP GET "%s" => "%s"` (0x11CB8), `Accept` (0x11CD0), `FAILED` (0x11CE0), `File %s is empty` (0x11CE8), `/raw.githubusercontent.com/` (0x11F20), `/github.com/` (0x11F40), `/tree/` (0x11F50), `Renamed %s => %s` (0x11F58), `group.html` (0x11F88), JSON keys `payload` 0x11FB0, `tree` 0x11FDC, `items` 0x11FE4, `name` 0x11FEC, `contentType` 0x11FF8, `directory` 0x12008, `.svd` (0x12014), `Duplicate path: %s/%s` (0x12020).

Interpretation: this is IDA's CMSIS-SVD importer ("SVDImport2"): it parses ARM CMSIS-SVD XML (peripheral/cluster/register/field/enum, with derivedFrom resolution and dim arrays), creates/resizes an `IOPORTS` segment, materializes registers as named DWORD/WORD/BYTE data with RO/RW + description comments, and can also browse the official cmsis-svd-data GitHub repository, download a chosen `.svd` over HTTPS (JSON tree listing -> raw.githubusercontent.com), cache it under the user IDA directory and import it.

## 6. PLUGIN entry and action structure (Ghidra)

- **init = 0x180001010 `FUN_180001010`** (the descriptor's +0x08): `qalloc_or_throw(0x68)` then stores `get_ph/get_ash/get_eah` at +8/+0x10/+0x18, zero-fills +0x20..+0x60 and installs the plugmod vtable `0x180013650` at +0. Returns the plugmod_t object (PLUGIN_MULTI).
- **vtable 0x180013650**: [0] = 0x180006500 (run/form entry), [1] = 0x180002280 (deleting destructor). The adjacent table 0x180013660 is a separate file-stream class: [0] 0x180007000 (`qfwrite` wrapper that reports `qstrerror` into a qstring on short write), [1] 0x180002430 (destructor: `qfclose` handle at +8, `free`).
- **run = 0x180006500 `FUN_180006500`**: builds a "SVD form files" chooser (`FUN_1800011b0` base object, column "File name") plus the "SVD selection" state (`FUN_180001310`: same chooser base, a self-linked list sentinel, a file object 0x180013660, a dirtree over the repo listing). Then `FUN_180006930` drives it.
- **0x180006930 `FUN_180006930`** (dialog controller): loads the file/repository history lists from the registry (`FUN_180005bd0` with two config keys 0x180013C28/0x180013C2C); if the repository list is empty it seeds it with `https://github.com/cmsis-svd/cmsis-svd-data/tree/main/data`; shows the modal form through `FUN_180002d10` -> `callui(0x1e, <form spec>, ...)` with the radio choice `<Open local file:R> <load from a Github repository:R>1>`; then:
  - choice 0 (local file, name length > 1): `FUN_18000c590` - `qfileexist` check, `FUN_180007d80` parses the SVD XML into a device object (0 -> `%s: cannot parse`), `FUN_18000e070` resolves derivedFrom/tree, `FUN_18000d5f0` resolves peripheral address ranges into 0x30-byte {start,end,flag,...} entries, merges overlaps and calls the applier object's vtable slots (object at state+0x48, slots +8/+0x10), `FUN_18000cc00` does the final per-register pass (`FUN_18000ce70`); success prints `Applied svd file, renamed %d, failed on %d addresses`; failure renames the bad file with `set_file_ext` + `qmove` (`Renamed bad file %s => %s`).
  - Database materialization verified by import xrefs (capstone scan of the jmp-[IAT] thunk block at 0x1800104B4..0x180010580): `FUN_180002710` is the segment creator - it references the `IOPORTS` string (VA 0x180013750, code ref at 0x1800027B8) and calls `add_segm_ex(&seg, name, "IOPORTS", 0x28)` at 0x1800027C4, with `ADD SEGMENT %s(%a->%a) FAILED` / `RESIZE SEGMENT %s (%a->%a) (%a->%a)` diagnostics. `FUN_180002f50` is the per-register materializer - `is_mapped` (0x180002F84), `get_ea_name`, `create_data` by register size (1 -> 0x800 BYTE, 2 -> 0x10000800 WORD, 4 -> 0x20000800 DWORD; calls at 0x180002FFC/0x180003025/0x18000304F), `set_name(ea, name, 0x1900)` (0x180003092) and `set_cmt(ea, comment, 1)` (0x180003149, repeatable comment, e.g. `RO: `/`RW: ` + description). Both are reached indirectly (no direct call), consistent with the applier vtable dispatch.
  - choice 1 (GitHub repository, path length > 1): `FUN_1800037d0` - creates a cache directory under `get_user_idadir()` (`qmakepath`/`qmkdir`), refreshes the repository tree (GitHub API JSON parsed with `parse_json_file`; keys payload/tree/items/name/contentType/directory), lets the user pick an entry via `callui(0x10)`; for a file entry (type 2) it rewrites `github.com/.../tree/...` to `raw.githubusercontent.com/...`, downloads with `http_get_file` (`FUN_1800034b0`), runs the same `FUN_18000c590` importer on the downloaded file and moves it into the cache directory (`Renamed %s => %s`).
  - After either branch the history lists are updated (`FUN_180004920`) and saved (`FUN_1800067f0` -> `reg_update_strlist`).

## Provenance

Scripts and outputs in `C:\Users\palaa\code\zerg-work\runtimes-w13\`: `pefacts.py`, `exports_imports.py`, `plugin_desc.py`, `desc_compare.py`, `vtable_dump.py`, `strings.py` (-> `strings_all.txt`), `xref_imports.py`, `xref_thunks.py`, `xref_thunks2.py`, and Ghidra decompiles in `decomp\` (PLUGIN, 0x180001010, 0x180006500, 0x180002280, 0x180007000, 0x180002430, 0x180006930, 0x1800011b0, 0x180001310, 0x180001cd0, 0x18000c590, 0x18000d5f0, 0x18000cc00, 0x1800037d0, 0x180002d10, 0x180002710, 0x180002f50, 0x180005e50).
