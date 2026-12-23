# hexapi-w10 findings - four more hexdsp opcode families characterized

Worker: hexapi-w10 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000, MD5 c6e7bf2d0b50125d5fe64e39316edeb8).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w10\project` (project
`hexw10`), ONE import of hexx64.dll with `-noanalysis`, then full auto-analysis (116 s, 8 GB heap),
then `DecompileSelected.java` passes: the dispatcher `FUN_18022da10` plus 42 distinct handler
callees. All decompiled `.c` files cited live under `C:\Users\palaa\code\zerg-work\hexapi-w10\decomp\`.
Opcode -> handler addresses are taken from `ida-re\evidence\hexdispatch-w2-opcode-map.txt`
(F402's decoded stride-4 table at 0x180232560).

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the listing /
decompiled code; "inferred" = interpretation from surrounding evidence. The dispatcher
(`dll_0x18022da10_18022da10.c`) is one switch over `param_1`; opcode = 13*family + method (F402),
so each family below is a 13-method vtable slice. Dispatcher signature (observed):
`FUN_18022da10(opcode, a0, a1, a2, a3, a4, a5, a6, a7)`; in the tables `impl callee` names the
function the handler block tail-calls.

Families chosen: **0 (ops 0x00-0x0c), 5 (0x41-0x4d), 8 (0x68-0x74), 38 (0x1ee-0x1fa)** - four
complete families (no opcode points at the epilogue 0x180232328) not characterized before: F402
characterized 26 individual opcodes; the family sets already merged are 18/21/24/30/35 (F443),
14/16/17/19 (F479), 20/22/23/25 (F483), 4/26/31/45 (F486), 28/33/43/44 (F489), 15/29/40/46
(F492), 10/13/32/36 (F495), 9/11/27/34 (F498). With these four, 37 of 48 families are
characterized.

---

## Family 0 - ops 0x00..0x0c - associative-container instantiation (STL-style RB-tree map)

Purpose (inferred, strong): one instantiation of the node-based ordered container template
documented for family 4 in F486. Node layout (observed): `{colour/parent +0, left +8,
right +0x10, key +0x18, mapped value +0x28}`; header `{root +0, size +8}`; low bits of the first
qword are the colour and bit 2 marks the leaf/end sentinel; parent stored masked `& ~3`.
Key = 16 bytes `{qword, int}`, compared by the 3-way comparator FUN_180188fa0 (the same
comparator family 4 uses as its key compare). Mapped value = ~0x28-byte record at +0x28 whose
middle is a qvector (`{ptr +0x30, size +0x38, cap +0x40}`, freed by erase).
Sources: `dll_0x180014850_180014850.c`, `dll_0x1800b86c0_1800b86c0.c`,
`dll_0x180188fa0_180188fa0.c`, `dll_0x180012650_180012650.c`, `dll_0x1801e0d30_1801e0d30.c`,
`dll_0x1801ebb10_1801ebb10.c`, `dll_0x1801d9e00_1801d9e00.c`, `dll_0x18022d480_18022d480.c`,
`dll_0x180016be0_180016be0.c`, `dll_0x180013140_180013140.c`, `dll_0x180002760_180002760.c`
(dispatcher cases 0..0xc, lines 153-311 of the dispatcher decompile).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 0 | 0x00 | 0x18022da7b | joined block 0x18022f09e | `begin()`: iterator = header->left (leftmost) when root != 0 and size != 0, else the header; written through param_2 |
| 1 | 0x01 | 0x18022daa6 | joined block 0x18022f0b4 | `end()`: *param_2 = *param_3 (the header/sentinel) |
| 2 | 0x02 | 0x18022dac2 | FUN_180014850 | `operator++`: in-order successor - leftmost of the right subtree, else climb while the node is its parent's right child |
| 3 | 0x03 | 0x18022dad0 | inline + FUN_1800b86c0 | `operator--`: rightmost of the left subtree (FUN_1800b86c0 descends +0x10, interr 0xd6e on sentinel), else climb; header wraps to rightmost(root) |
| 4 | 0x04 | 0x18022db3a | inline | key accessor: returns `*param_2 + 0x18` |
| 5 | 0x05 | 0x18022db4a | inline | mapped-value accessor: returns `*param_2 + 0x28` |
| 6 | 0x06 | 0x18022db5a | FUN_180188fa0 (inline walk) | `find(key)`: ordered walk comparing the query with `node+0x18`; returns matching node or end; trap 0xcd9a when the container pointer is null |
| 7 | 0x07 | 0x18022dbd6 | FUN_180012650, FUN_1801e0d30, FUN_1801ebb10 -> FUN_1801d9e00 | `insert(key,value)`: copy key ints and embedded qvector (FUN_180012650), build the 0x28-byte value record (FUN_1801e0d30, source pointers nulled), lower_bound + link/rebalance, returns pair(iterator, inserted); trap 0xcd9b when null |
| 8 | 0x08 | 0x18022dc97 | FUN_180014850, FUN_18022d480 | `erase(iterator)`: advances a copy, then full RB-erase (rotations FUN_180045ed0, rebalance FUN_18003c4f0, qfree node, value qvector freed, size-1, header reset when empty); trap 0xcda0 when null |
| 9 | 0x09 | 0x18022dcca | FUN_180016be0 | `clear()`: recursive destroy FUN_1800170a0 and reset the header to a single black sentinel; trap 0xcda1 when null |
| 10 | 0x0a | 0x18022dce1 | joined block 0x18022f1ea | `size()`: returns container[1]; trap 0xcda2 when null |
| 11 | 0x0b | 0x18022dcf8 | FUN_180013140 | container destructor: clear + qfree(header) |
| 12 | 0x0c | 0x18022dd1c | qalloc + FUN_180002760 | allocates the 16-byte `pair<iterator,bool>` result object, zeroed; throws std::bad_alloc via `_CxxThrowException` on failure |

API area: generic associative container (decompiler-internal map), keyed by a 16-byte
`{qword,int}` pair.

---

## Family 5 - ops 0x41..0x4d - second associative-container instantiation (qword key)

Purpose (inferred, strong): another instantiation of the same RB-tree template. Node =
`{colour/parent +0, left +8, right +0x10, key +0x18, value +0x20}`; key is one qword compared
with a plain integer compare (no comparator call); value is a qvector `{ptr +0x20, size +0x28,
cap +0x30}` moved out of the caller. Node allocator FUN_18001ce00 zeroes 7 qwords (0x38-byte
node); insert link FUN_18022ced0.
Sources: `dll_0x18022e55b...` dispatcher blocks, `dll_0x180002620_180002620.c`,
`dll_0x18001ce00_18001ce00.c`, `dll_0x18022ced0_18022ced0.c`,
`dll_0x1800f36b0_1800f36b0.c`, `dll_0x180016a80_180016a80.c`,
`dll_0x1800133c0_1800133c0.c` (dispatcher cases 0x41..0x4d).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 65 | 0x41 | 0x18022da7b | joined block 0x18022f09e | `begin()` (same shared block as family 0) |
| 66 | 0x42 | 0x18022daa6 | joined block 0x18022f0b4 | `end()` |
| 67 | 0x43 | 0x18022e55b | FUN_180014850 | `operator++` (in-order successor) |
| 68 | 0x44 | 0x18022e569 | inline | `operator--` (variant of family 0's method 3) |
| 69 | 0x45 | 0x18022db3a | inline | key accessor: `*param_2 + 0x18` |
| 70 | 0x46 | 0x18022dfb7 | inline | mapped-value accessor: `*param_2 + 0x20` (qvector) |
| 71 | 0x47 | 0x18022e5d7 | inline walk | `find(key)`: walk comparing the qword key at `node+0x18` with `*param_4`; returns node or end; trap 0xcd9a when null |
| 72 | 0x48 | 0x18022e638 | FUN_180002620, FUN_18022ced0 | `insert(key,vector)`: copies the caller's 4-byte-element vector, lower_bound walk, allocates a node and links/rebalances; returns iterator; trap 0xcd9b when null |
| 73 | 0x49 | 0x18022e797 | FUN_1800f36b0 | `erase(iterator)`: RB-erase, frees the value qvector, size-1, header fixups |
| 74 | 0x4a | 0x18022e7ca | FUN_180016a80 | `clear()`: recursive destroy FUN_180016fc0 + header reset; trap 0xcda1 when null |
| 75 | 0x4b | 0x18022dce1 | joined block 0x18022f1ea | `size()` |
| 76 | 0x4c | 0x18022e7e1 | FUN_1800133c0 | container destructor: clear + qfree(header) |
| 77 | 0x4d | 0x18022e805 | qalloc + FUN_180002760 | 16-byte pair result object, throws bad_alloc on failure |

API area: generic associative container keyed by a qword (e.g. an address) with a
qvector<int>-style mapped value.

---

## Family 8 - ops 0x68..0x74 - third associative-container instantiation (citem key)

Purpose (inferred, strong): a third RB-tree instantiation whose key is a pointer to a
ctree item compared *structurally* by FUN_180188c60 (the cinsn comparator, see family 38)
instead of by pointer order - i.e. a content-keyed expression map (deduplication/CSE-style).
Null and 1 are treated as sentinel keys by the walk. Node = `{colour/parent +0, left +8,
right +0x10, key +0x18, value +0x20}`; value starts with a qvector-bearing object.
Insert key ctor FUN_18022d400, lower_bound FUN_18022d130, link FUN_18022d000; node allocator
FUN_18001ce60.
Sources: dispatcher cases 0x68..0x74, `dll_0x18022d400_18022d400.c`,
`dll_0x18022d130_18022d130.c`, `dll_0x18022d000_18022d000.c`,
`dll_0x180188c60_180188c60.c`, `dll_0x1800f36b0_1800f36b0.c`,
`dll_0x180016a80_180016a80.c`, `dll_0x1800133c0_1800133c0.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 104 | 0x68 | 0x18022da7b | joined block 0x18022f09e | `begin()` |
| 105 | 0x69 | 0x18022daa6 | joined block 0x18022f0b4 | `end()` |
| 106 | 0x6a | 0x18022edee | FUN_180014850 | `operator++` |
| 107 | 0x6b | 0x18022edfc | inline | `operator--` (variant ending in the shared +0x10 wrap block) |
| 108 | 0x6c | 0x18022db3a | inline | key accessor: `*param_2 + 0x18` |
| 109 | 0x6d | 0x18022dfb7 | inline | mapped-value accessor: `*param_2 + 0x20` |
| 110 | 0x6e | 0x18022ee6a | FUN_180188c60 (inline walk) | `find/lower_bound(key)`: walk comparing the citem key pointed to by `node+0x18` with the query via the cinsn comparator (null/1 sentinels short-circuited); returns node or end; trap 0xcd9a when null |
| 111 | 0x6f | 0x18022ef71 | FUN_18022d400, FUN_18022d130, FUN_18022d000 | `insert(key,value)`: build a temporary key object from param_4/param_5, lower_bound, allocate node, copy key and value, link/rebalance; returns iterator; trap 0xcd9b when null |
| 112 | 0x70 | 0x18022f00c | FUN_1800f36b0 | `erase(iterator)`: same RB-erase instantiation as family 5 (frees value qvector) |
| 113 | 0x71 | 0x18022f03f | FUN_180016a80 | `clear()` |
| 114 | 0x72 | 0x18022dce1 | joined block 0x18022f1ea | `size()` |
| 115 | 0x73 | 0x18022f056 | FUN_1800133c0 | container destructor |
| 116 | 0x74 | 0x18022f07a | qalloc + FUN_180002760 | 16-byte pair result object, throws bad_alloc on failure |

