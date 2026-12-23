# procs-body-w86 findings - six init-chain callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w86 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(`C:\Program Files\IDA Professional 9.3\procs\`), one callee of the documented LPH[6] init body
that has no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `procsbodyw86` under `zerg-work/procs-body-w86/ghidra`
(six DLLs imported `-noanalysis`, then auto-analyzed, 8 GB heap, JDK 25.0.5.103). Init bodies
decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`, then the +0x80
sub-vtable installed by each init was dumped with `DumpQwords.java` and one unclaimed entry per
module decompiled. Decompiles retained under `zerg-work/procs-body-w86/decomp/<module>/`.
Every chosen address was collision-checked against the report and all 3,094 files under
`ida-re\evidence`. Addresses are image-base-relative (PE base 0x130000000) and only meaningful
inside their own module; numeric collisions across procs DLLs are common and are called out.

Context: each init body gates on `param_2 == 0x59`, installs a main vtable at state+0x00 and a
sub-vtable pointer at state+0x80, then publishes the object with `set_module_data(<global>, obj)`
(globals: st7/z8/m7700 0x13000a140, st20 0x130009140, st9 0x130012140, m740 0x130008140).
The +0x80 sub-vtables were already characterized as small `{method, data}` tables with thin
per-notification wrappers (procs-body-w84). This wave documents one wrapper body per module.

| module | documented parent (init) | sub-table (+0x80) | chosen callee |
|---|---|---|---|
| st7 | FUN_130002690 | 0x1300077f8 | **FUN_130002b00 @ 0x130002b00** |
| st9 | FUN_1300065a0 | 0x13000f048 | **FUN_130006d10 @ 0x130006d10** |
| st20 | FUN_1300019c0 | 0x130007130 | **FUN_130001e30 @ 0x130001e30** |
| z8 | FUN_130002d80 | 0x1300082a8 | **FUN_130003300 @ 0x130003300** |
| m740 | FUN_1300020c0 | 0x130006230 | **FUN_130002580 @ 0x130002580** |
| m7700 | FUN_130002f80 | 0x1300083f8 | **FUN_130003720 @ 0x130003720** |

## st7 - name + repeatable-comment applier, chosen FUN_130002b00 @ 0x130002b00

- Chain: init FUN_130002690 stores `&UNK_1300077f8` at state+0x80. FUN_130002b00 is slot [4]
  of that table, paired with data pointer 0x130002d10 (slot [5]).
- Behavior: `set_name(param_2, param_3, 0x1000); set_cmt(param_2, param_4, 1);` - a leaf
  wrapper that applies a name and a repeatable comment to an address. `param_1` is unused.
  No branches, no state object access.
- Offsets: none (arguments only: ea, name, comment).
- Trap paths: none - no `interr`/`swi`.
- Collision check: 0x130002b00 has zero report hits. One evidence hit: it appears only as a
  call site inside mc6812's decompile `procs-body-w18-decomp\dll_0x130001960_130001960.c` -
  a cross-DLL numeric collision, no st7 section.
- Evidence: `decomp/st7/dll_0x130002b00_130002b00_st7.dll.c`, init
  `dll_0x130002690_130002690_st7.dll.c`.

## st20 - name + repeatable-comment applier, chosen FUN_130001e30 @ 0x130001e30

- Chain: init FUN_1300019c0 stores `&UNK_130007130` at state+0x80. FUN_130001e30 is slot [4],
  paired with data pointer 0x130002000 (slot [5]).
- Behavior: the same two calls as st7 - `set_name(param_2, param_3, 0x1000);
  set_cmt(param_2, param_4, 1);` - one shared source template across the two modules.
- Offsets: none (arguments only).
- Trap paths: none.
- Collision check: 0x130001e30 has ZERO hits - not in the report and not in any evidence file.
- Evidence: `decomp/st20/dll_0x130001e30_130001e30_st20.dll.c`, init
  `dll_0x1300019c0_1300019c0_st20.dll.c`.

## st9 - config-file name builder, chosen FUN_130006d10 @ 0x130006d10

- Chain: init FUN_1300065a0 stores `&UNK_13000f048` at state+0x80 (the pointer is 0x50 below
  the main table 0x13000f098, a layout fact). FUN_130006d10 is slot [9] of that table, the last
  entry before the main table begins.
- Behavior: `getinf_buf(1); qstrlwr(param_2); qstrncat(param_2, &DAT_13000ef94, param_3);` -
  lowers a caller-supplied string in place and appends a fixed suffix with a length limit.
  DAT_13000ef94 was dumped from memory: qword `0x000000006766632e` = `".cfg"` (little-endian,
  NUL-terminated). Inference (marked): together with getinf_buf(1) this builds a lowercased
  configuration file name ending in `.cfg`; the exact inf field name is not established here.
- Offsets: none in module state; the suffix literal sits at 0x13000ef94.
- Trap paths: none.
- Collision check: 0x130006d10 has ZERO hits. The base 0x13000f048 is named in w5/w10/w84 as
  the +0x80 table pointer only.
- Evidence: `decomp/st9/dll_0x130006d10_130006d10_st9.dll.c`, init
  `dll_0x1300065a0_1300065a0_st9.dll.c`.

## z8 - name + repeatable-comment applier, chosen FUN_130003300 @ 0x130003300

- Chain: init FUN_130002d80 stores `&UNK_1300082a8` at state+0x80 (0x50 below the main table
  0x1300082f8). FUN_130003300 is slot [4], paired with data pointer 0x1300038e0 (slot [5]).
- Behavior: third copy of the shared template - `set_name(param_2, param_3, 0x1000);
  set_cmt(param_2, param_4, 1);`.
- Offsets: none (arguments only).
- Trap paths: none.
- Collision check: 0x130003300 has zero z8-specific hits; the only corpus hit is F568
  (report line 3389), where the same numeric address appears as an entry of AVR's +0x80 pair
  list in avr.dll - a cross-DLL numeric collision.
- Evidence: `decomp/z8/dll_0x130003300_130003300_z8.dll.c`, init
  `dll_0x130002d80_130002d80_z8.dll.c`.

## m740 - disabled predicate, chosen FUN_130002580 @ 0x130002580

- Chain: init FUN_1300020c0 stores `&UNK_130006230` at state+0x80. FUN_130002580 occupies
  slots [6], [7] and [8] - the same address three times in a row.
- Behavior: `return 0;` (undefined1) - a stub predicate that never matches. Its triple
  installation suggests a table of optional/never hooks for this module.
- Offsets: none.
- Trap paths: none.
- Collision check: 0x130002580 has zero report hits; the only evidence hit is mc6816's
  decompile `procs-body-w18-decomp\dll_0x130003dd0_130003dd0.c` (cross-DLL call site).
- Evidence: `decomp/m740/dll_0x130002580_130002580_m740.dll.c`, init
  `dll_0x1300020c0_1300020c0_m740.dll.c`.

## m7700 - file-type predicate, chosen FUN_130003720 @ 0x130003720

- Chain: init FUN_130002f80 stores `&UNK_1300083f8` at state+0x80 (0x60 below the main table
  0x130008458) and `&UNK_130008448` at state+0xe8 (the latter is main-0x10). FUN_130003720 is
  slot [2] of 0x1300083f8, paired with data pointer 0x130003890 (slot [3]).
- Behavior: `iVar1 = getinf(5);` then returns `CONCAT31((uint3)(iVar1 >> 8), 1)` when
  `iVar1 == 2 || ((iVar1 - 5 & 0xfffffff6) == 0 && iVar1 != 0xe)`, else `(uint3)(iVar1 >> 8) << 8`.
  The matching values are **2, 5, 6 and 0xd**; 0xe is explicitly excluded. inf field 5 is the
  database file type (evidence: dbgbackends-findings.md compares `getinf(5) == 0xb`,
  ida-w8-findings.md `getinf(5) == 2` on reload). The decompiled return keeps the input's high
  three bytes and sets only the low byte as the boolean; mapping the literal values to SDK
  constant names (e.g. f_BIN/f_HEX/f_MEX/f_SREC) is inference and not claimed.
- Offsets: none in module state; reads one inf field (5).
- Trap paths: none.
- Collision check: 0x130003720 has zero report hits; the only evidence hit is c166's decompile
  `procs-body-w62-decomp\c166\dll_0x130005960_130005960_c166.dll.c` (cross-DLL).
- Evidence: `decomp/m7700/dll_0x130003720_130003720_m7700.dll.c`, init
  `dll_0x130002f80_130002f80_m7700.dll.c`.

## Trap inventory

- No `interr`/`swi` in any of the six chosen bodies: st7 0x130002b00, st9 0x130006d10,
  st20 0x130001e30, z8 0x130003300, m740 0x130002580, m7700 0x130003720. All six are leaf
  helpers or predicates; failure paths (where present) are plain return values.

## Cross-module notes

- The name+repeatable-comment applier is one source template in THREE processor DLLs:
  st7 0x130002b00, st20 0x130001e30, z8 0x130003300 (identical decompiled bodies). Another
  instance of the shared-template family of F546/F575/F612/F714.
- Sub-table layout: for st9 and z8 the +0x80 pointer lies exactly 0x50 before the main table
  (0x13000f048/0x1300082a8 vs 0x13000f098/0x1300082f8), and for m7700 0x60 before it
  (0x1300083f8 vs 0x130008458) with a second table at main-0x10 (0x130008448). These are
  pointer-arithmetic facts; they extend the interior-view family of F527 without changing it.
