# hexapi-w7 findings - four more hexdsp opcode families characterized

Worker: hexapi-w7 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w7\project`
(analyzeHeadless.bat, JAVA_HOME = jdk-25.0.5.103-hotspot, MAXMEM = 8G), ONE import of
hexx64.dll with `-noanalysis`, then a `-process` run with full auto-analysis and
`DecompileSelected.java` in three passes: the dispatcher `FUN_18022da10`, the 55 distinct
method callees of the four families, and 16 identifying helpers. Decompiled `.c` files cited
live under `C:\Users\palaa\code\zerg-work\hexapi-w7\decomp\` (dispatcher), `...\decomp2\`
(method callees) and `...\decomp3\` (helpers). Opcode -> handler addresses are taken from
`ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded table at 0x180232560); each
handler is a basic block of the single dispatcher, so the tables below name both the block
address and the implementation callee it invokes.

Notation: `FUN_x` = Ghidra auto-name at address x. `tinfo_t` = the 0x18-byte type record;
`argloc_t` = the 0x18-byte argument-location record `{u32 kind, payload...}` (kind 1 simple,
2 scattered list, 3 register, 4 register pair - observed in F443/F479/F489). "observed" =
directly in the decompiled code; "inferred" = interpretation from surrounding evidence.
Confidence labels are per family.

Families chosen: **15, 29, 40, 46** - four complete families (13/13 methods, none pointing at
the epilogue 0x180232328) whose opcodes are disjoint from everything already characterized:
0x00-0x08, 0x0c, 0x80-0x83, 0x88, 0x8e, 0x93, 0x94, 0xa4, 0xaa, 0xcb, 0xcc, 0x26e-0x271, 0x273
(F402); families 18, 21, 24, 30, 35 (F443); 14, 16, 17, 19 (F479); 20, 22, 23, 25 (F483);
4, 26, 31, 45 (F486); 28, 33, 43, 44 (F489). These four bring the characterized families to
25 of 48.

Cross-family result: families 15, 40 and 46 are three banks of **one type-editing widget
service**. All three operate on the same editor object (fields observed: +8 current item,
+0x20 edited expression/type object, +0x50 item kind, +0x58 current expression, +0x80 module
data, +0x198 side structures), call the same `callui_exref` UI callback table, and persist
records through the same netnode store accessed with the single-character blob tags
`'d'`(100), `'c'`(0x63), `'f'`(0x66), `'i'`(0x69), `'l'`(0x6c), `'u'`(0x75). Family 29 is the
mop/type resolution and argloc-conversion utility bank used by the decompiler side.

---

## Family 15 - ops 0xc3..0xcf - type-declaration parse/validate/apply + bitvector primitives

