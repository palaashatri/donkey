# hexapi-w5 findings - four more hexdsp opcode families characterized

Worker: hexapi-w5 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w5\project`
(analyzeHeadless.bat, JAVA_HOME = jdk-25.0.5.103-hotspot, 8 GB heap, ONE import of hexx64.dll with
`-noanalysis`, then a `-process` run with full auto-analysis, 123 s) and `DecompileSelected.java` in
two passes: the dispatcher `FUN_18022da10` plus the 50 distinct method callees of the four families,
then 4 second-level helpers (`FUN_1800058e0`, `FUN_180262ee0`, `FUN_180260680`, `FUN_18025f9e0`).
All decompiled `.c` files cited live under `C:\Users\palaa\code\zerg-work\hexapi-w5\decomp\`
(second-level helpers under `...\decomp2\`). Opcode -> handler addresses are taken from
`ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded table at 0x180232560).

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the listing /
decompiled code; "inferred" = interpretation from the surrounding evidence. All 13 handlers of a
family are basic blocks of the single dispatcher `FUN_18022da10`, so the tables below name the impl
callee each block invokes (verified against the raw switch for the first opcode of every family:
`case 0x34`, `case 0x152`, `case 0x193`, `case 0x249`).

Families chosen: **4, 26, 31, 45** - four complete families (all 13 methods present; none of their
opcodes points at the epilogue 0x180232328) whose opcodes are disjoint from every opcode already
characterized: 0x00-0x08, 0x0c, 0x80-0x83, 0x88, 0x8e, 0x93, 0x94, 0xa4, 0xaa, 0xcb, 0xcc,
0x26e-0x271, 0x273 (F402); families 18, 21, 24, 30, 35 (F443); 14, 16, 17, 19 (F479); 20, 22, 23, 25
(F483). Thirteen of the 48 families were characterized before this file; these four bring it to 17.

---

## Family 4 - ops 0x34..0x40 - one instantiation of an STL-style red-black-tree associative container (std::map/set shape)

