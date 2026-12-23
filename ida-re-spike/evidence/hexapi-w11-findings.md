# hexapi-w11 findings - four more hexdsp opcode families characterized

Worker: hexapi-w11 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(the shipped `plugins\hexx64.dll`; PE32+ x86-64, image base 0x180000000,
MD5 c6e7bf2d0b50125d5fe64e39316edeb8). Method: private Ghidra 12.2 project
`C:\Users\palaa\code\zerg-work\hexapi-w11\project` (project `hexw11`), ONE import of
hexx64.dll with `-noanalysis`, then full auto-analysis (121 s, 8 GB heap), then
`DecompileSelected.java` passes: the dispatcher `FUN_18022da10` plus 48 distinct handler
callees and 8 second-level callees. All decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexapi-w11\decomp\`. Opcode -> handler addresses are taken
from `ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded stride-4 table at
0x180232560).

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the
decompiled code; "inferred" = interpretation from surrounding evidence. The dispatcher
(`dll_0x18022da10_18022da10.c`) is one switch over `param_1`; opcode = 13*family + method
(F402), so each family below is a 13-method interface slice. Dispatcher signature
(observed): `FUN_18022da10(opcode, a0, a1, a2, a3, a4, a5, a6, a7)`; `a0` is the output
slot, `a1..` the method arguments. In the tables "impl callee" names the function the
handler block calls or tail-jumps to.

Families chosen: **37 (ops 0x1e1-0x1ed), 39 (0x1fb-0x207), 41 (0x215-0x221),
42 (0x222-0x22e)** - four complete families (all 13 methods present; no opcode points at
the epilogue 0x180232328) that were not characterized before. Already-merged family sets:
18/21/24/30/35 (F443), 14/16/17/19 (F479), 20/22/23/25 (F483), 4/26/31/45 (F486),
28/33/43/44 (F489), 15/29/40/46 (F492), 10/13/32/36 (F495), 9/11/27/34 (F498),
0/5/8/38 (F501). With these four, **41 of 48 families** are characterized.

Structural confirmation (observed, independently of F402): the cexpr comparator
`FUN_1801892b0` switches over op values 0..0x45 and traps 0xc392 otherwise; the cinsn
comparator `FUN_180188c60` switches over 0x46..0x54 and traps 0xc393 otherwise. This
confirms the brief's anchor: expressions 0..0x45, statements 0x46..0x54.

---

## Family 37 - ops 0x1e1..0x1ed - cinsn_t (statement node) interface

