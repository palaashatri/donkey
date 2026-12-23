# elf.dll - core LOAD body and chain (LDSC, ELF header view, ehdr, PHT/SHT mapping, dynamic, symbols, relocations, notes, save)

Worker: elf-core. Input: `C:\Program Files\IDA Professional 9.3\loaders\elf.dll` (453,120 bytes,
PE32+ x86-64, image base 0x140000000, one export: `LDSC` at 0x14006e030).
Method: ONE import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\elf-core`,
project `ElfcWork`) with `-noanalysis` (8 GB heap), one analysis pass, then selected-function
decompilation with `DecompileSelected.java` and `DumpQwords.java` for data tables. Decompiled text
and logs are in `C:\Users\palaa\code\zerg-work\elf-core\decomp\`. Nothing outside this worker's
workspace and this evidence file was touched.
Addresses are virtual addresses (image base included). Function names are Ghidra defaults (no PDB
for elf.dll); structure offsets are exact, field names are my labels based on observed use.

## 0. Verdict and correction of F335

The ELF loader's LDSC is confirmed at 0x14006e030, but the callback roles in F335 are wrong.
Decompiling all three callbacks proves:

| LDSC slot | Function | Proven role |
|---|---|---|
| [1] | FUN_1400224f0 | ACCEPT/format-naming callback: parses the ELF header, fills the file-format name (`ELF[64] for <machine> (<type>)`) and the processor string, returns 0x12 on success, 0 on failure |
| [2] | FUN_1400218f0 | LOAD entry: constructs the 0x240-byte loader context and runs the main load body FUN_140035780 |
| [3] | FUN_140021950 | SAVE callback: rebuilds an ELF file from the database (strings `save_elf: ...`, writes ehdr/phdr/section table and segment bytes) |

F335 called [1] the LOAD path and [2] the SAVE/container path. The evidence: FUN_1400224f0 only
reads the header and writes two output strings (it never creates a segment); FUN_1400218f0 calls
FUN_140035780, which creates segments, loads sections, symbols and relocations; FUN_140021950 only
writes to a `FILE *` (`qfwrite`/`qfseek`/`qftell`, `base2file`) and emits `save_elf:` diagnostics.
This also matches the IDA loader ABI order accept_file, load_file, save_file.

Three more F335 refinements:
- The header "view" is not 0x1f0 bytes: 0x1f0 is only the span that the decompiler attributed to
  `local_4f8[62]` in the accept frame. The object is at least 0x31c bytes: FUN_140023a50
  (the load-side constructor) initializes fields up to +0x318 (see section 3).
- FUN_140041eb0 is not the full ELF header parser; it only probes `e_ident` and the minimum size.
  The parser is FUN_140041680.
- 0x14006e100 (the stack-cookie seed used by every function here) is the MSVC default
  `__security_cookie` value 0x2b992ddfa232. It sits in .data 0x10 bytes after the 24-qword LDSC,
  not inside it - the LDSC slot [16] here is a data pointer 0x1400543f0. So the "build-wide
  descriptor magic" of F339/F342/F343 is the security-cookie constant, and it need not occupy a
  fixed LDSC slot.

## 1. LDSC descriptor @ 0x14006e030

Independently dumped with DumpQwords (24 qwords):

```
[ 0] 0x0000000000000384    version 0x384 (900), no flag bits (PE has 0x100000384)
[ 1] 0x00000001400224f0    FUN_1400224f0  <- ACCEPT callback
[ 2] 0x00000001400218f0    FUN_1400218f0  <- LOAD callback
[ 3] 0x0000000140021950    FUN_140021950  <- SAVE callback
[ 4] 0
[ 5] 0
[ 6] 0x00000001400543e0    } four opaque (pointer,size) payload windows copied into the
[ 7] 0x0000000000010000    } loader context, see below
[ 8] 0
[ 9] 0
[10] 0
[11] 0x00000001400543e8
[12] 0x00000000000bfff2
[13] 0
[14] 0
[15] 0
[16] 0x00000001400543f0
[17] 0x00000000000afff1
[18] 0
[19] 0
[20] 0
[21] 0x00000001400543f8
[22] 0x0000000000010000
[23] 0
```

The payload pointers are 8 bytes apart and the sizes describe overlapping windows of one
0x10018-byte .rdata region (0x1400543e0..0x1400643f8). The bytes there are ordinary string data
("extren", "common", "abs", "extern_tls", the option help text "HELP\nELF image loading options
..."). They are copied verbatim into ctx+0x10..0xb0 by FUN_140023bc0, but no decompiled elf.dll
function consumes that copy - their semantics live in ida.dll and are NOT provable here.

The descriptor is followed in .data by elf.dll's own state globals and by the security cookie:
0x14006e100 = 0x2b992ddfa232 (`__security_cookie` seed), which every function with a cookie XORs
with its frame.

## 2. Callback 1 - ACCEPT/naming: FUN_1400224f0 @ 0x1400224f0

Observed parameter mapping (its position in the loader ABI is inferred): `param_1` = format-name
qstring, `param_2` = processor qstring, `param_3` = linput, `param_4` = flag/options; returns int.

Behavior:
1. Constructs a header view on the stack: `FUN_140023ea0(&view, li, 0)` (section 3).
2. `FUN_140041eb0(&view, li, 0, flags)` - magic/size probe (section 6); failure -> return 0.
3. `FUN_140041680(&view)` - full ehdr parse (section 6); failure -> return 0.
4. Reads `e_type` (view+0x208, local_2f0) and `e_machine` (view+0x20a, local_2ee) and selects
   the image-type name:
   `0 None`, `1 Relocatable`, `2 Executable`, `3 Shared object`, `4 Core file`,
   `0xff00`/`0xffff` "Processor specific", `0xff80` "PS2 IRX" (only if machine 8),
   `0xffa0` "PSP executable" (machine 8), `0xffa4` "Sony PS3 PRX file" (machine 0x15),
   anything else "Unknown".
5. `FUN_14003ab70(&view)` returns the human-readable machine name from `e_machine`
   ("Intel 386", "ARM", "MIPS", ...). If empty, uses "Unknown CPU [%u]".
6. Builds the format name: `FUN_14001f270(param_1, "ELF%s for %s (%s)", suffix, machine, type)`
   where suffix is `"64"` (0x140064b88) when the 64-bit flag view+0x269 is set, else the empty
   string at 0x14004b80a (so 32-bit names are just `ELF ...`).
7. `FUN_1400301f0(view+0x270, &view, view+0x1f8 /*e_ident*/, view+0x268 /*big-endian*/)`
   selects and returns the processor name string (e.g. "metapc", "arm", ...; section 13) and
   copies it into the processor qstring with FUN_1400010c0.
8. Destroys the temporaries and returns 0x12 (18) on success, 0 on failure.

The nonzero success code 0x12 is what ida.dll sees as "accepted"; its exact bit meaning is not
decidable from elf.dll.

## 3. ELF header view object (`elf_header_t`)

Constructors:
- FUN_140023ea0 @ 0x140023ea0 - base constructor used by the accept callback.
- FUN_140023a50 @ 0x140023a50 - extended constructor used by the load body: calls
  FUN_140023ea0, then initializes +0x270..+0x318 and allocates a list head (0x38-byte sentinel)
  at +0x2f0. Proves the object is at least 0x31c bytes.

Layout (bytes from object base; proven by direct field use):

```
+0x000  dynamic segment file offset        (FUN_1400428b0, PT_DYNAMIC)
+0x008  dynamic segment vaddr
+0x010  dynamic segment size
+0x018  -1 sentinel
+0x020  program-header array (records of 0x38)
+0x028  program-header count
+0x030  program-header capacity
+0x038  lowest PT_LOAD vaddr
+0x070  section-header array (records of 0x40)
+0x078  section-header count
+0x080  section-header capacity
+0x0f0  dynamic string table base pointer
+0x0f8  "SHT is valid" flag (set by FUN_140042dd0)
+0x100  dynamic symbol table sh_link (section index), +0x110 dynamic strtab size
+0x120  symbol array (0x60-byte entries), +0x128 symbol count, +0x138 symbol count limit
+0x158  processor-specific flags word        +0x15a processor flags word
+0x168  1 if section table present
+0x180  ehdr size (0x34/0x40)   +0x184 phentsize (0x20/0x38)
+0x188  shentsize (0x28/0x40)   +0x18c 0x10/0x18   +0x190/+0x194 addr size (4/8)
+0x198  0x0c/0x18              +0x1a8..0x1b4 word size (4/8)
+0x1b8  32-bit address size    +0x1c0 64-bit address size
+0x1c8  address mask           +0x1d0 address width in bytes
+0x1d4  flag (1 = header fully set up)
+0x1d8  linput_t *
+0x1e0  file start offset      +0x1e8 file end offset (qlsize)
+0x1f0  policy/error callback (default FUN_140029430, replaced by FUN_140035690)
+0x1f8  e_ident[16]
+0x208  e_type  +0x20a e_machine  +0x20c e_version  +0x210 e_entry
+0x218  e_phoff +0x220 e_shoff   +0x228 e_flags
+0x22c  e_ehsize +0x22e e_phentsize +0x230 e_phnum
+0x232  e_shentsize +0x234 e_shnum +0x236 e_shstrndx
+0x238  effective shnum (extended numbering)
+0x23c  effective shstrndx (extended numbering)
+0x240  PT_LOAD vector {p_offset, p_filesz, p_vaddr}, stride 0x18
+0x248  count  +0x250 capacity
+0x258  processor-specific object (created by FUN_140041680)
+0x260  image delta field (read as base adjustment; setter not in the decompiled set)
+0x268  big-endian flag  +0x269 64-bit flag  +0x26a effective class flag
```

The base constructor sets +0x1d8 = linput, +0x1e0 = start offset (0), +0x1e8 = qlsize(linput),
+0x1f0 = FUN_140029430, +0x1d4 = 1, and zeroes/`-1`-fills the rest.

## 4. LOAD entry and loader context

### FUN_1400218f0 @ 0x1400218f0 (LDSC[2])
`void load_file(linput_t *li, ushort neflags, const char *format, ...)`:
`FUN_140023bc0(ctx, li, neflags)` -> `FUN_140035780(ctx, li, neflags, ...)` ->
`FUN_1400247a0(ctx)`. This is the entry the IDA kernel calls after the ACCEPT callback accepted
the file; everything below happens inside FUN_140035780.

### FUN_140023bc0 @ 0x140023bc0 (loader context constructor, 0x240 bytes)
- +0x00 = linput, +0x08 = `get_ph()` processor handle.
- +0x10..0xb0 = the 16 qwords LDSC[6..21] copied verbatim (section 1).
- +0xe8 = sub-object built by FUN_14001f980 (200-byte struct, back-pointer at +0x38,
  list sentinel 0x38 bytes allocated).
- +0x178 word = loader flags (`neflags`), +0x1ea qword = 0x8000 (maximum segment size),
  +0x110 = -1 (IDALDR netnode id), +0x120 = -1 sentinels at +0x190..+0x1d0.
- +0x228 vector head allocated (0x40-byte sentinel) for the PHT->SHT address map.
- +0x130 = elfnode (set later by the main body).

### FUN_1400247a0 @ 0x1400247a0 (loader context destructor)
Releases the processor object through its vtable, frees the +0x228 vector, destroys
+FUN_140024950 (+0x1f8 region), FUN_140024200 (+0x178), the +0x150 rangeset, the +0x118
interpreter string, the +0x100 import vector and FUN_14001fa60 (+0xe8). Called by both the
load entry and the save path.

## 5. Main LOAD body - FUN_140035780 @ 0x140035780

`void FUN_140035780(ctx, linput, neflags, ...)` - 1,710 decompiled lines, the whole ELF load
orchestration. Phases in order:

1. Header view (FUN_140023a50), probe FUN_140041eb0, parse FUN_140041680. Failure is fatal:
   `"Failed reading ELF header"` (FUN_140003b20).
2. FUN_1400261d0: installs the real policy callback at view+0x1f0 (FUN_140035690), selects
   16/32/64-bit mode from e_machine/class, sets `inf` flag 3/0x20 = big-endian and address width
   `setinf(9, 4|8)`.
3. e_type must be 1..4, otherwise it asks
   `"HIDECANCEL\nUnsupported or unknown image type %d (0x%04X).\nDo you still want load it ..."`
   and a refusal is fatal.
4. `netnode_check(&ctx->elfnode, "$ elfnode", 0)`; `netnode_set(elfnode, &view->e_ident, 0x48)`
   stores the normalized header record: e_ident(16) + 8 pad + e_type/e_machine/e_version +
   e_entry + e_phoff + e_shoff + e_flags + e_ehsize..e_shstrndx + effective shnum/shstrndx
   (exactly view+0x1f8..0x240).
5. Options: `IDA_ELF_PATCH_MODE` environment variable; interactive `FUN_140026a90` with the PHT/
   SHT/chunked-load/PIC-patching help text and callback FUN_14003cac0; at least one of PHT/SHT
   must stay enabled (`"At least one of \"Use PHT\" or \"Use SHT\" must be enabled"`).
6. FUN_1400428b0 reads the program headers; each phdr is stored as an elfnode supval (default
   tag) and PT_TLS is routed to FUN_140020b60. Image base via FUN_14002a2d0, `setinf(0x5d,base)`.
7. Section-table path (if enabled): FUN_140039800 validates and stores the section headers,
   then FUN_140038cd0 maps the sections. Failure diagnostics:
   `"File contains meaningless/illegal section declarations"`.
8. FUN_1400384e0 maps the program headers (PT_LOAD etc.).
9. SHT_NOTE and PT_NOTE sections are collected (FUN_1400410c0 / FUN_140040df0) and appended
   with FUN_140025520; the record list is scanned for the Go runtime ("Go") and, if found and
   no language is set, sets language 0xb0 and compiler 6/2 (`set_compiler`).
10. Dynamic table: FUN_140040b70 reads the DT entries, FUN_14003e770 fetches the dynamic string
    table, and a per-tag switch fills ctx fields (section 9).
11. Symbols: FUN_14002ad80 finds an external debug file; FUN_14003f260 reads symbols;
    FUN_140039c40 loads them from .symtab/.dynsym/.gnu_debugdata; .gnu_debugdata status is
    reported as "out of memory"/"decode error"/"checksum error"/"bad ELF headers".
12. Segment finalization: for four ranges it fixes up segment ends with `set_segm_end`, and a
    broken ordering traps `interr(0x4e7a)`.
13. Relocations: if a relocation section was seen and no debugger is active, the processor
    relocation hook (vtable +8) must exist, else
    `"Relocations for this machine are not implemented yet. Continuing..."`; then
    `_GLOBAL_OFFSET_TABLE_` lookup, FUN_140040390, GOT/PLT patching ("Created got offsets",
    "Patching PLT...", "Non standard PLT structure. Patched partialy",
    "$_GLOBAL_OFFSET_TABLE_" naming), with `interr(0x4e83)` traps when a section table is needed
    but absent.
14. Creation of typed views: string literals for the dynamic string table
    ("ELF String Table"), then FUN_14003c370 (symtab), FUN_14003bf60 x3 (rel/rela/jmprel),
    FUN_14003bd80 (hash), FUN_14003baa0 (GNU hash), FUN_14003b820 (preinit/init/term),
    FUN_14003b500 (dynamic), FUN_14003b500-style version sections and notes.
15. Entry points: `.init_proc`/`.term_proc` from DT_INIT/DT_FINI (or section fallbacks) via
    `add_entry`, `auto_mark_range` on them, and a check of e_entry: an unmapped entry is fatal
    for ET_EXEC (`"Illegal program entry point (%a)"`), otherwise `setinf(0xe/0xf)` record it.
16. `.ctor`/`.dtor` renaming (FUN_1400276c0) with overlap warnings
    `"Section \".ctor\" overlaps and might be corrupt..."`.
17. GOT section naming, `import_module` for each DT_NEEDED and for ".dynsym"/".symtab",
    `add_til("sparc"/"hpux")` for machine 2/0xf/0x12, processor post-processing hook (vtable
    +0x60) whose failure is fatal `"Processor-specific post-processing failure"`, processor
    object release, `__libc_start_main` prototype applied to the symbol if present,
    `main.main`/`setinf(0x12)` fallback, and `find_plugin("eh_parse")`/`run_plugin`.
18. Cleanup of every temporary.

## 6. ELF header parsing

### FUN_140041eb0 @ 0x140041eb0 - magic/size probe
Saves the file position, seeks to view+0x1e0, requires `view+0x1e8 - view+0x1e0` bytes available,
zeroes view+0x1f8..+0x238, reads 0x10 bytes (`e_ident`) into +0x1f8 and checks the magic
0x464c457f ("\x7fELF" little-endian). Then requires at least 0x40 bytes (view+0x269 = 64-bit) or
0x34 bytes (32-bit) of header. Restores the file position. Returns 1/0.

### FUN_140041680 @ 0x140041680 - full ehdr parse
1. Validates `EI_CLASS` (view+0x1fc, 1 or 2) and `EI_DATA` (view+0x1fd, 1 or 2) through the
   policy callback (codes 1 and 3); anything else is rejected.
2. Sets +0x268 = (data == 2) big-endian, +0x269 = +0x26a = (class == 2) 64-bit.
3. Reads e_type (+0x208) and e_machine (+0x20a) with FUN_140041600. A 3-entry table at
   0x140055d78 ({u16 machine, u8 pad, u8 class_ok}: machines 3, 6, 0x3e) may clear the 64-bit
   flag for ET_EXEC/ET_DYN; a byte-swapped machine/type triggers an endianness switch through
   the policy callback.
4. Fills the size table +0x180..+0x1a4 (ehdr/phdr/shdr/addr/word sizes for ELF32 vs ELF64) and,
   when +0x1d4 is set, the address mask +0x1c8 and width +0x1d0.
5. Reads e_version, e_entry, e_phoff, e_shoff, e_flags, e_ehsize, e_phentsize, e_phnum,
   e_shentsize, e_shnum, e_shstrndx with the endian readers below.
6. Validates ehdr size, phdr table (count*entsize fits the file; fatal
   `"%s is incorrect, maximum possible value is %u%s"` via FUN_140003b20 in the shared trim
   helper), shdr table, and resolves extended numbering: if e_shnum == 0 and e_shoff != 0,
   read section 0 and use its sh_size (+0x238); if e_shstrndx == 0xffff use section 0's sh_link
   (+0x23c). Inconsistent values ask code 5/6/7/0x11/0x12 through the policy callback.
7. Creates the processor-specific object at +0x258: for ARM (0x28) / AArch64 (0xb7) a 0x40-byte
   object with vtable PTR_FUN_140056088, otherwise an 8-byte object with vtable
   PTR_FUN_140056030.

### Endian-aware field readers (all share one shape)
- FUN_140041600 @ 0x140041600 - 2 bytes (ushort)
- FUN_140043be0 @ 0x140043be0 - 4 bytes (uint)
- FUN_140040a60 @ 0x140040a60 - address-sized field
- FUN_140042820 @ 0x140042820 - offset-sized field
Each calls `lreadbytes(view+0x1d8, dst, size, view+0x268 != 0)`; on a short read it invokes the
policy callback with code 0x13 (read error) and the current file position.

### Policy callback
- FUN_140029430 @ 0x140029430 - default (ctor): formats the message with FUN_14003eff0 into a
  0x400-byte buffer and calls FUN_140001cd0; returns true for codes < 0x13.
- FUN_140035690 @ 0x140035690 - real (load): same formatting, then asks
  `"HIDECANCEL\n%s. Continue?"` (FUN_140026ad0) or is fatal; `interr(0x4e41)` for a code that
  must never be asked.

## 7. Program-header path

### FUN_1400428b0 @ 0x1400428b0 - PHT reader
Requires e_phoff != 0. Seeks to it, compares the remaining file size with phnum*phentsize and
fatal-checks overflow (`"%s is incorrect, maximum possible value is %u%s"` with "PHT entries").
Resizes the phdr vector with FUN_140045120 (0x38-byte records), then for every entry reads
p_type and class-dependent fields with the endian readers. For PT_LOAD (1) it appends
{p_offset, p_filesz, p_vaddr} to the vector at +0x240 and lowers +0x38 to the minimum p_vaddr.
For PT_DYNAMIC (2) it records the dynamic segment: +0x00 = its file offset, +0x08 = vaddr,
+0x10 = size, +0x18 = -1. Returns 1 on success, 0 on seek failure.

### FUN_140045120 @ 0x140045120 - phdr vector resize
Grows/shrinks view+0x20 to N entries of 0x38 bytes (qvector_reserve + memset of new entries).

### FUN_1400384e0 @ 0x1400384e0 - PHT-driven segment mapping
Iterates the phdrs stored in elfnode supvals (netnode_supval(elfnode, i) must return 0x38 bytes,
otherwise `"HIDECANCEL\nBad file structure or read error (line %d). Continue?"`). The record is
copied to the stack; the disassembly proves the main switch at 0x14003870a is on the record's
p_type (jump table 0x140038ca4):
- PT_NULL (0), PT_DYNAMIC (2): skipped (the dynamic segment was already recorded by
  FUN_1400428b0).
- PT_INTERP (3): reads the NUL-terminated string at p_offset with FUN_140034c80 into
  ctx+0x118 - the interpreter, printed later as `"Interpreter '%s'"` when its length > 1.
- PT_NOTE (4): if p_vaddr is 0 it is mapped at p_offset (the special clamp path), otherwise
  normally; its {start, end} range is appended to the note-range vector passed as param_4.
- PT_PHDR (6): only mapped when it is not the first phdr.
- PT_TLS (7): maps the TLS template bytes as a segment (the template fields themselves are
  recorded by FUN_140020b60).
- PT_GNU_EH_FRAME/PT_GNU_STACK/PT_GNU_RELRO (0x6474e550/1/2): skipped here (they are named
  through FUN_14003d860 for diagnostics only). HP/Solaris variants 0x60000003/4/5 go through
  the special clamping path (vaddr := p_offset when the range fits).
- PT_LOAD (1) and any other mapped type: aligns the vaddr
  (`(hdr+0x260 + vaddr + delta) & mask`), creates a segment with FUN_140025b00 (which calls
  `add_segm_ex`) or FUN_140037a40 for huge segments, and appends a 0x18-byte
  {vaddr start, vaddr end, offset} record to the vector at ctx+0x228.
Segments whose file range is beyond EOF are skipped with
`"Segment %s %a..%a is ignored, file does not contain it"`. Section headers that fall inside
the current segment are looked up by name (FUN_140034c80 + FUN_14003d7c0) and used for
per-section bookkeeping (e.g. SHT_GNU_ATTRIBUTES at sh_type 0x6ffffff5).

### FUN_14003d860 @ 0x14003d860 - phdr type names
Returns "NULL", "LOAD", "DYNAMIC", "INTERP", "NOTE", "SHLIB", "PHDR", "TLS", "EH_FRAME",
"RO-AFTER", "STACK", plus OS-specific names: PAX-FLAG, UNWIND/DTRACE/SUNWCAP/SUNWBSS for
machine 6-style Solaris, HP-UX "HP_CORE_*"/"HP_TLS"/"HP_STACK", IA-64 "IA_64_ARCHEXT"/
"IA_64_UNWIND", MIPS "REGINFO"/"RTPROC"/"OPTIONS"/"ABIFLAGS", PSP "PSPREL"/"IOPMOD"/"EEMOD",
PS3 "PRXRELA", ARM "ARCHEXT"/"EXIDX".

### FUN_140020b60 @ 0x140020b60 - PT_TLS record
Stores p_vaddr, p_filesz, p_memsz and p_align in the TLS object (fields [0], [1], [0x12], dword
at +0x10). Refuses a second TLS definition (`"Multiple TLS definitions in PHT, ignoring the one
at 0x%a"`), a zero total size (`"Illegal total size of the TLS template, ignoring it"`), reduces
memsz when it is smaller than filesz, and normalizes an illegal alignment to 1 with
`"Illegal allignment %d of the TLS template address 0x%a"`.