Purpose (inferred, strong for m0-m7, certain for m8-m12): a mixed bank. Methods 0xc3-0xca
parse a C type declaration string into a small `{qstring, tinfo_t}` holder, validate it
against the current decompiler model and apply it; methods 0xcb-0xcf are the standard
`bitvector` (bitset) primitives - the same bitset type characterized in families 16/17.
Holder layouts observed: A = `{qstr ptr/len/cap at +0/+8/+0x10, tinfo_t at +0x18}`
(FUN_18027e700); B = `{qstr ptr/len/cap at +8/+0x10/+0x18, tinfo_t at +0x20}`
(FUN_18027e650/FUN_18027db60).
Sources: `dll_0x18027e700_18027e700.c`, `dll_0x18027dba0_18027dba0.c`,
`dll_0x18027db60_18027db60.c`, `dll_0x18027e650_18027e650.c`, `dll_0x18027db00_18027db00.c`,
`dll_0x1800014b0_1800014b0.c`, `dll_0x180001880_180001880.c`,
`dll_0x1800015c0_1800015c0.c`, `dll_0x180001620_180001620.c`,
`dll_0x180001540_180001540.c`, `dll_0x1801ff0f0_1801ff0f0.c`,
`dll_0x1801ff4c0_1801ff4c0.c`, `dll_0x18012dff0_18012dff0.c`,
`dll_0x1801ff170_1801ff170.c`, `dll_0x1801ff570_1801ff570.c`,
`dll_0x18027dc50_18027dc50.c`, `dll_0x18027ef90_18027ef90.c` (dispatcher lines 1632-1684).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 195 | 0xc3 | 0x18022f970 | FUN_1801ff0f0 | get stored type record for an ea: builds filter `{vtable 0x1802e0718, ea, tag 'd'(100), out}` and calls FUN_1801ff170(module+0x60, filter, 0); returns true when the blob was found and decoded. |
| 196 | 0xc4 | 0x18022f994 | FUN_1801ff4c0 | set stored type record: same filter/tag, calls FUN_1801ff570 (store) then FUN_1800bd310(module+0x60, ea, value); void. |
| 197 | 0xc5 | 0x18022f9b4 | FUN_18027e700 | parse a declaration into holder A: empty string clears; `parse_decl(tif, qstr, 0, str, flags+0x848a)`; validates with FUN_180223af0(module data); prints `"Sorry, the entered type is inacceptable"` when flags==0; returns 1 on success. |
| 198 | 0xc6 | 0x18022f9cf | FUN_18027dba0 | validate+apply a function type: FUN_18027ef90(ctx+0x320, holder, ctx+0x18, 0) then FUN_18027dc50(holder, ctx); returns -2 (0xfffffffe) when validation fails. |
| 199 | 0xc7 | 0x18022f9e1 | FUN_18012dff0 | toggle an element in a global qvector at module+0x340: param_3==0 removes the first match, otherwise inserts when absent; returns 1 when the vector changed. |
| 200 | 0xc8 | 0x18022fa07 | FUN_18027db60 | clear holder B: frees the string at +8 and clears the tinfo at +0x20; void. |
| 201 | 0xc9 | 0x18022fa15 | FUN_18027e650 | parse a declaration into holder B with fixed flags 0x848a, same validation and same error message as 0xc5; returns 1 on success. |
| 202 | 0xca | 0x18022fa2b | FUN_18027db00 | validate+apply for holder B: calls the holder's own vtable predicate (`(*obj)+8`), then FUN_18027ef90 and FUN_18027dc50; returns -2 on failure. |
| 203 | 0xcb | 0x18022fa3d | FUN_1800014b0 | bitvector copy ctor `{vec ptr, bit count}`: allocates and memcpy's `count>>3` bytes. |
| 204 | 0xcc | 0x18022fa5f | FUN_180001880 | bitvector operator= (resize + copy); returns the destination. |
| 205 | 0xcd | 0x18022fa74 | FUN_1800015c0 | set one bit (vector grows); returns 1 if the bit was clear. |
| 206 | 0xce | 0x18022fa8a | FUN_180001620 | set bits `[start, start+count)`: INTERR 0xc487 on negative start, 0xc488 on an empty range; returns 1 if any bit changed. |
| 207 | 0xcf | 0x18022faa4 | FUN_180001540 | bitvector union `dst |= src`; returns 1 if new bits were added. |

API area: the front-end half of the type editor's persistence layer - parse a declaration string,
check that the resulting function type is representable in the current model, then store/read it
per address in the IDB netnode (tag `'d'`), plus a bitset utility used by the same subsystem.

---

## Family 29 - ops 0x179..0x185 - mop range/type queries, ea<->offset conversion, argloc conversion

