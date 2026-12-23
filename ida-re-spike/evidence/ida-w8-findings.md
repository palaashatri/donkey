# ida-w8 findings: ida.dll exports at lines 1500-1560 (uncovered slice)

Private Ghidra 12.2 project: `zerg-work/ida-w8/ghidra` (project `ida-w8`, ida.dll imported once with `-noanalysis`, 8 GB heap). Decompiled with `DecompileSelected.java`; decomp files are under `zerg-work/ida-w8/decomp` and were copied to `evidence/dll-decomp`.

| export | address | export line |
|---|---|---|
| reload_file_ex | 0x10025f230 | 1553 |
| reloc_value | 0x1003b8210 | 1554 |
| relocate_relobj | 0x1003b82d0 | 1555 |
| remember_problem | 0x10011d5b0 | 1556 |
| remove_abi_opts | 0x1002718c0 | 1557 |
| remove_custom_argloc | 0x100261070 | 1558 |

Six names in lines 1500-1560 were already covered (substring-matching decomp file names or report mentions): readbytes, realtoasc, reanalyze_callers, reanalyze_function, reanalyze_noret_flag, rebase_program, rebuild_nlist, recalc_spd*, reg_* family, regex_match, register_* family, reload_file, remove_extlang; reg_int_op/reg_str_get/remove_event_listener appear in the report.

## reload_file_ex @ 0x10025f230

Reloads an input file into the open database. With a null path (param_1 == 0) it queries info item 5 (`getinf(5)` @ 0x1001e2520) and, unless that equals 2, materializes a loader-input record for the current input path (`FUN_10025c850` fills a 0x104-byte path buffer, `FUN_100259690` opens it) and immediately releases it (`free_dll` on the name vector, `func_0x1003afc60` on the handle field, refcount decrement at record+0xc). With a path it re-queries `getinf(5, path, mode)`; mode 2 goes `open_linput` -> `FUN_10025c100` -> `close_linput`, where `FUN_10025c100` @ 0x10025c100 is the byte-range reload loop (per input range: qlseek/qalloc/read, show_auto, `FUN_100076a60` to write memory, input-range vector maintenance via `FUN_10013ae90`/`FUN_10013aea0`/`FUN_10013a660`/`FUN_10013b390`, and `getinf`/`setinf` 0x15/0x16 to widen min/max EA). Otherwise it builds the display name (`FUN_10025c7d0`), opens the file, stores the input flags word from param_3 at *(db_info+0x668)+0x910, sets loader byte +9 when flag 0x200 is present, and calls `FUN_10025aa00` @ 0x10025aa00 (plain `FUN_10025afb0` load, or the loader vtable path at lStack_1d0+0x50/+0x38, or `FUN_10006c370(9,...)` when the file is recognized as already loaded). db_info offsets: db_info (0x101fddb40) +0x680 holds the loader object, whose first field leads back to db_info so the +0x668 context (flags at +0x910, input-range vector at +0x940) is reachable. Trap paths: stack cookie (_DAT_101fb7140) checked by `FUN_1015efaf0`; inside `FUN_10025c100` `interr(0x571)`+swi(3) on a zero bytes-per-address width, `FUN_1000524a0`+swi(3) on memory/netnode errors, swi(3) after `FUN_10004a6a0` when the loader id is -1, and `FUN_100052510(0x4d1)` on a short read (returns 0).

## reloc_value @ 0x1003b8210

Applies a relocation delta param_3 to the value at param_1, sized param_2 (1/2/4/8/0x10 bytes), byte-swapping around the arithmetic when param_4 is set. Sizes 1/2/4/8 add into the corresponding integer type; size 0x10 is a 128-bit add across the two qwords at param_1[0..1], propagating a borrow into +8 when the delta is negative and the low word wraps, or a carry when it is positive and wraps. A null pointer is a no-op. Only callee is `swap_value` @ 0x1003b8430; no db_info access, no trap path.

## relocate_relobj @ 0x1003b82d0

Rebases a relocatable object's packed relocation stream. param_1 fields: +0 image base, +8 image size, +0x18 last base, +0x20 packed delta stream, +0x28 stream length. It returns 0 for a null object, a negative first stream byte, a width class `1 << (b & 0xf)` greater than 8, a base+size overflow, or an out-of-range unpacked offset; otherwise the first byte selects the value width and each `unpack_dd` @ 0x1003b7e70 offset is added to the base, applying delta = param_2 - last_base at that location with the same 1/2/4/8/0x10 add (128-bit carry/borrow handled at +8) and optional `swap_value`, then stores the new base at +0x18 and returns 1.

## remember_problem @ 0x10011d5b0

Records a database problem of type param_1 for address param_2 with optional detail param_3. When debug bit 0x800 is set it logs the type name from the 0x18-stride table at 0x101998dc0 (types 1..16, default string 0x101999390). Unless the type is 6, it converts the EA to a netnode id (`FUN_10006ac40` @ 0x10006ac40: `FUN_1001da070(*ctx, 0x1d)` base + EA, masked for 64-bit spaces by ctx[3]+0x10 when the width dword at ctx[3]+0x18 is 4) and passes two 8-byte value records to `func_0x1003639d0` on the per-type netnode at ctx + 8*(0x108+type): tag 0x41/value 1, then tag 0x53/value param_3 when non-zero. If the type has no static description (0x18-stride table at 0x101998dd0), it formats the address (`FUN_1000e3840`) and logs through `FUN_10004bc80` with the type's format string (or 0x101998e88 for type 8 when debug bit 0x2000 is set). db_info offset: +0x668 points at ctx. Trap path: stack cookie checked via `FUN_1015efaf0`.

## remove_abi_opts @ 0x1002718c0

Removes already-active option tokens from a hyphen-separated ABI option string and re-applies the result. `get_abi_name(&qstr)` @ 0x100285100 copies the current ABI name from the ABI object at db_info+0x688 (name at +0x30, length at +0x38, NUL excluded). The param_1 string is copied into a qvector (strlen `func_0x1015f0e20`, memcpy `func_0x1015f0dc6`) and split on '-' (`func_0x1015f0dd2`); each token is matched against the ABI name by `FUN_100262560` @ 0x100262560 (`FUN_100262460` locates it; -1 means no match, 0 hits `interr(0x58d)`+swi(3), then `FUN_100050900` applies the token at the found index with its length). If any token matched, `set_compiler(&tmp, (param_2 << 3) | 4, abi_name)` is called and its success is returned; otherwise 0. db_info offset: +0x688 ABI object. Trap path: `interr(0x58d)`+swi(3) through `FUN_100262560` when the ABI table is empty and no debugger is attached.

## remove_custom_argloc @ 0x100261070

Unregisters the custom argument-location class at 1-based index param_1; indices below 7 are rejected because the unsigned check `count <= param_1 - 7` wraps. The registry is the vector at *(db_info+0x668): data at +0x8d8, count at +0x8e0, entry i at data + (i-7)*8. The slot is zeroed and the count is then shrunk while the last slot is null, trimming trailing holes; returns 1 on success and 0 when out of range. No callees beyond the db_info read; no trap path.
