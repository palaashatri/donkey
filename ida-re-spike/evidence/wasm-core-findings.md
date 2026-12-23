# wasmldr.dll - entry point and core LOAD chain (LDSC, accept, load, section walker, per-section readers, name/entry application, "$ wasm" netnode)

Worker: wasm-core. Input: `C:\Program Files\IDA Professional 9.3\loaders\wasmldr.dll`
(79,360 bytes = 0x13600, PE32+ x86-64, image base 0x140000000, one export `LDSC`). This is IDA's
WebAssembly module loader; the code counterpart is the wasm processor module (`procs\wasm.dll`,
not part of this task).
Method: ONE import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\wasm-core`,
project `WasmCore`) with `-noanalysis` (8 GB heap via GHIDRA_HEADLESS_MAXMEM), then one analysis pass,
then selected-function decompilation with `DecompileSelected.java` by address and `DumpQwords.java`
for tables. Decompiled text is in `C:\Users\palaa\code\zerg-work\wasm-core\decomp\`. String/table
cross-checks were done by parsing the PE section headers directly (VA = 0x140000000 + RVA; for
`.rdata`, file offset = RVA - 0x1400; `.data` starts at RVA 0x14000 / file 0x12a00). Nothing outside
this worker's workspace and this evidence file was touched.
Addresses are virtual addresses (image base included). Function names are Ghidra defaults (no PDB
for wasmldr.dll); structure offsets are exact, field names are my labels based on observed use.

## 1. LDSC descriptor @ 0x140014000

The DLL has exactly one export, `LDSC` (data at RVA 0x14000). Raw qwords (DumpQwords, 12 entries):

```
[ 0] 0x0000000100000384   version 0x384 (900) in the low dword, flags 1 in the high dword
[ 1] 0x0000000140003ad0   FUN_140003ad0   <- ACCEPT callback
[ 2] 0x0000000140003b90   FUN_140003b90   <- LOAD callback
[ 3] 0
[ 4] 0
[ 5] 0
[ 6] 0
[ 7] 0
[ 8] 0x00002b992ddfa232   build-wide descriptor magic (also z80 LPH, dex LDSC, coff LDSC)
[ 9] 0
[10] 0
[11] 0
```

Same callback positions as the other loaders (F335-F343, F351, F373): accept in [1], load in [2].

## 2. Accept callback - FUN_140003ad0 @ 0x140003ad0

Reads 8 bytes from the input stream with `qlread(stream, buf, 8)` and accepts only when all 8 were
read AND the bytes are exactly the WebAssembly preamble `00 61 73 6d 01 00 00 00` (magic `\0asm`
plus version 1, checked byte by byte). On success it fills the two output strings with the small
copy helper FUN_140003c00:
- param_1 (loader name) = "WebAssembly module" (length 0x12),
- param_2 (processor name) = the 4 bytes at 0x14000f304 = "wasm".

Returns 1 on match, 0 otherwise. It does not seek back; the load path re-reads everything.

## 3. Load callback - FUN_140003b90 @ 0x140003b90

```
set_processor_type("wasm", 1);                    // 0x14000f304
FUN_140003ed0(ctx, stream, param_3, param_4);     // context ctor + read_sections (main body)
FUN_14000c100(ctx);                              // apply function names / comments to entries
FUN_14000c030(ctx);                              // apply entry points (exports / start)
FUN_14000cef0(ctx + 0x78, ctx + 0x70);            // persist parse results into "$ wasm" netnode
FUN_1400048c0(ctx);                              // destructor
```
`ctx` is a stack object of 0x120 bytes (see section 5); the decompiler's `local_128[14]` declaration
is only a fragment of it - the handlers address fields up to +0x118.

## 4. LEB128 decoders

- FUN_14000cdb0 @ 0x14000cdb0 - unsigned LEB128 -> u32. Accumulates 7 bits per byte, stops at the
  first byte with bit7 clear. Maximum 5 bytes / 35 bits; the 5th byte is only accepted when its high
  nibble is 0 (`(bVar1 & 0xf0) == 0`). Writes 0 and returns 0 on overflow/truncation (callers turn
  that into a fatal trap). Returns the number of bytes consumed.
- FUN_14000cd00 @ 0x14000cd00 - signed LEB128 -> s32 with sign extension, same 5-byte/35-bit
  bound. The 5th byte must be canonical for the sign: high nibble 0 for a positive value,
  0x70 for a negative one. Used for value types (i32/i64/f32/f64 = -1..-4), table element type
  and 33-bit constants.
- FUN_14000ce30 @ 0x14000ce30 - the 64-bit constant reader used for i64 init-expression
  constants (exact signedness not re-read; it is the third LEB variant, alongside FUN_14000cdb0
  and FUN_14000cd00).

## 5. Loader context (0x120 bytes) written by FUN_140003ed0

Offsets are bytes from the context base:

```
+0x000  input stream (load param_2)
+0x008  file image buffer (malloc(file size), whole file read by qlread)
+0x010  file size
+0x018  cursor (current file position)
+0x020  section end (initially file size)
+0x028  section start / last comment anchor
+0x030  type count            +0x034 import count         +0x038 table count
+0x03c  memory count          +0x040 export count         +0x044 global count
+0x048  imported globals      +0x04c imported functions   +0x050 imported tables
+0x054  imported memories     +0x058 defined function count
+0x05c  element segment count +0x060 data segment count
+0x064  dword -1 (init)       +0x068 byte: name section seen
+0x070  netnode "$ wasm" (qword)
+0x078  name map header/sentinel pointer (std::map-shaped red-black tree)
+0x088  type vector    base  +0x090 count  +0x098 capacity   (element 0x30)
+0x0a0  entry vector   base  +0x0a8 count  +0x0b0 capacity   (element 0x10)
+0x0b8  global vector  base  +0x0c0 count  +0x0c8 capacity   (element 0x48)
+0x0d0  memory vector  base  +0x0d8 count  +0x0e0 capacity
+0x0e8  entry-point vector base +0x0f0 count +0x0f8 capacity (element 0x18)
+0x100  data segment vector base +0x108 count +0x110 capacity (element 0x40)
+0x118  start section index + 1 (0 when absent)
```
The vectors follow the `qvector_reserve(base, old, count)` / `qfree` idiom. Capacity fields are the
ones the growth code compares against; counts are what the handlers and the persistence path read.
The name map is a std::map-like tree: sentinel node of 0x40 bytes, self-linked at +0/+8/+0x10 with the
word 0x101 at +0x18; real nodes are 0x40 bytes with key (u32 function index) at +0x20, string
pointer/length at +0x28/+0x30 and capacity at +0x38, color byte at +0x19.

## 6. Main body - FUN_140003ed0 @ 0x140003ed0 (constructor + read_sections)

1. Context initialisation: `[0]=stream`, `[1]=0`, `[2]=0`, `[3]=-1`, `[4]=0`, `[5]=-1`, `[6..0xc]=0`,
   dword +0x64 = -1, byte +0x68 = 0, `[0xe]=-1`, `[0xf]=` new 0x40-byte map sentinel, `[0x10..0x22]=0`,
   dword +0x118 = 0.
2. `size = qlsize(stream)`; `malloc(size)`; `qlread` the whole file; `file2base(...)` to map the file
   into the database. Failure of the read or of file2base is fatal:
   "couldn't read the file" / "file2base failed" (both via FUN_140005020).
3. `netnode_check(&id, "$ wasm", 0, 0, 1)` -> stored at ctx+0x70.
4. Header segment: `add_segm(0, 0, 8, "header", "DATA", 0)`; `create_strlit(0, 4)`;
   `set_name(0, "WASM_MAGIC")`; `create_data(4, FF_DWORD)`; `set_name(4, "WASM_VERSION")`.
   The class strings are "DATA" @0x14000f508 and "CODE" @0x14000f664 (verified in the PE bytes).
5. Section loop, cursor = 8 while cursor < end:
   - `id = file[cursor]`; id > 0xd is fatal: "read_sections: invalid section code".
   - `create_data(cursor, 0, 1)`; segment/comment name from the 14-entry table at 0x14000f420;
     comment `section "<name>" (%u)`.
   - Section size = ULEB128 at cursor+1 (FUN_14000cdb0); failure is fatal:
     "read_sections: couldn't read section size".
   - `sectionEnd = payloadStart + size`; greater than file size is fatal:
     "read_sections: invalid section size".
   - Ordering: for a non-custom section, if a previous non-custom section exists and
     `rank(id) <= rank(previous)` (rank from FUN_140005470) it is fatal:
     "read_sections: sections out of order, current: %s <= last: %s" (names via FUN_140005520).
   - After the name section (byte +0x68 set) any non-custom section is fatal:
     "read_sections: section %s can not occur after name section".
   - `add_segm(0, cursor, sectionEnd, name, "DATA"|"CODE", 0)` (CODE only for section 10).
   - Dispatch on id; a handler returning 0 is fatal: "couldn't read sections".
   - The handler must consume the payload exactly: cursor != sectionEnd is fatal:
     "read_sections: unfinished section 0x%I64x / 0x%I64x".
   - Bounds check before reading the next section id: "couldn't read template type @0x%I64x".

Section-name table @ 0x14000f420 (14 qwords, verified with DumpQwords; strings at 0x14000f490):

```
[ 0] custom     [ 1] type       [ 2] import     [ 3] function  [ 4] table
[ 5] memory     [ 6] global     [ 7] export     [ 8] start     [ 9] elem
[10] code       [11] data       [12] data_count [13] tag
```

Dispatch (section id -> handler):

```
 0 custom       FUN_140006320      6 global   FUN_140008830
 1 type         FUN_14000b080      7 export   FUN_140008000
 2 import       FUN_140008a50      8 start    FUN_14000a830
 3 function     FUN_140008490      9 element  FUN_140007a70
 4 table        FUN_14000ad40     10 code     FUN_140005c20
 5 memory       FUN_140009860     11 data     FUN_140006550
                        default (12 data_count, 13 tag, ...): skipped, cursor = sectionEnd
