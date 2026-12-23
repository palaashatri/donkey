# hexapi-w8 findings - four more hexdsp opcode families characterized

Worker: hexapi-w8 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w8\project`
(analyzeHeadless.bat, JAVA_HOME = jdk-25.0.5.103-hotspot, MAXMEM = 8G), ONE import of
hexx64.dll with `-noanalysis`, then a `-process` run with full auto-analysis and
`DecompileSelected.java` in three passes: the dispatcher `FUN_18022da10`, the 51 distinct
method callees of the four families, and 12 identifying helpers. Decompiled `.c` files cited
live under `C:\Users\palaa\code\zerg-work\hexapi-w8\decomp\` (dispatcher + handler blocks),
`...\decomp2\` (method callees) and `...\decomp3\` (helpers). Opcode -> handler addresses are
taken from `ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded table at
0x180232560); each handler is a basic block of the single dispatcher, so the tables below name
both the block address and the implementation callee it invokes.

Notation: `FUN_x` = Ghidra auto-name at address x. `tinfo_t` = the 0x18-byte type record
(kind at +0, payload at +8, size at +0x10 - as established in F443/F479/F489). "observed" =
directly in the decompiled code; "inferred" = interpretation from surrounding evidence.
Confidence labels are per family.

Families chosen: **10, 13, 32, 36** - four complete families (13/13 methods, none pointing at
the epilogue 0x180232328). Two of them contain opcodes that F402 had already characterized
singly (0x82, 0x83, 0x88, 0x8e in family 10; 0xaa in family 13); the family-level tables
below extend those single-op notes to the whole interface. The other characterized opcode
sets are: 0x00-0x08, 0x0c, 0x80-0x83, 0x88, 0x8e, 0x93, 0x94, 0xa4, 0xaa, 0xcb, 0xcc,
0x26e-0x271, 0x273 (F402); families 18, 21, 24, 30, 35 (F443); 14, 16, 17, 19 (F479);
20, 22, 23, 25 (F483); 4, 26, 31, 45 (F486); 28, 33, 43, 44 (F489); 15, 29, 40, 46 (F492).

---

## Family 10 - ops 0x82..0x8e - value-range set (`valrng_t`)