### Huge segments / fallback
- FUN_140037a40 @ 0x140037a40 - chunked mapping of a huge PT_LOAD with the interactive form
  "Segment %a .. %a is too big / Please choose the parts to load" and chunk diagnostics.
- FUN_14002a930 @ 0x14002a930 - maps PT_LOAD ranges that are missing when the section table
  does not cover the entry point (called from FUN_140038cd0). It computes vaddr from
  hdr+0x260 + p_vaddr + delta, subtracts already mapped ranges (rangeset_t_sub), probes
  file bytes in 0x1000 chunks to detect all-fill ranges (no segment created for those),
  creates selectors/segments (FUN_140025b00) with permissions from p_flags & 7, fills memory
  with FUN_14003c690 and creates data for the fill range.

### FUN_140025b00 @ 0x140025b00 - segment creator
Fills an internal segment descriptor (selector, name, permissions, class) and calls
`add_segm_ex`. Warns `"Too many segments, future segment addition messages will not be
displayed..."`.

## 8. Section-header path

### FUN_140042dd0 @ 0x140042dd0 - SHT reader
Requires e_shoff != 0. Seeks to it, sets view+0xf8 = 1, reserves the shdr vector (+0x50 helper),
then reads every shdr with FUN_140042d00 (0x40-byte records at view+0x70, count +0x78). Detects
the SHT_SYMTAB index (+0xc0), the string table, and validates offsets. Returns 1/0.

