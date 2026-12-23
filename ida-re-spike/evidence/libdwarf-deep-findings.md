# libdwarf.dll - function-level coverage (deep pass)

Worker: @libdwarf-deep. Private Ghidra 12.2 project: `zerg-work/libdwarf-deep` (project `libdwarf-deep`, imported with `-noanalysis`, 8 GB heap). Shared projects were not touched.

- Target: `C:\Program Files\IDA Professional 9.3\libdwarf.dll` (PE64, image base 0x180000000).
- Decompiler: `ida-re/tools/ghidra-scripts/DecompileSelected.java` by export name; raw output kept in `zerg-work/libdwarf-deep/decomp/`.
- Export source: PE export table read with `objdump -p`.

## 1. Export-family map

345 export-table entries, **344 unique names** (`dwarf_get_CHILDREN_name` is listed twice). All exports are `dwarf_*`; no data exports. Families below are a partition of the 344 unique names (first-match assignment, specific families before the name-table family).

| family | count | representative members |
|---|---|---|
| init-finish-session | 43 | dwarf_init_b, dwarf_init_path, dwarf_object_init_b, dwarf_object_finish, dwarf_finish, dwarf_set_* |
| name-tables | 43 | dwarf_get_TAG_name, dwarf_get_AT_name, dwarf_get_FORM_name, dwarf_get_OP_name, dwarf_lvn_* |
| frames-cfi | 35 | dwarf_get_fde_list, dwarf_get_fde_info_for_reg3_c, dwarf_get_cie_info_b, dwarf_set_frame_* |
| attributes-forms | 32 | dwarf_attr, dwarf_attrlist, dwarf_formstring, dwarf_formudata, dwarf_whatattr, dwarf_hasattr |
| line-tables | 31 | dwarf_srclines_b, dwarf_srcfiles, dwarf_lineno, dwarf_lineaddr, dwarf_print_lines |
| die | 29 | dwarf_siblingof_b, dwarf_child, dwarf_offdie_b, dwarf_dieoffset, dwarf_tag, dwarf_diename |
| macro-info | 14 | dwarf_get_macro_context, dwarf_get_macro_details, dwarf_macro_operands_table |
| gdbindex | 14 | dwarf_gdbindex_header, dwarf_gdbindex_culist_array, dwarf_gdbindex_symboltable_entry |
| str-offsets-str-addr | 13 | dwarf_get_str, dwarf_debug_addr_by_index, dwarf_next_str_offsets_table |
| loclists | 12 | dwarf_get_loclist_c, dwarf_get_locdesc_entry_d, dwarf_load_loclists, dwarf_get_rnglist_* |
| ranges-rnglists | 12 | dwarf_get_ranges_b, dwarf_get_rnglist_rle, dwarf_load_rnglists, dwarf_get_rnglists_entry_fields_a |
| leb128-crc-utility | 11 | dwarf_crc32, dwarf_decode_leb128, dwarf_encode_signed_leb128, dwarf_uncompress_integer_block_a |
| dnames | 10 | dwarf_dnames_header, dwarf_dnames_name, dwarf_dnames_sizes |
| error-handling | 8 | dwarf_errmsg, dwarf_errno, dwarf_insert_harmless_error, dwarf_dealloc_error |
| pubnames-globals | 8 | dwarf_get_globals, dwarf_get_pubtypes, dwarf_globname, dwarf_globals_by_type |
| xu-index | 6 | dwarf_get_xu_index_header, dwarf_get_xu_hash_entry, dwarf_dealloc_xu_header |
| cu-header | 6 | dwarf_next_cu_header_d, dwarf_next_cu_header_e, dwarf_cu_header_basics |
| abbrev | 5 | dwarf_get_abbrev, dwarf_get_abbrev_entry_b, dwarf_get_abbrev_tag |
| aranges | 5 | dwarf_get_aranges, dwarf_get_arange, dwarf_get_arange_info_b |
| gnu-index | 4 | dwarf_get_gnu_index_head, dwarf_get_gnu_index_block, dwarf_gnu_index_dealloc |
| misc-other | 2 | dwarf_dealloc, dwarf_dealloc_uncompressed_block |
| debug-sup | 1 | dwarf_get_debug_sup |

Full per-family name list: appendix A.

## 2. Shared invariants (from decompiled bodies)