Purpose (inferred, strong): a 13-method vtable of a node-based ordered container. The node layout is
read directly from the insert path (0x3b): a node is `{flags/parent at +0, left at +8, right at +0x10,
value at +0x18}`, the container header is `{root at +0, size at +8}`, the low bit of the first qword is
the red/black colour (bit 2 marks the leaf/end sentinel) and the parent pointer is stored masked
(`& ~3`). 0x3a is `find` (walks the tree with the 3-way key comparator FUN_180188fa0), 0x3b is
`insert` (lower_bound + node link FUN_1801d9540 + rebalance FUN_18000dd40), 0x3c is
`erase(iterator)` (successor first, then FUN_1800b40a0 with rotations FUN_180045ed0 and rebalance
FUN_18003c4f0), 0x34 is `begin()` (root->leftmost, header when empty). The same 13 method slots are
shared with families 0-8 (identical targets for m1/m2/m3/m4/m12 in the opcode map), so this bank is
most likely the same container template instantiated for different value types (inferred).
Sources: `dll_0x180187e00_180187e00.c`, `dll_0x18024dda0_18024dda0.c`,
`dll_0x180014850_180014850.c`, `dll_0x1800b86c0_1800b86c0.c`, `dll_0x180188fa0_180188fa0.c`,
`dll_0x18001cec0_18001cec0.c`, `dll_0x1801d9540_1801d9540.c`, `dll_0x1800b40a0_1800b40a0.c`,
`dll_0x18000a5d0_18000a5d0.c`, `dll_0x180016be0_180016be0.c`, `dll_0x1800093f0_1800093f0.c`,
`dll_0x180002760_180002760.c` (dispatcher lines 553-694).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 52 | 0x34 | 0x18022e282 | FUN_180187e00 | `begin()`: returns `header` when the tree is empty (root 0 or size 0), else the leftmost node (root->left chain via +8); writes the iterator through param_2 |
| 53 | 0x35 | 0x18022daa6 | FUN_18024dda0 | unimplemented slot: raises INTERR with the given code (message `"%a: INTERR %d\n"`, builds an exception and throws) |
| 54 | 0x36 | 0x18022e2aa | FUN_180014850 | iterator increment (in-order successor): if the node is a sentinel or has a right child descend right then leftmost; otherwise climb while the node is its parent's right child |
| 55 | 0x37 | 0x18022e2b8 | FUN_1800b86c0 | iterator navigation helper: leftmost/rightmost descent guarded by the leaf sentinel; debug builds trap through `under_debugger` + `swi(3)` (Ghidra shows interr 0xd6e) |
| 56 | 0x38 | 0x18022db3a | FUN_1800b86c0 | same dispatcher body as 0x37 (second iterator direction); both blocks end in the same shared label |
| 57 | 0x39 | 0x18022db4a | inline | value accessor: returns `*param_2 + 0x28` (pointer to the mapped value inside the node for this instantiation) |
| 58 | 0x3a | 0x18022e327 | FUN_180188fa0 (inline walk) | `find(key)`: tree walk comparing the query key with `node+0x18` through the 3-way comparator; returns the matching node or the end iterator |
| 59 | 0x3b | 0x18022e3a8 | FUN_180188fa0, FUN_18001cec0, FUN_1801d9540 | `insert(value)`: lower_bound with the comparator, allocates a node (FUN_18001cec0: qalloc + zero six qwords, throws bad_alloc), links it (colour/parent/children fixup) and rebalances; returns pair(iterator, inserted) |
| 60 | 0x3c | 0x18022e4d4 | FUN_180014850, FUN_1800b40a0 | `erase(iterator)`: advances the iterator, then the full RB-erase (rotations FUN_180045ed0, rebalance FUN_18003c4f0, qfree, size-1, header reset when empty) |
| 61 | 0x3d | 0x18022e507 | FUN_18000a5d0 | `clear()`: destroys all elements recursively (FUN_18000a680) and resets the header to a single black sentinel node |
| 62 | 0x3e | 0x18022dce1 | FUN_180016be0 | second `clear()` instantiation: same shape but recursive destroy FUN_1800170a0 (different element type) |
| 63 | 0x3f | 0x18022e51e | FUN_1800093f0 | container destructor: clears (FUN_18000a680 path) then `qfree(header)` |
| 64 | 0x40 | 0x18022e542 | qalloc + FUN_180002760 | allocates 0x10 bytes (two-qword result object, e.g. pair<iterator,bool>); throws std::bad_alloc via _CxxThrowException on failure |

API area: STL-style ordered container (red-black tree). Key comparator for this instantiation:
FUN_180188fa0 - a 3-way compare over a 16-byte key `{qword at +0, int at +8}`, returning 1 when the
second key is smaller, 0 equal, -1 greater; the same comparator is method 4 of family 20 (op 459).
Traps: INTERR via m1; debug-only `swi(3)` paths (interr 0xd6d/0xd6e) in the tree walkers.

---

## Family 26 - ops 0x152..0x15e - minsn_t (microcode instruction) API slice: printing, ctor/dtor, mop visiting, structural compare, call-return analysis