Purpose (inferred, strong): value semantics and per-op compares of the ctree **statement**
node (`cinsn_t`). Every switch in this family is over the statement opcode range
0x46..0x54, and the payload destructor/copy/compare here are exactly the ones that
`FUN_180188c60` (the cinsn comparator) calls recursively. The same citem header appears
everywhere: `{ea_t +0, int op +8, int label_num +0xc, +0x10, payload ptr +0x18}` (0x20-byte
object); statement payload sizes observed in the copy switch: block 0x47 = 0x18 (qlist
head), expr 0x48 = 0x40 (a full cexpr), if 0x49 = 0x50 (condition cexpr + then ptr +0x40 +
else ptr +0x48), for 0x4a = 0xc8, while 0x4b = 0x48, do 0x4c = 0x48, switch 0x4d = 0x88
(case vector at +0x70, 0x38-byte cases), return 0x50 = 0x40, goto 0x51 = 4, asm 0x52 = 0x18,
try 0x53 = 0x48, throw 0x54 = 0x40. Sources: `dll_0x180188bf0_180188bf0.c`,
`dll_0x180187b70_180187b70.c`, `dll_0x180188b60_180188b60.c`, `dll_0x180188b10_180188b10.c`,
`dll_0x180188b50_180188b50.c`, `dll_0x180188bd0_180188bd0.c`, `dll_0x1801887b0_1801887b0.c`,
`dll_0x180187730_180187730.c`, `dll_0x180188c60_180188c60.c`,
`dll_0x18018bdf0_18018bdf0.c`, `dll_0x180188420_180188420.c`,
`dll_0x180187250_180187250.c`, `dll_0x180186140_180186140.c`,
`dll_0x180012840_180012840.c`, `dll_0x1801864f0_1801864f0.c`,
`dll_0x180185fa0_180185fa0.c` (dispatcher lines 2717-2755).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 481 | 0x1e1 | 0x18023159f | FUN_180188bf0 | compare two `if` nodes: base cexpr compare (FUN_1801892b0), then the then-branch pointer at +0x40 via citem compare, then the else branch at +0x48 (null-aware) - mirrors FUN_180188c60 case 0x49 |
| 482 | 0x1e2 | 0x1802315b1 | FUN_180187b70 | copy-construct an `if` node: destroys target +0x40, allocates a fresh 0x20 citem `{ea=-1, op=0x46, +0xc=-1}`, deep-copies the source's +0x40 statement into it, then copies the base item (FUN_180187250) |
| 483 | 0x1e3 | 0x1802315c6 | FUN_180188b60 | compare two `for` nodes: init at +0x48, base compare, step at +0x88, body at +0x40 (mirrors FUN_180188c60 case 0x4a) |
| 484 | 0x1e4 | 0x1802315d8 | FUN_180188b10 | compare two `while` nodes: base compare then body at +0x40 |
| 485 | 0x1e5 | 0x1802315ea | FUN_180188b10 | compare two `do` nodes: base compare then body at +0x40 |
| 486 | 0x1e6 | 0x1802315fc | FUN_180188b50 | compare base item only (FUN_1801892b0) - for statements whose whole payload is a cexpr (0x48 expr / 0x50 return / 0x54 throw style) |
| 487 | 0x1e7 | 0x1802317cc | FUN_180188b50 | same as 0x1e6 (shared implementation) |
| 488 | 0x1e8 | 0x18023160e | FUN_180188bd0 | compare the low 32 bits of the first qword (the ea) of two items |
| 489 | 0x1e9 | 0x180231620 | FUN_1801887b0 | compare two `asm` payloads by their leading qword with a length field; traps 0xc394 / 0xc395 when either payload is null |
| 490 | 0x1ea | 0x180231632 | FUN_180187730 | deep copy-assign of a statement payload: destroys the target's payload, then per-op clone (block list via FUN_180186140, expression, if, for, while, do, switch, return, goto, asm, try, throw) |
| 491 | 0x1eb | 0x180231647 | FUN_180188c60 | full deep compare of two ctree items: switch over op 0x46..0x54, recursive cexpr compare for embedded expressions, recursive case vectors; trap 0xc393 on an unknown op |
| 492 | 0x1ec | 0x180231659 | FUN_18018bdf0 | move-assign: swap header and payload of the two items, destroy the old payload now in the source, `qfree` the source object, restore ea/label sentinels; trap 0xc38d on self-move |
| 493 | 0x1ed | 0x18023166b | FUN_180188420 | destroy the statement payload per op and reset the item to `{op=0x46, payload=0}`; trap 0xc390 on an unknown op |

API area: ctree statement node (`cinsn_t`) - copy construction, deep copy, move, destruction
and per-op equality/ordering. Cross-link: F443 family 35 and F501 family 38 cover the
ctree visitor and expression utilities; this is the statement-value companion.
Traps: 0xc38d, 0xc390, 0xc392 (via cexpr compare), 0xc393, 0xc394, 0xc395.

---

## Family 39 - ops 0x1fb..0x207 - cexpr_t / ctree_item_t interface