- **Debug-context magic**: `Dwarf_Debug` (Dbg) starts with `0xebfdebfd` at +0x0. Nearly every API validates `*dbg == 0xebfdebfd` before doing work; failure raises error code `0x51` (with a message string) or, in rare paths, calls the print/abort helper `FUN_180002720`.
- **Error object**: `Dwarf_Error` = {+0x0 code (qword), +0x8 message string pointer}. `dwarf_errmsg` returns err[8] if set, otherwise indexes a static string table entry `code*0x6f` (max code 0x1fd) from `&UNK_1800670f0`; NULL -> "no error" string, out-of-range -> generic unknown-error string.
- **Error construction**: `FUN_1800118b0(dbg, err, code)` = static message by code; `FUN_180011a10(dbg, err, code, msg)` = caller-formatted message. Return convention is libdwarf's: 0 = OK, 1 = error, -1 (0xffffffff) = no entry.
- **Allocator**: `FUN_180002820(dbg, size_units, count)`. Allocations used by CU/attribute structures carry a tracking header: magic `0xfeadbeef` at node-0x10, size at node-0x8, tag `0x20` (short) at node-6; `dwarf_finish` unlinks and frees the header (node-0x10).
- **Dbg layout highlights**: +0x20 tied Dbg (set by dwarf_set_tied_dbg, used for cross-Dbg fallback in CU/loc/string paths); +0x40 fd, +0x44 file-open flag, +0x50 path string, +0xf0 file size; +0xc8 section-group number; +0x68/+0x98 CU list heads (one per section kind); +0x168/+0x170 info section base/size, +0x250/+0x258 types section base/size; +0x2058/+0x2060 .debug_frame/.eh_frame pointers; +0x2078..+0x2098 frame-rule defaults (0x3001, 0xbd, 0x3002, 0x3001, 0x3000); +0x2a18 4-entry table; +0x2a58 FILE*; +0x40d endian copy-function pointer.
- **Section table**: repeated entries at `0x168 + i*0xE8`: +0 section base, +0x28/+0x30/+0x38 cleared on finish, +0x44 int ownership flag, +0x6B byte flag (free section base only when both set).
- **CU context** (pointed to by DIE+0x10): +0x0 Dbg, +0x8, +0x10 offset-size byte, +0x11 address-size byte, +0x12 version (u16), +0x20 address size, +0x220 ranges base, +0x270 abbrev context, +0x280 next CU, +0x288 is_info int, +0x28c type-signature/version-dependent u16.
- **Dwarf_Die**: +0x8 offset holder, +0x10 CU context.
- **Dwarf_Attribute** (0x38-byte node, allocated with `FUN_180002820(dbg,10,1)`): +0x00 at (u16), +0x02 form (u16), +0x04 direct form (u16), +0x08 CU context, +0x10 offset/value, +0x18 block/exprloc value, +0x20 Dbg, +0x28 Dwarf_Die, +0x30 next attribute (linked list).

## 3. Documented functions (19)

### dwarf_init_b @ 0x18001ec70 (init path)
- Role: section-group-aware entry point behind dwarf_init_path*/object init.
- Behavior: rejects NULL out-parameter (error 0x1d1, returns 1). Calls object classifier `FUN_18003c6f0(obj, &kind, &x, &y, 0, &obj2, &z)`; return -1 propagates, 1 -> error 0x19c. Dispatch on kind: 1 -> `FUN_180010b70` (single object), 3 -> `FUN_18003dd70`, 2/5 -> `FUN_180032090` (archive/group path); other kinds -> error 0x19c. All dispatchers get `&UNK_180064bac` (plugin hook table) and the Dbg/error out-params. On success (0) calls the global callback `_UNK_18008c528(dbg, &UNK_1800786b0, err)`.
- Trap paths: kind mismatch 0x19c; NULL argument 0x1d1; classifier failure returns its code.

### dwarf_object_init_b @ 0x180024de0 (object init)
- Role: build a Dbg for an opened object (the core allocator/initializer).
- Behavior: validates out-param (0x1d1). Gets object size through the access vtable: `(*(access[1]+0x20))(*access)`, allocates via `FUN_180002940(size)`, checks magic `0xebfdebfd`; bad/NULL -> free + error 0x17. Fills: [0x1e]=size, [6]=param2, [7]=param3, [0x40f..0x413]=0x3001,0xbd,0x3002,0x3001,0x3000, [2]=self, [3]=self, [4]=0, [5]=self, [1]=access, u32 at 0xc8=group number. Calls `FUN_1800238f0` (section/group setup). If the frame sections exist ([0x35e]=0x1af0 / [0x37b]=0x1bd8), loops i=0..1 calling `_UNK_18008c588` (section loader) and stores results at [0x40b]/[0x40c]. Initializes `FUN_180023310(Dbg+0x543, 4)`. Outputs Dbg on success.
- Trap paths: magic mismatch 0x17; setup failure -> `FUN_180001c50` (Dbg dealloc) + error transfer from thread-local via `FUN_18004b400/180049e00/18004b540` string buffer (error code path preserves the inner error, returns -1).

