# coff.dll - entry point and core chain (LDSC, accept, load, header/section/symbol paths)

Worker: coff-w1. Input: `C:\Program Files\IDA Professional 9.3\loaders\coff.dll` (121,344 bytes,
PE32+ x86-64, image base 0x140000000). COFF is the Microsoft object container (and the base of
XCOFF/ECOFF variants); this file is IDA's loader for it.
Method: ONE import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\coff-w1`,
project `CoffWork`) with `-noanalysis` (8 GB heap), then one analysis pass on the imported program,
then selected-function decompilation with `DecompileSelected.java` and a local `ListAndDump.java`.
Decompiled text is in `C:\Users\palaa\code\zerg-work\coff-w1\decomp\`. Nothing outside this
worker's workspace and this evidence file was touched.
Addresses are virtual addresses (image base included). Function names are Ghidra defaults (no PDB
for coff.dll); structure offsets are exact, field names are my labels based on observed use.

## 1. LDSC descriptor @ 0x14001e000

The DLL has exactly one export, `LDSC` (verified with a direct PE export-table parse: 1 export
name). `LDSC` is data at RVA 0x1e000. Raw qwords (DumpQwords, 24 entries):

```
[ 0] 0x0000000000000384   version 0x384 (900)
[ 1] 0x0000000140001000   FUN_140001000   <- ACCEPT callback
[ 2] 0x0000000140001080   FUN_140001080   <- LOAD callback
[ 3] 0
[ 4] 0
[ 5] 0
[ 6] 0
[ 7] 0
[ 8] 0x00002b992ddfa232   build-wide descriptor magic (also z80 LPH, dex LDSC, wasmldr LDSC)
[ 9] 0
[10] 0
[11] 0
[12] 0
[13] 0
[14] 0
[15] 0
[16] 0xffffd466d2205dcd
[17] 0x00000000ffffffff
[18] 0xffffffffffffffff
[19] 0x0000000200000001
[20] 0x0000000000080000
[21] 0x0000000002000000
[22] 0x0000000000000001
[23] 0x000000014001b300   -> vtable-like data (see below)
```

Slots [1]/[2] are accept and load in the same positions as F335-F343. Slots [16]-[22] are scalar
configuration values, not pointers (no LDSC slot in this file points at extension tables).
The table at 0x14001b300 (LDSC[23]) is a C++ vtable-shaped block: `[0] FUN_140016070`,
`[1] 0`, `[2] RTTI locator 0x14001b5f8`, `[3] scalar_deleting_destructor (0x1400017d0)`,
`[4] FUN_14000d2d0`, then more RTTI locators at 0x14001b750/0x14001b670 with the "bad allocation"
string at 0x14001b340. It is exception/RTTI data, not a loader callback table.

## 2. Callbacks

### accept FUN_140001000 @ 0x140001000
```
ctx = stack object (0x1d0-byte context; last written field +0x1c5)
FUN_140001270(ctx, param_3)          // loader context constructor
result = FUN_140001b20(ctx, param_1, param_2, param_4)   // format detection
FUN_140001600(ctx)                  // destructor
return result & 0xffffffff
```
`FUN_140001b20` returns 1 = AR/import-library member, 0x800a = COFF or PE-style image,
0 = not recognized.

### load FUN_140001080 @ 0x140001080
```
FUN_140001270(ctx, param_1)
FUN_140006a00(ctx, param_2/*u16*/, param_3, param_4)
FUN_140001600(ctx)
```
`FUN_140006a00` stores `param_2` at ctx+0xa5, re-runs the accept logic internally and loads the
file. It returns no status (void).

## 3. Loader context object - FUN_140001270 @ 0x140001270 (ctor) / FUN_140001600 @ 0x140001600 (dtor)

The ctor initializes a large packed structure in place (no allocation of the object itself; the
callbacks reserve a 0x1d0-byte context on the stack). Observed layout (offsets are bytes):

```
+0x000  vftable pointer   (PTR_FUN_1400199e0 during base init, replaced by PTR_FUN_140019a00)
+0x008  input stream handle (param_2; all qlread/qlseek/qlsize calls use it)
+0x010  file base offset  (added to every seek; set by FUN_140003030)
+0x018  int   sub-format id (starts -1; e.g. 0x36/0x37/3/0x1d6/0x1ae/0x1c for TMS320/ARM/MSP430
              via FUN_140004dd0)