Purpose (inferred, strong): the **expression** item interface plus the generic
`ctree_item_t` reference helper. The first three methods are deep compares over cexpr
payloads (the same 0x40-byte cexpr layout `{ea +0, op +8, label +0xc, x +0x18, y +0x20,
tinfo +0x30, flags +0x38}` used by FUN_1801892b0); m3-m9 operate on the 16-byte
`ctree_item_t` wrapper `{int kind +0, union ptr +8}` (kinds observed: 0 none, 1 citem
(expr/insn), 2 lvar, 3 func, 4 comment token); m10 calculates expression types; m11/m12
construct ctree items. Sources: `dll_0x180188ff0_180188ff0.c`,
`dll_0x180188a40_180188a40.c`, `dll_0x1801890e0_1801890e0.c`,
`dll_0x18025a2f0_18025a2f0.c`, `dll_0x180258b40_180258b40.c`,
`dll_0x180259bc0_180259bc0.c`, `dll_0x180258b00_180258b00.c`,
`dll_0x180258ff0_180258ff0.c`, `dll_0x18010fba0_18010fba0.c`,
`dll_0x18010de30_18010de30.c`, `dll_0x1801808d0_1801808d0.c`,
`dll_0x180183250_180183250.c`, `dll_0x1801854f0_1801854f0.c`,
`dll_0x1802588a0_1802588a0.c`, `dll_0x180259c00_180259c00.c`,
`dll_0x180190000_180190000.c`, `dll_0x1801900a0_1801900a0.c`
(dispatcher lines 2799-2839).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 507 | 0x1fb | 0x180231784 | FUN_180188ff0 | deep-compare two `switch` statements: switch expression (cexpr compare) then the case vector at +0x70 (0x38-byte cases; each case via citem compare and its value vector element-wise) - the same walk FUN_180188c60 performs in case 0x4d |
| 508 | 0x1fc | 0x1802317a8 | FUN_180188a40 | compare two cexprs: list compare (FUN_180188870), then a 0x58-byte element vector at +0x18 (count +0x20) - each element by ctree compare plus its qstring name at +0x40/+0x48 via strcmp |
| 509 | 0x1fd | 0x1802317ba | FUN_1801890e0 | compare two nested records: byte +0x40, qwords +0x30/+0x38, list compare, then a 0x30-byte element vector at +0x18 whose elements each hold a 0x58-byte named element vector (ctree compare + name strcmp) |
| 510 | 0x1fe | 0x180231841 | FUN_18025a2f0 | resolve an item's `(tinfo, bit offset)`: only kind 1; for cast/member/index chains computes the UDT member offset, writes the member tinfo through param_3 and byte offset through param_4, returns -1 on failure; handles ops 0x23, 0x30, 0x34, 0x3b, 0x3c |
| 511 | 0x1ff | 0x18023185b | FUN_180258b40 | for a call item (kind 1, op 0x3d): get the function details (get_tinfo_details type 0x2d), match the argument index against the member vector, return the member index or -1; trap 0xc397 if the op changed under it |
| 512 | 0x200 | 0x18023186d | FUN_180259bc0 | item accessor: kind 1 with op 0x41 -> `index(+0x20) * 0x68 + *(operand(+0x18) + 0x1b0)`; kind 2 -> the raw pointer; else 0 |
| 513 | 0x201 | 0x18023187e | FUN_180258b00 | item accessor: kind 1 with op 0x40 -> the operand at +0x18; kind 3 -> `*(*(item+8)+0x28)`; else -1 |
| 514 | 0x202 | 0x180231893 | FUN_180258ff0 | label/parent search: for kind 1 walks out of block (0x47) items up the tree; returns the label number at +0xc when mask bit 0 is set, or the label of a goto (0x51) target when mask bit 1 is set |
| 515 | 0x203 | 0x1802318a5 | FUN_18010fba0 | print an item reference: "(none)", expression via the ctree printers (FUN_180190000/FUN_1801900a0), lvar name via context+0x540, "(func)", or a comment token (0x41..0x4c: "(", "asm", "else", "do", ";", "{", "}", ")", ":", "/*pre*/", "/*post*/", "try") |
| 516 | 0x204 | 0x1802318b7 | FUN_18010de30 | dstr version of 0x203: formats into the rotating 10-slot temp ring (module_data+0x400+0x180, 0x18-byte entries), returns the C string, empty-string sentinel DAT_1802d3755 |
| 517 | 0x205 | 0x1802318c8 | FUN_180224e80 -> FUN_1801808d0 | calculate the type of a cexpr recursively: normalizes ops (0x11/0x12 swap, 0x16..0x1f via FUN_18018b9c0), flattens comma (0x31), for calls (0x3d) resolves the call type into +0x30 (FUN_18017b0e0) and recurses into both operands; trap 0xc4ca on null |
| 518 | 0x206 | 0x1802318e4 | FUN_180183250 | construct an empty block statement: 0x20-byte citem `{ea=-1, op=0x47, +0xc=-1, payload=empty list head (0x18, self-linked)}` |
| 519 | 0x207 | 0x1802318f1 | FUN_1801854f0 | construct a `cot_helper` expression: qvsnprintf the text, allocate a 0x40 cexpr `{ea=-1, op=0x44, +0xc=-1, qstrdup(text) +0x18, tinfo +0x30, flags +0x38 with bit 3 from param_1}` |

