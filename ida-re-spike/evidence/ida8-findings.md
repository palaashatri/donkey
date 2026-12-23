# ida8 findings - ida.dll export slice (lines 1600-1660 of ida-dll-exports.txt)

Method: `ida.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
(`zerg-work/ida8/ida8proj`) with `-noanalysis`, then the ten exports below were decompiled by name in one
`-process` run with `DecompileSelected.java`. Addresses are ida.dll virtual addresses (image base
`0x10000000`, matching the Ghidra addresses) and were independently re-derived from the PE export
directory. `FUN_xxxxxxxx` names are un-analyzed internal helpers (not exports); the global
`0x101fddb40` is the current database context, and `db_info = *(context + 0x668)` as established in
earlier findings.

## serialize_json @ 0x100363730

Allocates a 0x28-byte context with `FUN_1015ef998`, initializes it as an intrusive list sentinel
(self-pointers at +0, +8, +0x10), writes the 16-bit constant `0x101` at +0x18 and the caller's third
argument at +0x1c, then calls the JSON serializer core `FUN_100362750(param_1, param_2, 0, &ctx)` and
destroys the context with `FUN_100064250`. It returns the core's one-byte result. No `db_info` access
and no error path of its own: it is a thin allocation/teardown wrapper around the JSON writer, so
failure is visible only through the core's return value or an allocator failure.

## set_aflags @ 0x10007e6f0

`set_aflags(ea_t ea, uint flags)` with `db_info = *(context + 0x668)`. With `flags == 0` it walks the
std::map at `db_info + 0x4e8` (`db_info[0x9d]`; node color byte at +0x19, key at node+0x20), and if `ea`
is present erases the node via `FUN_100061bb0(&ea, &map, node, 0xd)` and calls `FUN_100069500(*db_info,
ea)` to invalidate the item. With `flags != 0` it inserts/updates the pair through
`FUN_100062490(&map, &ea, &flags, 0xc)`; on success it normalizes `ea` with the getinf-style lookup
`FUN_1001da070(*db_info, 0x1d)` and, when `[db_info+0x18]->+0x18 == 4` (32-bit address space), masks it
with `[db_info+0x18]->+0x10`, then stores the 8-byte `{ea, flags}` record through the internal netnode
helper `0x1003639d0` with tag `0x41` ('A'). Finally, if `ea` has loaded bytes (`FUN_1000bfd10`) or lies
in the rangeset at `db_info + 0x330`, and the global database-changed callback `0x101fddab8` is
installed, it invokes `callback(ea, 1)`. No trap path: an invalid `ea` is silently ignored.

## set_cmt @ 0x10007e8a0

`set_cmt(ea_t ea, const char *cmt, bool rptble)` with `db_info = *(context + 0x668)`. It returns 0 for
a NULL comment, and also 0 when `ea` is neither loaded (`FUN_1000bfd10`) nor within the rangeset at
`db_info + 0x330`, the comment is empty, and `0x1000c07b0(db_info)` is false (nothing to clear). It
duplicates the text into a qvector (strlen `0x1015f0e20`, reserve, memcpy `0x1015f0dc6`), normalizes it
via `FUN_100095e50`, journals the operation with `FUN_10006c370(tag 0x36, ea, rptble, text)`, and reads
the item flags with `FUN_10006d8f0(db_info, ea, 4)`. For an empty comment it checks the `0x800`
(FF_COMM) bit, clears the given kind with `FUN_100069e30` (non-repeatable) or `FUN_100069ea0`
(repeatable), then `FUN_10006ce80(db_info, 0, ea, rptble^1)` checks the opposite kind and, if that
reports < 0, `FUN_100067260` re-sets `0x800`. For a non-empty comment, unless the item is already code
(`(flags & 0x600) == 0x200`), it stores the text with `netnode_supset(ea, rptble, cmt, 0, 0x53)` (tag
'S'), sets `0x800` with the flag setter `0x100077350`, and on a real change calls
`0x101fddab8(ea, 1)`. For non-repeatable comments it finishes with `FUN_1000676d0(ea)`, journals tag
`0x37`, frees the buffer (`0x1003afc60`) and returns 1.

## set_compiler_string @ 0x100271fc0

`set_compiler_string(const char *compiler, uint options)`. Copies the input into a std::string; if it
contains ':' the copy is truncated at the colon and the pointer to the part after it is kept (a leading
colon drops the prefix entirely). It then builds a table of 0x18-byte `{name, value}` records with
`FUN_10023eed0` and compares the prefix against each name (`0x1015f0e32`). On a match it takes the
table's byte value and calls the exported `set_compiler(&value, ((options & 0xff) << 3) | 3, suffix)`.
With no match it returns 0, unless the prefix is at most one character long and a colon suffix exists,
in which case bit 4 is added to the option word and `set_compiler` is called anyway (default-compiler
fallback). All vectors are freed, and the result of `set_compiler` is returned. No `db_info` access in
this frame; the only trap path is the early false return.

## set_entry_forwarder @ 0x10024da70

`set_entry_forwarder(ea_t entry, const char *forwarder)` with `db_info = *(context + 0x668)`. Returns 0
for a NULL or empty forwarder. It normalizes the forwarder string into a local qvector with
`FUN_10024d630` (returns a data pointer and a count; the stored length is count-1, or 0 for an empty
vector), then stores the record through the internal helper `0x1003639d0` with the netnode at
`db_info + 0x7c0`, node `*db_info`, key `entry` and tag `0x46` ('F'). The vector is freed and it returns
1. No other `db_info` offsets; no trap path beyond the empty-string rejection.

## set_fixup @ 0x10009e240

`set_fixup(ea_t ea, const fixup_data_t *fd)`, stack-protected with cookie `_DAT_101fb7140` checked by
`FUN_1015efaf0`. With `db_info = *(context + 0x668)` it first encodes the fixup via
`FUN_1000993f0(db_info + 0x7d0, &ea, fd, 0xa9)` and `FUN_10009c9c0(buf, 0x30, fd)`, then writes it to
the netnode at `db_info + 0x7c8` through `0x1003639d0` (encoded length and constant `0x153` prepared in
the call's stack-argument slots). If the flags from `FUN_100131b40` have bit 1 clear, it re-examines the
item: for code (`(flags & 0x600) == 0x200`, flags from `FUN_10007c630(ea, 4)`) it takes the possibly
adjusted address (`FUN_10007e590`), decodes the instruction into a local insn_t
(`FUN_100048a90`/`decode_insn`/`FUN_1000bd520`) and re-plans it; for a tail item
(`(flags & 0x600) == 0x400`) it clears the low byte of the encoded size and calls
`FUN_10009a030(db_info, addr, ea, 0)` to refresh the item. Trap paths: the stack-canary check (fail-fast
on corruption) and the silent skip of reanalysis while updating is disabled.

## set_frame_size @ 0x1002571d0

`set_frame_size(func, size, delta, stkvar)` is a one-line forwarder:
`FUN_100255e90(db_info, func, size, delta, stkvar, 0)` with `db_info = *(context + 0x668)` and a
trailing literal 0 (likely "don't allocate memory / don't touch stack variables"). No `db_info` field
offsets are touched in this frame and there is no trap path of its own; all validation and failure
handling live in the implementation at `0x100255e90`, and the decompiled text shows no returned value.

## set_idcv_attr @ 0x100347740

`set_idcv_attr(const char *obj, const char *key, const idcv_t &value, bool deep)` returns an error code.
With `obj == NULL` it resolves `key` as a global IDC variable (`find_idc_gvar`): unknown name ->
`set_error_string(0, key)` and qerrno `0x602`; found -> `copy_idcv` into it and 0. With `obj[0] == 0x05`
(dictionary/object idcv) it copies `key` into a std::string. For `deep == 0` it does a single lookup
`FUN_10033d690(*(obj+8), &key)`, copies the value and returns 0. For `deep != 0` it opens a dirtree
iterator (`FUN_10033d320(iter, 0, 1)`), walks entries from index `[*(obj+8)+0x14]` (`FUN_10034a600`,
next index at entry+0x10, name index at entry+0x34), and calls the recursive setter
`FUN_10033fce0(iter, dir, entry_idx, &key, value, 0)` for each named child; the first failure returns
`qerrno()` after `FUN_10033d5c0(iter)` cleanup. Any other type byte returns qerrno `0x5fc`. Trap paths:
`0x602` unknown global, `0x5fc` bad object type, plus the propagated error from the recursive setter.

## set_import_name @ 0x100302ba0

`set_import_name(ea_t ea, const char *name, flag)` with `db_info = *(context + 0x668)`. It normalizes
the name through `FUN_1002fcdb0(db_info + 0x740, &name)` - the imports container at `db_info + 0x740`.
If the third argument is 0 it stores the pair with the internal helper `0x100363930(&ea, db_info, name,
0x153)`; otherwise it calls `0x1003639d0` (arguments partly lost by the decompiler), i.e. the same
tagged-blob store family used by `set_fixup` and `set_aflags`. No `db_info` offsets beyond +0x740 and no
explicit trap path in this frame.

## set_jumptable @ 0x100148600

`set_jumptable(ea_t ea)` calls the item-flag setter `0x100077350(db_info, ea, 0x80000000)` - the same
helper `set_cmt` uses with `0x800` (FF_COMM) - with `db_info = *(context + 0x668)`. If the returned low
byte is non-zero (the flag word actually changed) and the global database-changed callback
`0x101fddab8` is installed, it invokes `callback(ea, 1)`, and returns the result masked to 8 bits. No
trap path: an invalid `ea` simply yields 0.
