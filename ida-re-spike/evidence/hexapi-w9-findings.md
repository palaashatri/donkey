# hexapi-w9 findings - four more hexdsp opcode families characterized

Worker: hexapi-w9 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(PE32+ x86-64, image base 0x180000000, 3,557,376 bytes, SHA256
2E94F11CCE144CF127E8AE5E735347231DDF957971C2920F79B3772F857A09A2).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w9\project`
(analyzeHeadless.bat, JAVA_HOME = jdk-25.0.5.103-hotspot, GHIDRA_HEADLESS_MAXMEM = 8G), ONE
import of hexx64.dll with `-noanalysis`, then a `-process` run with full auto-analysis
(120 s), then `DecompileSelected.java` in three passes: the dispatcher `FUN_18022da10`
(625-case switch), the 46 distinct implementation callees of the four families, and 14
identifying helpers. Decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexapi-w9\decomp\` (dispatcher + handler blocks),
`...\decomp2\` (method callees) and `...\decomp3\` (helpers). Opcode -> handler addresses
are taken from `ida-re\evidence\hexdispatch-w2-opcode-map.txt` (F402's decoded table at
0x180232560); the per-method bodies were sliced out of my own dispatcher decompilation
(`decomp\dll_0x18022da10_18022da10.c`).

Notation: `FUN_x` = Ghidra auto-name at address x. `mop_t` = the tagged operand node
(0x10-byte slot in this build: tag at +0, flags/size at +4, value at +8); `minsn_t` = the
0x50-byte microcode instruction record with l/r/d at +0x20/+0x30/+0x40 and ea at +0x18.
Both anchors are independently confirmed below: the operand accessors read tags at
+0x20/+0x30 and values at +0x28/+0x38, and the serializer's per-opcode flag table selects
exactly those three slots. "observed" = directly in decompiled code; "inferred" =
interpretation from surrounding evidence. Confidence is labelled per family.

Families chosen: **9, 11, 27, 34** - four complete families (13/13 methods, none pointing
at the epilogue 0x180232328). Opcode 0x80/0x81 (family 9), 0x93/0x94 (family 11) were
already characterized singly by F402; the family tables extend them to whole interfaces.
The other characterized families are 18, 21, 24, 30, 35 (F443); 14, 16, 17, 19 (F479);
20, 22, 23, 25 (F483); 4, 26, 31, 45 (F486); 28, 33, 43, 44 (F489); 15, 29, 40, 46 (F492);
10, 13, 32, 36 (F495).

---

## Family 9 - ops 0x75..0x81 - intrusive red-black-tree container

Purpose (inferred, strong): the decompiler's generic RB-tree map/set container. Header
node at +0 (sentinel; low 2 bits of the parent word are color/flags, bit 1 = header), tree
size (element count) at +8. Nodes are 0x50 bytes: parent+color at +0, left at +8, right at
+0x10, payload from +0x18 (a 0x18-byte type record copied by FUN_180002620 plus 6 dwords and
a byte at +0x30..+0x48; the map key compared by the comparator is `{u64 at +0x30, u8 at
+0x38}`). The standard RB algorithms (successor/predecessor with sentinel checks, insert
with rebalance, erase with rebalance) are all visible. Sources:
`dll_0x18022f093_18022da10.c`, `dll_0x18022f0a9_18022da10.c`,
`dll_0x18022f0bf_18022da10.c`, `dll_0x18022f0cd_18022da10.c`,
`dll_0x18022db3a_18022da10.c`, `dll_0x18022f0db_18022da10.c`,
`dll_0x18022f165_18022da10.c`, `dll_0x18022f199_18022da10.c`,
`dll_0x18022f1cc_18022da10.c`, `dll_0x18022f1e3_18022da10.c`,
`dll_0x18022f1f5_18022da10.c`, `dll_0x18022f211_18022da10.c`,
`dll_0x18022f23a_18022da10.c` (each is the dispatcher with its case);
`decomp2\`: `dll_0x180014850_180014850.c`, `dll_0x180059380_180059380.c`,
`dll_0x180063f00_180063f00.c`, `dll_0x18007d4f0_18007d4f0.c`,
`dll_0x18007cfa0_18007cfa0.c`, `dll_0x180083f20_180083f20.c`,
`dll_0x180004260_180004260.c`, `dll_0x180003290_180003290.c`,
`dll_0x180085b40_180085b40.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 117 | 0x75 | 0x18022f093 | inline (joins 0x18022f09e) | `begin()`: validates the container (trap 0xcd9e), returns the leftmost node (walk +8) when the root is set and size != 0, else the root |
| 118 | 0x76 | 0x18022f0a9 | inline (joins 0x18022f0b4) | `root()` accessor: trap 0xcd9f on a null container, `*param_2 = *param_3` |
| 119 | 0x77 | 0x18022f0bf | FUN_180014850 | iterator increment (successor): right subtree -> leftmost via +8, else climb while the node is a right child |
| 120 | 0x78 | 0x18022f0cd | FUN_180059380 | iterator decrement (predecessor): left subtree -> rightmost via +0x10, else climb while the node is a left child |
| 121 | 0x79 | 0x18022db3a | inline | field accessor: returns `*param_2 + 0x18` (the payload start). Same handler as method 4 of families 0-8 (F402 op 0x04) |
| 122 | 0x7a | 0x18022f0db | inline + FUN_180063f00 | `lower_bound(key)`: RB search; comparator FUN_180063f00 orders `{u8 at +8, u64 at +0}` (node key at +0x30, query key at param_4+0x18); returns the first node >= key; trap 0xcd9c |
| 123 | 0x7b | 0x18022f165 | FUN_18007d4f0, FUN_18007cfa0 | `insert/emplace`: on an empty tree FUN_18007d4f0 creates the header (FUN_180085b40, qalloc 0x50 zeroed); otherwise probes a hint (FUN_18007d0e0), then FUN_18007cfa0 allocates a node, copies the key record (+0x18..) and payload fields, links it and rebalances; the node is written to *param_2 |
| 124 | 0x7c | 0x18022f199 | FUN_180014850, FUN_180083f20 | `erase(node)`: advances the iterator, then FUN_180083f20 unlinks the node, rebalances, destroys the payload (+0x18 vector) and frees the node, decrementing the count |
| 125 | 0x7d | 0x18022f1cc | FUN_180004260 | `clear()`: no-op on a null container; frees the subtree recursively and reinitialises the header sentinel, keeping the object |
| 126 | 0x7e | 0x18022f1e3 | inline | `size()`: trap 0xcda2 on a null container, returns `param_2[1]` |
| 127 | 0x7f | 0x18022f1f5 | FUN_180003290 | `destroy(flag=1)`: frees the tree contents and then the container itself (flag bit 0 = free; bit 2 = guarded free variant) |
| 128 | 0x80 | 0x18022f211 | qalloc_or_throw | allocates a 0x18-byte object initialised `{0, 0, 0xffffffff}` (F402) |
| 129 | 0x81 | 0x18022f23a | qalloc_or_throw | allocates a caller-sized block (F402) |

