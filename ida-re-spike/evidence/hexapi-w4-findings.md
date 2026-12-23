# hexapi-w4 findings - four more hexdsp opcode families characterized

Worker: hexapi-w4 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w4\project`
(analyzeHeadless.bat, JAVA_HOME = jdk-25.0.5.103-hotspot, 8 GB heap), ONE import of hexx64.dll
with `-noanalysis`, then a `-process` run with full auto-analysis (126 s) and
`DecompileSelected.java` in three passes: the dispatcher `FUN_18022da10`, the 49 distinct callees
of the four families, and 7 second-level helpers. All decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexapi-w4\decomp\`. Opcode -> handler addresses are taken from
`ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded table at 0x180232560).

Notation: `FUN_x` = Ghidra auto-name at address x; `mop_t` fields are quoted as
`{t at +0, oprops at +1, u16 at +2, valnum/size at +4, union at +8}` (16 bytes).
"observed" = directly in the listing / decompiled code; "inferred" = interpretation from the
surrounding evidence. The dispatcher is one huge switch on `param_1` (the opcode); the handler
addresses in the map are basic blocks of `FUN_18022da10`, so every handler resolves to the
dispatcher itself and the tables below name the impl callee each block invokes.

Families chosen: **20, 22, 23, 25** - four complete families (all 13 methods present, no
epilogue entries) whose opcodes are disjoint from the opcodes characterized in F402
(0x00-0x08, 0x0c, 0x80-0x83, 0x88, 0x8e, 0x93, 0x94, 0xa4, 0xaa, 0xcb, 0xcc, 0x26e-0x271,
0x273), in F443 (families 18, 21, 24, 30, 35) and in F479 (families 14, 16, 17, 19).

Key identification (carried through families 22/23/25): the tagged node these families operate on
is the decompiler's **mop_t** (microcode operand). Proof: the tag switch in the printer
`FUN_180111bc0` covers tags 0..0xf, prints a register for tag 1, a `#0x...` constant for tag 2,
a quoted string for tag 3, a nested instruction for tag 4, a stack variable for tag 5, a global
name for tag 6, a block for tag 7, a call for tag 8, an lvar for tag 9, a pair for tag 0xe, a
location/argloc view for tag 0xf, and its default case prints the literal `"ILLEGAL_MOP"`
(`dll_180111bc0_180111bc0.c`). The 0x50-byte record handled by family 25 is the matching
**minsn_t**: `FUN_180111280` prints it from `{opcode uint at 0, iprops uint at +4, ea at +0x18,
l/r/d mop_t at +0x20/+0x30/+0x40}` using an opcode-name table of 0x49 entries and the iprops
flag names (inverted_jx, ignlowsrc, dontprop, combined, unpaired, farcall, popecx, extstx,
tailcall, assert, multimov, not_combinable, was_noret_icall, mbarrier, unmerged, splitN).

---

## Family 20 - ops 0x104..0x110 - mba-level helpers: graph/partition machine, record comparators, lvar and stack-var access, floating-constant print

