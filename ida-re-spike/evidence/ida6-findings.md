# ida6 findings - ida.dll export slice lines 1200-1260 (netnode write/index family)

Provenance: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida6\ida6` (ida.dll imported once with
`-noanalysis`, 8 GB heap, PE import from `C:\Program Files\IDA Professional 9.3\ida.dll`). Export decompilations
are in `zerg-work\ida6\decomp\`, callee decompilations in `zerg-work\ida6\decomp2\`. Addresses below are VAs
(image base `0x100000000`) taken from the PE export table. Chosen names (all on lines 1200-1223 of
`evidence\ida-dll-exports.txt`, none previously covered by `evidence\dll-decomp\` or the report):
`netnode_set`, `netnode_setblob`, `netnode_supdel`, `netnode_supdel_range`, `netnode_supfirst`,
`netnode_suplast`, `netnode_supnext`, `netnode_supprev`, `netnode_supshift`, `netnode_valobj`.

Common frame: every function here reaches the single netnode manager through the engine context global
`0x101fddb40` + `0x6a8`. The manager embeds the search-key descriptor: u16 key length at `+0x35`, key bytes from
`+0x37`, node-number field at `+0x38` (8 bytes in the normal format, or a byte-swapped 4-byte value in the
compact format used when `manager[1] != 0`), tag/index bytes at `+0x3c`/`+0x40`, and the 8-byte range end key at
`+0x41`. The two key formats are: length 10 = `[1 invariant byte][node][tag]` (+ index bytes), length 6 =
`[node:4 bswapped][tag]` in the compact form. None of these functions touch `db_info`; all state is in the
manager and its B-tree object (busy flag `+0x16ac`, max record size `+0x65c`, key copy `+0xa70`, result-valid
flag `+0x107c`, record-header size byte `+0x16f9`, big-endian flag `+0x1760`, journaling flag `+0x1764`).

## netnode_set @ 0x100364510
Writes a node's value blob. It rejects `node == -1` or a NULL buffer (returns false); a length of 0 means
`strlen(value)+1` (`func_0x1015f0e20`), and the length is clamped to `0x400`. It then fills the key descriptor
(len 10, encoded node at `+0x38` via `func_0x1003b3bd0`, tag `'V'` (0x56) at `+0x40`) and calls the B-tree
insert `FUN_101608200(root, key, len & 0xffff, value, journal_arg)`. When journaling is active
(`tree+0x1764 != 0` and `must_journal()`), an undo record is passed in, registered with
`func_0x10010e9f0(1, ...)` and released with `func_0x1003afc60`. The insert worker itself checks the busy flag
`+0x16ac`, the `+0x654` lock bits, rejects keys > `0x204` and records > `0x65c` with error `0x12`, sets error
`0x13`/`0x15` for locked/invalid states, copies the key to `+0xa70` and returns 1 only on success. Trap path: if
the insert returns 0, `netnode_set` calls `FUN_101606630`, which raises internal error `0x14` through
`FUN_101606650(0x14, 0)` and executes `swi(3)`; `FUN_101608200` additionally traps with `swi(3)` for errors
`0x12`/`0x13`/`0x15` and calls `interr(0x696)` on a zero-length record.

## netnode_setblob @ 0x100364530
Thin export thunk to `FUN_10036eff0(manager, node, blob, size, index, tag)`. The worker stores the blob as
consecutive super-value chunks of at most `0x400` bytes: each chunk is written with
`FUN_10036b9b0(manager, node, index, chunk, chunklen, tag)` - the same writer that `netnode_supset` wraps -
advancing the buffer and index. Afterwards it deletes stale trailing chunks by calling
`FUN_10036bb80(manager, node, index, tag)` in a loop until it returns false. It returns 0 for
`node == BADADDR` or a failed chunk write, 1 otherwise. Request bit `0x100` (cleared before the call) routes the
starting index through the global index-adjust callback at `0x101fe5b28` when one is installed. No `db_info`
access and no local trap path; the writer it calls has the usual key-length overflow trap.

## netnode_supdel @ 0x100364590
Deletes one super-value entry. It builds the key inline (len 10, node at `+0x38`, tag `(byte)param_3` at
`+0x40`), appends the index `param_2` as 8 bytes at `+0x41` unless the `0x800` (idx8) request bit is set, in
which case a single byte is appended. Request bit `0x100` first maps the index through the callback at
`0x101fe5b28`. It then calls the B-tree delete `FUN_101609c30(root, key, journal_arg)` with the same
journal/undo handling as `netnode_set`. `db_info` is not touched. Trap path: `abort()` followed by `swi(3)` if
the u16 key length overflows while appending the index; the delete worker traps on errors `0x12`, `0x13`, `0x15`
and returns the boolean delete result.

## netnode_supdel_range @ 0x100364600
Thin export thunk to `FUN_10036bcc0(manager, node, start, end, tag)`. The worker begins at the node's first
super index (`FUN_10036cf80`) and, while the current index is `< end`, rebuilds the `[len][node][tag][index]`
key (index optionally mapped through the `0x100` callback), deletes it with `FUN_101609c30` under journaling,
and advances with `FUN_10036d1a0`; it returns the number of deleted entries. The `start` argument is not
consulted by the decompiled loop (the range is effectively `[first_index, end)`). `db_info` is not touched.
Trap paths: `abort()`+`swi(3)` on key-length overflow, and `interr(0x103)`+`swi(3)` when a delete fails
(directly `swi(3)` under a debugger).

## netnode_supfirst @ 0x100364660
Returns the index/value of the first stored super-value for a tag, or -1. It builds the key `[node][tag]`
(len 10/8-byte node form, or the compact 6-byte form when `manager[1] != 0`), searches with
`FUN_101608c50` and takes the next record with `FUN_101609580`. It then validates the record: the short at
`entry+1` must equal `hdr*2+2` (where `hdr = *(byte *)(tree+0x16f9)`), the tag byte at `entry+4+hdr` must equal
the requested tag, and the node field at `entry+4` must equal the encoded node (with a 32-bit `bswap` variant
when `tree+0x1760 & 2`). On success it decodes the stored value after the tag (`func_0x1003b3bd0`, or
`bswap` of its low 4 bytes in big-endian mode). No `db_info` access; no trap path in the export itself
(`start`/`next` skip the current node).

## netnode_suplast @ 0x1003646a0
Mirror of `netnode_supfirst` that finds the last stored super-value for a tag: it builds the upper-bound key
`[node][tag+1]` (for tag `0xff` it uses `[node+1][0xff]`), searches with `FUN_101608c50` and steps back with
`FUN_101609590`, then performs the same record validation (`entry+1 == hdr*2+2`, tag at `entry+4+hdr`, node at
`entry+4`) and returns the decoded value or -1. Same manager fields, same two key formats, no `db_info`
access, no export-level trap.

## netnode_supnext @ 0x1003646e0
Returns the next super-value relative to an index. The key is built by `FUN_100367aa0(manager, node, tag,
index, 1)` - the shared builder that emits the 64-bit form (len 10, node `+0x38`, tag `+0x40`, index at `+0x41`
as 8 bytes or 1 byte for idx8) or the compact form (len 6, tag `+0x3c`, index at `+0x3d`), applies the `0x100`
index callback, and traps with `abort()`+`swi(3)` on key-length overflow. After searching
(`FUN_101608c50` + `FUN_101609580`) it validates the record exactly like `netnode_supfirst` and returns the
decoded value, or -1. No `db_info` access.

## netnode_supprev @ 0x100364730
Same shape as `netnode_supnext` (same `FUN_100367aa0` key builder with the same overflow trap) but searches
backwards with `FUN_101609590`, so it returns the last super-value strictly before the given index/tag, with
the identical record validation and -1 fallback. No `db_info` access.

## netnode_supshift @ 0x100364800
Thin export thunk to `FUN_10036d280(manager, node, start, end, count, tag)`, a range renumbering of
super-values. The worker walks the affected index range (top-down when `[start, end)` overlaps
`[start, start+count)`), reads each payload with `FUN_100367970` into a `0x400` stack buffer and then into a
qvector (`qvector_reserve`, `qalloc_or_throw`), deletes the original with `FUN_10036bb80`, and finally
re-inserts every collected payload with `FUN_10036b9b0` at the shifted index `old + (end - start)`. It uses
`FUN_100367aa0` for key construction and `FUN_10036e390`/`FUN_10036d040`/`FUN_10036d1a0` for index navigation.
`db_info` is not touched. Trap paths: a stack canary from `_DAT_101fb7140` checked by `FUN_1015efaf0`
(stack overflow -> `__stack_chk_fail`), plus the key-length overflow trap in `FUN_100367aa0` and allocation
failures through `qalloc_or_throw`.

## netnode_valobj @ 0x100364940
Thin export thunk to `FUN_10036f800(manager, node, buf, bufsize, 1)`, the read side of `netnode_set`: it
builds the `'V'`-tagged value key (64-bit form, or compact form when `manager[1] != 0` and the compact flag is
allowed), reads the record with `FUN_101608c50`, skips the 2-byte record length and returns the stored payload
length, copying `min(bufsize, length)` bytes into `buf` when it is non-NULL. It returns -1 when the node is
`BADADDR` or the record is absent. `db_info` is not touched. Trap path: a negative `bufsize` calls
`interr(0x4c9)` followed by `swi(3)`, or `swi(3)` directly when running under a debugger.
