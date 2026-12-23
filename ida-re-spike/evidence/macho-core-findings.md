# macho.dll - core LOAD chain (LDSC, callbacks, fat/Mach-O headers, LC dispatch, segments, symbols, dyld/dysymtab)

Worker: macho-core. Input: `C:\Program Files\IDA Professional 9.3\loaders\macho.dll` (311,808 bytes,
PE32+ x86-64, image base 0x140000000). macho.dll is IDA's Mach-O / dyld-cache / kernelcache loader.
Method: ONE import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\macho-core`,
project `MachoCore`) with `-noanalysis` (8 GB heap), one analysis pass, then selected-function
decompilation with `DecompileSelected.java` and vtable dumps with `DumpQwords.java`. Decompiled text
is in `C:\Users\palaa\code\zerg-work\macho-core\decomp\`. Nothing outside this worker's workspace and
this evidence file was touched. Addresses are virtual addresses (image base included). No PDB exists
for macho.dll, so function names are Ghidra defaults and every field name below is my label based on
observed use; structure offsets are exact.

## 1. LDSC descriptor @ 0x14004b000 (own dump, 24 qwords)

```
[ 0] 0x0000000000000384  version 0x384 (900)
[ 1] 0x00000001400012e0  FUN_1400012e0  <- ACCEPT callback
[ 2] 0x0000000140001000  FUN_140001000  <- LOAD callback
[ 3] 0
[ 4] 0x0000000140001960  FUN_140001960  <- third callback (address shifting, see section 4)
[ 5] 0
[ 6] 0x000000014003cc58  "PLATFORM_MACOS"
[ 7] 0x000000014003cc68  "PLATFORM_IOS"
[ 8] 0x000000014003cc78  "PLATFORM_TVOS"
[ 9] 0x000000014003cc88  "PLATFORM_WATCHOS"
[10] 0x000000014003cca0  "PLATFORM_BRIDGEOS"
[11] 0x000000014003ccb8  "PLATFORM_MACCATALYST"
[12] 0x000000014003ccd0  "PLATFORM_IOSSIMULATOR"
[13] 0x000000014003cce8  "PLATFORM_TVOSSIMULATOR"
[14] 0x000000014003cd00  "PLATFORM_WATCHOSSIMULATOR"
[15] 0x000000014003cd20  "PLATFORM_DRIVERKIT"
[16] 0x000000014003d3f4  data
[17] 0x000000014003d3f8  data
[18] 0x000000014003d3fc  data
[19] 0x000000014003d400  data
[20] 0x0000800000008000
[21] 0x0000000000008000
[22] 0xffffffffffffffff
[23] 0x0000000200000001
```

This corroborates F337 and extends it: the platform name table is not six entries but ten,
`[6]`-`[15]`, indexed by `platform - 1` in the loader (section 6). `[21]` = 0x8000 is the mask used
for the file "flags" checks seen in the load body.

## 2. Callbacks

### 2.1 ACCEPT - FUN_1400012e0 @ 0x1400012e0
Stateful "next accepted format" iterator. It fills a UI line (param_1), the format-name buffer
(param_2) and returns a format code.

- Lazily allocates two per-process singletons: a 0x360-byte object at `DAT_14004b220` built by
  `FUN_140005c30` (the loader context, section 3) and a 0x208-byte object at `DAT_14004b230` built by
  `FUN_1400061e0` (the Mach-O parser object, section 7). Failure caches `DAT_14004b228 = 1`.
- `DAT_14004b240` is the current subfile index, `DAT_14004b244` the current pass inside it,
  `DAT_14004b238` a vector of 0x40-byte per-arch records built by `FUN_14000b9b0` from the fat table.
- Classification of the current subfile uses `FUN_140016530` (section 5). Return codes observed:
  - archive member: builds "Mach-O file (%s). %s%s" (`FUN_140014600` gives the file kind string)
    through `FUN_140027a90`, then the processor name via `FUN_14000c610` and `FUN_14000b090`.
  - "Apple XNU kernelcache"/"Mach-O" images: same naming, "Apple XNU kernelcache for %s%s (%s)".
  - dyld shared cache: "Apple DYLD cache for %s (complete image)" returns 0x4019, or
    "Apple DYLD cache for %s (select module(s))" returns 0xc019.
- Special case: when the subfile vector is present and `DAT_14004b240 > 1`, the cached objects are
  destroyed and accept returns 0.
- Fat sub-magic handling (`FUN_140016530` result 1/2/3/4) decides whether a Mach-O, archive or
  compressed payload is announced; `FUN_140027580` loads the subfile before the name is produced.
- The `*(int *)(obj + 0x16) == 2 || == 0xc` check right after a successful `FUN_140027580` gates a
  visitor pass with vtable `PTR_FUN_14003c568` (observed; field role not resolved).

### 2.2 LOAD - FUN_140001000 @ 0x140001000
The LOAD entry (brief's main body). Sequence:

1. `find_plugin(&DAT_14004328c, 1)` and `find_plugin("swift", 1)` - optional helper plugins.
2. `FUN_1400064c0(&ctx, param_2)` - constructs the 0x360-byte loader context on the stack
   (section 3). `param_2` is the u16 passed by IDA and lands at ctx+0x888.
3. Branch on the format name `param_3`:
   - contains "Apple DYLD cache" -> `FUN_140017900(ctx, param_1, name)` (section 13),
   - contains "Apple XNU kernelcache" -> `FUN_140019bb0(ctx, param_1, name)` (section 14),
   - otherwise (plain Mach-O / fat file):
     - `FUN_1400063b0(stream_out, ctx, base)` wraps the input into a stream object,
     - a word pair at the context base is OR'd with 0x102,
     - if the format name starts with `"Fat "`, the arch index is parsed with
       `atoi(name + 0x11)` and decremented,
     - the environment variable `IDA_MACHO_PARTIAL_LOAD_EA` is read with `qgetenv`; when set,
       `_strtoui64(value, NULL, 16)` is ANDed with `*(qword *)(stream_obj + 0x10)` - a partial-load
       base mask,
     - `FUN_14001a8f0(&ctx, param_1)` - the subfile pipeline (section 6).
4. `FUN_140022b30(&ctx, param_1, param_3, param_4)` - postprocessing (section 12).
5. If `getinf(0xb) & 1`: `find_plugin("eh_parse", 1)` + `run_plugin(...)` - exception-table plugin.
6. Cleanup: `netnode_kill` x2, `qfree` of the collected vectors, `FUN_140006f00`, `FUN_140007be0`.

### 2.3 Third callback - FUN_140001960 @ 0x140001960
This is not a save routine: it shifts addresses of an already loaded database, i.e. the loader's
move/rebuild callback. It opens netnode `"$ macho"` and:

- Rebase mode (`param_1 == -1 && param_3 == 0`): delta = `getinf(0x14) - getinf(0x13)`, the base
  value stored in netnode tag 0x41 is shifted by `param_2` and rewritten (`netnode_altval` /
  `netnode_supset`). Every entry of hash tag 0x73 is shifted and masked with
  `*(qword *)(eah + 0x10)` (`netnode_qhashfirst`/`hashval`/`hashset`/`qhashnext`).
- Normal mode: `netnode_altshift(node, old, new, delta, 0x41)`; word size is `*(int *)(eah + 0x18)`
  (8 vs 4, sign-extended otherwise).
- `netnode_charshift(node, ea2node(old), ea2node(new), delta, 0x43)` and tag `0x44` - char-valued
  netnode arrays (segment/section names or comments).
- Walks all fixups with `get_first_fixup_ea`/`get_next_fixup_ea`/`get_fixup`/`set_fixup`, adjusts
  the target by the delta for fixup types 1 (word), 4 (dword), 0xc (qword), 0xd (byte), skipping
  self-relative entries whose stored value already equals location + width.

## 3. Loader context object - FUN_1400064c0 @ 0x1400064c0 (constructor)

0x360 bytes, built in place on the caller's stack (no heap allocation of the object itself).
Callees: `get_ph`, `get_eah`, `netnode_check`, `memset`, `getinf_buf`, `read_config`.
Byte offsets (decompiler prints qword indices, e.g. `[0x111]` = +0x888):

```
+0x000 qword  get_ph()                          processor handle
+0x008 qword  get_eah()                         effective address helper (base/mask object)
+0x010 qword  &PTR_LAB_14003bc20                loader vtable-ish table
+0x018 netnode "$ macho"                        main loader netnode
+0x020 char[0x104] BOOT_KC_PATH config buffer   (memset 0, then getinf_buf(0x61), then macho.cfg)
+0x124 char[0x400] SMC_DEVICE_KEY config buffer
+0x558 dword  flag word                        (USE_SEG_PREFIXES / DSC_LOAD_ZEROSIZED_SEGS land here)
+0x560 qvector (0xac)  6-qword elements: section pointer ranges for renaming
+0x578 qvector (0xaf)  2-qword elements: string-literal ranges
+0x5a0 qvector (0xb4)  2-qword elements: cfstring ranges
+0x5f0 qword  (0xbe)                           postprocess argument (FUN_140009a70)
+0x5f8 qword  (0xbf)
+0x600 char[0x104] SYS_KC_PATH config buffer
+0x704 char[0x104] TIL_CONFIG buffer
+0x880 qword  progress counter (checked every 10000 items against callui(0x1b))
+0x888 ushort load()'s u16 argument
+0x88a ushort 0
+0x88c byte   0  (set to 1 later, e.g. by dyld cache parser: 64-bit pointer flag)
```

`read_config("macho.cfg", 1, entries, 6)` entries observed: `SMC_DEVICE_KEY` (type 0x2000001,
size 0x400), `BOOT_KC_PATH` (0x2000001, 0x104), `SYS_KC_PATH` (0x2000001, 0x104),
`USE_SEG_PREFIXES` (type 3), `DSC_LOAD_ZEROSIZED_SEGS` (type 3, default 2), `TIL_CONFIG` (custom
reader `FUN_140028560`, type 0x1000006).

## 4. Subfile pipeline - FUN_14001a8f0 @ 0x14001a8f0

Driver for one Mach-O image (called from LOAD, from the dyld cache and from the kernelcache path).
Callees: `FUN_1400061e0` (parser ctor), `qlseek`/`qlread`, `FUN_14001f9b0` (fat), `FUN_140020840`
(IMG4), `FUN_140027580` (subfile load), `FUN_140031c00` (LC visitor), `FUN_140027900`,
`FUN_14002abc0`, `FUN_14000aab0` (symbols), `FUN_1400095c0`, `FUN_14002f850`,
`FUN_140035110`, `FUN_140031160`, `FUN_140017470`, `FUN_140011150`.

1. Constructs the parser object (`FUN_1400061e0(local_278, ...)`) on the stream, using the loader
   flags word (`param_2+0x16c >> 3 & 2`, OR 4 when bit 0x80 is set) and fields
   `param_1[1]`, `param_2[2]`, `param_2[0x1b]`, `param_2[0xf]`.
2. Seeks to `parser+0x60` and reads 4 bytes of magic. Branches:
   - 0xcafebabe / 0xbebafeca (fat, either endianness) -> `FUN_14001f9b0` (section 5),
   - 0xfeedface/0xcefaedfe/0xfeedfacf/0xcffaedfe (single Mach-O) -> `FUN_140020840` (section 6),
   - anything else tries the IMG4 path.
   Failure of either parser falls through to the "The file is corrupt" trap if no flag bit
   (0x1/0x10/0x40) is set; otherwise it prints "skipping invalid subfile.\n".
3. `FUN_140027580(parser, index, 0, ...)` loads the selected subfile, then several
   `FUN_140031c00` visitor passes:
   - `PTR_FUN_14003c310`: encryption info; afterwards `(int)state == 1` asks
     "The file is apple-protected. You have to define 'SMC_DEVICE_KEY' in macho.cfg to decrypt it.
     Do you still want to continue?" and `== 2` asks "The file is iOS-encrypted. Its disassembly
     will likely be useless. Do you still want to continue?"; answer != 1 is fatal
     (`FUN_14001dda0`).
   - header-derived fields are copied into the loader context: `param_2[0x29..0x2c]`
     (+0x148/+0x150/+0x158/+0x160), byte +0x88c from the header flags.
   - `FUN_14002abc0` when the first subfile (+0x88b guard): selects the processor from the Mach-O
     cputype/cpusubtype (`FUN_14000c610` -> `set_processor_type`; unsupported CPU is fatal:
     `"Sorry, the target processor is not supported by IDA (0x%08X)"`), configures `setinf_flag(3,...)`
     by bitness (+0x88c) and filetype (getinf(3) |= 8 for filetypes 3/6/7/8/9/0xb/0xc; arm64_32
     CPU_TYPE 0x200000c gets flag 0x1000), then `setinf(10, ... | 8)` and `setinf(0x26, ... | 4)`.
   - `FUN_140027900`, then a pass with `PTR_FUN_14003da18`/`PTR_FUN_14003db40` (branch only when
     flags 0x10/0x40 are set; result string passed to `FUN_140027470`).
   - a pass with `PTR_FUN_14003cb30` collecting a value that is stored as netnode tag
     `0xfffffffffffffffd` - the **platform id**. A mismatch with a previous value prints
     `new platform "%s" (%u) doesn't match previous one "%s" (%llu)\n`; names come from the
     10-entry table of the LDSC (section 1).
   - `PTR_FUN_14003cd48` pass collecting `local_2e8/2e0` pairs read as dword/qword depending on
     +0x1d7 (64-bit), bounds-checked against the command end, used to `setinf(0xf, base)`.
