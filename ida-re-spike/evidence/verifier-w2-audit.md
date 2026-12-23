# verifier-w2 audit: findings F560-F618

Independent audit of the F560-F618 entries in `ida-re/report/ida-pro-reverse-engineering.md`
against the evidence on disk (`ida-re/evidence/`). Read-only: no product file, report or board
was touched. F619+ were left alone (other verifiers own them).

Method: for each F entry, open the cited findings file / decompile / Ghidra log and compare the
stated number, address, trap code or role. Hex addresses were searched corpus-wide with
case-insensitive substring matching. Where a number exists nowhere on disk or needs the worker's
private normalization to reproduce, it is marked UNVERIFIABLE rather than guessed.

## 1. ida32 running-total chain (F560-F618)

Chain arithmetic: F618 states 611 (= 603 + 8). Going backwards by 8 per round reaches
611 - 19*8 = 459 at F560, exactly the total F560 states. Every stated total in the range agrees:
459 (F560), 467 (F563), 475 (F566), 483 (F569), 491 (F572), 499 (F576), 507 (F579), 515 (F584),
523 (F587), 531 (F589), 539 (F592), 547 (F596), 555 (F599), 563 (F600), 571 (F603), 579 (F606),
587 (F608), 595 (F611), 603 (F614), 611 (F618).

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F560 total 459 | ida32-w54-findings.md l35: "451 + 8 = 459" | PASS | matches the chain (F560 is the first round in range) |
| F563 total 467 | ida32-w55-findings.md l41: "459 + 8 = 467" | PASS | |
| F566 total 475 | ida32-w56-findings.md l38: "467 + 8 = 475" | PASS | |
| F569 total 483 | ida32-w57-findings.md l37: "475 + 8 = 483" | PASS | |
| F572 total 491 | ida32-w58-findings.md l38: "483 + 8 = 491" | PASS | |
| F576 total 499 | ida32-w59-findings.md l40: "491 + 8 = 499" | PASS | |
| F579 total 507 | ida32-w60-findings.md l39: "499 + 8 = 507" | PASS | |
| F584 total 515 | ida32-w61-findings.md l45: "507 + 8 = 515" | PASS | |
| F587 total 523 | ida32-w62-findings.md l43: "515 + 8 = 523" | PASS | |
| F589 total 531 | ida32-w63-findings.md l46: "523 + 8 = 531" | PASS | |
| F592 total 539 | ida32-w64-findings.md l45: "531 + 8 = 539" | PASS | |
| F596 total 547 | ida32-w65-findings.md l46: "539 + 8 = 547" | PASS | |
| F599 total 555 | ida32-w66-findings.md l45: "547 + 8 = 555" | PASS | |
| F600 total 563 | ida32-w67-findings.md l44-45: "555 + 8 = 563" | PASS | phrasing first says 547+8=555, then explicitly 555+8=563 |
| F603 total 571 | chain only; ida32-w68-findings.md states no total | PASS | derived from chain; corroborated by w69 l16 "571-name compared union" |
| F606 total 579 | chain only; ida32-w69-findings.md states no total | PASS | derived; w69 proves the 571 starting point |
| F608 total 587 | chain only; ida32-w70-findings.md states no total | PASS | derived from chain |
| F611 total 595 | chain only; ida32-w71-findings.md states no total | PASS | derived from chain |
| F614 total 603 | chain only; ida32-w72-findings.md states no total | PASS | derived from chain |
| F618 total 611 | chain only; ida32-w73-findings.md states no total | PASS | 603 + 8 = 611 |