Purpose (inferred, strong): a tagged set of integer values with set algebra, membership,
splitting and printing - the decompiler's value-range object used by constant/range
propagation. Header = 0x20 bytes `{u32 tag+flags at +0, u32 size-in-bytes at +4, three qword
payload words at +8/+0x10/+0x18}`; tag = `value & 0xf`. Tags observed with their payloads:
0 = empty, prints `none`; 1 = full, prints `all`; 2 = range set `{ptr at +8, count at +0x10}`,
elements 16-byte `{start, len}` sorted by `start+len` (the rangeset_t element of F443 family
18); 3/4 = single range with stride `{start at +8, end at +0x10, signed stride at +0x18}`
(4 = wrapped range); 5 = bitmask `{lo at +8, hi at +0x10}`; 6 = intersection and 7 = union of
a vector of sub-values (`{vector at +8, count at +0x10}`, elements 0x20 bytes, recursive);
8 = unknown, prints `unk`. The printer strings were read from `.rdata` (file-mapped):
`none` @0x1802d38d8, `all` @0x1802dd718, `==%I64X` / `[%I64X..%I64X]` / ` & ` / ` | ` /
` is in ` @0x1802e1948..0x1802e1a14. Sources: `dll_0x18022f24b_18022f24b.c`,
`dll_0x18022f259_18022f259.c`, `dll_0x18022f267_18022f267.c`,
`dll_0x18022f279_18022f279.c`, `dll_0x18022f28e_18022f28e.c`,
`dll_0x18022f2a0_18022f2a0.c`, `dll_0x18022f2b2_18022f2b2.c`,
`dll_0x18022f2c8_18022f2c8.c`, `dll_0x18022f2de_18022f2de.c`,
`dll_0x18022f2f4_18022f2f4.c`, `dll_0x18022f30a_18022f30a.c`,
`dll_0x18022f318_18022f318.c`, `dll_0x18022f32e_18022f32e.c`;
`decomp2\`: `dll_0x180207520_180207520.c`, `dll_0x180207740_180207740.c`,
`dll_0x180207210_180207210.c`, `dll_0x1802075d0_1802075d0.c`,
`dll_0x1802095d0_1802095d0.c`, `dll_0x1802091a0_1802091a0.c`,
`dll_0x1802090d0_1802090d0.c`, `dll_0x1802081a0_1802081a0.c`,
`dll_0x18020a6f0_18020a6f0.c`, `dll_0x1802082e0_1802082e0.c`,
`dll_0x180207d10_180207d10.c`, `dll_0x180208a00_180208a00.c`;
`decomp3\`: `dll_0x180209a50_180209a50.c`, `dll_0x18020a810_18020a810.c`,
`dll_0x1802087a0_1802087a0.c`, `dll_0x1802087e0_1802087e0.c`,
`dll_0x180207080_180207080.c`, `dll_0x180208770_180208770.c`
(dispatcher lines 1418-1461).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 130 | 0x82 | 0x18022f24b | qfree (thunk 0x18021f0a0) | destructor: frees the payload buffer (F402: "frees param_2") |
| 131 | 0x83 | 0x18022f259 | FUN_180207520 | `reset`: switch on tag - tag 2 frees the range buffer, tags 6/7 destroy the sub-value vector (FUN_180207080), sets tag 0; trap 0xca19 on an unknown tag |
| 132 | 0x84 | 0x18022f267 | FUN_180207740 | copy ctor: copies header, then deep-copies per tag (tag 2 copies the range set via FUN_1800026a0, tags 6/7 copy the 0x20-byte element vector recursively); trap 0xca1a |
| 133 | 0x85 | 0x18022f279 | FUN_180207210 | `operator=`: if different, destroy + copy, returns destination |
| 134 | 0x86 | 0x18022f28e | FUN_1802075d0 | 3-way compare: size field first, then tag, then payload - tag 2 delegates to the rangeset compare FUN_18020b000 (family 18 op 0xf3), tags 3/4/5 compare payload qwords, tags 6/7 compare elements recursively; trap 0xca1b |
| 135 | 0x87 | 0x18022f2a0 | FUN_1802095d0 | `set(value)`: reset, tag = 2, inserts the single-value range `{value, 1}` (FUN_18020a810), masked to the object size; trap 0xca84 if the value does not fit |
| 136 | 0x88 | 0x18022f2b2 | FUN_1802091a0 | bit-range update: `param_2` (0..9) selects a sub-operation on the tag-2 range set with bit index `param_3` - clear bit / set bit / adjust upward (ops 2,4) / adjust downward (ops 3,5) / next bit (6,7) / previous bit (8,9); traps 0xcaf4, 0xca20. (F402 had "object setter") |
| 137 | 0x89 | 0x18022f2c8 | FUN_1802090d0 | `split(n)`: splits the value at bit position n - low part stays, high part goes into a temporary that is destroyed; returns bool (FUN_180209a50) |
| 138 | 0x8a | 0x18022f2de | FUN_1802081a0 | `intersect` with `param_2` in place; returns 1 if changed; tag 8 = unknown, tag 0 = empty, tag 1 = full shortcuts; range case via FUN_1802087a0; traps 0xca86, 0xcaed, 0xcb0b, 0xcaee |
| 139 | 0x8b | 0x18022f2f4 | FUN_18020a6f0 | `union` with `param_2` in place (dual of 0x8a, range case via FUN_1802087e0); returns 1 if changed; traps 0xca87, 0xcb0a, 0xcaef |
| 140 | 0x8c | 0x18022f30a | FUN_1802082e0 | `invert`: tag 0 <-> 1; tag 2 builds the full range `{0, 2^(size*8)}` and subtracts the current set via FUN_18020bd50 (family 18 op 0xea); trap 0xca8a |
| 141 | 0x8d | 0x18022f318 | FUN_180207d10 | `contains(value)`: per tag - binary search in the range set, interval+stride congruence (`(v-start) % stride == 0`), bitmask test, ALL (tag 6) / ANY (tag 7) over elements; trap 0xca21 |
| 142 | 0x8e | 0x18022f32e | FUN_180208a00 | print into a qstring: `none`/`all`/`unk`, `[%I64X..%I64X]`, `==%I64X`, `<%I64X`, `!=0`, `>=%I64X`, bitmasks, and parenthesized ` & ` / ` | ` combinations with ` is in `. (F402 had "object method") |

API area: generic value-range container - set algebra (intersect/union/invert/subtract),
membership, bit-level split/update, comparison and printing. It is built on the rangeset_t
of family 18 and is consumed by the optimizer's range propagation.

---

## Family 13 - ops 0xa9..0xb5 - `tinfo_t` type interface

Purpose (inferred, strong): the type-record interface - build a tinfo from a string or from
an integer size, convert/apply it, print it as a C declaration, compare two types and answer
overlap/location queries. The tinfo record is 0x18 bytes `{u32 kind at +0, payload at +8,
u32 size at +0x10}`; kinds seen here: 0 = unknown/void, 1 = integer, 2 = struct/union
(member vector, elements 0x18 bytes with u16 member type at +0x10 and u16 bit offset at
+0x12), 3 = bitfield/register, 4 = bitfield with a ushort, 5 = pointer, 6 = array.
Sources: `dll_0x18022f5f8_18022f5f8.c`, `dll_0x18022f630_18022f630.c`,
`dll_0x18022f65d_18022f65d.c`, `dll_0x18022f688_18022f688.c`,
`dll_0x18022f6bc_18022f6bc.c`, `dll_0x18022f6d1_18022f6d1.c`,
`dll_0x18022f6e3_18022f6e3.c`, `dll_0x18022f6fd_18022f6fd.c`,
`dll_0x18022f724_18022f724.c`, `dll_0x18022f742_18022f742.c`,
`dll_0x18022f754_18022f754.c`, `dll_0x18022f765_18022f765.c`,
`dll_0x18022f776_18022f776.c`;
`decomp2\`: `dll_0x180224e80_180224e80.c`, `dll_0x180220a90_180220a90.c`,
`dll_0x18021c460_18021c460.c`, `dll_0x18024a460_18024a460.c`,
`dll_0x18010e7d0_18010e7d0.c`, `dll_0x18011c190_18011c190.c`,
`dll_0x18011d270_18011d270.c`, `dll_0x18011e1a0_18011e1a0.c`,
`dll_0x18011b260_18011b260.c`, `dll_0x18010e0e0_18010e0e0.c`,
`dll_0x18010e1b0_18010e1b0.c`, `dll_0x1801415d0_1801415d0.c`;
`decomp3\`: `dll_0x18011c530_18011c530.c`, `dll_0x18021b840_18021b840.c`
(dispatcher lines 1547-1597).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 169 | 0xa9 | 0x18022f5f8 | FUN_180220a90 | tinfo from string: if the string is empty or a content check (`(x&0xf)==0xe`) says it is not numeric, copies the default type at decompiler+0x60+0xe8; otherwise parses it as a decimal number (FUN_18004d7d0) into an integer type; trap 0xc9b0 on parse failure; the result is copied out via copy_tinfo_t and the temporary cleared |
| 170 | 0xaa | 0x18022f630 | FUN_18021c460 | tinfo for an integer of `param_2` bytes: queries the model's int size/type and builds kind 0x3d; trap 0xcda5 for size 0 (F402: "tinfo factory variant") |
| 171 | 0xab | 0x18022f65d | FUN_180241fd0 (thunk) | conversion helper `(decompiler, out, in, n)` - exact semantic not confirmed |
| 172 | 0xac | 0x18022f688 | FUN_18024a460 | apply a type at an address: rejects -1 and already-applied records (traps 0xc433, 0xc432), stores into the per-address map at decompiler+0x60+0x468 (FUN_180243790 or a new tree entry via FUN_18023b8b0/FUN_18023b800), then notifies the decompiler (FUN_1800b5220) |
| 173 | 0xad | 0x18022f6bc | FUN_18010e7d0 | print a type into the dstr ring buffer (10 slots of 0x18 at module_data+0x400+0x180) via the member-name printer, returns `const char *` |
| 174 | 0xae | 0x18022f6d1 | FUN_18011c190 | 3-way tinfo compare: kind, then payload - struct member vector recursively (member type + bit offset per element), register kinds 3/4, pointer kind 5, array kind 6; trap 0xc7a6 |
| 175 | 0xaf | 0x18022f6e3 | FUN_18011d270 | "does the type refer to an address in a range": integer kind 1 computes offset & mask and queries the rangeset at decompiler+0xe8 (FUN_18020b540); struct kind 2 iterates members with FUN_180141850; returns 1 if any part refers; trap 0xc754 |
| 176 | 0xb0 | 0x18022f6fd | FUN_18011e1a0 -> FUN_18011c530 | type-to-string printer (declaration form): kind 1 prints the value, kind 2 prints members as `, name:type` recursively, kinds 3/4 print the register, kind 5 prints `*` + pointee, kind 6 prints its element name; used for the type strings of ops 0xad/0xb3/0xb4 |
| 177 | 0xb1 | 0x18022f724 | FUN_18011b260 | type-range overlap of two typed items with bit ranges `(t1, sz1, t2, sz2)`: handles kinds 1..6, struct member vectors, and compares complex types as range sets via FUN_18020b5f0 (family 18 op 0xeb); traps 0xc5e3, 0xc5e4, 0xc960; returns bool |
| 178 | 0xb2 | 0x18022f742 | FUN_18021b840 | second tinfo compare - identical body to FUN_18011c190 but the size field (+0x10) is compared BEFORE the kind (sort-by-size variant) |
| 179 | 0xb3 | 0x18022f754 | FUN_18010e0e0 | print a type with its address into the ring buffer: member-name printer, then ` defea=%a`, where ea comes from tif+0x10 or the default model address; returns `const char *` |
| 180 | 0xb4 | 0x18022f765 | FUN_18010e1b0 | print a type through the lvar/field-name resolver FUN_180193500(decompiler_ctx+0x540, ...) into the ring buffer; returns `const char *` |
| 181 | 0xb5 | 0x18022f776 | FUN_1801415d0 | type predicate: requires flag 0x100 and kind not 2/4; compares the type offset field (+0x58) with the model byte at +0x82; kind 3 tests a bit, other kinds call model vtable +0xb0; returns bool (likely "fits in one byte/register") |

API area: type system - tinfo_t construction (string / size), application to an address,
three printers, two comparators, overlap and location predicates (connecting to the type
details of family 24 and the type editing of families 15/40/46).

---

## Family 32 - ops 0x1a0..0x1ac - decompiler service bank (address-slot mapping + mba helpers)

Purpose (inferred, medium): a heterogeneous bank rather than one class vtable. The strongest
theme is the **address-slot table** of the decompiler core: `+0x500` vector of registered
values, `+0x508` count, `+0x510` capacity and `+0x518` base address (ops 0x1a1/0x1a2/0x1a6/
0x1a7 and used by 0x1a8), which maps real addresses to compact 4-byte slots. The same family
also exposes a mba block accessor (0x1a0), mba sorted-map lookup (0x1a9), a microcode
address/range pass (0x1a8), a ctree rewrite driver (0x1ab) and lvar-slot bookkeeping (0x1ac).
Sources: `dll_0x180230ff5_180230ff5.c`, `dll_0x18023100a_18023100a.c`,
`dll_0x180231023_180231023.c`, `dll_0x18023103c_18023103c.c`,
`dll_0x18023104e_18023104e.c`, `dll_0x180231063_180231063.c`,
`dll_0x180231075_180231075.c`, `dll_0x18023108c_18023108c.c`,
`dll_0x1802310a2_1802310a2.c`, `dll_0x1802310cd_1802310cd.c`,
`dll_0x1802310e2_1802310e2.c`, `dll_0x180231100_180231100.c`,
`dll_0x180231142_180231142.c`;
`decomp2\`: `dll_0x1800af680_1800af680.c`, `dll_0x180218be0_180218be0.c`,
`dll_0x180220d00_180220d00.c`, `dll_0x1800221c0_1800221c0.c`,
`dll_0x180019b90_180019b90.c`, `dll_0x18001f9e0_18001f9e0.c`,
`dll_0x1800aeff0_1800aeff0.c`, `dll_0x1800b52a0_1800b52a0.c`,
`dll_0x18012cb20_18012cb20.c`, `dll_0x180125250_180125250.c`,
`dll_0x1801571a0_1801571a0.c`, `dll_0x1800e0d40_1800e0d40.c`,
`dll_0x180084b90_180084b90.c`;
`decomp3\`: `dll_0x1800ddfe0_1800ddfe0.c`, `dll_0x18021f090_18021f090.c`
(dispatcher lines 2415-2463).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 416 | 0x1a0 | 0x180230ff5 | FUN_1800af680 | mblock lookup by index: bounds-checks against the mba block count (+0x1d0) and version (+0x1b8), reads the u32 index array (+0x1c8) and returns `block_array(+0x1b0) + i*0x68`; trap 0xc50a |
| 417 | 0x1a1 | 0x18023100a | FUN_180218be0 | registers a value in the address-slot table (+0x500..+0x518; the real address range is allocated lazily by querying the kernel heap), appends it and returns `base + index*4`; trap 0xcca5 |
| 418 | 0x1a2 | 0x180231023 | FUN_180220d00 | maps a slot address back to the registered value (divides by 4 into the +0x500 vector, keeps the low 2 bits) |
| 419 | 0x1a3 | 0x18023103c | FUN_1800221c0 | swaps two 3-qword container objects (qvector/qstring-style swap with sentinel fixup) |
| 420 | 0x1a4 | 0x18023104e | FUN_180019b90 | creates a 0x568-byte object (ctor FUN_180217780) initialised with `{start, start+len}` through FUN_180018190; returns 0 on failure |
| 421 | 0x1a5 | 0x180231063 | FUN_18001f9e0 | sets a name on an object: builds a qstring from the C string (FUN_180020700), then FUN_1801eaf90(decompiler+0x558, ...) + func_0x1802bcba9(..., 0x41) |
| 422 | 0x1a6 | 0x180231075 | FUN_1800aeff0 | finds the address slot covering an ea in the +0x408 segment vector and aligns it; returns the slot index or -1; trap 0xc4f5 |
| 423 | 0x1a7 | 0x18023108c | FUN_1800b52a0 | adds `{start, size}` to the +0x408 rangeset; traps 0xc4f4 (outside the model's address range) and 0xc842 (range already present) |
| 424 | 0x1a8 | 0x1802310a2 | FUN_18012cb20 | per-block address/range assignment pass over the mba: walks the block at `index` (block array +0x210, count +0x40), stamps instruction ea fields from the slot table, updates lvar ranges (+0x540), records the block index in the per-ea cache (+0x330/+0x338), runs the block visitor FUN_1800a0e30 (family 28 op 0x16e) and sends events 0x14/0x15 through FUN_180227fe0; trap 0xcdef |
| 425 | 0x1a9 | 0x1802310cd | FUN_180125250 | binary search in the mba's sorted 16-byte-entry vector (+0x428/+0x430); returns the entry whose key is the greatest <= `param_2`, or 0 |
| 426 | 0x1aa | 0x1802310e2 | FUN_1801571a0 | sets a named attribute on an entry: reads the name at entry+0x20, looks it up (FUN_180156a60), updates the flag word at +0x18 (`& ~0x24 | param_4`), calls FUN_1801558d0; returns 1 if applied |
| 427 | 0x1ab | 0x180231100 | FUN_1800e0d40 -> FUN_1800ddfe0 | runs a ctree transformation driver with the visitor table 0x1802db710 over 8 arguments; returns bool |
| 428 | 0x1ac | 0x180231142 | FUN_180084b90 | lvar/register slot accessor: FUN_1800b8420(ctx+0x28), table at +0x38 with 0x20-byte entries indexed by 2n, bitmask at +0x30, FUN_1800834a0 applies a flag; returns the entry address |

API area: mixed - decompiler address-slot mapping (the `+0x500` table shared with the mba
walk), mba block/map access, one microcode address pass, a ctree rewrite driver and
lvar-slot bookkeeping. It is documented as a bank, like family 33 in F489.

---

## Family 36 - ops 0x1d4..0x1e0 - ctree expression utilities

Purpose (inferred, strong): helper operations over the decompiler's expression tree
(`citem_t`/`cexpr_t`, op field at +8, tinfo at +0x30, children at +0x18/+0x20/+0x28,
two auxiliary 0x20-byte items at +0x40/+0x48): type recalculation, structural equality,
containment, bit-offset/width computation, constant extraction, printing and cloning.
It sits directly on top of family 35: ops 0x1d9/0x1dd run the family-35 recursive visitor
`FUN_180186c60`, and 0x1e0 calls the family-35 deep copy `FUN_180187250`. The opcode space
0..0x54 is the ctree op space already established in F443. Sources:
`dll_0x180231436_180231436.c`, `dll_0x180231458_180231458.c`,
`dll_0x18023146e_18023146e.c`, `dll_0x180231490_180231490.c`,
`dll_0x1802314a6_1802314a6.c`, `dll_0x1802314bc_1802314bc.c`,
`dll_0x1802314d6_1802314d6.c`, `dll_0x1802314fc_1802314fc.c`,
`dll_0x18023150a_18023150a.c`, `dll_0x180231520_180231520.c`,
`dll_0x180231532_180231532.c`, `dll_0x180231579_180231579.c`,
`dll_0x18023158a_18023158a.c`;
`decomp2\`: `dll_0x180183850_180183850.c`, `dll_0x180190000_180190000.c`,
`dll_0x18017afb0_18017afb0.c`, `dll_0x180189ac0_180189ac0.c`,
`dll_0x18018b590_18018b590.c`, `dll_0x1801a8700_1801a8700.c`,
`dll_0x1801a9490_1801a9490.c`, `dll_0x1801a9c60_1801a9c60.c`,
`dll_0x1801841f0_1801841f0.c`, `dll_0x18018b160_18018b160.c`,
`dll_0x180074e70_180074e70.c`, `dll_0x18010dbc0_18010dbc0.c`,
`dll_0x180187620_180187620.c`;
`decomp3\`: `dll_0x18018d890_18018d890.c`, `dll_0x18018eba0_18018eba0.c`
(dispatcher lines 2591-2640).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 468 | 0x1d4 | 0x180231436 | FUN_180183850 | resolves the owning cfunc (or module data) via FUN_18018d890 and delegates `{item, out, a, b}` to FUN_1801836f0 (call-argument/type formatting helper) |
| 469 | 0x1d5 | 0x180231458 | FUN_180190000 | runs the expression walker FUN_18018eba0 with visitor table 0x1802dfd40 over the item into an output buffer |
| 470 | 0x1d6 | 0x18023146e | FUN_18017afb0 | recalculates the type of a subtree bottom-up: recurses per op (call 0x39 iterates the 0x50-byte argument entries; ops 1..0x3c and 0x43 recurse left; 0x2d right; 0x10 third), computes the type with FUN_18017b0e0(model, item, child types) and stores it at +0x30 |
| 471 | 0x1d7 | 0x180231490 | FUN_180189ac0 | structural equality of two citems: recurses through casts 0x30, constants 0x3d, call argument vectors 0x39 (0x50-byte entries), handles commutative ops 0x19/0x1d, consults the op-class table 0x1802df19b |
| 472 | 0x1d8 | 0x1802314a6 | FUN_18018b590 | "is child of": checks the direct children of an item per op plus special layouts (call args 0x39, aux pointers 0x48..0x54, nested vectors 0x53); trap 0xc38a |
| 473 | 0x1d9 | 0x1802314bc | FUN_1801a8700 | applies the visitor 0x1802dff78 through the family-35 walker FUN_180186c60 and returns whether it matched |
| 474 | 0x1da | 0x1802314d6 | FUN_1801a9490 | bit-offset/width of an item inside its parent expression: recurses per op (member 0x3d, arithmetic pair, cast 0x30, ...), writes the packed `{offset, size}` to the output |
| 475 | 0x1db | 0x1802314fc | FUN_1801a9c60 | bit width of an expression, recursively: max for 0x13, min for 0x15, member/cast/call handling, constant magnitude from FUN_180074e70 |
| 476 | 0x1dc | 0x18023150a | FUN_1801841f0 | operand-position test: for unary/binary ops 2..0xf returns whether `param_2` is the left child (+0x18), true for 0x34..0x38, special case 0x39 |
| 477 | 0x1dd | 0x180231520 | FUN_18018b160 | applies the visitor 0x1802deb70 through FUN_180186c60 and returns bool |
| 478 | 0x1de | 0x180231532 | FUN_180074e70 (+ inline) | number validation: if the item is a constant (op 0x3d) extracts the sign/size-masked value and, when it is within the model's address space, takes a debug-check path (thunk 0x1802bcd8f = is_mapped) |
| 479 | 0x1df | 0x180231579 | FUN_18010dbc0 | prints an item into the dstr ring buffer (via op 0x1d5's printer) and returns `const char *` |
| 480 | 0x1e0 | 0x18023158a | FUN_180187620 | clone: destroys the destination's aux items (+0x40/+0x48), deep-copies the item with the family-35 copy ctor FUN_180187250, then clones both aux 0x20-byte items (op 0x46) via FUN_180187730 |

API area: ctree expression utilities - the type calculator, structural comparator,
containment and operand-position queries, bit layout, constant extraction, the visitor
wrappers and the clone/print helpers used by the pseudocode front-end.

---

## Cross-family observations

- Family 10 is layered on family 18 (F443): it compares tag-2 payloads with the rangeset
  compare (0x86 -> FUN_18020b000 = op 0xf3), subtracts for `invert` (0x8c ->
  FUN_18020bd50 = op 0xea) and inserts single ranges through FUN_18020a810. It is the
  `valrng_t`-style value range that wraps a rangeset plus bitmask/interval/composite
  alternatives - the decompiler's range-propagation value.
- Family 36 is layered on family 35 (F443): ops 0x1d9/0x1dd call the recursive visitor
  FUN_180186c60 (family 35 op 0x1c7) and op 0x1e0 calls the deep copy FUN_180187250
  (family 35 op 0x1d0).
- Family 32 op 0x1a8 calls FUN_1800a0e30, the block instruction visitor documented as
  family 28 op 0x16e in F489, and both families 32/36 use the decompiler-object getter
  FUN_180224e80 (module data +0x70, F392).
- The `tinfo_t` interface (family 13) prints through the same dstr ring buffer
  (module_data+0x400+0x180, 10 slots of 0x18) used by family 10's printer and by families
  18/24/30 in F443 - the decompiler's shared "return const char *" formatting helper.
- Trap codes seen in these four families: 0xca19, 0xca1a, 0xca1b, 0xca20, 0xca21, 0xca84,
  0xca86, 0xca87, 0xca8a, 0xcaed, 0xcaee, 0xcaef, 0xcb0a, 0xcb0b (family 10); 0xc7a6,
  0xc9b0, 0xc433, 0xc432, 0xc754, 0xc5e3, 0xc5e4, 0xc960, 0xcda5 (family 13); 0xc4f4,
  0xc4f5, 0xc50a, 0xc842, 0xcdef, 0xcca5 (family 32); 0xc38a, 0xc397, 0xc5c5 (family 36).

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w8\decomp\dll_0x18022da10_18022da10.c` - dispatcher (625 cases)
- 104 handler-block `.c` files in `decomp\` (8 candidate families decompiled; families 10, 13, 32, 36 documented)
- 52 method callees in `decomp2\`, 12 second-level helpers in `decomp3\`
- `C:\Users\palaa\code\zerg-work\hexapi-w8\project` - private Ghidra project
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler addresses above)