Purpose (inferred, strong): methods over the 0x50-byte `minsn_t` record whose three operand slots
`l/r/d` are mop_t at `+0x20/+0x30/+0x40` and whose `ea` is at `+0x18` (layout from F483; all 13
methods here index exactly those offsets). The family contains a printer (0x152, reusing F483's
minsn printer FUN_180111280), a constructor/destructor pair (0x157 clears the opcode and destroys the
three mops), three mop-tree visitors (0x153, 0x155, 0x156, 0x15c, 0x15d, 0x15e), a structural
comparator (0x159), a deep model-driven matcher (0x154), and call-return analysis (0x15a) plus a
"is call to helper named X" predicate (0x15b).
Sources: `dll_0x18010e490_18010e490.c`, `dll_0x1800ab220_1800ab220.c`,
`dll_0x1800c7330_1800c7330.c`, `dll_0x1800a11a0_1800a11a0.c`, `dll_0x1800a0f70_1800a0f70.c`,
`dll_0x180093450_180093450.c`, `dll_0x18009d560_18009d560.c`, `dll_0x1800a48a0_1800a48a0.c`,
`dll_0x1800a43f0_1800a43f0.c`, `dll_0x1800a2e70_1800a2e70.c`, `dll_0x18009f830_18009f830.c`,
`dll_0x1800a2290_1800a2290.c`, `dll_0x1800a0610_1800a0610.c` (dispatcher lines 2190-2265).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 338 | 0x152 | 0x180230732 | FUN_18010e490 | minsn printer: takes a slot from the rotating 10-entry string buffer in module state (+0x180 index, 0x18-byte slots), prints via FUN_180111280 with the current model, `"(null)"` for a null minsn, returns the C string (empty sentinel DAT_1802d3755 when empty) |
| 339 | 0x153 | 0x180230743 | FUN_1800ab220 | builds a visitor (vtable PTR_FUN_1802dac98), walks the l/r/d mops through FUN_1800a1230, then stores param_2 into `minsn+0x18` (the ea field) |
| 340 | 0x154 | 0x180230755 | FUN_1800c7330 | deep structural match of a minsn against a model (largest callee here, 164 KB of C): recursively compares mop types/shapes (FUN_1800c4xx type helpers), rewrites copies of mops (FUN_1800abc60/FUN_1800a11a0), consults the model's tinfo, and returns a success flag; extra context comes from param_5/6/7 stored in dispatcher locals |
| 341 | 0x155 | 0x180230796 | FUN_1800a11a0 | visits l/r/d of a minsn with a caller-supplied visitor; returns the first non-zero visitor result (short-circuits) |
| 342 | 0x156 | 0x1802307a8 | FUN_1800a0f70 | same walk, but first invokes the visitor's own vtable slot +8 on the minsn, then visits l/r/d; returns the first non-zero result |
| 343 | 0x157 | 0x1802307ba | FUN_180093450 | minsn clear/init: `*minsn = 0` (opcode), then destroys the three mops at +0x20/+0x30/+0x40 (FUN_18009de20) |
| 344 | 0x158 | 0x1802307c8 | FUN_18009d560 | structural compare of two minsns with a model and flag bits: normalizes through nested mop_d wrappers, compares opcodes (2/4/0xc/0x14/0x21/0x38/0x39/0x3e/0x3f/0x40/0x43) with opcode-class bit masks (0x306384000/0x306385000), compares sizes, fields at +0x24/+0x44 and the type/argloc details; returns bool |
| 345 | 0x159 | 0x1802307f3 | FUN_1800a48a0 | minsn 3-way comparator: opcode, iprops second dword (+4), ea (+0x18), then l/r/d mop compares via FUN_1800a4980; returns -1/0/1 |
| 346 | 0x15a | 0x180230805 | FUN_1800a43f0 | call-return analysis on one minsn: if the d mop is a call (tag 8) resolves the callee (get_func, func_does_return) and for non-returning or unknown callees decodes the instruction (decode_insn, is_call_insn, get_item_end, get_flags_ex); returns 1 when the call may not return and, unless flag bit 0, marks iprops 0x8000 |
| 347 | 0x15b | 0x180230829 | FUN_1800a2e70 | predicate: true iff the minsn opcode is 0x38 (m_call) and the l mop has tag 0xb (helper/string mop) and its name equals the given C string (or any when NULL) |
| 348 | 0x15c | 0x18023083f | FUN_18009f830 | visitor wrapper: builds a visitor carrying a byte setting, walks a minsn with FUN_1800a0f70(0, visitor), returns the value the visitor collected |
| 349 | 0x15d | 0x180230855 | FUN_1800a2290 | predicate: true when `*param_1 == 1` (m_nop); otherwise walks the minsn with a visitor carrying the model (`param_2+0x60`) and a byte flag and returns whether the visitor reported a hit |
| 350 | 0x15e | 0x18023087b | FUN_1800a0610 | find a mop inside a minsn: returns the minsn itself when its opcode equals param_2, else walks l/r/d with a visitor and returns the captured mop (or null) |

API area: minsn_t (microcode instruction) utilities. Cross-links to already characterized
families: FUN_1800a1230 is family 22 m11 (mop recursive walker), FUN_180111280 is family 25 m0
(minsn printer), FUN_18009de20 is family 22 m3 (mop dtor), and mop tags used here (8 call, 0xb
helper/string, 4 mop_d, 6 global) match F443/F483's tag set.

