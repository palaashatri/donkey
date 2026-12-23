# ida-w4 - ida.dll export slice, lines 1-60: IDC class/function/global registration and legacy add_segm

Worker ida-w4. Scope: the four exports of lines 1-60 of `evidence/ida-dll-exports.txt` that had no
dedicated analysis anywhere (only an overview-list mention or a substring match of a covered sibling):
`add_idc_class`, `add_idc_func`, `add_idc_gvar`, `add_segm` only. Every other name in that range
already has a file in `evidence/dll-decomp/` or a finding in the report (for example the `add_*`
family merged as F128).

## Method

1. `ida.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida-w4\ghidra-project` (project `idaProj`) with `-noanalysis`
   and `GHIDRA_HEADLESS_MAXMEM=8G` (the default 2G headless heap aborts on this 34.6 MB DLL).
2. One `-process` run with `DecompileSelected.java` decompiled the four exports by name; raw C is in
   `C:\Users\palaa\code\zerg-work\ida-w4\decomp\`.
3. Shared naming: `0x101fddb40` is the global database context and `ctx+0x668` is the `db_info`
   object (as in F33/F34 and the other ida.dll findings). Addresses are virtual addresses with
   image base `0x10000000` (the export addresses). `0x101fe5a88` is the IDC mutex and
   `FUN_10034a670` the IDC-runtime accessor (a lazily created, TLS-guarded process-wide singleton
   stored at `0x101fe5ac0`, initialized under `0x101fe5ac8`; the same handle the `find_idc_*`/
   `del_idc_func` evidence and F259 use).

## Summary

| export | address |
|---|---|
| `add_idc_class` | 0x10034b3b0 |
| `add_idc_func` | 0x10034b500 |
| `add_idc_gvar` | 0x10034b820 |
| `add_segm` | 0x10020e9c0 |

## add_idc_class @ 0x10034b3b0

Registers a class in the IDC runtime's class registry (the table `find_idc_class` walks).
It takes `(name, base_class_or_null)`; everything runs under mutex `0x101fe5a88` after fetching the
runtime with `FUN_10034a670`. It looks the name up with `FUN_100349fc0(runtime, name)` - that helper
walks the vector at `runtime+0x40` and compares against the qstring at record+0x18 - and returns
the existing record unchanged if found. Otherwise it allocates a 0x40-byte record with `FUN_1015ef998`
and initializes it: an embedded 0x40-byte self-linked list header (three self pointers at +0, +8,
+0x10 and the tag word 0x101 at +0x18) at [0]; +0x10 = 0, later overwritten with the dword at +0x14
of the optional base class (its id); +0x14 = the current class count read from `runtime+0x48` (the
new class's own id, captured before the append); +0x18 a qstring name filled by `FUN_10002b4d0`
with the length from `0x1015f0e20` (length 0 leaves +0x20 = 0); +0x28 = 0; +0x30 = -1; the dword at
+0x38 = -1. The record pointer is appended to the vector at `runtime+0x40` (count `+0x48`, capacity
`+0x50`, 8-byte elements, grown with `qvector_reserve`). Returns the record, or null for a null
name. No `interr`/`swi` trap path; the two allocations are used without null checks, so an
allocation failure would fault rather than report.

## add_idc_func @ 0x10034b500

Registers or replaces an entry in the built-in IDC function table (`0x101f6c2b8`, 0x28-byte records,
count `0x101f6c2b0`; F259 documents the same table). The single argument points to a descriptor:
+0 name, +8 handler, +0x10 argument string, +0x18 array of `idc_value_t` argument types, +0x20
argument count, +0x24 flags. A null name, handler or argument string returns 0 without locking.
Under mutex `0x101fe5a88` it fetches the runtime (`FUN_10034a670`) and searches the table by name
with `0x1015f0e32` (strcmp). If the name exists at an index below the count at `runtime+0x30` (the
builtin boundary - the matching `del_idc_func` only clears slots at or beyond it) it refuses
(unlock, return 0). Otherwise the old entry is destroyed first: the argument-type array (count
header at ptr-8, 0x20-byte elements with destructor `FUN_100048ec0`, freed as `0x20*count+8` bytes
with `0x1015f0a20`) and the name/argument strings (deallocator `0x1003afc60`), then the entry is
zeroed. For a new name the table grows by one: count+1, `qcalloc(count,0x28)` - on failure
`FUN_1000743d0("add_idc_func")` (string `0x1019bfe10`) and `swi(3)` - `memcpy` of the old entries
(`0x1015f0de4`), and the old array is freed unless it is the runtime's default table
(`runtime+0x28`). The entry is then filled with `qstrdup(name)`, the handler, and `qstrdup(args)`.
When an argument-type array is supplied, the count is validated: it must be at least 1 and at most
the argument-string length after trimming trailing `0x04` separator bytes, otherwise `interr(0x5a5)`
and `swi(3)` (only `swi(3)` when `under_debugger`); it allocates `0x20*count+8` bytes
(`0x1015f03a0`), stores the count header, constructs the array (`FUN_1015efb3c` with typeinfo
`0x100049190` and destructor `FUN_100048ec0`), copies each value with `copy_idcv`, and writes the
array to +0x18 and the count to +0x20. A nonzero count without an array traps with `interr(0x5a6)`.
Finally the descriptor flags dword (+0x24) is copied to entry+0x24 and it returns 1.

## add_idc_gvar @ 0x10034b820

Registers a global variable in the IDC runtime's global registry (the vector `find_idc_gvar` walks
at `runtime+0x58`, 0x38-byte entries, count `+0x60`, capacity `+0x68`). It locks mutex
`0x101fe5a88` first, then fetches the runtime (`FUN_10034a670`); a null name returns 0. It looks
the name up with `FUN_10034a080` (it walks the same vector and returns entry+0x18) and returns the
existing pointer if found. Otherwise it reserves
one more slot (`qvector_reserve` with stride 0x38), initializes the new entry (qwords at +0, +8,
+0x10 zero; value-type tag byte at +0x18 = 2; +0x20, +0x28, +0x30 zero), increments the count, and
copies the name into the qstring at entry+0 with `FUN_10002b4d0` (length from `0x1015f0e20`). It
returns entry+0x18, the `idc_value_t` part of the record. No `db_info` access, no trap path;
reserve and string-copy failures are unchecked.

## add_segm @ 0x10020e9c0

Legacy six-argument segment creator - the only export in this slice that touches `db_info` directly
(`db_info = *(0x101fddb40+0x668)`). Arguments are `(para, start, end, sname, sclass, flags)`. If
`end` is not BADADDR and `end < start` it reports coded message 0x505 through `FUN_100052510`
(with the start address formatted at twice the address width) and returns without creating
anything; 0x505 is one of the coded validation failures the core itself can emit (F107). The
address width is `*(int *)((*(db_info+0x18))+0x18)` - the same 8-byte/64-bit address-size field the
loader reads. If `para != (para & 0xffff)` and the int at `(*(db_info+0x10))+4` is 0, it replaces
`para` with `FUN_100080990(db_info)` after passing the new and old values to
`FUN_1000836b0(db_info, new, old)`. It then fills a local segment descriptor (start at +0, end at
+8, `para` at +0x30, a type byte at +0x29 (2 - or 5 when `sclass` equals "STACK" (`0x1019acd68`,
strcmp `0x1015f0e32`)), and a flags byte at +0x2b derived from `FUN_1001da1c0(*db_info, 3, 4)` plus the flag word at
`(*db_info)+0x388`: if the check fails or bit 0x10000000 is clear the byte is `(flags >> 2) & 1`,
else 2) and calls the common core `FUN_10020c1b0(db_info, &descriptor, sname, sclass)` - the same
15,617-byte body that `add_segm_ex` forwards to (F107), which owns the real trap paths. The wrapper
itself is stack-protected with the cookie at `0x101fb7140` (checked by `0x1015efaf0`) and contains
no `interr`/`swi` of its own.