API area: ctree expression items and item references - expression compares, item
type/offset resolution, item accessors, printing, type calculation, item construction.
Cross-link: F489 family 44 documents the same kind of tagged-text item reference from the
UI side; FUN_1801892b0 is the cexpr comparator used by family 37's full citem compare.
Traps: 0xc392, 0xc393, 0xc394, 0xc395, 0xc396, 0xc397, 0xc4ca, 0xc771-0xc775.

---

## Family 41 - ops 0x215..0x221 - cfunc/view state interface (part 2)

Purpose (inferred, strong): methods of the same 0xe0-byte ctree/view state object documented
for family 43 in F489: `mba_t` at +8, the function's ctree body at +0x10, the owning global
hexrays context at +0xd8 (taken from mba+0x558). This slice covers the ctree build/refresh
driver, prototype/body printing, label checking, type reconstruction and map accessors.
Sources: `dll_0x180176c10_180176c10.c`, `dll_0x1802138e0_1802138e0.c`,
`dll_0x1801926a0_1801926a0.c`, `dll_0x180192ab0_180192ab0.c`,
`dll_0x18023de20_18023de20.c`, `dll_0x18018a440_18018a440.c`,
`dll_0x18018baf0_18018baf0.c`, `dll_0x18018aeb0_18018aeb0.c`,
`dll_0x18018c400_18018c400.c`, `dll_0x18018af80_18018af80.c`,
`dll_0x1801ff3a0_1801ff3a0.c`, `dll_0x1801ff570_1801ff570.c`
(dispatcher lines 2894-2934).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 533 | 0x215 | 0x180231ac0 | FUN_180224e80 -> FUN_1801ff3a0 | register a ctree visitor (vtable PTR_LAB_1802e06d0, event 0x75) on the ctx+0x70 service object (FUN_1801ff170) |
| 534 | 0x216 | 0x180231adc | FUN_180176c10 | main ctree build/refresh driver: runs microcode passes on the mba (+8), builds the tree (FUN_180178930), iterates optimization up to 10 rounds until no change, updates labels/flags, then final cleanup and label check |
| 535 | 0x217 | 0x180231aea | FUN_1802138e0 | label checker: walks the ctree collecting defined and used label numbers, cross-checks them, reports "UNUSED LABEL %d"; traps 0xc626 / 0xc628 / 0xc629 |
| 536 | 0x218 | 0x180231b01 | FUN_1801926a0 | print the function prototype: reconstruct the type (FUN_18023de20), strip a trailing " const", print via print_tinfo (flags 0,8,0x28,0x200) or "int %s(...)", then FUN_18018ea00(printer, style 0x17/0x21/0x12) |
| 537 | 0x219 | 0x180231b13 | FUN_180192ab0 | print the function body: sets up a printer visitor on the view, walks the ctree (+0x10), emits statements via FUN_180192ce0 / FUN_1801910d0 / FUN_180192330 with braces (0x46/0x47) |
| 538 | 0x21a | 0x180231b25 | FUN_18023de20 | reconstruct and verify the function's tinfo from the mba argument details (FUN_18023d9e0 -> create_tinfo(0xc,0xc) -> verify_tinfo); returns false on failure |
| 539 | 0x21b | 0x180231b3f | inline | accessor: `mba(+8) + 0x1b0` - the lvar array base |
| 540 | 0x21c | 0x180231b53 | inline | copies field +0x50 of the other object's mba into `*param_2` |
| 541 | 0x21d | 0x180231b6b | FUN_18018a440 | visitor-based ctree search by index: walks the tree with a visitor carrying the index (vtable PTR_FUN_1802decb0), returns the found item pointer or 0 |
| 542 | 0x21e | 0x180231b80 | FUN_18018baf0 | ctree cleanup: collects labels with a visitor (vtable PTR_FUN_1802ded28), then removes empty statements (0x46) that follow blocks (0x47) and clears label numbers (sets +0xc = -1); trap 0xcd4e if a listed node is not found |
| 543 | 0x21f | 0x180231b8e | FUN_18018aeb0 | label-map lookup by key `{ea, label}`: marks the entry used (+0x40 = 1, mode 0 only), returns its name pointer (+0x28) or the empty string; trap 0xc396 for a bad mode |
| 544 | 0x220 | 0x180231ba7 | FUN_18018c400 | set/remove a user label name for key `{ea, label}` in the +0x48 map (find-or-insert FUN_180186930, erase FUN_180189e90), then notifies event 0x73 |
| 545 | 0x221 | 0x180231bbd | FUN_18018af80 | lookup key `{ea, label}` in the +0x58 map and return the int value stored at node+0x28 |

