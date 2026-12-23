# dbverify note - verification of the `.i64` record and checksum model

Scope: report findings F28-F31, F33-F37, F43, F48, F50, F53, F83, F86, F99-F100, F120, F134, F238 and the evidence files `inf-field-table.txt`, `i64-header-hexdump.txt`, `header-multisample.md`, `i64-all-netnode-names.txt`, `db-file-ext-table.txt` (all under `C:\Users\palaa\code\ida-re\evidence\`). Method: read-only cross-check of report text against evidence; no Ghidra project was touched, so tags restate the report's own evidence level, not a re-decompilation.

Tags: **[C]** = verified-by-code (decompiled function shown in report), **[B]** = verified-by-bytes (hexdump/sample/table dump), **[I]** = inferred.

## 1. Checksum / identity field inventory

Header of the `.i64` container (offsets from file start; "P"/"C" = producer/consumer):

| # | Field | P | C | Both established? |
|---|---|---|---|---|
| H1 | `IDA2` magic @0x00 [B 5/5] | none found | none found (`is_database_ext` matches the extension, not the magic) [C] | **No** - bytes only; meaning [I] |
| H2 | marker `0xAABBCCDD` @0x1a [B 5/5] | none | none | **No** - meaning [I] |
| H3 | `0x038e` @0x1e [B 5/5] | none | none | **No** - "version-like" [I] |
| H4 | u16 @0x20 = 0; u16 @0x22 in {0xc0,0x140,0x3e0} [B 5/5] | none | none | **No** - F33's "+0x20 = 0x00c0" is refuted by [B]; 0xc0 is at +0x22 only for the tiny samples |
| H5 | u16 @0x2a, counters @0x40-0x5f, byte @0xed (per database) [B] | none | none | **No** - semantics [I] |
| H6 | 16-byte identity @0x60 [B 5/5, differs per DB; only bytes 0..12 vary, 0x6d-0x6f zero] | none | none | **No** - "GUID-like database id" is [I]; a 13-byte value + 3 zero bytes is not necessarily a GUID. Not linked to `db_info+0x7a8` [C negative, F126] |

Info record (index/key from the F35 catalog [C layout], names from `inf-field-table.txt` [B]):

| # | Field | P | C | Both established? |
|---|---|---|---|---|
| I1 | `input.checksum.crc32` idx 92, key -5 | **Yes [C]**: `FUN_10025ca90` @0x10025ca90 -> `FUN_1001dea50(inf,0x5c,crc32)`; impl `calc_crc32` @0x1003cbcb0, `calc_file_crc32` @0x1003cbcc0 [C] | none found | **No** (producer only) |
| I2 | `input.checksum.md5` idx 76, key 0x516 | **Yes [C]**: same fn, `MD5Init/Update/Final`, `FUN_1001deac0(inf,0x4c,md5,0x10)`; impl MD5 @0x1003cf.. [C] | none found | **No** (producer only) |
| I3 | `input.checksum.sha256` idx 80, key 0x545 | **Yes [C]**: same fn, `sha256_init/update/final` @0x1003d0470/0x1003d04b0/0x1003d0290, written at 0x50 | none found | **No** (producer only) |
| I4 | `input.filesize` idx 95, key -8 | Call `FUN_1001dea50(ctx,0x5f,size)` in the loader driver [C]; 0x5f->idx 95 mapping [I from catalog] | none found | **No** |
| I5 | `idb.initial_idb_version` (88, -1), `idb.idb_creation_time` (89, -2), unnamed idx 90/91 (-3/-4) | `save_database` @0x10020b7f0 writes idx 90/91 [C call; field mapping I] | Consumer path `validate_idb` @0x1003061f0 -> `FUN_1003044c0` exists [C], attribute->field mapping [I] | **Partial / inferred** |
| I6 | `addresses.imagebase` (93, -6), `input.path` (97) | none found | none found | **No** |

Named records and counters:

| # | Field | P | C | Both established? |
|---|---|---|---|---|
| N1 | `$ nmSerN` altval(-1) cached at `db_info+0x7a8` | **Yes [C]**: `FUN_100206d30` init; `FUN_10008a540` @0x10008a540 increments | **Yes [C]** at claim level (read for lookup, written back on flush), but the write-back function called "flush_buffers" has five different addresses in the report (0x100363f50, 0x1003cb3f0, 0x100364840, 0x1003752c0, 0x100131b50) - exact consumer not pinned | **Partial** - it is a serial counter, not identity [C, F126] |
| N2 | `$ nmSerEA` @`db_info+0x798` | same allocator [C] | same [C] | **Partial**, same caveat |
| N3 | trust attribute at ctx+0x708 -> db_info+0x160 | none found | **Yes [C]**: `is_trusted_idb` @0x1002e7f10 -> `FUN_1002e78b0` | **No** (consumer only); no link to H6 established |
| N4 | `$ original user` | Initializer `FUN_10003a0d0` [C]; value from `get_login_name` @0x1003af1f0 [C per F203] | none found | **No** |
| N5 | `$ loader name` | not pinned in these sources | **Yes [C]**: `get_loader_name` @0x10025e3b0; node present in file @0x7349 [B] | **No** (consumer only) |
| N6 | `$ IDA trusted_idbs` | Not a netnode: named mutex, `FUN_100001960` (`CreateMutexA`) [C] | n/a | F50's "persistent node" claim **refuted** |
| N7 | B-tree page integrity | n/a | Ordering validation of front-coded records [C] (F37); in-memory dirty bitmap [C] (F36) | No per-page checksum was observed - [I from absence in the examined functions], not a global negative |

## 2. Additional claims tagged

- Netnode entry layout `[u16 len][key][u16 vlen][value]`, numeric keys zero-prefixed with the byte-swapped node number, big-endian flag at `program+0x1760` bit 2: **[C]** (F123, supersedes parts of F74).
- B-tree manager via `ctx+0x6a8`, 6-byte slot table (base +6 vs +10 reconciled as one table), max key 0x204: **[C]**; the "+6 and +10 are the same table" reconciliation is **[I]**.
- Page cache, cursor stack (0x20-byte entries), front-coded key reconstruction, bitmask returns 0x80/0x100/0x4000: **[C]**.
- Info-record descriptor table at `0x1019a58c0 + idx*0x40`, `idx < 100` else `interr(0xa4d)`, field classes fixed/buffer/string by marker (0x53): **[C]**; names/offsets/sizes in the dumped table: **[B]**.
- Six component extensions `id0, id1, nam, seg, til, id2` from the table at `0x1019bc810`: **[C]** indexing code + **[B]** dump. `validate_idb`'s 0x90-byte buffer = 6 x 0x18 entries: **[C]**; that these six correspond to the six components: **[I]**.
- 62 unique `$ `-prefixed names in `tiny-pe-x86_64.exe.i64`: **[B]**; `$ structs` absent is **[B]** but weak (absence only); `$ upgrade 700` is a "schema marker" **[I]** (its initializer `FUN_1001dcd70` is [C]).
- `.i64` = "256-byte-ish header followed by B-tree pages": header extent **[I]** (zero fill through 0xdf, data at 0xed-0xff); netnode names found inside the file at 0x72ab-0xbc9d: **[B]**.
- No compression/checksum/header-version logic in the writer wrapper `FUN_100312880` @0x100312880 or the upgrade executor `FUN_100303b30` @0x100303b30: **[C]** for those two functions; no compression anywhere in the save path is **[I]**.
- F120 (plugin descriptor flags): **[C]/[B]** but concerns `plugins\*.dll` descriptors, not the `.i64` record - no bearing on this note.
- F238 (`lochist_t` stubs): **[C]** but contains no checksum/identity content - no bearing on this note.

## 3. Discrepancies found while cross-checking

1. F35's excerpt row "77 `idb.initial_ida_version` -1" contradicts the dumped table: index 77 is a string field with key 0x517; the -1 key belongs to index 88 `idb.initial_idb_version` **[B]**.
2. F40 step 5 describes the `+0x7a8` write as `netnode_supset(node,-1,&value,8)` "super-string"; F83/F126 describe an altval with index -1 and tag 0x41. One of the two wordings is wrong; the altval form is the one supported by the 0x41 read in `FUN_100206d30` **[C]**.
3. F50's `$ IDA trusted_idbs` netnode was later refuted (named mutex) **[C]**.
4. F83's "identity" wording was later refuted: `+0x7a8` is a serial counter **[C]**.
5. F33's `+0x20 = 0x00c0` was refuted: the value is at +0x22 and varies **[B]**.
6. The name "flush_buffers" is used for five different addresses in the report; the consumer of `+0x7a8` cannot be cited unambiguously.
7. F33's "`get_db_byte` is the accessor by which header fields are read" is unsupported: F44 shows it reads address-space metadata, and no evidence ties it to the 0x100-byte file header **[I]**.

## 4. Three biggest remaining unknowns (each with one exact next query)

1. **Who writes and who validates the `.i64` header, especially the 16-byte identity at +0x60?** No producer or consumer is established. Next Ghidra query: decompile `FUN_100312520` @ **0x100312520** (payload writer behind the F133 writer wrapper) and search for the `IDA2` literal and stores at +0x1a/+0x1e/+0x20/+0x22/+0x60.
2. **Are the stored `input.checksum.crc32/md5/sha256` values ever consumed or compared, and against what?** Producers are established, consumers are not. Next Ghidra query: decompile `validate_idb` @ **0x1003061f0** and its callee `FUN_1003044c0` @ 0x1003044c0, looking for `getinf` @0x1001e2520 with indices 0x4c/0x50/0x5c or direct reads of the md5/sha256 string fields.
3. **What do the per-database header words (+0x22, +0x2a) encode, and does any engine code parse them?** Only byte variance is known. Next Ghidra query: decompile `FUN_10004bce0` @ **0x10004bce0** (the database operation open called by the loader driver, F34 step 2) and look for reads of the header offsets 0x1a-0x2a.
