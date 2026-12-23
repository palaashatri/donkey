# hexapi-w12 findings - the seven remaining hexdsp opcode families

Worker: hexapi-w12 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(the shipped `plugins\hexx64.dll`; PE32+ x86-64, image base 0x180000000, 3,557,376 bytes,
MD5 c6e7bf2d0b50125d5fe64e39316edeb8, SHA256
2E94F11CCE144CF127E8AE5E735347231DDF957971C2920F79B3772F857A09A2 - same binary as
hexapi-w9/w10/w11). Method: private Ghidra 12.2 project
`C:\Users\palaa\code\zerg-work\hexapi-w12` (project `hexw12`, 8 GB heap,
JAVA_HOME=jdk-25.0.5.103-hotspot), ONE import of hexx64.dll with `-noanalysis`, then a
`-process` pass with full auto-analysis (119 s), then `DecompileSelected.java` passes: the
dispatcher `FUN_18022da10`, 58 first-level handler callees and 23 second-level helpers.
All decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexapi-w12\decomp\` and `...\decomp2\`. Opcode -> handler
addresses are taken from `ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded
stride-4 table at 0x180232560); per-method bodies were sliced out of my own dispatcher
decompilation (`decomp\dll_0x18022da10_18022da10.c`, 625 opcodes parsed).

Notation: `FUN_x` = Ghidra auto-name at address x. The dispatcher is one switch over
`param_1`; opcode = 13*family + method (F402). Signature (observed):
`FUN_18022da10(opcode, a0, a1, a2, a3, a4, a5, a6, a7)`; a0.. are the method arguments
(marshalled through the `R13` argument block by each case block). "observed" = directly in
decompiled code; "inferred" = interpretation from surrounding evidence.

Already-merged family sets (41 families): 18/21/24/30/35 (F443), 14/16/17/19 (F479),
20/22/23/25 (F483), 4/26/31/45 (F486), 28/33/43/44 (F489), 15/29/40/46 (F492),
10/13/32/36 (F495), 9/11/27/34 (F498), 0/5/8/38 (F501), 37/39/41/42 (F504).
**The seven remaining complete families are 1, 2, 3, 6, 7, 12 and 47** (family 48,
opcodes 0x270..0x273, is the four-opcode incomplete tail of the table and is not one of
the 48). These seven are characterized below. No family among the seven is entirely
trivial: the only absent methods are family 12 method 12 and family 47 methods 9/10
(opcodes 0xa8, 0x26c, 0x26d), which point at the shared epilogue 0x180232328 and return 0.

---

## Families 1, 2, 3, 6, 7 - five instantiations of the intrusive RB-tree map template

Purpose (observed, strong): the same generic ordered-map interface seen in family 9
(F498) and families 0/5/8 (F501), instantiated five more times with different key/value
types. Object = 0x10 bytes `{root node* +0, element count +8}` (created zeroed by m12).
Tree header is a sentinel node whose parent word carries the header bit (bit 1) and the
colour (bit 0); nodes are 0x50-byte RB nodes `{parent+colour +0, left +8, right +0x10,
payload +0x18}` - the exact node layout documented for family 9. The 13 methods map to
one interface:

| method | role (all five families) |
|---|---|
| m0 | `begin()`: leftmost node (walk left +8) when root set and count != 0, else root/header; trap 0xcd9e on a null container |
| m1 | `root()` accessor: trap 0xcd9f, `*out = *container` |
| m2 | iterator increment (successor) - FUN_180014850 |
| m3 | iterator decrement (predecessor): left subtree -> rightmost via FUN_1800b86c0, else climb while the node is a left child |
| m4 | `&key`: `*a0 + 0x18` (payload start) |
| m5 | `&value`: family-specific field inside the payload (see below) |
| m6 | `find`/`lower_bound(key)` (family-specific comparator) |
| m7 | `insert/emplace` (family-specific node builder) |
| m8 | `erase(node)`: advance iterator, unlink, rebalance, destroy payload, qfree node, count-- |
| m9 | `clear()`: recursively destroy the subtree, reset the header sentinel |
| m10 | `size()`: trap 0xcda2, returns container[1] (same block as family 9 op 0x7e) |
| m11 | `destroy(flag)`: run the payload/container destructor, then qfree when flag bit 0 is set |
| m12 | `create()`: qalloc(0x10) zeroed -> empty `{root=0, count=0}` map |

The five instantiations differ in key/value types and comparators:

| family | opcodes | key | value | m5 (`&value`) | m6 | m7 insert |
|---|---|---|---|---|---|---|
| 1 | 0xd..0x19 | `argloc_t` (0x18-byte) | `argloc_t` | `+0x30` (2nd argloc) | FUN_180144700 find, comparator FUN_18021b840 | FUN_180232f30 -> FUN_18022cc40 |
| 2 | 0x1a..0x26 | `u64` | `{qvector<u64> at +8, tinfo_t at +0x20}` | `+0x20` (qvector slot) | FUN_1801409f0 lower_bound | FUN_1802331b0 |
| 3 | 0x27..0x33 | `{u64 +0, int +8}` | `{qvector<u32> at +0x10, u8 at +0x28}` | `+0x28` (u8 field) | FUN_18018a150 lower_bound | FUN_180233080 -> FUN_18022cd90 |
| 6 | 0x4e..0x5a | `int` | `qstring` | `+0x20` (qstring) | inline lower_bound | FUN_180010750 |
| 7 | 0x5b..0x67 | `u64` | `qvector<u64>` | `+0x20` (qvector) | inline lower_bound | FUN_18022ced0 |

Per-family opcode tables:

### Family 1 - ops 13..25 (0xd..0x19) - map<argloc_t, argloc_t>

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 13 | 0x00d | 0x18022da7b | inline (joins 0x18022f09e) | begin() (trap 0xcd9e) |
| 14 | 0x00e | 0x18022daa6 | inline (joins 0x18022f0b4) | root() accessor (trap 0xcd9f) |
| 15 | 0x00f | 0x18022dd3f | FUN_180014850 | iterator increment |
| 16 | 0x010 | 0x18022dd4d | inline | iterator decrement |
| 17 | 0x011 | 0x18022db3a | inline | `&key` = *a0+0x18 |
| 18 | 0x012 | 0x18022ddbb | inline | `&value` = *a0+0x30 |
| 19 | 0x013 | 0x18022ddcb | FUN_180144700 | find(key): RB search, argloc comparator FUN_18021b840 on node+0x18; returns node or 0 (null check -> trap 0xcd9a) |
| 20 | 0x014 | 0x18022dded | FUN_180232f30 -> FUN_18022cc40 | insert(key,value): copies key and value arglocs into temps (FUN_1800129c0 = {int +0, argloc, qword +0x10}) then RB insert; null check -> trap 0xcd9a |
| 21 | 0x015 | 0x18022de85 | FUN_18015b640 | erase(node): RB unlink+rebalance, cleanup_argloc at +0x18 and +0x30, qfree, count--; interr 0xd6d/0xd6e on corrupted header |
| 22 | 0x016 | 0x18022deb8 | FUN_180016b30 | clear(): destroy subtree (FUN_180017030), reset header; null -> trap 0xcd9a |
| 23 | 0x017 | 0x18022dce1 | inline | size() (trap 0xcda2) |
| 24 | 0x018 | 0x18022decf | inline | destroy: free contents then qfree the object |
| 25 | 0x019 | 0x18022def3 | qalloc + LAB_18022dd30 | create: qalloc(0x10), zero both qwords |

### Family 2 - ops 26..38 (0x1a..0x26) - map<u64, {qvector<u64>, tinfo_t}>

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 26 | 0x01a | 0x18022df0c | FUN_180187e00 | begin() (dispatcher null check, trap 0xcd9e) |
| 27 | 0x01b | 0x18022daa6 | inline | root() accessor |
| 28 | 0x01c | 0x18022df32 | FUN_180014850 | iterator increment |
| 29 | 0x01d | 0x18022df40 | inline | iterator decrement |
| 30 | 0x01e | 0x18022db3a | inline | `&key` = *a0+0x18 |
| 31 | 0x01f | 0x18022dfb7 | inline | `&value` = *a0+0x20 (shared with families 6/7) |
| 32 | 0x020 | 0x18022dfc7 | FUN_1801409f0 | lower_bound(u64 key): node key at +0x18; returns node or header |
| 33 | 0x021 | 0x18022dff3 | FUN_1802331b0 | insert: value record built by FUN_18022d370 {key, qvector copy, tinfo copy} and moved by FUN_18022cbe0; RB insert with inline comparator |
| 34 | 0x022 | 0x18022e063 | FUN_18022d430 | erase(node): advance iterator, unlink+free via FUN_18022d740 |
| 35 | 0x023 | 0x18022e086 | FUN_180016d40 | clear() (subtree destroy FUN_180017190) |
| 36 | 0x024 | 0x18022dce1 | inline | size() |
| 37 | 0x025 | 0x18022e09d | FUN_1801e2e90 | destroy(flag): value destructor FUN_180013220 then qfree |
| 38 | 0x026 | 0x18022e0b9 | qalloc + LAB_18022dd30 | create empty map |

