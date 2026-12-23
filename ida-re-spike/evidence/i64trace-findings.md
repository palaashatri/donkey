# i64trace findings - .i64 identity origin, stored-checksum consumers, header words +0x22/+0x2a

Worker: @i64trace (swarm subagent). Target: `C:\Program Files\IDA Professional 9.3\ida.dll`
(sha256 c73b7eba74b55b834f5b5aa024c33d6d83009166fffc79c6d83fa3a70da327a1), analyzed in a private
Ghidra 12.2 project under `C:\Users\palaa\code\zerg-work\i64trace\`. Addresses are VAs in that
image. Tags: **[C]** verified-by-code = the decompiled function shown here implements it;
**[I]** inferred = conclusion from data samples or indirect evidence.

Context correction: in `FUN_10030ea50` (0x10030ea50) `param_1` is a qword pointer, so
`param_1 + 0x19` is byte 0xc8 (not 0x19). The on-disk header is written by `FUN_1003136a0`
(0x1003136a0) as `[0x6d bytes from struct+0xc8][0x80 bytes from struct+0x48][8*count names]`;
file offset = struct offset - 0xc8 for the first block. This matches the five sample hexdumps.

## Q1: origin of the 16-byte identity (file +0x5d, struct +0x125)

**Answer: [C] it is a per-database random 16-byte value from a CSPRNG (`gen_rand_buf` ->
`CryptGenRandom`), generated once when the database has no identity, persisted in the .i64
header, and reloaded on every open. It is not time-based and not derived from database
content.**

Chain (each step decompiled in this worker's project):
1. **Persist**: `FUN_1002081e0` (0x1002081e0, save driver) calls
   `FUN_100312880(..., db_file_obj+0xf0, 0x10, db_file_obj+0x58, 0x80, db_file_obj+0xd8)` at
   0x1002085b1. `FUN_100312880` (0x100312880) forwards to `FUN_100312520` (0x100312520), which
   calls the header constructor `FUN_10030ea50` at 0x1003125b6 with arg5 = the +0xf0 buffer and
   arg6 = 0x10 (assembly: `MOV [RSP+0x20],R9`, `MOV [RSP+0x28],[RBP+0x1c0]`). The constructor
   clamps to 0x10 and copies to struct+0x125 = file +0x5d via `qmemcpy`.
2. **Load**: `FUN_100311ac0` (0x100311ac0, header parser, called by `FUN_1003121a0`
   0x1003121a0) reads the 0x6d-byte header and rebuilds file 0x5d..0x6c into
   `dbctx+0x1e0/+0x1e8` (`CONCAT53(uStack_c8,uStack_cb)`, `CONCAT17(uStack_bc,...)`).
3. **Propagate**: `FUN_100209c10` (0x100209c10, database open/unpack) at 0x100209dc6-dcd:
   `MOVAPS XMM0,[dbctx+0x1e0]`; `MOVUPS [db_file_obj+0xf0],XMM0` (after
   `FUN_1002e7970(dbctx, dbctx+0x1d0)` stored the header MD5 into `*(dbctx+0x708)+0xc`).
4. **Generate**: later in the same function, `if (db_file_obj+0xf0/+0xf8 ==
   DAT_1019ac0d8/0xe0) gen_rand_buf(db_file_obj+0xf0, 0x10)`. Both globals are 0
   (memdump 0x1019ac0d8: 16 zero bytes), i.e. the sentinel is "no identity". `gen_rand_buf`
   @ 0x1003af100 = `CryptAcquireContextA` + `CryptGenRandom` [C] - a CSPRNG.
5. **Purpose**: `build_snapshot_tree` (0x10020a8b0) enumerates sibling `<db>_*.i64` files,
   opens each with `FUN_1003124d0`, and keeps only those whose identity equals
   `db_file_obj+0xf0/+0xf8` (decompiled comparison `local_918 != *(lVar16+0xf0)`,
   `local_910 != *(lVar16+0xf8)`). So the value is a database-family id shared by the main
   .i64 and its snapshot .i64 files [C].

"Generated once per database" is [I] (the code only shows regeneration when the value is
zero); "random, not time/derived" is [C].

## Q2: are the stored input.checksum.crc32/md5/sha256 values consumed?

**Answer: [C] md5 (idx 76 / 0x4c) and sha256 (idx 80 / 0x50) are consumed; crc32 (idx 92 /
0x5c) is never read for comparison anywhere in ida.dll. `validate_idb` and
`FUN_1003044c0` do not touch any of them.**

Consumers found by scanning every call of the metadata accessor `FUN_1001da150`
(0x1001da150) for constant indices (591 `getinf` sites and all `FUN_1001da150` sites were
scanned; no call uses 0x5c):
- `FUN_100039eb0` @ 0x100039eb0: `FUN_1001da150(ctx,0x4c,buf,0x10)` -> hex string. This is the
  IDC function `retrieve_input_file_md5` (table entry at 0x101f6aa70 = name pointer
  0x10198dba0, 0x101f6aa78 = 0x100039eb0).
- `FUN_100039fc0` @ 0x100039fc0: `FUN_1001da150(ctx,0x50,buf,0x20)` -> hex string (the sha256
  counterpart).
- `FUN_10004f590` @ 0x10004f590: reads 0x50 and 0x4c and formats both as hex text (checksum
  display formatter).
- `FUN_10037bb70` @ 0x10037bb70: reads 0x61 (input.path) and 0x4c; if the md5 is missing it
  recomputes it from the input file with `FUN_10037a1a0` (0x10037a1a0, which prints
  "Note: database doesn't have computed md5 hash.").
- Producer (as F100): `FUN_10025ca90` @ 0x10025ca90 writes 0x5c/0x4c/0x50 at EOF.
- crc32 idx 0x5c: no reader. The only other touch is the version-upgrade chain
  `FUN_100307460` (0x100307460) -> `FUN_1001d8ee0(db_info,0x5c)` (0x1001d8ee0) ->
  `FUN_1001db110` (0x1001db110), a generic field reset/delete, not a comparison.
- `validate_idb` (0x1003061f0) and `FUN_1003044c0` (0x1003044c0): decompiled in full; they open
  the six components through `FUN_100302e50` (0x100302e50) and compare structure/version, with
  no checksum access [C].

Related but distinct: the message "The input database is corrupted: CRC32 mismatch" is the
packed-container trailer check in `FUN_100310780` (0x100310780, called from
`FUN_100310750`): it compares the last 4 bytes of the unpacked stream with header state at
`dbctx+0x294`, not with `input.checksum.crc32` [C]. The `%s Input MD5/SHA256/CRC32` format
strings at 0x10198fee2/0x10198fec2/0x10198ff02 have no direct code or data reference inside
ida.dll itself (searched instructions and raw pointers) - their user is outside this module [I].

## Q3: what do header words +0x22 and +0x2a encode?

**Answer: [C] they are not fields. They are bytes 1-2 of the 8-byte sizes of the id0 and id1
database components**, stored at file +0x21 (id0) and +0x29 (id1). +0x22 = (id0_size >> 8) &
0xffff, +0x2a = (id1_size >> 8) & 0xffff.
- Writer: `FUN_1003136a0` (0x1003136a0) stores the six sizes at struct +0xe9/+0xf1/+0xf9/
  +0x101/+0x109/+0x111 (= file +0x21/+0x29/+0x31/+0x39/+0x41/+0x49) in extension-table order
  id0,id1,nam,seg,til,id2 (table 0x1019bc810), and enforces mandatory components.
- Reader: `FUN_100311ac0` (0x100311ac0) rebuilds the same six qwords from the header bytes and
  files them into the component table at dbctx+0x80 (entry stride 0x38: name, size, flags);
  `FUN_100311450` (0x100311450) hands the sizes to the stream setup.
- Arithmetic over all five samples: 0xed (header) + sum(six sizes) + 4 = file size exactly
  (tiny-pe-x86_64: 49152+16384+16384+0+84+553 = 82557, +0xed+4 = 82798; stack_argument:
  81920+24576+16384+0+467+302 = 123649, +0xf1 = 123890; windows-exceptions:
  253952+49152+16384+0+4978+990 = 325456, +0xf1 = 325697).
The F134 multisample values are just `size >> 8` of page-aligned component sizes
(0xc000/0x14000/0x3e000 and 0x4000/0x6000/0xc000) - there is no independent u16 field at
+0x22 or +0x2a.

## Corrections to earlier findings
- F134/dbverify H6: the 16-byte identity is at file **+0x5d** (not +0x60); bytes 0x6d-0x6f
  are a separate zeroed area. F134's "only first 13 bytes vary" is an artifact of starting at
  0x60.
- F134/dbverify H4: +0x22 and +0x2a are not per-database words; they are high bytes of the
  id0/id1 component sizes at +0x21/+0x29 (same for +0x32, +0x3a, +0x42, +0x4a).
- F261: `param_1+0x19` is byte 0xc8, and the header fields are read/written through
  `FUN_1003136a0`/`FUN_100311ac0`, not through the generic dispatcher.

## Function addresses checked
FUN_10030ea50, FUN_100312520, FUN_100312880, FUN_1002081e0, FUN_100206850, FUN_1003136a0,
FUN_100310b40, FUN_100311ac0, FUN_1003118d0, FUN_100313010, FUN_1003130c0, FUN_1003121a0,
FUN_100312460, FUN_1003124d0, FUN_10030fac0, FUN_1003120e0, FUN_100310940, FUN_100311820,
FUN_1003103e0, FUN_100311450, FUN_1003d1760, FUN_1003d1830, FUN_1003d18f0, FUN_100307460,
validate_idb (0x1003061f0), FUN_1003044c0, FUN_100302e50, FUN_10025ca90, FUN_10004bce0,
build_snapshot_tree (0x10020a8b0), update_snapshot_attributes (0x10020bca0),
take_memory_snapshot (0x100084b60), visit_snapshot_tree (0x10020bef0), init_database
(0x100056d00), FUN_100209c10, FUN_10195b1d0, FUN_10195b080, FUN_100312ae0, FUN_100a396d0,
FUN_100a6f740, FUN_1017bc4c0, FUN_10187ca40, FUN_100b56ae0, FUN_100b6ada0, FUN_1001d8ee0,
FUN_1001d9730, FUN_1001e1c60, FUN_1001da150, FUN_1001d9370, FUN_1001db110, FUN_100310750,
FUN_100310780, FUN_10012e040, FUN_100039eb0, FUN_100039fc0, FUN_100039da0, FUN_10004f590,
FUN_10037bb70, FUN_10037a1a0, gen_rand_buf (0x1003af100), FUN_1002e7970, FUN_100311860.
