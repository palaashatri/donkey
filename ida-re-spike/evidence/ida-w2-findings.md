# ida-w2 - ida.dll exports from lines 1600-1660

Worker: ida-w2 (swarm wave 6). Source: `ida.dll` from IDA Professional 9.3, imported once into a private Ghidra 12.2 project (`zerg-work/ida-w2`, `-noanalysis`, 8 GB headless heap), then the exports below were decompiled by name in one `-process` run with `DecompileSelected.java`. Raw decompiler output is kept in `zerg-work/ida-w2/decomp/` (not part of the shared evidence tree). Addresses are Ghidra VA (image base 0x100000000). All ten names were unchecked before this run: no `.c` file in `dll-decomp` carried them and the report did not mention them.

| Export | Address |
|---|---|
| set_idc_dtor | 0x10034be00 |
| set_idc_getattr | 0x10034be10 |
| set_idc_method | 0x10034be20 |
| set_idc_setattr | 0x10034c070 |
| set_import_ordinal | 0x100302c40 |
| set_item_color | 0x1001e7c90 |
| set_manual_insn | 0x1001e7e10 |
| set_noret_insn | 0x100224410 |
| set_header_path | 0x10035cc10 |
| set_node_info | 0x10024bba0 |

## set_idc_dtor - 0x10034be00

Registers (or replaces) the "dtor" handler index inside a caller-supplied descriptor object. It takes the global mutex at 0x101fe5a88, obtains the global name-registry handle via FUN_10034a670, and resolves `param_2` to an integer with FUN_100349af0 (0x7fffffff is the "not found" sentinel; a NULL name is stored as -1). The new index is written to descriptor offset +0x38, and the *previous* value is converted back to a name string that is returned to the caller: negative old indices index a builtin table at 0x101f6c2b8 with 0x28-byte records and count at 0x101f6c2b0 (first field is the name pointer), non-negative ones index the registry vector `{ptr,count}` reached through the handle (empty-length entries yield the shared empty string at 0x10198c24b), and out-of-range yields the fallback constant at 0x10198f3cf. Key callees: qmutex_lock/qmutex_unlock, FUN_10034a670, FUN_100349af0. No explicit trap path; the table accesses are bounds-guarded. set_idc_getattr (0x10034be10, field +0x30) and set_idc_setattr (0x10034c070, field +0x34) are byte-for-byte twins of this function that differ only in the descriptor offset they swap.

## set_idc_getattr - 0x10034be10

Identical logic to set_idc_dtor (see above) but swaps the integer at descriptor offset +0x30 - the "getattr" handler index. It locks 0x101fe5a88, resolves `param_2` through FUN_10034a670/FUN_100349af0 (0x7fffffff aborts the update silently, NULL maps to -1), stores the new index, and returns the previous handler's name: builtin names come from the 0x28-stride table at 0x101f6c2b8 guarded by the count at 0x101f6c2b0, registered names from the vector behind the registry handle, with 0x10198c24b as empty string and 0x10198f3cf as out-of-range fallback. Key callees: qmutex_lock, FUN_10034a670, FUN_100349af0, qmutex_unlock. No trap path; all indexing is range-checked.

## set_idc_method - 0x10034be20

Registry insert for a dotted attribute name. It rejects names without a '.' (returns 0), locks 0x101fe5a88, resolves the full name to an index with FUN_100349af0 (0x7fffffff aborts), copies the text after the first '.' into a temporary std::string, then does a red-black-tree find-or-insert keyed by that substring (strcmp via 0x1015f0e32; node layout: left/parent/right at +0x00/+0x08/+0x10, colour at +0x18, std::string at +0x20, int value at +0x38, allocated 0x40 bytes by FUN_1015ef998), and finally stores the resolved index at node+0x38. Returns 1 after unlock, 0 on early exit. Key callees: qmutex_lock, FUN_10034a670, FUN_100349af0, strchr (0x1015f0dd2), strlen/memcpy (0x1015f0e20/0x1015f0dc6), strcmp (0x1015f0e32), operator new (0x1015ef998), tree helper FUN_10002b020. Trap path: if the container size `param_1[1]` equals 0x3ffffffffffffff it calls FUN_10002b360 and then executes `swi(3)` (int3) - the std::map insert-overflow assertion.

## set_idc_setattr - 0x10034c070

Twin of set_idc_dtor (0x10034be00) for descriptor offset +0x34, swapping the "setattr" handler index. Same prologue (mutex 0x101fe5a88, registry FUN_10034a670, lookup FUN_100349af0 with 0x7fffffff sentinel and NULL -> -1), same old-value decoding (builtin table 0x101f6c2b8 with 0x28-byte records/count 0x101f6c2b0, registry vector, empty string 0x10198c24b, fallback 0x10198f3cf). Key callees: qmutex_lock/qmutex_unlock, FUN_10034a670, FUN_100349af0. No trap path.