Purpose (inferred, medium-strong): operand-level query and conversion services over the
microcode/ctree: find a mop in a mop list whose bit range is covered by a rangeset
(0x179-0x17c), resolve the type of a mop from the ctree (0x17d/0x17e), count list elements and
test chunk membership (0x17f/0x180), convert addresses to function-relative offsets and back
(0x181/0x182), and convert the "type-details" argloc encoding to and from real `argloc_t`
values (0x183-0x185). The mop descriptor built by FUN_180098790 and the rangeset helpers
FUN_18020b5f0/FUN_18020bd50 are exactly those documented for family 18 (F443) and family 28
(F489), which ties this bank to the decompiler's operand-propagation code.
Sources: `dll_0x18003d5d0_18003d5d0.c`, `dll_0x18003d800_18003d800.c`,
`dll_0x180040690_180040690.c`, `dll_0x18009eda0_18009eda0.c`,
`dll_0x180132b20_180132b20.c`, `dll_0x180132b40_180132b40.c`,
`dll_0x18021e0e0_18021e0e0.c`, `dll_0x180221ee0_180221ee0.c`,
`dll_0x180126680_180126680.c`, `dll_0x180126650_180126650.c`,
`dll_0x18011ca30_18011ca30.c`, `dll_0x18011c9f0_18011c9f0.c`,
`dll_0x18011f8c0_18011f8c0.c`, `dll_0x18011ca90_18011ca90.c`,
`dll_0x18011f260_18011f260.c` (dispatcher lines 2328-2382).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 377 | 0x179 | 0x180230b4c | FUN_18003d5d0 | find a mop in a mop chain (next at +8) whose descriptor is inside a rangeset: tests the descriptor with FUN_180001f70 or FUN_18020b5f0 and subtracts matched ranges with FUN_18020bd50; flag bits 0/5/9 tune the search; returns the matching mop. |
| 378 | 0x17a | 0x180230b71 | FUN_18003d800 | simpler search variant: first mop whose descriptor is contained in the rangeset, no flag processing. |
| 379 | 0x17b | 0x180230b96 | FUN_180040690 | membership test for one mop: builds its descriptor and calls FUN_18009fc10(..., 0x101) against the query range; returns bool. |
| 380 | 0x17c | 0x180230bb4 | FUN_18009eda0 | large mop visitor: normalizes a tagged variant (tag at byte 0, tag 0x0a copies a sub-variant), switches on the mop tag, extracts a bit range (FUN_180095e10) and matches it against a tree (FUN_1800a0790) or a mop list (FUN_18009fda0 -> 0x179/0x17a); per-tag destructor for the temporary (tags 2,3/0xb,4,5,8,9,0xa,0xc,0xd,0xe,0xf); INTERR 0xc47a on an unknown tag. |
| 381 | 0x17d | 0x180230bd9 | FUN_180132b20 -> FUN_180132b40 | resolve a mop's type: mop tag must be 1 or 5 (INTERR 0xcb4f) with size>=1 (0xcb50); walks the ctree from the mba's first block to the given insn (FUN_1801313c0) and queries a range tree (FUN_180132230); returns the resolved `{size, argloc...}` in the out mop. |
| 382 | 0x17e | 0x180230bf7 | FUN_180132b40 | same as 0x17d, called directly with the dispatcher's param_5 flags. |
| 383 | 0x17f | 0x180230c1d | FUN_18021e0e0 | count elements of the singly-linked list at obj+0x30, skipping nodes whose byte +4 has bit 0x80 set. |
| 384 | 0x180 | 0x180230c6c | FUN_180221ee0 | chunk containment: get_func_chunknum(desc->func_ea); for a chunked function searches `{start,end}` pairs at desc[1] (count desc[2]); returns 1 when the ea is inside. |
| 385 | 0x181 | 0x180230c82 | FUN_180126680 | ea -> function-relative offset: subtracts the base from the +0x540 table entry for the current region; truncates to 32 bits unless the address size at +0x558 is 8; result stored to *param_2. |
| 386 | 0x182 | 0x180230c9b | FUN_180126650 | offset -> ea (inverse of 0x181): adds the base (or the +0x50 field when the low flag bit is set); same 32-bit truncation. |
| 387 | 0x183 | 0x180230cb4 | FUN_18011ca30 -> FUN_18011ca90 | convert the type-details location encoding into a real argloc: kind 1 simple (+delta), kind 2 scattered vector (recursive, merged when adjacent registers), kind 3/4 registers via the mba vtable +0xa8/+0xb0; INTERRs 0xc7a7, 0xc427, 0xcade, 0xca5f, 0xc74e; result copy_argloc'd to the caller. |
| 388 | 0x184 | 0x180230cef | FUN_18011c9f0 -> FUN_18011ca90 | same converter but seeded from the ctx tinfo at +0x560 and the base `*(int*)(ctx+0x74) + *(qword*)(ctx+0x88)`; result copy_argloc'd to the caller. |
| 389 | 0x185 | 0x180230d2a | FUN_18011f8c0 -> FUN_18011f260 | reverse conversion (argloc -> type-details list): kind 1 subtracts delta, kind 2 expands a scattered argloc (INTERR 0xc933 on nested kind 4), kind 3/4 map registers through the mba vtable +0xa8/+0xb0; result copy_argloc'd to the caller. |

API area: operand/type plumbing between the decompiler core and the type editor - mop
range queries (reusing the family-18 rangeset and family-28 mop descriptor), ctree type
resolution for a mop, function-chunk and offset conversions, and the two-directional
argloc <-> "details" encoder used whenever a function type is marshalled
(get_tinfo_details/create_tinfo code 0xc).