API area: generic associative container keyed by a structurally-compared ctree item.

---

## Family 38 - ops 0x1ee..0x1fa - ctree utilities: C-source printer, tree comparators, predicates, rewrites

Purpose (inferred, strong): the `ctree` (`citem_t`/`cexpr_t`/`cinsn_t`) utility family:
- a full recursive C-source printer (the printer emits literal C text such as `if (`, `else`,
  `for (`, `while (`, `do`, `switch (`, `break;`, `continue;`, `return`, `goto %s`,
  `try`, `__wind`, `throw`, `{`, `}` with `\x01`/`\x02` colour-tag markers around keywords);
- structural 3-way comparators for cexpr and cinsn trees;
- recursive predicates and visitor launchers over a ctree;
- two structural rewrites of ctree nodes.
Evidence: the printer FUN_1801910d0 switches on the item op at +8 and recurses into
`x`/`y`/`z`-like children at +0x18/+0x20/+0x28/+0x40/+0x48, delegating expressions to
FUN_180190ae0; FUN_1801806a0 switches on op-0x47 over the statement range; the comparators
FUN_180188c60 (statements) and FUN_1801892b0 (expressions) switch over the same op field at +8
and compare tinfo at +0x30 (the citem layout of F443 family 35: op at +8, tinfo at +0x30).
Sources: `dll_0x1801832e0_1801832e0.c`, `dll_0x18017e5e0_18017e5e0.c`,
`dll_0x1801910d0_1801910d0.c`, `dll_0x1801900a0_1801900a0.c`,
`dll_0x1801806a0_1801806a0.c`, `dll_0x1801a8570_1801a8570.c`,
`dll_0x1801a81a0_1801a81a0.c`, `dll_0x1801a8260_1801a8260.c`,
`dll_0x18010dce0_18010dce0.c`, `dll_0x180188870_180188870.c`,
`dll_0x180188720_180188720.c`, `dll_0x1801888e0_1801888e0.c`,
`dll_0x180188970_180188970.c`, plus helpers `dll_0x1801892b0_1801892b0.c`,
`dll_0x180190ae0_180190ae0.c`, `dll_0x180193230_180193230.c`,
`dll_0x180190230_180190230.c`, `dll_0x180192330_180192330.c`
(dispatcher cases 0x1ee..0x1fa).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 494 | 0x1ee | 0x180231679 | FUN_1801832e0 | `append_child(item, child)`: requires item op 0x47 (block-like, trap 0xc4c4 otherwise); if the child list is empty and *item == -1 stores the child ea; allocates a 0x30-byte list node, links it into the circular list at item+0x18 (count at +0x10) and stores the child at node+0x10 |
| 495 | 0x1ef | 0x18023168e | FUN_18017e5e0 | node rewrite: requires op 0x47 (trap 0xc4cb); resolves the child ea (FUN_18017aef0 for child kinds 1/0x11/0x12), appends it, changes the op to 0x49 (if-like), allocates a 0x50-byte replacement citem, swaps all fields (op, ea, tinfo at +0x30, operands), destroys the old item (FUN_180188100 + clear_tinfo_t) and returns the new one |
| 496 | 0x1f0 | 0x1802316a3 | FUN_1801910d0 | recursive C-source printer for one citem: `(item, indent, printer, mode)`; per statement op emits the C text above, tracks line width/indent through the printer object, and delegates expression ops to FUN_180190ae0; traps 0xcd79/0xc3ca on internal width mismatches |
| 497 | 0x1f1 | 0x1802316bd | FUN_1801900a0 | printer front-end: builds a printer object (vtable PTR_FUN_1802dfd40) carrying the item and options, calls FUN_1801910d0, then frees its buffers |
| 498 | 0x1f2 | 0x1802316d3 | FUN_1801806a0 | recursive predicate over a cinsn tree: block -> predicate on the item list (FUN_180180670); expr-stmt -> flags of the call's function/args; if -> recurse into then/else (+0x40/+0x48); switch -> each 0x38-byte case checked by FUN_1801a81a0; try -> +0x18 vector of 0x30-byte handlers; returns nonzero when the tree has the flagged shape |
| 499 | 0x1f3 | 0x1802316e5 | FUN_1801a8570 | visitor launcher: builds a visitor (vtable PTR_FUN_1802dffc8) configured with two ints, walks the ctree with FUN_180186c60, returns whether the visitor fired |
| 500 | 0x1f4 | 0x1802316ff | FUN_1801a81a0 | visitor launcher (vtable PTR_FUN_1802dfff0) carrying a pointer; on no hit returns whether the pointer is non-null and its +8 field non-zero |
| 501 | 0x1f5 | 0x180231715 | FUN_1801a8260 | visitor launcher (vtable PTR_FUN_1802e0018), same result contract as 0x1f4 |
| 502 | 0x1f6 | 0x18023172b | FUN_18010dce0 | `dstr`-style print: formats the item through FUN_1801900a0 into the rotating 10-slot string ring (module_data+0x400, index at +0x180, 0x18-byte slots, options at module_data+0x548), strips colour tags with tag_remove, returns `const char*` (empty-string sentinel DAT_1802d3755) |
| 503 | 0x1f7 | 0x18023173c | FUN_180188870 | compare two cinsn qlists element-wise via FUN_180188c60 (returns -1/0/1, length difference at the end) |
| 504 | 0x1f8 | 0x18023174e | FUN_180188720 | compare two vectors of 0x50-byte cexpr elements via FUN_1801892b0 |
| 505 | 0x1f9 | 0x180231760 | FUN_1801888e0 | compare two citems via FUN_180188c60, then their qword arrays at +0x20/+0x28 element-wise |
| 506 | 0x1fa | 0x180231772 | FUN_180188970 | compare two vectors of 0x38-byte elements: per element FUN_180188c60 plus the qword arrays at +0x20/+0x28 |