### dwarf_finish @ 0x18001eb70 (teardown)
- Role: destroy Dbg and everything cached in it.
- Behavior: magic check (else `FUN_180002720`, return 0). Calls access-destroy vtable `(*(access[1]+0x48))()` for recognized access kinds (`*access[0]` char in a small switch). Closes fd (`func_0x180048a50(fd)`) if +0x44 set; frees path (+0x50). Runs `FUN_180023290` (deinit of the +0x2a18 table). Frees frame sections [0x40b]/[0x40c] via `_UNK_18008c430`, fclose of +0x2a58 FILE*. Walks CU chains at +0x70 and +0xa0: per node, tears down abbrev context at +0x270 (`FUN_18004d0d0`), unlinks next at +0x280, and frees the tracked header (validates 0xfeadbeef marker / tag 0x20; alternate free path `FUN_180002a60` when magic already gone). Then repeats a per-section cleanup pattern for 20+ sections (stride 0xE8 from 0x168): if entry[+0x44]==1 && entry[+0x6B]!=0 free(entry[0]); clear three qwords.

### dwarf_next_cu_header_d @ 0x18000b650 (CU iteration)
- Role: iterate .debug_info (is_info=1) or .debug_types (is_info=0) CU headers.
- Behavior: magic check -> error 0x51. Picks CU list head at Dbg+0x68 (info) / +0x98 (types), section base/size at +0x168/+0x170 or +0x250/+0x258. `FUN_180008db0` ensures a header exists; computes CU length from header bytes (+0x10 offset size, +0x11 addr size, +8, +0x48). `func_0x18004e1e0` gives current section offset; if offset+length < size: `func_0x180008c10` reads/creates the CU context, `FUN_1800088c0` parses it. Outputs: +8 cu offset, +0x12 version, +0x18 abbrev offset, +0x20 addr size, +0x10 offset size, +0x11 addr size, +0x28c, +0x60, +0x52, and the DIE offset range. Cross-checks tied Dbg (Dbg+0x20): if tied->[0x20]==tied, `FUN_180043660` validates; on error the error object is freed and cleared.
- Trap paths: no more CUs -> *head=0, return -1. Bad magic 0x51.

### dwarf_siblingof_b @ 0x18000bfe0 (DIE traversal)
- Role: sibling DIE of a given DIE (or first CU DIE when NULL).
- Behavior: magic check -> 0x51. With NULL DIE, starts from Dbg+0x68/+0x98 (info/types) per is_info. With a DIE: takes CU context = die[0x10]; NULL -> error 0x68; validates CU[0] (Dbg) magic else 0x51 with a different message; is_info = CU[0x288] (int). Delegates to `FUN_18000a450(dbg, die, cu, is_info, out, err)`.

### dwarf_attr @ 0x180043a00 (attribute lookup)
- Role: fetch one attribute (by AT number) of a DIE into a Dwarf_Attribute.
- Behavior: CU = die[0x10] (NULL -> 0x68); magic check via CU[0]. `FUN_18004d1a0(cu, *(die[8]), &abbrev_entry, &form, err)` resolves the DIE's abbrev entry. If abbrev[0x48]==0, resolves implicit data via `FUN_180011e10(cu, abbrev[0x28], dbg[0x340]+dbg[0x338], ...)`. If abbrev[0x50]==0 -> `FUN_1800437d0(dbg, msg, err)` + 1. `FUN_180042dd0(die, at, &form_out, &off, &val, err)` returns 1 error, -1 no-such-attribute (DW_DLV_NO_ENTRY). Allocates 10-unit node and fills the Dwarf_Attribute (offsets in section 2). Allocation failure -> error 0x3e.

### dwarf_attrlist @ 0x180043c90 (attribute list)
- Role: build the linked list of all attributes of a DIE.
- Behavior: validates die and CU (0x34 / 0x68 / 0x51). Computes CU DIE end from cu[+0x10]/[+0x11]/[+8]/[+9]/[+1] + section size. Resolves abbrev via `FUN_18004d1a0`; no entry -> formatted error 0x18a. Verifies DIE body range with `_UNK_18008c420` (section read) -> error 0x70 on failure. Iterates abbrev attr count (abbrev[0x30]): name = abbrev[0x48][i], form = abbrev[0x50][i], implicit const = abbrev[0x58][i]. AT > 0x3fff -> error 0x1c3. Form 0x21 (DW_FORM_implicit_const) takes value directly. `func_0x18004e5f0(form, at)` validates form/attr combination -> 0x141. DW_FORM_indirect (0x16) is resolved through `FUN_18004de00` and re-validated. Each attribute: `FUN_18004d6b0` computes form size/consumes DIE data; nodes are chained through +0x30. Finally allocates the pointer array `FUN_180002820(dbg,0xf,count)` and copies node pointers; returns 0, array and count. Empty list returns -1 (0xffffffff).