---

## Family 40 - ops 0x208..0x214 - type-detail record builders + per-address netnode record store

Purpose (inferred, strong): record plumbing for the type editor. Methods 0x208-0x20b build
0x40-byte detail records (`{qword field0, u32 kind at +8, ..., qword ptr at +0x18, qword ptr at
+0x20, tinfo_t at +0x30}`) from a member vector or an existing expression; 0x20c-0x214 store and
retrieve such records per address in the IDB netnode, one blob tag per record kind:
`'l'`(0x6c), `'c'`(0x63), `'f'`(0x66), `'i'`(0x69), `'u'`(0x75). The store helper resolves
`ea2node(ea)` then `netnode_altval(node,2,0x41)` to a per-function node and calls
`netnode_delblob(node, index, tag)` / `netnode_qgetblob(node, buf, 1, index, tag)`; the record
decoder is FUN_180202c40. This is the same netnode mechanism family 15 uses for tag `'d'`.
Sources: `dll_0x180185220_180185220.c`, `dll_0x180181200_180181200.c`,
`dll_0x1801813e0_1801813e0.c`, `dll_0x18017eba0_18017eba0.c`,
`dll_0x1801ff670_1801ff670.c`, `dll_0x1801ff480_1801ff480.c`,
`dll_0x1801ffb40_1801ffb40.c`, `dll_0x1801ff530_1801ff530.c`,
`dll_0x1801ffb80_1801ffb80.c`, `dll_0x1801ff260_1801ff260.c`,
`dll_0x1801ff0b0_1801ff0b0.c`, `dll_0x1801ff360_1801ff360.c`,
`dll_0x1801ff130_1801ff130.c`, `dll_0x1801ff170_1801ff170.c`,
`dll_0x1801ff570_1801ff570.c`, `dll_0x180181100_180181100.c`,
`dll_0x18018d890_18018d890.c` (dispatcher lines 2840-2893).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 520 | 0x208 | 0x18023190f | FUN_180185220 | build a function tinfo from a member vector (0x50-byte entries, source tinfo at +0x30 copied into a details vector whose entries keep tinfo at +0x40), format a declaration with `qvsnprintf(fmt, va)`, then chain two 0x40-byte records (inner kind 0x44 holding the declaration string at +0x18 and the vector at +0x20, outer kind 0x39 holding the inner record at +0x20); copies `getinf(99)` into a local descriptor's byte and dword fields; returns the outer record. |
| 521 | 0x209 | 0x18023192c | FUN_180181200 -> FUN_180181100 | build a kind-0x3d record from an object: resolves the decompiler context (obj ? *(obj+0xd8) : module data), allocates a 0x40-byte record with field0 = param_4, kind 0x3d, a 0x30-byte child at +0x18 (byte +0xc = param_5), then calls FUN_1801836f0(record, ctx, param_3, param_2, param_7, param_6). |
| 522 | 0x20a | 0x18023195a | FUN_1801813e0 | normalize a record to kind 0x34: if already 0x33, collapse it (FUN_18018bcd0) and return; if kind 0x30, unwrap the nested child and rebuild its tinfo (FUN_180220a90/FUN_18017bf00); otherwise allocate a kind-0x34 wrapper, resolve the tinfo with FUN_18017b0e0 and clear the temporary; INTERR 0xcda3 on a null record. |
| 523 | 0x20b | 0x180231976 | FUN_18017eba0 | build a kind-0x33 record wrapping `record` at position param_3: when the record is already a 0x34 over a function/ptr type it is collapsed and the position stored; otherwise FUN_18017c9a0 is run for param_3>0, a new 0x33 record is allocated with the position at +0x28 and its tinfo resolved by FUN_18017b0e0; INTERR 0xcda4 on null. |
| 524 | 0x20c | 0x1802319a2 | FUN_1801ff670 | store record under tag `'l'`(0x6c) for an address (`param_2`, overridden by `*param_4` when param_4 is non-null): filter `{vtable, ea, tag, out}`, FUN_1801ff570(module+0x60, filter, 0); void. |
| 525 | 0x20d | 0x1802319c9 | FUN_1801ff480 | store record under tag `'c'`(0x63) (same helper, index 0); void. |
| 526 | 0x20e | 0x1802319e9 | FUN_1801ffb40 | store record under tag `'f'`(0x66); void. |
| 527 | 0x20f | 0x180231a09 | FUN_1801ff530 | store record under tag `'i'`(0x69); void. |
| 528 | 0x210 | 0x180231a29 | FUN_1801ffb80 | store record under tag `'u'`(0x75); void. |
| 529 | 0x211 | 0x180231a49 | FUN_1801ff260 | retrieve the record stored under tag `'l'`(0x6c) for an address (out pointer optional); returns the decoded record. |
| 530 | 0x212 | 0x180231a6c | FUN_1801ff0b0 | retrieve tag `'c'`(0x63); returns the decoded record. |
| 531 | 0x213 | 0x180231a88 | FUN_1801ff360 | retrieve tag `'f'`(0x66); returns the decoded record. |
| 532 | 0x214 | 0x180231aa4 | FUN_1801ff130 | retrieve tag `'i'`(0x69); returns the decoded record. |