+0x01c  int   sub-variant (starts -1; e.g. 5/1/3/2/4/6 for Alpha/TMS/ARM/MSP430)
+0x020  qword -1
+0x028  pointer to aux object (0x50 bytes): aux[0]=back-pointer to loader, aux+0x38 = symbol
              table array, aux+0x40 = symbol count, aux+0x10 = size limit, aux+8 = file data base
+0x030  qword -1
+0x038  byte  flag
+0x039  short COFF machine number (init 0xffff)
+0x03b  short file-type flags (3/4/9 seen: 4 = plain COFF, 9 = anonymous-object variant,
              0 = PE-image fallback; bit1/bit3 drive section-table seek)
+0x03c  byte  1 if symbol-table pointer high dword != 0 ("file larger than 4 GB")
+0x03d  uint  section count
+0x041  uint  symbol count
+0x045  dword TimeDateStamp
+0x049  qword symbol table file offset
+0x051  ushort SizeOfOptionalHeader
+0x053  ushort Characteristics
+0x055  section vector base, +0x05d count, +0x065 capacity (element size 0x4c)
+0x06d  netnode (symbol names/values)
+0x075  netnode "$ COFF secaddr"
+0x07d  netnode
+0x08d  pointer to section-address array object (0x18 bytes: [0]=base, [1]=count, [2]=cap;
              entries are 0x20 bytes with the segment base at entry+0x10)
+0x095  dword 0x80008000    +0x099 dword 0x80008000
+0x09d  dword 0x80008000    +0x0a1 dword 0x80008000
+0x0a5  ushort  load() param_2
+0x0a7  qword
+0x0af  qword -1
+0x113  ..+0x173  0x60-byte region: format-specific file header (0x30 ushorts, FUN_140008370)
+0x157  qword
+0x17d  byte  set from FUN_140008370 result
+0x17e  byte  byte-swap/endianness flag (also set from accept parameter)
+0x181  qword get_eah() at construction time
+0x189  qword buffer   (dtor frees via FUN_140001790 + free)
+0x191  qword buffer   +0x199/0x1a1 size/cap
+0x1b1  dword 0xffffffff
+0x1b9  .drectve text buffer, +0x1c1 int length, +0x1c5 byte (directive interpretation flag)
```

The loader vtable written by the ctor (at 0x140019a00, 4 entries) is:

```
[0] 0x140001820  FUN_140001820  scalar deleting destructor (calls FUN_140001600, frees if flag&1)
[1] 0x140001ec0  FUN_140001ec0  netnode symbol setter: netnode_supset(ctx+0x6d, idx, ...) with
                                 tags 0x41 (value), 0x53 (name), 0x57 (weak flag), 0x47 (aux)
[2] 0x140008220  FUN_140008220  .drectve handler: if the section named ".drectve" has
                                 Characteristics & 0x800 or == 0xc0000040, copies SizeOfRawData+1
                                 bytes from PointerToRawData into ctx+0x1b9, records the length at
                                 ctx+0x1c1 and a byte at ctx+0x1c5
[3] 0x14000af40  FUN_14000af40  COFF section number -> EA: rejects 0, -1, -2, -3, -4 (undefined /
                                 absolute / debug / ...), else section_address_array[sec].base +
                                 symbol value (record+8); returns -1 when out of range