### dwarf_formstring @ 0x1800153e0 (attribute value decoding)
- Role: get string value of a Dwarf_Attribute.
- Behavior: attr[8] = CU context; NULL -> 0x73. Magic check on CU[0]; CU[0] must equal attr[0x20] (Dbg) else error 0x75. Computes the DIE's section window from cu fields and section base/size. Switch on attr->form (attr+2): DW_FORM_string (8) validated with `FUN_18004cec0` (in-section string) -> out pointer; forms 0x1a/0x1d/0x1f/0x25/0x26/0x27/0x28/0xe read strp index via endian copy callback `dbg[0x40d]` with overflow checks (0x14b if base+size wraps, 0x14b/0x14b style bounds errors); 0x1f02/0x1f21 are strx forms routed through `FUN_180013a70` (str_offsets) with tied-Dbg fallback (Dbg+0x20), then `FUN_18004cec0` or direct offset into the string section (0x133/0x134 bounds). Other forms -> 0x147. Final string resolution `FUN_180012b60(dbg, form, value, &str, err)`.

### dwarf_get_abbrev_entry_b @ 0x180001840 (abbrev table)
- Role: read the n-th abbrev entry of a CU's abbrev table.
- Behavior: validates abbrev context, Dbg magic at ctx[0x20] (0x51 if bad). Table bounds = dbg[0x67]+dbg[0x68] (0x338/0x340 - same base used elsewhere). Walks entries with `_UNK_18008c420` (read uleb128) from ctx[0x18] (or cached ctx[0x40]/[0x48]); per entry reads code, tag, children flag; if form is DW_FORM_implicit_const (0x21) reads a sleb128 value via `_UNK_18008c428`. Validates AT/form when requested (`func_0x18004e5f0`) -> 0x141; overlong name -> 0x1c3; read failures -> 0x149/0x6d. Outputs tag, children, name, form, implicit value, offset (uStackX_8 - dbg[0x67]); caches ctx[0x40]=offset, ctx[0x48]=remaining index. Index beyond table -> -1.

### dwarf_srclines_b @ 0x180029a20 (line tables)
- Role: build a Dwarf_Line_Context for a DIE.
- Behavior: thin wrapper over `FUN_180026550(dbg, 1, die, &version, &linebuf, &tmp1, &count1, &tmp2, &count2, 0, 1, err)`; on success sets linebuf[4]=1 (single-table marker) and returns table count = (count1!=0)+(count2!=0) (1 or 2), version through param_3.

### dwarf_get_fde_info_for_reg3_c @ 0x18001d1b0 (CFI row rule)
- Role: per-register rule from an FDE row at a PC, with a 1-row cache.
- Behavior: Fde object: +0x50 Dbg (magic check -> 0x5d), +0xc0 CFA out, +0x108 rows array, +0x110 row ptr, +0x120 cached pc, +0x128 cache valid. If cached pc matches, reuse. Else `FUN_18001dc40(dbg, &fde[0xc0], dbg[0x410] /*table size 0xbd*/, err)` initializes the table, then `FUN_18001ba60(fde, pc, &fde[0xc0], dbg[0x411], ...)` executes CFI instructions up to PC. If table_column >= 0xbd -> error 0x60. Row stride 0x40: +0 regnum (signed char), +1 u8 flag, +8 and +0x10 values, +0x20 16-byte block, +0x30 16-byte block.

### dwarf_get_loclist_c @ 0x18002e640 (location lists)
- Role: parse a location-list attribute into entries.
- Behavior: param_1 = loc head (ushort*): +8 = CU context (NULL -> 0x73); CU[0] magic -> 0x51. `_UNK_18008c490(head,&kind,err)` fills the DWARF5 LLE kind. Dispatching on kind (3,4,9,0xa,0x18 accepted as legacy; 6,7 version-gated 2..3; 0x17 version-gated 4/5 with rnglists check CU[0x168]; 0x22 requires version 5) else internal selector 99. For 0x22/0x17 preloads via `_UNK_18008c5b0`. Validates/loads .debug_loclists or .debug_loc at CU+0x1a6*8=0xd30 via `FUN_180023760` (Dbg+0x1a6 qwords = loclists section), with tied-Dbg fallback (Dbg+0x20) and cycle checks. Then a big switch on kind computes entry fields (offset pairs, address ranges, expressions) with bounds checks against section size.