API area: the decompiler's generic tree container - the container used wherever an ordered
map/set of key records is needed (the `{ea, u8}` keyed map here, the `{ea, int}` map via
FUN_180188fa0 elsewhere). Methods 0/1 are the begin/root iterator pair, 4 the payload
accessor, 11/12 the allocators.

---

## Family 11 - ops 0x8f..0x9b - decompiler service bank (valrng query/print, report, opcode maps)

Purpose (inferred, medium): a heterogeneous utility bank, not one class. Three groups:
(a) value-range (`valrng_t` of family 10) printing and single-range queries (0x8f-0x91);
(b) the decompilation error/report message formatter (0x92); (c) microcode/ctree opcode
predicates and mappings plus a pair comparator and a qstring appendf (0x93-0x9b). The
opcode space is the shared `ctype_t` space named by the table at 0x1802dc000 (m_*/cot_*
names dumped below in the evidence section). Sources:
`dll_0x18022f340_18022da10.c` ... `dll_0x18022f453_18022da10.c` (13 dispatcher files);
`decomp2\`: `dll_0x18010e750_18010e750.c`, `dll_0x180207c50_180207c50.c`,
`dll_0x180207bf0_180207bf0.c`, `dll_0x18021df60_18021df60.c`,
`dll_0x180220e40_180220e40.c`, `dll_0x18021ff20_18021ff20.c`,
`dll_0x180221170_180221170.c`, `dll_0x180222ee0_180222ee0.c`,
`dll_0x18021e1a0_18021e1a0.c`, `dll_0x18021ee80_18021ee80.c`,
`dll_0x1800a6080_1800a6080.c`, `dll_0x180188fa0_180188fa0.c`,
`dll_0x180224770_180224770.c`; `decomp3\`: `dll_0x18020b140_18020b140.c`,
`dll_0x180208a00` (family 10 printer, F495).

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 143 | 0x8f | 0x18022f340 | FUN_18010e750 | `valrng::print() const char *`: takes the next slot of the shared 10-slot x 0x18 dstr ring (block at module_data+0x400; slots +0x90.., cursor at +0x180), fills it with FUN_180208a00 (= family 10 op 0x8e, the valrng printer), returns the slot text |
| 144 | 0x90 | 0x18022f351 | FUN_180207c50 | `valrng` single-range query: if tag (low nibble) == 2, size field (+0x10) == 1 and range count == 1, writes the single range start to *param_2 and returns true; else false |
| 145 | 0x91 | 0x18022f367 | FUN_180207bf0 -> FUN_18020b140 | `valrng` range query: tag == 2 and the rangeset search finds the value; FUN_18020b140(rs, out_kind, out_val, elem_size, value) matches a value against the `{start,size}` element vector and classifies the match (kind 0..9, boundary probes with bitcount), interr 0xce41/0xce5e/0xce42/0xce43 |
| 146 | 0x92 | 0x18022f381 | FUN_18021df60 | report a decompilation message: resolves the context (param_3, or module data when 0; reads the cfunc at +0x1e8/+0x28 or +0x558), indexes the message table 0x1802e3010 by `1-code` (0x25 entries: "no error, switch to new block", "no error", "INTERR: %s", "cannot convert to microcode", ..., "emulator: %s"), formats with FUN_180007e90, returns the current ea; trap 0xc50b outside code 1..0x25 |
| 147 | 0x93 | 0x18022f3ce | FUN_180220e40 | opcode predicate (op, flag): true for ops 0x2a..0x37 and 0x3a, and for 0x38/0x39 iff flag != 0 (F402) |
| 148 | 0x94 | 0x18022f3e5 | FUN_18021ff20 | opcode predicate: false for {0, 1, 0x2a..0x37, 0x3a..0x3e}, true otherwise (F402) |
| 149 | 0x95 | 0x18022f3f7 | FUN_180221170 | negation map: setnz<->setz, setae<->setb, seta<->setbe, setg<->setle, setge<->setl, jnz<->jz, jae<->jb, ja<->jbe, jg<->jle, jge<->jl; 0 otherwise |
| 150 | 0x96 | 0x18022f405 | FUN_180222ee0 | operand-swapped map: setae<->setbe, setb<->seta, setg<->setl, setge<->setle, jae<->jbe, jb<->ja, jg<->jl, jge<->jle; 0 otherwise |
| 151 | 0x97 | 0x18022f413 | FUN_18021e1a0 | signedness flip: xdu<->xds (9/8), udiv<->sdiv (0xf/0x10), umod<->smod (0x11/0x12), setae<->setge, setb<->setl, seta<->setg, setbe<->setle, jae<->jge, jb<->jl, ja<->jg, jbe<->jle; identity otherwise |
| 152 | 0x98 | 0x18022f421 | FUN_18021ee80 | exact inverse of op 0x97's map (8->9, 0x10->0xf, 0x12->0x11, setz-map pairs back); identity otherwise |
| 153 | 0x99 | 0x18022f42f | FUN_1800a6080 | opcode predicate: false for {0, 1, 0x2a..0x37, 0x3a, 0x3b}, true otherwise - the same table as family 27 op 0x161 without its m_ext (0x3e) special case |
| 154 | 0x9a | 0x18022f441 | FUN_180188fa0 | 3-way comparator for `{u64, int}` pairs, qword major then dword; returns 1 if b<a, 0 if equal, -1 if b>a (F402 op 0x06's comparator) |
| 155 | 0x9b | 0x18022f453 | FUN_180224770 | `qstring::appendf(fmt, args)`: reserves `prefix_len+1`, formats with qvsnprintf, appends, then drops a trailing newline |

API area: helper bank - valrng text/query helpers, the decompiler failure/message reporter,
opcode classification and conditional-op transforms, an address comparator and string
formatting. These are the small services used across the microcode/pseudocode front-ends
(the same opcode-predicate table reappears in family 27).

---

## Family 27 - ops 0x15f..0x16b - microcode instruction (minsn_t) service family

Purpose (inferred, strong): operations on the 0x50-byte microcode instruction
`minsn_t` {op at +0, flags at +4, ea at +0x18, l/r/d mop_t at +0x20/+0x30/+0x40}:
operand accessors, opcode predicates, list navigation, serialization/deserialization,
the instruction printer and the debug dumpers. The serialize pair is proven by the
opcode table DAT_1802d3a80 (0x49 entries, bit 1 = serialize l at +0x20, bit 2 = r at
+0x30, bit 4 = d at +0x40 - e.g. m_nop = 0, m_add = 7, m_goto/m_ret/m_push = 1,
m_pop/m_und = 4, m_jtbl = 3, m_ijmp = 6) and by the opcode bound check `0x48 < tag` (the
m_* enum ends at m_fdiv = 0x48). The op-name table at 0x1802dc000 (0x49 pointers) is used
by the printer. Sources: `dll_0x180230890_18022da10.c` ... `dll_0x1802309b8_18022da10.c`
(13 dispatcher files); `decomp2\`: `dll_0x1800a04b0_1800a04b0.c`,
`dll_0x1800a05e0_1800a05e0.c`, `dll_0x1800a60f0_1800a60f0.c`,
`dll_0x1800a2a60_1800a2a60.c`, `dll_0x1800a5d70_1800a5d70.c`,
`dll_0x1800233e0_1800233e0.c`, `dll_0x18001ae70_18001ae70.c`,
`dll_0x1800a1f00_1800a1f00.c`, `dll_0x1800a1ee0_1800a1ee0.c`,
`dll_0x18021f0b0_18021f0b0.c`, `dll_0x1801105d0_1801105d0.c`,
`dll_0x18010e970_18010e970.c`, `dll_0x180114420_180114420.c`;
`decomp3\`: `dll_0x180023660_180023660.c`, `dll_0x18001ad60_18001ad60.c`,
`dll_0x180217780_180217780.c`, `dll_0x180111280_180111280.c`,
`dll_0x18003b710_18003b710.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 351 | 0x15f | 0x180230890 | FUN_1800a04b0 | get the numeric operand: if l.t (+0x20) == 4 (mop_n) and optionally the number type id matches param_3, returns l's value (+0x28) and *param_2 = l slot; else if r.t (+0x30) == 4 likewise for r (+0x38); else 0 |
| 352 | 0x160 | 0x1802308a9 | FUN_1800a05e0 | find the lvar operand: if r.t == 2 (mop_l) returns the r slot and *param_2 = l slot; else if l.t == 2 returns l and *param_2 = r; else 0 |
| 353 | 0x161 | 0x1802308be | FUN_1800a60f0 | opcode predicate: 0 for {m_nop, m_stx, m_jcnd..m_goto, m_ret, m_push}; for m_ext (0x3e) returns a bitfield extracted from the flag word (~(flags>>0xc) & 0xffffff01 with flags>>0x14 in the high byte); 1 otherwise |
| 354 | 0x162 | 0x1802308d0 | FUN_1800a2a60 | list membership: walks param_2 via +8 until param_3 or null, returns 1 if it meets param_1 |
| 355 | 0x163 | 0x1802308ea | FUN_1800a5d70 | recursive operand predicate: true for op 1/2; for op 0x38/0x39 with d-tag 0 it applies the visitor table 0x1802daae8 to l/r/d (+0x20/+0x30/+0x40) through FUN_1800a1230; returns whether all present operands satisfy it |
| 356 | 0x164 | 0x1802308fc | FUN_1800233e0 -> FUN_180023660 | serialize a default instruction: builds a zeroed minsn-like record (op 0, flags 0, ea fields -1, type 4), serializes it into the 3-qword output vector (tag byte, recursive l/r/d fields, packed ea delta), swaps into *param_2, destroys the temporary; returns 0xd |
| 357 | 0x165 | 0x18023090e | FUN_18001ae70 -> FUN_18001ad60, FUN_180217780 | deserialize an instruction: for kind param_4 < 0xe builds the 0x568-byte decompiler context (magic 0x47000401, version 3; module data at +0x558, decompiler core at +0x560), decodes the byte stream [param_2, param_2+param_3) - tag byte <= 0x48, per-opcode flag table decides which of l/r/d (+0x20/+0x30/+0x40) are present, each recursively, then a packed ea - destroys the context; returns bool; traps 0xc596/0xc59e/0xc597 |
| 358 | 0x166 | 0x18023092c | FUN_1800a1f00 | walks the +8 chain while the flag byte at +4 has bit 0x80 set (skip auxiliary/internal nodes forward) |
| 359 | 0x167 | 0x18023093d | FUN_1800a1ee0 | walks the +0x10 chain while the flag byte at +4 has bit 0x80 set (same, backward) |
| 360 | 0x168 | 0x18023098a | FUN_18021f0b0 | resets a large (>=0x210) block-like object: +0x18 = 0x80, +0x20/+0x28 = -1, clears +8/+0x10/+0x30/+0x38/+0x40/+0x48/+0x140/+0x148/+0x150/+0x200/+0x208 |
| 361 | 0x169 | 0x180230998 | FUN_1801105d0 | prints a block's instruction list: temporarily points the mba ea (object+0x1e0 -> +0x540) at the block start (+0x40), iterates the minsn list (+0x30, next at +8) and calls the output callback with `"%d.%2d %s\n"` (block number +0x48, index, FUN_180111280 = minsn_t::print()); restores the ea |
| 362 | 0x16a | 0x1802309aa | FUN_18010e970 -> FUN_18003b710 | debug dump entry: forwards to the dump routine (op 0x16b) with the literal tag "debugger" |
| 363 | 0x16b | 0x1802309b8 | FUN_180114420 | dumps a block to a `.dmp` file: formats the message, and when the process is under a debugger or the decompiler dump flag is set, writes `"%s%cb%05dd%03d.dmp"` with a "; block %d: scrolling to %d" header and the instruction text of every block line (via FUN_180111280), keeping the file/scroll bookkeeping on the decompiler object (+0x50/+0x58/+0x88) |

