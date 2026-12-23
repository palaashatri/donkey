# getfam: ten function/value-management exports of ida.dll

Worker: getfam. Scope: `get_func_cmt`, `get_func_frame`, `get_func_ranges`, `get_func_bitness`,
`get_func_chunknum`, `get_func_num`, `get_func_qty`, `get_enum_id`, `get_idcv_attr`,
`get_idcv_class_name` only.

## Method

1. `ida.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\getfam\ghidra-project` (`getfam`) with `-noanalysis`
   (8G heap; the default 2G heap aborts the import of this 34.6 MB DLL).
2. One `-process` run with `DecompileSelected.java` decompiled all ten exports by name.
   Image base is 0x10000000; raw decompiles are in `C:\Users\palaa\code\zerg-work\getfam\decomp`.
3. The shared global loaded from `[0x101fddb40] + 0x668` is the kernel-global database handle
   (the same field the ida32 core worker cited as the "+0x668" kernel global). "db+0xNNN"
   below means an offset inside the structure reached through that field.

## Summary

| export | address | ordinal |
|---|---|---|
| `get_func_cmt` | 0x100223dd0 | 635 |
| `get_func_frame` | 0x1000e2560 | 636 |
| `get_func_ranges` | 0x100223e80 | 640 |
| `get_func_bitness` | 0x100223d20 | 633 |
| `get_func_chunknum` | 0x100223d60 | 634 |
| `get_func_num` | 0x100223e20 | 638 |
| `get_func_qty` | 0x100223e40 | 639 |
| `get_enum_id` | 0x1000e9880 | 594 |
| `get_idcv_attr` | 0x100346060 | 656 |
| `get_idcv_class_name` | 0x100346580 | 657 |

## get_func_cmt (0x100223dd0)

Retrieves a function comment into a `qstring`-shaped buffer (`param_1` = {data,len,cap}),
for the function whose record starts at `*param_2`, with `param_3` selecting the regular
('C', 0x43) or repeatable ('R', 0x52) comment, OR-ed with 0x100 (supstr flag). It reads the
netnode at db+0x588 and first checks the byte flag at db+0x5a8 ("function comments exist");
the value is fetched with `netnode_qsupstr` keyed by the function EA. If the returned value
is longer than 3 bytes and begins with the magic dword 0x1020304 (a multi-line comment
blob), it converts the EA to a node with `ea2node`, opens a per-function subnode with
FUN_10013d000(netnode, node, tag), then repeatedly calls `netnode_qsupstr(subnode, buf, i,
0x53)` for i = 0,1,..., concatenating each item into a new `qvector_reserve`-grown buffer
with a '\n' (0x0a) separator plus NUL terminator, swaps the rebuilt buffer into `param_1`,
calls FUN_10009f820 (qstring fixup/length), and frees the old buffer with qfree
(func_0x0001003afc60). Error/trap paths: returns -1 when `param_2` is NULL, when db+0x5a8
is 0, or when the first `netnode_qsupstr` returns <= 0; returns the raw length when the
magic does not match or the subnode lookup yields -1. db offsets: +0x668 (handle), +0x588
(comment netnode), +0x5a8 (comments-present flag).

## get_func_frame (0x1000e2560)

Fills a `tinfo_t` (`param_1`) with the frame/stack information of the function described by
`param_2` (`*param_2` = function EA). It resolves the EA to a function with FUN_10006ac40
(returns -1 when no function owns the EA), then calls FUN_1000cd580(db, tinfo, func) to
build the type; returns 1 only if that succeeds. This address is also exported under the
alias `tinfo_get_func_frame` (ordinal 1776), so the two names share one implementation.
Error/trap paths: returns 0 for a NULL function pointer, an unknown EA (-1 from the
lookup), or a failed tinfo fill. db offset: +0x668 only.

## get_func_ranges (0x100223e80)

Returns the address ranges of a function, either into a caller `rangeset_t` (`param_1`) or
as a single `range_t` value. It first validates the function with FUN_10021f660(db, func,
1) (1 = include tails/allow non-main chunk). With an output set: on invalid input returns
-1, otherwise adds the main range (`func_t` itself begins with start/end EA) and each of
the `*(int*)(func+0x80)` tail ranges stored as 16-byte entries at `*(func+0x88)` via
`rangeset_t_add`, and returns the end EA of the last added range (read from the rangeset
internals). With a NULL output set: on invalid input returns -1, otherwise returns
max(func+8 end EA, end of the last tail range). Error/trap path: -1 only for an invalid
function. db offset: +0x668.

## get_func_bitness (0x100223d20)