Purpose (inferred, medium): a mixed group of helpers whose first argument is a
`decompiler/mba` object. 0x104-0x10a are one coherent set: a node container with a virtual
source (`vtable +0x30` count, `+0x40` alive predicate, `+0x48`/`+0x50` selectors, `+0x98`
next-index), a per-node 16-byte bitvector matrix, an adjacency-list pair at object +0x30/+0x48,
a "holes" (free-index) vector at +0x78..+0x90, and a live count at +0x38/+0x90. That shape is a
graph/partition used for merging equivalent nodes (colouring/coalescing). 0x10c and 0x10e then
read the mba's lvar vector and stack-variable table; 0x10f-0x110 format floating constants.
Sources: `dll_18000bb20_18000bb20.c`, `dll_18000c2b0_18000c2b0.c`,
`dll_18000c0e0_18000c0e0.c`, `dll_1800057d0_1800057d0.c`, `dll_1800077a0_1800077a0.c`,
`dll_180005750_180005750.c`, `dll_18000c000_18000c000.c`, `dll_18021b860_18021b860.c`,
`dll_18021b980_18021b980.c`, `dll_180124df0_180124df0.c`, `dll_1800a8cd0_1800a8cd0.c`,
`dll_18010dec0_18010dec0.c` (dispatcher lines 1880-1929).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 260 | 0x104 | 0x18022ff38 | FUN_18000bb20 | equivalence/partition pass over the abstract node source: builds one bitvector per node, clears each node's own bit, eliminates transitively reachable bits, then writes for every node its representative (first remaining bit) or -1 into the output int vector; mode byte selects the vtable selector (+0x48 vs +0x50); traps 0xc4f0 if a node maps to 0 in the strict mode |
| 261 | 0x105 | 0x18022ff53 | FUN_18000c2b0 | counts the entries produced by visitor FUN_180008f70 over the vtable source and returns the count (0 when empty) |
| 262 | 0x106 | 0x18022ff65 | FUN_18000c0e0 | same but with the second visitor FUN_180008a10; returns its count field |
| 263 | 0x107 | 0x18022ff77 | FUN_1800057d0 | next index >= n for which the alive predicate (`vtable +0x40`) is true, bounded by the count (`+0x30`) |
| 264 | 0x108 | 0x180230c2e | FUN_1800077a0 | rebuilds the hole vector when the item count shrinks/grows: appends removed indices or rescans the predicate; updates the total at +0x90; traps 0xc5db (vector/count mismatch) and 0xc5dc (total <= n) |
| 265 | 0x109 | 0x180230c40 | FUN_180005750 | index mapping: for a removed index returns the k-th surviving index from the hole vector (or the count when out of range); traps 0xc5dd if the mapped index exceeds the count |
| 266 | 0x10a | 0x180230c52 | FUN_18000c000 | removes an edge from the two adjacency lists at object +0x30 and +0x48 (0x18-byte vector entries); returns OR of the two removal results |
| 267 | 0x10b | 0x18022ff89 | FUN_18021b860 | comparator of two 0x18-byte records: int field at +0x10 first, then qword at +8; returns -1/0/1 |
| 268 | 0x10c | 0x18022ff9b | inline | lvar lookup: traps 0xc83a when index >= `*(mba+0x1b8)`; returns `*(mba+0x1b0) + index*0x68` (lvar_t) |
| 269 | 0x10d | 0x18022ffc3 | FUN_18021b980 | comparator of the same records by the qword at +8 only |
| 270 | 0x10e | 0x18022ffd5 | FUN_180124df0 | stack-variable lookup: for index < 0 returns -1; else indexes the mba's 0x28-byte table at +0x540 (via FUN_180126700) and fills the caller record through FUN_180124e70 with `*(mba+0x558)` |
| 271 | 0x10f | 0x18022fffa | FUN_1800a8cd0 | formats a floating constant into a qstring sink: size class selects config chars from `get_ph()+0x81/0x82/0x83` and a realtoasc width (0x80/0x400/0x4000); handles NAN/INFINITY/-INFINITY; strips leading spaces; emits colour markers via FUN_180015810(1/0x11/2); traps 0xc7a3 on an unknown fp kind |
| 272 | 0x110 | 0x18023000c | FUN_18010dec0 | dstr wrapper: runs 0x10f into the rotating 10-slot temp buffer and returns the C string (empty sentinel DAT_1802d3755) |

API area: microcode-function (mba) utilities - node-set/partition bookkeeping (likely
lvar coalescing or graph colouring), lvar/stack-var accessors, and floating constant printing.
Traps: 0xc4f0, 0xc5db, 0xc5dc, 0xc5dd, 0xc83a, 0xc7a3.

---

## Family 22 - ops 0x11e..0x12a - mop_t constructors, predicates, comparison and recursive walk