4. `FUN_14001b840` (segment/section materialization, section 10.2), then `FUN_14000aab0`
   (symbols, section 11).
5. `FUN_14002f850(...)`, `FUN_1400095c0(...)`, `FUN_140035110`, `FUN_140031160(...)`,
   `FUN_140017470` (entry-point handling: `init_dylib` symbol renamed, `add_entry` unless
   `setinf(0xf)` already set, `auto_mark_range`).
6. `FUN_140011150` when the segment named contains "HEADER" or the flags demand it.

Trap paths: "The file is corrupt" (fatal `FUN_14001dda0`), the two encryption prompts above,
`interr(0x6b7)`/`interr(0x4e25)` internal assertions, and non-fatal "skipping invalid subfile.".

## 5. Fat/universal header - FUN_14001f9b0 @ 0x14001f9b0 (+ classifier FUN_140016530)

`FUN_14001f9b0` reads the fat header at the current file offset (`parser+0x60`):

- Reads 8 bytes into `parser+0x3c` (magic) and `parser+0x40` (nfat_arch).
- magic 0xcafebabe accepted; 0xbebafeca is byte-swapped in place, stored as 0xcafebabe and every
  fat_arch dword is swapped (mode 2).
- nfat_arch must be <= 0x10, and 8 + nfat_arch*0x14 must be < file size.
- The fat_arch vector lives at parser+0x48 (base), +0x50 (count), +0x58 (capacity), element
  **0x14 bytes**:
  ```
  +0x00 cputype        +0x04 cpusubtype
  +0x08 offset         +0x0c size        +0x10 align
  ```