### FUN_140039800 @ 0x140039800 - SHT validation and storage
1. FUN_140042dd0 first (section table read).
2. For each shdr: `netnode_supset(elfnode, index, shdr, 0x40, tag 0x73)` - section headers live
   under elfnode tag 's'.
3. Validates by sh_type: offset+size inside the file, sh_addralign power of two and sh_addr
   multiple of it (`"Incorrect section alignment value at %I64X"`), entry sizes for REL/RELA/
   SYMTAB/DYNSYM, dynamic string table bounds. Violations use FUN_140024fe0 with internal codes
   0x453/0x46c/0x471 and can end in
   `"HIDECANCEL\nBad file structure or read error (line %d). Continue?"` (line 0x4a4).
4. Special GNU types 0x60000001/0x60000002 (SHT_GNU_LIBLIST etc.) and 0x6ffffff7/... are dispatched
   to the processor object; PT/DT-related entries with sh_addr==0 get the dynamic vaddr.
5. Checks that section 0 is SHT_NULL, else asks
   `"HIDECANCEL\n%s. Continue?"` with "First section must be SHT_NULL".

### FUN_140038cd0 @ 0x140038cd0 - SHT-driven mapping
Iterates section headers and loads each section that has SHF_ALLOC content: creates segment
ranges for SHT_PROGBITS/SHT_NOBITS-style sections via FUN_1400294b0 (which calls the segment
creator), handles the PS-style "section index restart" trick (the loop restarts when a section
names an earlier index), records relocation sections in a vector, and handles special section
types:
- SHT_SYMTAB/SHT_DYNSYM (2/0xb): registers the symbol table range at hdr+0x528.
- SHT_REL/SHT_RELA (9/4): if it points at an unloaded section, remembers it for the relocation
  engine; sets ctx+0x1f1 (relocations present).