### Family 3 - ops 39..51 (0x27..0x33) - map<{u64,int}, {qvector<u32>, u8}>

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 39 | 0x027 | 0x18022e0d2 | FUN_180187e00 | begin() |
| 40 | 0x028 | 0x18022daa6 | inline | root() accessor |
| 41 | 0x029 | 0x18022e0fa | FUN_180014850 | iterator increment |
| 42 | 0x02a | 0x18022e108 | inline | iterator decrement |
| 43 | 0x02b | 0x18022db3a | inline | `&key` = *a0+0x18 |
| 44 | 0x02c | 0x18022db4a | inline | `&value` = *a0+0x28 |
| 45 | 0x02d | 0x18022e177 | FUN_18018a150 | lower_bound({u64,int}): compares node+0x18 then node+0x20 |
| 46 | 0x02e | 0x18022e1a3 | FUN_180233080 | insert: record built by FUN_18022d300 and moved by FUN_18022cba0; RB insert |
| 47 | 0x02f | 0x18022e213 | FUN_180189e40 | erase(node): advance iterator then FUN_180189e90 unlink+free |
| 48 | 0x030 | 0x18022e236 | FUN_1800f61a0 | clear() (subtree destroy FUN_1800f6250) |
| 49 | 0x031 | 0x18022dce1 | inline | size() |
| 50 | 0x032 | 0x18022e24d | FUN_180186a40 | destroy(flag): FUN_180186710 destructor then qfree |
| 51 | 0x033 | 0x18022e269 | qalloc + LAB_18022dd30 | create empty map |

### Family 6 - ops 78..90 (0x4e..0x5a) - map<int, qstring>

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 78 | 0x04e | 0x18022da7b | inline | begin() |
| 79 | 0x04f | 0x18022daa6 | inline | root() accessor |
| 80 | 0x050 | 0x18022e81e | FUN_180014850 | iterator increment |
| 81 | 0x051 | 0x18022e82c | inline | iterator decrement |
| 82 | 0x052 | 0x18022db3a | inline | `&key` = *a0+0x18 |
| 83 | 0x053 | 0x18022dfb7 | inline | `&value` = *a0+0x20 (qstring) |
| 84 | 0x054 | 0x18022e89a | inline | lower_bound(int key): dword key at node+0x18 |
| 85 | 0x055 | 0x18022e8fe | FUN_180010750 | insert: alloc node, copy {int key, qstring}, link at hint, count++ |
| 86 | 0x056 | 0x18022ea56 | FUN_1800f36b0 | erase(node): advance iterator, unlink+rebalance, free qstring buffer, qfree; interr 0xd6d/0xd6e |
| 87 | 0x057 | 0x18022ea89 | FUN_180016a80 | clear() (subtree destroy FUN_180016fc0) |
| 88 | 0x058 | 0x18022dce1 | inline | size() |
| 89 | 0x059 | 0x18022eaa0 | FUN_1800133c0 | destroy: free contents then qfree the object |
| 90 | 0x05a | 0x18022eac4 | qalloc + LAB_18022dd30 | create empty map |

### Family 7 - ops 91..103 (0x5b..0x67) - map<u64, qvector<u64>>

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 91 | 0x05b | 0x18022da7b | inline | begin() |
| 92 | 0x05c | 0x18022daa6 | inline | root() accessor |
| 93 | 0x05d | 0x18022eadd | FUN_180014850 | iterator increment |
| 94 | 0x05e | 0x18022eaeb | inline | iterator decrement |
| 95 | 0x05f | 0x18022db3a | inline | `&key` = *a0+0x18 |
| 96 | 0x060 | 0x18022dfb7 | inline | `&value` = *a0+0x20 |
| 97 | 0x061 | 0x18022eb59 | inline | lower_bound(qword key): qword key at node+0x18 |
| 98 | 0x062 | 0x18022ebbf | FUN_18022ced0 | insert: alloc node, copy {qword key, qvector}, link at hint, count++ |
| 99 | 0x063 | 0x18022ed67 | FUN_1800f36b0 | erase(node) (same function as family 6) |
| 100 | 0x064 | 0x18022ed9a | FUN_180016a80 | clear() (same as family 6) |
| 101 | 0x065 | 0x18022dce1 | inline | size() |
| 102 | 0x066 | 0x18022edb1 | FUN_1800133c0 | destroy (same as family 6) |
| 103 | 0x067 | 0x18022edd5 | qalloc + LAB_18022dd30 | create empty map |