---

## Family 31 - ops 0x193..0x19f - mba_t basic-block graph maintenance (verify/create/duplicate/merge/remove) + all-minsn iterators + tinfo helpers

Purpose (inferred, strong): a mixed slice centred on the `mba_t` (microcode function) block graph.
0x193 is `mba_t::verify()` (476 lines of C, dozens of internal consistency checks over the block
linked list (+0x208), block pointer array (+0x210), block count (+0x40), address ranges and tinfo,
each failure raising an INTERR 0xc6be..0xc6e2/0xcddd..0xcdde code); 0x195 creates a basic block,
0x197 duplicates one (cloning each 0x50-byte minsn), 0x198 is literally
`remove_empty_and_unreachable_blocks()` and 0x199 merges blocks (both names appear as log strings in
the code). 0x19a-0x19d are full-minsn iterators built on the block instruction vector
(+0x1e8/+0x1f0/+0x1f8), and 0x19e/0x19f are tinfo helpers.
Sources: `dll_0x18020e880_18020e880.c`, `dll_0x1800058d0_1800058d0.c`,
`dll_0x180006bb0_180006bb0.c`, `dll_0x1800048b0_1800048b0.c`, `dll_0x180006c30_180006c30.c`,
`dll_0x180005df0_180005df0.c`, `dll_0x1800a1030_1800a1030.c`, `dll_0x1800a0df0_1800a0df0.c`,
`dll_0x1800a14c0_1800a14c0.c`, `dll_0x1800a0510_1800a0510.c`, `dll_0x18021c2f0_18021c2f0.c`,
`dll_0x1800b5ec0_1800b5ec0.c`, `dll_0x1800058e0_1800058e0.c` (dispatcher lines 2424-2503).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 403 | 0x193 | 0x180230e6b | FUN_18020e880 | `mba_t::verify()`: walks the block list (+0x208) against the array (+0x210) and block count, accumulates block address ranges into a rangeset, checks flags/field ranges (+0x40/+0x48/+0x50/+0x58...), edge source/destination tables (+0x150/+0x152), tinfo via verify_tinfo; every mismatch raises INTERR 0xc6be-0xc6e2 or 0xcddd-0xcdde |
| 404 | 0x194 | 0x180230e7e | inline | clears a graph object field: if `mba->+0x310 != 0` then `*(int*)(mba->+0x310 + 0x30) = 0x3f` (graph node/edge marker reset) |
| 405 | 0x195 | 0x180230e9e | FUN_1800058d0 | `create_block(index)`: thin wrapper of FUN_1800058e0(graph, index, 0) |
| 406 | 0x196 | 0x180230ecc | FUN_180006bb0 | finishes a block/graph object (FUN_180006650) and invokes a graph callback (vtable PTR_LAB_1802d3698, field +0x48) through FUN_180007150 |
| 407 | 0x197 | 0x180230efc | FUN_1800048b0 | duplicates a basic block: allocates a new block, copies fields and flag bits (+0x18/0x20/+0x28/+0x4c), copies the 0x188 vector and six 0x28-byte vectors, clones every minsn (qalloc 0x50, zero l/r/d, copy via FUN_18009ac10), inserts them (FUN_18003fee0), fixes lvar references and stack pointers, optionally runs FUN_1800f2ee0 |
| 408 | 0x198 | 0x180230f19 | FUN_180006c30 | `remove_empty_and_unreachable_blocks()` (name is a log string): repeatedly rebuilds the block successor vectors, drops empty/unreachable blocks, checks graph invariants (INTERR 0xcad3/0xcad2/0xcdef) and finally resets `mba->+0x310/+0x30 = 0x3f` and logs "after remove_empty_and_unreachable_blocks()" |
| 409 | 0x199 | 0x180230f2b | FUN_180005df0 | block merging: iterates blocks, finds chains of single-successor/single-predecessor blocks, merges them (updates instruction vectors and lvar references), logs "block merging result", returns whether anything changed |
| 410 | 0x19a | 0x180230f3d | FUN_1800a1030 | visits one minsn with visitor A (vtable PTR_FUN_1802dab68) via FUN_1800a14c0(0, ...) |
| 411 | 0x19b | 0x180230f4f | FUN_1800a0df0 | visits one minsn with visitor B (vtable PTR_FUN_1802dab88) |
| 412 | 0x19c | 0x180230f61 | FUN_1800a14c0 | for_all_minsn over the whole mba: walks the block list (+0x208), pushes each block's instructions from the vector (+0x1e8/+0x1f0) and calls the visitor's vtable slot +8; returns the first non-zero result (with an invariant check INTERR 0xcd23 on the stack) |
| 413 | 0x19d | 0x180230f73 | FUN_1800a0510 | finds the first minsn matching a two-level visitor chain: runs FUN_1800a14c0 with a filter visitor, fills a 4-qword record with block/insn and returns the matched minsn |
| 414 | 0x19e | 0x180230f9a | FUN_18021c2f0 | tinfo conversion helper: if a source tinfo is given checks `get_tinfo_size`, copies it (copy_tinfo_t/clear_tinfo_t), calls FUN_180221270 (type constructor) and optionally FUN_18009bc50 on the result |
| 415 | 0x19f | 0x180230fc9 | FUN_1800b5ec0 | extracts tinfo details (kind 0xc) from `*param_4` into a 0x50-byte record and forwards them to FUN_1800b6020 with a flag byte, then destroys the argloc/tinfo/vector temporaries |

