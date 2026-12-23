## Update: report extended from F237 to F592 (all findings below are in the report with evidence files under ida-re/evidence/)

### Coverage milestones
- **ida.dll export coverage: 1897/1897 (100%)** - every exported name has dedicated decompilation evidence (coverage_now.py: 0 remaining). This was ~1,100 when the issue was filed.
- **ida.exe**: fully imported and analyzed (17,896 procedures).
- **Shipped DLL inventory: complete at 187 DLLs** (earlier count was 69): 69 procs, 51 plugins, 39 loaders, 18 at the install root, plus subfolders. Full list with sizes/versions at ida-re/evidence/dll-inventory.tsv.
- **Processor modules: 69/69 LPH descriptors documented**, plus 30+ resolved main tables and deep init chains/decoders for many ISAs.
- **Loaders: all 39 LDSC descriptor tables documented**, all callback bodies documented, and core LOAD chains for ELF, PE, Mach-O, COFF, DEX and OMF.
- **ida32.dll vs ida.dll: 539 unique exports directly compared** (of ~1896), with 7 demonstrated logic differences.
- **Hex decompiler API**: the 625-opcode hexdsp dispatcher decoded and ALL 48 opcode families characterized (full map at ida-re/evidence/hexdispatch-w2-opcode-map.txt).

### .i64 database format (closed end to end)
- Identity field (file +0x5d): a per-database RANDOM value from CryptGenRandom (gen_rand_buf), cached at db_file_obj+0xf0, written back on save; consumed by build_snapshot_tree to match sibling <db>_*.i64 files. Not a GUID, not time-based.
- Checksums: md5 and sha256 info fields ARE consumed (FUN_100039eb0 = IDC retrieve_input_file_md5, FUN_100039fc0, FUN_10004f590, FUN_10037bb70); crc32 has NO reader; validate_idb checks no checksum at all; the "CRC32 mismatch" prompt belongs to the packed-container trailer check.
- Header: constructor resolved (magic, 0xaabbccdd marker, 0x38e version word, 16-byte identity); +0x22/+0x2a are bytes of the id0/id1 component sizes at +0x21/+0x29; header extent 0xed + sum(component sizes) + 4 = file size in all five real samples.
- B-tree page model documented field by field: 6-byte header (u32 level/leaf, u16 count), 6-byte slots from +6, max key 0x204, 0x20-byte cursor entries - and NO per-page checksum (verified, not inferred).

### Hex-Rays decompiler
- Registration chain: PLUGIN init -> gate -> registration -> set_hexdsp(FUN_18022da10); state object (0x5a8), decompiler core (0xee0, internal name HEXX64), pseudocode view (0x19f0), microcode view (0x850).
- Dispatcher: one switch over 628 dword RVA entries at 0x180232560 (opcodes 0..0x273), 13-opcode family grouping. All 48 families documented by behavior (e.g. rangeset, argloc, tinfo_t, mop_t/minsn_t, ctree/cexpr/cinsn, mba_t/mblock_t, type-editor service netnode tags 'c','d','f','i','l','u').

### Loaders (exact constants)
- ELF: accept/load/save roles corrected; 50+ function core chain (ehdr, PHT/SHT, PT_LOAD/INTERP/TLS/NOTE, dynamic, symbols/versions, REL/RELA, notes, writer; netnodes $ elfnode/$ got/$ IDALDR).
- PE: LDSC slots proven to be the "$ PE header"/"$ cli" netnodes and the cookie seed; the 0xf8 normalized NT header IS what is stored in the netnode; TE/.NET/UniLink support; 40+ functions (imports, exports, relocs, TLS, load config).
- Mach-O: fat/IMG4/IM4P DER unwrap, LC dispatch, segment materializer, dyld-cache and kernelcache loaders; 30+ functions.
- COFF: 0x1d0 context layout, 0x4c section and 0x18 symbol records, XCOFF parsers, machine tables.
- DEX: validator (0x70 header, ODEX), 21-type map_list, materializer; the DEX checksum/signature are annotated but NOT verified.
- OMF: three-pass load body, 0x40 record objects, THEADR/SEGDEF/GRPDEF/PUBDEF/FIXUPP/LEDATA/COMDAT handlers, 30+ functions.
- Others: NE (MZ-stub -> NE), DOS, SNES, RT-11, XBE ("XBEH"), minidump, w32run, PEF (big-endian field swaps), EPOC (0x9c header), AIF, HP SOM (XOR header checksum - one of the few loaders that verifies a checksum), MAS (magic 0x1489), GEOS (two magics), PSX ("SCE EXE"/"PS-X EXE"/BIOS MIPS signature), QNX, NLM, OS9, PILOT, DEX, WASM (section walker, 12 section readers, 42 functions).

