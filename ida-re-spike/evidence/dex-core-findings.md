# dex.dll - LOAD body and core chain (LDSC, accept, load, DEX header/map/string/type/proto/field/method/class/code paths)

Worker: dex-core. Input: `C:\Program Files\IDA Professional 9.3\loaders\dex.dll` (146,432 bytes,
PE32+ x86-64, image base 0x140000000). This is IDA's DEX/ODEX/OAT/APK loader - the container reader
that feeds the `dalvik` processor module and the dalvik_user debugger plugin.
Method: ONE import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\dex-core`,
project `DexWork`) with `-noanalysis` (8 GB heap), one analysis pass, then selected-function
decompilation with `DecompileSelected.java`, `DumpQwords.java` for the LDSC table, and a local
`DumpDexTables.java` for the map-item descriptor table and string constants. Decompiled text is in
`C:\Users\palaa\code\zerg-work\dex-core\decomp\`. Nothing outside this worker's workspace and this
evidence file was touched.
Addresses are virtual addresses (image base included). Function names are Ghidra defaults (no PDB
for dex.dll); structure offsets are exact, field names are my labels based on observed use.

## 1. LDSC descriptor @ 0x140025008

Raw qwords (DumpQwords, 24 entries):

```
[ 0] 0x0000000000000384   version 0x384 (900)
[ 1] 0x0000000140001620   FUN_140001620   <- ACCEPT callback
[ 2] 0x0000000140001060   FUN_140001060   <- LOAD callback
[ 3..5] 0
[ 6] 0x00000000ffffffff   BADADDR-style sentinel (32-bit -1)
[ 7] 0x00002b992ddfa232   build-wide descriptor magic (F339/F342/F343/F351)
[ 8..14] 0
[15] 0xffffd466d2205dcd   build-wide scalar (same value as coff LDSC[16], F351)
[16] 0x0000000000009875   scalar config
[17] 0xffffffffffffffff   -1 sentinel
[18] 0x0000000200000001   scalar config
[19] 0x0000000000080000   scalar config
[20] 0x0000000002000000   scalar config
[21] 0x0000000000000001   scalar config
[22] 0x000000014001fed8   -> vftable (RTTI/exception vtable block)
[23] 0
```

This extends F342 (which recorded [0],[1],[2],[6],[7]). As in coff/pe, slots [15]-[22] are scalar
configuration plus one vtable-shaped pointer, not loader callbacks. [1]/[2] are accept/load.

## 2. Callbacks

### accept FUN_140001620 @ 0x140001620  (returns 0x8011 = accept)

```
iVar2 = get_basic_file_type(param_3 /*linput*/);
if (iVar2 == 0xe) {                       // 0xe = zip/APK container
    entries = {}; ok = FUN_140018dd0(&entries, param_3);   // enumerate classes*.dex
    if (ok) { msg("APK Android Package%s", entries.count == 1 ? "" : ", multidex");
              ret = 0x8011; }
    else     ret = 0;
    free entries (0x38-byte records); return ret;
}
qlseek(param_3, 0);
ctx = {}; FUN_140001e30(ctx, param_3, 0);   // 0x270+ byte DEX parse context ctor
if (ELF parse chain FUN_140010ed0 -> FUN_1400106a0 -> FUN_140011160 succeeds
    && FUN_140003480(elf_sections...) succeeds) {
    // OAT (Android Runtime) container: ELF with embedded dex
    seek to section offset; msg("ELF%s-OAT %s for %s: ", "64" if 64-bit else "", className);
}
// DEX/ODEX magic check (also reached directly for plain .dex)
lVar6 = qlread(param_3, &magic, 8);
if (lVar6 == 8 && magic[0]=='d' && magic[1]=='e' && (magic[2]=='x' || magic[2]=='y') &&
    magic[3]=='\n' && 3 digits && magic[7]=='\0') {
    optimized = (magic[2] == 'y');
    msg("%sAndroid %sDEX file version %s", className-or-"", optimized ? "Optimized " : "", version);
    FUN_140003360(param_2 /*processor out*/, "dalvik", 6);
    ret = 0x8011;
}
free strings; return ret;
```

Key callees: `FUN_140018dd0` (APK), `FUN_140001e30` (context ctor), `FUN_140010ed0`/`FUN_1400106a0`/
`FUN_140011160` (ELF linput/header/sections), `FUN_140003480` (OAT locator), `FUN_140015600`
(string builder), `FUN_140003360` (set processor name).

### load FUN_140001060 @ 0x140001060

```
uVar2 = add_encoding("MUTF-8"); set_default_encoding_idx(1, uVar2);
registry = {};   // see section 3
FUN_140011920(&registry);                 // netnode "$ dex_meta", "$ dex_cmn"
set_processor_type("dalvik", 1);
setinf(3, getinf(3) | 2);                  // idainfo flag
if (strncmp(param_3 /*format name*/, "APK", 3) == 0) {
    if (!FUN_140018dd0(&entries, param_1)) fatal FUN_140003a80(...);
} else if (strncmp(param_3, "ELF", 3) == 0) {
    ELF parse (FUN_140001e30, FUN_140010ed0, FUN_1400106a0, FUN_140011160);
    FUN_140003480 -> OAT dex list; entries get {offset,size,dex#}; msg("ELF%s-OAT %s for %s: ")
    on any failure: fatal FUN_14000eed0("Corrupted file", ...)
} else {
    entries = one entry for the whole linput:
        offset = qlseek(param_1, 0, 1); size = qlsize(param_1);
        entry = {name="", offset, size, size2=size, kind=0, dex#=1};
}
running_base = 0;
for (i = 0; i < entries.count; i++) {
    if (dex# == 1) msg("Loading classes.dex"); else msg("Loading classes%u.dex", dex#);
    linput2 = FUN_140018cc0(&created, param_1, &entries[i], ...);   // zip entry -> linput
    ea_end  = FUN_14000eac0(linput2, entries[i].size, created, &registry, i+1, running_base);
    if (created) close_linput();
    if (ea_end == -1) fatal FUN_140003a80(linput2, size, ...);
    running_base = (ea_end + 0xfff) & 0xfffffffffffff000;   // page-aligned append for multidex
}
FUN_140012b60(&registry);                 // persist registry into netnodes
if (get_ph()->processor_id != 0x3c) fatal FUN_14000eed0("Wrong processor, should be Dalvik", ...);
FUN_14000f8d0(3000, 8, ...);               // invoke_callbacks(0, 3000, 8)
free entries; free registry vectors; free strings;
```

## 3. Registry object (local in load, passed to every stage)

Layout proven across `FUN_140011920` (init), `FUN_140012b60` (save), `FUN_14000fea0` (add),
`FUN_14000eac0` (use), `FUN_140014810` (use):

```
+0x00  netnode "$ dex_meta"               (netnode_check)
+0x08  u32  dex version (from file magic)
+0x0c  u8   optimized (ODEX) flag
+0x10  vector<dex_entry> base             entry = 0x38 bytes (section 4)
+0x18  u64  entry count
+0x20  u64  entry capacity
+0x28  netnode "$ dex_cmn"
+0x30  vector<netnode> base               one "$ dex_var"/"$ dex_varN" per dex
+0x38  u64  netnode count
+0x40  u64  netnode capacity
+0x48  u8   have_meta flag
+0x49  u8   initialized flag
```

`FUN_140012b60` persists the registry: `netnode_hashset("$ dex_meta","optimized",4 bytes)`,
`netnode_hashset("$ dex_meta","dex_version",4 bytes)`, then a variable-length blob of
`pack_dw`/`pack_dq`-encoded deltas of the per-dex offsets (`netnode_setblob`). `FUN_140011920`
restores it on a second load in the same idb: it re-opens `$ dex_meta`, reads the packed counts,
then re-opens `$ dex_var`, `$ dex_var2`, ... netnodes (`"$ dex_var"` + `"%u"` suffix) into the
netnode vector.

## 4. Dex entry record (0x38 bytes) - filled by FUN_140018b70, used everywhere

```
+0x00  qvector<char> name      (+0x00 ptr, +0x08 len, +0x10 cap)
+0x18  u64  file offset of the dex data inside the container
+0x20  u64  size (compressed size for zip entries)
+0x28  u64  size2 (uncompressed size)
+0x30  u32  kind/compression (0 = plain stored, non-zero = compressed)
+0x34  u32  dex sequence number (1-based; classes.dex = 1)
```

`FUN_140018b70` is the zip callback: accepts only names matching `classes` + digits + `.dex`,
skips `classes1.dex` (the digits are accumulated as `n = n*10 + digit`; `n == 1` is rejected so the
first dex is `classes.dex`), and appends an entry. `FUN_140018dd0` then sorts entries with
`FUN_1400184c0` and renumbers `+0x34` in sorted order. `FUN_140018cc0` turns an entry into an
linput: kind==0 -> `qlseek` to +0x18 and reuse the container linput; else build a zip-entry linput
(`FUN_140018800` + `create_generic_linput`).

## 5. DEX parse context (passed to the header/validator/materializer chain)

Built on the stack by `FUN_14000eac0` (fields spread over several decompiler locals; offsets are
consistent across all users). Proven fields:

```
+0x00  u32  dex index (1-based)
+0x08  ptr  registry object (section 3)
+0x10  netnode  per-dex "$ dex_var"/"$ dex_varN"
+0x18  ptr  embedded ODEX dex header (inner dex)
+0x20  ptr  DEX header (mapped file address)
+0x28  ptr  DEX header (copy used for size queries)
+0x30  ptr  string_ids base
+0x38  ptr  type_ids base
+0x40  ptr  proto_ids base
+0x48  ptr  field_ids base
+0x50  ptr  method_ids base
+0x58  ptr  class_defs base
+0x60  ptr  link section base
+0x68  ptr  call_sites base        (map type 7)
+0x70  ptr  method_handles base    (map type 8)
+0x78  u32  dex version
+0x80  vector<map_item> base      map_item = 0x20 bytes (section 7.3)
+0x88  u64  map_item count
+0x90  u64  map_item capacity
+0x98  u64  EA base address of the mapped dex file
+0xa8  u64  data section start EA  (base + data_off)
+0xb0  u64  data section end EA    (start + data_size)
+0xb8  vector<u16> per-class method counts (DEX >= 039 only)
```

## 6. Per-dex load body FUN_14000eac0 @ 0x14000eac0  (return: end EA or -1)

```
buf = qalloc(size); lread(linput, buf, size);              // whole dex file in memory
if (registry.netnode_count <= dex_index-1) interr(0x4e90); // trap
netnode = registry.netnodes[dex_index-1];
ctx = {}; ctx.dex_index = dex_index; ctx.registry = registry; ctx.netnode = netnode;
ok = FUN_140015fb0(&ctx, buf, size, plain_flag);           // magic/version/header/map (section 7)
if (!ok) { free; return -1; }
if (dex_index == 1) {
    registry.version   = ctx.version;                      // ctx+0x78 -> reg+0x8
    registry.optimized = ctx.embedded_dex != 0;            // ctx+0x18 -> reg+0xc
    if (get_ph()->processor_id != 0x3c) fatal("Wrong processor, should be Dalvik");
    FUN_14000f8d0(0xbba, ctx.version);                     // invoke_callbacks dword 0xbba
}
base_end = plain_flag == 0 ? size - (header - buf) : header.file_size;
end = base_end + running_base;
mem2base(buf, running_base, base_end);                     // map file bytes into the idb
ok = FUN_140014810(&ctx, running_base, end, header_offset); // materialize sections (section 8)
free(buf);
clear global red-black tree DAT_140025178 (method index -> EA map); DAT_140025180 = 0;
return ok ? end : -1;
```

## 7. DEX header validation

### 7.1 FUN_140015fb0 @ 0x140015fb0 - magic/version/ODEX dispatcher

- `size < 0x70` -> `FUN_14000f890("too short to be a valid .dex\n")`, fail. (DEX header is
  exactly 0x70 bytes; the map table entry for type 0 stores 0x70 as its item size.)
- Magic predicate `FUN_14000ea70`: `'d','e', ('x'|'y'), '\n', 3 ASCII digits, '\0'`.
- `version = strtoul(magic+4)` stored at ctx+0x78.
- ODEX (`'y'`): supported range 0x23..0x24. If unsupported: prompt
  `"HIDECANCEL\nUnsupported optimized DEX version %s.\nDo you want to continue loading?"` via
  `FUN_140003310` (callui 0x1c). Then it follows the embedded dex pointer at header+8 (offset) and
  header+0xc (stored length): `"File truncated? stored len=%u, remaining len=%zu\n"`; if the inner
  dex passes `FUN_14000ea70` and is not itself optimized, it becomes the working header.
- Plain DEX: supported range 0x23..0x27 (35..39); otherwise the same prompt.
- `FUN_1400161a0(ctx, header, size)` - the header parser.
- Afterwards: header file_size (+0x20) vs actual - `"File is truncated (length %zu, expected %u)"`
  or the extra-data prompt
  `"HIDECANCEL\nThe input file has extra information at the end\n\x03(length %zu, expected %u), continue?"`.
- class_defs_size (+0x60) == 0 -> `"DEX file has no classes in it, failing\n"`.
- Any failure ends as `"Corrupted DEX file"` via `FUN_140015b20` (callui 0x18, error severity 2).

### 7.2 FUN_1400161a0 @ 0x1400161a0 - header parser

- header_size (+0x24) must be 0x70: `"Wrong header size %ud, struct %zud"`.
- Every section offset/size must be `< file_size` and `off+size <= file_size` (string_ids
  +0x38/+0x3c, type_ids +0x40/+0x44, proto_ids +0x48/+0x4c, field_ids +0x50/+0x54, method_ids
  +0x58/+0x5c, class_defs +0x60/+0x64, data +0x68/+0x6c, link +0x2c/+0x30, map_off +0x34):
  otherwise `"Header contains inconsistent section references"`.
- Item-size overflow guards (`0xffffffff / count < item_size`): string_ids 4, type_ids 4,
  proto_ids 0xc, field_ids 8, method_ids 8, class_defs 0x20.
- Fills ctx+0x30..+0x60 with section bases, ctx+0xa8/0xb0 with the data section range, and calls
  `FUN_140017000(ctx, header+map_off)` for the map list. map_off == 0 ->
  `"PFX Cannot load DEX files that do not contain a map"`.
- Post-pass over map entries in reverse offset order: each section's computed size is the distance
  to the next higher section offset; if the map's declared item count is non-zero and
  `count * item_size > computed size` -> `"Size of section %x is wrong"`. Then `FUN_140015b80`.

### 7.3 FUN_140017000 @ 0x140017000 - map_list parser

- map_list: `u32 size` then `size * 0xc` bytes of `{u16 type; u16 unused; u32 count; u32 off}`;
  `size` is validated for overflow and containment.
- Each type is matched against the 21-entry descriptor table at 0x14001f8c0 (entry 0x18 bytes:
  `{u16 type; u16 item_size; u32 pad; char* name; u8 is_data; ...}`), producing a 0x20-byte map
  item in ctx+0x80:

```
map_item:
+0x00 u16 type            +0x02 u16 expected item count
+0x08 ptr name string
+0x10 u8  is_data-section flag
+0x14 u32 declared count (from map, later overwritten for map_list)
+0x18 u32 offset  (-1 before fill)
+0x1c u32 computed section size
```

Descriptor table (type, item size, name): 0x0000 header 0x70; 0x0001 string id 4; 0x0002 type id 4;
0x0003 proto id 0xc; 0x0004 field id 8; 0x0005 method id 8; 0x0006 class id 0x20; 0x0007 callsite id 4;
0x0008 method handle 8; 0x1000 map list; 0x1001 type list; 0x1002 annotation set ref list;
0x1003 annotation set; 0x2000 class data; 0x2001 code; 0x2002 string data; 0x2003 debug info;
0x2004 annotation; 0x2005 encoded array; 0x2006 annotation directory; 0xf000 hidden API.
Types 7,8 and 0x1000+ are flagged as data-section items (their counts are charged against
data_size; exceeding it -> `"Unrealistically many items in the data section: at least %ud"`).
- Errors: `"No such map item: %x"`, `"Out-of-order map item: %#x then %#x"`,
  `"Duplicate map section of type %x"`, and for 0x1000 count != 1:
  `"Section of type TYPE_MAP_LIST must contain 1 item, but have %ud"`.

### 7.4 FUN_140015b80 @ 0x140015b80 - required map entries

Checks the map contains entries for: header (0), map_list (0x1000), string_ids (1) if the header
declares any, type_ids (2), proto_ids (3), field_ids (4), method_ids (5), class_defs (6).
Messages: `"Map is missing header entry"`, `"... map_list entry"`, `"... string_ids entry"`,
`"... type_ids entry"`, `"... proto_ids entry"`, `"... field_ids entry"`, `"... method_ids entry"`,
`"... class_defs entry"`.

## 8. Materialization after the header - FUN_140014810 @ 0x140014810

Call order (each is a per-section processor over the header counts):

```
FUN_140005850(ctx)                       // create segments (8.1)
FUN_14000a040(ctx)                       // annotate header fields (8.2)
FUN_140013d00(ctx)                       // string_ids -> string data + STRINGS segment (8.3)
FUN_140014040(ctx)                       // type_ids (8.4)
FUN_1400137e0(ctx)                       // method_ids -> 200-byte method records (8.5)
FUN_1400134e0(ctx)                       // field_ids -> tinfo "dex_method_desc" (8.6)
FUN_140013240(ctx)                       // class_defs -> class data -> functions (8.7)
walk ctx.map: type 8 (method handle): 4-byte entries stored in netnode at ctx+0x10
FUN_140014610(ctx)                       // call sites (8.8)
FUN_14000ab60(ctx)                       // format map section + dispatch each type (8.9)
if ok:
  for each method index m of method count (netnode object +0x58):
      rec = netnode_supval(netnode, m, 200 bytes)
      if rec.len > 199 && !(rec.flags & 2): msg("Imported/Codeless method %u (0x%x)\n%s")
  segment = get_segm_by_name("CODE" [+ index]); set_segm_class(segment, "CODE")
  cancel check callui(0x1b)
```

### 8.1 FUN_140005850 - segments

Creates (add_segm_ex) one segment per section, named `HEADER`, `STR_IDS`, `TYPES`, `PROTO`,
`FIELDS`, `METHODS`, `CLASS_DEF`, `CODE` (the data section), `MAP`, and for DEX >= 038
`CALL_SITES`, `METHOD_HANDLES`, at the section's file offset/EA range. Multi-dex segment names get
a `"%d"` suffix (segment i is named e.g. `STR_IDS1`). `FUN_140005e70(ctx, offset, size, name)`
builds the name, calls `add_segm_ex` (class pointer 0x14001f560 = `"DATA"` except the CODE segment),
and for the first dex marks `HEADER`, `STR_IDS`, `TYPES` and `MAP` with segment flags |= 4
(update_segm). Class/id ranges come from the header for version < 0x26 and from the map items
(offset +0x18, size +0x1c) for version >= 0x26.

### 8.2 FUN_14000a040 - header field annotation

Creates data items and comments over the 0x70-byte header: `"DEX Magic"` (0,4), `"Header version"`
(4,4), `"Checksum"` (8,4), `"Signature"` (0xc,0x14), `"File size (in bytes)"` (0x20),
`"Header size (in bytes)"` (0x24), `"Endian tag"` (0x28), `"Link size"` (0x2c), then
`FUN_140002f20` for `"Link"`, `"Map"`, and `FUN_1400030c0` for the count/offset pairs
`"String ids"` (+ callback FUN_14000a8a0), `"Type ids"`, `"Method prototype ids"`, `"Field ids"`,
`"Method ids"` (+ callback FUN_14000b100), `"Class definitions"`, `"Data"`.
`FUN_140002f20` annotates one offset dword with comment `"<name> offset"` and a dref to base+value;
`FUN_1400030c0` annotates the count dword as `"<name> size"` and the offset as `"<name> offset"`.

### 8.3 string_ids FUN_140013d00 @ 0x140013d00

For each of header string_ids_size:
- progress `"Processing %s %5u..%-5u from %5u%s"` with `"strings"`; cancel check every 1000.
- `FUN_140016720(ctx, i)` bounds-checks the 4-byte string id entry (count at header+0x38,
  array at ctx+0x30, within [header, header+file_size]).
- `FUN_1400167c0(ctx, string_data_off)` resolves the id to the MUTF-8 bytes: offset must land in
  the file and the terminating NUL must be inside it (scans while `byte >= 0x80`).
- validates the offset lies in the data section [data_off, data_off+data_size).
- `get_max_strlit_length`, `create_strlit`, comment `"String #%d (0x%x)"`.
- `netnode_supset(dex netnode, index, {ea, ...}, 8)` and
  `netnode_supset(segment netnode+0x28, ea, index)` - the id->EA and EA->id maps the dalvik
  processor and dalvik_user plugin read.
- Tracks min/max string EAs; at the end creates the `STRINGS` segment over that range and names
  the empty string `"empty_str"`.

### 8.4 type_ids FUN_140014040 @ 0x140014040

For each type id: `FUN_140016780` reads the u32 descriptor string index; stored 4 bytes in the
type netnode at ctx+0x10 (`netnode_supset(netnode, i, descriptor_idx, 4, 0x54)`); name stored twice
under tags 0x55/0x56 via `FUN_140012de0` (short name -> supset; long names become an alt netnode
reference + blob); comment `"Type [0x%x]"`; `create_data(entry, 4)`.

### 8.5 method_ids FUN_1400137e0 @ 0x1400137e0

For each method id (8 bytes: u16 class_idx, u16 proto_idx, u32 name_idx):
- `FUN_1400166a0` reads the method id, `FUN_1400166e0` reads the proto id (0xc bytes:
  shorty_idx, return_type_idx, parameters_off).
- Builds a 200-byte method record: flags(+0), method index(+4), class_idx(+8), return type(+0xc),
  parameters_off(+0x10), name idx, and the expanded parameter type list (type_list: u32 size +
  u16 type indices, at data base + parameters_off; capped at 0x20 parameters).
- `netnode_supset(netnode, i, record, 200, 0x4d)`; name stored under tags 0x4e/0x4f.
- `FUN_14000dad0` builds the demangled method name; default `"_def_%a"` if empty; `set_name` on
  the method id entry (flags 0x1c00); drefs to the class name and the proto return type.
- Message `"dex: failed to read method id %u"` / `"dex: failed to read prototype id %u"` /
  `"dex: failed to read method name %u"` on bad indices.

### 8.6 field_ids FUN_1400134e0 @ 0x1400134e0

For each field id (8 bytes: u16 class_idx, u16 type_idx, u32 name_idx):
- `del_items(field_ids_region)`, reads via `FUN_140016660`.
- Builds a tinfo for struct `"dex_method_desc"` (`create_tinfo(&t, 0x3d)`, tid via
  `get_tinfo_tid`) and `create_data(entry, 0x60000000, 8)`.
- `netnode_supset(field netnode, i, {class_idx, type_idx, name_idx, ea}, 0x18)`.
- Field name from `FUN_14000c480`, `set_name(entry, name, 0x521)`; message
  `"dex: failed to read field id %u"` / `"dex: failed to read field name %u"`.

### 8.7 class_defs FUN_140013240 @ 0x140013240

For each class def (0x20 bytes: class_idx, access_flags, superclass_idx, interfaces_off,
source_file_idx, annotations_off, class_data_off, static_values_off):
- version >= 0x26: `FUN_140012450(ctx+0xb8, class_count)` (per-class method count vector).
- `FUN_1400165f0` bounds-checks the class def; `FUN_1400165c0` resolves class_data_off within the file.
- `FUN_140016c50` decodes class_data_item: 4 uleb128 counts (static fields, instance fields,
  direct methods, virtual methods); per entry: idx_diff + access_flags (+ code_off for methods),
  accumulated; vectors of 8-byte field entries and 0xc-byte method entries.
- For each method entry: `FUN_140003af0(ctx, method_entry, class_idx)` creates the function.
- version >= 0x26: `ctx+0xb8[class] = static+instance+direct+virtual` counts.
- `"dex: failed to read classdef %u"` on failure.

`FUN_140003af0` (method materializer, 732-line decompile) inserts method_idx into the global
red-black tree at DAT_140025178 (nodes 0x28 bytes, key at +0x1c), reads the 200-byte method
record, and for code_off != 0: `FUN_140016630` resolves the code item, `add_func_ex` creates a
function at the code EA (0x200-byte func structure), `add_entry`, builds the function prototype
from the method record (tinfo), `add_regvar` for `"this"` and parameters (`v%i`/`p%u` naming),
`set_tinfo`. code_off == 0 marks the record flags |= 2 ("imported/codeless") and creates a minimal
function. Traps: `interr(0x4e90)`, `"Mismatch between local and defined methods!"`,
`"too many allocated registers (%u)"`, `"%a: failed to create function"`,
`"start: %a stop: %a -- last start: %x stop: %x"`, `"dex:%a: failed to read dexcode!"`.

### 8.8 call sites FUN_140014610 @ 0x140014610

For map type 7 (4-byte call site ids): offset into the data section, `FUN_140014280` decodes the
encoded_array (uleb count > 2; encoded values 0x15/0x16/0x17 = method handle kind, method type,
method handle) and builds `"<name>, <proto>, ..."` strings; stores 0xc bytes
(bsm_idx, class_idx, name_idx) at `netnode_supset(netnode, i)`, plus a 0x58-byte blob through
`FUN_140012de0` when more than one element. Progress `"Processing %s %5u..%-5u from %5u%s"`,
`"call sites"`; cancel check every 1000.

### 8.9 Map formatting and type dispatch - FUN_14000ab60 @ 0x14000ab60 -> FUN_14000b490 @ 0x14000b490

`FUN_14000ab60` annotates the map_list itself: `"Number of sections"`, per entry `"Section type: <name>"`
(from the descriptor table), `"unused"`, `"section size (%u)"`, `"section offset"` with a dref,
then calls `FUN_14000b490(ctx, map_item, offset_EA)`.

`FUN_14000b490` dispatch (map type -> handler, section name, item limit):
0x2000 class data -> FUN_140006990; 0x0008 method handles -> FUN_14000ae80; 0x0003 prototypes ->
FUN_14000b200; 0x0006 class defs -> FUN_140006c20; 0x0007 call sites -> FUN_1400068d0;
0x1001 type list -> FUN_14000b650; 0x1003 annotation sets -> FUN_140006580; 0x2001 code ->
FUN_140007130 (limit 1000); 0x2003 debug info -> comment only; 0x2005 encoded arrays ->
LAB_140008f10; 0x2006 annotation directory -> FUN_140006720; 0xf000 hidden API ->
FUN_14000a440(..., 0xcffa). Everything else is skipped.
The handler runs under `FUN_14000a900(ctx, ea, count, handler, name, limit)`, the generic driver
that emits `"Processing %s %5u..%-5u from %5u%s"` (`"items"`), does a cancel check every
limit/10 items, calls `handler(ctx, i, ea)` and follows the returned next EA (-1 = failure,
`"%a: failed to format '%s'"` if past the segment end). limit < 0xb -> `interr(0x4e92)`.

Per-type formatters (annotate fields/comments only, not semantics):
- `FUN_14000b200` proto_ids: `"[0x%x] Short-form description: (0x%x) '%s'"`, `"Return type: (0x%x) '%s'"`,
  `"Parameters offset: 0x%a"`.
- `FUN_140006c20` class_defs: `"Type of class"`, `"Access flags: (0x%x) '%s'"` (via FUN_140002be0),
  `"Type of superclass"`, `"Interfaces offset: 0x%a"`, `"Source file: (0x%x) '%s'"`,
  `"Annotations offset: 0x%a"`, `"Class data offset: 0x%a"`, `"Static values offset: 0x%a"`;
  returns entry+0x20.
- `FUN_140006990` class data: `"Static field count"`, `"Instance field count"`,
  `"Direct method count"`, `"Virtual method count"`, then field/method encodings via FUN_140009240
  (`"static"`/`"instance"`).
- `FUN_14000ae80` method handles: human-readable kinds `"a static field setter"`,
  `"a static field getter"`, `"an instance field setter"`, `"an instance field getter"`,
  `"a static method invoker"`, `"an instance method invoker"`.
- `FUN_14000b650` type lists: `"Count of types in item"`, `"Type: (0x%x) '%s'"`.
- `FUN_140006580` annotation sets: `"Annotation item size"`, `"Annotation item offset"`,
  `"visibility: %s"`.
- `FUN_140006720` annotation directory: `"Annotation directory item [%d]"`,
  `"Class has no direct annotations"`, `"Offset to class annotations"`,
  `"Count of annotated fields"`, `"Count of annotated methods"`, `"Count of annotated parameters"`.
- `FUN_1400068d0` call site ids: validates the offset against the data section, marks 4 bytes
  as data, adds a dref, then decodes the call site with `FUN_140008e00` (returns entry+4 or -1).

## 9. Code items

`FUN_140007130 @ 0x140007130` (code_item, map 0x2001, 1000-item limit):
- fields: +0 u16 registers `"Number of registers"`, +2 u16 ins `"Size of input args (in words)"`,
  +4 u16 outs `"Size of output args (in words)"`, +6 u16 tries `"Number of try_items"`,
  +8 u32 debug_info_off `"Debug info"` (+dref), +0xc u32 insns_size
  `"Size of bytecode (in 16-bit units): 0x%X"`, +0x10 insns.
- `netnode_supval(method netnode, insns_ea, &method_idx, 4, 0x14d)` - the method index;
  `"failed to get method_idx for function %a, method format process was stopped"` if missing;
  prints `"Method %u (0x%x)"` separator and calls `FUN_1400076a0` (debug info) when debug_info_off
  is inside the file.
- try_items (8 bytes each, after insns rounded to even): +0 u32 start (dref to bytecode
  `"Start address of block covered by try: %I64x"`), +4 u16 `"Number of instructions in try"`,
  +6 u16 `"Handler offset"`; bounds-checked.
- catch handlers: `"Catch handlers info"`, uleb count `"Number of catch handler blocks: 0x%x"`,
  then `FUN_140008f20` per handler.

`FUN_1400076a0 @ 0x1400076a0` (debug_info_item): uleb `line_start` -> `"Initial value of line register"`,
uleb `parameters_size` -> `"The number of parameter names that are encoded"`, per parameter a uleb
name index (`"parameter name: NONE"` or resolved string), then debug opcode stream; sets globals
DAT_140025000 (code EA) and DAT_1400251a0 (line register).

`FUN_140008f20 @ 0x140008f20` (catch handler): SLEB128 size ->
`"Number of catch handlers: %d"` / `"Number of catch handlers: %d (besides catch-all handler)"`,
per handler uleb type_idx + uleb address: `"type: (0x%x) '%s'"` and
`"Bytecode address of associated exception handler: %I64x"` (+dref); catch-all:
`"Bytecode address of catch-all handler: %I64x"`.

## 10. Checksum / signature

Header +8 (Adler-32 checksum) and +0xc (20-byte SHA-1 signature) are ONLY annotated as data items
with comments `"Checksum"` and `"Signature"` (FUN_14000a040). A byte scan of dex.dll finds no
`adler32`, `sha1`, `md5` or `crc32` import or string, and no decompiled function reads header+8 or
+0xc for verification. As far as provable, the DEX checksum/signature are not validated by this
loader. (The endian_tag at +0x28 is likewise only annotated, not checked.)

## 11. Trap paths / diagnostics

- `interr` codes: 0x4e89 (registry init while already initialized), 0x4e8a (no dex netnodes after
  restoring `$ dex_meta`), 0x4e8b / 0x4e8c (dex registry flag / vector-count invariants in
  FUN_14000fea0), 0x4e8d (registry save without meta flag), 0x4e90 (dex index beyond netnode
  array; repeated in FUN_14000eac0, FUN_140014810, FUN_140003af0, FUN_1400076a0, FUN_140008f20,
  FUN_140018cc0 callers), 0x4e91 (zip entry crc/size mismatch: `entry[4] != entry[5]` for a plain
  entry), 0x4e92 (generic driver item limit < 0xb). Each is followed by a `swi(3)` (int3)
  fallback when no debugger is attached.
- Fatal error dialog `FUN_14000eed0("...")`: `"Corrupted file"` (ELF/OAT path),
  `"Wrong processor, should be Dalvik"` (processor id != 0x3c; checked in load,
  FUN_14000eac0 and FUN_14000fea0).
- Error messages `FUN_140015b20` (callui 0x18, severity 2): all strings in sections 7-9 plus
  `"Corrupted DEX file"`.
- Informational `FUN_14000f890` (callui 0x17): `"too short to be a valid .dex\n"`,
  `"File truncated? stored len=%u, remaining len=%zu\n"`, `"OAT version %s is not supported\n"`,
  `"dex: failed to format section by type %x at %a"`, all per-section `"dex: failed to read ..."`.
- User prompts `FUN_140003310` (callui 0x1c): unsupported-version and extra-information
  `"HIDECANCEL\n..."` questions; cancel checks use callui 0x1b.
- OAT path: `FUN_140003480` validates the ELF header (machine at ctx+0x20a, ET_DYN at +0x208),
  finds the section named `".rodata"`, then reads the OAT trailer magic `"oat\n"`
  (0x0a74616f at 0x14001c590) and version digits from the end of .rodata; version outside
  0x27..0x8c -> `"OAT version %s is not supported\n"`; then four `FUN_140011810` calls read the
  embedded dex offset/size fields.

## 12. Chained function index (all decompiled in this run)

| Address | Function | Role |
|---|---|---|
| 0x140001620 | accept | APK/DEX/ODEX/OAT format detection, sets "dalvik" |
| 0x140001060 | load | main load body (section 2) |
| 0x140018dd0 | APK enumerator | process_zip_linput + sort + renumber |
| 0x140018b70 | zip callback | classes*.dex filter, 0x38-byte entry |
| 0x1400184c0 | entry sort | introsort-style recursive sort of 0x38-byte entries |
| 0x140018cc0 | zip entry linput | plain seek or generic linput |
| 0x140011920 | registry init | `$ dex_meta`, `$ dex_cmn`, `$ dex_varN` |
| 0x140012b60 | registry save | hashset optimized/version + packed offset blob |
| 0x14000fea0 | dex registration | `$ dex_var` netnode per dex, version callback 0xbb9 |
| 0x14000eac0 | per-dex load | read, validate, mem2base, materialize |
| 0x140015fb0 | dex validator | magic/version/ODEX, header, map |
| 0x14000ea70 | dex magic | 'de x/y \n ddd \0' predicate |
| 0x1400161a0 | header parser | 0x70 check, section bases, map |
| 0x140017000 | map_list parser | 0x20-byte map items, descriptor table |
| 0x140015b80 | map requirement check | header/map/string/type/proto/field/method/class |
| 0x140014810 | materializer | section processors + method segment |
| 0x140005850 | segment creator | HEADER/STR_IDS/TYPES/.../CODE/MAP |
| 0x140005e70 | one segment | add_segm_ex, "%d" suffix, flags |
| 0x14000a040 | header annotator | all header fields as data + comments |
| 0x140002f20 | pair annotator | "<name> offset" + dref |
| 0x1400030c0 | array annotator | "<name> size/offset" + callback |
| 0x14000a8a0 | string id data | array of 4-byte ids |
| 0x14000b100 | method id data | dex_method_desc tinfo per id |
| 0x140013d00 | string_ids | strlit creation, id<->EA netnodes |
| 0x140016720 | string id read | bounds-checked 4-byte entry |
| 0x1400167c0 | string data resolve | MUTF-8 NUL scan, bounds |
| 0x140014040 | type_ids | descriptor idx netnode + names 0x55/0x56 |
| 0x140016780 | type id read | bounds-checked |
| 0x140016840 | type name | string for descriptor idx |
| 0x1400137e0 | method_ids | 200-byte records, name/dref, set_name |
| 0x1400166a0 | method id read | 8 bytes |
| 0x1400166e0 | proto id read | 0xc bytes |
| 0x1400134e0 | field_ids | dex_method_desc tinfo, netnode 0x18 |
| 0x140016660 | field id read | 8 bytes |
| 0x140013240 | class_defs | class_data decode, per-method calls |
| 0x1400165f0 | class def read | 0x20 bytes |
| 0x1400165c0 | class data off | bounds-checked pointer |
| 0x140016c50 | class_data decode | 4 uleb counts, idx diffs |
| 0x140003af0 | method materializer | red-black tree, add_func_ex, tinfo, regvars |
| 0x140016630 | code item read | bounds-checked |
| 0x140016580 | debug info off read | bounds-checked |
| 0x140007130 | code_item | fields, method_idx, tries, handlers |
| 0x1400076a0 | debug info | line register, parameter names, opcodes |
| 0x140008f20 | catch handlers | type/address pairs, catch-all |
| 0x14000b490 | map dispatch | type -> formatter |
| 0x14000a900 | generic driver | progress, cancel, per-item loop |
| 0x14000ab60 | map annotator | map_list fields + dispatch |
| 0x14000b200 | proto formatter | shorty/return/params |
| 0x140006c20 | class def formatter | all 8 dwords |
| 0x140006990 | class data formatter | counts + entries |
| 0x14000ae80 | method handle formatter | kind names |
| 0x14000b650 | type list formatter | types |
| 0x140006580 | annotation set formatter | size/offset/visibility |
| 0x140006720 | annotation dir formatter | class/field/method/param counts |
| 0x1400068d0 | call site formatter | data + dref |
| 0x140014610 | call sites | encoded array -> netnode |
| 0x140014280 | encoded array | method handle/type decoding |
| 0x140015b20 | error UI | callui 0x18 severity 2 |
| 0x14000f890 | message UI | callui 0x17 |
| 0x140003310 | ask UI | callui 0x1c |
| 0x14000f8d0 | invoke_callbacks | loader notification codes |
| 0x140003480 | OAT locator | ELF .rodata, "oat\n", version |

## 13. Bounds-check discipline (the recurring pattern)

Every id-table accessor follows the same shape (FUN_1400165f0/1660/166a0/166e0/16720/16780):
`index < header.count && entry >= header_base && entry+item_size <= header_base + file_size` and
returns 0 otherwise; callers turn 0 into a `"dex: failed to read ..."` message and continue.
Data-section pointers are separately checked against [ctx+0xa8, ctx+0xb0). All sections are
`mem2base`-mapped into the idb, so these checks guard against hostile offsets in the file.