API area: mba_t (microcode function) block-graph management and instruction iteration, plus two
tinfo accessors. Cross-links: FUN_1800a1030/FUN_1800a14c0 are also called from the block creator
FUN_1800058e0; the mba field offsets here (+0x40 block count, +0x208 block list, +0x210 block array,
+0x1b0 lvar array, +0x310 graph object) agree with family 20/30 evidence (F483/F443).
Traps: 0xc6be-0xc6e2, 0xcddd, 0xcdde, 0xcad2, 0xcad3, 0xcdef, 0xcd23.

---

## Family 45 - ops 0x249..0x255 - interactive decompiler UI actions (vdui_t-style): rename/map/unmap variables, edit types, comments and struct fields

Purpose (inferred, strong): the interactive "decompiler view" command set. Every method operates on a
UI object (`param_1`: fields +0x18 = cfunc, +0x20 = mba?, +0x80 = notification sink) and a selected
item (`param_2`: an lvar or a udm), prompting through the UI helpers (FUN_180250dc0 "Please enter
variable name", FUN_180250eb0 "Please enter the type declaration", FUN_18024d590 "Please enter
comment for variable", FUN_180227d90/FUN_180227e10 modal dialogs) and notifying through
FUN_180227fe0 codes 0x66/0x6d/0x6f/0x70/0x71/0x72. 0x249 renames a variable, 0x251 maps one variable
onto another, 0x252 unmaps, 0x24b/0x24c/0x24d/0x24e change a variable type, 0x24f/0x250 edit a
comment, 0x254 edits a struct member type and 0x255 renames a struct field.
Sources: `dll_0x180262ed0_180262ed0.c`, `dll_0x18025f9c0_18025f9c0.c`,
`dll_0x1802634b0_1802634b0.c`, `dll_0x180263700_180263700.c`, `dll_0x180260aa0_180260aa0.c`,
`dll_0x180260ab0_180260ab0.c`, `dll_0x1802623e0_1802623e0.c`, `dll_0x180260540_180260540.c`,
`dll_0x180262580_180262580.c`, `dll_0x180263b50_180263b50.c`, `dll_0x18025bbf0_18025bbf0.c`,
`dll_0x180260ee0_180260ee0.c`, `dll_0x18025fc70_18025fc70.c`, plus
`dll_0x180262ee0_180262ee0.c`, `dll_0x180260680_180260680.c`, `dll_0x18025f9e0_18025f9e0.c`
(dispatcher lines 3108-3180).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 585 | 0x249 | 0x180232077 | FUN_180262ed0 -> FUN_180262ee0(...,0,1) | rename variable (interactive): reads the lvar's current name, prompts "Please enter variable name", rejects register variables, checks for duplicate names (offers a numerical suffix), sets the name through set_tinfo_property4(0xb) and commits via FUN_18025f9e0 |
| 586 | 0x24a | 0x18023208d | FUN_18025f9c0 -> FUN_18025f9e0 | low-level commit of a new lvar name: validates the name, applies it (FUN_1801571a0 with kind*0x20+4), refreshes, checks the lvar did not move (INTERR 0xcf0e), notifies code 0x6f |
| 587 | 0x24b | 0x1802320ac | FUN_1802634b0 | set variable type (interactive): takes the item's tinfo, prompts "Please enter the type declaration", parses (parse_decl), compares (lexcompare_tinfo), applies set_op_tinfo and reanalyzes the function when it changed |
| 588 | 0x24c | 0x1802320c2 | FUN_180263700 | set variable type with overlap handling: parses a declaration, warns when the new type is larger than the old variable ("The new variable size is bigger than the old one..."), offers "Convert to pointer/Set the type/Cancel", then applies the type |
| 589 | 0x24d | 0x1802320d8 | FUN_180260aa0 -> FUN_180260680() | change-type core with default arguments |
| 590 | 0x24e | 0x1802320f2 | FUN_180260ab0 -> FUN_180260680(...,0,1) | change-type core: resolves the target tinfo, validates size and frame/argument consistency, rewrites the lvar/stack-frame member type (set_tinfo_property4 0xc/0x104/0x114), may reanalyze, notifies 0x70 |
| 591 | 0x24f | 0x180232108 | FUN_1802623e0 | edit comment (interactive): prompts "Please enter comment for variable", stores it on the item (+0x38/+0x40), notifies 0x71/0x6d/0x66 and marks the view dirty |
| 592 | 0x250 | 0x18023211e | FUN_180260540 | set comment from a given string (same update/notify sequence as 0x24f without the prompt) |
| 593 | 0x251 | 0x180232138 | FUN_180262580 | map variable: warns about the command, lets the user pick the target lvar, compares their locations (warns when different), then applies the mapping |
| 594 | 0x252 | 0x18023214e | FUN_180263b50 | unmap variable: "Select a variable to unmap", applies FUN_18025bbf0 with a null target |
| 595 | 0x253 | 0x18023217a | FUN_18025bbf0 | applies a lvar mapping: commits pending changes (FUN_18015bfe0), refreshes the view (FUN_1801ff730, FUN_18025e910) and notifies 0x72 |
| 596 | 0x254 | 0x180232194 | FUN_180260ee0 | edit struct member type: find_tinfo_udt_member on the item, prompts "Please enter the type declaration", parses, sets the member type (set_tinfo_property4 0xc) and updates the member name (0xb) when it changed |
| 597 | 0x255 | 0x1802321ae | FUN_18025fc70 | rename struct field: find_tinfo_udt_member, prompt "Please enter field name", suggests `field_%I64x`/`bf_%I64x_%d`, sets the member name (set_tinfo_property4 0xb), refreshes the view |

API area: interactive decompiler UI (the hexrays view/plugin action set). Model fields touched:
cfunc at +0x18, mba at +0x20, notification sink at +0x80; lvar record 0x68 bytes with name at
+0x20/+0x28 and flags at +0x18; udm 0x50-byte records. Cross-links: FUN_180124df0 (stack-var
lookup, family 20 m10), FUN_18021b840 (argloc compare, family 13 m9), FUN_18009bc50 (family 14
helper), FUN_180202f70 (UI message box). Traps: INTERR 0xcf0e.

---

## Summary

Four complete families characterized, 17 of 48 now covered: family 4 = an STL red-black-tree
container instantiation (std::map/set-shape, sharing its method bank with families 0-8); family 26 =
minsn_t instruction API (print, ctor/dtor, mop visit, compare, call-return check); family 31 = mba_t
block-graph maintenance (verify, create/duplicate/merge/remove blocks), all-minsn iterators and tinfo
helpers; family 45 = interactive decompiler UI actions on variables, types, comments and struct
members. The shared method slots confirm the hexdsp table is a bank of C++ interface vtables
(13 methods each) rather than a per-opcode function list, and cross-family callee reuse (mop walker,
minsn printer, argloc compare, RB-tree helpers) ties these to F443/F479/F483's families.
