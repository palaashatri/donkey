# ida-w1 findings - ida.dll export slice, lines 1200-1260

Worker ida-w1. Target: `C:\Program Files\IDA Professional 9.3\ida.dll` (34,590,720 bytes, image base
0x100000000; all addresses below are VAs in that space, matching IDA's 0x100... addresses).
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\ida-w1` (imported once with
-noanalysis, 8 GB heap), exports decompiled by name in one -process run with
`DecompileSelected.java`. Raw decompilations: `C:\Users\palaa\code\zerg-work\ida-w1\decomp\`.
`db_info` is the global database context at 0x101fddb40; `db_info+0x668` is the bytes/database
object and `db_info+0x6a8` the shared netnode store (cross-checked against previously decompiled
`netnode_supset`/`netnode_start` in evidence/dll-decomp).

The slice contains 60 names. All 60 were checked against every file in
`ida-re/evidence/dll-decomp` and against the report; the 10 below were absent from all three
(decomp content, decomp file names, report), and are the ones decompiled here.

| export | address | role |
|---|---|---|
| netnode_supdel_all | 0x1003645b0 | delete all sup values of one tag |
| netnode_supset_idx8 | 0x1003647c0 | sup-set forwarder with idx8 flag |
| new_packet | 0x100393900 | packet constructor factory |
| next_head | 0x10007dac0 | next item head in the address space |
| next_idcv_attr | 0x100347340 | upper-bound lookup in an idcv attribute map |
| node_iterator_goup | 0x10024bb50 | advance an abstract node iterator |
| num_flag | 0x10007dc40 | 56-bit digit mask by number radix |
| op_offset_ex | 0x1000c4050 | create an offset operand |
| op_stroff | 0x10007e3a0 | struct-offset operand forwarder |
| openM | 0x1003bad80 | open a file for modification |

## netnode_supdel_all - 0x1003645b0

Boolean wrapper around the shared netnode store (`db_info+0x6a8`) that deletes every sup value
belonging to one tag. A BADNODE argument (-1) returns false at once. It builds the store request
in place: 2-byte opcode 10 at store+0x35, the node id (passed through `func_0x1003b3bd0`) as a
qword at store+0x38, and the tag byte at store+0x40. It then loads the idb object from store[0]
and, when the journal flag at idb+0x1764 is clear or `must_journal()` is false, runs
`FUN_10160b930(idb, &request, 0)` directly. Otherwise it saves `get_undo_param(1)` at idb+0x38,
runs the same worker with an undo-record out-parameter and, if the worker returned nonzero, either
cancels the undo point with `func_0x10010e9f0(1)` (record missing or not of kind 5) or calls
`reset_undo()`; the returned record is freed with `func_0x1003afc60`. The export's result is
"worker status != 0". Trap paths: the BADNODE early-out and the undo-record validation branch.

## netnode_supset_idx8 - 0x1003647c0

One-statement forwarder: calls `FUN_10036b9b0(db_info+0x6a8, node, idx, buf, len, attr | 0x800)`.
It is identical to the already-decompiled `netnode_supset` (0x100364780) except for the ORed
0x800 bit, which is therefore the "idx8" selector telling the store to treat the subindex as an
8-byte value. No traps, no return value.

## new_packet - 0x100393900

Table-driven constructor factory for packet objects. There are 40 entries of stride 0x18: entry i
has its type byte at 0x1019c3af0+i*0x18 (a contiguous 0x0A..0x31 range, dumped from the DLL bytes)
and a constructor pointer at 0x1019c3b00+i*0x18 (all different, spanning 0x100380930..0x100384a20).
The function linearly scans for a type byte equal to its first argument, defaults the version
argument to 6 when it is negative, then calls the matching entry with (arg2, arg3, version). The
dispatch is a per-entry indirect call that Ghidra could not recover as a jumptable ("too many
branches"). An unknown type returns NULL. Trap path: the indirect call; failure path: return 0.

## next_head - 0x10007dac0

Address-space iteration helper on the bytes database at `db_info+0x668`. It resolves the input
address with `FUN_100073bc0(bytes, ea)`, returns BADADDR (-1) when the resolved address is >= maxea,
reads the 64-bit item flags with `FUN_10006d8f0(bytes, addr, 4)`, and if bit 0x400 (the FF_TAIL
bit) is clear refines the address through `FUN_100073da0(bytes, addr, maxea, &UNK_10006b550, 0)`
(a filtered next-address walk with the callback table at 0x10006b550) and returns that result;
otherwise it returns the address unchanged. Trap path: the BADADDR bound check.

## next_idcv_attr - 0x100347340

Successor ("upper bound") query over the attribute map of an idcv value. It rejects a null value
or one whose tag byte is not 0x05, returning null. The map object is `*(idcv+8)`; its header node
holds left/parent/right at node[0]/[1]/[2], key pointer and length at node[4]/[5], and a one-byte
end marker at node+0x19. A supplied key is copied into a temporary qvector
(`qvector_reserve`, `func_0x1015f0dc6`, NUL-terminated using `strlen` `func_0x1015f0e20`), compared
with `func_0x1015f0e32` (strcmp) while the descent goes left when the caller's key sorts lower and
right otherwise, and freed with `func_0x1003afc60`. It returns the first key strictly greater than
the argument (empty string constant 0x10198c24b when the stored length is 0), or null when the
search ends on the header sentinel. Trap path: the tag check plus a qvector allocation failure.

## node_iterator_goup - 0x10024bb50

Advances an iterator over an abstract container. The iterator is {container pointer, int index at
+8}: it calls container vtable +0x30 (element count) and then, while index < count and the
predicate at vtable +0x40 returns false, increments the index. Returns the iterator itself. No
db_info access; trap path: two unchecked indirect vtable calls (a null container faults).

## num_flag - 0x10007dc40

Returns a 56-bit digit mask selected by the 2-bit field (0xc0) at `db_info+0x388`: get_ph()
returns `db_info+0x380` and the field is read at +8. Mapping: 0x40 -> 0x77777707700000,
0x80 -> 0x22222202200000, 0xc0 -> 0x66666606600000, anything else -> 0x11111101100000. The
constants are repeating 2-bit-per-position patterns, consistent with a per-digit validity mask
consumed by the number-to-string formatters (interpretation; no caller is present in the retained
evidence). No traps; db_info is always mapped.

## op_offset_ex - 0x1000c4050

Creates (or replaces) an offset operand on the bytes database at `db_info+0x668`. It validates
n >= 0 and a non-null opinfo, and rejects the request when the opinfo flags dword at +0x18 has
neither 0x10 nor 0x1000 set and the base field is BADADDR. It reads the item flags
(`FUN_10006d8f0`), and for tail/non-code items rejects high-nibble item types 5,6,8,9,A,B,D,E,F
(C is allowed). The operand must already be an offset (`is_off`) or pass
`FUN_100077630(bytes, ea, 0x55555505500000, n)`. Target and base are masked with the address mask
at `*(bytes_obj+0x10)`; if an offset exists and `FUN_1000c2e30` reports identical
target/base/tdelta/flags it returns 1 early. Otherwise `FUN_1000c37e0` installs the offset; on
failure it returns `!FUN_100067560(bytes)`. On success it sets the operand type with
`FUN_10006c370(0x11, ea, n)`, and when an existing offset was replaced on a tail/non-code item it
walks the xrefs to ea..ea+1 with `FUN_1000af170`, re-points references from code items that are
themselves offsets through `FUN_1000c1e80(bytes, addr, FUN_1000c34f0, 0)`, frees the xref vector,
and finally marks the range with `FUN_1000edaf0(bytes, ea, ea+1, 0x28)`. Trap paths: the early
zero returns on invalid operands, item types and flags.

## op_stroff - 0x10007e3a0

Thin forwarder: passes all six arguments unchanged to `FUN_1000746c0(db_info+0x668, ea, n, path,
delta, flags)`, the struct-offset operand implementation. No own logic, no traps.

## openM - 0x1003bad80

Opens a file for modification. It delegates to `FUN_1003ba9c0(path, 0x1019c8358, 0x20)`; the mode
area at 0x1019c8358 contains the entries "rb+N", "rtN.", "wtN." and "wbN." (dumped from the DLL
bytes) and is immediately followed by the format string at 0x1019c8370, "Cannot open file '%s'
for modification: %s". On failure it calls the error-state helper `func_0x1003b4090(1)`, fetches
the error text with `qerrstr(-1)`, reports it with `FUN_10004a6a0(format, path, errtxt)` and then
executes `swi(3)` - a deliberate int3 trap - so the failure path terminates by breakpoint instead
of returning. No db_info access.