```

## 7. Per-section readers

### 7.1 custom (0) - FUN_140006320 @ 0x140006320
Reads the custom section name with FUN_14000a8c0 (ULEB length + bytes, NUL-terminated copy;
failure fatal: "custom section: couldn't read name (0x%I64x)"). Then `strcmp` dispatch:
- "name"          -> FUN_140009980; sets byte +0x68 = 1; a failure is only a warning
                      ("couldn't read name section at 0x%I64x" via FUN_14000c3a0).
- "dylink.0"      -> FUN_140006940 (warning "couldn't read dylink0 section at 0x%I64x").
- "dylink"        -> FUN_140007530 (warning "couldn't read dylink section at 0x%I64x").
- "linking"       -> skipped (cursor moved to section end).
- "reloc." prefix -> skipped.
- "target_features" -> FUN_14000ae10 (warning "couldn't read target features at 0x%I64x").
- name containing "metadata.code." -> FUN_140005750 (warning "couldn't read code metadata section
  at 0x%I64x").
- anything else   -> skipped.
Finally it sets +0x28 = +0x18 and +0x18 = +0x20 (jump to section end) and returns 1.

### 7.2 type (1) - FUN_14000b080 @ 0x14000b080
Count (ctx+0x30); a count larger than the remaining payload is fatal: "type section: invalid count".
The type vector at ctx+0x88 is resized (element 0x30). Per type: form = signed LEB; only
0xffffffe0 (-0x20 = 0x60, function type) is accepted, otherwise fatal
"0x%I64x :type section expected a function type but got %s". Then parameter count + valtypes and
result count + valtypes; each valtype must be -4..-1, otherwise
"type section: param type %u is not valid" / "type section: result type %u is not valid".
Type record: +0x00 params base, +0x08 params count, +0x18 results base, +0x20 results count
(vectors of 8-byte widened value types). Comments per type look like `func type <n> (params: ...)`
and `results: ...`.

### 7.3 import (2) - FUN_140008a50 @ 0x140008a50
Count (ctx+0x34); the entry vector at ctx+0xa0 is resized. Per import: module name and field name
(FUN_14000a8c0), names are demangled (`demangle_name`) and combined as `module::field`; then the
import kind byte:
- 0 function: increments ctx+0x4c; reads signature index into entry[+0xc]; entry[+0]=entry[+4]=
  EA (extern segment base = file size, plus import ordinal), entry[+8]=ordinal. Signature index
  must be < type count: "import section: invalid signature index for import %u: %u > %u".
- 1 table: increments ctx+0x50; FUN_14000aa20; comment "import table".
- 2 memory: increments ctx+0x54; FUN_1400096a0; comment "import memory".
- 3 global: increments ctx+0x48; FUN_140008710 + init expression; record appended to ctx+0xb8;
  comment "import global".
- other: fatal "import section: unexpected kind %u for import %u".
`set_import_ordinal(ctx+0x70, EA)` for every import. Afterwards an "extern" segment is created at
[file size, file size + imported function count) with class "XTRN" @0x14000fca4, names from the
import map are applied with `set_name(EA, name, 0x801)` (failure only prints
"failed to name export %s @0x%I64x"), and `import_module("", 0, node, 0, "wasm")` is called when
the netnode exists (module name is the empty string @0x14000f351, processor name "wasm"). Traps:
module/field name, signature index, table, memory, global, kind.

### 7.4 function (3) - FUN_140008490 @ 0x140008490
Count (ctx+0x58); entry vector resized to imported + defined functions. For each defined function i:
signature index is stored in entry[importedCount + i].+0xc; comments `function <n> - sig <m>`;
signature index must be < type count ("function section: invalid signature index of function %u").

### 7.5 table (4) - FUN_14000ad40 @ 0x14000ad40 -> FUN_14000aa20 @ 0x14000aa20
Table count (ctx+0x38); per table FUN_14000aa20 reads element type (must be -0x10 = funcref,
"read_table: table type must be anyfunc"), flags, initial count and, when flags&1, max count
("read_table: initial count must be <= max count"). flags&2 (shared) is fatal:
"tables may not be shared". Record: {initial count, max count, byte flags&1}.

### 7.6 memory (5) - FUN_140009860 @ 0x140009860 -> FUN_1400096a0 @ 0x1400096a0
Memory count (ctx+0x3c); vector at ctx+0xd0 resized. Per memory: flags, initial pages
(> 0x10000 fatal: "read_memory: invalid initial count" - 64K pages = 4 GiB), optional max count
(required for shared memory: "read_memory: shared memory must have a max size"; initial <= max:
"read_memory: initial count must be <= max count"). The reader fills a stack record
{min qword, max qword, shared byte at +0x10, has-max byte at +0x11}. Note: the section handler's
vector is sized with a 4-byte stride while the reader fills that wider stack record - the exact
packing of the stored vector is not proven; the persistence path later writes 4-byte records.

### 7.7 global (6) - FUN_140008830 @ 0x140008830
Global count (ctx+0x44); the 0x48-byte-record vector at ctx+0xb8 is resized to imported + defined
globals. Per global: FUN_140008710 reads the value type (-4..-1, else "couldn't read global header
type") and the mutability byte (must be 0/1, "mutable field is not a boolean : %u"), name
`global_<n>`, then the init expression FUN_1400092b0. Failure:
"couldn't read global type" / "couldn't read init expression %u".

### 7.8 export (7) - FUN_140008000 @ 0x140008000
Export count (ctx+0x40); entry-point vector at ctx+0xe8 resized (element 0x18). Per export:
name (FUN_14000a8c0, demangled), kind byte, item index (ULEB). Record: +0x00 export ordinal,
+0x04 kind, +0x08 item index, +0x10 EA (filled later for functions). Function exports
(kind 0) are inserted into the name map at ctx+0x78 keyed by the function index; when the key is
new the name gets one extra byte appended (a space, 0x20 @0x14000ffa8) via FUN_140004eb0.
Non-function exports are not named.
Traps: "export section: couldn't read export %u name", "... couldn't read export %u item index".

### 7.9 start (8) - FUN_14000a830 @ 0x14000a830
Reads one index into ctx+0x118 and then increments it (so a present start section always leaves a
non-zero value, which is later persisted). Comment "start index". Trap:
"start section: couldn't read index".

### 7.10 element (9) - FUN_140007a70 @ 0x140007a70
Element count (ctx+0x5c). Per segment: `elem %u` label, flags (must be <= 7, else
"elem section: invalid elem %u flags"); table index when (flags&3)==2; init expression when
!(flags&1) via FUN_1400092b0; element kind byte when (flags&3)!=0 and !(flags&4) - must be 0,
"elem section: elem type must be func"; flags&4 prints the warning
"SEGFLAG_USE_ELEM_EXPRS is not currently supported!" via FUN_14000c3a0; then expression count and
either function indices or (for flags&4) full expressions. Traps:
"elem section: couldn't read elem %u table index", "... couldn't read init expression",
"... couldn't read elem expression count", "... couldn't read function index %u",
"... couldn't read elem expr %u".

### 7.11 code (10) - FUN_140005c20 @ 0x140005c20
Function count in the code section must equal the function-section count (ctx+0x58), else fatal:
"function counts mismatch (code section %u, function section %u)". Entry vector resized. Per
defined function i (index = imported + i):
- body size (ULEB), local declaration count, then local declaration pairs (count, type); count 0
  is fatal ("code section: local count %u must be > 0 (function %u)"), cumulative locals must stay
  below UINT32_MAX ("... total local count after %u must be < UINT32_MAX (function %u)"), type must
  be -4..-1 ("code section: local type %u in function %u is invalid").
- entry[+0] = code body start, entry[+4] = code end (body size + start), entry[+8] = function index.
- if the function has a name in the map, the matching 0x18-byte entry-point record is patched with
  the code start at +0x10; otherwise a default name `$f<index>` (0x6624 '$f' + decimal index) is
  inserted into the name map.
Trap: "code section: couldn't read body size of function %u", "couldn't read function count",
"couldn't read local declaration count of function %u", "couldn't read local type count %u of
function %u", "couldn't read local type %u in function %u".

### 7.12 data (11) - FUN_140006550 @ 0x140006550
Data count (ctx+0x60; 0xffffffff is fatal: "invalid data segment count"); vector at ctx+0x100 of
0x40-byte records resized. Per segment: record[+0]=segment number, [+4]=flags, [+8]=memory index
(read when flags&2), init expression when !(flags&1) (auto-marked as offset), data bytes via
FUN_140005680 (record+0x28 = value target, record+0x30 = size, record+0x38 = data position),
`create_strlit` over the data and `set_name "data_<n>"` unless a name already exists.
Trap: "data section: couldn't read data segment %u flags", "... memory index", "... expression",
"... data bytes", "couldn't read data segment count".

### 7.13 name section - FUN_140009980 @ 0x140009980
Subsections with strictly increasing ids (duplicates: "name section: duplicate subsection";
decreasing: "name section: out of order subsection"); every subsection size must fit in the
remaining section ("name section: invalid sub-section size: extends past end") and is temporarily
turned into the new payload end. Subsection ids:
- 0 module name: string, read and dropped.
- 1 function names: count, then (function index, name) pairs; index must be
  < imported + defined functions ("name section: invalid function index: %u"), strictly increasing
  ("duplicate function name: %u" / "function index out of order: %u"); names go into the map at
  ctx+0x78 keyed by function index, replacing a previous one with the message
  "overwriting function %u '%s' for '%s'".
- 2 local names: function index + local-name map; all validated (ordering/duplicates) and then
  discarded ("name section: locals function index out of order: %u", "duplicate local index: %u",
  "local index out of order: %u", "duplicate local name: %u").
- 3: skipped (label names).
- 4,5,6,7,8,9,0xb: indirect name maps (type/table/memory/global/elem/data/tag names) - count,
  name index, name; parsed and dropped.
Each subsection must end exactly at its declared end ("name section: unfinished subsection
(expected end: 0x%I64x)").

### 7.14 dylink / dylink.0 / target_features / code metadata
- FUN_140006940 (dylink.0): sequence of (type, size) subsections, each bounded by its size; known
  types parse memory size/alignment, table size/alignment, needed dynlibs, export/import tables;
  size overruns are fatal ("dylink0 section: invalid subsection size at 0x%I64x",
  "unfinished subsection at 0x%I64x (expected end 0x%I64x").
- FUN_140007530 (dylink): the pre-standard single-block variant (memory size/alignment, table
  size/alignment, dynlibs).
- FUN_14000ae10 (target_features): count of feature entries; an unsupported feature produces
  "This binary has feature '%s' which is not currently supported.".
- FUN_140005750 (metadata.code.*): code metadata per function index (metadata count, offsets),
  with duplicate/out-of-order and import-index checks.

## 8. Applying names and entry points

- FUN_14000c100 @ 0x14000c100: walks the entry vector (ctx+0xa0, count +0xa8, stride 0x10). For each
  entry: `set_name(entry[0], map[entry[8]], 0x801)` (the map at ctx+0x78 keyed by function index);
  then a second map lookup feeds FUN_14000c830 (is-import flag = entry[0]==entry[1], name,
  signature index entry[0xc]) whose result is applied with
  FUN_140004da0(entry[0], 1, "", result). This is where function names and comments reach the idb.
- FUN_14000c030 @ 0x14000c030: walks the 0x18-byte entry-point records (ctx+0xe8, count +0xf0).
  For records whose kind byte (+4) is 0 it calls
  `add_entry(ordinal, EA(+0x10), get_ea_name(EA), 0, 0)`.

## 9. "$ wasm" netnode persistence - FUN_14000cef0 @ 0x14000cef0

Called as FUN_14000cef0(ctx+0x78, ctx+0x70), i.e. the map view and the netnode. It writes the parse
results for the wasm processor module:
- `netnode_supset(node, 0, &magic, 8, 0x73)` with magic 0x61736d (failure warning:
  "couldn't write magic number to node").
- entry vector (stride 0x10, count ctx+0xa8): `netnode_setblob(node, entry, 0x10, entry[0], 0x166)`;
  when entry[0xc] (signature) < type count: param types `netnode_setblob(node, type[0],
  type[1]*8, entry[0], 0x170)` and result types `netnode_setblob(node, type[3], type[4]*8,
  entry[0], 0x172)`.
- global records (ctx+0xb8, stride 0x48): `netnode_setblob(..., 0x48, record[0], 0x67)`.
- memory records (ctx+0xd0, stride 4): `netnode_setblob(..., 4, value, 0x69)`.
- entry-point records (ctx+0xe8, stride 0x18): `netnode_setblob(..., 0x18, record[0], 0x65)`.
- start index (ctx+0x118) when non-zero: `netnode_supset(node, 0, &value, 8, 0x73)`.
The tag meanings are the loader side only; how procs\wasm.dll consumes them is out of scope here.

## 10. Destructor - FUN_1400048c0 @ 0x1400048c0

Frees the file image buffer (+0x08), zeroes +0x00 and calls FUN_1400047b0 on the map at +0x78
(recursive node teardown). The individual vectors are owned by the map/vector helpers.

## 11. Trap and warning paths (summary)

Fatal ("...") always goes through FUN_140005020 @ 0x140005020: `verror(fmt, va_args)` followed by
`swi(3)` (int3) - it never returns. Non-fatal diagnostics use FUN_14000c3a0 @ 0x14000c3a0, which
calls `callui_ex(0x18, 2, fmt, va_args)` and returns (used for failed name/dylink/target-feature/
code-metadata parses and unsupported element expressions).

Fatal messages proven in this module:
- "couldn't read the file", "file2base failed"
- "read_sections: invalid section code", "couldn't read section size", "invalid section size",
  "sections out of order, current: %s <= last: %s", "section %s can not occur after name section",
  "couldn't read sections", "unfinished section 0x%I64x / 0x%I64x",
  "couldn't read template type @0x%I64x"
- "type section: invalid count", "couldn't read type count", "couldn't read type(%u)",
  "expected a function type but got %s", "couldn't read parameter count for form %u - %s",
  "couldn't read param type %u", "param type %u is not valid",
  "couldn't read result count for form %u - %s", "couldn't read result type %u",
  "result type %u is not valid"
- import section: count, module name, field name, signature index, invalid signature index,
  table, memory, global, unexpected kind
- "function section: couldn't read function count", "couldn't read signature index of function %u",
  "invalid signature index of function %u"
- "table section: couldn't read table count/table %u", "read_table: couldn't read type/flags/
  initial count/max count", "table type must be anyfunc", "tables may not be shared",
  "initial count must be <= max count"
- "memory section: couldn't read memory count", "read_memory: couldn't read flags/initial count/
  max count", "invalid initial count", "shared memory must have a max size",
  "initial count must be <= max count"
- "global section: couldn't read global count", "couldn't read global type",
  "couldn't read global header", "couldn't read global header type",
  "mutable field is not a boolean : %u", "couldn't read init expression %u"
- "export section: couldn't read exports count", "export %u name", "export %u item index"
- "start section: couldn't read index"
- elem section: count, flags, invalid flags, table index, init expression, elem type must be func,
  expression count, function index, elem expr
- code section: count, body size, local declaration count, local type count, local count must be > 0,
  total local count overflow, local type read/invalid, function counts mismatch
- data section: count, invalid count, flags, memory index, expression, data bytes
- name section: name type, duplicate/out-of-order subsection, subsection size, invalid size,
  name count, function index, duplicate/out-of-order/invalid function index, function name,
  function count, local count/index, duplicate/out-of-order local index/name, name index, name,
  unfinished subsection
- "read_str: couldn't read size", "read_str: invalid size"
- init expressions: "unexpected opcode in init expression @ 0x%I64x", "failed to read init
  expression: 32 bit int / 64 bit int / global get index", "expected i32 init expression",
  "expected END opcode after init expression"

## 12. Not proven

- The precise packing of the memory vector at ctx+0xd0 (4-byte stride in the section handler vs the
  0x12-byte stack record filled by FUN_1400096a0).
- The exact consumer semantics of the netnode tags 0x166/0x170/0x172/0x67/0x69/0x65/0x73 (only the
  writer side is documented here; they are for procs\wasm.dll).
- The 0x48-byte global record fields beyond index at +0x00 (init expression bytes are stored via
  FUN_1400092b0 into the record).
- The meanings of the map value prefixes (the trailing space appended to export names and
  FUN_140004da0's role beyond "applies a name/comment at the entry EA").