Returns the bitness byte of a function (`int get_func_bitness(const func_t*)`). It looks the
function up by `*param_1` (start EA) in the container at db+0x538 using FUN_10013ab00 and
returns the byte at offset +0x2b of the resulting record (`func_t` bitness field). Error
path: returns 0 for a NULL pointer or a failed lookup (no -1 sentinel). db offsets: +0x668,
+0x538 (function map/tree).

## get_func_chunknum (0x100223d60)

Maps an address to the chunk number of a function: 0 for the main chunk, 1..n for the
tail chunks, -1 when the address does not belong to the function. Short-circuits to 0 when
`pfn->start_ea <= ea < pfn->end_ea`; otherwise calls FUN_10021a110(db, func, ea) to resolve
the owning chunk record and computes `((chunk - pfn[0x11]) >> 4) + 1`, i.e. the 1-based
index into the 16-byte tail-range array at func+0x88. Error/trap paths: -1 for NULL
function, `ea == BADADDR` (-1) or no owning chunk. db offset: +0x668.

## get_func_num (0x100223e20)

Returns the 0-based index of the function containing an EA in the database's sorted
function index (`uval_t get_func_num(ea_t)`), or -1. It ensures the index is built via
FUN_1002224b0(db+0x630), looks the EA up in the netnode at db+0x588 (written as
`plVar3 + 0xb1` qwords = +0x588) with FUN_10013ab00; if the record has bit 15 of the
flags at +0x10 set (tail chunk), it re-looks-up the parent start EA stored at +0x18. It
then binary-searches the vector at db+0x630 (base at +0x18, count at +0x20) of 16-byte
entries keyed by start EA and returns the matching entry index, or -1 when the key is
absent. Error/trap paths: -1 for an unknown EA, a dangling tail parent, or a key mismatch.
db offsets: +0x668, +0x588, +0x630 (+0x18 data, +0x20 count).

## get_func_qty (0x100223e40)

Returns the number of functions in the database (`size_t get_func_qty(void)`): it
ensures the index at db+0x630 is current with FUN_1002224b0 and returns the count field at
db+0x630+0x20. No error path. db offsets: +0x668, +0x630, +0x20.

## get_enum_id (0x1000e9880)

Thin forwarder: calls FUN_1000e7f20(db, param_1, param_2, param_3, 0) and returns. Three
caller arguments (two 64-bit - a name/qstring and an out slot - and one 32-bit) are passed
through verbatim with a trailing 0 flag; all logic and error handling lives in the callee.
db offset: +0x668.

## get_idcv_attr (0x100346060)

Looks up an attribute of an IDC value: `(out, v, name, allow_global)`. It takes the global
IDC mutex at 0x101fe5a88 and gets the current interpreter state with FUN_10034a670.
If `v` is NULL it resolves `name` as a global: `find_idc_gvar()`; if absent it resolves a
numeric id with FUN_100349af0 and, on INT_MAX, sets the error string and returns 0x602;
otherwise it writes `out = {type 6, id}` (after `free_idcv`). If `v` is non-NULL it must be
type 5 (object) or it reports 0x5fc. For objects it reads the object pointer at v+8, walks
the attribute std::map (sentinels at +0x19, keys at +0x20/+0x28, strcmp via
func_0x0001015f0e32), and if not found asks FUN_100340ff0; when that fails (-1) it may
retry global scope through FUN_100341420 (scope initialized by FUN_10033d320(buf,0,1))
when `allow_global` is set, else it formats an error with FUN_10002cc20 using the class
name from FUN_10034a590(obj+0x14), sets it and returns 0x602. Found values are copied into
`out` with `copy_idcv` ({type 2, ...}) after freeing the old value. Every path unlocks the
mutex; error returns are 0x5fc (bad type) and 0x602 (not found). No db_info field is
touched; the only global is the mutex at 0x101fe5a88. idc_value_t is 0x20 bytes (type byte
at +0, payload at +8).

## get_idcv_class_name (0x100346580)

Returns the class name of an IDC object value into a qstring-like output: `(out, v)`. If
`v` is NULL or `v->type != 5` it writes 0x5fc into the thread-local error slot
(GS:[0x58] + __tls_index*8 + 0x108) and returns 0x5fc. Otherwise, for a non-NULL `out`, it
gets the class descriptor with FUN_10034a590 (the same resolver used by get_idcv_attr) and,
unless `out` already aliases the descriptor's own name string (descriptor+0x18), copies
that name with FUN_10002b4d0 when its length (descriptor+0x20) is non-zero, else clears
out[1]. Error/trap paths: 0x5fc for NULL/wrong-type input; no db_info field is touched,
only the TLS error variable.