Purpose (inferred, strong): a 13-method slice of the mop_t API, continuing F443's family 21
(copy/assign/swap/dtor/lvar ctor of the same 16-byte tagged node). Sources:
`dll_1800a5690_1800a5690.c`, `dll_1800a5370_1800a5370.c`, `dll_1800a2a90_1800a2a90.c`,
`dll_1800a5e50_1800a5e50.c`, `dll_1800a2640_1800a2640.c`, `dll_180203c20_180203c20.c`,
`dll_1800a4770_1800a4770.c`, `dll_18009d870_18009d870.c`, `dll_1800a4980_1800a4980.c`,
`dll_1800a1230_1800a1230.c`, `dll_1800a1460_1800a1460.c`, `dll_18009de20_18009de20.c`
(dispatcher lines 1980-2044).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 286 | 0x11e | 0x18023019f | inline (FUN_180224e80) | makes a segment-address mop: tag 6, payload = param_3 masked to `model->+0x54 << 3` bits (all ones when >= 0x40) |
| 287 | 0x11f | 0x1802301e5 | FUN_18009de20 + inline | clears the destination (mop dtor), then the same tag-6 construction as 0x11e |
| 288 | 0x120 | 0x180230236 | FUN_1800a5690 | makes tag 0xe (mop_p pair): allocates 0x20 bytes = two mop_t, each tag 1 (register) with size param_4 at +4 and register ids param_2/param_3 at +8 |
| 289 | 0x121 | 0x180230250 | FUN_1800a5370 | clears the destination, then makes tag 0xb/3 (string mop) with a `qstrdup` copy of the C string |
| 290 | 0x122 | 0x180230262 | FUN_1800a2a90 | size-validity predicate: true for size <= 7, else asks the target model's vtable `+0xd0` |
| 291 | 0x123 | 0x18023027e | FUN_1800a5e50 | recursive containment predicate ("does this mop cover the given address?"): stack mop (5) checks its range via FUN_18020b540, call mop (8) tests a field at +0xe0, lvar mop (9) builds its range and uses rangeset includes, pair (0xe) ORs the two sub-mops, lvar-like (0xf) asks for_all_arglocs; traps 0xc46c on an unknown tag |
| 292 | 0x124 | 0x180230290 | FUN_1800a2640 | recursive structural predicate against the target model: register mop (1) compares its size field with the model, constant (2) tests a payload qword, instruction mop (4) dispatches on the minsn opcode and recurses into the l/r/d mops (ops 0x13/0x14/0x15 = binary/ternary, 0x11/0x17 call helpers) |
| 293 | 0x125 | 0x1802302ad | FUN_180203c20 | offset predicate: for a constant mop compares the model's result at offset param_2 with the mop's own value; for a minsn mop with struct/union members compares member offsets |
| 294 | 0x126 | 0x1802302c3 | FUN_1800a4770 | locates the byte/bit at offset param_3 inside the mop: copies it, splits off `param_3` bytes with FUN_1800ab7c0, then normalizes special kinds through FUN_18011d350; returns 1 when the split-off piece is a zero constant |
| 295 | 0x127 | 0x1802302e7 | FUN_18009d870 | thin wrapper: FUN_18009d8b0(mop, model, param_3, param_4) |
| 296 | 0x128 | 0x180230301 | FUN_1800a4980 | full recursive mop comparator (tag, size, then per-tag compare: register, constant, string, minsn, call, lvar, pair, lvar-like via argloc compare FUN_18011c190, tinfo details via FUN_180220650, range via FUN_18021b860, nested vectors via FUN_18009aa10, tag 0xd via ecmp); traps 0xc46a on an unknown tag |
| 297 | 0x129 | 0x180230313 | FUN_1800a1230 | recursive verifier/walker against a visitor object (vtable slot +8): handles minsn mops, call mops (arg vector of 0x50 entries at +0x18, secondary vector of 0x10 at +0x30, tinfo at +0x48), pointer/array mops with a tinfo, and pairs; traps 0xcd52 and 0xcd55 when a node changes kind mid-walk |
| 298 | 0x12a | 0x18023032e | FUN_1800a1460 | for an lvar-like mop (tag 0xf) iterates its arglocs with the callback object PTR_FUN_1802daad8 and param_2; traps 0xc7ba for any other tag |

