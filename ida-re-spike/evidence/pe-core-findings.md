# pe.dll - LOAD body and core chain (LDSC, accept, header parse, section mapping, imports/exports, relocs, TLS, load config, .NET)

Worker: pe-core. Input: `C:\Program Files\IDA Professional 9.3\loaders\pe.dll` (190,976 bytes,
PE32+ x86-64, image base 0x140000000, one export: `LDSC` at 0x14002e000).
Method: ONE import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\pe-core`,
project `PeWork`) with `-noanalysis` (8 GB heap), one analysis pass, then selected-function
decompilation with `DecompileSelected.java`, `DumpQwords.java` for data tables, and a local
`FindStringXrefs.java` for string references. Decompiled text is in
`C:\Users\palaa\code\zerg-work\pe-core\decomp\`. Nothing outside this worker's workspace and this
evidence file was touched.
Addresses are virtual addresses (image base included). Function names are Ghidra defaults (no PDB
for pe.dll); structure offsets are exact, field names are my labels based on observed use.

## 1. LDSC descriptor @ 0x14002e000

Independently dumped with DumpQwords (24 qwords):

```
[ 0] 0x0000000100000384    version 0x384 (900), flags 1
[ 1] 0x0000000140001be0    FUN_140001be0   <- ACCEPT callback
[ 2] 0x0000000140001000    FUN_140001000   <- LOAD callback
[ 3] 0
[ 4] 0x0000000140001fe0    FUN_140001fe0   <- third callback (move/rebuild path, see 19)
[ 5] 0
[ 6] 0xffffffffffffffff    mutable: netnode "$ PE header" (DAT_14002e030)
[ 7] 0xffffffffffffffff    mutable: netnode "$ cli"        (DAT_14002e038)
[ 8] 0x0000000000008000    maximum image size hint
[ 9..15] 0
[16] 0x00002b992ddfa232    default __security_cookie value (used as DAT_14002e080)
[17..23] 0
```

This confirms F336 and adds meaning: slots [6]/[7] are -1 sentinels that the load body fills with
netnode ids via `netnode_check(&DAT_14002e030,"$ PE header",0,1)` /
`netnode_check(&DAT_14002e038,"$ cli")`; slot [16] is the stack-cookie seed
(`local_48 = DAT_14002e080 ^ frame`) used by every function with a cookie.

The loader's own state globals sit right after the descriptor: DAT_14002e1e0 (epoc),
DAT_14002e1e1 (wince/CE), DAT_14002e1e2 (epoc/euser), DAT_14002e1e3 (loader-flag bit 9),
DAT_14002e1e4, DAT_14002e1e8 (current image base), DAT_14002e1f0 (loader flags word),
DAT_14002e1f2 (.NET format), DAT_14002e1f8 (CLI object), DAT_14002e200 (file handle for CLI),
DAT_14002e208, DAT_14002e610/614/620/628 (.NET CLR metadata globals).

## 2. Loader context object (ctx) - layout proven across the chain

`FUN_140001000` receives the context as param_1 (ctx). `FUN_140006100` constructs it,
`FUN_140006530` destroys it. Offsets are bytes from ctx:

```
+0x000  vtable             PTR_FUN_140023918 during load; reset to base PTR_FUN_1400238e0
                           by the destructor (same base vtable the ACCEPT mini-context uses)
+0x008  section record vector base   } entries are 0x20 bytes:
+0x010  section record count         }   +0x00 VA start
+0x018  section record capacity      }   +0x08 VA end (virtual size aligned)
                                    }   +0x10 raw file offset (dword) + flags
                                    }   +0x18 virtual size (aligned)
+0x020  DOS header copy (0x1c bytes read; for TE the 0x28-byte TE header)
+0x026  (TE) StrippedSize (word)
+0x030  (TE) ImageBase low dword
+0x048  normalized NT headers copy, 0xf8 bytes, PE32-shaped (see below)
+0x140  raw NT headers read buffer (0x108 bytes, from e_lfanew)
+0x248  ImageBase (qword)
+0x250  e_lfanew
+0x254  "UniLink" flag byte (set by FUN_140011590)
+0x258  ph object pointer (get_ph())
+0x260  address-space helper (get_eah()): +0x10 alignment mask, +0x18 address width
       (8 = 64-bit) used as `(x & mask)` and `+0x18 == 8` throughout
