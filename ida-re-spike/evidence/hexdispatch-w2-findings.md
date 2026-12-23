# hexdispatch-w2 findings - the hexx64 hexdsp dispatch table

Worker: hexdispatch-w2 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(3,557,376 bytes, PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexdispatch-w2\project`,
ONE import of hexx64.dll with `-noanalysis`, then full auto-analysis (127 s, 8 GB heap),
then `DecompileSelected.java`, `DumpQwords.java` and three purpose-written scripts
(`SwitchInfo.java`, `OpMap.java`, `PrintRange.java`) from
`C:\Users\palaa\code\zerg-work\hexdispatch-w2\scripts\`.
All decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexdispatch-w2\decomp\`.

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the
listing / decompiled code; "inferred" = interpretation from the surrounding evidence.

---

## 1. Dispatcher structure - `FUN_18022da10` @ 0x18022da10

Function body: **0x18022da10 .. 0x18023255c**. Signature recovered from the decompilation:

```c
undefined8 *FUN_18022da10(undefined4 param_1,   // opcode
                          ulonglong *param_2, ulonglong *param_3, ulonglong *param_4,
                          undefined8 *param_5, undefined4 *param_6,
                          undefined8 param_7, undefined8 param_8, undefined4 param_9)
```

The whole function is one opcode switch implemented as a table dispatch (observed,
listing at 0x18022da4f..0x18022da79):

```
18022da4f  XOR R12D,R12D                       ; default return value 0
18022da52  LEA R13,[RBP + 0x578]               ; shadow store of the incoming args
18022da59  CMP ECX,0x273
18022da5f  JA 0x180232328                      ; out of range -> epilogue
18022da65  MOVSXD RAX,ECX
18022da68  LEA RDX,[0x180000000]               ; image base
18022da6f  MOV ECX,dword ptr [RDX + RAX*0x4 + 0x232560]   ; <-- dispatch table
18022da76  ADD RCX,RDX                         ; target = image base + entry
18022da79  JMP RCX                             ; single computed jump
```

- The table lookup is the **only** computed jump in the function (Ghidra records
  590 computed-jump references on `JMP RCX` at 0x18022da79 - one per distinct target).
- Opcodes 0..0x273 are dispatched; anything above 0x273 jumps to the epilogue
  0x180232328 (`MOV RAX,R12` + stack-cookie check), i.e. returns 0.
- Arguments are read from the shadow store at R13 (+0x0, +0x8, +0x10, ...): up to
  eight payload arguments (param_2..param_9) behind the opcode.
- Every handler is a block inside `FUN_18022da10` itself - there are no separate
  handler functions. Each block performs its work inline and ends by jumping to the
  common epilogue 0x180232328 (or to a shared continuation block).

## 2. The dispatch table

| property | value |
|---|---|
| table address | **0x180232560** (immediately after the function body, which ends at 0x18023255c) |
| count | **628 entries** (opcodes 0..0x273) |
| stride | **4 bytes** (array of 32-bit dwords) |
| entry semantics | **32-bit RVA**: `target = 0x180000000 (image base) + entry` |
| table span | 0x180232560 .. 0x180232f2f (0x9d0 bytes; last entry at 0x180232f2c); `FUN_180232f30` starts at 0x180232f30 |
| present handlers | **625** (0xa8, 0x26c and 0x26d point at the epilogue = absent methods) |
| distinct targets | **590** |

Observed `DumpQwords.java 0x180232560 0x13a` (full dump:
`C:\Users\palaa\code\zerg-work\hexdispatch-w2\qword-dump.log`):

```
[ 0] 180232560 = 0x0022daa60022da7b     -> op 0x0 = 0x18022da7b, op 0x1 = 0x18022daa6
[ 1] 180232568 = 0x0022dad00022dac2     -> op 0x2 = 0x18022dac2, op 0x3 = 0x18022dad0
[ 2] 180232570 = 0x0022db4a0022db3a     -> op 0x4 = 0x18022db3a, op 0x5 = 0x18022db4a
...
[313] 180232f28 = 0x00232164002309ce     -> op 0x272 = 0x1802309ce, op 0x273 = 0x180232164
```

Note on reading the dump: `DumpQwords.java` reads 8-byte qwords, so each line packs
**two** table entries - the low dword is the even opcode, the high dword the odd
opcode. 0x13a qwords (314) cover the 628-entry table exactly; dumping 0x274 qwords
would run past the table into the following code.

The jump-table interpretation is confirmed independently by the dispatch sequence
above: entry[0] = 0x0022da7b and `0x180000000 + 0x22da7b` = 0x18022da7b, the
instruction right after `JMP RCX`.

The full opcode -> handler map (628 lines) is recorded in
`ida-re/evidence/hexdispatch-w2-opcode-map.txt`.

## 3. Grouping by API family - yes, 13-entry families

The opcode space is organised as **blocks of 13**: `opcode = 13*family + method`,
families 0..47 complete (0..0x26f), plus 4 tail opcodes 0x270..0x273.

Evidence (all observed):

- Six shared-target groups exist besides the absent/epilogue group, and every one
  of them contains only opcodes with the **same `opcode % 13`**:

  | shared target | #opcodes | method (`op % 13`) | example opcodes |
  |---|---|---|---|
  | 0x18022db3a | 10 | 4 | 0x4, 0x11, 0x1e, 0x2b, 0x38, 0x45, 0x52, 0x5f, 0x6c, 0x79 |
  | 0x18022daa6 | 9 | 1 | 0x1, 0xe, 0x1b, 0x28, 0x35, 0x42, 0x4f, 0x5c, 0x69 |
  | 0x18022dce1 | 9 | 10 | 0xa, 0x17, 0x24, 0x31, 0x3e, 0x4b, 0x58, 0x65, 0x72 |
  | 0x18022da7b | 6 | 0 | 0x0, 0xd, 0x41, 0x4e, 0x5b, 0x68 |
  | 0x18022dfb7 | 5 | 5 | 0x1f, 0x46, 0x53, 0x60, 0x6d |
  | 0x18022db4a | 3 | 5 | 0x5, 0x2c, 0x39 |

- Method semantics repeat even where the compiler did not merge the blocks:
  method 2 calls the tree-iterator helper `FUN_180014850` in families 0..3
  (`0x2`, `0xf`, `0x1c`, `0x29`); method 4 is the `*param_2 + 0x18` accessor;
  method 5 is a field accessor (`+0x28` in family 0, `+0x30` in family 1 - same
  interface, different object layout); method 12 (`0xc`, `0x19`, `0x26`, `0x33`, ...)
  allocates a 0x10-byte node with `qalloc`.
- Consequence: each 13-op block is one type/container family exposing the same
  13-method interface; families 0..~9 are the generic container/iterator API and
  the later opcodes (0x80+) are individual decompiler API functions. The tail
  0x270..0x273 are four extra methods outside any complete family.

## 4. Characterized opcodes (opcode, handler block, behavior)

Behavior is from my own decompilation of `FUN_18022da10`
(`decomp\dll_0x18022da10_18022da10.c`) and, where cited, of the callee.
Trap codes are `FUN_18024dda0(code)` + `swi(3)` paths.

| op | handler | main callee(s) | behavior |
|---|---|---|---|
| 0x00 | 0x18022da7b | cont. 0x18022f09e | begin() accessor: validates param_3 (trap 0xcd9e), writes first tree node (root->[1] if non-empty) to *param_2 |
| 0x01 | 0x18022daa6 | cont. 0x18022f0b4 | root accessor: *param_2 = *param_3; trap 0xcd9f on null param_3 |
| 0x02 | 0x18022dac2 | FUN_180014850 | advances the red-black-tree iterator in place (successor walk); result unused |
| 0x03 | 0x18022dad0 | inline | tree iterator walk: tests node flag bit 2, follows child/parent links, writes next node to *param_2 |
| 0x04 | 0x18022db3a | epilogue | field accessor: returns `*param_2 + 0x18` |
| 0x05 | 0x18022db4a | epilogue | field accessor: returns `*param_2 + 0x28` (0x12 in family 1 returns +0x30) |
| 0x06 | 0x18022db5a | FUN_180188fa0 | map lower_bound/find on a `{address,int}` key (comparator FUN_180188fa0), writes node to *param_2; trap 0xcd9a |
| 0x07 | 0x18022dbd6 | FUN_1801ebb10 | map find-or-insert: builds key from param_4/param_5, calls FUN_1801ebb10, returns node in *param_2, destroys temporaries; trap 0xcd9b |
| 0x08 | 0x18022dc97 | FUN_18022d480 | validates param_2 (trap 0xcda0), advances a local iterator over *param_3, then FUN_18022d480(param_2,param_3) |
| 0x0c | 0x18022dd1c | qalloc | node allocator: qalloc(0x10), throws std::bad_alloc (FUN_180002760 + _CxxThrowException) on OOM |
| 0x80 | 0x18022f211 | qalloc_or_throw | allocates a 0x18-byte object and initialises `{0, 0, 0xffffffff}` |
| 0x81 | 0x18022f23a | qalloc_or_throw | allocates a caller-sized block (size = param_2) |
| 0x82 | 0x18022f24b | qfree | frees param_2 |
| 0x83 | 0x18022f259 | FUN_180207520 | resets/destroys a tagged object (tag = `*obj & 0xf`; tag 2 frees the payload, 6/7 extra cleanup; unknown tag traps 0xca19 inside the callee) |
| 0x88 | 0x18022f2b2 | FUN_1802091a0 | object setter: FUN_1802091a0(param_2, (uint)param_3, param_4) |
| 0x8e | 0x18022f32e | FUN_180208a00 | object method: FUN_180208a00(param_2, param_3) |
| 0x93 | 0x18022f3ce | FUN_180220e40 | id-keyed query: FUN_180220e40((uint)param_2, (byte)param_3), returns byte |
| 0x94 | 0x18022f3e5 | FUN_18021ff20 | id predicate: returns 0 for ids {0, 1, 0x2a..0x37, 0x3a..0x3e}, else 1 |
| 0xa4 | 0x18022f508 | FUN_180224e80, FUN_18021db30 | tinfo_t factory: gets the decompiler object (`get_module_data(0x18034b6f4)+0x70`), builds a tinfo into a temp, `copy_tinfo_t(param_2, ...)` |
| 0xaa | 0x18022f630 | FUN_18021c460 | tinfo_t factory variant from param_3, then `copy_tinfo_t(param_2, ...)` |
| 0xcb | 0x18022fa3d | FUN_1800014b0 | low-level helper on (param_2, param_3) after a null check |
| 0xcc | 0x18022fa5f | FUN_180001880 | bitvector copy-assign: resizes, `memcpy(dst, src, bits>>3)`, copies the size field |
| 0x26e | 0x18023094e | FUN_18020c970 | 4-argument object query returning bool |
| 0x26f | 0x18023096c | FUN_18020c930 | 4-argument object query returning bool |
| 0x270 | 0x180231dad | FUN_18001fd90 | builds a formatted record string (starts with tag 5 via FUN_18001cf90, appends three int fields, then for each 3-qword entry the C string at entry[0] or empty) and swaps it into *param_2; returns 1 on success |
| 0x271 | 0x180231dc3 | FUN_180017530 | 3-argument helper returning a pointer |
| 0x273 | 0x180232164 | FUN_180262850 | if param_3 != 0 and a check on `*(param_2+0x18)` succeeds: flush/reset (FUN_1801ff730, FUN_18025e910) and return 1; else 0 |

Observed full trap-code set of the dispatcher (from my decompilation):
0xc83a and 0xcd9a..0xcda2.

## 5. Notes on the earlier worker findings (context cross-check)

- hexapi-w1's counts are **confirmed exactly**: 628 slots, 625 present cases,
  and 0xa8 / 0x26c / 0x26d absent. My independent check: those three entries are
  the only ones pointing at the epilogue 0x180232328.
- hexapi-w1 section 4 says "opcode 7: handshake". That is **not** hexdsp opcode 7:
  table entry 7 = 0x18022dbd6, whose body is a map find-or-insert. The handshake
  it described (`*param_3 == 0xdec0de00000004` -> writes the dispatcher pointer)
  is case 7 of the event-1 listener `FUN_18025c370`, i.e. an event code, not a
  hexdsp opcode.
- hexapi-w1's "13-opcode" observation is quantified here: opcode = 13*family +
  method, 48 complete families + 4 tail opcodes, and all shared handler blocks
  (except the absent-method epilogue) group opcodes by `op % 13`.
- The dispatcher-facing interface is consistent with w1's conclusion that
  `set_hexdsp(FUN_18022da10)` installs a single dispatcher entry, with the
  opcode table internal to the plugin.

## 6. Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexdispatch-w2\decomp\dll_0x18022da10_18022da10.c` - dispatcher
- `...\decomp\dll_0x180014850_180014850.c` - tree iterator helper
- `...\decomp\dll_0x180188fa0_180188fa0.c` - `{address,int}` comparator
- `...\decomp\dll_0x180207520_180207520.c` - tagged object reset
- `...\decomp\dll_0x18021ff20_18021ff20.c` - id predicate
- `...\decomp\dll_0x180224e80_180224e80.c` - decompiler-object getter
- `...\decomp\dll_0x180001880_180001880.c` - bitvector copy-assign
- `...\decomp\dll_0x18001fd90_18001fd90.c`, `...\dll_0x180262850_180262850.c` - tail opcode callees
- `C:\Users\palaa\code\zerg-work\hexdispatch-w2\opmap.log` - full opcode map + details
- `C:\Users\palaa\code\zerg-work\hexdispatch-w2\qword-dump.log` - DumpQwords 0x180232560 x 0x13a
- `C:\Users\palaa\code\ida-re\evidence\hexdispatch-w2-opcode-map.txt` - 628-entry opcode -> handler map