Evidence sources (decomp): dispatcher `dll_0x18022da10_18022da10.c`; family-1 callees
`dll_0x180144700`, `dll_0x180232f30`, `dll_0x18015b640`, `dll_0x180016b30`,
`dll_0x1800129c0`, `dll_0x180013110`, `dll_0x1800132f0`; family-2 `dll_0x180187e00`,
`dll_0x1801409f0`, `dll_0x1802331b0`, `dll_0x18022d370`, `dll_0x18022cbe0`,
`dll_0x18022d430`, `dll_0x180016d40`, `dll_0x1801e2e90`; family-3 `dll_0x18018a150`,
`dll_0x180233080`, `dll_0x18022d300`, `dll_0x18022cba0`, `dll_0x180189e40`,
`dll_0x1800f61a0`, `dll_0x180186a40`; family-6/7 `dll_0x180010750`, `dll_0x18022ced0`,
`dll_0x1800f36b0`, `dll_0x180016a80`, `dll_0x1800133c0`; second-level
`dll_0x18021b840`, `dll_0x18022cc40`, `dll_0x18022cd90`, `dll_0x1801d9660`,
`dll_0x18022d740`, `dll_0x180016fc0`, `dll_0x1800f6250`, `dll_0x180017030`,
`dll_0x180017190` (all `decomp\` or `decomp2\`).

---

## Family 12 - ops 156..168 (0x9c..0xa8) - type-service bank (tagged-text output, tinfo queries, type constructors)

Purpose (inferred, strong): a heterogeneous `tinfo_t` service bank. Methods 0/1 are
tagged-text output sinks (format with qvsnprintf, strip address tags with tag_remove);
method 2 prints a type; methods 3-7 are type predicates; methods 8-11 build scalar,
signed/unsigned, code-based and pointer/array types from the decompiler's type context
`FUN_180224e80()` = `*(module_data+0x70)` (same context accessor used by family 39 m10,
F504). Method 12 is absent. Sources: dispatcher cases; `dll_0x180224640`,
`dll_0x180195ac0`, `dll_0x180220580`, `dll_0x1802203c0`, `dll_0x1801c58b0`,
`dll_0x1801c5720`, `dll_0x180221810`, `dll_0x180224e80`, `dll_0x18021db30`,
`dll_0x18021de00`, `dll_0x18021ec20`, `dll_0x18021cd70` (dispatcher lines 1467-1530).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 156 | 0x09c | 0x18022f46d | FUN_180224640 | print to file: reserve `n+1`, format via qvsnprintf, tag_remove, `qfputs` to `*(obj+0x28)`; returns printed length |
| 157 | 0x09d | 0x18022f487 | FUN_180195ac0 | print to string: same formatting; appends to the qvector<char> at `obj+0x40`, tracks the last char at `obj+0x30` (tag-aware when `*(obj+0x38)` is set) |
| 158 | 0x09e | 0x18022f4a1 | dstr_tinfo | print a tinfo_t into the rotating dstr buffer, return the C string |
| 159 | 0x09f | 0x18022f4b2 | FUN_180220580 | type check: deserialize_tinfo + verify_tinfo on a buffer; true iff valid |
| 160 | 0x0a0 | 0x18022f4c4 | FUN_1802203c0 | type predicate: `get_tinfo_property(*a0, 0x11) != 0` |
| 161 | 0x0a1 | 0x18022f4d6 | FUN_1801c58b0 | bool-like predicate part 1: tag/flag test, then FUN_1801c5720 |
| 162 | 0x0a2 | 0x18022f4e8 | FUN_1801c5720 | is_bool: property 2 == 8, or name "bool"/"_BOOLn", false for 0x2d |
| 163 | 0x0a3 | 0x18022f4fa | FUN_180221810 | counts subtypes matching an internal predicate (visit_subtypes with visitor vtable PTR_FUN_1802e4640) |
| 164 | 0x0a4 | 0x18022f508 | FUN_180224e80 -> FUN_18021db30 | create scalar type by byte size: 4->0x9, 8->0x19, default int size->0x29, default ptr/long->0x39, 0x10->copy of ctx type at +0x138; trap 0xc5c8 on failure |
| 165 | 0x0a5 | 0x18022f540 | FUN_180224e80 -> FUN_18021de00 | create scalar type from a base byte and a signedness selector (1/2 adjust the sign bits; fallback to FUN_18021ed70) |
| 166 | 0x0a6 | 0x18022f57f | FUN_180224e80 -> FUN_18021ec20 | create type from a type code: FUN_1800a4700 validity check then FUN_18021ece0(ctx+0x60, code) |
| 167 | 0x0a7 | 0x18022f5b7 | FUN_180224e80 -> FUN_18021cd70 | create pointer (byte 0) or array (byte != 0) of a type, then FUN_18004d7d0 post-processes the tinfo |
| 168 | 0x0a8 | 0x180232328 | - | absent method: epilogue, returns 0 |

API area: the type system's high-level helpers - printer sinks, tinfo validity/bool/subtype
queries and the type constructors used to materialize types from scalar sizes, type codes
or existing types. Cross-link: F495 family 13 (tinfo_t interface) is the adjacent type
service; F504 family 39 m10 uses the same `FUN_180224e80` context accessor.

---

## Family 47 - ops 611..623 (0x263..0x26f) - view action bank + microcode constant evaluators

Purpose (inferred, strong): a heterogeneous bank of actions on the ctree/view state object
(the 0xe0-style object documented in F504 families 41/42: mba at +8, ctree at +0x10, cfunc
at +0x20, ctx at +0xd8), plus two microcode constant-folding entry points. Methods 1-3 edit
the per-item "number representation" map and a display option and refresh the view; method
4 posts a UI request; methods 5-8 are structural helpers; methods 9/10 are absent; methods
11/12 evaluate a mop/minsn expression to a {value,size} pair. Sources: dispatcher cases;
`dll_0x18025aea0`, `dll_0x18025aeb0`, `dll_0x180254cd0`, `dll_0x180254dd0`,
`dll_0x180261a80`, `dll_0x18025ff20`, `dll_0x180188820`, `dll_0x180007c50`,
`dll_0x180006c00`, `dll_0x180007150`, `dll_0x18018ba60`, `dll_0x180186c60`,
`dll_0x18020c970`, `dll_0x18020deb0`, `dll_0x18020c930`, `dll_0x18020d150`
(dispatcher lines 3211-3235).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 611 | 0x263 | 0x1802322c9 | FUN_18025aea0 -> FUN_18025aeb0 | locate the operand under the cursor (mop type 0x30/0x3d/0x4d unwrap), set byte at value+0xd = `(0x10 ^ old) & ~4 | 1`, then FUN_180263ec0 refreshes; returns 0 if no operand |
| 612 | 0x264 | 0x1802322d8 | FUN_180254cd0 | label action: read the int for key {ea,label} from the +0x58 map (FUN_18018af80), set/clear bit 0, write back (FUN_18018c5c0), register printer 0x69, refresh |
| 613 | 0x265 | 0x1802322ec | FUN_180254dd0 | toggle display bit 4 at cfunc+0x6c, persist it via FUN_18018c240 into a netnode, refresh; when set, find the first item whose text starts "  " and post callui action 0x45 |
| 614 | 0x266 | 0x180232300 | FUN_180261a80 | cycle the number representation of the item: read numop (FUN_1800b6520), choose 1..4 from the type size on enable or step down/clear on disable, write (FUN_1800bcfa0), refresh |
| 615 | 0x267 | 0x180232314 | FUN_18025ff20 | post UI request 0xac with record `{vtable PTR_FUN_1802ed2f8, a0, a1, a2}` |
| 616 | 0x268 | 0x180231796 | FUN_180188820 | deep-compare two cexpr items (FUN_1801892b0) and, if equal, strcmp their trailing text at +0x40 |
| 617 | 0x269 | 0x180230eb3 | FUN_180007c50 | mba block split/insert: allocate a block (FUN_1800058e0), move instruction ranges, renumber successor/predecessor vectors at +0x170/+0x158, link, return the new block; trap 0xcdef on a bad block index, 0xc9c8 on a missing predecessor |
| 618 | 0x26a | 0x180230ee2 | FUN_180006c00 -> FUN_180007150 | run the block renumbering visitor (record `{vtable PTR_LAB_1802d36c0, a0, a1}`) over the mba |
| 619 | 0x26b | 0x180231d67 | FUN_18018ba60 -> FUN_180186c60 | run a ctree visitor (record vtable PTR_FUN_1802dead0) over the tree at obj+0x10, then destroy the record |
| 620 | 0x26c | 0x180232328 | - | absent method: epilogue, returns 0 |
| 621 | 0x26d | 0x180232328 | - | absent method: epilogue, returns 0 |
| 622 | 0x26e | 0x18023094e | FUN_18020c970 -> FUN_18020deb0 | evaluate a mop_t to `{value,size}`: tag switch (1/5/6/9 virtual, 2, 4 -> minsn eval, 0xe pair); throws "too big operand"/"unknown operand type"; writes the pair to a1 |
| 623 | 0x26f | 0x18023096c | FUN_18020c930 -> FUN_18020d150 | evaluate a minsn_t expression: opcode switch 0x20..0x34 (arith/compare constant folding, shifts, signed div/mod by size); throws on floating-point, div by zero, size mismatch ("division by zero occurred when emulating instruction"); writes the pair to a1 |

API area: view actions (number representation, label/display flags, UI requests) plus
ctree/mba structural helpers and the microcode constant evaluator. Cross-link: F486
family 45 (UI actions), F504 families 41/42 (same view object and label maps),
F498 family 27 (minsn_t).

---

## Cross-family observations

- **Seven more instantiations of the same containers.** Families 1/2/3/6/7 all use the
  0x50-byte RB node `{parent+colour, left, right, payload +0x18}` with a 0x10-byte map
  object `{root, count}`; they differ only in key/value types and comparators. Together
  with family 9 (F498) and families 0/5/8 (F501) this makes **nine** documented
  instantiations of the decompiler's intrusive RB-tree template.
- **Same 13-method interface across the five maps**: begin, root, ++, --, &key, &value,
  find, insert, erase, clear, size, destroy, create. Template methods that don't depend on
  the element type are ICF-shared (e.g. opcodes 0x04, 0x11, 0x1e, 0x2b, 0x38, 0x45, 0x52,
  0x5f, 0x6c, 0x79 all land on 0x18022db3a; 0x53, 0x60 both on 0x18022dfb7; families 6 and
  7 share erase/clear/destroy).
- **mop_t / minsn_t anchors confirmed independently.** `FUN_18020deb0` treats a mop_t as
  `{tag +0, size +4 (must be <= 8), value +8}`; `FUN_18020d150` evaluates a minsn_t reading
  opcode at +0, left mop at +0x20 and right mop at +0x30 (param_3 is `undefined4*`, so
  `param_3+8` = +0x20, `param_3+0xc` = +0x30), and the destination size at +0x44 (inside
  the mop at +0x40). `FUN_180186c60` walks call-argument lists of 0x50-byte minsn records.
  This matches the brief's anchors (l/r/d at +0x20/+0x30/+0x40).
- **Traps seen in these seven families**: 0xc5c8, 0xc9c8, 0xcd9a, 0xcd9e, 0xcd9f, 0xcda2,
  0xcdef, 0xd6d, 0xd6e (map/type), plus 0xcea3-0xcea9 and 0x77ca in the microcode
  evaluator, 0xce41-style type traps in constructors.
- **Trivial stubs**: only the absent methods - family 12 method 12 (0xa8) and family 47
  methods 9/10 (0x26c/0x26d) - all pointing at the epilogue 0x180232328 (return 0). Every
  other method of the seven families has a real implementation.

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w12\decomp\dll_0x18022da10_18022da10.c` - dispatcher (625 opcodes)
- `C:\Users\palaa\code\zerg-work\hexapi-w12\decomp\` - 58 first-level callees
- `C:\Users\palaa\code\zerg-work\hexapi-w12\decomp2\` - 23 second-level helpers
- `C:\Users\palaa\code\zerg-work\hexapi-w12\families_raw.txt` - per-opcode dispatcher bodies for the seven families
- `C:\Users\palaa\code\zerg-work\hexapi-w12\blocks.txt` - handler-block instruction dumps
- `C:\Users\palaa\code\zerg-work\hexapi-w12\parse_families.py` / `summarize.py` - switch slicer
- `C:\Users\palaa\code\zerg-work\hexapi-w12` - private Ghidra project `hexw12`
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (F402)