- Each record is validated after optional swapping: offset >= 8 + nfat*0x14 and offset+size
  <= file size; a bad record frees the vector and fails the parse.

`FUN_140016530(parser, index, total)` is the subfile classifier used by accept/load/kernelcache:
selects the fat_arch record (or offset 0/size = file size when index 0 and no fat table),
warns `"Fat subfile %u is outside the file\n"` / `"Fat subfile %u is truncated\n"` (truncated is
clamped to the real file end), seeks to `parser+0x60 + offset`, reads the 4-byte magic and returns:

```
1  Mach-O 32-bit   (0xfeedface / 0xcefaedfe)
2  Mach-O 64-bit   (0xfeedfacf / 0xcffaedfe)
3  static archive  ("!<arch>\n" followed by "!<arch>\n", "!<bout>\n" or "!<elf_>\n")
4  compressed      ("comp" 0x706d6f63 or "bvx2" 0x32787662; parser+0x70 = (magic=="comp"))
0  unrecognized
```

It also stores the selected record's offset at parser+0x78 and size at parser+0x80.

## 6. IMG4/IM4P unwrap and Mach-O header locator - FUN_140020840 @ 0x140020840

Apple firmware images are DER-wrapped. `FUN_14000d9a0` is an ASN.1 DER TLV header reader (tag byte
low 5 bits, constructed bit 0x20, class bits 0xc0, short or long-form length, up to 4 extra length
bytes via `FUN_140025010`); `FUN_140024ee0` reads one DER IA5String (tag 0x16) into a qvector with
the interactive prompt `"Number of ASN1 string bytes"`.