## 2. Trap codes attributed in the range

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F561 SPARC interr(0x208) | procs-body-w33-findings.md l37, l160 | PASS | code and swi(3) fallback present |
| F575 pic "interr: ana" + swi(3) | procs-body-w38-findings.md l92-93, l156 | PASS | string-message trap, unconditional swi(3) |
| F582 cli 0x2880, wasm 0x28f7 | procs-body-w39-findings.md l109, l152, l222-223 | PASS | both codes present |
| F583 78k0 0x2792, i960 0x287d | procs-body-w40-findings.md l46, l155, l168 | PASS | both codes present |
| F593 ARM 0x27c3, MIPS 0x27bb | procs-body-w42-findings.md l16-17, l41, l85, l197-198 | PASS | both codes present |
| F595 st7 0x288b | procs-body-w43-findings.md l29, l135 | PASS | interr(0x288b) with swi(3) under debugger |
| F601 h8 0x2770 | procs-body-w45-findings.md l19, l96, l166 | PASS | interr(0x2770) with swi(3) alternative |
| 0x2889 in F601/F609 region | absent from procs-body-w45 and w48 findings | PASS | not attributed there (0x2889 belongs to F482/st20); no false attribution |
| F605 0x2849, 0x284a, 0xf9 | procs-body-w47-findings.md l96-112 | PASS | all three codes present |
| F609 "all trap-free" | procs-body-w48-findings.md l138 | PASS | "none of the six ... contains interr or swi" |

## 2b. Address uniqueness (three sampled addresses)

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F561 0x1300075e0 unique | corpus grep: w33 section only; later callee refs in w54/w64 decomp | PASS | no earlier section |
| F564 0x13005ffc0 unique | corpus grep: w34 section; callee in w29's notifier decompile (dll_0x13005d060_13005d060.c) | PASS | no earlier section, but "zero hits" is overstated - the address did appear as a call target in earlier evidence |
| F595 0x130001f80 unique | corpus grep: w43 section; later refs in w72/w79 | PASS | no earlier section |

## 3. Sub-interface / sub-object claims

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F602 PPC +0x80 list | ghidra-ppc-subtables.log: 0x13005ee58..80 = FUN_130022b80, 0x130023200 (data), FUN_130023210, FUN_130023c00, FUN_130022ec0, 0x130023ba0 (data) | PASS | exact match |
| F602 PPC +0xe8 interior view | log: 0x13005eea8 = FUN_1300243c0, FUN_130022b40; main table at 0x13005eeb8 = FUN_130024720, FUN_130022bc0, "Bad ISA flags..." | PASS | -0x10 interior view confirmed; "Bad ISA flags" string decodes from the two qwords |
| F607 five keys 4,1,2,0x1f,0 | dll_0x180050680_180050680_eh34.dll.c l10-19 | PASS | five slot-0 calls with those keys stored at +0/+4/+8/+0xc/+0x10 |
| F610 pdb sub-object vtable 0x180059cc0 slot map | ghidra-pdb-subobj-vtable.log: 8 qwords exactly as reported (slot 1 and 5 are data) | PASS | 0:FUN_18000c610, 1:0x18000f930(data), 2:FUN_180007370, 3:FUN_18000c400, 4:_guard_check_icall, 5:0x180005ed0(data), 6:FUN_18000cb40, 7:FUN_18000cf30 |
| F613 FUN_18000c610 session logic | dll_0x18000c610_18000c610_pdb.dll.c: flag gate, FUN_180012b80, FUN_180012370(sub+0x28), session+0x80 < 2 -> sub+0x48=0, else FUN_180004c60 | PASS | every named call/offset present |

