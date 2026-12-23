# ida3 findings - ida.dll export slice (exports file lines 300-360)

Binary: `C:\Program Files\IDA Professional 9.3\ida.dll` (PE64, MD5 `cf08c92b26ce748a8a5b895c79aa816b`), image base `0x100000000` in the import (same address style as the existing `dll-decomp` evidence).
Workspace: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida3\ida3`, imported once with `-noanalysis` and 8 GB heap; the 10 exports below were decompiled by name in a single `-process` run with `DecompileSelected.java`. Key helper callees were decompiled in a second `-process` run. Raw C output: `zerg-work/ida3/decomp` and `zerg-work/ida3/decomp-helpers`.
Coverage: before selection each name was checked against every file under `ida-re/evidence/dll-decomp` and against `ida-re/report/ida-pro-reverse-engineering.md`; none of the 10 appears in either.

## Shared object model (dirtree_t, from the decompiled code)

- `dirtree_t` (`longlong*`): `+0x00` vtable; `+0x28` (slot 5) name-provider / FS object with its own vtable (`+0x08` child-name lookup, `+0x10` open-or-create by path+name, `+0x28` remove); `+0x30` entry array; `+0x38` entry count; `+0x48`/`+0x50` free-slot stack pointer/count; `+0x60` current directory node id.
- Entry (0xc0 bytes): `+0x00` qstring name; `+0x18` array of 9-byte child records; `+0x20` child count; `+0x70` lazily initialized payload; `+0xb0` parent node id; `+0xb8` flags (bit 0 set to mark dirty after any change, bit 2 = `0x4` tested as the "loaded" state).
- Child record = 9 bytes: `u64` node id + `u8` kind (`0` = file, nonzero = directory).
- Cursor = 16 bytes: `u64` node + `u8` kind (+ padding).
- Node `0` = root; `0xffffffffffffffff` = invalid. Sentinel cursor globals `0x101f6ccd0/d8` (root), `0x101f6cce0/e8` and `0x101f6ccf0/f8` (not found) are returned by the lookup helpers.

## Exports

### dirtree_chdir @ 0x100334c80 (export line 340)

Changes the dirtree's current directory. It first resolves the path with `FUN_10033a000` (`resolve_exact`: splits on '/', skips empty components, handles '.' and '..' by walking the parent field, and looks components up with `FUN_1003366c0`); the cursor comes back as `{node, kind}` on the stack. If the kind byte is 0 the target is a file, so it returns 3; if the node is -1 it returns 2; otherwise it calls vtable slot `+0x60` with `(this, old_cwd, new_node)`, stores the new node at `this+0x60` (`this[0xc]`) and returns 0. Offsets touched: current directory `+0x60`, entry array/count `+0x30`/`+0x38`, per-entry parent `+0xb0`. No direct `interr`; the `+0x60` vtable call is an indirect dispatch into the concrete dirtree implementation.

### dirtree_getcwd @ 0x10033be80 (export line 354)

Returns the absolute path of the current directory as a qstring. Argument 2 is the dirtree, argument 1 receives the qstring. It calls `FUN_100336f30` (`get_abspath`) with the current node from `dt+0x60` and no trailing slash; that helper walks the `+0xb0` parent chain and composes `/name/name/...` (node 0 short-circuits to `/`). The temporary is then copy-assigned into the caller's qstring with `FUN_10004c400` and freed (length cleared, `free` thunk `0x1003afc60`). No trap path; the only db-info offset read is `+0x60`.

### dirtree_findfirst @ 0x10033baf0 (export line 343)

Initializes a find-state and looks for the first entry matching a path pattern. It resolves the longest existing prefix with `FUN_1003394f0` and returns 0 if nothing resolves; the remaining pattern text is copied into the state qstring with `FUN_10002b4d0` (or the length at state+8 is zeroed when everything was resolved), and the index at state+0x20 is zeroed. Special case: resolved node 0 with an empty remainder stores node -1 at state+0x18 and returns 1. Otherwise it stores the node at state+0x18 and delegates the scan to `FUN_1003369f0` (inferred: the shared search engine used for the first match). Offsets: `+0x30`/`+0x38` entry array/count, `+0x60` cwd for relative paths, entry `+0x18`/`+0x20` records/count. No direct trap path.

### dirtree_findnext @ 0x10033bbb0 (export line 344)

Advances the find-state `{qstring pattern; node @+0x18; index @+0x20}` to the next name matching the pattern. It returns 0 when the node is beyond the entry count. For the directory entry it increments the index and walks the 9-byte child records: a file record (kind 0) asks the name-provider at `dt+0x28` (vtable+8) for the file's name, a directory record uses the child entry's own name, and `FUN_1003b4900` matches the candidate against the pattern with `*` and `?` wildcards (recursive on `*`). On a match it stores the index back and returns 1. Notable side effect: when a file's name lookup fails (dangling record), it calls vtable+0x68 to delete the record from the parent, memmoves the remaining records and decrements the parent count at entry+0x20. Offsets: entry `+0x18` records, `+0x20` count; record = u64 node + u8 kind. No direct `interr`.

### dirtree_mkdir @ 0x10033c070 (export line 361)

Creates a directory path one component at a time. A null or empty path returns 5. The path is copied into a scratch buffer, split on '/', empty components are dropped, and a vector of component qstrings (0x18 bytes each) is built. The walk starts at the root for an absolute path or at `dt+0x60` otherwise; '.' is skipped, '..' moves to the parent stored at entry+0xb0, and any other component gets a trailing '/' unless it is the last component of a path that did not end in '/', then `FUN_100338060` (open-or-create subdirectory) is called and the walk stops on a status > 1. `FUN_100338060` returns 0 = created, 1 = exists (or '.'/'..'), 5 = bad name, 8 = too many entries, and traps with `interr(0xd62)` if a component still contains '/'. The last component's status is returned (1 when the path is only separators). Offsets: `+0x60` start, entry array/count `+0x30`/`+0x38`, entry `+0xb0` parent, `+0xb8` flags.

### dirtree_link @ 0x10033bf10 (export line 357)

Links a name to a file or directory. It resolves the prefix with `FUN_1003394f0` and returns 5 if the prefix fails, the remainder is empty, or the remainder still contains '/'. The parent's absolute path is built with a trailing slash (`FUN_100336f30(..., 1)`) and the FS object at `dt+0x28` (vtable+0x10) is asked to open-or-create `(abspath, name)`; -1 returns 2. `FUN_100337860` then inserts (flag nonzero) or removes (flag 0) the child record: insert finds a rank (`FUN_100335ba0`), writes the 9-byte record (`FUN_100337530`) and calls vtable+0x68; removal finds the node, calls vtable+0x68 in remove mode, memmoves and decrements the count, and calls FS vtable+0x28. On failure it reports event 0x43 through `FUN_10006c370` and `FUN_100336330` with the name. Offsets: `+0x28` FS object, `+0x30`/`+0x38` entries, entry `+0x18`/`+0x20` records/count, `+0xb8` dirty flag. No direct `interr`.

### dirtree_bulk_move @ 0x10033b8b0 (export line 337)

The largest function in this slice. Inputs: a vector of 16-byte source cursors `{node, index}` (param_2), a target directory path (param_3), a rank limit (param_4, -1 = unlimited) and two optional output vectors (param_5 rank pairs, param_6 moved-item records). Sources are expanded into a 0x18-byte work vector `{src node, src index, dst cursor {node, index, kind}}`, resolving each source index against the entry table. The target directory is resolved by `FUN_1003383a0` (error 3 if it cannot be resolved). It then walks the target's child records, computes each item's insertion rank, unloads/reloads expanded directory state (bit 2 of entry+0xb8, `FUN_100197240`) with event 0x5a, and moves records with `FUN_100335ca0` (vtable+0x78 moved notification, vtable+0x98, memmove). Finally it emits event 0x5b with the moved vector and rank pairs and hands the rank vector to param_5. Trap paths: `interr(0xd66)` for an impossible source index, `interr(0xd67)` for a target rank that resolves past the directory, `interr(0xd65)` for a rank out of range - each followed by int3 (`swi(3)`) when `under_debugger` is set. Returns 0 on success, otherwise the resolver's error code.

### dirtree_change_rank @ 0x10033b8d0 (export line 339)

Reorders one entry inside its directory. It resolves the path prefix (`FUN_1003394f0`, returns 5 on failure), looks the entry up with `FUN_1003366c0` and, if found, calls `FUN_100335ca0` to move the 9-byte record to the requested rank and returns 0; if not found it returns `(kind == 0) + 2`, i.e. 2 for the directory-kind sentinel and 3 for a file-kind one. `FUN_100335ca0` locates the record in the directory's child array (entry+0x18, count +0x20), calls vtable+0x78 with (old rank, new rank), memmoves the record and, for file records, calls vtable+0x98 and fires events 0x5a/0x45. Traps live in that helper: `interr(0xd68)` when the destination rank is outside the array and `interr(0x6fd)` when the entry disappears, both followed by int3 under a debugger.

### dirtree_get_abspath_by_relpath @ 0x10033bbd0 (export line 346)

Produces an absolute path from a possibly relative one; param_1 is the output qstring, param_2 the dirtree. It resolves the longest existing prefix with `FUN_1003394f0` and returns 0 if nothing resolves. For a non-root prefix it builds the prefix's absolute path with `FUN_100336f30` and copy-assigns it (`FUN_10004c400`), freeing the temporary; then it appends '/' if the remaining text does not start with '/', and appends the remainder using its `strlen` (`FUN_10002b430`). Returns 1. Offsets: `+0x60` cwd for relative paths, `+0x30`/`+0x38` entries. No trap path.

### dirtree_get_dir_size @ 0x10033bc80 (export line 347)

Returns the number of child records in a directory node. It validates `id != -1 && id < dt[7]` (`+0x38`), computes `entry = dt[6] (+0x30) + id*0xc0`, calls `FUN_10033b2e0(dt, id, entry, 0)` (inferred: entry load/ensure) and returns the count at entry+0x20. Invalid ids return -1. No direct trap path; any consistency check would be inside the loader helper.