`FUN_140020840`:
1. At `parser+0x60`, `FUN_14000d9a0` must yield tag 0x10 (SEQUENCE), constructed, universal, whose
   length equals the whole file size.
2. Reads the first IA5String. If it is `"IMG4"`, reads the next TLV and if that is `"IM4P"` unwraps
   the payload; if the first string is directly `"IM4P"` the same unwrap applies.
3. Inside IM4P reads the 4-byte payload type: `"comp"` (0x706d6f63) or `"bvx2"` (0x32787662) are
   compressed kernelcache payloads; the Mach-O header start is recorded at parser+0x60 (seek
   position - 4) and the compressed data start at parser+0x68 (with a `-6 - ASN1 header len`
   correction for bvx2).

So +0x60 = embedded Mach-O offset, +0x68 = compressed payload offset. This is how a kernelcache
inside an IMG4 container is found.

## 7. Mach-O header reader - FUN_140027580 @ 0x140027580

Loads one subfile into the parser. Clears the parser vectors first (+0x88, +0xc8, +0xe0, +0xf8,
+0x158, +0x170, +0x188, +0x1a0), sets +0x1b8 = 0, +0x1c0 = -1, then:

1. `FUN_140016530` classifies the subfile. Result 3 -> `FUN_140027200(parser, +0x78, +0x80, ...)`
   (archive member path); result 4 -> `FUN_140029880` (compressed payload path, +0x70 says comp vs
   bvx2). Results 1/2 continue here.
2. For 32-bit (result 1) reads 0x1c bytes; for 64-bit (result 2) reads 0x20 bytes into the vector
   at +0x88 (base), +0x90 (count), +0x98 (capacity). `memcpy` into the parser header area at
   **+0xa4**:
   ```
   +0xa4 magic         +0xa8 cputype       +0xac cpusubtype    +0xb0 filetype
   +0xb4 ncmds         +0xb8 sizeofcmds    +0xbc flags         +0xc0 reserved (64-bit only)
   ```
   For 32-bit, +0xc0 is zeroed. If magic is 0xcefaedfe or 0xcffaedfe, all header dwords are
   byte-swapped and parser+0xa0 (endianness flag) = 1; otherwise +0xa0 = 0.
3. Reads `sizeofcmds` bytes of load commands after the header into the same vector; the total
   header+commands must fit the subfile size at +0x80.
