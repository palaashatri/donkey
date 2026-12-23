# hexapi-w2 findings - deeper characterization of hexdsp opcode families

Worker: hexapi-w2 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w2\project`,
ONE import of hexx64.dll with `-noanalysis`, full auto-analysis (121 s, 8 GB heap), then
`DecompileSelected.java` in two passes: the dispatcher `FUN_18022da10` plus 43 callees.
All decompiled `.c` files cited live under `C:\Users\palaa\code\zerg-work\hexapi-w2\decomp\`.
Opcode -> handler addresses are taken from `ida-re\evidence\hexdispatch-w2-opcode-map.txt`
(F402's decoded table at 0x180232560).

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the
listing / decompiled code; "inferred" = interpretation from the surrounding evidence.
The dispatcher (`dll_0x18022da10_18022da10.c`) is one huge switch; opcode = 13*family +
method, so each family below is a 13-method interface (F402).

Families chosen: **18, 21, 24, 30, 35** - five complete families (all 13 methods
present) whose opcodes are disjoint from the 26 opcodes already characterized in F402.
For each family at least six methods were decompiled; the tables below give all 13.

---

## Family 18 - ops 0xea..0xf6 - interval/range vector ("range set") interface

Purpose (inferred, strong): an address-range set - a sorted vector of 16-byte
`{start, length}` intervals with set-style operations, length, containment search,
comparison and printing. Sources: `dll_0x18020bd50_18020bd50.c`,
`dll_0x18020b5f0_18020b5f0.c`, `dll_0x18020b110_18020b110.c`,
`dll_0x18020b070_18020b070.c`, `dll_0x18020b7f0_18020b7f0.c`,
`dll_0x18020b9e0_18020b9e0.c`, `dll_0x18020b000_18020b000.c`,
`dll_0x18020b540_18020b540.c`, `dll_0x1801101c0_1801101c0.c`,
`dll_0x18010e060_18010e060.c` (dispatcher lines 1780-1826).

Element layout (observed): `{qword start, qword length}`; the key of an interval is
`start + length` (end), used by the binary searches; `{0,0}` is handled as a
full-address-space sentinel (start+len wraps to 0).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 234 | 0xea | 0x18022fcde | FUN_18020bd50 | `sub`: subtracts param_3's range vector from param_2's in place, splitting/merging ranges, returns bool |
| 235 | 0xeb | 0x18022fd09 | FUN_18020b5f0 | `includes`: true if every range of param_3 is covered by param_2 (binary search per range) |
| 236 | 0xec | 0x18022fd8e | FUN_1801101c0 | `print`: formats the ranges comma-separated into a qstring (param_3) |
| 237 | 0xed | 0x18022fda0 | FUN_18010e060 | `dstr`: same text into a rotating 10-slot temp buffer, returns `const char *` (empty string sentinel DAT_1802d3755) |
| 238 | 0xee | 0x18022fcf4 | FUN_18020b110 | `length`: sum of all interval lengths |
| 239 | 0xef | 0x18022fd1f | FUN_18020b540 | `has`: true if the query interval is contained; optional strict check via FUN_180133870 |
| 240 | 0xf0 | 0x18022fd3a | FUN_18020b070 | `find_range(ea)`: binary search for the interval containing ea, returns bool |
| 241 | 0xf1 | 0x18022fd50 | FUN_18020b7f0 | `has_common`: true if the two range vectors overlap anywhere |
| 242 | 0xf2 | 0x18022fd66 | FUN_18020b9e0 | combines param_3 into param_2 in place with range splitting / re-insertion of remainders (set combine; exact add-vs-intersect not conclusively identified) |
| 243 | 0xf3 | 0x18022fd7c | FUN_18020b000 | `compare`: lexicographic comparison of the two interval vectors (start then length) |
| 244 | 0xf4 | 0x18022fdb1 | FUN_1800020f0 | small helper (not decompiled) |
| 245 | 0xf5 | 0x18022fdc3 | FUN_18010e6d0 | small accessor (not decompiled) |
| 246 | 0xf6 | 0x18022fdd4 | FUN_180095080 | 3-argument helper (not decompiled) |

API area: generic container/utility - the decompiler's own interval set used by later
families (e.g. the type-record compare at 0x138 calls it through FUN_18009ab20, and
microcode code at 0x18a/0x18b uses 0xea through FUN_18020bd50).

---

## Family 21 - ops 0x111..0x11d - tagged variant value container

Purpose (inferred, strong): a heap-owned tagged variant (16 tags) used as a generic
value container. Header = `{u8 tag, u8, u16, u32, payload ptr at +8}`. Tags observed
with their payloads: 2 (0x20 bytes), 3/0xb (C string, qstrdup), 4 (0x50-byte object
holding three nested variants), 5 (0x10), 8 (0x138-byte object), 9 (0x18), 0xa
(recursive variant), 0xc (vector of 0x18 elements + sub-object at +0x18), 0xd
(0x14-byte floating value), 0xe (two recursive variants), 0xf (lvar-like record:
argloc at +0, ea at +0x10, qstring at +0x18, tinfo at +0x30). Sources:
`dll_0x18009acc0_18009acc0.c`, `dll_0x180098330_180098330.c`,
`dll_0x1800abc60_1800abc60.c`, `dll_0x18009de20_18009de20.c`,
`dll_0x18009be60_18009be60.c`, `dll_0x18009c690_18009c690.c`,
`dll_0x1800a5200_1800a5200.c` (dispatcher lines 1930-1977).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 273 | 0x111 | 0x18023001d | FUN_18009acc0 | copy ctor: clones header and per-tag payload (qstrdup, recursive copies, vector clone, argloc/qstring/tinfo for 0xf) |
| 274 | 0x112 | 0x18023002f | FUN_180098330 | operator=: clears destination, deep-copies, returns destination |
| 275 | 0x113 | 0x180230044 | FUN_1800abc60 | swap: exchanges the 16-byte header and payload pointer |
| 276 | 0x114 | 0x180230056 | FUN_18009de20 | dtor/clear: per-tag destroy (frees strings/vectors, recursive dtor, clear_tinfo_t + cleanup_argloc for 0xf), resets header |
| 277 | 0x115 | 0x180230064 | FUN_180112570 | method (not decompiled) |
| 278 | 0x116 | 0x18023007a | FUN_18010e600 | temp-string accessor (dstr-style; same ring-buffer pattern as 0xed) |
| 279 | 0x117 | 0x18023008b | FUN_18009be60 | resolves a ctree item / address to a variant: tag 1 + address, or tag 6 + segment bit mask; uses ctx +0x520/+0x558/+0x560 |
| 280 | 0x118 | 0x1802300a9 | FUN_18009bda0 | method (not decompiled) |
| 281 | 0x119 | 0x1802300c7 | FUN_18009c840 | method (not decompiled) |
| 282 | 0x11a | 0x1802300e1 | FUN_18009c690 | builds tag 0xf (lvar) from (ea, name, tinfo*, argloc*): copies argloc kind 2, name and type; traps 0xc92b for other argloc kinds |
| 283 | 0x11b | 0x18023012a | FUN_18009bc90 | method (not decompiled) |
| 284 | 0x11c | 0x18023013c | FUN_1800a5590 | method (not decompiled) |
| 285 | 0x11d | 0x180230174 | FUN_1800a5200 | parses a floating constant from a byte buffer (reverse for negative size, `cpu2ieee`), stores tag 0xd `{double words, int size}` |

API area: generic value/type container - value semantics (copy/assign/swap/clear),
print, and constructors for lvar and floating-point values. Methods 0x111-0x114 are
exactly a C++ copy constructor / assignment / swap / destructor quad.

---

## Family 24 - ops 0x138..0x144 - type detail records (tinfo + argloc)

Purpose (inferred, strong): the type-details interface. It marshals `tinfo_t` into and
back from a counted record object and compares/prints such records. Record layout
observed: `{+0: range start, +0x14: kind, +0x18: vector of 0x50-byte entries,
+0x48: tinfo_t, +0x50: argloc_t, +0x118: flags, +0x120/+0x128: second vector}`; each
0x50-byte entry = `{argloc at 0, qstring name at +0x10, tinfo at +0x40, flags at +0x48}`
- the same layout `get_tinfo_details`/`create_tinfo` exchange with type code 0xc
(function-argument-style details). Sources: `dll_0x180220650_180220650.c`,
`dll_0x1802225b0_1802225b0.c`, `dll_0x18021e710_18021e710.c`,
`dll_0x18021ce20_18021ce20.c`, `dll_0x18021fb10_18021fb10.c`,
`dll_0x180112850_180112850.c`, `dll_0x18009aa10_18009aa10.c`,
`dll_0x18009ab20_18009ab20.c` (dispatcher lines 2104-2147).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 312 | 0x138 | 0x180230500 | FUN_180220650 | full lexicographic compare of two records: kind, start, member vector (0x50 entries), second vector (0x10 entries), tinfo (`lexcompare_tinfo`), two range sets, trailing sub-object |
| 313 | 0x139 | 0x180230512 | FUN_1802225b0 | decode: `get_tinfo_details(tif, 0xc, ...)` then fills the record (member count, per-entry size/name/type/argloc, kind, argloc, tinfo, flag bits) |
| 314 | 0x13a | 0x180230528 | FUN_18021e710 | encode: rebuilds a tinfo from the record with `create_tinfo(...,0xc,0xc,...)`, `set_tinfo_attrs`, `verify_tinfo` (trap 0xc5e1 on failure) |
| 315 | 0x13b | 0x180230555 | FUN_180110e40 | method (not decompiled) |
| 316 | 0x13c | 0x18023056f | FUN_18010e310 | dstr: prints the record via a temp ring buffer |
| 317 | 0x13d | 0x180230580 | FUN_18009aa10 | compare of nested vectors (vector of triples, then an int vector) |
| 318 | 0x13e | 0x180230592 | FUN_180110ec0 | method (not decompiled) |
| 319 | 0x13f | 0x1802305a4 | FUN_18010e3e0 | temp-string accessor |
| 320 | 0x140 | 0x1802305b5 | FUN_18021ce20 | intersect two `{start,len,kind}` ranges in place; trap 0xcaaa on kind mismatch; returns 1 if changed |
| 321 | 0x141 | 0x1802305cb | FUN_18021fb10 | writes the intersection of two ranges into param_2 and returns its length; trap 0xcaab on kind mismatch |
| 322 | 0x142 | 0x1802305e4 | FUN_180112850 | print: formats the record's tinfo into a qstring (FUN_180220a00 + FUN_180111a00) |
| 323 | 0x143 | 0x1802305f6 | FUN_18010e870 | temp-string accessor |
| 324 | 0x144 | 0x180230607 | FUN_180085cd0 | method (not decompiled) |

API area: type queries / type details - `tinfo_t` decomposition into named argument
records with arglocs, re-synthesis, comparison and printing.

---

## Family 30 - ops 0x186..0x192 - microcode function (mba_t) interface

Purpose (inferred, strong): operations on the microcode representation of one
function (`mba_t`): stack-location computation, counter/registration bookkeeping,
block-level analysis, a full microcode pass, lvar preallocation, message/dump
output. Evidence for mba_t: the same object also feeds
`FUN_1800053f0(mba, flag, "phase name")` strings ("before prealloc_lvars",
"after alloc_lvar", "gen_jnz_assertions"), a block linked list at +0x208 with the
block array at +0x210 and count at +0x40, and lvar/microcode fields. Sources:
`dll_0x18011f220_18011f220.c`, `dll_0x1802231c0_1802231c0.c`,
`dll_0x1801243c0_1801243c0.c`, `dll_0x180222340_180222340.c`,
`dll_0x1800b9610_1800b9610.c`, `dll_0x1800af6d0_1800af6d0.c`,
`dll_0x18013e500_18013e500.c`, `dll_0x1801149e0_1801149e0.c`
(dispatcher lines 2383-2423).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 390 | 0x186 | 0x180230d65 | FUN_18011f220 | computes a stack argloc for a variable from mba stack fields (+0x74/+0x88), copies it to the output, cleans the temp |
| 391 | 0x187 | 0x180230da0 | FUN_1802231c0 | resets mba state: +0x1e8 = -1, frees the +0x1f0 vector, clears the global registration at ctx+0x540 |
| 392 | 0x188 | 0x180230dae | FUN_1801243c0 | returns the func_t for the mba entry ea (+0x28), or the cached pointer at +8 unless flag 0x4000 is set |
| 393 | 0x189 | 0x180230dbf | FUN_180222340 | monotonic counter update at +0x138/+0x13c plus a callback `FUN_180227fe0(ctx, 0x74, mba, ...)` |
| 394 | 0x18a | 0x180230dd1 | FUN_1800b9610 | block/instruction-level analysis on the mba: walks blocks, operand flags, switch info; traps 0xc504/0xcdef |
| 395 | 0x18b | 0x180230de3 | FUN_1800af6d0 | a complete microcode pass: rewrites conditional jumps into assertions ("gen_jnz_assertions"), sets mba flag 0x800 |
| 396 | 0x18c | 0x180230df1 | FUN_1800055a0 | method (not decompiled) |
| 397 | 0x18d | 0x180230e02 | FUN_180076440 | method (not decompiled) |
| 398 | 0x18e | 0x180230e14 | FUN_1800b8ea0 | method (not decompiled) |
| 399 | 0x18f | 0x180230e22 | FUN_18013e500 | lvar preallocation phase: "before prealloc_lvars" ... "after alloc_lvar", calls sub-phases, sets flag 0x80000 |
| 400 | 0x190 | 0x180230e30 | FUN_18010e960 | temp-string accessor |
| 401 | 0x191 | 0x180230e3e | FUN_1801149e0 | printf-style message: formats via qvsnprintf and, under a debugger, dumps to `b%05dd%03d.dmp` |
| 402 | 0x192 | 0x180230e59 | FUN_180110290 | dumps the mba through a printer object (called by 0x191) |

API area: microcode / mba (flow graph, blocks, lvars, passes, debug output).

---

## Family 35 - ops 0x1c7..0x1d3 - ctree item and ctree visitor interface

Purpose (inferred, strong): the ctree (`citem_t`/`cexpr_t`/`cinsn_t`) interface: a
recursive visitor, item deep copy / move / destructor, and comparison. Evidence:
`FUN_180186c60` switches on the citem op field (offset +8, values 0..0x54 = the
cexpr/cinsn opcode space) and recurses into children at +0x18/+0x20/+0x28/+0x40...,
calling virtual slots of a visitor object (`*(*visitor + 8/0x10/0x18/0x20)`);
`FUN_180187250`/`FUN_180188100` are the matching copy ctor/dtor for the same op set,
with `tinfo_t` at +0x30 of every item. Sources: `dll_0x180186c60_180186c60.c`,
`dll_0x1801871b0_1801871b0.c`, `dll_0x1801ad2d0_1801ad2d0.c`,
`dll_0x1801a75b0_1801a75b0.c`, `dll_0x18018a5f0_18018a5f0.c`,
`dll_0x180187250_180187250.c`, `dll_0x180188100_180188100.c`,
`dll_0x18018bcd0_18018bcd0.c` (dispatcher lines 2618-2661).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 455 | 0x1c7 | 0x1802317de | FUN_180186c60 | recursive ctree walk: dispatch on item op, recurse into children, call visitor vtable slots, maintain the parent stack |
| 456 | 0x1c8 | 0x1802317f4 | FUN_1801871b0 | builds a default visitor (vtable PTR_FUN_1802deb48) and applies it to the item, then destroys it |
| 457 | 0x1c9 | 0x18023180a | FUN_1801ad2d0 | walks the parent stack top-down: prunes (op 0x30), retypes via FUN_1801a5a00, updates via FUN_18017afb0 |
| 458 | 0x1ca | 0x180231827 | FUN_1801a75b0 | type propagation from a parent item into an expression: reads tinfo properties/size, adjusts pointers/arrays with FUN_18021de00 |
| 459 | 0x1cb | 0x18023138b | FUN_180188fa0 | compares two citems as `{ea, op(int)}` pairs |
| 460 | 0x1cc | 0x18023139d | FUN_1801a84d0 | method (not decompiled) |
| 461 | 0x1cd | 0x1802313b3 | FUN_1801a8660 | method (not decompiled) |
| 462 | 0x1ce | 0x1802313c5 | FUN_18018a5f0 | constructs a find-visitor (vtable PTR_FUN_1802debe8) with a target item, walks the tree, returns the match |
| 463 | 0x1cf | 0x1802313da | FUN_18018a290 | method (not decompiled) |
| 464 | 0x1d0 | 0x1802313ef | FUN_180187250 | deep copy ctor of a citem: switch on op, allocates and copies children, copies tinfo (+0x30); traps 0xc38e |
| 465 | 0x1d1 | 0x180231404 | FUN_180188b50 | wrapper for FUN_1801892b0(item, param, 0) |
| 466 | 0x1d2 | 0x180231416 | FUN_18018bcd0 | move/swap of two citems then destroys the source; traps 0xc38c |
| 467 | 0x1d3 | 0x180231428 | FUN_180188100 | dtor of a citem: switch on op, recursively frees children, clears tinfo; traps 0xc38f |

API area: expression/statement tree (ctree) - visitor traversal, type propagation,
item value semantics.

---

## Cross-family observations

- The three "temp string" methods (family 18 op 0xed, family 24 ops 0x13c/0x13f/0x143,
  family 30 op 0x190) share one helper shape: take a rotating ring of 10 entries at
  `module_data+0x400+0x180` (0x18 bytes each), format into a temporary qstring and
  return its C string (or the empty-string constant DAT_1802d3755). This is the
  decompiler's `dstr()`-style "return const char*" implementation.
- The `.dmp` writer in family 30 (0x191) and the mba dump printer (0x192) are the same
  debug-output path: message text first, then an optional full microcode dump.
- Trap codes seen in these five families: 0xc92b (family 21 / 0x11a),
  0xcaaa + 0xcaab (family 24 / 0x140, 0x141), 0xc5e1 (family 24 / 0x13a),
  0xc504 + 0xc4b4 + 0xcdef (family 30), 0xc38e + 0xc38c + 0xc38f + 0xc391 (family 35).
- All five families are complete (no epilogue entries) and share no handler with the
  already-characterized opcodes of F402; the recurring cross-family methods (op % 13
  = 1/4/5/10/12) only appear in the low families 0-9 and do not occur here except for
  the generic method-10 string accessor pattern noted above.

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w2\decomp\dll_0x18022da10_18022da10.c` - dispatcher (625 cases)
- 43 callee `.c` files in the same directory (family 18: 10, family 21: 7,
  family 24: 9, family 30: 8, family 35: 9)
- `C:\Users\palaa\code\zerg-work\hexapi-w2\project` - private Ghidra project
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler addresses above)