API area: mop_t (microcode operand) construction and queries. Tags confirmed here belong to the
mop_t kind set (1 register, 2 constant, 5 stack, 6 global address, 8 call, 9 lvar, 0xb string,
0xe pair, 0xf lvar-like/argloc view), identical to F443 family 21.

---

## Family 23 - ops 0x12b..0x137 - mop_t size/shape manipulation, ea extraction, optimization, printing, register ctor

Purpose (inferred, strong): the mutating side of the mop_t API. The methods resize/truncate a
mop to a byte offset (walking struct/union members, arrays, function arguments), extract the
address a mop refers to, print it, run one microcode optimization step, and build a register
mop. Sources: `dll_1800a2ac0_1800a2ac0.c`, `dll_18021e3d0_18021e3d0.c`,
`dll_1800a5420_1800a5420.c`, `dll_1800a53a0_1800a53a0.c`, `dll_1800a4e50_1800a4e50.c`,
`dll_1800a57a0_1800a57a0.c`, `dll_1800ab7c0_1800ab7c0.c`, `dll_180099c10_180099c10.c`,
`dll_1800cf210_1800cf210.c`, `dll_180096820_180096820.c`, `dll_180110710_180110710.c`,
`dll_18010e270_18010e270.c`, `dll_1802223b0_1802223b0.c`, `dll_1800c7330_1800c7330.c`,
`dll_1800a29d0_1800a29d0.c`, `dll_1800a4650_1800a4650.c`, `dll_180111280_180111280.c`,
`dll_180111bc0_180111bc0.c` (dispatcher lines 2045-2103).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 299 | 0x12b | 0x180230340 | FUN_1800a2ac0 | normalizes a mop to a constant-like form: descends through struct/union when the size is > 8; for tag 2 (constant) returns 1 and optionally the value via FUN_180224080; any other tag returns 0 |
| 300 | 0x12c | 0x18023035b | FUN_18021e3d0 | extracts the address of a mop: tag 5 returns its payload qword; lvar-like (0xf) walks the argloc's scattered entries and returns the first consistent ea; traps 0xc9da when the argloc has zero entries |
| 301 | 0x12d | 0x180230371 | FUN_1800a5420 | "set size to n": checks the mop supports the new size, special-cases array mops, else normalizes (FUN_1800a29d0) and either truncates (0x12f) or shifts (0x131) |
| 302 | 0x12e | 0x180230398 | FUN_1800a53a0 | same operation as 0x12d but the normalize test comes first (used when the caller already has a plain mop) |
| 303 | 0x12f | 0x1802303bf | FUN_1800a4e50 | core resize routine: per-tag handling (0/1/2/4/5/6/9/0xe/0xf); minsn mops recurse into l/r/d and resize the member type; function-type mops walk the 0x50-byte member vector and the 0x10-byte argument vector, fixing up the member offset at +0x44 |
| 304 | 0x130 | 0x1802303e6 | FUN_1800a57a0 | if n < current size and n != 0, shifts by (size - n) via 0x131; otherwise returns 0 |
| 305 | 0x131 | 0x18023040d | FUN_1800ab7c0 | shift/truncate a mop to n bytes: register mop shifts its mask; pointer mop shifts the pointee; struct/union mop advances the member; global (5) adds n to its address; segment mop validates the address through segtype/getinf/get_item_end and masks it; lvar mop uses FUN_18009e940; enum/array/argloc mops handled through their ops |
| 306 | 0x132 | 0x180230431 | FUN_180099c10 | top-level "adjust the mop to offset n with flags param_4" (0x80/0x100 control validation): dispatches per tag, validates that the addressable part exists, recurses through minsn mops, traps 0xc839 (inconsistent offset), 0xcd96 (oversize pointer), 0xc472/0xc473 (invalid offsets) |
| 307 | 0x133 | 0x18023045c | FUN_1800cf210 | if the mop is an instruction mop, runs the visitor FUN_1800a0f70 over its minsn with the callback record PTR_FUN_1802db228 {ctx, param_3, param_4, param_5}; returns true when the visitor reports 0 |
| 308 | 0x134 | 0x180230490 | FUN_180096820 | microcode optimization step: builds a temporary minsn_t (0x50 bytes) with opcode param_3 from the given operands, swaps it into the mop, runs FUN_1800c7330 (the minsn optimizer, 0x1344-line switch over all mcode opcodes 0..0x3e), and on a positive result copies the optimized instruction back; the long tail destructs every mop payload kind (2,3/0xb,4,5,8,9,0xa,0xc,0xd,0xe,0xf) |
| 309 | 0x135 | 0x1802304bf | FUN_180110710 | prints a mop: resolves the ea for its offset from the mba table (`module_data+0x540`, FUN_1802240f0), prints a location name (FUN_18010d8a0), appends the bit-offset suffix (`+0`/`+1`/`+2` rendered as chars 0x29/0x2a/0x2b), a space, then the full mop renderer FUN_180111bc0 |
| 310 | 0x136 | 0x1802304d5 | FUN_18010e270 | dstr wrapper around 0x135 (param 6), then `tag_remove` on the buffer when longer than one char |
| 311 | 0x137 | 0x1802304e6 | FUN_1802223b0 | makes a register mop: tag 1, size at +4 = param_3, register id at +8 = param_2, and copies a tinfo into the mop's type field at +0x18 |