4. Calls `FUN_140021180(parser, ..., ncmds, ...)` - the LC table validator.

## 8. Load-command table validation - FUN_140021180 @ 0x140021180

Walks the raw LC buffer (`+0x88` base, header size 0x1c or 0x20) up to ncmds, using the 32-bit
cmdsize of each command (endianness-corrected when +0xa0 is set) and checks, with precise messages:

- `cmdsize % 4 != 0` -> `"load command %u size not a multiple of 4\n"`
- command end past the end of sizeofcmds -> `"load command %u extends past end of load commands\n"`
- wraparound -> `"load command %u: cmdsize overflow"`
- zero cmdsize -> `"load command %u size zero (can't advance to next load commands)"`
- a leftover gap -> `"Inconsistent mh.sizeofcmds"`
- ncmds count vs sizeofcmds mismatch -> `"Inconsistent mh.ncmds %u"`

On success it fills the command-pointer vector at +0xc8 (base), +0xd0 (count), +0xd8 (capacity)
with one pointer per command (8-byte elements, `qvector_reserve`). Returns false on any violation.
These messages are printed through `FUN_140035690`, which is silent when the "quiet" argument is
set (dyld cache/kernelcache reuse).

## 9. LC dispatcher - FUN_140031c00 @ 0x140031c00

Iterates the command vector of section 8, reads cmd and cmdsize, byte-swaps each command's fields
when the file is swapped (+0xa0), and dispatches on the command number into a visitor object passed
by the caller (`param_2` = pointer to a local vtable pointer). Each visitor vtable slot receives a
normalized copy of the command fields. Mapping proved from the switch:

```
LC 0x01 LC_SEGMENT             -> FUN_140004070(cmd, end, visitor, endian)  (section 10)
LC 0x19 LC_SEGMENT_64          -> FUN_140004310(cmd, end, visitor, endian)
LC 0x02 LC_SYMTAB             -> vtable +0x10
LC 0x03 LC_SYMSEG             -> vtable +0x18
LC 0x04/0x05 THREAD/UNIXTHREAD-> vtable +0x20
LC 0x0b LC_DYSYMTAB           -> vtable +0x40   (copies the 0x50-byte dysymtab_command body)
LC 0x0c/0x0d                  -> generic 4-dword path
LC 0x1d LC_CODE_SIGNATURE     -> vtable +0xb0
LC 0x21 LC_ENCRYPTION_INFO    -> vtable +0xb8
LC 0x22 LC_DYLD_INFO          -> special path
LC 0x24/0x25 VERSION_MIN_*    -> special path
LC 0x2a LC_SOURCE_VERSION     -> vtable +0xe8
LC 0x2c LC_ENCRYPTION_INFO_64 -> vtable +0xc0
LC 0x80000023                -> vtable +0xd0
```

Bounds: `cmd_end > LC buffer end` or `cmd_end <= cmd` prints `"Inconsistency in load commands"` and
stops the walk. A `"Inconsistent number of tools %u in LC_BUILD_VERSION command"` message exists for
the LC_BUILD_VERSION tool list. The visitor's return value 2 means "stop", 1 means "stop with
failure", 0 continues.

The first visitor pass (`PTR_FUN_14003c310`) is mostly a stub table (`FUN_14000da80`) except the
encryption-info slots (+0xb8/+0xc0 = `FUN_140030930`): `FUN_140030930` sets state 2 when
cryptsize (+0xc) and cryptid (+0x10) are both non-zero.

## 10. LC_SEGMENT handler - FUN_140004070 @ 0x140004070 (32-bit layout)

Reads a `segment_command` (56 bytes), copies and byte-swaps (when endian flag set) the fields into a
local record:

```
+0x00 cmd/cmdsize qword
+0x08 segname[16]  (two qwords)
+0x18 vmaddr         +0x1c vmsize
+0x20 fileoff        +0x24 filesize
+0x28 maxprot        +0x2c initprot
+0x30 nsects         +0x34 flags
```

Section count check: sections are **0x44 bytes** each in the remaining command bytes; if
`nsects * 0x44` does not fit, it prompts
`"AUTOHIDE SESSION\nHIDECANCEL\n%s %I64u is incorrect, maximum possible value is %I64u%s"`
("number of sections") and any answer other than 1 is fatal (`FUN_14001dda0`).

It then calls `visitor[0x108/8]` (segment) and, for each section, `visitor[0x118/8]` with the 0x44-byte
section header copied to a local record (name/addr/size/offset/align/reloff/nreloc/flags/reserved1/
reserved2); `FUN_140027d20(record, 1)` performs the endianness swap. A section whose header would
cross the command end is zero-filled and stops the loop with `interr(0x4eac)` in the non-debugger
build. LC_SEGMENT_64 goes through the twin `FUN_140004310` (case 0x19 of the dispatcher).

