# ida5 - ida.dll export slice (lines 1100-1160 of ida-dll-exports.txt)

Worker: ida5. Target: `C:\Program Files\IDA Professional 9.3\ida.dll`
(sha256 `c73b7eba74b55b834f5b5aa024c33d6d83009166fffc79c6d83fa3a70da327a1`, image base `0x100000000`).
Method: imported once into a private Ghidra 12.2 project (`zerg-work/ida5/ida5.gpr`) with `-noanalysis`,
then decompiled 24 candidate exports by name in a single `-process` run (`DecompileSelected.java`);
per-export C output is in `zerg-work/ida5/decomp/`. All addresses below are VAs. `DAT_101fddb40`
is the process-wide `db_info` pointer in ida.dll's .data; offsets are given as `db_info+0xNNN`.

## 1. `lookup_loc_converter2` @ `0x100103e80`

Looks up a location converter (the object that maps debugger/source locations for the debugger
UI) in the global converter registry and returns it. It takes the shared registry lock via
`FUN_1000fa390(&ctx)`, performs the lookup with `FUN_1000fe490(ctx[0], param_1, param_2, 1)`
(last argument 1 = resolve/create), and always releases the mutex at `ctx[0]+0x48` with
`qmutex_unlock`. It touches no `db_info` field directly - the only fixed offset is the mutex at
`+0x48` of the registry context (the same lock object that `navstack_t_register_live` takes, see
#10). No trap path: there is no error branch, the result is whatever the registry lookup returns,
and the lock is released on the single fall-through path.

## 2. `ltype_info_t__fill` @ `0x10015f380`

Fills a 2-byte local-type descriptor (`param_1`) from a type-info handle (`*param_2`) by querying
`get_tinfo_property` three or four times. Byte 1 is set to `property(5) != 0` (a boolean trait);
byte 0 becomes `0x3d` ('=') when `property(0x120)` is set; otherwise, if byte 1 is clear, byte 0 is
`property(2) & 0x3f`, and if byte 1 is set, byte 0 is `property(0x122)`. So the descriptor is a
compact (kind, flag) pair, with 0x120 acting as an override that forces the '=' code. Key callee:
the exported type-system accessor `get_tinfo_property`. No `db_info` offsets are touched and there
is no trap path - the routine is a pure field extraction that always returns.

## 3. `make_name_public` @ `0x100098230`

Promotes the name at `ea` to a public name. It fetches the database core from `db_info+0x668`,
reads the item flags with `FUN_10006d8f0(core, ea, 4)` (the exported flags getter, itself covered
as `FUN_10006d8f0`), and only acts when one of the name-type bits `0xc000` is present: it calls
`set_abits(ea, 4)`, then `FUN_1000956b0(core, ea)`; a non-zero answer routes to `FUN_100095820()`
(the same fallback `set_name` uses when a rename is refused) and returns, while zero routes to
`FUN_100090900(core, ea)` (the shared rename/refresh path also exercised by `set_name` at
`0x100098650`). `make_name_weak` @ `0x1000982d0` is byte-for-byte the same shape with
`set_abits(ea, 8)`. `db_info` offset: only `+0x668` (database core). No trap path - with no name
bits set the function silently does nothing, and it never raises.

## 4. `mem2base` @ `0x10025e700`

Copies a memory buffer (`param_1`) into the database for the EA range `[param_2, param_3)`.
It first splits/adjusts the loader input via `FUN_10025bee0(input, start, end, end-start, param_4)`,
suppresses autoanalysis with `show_auto(ea, 0)`, and sizes items with `nbits(ea)` (the
address-width helper decompiled at `0x10007d950` in the same run).
If the input object's byte at `+9` is clear (uncompressed path) it writes
`ceil(bits/8) * (end-start)` bytes with `put_bytes`; otherwise it saves, clears and restores the
core byte at `core+0x68` around a `FUN_100076a60(db, ea, buf)` packed write. `db_info` offsets:
`+0x680` is the loader input object (its first field backs onto `db_info`, so `*input+0x668` is the
same database core as `db_info+0x668` and `*input+0x680` the same input again); the core byte
`+0x68` is toggled around the compressed write. Trap path: on the uncompressed path, when the
input's cancel flag at `+10` is set and `callui(0x1b)` says cancel, it calls `FUN_1000a3330`
("The file loading process has been cancelled by the user.") - a fatal path that does not return.
Returns 0 when `end < start`, else 1.

## 5. `merge_handler_dtr` @ `0x100131be0`

Destructor for a merge handler. It saves the current database-context id (`get_dbctx_qty` /
`get_dbctx_id`, or -1 when no database is open), then for each owned sub-object at handler
`+0x38`, `+0x40` and `+0x48` it switches to that object's own dbctx (`switch_dbctx(obj->dbctx_id
at +8)`), invokes its virtual deleting destructor (`(*(*obj))(obj, 1)`), and nulls the field.
It sets the handler id at `+0x28` to -1 and unlinks itself from the global merge-handler registry
with `FUN_100130f40(&DAT_101fddcd0, handler)`. Finally, if the saved context is still valid
(index < `get_dbctx_qty()` and `FUN_10009ef90()` reports it alive) it switches back. Key callees:
`get_dbctx_qty`, `get_dbctx_id`, `switch_dbctx`, `FUN_10009ef90`. No `db_info` offset is used
directly - the dbctx layer owns the per-database pointers. No explicit trap path; the risk is
implicit (the virtual destructor is called with the handler's objects assumed live).

## 6. `merge_handler_perform_merging` @ `0x100131dd0`

The per-handler merge driver for one record range. It first checks that `handler[0xf]` equals the
global registration `DAT_101fdde70`; if not, then when `under_debugger` is clear it calls
`interr(0x7bd)` (internal error, non-returning) and otherwise executes `swi(3)` - the two explicit
trap paths. For a whole-database range (`param_3==0 && param_4==-1`) it picks "Comparing" versus
"Merging" from `DAT_101fddcc0 & 3` plus the merge-mode bytes `DAT_101fddde0`/`DAT_101fddde1`
(modes 4/5), and posts HIDECANCEL progress messages through `FUN_100056c60`/`FUN_100076b50`,
with the nesting counter `DAT_101fdde80` and a closing `callui(0x18,10,...)`. It clamps the range
end to `handler[0xd]`, writes "=== %zu %s" and "M:%zu,%zu:%d" trace lines to `DAT_101fdddc0`,
and on the first range (flag bit 0 at handler `+0x94` clear) calls the vtable start method
`(*(*handler+0x20))(handler)`. The actual diff/merge is `FUN_100160ec0(handler+10, index&0xff,
start, end)`; when the range list is exhausted it calls the vtable finish method `+0x28`, clears
the flag, and notifies `FUN_10012d180(handler[1], 4, -1, -1, handler)` and
`FUN_10012e540(&DAT_101fddcd0, param_5, handler[5], index&0xff, param_6)`. Returns the last
merge result (0 when no range). It touches no `db_info` field: its state is the globals
`DAT_101fddcd0` (registry), `DAT_101fdde70`, `DAT_101fddcc0`, `DAT_101fddde0`/`dde1` and
`DAT_101fdde80`.

## 7. `move_segm` @ `0x100211ec0`

Relocates segment `param_1` to new base `param_2` with option flags `param_3`. It rejects a null
segment or a fixed one (flags byte `+0x2c & 8`) with `0xfffffff8` (-8), resolves the segment by
start EA in the segment vector at `core+0xa7*8` (byte `0x538`) through `FUN_10013ab00`, and
requires the same descriptor (pointer-equal or `memcmp(...,0xc0)` equal) or returns `0xffffffff`.
It caps the new base at the address-space mask/limit `*(*(core+0x18)+0x10)` (`0xfffffff5` when
exceeded), computes `delta = (new - old) & mask`, rejects an odd delta with `0xfffffffa`, rejects
`|delta| > mask` with `0xfffffff5`, and returns 0 for a zero delta. Otherwise it saves and sets
the busy byte at `core+0x133` (byte `0x998`), optionally bumps the dword counter at `core+0x54`
(byte `0x2a0`) and calls `FUN_1002b06b0`, calls `FUN_10021a2c0(*core)`, executes the move with
`FUN_10020f190(core, segm, new_base, flags, local_16, &local_30)`, and restores state through
`FUN_10020f0e0(&local_38)`. `db_info` offsets: `+0x668` (core), core `+0x538` (segment vector),
`+0x18` (address-space descriptor, limit at `+0x10`), `+0x998` (busy byte), `+0x2a0` (counter).
Trap paths are the error returns above (no exceptions).

## 8. `name_requires_qualifier` @ `0x1000e2200`

Decides whether a name must be qualified by its scope, and optionally materialises the qualified
name. It reaches the name subsystem at `*(*(db_info+0x668)) + 0x700`, gets the current scope with
`FUN_1000d3410`, and when a scope exists asks `FUN_1000d0830(scope, *scope, param_3, param_4)`
whether the name in `param_3` collides in `param_4`'s context. On a true answer it writes the
qualified name into `param_1` (when non-null) via `FUN_1000c8a40(scope, param_1, scope_id,
param_4)` and returns 1; it returns 0 when there is no scope or no collision. `db_info` offsets:
`+0x668` (core) and then core `->0` plus `+0x700` (name subsystem). No trap path - it is a pure
predicate with an optional output buffer.

## 9. `navstack_t_stack_nav` @ `0x100104340`

Moves the current position in the navigation stack by a signed delta. `param_1` is the navstack
entry (first field = netnode id, byte `+8` bit 0 = a "busy/global" flag) and the database core is
`db_info+0x668`. If the flag is clear it reads the current stack index from the entry's netnode
with `FUN_100363820(&node, *core, 0, 0x41)` (altval-style getter, tag `0x41` = 'A'). For
`param_3==0` (backward) it rejects when `current < delta` and then negates the delta; otherwise
(forward) it rejects on the `~current < delta` overflow guard. It then calls
`FUN_100101140(core, entry, param_2, current+delta, param_5, 1)` - the same seek core that
`navstack_t_stack_seek` @ `0x1001043f0` forwards to, here with the final absolute flag 1 - and
returns 1 on success, 0 on rejection/failure. `db_info` offset: `+0x668`. Trap paths are the two
bounds checks returning 0; no exception is raised.

## 10. `navstack_t_register_live` @ `0x1001040d0`

Registers a navstack instance (`param_1`) in the process-wide live-instance list so it can be
updated when database contexts change. It locks the shared registry with `FUN_1000fa390(&ctx)`,
scans the vector `[ctx[0] .. ctx[0]+ctx[1]*8)` for a duplicate (duplicate registration is a
no-op), grows it with `qvector_reserve(ctx, base, count+1, 8)` if needed, appends the pointer and
increments the count, then unlocks `ctx[9]` - the mutex at `+0x48`, the same global lock taken by
`lookup_loc_converter2` (#1) and iterated by the routine at `0x1000fdd30` in the netnode-init
evidence. No `db_info` field is touched directly and there is no trap path; the only invariant is
that the mutex must be released on both the duplicate and the append path (it is, via the shared
label).

---

## Appendix - other exports decompiled in the same run (not written up)

These are in `zerg-work/ida5/decomp/` for follow-up; all within the assigned line range and
previously uncovered: `lower_type` @ `0x10028f180`, `make_name_auto` @ `0x100098150`,
`make_name_user` @ `0x1000982b0`, `make_name_weak` @ `0x1000982d0`, `map_code_ea` @ `0x1000beae0`,
`move_segm_start` @ `0x10020ed90`, `navstack_entry_t_deserialize` @ `0x100103ed0`,
`navstack_entry_t_serialize` @ `0x100103f10`, `navstack_t_get_all_current` @ `0x100103f90`,
`navstack_t_perform_move` @ `0x1001040a0`, `navstack_t_stack_jump` @ `0x100104320`,
`navstack_t_stack_seek` @ `0x1001043f0`, `netnode_altadjust2` @ `0x100363d50`.
(`navstack_t_init` @ `0x100104070` was already covered and is not repeated here.)