- SHT_NOTE (7): appends its range to the note vector.
- SHT_DYNAMIC (6): sets up the dynamic range.
- PT_GNU_EH_FRAME-like entries: registers the unwind range.
If the entry point is not covered by the section table, it calls FUN_14002a930
(`"AUTOHIDE REGISTRY\nProgram entry point (%a) is not in the section headers\nProgram headers
will be used to load the missing data."`). If no section described any loadable data:
`"Section table does not seem to describe any loadable section."` and the SHT is discarded.

### Section-content readers
- FUN_140040df0 @ 0x140040df0 - reads section contents into a vector: size at rec+8, file
  offset at rec+2 qwords; validates against EOF and asks
  `"AUTOHIDE SESSION\nHIDECANCEL\n%s %I64u is incorrect, maximum possible value is %I64u%s"`;
  uses `lreadbytes` and the +0x1f0 policy callback on failure (code 0x13).
- FUN_1400410c0 @ 0x1400410c0 - same for note sections; starts the buffer with the string "?".
- FUN_140025520 @ 0x140025520 - appends a 0x38-byte parsed record to the record vector
  (qvector_reserve with stride 0x38, moves elements, frees old buffers).

## 9. Dynamic table

### FUN_140040b70 @ 0x140040b70
Reads the DT array (2 qwords per entry: d_tag, d_val/d_ptr) into a vector, fatal-checking size
against the file: `"AUTOHIDE SESSION\nHIDECANCEL\n%s %I64u is incorrect, maximum possible value
is %I64u%s"`.