API area: ctree (decompiler output tree) printing, structural comparison and traversal.

---

## Cross-family observations

- **The opcode space splits into expressions 0..0x45 and statements 0x46..0x54** (observed):
  FUN_1801892b0 (cexpr comparator) handles 0..0x45 and traps 0xc392 otherwise; FUN_180188c60
  (cinsn comparator) handles 0x46..0x54 and traps 0xc393 otherwise; the printer has the
  matching split. Anchors that identify the space: op 0x39 compares a 0x50-byte-element vector
  at +0x20 (the call argument list) and matches cot_call=0x39 in the SDK ctype_t order;
  ops 0x3b/0x3c compare a member index at +0x20 (memref/memptr); 0x3d compares a number; 0x3e a
  float; 0x3f/0x44 strings (str/helper); 0x40 an object ea; 0x41 a var index/offset; 0x45
  compares tinfo only (type()). For statements the printer strings pin: 0x46 = empty (`;`),
  0x47 = block, 0x48 = expression statement, 0x49 = if, 0x4a = for, 0x4b = while, 0x4c = do,
  0x4d = switch, 0x4e = break, 0x4f = continue, 0x50 = return, 0x51 = goto, 0x52 = ea-list
  statement, 0x53 = try/`__wind`, 0x54 = throw.
