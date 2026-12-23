# ida32core: 64-bit vs 32-bit comparison of four top ida32.dll exports

Worker: ida32core. Scope: `netnode_check`, `get_db_byte`, `validate_idb`, `save_database` only.

## Method

1. `ida32.dll` (IDA Professional 9.3) imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32core\ida32core` with `-noanalysis` (Ghidra PE loader,
   x86:LE:64:default:windows).
2. One `-process` run with `DecompileSelected.java` decompiled all four exports by name:
   - `netnode_check` @ `0x1003563c0`
   - `get_db_byte` @ `0x100079ce0`
   - `validate_idb` @ `0x1002f9660`
   - `save_database` @ `0x100201820`
3. Each was diffed against the ida.dll evidence in `ida-re\evidence\dll-decomp`
   (`dll_netnode_check_100363ef0.c`, `dll_get_db_byte_10007c560.c`,
   `dll_validate_idb_1003061f0.c`, `dll_save_database_10020b7f0.c`) after normalizing, with
   `C:\Users\palaa\code\zerg-work\ida32core\normalize_diff.py`:
   - `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
     `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> `ADDR` placeholders;
   - the 3-line file header (`// requested`, `// resolved`) is dropped.
   "Diff lines" below = +/- lines in the unified diff of the normalized files, excluding headers.

## Summary

| export | ida32 address | ida.dll address | normalized-equal | diff lines |
|---|---|---|---|---|
| `netnode_check` | `0x1003563c0` | `0x100363ef0` | no | 10 |
| `get_db_byte` | `0x100079ce0` | `0x10007c560` | no | 6 |
| `validate_idb` | `0x1002f9660` | `0x1003061f0` | no | 4 |
| `save_database` | `0x100201820` | `0x10020b7f0` | no | 55 |

All four pairs are the same functions with the same control flow; the differences are the
expected 32-bit address-size ones plus one non-width code difference in `save_database`.

## netnode_check (ida32 0x1003563c0, ida.dll 0x100363ef0) - not equal, 10 diff lines

- **4-byte vs 8-byte node number:** `undefined4 *param_1` with `*param_1 = 0xffffffff` in ida32
  vs `undefined8 *param_1` with `*param_1 = 0xffffffffffffffff` in ida.dll. `nodeidx_t` is
  32-bit in the ida32 build, 64-bit in ida.dll.
- Kernel global struct field accessed at `+0x5e8` (ida32) vs `+0x6a8` (ida.dll): the struct
  shrinks by exactly `0xc0` in the 32-bit-pointer build (same `0xc0` shift appears in
  `get_db_byte` and `save_database`).
- Sub-structure element index `[0x109]` (ida32) vs `[0x10a]` (ida.dll).
- Instruction-count comment 1164 vs 1165.

## get_db_byte (ida32 0x100079ce0, ida.dll 0x10007c560) - not equal, 6 diff lines

- **4-byte vs 8-byte EA:** parameter `undefined4 param_1` in ida32 vs `undefined8 param_1` in
  ida.dll (`ea_t` is 32-bit in ida32).
- Kernel global struct field `+0x5a8` (ida32) vs `+0x668` (ida.dll): the same `-0xc0` shrink.
- Instruction-count comment 560 vs 561.
- The body logic is otherwise identical (`(uVar1 >> 8 & 1)` test, `0xff` default, `(char)uVar1`
  result).

## validate_idb (ida32 0x1002f9660, ida.dll 0x1003061f0) - not equal, 4 diff lines

- The only structural difference is the index into the kernel global array:
  `puRam_...[0xcd]` in ida.dll vs `[0xb5]` in ida32 (0x18 entries earlier, i.e. the same field in
  the compressed structure).
- Instruction-count comment 1848 vs 1849.
- **No width-dependent local at all:** all locals (`auStack_128`, `pcStack_108`, `puStack_f8`,
  `lStack_f0`, `uStack_e8`, `auStack_d8`, `uStack_48`, `uStack_38`), the stack layout, the
  0x90-byte attribute buffer and the whole control flow are identical after normalization.
  This is the closest pair of the four.

## save_database (ida32 0x100201820, ida.dll 0x10020b7f0) - not equal, 55 diff lines

Address-size differences:

- **4-byte vs 8-byte netnode number and value:** ida32 does
  `netnode_supset(*(undefined4 *)(db + 0x744), 0xffffffff, auStack_100, 4)` reading a 4-byte
  value `*(uint *)(db + 0x748)`; ida.dll does
  `netnode_supset(*(undefined8 *)(db + 0x7a0), 0xffffffffffffffff, &uStack_100, 8)` reading an
  8-byte `ulonglong`. Confirmed in the raw ida32 bytes: `mov 0x748(%rcx),%eax`,
  `mov $0xffffffff,%edx`, 4-byte size.
- **Same `-0xc0` struct shrink:** db object field `+0x528` (ida32) vs `+0x5e8` (ida.dll).
- **Stack slot width:** the save-flags local is `uint auStack_100[2]` in ida32 (plain 4-byte
  store `auStack_100[0] = param_2`) vs `ulonglong uStack_100` in ida.dll
  (`CONCAT44(uStack_100._4_4_, param_2)`, high half reused). `param_2` is `uint` vs
  `undefined4` - same width, only inferred signedness differs. All flag tests are the same
  (`& 1/4/8`, `- 1 < 5`).

Non-width difference (verified in raw bytes, not a decompiler artifact):

- **ida.dll has an extra guarded flush block that ida32 lacks.** After the
  "Flushing buffers, please wait..." message, ida.dll does
  `if (gb_0x101fe63e4 == 0) { FUN_10006c290(db); FUN_1002b2450(db); FUN_1001d4e60(db); }`,
  while ida32 runs the three counterparts (`FUN_10006a630`, `FUN_1002a5070`,
  `FUN_1001cc270`) unconditionally.
  - Raw ida.dll: `10020b9c9 call 0x10004bc80` (message), `10020b9ce call 0x1003b6bc0`
    (flag getter), then `10020b9da/9e2/9ea` the three calls.
  - Raw ida32: `1002019f9 call 0x10004b3f0` (message), then
    `100201a01/9/11 call 0x10006a630 / 0x1002a5070 / 0x1001cc270` back-to-back.
  - The flag is a global runtime byte (initial value 0) with one-line getter `0x1003b6bc0`
    and setter `0x1003b6410`; it is consulted from ~180 sites across ida.dll, so it is a
    general engine mode flag, not a local. The first guarded call (`FUN_10006c290`) was
    inspected: it flushes database caches when a db-object byte at `+0x310` is set.
  - This is a source/build-config difference between the two builds beyond address width,
    not just 4-byte vs 8-byte data.

## Cross-export note

Three of the four exports (`netnode_check`, `get_db_byte`, `save_database`) reach the same
kernel global object through fields that are exactly `0xc0` lower in ida32 than in ida.dll -
consistent with one global structure whose pointer-sized members shrink in the 32-bit
address-size build. `validate_idb` shows the same phenomenon as an array-index shift
(`0xcd` -> `0xb5`).

[done] four exports compared; all differ only by 32-bit address sizing plus one guarded flush block missing from ida32's save_database