API area: the ctree/view state object - tree rebuild, printing, label bookkeeping, type
retrieval, user-label map. Traps: 0xc4ca, 0xc626, 0xc628, 0xc629, 0xc396, 0xcd4e.

---

## Family 42 - ops 0x222..0x22e - cfunc/view state interface (part 3)

Purpose (inferred, strong): more methods of the same view state object as family 41
(mba +8, ctx +0xd8): the user comment/label/numform maps, printer callback registration,
and the parser that turns the tagged pseudocode text back into item references. Sources:
`dll_0x18018c5c0_18018c5c0.c`, `dll_0x18018b0e0_18018b0e0.c`,
`dll_0x180189850_180189850.c`, `dll_0x18018afe0_18018afe0.c`,
`dll_0x18018c750_18018c750.c`, `dll_0x1801ff670_1801ff670.c`,
`dll_0x1801ff480_1801ff480.c`, `dll_0x1801ffb40_1801ffb40.c`,
`dll_0x1801ff530_1801ff530.c`, `dll_0x1801ffb80_1801ffb80.c`,
`dll_0x180259050_180259050.c`, `dll_0x18018ad20_18018ad20.c`
(dispatcher lines 2935-2979).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 546 | 0x222 | 0x180231bcf | FUN_18018c5c0 | set/erase an int value for key `{ea, label}` in the +0x58 map: 0 erases an existing entry (FUN_1800b40a0), non-zero finds-or-inserts (FUN_1800adcb0) and stores at node+0x28 |
| 547 | 0x223 | 0x180231be5 | FUN_18018b0e0 | predicate: true if the +0x48 map has any entry whose +0x40 byte is 0 (an unvisited entry) |
| 548 | 0x224 | 0x180231bf7 | FUN_180189850 | erase every +0x48-map entry whose +0x40 byte is 0, returns the count difference (number erased) |
| 549 | 0x225 | 0x180231c05 | FUN_18018afe0 | lookup ea in the +0x60 map; if found copies the qstring at node+0x20 into param_3 and returns 1 |
| 550 | 0x226 | 0x180231c1f | FUN_18018c750 | set/erase the qstring for an ea key in the +0x60 map: empty string erases (FUN_1800f36b0), otherwise insert/update via FUN_1800f1b00 |
| 551 | 0x227 | 0x180231c35 | FUN_1801ff670 | register printer callback op 0x6c (vtable PTR_LAB_1802e0568) through FUN_1801ff570 |
| 552 | 0x228 | 0x180231c58 | FUN_1801ff480 | register printer callback op 0x63 (vtable PTR_LAB_1802e0580) |
| 553 | 0x229 | 0x180231c78 | FUN_1801ffb40 | register printer callback op 0x66 (vtable PTR_LAB_1802e05e8) |
| 554 | 0x22a | 0x180231c98 | FUN_1801ff530 | register printer callback op 0x69 (vtable PTR_LAB_1802e0600) |
| 555 | 0x22b | 0x180231cb8 | FUN_1801ffb80 | register printer callback op 0x75 (vtable PTR_LAB_1802e06d0) |
| 556 | 0x22c | 0x180231cd8 | FUN_180259050 | parse a tagged text buffer and resolve embedded address tags: 0xc0000000-masked; tag 0 -> citem index into the view array at +0xa0 (count +0xa8) via FUN_1802588a0; tag 0x40000000 -> lvar index into mba+0x1b0 (0x68-byte records) via FUN_180259c00; fills out records `{kind, ptr, ...}`; traps 0xc511-0xc517, 0xc772-0xc775 |
| 557 | 0x22d | 0x180231d12 | inline | accessor: `mba(+8) + 0x2d8` |
| 558 | 0x22e | 0x180231d26 | FUN_18018ad20 | accessor: runs FUN_180252460() then returns view+0x70 |