### dwarf_get_ranges_b @ 0x180045c90 (range lists)
- Role: parse .debug_ranges / .debug_rnglists for an offset (or DIE-relative offset).
- Behavior: magic check -> 0x51. Default addr size = byte at Dbg+0x118 (param_1+0x23 as byte). If a DIE is given, uses cu = die[0x10] (NULL -> 0x68); if cu version (+0x28c) != 4, adds cu[0x220] (ranges base), addr size = cu[0x20]. Loads ranges via `FUN_180023760(Dbg, Dbg+0x2e5*8, err)` (section at 0x1728/0x1730), tied-Dbg fallback with cycle checks. Offset >= section size -> -1; base-address overflow -> error 0xce. Iterates range pairs using the endian read callback, building a heap list of entries (free on error), with 0x14b bounds errors and 0xd0 for bad terminators.

### dwarf_get_aranges @ 0x180003d00 (aranges)
- Role: load the .debug_aranges table into an array.
- Behavior: magic check -> 0x51. `FUN_180023760(dbg, dbg+0x6d8, err)` loads the section (Dbg+0xdb qwords), `FUN_18004e200` validates. `FUN_180003020` parses into a heap node list + count. On success allocates `FUN_180002820(dbg,0xf,count)` array, copies each node's entry, frees nodes (size 0x1f). Empty -> -1. Alloc failure -> 0x3e after freeing partial list.

### dwarf_get_macro_context @ 0x180034290 (macros)
- Role: thin wrapper: `FUN_1800334b0(dbg, 0, 0, ...)` - same engine as dwarf_get_macro_context_by_offset; first two extra args are offset=0 and is_primary=0.

### dwarf_errmsg @ 0x180011bb0 (errors)
- Role: message for a Dwarf_Error (see section 2). NULL -> static "no error" string; err[8] if set; else static table base `&UNK_1800670f0 + code*0x6f` for code < 0x1fe; else generic unknown error.

### dwarf_get_TAG_name @ 0x18003b490 (name table)
- Role: DW_TAG -> static string. Large switch (v2-v5 tags, vendor/user ranges 0x4080, 0x4081...). Returns 0 with *param_2 = string, or -1 (no entry) leaving *param_2 unset. Same shape for the other 42 name-table exports (each a generated switch over its constant class).

### dwarf_get_xu_index_header @ 0x18004fc60 (package index)
- Role: parse .debug_cu_index / .debug_tu_index header.
- Behavior: magic check -> 0x51; NULL name/out -> 0x10c. Accepts exactly "cu"/"tu" (else 0x10c). Section descriptor at Dbg+0x1ae8 (cu) or +0x1bd0 (tu): +0 ptr, +8 size; size==0 -> -1; loads via `FUN_180023760` if needed. Reads dwords with the endian callback Dbg[0x40d]: version (rejects outside 2..5), section count (<= 8), slot count, then array-length consistency checks against section size (errors 0x10e/0x14b/0x159). Allocates a 0x38-unit header object: +0 Dbg, +8 section ptr, +0x10 size, +0x18 version, +0x20 section count, +0x28 slot count, +0x30 column-offset start, +0x40 column sizes start, +0x48 second half, +0x58 end of hashes, +0x60 per-column index array (dword each, validated <= 8), +0x84 "cu"/"tu" string, +0x88... outputs: *param_3=object, *param_4..8 = obj[3],[4],[5],[6],[0x11].

### dwarf_crc32 @ 0x180003fa0 (utility)
- Role: CRC32 of the whole underlying file (used for .gnu_debuglink verification).
- Behavior: magic check -> 0x51. Requires crc out != NULL, Dbg+0x44 file-open flag set and fd (int at +0x40) >= 0, else -1. File size from Dbg+0xf0 (lseek end if zero); size < 0x1f5 -> -1 (file too small to be a valid debug file). Seeks to 0, reads in 10000-byte chunks with `FUN_180048a70`, accumulates CRC with `_UNK_18008c440(buf, len, crc)` (zlib-style crc32), writes *crc, returns 0. malloc failure -> 0x3e; read failure -> 0x1a3.

## 4. Error-code index seen in decompiled bodies