## 4. Cheap numeric checks (diff-line and line counts)

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F563 2,310 raw / 290 norm / 258 width | ida32-w55-findings.md l40 | PASS | identical |
| F566 353 / 143 / 115 | ida32-w56-findings.md l37 | PASS | identical |
| F569 332 / 64 / 60 | ida32-w57-findings.md l36 | PASS | identical |
| F572 24 residual lines | ida32-w58-findings.md l37: 122 / 24 / 24 | PASS | residual 24 matches |
| F576 2,100 / 928 / 912 | ida32-w59-findings.md l39 | PASS | identical |
| F579 199 norm / 191 width | ida32-w60-findings.md l38: 1,347 / 199 / 191 | PASS | identical |
| F584 344 / 292 / 280 | ida32-w61-findings.md l44 | PASS | identical |
| F584 per-export numbers 129,24,87,8,22,10,8,4 | w61 table diffA column | PASS | report numbers are the diffA column exactly |
| F587 431 / 249 / 245 | ida32-w62-findings.md l42 | PASS | identical |
| F589 366 / 268 / 254 | ida32-w63-findings.md l42 | PASS | identical |
| F592 202 / 156 / 150 | ida32-w64-findings.md l43 | PASS | identical |
| F596 240 / 208 / 180 | ida32-w65-findings.md l44 | PASS | identical |
| F599 363 / 257 / 239 | ida32-w66-findings.md l43 | PASS | identical |
| F600 190 / 172 / 162 | ida32-w67-findings.md l42 | PASS | identical |
| F603 144 / 134 / 116 | ida32-w68-findings.md l42 | PASS | identical |
| F606 333 / 313 / 287 | ida32-w69-findings.md l44 | PASS | identical |
| F608 per-export numbers 108,22,25,107,20,32,94 | ida32-w70-findings.md table | PASS | these are the RAW column (108/22/25/107/20/32/94); the report's generic "diff lines" wording is imprecise but the numbers exist |
| F611 360 / 320 / 310 | ida32-w71-findings.md l52 | PASS | identical |
| F614 per-export numbers 26,4,4,24,10,132,22,77 | ida32-w72-findings.md diffW column (sum 299 = stated width-unified total) | PASS | exact |
| F618 4,668 raw / 3,951 norm | ida32-w73-findings.md l52 | PASS | identical (file also states 3,977 after width unification - an oddity in the evidence, but not in the report text) |
| F616 guard at line 131 | dll_set_processor_type_1000a4f30.c l131: `&& ((*(uint *)(plVar2[2] + 8) & 0x10002000) != 0x10002000)` | PASS | exact text at the stated line |
| F616 "(363 vs 371 decompiled lines)" | file line counts: ida.dll dll_set_processor_type_1000a4f30.c = 371, ida32 dll_set_processor_type_1000a1c30_ida32.dll.c = 363 | FAIL | the two counts exist but are in reverse order relative to the named pair ("ida.dll ... vs ida32.dll ...") |
| F616 "242 normalized diff lines" | no evidence file states 242; the worker's normalization recipe for this pair is not on disk | UNVERIFIABLE | cannot reproduce without the private normalization |

## Other spot checks

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F560 eight exports, 7 width-only + qgetline identical | ida32-w54-findings.md l26-33 | PASS | exact |
| F562 script vtable 0x130005ec8 [0]/[1] + assembler message | ghidra-script-proc-vtable.log | PASS | [0] FUN_1300020e0, [1] FUN_130001710, then "Assembler failed to recognize the instruction ..." |
| F565 ia vtable 0x13001ead0 [0]/[1] + r%d/ra%d/p%d/b%d/cfm/@brc/@mix/@shu | ghidra-ia-proc-vtable.log | PASS | every qword decodes as reported |
| F568 AVR +0x80 pair list and +0xe8 = main table - 0x10 | ghidra-avr-subtables.log | PASS | exact, incl. config format string |
| F570 no interr/swi | procs-body-w36-findings.md | PASS | none present |
| F571 naming-collision caveat | five different dll_0x140001000_140001000_<prog>.c files exist | PASS | same numeric spec maps to many programs, as claimed |
| F573 nds32 swi(3) only trap | procs-body-w37-findings.md l82-84, l114 | PASS | |
| F574 NE decompile cited | dll-decomp/dll_0x140001000_140001000_ne.dll.c exists | PASS | file present |
| F577 PEF decompile cited | dll-decomp/dll_0x140001000_140001000_pef.dll.c exists | PASS | file present |
| F578 swift FUN_180003d70: vtable UNK_18001a9b0, frees 0x10 | dll_0x180003d70_180003d70_swift.dll.c l8-12 | PASS | exact |
| F580 mas decompile cited | dll_0x140001000_140001000_mas.dll.c exists | PASS | file present |
| F581 geos decompile cited | dll_0x140001000_140001000_geos.dll.c exists | PASS | file present |
| F585 calc_tinfo_gaps calls/mask/types | dll_calc_tinfo_gaps_1000e15f0.c l20-41: FUN_1000d3090(...,2,...), &0x3f, 0xd/0x1d/0x29, [3]=0, FUN_1000d32e0, FUN_1000c8600, db+0x668 | PASS | every named element present |
| F588 pilot decompile cited | dll_0x140001b40_140001b40_pilot.dll.c exists (unsuffixed twin also present) | PASS | file present |
| F590 no traps | procs-body-w41-findings.md | PASS | none present |
| F591 psx: 0x4c read, 0x1a/0x19 name lengths | dll_0x140001100_140001100_psx.dll.c l30-43 | PASS | read 0x4c, uVar7 0x1a / 0x19 |
| F594 FUN_1300059a0 = FUN_130005880 + free(param_1,0x60) when flag&1 | dll_0x1300059a0_1300059a0_z80.dll.c l8-10 | PASS | exact |
| F597 qnx: 0x46 read, magic 0x182/0x11e | dll_0x140001000_140001000_qnx.dll.c l26-28 | PASS | exact |
| F598 no new traps | procs-body-w44-findings.md | PASS | none present |
| F600 get_entry_name ida32 0x1002425b0 vs ida 0x10024d820 | ida32-w67-findings.md l49 | PASS | exact |
| F604 no traps | procs-body-w46-findings.md | PASS | none present |
| F612 no traps | procs-body-w49-findings.md | PASS | none present |
| F615 no traps | procs-body-w50-findings.md | PASS | none present |
| F617 no traps | procs-body-w51-findings.md | PASS | none present |