API area: mop_t mutators/printers - resizing a mop to an offset inside a composite location,
address extraction, the one-instruction optimizer bridge (mop -> minsn -> optimize -> mop),
and the register constructor. This ties the mop_t families to the minsn optimizer.

---

## Family 25 - ops 0x145..0x151 - minsn_t value semantics and a tree-map container used by the microcode

Purpose (inferred, strong): methods over two objects. 0x14d/0x14e/0x14f/0x150 are minsn_t
helpers: init `{opcode 0, iprops 0, next 0, ea}`, copy of l/r/d + ea + opcode/iprops, init via
the optimizer plus `iprops |= 0x800`, and field-wise swap. 0x145-0x14c and 0x151 are a
tree-based map container (0x18-byte nodes, elements holding a mop-like record at +0x20 and a
rangeset at +0x18): lookup, in-order print, visitor with filters, refcount, and dstr.
Sources: `dll_18010dc60_18010dc60.c`, `dll_18007ef60_18007ef60.c`, `dll_18007ef80_18007ef80.c`,
`dll_1800849d0_1800849d0.c`, `dll_180085ba0_180085ba0.c`, `dll_18010db40_18010db40.c`,
`dll_1800847c0_1800847c0.c`, `dll_180085f50_180085f50.c`, `dll_18021f110_18021f110.c`,
`dll_18009ac10_18009ac10.c`, `dll_1800ab0f0_1800ab0f0.c`, `dll_1800abb40_1800abb40.c`,
`dll_180111970_180111970.c`, `dll_180085cd0_180085cd0.c`, `dll_180219180_180219180.c`
(dispatcher lines 2148-2189).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 325 | 0x145 | 0x180230619 | FUN_18010dc60 | dstr of FUN_180085cd0: prints a microcode record - a mop at +0x20 (stack var through the mba table, or register), a `{...}` int vector at +0, and the flag letters at +0x30 (0x8='F', 0x4='O', 0x10='P', 0x20='T'); traps 0xcab4 for a non-mop/non-register field |
| 326 | 0x146 | 0x18023062a | FUN_18007ef60 | collapse the argloc at +0x18 against a rangeset taken from the mba (`*(mba+0x520)`), via FUN_180219180 |
| 327 | 0x147 | 0x180230640 | FUN_18007ef80 | same with the rangeset from the target model (`*(*(obj+0x60)+0x580)`) |
| 328 | 0x148 | 0x180230660 | FUN_1800849d0 | map lookup (FUN_1800841f0); returns the element at node+0x18, or 0 when the lookup returns the map's end sentinel |
| 329 | 0x149 | 0x180230675 | FUN_180085ba0 | in-order traversal of the map's red-black tree appending each element (via print FUN_180085cd0) space-separated into a qstring |
| 330 | 0x14a | 0x180230687 | FUN_18010db40 | dstr of 0x149 |
| 331 | 0x14b | 0x180230698 | FUN_1800847c0 | visitor over the map's elements: iterates the 0x18-byte tree entries (forward or backward per flags), applies filters - entry non-null, kind check through the model vtable `+0x108`, member offset field +0x44 == -1 or != -1 - and calls the visitor's vtable `+8`; returns the visitor's nonzero result |
| 332 | 0x14c | 0x1802306bf | FUN_180085f50 | decrements the reference count at +0x18; traps 0xc3f2 when it was already <= 0 |
| 333 | 0x14d | 0x1802306cd | FUN_18021f110 | initializes a minsn_t: qwords at +0, +8, +0x10 = 0 and +0x18 = param_3 (ea); opcode/iprops zeroed |
| 334 | 0x14e | 0x1802306df | FUN_18009ac10 | copies a minsn_t: the three mop_t at +0x20/+0x30/+0x40 (deep mop copy), ea at +0x18, opcode at +0 and iprops at +4 |
| 335 | 0x14f | 0x1802306f1 | FUN_1800ab0f0 | initializes a minsn_t by running the optimizer FUN_1800c7330 on it, then sets `iprops |= 0x800` |
| 336 | 0x150 | 0x18023070a | FUN_1800abb40 | swaps two minsn_t field by field: the three mops at +0x20/+0x30/+0x40, ea at +0x18, opcode and iprops |
| 337 | 0x151 | 0x18023071c | FUN_180111970 | prints a mop-like record: "(null)" for a null pointer, else a context {module_data, +0x540 table, 0} and FUN_180111280 (the full renderer: 0x49 opcode names, iprops flags, three sub-mops, ea, split level, tinfo-register annotation) |