0x17 (bad object/magic), 0x34 (argument), 0x3e (alloc failure), 0x51 (not a valid Dbg), 0x5c/0x5d (Fde bad), 0x60 (frame register column out of range), 0x68 (no CU context), 0x6d/0x6e (abbrev offset), 0x70 (section read), 0x73/0x75 (attribute/CU mismatch), 0x119, 0x133/0x134 (str-offset bounds), 0x141 (attr/form mismatch), 0x147 (form unsupported for string), 0x149 (abbrev read), 0x14b (offset overflow), 0x18a (abbrev not found), 0x19c (unsupported object kind), 0x1a2/0x1a3 (lseek/read failure), 0x1c3 (attr/form number too big), 0x1d1 (NULL argument).

## 5. Notes and limits

- Import was done with `-noanalysis` per the brief; the decompiler created function bodies on demand for the requested exports only. No thunks or library identification were applied, so callee names are Ghidra FUN_* labels; the indirect calls resolve through global function-pointer tables (`_UNK_18008c4xx`), which are the DLL's CRT/allocator/zlib indirection slots.
- Only 19 of 344 exports were decompiled here; the family map covers all 344. The name-table family (43 exports) and gdbindex/dnames families are mechanical parsers of the same style as dwarf_get_TAG_name.
- All addresses are file virtual addresses with image base 0x180000000.

## Appendix A - full family assignment (344 unique exports)

See `zerg-work/libdwarf-deep/family_appendix.txt` for the machine-generated list; content:

- **init-finish-session** (43): dwarf_add_debuglink_global_path, dwarf_cmdline_options, dwarf_finish, dwarf_get_address_size, dwarf_get_endian_copy_function, dwarf_get_mmap_count, dwarf_get_offset_size, dwarf_get_section_count, dwarf_get_section_info_by_index, dwarf_get_section_info_by_index_a, dwarf_get_section_info_by_name_a, dwarf_get_section_max_offsets_d, dwarf_get_tied_dbg, dwarf_get_universalbinary_count, dwarf_get_version_of_die, dwarf_gnu_debuglink, dwarf_init_b, dwarf_init_path, dwarf_init_path_a, dwarf_init_path_dl, dwarf_init_path_dl_a, dwarf_library_allow_dup_attr, dwarf_machine_architecture, dwarf_machine_architecture_a, dwarf_object_detector_fd, dwarf_object_detector_path_b, dwarf_object_detector_path_dSYM, dwarf_object_finish, dwarf_object_init_b, dwarf_package_version, dwarf_record_cmdline_options, dwarf_register_printf_callback, dwarf_sec_group_map, dwarf_sec_group_sizes, dwarf_set_de_alloc_flag, dwarf_set_default_address_size, dwarf_set_load_preference, dwarf_set_reloc_application, dwarf_set_stringcheck, dwarf_set_tied_dbg, dwarf_srclang, dwarf_srclanglname, dwarf_suppress_debuglink_crc
- **name-tables** (43): dwarf_get_ACCESS_name, dwarf_get_ADDR_name, dwarf_get_AT_name, dwarf_get_ATCF_name, dwarf_get_ATE_name, dwarf_get_CC_name, dwarf_get_CFA_name, dwarf_get_CHILDREN_name, dwarf_get_DEFAULTED_name, dwarf_get_DS_name, dwarf_get_DSC_name, dwarf_get_EH_name, dwarf_get_END_name, dwarf_get_FORM_name, dwarf_get_GNUIKIND_name, dwarf_get_GNUIVIS_name, dwarf_get_ID_name, dwarf_get_IDX_name, dwarf_get_INL_name, dwarf_get_ISA_name, dwarf_get_LANG_name, dwarf_get_LLE_name, dwarf_get_LLEX_name, dwarf_get_LNAME_name, dwarf_get_LNCT_name, dwarf_get_LNE_name, dwarf_get_LNS_name, dwarf_get_MACINFO_name, dwarf_get_OP_name, dwarf_get_ORD_name, dwarf_get_real_section_name, dwarf_get_RLE_name, dwarf_get_SECT_name, dwarf_get_section_info_by_name, dwarf_get_TAG_name, dwarf_get_UT_name, dwarf_get_VIRTUALITY_name, dwarf_get_VIS_name, dwarf_language_version_data, dwarf_language_version_string, dwarf_lvn_name, dwarf_lvn_name_direct, dwarf_lvn_table_entry
- **frames-cfi** (35): dwarf_cie_section_offset, dwarf_dealloc_fde_cie_list, dwarf_dealloc_frame_instr_head, dwarf_expand_frame_instructions, dwarf_fde_section_offset, dwarf_get_cie_augmentation_data, dwarf_get_cie_index, dwarf_get_cie_info_b, dwarf_get_cie_of_fde, dwarf_get_fde_at_pc, dwarf_get_fde_augmentation_data, dwarf_get_fde_exception_info, dwarf_get_fde_for_die, dwarf_get_fde_info_for_all_regs3, dwarf_get_fde_info_for_all_regs3_b, dwarf_get_fde_info_for_cfa_reg3_b, dwarf_get_fde_info_for_cfa_reg3_c, dwarf_get_fde_info_for_reg3_b, dwarf_get_fde_info_for_reg3_c, dwarf_get_fde_instr_bytes, dwarf_get_fde_list, dwarf_get_fde_list_eh, dwarf_get_fde_n, dwarf_get_fde_range, dwarf_get_frame_instruction, dwarf_get_frame_instruction_a, dwarf_get_FRAME_name, dwarf_get_frame_section_name, dwarf_get_frame_section_name_eh_gnu, dwarf_prologue_end_etc, dwarf_set_frame_cfa_value, dwarf_set_frame_rule_initial_value, dwarf_set_frame_rule_table_size, dwarf_set_frame_same_value, dwarf_set_frame_undefined_value
- **attributes-forms** (32): dwarf_arrayorder, dwarf_attr, dwarf_attr_offset, dwarf_attrlist, dwarf_bitoffset, dwarf_bitsize, dwarf_bytesize, dwarf_dealloc_attribute, dwarf_discr_entry_s, dwarf_discr_entry_u, dwarf_discr_list, dwarf_formaddr, dwarf_formblock, dwarf_formdata16, dwarf_formexprloc, dwarf_formflag, dwarf_formref, dwarf_formsdata, dwarf_formsig8, dwarf_formsig8_const, dwarf_formstring, dwarf_formudata, dwarf_get_form_class, dwarf_get_FORM_CLASS_name, dwarf_global_formref, dwarf_global_formref_b, dwarf_global_tag_number, dwarf_hasattr, dwarf_hasform, dwarf_whatattr, dwarf_whatform, dwarf_whatform_direct
- **line-tables** (31): dwarf_check_lineheader_b, dwarf_get_line_section_name, dwarf_get_line_section_name_from_die, dwarf_line_is_addr_set, dwarf_line_srcfileno, dwarf_line_subprog, dwarf_line_subprogno, dwarf_lineaddr, dwarf_linebeginstatement, dwarf_lineblock, dwarf_linecontext, dwarf_lineendsequence, dwarf_linelogical, dwarf_lineno, dwarf_lineoff_b, dwarf_linesrc, dwarf_print_lines, dwarf_srcfiles, dwarf_srclines_b, dwarf_srclines_comp_dir, dwarf_srclines_dealloc_b, dwarf_srclines_files_data_b, dwarf_srclines_files_indexes, dwarf_srclines_from_linecontext, dwarf_srclines_include_dir_count, dwarf_srclines_include_dir_data, dwarf_srclines_subprog_count, dwarf_srclines_subprog_data, dwarf_srclines_table_offset, dwarf_srclines_two_level_from_linecontext, dwarf_srclines_version
- **die** (29): dwarf_child, dwarf_dealloc_die, dwarf_die_abbrev_children_flag, dwarf_die_abbrev_code, dwarf_die_abbrev_global_offset, dwarf_die_CU_offset, dwarf_die_CU_offset_range, dwarf_die_from_hash_signature, dwarf_die_offsets, dwarf_die_text, dwarf_diename, dwarf_dieoffset, dwarf_dietype_offset, dwarf_find_die_given_sig8, dwarf_get_debugfission_for_die, dwarf_get_debugfission_for_key, dwarf_get_die_address_size, dwarf_get_die_infotypes_flag, dwarf_get_die_section_name, dwarf_get_die_section_name_b, dwarf_global_cu_offset, dwarf_global_die_offset, dwarf_highpc_b, dwarf_lowpc, dwarf_offdie_b, dwarf_siblingof_b, dwarf_siblingof_c, dwarf_tag, dwarf_validate_die_sibling
- **macro-info** (14): dwarf_dealloc_macro_context, dwarf_find_macro_value_start, dwarf_get_macro_context, dwarf_get_macro_context_by_offset, dwarf_get_macro_defundef, dwarf_get_macro_details, dwarf_get_macro_import, dwarf_get_MACRO_name, dwarf_get_macro_op, dwarf_get_macro_section_name, dwarf_get_macro_startend_file, dwarf_macro_context_head, dwarf_macro_context_total_length, dwarf_macro_operands_table
- **gdbindex** (14): dwarf_dealloc_gdbindex, dwarf_gdbindex_addressarea, dwarf_gdbindex_addressarea_entry, dwarf_gdbindex_culist_array, dwarf_gdbindex_culist_entry, dwarf_gdbindex_cuvector_inner_attributes, dwarf_gdbindex_cuvector_instance_expand_value, dwarf_gdbindex_cuvector_length, dwarf_gdbindex_header, dwarf_gdbindex_string_by_offset, dwarf_gdbindex_symboltable_array, dwarf_gdbindex_symboltable_entry, dwarf_gdbindex_types_culist_array, dwarf_gdbindex_types_culist_entry
- **str-offsets-str-addr** (13): dwarf_close_str_offsets_table_access, dwarf_dealloc_debug_addr_table, dwarf_debug_addr_by_index, dwarf_debug_addr_index_to_addr, dwarf_debug_addr_table, dwarf_get_debug_addr_index, dwarf_get_debug_str_index, dwarf_get_str, dwarf_get_string_section_name, dwarf_next_str_offsets_table, dwarf_open_str_offsets_table_access, dwarf_str_offsets_statistics, dwarf_str_offsets_value_by_index
- **loclists** (12): dwarf_dealloc_loc_head_c, dwarf_get_location_op_value_c, dwarf_get_locdesc_entry_d, dwarf_get_locdesc_entry_e, dwarf_get_loclist_c, dwarf_get_loclist_context_basics, dwarf_get_loclist_head_basics, dwarf_get_loclist_head_kind, dwarf_get_loclist_lle, dwarf_get_loclist_offset_index_value, dwarf_load_loclists, dwarf_loclist_from_expr_c
- **ranges-rnglists** (12): dwarf_dealloc_ranges, dwarf_dealloc_rnglists_head, dwarf_get_ranges_b, dwarf_get_ranges_baseaddress, dwarf_get_ranges_section_name, dwarf_get_rnglist_context_basics, dwarf_get_rnglist_head_basics, dwarf_get_rnglist_offset_index_value, dwarf_get_rnglist_rle, dwarf_get_rnglists_entry_fields_a, dwarf_load_rnglists, dwarf_rnglists_get_rle_head
- **leb128-crc-utility** (11): dwarf_addr_form_is_indexed, dwarf_basic_crc32, dwarf_convert_to_global_offset, dwarf_crc32, dwarf_decode_leb128, dwarf_decode_signed_leb128, dwarf_encode_leb128, dwarf_encode_signed_leb128, dwarf_get_value_ptr, dwarf_offset_list, dwarf_uncompress_integer_block_a
- **dnames** (10): dwarf_dealloc_dnames, dwarf_dnames_abbrevtable, dwarf_dnames_bucket, dwarf_dnames_cu_table, dwarf_dnames_entrypool, dwarf_dnames_entrypool_values, dwarf_dnames_header, dwarf_dnames_name, dwarf_dnames_offsets, dwarf_dnames_sizes
- **pubnames-globals** (8): dwarf_get_globals, dwarf_get_globals_header, dwarf_get_pubtypes, dwarf_global_name_offsets, dwarf_globals_by_type, dwarf_globals_dealloc, dwarf_globname, dwarf_return_empty_pubnames
- **error-handling** (8): dwarf_dealloc_error, dwarf_errmsg, dwarf_errmsg_by_number, dwarf_errno, dwarf_error_creation, dwarf_get_harmless_error_list, dwarf_insert_harmless_error, dwarf_set_harmless_error_list_size
- **xu-index** (6): dwarf_dealloc_xu_header, dwarf_get_xu_hash_entry, dwarf_get_xu_index_header, dwarf_get_xu_index_section_type, dwarf_get_xu_section_names, dwarf_get_xu_section_offset
- **cu-header** (6): dwarf_CU_dieoffset_given_die, dwarf_cu_header_basics, dwarf_get_cu_die_offset, dwarf_get_cu_die_offset_given_cu_header_offset_b, dwarf_next_cu_header_d, dwarf_next_cu_header_e
- **aranges** (5): dwarf_get_arange, dwarf_get_arange_cu_header_offset, dwarf_get_arange_info_b, dwarf_get_aranges, dwarf_get_aranges_section_name
- **abbrev** (5): dwarf_get_abbrev, dwarf_get_abbrev_children_flag, dwarf_get_abbrev_code, dwarf_get_abbrev_entry_b, dwarf_get_abbrev_tag
- **gnu-index** (4): dwarf_get_gnu_index_block, dwarf_get_gnu_index_block_entry, dwarf_get_gnu_index_head, dwarf_gnu_index_dealloc
- **misc-other** (2): dwarf_dealloc, dwarf_dealloc_uncompressed_block
- **debug-sup** (1): dwarf_get_debug_sup