### FUN_14003e770 @ 0x14003e770
Resolves the dynamic string table (DT_STRTAB/DT_STRSZ) and version table; traps
`interr(0x4e45)` on an impossible state.

### Tag switch (inside FUN_140035780)
- DT_NEEDED (1): appends the library name to the ctx+0xf8 vector (0x18-byte entries) and, for
  the first one, creates the netnode `"$ IDALDR node for ids loading $"` when ctx+0x110 == -1.
- DT_PLTGOT (3): computes the GOT address, creates the netnode `"$ got"` and stores the
  address as an 8-byte supval (used later for GOT/PLT naming).
- DT_INIT (0xc) -> ctx+0xd8, DT_FINI (0xd) -> ctx+0xe0 (unless they stay 0, then section
  fallbacks are used).
- DT_SONAME (0xe), DT_RPATH (0xf), DT_RUNPATH (0x1d), DT_AUDIT/DT_DEPAUDIT/DT_CONFIG
  (0x6ffffefc/0x6ffffefb/0x6ffffefa), DT_AUXILIARY/DT_FILTER (0x7ffffffd/0x7fffffff):
  printed as annotated comments ("Shared Name", "Library rpath", "Library runpath",
  "Configuration file", "Dependency audit library", "Audit library", "Auxiliary library",
  "Filter library").