API area: microcode instruction (minsn_t) value semantics plus the map container that the
microcode keeps per block/address (lookup, ordered print, filtered visitor, refcount).

---

## Cross-family observations

- Families 21 (F443), 22 and 23 are one mop_t API split across three 13-slot groups:
  21 = value semantics + lvar ctor, 22 = constructors/predicates/compare/walk, 23 = resize/
  shift/print/optimize/register ctor. F443's "tagged variant container" is therefore mop_t,
  and its tag 0xf lvar record is the mop_l payload (lvar_t: argloc +0, ea +0x10, qstring
  +0x18, tinfo +0x30).
- Family 25's 0x50-byte record is minsn_t; FUN_1800c7330 (dispatched from 0x134 and called by
  0x14f) is its optimizer - a 1,344-line switch over the mcode opcode space that performs
  constant folding, simplification and operand propagation.
- FUN_180111bc0 is the canonical mop printer and FUN_180111280 the canonical minsn printer;
  both are reached from my families (0x135, 0x151) and both print through the same dstr ring
  buffer pattern (module_data+0x400+0x180, 10 entries of 0x18 bytes) seen in F443/F479.
- Family 20's first cluster is the odd one out: a graph/partition machine over a virtual node
  source with adjacency lists and free-index bookkeeping, sharing its {int,qword} record
  comparators with the mba lvar/stack-var accessors in the same family.
- Traps seen across the four families: 0xc3f2 (refcount), 0xc46a/0xc46c (mop tag),
  0xc472/0xc473/0xc4f0/0xc5db/0xc5dc/0xc5dd/0xc7a3/0xc7ba/0xc839/0xc83a/0xc9da/0xcd52/0xcd55/0xcd96.

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w4\decomp\dll_0x18022da10_18022da10.c` - dispatcher (3,264 lines, 602 case labels, 625 methods)
- 49 family callee `.c` files plus 7 second-level helpers in the same directory
  (`dll_1800c7330`, `dll_180085cd0`, `dll_180219180`, `dll_180111280`, `dll_180111bc0`,
  `dll_1800a29d0`, `dll_1800a4650`)
- `C:\Users\palaa\code\zerg-work\hexapi-w4\project` - private Ghidra project `hexapi-w4`
- `C:\Users\palaa\code\zerg-work\hexapi-w4\logs` - import, analysis, callee and callee2 logs
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler addresses above)
