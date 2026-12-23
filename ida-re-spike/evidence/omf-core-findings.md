# omf.dll - LOAD body and core chain (LDSC, accept/probe, record readers, three-pass load, OMF record handlers, segments/groups, symbols, fixups, data, COMDAT/BAKPAT, traps)

Worker: omf-core. Input: `C:\Program Files\IDA Professional 9.3\loaders\omf.dll`
(78,848 bytes, PE32+ x86-64, image base 0x140000000,
SHA-256 `EC3005E954F54C15E1CDE1739B3EF9728861AB5CC5ED567EB49FBC7B70192396`).
The Intel Object Module Format loader (`Object Module Format (OMF/IBM)` /
`Object Module Format (OMF/Microsoft)` format names, `omf.pdb` string).

Method: ONE import into a private Ghidra 12.2 project
(`C:\Users\palaa\code\zerg-work\omf-core`, project `OmfWork`) with `-noanalysis`
(8 GB heap), one analysis pass, then selected-function decompilation with
`DecompileSelected.java`, `DumpQwords.java` for the dispatch tables, and three
local scripts (`ListFuncs.java`, `DumpDisasm.java`, `ListStrings.java`).
Decompiled text is in `C:\Users\palaa\code\zerg-work\omf-core\decomp\`
(276/276 functions of the DLL decompiled), disassembly in `disasm.txt`.
Nothing outside this worker's workspace and this evidence file was touched.

Addresses are virtual addresses (image base included). Function names are Ghidra
defaults (no PDB for omf.dll); structure offsets are exact, field names are my
labels based on observed use. OMF record-type names follow the TIS Portable
Formats Specification ("Relocatable Object Module Format", the Intel 8086 OMF
dialect) and are matched against what each handler actually parses; where the
match is inference it is marked.

## 1. LDSC descriptor @ 0x140014000

Independently dumped with DumpQwords (12 qwords; CONFIRMS F353):

```
[ 0] 0x0000000000000384   version 0x384 (900)
[ 1] 0x0000000140001080   FUN_140001080  <- ACCEPT callback
[ 2] 0x0000000140001140   FUN_140001140  <- LOAD callback
[ 3] 0
[ 4] 0
[ 5] 0
[ 6] 0x0000000000000002   loader priority/count field
[ 7] 0xffffffffffffffff   } these five slots are at 0x140014038..0x140014058,
[ 8] 0xffffffffffffffff   } exactly the globals the LOAD body passes to
[ 9] 0xffffffffffffffff   } netnode_check() at entry: the loader reuses the
[10] 0xffffffffffffffff   } reserved LDSC slots as its netnode-id storage
[11] 0xffffffffffffffff   }
```

The `-1` values at [7]-[11] are therefore not permanent sentinels: the LOAD body
overwrites them with netnode ids (`netnode_check(&DAT_140014038,0,0,1)` etc.).
The DLL has a single export, `LDSC` (the only export this loader needs).

## 2. ACCEPT - FUN_140001080 @ 0x140001080

```
if (DAT_14001434d != 0) {                      // once-flag: already probed
    copy_name(param_1, "Object Module Format (OMF/Microsoft)", 0x24);  // 0x14000f518
    copy_name(param_2, "metapc", 6);                                   // 0x14000f704
    return 0x800c;
}
if (FUN_14000a5c0(param_3, 0, 1, 0) == 0) return 0;   // probe the input stream
copy_name(param_1, "Object Module Format (OMF/IBM)", 0x1e);        // 0x14000f540
copy_name(param_2, "metapc", 6);
DAT_14001434d = 1;
return 0xc00c;
```

- The second output buffer receives the 6-byte string `metapc` (the x86
  processor name), not a file extension - the LOAD body immediately does
  `set_processor_type("metapc",1)`. (F353 calls this buffer "extension"; the
  bytes are provably `metapc`.)
- 0xc00c is returned on a successful probe, 0x800c when the module was already
  probed once (the high nibble differs; the low 16 bits 0x000c are the OMF
  format id).
- `FUN_14000a5c0` is a thunk: `FUN_140003400(param_1, param_2, param_3, param_4)`.

### Probe - FUN_140003400 @ 0x140003400

Reads OMF records from the stream (with the same record reader as the load
body) and accepts if:
- the first record is THEADR (0x80) - then its length-prefixed module name is
  parsed - or a library header record (LHEADR 0x82 / LIBHDR 0xF0 / 0xF3 /
  LIBHED 0xA4, accepted without name parsing when param_3 is set; a '2'
  first byte is handled like THEADR when param_4 is set),
- the record checksum is consistent (`type + length.lo + length.hi + payload`),
- the following record has a type contained in the even-record-type whitelist
  string at 0x14000f4e0 (`0x6e 0x70 0x72 ... 0xb2 0xb4 ... 0xc2 ...`) and a
  nonzero length; type 0xF3 additionally seeks to a dword offset and reads
  4 bytes.
Returns 1/0. Malformed records raise the same "Too short OMF record" trap as the
LOAD body.

## 3. LOAD entry - FUN_140001140 @ 0x140001140

2868 bytes (0xb34), the largest function in the DLL and the core of the loader.
Prologue and state setup:

```
local_38 = stack cookie ^ frame                                  // DAT_140014080
lVar7 = get_ph();  lVar8 = get_eah();                            // processor + ea helper
DAT_1400141d8 = param_2;                                         // loader flags word
set_processor_type("metapc", 1);
FUN_140006c50(strcmp(param_3, "Object Module Format (OMF/IBM)") == 0); // state init, match flag
netnode_check(&DAT_140014038, 0, 0, 1);   // group table
netnode_check(&DAT_140014040, 0, 0, 1);   // IMPDEFS-related
netnode_check(&DAT_140014048, 0, 0, 1);
netnode_check(&DAT_140014050, 0, 0, 1);   // public names
netnode_check(&DAT_140014070, 0, 0, 1);   // LIDATA fixups
netnode_check(&DAT_140014068, 0, 0, 1);   // segment table
netnode_check(&DAT_140014058, 0, 0, 1);   // COMDAT
netnode_check(&DAT_140014060, 0, 0, 1);
setinf_flag(3,2,0);
setinf(0x13,0x10000);  setinf(0x14,0x10000);
DAT_140014280 = getinf(0x13);             // current segment EA (starts 0x10000)
DAT_140014298 = qlsize(param_1);          // input file size
qlseek(param_1,0,0);
```

`FUN_140006c50(match)` is the loader-state initializer: it sets
`DAT_1400141da = !match`, resets the segment/extdef/group counters
(DAT_1400142b0/b8/c0/a0/a8/ac/b0 ...), the current-address globals
(DAT_1400142d8 = -1, DAT_140014290 = -1) and the 0x26-byte SEGDEF descriptor
vector at DAT_140014250.

### 3.1 The record object (0x40 bytes, on the caller's stack)

Built by the record reader FUN_14000c530; used by every handler:

```
+0x00 qword  payload data pointer          +0x30 qword  payload cursor
+0x08 qword  payload length (len-1)        +0x38 u16    record length field
+0x10 qword  payload capacity             +0x3a u8     record type
+0x18 string record name (ptr)            +0x3b u8     checksum byte
+0x20 qword  name length                  +0x3c u8     "may throw C++" flag
+0x28 qword  name capacity
```

The packed dword at +0x38 is what the LOAD body keeps in a local
(`local_4b0`): low 16 bits = record length, byte 2 = record type, byte 3 =
checksum.

### 3.2 Three sequential passes over the input

The body reads the file three times. Each pass has its own dispatch table
(dword code offsets relative to the image base, indexed through a byte table):

```
pass 1 (definitions)   dispatch @0x140001546  offsets @0x140002ba0  index @0x140002bdc  types 0x80..0xca
pass 2 (data records)  dispatch @0x1400013d7  offsets @0x140002b50  index @0x140002b64  types 0x8a..0xc3
pass 3 (final load)    dispatch @0x140002289  offsets @0x140002c28  index @0x140002c6c  types 0x6e..0xf1
```

- Pass 1 runs from entry until MODEND (0x8a/0x8b); on MODEND it jumps to
  0x140001363. EOF/read failure in any record reader takes the same exit.
- 0x140001363 rewinds (`qlseek(li,0,0)`), reads the first record with
  FUN_14000b4a0 and enters pass 2.
- Pass 2 ends at MODEND -> block 0x1400021f6: `FUN_140005b50(eah)` materializes
  segments/groups, `FUN_140004520` emits a loader line, resets
  DAT_1400142f4/2f8/2d8, rewinds and enters pass 3.
- Pass 3 ends at MODEND (-> FUN_14000ae90 then finalization), at LIBEND 0xF1 or
  at 0xA6 -> block 0x14000253b (finalization).
- Finalization (0x14000253b): flush pending data (FUN_140009070(0)); walk all
  segments and, for each unloaded segment whose flags bit 14 is clear, search
  inside the segment with `next_that(seg.start, seg.end, &LAB_140009d80, 0)`
  and, when an address lVar6 is returned, apply `set_segm_start(seg.start,
  lVar6, 1)`, set attribute bits 3, and track DAT_140014280; emit
  `Translation: "%s"` comments for segments tagged 'U' in netnode
  DAT_140014068 (charval 0x44) whose bytes are valid UTF-8;
  `set_default_dataseg(DAT_140014290)`; if getinf(0xe) != -1 set
  `inf[0x10] = getinf(0xf) + sel2para(getinf(0xe))*0x10` and
  `split_sreg_range(...)`; kill the eight netnodes; `create_filename_cmt()`;
  free the record and name buffers.

## 4. Record readers

### FUN_14000c530 @ 0x14000c530 (pass-1 reader)
Reads 1 byte type -> +0x3a, 2 bytes length -> +0x38, makes room for `len-1`
payload bytes (`qvector_reserve`), reads `len-1` bytes into +0x00, reads 1
checksum byte -> +0x3b, resets cursor +0x30, returns 1. Returns 0 at EOF/short
read. Type 0xAA (Intel library dictionary record) is skipped by callers.

### FUN_14000b4a0 @ 0x14000b4a0 (pass-2/3 reader; param_2 = record object, param_3 = flags, param_4 = out position)
- records `qlseek(li,0,1)` (current position) in DAT_140014278 before each read;
- skips 0xAA records;
- consumes the rest of MODEND records (and the non-OMF type 4);
- checksum via FUN_140006b40; on failure and if DAT_14001434c (once) is clear it
  either emits "Input file checksum error" (flags bit 2 clear) or asks
  "Checksum error at file position %08I64X, continue?" (flags bit 2 set);
- type 0xF3 at position 0 with length > 4: reads a dword offset at payload+1,
  seeks by it, reads a dword and seeks absolute to it if nonzero.

### FUN_140006b40 @ 0x140006b40 (checksum)
Returns true when the checksum byte is 0 (spec: "not computed, accept") or when
(sum of type + length bytes + payload + checksum) == 0 mod 256; the payload sum
is unrolled 32 bytes at a time.

## 5. OMF record types and their handlers

Standard OMF types are handled in the pass shown. "handler" is the dispatch
target block address (blocks inside FUN_140001140's fragmented body share its
stack frame; separate functions are named FUN_xxx).

| type | OMF name | pass | handler | behavior |
|---|---|---|---|---|
| 0x80/0x82 | THEADR/LHEADR | 1 | 0x140001548 | module name -> `Module name      : %s` comment (UTF-8 checked) |
| 0x88 | COMENT | 1 | 0x140001dc9 | -> FUN_140007790 COMENT class dispatcher |
| 0x8a/0x8b | MODEND | 1 | 0x140001363 | consume record, go to pass 2 |
| 0x8c | EXTDEF | 1 | 0x140001dfa | name + type index -> FUN_1400086b0 extdef table |
| 0x90/0x91 | PUBDEF | 1 | 0x140001dd8 | FUN_14000b910(record, mode 0) |
| 0x92 | LOCSYM | 1 | 0x140001de9 | FUN_14000b910(record, mode 1) |
| 0x96 | LNAMES | 1 | 0x1400016a1 | names -> FUN_14000bb90(&DAT_1400141e0, name) vector |
| 0x98/0x99 | SEGDEF | 1 | 0x140001bda | FUN_14000c9d0 SEGDEF parser |
| 0x9a | GRPDEF | 1 | 0x140001be9 | group netnode DAT_140014038 |
| 0xb0 | COMDEF | 1 | 0x140002080 | FUN_140007420(record, 0) |
| 0xb4/0xb5 | LEXTDEF | 1 | 0x140002024 | FUN_140008e10(record, 1) |
| 0xb8 | LCOMDEF | 1 | 0x140002091 | FUN_140007420(record, 1) |
| 0xbc | CEXTDEF | 1 | 0x140002035 | two indexes, then FUN_1400086b0(name, idx, 0) |
| 0xca | LLNAMES | 1 | 0x14000193e | local names (same name loop as LNAMES) |
| 0x8a/0x8b | MODEND | 2 | 0x1400021f6 | materialize segments/groups, go to pass 3 |
| 0x9c/0x9d | FIXUPP | 2 | 0x1400021c3 | FUN_14000b790(record, cb FUN_140006590) |
| 0xa0-0xa3 | LEDATA/LIDATA | 2 | 0x1400021a2 | FUN_14000c880 pre-parse |
| 0xc2/0xc3 | COMDAT | 2 | 0x1400021ae | FUN_14000bca0(record, 1, ...) |
| 0x88 | COMENT | 3 | 0x14000228b | WKEXT/LZEXT extensions (FUN_14000d380), FUN_14000a440 |
| 0x8a/0x8b | MODEND | 3 | 0x14000252e | FUN_14000ae90, then finalization |
| 0x94/0x95 | LINNUM | 3 | 0x140002359 | FUN_14000a5f0 -> set_source_linnum |
| 0x9c/0x9d | FIXUPP | 3 | 0x14000236b | FUN_14000b790(record, cb FUN_14000d2e0) |
| 0xa0-0xa3 | LEDATA/LIDATA | 3 | 0x140002381 | FUN_140009070 flush/materialize |
| 0xb2/0xb3 | BAKPAT | 3 | 0x140002390 | FUN_140006290 |
| 0xba/0xbb | COMFIX | 3 | 0x1400023a2 | "Unsupported record COMFIX ... continue?" prompt |
| 0xc0 | SELDEF | 3 | 0x1400023bf | "Unsupported record SELDEF ... continue?" prompt |
| 0xc2/0xc3 | COMDAT | 3 | 0x1400023dc | FUN_140007360 |
| 0xc4/0xc5 | LINSYM | 3 | 0x1400023ee | FUN_14000a7d0 |
| 0xc6 | ALIAS | 3 | 0x140002400 | FUN_140005300 |
| 0xc8/0xc9 | NBKPAT | 3 | 0x14000240f | FUN_14000afe0 |
| 0xcc | VERNUM | 3 | 0x140002421 | FUN_140009980 + `Version          : %s` |
| 0xce | VENDEXT | 3 | 0x140002494 | FUN_140009da0 -> `Vendor info      : ` |
| 0xf0 | LIBHDR | 3 | 0x1400024ca | ignored |
| 0xf1 | LIBEND | 3 | 0x14000253b | finalization |
| 0xa6 | (library record) | 3 | 0x14000253b | finalization |
| 0xaa | LIBDIC | all | - | skipped by both readers |
| 0xf3 | MS extension | readers | - | file-offset record (see FUN_14000b4a0) |

The pass-3 default (0x1400024ae) prompts
`Unknown record type %02X is encountered at file position %08I64X, continue?`;
the pass-1 default block 0x140001300 reloads the image-base register and
continues the loop.

## 6. Segments and groups

### SEGDEF - FUN_14000c9d0 @ 0x14000c9d0 (called from block 0x140001bda)
- reads ACBP byte; segment length (u16, or u32 when the record type is odd or
  DAT_140014288 != 0); name index; class index; overlay index (each OMF index
  read by FUN_140009430).
- ACBP bit0 (P) -> setinf_flag(3,4,0), setinf_flag(3,2,1). The alignment is the
  top 3 bits of ACBP; when it is 0 (ACBP < 0x20) the segment is absolute and
  the descriptor is filled differently (observed quirk: +0x18 = the record
  length field and +0x20 = the class-name index, name/overlay indexes zeroed;
  disassembly 0x14000caf3-0x14000cc5b).
- for non-absolute segments the class name (`DAT_1400141e0 + idx*0x20`) is
  compared against the special class-name list at 0x14000f8b0
  (`$$SYMBOLS`, `$$TYPES`, `$$BROWSE`, `$$BROWFILE`, `$$BSYMS`, `$$BTYPES`,
  `$$BNAMES` ...) and a per-segment ordinal is allocated in netnode
  DAT_140014068 (altval/supset tag 0x41).
- appends a 0x26-byte descriptor to the vector DAT_140014250 (count
  DAT_140014258):

```
+0x00 qword name index      +0x18 qword 0 (relative) / length (absolute)
+0x08 qword class index     +0x20 dword segment length (relative) / address (absolute)
+0x10 qword overlay index   +0x24 u16   attributes (ACBP-derived)
```

### GRPDEF - block 0x140001be9
- reads the group name index (OMF index encoding: 1 byte, or 2 bytes when the
  high bit of the first is set);
- `netnode_supset(DAT_140014038, -1, &nameIdx, 8, DAT_1400142a0)`;
- for each component: the descriptor byte must be 0xFF (segment), else
  `Bad input file: illegal GRPDEF record at %08I64X` -> FUN_14000d320; reads
  the segment index, stores it at slot k (`netnode_supset(..., k, &segIdx)`),
  and records the group's running ordinal for that segment in DAT_140014068
  altval 0x41 (the same tag SEGDEF allocates an ordinal with - inference: a
  shared running id that bins segments by group);
- terminates with `supset(node, -2, &componentCount)`; increments the group
  ordinal DAT_1400142a0 and group counter DAT_1400142c0.

### Materialization at MODEND - FUN_140005b50 @ 0x140005b50
Called from block 0x1400021f6 when pass 2 reaches MODEND, i.e. between pass 2
and pass 3. It:
- FUN_1400054e0 (for every group: creates a 1-byte "selector" segment named
  after the group with add_segm_ex + create_data, stores its EA at group
  netnode key -3, and remembers the DGROUP selector as default data segment),
- creates two temporary netnodes and the IMPDEFS segment (FUN_140005770),
- for every SEGDEF descriptor (DAT_140014258) and for -1..-4 calls
  FUN_140005a60(i, node1, node2),
- FUN_140004550 (processes the public-name table DAT_140014050 and creates
  entry points with add_entry),
- for every group (DAT_1400142c0) FUN_140003f80(groupOrdinal, groupName),
- kills both netnodes and calls FUN_14000cec0 (group selectors,
  `set_group_selector`).

### FUN_140005a60 @ 0x140005a60 (per segment/group)
Looks up the group number of the segment (DAT_140014068 altval 0x41), allocates
a base address for the group on first use: `base = (getinf(0x14)+0xf) & ~0xf`,
`FUN_1400042c0(group, base)`, then runs FUN_140004820 (segment creation for the
SEGDEF), FUN_1400038f0 (COMDAT/VIRDEF pass) and FUN_140004e90 (VIRDEF), and
records group -> base.

### FUN_1400042c0 @ 0x1400042c0 (creates one segment per group)
Sums the sizes of all SEGDEF descriptors of that group (`entry+0x20`),
names the segment `extn%02d`, computes `find_free_chunk(getinf(0x14), total)`,
`allocate_selector(base >> 4)`, derives the segment type from inf field 3 and
calls `add_segm_ex(...)`. A failed add_segm_ex is fatal:
`FUN_14000ad80(0, name, ...)`.

## 7. Symbols

### PUBDEF/LOCSYM - FUN_14000b910 @ 0x14000b910 (from blocks 0x140001dd8/0x140001de9)
- FUN_140009880 reads the base group/segment fields;
- per entry: name (FUN_14000b620), offset (u16/u32), type index
  (FUN_140009430);
- the name is stored in netnode DAT_140014050: `supset(tag 0x31, name)` and
  `supset(tag 0x32, [offset, ...])`; `FUN_14000adb0(name)` creates a netnode
  named after the symbol (`netnode_check(name)` when validate_name accepts);
  DAT_1400142b0 is the public-symbol counter.

### EXTDEF - block 0x140001dfa
Reads length-prefixed name and type index, then
`FUN_1400086b0(name, typeIdx, flags)` appends to the extdef vector
DAT_1400141f8 (element size 0x3b, count DAT_140014200):

```
+0x00 ptr  +0x08 len  +0x10 cap        name string
+0x18 dword type index   +0x1c dword 1
+0x20 dword min offset   +0x24 dword max offset   (updated by fixups)
+0x28 qword value/ea    +0x30 qword resolved segment start
+0x38 byte  0x39 byte  0x3a byte flags
```

### Names - FUN_14000bb90 @ 0x14000bb90
Appends an entry to the name vector DAT_1400141e0 (element size 0x20,
count DAT_1400141e8); indexes into this vector are the OMF name indexes used by
SEGDEF (class/name/overlay), GRPDEF, EXTDEF and the COMENT parser.

### OMF index / name readers
- FUN_140009430 @ 0x140009430: 1-byte index, or when the first byte has bit 7
  set a 2-byte index `((b & 0x7f) << 8) | next`.
- FUN_14000b620 @ 0x14000b620: length-prefixed name; the `0xff 0x00` prefix is
  an extended length (16-bit, accepted only within 0xe0..0x1d4), then
  FUN_140009980 stores it into the record name field at +0x18;
  `validate_name(...,6,0x401)` is applied for LNAMES (type 0x96).

## 8. Fixups (FIXUPP)

### FUN_14000b790 @ 0x14000b790 (FIXUPP body, pass 2 and pass 3)
Loops over the payload. For each byte b:
- b >= 0x80: a FIXUP subrecord -> `FUN_14000c330(b, record, &fixup, width32)`
  then calls the callback (`FUN_140006590` in pass 2, `FUN_14000d2e0` in
  pass 3) with the decoded fixup.
- b < 0x80: a THREAD subrecord -> stores the thread datum in
  DAT_140014300 (target threads) or DAT_140014328 (frame threads),
  4 slots each, 9 qwords per slot, tag byte at DAT_140014308/0x140014330.

### FUN_14000c330 @ 0x14000c330 (fixup subrecord decoder)
- locat byte: 10-bit location (`locat & 0x3ff`), checked against the remaining
  data-record length DAT_1400142e0 (`fixup_offset` internal error otherwise);
- fixup type `(b >> 2) & 0xf` is translated to IDA fixup types
  (0=8-bit, 1=16-bit offset, 2=16-bit segment, 3=far pointer, 4=32-bit pointer,
  5=32-bit offset, 6=32-bit base, 0xd=paragraph...); unknown -> `fixup_type`
  trap;
- M bit (bit 6): 0 = self-relative, sets fixup+0x21; a self-relative fixup on
  a pending LIDATA record is fatal: `relative fixup on LIDATA. This is not
  permitted.`;
- target datum byte -> FUN_140009280.

### FUN_140009280 @ 0x140009280 (frame/target datum)
Decodes either a direct datum or a thread reference. Direct: frame method
`(b>>4)&7`, target method `b&3`; indexes are read with FUN_140009430; the
displacement (2 or 4 bytes depending on the 32-bit width flag) goes to
fixup+0x20. Thread reference (bit 7 set): copies the saved frame/target thread
values from the thread arrays.

### Target resolution
- FUN_140009ae0 @ 0x140009ae0 (called by pass-3 callback and MODEND): method 0
  = segment index -> FUN_140009810/FUN_140009930 segment lookup, target base
  from seg+0x30; method 1 = group -> DAT_140014038 altval -3; method 2 =
  external -> FUN_140008f30 extdef lookup; sets fixup+0x10 (base) and +0x18
  (offset).

### Pass callbacks
- FUN_140006590 @ 0x140006590 (pass 2): resolves the target, tracks COMDAT /
  extdef value ranges (min/max at extdef+0x20/+0x24), reads the current value
  at the fixup location to update those ranges.
- FUN_14000d2e0 @ 0x14000d2e0 (pass 3): `FUN_140009ae0(get_eah(), fixup)`
  then FUN_140005ca0.

### FUN_140005ca0 @ 0x140005ca0 (apply fixup)
- `addr = DAT_1400142d8 + locat & eah_mask`;
- for LIDATA records the fixup is queued in netnode DAT_140014070
  (`supset(tag 0x28)`) and applied later by the LIDATA expander; otherwise
  `set_fixup(addr, fixup)`;
- then patches the in-memory value by fixup type (16-bit add, 32-bit add,
  base, paragraph/high byte), handling self-relative fixups by subtracting the
  location, and reports overflow through
  `Fixup overflow at %08a (target offset %08a, value %08a)`
  (FUN_14000d320); `bad_selfrel` is an internal error trap.

## 9. Data records (LEDATA/LIDATA)

### FUN_14000c880 @ 0x14000c880 (pre-parse, pass 2)
- FUN_140003050(&DAT_140014210, record) copies the record header state;
- reads the segment index -> DAT_1400142c8 and the offset (u16/u32);
- DAT_1400142e0 = remaining payload, DAT_1400142e8 = payload cursor,
  DAT_1400142d0 = file position of the data;
- `netnode_supdel_all(DAT_140014070,0x53)` and DAT_1400142f0 = 1;
- returns the offset.

### FUN_140009070 @ 0x140009070 (flush / materialize, pass 3 and finalization)
- flushes the pending record: for LEDATA `mem2base(payload + cursor, address,
  ...)` copies bytes into the database; for LIDATA it walks blocks with
  FUN_1400088b0 (iterated-data expander) at the segment's address;
- resets the pending state and, when given a record, pre-parses it
  (FUN_14000c880), looks up its segment index in the std::map
  DAT_140014268 and sets DAT_1400142d8 = offset + segment base.

### FUN_1400088b0 @ 0x1400088b0 (LIDATA expander)
Recursive repeat-block interpreter: reads a repeat count, recurses for nested
blocks, `mem2base`s the leaf data, and re-applies queued LIDATA fixups from
netnode DAT_140014070 with `netnode_supprev` + `set_fixup`. Errors:
`wrong iterated data`, `illegal iterated data record`, `fixup data error`.

### DAT_140014268
`std::map<uint, ea_t>` (MSVC red-black tree; sentinel created by
FUN_140001030; node: +0x00 left, +0x08 parent, +0x10 right, +0x18 color,
+0x19 nil, +0x20 key, +0x28 value) mapping OMF segment index -> segment EA.
Inserted by the COMDAT/VIRDEF materializers (FUN_140003180 via
FUN_1400038f0/FUN_140004820), queried by data flush, LINNUM, BAKPAT and
COMDAT.

## 10. Other record handlers

- MODEND - FUN_14000ae90 @ 0x14000ae90: reads the module-type byte; when bit5
  is clear and bit6 set (start address present) decodes the frame/target with
  FUN_140009280, resolves the start EA with FUN_140009ae0 and stores it via
  setinf(0xe, frame) / setinf(0xf, offset).
- LINNUM (0x94/0x95) - FUN_14000a5f0 @ 0x14000a5f0: segment index, then
  (line, offset) pairs; `set_source_linnum(segbase + offset)`; line width
  depends on record width and DAT_140014288.
- BAKPAT (0xb2/0xb3) - FUN_140006290 @ 0x140006290: segment index,
  patch-type byte (0 byte / 1 word / 2 dword), then (offset, value) pairs
  applied with add_byte/add_word/add_dword; any other type prompts
  `Illegal BAKPAT record type %d ... continue?` (once, DAT_140014352) and is
  fatal if declined.
- NBKPAT (0xc8/0xc9) - FUN_14000afe0 @ 0x14000afe0: patch-type byte, name
  index (resolved through the name vector), `get_name_ea`, then the same
  (offset, value) patch loop.
- COMDAT (0xc2/0xc3) - FUN_140007360 @ 0x140007360: flush data, parse the
  COMDAT payload with FUN_14000bca0, look the segment up in DAT_140014268 and
  set the current address. The COMDAT payload parser and FUN_1400038f0 create
  COMDAT segments with add_segm_ex and emit
  `COMDAT, segment %s (COMDAT records can't be represented in assembly!)`
  and `This segment is used by COMDAT record %s`; the COMDAT table is netnode
  DAT_140014058 (supset tag 0x53, altval 0x41).
- VERNUM (0xcc): parses the version text into the record name buffer and adds
  the comment `Version          : %s`.
- VENDEXT (0xce) - FUN_140009da0 @ 0x140009da0: adds
  `Vendor info      : <vendor string>`.
- COMENT (0x88) - FUN_140007790 @ 0x140007790: the COMENT class dispatcher
  (0xd7f bytes). It emits the loader comments seen in the DLL
  (`Compiler`, `Compiler options`, `Date stamp`, `Time stamp`, `DOSSEG
  directive`, `Pharlap format`, `CodeView`/`Turbo Debugger` debug info,
  `includelib "%s"`, `#pragma %s "%s"`, `Library module`, `MS parameters`,
  `Watcom parameters`, `Borland debuginfo`, `Dependency`, `Language`, ...),
  sets DAT_140014288 = 2 for 32-bit-related comments, and calls
  FUN_140009980, FUN_1400044f0, FUN_14000b2e0, FUN_14000aaa0, FUN_14000d160,
  FUN_140009c30, FUN_140009d10, FUN_140009ca0, FUN_140009fd0, FUN_140008be0.

## 11. Trap paths

| trap | trigger | path |
|---|---|---|
| `Too short OMF record` | record payload shorter than the field being read | FUN_14000ad80 -> vloader_failure + `swi(3)` |
| C++ exception | record flag +0x3c set | FUN_140002f20 builds the exception, `_CxxThrowException(obj, ThrowInfo @0x140012520)`; RTTI names `omf_probing_failure_t`, `bad_alloc`, `bad_array_new_length`, `exception` |
| checksum error | `(checksum + sum) != 0` and checksum != 0 | pass 1 inline prompt; passes 2/3: `Input file checksum error` or prompt via FUN_1400061d0 (once, DAT_14001434c) |
| `Unknown record type %02X ... continue?` | type outside the dispatch range or unmapped | FUN_1400061d0; declining stops the parse |
| `Unsupported record COMFIX/SELDEF` | types 0xba/0xbb, 0xc0 | prompt, continue |
| `Illegal BAKPAT record type` | patch type > 2 | prompt once then FUN_14000ad80 |
| `Bad input file: illegal GRPDEF record at %08I64X` | GRPDEF component byte != 0xFF | FUN_14000d320 -> callui(0x18,2) invalid-input message |
| `Bad input file: illegal COMDEF record (%02X) at %08I64X` | FUN_140007420 | FUN_14000d320 |
| `Fixup overflow at ...` | patched value does not fit the fixup width | FUN_14000d320 (warning, not fatal) |
| `relative fixup on LIDATA. This is not permitted.` | M bit 0 on a LIDATA record | FUN_14000ad80 |
| `%s: the input file is bad (file position %08I64X)` | internal consistency check | FUN_140009030 -> FUN_14000ad80 |
| `wrong iterated data`, `illegal iterated data record`, `fixup data error`, `bad_selfrel`, `comdat`, `flush_data`, `tmethod`, `get_target`, `apply_fixup` | internal error labels | FUN_140009030 |
| `omf: reference to undefined segment number %zu` | data/LINNUM/BAKPAT referencing an unknown segment index | message string in the DLL |

FUN_1400061d0 @ 0x1400061d0 is the user prompt: `callui(0x1c,0,0,0,default,
format,args)`. FUN_14000d320 @ 0x14000d320 is the invalid-input reporter:
`callui(0x18,2,format,args)`. FUN_14000ad80 @ 0x14000ad80 calls
`vloader_failure` then executes `int3` (`swi(3)`); the C++ exception path
similarly ends in `_CxxThrowException` (both are non-returning).

## 12. Chained functions documented here

FUN_140001080 (accept), FUN_14000a5c0 -> FUN_140003400 (probe),
FUN_140001140 (load), FUN_140006c50 (state init), FUN_14000c530 / FUN_14000b4a0
(record readers), FUN_140006b40 (checksum), FUN_1400061d0 (prompt),
FUN_14000ad80 (fatal), FUN_140009030 (internal error), FUN_14000d320
(invalid input), FUN_14000c9d0 (SEGDEF), FUN_140001be9 (GRPDEF block),
FUN_14000b910 (PUBDEF/LOCSYM), FUN_1400086b0 (extdef add), FUN_14000bb90
(name add), FUN_140009430 (OMF index), FUN_14000b620 (OMF name),
FUN_140005b50 / FUN_140005a60 / FUN_1400042c0 (segment+group materialization),
FUN_14000b790 (FIXUPP), FUN_14000c330 (fixup decode), FUN_140009280
(frame/target), FUN_140006590 / FUN_14000d2e0 (fixup callbacks),
FUN_140009ae0 (target resolve), FUN_140005ca0 (apply fixup), FUN_14000c880 /
FUN_140009070 (data records), FUN_1400088b0 (LIDATA expander),
FUN_140006290 (BAKPAT), FUN_14000afe0 (NBKPAT), FUN_140007360 (COMDAT),
FUN_14000ae90 (MODEND), FUN_14000a5f0 (LINNUM), FUN_140009da0 (VENDEXT),
FUN_140009980 (name string), FUN_1400044f0 (comment writer), FUN_140007790
(COMENT classes). That is 30+ chained functions besides the two LDSC
callbacks.

## 13. What was not resolved

- The exact meaning of inf fields 0x13/0x14 (seeded to 0x10000) is not provable
  from this DLL alone; they are used as the initial segment base and alignment.
- The semantic names of record types 0xF3, 0xA6 and the value 4 checked as an
  end record are not in the TIS spec; only their observed handling is
  documented.
- COMENT class numbers are handled inside FUN_140007790 and are not enumerated
  one by one here (the 0xcc/0xce VERNUM/VENDEXT records are separate types).
- The C++ exception throw info at 0x140012520 and the RTTI names are listed by
  string only; the class hierarchy was not reconstructed.