API area: the microcode instruction toolbox - operand queries, opcode predicates, list
navigation, the binary serializer used for instruction caches, the m_* instruction
printer and the block/file dumpers behind the "debug" output. It is the instruction
counterpart of family 36's ctree-expression utilities (F495).

---

## Family 34 - ops 0x1ba..0x1c6 - operand resolution, number formatting, opcode tables

Purpose (inferred, medium): another service bank centred on turning operands into text /
addresses: member-address resolution in a cfunc context, an IDA operand/register parser,
opcode permutation and pair tables, the constant-number formatter (with its type-driven
setup), and two `{ea, index}` comparators. Sources:
`dll_0x18023127c_18022da10.c` ... `dll_0x180231379_18022da10.c` (13 dispatcher files);
`decomp2\`: `dll_0x1802198b0_1802198b0.c`, `dll_0x18021d5a0_18021d5a0.c`,
`dll_0x18018b9c0_18018b9c0.c`, `dll_0x18018c8b0_18018c8b0.c`,
`dll_0x18018ad40_18018ad40.c`, `dll_0x180175b80_180175b80.c`,
`dll_0x180175bb0_180175bb0.c`, `dll_0x180191c80_180191c80.c`,
`dll_0x18018c930_18018c930.c`, `dll_0x180175bf0_180175bf0.c`,
`dll_0x180188fd0_180188fd0.c`, `dll_0x180189280_180189280.c`,
`dll_0x180224e80_180224e80.c`; `decomp3\`: `dll_0x180126650_180126650.c`,
`dll_0x180095080_180095080.c`, `dll_0x180033800_180033800.c`,
`dll_0x180224080_180224080.c`, `dll_0x18017ad70_18017ad70.c`,
`dll_0x1802222d0_1802222d0.c`.

| op | hex | handler | impl callee(s) | behavior |
|---|---|---|---|---|
| 442 | 0x1ba | 0x18023127c | FUN_1802198b0 -> FUN_180126650, FUN_180095080, FUN_180033800 | resolve a member/slot address: record {id at +0x18, size at +0x20, flags at +0x24}; if flag bit 0 clear, computes the ea from the cfunc context (FUN_180126650: base segment + offset, clamped to the address width) and appends `(ea & segment-limit, size)` via FUN_180095080; else maps the id through the decompiler vtable +0xa8 and appends via FUN_180033800; returns 1 on success |
| 443 | 0x1bb | 0x180231296 | FUN_18021d5a0 | parse an operand into a record: reads the current operand (callui 0x5c/0xb), decodes the instruction, resolves the register/stack expression (parse_reg_name, find_regvar, get_func_frame, find_tinfo_udt_member, get_ph), fills {qstring at +0, +0x18, +0x1c, +0x20, flags at +0x24}; returns 1 on success, 0 on any failure |
| 444 | 0x1bc | 0x1802312a8 | _guard_check_icall | CFG-guard an indirect call target (no other work) |
| 445 | 0x1bd | 0x1802312b6 | FUN_18018b9c0 | pure opcode permutation: (shl,shr), (sar,seto), (cfadd,setp), (ofadd,cfshr), (cfshl,sets) swapped; all others unchanged |
| 446 | 0x1be | 0x1802312c4 | FUN_18018c8b0 | pure opcode permutation: (sar,ofadd), (cfadd,cfshl), (cfshr,seto), (sets,setp) swapped; all others unchanged |
| 447 | 0x1bf | 0x1802312d2 | FUN_18018ad40 | opcode group: 1 for {0x9,0xc,0xe,0x18,0x1a,0x1c,0x1e,0x20,0x26,0x28}; 2 for {0xa,0xd,0xf,0x19,0x1b,0x1d,0x1f,0x21,0x27,0x29}; 0 otherwise |
| 448 | 0x1c0 | 0x1802312e0 | FUN_180175b80 | forward lookup in the 13-pair table 0x1802de760: (or,ldc) (and,mov) (xor,neg) (setnz,xdu) (setz,low) (setae,high) (setb,lnot) (seta,bnot) (setbe,xds) (setg,add) (setge,sub) (setl,mul) (setle,udiv); returns the partner or 0 |
| 449 | 0x1c1 | 0x1802312ee | FUN_180175bb0 | reverse lookup in the same 13-pair table |
| 450 | 0x1c2 | 0x1802312fc | FUN_180191c80 -> FUN_18018c930 | format a numeric constant: builds print flags from the radix (16 -> 1, 8 -> 2, +0x20 when the value is a negative signed constant), the item flag at +0xd bit 1, and the tinfo size (clamped to 0x10); sets up the format with FUN_18018c930, renders with format_c_number into a tagged buffer and appends to the qstring |
| 451 | 0x1c3 | 0x18023131f | FUN_18018c930 -> FUN_180224080 | initialise number formatting from a type: size = min(get_tinfo_size, 0x10), property = get_tinfo_property(tinfo, 3), FUN_180224080(first field, size, property == 1) |
| 452 | 0x1c4 | 0x180231338 | FUN_180224e80, FUN_180175bf0 -> FUN_180224080, FUN_18017ad70, FUN_1802222d0 | initialise a number-format record (out, decompiler, type, size, kind): rejects a non-power-of-two or >0x10 size (trap 0xc4be); FUN_180224080(type, size, kind != 2); FUN_18017ad70(decompiler+0x60, value, size, kind) computes representation flags; FUN_1802222d0 stores it in out+1; clears bit 0 at +0xd and writes the size byte at +0xf |
| 453 | 0x1c5 | 0x180231367 | FUN_180188fd0 | comparator: 3-way on the first qword only (1 if b<a, 0 if equal, -1 if b>a) |
| 454 | 0x1c6 | 0x180231379 | FUN_180189280 | comparator: 3-way on the first qword with a dword tie-break in the opposite order to FUN_180188fa0 |

API area: operand/number rendering services - the constant formatter used by the
pseudocode printer, its type-driven setup, opcode tables and the `{ea, index}`
comparators used for ordered maps of code locations.

---

## Cross-family observations

- Family 9's payload accessor (op 0x79) is literally the shared handler 0x18022db3a used
  by method 4 of families 0-8 (F402 op 0x04), and its begin/root cases join the same
  continuation blocks as F402's op 0x00/0x01 - the container interface is one API spread
  across families 0-9.
- Family 11 op 0x8f is a thin `print-to-string` wrapper over family 10's valrng printer
  (FUN_180208a00, family 10 op 0x8e in F495); ops 0x90/0x91 query the same valrng record
  (tag 2 = rangeset payload from F495's family 10).
- The opcode predicate of family 11 op 0x99 (FUN_1800a6080) is the same table as family 27
  op 0x161 (FUN_1800a60f0) minus the m_ext special case - the two families share the
  microcode/ctree opcode classifier.
- Family 27 op 0x16a is a wrapper that calls the op 0x16b implementation
  (FUN_18003b710 -> FUN_180114420) with the tag "debugger".
- Family 27's serialization pair (ops 0x164/0x165) and family 32 op 0x1a4 (F495) both build
  the same 0x568-byte decompiler context through FUN_180217780; the context stores module
  data at +0x558 and the decompiler core at +0x560 (the object FUN_180224e80 returns).
- Family 34 op 0x1c4 consumes FUN_180224e80 (the decompiler-object getter, F402 op 0xa4)
  and the same FUN_180224080 formatting primitive as op 0x1c3.
- The 0x49-entry opcode name table at 0x1802dc000 (m_nop..m_fdiv, dumped from the DLL
  bytes) is the unified `ctype_t` name space: the same names appear in family 27's printer
  and in the predicates/mappings of families 11 and 34.
- Trap codes seen: family 9 - 0xcd9c, 0xcd9d, 0xcd9e, 0xcd9f, 0xcda2 (plus interr
  0xd6d/0xd6e inside erase); family 11 - 0xc50b (plus interr 0xce41/0xce5e/0xce42/0xce43
  inside the rangeset query); family 27 - 0xc596, 0xc597, 0xc59e; family 34 - 0xc4be,
  0xc5c5.

## Refinements to earlier notes

- F402/hexdispatch-w2 described every handler as a block inside FUN_18022da10 "with no
  separate handler functions". In a fully analyzed project Ghidra materializes each
  indirect-jump target as its own function FUN_<handler>, while the decompiled dispatcher
  still contains the complete 625-case switch and the shared continuation blocks. Both
  descriptions are consistent: the table targets are tail-jump entry points into the
  dispatcher's case bodies.
- F495's dstr-ring note is refined to exact offsets: the ring block is at module_data+0x400,
  with 10 slots of 0x18 beginning at block+0x90 and the cursor at block+0x180.

## Evidence index (my workspace)

- `C:\Users\palaa\code\zerg-work\hexapi-w9\decomp\dll_0x18022da10_18022da10.c` - dispatcher (625 cases)
- `C:\Users\palaa\code\zerg-work\hexapi-w9\cases.txt` - the 52 extracted case bodies for families 9/11/27/34
- 52 handler-block `.c` files in `decomp\` (they resolve to the dispatcher in this project)
- 46 method callees in `decomp2\`, 14 second-level helpers in `decomp3\`
- `C:\Users\palaa\code\zerg-work\hexapi-w9\project` - private Ghidra project `hexw9`
- `C:\Users\palaa\code\zerg-work\hexapi-w9\pe_tables.py` - PE VA->offset reader used to dump the opcode name table, the 13-pair table and the serialization flag table
- `ida-re\evidence\hexdispatch-w2-opcode-map.txt` - opcode -> handler map (source of the handler addresses above)