## set_import_ordinal - 0x100302c40

Maintains the ordinal <-> module associations of an import descriptor netnode (handle seeded from `param_1`, value from `param_2`). It first calls FUN_1002fcdb0 on the database import table (db_info at 0x101fddb40 + 0x668, sub-object +0x740), maps the library name to a module node with FUN_10006ac40, then: for `param_3 == -1` it walks the tag-0x41 array (0x100363970/0x100363990/0x100363820), collects every index whose value equals the module node, deletes them (0x100363930), writes the module node under tag 0x4f, and moves matching 0x4f entries back to tag 0x41 (0x1003639d0); otherwise, if tag-0x41[ordinal] is absent it stores the module node there (0x1003639d0), else if it names a different module it records tag-0x4f[module] = ordinal. A temporary qvector of indices is freed through 0x1003afc60. No explicit trap path.

## set_item_color - 0x1001e7c90

Get/set of an item's display colour. With `param_2 == -1` (reset) it checks the item flags bit 0x40000 (via 0x10007c440); if unset it returns, otherwise it clears the bit (0x10007b9a0), deletes the netnode tag-0x14 value (0x100364590 on ea2node(ea)), calls FUN_10006c370(0x3b, ea, -1) and then the optional global callback at 0x101fddab8 with (ea, 1). With a real colour it sets bit 0x40000 (0x10007e680), stores the 4-byte value colour+1 as netnode tag 0x14 with index tag 0x41 (netnode_supset), calls FUN_10006c370(0x3b, ea, colour) and the same callback. Key db offsets: item flags word and node id via ea2node; no trap path.

## set_manual_insn - 0x1001e7e10

Sets or clears the "manual instruction" text for an address. Non-empty `param_2`: sets flags bit 0x20 (0x10007e680) and stores the NUL-terminated string as netnode tag-0x2000 blob (netnode_setblob on ea2node(ea), length strlen+1). Empty string: if flags bit 0x20 is set it clears the bit (0x10007b9a0) and then deletes every tag-0x2000 supval of that node in a loop driven by FUN_101609c30 (index starts at 0x2000 and increments while the delete succeeds), returning the number deleted; a shared buffer at db+0x6a8 (fields +0x35 u16 length and +0x41 qword value) is filled per iteration, and when the database wants journaling (db+0x1764 and must_journal()) undo records are emitted through FUN_10010e9f0. Key callees: 0x10007c440 (get flags), 0x10007b9a0/0x10007e680 (clear/set flags), ea2node, FUN_101609c30, netnode_setblob. Trap path: `abort()` if the 16-bit buffer length at +0x35 overflows when 8 is added (the following swi(3) is the unreachable abort tail).

## set_noret_insn - 0x100224410

Sets or clears the "no return" instruction flag (bit 0x400000). It reads the flags with 0x10007c440; if the requested state already matches it returns 0. Otherwise it clears the bit (0x10007b9a0, ea, 0x400000) or sets it (0x10007e680), calls the database update helper FUN_10021fab0(db_info at 0x101fddb40 + 0x668, ea), and returns 1. Key callees: 0x10007c440, 0x10007b9a0/0x10007e680, FUN_10021fab0. No trap path.

## set_header_path - 0x10035cc10

Maintains the compiler header include-path list. It obtains the settings object from the global function pointer at 0x101f6cd80, locks 0x101fe5a88, and when `param_2 == 0` clears the stored list at object+0x18 (destroys elements via FUN_100036860, frees the buffer with 0x1003afc60, zeroes +0x18 and +0x28). A non-NULL `param_1` is duplicated (qstrdup), tokenized with qstrtok on the delimiter set at 0x101993de0, and each non-empty token is copied into a std::string (0x1015f0e20/0x1015f0dc6) and appended to the vector at +0x18 (element stride 0x18, count +0x20, capacity +0x28, grown with qvector_reserve; the overlap test against the vector is the compiler's self-append guard and is always false here). Returns 1, or 0 if the duplicate allocation fails. Key callees: 0x101f6cd80, qmutex_lock, qstrdup, qstrtok, qvector_reserve, 0x1003afc60, qmutex_unlock. No trap path.

## set_node_info - 0x10024bba0

Thin exported wrapper: it tail-calls FUN_10024b190 with the database handle (db_info pointer at 0x101fddb40 + 0x668) and the four caller arguments (`param_1` = address, `param_2` = node number, `param_3` = name/value pointer, `param_4` = extra field). It performs no work of its own, has no key callees beyond that helper, and no trap path.