### Processor modules
- LPH invariants across all 69: version 0x384 in LPH[0], LPH[2] = instruction-unit width pair (8/8 default; 0xc PIC; 0x10 AVR/PIC16/UNSP/OAKDSP/TMS320C; 0x18 DSP56K/AD218X; 0x20 TMS320C3), LPH[1] family capability mask, LPH[3] data pointer.
- The LPH[6] init is gated by a shared selector 0x59 - now confirmed on 57+ modules (correction: an earlier entry called it an ARM processor id).
- Notify-code convention: 0xb = operand apply in most modules; high codes 0x7xx/0xbxx show a wide bitfield space.
- Main tables resolved for 30+ modules; procs objects are {notify, deleting destructor} (confirmed x86, MIPS, z80). State objects span 0x80 (S390/sam8) to 0x102a8 (java).
- Full decoders reached for z80, s390, riscv, hppa (PA-RISC), tms320c1/c5, m32r, 78k0, mc6812, i960 and others.
- A dense trap map of the 0x27xx/0x28xx assertion codes.

### ida32 vs ida64 (539 compared)
- Width-only by construction in almost all cases (4- vs 8-byte EAs, kernel-global -0xc0 shift, inf table -0x58, struct shrinks).
- 7 logic differences: init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name, get_loader_name_from_dll. Three of them are one coherent family: the 32-bit build strips a trailing "32" from module/loader names - a deliberate normalization, asm-confirmed.

### Corrections recorded in the report (kept in place, not deleted)
- F325/F327/F437/F438/F514/F518/F527/F568: many "separate vtables" are INTERIOR views of one code bank (confirmed in dwarf, ARM, x86, hexmips, MIPS, AVR); procs sub-views also come as {handler, data} pair lists.
- F369: the 0x59 selector is shared across ISAs, not an ARM id.
- F380: ELF LDSC roles are [1]=accept, [2]=load, [3]=save.
- F413: sbn's slot [1] is a jump thunk (code), not data.
- F465: page-8 is the page size, not a page id; slot base is +6.
- F571/F578: decompile file names now carry the program name, because identical export/address specs across DLLs previously overwrote each other (e.g. 0x180003d70 in swift.dll is a destructor while rust.dll's is a demangler loader). Prefer ghidra-*.log evidence for numeric-spec findings made before the fix.

### Tooling added
- DumpQwords.java (memory dump with symbol resolution and name lookup) - used to resolve dozens of vtables.
- DecompileSelected.java now suffixes output with the program name.

### What remains open (honest limits)
- 1,300+ ida32 exports still uncompared (each round adds ~8).
- Processor module bodies are documented at 2-4 levels for many ISAs but not exhaustively.
- Third-party/Qt runtime DLLs (Qt6, PySide6, libclang, libz3) are inventory-only by scope.
- The 120-worker zerg run from Dec 22 (zerg-20261222060908) produced 0 output files - the free-model quota was exhausted; direct subagent spawns have since produced all the waves above.

Report: ida-re/report/ida-pro-reverse-engineering.md (F1-F592, no missing or duplicate F-numbers).