```
The strings immediately after the vtable ("read_ecoff raw", "ECOFF ss", "ECOFF ext",
"ECOFF symbol count", "ecoff sym", "ECOFF fd") show the ECOFF/XCOFF handling in this module.

The dtor resets the vtable, frees ctx+0x189 (plus its inner buffer at +0x38), the .drectve buffer
(ctx+0x1b9), ctx+0x191 (and resets its size fields), and calls FUN_1400016b0.

## 4. Accept / format detection - FUN_140001b20 @ 0x140001b20

Callees: qlread, qlsize, memcmp (inlined), FUN_140004500, FUN_140004dd0, FUN_140002900,
FUN_140003030, FUN_14000c500.

1. Reads 0x14 bytes at the current position. If the first three words are 0x0000, 0xffff, 0x0000
   this is an AR import member header (`IMPORT_OBJECT_HEADER` shape: sig1@0, sig2@2, version@4,
   machine@6, timestamp@8, SizeOfData@0xc, ordinal@0x10, type@0x12).
   - The machine word is matched against the machine table at 0x1400185b0 (0x71 entries,
     stride 0x10: ushort machine@0, byte arch@2, name pointer@8).
   - Requires SizeOfData != 0, file size > 0x14 and SizeOfData <= file size - 0x14.
   - A known machine with a name yields "AR import header (%s)" via FUN_14000c500 and the
     processor name via FUN_140004dd0; returns 1. Unknown machine gives
     "Unknown COFF machine" unless ctx+0x18 already holds a hinted sub-format.
2. Else seeks to 0 and reads 0x1c bytes. If word0 == 0x5a4d ('MZ'):
   - e_lfanew = e_cp * 0x200; if e_cblp != 0 then += e_cblp - 0x200 (classic DOS header math on
     the fields at offsets 2 and 4). Stored at ctx+0x10.
   - Calls FUN_140003030(ctx, e_lfanew, &ctx[0x17e]); on failure retries FUN_140003030(ctx, 0, ...).
   - On success: if flags&8, ctx+0x10 += 0x20; machine = ctx+0x39; for machine 0x93/0xc1/0xc2 the
     sub-format at ctx+0x1c is taken; for 0x14c the format name comes from FUN_140004500.
     Returns 0x800a with the processor name filled into param_3.
3. Plain COFF/PE fallback: same FUN_140003030 at offset 0, then 0x800a on success.
4. Returns 0 when nothing matched.

FUN_140002900(param_1, name, len) is the small string sink used to fill the accept output buffer
(it grows the vector at param_1[0] with qvector_reserve and appends a NUL).

## 5. Header locator / validator - FUN_140003030 @ 0x140003030

Reads 0x38 bytes at a chosen file offset and classifies them. This is the function that decides
"what kind of COFF" the file is and fills ctx+0x39..+0x53.

- Anonymous-object variants (word0 == 0, word1 == 0xffff, version > 1, 16-byte ClassID at +0xc):
  - ClassID == DAT_140018590: machine@6 must be 0x14c/0x1c4/0x8664/0xa641/0xaa64;
    section count@0x2c, symbol pointer@0x30, symbol count@0x34; validates section headers
    (0x28 bytes each) and symbol records (0x14 bytes each) against file size. This matches the
    MSVC ANON_OBJECT_HEADER_BIGOBJ layout. Stores the plain-COFF fields; ctx+0x3b = 4.
  - ClassID == DAT_1400185a0: machine@0x20 must be 0x14c or 0x8664; section count@0x22,
    timestamp@0x24, symbol pointer@0x28, symbol count@0x2c, optional-header size@0x30,
    characteristics@0x32. ctx+0x3b = 9; if symbol pointer != 0 it is stored as pointer+0x20
    (skips the 0x20-byte prefix in front of the symbol table). The exact container/producer name
    for this variant is not proven; offsets are as observed.
  - word1 == 0xf303 at offset 0 is rejected.
- Generic COFF: machine@0 must match the machine table. header end = base + SizeOfOptionalHeader,
  where base = 0x18 for Alpha 0x183/0x185 and the 0x1e7 family (except 0x1ff), 0x16 for MIPS
  0xc1/0xc2, 0x14 for 0x521c and the rest. Validates that section headers (0x28 each) fit and that
  the symbol table (pointer@8, count@0xc, records 0x12 bytes) fits; rejects out-of-range values.
  Stores machine/section count/timestamp/symbol offset/symbol count/optional-header size/
  characteristics, ctx+0x3b = 4, and ctx+0x3c = 1 if the symbol pointer's high dword != 0.
- Swapped-endian / PE fallbacks when the above fail: FUN_14000bc10 (byte-swapped COFF header with
  the same machine table and FUN_14000b920 bounds check) then FUN_14000ba40 (PE-style header).
  FUN_14000b920 validates via FUN_140001140(fileSize?, symtabPtr, sectionStart+headerSize,
  0x12 symbol size, section count, symbol count).
- Returns 0 on success (ctx filled), 1 for the 0x521c special case, 0xffffffff on reject.

Note: the 0x521c path in FUN_140003030 also stores a 16-bit field at ctx+0x53 and a value at
ctx+0x51 from the header and sets ctx+0x3b = 4.

## 6. Main load body - FUN_140006a00 @ 0x140006a00

Very large function; the sequence below is read directly from the decompilation.

1. ctx+0xa5 = param_2. Calls FUN_140001b20(ctx, NULL, NULL, param_4) (accept). If it returns 1
   (AR import member), seeks 0, reads 0x14 bytes into a local header and takes the machine word
   from it; otherwise it uses the section/symbol fields already filled by accept and seeks to
   ctx+0x10 (file base) + section-table start.
2. `setinf(0xc, 0)`; `get_ph()`; clears bit 5 (0x20) of the DOS header word pair
   e_cparhdr/e_minalloc (`uVar9 & 0xffffffdf`). This suppresses the DOS-header "MZ" heuristic bits
   in the idb's header copy.
3. Processor selection: `name = FUN_140004dd0(ctx, machine)`; if NULL the user is asked
   "HIDECANCEL\nAUTOHIDE REGISTRY\nThe input file is for untested platform. Continue?"
   (FUN_1400028b0 -> callui(0x1c)); an answer < 1 is fatal through FUN_140008190(0, msg).
   Otherwise `set_processor_type(name, 1)`; `setinf_flag(3, 4, 0)`; `setinf_flag(3, 2)`.
4. Machine switch (bitness and compiler): 0x8664 sets the 64-bit flag; 0x14c calls
   `set_compiler("\x06", 2, 0)`; 0x93/0xc1/0xc2 (MIPS) choose sub-format; 0x183/0x185 (Alpha),
   0x1d8 family (PPC), 0x1f2 (Xbox), 0x200 (IA64), 0x521c (ADSP) etc. Then a second switch picks
   the ABI string for `set_compiler(..., 4, abi)`: "n32"/"n64" (MIPS 0x140/0x142),
   "o32" (0x160-0x166), "wince" (0x1c0/0x1c2), "win8" (0x1c4), "aix" (0x1d8-0x1f7),
   "xbox" (0x1f2).
5. Reads the format-specific file header: `FUN_140008370(file, &machine, &ctx[0x113],
   endianByte)`; ctx+0x17d = flag returned.
6. `netnode_check(ctx+0x7d, ...)`. Section table: seek to the machine-specific header end, then
   for each of ctx+0x3d sections `FUN_14000a830(file, &machine, &vector[i], endianByte)` with the
   vector at ctx+0x55 (0x4c-byte elements, grown by qvector_reserve). Overflow guards produce the
   fatal "Section count is incorrect, maximum possible value is %u%s" (FUN_140008190).
7. `FUN_140008020(aux, file, &sections)` - debug-table reader (see below).
8. `netnode_check(ctx+0x75, "$ COFF secaddr", ...)`; callback object with vtable 0x14001a328
   passed to FUN_14000c5e0(obj, 1).
9. Symbol handling: if ctx+0x41 (symbol count) == 0 -> "Symbol table is stripped...\n", plus a
   special fallback for machine 0x1dd and the 0x1d8 family that reads a loader section.
   Else -> "Applying symbol table...\n"; `FUN_140005570(machine, flag)` decides if IDA's own
   symbol path applies (-> FUN_1400064f0), otherwise XCOFF (0x1e7 family) goes through
   FUN_14000ec80 and every other machine through FUN_14000f1e0 (see below).
10. `FUN_140003b80(ctx, header, ...)` - undefined/weak symbol fixup (creates the "UNDEF" segment
    when needed, see below).
11. Loader sections: any section with Characteristics & 0x1000 ("loader section") is read
    (qalloc of its raw size, qlseek to raw offset + base, lread) and parsed by
    FUN_1400130a0 (0x1e7 family) or FUN_140013700 (others) - the XCOFF import/export tables.
    A failed allocation is fatal: ".loader section (%zu bytes)" via FUN_1400081c0.
12. Cleanup: netnode_kill x3, create_filename_cmt(), FUN_140014160(.drectve text, len, flag),
    qfree; FUN_140001790(aux buffer) + free; if `getinf(0xb) & 1`, find_plugin("eh_parse", 1)
    and run_plugin(...).
13. If accept returned 1: `FUN_140007af0(ctx, &importHeader)` (the import-library member body).

Trap paths in this function: "File large as 4GB are not supported" (FUN_140008190, no return),
"Section count is incorrect, maximum possible value is %u%s" (FUN_140008190),
".loader section (%zu bytes)" (FUN_1400081c0), plus the interactive platform question above.

## 7. File-header reader - FUN_140008370 @ 0x140008370

Reads the machine-specific on-disk file header after a seek and copies it into ctx+0x113 as
ushorts, honoring the endian flag (param_4). Read sizes: 0x50 for Alpha 0x183/0x185; 0x38 for
MIPS 0x142/0x162 with the endian flag clear, or 0x140/0x160/0x163 with it set; 0x1c for 0x521c;
0x48 for 0x1d8/0x1dd/0x1df; 0x78 for the 0x1e7 family except 0x1ff; 0x1c otherwise. Each size is guarded by a check on
SizeOfOptionalHeader (ctx+0x51): e.g. > 0x4f for Alpha, > 0x37 for MIPS, > 0x1b for 0x521c,
> 0x47 for 0x1d8, > 0x77 for 0x1e7. Byte-swaps all fields when param_4 != 0 (MIPS BE, XCOFF).
Returns 1 on a successful read, 0 otherwise.

## 8. Section-header reader - FUN_14000a830 @ 0x14000a830

Reads one section header and expands it into the 0x4c-byte internal record. Read sizes: 0x40
(Alpha), 0x30 (MIPS 0xc2), 0x28 (generic / 0x521c), 0x48 (0x1e7 family). The internal record is a
widened copy of the standard 40-byte COFF section header (each dword field becomes 8 bytes):

```
+0x00  Name (8 bytes)
+0x10  VirtualSize                    (std +0x08)
+0x18  VirtualAddress                 (std +0x0c)
+0x20  SizeOfRawData                  (std +0x10)
+0x28  PointerToRawData               (std +0x14)
+0x30  PointerToRelocations           (std +0x18)
+0x38  PointerToLinenumbers           (std +0x1c)
+0x40  NumberOfRelocations            (std +0x20)
+0x44  NumberOfLinenumbers             (std +0x22)
+0x48  Characteristics                (std +0x24)
```
(Offsets +0x20/+0x28/+0x48 used as size/offset/flags by FUN_140008020 and FUN_140003b80; +0x10
used by FUN_14000a830's own 0x521c branch.) For 0x521c sections, Characteristics bits 0, 1 and 8
are additionally folded into the internal flag dword (0x20 / 0x40 / 0x20).

## 9. Debug-table reader - FUN_140008020 @ 0x140008020

Called with the aux object. For the 0x1dd/0x1d8-family machines it walks the section vector; for
a section with Characteristics & 0x2000 (the COFF debug-section flag) and PointerToRawData != 0:
seeks to PointerToRawData + file base, checks against the file size, reserves SizeOfRawData+1
bytes via FUN_14000b530 into aux+0x20, reads the data, NUL-terminates it and stores the pointer in
aux[4]/count aux[5]. A size that does not fit is fatal:
"Debug table is incorrect, maximum possible value is %u%s" (FUN_140008190).

## 10. Symbol table processors

### Generic COFF - FUN_14000f1e0 @ 0x14000f1e0
Walks the 0x18-byte internal symbol records (count at aux+0x40, array aux+0x38; aux-count byte at
record+0x17, type word at +0x14, class byte at +0x16, section at +0x10, value at +8, name at 0).
- First pass collects demangled-name statistics (demangle_name at 0x140016e?? via import;
  counts '.'-prefixed names, C++-style names, etc.) to pick a compiler id later
  (set_compiler with 1/6/2 codes when the heuristics disagree).
- Handles "$CODE1"/"$CODE2" special symbols with FUN_1400081f0(0x57, ea, ...).
- Main pass switches on StorageClass:
  - 3 (STATIC): netnode_supset(aux+... , tag ...) - records the symbol EA; type derived bits
    (type >> 4 & 3) select weak/external handling; calls FUN_14000e9a0 for section symbols;
    normal symbols go through set_name(ea, name, 0x5c00).
  - 6 (LABEL): same naming; "$CODE" names skipped.
  - 10/100/0x65/0x66 (FILE/...) and 0x67: FUN_1400052b0 fetches the corresponding aux record;
    for 0x67 (file records) it reads the filename and sets it via FUN_1400038c0.
  - 0x68/0x6b/0x69/0x6f: function/token classes -> FUN_14000e7f0 / FUN_14000e670 with
    booleans (param_5 selects the TOKEN_%s path).
  - "@comp.id" symbol sets a compiler id through set_compiler.
  - A corrupt table (aux count overflowing) prints "Corrupt COFF symbol table: too many aux
    records for COFF symbol #%d." and returns.

### XCOFF - FUN_14000ec80 @ 0x14000ec80
Same record walk for the 0x1e7 family, with XCOFF storage classes; sets a default compiler
(`local_870._0_1_ = 6; set_compiler(&local_870, 2)`) and the getinf(0x26) flag before processing.
Symbol classes 2/3/6/10/100/0x65/0x66/0x67/0x68/0x6b/0x69/0x6f are handled analogously; the
function/token entries go through FUN_14000e670 (vs FUN_14000e7f0 in the generic path).

### Name/value helpers
- FUN_140005330 @ 0x140005330: copies the name of symbol index into a 0x400 buffer; if the
  record's first dword is 0 the name is a string-table offset (record+4) and is copied from
  file base + offset (bounds-checked against aux+0x10).
- FUN_1400052b0 @ 0x1400052b0: fetches aux record `index + 1 + auxOrdinal` for a symbol (bounds
  checked against aux+0x40), returning the 0x18-byte record fields; returns 1 on success.

## 11. Machine tables and processor mapping

- FUN_140004dd0 @ 0x140004dd0 maps the COFF machine word to an IDA processor name, with
  sub-format refinements from ctx+0x18: 0x14c->"metapc", 0x8664->"metapc", 0xaa64->"arm",
  0xa641->"arm", 0x1c4->"arm:armv7", 0x1c0/0x1c2->"arm", 0x1d8/0x1dd/0x1df/0x1e7/0x1ef/0x1f0/
  0x1f1/0x1f7->"ppc", 0x1f2->"ppc:vmx128", 0x200->"ia64l", 0x93/0xc1/0xc2->TMS320/ARM/MSP430
  variants by ctx+0x18, 0x183/0x184/0x185->"alphal", 0x500->"sh4b", 0x1a6/0x550->"sh4",
  0x140/0x163->"mipsb", 0x142/0x162/0x166->"mipsl", 0x160->"i960l" or "mipsb" depending on
  ctx+0x17e, 0x161->"i960l", 0x8300->"h8300", 0x8301->"h8300a", 0x8302->"h8s300a", 0x8500->"h8500",
  0x8180->"z180", 0x8380->"z380", 0x8000->"z8", 0x8c25->"tms320c2", 0x8c50->"tms320c5",
  0xebc->"ebc", 0x521c->"ad2106x", 0x14d->"860xp", 0x150->"68040", 0x1a2->"sh3".
  Unknown machines return NULL (triggers the platform question in the load path).
- FUN_140004500 @ 0x140004500 walks the same 0x71-entry machine table and returns the
  human-readable COFF format name for (machine, variant index, arch byte, want-unknown-flag);
  used for the "COFF (%s)" / "AR import header (%s)" messages.
- FUN_140005570 @ 0x140005570: predicate "IDA handles this symbol table itself"; true always for
  Alpha 0x183/0x185, otherwise for the MIPS set (0x140..0x142/0x160..0x163) depending on the
  endian flag.
- FUN_140005610 @ 0x140005610: predicate "standard COFF machine" (0x14c, 0x8664, 0xaa64, 0xa641,
  0x1f0-0x1f2, 0x1a2-0x1c4 subset, 0x200, 0x266/0x366/0x466, ...). Gates .drectve parsing and
  swapped-header acceptance.

## 12. Undefined-symbol fixup - FUN_140003b80 @ 0x140003b80

Runs once per load (guarded by `getinf(9)`). Walks the symbol netnode (ctx+0x6d, tag 0x41),
collects undefined symbols into a tree keyed by EA, and when any exist:
prints "Total %zu undefined symbols found...\n", reserves space with FUN_140002970 and creates an
"UNDEF" segment via add_segm_ex (fatal on failure: FUN_140008190(0, msg)),
then for each undefined symbol sets its name (netnode_qsupstr tag 0x53, set_name 0x1800),
marks weak names, writes the value dword/qword, and creates instruction/data items
(create_insn for type 1, create_data 0x30000000/8 or 0x20000000/width otherwise). A space
overflow is fatal: "error during undef symbol processsing" after
FUN_140002690("out of space for undefined symbols", ...).

## 13. XCOFF .loader section parsers

- FUN_1400130a0 @ 0x1400130a0 (32-bit XCOFF): requires the loader section >= 0x38 bytes, else
  warns "Bad XCOFF .loader section". Byte-swaps the header (big-endian). Version word < 3 gates the
  rest. Validates that the symbol table (count at header[1], 0x18-byte entries), the string table
  (header[5]), and the relocation table (count at header[2], 0x10-byte entries at header[0xc])
  are inside the section; failure is fatal: "Corrupted file" (FUN_140008190).
  Maps the .text/.data/.bss segment bases into netnode ctx[4] (netnode_supset indices 0/1/2),
  walks the loader symbols: each 0x18-byte entry has name offset, flag word, and value; symbols
  are resolved via vtable[3] (FUN_14000af40) and registered with FUN_14000d5c0; exported symbols
  get the "EXPORTED SYMBOL" comment (FUN_140001e40), entry points are added with add_entry;
  bit 0x40 entries take the vtable[1] path (FUN_140001ec0). Then the relocation entries are
  applied with FUN_140001fb0. Bad symbol offsets warn "Bad XCOFF .loader symbol".
- FUN_140013700 @ 0x140013700: the 64-bit variant (0x1e7 family). Requires >= 0x20 bytes,
  version < 2, swaps a 0x20-byte header, bounds-checks symbol (24-byte stride) and relocation
  tables with the same "Corrupted file" fatal path, and does the same .text/.data/.bss mapping.

## 14. Traps (fatal paths)

```
FUN_140008190 @ 0x140008190  -> vloader_failure(msg, va_list) then int3 (never returns)
FUN_1400081c0 @ 0x1400081c0  -> prints msg then int3 (never returns)
"File large as 4GB are not supported"                       FUN_140008190 (load)
"Section count is incorrect, maximum possible value is %u%s" FUN_140008190 (load)
"Debug table is incorrect, maximum possible value is %u%s"   FUN_140008190 (debug reader)
".loader section (%zu bytes)"                               FUN_1400081c0 (loader section alloc)
"Corrupted file"                                            FUN_140008190 (XCOFF loader section)
"error during undef symbol processsing"                     FUN_140008190 (undefined symbols)
platform question via FUN_1400028b0 -> callui(0x1c); answer < 1 -> FUN_140008190
non-fatal warnings: "Bad XCOFF .loader section", "Bad XCOFF .loader symbol",
"Corrupt COFF symbol table: too many aux records for COFF symbol #%d.",
"Symbol table is stripped...", "Applying symbol table...", "Total %zu undefined symbols found..."
```

## 15. Confidence and limitations

- Descriptor qwords, vtable entries, function boundaries and all offsets above are read from the
  decompilation of this exact DLL in the private project; no PDB exists for coff.dll, so function
  and field names are descriptive labels, not original names.
- The COFF structural constants (0x28-byte section header, 0x12-byte standard symbol, 0x14-byte
  import header, 0x18-byte internal symbol record) are inferred from the size arithmetic in the
  code; the standard-format interpretation is consistent but not asserted from an external spec.
- The second anonymous-object header variant (ClassID DAT_1400185a0, COFF header at +0x20) is
  documented by observed offsets; its producing tool/container is not identified.
- The AR/import member body FUN_140007af0 and the debug-directive consumer FUN_140014160 were
  reached but not deep-dived (they are outside the plain-COFF core chain).
- Functions FUN_14000e9a0, FUN_14000e7f0, FUN_14000e670, FUN_14000d5c0, FUN_140001fb0 and
  FUN_140001140 are referenced as callees but were not decompiled here; claims about them are
  limited to what their call sites show.