API area: the type editor's record model - constructing the 0x40-byte detail records that describe
an expression/type (kind 0x33/0x34/0x39/0x3d/0x44) and persisting them per address in the IDB
netnode under single-character tags, shared with family 15 (`'d'`) and family 46 (which notifies
the same tags after edits).

---

## Family 46 - ops 0x256..0x262 - type-editor widget actions (apply type, label, comments, radix, enum/struct pickers)

Purpose (inferred, strong): the user-action bank of the type-editing widget. Every method takes
the editor object as param_1 (fields +8 item, +0x20 edited object, +0x50 kind, +0x58 current
expression, +0x80 module data, +0x198 side structures) and drives either `callui_exref` dialogs
or the ctree update path `FUN_18018ab30 -> FUN_180261330 -> FUN_180257ac0 -> FUN_180258970`
(recompute, broadcast tag `'f'`/`'i'`/`'l'`/`'c'`, refresh). The strings are decisive:
"Please enter the type declaration", "Please enter new label", "Please enter comment",
"Please enter function comment", "Please choose enum", "Select a structure".
Sources: `dll_0x180260140_180260140.c`, `dll_0x18025f320_18025f320.c`,
`dll_0x18025f4d0_18025f4d0.c`, `dll_0x18025b040_18025b040.c`,
`dll_0x180255e60_180255e60.c`, `dll_0x1802524a0_1802524a0.c`,
`dll_0x1802567f0_1802567f0.c`, `dll_0x180256920_180256920.c`,
`dll_0x1802566a0_1802566a0.c`, `dll_0x180260c80_180260c80.c`,
`dll_0x180260ac0_180260ac0.c`, `dll_0x180260db0_180260db0.c`,
`dll_0x18025af60_18025af60.c`, `dll_0x180258970_180258970.c`,
`dll_0x180259050_180259050.c`, `dll_0x18025aeb0_18025aeb0.c`,
`dll_0x18018ab30_18018ab30.c`, `dll_0x180261330_180261330.c`,
`dll_0x180257ac0_180257ac0.c`, `dll_0x18025a240_18025a240.c`,
`dll_0x180263ec0_180263ec0.c` (dispatcher lines 3160-3210).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 598 | 0x256 | 0x1802321c8 | FUN_180260140 | set the type of an ea from a declaration string: fetch the existing tinfo (FUN_180241fd0), build the item name (FUN_180259c70/calc_c_cpp_name), and when it is not already a function type prompt with `print_tinfo` + `"Please enter the type declaration"` (FUN_180250eb0); parses with `parse_decl(..., 0xc002)`, can wrap a non-function into a function type, validates (FUN_180223af0), prints `"Sorry, the entered type is unacceptable"` on failure, then `apply_tinfo(ea, tif, 1)`, optionally renames, and refreshes. |
| 599 | 0x257 | 0x1802321de | FUN_18025f320 | update the function's type/attributes: if item kind==3 and a func exists, syncs the noret flag (bit 0x4 at +0x10) and frame id (+0x40) against the editor's model (+0x80/+0x24c), runs callui 0xb9 with the current values, writes them back and calls update_func; then notifies FUN_18018db10 on the +0x198 structure and refreshes. |
| 600 | 0x258 | 0x1802321f4 | FUN_18025f4d0 | rename a label: looks up label number param_2 in the label tree at *(editor+0x20)+0x40, prompts `"Please enter new label"`, rejects the reserved `LABEL_` prefix and duplicate names (`"Sorry, label '%s' is already in use"`), inserts/updates the tree entry, then notifies tag `'l'` and refreshes. |
| 601 | 0x259 | 0x18023220a | FUN_18025b040 | set the type of the item from a name/expression: resolves the typed string (tagged name -> `str2ea`, local types via `get_idati`, enum member/struct field lookups), handles item kinds 1/2/3, runs callui 0x46/0x4ad/0x442/0x443 dialogs, falls back to the "Please enter the type declaration" path (FUN_180259050) and finally FUN_18025b6b0 to apply. |
| 602 | 0x25a | 0x180232224 | FUN_180255e60 | open the offset dialog: callui(0x73, FUN_180258910(), -1, 5); void. |
| 603 | 0x25b | 0x180232236 | FUN_1802524a0 | compute the allowed action flags for the expression at index param_2: reads its kind/argloc through FUN_180259050 and masks off bits 1/2/3/4/0x10 when the kind or argloc does not match (no register, no number, no enum, no struct). |
| 604 | 0x25c | 0x18023224c | FUN_1802567f0 | edit the comment of an ea: reads it with FUN_18018aeb0, prompts `"Please enter comment"` (FUN_18024d590), writes with FUN_18018c400, then notifies tag `'c'` and refreshes. |
| 605 | 0x25d | 0x180232262 | FUN_180256920 | edit the function comment: resolves the function, reads the current comment (FUN_18018d800), prompts `"Please enter function comment"`, calls set_func_cmt and refreshes. |
| 606 | 0x25e | 0x180232274 | FUN_1802566a0 | if FUN_180189850(editor+0x20) >= 1 (at least one expression) notify tag `'c'` and refresh; returns 1. |
| 607 | 0x25f | 0x180232286 | FUN_180260c80 | set the number radix of the constant in the current expression: switches on expression kind 0x30/0x3d/0x4d to find the number node; radix 0/8/10/16 maps to numprops masks 0x333333/0x777777/0x222222/0x111111 (radix -1 keeps the default); sets nf_numprops and calls FUN_180263ec0 to publish the update. |
| 608 | 0x260 | 0x18023229c | FUN_180260ac0 | choose an enum: FUN_18025a5a0 collects the candidate types, callui(0x10, ..., "Please choose enum"); on success get_tinfo_pdata, validate (FUN_180223af0), print `"Too long/wide enum. It cannot be used by the decompiler, sorry"` when rejected, else rewrite the expression's enum width/type fields and publish via FUN_180263ec0. |
| 609 | 0x261 | 0x1802322ab | FUN_180260db0 | select a structure: for expression kind 0x30/0x3d/0x4d, callui(0xcd, 0, 0, "Select a structure", ...), then set the struct ordinal (FUN_18027ce70), renumber the type name (create_numbered_type_name) and publish the updated properties. |
| 610 | 0x262 | 0x1802322ba | FUN_18025af60 -> FUN_18025aeb0 | set representation bits on the current number node: `*(node+0xd) = (8 ^ old) & ~2 | 1`, then FUN_180263ec0 publishes the change (byte 8 = number-format bit, 2 = mask). |

API area: the type editor's action handlers - applying prototype/type strings to items, editing
labels and comments, choosing radix/enum/struct representations, and pushing every change through
the ctree update + netnode broadcast path.

---

## Summary

- Four complete families documented: 15 (0xc3-0xcf), 29 (0x179-0x185), 40 (0x208-0x214), 46
  (0x256-0x262) - 52 methods, each with its dispatcher block address and implementation callee.
- Families 15, 40 and 46 form one type-editing widget service (shared editor object, callui
  table, netnode record store with tags `'c'`,`'d'`,`'f'`,`'i'`,`'l'`,`'u'`); family 29 is the
  operand/type and argloc conversion utility bank the decompiler side uses.
- Traps observed: 0xc487, 0xc488 (bitset range), 0xc47a (variant tag), 0xcb4f, 0xcb50
  (mop type query), 0xc427, 0xc74e, 0xc7a7, 0xc7a8, 0xc933, 0xcade, 0xca5f (argloc conversions),
  0xcda3, 0xcda4 (null detail record), 0xc511-0xc517, 0xc772-0xc775 (type editor expressions).
- Characterized families now 25 of 48.