## Defect list

1. **F616 line counts reversed** (minor). "(363 vs 371 decompiled lines)" is stated for
   "ida.dll 0x1000a4f30 vs ida32.dll 0x1000a1c30", but the files are ida.dll = 371 lines and
   ida32.dll = 363 lines. The two numbers are right, the order is not.
2. **F616 "242 normalized diff lines" UNVERIFIABLE** (not a defect, but not evidence-backed):
   no file on disk states 242 and the exact normalization cannot be reproduced from the
   retained artifacts.
3. **F607 stale evidence citation** (minor): cites `dll-decomp/dll_0x180050680_180050680.c`,
   which does not exist; the retained file is `dll_0x180050680_180050680_eh34.dll.c`
   (post-F571 program-name suffix). The substantive claim PASSes against the suffixed file.
4. **F613 stale evidence citation** (minor): cites `dll-decomp/dll_0x18000c610_18000c610.c`;
   the retained file is `dll_0x18000c610_18000c610_pdb.dll.c`. Claim PASSes.
5. **F594 stale evidence citation** (minor): cites `dll-decomp/dll_0x1300059a0_1300059a0.c`;
   the retained file is `dll_0x1300059a0_1300059a0_z80.dll.c`. Claim PASSes.
6. **F564 "zero hits" wording** (caveat, not a FAIL): 0x13005ffc0 appears as a call target in
   the earlier w29 notifier decompile `dll_0x13005d060_13005d060.c`, so "zero hits" is
   overstated; there was no earlier section documenting the function, which is what matters.

Summary: 80 checked claims - 76 PASS, 1 FAIL (F616 count order), 1 UNVERIFIABLE (F616 242),
plus 3 citation-only defects and 1 wording caveat. No claim in F560-F618 is contradicted by
the evidence in substance.

---

# Section 2: audit of F1-F99 (earliest ida.exe / REA-based findings)

Same rules: read-only against report and board. The F1-F99 span is report lines 106-1507.
Note: many F entries in this span have long export-name lists spliced into their prose (a
merge artifact); that does not affect the claims checked below.

## 1. ida.exe address / function checks

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F1: `FUN_14002d030` @ 0x14002d030 is the startup license/EULA gate | decoded/license-14002d030.dec.c and gmcp-decomp-license-14002d030.c: `idadir(0)`+`qmakepath(...,"license.txt")`+`qfileexist`, `reg_int_op("EULA 90",...)`, batch-mode refusal message | PASS | address, function and described behavior all present |
| F1: "648 instructions, 65 basic blocks, 53 callees, 2 callers, 20 referenced strings" (REA dossier ev_35174ee...703) | corpus grep for "648 instructions"/"65 basic blocks": no hits | UNVERIFIABLE | the REA dossier is not on disk; counts cannot be reproduced |
| F2: `FUN_14002c750` @ 0x14002c750 is the About-dialog builder | decoded/license-14002c750.dec.c + gmcp-decomp-license-14002c750.c: sets objectName "AboutDialog", builds QGroupBox/widget tree | PASS | address and role confirmed |
| F9: `tree_sitter_c` @ 0x14036aba0 returns `&DAT_140564f10` | ghidra-batch2.log + gmcp-batch2-tree-sitter-c.c: `undefined * tree_sitter_c(void) { return &DAT_140564f10; }` | PASS | exact |

