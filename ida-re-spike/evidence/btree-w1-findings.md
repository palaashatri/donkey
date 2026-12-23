# btree-w1 findings - the .i64 B-tree page machinery, one level deeper

Scope: the page read chain named in the brief (`FUN_101607990`, `FUN_101607920`, `FUN_10160c510`,
`FUN_10160c560`, `FUN_10160e9e0`) plus everything they call that touches a page buffer, and the
page-cache reader/writer path (`FUN_10160e240`, `FUN_10160f450`, `FUN_10160f680`,
`FUN_10160e4e0`, `FUN_10160e5c0`, `FUN_10160f180`, `FUN_10160e750`, `FUN_10160e700`,
`FUN_10160a440`) in my own private Ghidra 12.2 project
(`C:\Users\palaa\code\zerg-work\btree-w1\btree-w1.gpr`, ida.dll imported once with `-noanalysis`).
Decompiled text is in `C:\Users\palaa\code\zerg-work\btree-w1\decomp\`.

Tags per claim: **[C]** = verified-by-code (the decompiled function shows it directly),
**[I]** = inferred (code shape / one reading among several), **[B]** = verified-by-bytes.
No [B] claims were obtained in this pass (see section 9).

Every address below is the ida.dll image address (image base 0x100000000).

Functions decompiled and read for this note:
`101607990, 101607920, 101607780, 1016077d0, 1016086e0, 101608570, 101608ab0, 101608ba0,
101608c50, 101608f80, 101609150, 101609390, 1016095a0, 101609580, 101609770, 10160a440,
10160c510, 10160c560, 10160c610, 10160c670, 10160dd00, 10160e240, 10160e4e0, 10160e5c0,
10160e700, 10160e750, 10160e9e0, 10160f180, 10160f310, 10160f330, 10160f450, 10160f680,
10160f780, 10160f990, 10160fba0, 10160fd60, 101611fb0, 101611ff0, 1016120f0, 101612ea0,
101613050`.

---

## 1. The on-disk page

`FUN_10160f450` (read) and `FUN_10160f680` (write) are the only two functions that touch the
page file, and they are twins:

```
qseek(handle, page_id * page_size, SEEK_SET)      // error 0x1c
qread (handle, page_buffer, page_size)             // error 0x1d   (f450)
qwrite(handle, page_buffer, page_size)             // error 0x1e   (f680)
```

* Page location: **file offset = page_id * page_size**, page_id a u32, page_size a u32
  (`page_file[1]`, i.e. +4 of the page-file struct). **[C]** (`10160f450`, `10160f680`)
* A page is exactly **page_size bytes** and is read/written verbatim: no compression, no
  padding, no trailer. **[C]** (exact `page_size` byte count passed to qread/qwrite)
* The page-file struct: `+0` int file handle (-1 = invalid), `+4` u32 page size,
  `+8` byte "can extend" flag, `+0x10` code* error callback. **[C]** (`10160f310`,
  `10160f330`, `10160f450`, `10160f680`)

The 8 bytes before the page buffer (`page - 8`) are **not on disk**: `FUN_10160e9e0` writes the
page size dword there while filling a cache entry, and the page data starts at
`cache_entry + data_offset`. **[C]** - this corrects F36's "stores the page id as a dword at
page - 8": the dword is the page **size**, and it lives in the in-memory cache entry, not in the
file page.

### 1.1 Page header layout

| Offset | Size | Field | Evidence | Tag |
|---|---|---|---|---|
| +0x00 | u32 | level / leaf flag: `0` = leaf page, non-zero = internal page | `101609150` branches to the leaf search (`1016086e0`) iff `*page == 0`; `101608f80` same; `101609580` treats non-zero as "has children"; `10160f780` aborts key reconstruction when non-zero; `10160e9e0` chooses the ordering validator by it | **[C]** for the branch roles, **[I]** for the name "level" |
| +0x04 | u16 | record count | read as `*(short *)(page + 4)` in `10160e9e0`, `101607780`, `101609390`, `1016086e0`; as `piVar[1]` in the descent code | **[C]** |
| +0x06 | 6*n | slot table, slot 0 first | all record lookups use `page + 6 + i*6` (`10160f780`, `1016086e0`, `10160fba0`, `101609770`) | **[C]** |
| +0x06+6*n | 6 | sentinel slot `slot[count]`; its field at +4 = end of used space ("free offset") | `10160e9e0` reads `*(ushort *)(page + 10 + count*6)` = slot[count]+4 | **[C]** |

Notes:
* The header is only **6 bytes**; the slot table starts at +6. There is no separate header field
  at +2 (the dword read at +0 covers bytes 0-3 and the dword read at +4 covers 4-7, whose upper
  half is slot[0] field 0). **[C]**
* F36 said the slot table starts at +10 - that is the +4 field of slot[0]
  (`10 + i*6 = 6 + i*6 + 4`). F31's "+6" is the correct base. **[C]**
* The free-space pointer is not a header field; it is stored in the sentinel slot's +4 field.
  `10160e9e0` additionally derives a signed short `free - 6*count - 30` (or -1 when
  `free > page_size`) and stores it in the page handle at +8; the only consumer check is
  `>= 0` (`10160c560`). The exact meaning of that derived value is unresolved. **[C]** for the
  formula, **[I]** for its purpose.

### 1.2 Consistency checks a page must pass on load (`10160e9e0`)

* `0 < count < page_size / 0xb` - the 0xb is consistent with the minimum per-record budget
  (6-byte slot + a 5-byte minimal record). **[C]** for the check, **[I]** for the rationale.
* `free <= page_size` and `free < page_size` (equal or greater rejects the page). **[C]**
* slot offsets are validated against `page_size` by the ordering validators (`101613050`,
  `101612ea0`) and by every record reader (`101608ba0`, `10160f780`, ...). **[C]**

---

## 2. The slot table - 6-byte slots

Slot `i` at `page + 6 + 6*i`, three u16 fields:

| Field | Offset | Meaning | Evidence | Tag |
|---|---|---|---|---|
| f0 | +0 | key prefix length carried from the previous record: compared against the running prefix during search, used as the length of the shared part when reconstructing the full key | `1016086e0` (`*pbVar8` vs running prefix `uVar10`), `10160f780` (`uVar11 = slot[p-1].f0`, copies `f0[p]-f0[p-1]` bytes), `101609770` (differences of f0), `1016095a0` | **[C]** for use as a length, **[I]** for "prefix of previous key" |
| f1 | +2 | skip/child count: on internal pages a record is followed by f1 child slots; searches advance `slot += f1 + 1` | `10160fba0` (`puVar6 + puVar6[1]*3 + 3`), `1016086e0` skips with the high byte of f0 + 1 (see note) | **[C]** for the skip arithmetic, **[I]** for "child count" |
| f2 | +4 | record offset within the page (relative to page start) | `101608ba0`, `10160f780`, `101608570`, `101609150`, `101609770`, `101613050`, `101612ea0`, `10160e9e0` all read `page + 10 + i*6` and use it as `page + offset` | **[C]** |

Note on f0/f1: on leaf pages `1016086e0` skips by `(f0 >> 8) + 1` slots while comparing only the
low byte `f0 & 0xff` against the running prefix, which fits a packed `[u8 prefix][u8 child_count]`
reading of f0; `10160fba0` instead compares the full u16 f0 and skips by f1+1. Both behaviours are
reproduced exactly as decompiled, but they cannot both describe one uniform slot layout, so the
byte-level split of f0/f1 stays **[I]**.

Ordering invariant: the f2 offsets are monotonically non-decreasing across slots (validators and
readers assume it; `10160e9e0`'s free check compares the last one).

---

## 3. Records

* Variable-length record at `slot[i].f2`: `[u16 A][A bytes][u16 B][B bytes]`.
  `FUN_101611fb0` validates `A < 0x205` and `B < 0x405` and copies `A + 4 + B` bytes; `FUN_101611ff0`
  copies `A + 2 + B` bytes from `record + 2`. **[C]**
* Max key: `A <= 0x204` - `FUN_101608c50` traps with error 0x12 when the caller's key length
  exceeds 0x204. **[C]** (brief item confirmed)
* Max second part: `B <= 0x404` (`101611fb0`). Reconstruction buffers are limited to 0x60e
  (`10160f780`, `101608570`: `B + A + 4 + prefix < 0x60e`). **[C]**
* Keys are compared as `[u16 len][bytes]` by `FUN_1016120f0`. **[C]**
* Records are ordered and validated on page accept: `FUN_101613050` (full-u16 compare, sets
  0x80 when prev >= cur and 0x100 when equal) and `FUN_101612ea0` (byte-wise compare of the
  shared/prefix region, same bitmask plus 0x4000 for oversized keys); the page cache traps if the
  result is non-zero. **[C]**
* A one-byte discrepancy remains between readers: `10160f780`/`101613050`/`101608ba0`/
  `101612ea0`/`10160f990` use `slot.f2` as the record start, while `101608570`/`101609150` read
  the first u16 at `slot.f2 + 1`. Either a decompiler rendering difference or a per-record flag
  byte; **unresolved**, marked **[I]**.

---

## 4. The cursor stack (0x20-byte entries)

Array at `manager + 0x668`, one entry per tree level; depth at `manager + 0x662` (u16);
`manager + 0xa68` points at the current (deepest) entry. Stride 0x20 verified in `101607920`
(`i * 0x20 + 0x668`), `10160c560`, `10160c610`, `10160c670`, `1016077d0`, `101609150`.

| Offset | Size | Field | Evidence | Tag |
|---|---|---|---|---|
| +0x00 | u32 | page id | `10160c560`: `*entry = cache_slot[0xc]`; `101607920` passes `*entry` as the wanted id | **[C]** |
| +0x08 | qword | page descriptor = pointer to the 0x28-byte page handle holding the page data | `10160c560`: stored from `10160e9e0` result; `101607780`/`101608c50` dereference `entry[8]` -> handle -> page data | **[C]** |
| +0x10 | qword | record count (sign-extended u16 from `page + 4`) | `10160c560`: `entry[2] = (longlong)*(short *)(*handle + 4)` | **[C]** |
| +0x18 | u32 | current record index | `101607780`, `101608c50`, `101609390`, `101609580` | **[C]** |
| +0x1c | u8 | flag: 1 = exact key match | `101607780` (0), `101608c50` (1 on equal), `101609390` (1) | **[C]** |
| +0x1e | u16 | saved slot field (f0 of the chosen slot / caller value) | `101607780`, `101608c50`, `101609390` | **[C]** |
| +0x20 | - | end of entry | | |

Other structure facts:
* Depth is capped: the descent traps with error 0x18 when the depth already exceeds 0x1e
  (`1016077d0`, `101608f80`, `101609150`, `1016095a0`), and `10160c670` traps when a level index
  exceeds 0x20. So at most 0x1f/0x20 levels. **[C]**
* `10160c510` returns `&entry[depth-2]` (parent), or the static root entry at `0x101fef480` when
  depth == 1; it traps (0x352) if the parent's page descriptor is null. **[C]**
* `10160c560(manager, entry, page_id)`: if the entry's id differs, `10160c670` releases every
  cached level from there down; if the entry's descriptor is null it fetches the page through
  `10160e9e0`, stores descriptor/count/id and bumps the page refcount (`10160e700`). **[C]**
* `10160c610(manager, newdepth)` truncates: releases levels below `newdepth`, sets depth,
  recomputes `manager + 0xa68 = &entry[newdepth-1]` (the code uses `+0x648 + depth*0x20`). **[C]**

B-tree manager object fields confirmed in this pass: `+0x00` u32 page size; `+0x08` page-cache
hash manager; `+0x10` page handle stack `{base, used_bytes}`; `+0x18` u32 search scratch;
`+0x24` u32 page id used when the root id is -1; `+0x660` u16 root page id (-1 = empty);
`+0x662` u16 depth; `+0x668` cursor stack; `+0xa68` current entry; `+0xa70` key scratch;
`+0x107c` byte result-valid; `+0x16ac` byte busy flag; `+0x16b0` dirty-bitmap struct
(`u32 count; qword data at +8; qword size_bytes at +0x10; qword capacity at +0x18`). **[C]** for
accesses, **[I]** for names.

---

## 5. Page handles and cache entries

Page handle stack (`FUN_10160dd00`, manager+0x10): 0x28-byte entries, total capped at 0x1400
bytes (128 entries). Entry: `+0x00` qword page data pointer, `+0x08` s16 value (the derived
free-space short), `+0x0c` u32 page id, `+0x10..+0x1f` zeroed, `+0x20` u32 zeroed. **[C]**

Page cache hash manager (`FUN_10160e240`): 0x40 buckets at +0x20 keyed by `page_id & 0x3f`,
LRU head/tail at +0x220/+0x228, file size at +0x230, page count (u32) at +0x238, allocated size
at +0x240, u16 data offset at +0x24c. **[C]**

Cache entry (occupies `+0x00 .. data_offset`, page data at `+data_offset`):
`+0x00` u32 page id, `+0x08`/`+0x10` hash chain links, `+0x18`/`+0x20` LRU links,
`+0x28` u8 dirty, `+0x29` u8 refcount, `data-8` u32 page size. **[C]**

---

## 6. Page-cache read/write path

1. `FUN_10160e9e0(manager, page_id, mode)`: reserve a page handle (`10160dd00`), obtain the page
   buffer from the cache (`10160e240(manager+8, page_id, mode)`), sanity-check the count, compute
   the derived short, store the page size at `data-8`.
2. `FUN_10160e240`: look up the page id in the hash; on hit refresh LRU and return the buffer.
   On miss take an unreferenced LRU victim; if it is dirty, write it back with
   `FUN_10160f680` (qseek + qwrite). In read mode (`mode == 0`) then `FUN_10160f450` (qseek +
   qread); in write mode mark it dirty and, when `page_id >= page_count`, extend the file via
   `FUN_10160e4e0`.
3. `FUN_10160e4e0` -> `FUN_10160e5c0` -> `FUN_10160f180`: `qchsize` to the new byte size, zero-fill
   the extension in chunks (<= 0xf000) with qwrite; updates page count, file size, allocated size.
4. Dirty-bitmap (`manager+0x16b0`) is grown by `FUN_10160a440` (`qvector_reserve`); `10160e9e0`
   sets bit `page_id>>3`, mask `1 << (page_id & 7)`.
5. Page release: `FUN_10160e750` decrements the refcount (traps 0x33d on underflow);
   `FUN_10160e700` increments it.

No step of this path computes or checks a digest.

---

## 7. Checksum verdict: NO per-page checksum

**Confirmed** (the dbverify note's "none observed" is upheld, now with the page header fully
enumerated):

1. The only page I/O is `qseek`/`qread`/`qwrite` of exactly `page_size` bytes; nothing reads or
   writes a digest (`10160f450`, `10160f680`). **[C]**
2. Every byte of the page header is accounted for: `+0` level/leaf, `+4` count, `+6` slots,
   sentinel free offset. None is ever compared against a computed value; `+0` is only compared
   to 0 / used as a branch. **[C]**
3. No hash, CRC or digest function (MD5/SHA/CRC) is called anywhere in the page
   load/validate/write path (`10160e9e0`, `10160e240`, `10160f450`, `10160f680`, `101612ea0`,
   `101613050`, `101611fb0`, `101611ff0`, `10160e4e0`, `10160e5c0`, `10160f180`). **[C]**
4. Page acceptance is purely structural: count limits, slot bounds, record ordering. **[C]**

File-level checksums are separate and do exist: the info-record fields
`input.checksum.crc32/md5/sha256` (catalog indices 92/76/80, written by `FUN_10025ca90`) and the
CRC32 of the packed container trailer (`FUN_100310780`) - neither is stored in or checked against
a B-tree page. **[C]** for the producers, per dbverify.

---

## 8. Corrections to the report's page prose (F31/F36)

* `page - 8` holds the **page size** (in-memory cache metadata), not the page id. (F36)
* The slot table base is **+6**, not +10; +10 is slot[0]+4. (F36; F31 was right)
* The page header is 6 bytes: u32 level/leaf flag at +0, u16 count at +4. No other header fields
  exist. (F31/F36)
* Free space is the sentinel slot's +4 field, not a header field. (F36)
* The record count is stored as a qword at cursor entry +0x10 (from a u16 page field), not at a
  qword index [4] of a shorter entry: the cursor entry is 0x20 bytes with +0x18 index, +0x1c flag,
  +0x1e saved slot field. (F36 refinement)
* Page records are `[u16 key-part len][key part][u16 value len][value]` (max 0x204 / 0x404),
  validated by `101611fb0`; the "front-coded key" reading of F37 is supported by the prefix
  reconstruction in `10160f780`/`101608570` (each record stores only the bytes beyond the previous
  record's prefix), but see the one-byte ambiguity in section 3.

---

## 9. Limits / open points

* No ground-truth page dump was obtained. The sample `.i64` B-tree component (`"B-tree v2"` magic
  at file offset 0x100 of `re-comparison\scratch\ida\tiny-pe-x86_64.exe.i64`) did not yield a page
  frame matching the code layout under any tested page size (0x80..0x4000): scanned regions parse
  as tagged netnode value streams rather than slot-table pages, so the byte-level layout remains
  unconfirmed ([B] claims absent). The page size is not stored in the on-disk page, so it could
  not be recovered from the file alone.
* The f0/f1 byte split and the exact record-start convention (section 2/3 notes) need a raw
  instruction-level recheck; both are marked inferred.
* `FUN_10160e9e0`'s derived short (`free - 6*count - 30`) has no established purpose beyond a
  sign check.
