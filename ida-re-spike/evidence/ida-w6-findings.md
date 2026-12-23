# ida-w6 - ida.dll export slice, lines 600-660: get_func* accessors and idcv attribute helpers

Worker ida-w6. Scope: ten exports of lines 600-660 of `evidence/ida-dll-exports.txt` that had no
dedicated decompilation file and no finding of their own: `get_func_bitness`, `get_func_chunknum`,
`get_func_cmt`, `get_func_frame`, `get_func_name`, `get_func_num`, `get_func_qty`, `get_func_ranges`,
`get_idcv_attr`, `get_idcv_class_name`. (`get_file_ext`, the eleventh no-file name in the range, was
left out because the report already discusses it at line 237, and the remaining names of the range
already have files in `evidence/dll-decomp/`.)

## Method

1. `ida.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida-w6\ghidra` (project `ida-w6proj`) with `-noanalysis` and
   `MAXMEM=8G` (`JAVA_HOME` = jdk-25.0.5.103-hotspot).
2. One `-process` run with `DecompileSelected.java` decompiled the ten exports by name; raw C is in
   `C:\Users\palaa\code\zerg-work\ida-w6\decomp\`.
3. Shared naming as in the other ida.dll findings: `0x101fddb40` is the global database context,
   `ctx+0x668` is the `db_info` object (F32/F33/F34), `db_info+0x538` the segment tree,
   `db_info+0x588` the function tree/netnode, `db_info+0x5a8` the function chunk mirror.
   Addresses are export virtual addresses (image base `0x10000000`). `func_0x...` names are
   unresolved import thunks; their roles below are inferred from call shape (memcpy, strlen,
   strcmp, qfree).

## Summary

| export | address |
|---|---|
| `get_func_bitness` | 0x100223d20 |
| `get_func_chunknum` | 0x100223d60 |
| `get_func_cmt` | 0x100223dd0 |
| `get_func_frame` | 0x1000e2560 |
| `get_func_name` | 0x100223e00 |
| `get_func_num` | 0x100223e20 |
| `get_func_qty` | 0x100223e40 |
| `get_func_ranges` | 0x100223e80 |
| `get_idcv_attr` | 0x100346060 |
| `get_idcv_class_name` | 0x100346580 |

## get_func_bitness @ 0x100223d20

Returns the bitness of the segment that contains a function's entry address, or 0. After a null
check on the func_t pointer it takes `db_info = *(ctx+0x668)` and looks the function start up in the
segment tree at `db_info+0x538` with `FUN_10013ab00` (the address-keyed tree lookup), then returns
the segment record's byte at `+0x2b` (the seginfo bitness field, 16/32/64). Key callees:
`FUN_10013ab00`. db_info offsets: `+0x668` (db_info), `+0x538` (segments), segment record `+0x2b`.
Trap paths: null func_t or no segment for the address returns 0, the invalid-bitness value.

## get_func_chunknum @ 0x100223d60

Returns the 0-based chunk number of an address inside a function. If the address lies in the
main range `[func[0], func[8])` it returns 0; otherwise it resolves the tail chunk with
`FUN_10021a110(db_info, func, ea)` and returns `((chunk - func[0x11]) >> 4) + 1`, i.e. the index in
the 16-byte tail-chunk array based at func+0x88, +1 for the main chunk. Key callees:
`FUN_10021a110`. db_info offsets: `+0x668`; func record `+0` start, `+8` end, `+0x88` chunk array.
Trap paths: null func, `BADADDR` (0xffffffffffffffff) as ea, or a chunk miss all return -1.

## get_func_cmt @ 0x100223dd0

Reads a function comment (non-repeatable tag 'C' = 0x43, repeatable 'R' = 0x52 when the third arg
is non-zero, both OR-ed with 0x100) from the function netnode at `db_info+0x588` via
`netnode_qsupstr`, but only after checking that the chunk mirror at `db_info+0x5a8` is
initialized. If the returned blob is longer than 3 bytes and starts with the magic dword
0x01020304, the comment is a chunked one: `ea2node` plus `FUN_10013d000` fetch the per-chunk
netnode, then `netnode_qsupstr(chunk_node, ..., index, 'S'=0x53)` is iterated and every chunk
comment is concatenated with a '\n' separator into a fresh qvector (`qvector_reserve`, memcpy
`func_0x1015f0de4`); the built string replaces the caller's qstring (ptr/len/capacity at
param_1[0..2]), the old buffer is freed with qfree, and the length from `FUN_10009f820` is
returned. Key callees: `netnode_qsupstr`, `ea2node`, `FUN_10013d000`, `qvector_reserve`,
`FUN_10009f820`. db_info offsets: `+0x668`, `+0x588` (func netnode), `+0x5a8` (chunk mirror).
Trap paths: no function record, uninitialized chunk mirror, or empty comment returns -1; a
non-magic blob is returned as-is.

## get_func_frame @ 0x1000e2560

Builds the tinfo_t of a function's stack frame. It resolves the frame type id from the func_t with
`FUN_10006ac40(db_info, *param_2)` (returns -1 when the function has no frame) and then fetches the
type into the caller's tinfo with `FUN_1000cd580(db_info, tif, tid)`. Key callees:
`FUN_10006ac40`, `FUN_1000cd580`. db_info offsets: `+0x668` only (the type-system offsets are
inside those helpers). Trap paths: null func_t pointer, no frame (-1 tid), or a failed tinfo fetch
return 0 instead of 1. The address carries a second name, `tinfo_get_func_frame`, in the symbol
table.

## get_func_name @ 0x100223e00

Writes a function's name into the caller's buffer `param_1` for the EA `param_2` and returns the
length. It looks the EA up in the function tree at `db_info+0x588` with `FUN_10013ab00`; if the
record exists but has bit 15 of the dword at record+0x10 set (0x8000, the owner/tail flag), it
re-resolves the owner EA stored at record+0x18 and fails if that lookup fails. The actual name is
produced by `FUN_10008e150(db_info, buf, *record, 0, 0)` (the get_ea_name-style formatter with no
demangling). Key callees: `FUN_10013ab00`, `FUN_10008e150`. db_info offsets: `+0x668`, `+0x588`;
func record `+0x10` flags, `+0x18` owner EA. Trap paths: missing function record or unresolvable
owner returns -1 (`BADADDR`).

## get_func_num @ 0x100223e20

Returns the 0-based ordinal of the function containing an EA by binary search over the sorted
entry-point array. It first touches the function index container `*(*db_info + 0x630)` with
`FUN_1002224b0` (an ensure/lock step), resolves the func_t through the tree at `db_info+0x588`
(following the 0x8000 owner flag at record+0x10 through record+0x18 as in get_func_name), then
searches the array at container+0x18 (count at +0x20, 16-byte entries) comparing each entry's
first qword with the function start EA. Key callees: `FUN_1002224b0`, `FUN_10013ab00`. db_info
offsets: `+0x668`, `+0x588`, `*db_info+0x630` (index container; `+0x18` array, `+0x20` count).
Trap paths: missing function or no exact entry-point match returns -1 (0xffffffff, BADADDR).

## get_func_qty @ 0x100223e40

Returns the total number of functions. It fetches `db_info = *(ctx+0x668)`, calls
`FUN_1002224b0` on the index container `*(*db_info + 0x630)` (the same ensure/lock step as
get_func_num) and returns the 64-bit count stored at container+0x20. Key callees:
`FUN_1002224b0`. db_info offsets: `+0x668`, `*db_info+0x630` (container), `+0x20` (count). Trap
paths: none - no error branch, it always returns the count.

## get_func_ranges @ 0x100223e80

Fills a rangeset with all ranges of a function and returns the maximum end EA. It validates the
function with `FUN_10021f660(db_info, ea, 1)`; if the caller passed a rangeset, it adds the main
range `[start, end)` and then every tail chunk (count at func+0x80, 16-byte entries at func+0x88)
with `rangeset_t_add` and returns the last added range's end field. With a null rangeset it
returns just the maximum end - the larger of func+8 and the last tail chunk's end. Key callees:
`FUN_10021f660`, `rangeset_t_add`. db_info offsets: `+0x668`; func record `+8` end, `+0x80` tail
count, `+0x88` tail array. Trap paths: an invalid/nonexistent function returns -1
(0xffffffffffffffff) in both modes.

## get_idcv_attr @ 0x100346060

Resolves an idcv value's attribute into `param_1`, under the global IDC mutex at
`0x101fe5a88`. With a null idcv (`param_2`), `param_3` is a numeric type id: it first probes the
global-variable table with `find_idc_gvar`, otherwise resolves the ordinal with
`FUN_100349af0(runtime, tid)` (`runtime = FUN_10034a670()`), where 0x7fffffff means a miss -
the miss path calls `set_error_string(0, tid)` and then raises/returns error 0x602 through
`func_0x1003b4090`. For an idcv of class 5 (named type reference), it gets the owning til with
`FUN_10034a590(tid_index)`, walks the til's name tree comparing member names with strcmp
(`func_0x1015f0e32`), and on a hit copies the matching type idcv out with `copy_idcv` (swapping
then freeing the old value). On a miss with `param_4` set it falls back to the declaration
compiler (`FUN_10033d320` init, `FUN_100341420` parse); otherwise it formats an error with
`FUN_10002cc20` and returns 0x602 after setting the error string. Key callees: `qmutex_lock`,
`FUN_10034a670`, `find_idc_gvar`, `FUN_100349af0`, `FUN_10034a590`, `copy_idcv`, `free_idcv`,
`FUN_100341420`, `set_error_string`. db_info offsets: none - the type system globals and the IDC
mutex are used instead. Trap paths: a non-class-5 idcv returns 0x5fc through
`func_0x1003b4090`; unresolved ids/types return 0x602 with an error string; every exit releases
the mutex.

## get_idcv_class_name @ 0x100346580

Copies the class (type) name of a class-5 idcv into `param_1`. It validates that `param_2` is
non-null and starts with class byte 5; otherwise it stores 0x5fc into qerrno - written directly
through TLS (`GS:[0x58] + __tls_index*8`, offset `+0x108`) - and returns 0x5fc. On success it
takes the current til from `FUN_10034a590()`, and if the output idcv is not the til's own name
field (`til+0x18`) and the name length at `til+0x20` (minus the terminating char) is non-zero it
copies the til name with `FUN_10002b4d0`; an empty name just clears the output length. Key
callees: `FUN_10034a590`, `FUN_10002b4d0`. db_info offsets: none. Trap paths: null idcv or wrong
class byte returns 0x5fc via the TLS qerrno store (no exception); null output idcv returns 0.