### 10.2 Segment/section materialization - FUN_14001b840 @ 0x14001b840
Called from `FUN_14001a8f0` after the LC passes. It walks the segment list, including dyld-cache
mapping info (`FUN_140021c60`), runs a `PTR_FUN_14003c9d8` visitor pass, copies the segment map into
the loader netnode structures (`FUN_140005760`, `FUN_140007fa0`), then for every segment:

- validates size: `"%a: bad segment size %I64x"`,
- checks the subfile is at the expected load address: `"Subfile is not at the expected load address!"`,
- asks interactively `"AUTOHIDE DATABASE\nLoad segment '%s' (start 0x%08I64X, size 0x%08I64X)?"`
  (non-1 answer is fatal via `FUN_14001dda0`),
- handles vmsize 0 (`"segment: \"%s\" (vm: 0x%llx) has vmsize of 0, loading entire mapping"`) and
  subcache/mapping lookup failures (`"ERROR: segment: \"%s\" (vm: 0x%llx), couldn't find subcache for
  segment\n"` / `"... couldn't find mapping info for segment\n"`),
- creates the segment/sections via `FUN_14001e410` and related helpers (helper roles from call
  sites),
- validates the section count (`"Inconsistent section count (%zu vs %zu)"`), clamps oversized
  sections (`"The size of section (%I64x) is bigger then the size of segment (%a), adjusting it"`,
  fatal `"Cannot create section bigger then segment"`), and warns on bogus file offsets
  (`"AUTOHIDE REGISTRY\nThe input file has invalid section file offsets.\nUsually it means that it
  has been modified to hide its contents.\n"` plus the per-section
  `"0x%a: section file offset invalid: (%X; expected %I64X); possibly the file was modified to
  hinder analysis!\n"`),
- gives `__DATA_CONST`/`__OBJC_RO` special treatment (`FUN_140016950`) and handles
  `__BRANCH_STUBS`/`__BRANCH_GOTS` sections.
This is the function where Mach-O segments and sections become idb segments.

## 11. Symbols

### 11.1 Symbol loading orchestrator - FUN_14000aab0 @ 0x14000aab0
Prints "Loading symbols", builds a 0x28-byte element vector (first element zeroed: three qwords +
byte + padding), calls `FUN_14001cf90`, then:
- `FUN_140012210` (undefined symbols, 11.4) unless `param_2+0x154 == 1`;
- when `param_2+0x16c & 2`: a `PTR_FUN_14003cb30` visitor pass and `FUN_14000e370` (dSYM path
  builder: `qmakepath(".dSYM","Contents")` + "DWARF"/"Resources"/basename, then `FUN_140029010` to
  load the companion debug file);
- `FUN_14002c8e0` (11.2), `FUN_140014bd0` (11.3), `FUN_14002a350` (stubs, 11.5);
- relocations (section 12) unless `IDA_NORELOC` is set; unsupported CPU prints
  `"AUTOHIDE REGISTRY\nIDA does not yet support Mach-O relocation information for this CPU"`.
The 0x28-byte vector elements are destroyed at the end (vtable at +0x18, byte +0x20 decides
`(**(code **)*puVar2)(puVar2, 1)`).

### 11.2 Segment/symbol table walker - FUN_14002c8e0 @ 0x14002c8e0
The big symbol processor (allocates two 0x48-byte helper objects with `FUN_1400377fc`, opens a
netnode with `netnode_check(param_2, 0, 0)`, walks the symbol tree via `FUN_1400162c0`). It creates
an **"ABS"** segment with `add_segm_ex` at `(getinf(0x14) + 0xf) & ~0xf`, named from the 3-byte
constant at 0x14003efc4 ("ABS", optionally `:suffix`), allocates a selector
(`allocate_selector(0)`), and for each absolute symbol sets `set_name(ea, name, 0x401)`, writes the
symbol value with `put_dword`/`put_qword` (word size 4/8 from +0x88c), and records index -> EA in a
netnode (`netnode_supset`). `add_entry` is called for entry-point symbols. Undefined symbols go
through `FUN_14000cc80(..., "UNDEF")` (the "UNDEF" string is at 0x14003efc8). A user cancellation is
fatal: `"Cancelled by user"` (`FUN_14001dda0`).

### 11.3 DYSYMTAB indirect symbol table - FUN_140014bd0 @ 0x140014bd0
Runs a `PTR_FUN_14003d058` visitor over the commands; the LC_DYSYMTAB case (0xb) supplies
`indirectsymoff` and `nindirectsyms` (locals +0x50/+0x4c). Bounds-checked against the file size
(`parser+0x80`):
- offset past EOF -> warning `"indirect symbol table offset is past end of file\n"` (unless the
  quiet flag `parser+0x1e0 & 4` is set),
- offset + n*4 past EOF -> warning `"indirect symbol table extends past end of file\n"`, truncated
  to `(size - offset) >> 2`.