+0x268  section VA vector base / +0x270 count / +0x278 capacity (FUN_140013b80)
+0x280  import object (vtable PTR_FUN_1400238f0; fields see section 9)
+0x2f8  import IAT start / +0x300 IAT end (FUN_14000f7d0)
+0x328  delay-import object (same class)
+0x3a0  delay IAT start / +0x3a8 delay IAT end
+0x3ce  byte (init 1)   +0x3d0 byte/word   +0x3d2 byte (set by section wrapper)
```

### NT headers copy at ctx+0x48 (offset = 0x48 + NT-relative offset)

`FUN_14000ee80` copies the raw NT headers into ctx+0x48 and normalizes them to the PE32 layout:
for PE32+ the four 64-bit stack/heap fields are collapsed to their low dwords at ctx+0xa8..0xb7,
so the 16 data-directory entries fit in ctx+0xc0..0x13f and the whole block is exactly the 0xf8
bytes stored in netnode "$ PE header" (tag 0, `netnode_set(DAT_14002e030,local_520,0xf8)`).

```
+0x04c Machine          +0x04e NumberOfSections    +0x050 TimeDateStamp
+0x054 PointerToSymbolTable                        +0x058 NumberOfSymbols
+0x05c SizeOfOptionalHeader                        +0x05e Characteristics
+0x060 OptionalHeader.Magic (0x10b/0x20b/0x107)
+0x070 AddressOfEntryPoint                         +0x074 BaseOfCode
+0x078 ImageBase (8 bytes as stored)                +0x07c ImageBase low dword (PE32)
+0x080 SectionAlignment                            +0x084 FileAlignment
+0x098 SizeOfImage                                 +0x09c SizeOfHeaders
+0x0a4 Subsystem
+0xa8..0xb7 compacted StackReserve/StackCommit/HeapReserve/HeapCommit (low dwords)
+0xc0 DataDirectory[0]  export     +0xc8 [1]  import      +0xd0 [2]  resource
+0xd8 [3]  exception             +0xe0 [4]  security      +0xe8 [5]  base reloc
+0xf0 [6]  debug                 +0xf8 [7]  architecture  +0x100 [8] global ptr
+0x108 [9]  TLS                  +0x110 [10] load config   +0x118 [11] bound import
+0x120 [12] IAT                  +0x128 [13] delay import  +0x130 [14] COM descriptor
+0x138 [15] reserved
```
(Each entry is a VA dword followed by a size dword. Cross-checks: import walker reads ctx+0xc8,
export walker ctx+0xc0, reloc engine ctx+0xe8/0xec, TLS ctx+0x108, load config ctx+0x110/0x114,
delay import ctx+0x128, IAT ctx+0x120, .NET ctx+0x130.)

### netnode "$ PE header" (DAT_14002e030) usage observed

```
tag 0x00  0xf8-byte normalized NT header            (FUN_140001000, FUN_140001fe0)
tag 0x41  per-section values indexed by ordinal     (FUN_140013b80; iterated by FUN_14000df80)
tag 0x72  base-relocation directory blob            (FUN_140001000 stores, FUN_1400072f0 and
                                                    FUN_140008520 read)
