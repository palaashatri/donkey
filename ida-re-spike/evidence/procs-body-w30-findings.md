# procs-body-w30 findings - one deeper callee per notifier, six modules

Worker: procs-body-w30. Scope: init-chain bodies of cli, dalvik, java, wasm, script, ia
(all under `C:\Program Files\IDA Professional 9.3\procs\`), one level deeper than F528.
Each section picks a callee of the module's notifier that F528 did **not** name.
Private Ghidra 12.2 projects: `C:\Users\palaa\code\zerg-work\procs-body-w30\ghidra-<module>`;
decompiled output under `...\procs-body-w30\decomp\<module>\`. All addresses are
image-base-relative (PE base 0x130000000). Method: `-noanalysis` import, `DumpQwords.java LPH 8`
to confirm LPH[6] (all six match F528), `DecompileSelected.java` by address for the notifier and
candidate callees. Steps below the selected callee are described from the decompiled body, not
assumed.

| module | LPH[6] init | notifier | F528 callee (avoided) | this callee |
|---|---|---|---|---|
| cli | 0x130009fd0 | FUN_13000a260 | FUN_130005120 | **FUN_130001010** |
| dalvik | 0x1300040f0 | FUN_1300045d0 | FUN_13000b4f0 | **FUN_130008fb0** |
| java | 0x130007450 | FUN_1300080a0 | FUN_13000d540 | **FUN_13000aa60** |
| wasm | 0x13000a8b0 | FUN_13000af50 | FUN_130009650 | **FUN_13000a2a0** |
| script | 0x1300014e0 | FUN_1300020e0 | FUN_130001db0 | **FUN_130003330** |
| ia | 0x1300040b0 | FUN_130004330 | FUN_130004250 / FUN_130002560 | **FUN_130003c80** |

## cli - FUN_130001010 (case 10, CIL instruction decoder)

- Reached from notifier FUN_13000a260 case 10 as `FUN_130001010(param_1, *param_3)`; `param_1` is
  the module object, `*param_3` the instruction record.
- Behavior: decodes one CIL instruction. First byte via `insn_get_next_byte` indexes the
  ushort opcode table `DAT_13000c370` into `insn+0x18`; a 0xfe prefix re-reads the next byte and,
  when it is < 0x1f, replaces `insn+0x18` from the extended table `DAT_13000c570`.
- The big switch on `insn+0x18` fills the instruction record: `+0x29` operand type
  (5 immediate/token, 7 address, 8 metadata index, 9 switch-like, 10 string/metadata),
  `+0x2d` operand subkind (0 byte, 1 word, 2 dword, 3 dword, 4 qword, 7, 9 branch),
  `+0x30` operand value, `+0x38` branch target.
- Branch forms (0x14..0x2f pairs, 0xa7/0xa8) compute
  `+0x38 = (insn_len + *(+8) + disp) & mask`, where `mask = *(*(param_1+0x20)+0x10)` (address
  mask from the cached processor handle); the dword and byte variants differ only in disp size.
  Case 0x10 (ldtoken-like) and 0xdd set `+0x30` and then
  `+0x38 = insn_len + *(insn+0x10)`, advancing `insn+0x1a` (length) by 2*index / 4*dword.
- Trap path: an opcode not in the switch reaches the default arm -> `interr(0x287f)` when no
  debugger is attached, otherwise `swi(3)` (debug break). No other trap in the function.
- Evidence: `decomp\cli\dll_0x130001010_130001010.c`, `dll_0x13000a260_13000a260.c`.

## dalvik - FUN_130008fb0 (DEX netnode cache initializer)

- Reached from notifier FUN_1300045d0 cases 4, 5 and 0xbb9 as
  `FUN_130008fb0((undefined8 *)(param_1 + 0x78))`.
- Behavior: first call (`+0x48` byte == 0) clears fields `+0x18`/`+0x38`, opens (create=0)
  **"$ dex_meta"** at `+0`, reads it with FUN_130008990, then opens **"$ dex_cmn"** at `+0x28`
  and fills a vector (`+0x30` data, `+0x38` size) with the per-type **"$ dex_var<N>"** nodes
  for N = 1..count (`+0x18`), using `netnode_check` + `netnode_exist` per node and
  FUN_1300093c0 to grow the vector; the number is appended with format `DAT_13001148c`.
  A later call with `+0x49` still 0 creates both nodes with create=1 and sets `+0x49 = 1`
  (returns 1); all subsequent calls return the cached result.
- Offsets (base = module + 0x78): +0 meta node, +0x18 type count, +0x28 cmn node,
  +0x30 vector data, +0x38 vector size, +0x48 initialized byte, +0x49 created byte.
- Trap paths: meta node exists but the count field is 0 -> `interr(0x4e8a)`; second
  initialization after creation -> `interr(0x4e89)`; both followed by `swi(3)` when a debugger
  is attached. (Notifier-level 0x2825/0x2826/0x2827 are F528's.)
- Evidence: `decomp\dalvik\dll_0x130008fb0_130008fb0.c`, `dll_0x1300045d0_1300045d0.c`.

## java - FUN_13000aa60 (case 0x4d, constant-pool map dumper)

- Reached from notifier FUN_1300080a0 case 0x4d as `FUN_13000aa60(param_1, FILE *)`; returns -1
  on failure and writes through the FILE.
- Behavior: dumps the Java constant pool. Reads the option dword at module `+0x94` (saved at
  entry and restored at exit; bit 0x10 is cleared before the dialog and re-set from dialog flag
  bit 0), shows the map-format dialog FUN_130007af0, clamps the
  column width `+0xa0` to 0x48..0x3e0 (default 0x50), sets output format chars at
  `+0x80d5/+0x80e0/+0x80ea/+0x80d6...`, saves the FILE at `+0x8220`, and walks pool entries
  1..`*(ushort *)(+0x80f9)` via FUN_13000c600. Per entry it consults the 0x18-byte descriptor
  records at `DAT_13001e830` (printer fn at +0, kind bitmask +8, entry size +0xa, display class
  +0xc), prints a `-----CONSTANT-<kind>-----` header, then calls the kind printer and the
  reference printer FUN_13000b440 for the referenced indices. The file name comes from
  `netnode_supstr(param_1[0x1047] = +0x8238, -2, ...)`; loader problem messages are appended
  from node `+0x814d` (altval count, supstr text).
- Offsets: +0x94 option dword, +0xa0 width, +0xa4 format index pair, +0x80d5/+0x80e0/+0x80ea
  format chars, +0x80e3 printf format, +0x80f9 pool count, +0x814d loader-problem node,
  +0x8220 FILE*, +0x8238 private netnode. On exit +0x94 and +0x8220 are restored/cleared.
- Trap path: `FUN_130007aa0` (a non-returning wrapper around FUN_130007c60 "Database is
  corrupted!") is called when the file-name supstr read fails or the loader-problem altval
  returns 0. No interr in this callee.
- Evidence: `decomp\java\dll_0x13000aa60_13000aa60.c`, `dll_0x130007aa0_130007aa0.c`,
  `dll_0x1300080a0_1300080a0.c`.

## wasm - FUN_13000a2a0 (case 0x13, operand printer)

- Reached from notifier FUN_13000af50 case 0x13 as `thunk_FUN_13000a2a0(*param_3, param_3[1], ...)`;
  `param_1` is the outctx, `param_2` the operand record.
- Behavior: prints one wasm operand. `param_2[1]` is the operand type:
  - 4: prints `"offset="`; 5: resolves the immediate by kind 9/10/0xb through module
    tables; 8: a memory operand (special case below);
  - 0xc: type index - negative sentinels 0xffffffc0/-4..-1 are legal, positive unknown values
    print `"out 0x%I64x invalid type: 0x%u"`; the type name comes from FUN_130009970;
  - 0xd: `"align="` + index lookup (type 9 table at module `+0xc8` stride 0x48, type 10 table
    `+0xb0` stride 0x10, type 0xb table `+0x98` stride 0x30 with a name RB-tree at `+0x88`);
  - 0xe: branch target - two RB-trees at module `+0x178` (key = EA) and `+0x148` (key = range
    start, value = target); prints an optional `"%x:"` prefix when `*(module+0x78) & 2`, then
    the reference; failure prints `"couldn't show br operand at 0x%I64x"`.
- Offsets: outctx `+0x268` module pointer, `+0xf0` EA (diagnostics), `+0xf8` opcode,
  `+0x160`/`+0x188`/`+0x180` base values for the `0x1e..`/`0x2c..`/case-8 opcode families,
  byte `+0x102` bit 0 (hint mode). Outctx vtable: +0x10 print operand, +0x30 print string,
  +0x58 print char, +0x70 print reference. Module: +0x78 flags, +0x88 RB-tree,
  +0x98/+0xa0 table/count, +0xb0/+0xb8, +0xc8/+0xd0, +0x148 and +0x178 branch trees.
- Trap path: type 8 with `(param_2[8] & 7) != 0` -> `interr(0x28f6)` when no debugger is
  attached, otherwise `swi(3)`.
- Evidence: `decomp\wasm\dll_0x13000a2a0_13000a2a0.c`, `dll_0x13000af50_13000af50.c`.

## script - FUN_130003330 (extlang acquisition for the script processor)

- Reached from notifier FUN_1300020e0 case 0 (`FUN_130003330()`), before the config parser
  FUN_130001db0 documented by F528.
- Behavior: resolves the extlang matching the input file extension and caches it in the global
  `DAT_130008140`: `get_file_ext()` -> `find_extlang(name, 0)` (0 on failure, object refcount at
  `+0xc`), then requires four non-null callback slots `+0x38`, `+0x58`, `+0x68`, `+0x70`.
  On success it releases the previous global (refcount--), stores the new object and adjusts
  its refcount (++/-- pair in the decompiled listing); returns 1. On any missing slot it
  releases the found object (refcount--) and returns 0. No extension -> returns 0.
- Consumers: FUN_1300026c0 calls `(*(DAT_130008140 + 0x70))(extlang_name, ...)` to create the
  processor-module object and requires the returned idcv type 5, else appends
  `"should return an object!"` / `"Processor module object is absent"` to the error buffer.
- Trap paths: none inside FUN_130003330. The sibling extlang-call wrapper FUN_130002c20 does
  `interr(0xfb)` when `DAT_130008140 == 0` and no debugger is attached (otherwise `swi(3)`).
- Evidence: `decomp\script\dll_0x130003330_130003330.c`, `dll_0x1300026c0_1300026c0.c`,
  `dll_0x130002c20_130002c20.c`, `dll_0x1300020e0_1300020e0.c`.

## ia - FUN_130003c80 (case 0x13, IA-64 operand printer)

- Reached from notifier FUN_130004330 case 0x13 as `thunk_FUN_130003c80(*param_3, param_3[1])`;
  `param_1` is the outctx, `param_2` the operand record.
- Behavior: prints one IA-64 operand; `param_2[1]` is the operand type:
  - 0: nothing; 1: register name from `*(*(outctx+0x270)+0x38) + index*8` (index = ushort `+6`);
  - 3: `[reg]` form - when the `+6` index != 0x18 a first register name is printed from bank
    `+0x1240`, then `'['` + register from the base table at signed byte `param_2[0x20]` + `']'`;
  - 5: immediate - `is_defarg(*(outctx+0x2d0), *param_2)` is checked first; `param_2[0x20]` == 1
    prints sign + decimal, == 2 prints unsigned decimal;
  - 7: branch target - `FUN_130002700(outctx+0x1c, target)`; if that fails it prints char 0x12,
    the address as hex, char 0x12 again and calls `remember_problem(2, *(outctx+0xf0), 0)`;
  - 8/9/10/0xd: register banks at `+0x400`, `+0x800`, `+0xa00`, `+0x1240` (index = ushort `+6`);
  - 0xb/0xc: FUN_130003fe0 with global descriptors `DAT_13001a698`/`DAT_13001de30` (size 0x148)
    and `DAT_13001a69c`/`DAT_13001e0d0` (size 0x1c8).
- Offsets: outctx `+0x1c` branch-resolution context, `+0xf0` instruction EA, `+0x270`
  register-name table struct (table at +0x38), `+0x2d0` defarg context. Outctx vtable:
  +0x10 print operand, +0x18 print char, +0x30 print register name, +0x38 begin color,
  +0x40 end color, +0x60 print hex, +0x68 print decimal, +0x70 print reference.
- Trap path: any other operand type -> `interr(0x2883)` when no debugger is attached,
  otherwise `swi(3)`.
- Evidence: `decomp\ia\dll_0x130003c80_130003c80.c`, `dll_0x130004330_130004330.c`.

## Summary

- Six new callees documented, one per module, each a direct callee of the module notifier and
  none named in F528: cli decoder, dalvik DEX netnode cache, java constant-pool dumper,
  wasm operand printer, script extlang acquisition, IA-64 operand printer.
- New trap codes: 0x287f (cli), 0x4e8a/0x4e89 (dalvik), 0x28f6 (wasm), 0x2883 (ia), 0xfb
  (script sibling); java uses the non-returning "Database is corrupted!" reporter instead.
- New netnode names: "$ dex_cmn", "$ dex_var<N>" (dalvik) - F528 already had "$ dex_meta".