- **Shared generic slots**: for the container families, op % 13 == 0/1/4/10 map to globally
  shared dispatcher blocks (begin at 0x18022f09e, end at 0x18022f0b4, key accessor at
  0x18022db3a, size at 0x18022f1ea); op % 13 == 5 is shared among families 2/5/6/7/8
  (0x18022dfb7). The remaining slots are per-instantiation, differing only in value type,
  comparator and allocator - exactly the family-4 pattern of F486.
- **Same template, different element types** (inferred, strong): family 0 = map<{qword,int},
  0x28-byte record with qvector>; family 5 = map<qword, qvector>; family 8 = map<citem*,
  qvector-bearing record> with structural ctree compare. Families 5 and 8 even share the
  erase instantiation FUN_1800f36b0 and the clear FUN_180016a80.
- **Comparator ladder** (observed): FUN_180188fa0 = 3-way over a 16-byte `{qword,int}` key;
  FUN_1801892b0 = structural cexpr compare (op at +8, then tinfo at +0x30, then operands);
  FUN_180188c60 = structural cinsn compare (same skeleton for statements, delegating
  expressions to nested per-kind compares); FUN_180188870/720/8e0/970 = list/vector compares
  built on them.
- **Interr codes seen in these families**: 0xd6d/0xd6e (RB-tree debug walks),
  0xcd9a-0xcda2 (null argument checks in container methods), 0xc392/0xc393/0xc394/0xc395
  (unknown citem op in the comparators), 0xc3ca + 0xcd79 (printer width bookkeeping), 0xc4c4 +
  0xc4cb (wrong statement kind in the family-38 rewrites), 0x207/0x208 (printer buffer bounds).

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w10\project` - private Ghidra project `hexw10`
- `C:\Users\palaa\code\zerg-work\hexapi-w10\decomp\dll_0x18022da10_18022da10.c` - dispatcher
- 42 callee `.c` files in the same directory (family 0: 11, family 5: 7, family 8: 3,
  family 38: 13, shared helpers: 8)
- `C:\Users\palaa\code\zerg-work\hexapi-w10\cases.txt` - the 52 opcode case bodies for
  families 0/5/8/38
- `C:\Users\palaa\code\zerg-work\hexapi-w10\callees.txt` - distinct callees found in those bodies
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (handler addresses)