Reads n u32 entries into the vector at `param_2` via `FUN_1400049b0(..., "indirect symbol table
size", ...)` (stream read with message on short read), from the main stream or from the dyld image
object at `parser+0x200` (`FUN_1400136b0`). For swapped files every entry is byte-swapped (SIMD
pshufb path plus scalar tail).

### 11.4 Undefined symbols - FUN_140012210 @ 0x140012210
Builds a name buffer sized by `max(0x100, parser_symbol_node_count + 1)` (`param_3[0x27]` = +0x138),
reserves a netnode (`netnode_check(param_2, 0, 0, 1)`), walks symbols with
`PTR_FUN_14003efd0`/`PTR_FUN_14003efe8` visitors, and calls
`FUN_14000cc80(..., "UNDEF")` to materialize undefined symbols; records two result flags for the
caller (whether any undefined symbol was seen, and a state byte).

### 11.5 Stub/indirect binding - FUN_14002a350 @ 0x14002a350
Called with the parser, macho object, section vector and symbol vector. It binds indirect symbols
to stubs (`__stubs`, `__got`, lazy pointers). Its own diagnostics:
`"Can't use indirect symbols for (%.16s,%.16s) (size of stubs in reserved2 field is zero)"`,
`"entries extends past the end of the indirect symbol table\n"`,
`"entries start past the end of the indirect symbol table (reserved1 field greater than the table size)\n"`.
(Reached and message-checked; body not fully read.)

## 12. Relocations and postprocessing

### 12.1 Relocation visitor - FUN_140033ae0 @ 0x140033ae0
Invoked from `FUN_14000aab0` with visitor `PTR_FUN_140040e88` over the command vector when
`IDA_NORELOC` is unset and the CPU is supported. Counts and applies "Number of dynamic external
relocs", "Number of dynamic local relocs" and per-section relocations
(`qsnprintf(..., 0x50, "Number of relocs for section (%.16s,%.16s)", ...)`). Mach-O relocation
entries are processed through the visitor; the exact per-type arithmetic was not audited.

### 12.2 Postprocessing - FUN_140022b30 @ 0x140022b30
After the image is loaded:
- walks the string-literal ranges at ctx+0x578 and creates string literals
  (`get_max_strlit_length`, `create_strlit`, progress "Creating string literals (%a)" every 10000);
- walks the cfstring ranges at ctx+0x5a0 ("Creating cfstrings (%a)", `FUN_14000f980`);
- calls `FUN_140022e50`, `FUN_140023040`, `FUN_140023500`;
- walks the 6-qword range records at ctx+0x560 and renames section pointers with
  `FUN_140025560(ea, section_index, ..., index, flag)` ("Renaming section pointers (%a)"), using
  stride 4 or 8 depending on ctx+0x88c;
- finally `FUN_140026000("Postprocessing")` and `FUN_140009a70(ctx, ctx+0x5f0/0x5f8)`.
A user cancel (`callui(0x1b)`) aborts the remaining work.

## 13. Dyld shared cache - FUN_140017900 @ 0x140017900

Very large (1000+ lines). Confirmed behavior: it builds a stream over the cache file, parses the
dyld header through the same Mach-O machinery (`FUN_14001fbc0` on a 0xff-byte buffer, fatal
`"Failed to parse dyld header. The file may be corrupted or truncated."`), reads the architecture
string (e.g. "arm64_32") and calls `set_processor_type(FUN_14000af40(arch), 1)`, sets the 64-bit
flag ctx+0x88c, parses the image table with `FUN_140013790`, and for each cached image creates a
pseudo stream named "dyld_branch_island" and calls `FUN_14001a8f0` recursively (the same subfile
pipeline). It prints "Loading complete dyld cache" (quiet variant through `FUN_140026000`) and
creates segments with `add_segm_ex`. Detailed cache-header offsets were not audited here.

## 14. Kernelcache - FUN_140019bb0 @ 0x140019bb0

Very large. Confirmed behavior: constructs the parser (`FUN_1400061e0`), reads the magic, runs the
same fat/IMG4/Mach-O header dispatch (`FUN_14001f9b0` / `FUN_140020840`, fatal
`"failed to parse Mach-O header"`), parses the header with `FUN_140015110`, loads the subfile with
`FUN_140027580` (fatal `"Failed to initialize kernelcache"`), calls `FUN_14002abc0` and
`FUN_140027900`, creates segments with `add_segm_ex`, and relocates the embedded kext subfiles
("relocating subfile at %a to %a...\n", "error moving segment %a to %a: %s\n"). An interactive
question warns when kernel and kexts share one segment:
`"AUTOHIDE REGISTRY\nHIDECANCEL\nIDA has detected that the kernel and all kexts are linked together
in the same segment.\nThe analysis for a single kext is likely useless without the kernel.\nDo you
wish to continue?"`.