(F10/F11/F12 also have decoded evidence: python-1400d47c0, IDAPython-1401307c0,
idapython-14017f240.dec.c.)

## 2. DLL name / export checks

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F13: `get_license_manager` @ 0x100060390 | exact name in ida-dll-exports.txt; dll-decomp/dll_get_license_manager_100060390.c exists | PASS | name and address-specific evidence both present |
| F15: `get_hexdsp` @ 0x10009f490 | exact name in ida-dll-exports.txt; dll-decomp/dll_get_hexdsp_10009f490.c exists | PASS | |
| F28: `netnode_check` @ 0x100363ef0 | exact name in ida-dll-exports.txt; dll-decomp/dll_netnode_check_100363ef0.c exists | PASS | |
| F27: hexx64.dll is 3.39 MB | dll-inventory.tsv: plugins\hexx64.dll 3474KB = 3.39 MB | PASS | matches |
| F38: idapython3.dll is 120 KB | dll-inventory.tsv: 128KB; shipped file `C:\Program Files\IDA Professional 9.3\plugins\idapython3.dll` = 130,560 bytes (127.5 KiB) | FAIL | 120 KB is wrong; both inventory and the real file say ~128 KB |

## 3. Numeric counts checked against evidence

| Claim | Evidence check | Verdict | Reason |
|---|---|---|---|
| F42: ida.dll 1,897 exports, ida32.dll 1,896 (one fewer) | ida-dll-exports.txt = 1,897 lines; ida32-dll-exports.txt = 1,896 lines | PASS | exact |
| F25/F28: "70 netnode_* exports exist in ida.dll" | `netnode_` matches in ida-dll-exports.txt = 70 | PASS | exact |
| F53: "exactly 62 unique named netnodes" | i64-all-netnode-names.txt header: "total '$ '-prefixed strings in file: 62, unique: 62" (63 lines = header + 62) | PASS | exact |
| F33: tiny-pe-x86_64.exe.i64 is 82,798 bytes | re-comparison\scratch\ida\tiny-pe-x86_64.exe.i64 = 82,798 bytes | PASS | exact |
| F50: netnode offsets in the .i64 ('$ loader name' @ 0x7349, '$ PE header' @ 0x72ab, '$ structs' not found, ...) | i64-netnode-names.txt: all nine entries match, including '$ structs': not found | PASS | exact |
| F35: inf table idx 1 target.processor 0x6/0x10, idx 34 0xbc/2, idx 92 crc32 key -5 | inf-field-table.txt lines 2, 35, 93 | PASS | offsets, sizes and negative key all match |
| F17: "decompiled first 240 lines retained" in dll_init_plugins_10011b160.c | the retained file is 363 lines and holds the complete function (closes at line 362) | FAIL | 240 does not match the retained evidence (likely a later overwrite of the same file name) |

## 4. UNVERIFIABLE entries (cannot be checked from retained evidence)

- F1 (and the other GUI entries): the REA dossier statistics (instruction/basic-block/callee/
  caller/string counts) - the `ev_...` dossiers are not on disk.
- F42: instruction counts "677 vs 676" and "848 vs 847" - decompiled `.c` evidence carries no
  instruction counts.
- F17 (951 instructions), F22 (1,770), F40 (1,584), F41 (1,842), F55 (949), F56 (376),
  F80 (1,669) and similar "N instructions" statements - the counts come from REA dossiers,
  not from the retained Ghidra `.c` files.
- F26: "dbg.dll exports exactly one symbol PLUGIN" - dll-inventory.tsv records only the size,
  not export counts; the descriptor bytes themselves are in dbg-plugin-struct.txt.
- F99: MD5 entry points are cited only as `0x1003cf...` (truncated) - the exact addresses
  cannot be resolved from the text.

Section 2 summary: 20 checked claims - 13 PASS, 2 FAIL (F38 size 120 KB; F17 "240 lines"),
5 UNVERIFIABLE (REA dossier counts, two instruction-count claims, dbg.dll export count,
truncated MD5 address). Defects: F38 and F17 as above; no address or export claim failed.