API area: view state maps and the pseudocode-text <-> item mapping. Cross-link: F489
families 43/44 document the same view object and the location/cursor side; F492 family 46
covers the type-editor widget actions. Traps: 0xc511-0xc517, 0xc772-0xc775.

---

## Cross-family observations

- **One object class behind families 41, 42 and 43.** All three read `mba_t` at +8 and the
  owning hexrays context at +0xd8 (context itself found at mba+0x558). The maps at +0x48,
  +0x58, +0x60, the citem pointer array at +0xa0/+0xa8, and the accessors +0x70/+0x78 are
  fields of that object (a `cfunc_t`/`vcfunc_t`-style view state; exact SDK class name not
  provable from the binary).
- **Tagged-reference encoding** (observed in family 42 m10 and its helpers): the top two
  bits of a 32-bit tag select the namespace - 0 = ctree item (index into view+0xa0),
  0x40000000 = lvar (index into mba+0x1b0), 0x80000000 = other index space. This is the
  same encoding family 44 (F489) and family 43 use for text <-> item mapping.
- **Two-layer ctree model confirmed**: cexpr compare (FUN_1801892b0) covers 0..0x45;
  cinsn compare (FUN_180188c60) covers 0x46..0x54; family 37 is the cinsn value-semantics
  interface and family 39 the cexpr/item interface.
- The ctx+0x70 service object (`FUN_180224e80`) is the printer/cache manager shared by
  families 39 (m10), 41 (m0) and 42 (m5-m9); its printer sub-object is at +0x60 and its
  netnode-backed cache at +0x458/+0x460.
- Trap codes seen in these four families: 0xc38d, 0xc390, 0xc392-0xc397, 0xc4ca, 0xc626,
  0xc628, 0xc629, 0xc511-0xc517, 0xc771-0xc775, 0xcd4e.

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w11\decomp\dll_0x18022da10_18022da10.c` - dispatcher (625 cases)
- `C:\Users\palaa\code\zerg-work\hexapi-w11\decomp\` - 48 handler callees + 8 second-level
  callees (`FUN_1801892b0`, `FUN_180188870`, `FUN_1801900a0`, `FUN_180190000`,
  `FUN_180186140`, `FUN_180012840`, `FUN_1801864f0`, `FUN_180185fa0`, `FUN_1802588a0`,
  `FUN_180259c00`, `FUN_1801ff570`, `FUN_180187250`)
- `C:\Users\palaa\code\zerg-work\hexapi-w11\project` - private Ghidra project `hexw11`
- `C:\Users\palaa\code\zerg-work\hexapi-w11\parse_families.py` - dispatcher block parser used to select the families
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler addresses above)