idx -1    debug directory VA                        (FUN_14000dc70)
idx -2    ImageBase                                 (FUN_140001000, FUN_140001fe0)
idx -3    e_lfanew                                  (FUN_140001000)
idx -4    loader flags word                         (FUN_140001000; on reload only bit 1 kept)
idx -7/-8 overlay VA / size                         (FUN_14000e6d0; -7 read in FUN_14000e980)
idx -9    path string printed as "%s File Name : %s" (FUN_14000dc70)
```
netnode "$ cli" (DAT_14002e038) holds the .NET method metadata consumed by FUN_140010dd0.

## 3. LOAD entry - FUN_140001000 @ 0x140001000

Signature `void FUN_140001000(int *file, ulonglong loaderFlags, char *format, ...)`. Phases:

1. `setinf(0xc,0)`. Saves loader state: DAT_14002e1e3 = bit 9 of loaderFlags,
   DAT_14002e1f0 = (ushort)loaderFlags, DAT_14002e1f2 = (strcmp(format,"Microsoft.Net assembly")==0).
2. `FUN_140006100(local_568)` - context constructor. `FUN_140011590(ctx,file,0,flags)` - header
   reader (section 4). Failure -> fatal
   "Failed to read the PE header, is the input file correct?" via FUN_14000eb90 (or int3 when a
   debugger is present).
3. `netnode_check(&DAT_14002e030,"$ PE header",0,1)`; stores the 0xf8-byte header (tag 0),
   e_lfanew (idx -3), loader flags (idx -4).
4. `read_config("pe.cfg",1,&PTR_s_PE_LOAD_ALL_SECTIONS_140023798)` - PE loader options.
5. `FUN_140011ee0(get_ph(), &NT, flags, ...)` - processor/compiler/bitness selection
   (section 7). Unknown processor -> interactive question
   "HIDECANCEL\nThe input file is compiled for an unknown processor (%#x)\nDo you want to
   continue with the current processor?" (FUN_140008460 -> callui_ex 0x1c); refusal is fatal.
6. Image base: if not "load all" mode, DAT_14002e1e8 = ImageBase from header (or getinf(0x5d) when
   a debugger is running). If loader flags bit 3 set and no headers present, asks
   "Please specify the new image base" (FUN_1400083a0); a changed base with no relocation
   entries warns "AUTOHIDE REGISTRY\nThe entered imagebase value is different from the one
   specified in the PE header.\nThis PE file does not have any relocation entries, so likely
   some pointers will be wrong." Else the base comes from netnode idx -2. Stored back at idx -2,
   `setinf(0x5d,base)`.
7. Reads the COFF string table: if PointerToSymbolTable/NumberOfSymbols (ctx+0x54/0x58) is
   non-zero, `FUN_1400117f0(&buf, file, symtabOffset + count*0x12, 0)` (section 12).
8. `FUN_14000e980(ctx,file,0,&symtabBuf)` - section mapping wrapper (section 5).
9. `FUN_140012280(ctx,file,sectionVA,&obj)` - entry-point creation (section 7).
10. Relocation source: if relocation directory present and not (Characteristics & 1) and not a
    debugger session: maps VA, checks the file is big enough ("AUTOHIDE REGISTRY\nThe relocation
    file seems to be truncated"), qalloc + lread the whole directory and
    `netnode_setblob(DAT_14002e030,...)` (tag 0x72).
11. `FUN_14000df80(ctx,file,...)` - exports (section 10).
12. If import directory: `FUN_14000f7d0(&importObj)` then `FUN_140010620(ctx,file,&importObj)`
    - imports (section 9).
13. If delay-import directory: `FUN_14000f880(ctx,file,&delayObj)` then
    `FUN_14000e460(ctx,file,getinf_flag(0x2d,0x10))`.
14. TLS: if TLS directory present and file "is ok": unless IDA_NOTLS is set, asks
    "HIDECANCEL\nDo you want to process the TLS entries?" in manual mode, then
    `FUN_140005ad0` (PE32+) or `FUN_1400056a0` (PE32) (section 11).
15. `FUN_14000ee00(0x5d, 0x45485f5041525345, 0, 0)`: callback dispatch with the 8-byte constant
    "ESRAP_HE" little-endian = reversed ASCII "EH_PARSE"; the returned object's [4] is set to the
    image base and its vtable+0x28 is called with (ctx,file) - hands the parse to the eh_parse
    extension if present.
16. Relocations: unless IDA_NORELOC is set or debugging: computes delta and calls
    `FUN_1400072f0(&NT, eah, imageBase, delta, 2, 0, -1)` (section 13); failure warns
    "AUTOHIDE REGISTRY\nSome relocations are not applied".
17. `FUN_140009230(eah, imageBase(TE-adjusted), &NT)` when the section-table end is <=
    AddressOfEntryPoint - annotates the header bytes as IMAGE_DOS_HEADER / IMAGE_NT_HEADERS /
    IMAGE_SECTION_HEADER structures (section 6). `FUN_14000e210` already filled unmapped gaps.
18. Load config: if ctx+0x110/0x114 non-zero and file ok: for PE32+ reads 0x140 bytes and calls
    FUN_140002220; for PE32 reads 0xc0 bytes and calls FUN_140003ba0 (section 14).
19. Second import pass `FUN_140010620(ctx,file,&obj2)` with object vtable PTR_FUN_1400259c0
    (import-time module registration), then the export re-scan object PTR_FUN_140025a00:
    `FUN_14000fab0`, `FUN_14000f150` (IAT/.idata segment repair; warns
    "The imports segment seems to be destroyed..."), destructors and `FUN_14000dc70`
    (debug directory + sidecar, section 17).
20. .NET branch (format == "Microsoft.Net assembly"): DAT_14002e1f8 = CLI object,
    reads the 0x48-byte IMAGE_COR20_HEADER, "Bad .NET header.", loads the metadata blob
    ("Failed to load .NET metadata", ".NET metadata" fatal on allocation failure), adds the
    UTF-8/UTF-16LE encodings, `FUN_1400183d0(metadata,size,...)` ("Corrupted .NET metadata"
    fatal), `FUN_140010dd0(file,&cor20)` (section 15).
21. Signature planning: if UniLink flag, plan "ulink"/"ulink64" (bit 4 of inf flags chooses 64).
    If machine in {0x14c..0x14e, 0x8664} and not TE and Subsystem == 1 and imports exist, scans
    the imported module names for "ntdll.dll" and plans "ms32wdk"/"ms64wdk".
22. If inf flag 0xb bit 1: `find_plugin("eh_parse",1)` + `run_plugin(...)`.
23. Cleanup: frees the string table buffer, `FUN_140006530(ctx)` context destructor.

## 4. PE header parsing

### FUN_140011590 @ 0x140011590 (header reader)
- Clears ctx+0x254, seeks 0, reads 0x1c bytes to ctx+0x20.
- If the first word is not "PE" (0x4550):
  - `VZ` (0x5a56): EFI TE ("Terse Executable") image. Seeks 0, reads 0x28 bytes to ctx+0x20,
    zeroes ctx+0x4c..0x13f, then synthesizes an NT header out of the TE header:
    ctx+0x48 = TE Signature, ctx+0x4c = TE Machine, ctx+0x4e = TE NumberOfSections,
    ctx+0x60 = 0x20b for machines {0x8664, 0x200, 0xaa64} else 0x10b (optional magic),
    ctx+0x70 = TE AddressOfEntryPoint, ctx+0x74 = TE BaseOfCode, ctx+0x78 = TE ImageBase,
    ctx+0x9c = (BaseOfCode - StrippedSize) + 0x28 (SizeOfHeaders),
    ctx+0xa4 = TE Subsystem, ctx+0x80/0x84 = 1 (alignments),
    ctx+0xe8 = DataDirectory[0] (BaseRelocationTable), ctx+0xf0 = DataDirectory[1] (Debug),
    ctx+0x248 = ImageBase, ctx+0x250 = 0. Returns success.
  - `MZ`/`ZM`: reads 8 bytes at 0x1c, compares with "UniLink" and sets ctx+0x254; seeks 0x3c,
    reads e_lfanew; falls into the common path.
- `FUN_140011490(ctx,file,e_lfanew,flags,0)`.

### FUN_140011490 @ 0x140011490 (NT header locator)
- ctx+0x250 = e_lfanew; seek; zero ctx+0x140..0x247; seek again; read 0x108 bytes to ctx+0x140.
- Accepts read lengths 0x5d..0x108. Signature dword at ctx+0x140 must be 0x4550 ("PE\0\0"),
  0x455042 ("BPE") or 0x4c50 ("PL") - three accepted PE signatures.
- `FUN_14000ee80(ctx+0x48, ctx+0x140, flags, param5)` normalizes the header. On success
  ctx+0x248 = ImageBase (qword for 0x20b, dword at +0x7c otherwise).

### FUN_14000ee80 @ 0x14000ee80 (header normalizer/validator)
- param_1 = ctx+0x48, param_2 = raw NT buffer (ctx+0x140), param_3 = flags, param_4 = byte.
- If optional magic is 0x20b: copies the NT header qwords, collapsing the four 64-bit
  stack/heap fields into low dwords (see section 2), then continues via the common tail.
- Non-standard magic: warning "The input file has non-standard magic number (%x)" unless
  silent; returns 0.
- Alignment validation (skipped for Subsystem 10/11/12/13): SectionAlignment/FileAlignment
  must be powers of two and FileAlignment <= SectionAlignment, else
  "Invalid file: bad alignment value specified (section alignment: %08X, file alignment: %08X)".
- "Invalid file: bad ImageSize value %x" when SizeOfImage > 0x77000000 or < SizeOfHeaders.
- NumberOfRvaAndSizes > 0x10 is zeroed; when the data directories overlap the section table,
  "Warning: image directories are covered by the section table, some entries will be ignored"
  and the overlapping entries are zeroed.

## 5. Section mapping

### FUN_14000e980 @ 0x14000e980 (section wrapper)
Builds a section-mapper object on the stack (`local_e8`, vtable 0x1400240c8) holding {file,
ctx, NT headers, DOS header, COFF string table, ImageBase, file size, flags}. Calls
`FUN_140010930(ctx, file, e_lfanew + 0x18 + SizeOfOptionalHeader, NumberOfSections, &obj)`
(TE: e_lfanew + 0x28). Afterwards optionally creates the HEADER segment
(`FUN_14000e460`) and the overlay (`FUN_14000e6d0`) and finalizes (`FUN_14000e210`).

### FUN_140010930 @ 0x140010930 (section table reader + mapping records)
- Seeks to the section table, validates NumberOfSections against the file size; on mismatch the
  prompt "AUTOHIDE SESSION\nHIDECANCEL\n%s %I64u is incorrect, maximum possible value is %I64u%s"
  ("Number of sections") can abort through FUN_14000eb90.
- Reads 0x28-byte section headers and detects "file is already an image": all sections with
  VirtualAddress == PointerToRawData and SizeOfRawData >= VirtualSize.
- For each section fills a 0x20-byte record in ctx+8 (section 2) and calls the object
  vtable[0] per section. Alignment from ctx+0x80 (SectionAlignment) / ctx+0x84 (FileAlignment);
  for Subsystem 10/11/12/13 or TE alignment is 1.
- TE: stores raw offset as `(PointerToRawData - StrippedSize) + 0x28` and SizeOfImage
  (max VA+size) into ctx+0x98.
- If the file is image-like or has no sections, a synthetic record for the headers is inserted
  at the front of the vector: {VA 0, end = SizeOfHeaders aligned, raw 0, virtual size = file size}.

### section object vtable @ 0x1400240c8: [0] FUN_140013b80  [1] FUN_14000dbd0  [2] FUN_1400069c0
### FUN_14000dbd0 @ 0x14000dbd0 (pre-pass: map headers/file)
Maps the file at ImageBase: `file2base(file, 0, imageBase, imageBase+min(SizeOfImage aligned, file
size))`; for TE maps [ImageBase-0x28+StrippedSize, +SizeOfHeaders). Sets obj+0x95 = "headers
mapped".

### FUN_140013b80 @ 0x140013b80 (per-section mapper)
- Maintains ctx+0x90 section ordinal; stores the raw section header in netnode "$ PE header"
  (tag 0x53) and the section VA (tag 0x41, index = ordinal).
- Warns "AUTOHIDE REGISTRY\nThe input file has unaligned section pointers.\nUsually it means that
  it has been modified to hide its contents." when the raw offset is unaligned.
- Section name resolution: names starting with '/' are COFF long names (decimal offset into the
  string table at the end of the symbol table).
- VA = ImageBase + VirtualAddress (aligned by eah mask); end = VA + align(max(VirtualSize,
  SizeOfRawData), SectionAlignment); overflow -> "AUTOHIDE SESSION\n%a..%a: virtual size
  overflow, skipping segment"; existing segment at the same start ->
  "%a: a segment already starts here, skipping the new one".
- Segment type from Characteristics bits 0x14..: maps to alignment codes (default 3; 9, 0xd,
  0xb, 4, 0xc, 0xe, 6 for the known type codes), class ".text"-like (DAT_140023d00) for
  MEM_EXECUTE/CNT_CODE, data class (DAT_140023df8) for CNT_INITIALIZED_DATA, (DAT_1400242ec)
  for CNT_UNINITIALIZED_DATA; .data/_DATA forced to data. Access flags from MEM_EXECUTE(1),
  MEM_WRITE(2), MEM_READ(4).
- `add_segm_ex(&start, name, class, flags)`; keeps a 0x40-byte section record vector at ctx+0x78.
- Reads the section raw data with file2base; truncation warns
  "AUTOHIDE SESSION\nTruncated section '%s' at file offsets 0x%X..0x%X\nWill read 0x%a bytes";
  invalid size is fatal "Bad input file: invalid section size 0x%X at file offset 0x%X".
- After the first section (if obj+0x95) creates the HEADER segment via FUN_14000e460.
- ARM (machine 0x1c4): `FUN_14000ee00(0x57, VA, 1, 8)`.
- "Too many sections, future segment addition messages will not be displayed...".
- .E32_UID section name sets the epoc flag.

### FUN_14000e460 @ 0x14000e460 (HEADER segment)
- Size = SizeOfHeaders (or SizeOfImage when there are no sections), clamped to file size;
  non-TE rounds up to 0x1000. Start = ImageBase (TE: ImageBase-0x28+StrippedSize).
- `file2base(file,0,start,end & mask)`; builds add_segm_ex parameters: selector
  allocate_selector(0), flags 0x204|0x40, bitness byte = (magic==0x20b)+1;
  `add_segm_ex(&range,"HEADER",class,0x21)`.
- Non-TE: `set_name(ImageBase,"__ImageBase",0x101)`.
- Sets/clears segment flag bit 2 (0x2c word) according to the parameter and update_segm.
- ctx+0x3d0 = 1.

### FUN_14000e210 @ 0x14000e210 (gap filler)
Builds the range [ImageBase, ImageBase+SizeOfImage) (TE: SizeOfHeaders from TE start), subtracts
every existing segment range, and creates a segment for each remaining hole
(`add_segm_ex(...,6+bitness flags)`), i.e. guarantees the whole image address space is covered.

### FUN_14000e6d0 @ 0x14000e6d0 (overlay)
If the file has data past the mapped sections: asks
"BUTTON YES ~Y~es\nBUTTON NO* ~N~o\nBUTTON CANCEL NONE\nDo you want to load overlay data?\n\n
<Overlay VA:$::18::>\n <Overlay size:N::18::>" (FUN_140008420). Stores overlay VA at netnode
idx -7 and size at idx -8, adds an "OVERLAY" segment and maps it with file2base.

## 6. Processor / compiler / bitness - FUN_140011ee0 @ 0x140011ee0

- Clears bit 5 of ph+8 (header flags).
- Characteristics & 0x2000 (DLL) -> `setinf(3, getinf(3)|8)`.
- `set_processor_type(FUN_14000d250(machine),1)`; unknown machine returns 0 (platform
  question in the caller).
- Machine switch sets bitness and compiler/ABI: 0x14c/0x14d/0x14e (x86), 0x8664/0xaa64 (64-bit),
  MIPS (0x162/0x163/0x166/0x169), 0x168, 0x184, 0x1c0/0x1c2/0x1c4 (wince/win8 + ARM
  notifications via FUN_14000ee00(9,"ARMv7"...)), 0x1f0/0x1f1 (ppc), 0x1f2 (xbox), 0x266/0x366/
  0x466, 0xa00 (epoc). DAT_14002e1e0 = (Subsystem == 7) for x86/64.
- 64-bit -> `setinf_flag(3,4,1)`, else `setinf_flag(3,4,0)` + `setinf_flag(3,2,1)`.
- ABI string applied with `set_compiler(&hdr,4,abi)`.

## 7. Entry point - FUN_140012280 @ 0x140012280

- `set_default_dataseg(param_3)` (or a notification via FUN_14000ee00(0x4e,...)).
- Entry VA = (AddressOfEntryPoint + ImageBase) & mask. Calls FUN_14000ebc0 (creates the entry
  segment/address). For PE32+ IA64 (machine 0x200) follows the "start_ptr" indirection.
- Marks the entry segment (byte at seg+0xb8 = 2), clears loader-created bit, sets
  inf 0xe/0xf/0x10 (segment, start offset, start EA), splits a sreg range, and notifies
  FUN_14000ee00(0x57,...).

## 8. Imports

### FUN_140010620 @ 0x140010620 (descriptor walker; generic over an object vtable)
- Requires obj+0x0c? no: `param_1[0x19]` = the import directory VA (ctx+0xc8) non-zero.
- For each 0x14-byte IMAGE_IMPORT_DESCRIPTOR read through FUN_140014510:
  vtable[3] (+0x18) is called with OriginalFirstThunk, then the DLL name is read and vtable[0]
  is called with it, then FUN_140010350 walks the thunk array. Repeats at +0x14 until a
  descriptor with a zero name.
- Failure to read a descriptor: searches the section table for the RVA, validates against
  SizeOfHeaders (ctx+0x9c) and IAT range (ctx+0x120/0x124) before giving up.

### FUN_140014510 @ 0x140014510 (RVA reader)
Translates a VA to a file offset with the ctx+8 section records, clamps to SizeOfHeaders,
seeks and reads N bytes. Returns false on RVA outside the mapped sections.

### FUN_140010350 @ 0x140010350 (thunk walker)
- Thunk size 4 or 8 from the optional magic; for each entry: 0 terminates; high bit set ->
  ordinal import (value & ~highbit); otherwise name RVA: reads hint+name string, converts to
  UTF-8, and calls obj vtable[2] (+0x10) with (obj, thunk RVA, ordinal-or-name).
- Ends with vtable[1] (+8) called with the number of thunks.

### FUN_14000f7d0 @ 0x14000f7d0 (import object IAT setup)
If IAT directory (ctx+0x120/0x124) present: obj+0x78 = IAT start VA, obj+0x80 = end. Otherwise
locates the ".idata" segment and uses its range when it covers the import directory.

### FUN_14000f150 @ 0x14000f150 (.idata repair, only when loader flags & 0x20)
For both the import IAT range (ctx+0x2f8/0x300) and the delay range (ctx+0x3a0/0x3a8): checks
whether the entry point lies inside the range, splits/renames the segment ".idata", marks it
loader-created, or warns "AUTOHIDE REGISTRY\nThe imports segment seems to be destroyed. This MAY
mean that the file was packed or otherwise modified in order to make it more difficult to
analyze. If you want to see the imports segment in the original form, please reload it with the
'make imports section' checkbox cleared."

### import object vtable @ 0x1400238f0: [0] FUN_140014790  [1] FUN_140006930  [2] FUN_140013990
### [3] FUN_14000d940  [4] FUN_140013380  [5] FUN_14000d670
- FUN_140014790: RVA -> file seek (mapping like FUN_140014510).
- FUN_14000d940: descriptor-level setup: marks the IAT slots as pointer offsets; prints
  "\nImports from %s\n" or "\nDelayed imports from %s\n"; for delay imports calls
  FUN_14000c080 (delay-load thunk setup, using IAT dir ctx+0xe0 and descriptor number
  obj+0xa0). Special-cases "PSXDLL.DLL" (clears the PSX flag).
- FUN_140013990: per-module import callback: warns "AUTOHIDE REGISTRY\nSome imported modules
  will not be visible\nbecause the IAT is located outside of memory range of the input file."
  when the IAT address is not mapped; creates the module object (FUN_1400112f0(obj+0x60)),
  netnode_check, stores the module name (FUN_1400084b0), sets the base name, marks "euser"
  as epoc, records IAT VA at obj+0x88/0x90 and size at obj+0x98.

## 9. Exports

### FUN_14000df80 @ 0x14000df80 (export driver)
- Requires DataDirectory[0] VA (ctx+0xc0). Unless IDA_NOEXP: in manual mode asks
  "HIDECANCEL\nDo you want to process the export directory?"; prints
  "Reading exports directory...\n".
- Builds a tree of relocated addresses from the netnode reloc blob via FUN_140008520, then an
  export object (vtable 0x140025490) and calls FUN_14000fab0.
- When loader flags bit 2 (NEF_NAME-like) and the export netnode has entries, registers the
  module with `import_module(name,0,netnode,1)` where name is "win"/"win7"/"win/64"/"wince"/
  "epoc" chosen from subsystem/version/64-bit/epoc flags.
- Destroys the temporary netnode and frees the tree.

### FUN_14000fab0 @ 0x14000fab0 (export directory parser; generic over object vtable)
- Reads the 0x28-byte IMAGE_EXPORT_DIRECTORY: name, base ordinal, number of functions, number
  of names, address of functions, address of names, address of name ordinals.
- Bounds them against file size and image size ("Number of exported names" /
  "Number of exported addresses" prompts through FUN_140005f10).
- For each name: reads the ordinal table word and the name RVA, builds a name->ordinal tree.
- For each address: reads the RVA; if inside the export range reads the (forwarder) name and
  calls obj vtable[1] (+8) with (obj, address, ordinal, name).
Returns 0xfffffffe on a failed file check, -1 on read failure, 0 on success.

### export object vtable @ 0x140025490: [0] FUN_140012ed0  [1] FUN_140013070  [2] FUN_1400067c0
- FUN_140012ed0: stores the module name (obj+0x28, length obj+0x428, netnode obj+0x430).
- FUN_140013070: creates the exported entry: comment "Exported entry %3u. %s",
  set_import_name/set_import_ordinal on the module netnode, `add_entry(ordinal,EA,name,...)`,
  set_name + make_name_public/auto, forwarder via `set_entry_forwarder` and
  FUN_14000c860, clears segment loader bit.

### FUN_140008520 @ 0x140008520 (relocation-aware address tree)
Walks the reloc blob (netnode tag 0x72), for each block page RVA + entries builds a tree of
{target VA -> fixup type word}; used by the export pass to know which addresses are relocated.

## 10. Base relocations - FUN_1400072f0 @ 0x1400072f0

Signature `FUN_1400072f0(NT*, eah, newBase, delta, flags, rangeStart, rangeEnd)`.
- Requires DataDirectory[5] VA/size (ctx+0xe8/0xec); reads the reloc blob from netnode
  "$ PE header" tag 0x72 (stored in step 10 of the load body).
- flags bit 2 (2) prints "Applying fixups...\n".
- Iterates blocks {PageRVA, BlockSize} and 2-byte entries {type:4, offset:12}:
```
type 0  ABSOLUTE  ignored
type 1  HIGH      adds (delta>>16) to a word, creates a fixup
type 2  LOW       creates a fixup
type 3  HIGHLOW   dword += delta
type 4  HIGHADJ   reads the next word to build the full address, then adjusts
type 5  MIPS_JMPADDR / ARM_MOV32 / RISCV_HIGH20 (machine-specific encodings)
type 6  RESERVED  ignored
type 7  THUMB_MOV32 / MIPS_JMPADDR16-style word pair
type 8  (grouped with 7/9 for MIPS/ARM)
type 9  MIPS16 / IA64 (FUN_14000d4e0 for machine 0x200)
type 10 DIR64     qword += delta
```
- ARM (0x1c0/0x1c2/0x1c4) and 0x1f2 get their own MOV32 decoding; MIPS machines
  (0x162..0x169, 0x266, 0x366, 0x466) get branch/jump decoding; every write is bounds-checked
  against the block and the optional [rangeStart,rangeEnd) window.
- Corrupted block -> "Corrupted fixup table"; unknown type -> popup
  "AUTOHIDE REGISTRY\nUnknown fixup type %#x is ignored" (once) and log
  "%a: unknown fixup type %#x is ignored\n".
- If not flags bit 1, the patched blob is written back: `netnode_setblob(node,...,0x72)`.
- User cancellation via callui_ex(0x1b) returns 0 ("Some relocations are not applied" in the
  caller).

## 11. TLS

### FUN_140005ad0 @ 0x140005ad0 (PE32+, IMAGE_TLS_DIRECTORY64, 0x28 bytes)
### FUN_1400056a0 @ 0x1400056a0 (PE32, IMAGE_TLS_DIRECTORY32, 0x18 bytes)
- Reads the directory at the TLS VA and names the fields TlsStart, TlsEnd, TlsIndex,
  TlsCallbacks, TlsSizeOfZeroFill, TlsCharacteristics (+ TlsDirectory for the struct).
- Creates cross references at the pointer slots (TlsStart_ptr, TlsEnd_ptr, TlsIndex_ptr,
  TlsCallbacks_ptr).
- Creates netnode "$ tls" and stores start-1 and (end-start) (tag 0x41, index 0).
- Walks the callback array: each non-zero pointer gets `add_entry(cb,cb,"TlsCallback_%d",1)`
  and an offset; the terminating zero slot is converted to a zero data item
  (FUN_14000b870/FUN_14000b890).
- If the callback array is outside the loaded code:
  "AUTOHIDE REGISTRY\nThe input file contains non-empty TLS (Thread Local Storage) callback
  table.\nHowever, IDA could not find the TLS callback procedures in the loaded code.\n..."
  (FUN_140014820).

## 12. COFF symbol table string reader - FUN_1400117f0 @ 0x1400117f0

Seeks to symtabOffset + symbolCount*0x12 (end of the COFF symbol records), reads the 4-byte
string-table size, validates it against the remaining file size (prompt
"AUTOHIDE SESSION\nHIDECANCEL\n%s %I64u is incorrect, maximum possible value is %I64u%s",
"String table size"), allocates size+1, reads and NUL-terminates it. Optional byte-swap for
big-endian COFF. The buffer is freed in the load cleanup.

## 13. Load configuration

### FUN_140002220 @ 0x140002220 (PE32+, IMAGE_LOAD_CONFIG_DIRECTORY64)
### FUN_140003ba0 @ 0x140003ba0 (PE32, IMAGE_LOAD_CONFIG_DIRECTORY32)
- Validates the directory size (>= 0x60 / 0x40, or exactly when VA is 0) else
  "Warning: load configuration directory size (%u) is invalid; ignoring.\n".
- Annotates all known fields in order, guarded at each step by the directory size:
  Size/Characteristics, TimeDateStamp ("Time stamp: " via FUN_140011d50), Version,
  GlobalFlagsClear/Set, CriticalSectionDefaultTimeout, DeCommit*Threshold,
  LockPrefixTable, MaximumAllocationSize, VirtualMemoryThreshold, ProcessAffinityMask,
  ProcessHeapFlags, CSDVersion, Reserved1, EditList, SecurityCookie, SEHandlerTable/Count,
  GuardCFCheck/Dispatch pointers, GuardCFFunctionTable/Count, GuardFlags, CodeIntegrity,
  GuardAddressTakenIatEntryTable/Count, GuardLongJumpTargetTable/Count,
  DynamicValueRelocTable, CHPEMetadataPointer, GuardRFFailureRoutine (+FunctionPointer),
  DynamicValueRelocTableOffset/Section, Reserved2, GuardRFVerifyStackPointerFunctionPointer,
  HotPatchTableOffset, Reserved3, EnclaveConfigurationPointer, VolatileMetadataPointer,
  GuardEHContinuationTable/Count, GuardXFGCheck/Dispatch/TableDispatch pointers,
  CastGuardOsDeterminedFailureMode, GuardMemcpyFunctionPointer.
- Names the security cookie `__security_cookie` (ARM: `___security_cookie`),
  `_load_config_used`, `__safe_se_handler_table`, `__guard_fids_table`,
  `__guard_iat_table`, `__guard_longjmp_table`, `__guard_eh_cont_table` etc. (FUN_14000caf0).

## 14. Resources - what is provable

- DataDirectory[2] is stored at ctx+0xd0/0xd4 with the rest of the normalized header and is
  annotated in the HEADER segment by FUN_140009230 as "Resource Directory"
  (data-directory name table at 0x140024c30).
- The ".rsrc" section is special-cased in FUN_14000d840: it returns a permission based on
  loader flag bit 1 (`~((byte)DAT_14002e1f0 >> 1) & 1`), unlike .edata/.reloc/.debug which
  return 1; the section mapper uses this for the segment access flags.
- No resource-directory *parser* (no tree walking of IMAGE_RESOURCE_DIRECTORY) exists among the
  load-path functions reached here: the "ManifestResource" string at 0x1400296f0 is an entry in
  the .NET metadata table-schema name table (0x140028fd0: ManifestResource, NestedClass,
  EnclosingClass, GenericParam, MethodSpec, ...), not a PE resource type. Within my scope, the
  PE resource directory is therefore recorded and its section mapped, but its contents are not
  interpreted by the code I could reach.

## 15. .NET (CLI) path

- FUN_1400183d0 @ 0x1400183d0: metadata loader. If env PE_CLI_USE_CLR is set, CoInitialize +
  CoCreateInstance of the CLR metadata dispenser and OpenScopeOnMemory on two IIDs
  (0x1400237d8/0x1400237e8 and 0x1400237f8), storing interface pointers in DAT_14002e628 /
  DAT_14002e620; otherwise uses the built-in parser FUN_140018550.
- FUN_140010dd0 @ 0x140010dd0: walks the metadata token map (MetaData RVA/size from the COR20
  header at +0x30/+0x34) in 8-byte entries; for each MethodDef token (token & 0xff000000 ==
  0x06000000) reads the "$ cli" netnode (tag 0x1c) to recover the method name from the
  metadata string heap (FUN_1400119b0), sets a comment and `set_name(ea,name,0x1d00)` at
  token+image base.

## 16. Debug directory / sidecar - FUN_14000dc70 @ 0x14000dc70

If DataDirectory[6] (ctx+0xf0/0xf4) is present (>= 0x1c bytes): stores its VA in netnode
"$ PE header" idx -1, calls FUN_140008860(eah, debugVA+base, base, size, &NT) to parse the
IMAGE_DEBUG_DIRECTORY (CodeView/PDB entries), then reads the stored PDB path (netnode idx -9)
and prints "%s File Name : %s". If absent, may run a plugin (find_plugin/get_plugin_options
with names at 0x140025d60). Finally checks whether a file with the input's extension replaced
(DAT_140025d8c) exists and asks to load it (callui_ex 0x490), else runs another plugin
(0x140025d90) for PE32+/WDK-style inputs.

## 17. ACCEPT callback - FUN_140001be0 @ 0x140001be0

- Reads 0x1c bytes. Not "PE":
  - "VZ": reads the 0x28-byte TE header, formats
    "Terse executable for %s (PE)" / "Terse executable for unknown processor (%04X) (PE)"
    (FUN_1400124f0), returns 0x800b with the processor name in the output buffer
    (FUN_1400084b0), or 0x800b with an empty name when the machine is unknown.
  - "MZ"/"ZM": reads e_lfanew at 0x3c.
  - otherwise returns 0.
- Builds a local mini-context on the stack (vtable PTR_FUN_1400238e0) and calls the same
  FUN_140011490 parser. On success and first call (DAT_14002e614 != 1) formats
  "Portable executable for %s (PE)" / "Portable executable for unknown processor (%04X) (PE)",
  returns 0xc00b (0x800b | 0x4000) and increments DAT_14002e614. If the import directory
  (mini-ctx+0xc8) is non-zero, maps it via FUN_140010930 and, if the 0x48-byte CLI header at
  that RVA starts with cb == 0x48, reports "Microsoft.Net assembly" and returns 0x8011.
- Frees its section table vector.

## 18. Third LDSC callback - FUN_140001fe0 @ 0x140001fe0

"Move/rebuild" path: for .NET returns 0. If a target base (param_1 != -1) or a non-zero third
argument is given, calls `gen_fix_fixups(param_1,param_2,param_3)` and returns 1. Otherwise
re-reads the stored 0xf8-byte header from netnode "$ PE header", gets eah, reads the old
ImageBase from netnode idx -2, computes newBase = (oldBase + delta) & mask, runs
FUN_1400072f0(header, eah, newBase, delta, 1, 0, -1) (apply-only relocation pass), stores
newBase back at idx -2 and returns the result. This is how a rebase of an already-loaded PE is
serviced from cached header data.

## 19. Callback dispatcher - FUN_14000ee00 @ 0x14000ee00

Thin wrapper: `invoke_callbacks(0, param_1 /*event id*/, &args)`. Event ids observed in this
module: 9 (ARMv7/ARMv6T2), 0x4e, 0x57 (segment/entry notifications), 0x5d with the reversed
ASCII constant "EH_PARSE" (0x45485f5041525345).

## 20. Context constructor/destructor

- FUN_140006100 @ 0x140006100: sets vtable PTR_FUN_140023918, zeroes the section vectors,
  stores get_ph() at +0x258 and get_eah() at +0x260, initializes the import object (+0x280)
  and delay object (+0x328) with vtable PTR_FUN_1400238f0, wires their back-pointers
  (ph/NT/eah), sets sentinels (-1 at +0x2f8/+0x308/+0x310/+0x3a0/+0x3c4/+0x3c8), byte +0x3ce = 1.
- FUN_140006530 @ 0x140006530: destroys the sub-objects at +0x388 and +0x2e0
  (FUN_140006420), resets vtables to the base PTR_FUN_1400238a0/PTR_FUN_1400238e0, frees the
  section VA vector (+0x268) and the section mapping vector (+0x8).

## 21. Trap paths (fatal unless noted)

```
FUN_14000eb90 @ 0x14000eb90 -> vloader_failure(msg, va) then int3 (never returns)
FUN_140008460 @ 0x140008460 -> callui_ex(0x1c, ...) interactive question
FUN_140014820 @ 0x140014820 -> callui_ex(0x18, 2, msg, ...) warning popup

