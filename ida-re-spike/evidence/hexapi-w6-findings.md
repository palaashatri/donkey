# hexapi-w6 findings - four more hexdsp opcode families characterized

Worker: hexapi-w6 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w6\project`
(analyzeHeadless.bat, JAVA_HOME = jdk-25.0.5.103-hotspot, GHIDRA_MAXMEM = 8G), ONE import of
hexx64.dll with `-noanalysis`, then a `-process` run with full auto-analysis (123 s) and
`DecompileSelected.java` in three passes: the dispatcher `FUN_18022da10`, the 58 distinct method
callees of the four families, and 28 second-level helpers. All decompiled `.c` files cited live
under `C:\Users\palaa\code\zerg-work\hexapi-w6\decomp\` (method callees) and `...\decomp2\`
(second-level helpers). Opcode -> handler addresses are taken from
`ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded table at 0x180232560); each
handler is a basic block of the single dispatcher, so the tables below name both the block
address and the implementation callee it invokes.

Notation: `FUN_x` = Ghidra auto-name at address x. `mop_t` = the 16-byte tagged operand node
(tag at +0, type/oprops at +1, size at +4, union payload at +8; layout from F443/F483).
`minsn_t` = the 0x50-byte instruction record (opcode at +0, iprops at +4, ea at +0x18,
l/r/d mop_t at +0x20/+0x30/+0x40). "observed" = directly in the decompiled code; "inferred" =
interpretation from surrounding evidence. Confidence labels are per family.

Families chosen: **28, 33, 43, 44** - four complete families (13/13 methods, none pointing at the
epilogue 0x180232328) whose opcodes are disjoint from everything already characterized: 0x00-0x08,
0x0c, 0x80-0x83, 0x88, 0x8e, 0x93, 0x94, 0xa4, 0xaa, 0xcb, 0xcc, 0x26e-0x271, 0x273 (F402);
families 18, 21, 24, 30, 35 (F443); 14, 16, 17, 19 (F479); 20, 22, 23, 25 (F483); 4, 26, 31, 45
(F486). These four bring the characterized families to 21 of 48.

---

## Family 28 - ops 0x16c..0x178 - mblock_t (basic block) API: instruction-list editing, block visitors, optimization/DCE drivers, sub-mop extraction

