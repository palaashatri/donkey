# ida32.dll next-decompilation ranking

Scope: the 25 exports of `ida32.dll` (the 32-bit address-size build of the IDA 9.3 engine; 1,896 exports in `ida32-dll-exports.txt`) most worth decompiling next.

Criteria (all three must hold):
1. core database/analysis surface;
2. an `ida.dll` counterpart already decompiled in `dll-decomp/`;
3. not yet compared against `ida32.dll`. Only `get_license_manager` and `getinf` have been (F42), and their ida32-side decompilations already exist as `dll_get_license_manager_10005ece0.c` and `dll_getinf_1001d9210.c`, so both are excluded here.

Every export below was verified present in `ida32-dll-exports.txt`, and every evidence file was verified present in `dll-decomp/`. F42 established that both builds come from one source base, with differences concentrated in address-sized values, so the ranking favours functions that carry EA/pointer/size arithmetic.

| # | ida32 export | ida.dll evidence file | why it matters |
|---|---|---|---|
| 1 | `netnode_check` | `dll_netnode_check_100363ef0.c` | The single entry point every netnode record type funnels into the B-tree manager (F28); comparing it anchors all netnode behaviour in the 32-bit build. |
| 2 | `get_db_byte` | `dll_get_db_byte_10007c560.c` | Per-address metadata accessor used by analysis, search and function code (F33/F44); its packed value (flags in the low 9 bits, stored byte at 9+, attributes in the high dword) is exactly where pointer-width differences surface. |
| 3 | `validate_idb` | `dll_validate_idb_1003061f0.c` | Decides whether an IDB is accepted or upgraded, over a 0x90-byte attribute buffer (F33/F48) - the highest-stakes database logic after loading. |
| 4 | `save_database` | `dll_save_database_10020b7f0.c` | The write side of the database (F40), complementing the already-traced read path; exercises 32-bit sizes/offsets and the info-record metadata fields. |
| 5 | `add_func_ex` | `dll_add_func_ex_1002231e0.c` | Function-creation core (F90): metadata lookup, func_t creation and insertion into the address-keyed function tree - EA-width sensitive. |
| 6 | `add_segm_ex` | `dll_add_segm_ex_10020eb70.c` | Segment creation (F95/F107), including the explicit address-space limit check (0x100000000 vs -1) - a direct bitness branch. |
| 7 | `netnode_lower_bound` | `dll_netnode_lower_bound_1003642b0.c` | Ordered B-tree search with inline node number/tag and key-length-derived payload (F89); validates the entry layout in the other build. |
| 8 | `netnode_start` | `dll_netnode_start_100364570.c` | Iteration cursor and node-number byte swap (F29) - the discovery path for every named record. |
| 9 | `netnode_next` | `dll_netnode_next_100364300.c` | Iteration boundary and key-prefix logic (F29), the companion of `netnode_start`. |
| 10 | `netnode_blobsize` | `dll_netnode_blobsize_100363e60.c` | Variable-length blob key arithmetic (8-byte vs 4-byte index, u16 length records, F81) - size-width dependent. |
| 11 | `netnode_getblob` | `dll_netnode_getblob_100364070.c` | The blob reader (F81) that completes the storage model together with `netnode_blobsize`. |
| 12 | `get_func` | `dll_get_func_100223cd0.c` | Function lookup including tail-chunk resolution through two trees (F90) - cheap, central and EA-keyed. |
| 13 | `get_segm_name` | `dll_get_segm_name_1000844b0.c` | Reads the segment container and the 0x38-byte `segment_t` cache (F95) - the main segment accessor. |
| 14 | `set_name` | `dll_set_name_100098650.c` | The 14.7 KB naming path (F94) with database operations and limit checks - the largest core database writer not yet compared. |
| 15 | `get_ea_name` | `dll_get_ea_name_1000975b0.c` | Name resolution entry (F94), the read counterpart of `set_name`. |
| 16 | `get_tinfo` | `dll_get_tinfo_100204790.c` | Type-at-address resolution through netnode tag 0x1a (F103) - a core type-system accessor. |
| 17 | `set_tinfo` | `dll_set_tinfo_1002047d0.c` | The type setter (F103), completing the get/set pair. |
| 18 | `setinf` | `dll_setinf_1001e28a0.c` | The setter half of the descriptor table already understood through the compared `getinf` (F35) - the cheapest high-value continuation of F42. |
| 19 | `getinf_buf` | `dll_getinf_buf_1001e25d0.c` | Buffer-valued field family on the same table (F79) - tests the descriptor type-marker dispatch in the 32-bit build. |
| 20 | `setinf_buf` | `dll_setinf_buf_1001e2970.c` | Writer for the buffer family (F79), paired with `getinf_buf`. |
| 21 | `plan_and_wait` | `dll_plan_and_wait_1000f1d70.c` | The analysis planner (F98) - core analysis control with phase masks and segment sets. |
| 22 | `bin_search` | `dll_bin_search_1001ecf30.c` | The 13 KB low-level pattern scanner over address metadata (F102) - the search core. |
| 23 | `get_entry` | `dll_get_entry_10024d7a0.c` | Entry-point database read with 32-bit address masking (F101) - a small, self-contained netnode consumer. |
| 24 | `switch_dbctx` | `dll_switch_dbctx_10009f5f0.c` | Multi-database context switching (F68) - global-state handling where pointer arrays differ between builds. |
| 25 | `init_database` | `dll_init_database_100056d00.c` | Process-wide, mutex-guarded database init (F33) that every other database function assumes. |

Just below the cut (same criteria, lower marginal value): `getinf_str`, `getinf_flag`, `setinf_flag`, `get_hexdsp`, `set_hexdsp`, `load_binary_file`, `init_kernel`, `process_config_directive`, `netnode_exist`, `netnode_get_name`, `netnode_hashfirst`, `validate_idb_names`.
