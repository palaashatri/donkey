# addfam - 10 ida.dll exports (frame/type/undo/segment-reference helpers)

Provenance: `ida.dll` (IDA Professional 9.3) imported with `-noanalysis` into a private Ghidra 12.2 project
(`C:\Users\palaa\code\zerg-work\addfam\ghidra-project`, project `idaProj`); all ten exports decompiled by name in one
`-process` run with `DecompileSelected.java`. Raw C output: `C:\Users\palaa\code\zerg-work\addfam\decomp\`.
Shared naming used below: `0x101fddb40` is the current global database context (established in the report); `ctx+0x668`
is the `db_info` object. Addresses are image-base-relative file addresses (Ghidra base 0x100000000).

## add_base_tils @ 0x100284bd0
Thin forwarder: it fetches `db_info = *(ctx+0x668)` and passes it, plus its five arguments unchanged, to
`FUN_1002777e0` (0x1002777e0), returning that call's result - there is no local validation, no trap path, and no
db_info offset beyond `ctx+0x668`. The callee is a declaration-list loader: it duplicates the string argument
(qstrdup), splits it on commas, and for each token resolves/creates a type in a type library. It uses the til pointer
given in arg 3, or falls back to `param_1[1]`: if that pointer is null it raises `interr(0xc93)` and then `swi(3)`
(debug-breakpoint trap) unless `under_debugger` is set (then it traps directly). Tokens are checked with
`FUN_10027d6a0`, looked up/loaded with `FUN_1002752e0` against the type-system object at `*(db_info[0]+0x688)`, and
accepted types are appended to the til's type vector at `+0x18` (count `+0x10`, flags `+0x20 |= 0x40`, growth via
`qrealloc`; a failed allocation instead formats an error with `FUN_10002cc20`). Already-present types are formatted
with the "not added" text at `UNK_1019b3980` and dropped with `FUN_100275190`. The newline-joined result string is
rebuilt in the output qvector (arg 2). Return value summarizes the tokens: 1 = all added, 0 = at least one failed,
2 = all were already known/duplicates.

## add_frame @ 0x100256660
Validates and resizes a frame. It fails (returns a masked false) when the frame pointer is NULL, when the owner/marker
field at `frame+0x18` is not -1 (i.e. the frame is already initialized), or when `frsize` is negative; otherwise it
first calls `FUN_10024ee70(db_info, frame, frsize, frregs)` to initialize the frame metadata, then
`FUN_100255e90(*(*db_info+0x668), frame, frsize, frregs, argsize, 1)` to apply the real resize. `FUN_10024ee70` stores
`frsize` at frame `+0x20`, `frregs` at `+0x28`, sets `frame+0x18 = frame.ea` at the end, builds a 0x20-byte name for UI
messages, and creates the two implicit stack members (saved registers, arguments) with `FUN_10024f2b0` using flags
0x1000/0x2000. `FUN_100255e90` is the heavy worker: it validates the same fields, moves/creates stack members for
arguments (`+0x30` argsize) and saved registers, adjusts all members above the changed regions, marks the frame dirty
(`flags |= 0x40000`), notifies via `FUN_1002220a0`/`FUN_10021f940`/`FUN_10021f970`, and walks incoming references
(`xrefblk_t_first_to`, `FUN_10021c1e0`) to fix them when the frame size changed. Return value is the worker's boolean.

## add_frame_member @ 0x100256700
Thin forwarder to `FUN_10024f0c0` (0x10024f0c0) with `db_info` (ctx+0x668) and six arguments; no local checks or
traps. The callee adds/updates one frame or struct member: it rejects a NULL member pointer, resolves the member's
owner address (`FUN_10006ac40`) and its tinfo (`FUN_1000cd580`), builds a member descriptor from the member name
(strlen + qvector copy), the bit offset (`arg*8`), the supplied tinfo (`copy_tinfo_t`) and an optional vdloc_t
(copied field-wise from arg 6), then applies it with `set_tinfo_property4(..., 9, ...)`. It returns true iff that
property write succeeded; all temporary tinfos and qvectors are cleared on both exits. Only db_info access is
`ctx+0x668`; allocation failures are left to the qvector/qstrdup helpers.

## add_spaces @ 0x10009fac0
Pure string helper - no db_info access. Given a buffer, its size (`param_2`) and a target visible width (`param_3`),
it measures the visible length of the existing color-escaped string and appends spaces until the width is reached.
The scan walks the string: UTF-8 lead bytes >0x7F are consumed with the exported `get_utf8_char` decoder (one visible
char per sequence; malformed sequences advance one byte); control bytes 1 and 2 are IDA color escapes - byte 1 may be
followed by a `"(...)"` form skipped in up to 16-byte strides, then two bytes are consumed and nothing is counted
visible; byte 3 consumes two bytes and counts one visible char; byte 4 consumes one byte and counts nothing; all
other bytes count one visible char. Padding writes ' ' at the string end; if the write pointer reaches the buffer
end it clamps to `buf+size-1` and writes a NUL there (silent truncation). A buffer that is already full before
padding raises `interr(0x206)`, and a buffer that cannot hold the final terminator raises `interr(0x207)` - each
followed by `swi(3)` (when `under_debugger` is set only the message is skipped, the trap still executes). Returns the
pointer just past the last written byte.

## add_stkvar @ 0x100256740
Creates a stack variable for a frame member. It takes `db_info = *(ctx+0x668)` and looks up the frame owning the
address at `member+0x10` with `FUN_10021b5c0` - a get_frame-style resolver that queries the container at
`db_info+0x588` (`FUN_10013ab00`), checks the entry flag bit 0x8000 at entry `[2]`, and validates the address range
against the segment lookup (`FUN_1001ca270`, `FUN_10013bf70`). If no frame is found it returns 0. Otherwise it
materializes the frame with `FUN_100250e50` (which, while `frame+0x18` is -1, posts UI callback 0x3b and initializes
via `FUN_10024ee70`/`FUN_100255e90`), computes the member's stack offset with `FUN_1002506a0` (frame fields `+0x10`
flags, `+0x20` frsize, `+0x28` frregs, `+0x30` argsize, plus function bitness), and builds a tinfo for the new
variable: dtype is either a fixed 0x400 or, when flag bit 0 of `param_4` is set, `get_dtype_flag(member_dtype_byte at
param_2+5)`; `FUN_100267fb0` converts that dtype to a tinfo (it maps dt encodings to sizes and can call back into the
UI with callback 0x7d5 for complex types). If conversion fails the tinfo is cleared and it returns false; on success
it installs the member type with `FUN_10024fa10` (`set_tinfo_property4` property 9 plus 0xb/0xc, struct-member
references, notification hook at `0x101fddab8`), clears the tinfo, and returns `member_id != -1`.

## add_undo_record @ 0x10010e9f0
Undo-buffer writer. The undo manager hangs off the global context at `ctx+0x718`: circular record list with sentinel
at mgr+8, record count at `+0x18`, current-record pointer at `+0x20`, byte capacity at `+0x60`, bytes used at `+0x68`,
flag bytes at `+0x78`/`+0x79`. Records are doubly linked via `[0]`/`[1]` and carry two growable payload vectors at
`[2..4]` and `[5..7]`. If the record count is 0 the function does nothing and returns 1. Otherwise it asserts
`used < capacity` (`interr(0x6dc)` + `swi(3)` trap on violation); if free space cannot hold `size+10` it trims history:
sets `+0x79` and posts one UI message via `callui(0x17)` through `FUN_10004bc80` (string at `UNK_101997e10`), walks
the oldest records subtracting both payload sizes from `used` (`interr(0x6df)` + trap if a record claims more bytes
than are used), and either discards the whole list with `FUN_10010d570` (frees both payload vectors and each record),
resetting current/used/flags and returning 0, or unlinks and frees individual records, decrementing the count, until
enough space exists. It then selects the payload vector by the record tag (a record-state/tag mismatch raises
`interr(0x6d2)` + trap) and appends the tag, the size and the raw data using `FUN_10004bdc0` (pack_dd varint append)
and `FUN_1000497a0` (raw memcpy append), adding the growth to `used`. Returns 1 on success.

## add_user_stkpnt @ 0x100256860
Adds a user stack-pointer delta. It resolves the frame for the given address with `FUN_10021b5c0(db_info, ea)`
(db_info from `ctx+0x668`); if none is found it returns 0. It then calls `FUN_10024f7e0(db_info, frame, ea, delta)`,
which inserts the entry into the frame's sorted stack-point array (count at `frame+0x44`, array at `frame+0x48`,
0x10-byte entries): it finds the slot with `FUN_100253340`, shifts all following entries by the delta, grows the array
with `qcalloc(0x20,0x10)`/`FUN_100253740` when needed, and updates the function's stack range via `FUN_10021f940` or
`FUN_100220650` depending on the UI flag returned by `func_0x000100131b40`. A failed array allocation reports via
`FUN_1000743d0(&UNK_1019b1df0)` and then `swi(3)` traps. On success the caller marks the address with
`func_0x00010007e680(ea, 2)` and returns 1; otherwise 0.

## add_regarg @ 0x100309020
Thin forwarder: passes `db_info` (ctx+0x668) and four arguments to `FUN_1003085a0` (0x1003085a0); no local checks or
traps. The callee registers a register-argument description on a function: it rejects a NULL function or one whose
`+0x10` flags dword has bit 0xF set, serializes the type string (`serialize_tinfo`, flags 0x110), then finds or
creates a 0x18-byte entry in the function's regarg array (count at `func+0x70`, pointer at `func+0x78`, grown with
`qrealloc`) keyed by the register number. It frees the old type/name strings, stores qstrdup'd copies of the new type
and name, and notifies with `FUN_100308b50(db_info, func, 1)`. An empty type and empty name make it a no-op; a
`qrealloc` failure calls `FUN_1000743d0(&UNK_1019bc390)` and then `swi(3)` traps.

## add_refinfo_dref @ 0x1000b4850
Builds the address reference implied by a `refinfo_t`. It first calls `calc_reference_data(&target, &base, ...)` and
returns -1 if that fails. The dref type is `param_5`, or `param_5|0x100` when the refinfo flags byte at `param_3+0x18`
has bit 0x20. It resolves the target item (instruction address `insn+0x10` offset by `param_6` through the unresolved
thunk at 0x1000977e0), chooses the dref type (`|0x40` when the resolved item differs from the raw target), and calls
the exported `add_dref` (0x1000af2f0) from the instruction address. If the target is a tail byte (flags & 0x600 ==
0x200) it normalizes to the head item; if that head is a pointer-typed data item ((flags & 0x600) == 0x400 and dt type
0x6xxxxxxx) and the instruction's own item is real instruction bytes ((flags & 0x600) == 0x600), it scans the
operand array at `insn+0x2a` (8 operands, stride 0x28): an operand whose type byte (at op-1) is 2..7 and whose value
equals `param_6` yields its index, which goes to `FUN_1000b1180` with the target delta and dref type to install the
operand offset (get_stroff_path / visit_stroff_udms machinery). Finally, unless refinfo flags bit 0x80 is set and
provided the computed base differs from the instruction address, it adds a second dref to the base when the base is
not the segment base of the target segment (`get_segm_base`), with type bits `(dref & 0x20)|0x81`. Returns the target.

## add_segment_translation @ 0x10020eba0
Maintains a segment's selector-translation vector and returns 0 immediately for a BADADDR (-1) segment. It reads the
current translations for the segment from its netnode with `FUN_10020d420` (`ea2node(seg)`, `netnode_supval` tag 0x11
with the 0x53 array header, up to 0x40 qwords, copied into a qvector with `qvector_reserve`), appends `param_2` (the
new selector value), and writes the vector back with `FUN_10020e7b0` (`netnode_supset` tag 0x11 of
`[count][values...]`; an empty vector deletes the supval and sets the db_info cache at `+0x530` to -1, otherwise the
cache is set to 1). On success it calls the invalidation/notification thunk at 0x10027f690 with a {BADADDR,BADADDR}
range and flag 1, frees the vector, and returns 1; on failure it frees the vector and returns 0. The only db_info
offset used is `+0x530` (translation-cache state).