Purpose (inferred, strong): methods over a **basic block (`mblock_t`)**. The object's fields are
used consistently across all 13 methods and match F486 family 31's block fields: instruction list
head at +0x30 and tail at +0x38 (doubly linked through +8/+0x10), block flags at +0x18, block
type/aux ints at +0x48/+0x4c, a back-pointer to the owning mba at +0x1e0 (the mba's target model is
`*(+0x1e0)+0x70`, its optimizer-callback vector is at +0x428/+0x430), a pointer to an owner flag
word at +0x40, and a per-block visit stack at +0x1e8/+0x1f0/+0x1f8. The decisive cross-check:
`FUN_1800a14c0` (family 31 op 0x19c, documented as `for_all_minsn` over mba) walks
mba+0x208 blocks, takes each block's +0x30 list and pushes nodes on **that block's**
+0x1e8 stack with the same INTERR 0xcd23 invariant - i.e. the +0x1e8 stack belongs to the block,
exactly as here. `FUN_18003fee0` is also the insert routine that F486's block duplicator calls.
Sources: `dll_0x18003fee0_18003fee0.c`, `dll_0x180043650_180043650.c`,
`dll_0x1800a0e30_1800a0e30.c`, `dll_0x1800a1070_1800a1070.c`, `dll_0x1800a1610_1800a1610.c`,
`dll_0x1800c5cc0_1800c5cc0.c`, `dll_0x1800417d0_1800417d0.c`, `dll_0x180033c90_180033c90.c`,
`dll_0x180041b50_180041b50.c`, `dll_0x180095e10_180095e10.c`, `dll_0x180095200_180095200.c`,
`dll_0x180098790_180098790.c`, `dll_0x180098370_180098370.c`, `dll_0x180014500_180014500.c`,
`dll_0x1800273f0_1800273f0.c` (dispatcher lines 2283-2327).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 364 | 0x16c | 0x1802309e0 | FUN_18003fee0 | insert a minsn into the block's instruction list: traps 0xca62 (block type 6) / 0xcd60 (type 1); sets `ins+0x10 = where`; with where==0 prepends (inherit ea from the old head when `ins+0x18 == -1`) and updates head, otherwise links after `where`; fixes the tail and the neighbour's back pointer; returns `ins` |
| 365 | 0x16d | 0x1802309f9 | FUN_180043650 | remove a minsn from the list (null-safe): unlinks it, updates head/tail, recomputes block flag bit 8 from the new tail's byte +4 bit 0x40, sets flag 0x40 when the removed opcode != 0x37 (m_goto), clears the node's link/operand fields and returns the removed node's successor |
| 366 | 0x16e | 0x180230a0e | FUN_1800a0e30 | for_all_insns variant A: walks the block instruction list, pushes each on +0x1e8, stores it in visitor+0x18, calls FUN_1800a0f70 (invokes the visitor's vtable +8 on the minsn, then recurses into l/r/d mops through FUN_1800a1230); returns the first non-zero result; INTERR 0xcd23 on stack mismatch |
| 367 | 0x16f | 0x180230a20 | FUN_1800a1070 | for_all_insns variant B: identical driver but the visitor is FUN_1800a11a0, which recurses into l/r/d without the per-minsn vtable call |
| 368 | 0x170 | 0x180230a32 | FUN_1800a1610 | for_all_ops over a mop chain (next at +8): for each mop recurses into l/r/d with FUN_1800a1230 using the block visit stack, builds the mop's {ea,size} descriptor via FUN_180098370 and tests it against two query ranges (qstring-like at param_2 and param_2+0x10), sets the hit flag at result+0x18, stops at the first visitor hit; returns 0 when the chain (param_3) reaches param_4 |
| 369 | 0x171 | 0x180230a55 | FUN_1800c5cc0 | iterate the minsn optimizer to a fixpoint: repeats `FUN_1800c5e60` (optimizable predicate) + `FUN_1800c7330` (the minsn optimizer, with the mba target model) on one instruction; when a replacement mop comes back it walks it with FUN_1800a0f70 and counts hits; when flags bit 4 and FUN_180034990 agree it also runs the mba's optimizer-callback vector (+0x428/+0x430, vtable +8 each); returns the accumulated count |
| 370 | 0x172 | 0x180230a6b | FUN_1800417d0 -> FUN_18003b480 | optimize the whole block: driver loop of local dead elimination (0x173) plus FUN_1800e2f00 until no change; runs the tail simplification 0x174, refreshes owner flags, and frees the temporary range tree |
| 371 | 0x173 | 0x180230a79 | FUN_180033c90 | local dead elimination pass: if the block has no instructions (or a flags case) it sets block flag 0x200 and returns 0; otherwise it saves/rebuilds the block's lvar-type range tables (+0x78, +0xa0, +0xf0, +0x128 and their argloc companions), optimizes every instruction with FUN_1800c5cc0(...,6), deletes dead ones with FUN_180043510, re-propagates ranges, and logs `local dead elimination result, total dead: %d`; returns the dead count |
| 372 | 0x174 | 0x180230a8c | FUN_180041b50 | remove instructions made dead by control flow: switches on the tail opcode - jump group 0x2a..0x34 compares the destination mop against the mba block array, 0x35 calls FUN_1800417e0, 0x37 (m_goto) drops the block when the target is the fall-through block and marks owner flag 0x400; re-runs FUN_1800c5e60 and FUN_1800438a0; returns the number of changes |
| 373 | 0x175 | 0x180230a9a | FUN_180095e10 | extract a bit range from a mop into a destination mop: consults mba model vtable +0x38, switches on the source tag (1 register, 4 mop_d, 5 stack, 6 global, 8 call, 9 lvar, 0xe pair, 0xf argloc view), clamps the packed {offset,length} bit range to the mop size, emits through FUN_180033800 or FUN_180095080 (address+size) and recurses for mop_d/pair; INTERR 0xc7ba on a non-argloc tag 0xf |
| 374 | 0x176 | 0x180230abe | FUN_180095200 | whole-mop variant of 0x175 (no bit range): consults model vtable +0x40, handles tags 1/4/5/6/8/9/0xa/0xe/0xf, resolves call/struct member spans through the mba, uses FUN_1800958e0 for lvar payloads and recurses into mop_d/pair; INTERR 0xc7ba on a bad tag 0xf |
| 375 | 0x177 | 0x180230ad8 | FUN_180098790, FUN_1800273f0, FUN_180014500 | describe a mop at an offset (variant A): fills a 5-qword descriptor {ea/size/argloc...} for the mop tag - constants, pairs 0x13/0x14, function/helper mops 0x38/0x39/0x3b/0x3c - and recurses into l/r/d with FUN_1800a1230; dispatcher copies the descriptor to the caller (FUN_1800273f0) and frees the temporary (FUN_180014500) |
| 376 | 0x178 | 0x180230b12 | FUN_180098370, FUN_1800273f0, FUN_180014500 | describe a mop at an offset (variant B, type-aware): first fills the l/r sub-descriptors (FUN_180095d90), then switches on the instruction opcode 0..0x3e; for 0x38/0x39 it resolves the callee tinfo (print through FUN_1800b5ec0), handles 0x3b/0x3c/0x3d/0x3e specially and falls back to FUN_180095200; same copy/free tail as 0x177 |

API area: `mblock_t` (microcode basic block) services used by the optimizer and by mop-query code:
instruction list insert/remove (the exact routines used by block duplication in F486), block-wide
minsn/mop visitors with an explicit visit stack, the block optimize/DCE driver trio
(0x171-0x174), and two levels of "extract/describe the sub-mop covering a bit range" used for
operand propagation and ctree/ea queries. Traps: 0xca62, 0xcd60, 0xcd23, 0xcdef, 0xc7ba.

---

## Family 33 - ops 0x1ad..0x1b9 - hexx64 service API: config application, version, pseudocode-view management, internal-error reporting, minsn builders

Purpose (inferred, medium-strong): a mixed "service" bank rather than a single class vtable.
Half of it is decompiler front-end/UI plumbing reached through `module_data`
(`get_module_data(DAT_18034b6f4)`): applying cfg options (0x1b2), returning the product version
(0x1b3), opening/activating pseudocode views (0x1b4-0x1b6), exporting pseudocode text (0x1b7) and
the "send the database to the server" internal-error path (0x1b8/0x1b9); the other half is
microcode object machinery: a slot pool (0x1ad), an instruction iterator (0x1ae), a context
destructor (0x1af) and two minsn_t builders (0x1b0/0x1b1).
Sources: `dll_0x180084a30_180084a30.c`, `dll_0x18012ec70_18012ec70.c`,
`dll_0x18012a470_18012a470.c`, `dll_0x18012a8d0_18012a8d0.c`, `dll_0x18012aa00_18012aa00.c`,
`dll_0x180227f60_180227f60.c`, `dll_0x180228360_180228360.c`, `dll_0x18025d470_18025d470.c`,
`dll_0x180254c50_180254c50.c`, `dll_0x18025a750_18025a750.c`, `dll_0x180238070_180238070.c`,
`dll_0x18021c950_18021c950.c`, `dll_0x180224e80_180224e80.c`, `dll_0x18024df00_18024df00.c`
(dispatcher lines 2522-2572). Second level: `dll_0x18022a830_18022a830.c`,
`dll_0x18025d590_18025d590.c`, `dll_0x1802380c0_1802380c0.c`, `dll_0x180042850_180042850.c`,
`dll_0x1800408e0_1800408e0.c`, `dll_0x180258a50_180258a50.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 429 | 0x1ad | 0x180231157 | FUN_180084a30 | lazily construct and hand out slot `index` of a two-level slot pool: pool+0x28 storage reset via FUN_1800b8420, used-slot bitmask at +0x30 (bit `2*index+1`), live count +0x34, 0x40-byte slots at +0x58; returns 0 if the slot is already occupied, else initializes it (FUN_180082ec0 with flags 2/0x102 and 0x80 for index>=1) and clears the bit |
| 430 | 0x1ae | 0x18023116c | FUN_18012ec70 | instruction iterator that steps to the previous instruction, joining "tail" instructions: uses the mba at +0, current ea +8, next ea +0x10, ea-to-node table +0x18/+0x20 and last size +0x1a; checks not-tail flags (get_flags_ex), finds prev_not_tail, validates it through the ea table (FUN_180221ee0), decodes current and previous insns (decode_insn) and advances the cursor; returns 0 or a negative error (-2, -0x1e, -0x1f, -0x20, -0x22); INTERR 0xcc15 on an inconsistent not-tail state |
| 431 | 0x1af | 0x18023117e | FUN_18012a470 | destructor/reset of the 0x330-byte iterator context: clears +0x328, frees the +0x330 record (FUN_180128de0 + qfree) and sets +0x338 = -1 |
| 432 | 0x1b0 | 0x18023118c | FUN_18012a8d0 | build a minsn_t from an opcode and up to six operands: allocates 0x50 bytes, initializes with the context ea (FUN_18021f110), calls FUN_180042850 (the opcode constructor: validates the opcode, fills l/r/d mops and flags, many INTERRs on bad operand combinations), inserts it with FUN_1800408e0(mba, insn) and returns the stored pointer; -1 opcode index sets iprops 0x10 |
| 433 | 0x1b1 | 0x1802311c3 | FUN_18012aa00 | build a minsn_t from an opcode plus three mop operands: allocates 0x50, initializes, copies the mops into l/r/d (FUN_180098330), runs the optimizer FUN_1800c5cc0(mba, insn, 6); inserts and returns it when the optimizer made no progress or the opcode survived, otherwise destroys it and returns 0 |
| 434 | 0x1b2 | 0x1802311e9 | FUN_180227f60 -> FUN_18022a830 | apply decompiler configuration: read_config2 of `LOCTYPE_BGCOLOR`, validates `PSEUDOCODE_DOCKPOS` against {1,2,4,8,0x10,0x30,0x40,0x60,0x80} (falls back to 4 = DP_RIGHT with a message), clamps `MAX_FUNC_ARGS` to 0x100, and mirrors config flag 0x100 into context flag +0x25c bit 0x100000; returns bool |
| 435 | 0x1b3 | 0x1802311fb | FUN_180228360 | returns the decompiler build version string `9.3.0.260213` (the tail of `HEXRAYS_VERSION9.3.0.260213`) |
| 436 | 0x1b4 | 0x180231208 | FUN_18025d470 -> FUN_18025d590 | find or open the pseudocode view for an ea: resolves the function, locks its ranges, decompiles on demand (FUN_1800b2730), creates/attaches a view via the module's view vector, activates it through callui 0x95 and sets dock position from config; returns the view or an item |
| 437 | 0x1b5 | 0x18023121d | FUN_180254c50 | activate the pseudocode view owning a given citem/cfunc pointer: scans the view vector at module_data+0x3f0 for +8 or +0x10 equal to the argument and calls `callui(0x3a, view+0x10, 9)`; returns 1 if found, else 0 |
| 438 | 0x1b6 | 0x18023122f | FUN_18025a750 | same scan as 0x1b5 but returns the matching view object (0 when none) |
| 439 | 0x1b7 | 0x180231240 | FUN_180238070 -> FUN_1802380c0 | export/print the pseudocode of a function: the engine hooks event listener class 3 when the "wait" flag is set, waits for completion, optionally saves the database, opens the output file through an encoding helper, generates text (FUN_180236460, returning -1 on encode failure) and refreshes the ctree (`FUN_1800b1140`); returns success |
| 440 | 0x1b8 | 0x18022f39e | FUN_18021c950, FUN_180014760, FUN_180002980 | format an error message: `FUN_18021c950` maps code `1-err` into the 0x25-entry message table at 0x1802e3010 (e.g. "no error", "switch to new block", ...) into a qstring; the dispatcher moves it to the caller's output and clears the temporary; INTERR 0xc50b when the code is outside the table |
| 441 | 0x1b9 | 0x18023125a | FUN_180224e80, FUN_18024df00 | report an internal error to the vendor: takes the global context (module data +0x70) and runs the upload path - prints the INTERNAL ERROR banner, formats the error text (0x1b8), compresses and saves the IDB, stores version/error info in netnode `$ vd interr` (supvals 0-2), then uploads the database with `upload_idb` after printing its size |

API area: hexx64 front-end services. The module-data object is the 0xee0-byte decompiler core of
F392 (config fields +0x25c/+0x290/+0x2d4/+0x588, view vector +0x3f0, context +0x70). The view
methods are the UI side of the decompiler, and 0x1b9 is the crash-report uploader (netnode
`$ vd interr`). The builder methods produce and optimize minsn_t records against an mba.
Traps: 0xcc15 (0x1ae), 0xc50b (0x1b8), plus 0xc365-0xc36b (opcode constructor), 0xc820
(FUN_1800408e0 insert), 0xc9de/0xca58 (decompile driver).

---

## Family 43 - ops 0x22f..0x23b - ctree/view state object: ctor/dtor, type-name and struct-member builders, cfunc dirty marking, decompile driver wrappers

Purpose (inferred, strong): methods of the 0xe0-byte ctree/view state object built by 0x238.
Observed layout (from the constructor FUN_180186200 and the destructor FUN_180188320): mba at +8,
an embedded tree root at mba+0x1c8, a 0x1c8-byte visitor substructure, a name/project table at
+0x80 (0x20-byte entries, count +0x88, cursor +0x98), a byte of state at +0x6c, and the owning
global context at +0xd8 (taken from mba+0x558); the object registers itself in context+0x548 and
increments context+0x380. Most methods are wrappers that dispatch into the mba/ctree of this view.
Sources: `dll_0x18018ac70_18018ac70.c`, `dll_0x18018ae80_18018ae80.c`,
`dll_0x18025ebd0_18025ebd0.c`, `dll_0x18018a6c0_18018a6c0.c`, `dll_0x180257590_180257590.c`,
`dll_0x180188320_180188320.c`, `dll_0x1800b1140_1800b1140.c`, `dll_0x180224e80_180224e80.c`,
`dll_0x1800b1fd0_1800b1fd0.c`, `dll_0x1800b5cf0_1800b5cf0.c`, `dll_0x1801897e0_1801897e0.c`,
`dll_0x180014bb0_180014bb0.c`, `dll_0x1800b8480_1800b8480.c`, `dll_0x1800b0a90_1800b0a90.c`,
`dll_0x1800b7a40_1800b7a40.c` (dispatcher lines 2980-3057). Second level:
`dll_0x180186c60_180186c60.c`, `dll_0x180186200_180186200.c`, `dll_0x1800b2730_1800b2730.c`,
`dll_0x18025acf0_18025acf0.c`, `dll_0x1800b0b20_1800b0b20.c`, `dll_0x1800b4350_1800b4350.c`,
`dll_0x18026f1f0_18026f1f0.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 559 | 0x22f | 0x180231d37 | FUN_18018ac70 | one-line accessor: runs a global init (`FUN_180252460`) and returns view+0x78 |
| 560 | 0x230 | 0x180231d48 | FUN_18018ae80 | lazily builds the view's tree: when byte +0x6c bit 2 is clear calls FUN_18018ab30(view,0) (walks mba+0x1c8 with the ctree visitor, rebuilds +0x80), then returns view+0x80 |
| 561 | 0x231 | 0x180231d59 | FUN_18025ebd0 | rebuild the tree (FUN_18018ab30) and notify every other view of the same owning context (`FUN_180261330(*(view+0xd8), view)`) |
| 562 | 0x232 | 0x180231d75 | FUN_18018a6c0 | build the struct/union member list for a citem: resolves the item's mop (FUN_180259bc0), reads its tinfo, walks nested members, and appends 0x90-byte records {bit offset, size, tinfo, name} to a caller vector; handles bitfields, stuffed members and the "no name" case; returns bool |
| 563 | 0x233 | 0x180231d8f | FUN_180257590 | name-table lookup over view+0x80 (0x20-byte entries, count +0x88, start index +0x98): compares the tagged text with FUN_180261610 and returns 1 plus the entry index/offset of the first match |
| 564 | 0x234 | 0x180231ddc | FUN_180188320 | destructor of the view: frees the mba copies/subobjects at +8, +0x40, +0x48, +0x58, +0x60, +0x70, +0x78, clears owner+0x548 and decrements owner+0x380 |
| 565 | 0x235 | 0x180231dea | FUN_180224e80, FUN_1800b1140 | if the mba's +0x588 has bit 1 set, clear it and refresh the UI (`callui(0x18, 10, 0)`) |
| 566 | 0x236 | 0x180231dfc | FUN_180224e80, FUN_1800b1fd0 | decompile one function and store the refcounted result: FUN_1800b1fd0 wraps FUN_1800b2730 (the decompile driver) with mode 9, then the dispatcher bumps/decrements the result reference and releases it when it drops to 0 (FUN_180014bb0) |
| 567 | 0x237 | 0x180231e6e | FUN_180224e80, FUN_1800b5cf0 | full decompile call with all parameters (flags, ranges, optional out-slots): dispatches into FUN_1800b2730, INTERR 0xca13 if the driver returns an unexpected descriptor; when an item index is requested returns the resolved item |
| 568 | 0x238 | 0x180231ea8 | FUN_1801897e0, FUN_180014bb0 | construct the view: for a given mba allocate 0xe0 bytes and FUN_180186200 (mba at +8, tree at mba+0x1c8, visitor setup, context registration, collapse-state restore from netnode); the dispatcher then drops the temporary reference |
| 569 | 0x239 | 0x180231eed | FUN_180224e80, FUN_1800b8480 | `mark_cfunc_dirty(ea)`: finds ea in the ctree ea map, deletes the cached microcode/pseudocode netnode blobs (keys 0x61/0x46/0x41), updates the entry, and refreshes; prints an error and returns 0 for BADADDR |
| 570 | 0x23a | 0x180231f13 | FUN_180224e80, FUN_1800b0a90 | reset the global ctree state: FUN_1802724c0(mba), free the ea map, clear the current cfunc/item pointers (`FUN_18025acf0(mba,-1,0)`) |
| 571 | 0x23b | 0x180231f25 | FUN_180224e80, FUN_1800b7a40 | predicate: true when the ctree rooted at mba+0x318 has any entries (FUN_1800b4650 != 0) |

API area: the ctree/view state object used by the pseudocode UI and by plugin callbacks -
construction/destruction, tree rebuild/notification, name and struct-member helpers, cfunc
invalidation, decompile-driver wrappers and ctree reset/query. Cross-links: the object's owner
context is the same global context used by family 44 and by F486 family 45's UI object
(notification sink FUN_180227fe0); the driver FUN_1800b2730 is the main decompile function
("Decompiling...", restores pseudocode from the idb, runs the mba passes). Traps: 0xca13, 0xca58,
0xc9de; deeper: 0xc391 (ctree visitor default), 0xd6d/0xd6e (RB-tree erase).

---

## Family 44 - ops 0x23c..0x248 - ctree item/location (cursor) API and pseudocode-text mapping

Purpose (inferred, strong): the "current item / cursor" interface of the pseudocode view. The
methods operate on a location record (item at +8, owner view at +0x20, cached positions/indices at
+0x2c/+0x30/+0x34, parsed fields at +0x38/+0x50/+0x58/+0x68, text buffer at +0x78) and the mba it
belongs to (mba+0x540/+0x548 hold the current item pair, mba+0xa0/+0xa8 the citem pointer array,
mba+0x1b0 the lvar array). They map a text position to a citem, read/write the current item, compute
its ea, refresh/notify the views, and register/unregister callbacks.
Sources: `dll_0x18018d7e0_18018d7e0.c`, `dll_0x18021be30_18021be30.c`,
`dll_0x180002980_180002980.c`, `dll_0x180014760_180014760.c`, `dll_0x180229950_180229950.c`,
`dll_0x18022acc0_18022acc0.c`, `dll_0x1802604f0_1802604f0.c`, `dll_0x18025ec00_18025ec00.c`,
`dll_0x18025eb70_18025eb70.c`, `dll_0x180261d60_180261d60.c`, `dll_0x180259cb0_180259cb0.c`,
`dll_0x18026f870_18026f870.c`, `dll_0x180254b00_180254b00.c`, `dll_0x18025eb10_18025eb10.c`,
`dll_0x180258970_180258970.c` (dispatcher lines 3058-3107). Second level:
`dll_0x180259050_180259050.c`, `dll_0x180261610_180261610.c`, `dll_0x180257bb0_180257bb0.c`,
`dll_0x180261330_180261330.c`, `dll_0x18018ab30_18018ab30.c`, `dll_0x180257ac0_180257ac0.c`,
`dll_0x1802548c0_1802548c0.c`, `dll_0x1800ae3e0_1800ae3e0.c`, `dll_0x180267b70_180267b70.c`,
`dll_0x180227fe0_180227fe0.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 572 | 0x23c | 0x180231f42 | FUN_18018d7e0 | citem-opcode name: indexes a 0x55-entry string table and returns the empty string for unknown opcodes |
| 573 | 0x23d | 0x180231f53 | FUN_18021be30, FUN_180014760, FUN_180002980 | synthesize a C identifier from a tinfo: unwrap pointer/array layers, special-case struct/union/enum/const prefixes, print the type (print_tinfo), replace non-alnum with `_`, lowercase, strip leading underscores, append the member offset suffix; dispatcher moves the result out and clears the temporary |
| 574 | 0x23e | 0x180231f87 | FUN_180229950 | register a (callback, argument) pair in the global list at module_data+0x78 (0x18-byte entries {next, a, b}); returns 1 when newly added, 0 when already present |
| 575 | 0x23f | 0x180231f9d | FUN_18022acc0 | unregister pairs from the same list: removes entries whose first key matches (all of them when the second key is 0), frees the nodes and returns the number removed |
| 576 | 0x240 | 0x180231faf | FUN_1802604f0 | set/clear "locked" bit 8 in the owner mba flags (`*(item+0x20)+0x6c`); when clearing and the item is not dirty, refreshes it (FUN_18025e910(item,0)); returns 1 when it acted |
| 577 | 0x241 | 0x180231fc6 | FUN_18025ec00 | toggle helper: FUN_18025e910(item, byte ^ 1) |
| 578 | 0x242 | 0x180231fd9 | FUN_18025eb70 | refresh one item in all views: rebuild owner tree (FUN_18018ab30), notify views (FUN_180261330), then FUN_180257ac0 (notify 0x6d/0x66, free cached text, mark dirty) and FUN_180258970(item,0) |
| 579 | 0x243 | 0x180231fec | FUN_180261d60 | assign a new citem to the location: clears fields +0x38/+0x50/+0x68 and flag bit 1, releases the old item, stores and refcounts the new one, caches it in mba+0x540/+0x548, formats the 0x20-byte hint text, calls `callui(0x72, ...)`, notifies 0x65 and refreshes the view |
| 580 | 0x244 | 0x18023201e | FUN_180259cb0 | resolve the meaningful sub-item of the current citem: requires +0x50 == 1; opcode 0x30 (cast) must wrap 0x3d; returns the payload of 0x3d, `payload+0x40` of 0x4d, else 0 |
| 581 | 0x245 | 0x18023202f | FUN_18026f870 | return the ea of the current citem: opcode 0x49 returns its ea field; opcode 0x51 resolves a `goto` label (callui 0x46 text + tag_advance) and returns the referenced ea; else -1 |
| 582 | 0x246 | 0x18023203d | FUN_180254b00 | release the location: if it holds a cfunc and is active, `callui(0x43)`; then FUN_1802548c0 (if merge state allows, `callui(0x44)`), drop the item reference, clear +0x10..+0x20 and flag bit 1, clear mba+0x540/+0x548 |
| 583 | 0x247 | 0x18023204b | FUN_18025eb10 | refresh the item's position from the UI: `callui(0x38)` returns the current position record, stores +0x2c and returns 1 on success |
| 584 | 0x248 | 0x180232061 | FUN_180258970 | full item refresh: reset +0x38/+0x50/+0x68, `callui(0x38)` for the position, `callui(0x46)` for the text, then FUN_180259050 parses the tagged text (address tags `\x01(addr)`, keywords, braces) and fills the fields; returns the parse result |

API area: ctree item/location handling for the pseudocode view - the cursor record, its text ->
item mapping (FUN_180259050 / FUN_180257bb0 parse the tagged pseudocode text against the citem
array at mba+0xa0), view refresh/notification (FUN_180227fe0 codes 0x65/0x66/0x6d), and the global
citem callback registry. Traps: 0xc772, 0xc774, 0xc775, 0xc511-0xc517 in the text parser.

---

## Cross-family observations

- Family 28 is the block-level counterpart of F486's family 31 (mba_t): the same
  `+0x30` instruction list and `+0x1e8/+0x1f0/+0x1f8` visit stack appear in both, but family 31's
  `for_all_minsn` iterates mba+0x208 blocks and family 28's methods are the per-block operations.
  The `+0x1e0` back-pointer resolves the owning mba (target model at mba+0x70, optimizer callbacks
  at mba+0x428/+0x430), and `+0x4c` is the block type field that F486's block duplicator copies.
- Families 43 and 44 are two slices of the ctree/pseudocode-view layer: family 43 is the
  long-lived 0xe0-byte view state (ctor 0x238, dtor 0x234, tree rebuild, type/name helpers,
  decompile wrappers), family 44 is the transient item/location cursor (text <-> citem mapping,
  refresh, callbacks). They share the global context (`FUN_180224e80` = module data +0x70), the
  notification hub `FUN_180227fe0`, and the mba item cache at +0x540/+0x548.
- Family 33 is the front-end service bank around the same module data: config, version, view
  activation, text export, crash uploader, plus low-level minsn builders. `FUN_180224e80`
  (global context) and the qstring helpers `FUN_180014760`/`FUN_180002980` are reused by families
  33 and 44.
- Shared second-level callees tie the four families together: FUN_1800a1230 (mop recursive
  visitor, family 22 m11 of F483) is used by family 28's visitors; FUN_1800c7330 (the minsn
  optimizer) by families 28 and 33; FUN_1800b2730 (the decompile driver) by family 43; the
  RB-tree node erase FUN_1800b4350 (INTERR 0xd6d/0xd6e) by family 43's ea map.
- Traps observed across the four families: 0xca62, 0xcd60, 0xcd23, 0xcdef, 0xc7ba, 0xcc15,
  0xc50b, 0xc820, 0xc365-0xc36b, 0xca13, 0xca58, 0xc9de, 0xc391, 0xd6d, 0xd6e, 0xc772,
  0xc774, 0xc775, 0xc511-0xc517.

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w6\decomp\dll_0x18022da10_18022da10.c` - dispatcher
  (625 methods; case blocks for all four families)
- 58 method-callee `.c` files in `...\decomp\` and 28 second-level helpers in `...\decomp2\`
- `C:\Users\palaa\code\zerg-work\hexapi-w6\project` - private Ghidra project `hexapi-w6`
- `C:\Users\palaa\code\zerg-work\hexapi-w6\logs` - import, analysis, callee and callee2 logs
- `C:\Users\palaa\code\zerg-work\hexapi-w6\families.json` / `callees.txt` - parsed opcode ->
  callee sets and the decompiled address list
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler
  addresses above)