- DT_DEBUG (0x15): marks the "debug" flag.
- DT_REL/DT_RELA/DT_RELASZ/DT_RELENT/DT_PLTREL (7/0x11/8/9/0x14): mark that relocations exist
  (+0x1f0 byte 0x3e).
- DT_SYMENT (0xb), DT_VERDEF (0x6ffffffc): cached field sizes.
- Unknown tags with the debug flag print `"Illegal or not supported dynamic tag %I64u"`.
- String-table sanity: if the section-header strtab differs from DT_STRTAB:
  `"The dynamic section string table from section header (%08I64X) differs from DT_STRTAB's one
  (%08I64X), using the latter"`.

### FUN_14002a7c0 @ 0x14002a7c0 - relocation table descriptor by index
Maps a logical index to a DT tag (1 -> 0xb, 2/4 -> 9, 3/5 -> 4, 6 -> DT_JMPREL with REL/RELA
chosen by DT_PLTREL == 7, 0xc..0xe -> 0x6ffffffd..0x6fffffff), then fills a descriptor
{addr, offset, size, entsize, ...} from the 0x20-byte record array at base+index*0x20. A bad
index traps `interr(0x4e85)`.

### FUN_14003b500 @ 0x14003b500
Creates `Elf32_Dyn`/`Elf64_Dyn` union types and applies them to the dynamic array ("ELF Dynamic
Information").

## 10. Symbols and version tables

- FUN_14003f260 @ 0x14003f260 - symbol reader: locates .symtab/.dynsym via shdr fields
  (sh_type 2/0xb), reads the linked string table, builds symbol entries into the 0x60-byte
  array at hdr+0x120 (+0x128 count), handles the version table (+0x324 count) and the
  dynamic hash table. A missing section table traps `interr(0x4e83)`.
- FUN_140039c40 @ 0x140039c40 - loads symbols into the database from .symtab (index 1),
  .dynsym (2) or .gnu_debugdata (3); a bad index traps `interr(0x4e82)`; shows progress via
  `show_auto` and can be cancelled (fatal through FUN_140003b20).
- FUN_14003c370 @ 0x14003c370 - creates `Elf32_Sym`/`Elf64_Sym` struct types with
  `st_name __offset(OFF32/OFF64, ...)` and `st_value __offset(...)`, applies them to the symbol
  table and names the range "ELF Symbol Table".
- FUN_14003bf60 @ 0x14003bf60 - creates `Elf32_Rel`/`Elf64_Rel`/`Elf32_Rela`/`Elf64_Rela` types
  for the REL, RELA and JMPREL tables.
- FUN_14003bd80 @ 0x14003bd80 - SHT_HASH: names `elf_hash_nbucket`, `elf_hash_nchain`,
  `elf_hash_bucket`, `elf_hash_chain` ("ELF Hash Table").
- FUN_14003baa0 @ 0x14003baa0 - SHT_GNU_HASH: `elf_gnu_hash_nbuckets`, `_symbias`,
  `_bitmask_nwords`, `_shift`, `_indexes`, `_bucket`, `_chain` ("ELF GNU Hash Table").
- FUN_14001e960 @ 0x14001e960 - SHT_GNU_verdef: `Elf32/64_Verdef` + `Verdaux` types
  ("ELF GNU Symbol Version Definitions").
- FUN_14001eca0 @ 0x14001eca0 - SHT_GNU_verneed: `Verneed` + `Vernaux`
  ("ELF GNU Symbol Version Requirements").
- FUN_14001f020 @ 0x14001f020 - SHT_GNU_versym: "global"/"local " symbol labels
  ("ELF GNU Symbol Version Table").
- FUN_1400270b0 @ 0x1400270b0 - symbol post-processing: sets labels, and for Java_*/JNI_OnLoad
  symbols selects the android_arm/android_arm64 compiler.

## 11. Relocations (REL / RELA)

### FUN_140040390 @ 0x140040390 - relocation dispatcher
Honours the `IDA_NORELOC` environment variable. Two modes:
- No section table (hdr+0x78 == 0): for each logical table (DT_REL, DT_RELA, DT_JMPREL,
  DT_RELCOUNT-style android entries 2..6) FUN_14002a7c0 builds the descriptor and FUN_140044690
  applies it. Names default to PTR_s__drel_140065b40 / PTR_s__drela_140065b50 /
  PTR_s__android_rel_dyn_140065b60 / PTR_s__android_rela_dyn_140065b70.
- With a section table: iterates shdrs of type 9/4/0x60000001/0x60000002, matches each
  relocation section's sh_link against the dynamic symbol table and the known string-table
  names at ctx+0xf0+0x120..0x148 (5 slots), then applies it. Mismatches print
  `"Bad symbol table for section #%u relocations, skipping"` or
  `"Section #%u relocations are linked to empty dynsym, but proceeding with relocations since
  symtab is present"`; a missing SHT traps `interr(0x4e83)`.

### FUN_140044690 @ 0x140044690 - per-section applier
Resolves the symbol/string names (skipping ".gnu.conflict"), validates the relocation table
size (`"Relocation section size" ... "%I64u is incorrect, maximum possible value is %I64u"`),
then iterates entries through one of the REL/RELA parser objects (vtables at
PTR_FUN_140056048/58/68/78 selected by class and by DT_RELA presence) and applies each entry
with FUN_140043d70. For the special machine/ABI case at processor id 0xc it uses FUN_140022af0 /
FUN_140023180 instead. A missing SHT traps `interr(0x4e83)`.

## 12. Notes

- FUN_14001dca0 @ 0x14001dca0 - parses SHT_NOTE sections: creates an "ELF Note Entry" record
  (name, desc size comments), dispatches by note namespace: "LINUX" notes via FUN_1400282a0,
  "CORE" notes via FUN_14001e110.
- FUN_14001e110 @ 0x14001e110 - CORE note decoder: for NT_PRPSINFO it applies a
  `struct elf_prpsinfo` type chosen by e_machine and class (e.g. x86 32-bit, ARM/x86-64 64-bit,
  PowerPC, ...), other note types become typed data with comments.
- PT_NOTE phdrs take the same path through FUN_140040df0 collection.

## 13. Naming / annotation helpers

- FUN_14001c4e0 @ 0x14001c4e0 - annotates the ELF header in the database: creates data items
  and comments for e_ident fields ("File format: \x7FELF", "File class: ...", "Data encoding:
  ...", "OS/ABI: ...", "ABI Version", "Padding"), e_type ("File type: ..."), e_machine
  ("Machine: ..."), e_version, e_entry ("Entry point"), e_phoff ("PHT file offset"), e_shoff
  ("SHT file offset"), e_flags ("Processor-specific flags"), e_ehsize, ... for both the ELF32
  and ELF64 layouts.
- FUN_1400301f0 @ 0x1400301f0 - processor-name selector from e_machine: instantiates per-arch
  helper classes and returns IDA processor names ("metapc", "arm", "mipsl"/"mipsb",
  "ppcl"/"ppc", "sparcb", "ia64l"/"ia64b", "h8300", "V850", "TRICORE", "avr", "msp430",
  "XTENSA", ...).
- FUN_14003ab70 @ 0x14003ab70 - e_machine -> human-readable machine name ("Intel 386",
  "Intel 486", "MIPS", "PowerPC", "ARM", "Digital Alpha", "SuperH", "Itanium IA64", ...).
- FUN_140034c80 @ 0x140034c80 - bounded string reader from a string table: `"bad offset %08x"`
  on out-of-range offsets and `"{truncated name}"` when the NUL is missing.
- FUN_1400276c0 @ 0x1400276c0 - renames/creates special labels for .ctor/.dtor tables
  (`"set special label"`) and is called from the main body with 'c'/'d'.

## 14. Save path - FUN_140021950 @ 0x140021950 (LDSC[3])

`bool save_file(FILE *fp, const char *format)`. Only runs when `format == "ELF"`; returns 1 on
success, 0 otherwise. It:
1. Reads the database's bitness (`getinf_flag(3,0x20)` big-endian, inf 3 bit 2 address width)
   and writes `e_ident` (magic 0x464c457f + class/data/version/osabi) at file offset 0.
2. Maps IDA's processor id (get_ph()+4) to an ELF `e_machine` through a 24-case switch (e.g.
   id 0 -> 3 (EM_386) or 0x3e (EM_X86_64) when 64-bit, id 0xd -> 0x28 (EM_ARM) or 0xb7
   (EM_AARCH64), id 0x2a -> 0x43, id 0x3f -> 0xc3); an unknown CPU is fatal
   `"save_elf: unsupported cpu"`.
3. Walks all segments (`get_first_seg`/`get_next_seg`), skipping special/empty ones
   (`"save_elf: skipping special segment '%s' at %a"`, `"save_elf: skipping empty segment
   '%s' at %a"`), splitting at undefined-byte ranges (`"save_elf: skipping undefined bytes at
   %a..%a"`; if an undefined byte is still hit and no debugger is present `interr(0x4e98)`,
   else `swi(3)`), and builds a PT_LOAD record per loaded range (0x38-byte record:
   p_type=1, p_offset, p_vaddr, p_filesz/p_memsz, p_align via FUN_140025e00).
4. Builds the section table (0x40-byte records) and writes ehdr -> phdrs -> shdrs
   (`qfwrite` with per-field `fwritebytes` honouring the endianness), then seeks back and copies
   every segment's bytes with `base2file`. No writable segments is fatal
   `"save_elf: no writable segments"`; more than 0xff00 sections traps `interr(0x4e77)`; a
   mismatched file position after writing the ehdr traps `interr(0x4e22)`.

## 15. Trap paths (catalog)

Pattern: `if (under_debugger == 0) interr(code); else swi(3)` - an internal error is fatal in
batch mode and breaks into the debugger when one is attached.

| Code | Location | Meaning (observed context) |
|---|---|---|
| 0xadd | FUN_1400261d0 | impossible bitness code after the machine/class selection |
| 0x4e22 | FUN_140021950 | file position mismatch after writing the ELF header |
| 0x4e41 | FUN_140035690 | policy message code that must not be asked |
| 0x4e45 | FUN_14003e770 | impossible dynamic string/version state |
| 0x4e72 | FUN_14002ad80 | impossible state while locating the debug file |
| 0x4e77 | FUN_140021950 | section count does not fit the ELF header field |
| 0x4e7a | FUN_140035780 | segment range ordering broken during finalization |
| 0x4e82 | FUN_140039c40 | bad symbol-table index |
| 0x4e83 | FUN_14003f260, FUN_140040390, FUN_140044690, FUN_140038cd0, FUN_14002a930, FUN_140035780 | section table required but absent while a section index is dereferenced |
| 0x4e84 | FUN_140040df0, FUN_1400410c0 | section table not loaded |
| 0x4e85 | FUN_14002a7c0 | bad relocation-table index |
| 0x4e98 | FUN_140021950 | undefined bytes inside a segment during save |

Fatal user-facing errors (FUN_140003b20): "Failed reading ELF header", "File contains
meaningless/illegal section declarations", "PHT entries is incorrect, maximum possible value is
...", "Processor-specific post-processing failure", "Illegal program entry point (%a)",
"save_elf: unsupported cpu", "save_elf: no writable segments".

Interactive prompts (FUN_140026ad0 / FUN_140026a90 / FUN_140026820): unsupported image type,
bad file structure/read errors, "Please specify the new image base", rebase warning,
"AUTOHIDE DATABASE\nLoad section '%s' at %a..%a?", huge-segment chunking, and the PHT/SHT
options form.

## 16. Coverage and limits

Documented here: 3 LDSC callbacks + 40 chained functions (see the sections above), covering the
ELF32/ELF64 header, program headers, PT_LOAD mapping, section headers, symbols, REL/RELA
relocations, the dynamic table, notes, the interpreter (PT_INTERP -> ctx+0x118), and the save
path. Not fully resolved: the exact bit meaning of the accept callback's 0x12 return; the
semantics of the four LDSC data windows (consumed outside the decompiled code); the writer of
hdr+0x260; and the per-architecture relocation semantics (they are delegated to processor
modules through the processor object vtable). No ELF input file was actually loaded during
this analysis - behavior is derived from the decompiled code, strings and data tables.