"Failed to read the PE header, is the input file correct?"           FUN_14000eb90 (load)
interr(0x4e2b) / int3                                               no debugger, header fail
"Invalid file: bad alignment value specified (section alignment: %08X, file alignment: %08X)"
"Invalid file: bad ImageSize value %x"                              FUN_14000f5a0 (ee80)
"Warning: image directories are covered by the section table, ..." non-fatal (ee80)
"Number of sections %I64u is incorrect, ..."                        prompt, fatal if refused
"String table size %I64u is incorrect, ..."                         prompt, fatal if refused
"The input file is compiled for an unknown processor (%#x)..."      prompt, fatal if refused
"Please specify the new image base"                                 prompt, fatal if cancelled
"AUTOHIDE REGISTRY\nThe entered imagebase value is different ..."   warning
"AUTOHIDE REGISTRY\nThe relocation file seems to be truncated"      warning
"Corrupted fixup table"                                             warning (relocs)
"AUTOHIDE REGISTRY\nUnknown fixup type %#x is ignored"               popup once (relocs)
"AUTOHIDE REGISTRY\nSome relocations are not applied"                warning (relocs)
"AUTOHIDE SESSION\n%a..%a: virtual size overflow, skipping segment"  warning (section map)
"AUTOHIDE SESSION\n%a: a segment already starts here, skipping ..."  warning (section map)
"AUTOHIDE SESSION\nTruncated section '%s' at file offsets ..."       warning (section map)
"Bad input file: invalid section size 0x%X at file offset 0x%X"      FUN_14000eb90 (section map)
"Too many sections, future segment addition messages ..."           log (section map)
interr(0x4ea6) / int3                                               reloc/section internal checks
"AUTOHIDE REGISTRY\nThe input file has unaligned section pointers." warning
"AUTOHIDE REGISTRY\nSome imported modules will not be visible ..."   warning (imports)
"AUTOHIDE REGISTRY\nThe imports segment seems to be destroyed. ..." warning
"AUTOHIDE REGISTRY\nThe input file contains non-empty TLS ..."      warning (TLS)
"Warning: load configuration directory size (%u) is invalid; ..."   log (load config)
"HIDECANCEL\nDo you want to process the TLS entries?"                prompt (manual load)
"HIDECANCEL\nDo you want to process the export directory?"           prompt (manual load)
"BUTTON YES ~Y~es ... Do you want to load overlay data?"             prompt (overlay)
"Bad .NET header." / "Failed to load .NET metadata"                  log (.NET)
".NET metadata"                                                     FUN_14000edd0 + int3
"Corrupted .NET metadata"                                           FUN_14000eb90 (.NET)
interr(0xadd) / int3                                               processor switch internal check
```

## 22. Confidence and limitations

- Every function boundary, offset and callee above comes from the decompilation of this exact
  DLL in the private project; no PDB exists for pe.dll, so names are descriptive labels.
- Format constants (IMAGE_* field offsets, TE header layout, COR20 layout) are inferred from
  the code's own size arithmetic and comment strings (FUN_140009230 literally names
  "EFI_TE_IMAGE_HEADER", "IMAGE_DOS_HEADER", "IMAGE_NT_HEADERS", "IMAGE_SECTION_HEADER").
- The resource directory is not interpreted in any reached function (section 14); deeper
  resource handling, if present in IDA 9.3, was not found within this worker's scope.
- The delay-import thunk constructor FUN_14000c080 and the .NET built-in parser FUN_140018550
  are referenced but were not decompiled here; claims about them are limited to their call
  sites.
- Object field names (import object, section object) are my labels; only offsets and observed
  uses are asserted.
