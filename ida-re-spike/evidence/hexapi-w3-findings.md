# hexapi-w3 findings - four more hexdsp opcode families characterized

Worker: hexapi-w3 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, 3,557,376 bytes, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w3\project`,
ONE import of hexx64.dll with `-noanalysis`, full auto-analysis (126 s, 8 GB heap), then
`DecompileSelected.java` in three passes: the dispatcher `FUN_18022da10`, the 52 handler
blocks of the four families, and 61 distinct callees. All decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexapi-w3\decomp\`.
Opcode -> handler addresses are taken from `ida-re\evidence\hexdispatch-w2-opcode-map.txt`
(F402's decoded table at 0x180232560).

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the listing /
decompiled code; "inferred" = interpretation from the surrounding evidence.
The dispatcher is one huge switch; opcode = 13*family + method (F402), so each family is a
13-method interface. Handler blocks live inside `FUN_18022da10` itself (the table targets
are basic blocks of the dispatcher function); the "impl callee" column names what each block
calls.

Families chosen: **14, 16, 17, 19** - four complete families (all 13 methods present, no
epilogue entries) whose opcodes are disjoint from the opcodes already characterized in
F402 (0x00-0x08, 0x0c, 0x80-0x83, 0x88, 0x8e, 0x93, 0x94, 0xa4, 0xaa, 0xcb, 0xcc,
0x26e-0x271, 0x273) and from the families characterized in F443 (18, 21, 24, 30, 35).

---

## Family 14 - ops 0xb6..0xc2 - argument-location (argloc) / lvar-lookup interface

Purpose (inferred, strong): the `argloc_t` side of the type system - validating and storing
type+argloc records, iterating the arglocs of a type with a visitor, computing gaps into a
range set, and searching lvar/argument vectors (0x60- and 0x68-byte records) by name or
overlap. Evidence: direct calls to `for_all_arglocs`, `calc_tinfo_gaps`, `copy_argloc`,
`cleanup_argloc`, `verify_tinfo`, `get_tinfo_property`, `get_tinfo_size`, `lexcompare_tinfo`,
`copy_tinfo_t`, `clear_tinfo_t`; the ctx object carries `{+0x18 flags, +0x50 tinfo_t,
+0x58 size, +0x520 a range set, +0x540 ...}`. Sources: `dll_0x18013db00_18013db00.c`,
`dll_0x180142f70_180142f70.c`, `dll_0x1801432c0_1801432c0.c`, `dll_0x18011af80_18011af80.c`,
`dll_0x18011afc0_18011afc0.c`, `dll_0x18016e930_18016e930.c`, `dll_0x180140d40_180140d40.c`,
`dll_0x180140ca0_180140ca0.c`, `dll_0x1801ff2b0_1801ff2b0.c`, `dll_0x1801ff6c0_1801ff6c0.c`,
`dll_0x1801f8ef0_1801f8ef0.c`, `dll_0x18015c630_18015c630.c`, `dll_0x18015bdc0_18015bdc0.c`
(dispatcher lines 1575-1631).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 182 | 0xb6 | 0x18022f793 | FUN_18013db00 -> FUN_18013db20 | validates a tinfo (`verify_tinfo`) and tests it against the ctx's current type: excludes void-ish types (property nibble 0xb/0xc/1) and compares `lexcompare_tinfo` with ctx+0x50; traps 0xcb3d on a null type byte |
| 183 | 0xb7 | 0x18022f7c0 | FUN_180142f70 | if the 0xb6 validation passes, `copy_tinfo_t(ctx+0x50, tif)` + `get_tinfo_size` into ctx+0x58 (FUN_180141150); otherwise returns 0 or traps 0xc48e unless a "no-error" flag is set |
| 184 | 0xb8 | 0x18022f7ed | FUN_1801432c0 -> FUN_180143060 | locates a type for an argument (FUN_180141240), validates it, stores the accepted tinfo into ctx+0x50, sets ctx+0x58 = param_3, returns 1/0 |
| 185 | 0xb9 | 0x18022f818 | FUN_18011af80 | iterates the arglocs of a type with `for_all_arglocs` using the ctx range state; calls FUN_18011b100(ctx, tif, ctx+0x58, *(obj+0x520), gaps-or-NULL) |
| 186 | 0xba | 0x18022f833 | FUN_18011afc0 | same as 0xb9 but the extra range set comes from `*(*(param_2+0x60)+0x580)` |
| 187 | 0xbb | 0x18022f85c | FUN_18016e930 | scans a vector of 0x68-byte lvar records, skips kinds 3/4, calls FUN_18011bf00(rec, obj, tif, n, rec[0x16], 0, 0); returns the matching index or -1 |
| 188 | 0xbc | 0x18022f883 | thunk_FUN_180140d40 | linear search of the same 0x68-byte vector: match on field +0x10, then FUN_18011e490 (normalizes argloc kind 2, compares via FUN_18011c190); returns the record pointer or 0 |
| 189 | 0xbd | 0x18022f898 | FUN_180140ca0 | indexed search: skips records whose +0x5c field differs from param_4 (when != -1), tests overlap with FUN_18011b260(rec, rec[0x16], arg, n); returns the index or -1 |
| 190 | 0xbe | 0x18022f8b2 | FUN_1801ff2b0 | netnode-backed visitor: builds a functor with tag 0x76, fetches the blob through FUN_1801ff170 (netnode_qgetblob), invokes the callback; returns bool |
| 191 | 0xbf | 0x18022f8d6 | FUN_1801ff6c0 | same visitor but writes the result back (FUN_1801ff570 + FUN_1800bd230) |
| 192 | 0xc0 | 0x18022f8f6 | FUN_1801f8ef0 | visitor with a caller-supplied functor (vtable slot +8); on success writes back and calls FUN_1800b8480; deep-cleans its temporaries (0x60-byte records) |
| 193 | 0xc1 | 0x18022f91a | FUN_18015c630 | wrapper: builds functor object PTR_FUN_1802de518 {param_4, param_3} and calls FUN_1801f8ef0 |
| 194 | 0xc2 | 0x18022f945 | FUN_18015bdc0 | resolves an argument/lvar by NAME: searches the 0x60-byte argument records (name at +0x18, ea at +0x10) then the mba lvar vector at `*(mba+8)+0x1b0` (0x68-byte records, name at +0x20); on a match copies argloc + ea into param_2 and returns 1 |

API area: lvar handling / type-location (argloc) queries. Traps seen: 0xcb3d, 0xc48e,
0xc5e3, 0xc5e4, 0xc960, 0xca09.

---

## Family 16 - ops 0xd0..0xdc - bitvector (bitset) low-level operations

Purpose (inferred, strong): the `bitvector_t` primitive - an object `{qword *words,
qword size_bits}` (capacity implicit; words are 64-bit). Methods are in-place mutators and
predicates; all return "changed"/"result" in the low byte. Sources:
`dll_0x180002460_180002460.c`, `dll_0x1800024d0_1800024d0.c`,
`dll_0x180002390_180002390.c`, `dll_0x180001980_180001980.c`,
`dll_0x180002260_180002260.c`, `dll_0x180001e20_180001e20.c`,
`dll_0x180001e50_180001e50.c`, `dll_0x180001ea0_180001ea0.c`,
`dll_0x18010dac0_18010dac0.c`, `dll_0x180001a20_180001a20.c`,
`dll_0x180001920_180001920.c`, `dll_0x1800018e0_1800018e0.c`,
`dll_0x1800020b0_1800020b0.c` (dispatcher lines 1685-1731).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 208 | 0xd0 | 0x18022faba | FUN_180002460 | clear bit n; returns 1 if it was set (and shrinks the size via FUN_1800025a0); traps 0xc48a for n < 0 |
| 209 | 0xd1 | 0x18022fad0 | FUN_1800024d0 | clear the range [start, start+n); returns whether any bit was cleared |
| 210 | 0xd2 | 0x18022faea | FUN_180002390 | `dst &= ~src` (wordwise), returns changed; trims trailing zero words |
| 211 | 0xd3 | 0x18022fb00 | FUN_180001980 | truncate to n bits (no-op returning 0 if n exceeds the current size); traps 0xc48b (n<0) / 0xc48c (unaligned size) |
| 212 | 0xd4 | 0x18022fb16 | FUN_180002260 | shift right by n bits (memmove + per-bit rewrite of the tail); traps 0xc48d |
| 213 | 0xd5 | 0x18022fb28 | FUN_180001e20 | test bit n (0 when out of range) |
| 214 | 0xd6 | 0x18022fb3e | FUN_180001e50 | test that n bits from start are all set |
| 215 | 0xd7 | 0x18022fb58 | FUN_180001ea0 | find the first set bit in [start, start+n) |
| 216 | 0xd8 | 0x18022fb72 | FUN_18010dac0 | dstr print: formats the bit vector into the rotating 10-slot temp ring (module_data+0x400+0x180) and returns the C string |
| 217 | 0xd9 | 0x18022fb83 | FUN_180001a20 | is_empty: true when every word is zero |
| 218 | 0xda | 0x18022fb95 | FUN_180001920 | count(): popcount of all set bits |
| 219 | 0xdb | 0x18022fba3 | FUN_1800018e0 | length of the run of set bits starting at n |
| 220 | 0xdc | 0x18022fbb5 | FUN_1800020b0 | scans from the top for the highest set bit (bookkeeping helper; no write-back visible) |

API area: generic container/utility - the decompiler's bitset, used by range sets, type
masks and liveness-style analyses. Traps: 0xc48a..0xc48d.

---

## Family 17 - ops 0xdd..0xe9 - bitvector setters + range-set (rangeset_t) insertion

Purpose (inferred, strong): a mixed family: methods 0xdd..0xe4 are more `bitvector_t`
operations (fill, popcount/alignment, has_common, intersect, subset, compare, find, print);
0xe5..0xe9 are the insertion side of `rangeset_t` (the same 16-byte `{start, end}` interval
vector as family 18 / F443): interval compare, add range, add range set, add the
intersection with a range, and subtract a range. Sources:
`dll_0x180001bd0_180001bd0.c`, `dll_0x180001a50_180001a50.c`,
`dll_0x180001f70_180001f70.c`, `dll_0x180001fc0_180001fc0.c`,
`dll_0x180002070_180002070.c`, `dll_0x180001840_180001840.c`,
`dll_0x180001da0_180001da0.c`, `dll_0x18010dfe0_18010dfe0.c`,
`dll_0x18020afd0_18020afd0.c`, `dll_0x18020a810_18020a810.c`,
`dll_0x18020a880_18020a880.c`, `dll_0x18020ae10_18020ae10.c`,
`dll_0x18020bcd0_18020bcd0.c` (dispatcher lines 1732-1779).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 221 | 0xdd | 0x18022fbc3 | FUN_180001bd0 | fill(n): grow to n bits and set all bits 0..n-1 (whole words via memset -1, then per-bit) |
| 222 | 0xde | 0x18022fbd5 | FUN_180001a50 | alignment/count helper: computes the popcount, walks set-bit runs and clears the bit ending each run shorter than param_3 until the count drops below param_2 (returns bool); threshold param_3 is `*(obj+0x50)` |
| 223 | 0xdf | 0x18022fbf9 | FUN_180001f70 | has_common: `(a & b) != 0` over the shorter length |
| 224 | 0xe0 | 0x18022fc0f | FUN_180001fc0 | intersect-assign: `a &= b`, truncates a to b's size, returns changed |
| 225 | 0xe1 | 0x18022fc25 | FUN_180002070 | is_subset: every bit of a is in b (`a & ~b == 0`, b must be at least as large) |
| 226 | 0xe2 | 0x18022fc3b | FUN_180001840 | compare: size first, then `memcmp` of the words (returns -1/0/1) |
| 227 | 0xe3 | 0x18022fc4d | FUN_180001da0 | find the first set bit at or after n |
| 228 | 0xe4 | 0x18022fc5f | FUN_18010dfe0 | dstr print of the bit vector (temp ring buffer, FUN_18010ff10 formatter) |
| 229 | 0xe5 | 0x18022fc70 | FUN_18020afd0 | compare two 16-byte ranges `{start, end}` by (start, end) |
| 230 | 0xe6 | 0x18022fc82 | FUN_18020a810 | add one range to a range set (empty-set special case, overflow guard, then FUN_18020ab90 insert/merge) |
| 231 | 0xe7 | 0x18022fc98 | FUN_18020a880 | add a whole range set: merge every interval of param_2, special-cases the full-address-space sentinel `{0,0}` |
| 232 | 0xe8 | 0x18022fcae | FUN_18020ae10 | add `range ∩ each interval of a range set` (walks param_2, intersects with param_3, inserts each non-empty piece) |
| 233 | 0xe9 | 0x18022fcc8 | FUN_18020bcd0 | subtract one range from a range set (empty range = clear all; else FUN_18020be60) |

API area: generic container (bit set) + address-range set maintenance. The insert/merge core
is FUN_18020ab90 (binary search by end key, coalescing of adjacent intervals).

---

## Family 19 - ops 0xf7..0x103 - type-location record print/compare + register bookkeeping

Purpose (inferred, medium): operates on a composite record `{bitvector at +0,
rangeset at +0x10}` (printed as a set of positions, compared, intersected) and on the
decompiler object's register/location model at `+0x60` (vtable object) and `+0x68`: it maps
register ids to sizes, formats register names `kr%02X_%d`, dispatches vtable methods of the
target model, and maintains two id vectors (+0x428 add/remove, +0x440 add/remove) plus a
per-register bitmap builder. Sources: `dll_0x180111a00_180111a00.c`,
`dll_0x18010e580_18010e580.c`, `dll_0x18009ab20_18009ab20.c`,
`dll_0x1800a8e70_1800a8e70.c`, `dll_0x1800a1d80_1800a1d80.c`,
`dll_0x1800c30b0_1800c30b0.c`, `dll_0x1800d1820_1800d1820.c`,
`dll_0x1800d55f0_1800d55f0.c`, `dll_0x1800d9bc0_1800d9bc0.c`,
`dll_0x18000b630_18000b630.c` (dispatcher lines 1827-1879).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 247 | 0xf7 | 0x18022fdee | FUN_180111a00 | print: formats the record into a qstring - bit set first (FUN_180002190), then `,` if non-empty, then the range set (FUN_1801101c0 = family 18 op 0xec) |
| 248 | 0xf8 | 0x18022fe00 | FUN_18010e580 | dstr of the same print (temp ring buffer) |
| 249 | 0xf9 | 0x18022fe11 | FUN_18009ab20 | compare two records: bitvector compare (FUN_180001840), and if equal the range sets at +0x10 (FUN_18020b000) |
| 250 | 0xfa | 0x18022fe23 | FUN_180224e80 | returns `&decompiler_object[0x68]` |
| 251 | 0xfb | 0x18022fe31 | FUN_180224e80 | `*(int *)(obj+0x44) <= arg` (bool) - a count/threshold compare |
| 252 | 0xfc | 0x18022fe46 | FUN_1800a8e70 | maps a register id to a size: compares the id with the target model's `+0x50`/`+0x54` register fields, returns obj fields (+8 or +0x34), else vtable slot +0xa8 |
| 253 | 0xfd | 0x18022fe5e | FUN_180224e80 | virtual call `(*(*obj+0xb0))(obj, id1, id2)` - target-model method with two int ids |
| 254 | 0xfe | 0x18022fe85 | FUN_1800a1d80 | names a location: if id < `*(obj+0x44)` call vtable +0x28; else write `kr%02X_%d` (id minus base) into the buffer and return param_4 |
| 255 | 0xff | 0x18022feb5 | FUN_1800c30b0 | add an id to the vector at `(obj+0x60)+0x428` (deduplicated) |
| 256 | 0x100 | 0x18022fece | FUN_1800d1820 | remove that id from the +0x428 vector (memmove, count--) |
| 257 | 0x101 | 0x18022feeb | FUN_1800d55f0 | add an id to the second vector at `(obj+0x60)+0x440` (deduplicated) |
| 258 | 0x102 | 0x18022ff04 | FUN_1800d9bc0 | remove that id from the +0x440 vector |
| 259 | 0x103 | 0x18022ff21 | FUN_18000b630 | bitmap builder: queries the target model's vtable (count, id lists, per-register sizes) and fills one 16-byte bitvector per id with the union of register bitmaps, iterating until stable |

API area: naming / type-location bookkeeping on the decompiler's target-register model
(the exact SDK class was not identified; the `kr%02X_%d` name format and the register-id
vectors are the strongest markers).

---

## Cross-family observations

- Families 16 and 17 are the same `bitvector_t` object `{qword *words, qword size_bits}`:
  family 16 is mutation/testing, family 17 continues with fill, set algebra, compare, print
  and then switches at 0xe5 to the `rangeset_t` vector `{ptr, count, capacity}` of 16-byte
  intervals (the same object family 18 in F443 works on).
- The `dstr` temp-string pattern (rotating ring of 10 entries of 0x18 bytes at
  `module_data+0x400+0x180`, empty-string sentinel DAT_1802d3755) recurs at 0xd8, 0xe4 and
  0xf8 - identical to the pattern noted in F443.
- Family 14 is the argloc counterpart of F443's family 24 (which marshals tinfo+argloc
  detail records): 14 allocates/locates/stores a type for an argument, 24 encodes/decodes
  and prints it. `copy_argloc`/`cleanup_argloc`/`for_all_arglocs`/`calc_tinfo_gaps` are the
  shared primitives.
- Family 14's 0x68-byte lvar records (argloc at +0, ea at +0x10, name at +0x20) match the
  lvar-like tag-0xf payload of F443 family 21 (argloc +0, ea +0x10, qstring +0x18,
  tinfo +0x30) at the same offsets for argloc/ea.
- Traps seen across the four families: 0xc487..0xc48e (bitvector/argloc bounds), 0xc5e3,
  0xc5e4, 0xc960 (argloc kinds), 0xca09 (scattered argloc), 0xcb3d (type validation).

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w3\decomp\dll_0x18022da10_18022da10.c` - dispatcher (625 cases)
- 52 handler decompilations of the four families (each resolves to the dispatcher, see the tables)
- 61 callee `.c` files in the same directory
- `C:\Users\palaa\code\zerg-work\hexapi-w3\project` - private Ghidra project
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler addresses above)
