# ida4 - ida.dll export slice (lines 700-760)

Private Ghidra 12.2 project `zerg-work/ida4/ghidra-project` (ida4), ida.dll imported once with `-noanalysis`, exports decompiled by name with `DecompileSelected.java`. Image base 0x10000000; addresses below are as rendered by Ghidra.

Layout note used by most of these exports: the global at 0x101fddb40 is the database context; `[ctx+0x668]` is the BDS-like database object ("db"). Observed db offsets: `db+8` type-library root (til), `db+0x538` segment interval vector (data pointer `+0x558`), `db+0x588` function-chunk interval vector, `db+0x730` a one-byte reference-iteration state. Interval vectors hold `{start, end}` 16-byte records; element access is journaled through FUN_10013bf70 when the database is journaling/checkpointed.

## get_named_type @ 0x100285240

Looks up a type by name in a til. `param_1` is the type library (0 means the database's own til: `[ctx+0x668]` then `+8`); NULL/empty name or NULL til returns 0. With flag bit 0 it first resolves the name through the ordinal hash (thunk 0x100260680) and FUN_10027c2d0(ordinal); it then parses the returned record: flags dword, NUL-terminated name (strlen thunk 0x1015f0dd2), a computed size `5 + (flags<0 ? 4 : 0) + strlen(name)`, then up to three NUL-terminated strings (field list, comment, struct/class) and one value byte, delivered through `param_6/param_5/param_7/param_8`, tid through `param_9`, record/size through `param_4`. Otherwise it picks the hash table at `til+0x38` (bit 0 clear) or `til+0x40`, searches it with FUN_10027b590, and on a miss (unless flags 0x20 or 2) recurses into the included tils (array `til+0x18`, count `til+0x10`) with FUN_10027c340, returning 2 for a hit inside an include. Return codes: 0 not found, 1 found, 2 found in an include. No direct trap path; `interr`/`swi(3)` can only surface from the helpers.

## get_numbered_type @ 0x1002855a0

Ordinal counterpart of get_named_type: `param_1` is the til (0 -> `[ctx+0x668]` then `+8`), FUN_10027c2d0(ordinal) fetches the type record, and the same record walker emits the type pointer (`param_3`), three strings (`param_5`, `param_4`, `param_6`) and one value byte (`param_7`) using the strlen thunk 0x1015f0dd2. Returns 0 when the ordinal is absent, else 1. No trap path.

## get_next_func @ 0x100223fb0

Walks the function-chunk interval vector at `db+0x588`. FUN_10013a9d0(container, ea) returns the index of the interval strictly after the one containing ea (binary search in FUN_1001ca2c0, bounds-checked), and FUN_10013aea0(container, idx) returns that interval's start ea after journaling a touch through FUN_10013bf70. The loop skips entries whose flag dword at record `+0x10` has bit 15 set (hidden/thunk chunks) by restarting the search at the hidden chunk's start ea, and stops at the first non-hidden chunk. The listing renders a void signature and no explicit return; the found chunk start is in `*puVar3`, so the returned register is inferred rather than proven.

## get_prev_func @ 0x100224070

Mirror image of get_next_func over the same `db+0x588` vector: FUN_10013aa60(container, ea) locates the interval strictly before ea (binary search plus `func_0x10006fac0` element access), FUN_10013aea0 fetches the start ea and journals it, and hidden chunks (bit 15 of `+0x10`) are skipped by continuing from their start. Stops at the first non-hidden chunk; same decompiler-artifact caveat about the return value.

## get_next_func_addr @ 0x100224010

Takes a function handle `param_1` and an address `param_2`; returns BADADDR if `param_1` is NULL or `param_2 == -1`. It initializes a func-tail iterator with FUN_100048a40(`iter`, `param_1`, BADADDR) and scans the tail chunks held in `iter[0x11]` (count `iter[0x10]`, current index in `iStack_20`). For each `{start,end}` tail it tests `ea = param_2+1`: if `ea < end` it returns `ea` when `start <= ea`, otherwise remembers the smallest start above ea; when the tail list is exhausted it returns that smallest start or BADADDR. On the return path it releases the iterator with FUN_10013bc10, which decrements a refcount at `+8` and reaches the trap path `interr(0x28)` + `swi(3)` on underflow (skipped when `under_debugger` is set).

## get_next_seg @ 0x1000843c0

Takes an ea and returns the segment interval containing the next segment. Reads the segment vector (`db+0x538`, data at `db+0x558`); if empty returns NULL. Index is obtained from thunk 0x10006e050 (segment count), element via thunk 0x10006fac0. If `ea < seg.start` it journals the access (FUN_10013bf70 on `vector+0x40`) and returns the element; otherwise the ea is past the last segment and it hits the trap path `interr(0x44f)` + `swi(3)` (the interr is skipped when `under_debugger` is set, but `swi(3)` executes either way).

## get_prev_seg @ 0x1000843e0

Takes an ea and returns the previous segment interval. Uses count `[db+0x558]+8`, binary-searches the segment vector for the last segment whose start is <= ea (FUN_1001ca2c0), and rejects the one-past-end result; if the found index is -1 returns NULL. On success it journals (FUN_10013bf70 on `vector+0x40`) and returns the element. Empty segment vector returns NULL. No trap path of its own.

## get_next_cref_from @ 0x1000b4e90

Iterates code references *from* an ea. Saves the iteration state byte at `db+0x730` (expected value 0x15 while a reference search is active); when `param_1 < param_2` with a span under 0x40 and the state is active, it verifies the current interval with FUN_10006dd90 and advances with FUN_1000b2b40; otherwise it performs the general next-code-ref search FUN_1000b2e20(db, &out, ea). The saved state byte is restored whenever a result other than BADADDR is produced. No direct trap path; errors would come from the ref-search helpers.

## get_next_cref_to @ 0x1000b4f40

Iterates code references *to* an ea: saves the state byte at `db+0x730`, calls FUN_1000b2d70(db, &out, ea), and restores the state byte when the result is not BADADDR. Thin wrapper, no trap path of its own.

## get_original_qword @ 0x1001e74a0

Reconstructs the original 8 bytes at an ea from the patched database image. Reads the db object, gets the patch/skip count via FUN_1000739b0(db, ea), reads two 32-bit halves with FUN_1001e4500 (the second at `(db[3]+0x10) & (ea+4)`), and asks FUN_1001da1c0(*db, 3, 0x20) for a byte-order/state test. It then combines the halves by shifting one by `(count << 2) & 0x3f` and OR-ing the other, swapping which half is shifted based on the test result. No trap path in the export itself; part of the get_original_byte/word/dword/qword family.