## 15. Parser object layout (0x208 bytes, FUN_1400061e0 @ 0x1400061e0)

Proved offsets (ctor writes plus use in sections 5-11):

```
+0x000 vtable PTR_FUN_14003bbd0
+0x008 get_eah()
+0x010 32-bit base candidate (init 0xffffffff)
+0x018 64-bit base candidate (init -1)
+0x020 active base              (set from +0x10 or +0x18 by FUN_140027580)
+0x028 dword word size 8        (set to 4 or 8 for the active subfile)
+0x02c byte enable flag        (init 1)
+0x030 input stream (qhandle wrapper)
+0x03c fat magic               +0x040 nfat_arch
+0x048 fat_arch vector base    +0x050 count   +0x058 capacity   (element 0x14)
+0x060 file/Mach-O offset      +0x068 compressed data offset
+0x070 byte comp-vs-bvx2
+0x078 selected subfile offset +0x080 selected subfile size / file size
+0x088 LC buffer base         +0x090 LC buffer count  +0x098 capacity
+0x0a0 byte byte-swapped      +0x0a1 byte 64-bit
+0x0a4 mach_header copy (8 dwords: magic, cputype, cpusubtype, filetype, ncmds, sizeofcmds,
       flags, reserved)
+0x0c8 LC pointer vector base  +0x0d0 count  +0x0d8 capacity
+0x0e0 vector (section/segment related, also used by the indirect-symbol reader)
+0x0f8 vector                 +0x138 symbol node count (param_3[0x27])
+0x158 vector                 +0x170 vector
+0x188 vector                 +0x1a0 vector
+0x1b8 ushort / +0x1ba byte / +0x1bc dword (command-pass state)
+0x1c0 qword -1 (entry EA state)
+0x1d0/+0x1d8/+0x1e0 dword flags (quiet bit 4 at +0x1e0)
+0x1c0/+0x1c8           +0x200 dyld image object pointer
```

## 16. Trap paths (fatals and warnings)

Fatal (call `FUN_14001dda0`, which never returns - the decompiler marks all its call sites
"Subroutine does not return"):

```
"The file is corrupt"                                       FUN_14001a8f0
"The file is apple-protected..." / "The file is iOS-encrypted..." (answer != 1)  FUN_14001a8f0
"failed to parse Mach-O header"                             FUN_140019bb0 (kernelcache)
"Failed to initialize kernelcache"                          FUN_140019bb0
"Failed to parse dyld header. The file may be corrupted or truncated."  FUN_140017900
"number of sections %I64u is incorrect..." (answer != 1)    FUN_140004070 (LC_SEGMENT)
"Number of ASN1 string bytes ... incorrect..." (answer != 1) FUN_140024ee0 (IMG4)
"Cancelled by user"                                         FUN_14002c8e0
interr(0x6b7), interr(0x4e25), interr(0x4e3a), interr(0x4eac), interr(0x4e86)  internal assertions
```

Non-fatal warnings (FUN_140017430 / FUN_140035690 / FUN_140026000):
`"Fat subfile %u is outside the file\n"`, `"Fat subfile %u is truncated\n"`,
`"Inconsistency in load commands"`, `"load command %u ..."` family, `"Inconsistent mh.sizeofcmds"`,
`"Inconsistent mh.ncmds %u"`, `"Inconsistent number of tools %u in LC_BUILD_VERSION command"`,
`"indirect symbol table offset/extents past end of file"`, `"Can't use indirect symbols for
(%.16s,%.16s) ..."`, `"... extends past the end of the indirect symbol table\n"`,
`"IDA does not yet support Mach-O relocation information for this CPU"`,
`"new platform \"%s\" (%u) doesn't match previous one \"%s\" (%llu)\n"`,
`"skipping invalid subfile.\n"`, `"Relocation processsing skipped.\n"`.

## 17. Confidence and limitations

- All addresses, offsets and messages above were read from the decompilation of this exact DLL in
  the private project; the LDSC and vtable dumps are direct memory reads.
- Function names are Ghidra defaults; field names are descriptive labels, not original names.
- The Mach-O structural interpretation (mach_header/mach_header_64 at +0xa4, fat_arch 0x14 with
  offset at +8 and size at +0xc, 0x44-byte section record in the 32-bit segment handler) follows
  from the size arithmetic and field ordering in the code, not from an external header file.
- `FUN_14002a350` (stubs) and `FUN_140033ae0` (relocations) were reached and their own messages
  checked, but their full bodies were not audited. The dyld-cache and kernelcache loaders
  (FUN_140017900 / FUN_140019bb0) were summarized at the proven pipeline level, not line by line.
- The exact meaning of a few context fields (ctx+0x558 flags, parser +0x10/+0x18 base candidates,
  accept's `obj+0x16` check) is stated only as observed use.
