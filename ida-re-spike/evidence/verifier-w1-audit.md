# verifier-w1 audit - F696-F725 (independent re-check)

Auditor: verifier-w1 (swarm verifier). Read-only audit of `ida-re/report/ida-pro-reverse-engineering.md`
F696-F725 against the evidence corpus on disk. No product file was edited. Evidence corpus at audit time:
3,095 files under `ida-re/evidence` (max file 16.3 MB, none skipped by the scan).

## 1. interr/swi codes attributed to specific functions

Each code was grepped in the owning findings file AND in the retained Ghidra decompile body
(`zerg-work/procs-body-w{77,82,83,84,85}/decomp/<module>/...c`).

| code | F entry | claimed owner | verdict | reason |
|---|---|---|---|---|
| 0x275c | F699 | st9 FUN_130003ed0 | PASS | procs-body-w77-findings.md:64,71; `dll_0x130003ed0_130003ed0_st9.dll.c` contains 0x275c |
| 0x277e | F699 | st20 FUN_130001300 | PASS | w77:93-96; `dll_0x130001300...st20.dll.c` contains 0x277e |
| 0x2888 | F699 | st20 FUN_130001300 | PASS | w77:94-96; same decompile contains 0x2888 |
| 0x2726 | F699 | m740 FUN_1300016c0 | PASS | w77:148-150; `dll_0x1300016c0...m740.dll.c` contains 0x2726 |
| 0x272b | F699 | m7700 FUN_130001180 | PASS | w77:168-170; `dll_0x130001180...m7700.dll.c` contains 0x272b |
| gsfailure cores | F714 | st7 0x1300048e4, st20 0x130003bd4, z8 0x1300057e4, m740 0x1300042b4, m7700 0x130005664 | PASS | w82 sections 24-127; all five decompiles contain IsProcessorFeaturePresent, int 0x29 fast-fail(2) and TerminateProcess(0xc0000409); st9 0x130004220 is the trap-free GCC switch recognizer as claimed (w82:45-68) |
| gsfailure core | F718 | st9 0x130009014 | PASS | w83:41-56; `dll_0x130009014...st9.dll.c` has the same fast-fail/terminate paths; record X+0x130 / context X+0x1d0 confirmed (cookie 0x1300120c0) |
| 0x272f | F722 | st9 FUN_1300034f0 | PASS | w84:68-69,166; `dll_0x1300034f0...st9.dll.c` contains 0x272f |
| 0x272a | F722 | m7700 FUN_1300010d0 (adjacent to FUN_130001880) | PASS | w84:154-157,168-169; `dll_0x1300010d0...m7700.dll.c` contains 0x272a; report correctly says "adjacent" |
| 0x277f | F724 | st7 FUN_130001950 | PASS | w85:49-51,169-170; `dll_0x130001950...st7.dll.c` contains 0x277f |
| 0x288a | F724 | st7 FUN_130001950 | PASS | w85:49-51,167; same decompile contains 0x288a |
| 0x2727 | F724 | m740 FUN_130001e70 | PASS | w85:127-128,171; `dll_0x130001e70...m740.dll.c` contains 0x2727 (see note A2) |
| 0x272c | F724 | m7700 FUN_130002110 | PASS | w85:158,168; `dll_0x130002110...m7700.dll.c` contains 0x272c |
| no traps | F725 | six init-chain callees | PASS | w86:123-125 and each section; report claims no new interr/swi, consistent |

## 2. Address uniqueness (F724, F725)

Corpus-wide token-bounded, case-insensitive search over all 3,095 evidence files (w85/w86 excluded),
then each earlier hit line inspected.

| address | earlier hits | verdict | reason |
|---|---|---|---|
| 0x130001950 (F724) | w40:144, w48:31/39, w78:17/19/26/30/141/151 | PASS | call-site/parent-chain notes only; w78's heading is about FUN_130001bd0, no section on this function |
| 0x130003970 (F724) | w25:153 | PASS | pic.dll numeric collision, call-site line |
| 0x130003ca8 (F724) | w76:68, w82:73/77 | PASS | named only as gsfailure capture helper |
| 0x130002600 (F724) | w46:73, w70:76/81/84, w75:66/79 | PASS | helper call-site mentions only |
| 0x130001e70 (F724) | w25:27/38/41 | PASS | call-site note + decompile listing |
| 0x130002110 (F724) | w43:115, w78:125/127/136/144 | PASS | w78 heading is about FUN_130002090; chain-node mentions only |
| 0x130002b00 (F725) | w18-decomp .c lines 85/160/183 | PASS | cross-DLL call sites in mc6812 decompile |
| 0x130001e30 (F725) | none | PASS | zero hits outside w86 |
| 0x130003300 (F725) | ghidra-avr-subtables.log:48, report F568 | PASS | AVR numeric collision (F568 is an AVR section), not a z8 section |
| 0x130006d10 (F725) | none | PASS | zero hits outside w86 |
| 0x130002580 (F725) | w18-decomp .c line 138 | PASS | cross-DLL call site |
| 0x130003720 (F725) | w62-decomp c166 .c line 147 | PASS | cross-DLL call site |

Report-side check: each F724 address has exactly one report occurrence and it is F724 itself, so
"zero report hits" held when F724 was written. F725's addresses likewise have no earlier report
section (0x130003300's other report hit is F568's AVR list).

## 3. Arithmetic chain F697-F723

PASS. Every ida32 round in the range is exactly +8 on the previous one (8 new exports per round,
no dedup noted):
891 (F697) -> 899 (F698) -> 907 (F700) -> 915 (F701) -> 923 (F703) -> 931 (F704) -> 939 (F706) ->
947 (F709) -> 955 (F710) -> 963 (F711) -> 971 (F713) -> 979 (F715) -> 987 (F716) -> 995 (F717) ->
1,003 (F719) -> 1,011 (F720) -> 1,019 (F721) -> 1,027 (F723).
The requested totals 971, 987, 1,011, 1,019, 1,027 all match the chain; F709's 947 is the stated anchor.

## 4. F696 trap-code index recount

PASS (delta noted, not a failure). F696 says "61 distinct interr codes". Recount of the report text now:
- the F696 list itself already holds 62 distinct codes (67 hex tokens, 5 of them repeat-note tokens);
- the report body now documents more codes outside that list: 0x272a and 0x272f (F722, in interr()
  form) and 0x2727, 0x272c, 0x277f, 0x288a (F724, named without the interr() wrapper);
- distinct codes in interr() form across the whole report: 63; union with the four unwrapped F724
  codes: at least 67.
Delta: +1 inside the list, +6 documented-but-unlisted, so the effective index is now >= 67 vs the
stated 61. This matches F699's own statement that the index is a lower bound.

## Defect list (FAILs)

None. All enumerated claims checked out.

## Notes (non-defects)

- A1. F696's "processor band 0x27xx-0x28xx dominates (37 codes)" does not match the 32 band codes
  actually listed in the same sentence. Internal arithmetic slip in a derived index; the index is a
  snapshot and the task treats its recount as a delta, not a failure.
- A2. F724's "0x2727 reconfirmed": procs-body-w25-findings.md:38 is the earlier note, but 0x2727
  appears nowhere earlier in the report text, so the reconfirmation cannot be checked from the
  report alone - the evidence file is the only source.
- A3. Snapshot counts: F724 cites a 3,092-file corpus (w85's count); the corpus now holds 3,095 files.
  Expected drift, not an error.

---

# Audit 2 - F660-F695 (runtime-DLL characterization range), verifier-w1

Same rules: read-only verification against `ida-re/evidence` and the retained raw dumps under
`zerg-work/runtimes-w*`. Where cheap, numbers were re-derived independently from the shipped
binaries with my own PE parser (`zerg-work/verifier-w1/qt_exports.py`, `goomba_imports.py`).

## 1. F660 - libz3/goomba

| claim | verdict | reason |
|---|---|---|
| libz3 786 exports, all Z3_*, ordinal base 1 | PASS | runtimes-w1-findings.md:36; raw `z3-facts.txt` "export count: 786"; my independent export-dir parse: 786 |
| goomba.dll is the only consumer, 102 z3 functions by ordinal, resolved 102/102 | PASS | w1:44-46 + raw `z3-goomba.txt` ("resolved: 102 unresolved: 0 []", ordinals 1..786); my independent import-table parse of goomba.dll: libz3.dll 102 symbols, by-ordinal=102, no other z3 importer |
| Z3 4.15.3.0 / stamp | PASS | w1:70-75 (version string + PDB `z3-z3-4.15.3`), timestamp 0x68a71d5b matches z3-facts.txt |

## 2. F661 - libclang

| claim | verdict | reason |
|---|---|---|
| 440 exports, 434 distinct RVAs, 4 ICF groups | PASS | runtimes-w2-findings.md:17-18; my independent export-dir parse: NumberOfFunctions=NumberOfNames=440 |
| LLVM 20.1.0 string | PASS | w2:35-37; independently found "LLVM version 20.1.0" and commit 467a9a1... in libclang.dll |
| consumers idaclang.dll / idaclang.exe, no static importer | PASS | w2:25-31 (0 PE imports; dynamic LoadLibrary/GetProcAddress; 122 referenced names all exported) |

## 3. F663-F670 - Qt6

| claim | verdict | reason |
|---|---|---|
| Qt6Core 8,143 exports | PASS | runtimes-w3-findings.md:38; my independent parse: 8,143 |
| Qt6Gui 9,981 exports | PASS | runtimes-w4-findings.md:40; independent parse: 9,981 |
| Qt6Widgets 8,470 exports (8,192 named + 278 ordinal-only) | PASS | runtimes-w5-findings.md:45-46; independent parse: 8,470 |
| Qt6OpenGL 15,766; Qt6Svg 887; Qt6PrintSupport 473; Qt6Xml 283; Qt6OpenGLWidgets 42 | PASS | runtimes-w8-findings.md sections; independent parse reproduces all five exactly (15,766 / 887 / 473 / 283 / 42) |
| Qt 6.8.2 | PASS | every evidence file states FileVersion 6.8.2.0; independently each of the eight Qt6 DLLs contains '6.8.2' in its UTF-16 version resource |

pefile 8,192-vs-15,766 discrepancy for Qt6OpenGL: EXPLAINED by the evidence. runtimes-w8-findings.md:6-7
states pefile "silently caps export parsing at its safety boundary (it reported 8,192 of Qt6OpenGL's
15,766 named exports)" and that an independent Python struct parse of the raw NumberOfNames/
AddressOfNames was used instead. Raw `zerg-work/runtimes-w8/final.json` retains
export_count/nfuncs/nnames = 15,766, and my own independent parse reads NumberOfFunctions =
NumberOfNames = 15,766 - so the 15,766 side is triple-confirmed. The 8,192 figure itself exists only
in the prose (not in the raw JSON), but it matches pefile's known 8,192-symbol safety cap and is
consistent with the verified explanation.

## 4. F666 - PySide6 6.8.0; F671 - no Python DLL

| claim | verdict | reason |
|---|---|---|
| PySide6/shiboken6 6.8.0 | PASS | runtimes-w6-findings.md:59-60; read directly on disk: `python\PySide6\__init__.py` `__version__ = "6.8.0"`, shiboken6 same, max Python 3.13 |
| NO python3*.dll ships in the install | PASS | runtimes-w9-findings.md:9-15; independently confirmed: recursive search of the install finds no python3*.dll |
| 57 PEs import python3.dll (4,809 symbols): 49 _ida_*.pyd, 6 PySide6, 2 shiboken6; zero versioned python3NN.dll importers | PASS | w9:57-64; raw `runtimes-w9/consumers.json` re-counted: 57 entries, all python3.dll, 4,809 symbols, 49 lib-dynload _ida_*.pyd, 6 PySide6, 2 shiboken6 |
| 271-PE sweep basis | PASS | w1/w2/w6/w8/w9 all say 271; independent count of *.dll/*.exe/*.pyd under the install: 271 |

## 5. F674/F676 - plugin DLLs

| claim | verdict | reason |
|---|---|---|
| 51 plugin DLLs, all export PLUGIN, all import ida.dll (8-512, 7,116 total) | PASS | runtimes-w12-findings.md:10-13; raw `plugin-inventory.tsv`: 51 rows, PluginExports=PLUGIN for all 51, ImportsIda=True for all, IdaImportCount sum 7,116, min 8 / max 512 |
| svdimport.dll is inventory-only in the report | PASS | w12:14,74 |
| svdimport imports 52 ida.dll functions | PASS | runtimes-w13-findings.md:44-60 (family table sums to 52); plugin-inventory.tsv svdimport row IdaImportCount=52 |

## Defect list (Audit 2)

None. All requested numbers matched the evidence; no claim needed an UNVERIFIABLE verdict.

---

# Audit 3 - F619-F659, verifier-w1

Read-only check against `ida-re/evidence` (findings + `dll-decomp`) and the install tree. Line counts
are physical lines of the cited `.c` files.

## 1. F620/F633 - the '32'-strip mechanism

| pair | verdict | reason |
|---|---|---|
| get_loader_name_from_dll ida32 0x100253040 (45 lines) vs ida.dll 0x10025e4d0 (44 lines) | PASS | `dll_get_loader_name_from_dll_100253040_ida32.dll.c:38-39` has `puVar3[-2] == '3' && puVar3[-1] == '2'`; the ida.dll file has no '3'/'2' test |
| get_idp_name ida32 0x1000a1b90 (37) vs ida.dll 0x1000a4eb0 (37) | PASS | `dll_get_idp_name_1000a1b90_ida32.dll.c:20-21` has the same two-byte test; `dll_get_idp_name_1000a4eb0.c` has none |
| get_loader_name ida32 0x100252f00 (62) vs ida.dll 0x10025e3b0 (58) | PASS | `dll_get_loader_name_100252f00_ida32.dll.c:47-48` has it; `dll_get_loader_name_10025e3b0_ida.dll.c` has none |

## 2. Shipping claims

| claim | verdict | reason |
|---|---|---|
| F627: msp430 ships as `procs\msp430.py` | PASS | file exists, 1,420 lines (as F651 says); 27 `def`s incl. `__init__` (= 26 methods if the ctor is not counted); the three "interr" substring hits are the mnemonics reti/dint/eint, not interr() calls |
| F629: mn103 and m70k have no DLL | PASS | recursive search of the install: 0 file hits for each; procs\ has 69 DLLs and no mn103/m70k module |
| F642: st62, tlcs900, ez80, st8 do not ship | PASS | 0 hits for st62/ez80/st8; only `tools\loadint\tlcs900.cmt` for tlcs900 - a loader comment file, not a processor DLL |
| F645: hexagon does not ship | PASS | 0 file hits in the whole install |
| F651: st10 ships only as `cfg\st10.cfg` (consumed by c166.dll) | PASS | `cfg\st10.cfg` exists; no st10 DLL; `procs\c166.dll` exists |

## 3. F635 CPU-name table and F640 subtarget mapping

| claim | verdict | reason |
|---|---|---|
| F635: mc8.dll CPU-name table at 0x130009bf0 lists 6809, 6808, hcs08, 6805, 6811, 6801, 6803, 6800 | PASS | independently dumped the qword table at RVA 0x9bf0 in mc8.dll: exactly those eight strings, then 6301, 6303, NULL. Also named in procs-body-w68-findings.md:23 and ghidra-procs-lph-batch6.log:191. Note: the report quotes only the first eight of ten entries |
| F640: mipsb/mipsr/mipsrl are subtargets 1/3/2 of mips.dll | PASS | procs-body-w58-findings.md:16-21 gives index order 0 mipsl, 1 mipsb, 2 mipsrl, 3 mipsr; independently mips.dll contains mipsb/mipsl/mipsr/mipsrl strings and no mips3 |

## 4. Logic-difference pairs - both files exist, line counts

| F entry | stated | files (actual lines) | verdict |
|---|---|---|---|
| F616 | 363 vs 371 | dll_set_processor_type_1000a4f30.c (371, ida.dll) / dll_set_processor_type_1000a1c30_ida32.dll.c (363) | PASS with note: both numbers match the pair, but F616 names ida.dll first and then writes "(363 vs 371)" - reversed order (ida.dll is 371, ida32 is 363) |
| F647 | 383 vs 363 | dll_init_plugins_100114f80_ida32.dll.c (383) / dll_init_plugins_10011b160_ida.dll.c (363) | PASS |
| F657 | 112 vs 179 | dll_init_database_1000557c0_ida32.dll.c (112) / dll_init_database_100056d00_ida.dll.c (179) | PASS |
| F658 | 165 vs 168 | dll_save_database_100201820_ida32.dll.c (165) / dll_save_database_10020b7f0_ida.dll.c (168) | PASS |

## 5. ida32 running totals F618-F659

PASS. Extracted every "UNIQUE TOTAL" from F611 onward: 595 (F611) -> 603 -> 611 (F618) -> 619 ->
627 -> 635 -> 643 -> 651 -> 659 -> 667 -> 675 -> 683 -> 691 -> 699 -> 707 -> 715 -> 723 -> 731 ->
739 -> 747 -> 755 -> 763 -> 771 -> 779 -> 787 (F655) - every round is exactly +8, including all 22
ida32 rounds inside F619-F659. No arithmetic inconsistency.

## Defect list (Audit 3)

None that changes a number. One cosmetic ordering slip: F616's "(363 vs 371)" is written in the
reverse order of the pair it names (ida.dll is the 371-line file, ida32 the 363-line one).

---

# Audit 4 - foundational range F300-F380, verifier-w1

Read-only check against `ida-re/evidence`, `ida-re/tools/coverage_now.py` and the install tree.

## 1. F310 - ida.dll export coverage 1897/1897

| claim | verdict | reason |
|---|---|---|
| ida.dll has 1,897 exports, all covered | PASS | `ida-dll-exports.txt` holds 1,897 non-empty lines, 1,897 distinct names; running `coverage_now.py` live: "ida.dll exports: 1897 ... union covered: 1897, remaining: 0" |
| F310 is the final 58-name sweep | PASS | the F310 entry contains exactly 58 distinct name+address pairs |
| stored coverage snapshot | PASS with note | `coverage-now.txt` is a STALE earlier snapshot (278 covered / 1,619 remaining); the live tool output is 1,897/0. Snapshot drift, not an error in the claim |

## 2. F379, F371, F465 - .i64 identity/checksum model

| claim | verdict | reason |
|---|---|---|
| F379: identity is at file +0x5d (not H6's +0x60), random per-db value | PASS | i64trace-findings.md:14,27,101 ("file +0x5d, struct +0x125", qmemcpy, gen_rand_buf/CryptGenRandom) |
| F379: 0xed + sum(six sizes) + 4 = file size in all five samples | PASS | i64trace-findings.md:92-93, e.g. tiny-pe 49152+16384+16384+0+84+553 = 82557; 82557+0xed+4 = 82798 = file size |
| F371: idx 76 key 0x516 marker 0x53; idx 80 key 0x545 marker 0x53; idx 92 key -5 marker 0x41 | PASS | inf-field-table.txt:77,81,93 match exactly; ghidra-inf-desc-checksums.log exists and dumps the same descriptor name pointers 0x1019a7688 / 0x1019a76b8 |
| F465: page model is checksum-free; 6-byte header; limits 0x204/0x404/0x60e | PASS | btree-w1-findings.md section 7 "Checksum verdict: NO per-page checksum", header 6 bytes (line 62), limits at lines 109-112 |

## 3. F333 - 187-DLL inventory

| claim | verdict | reason |
|---|---|---|
| 187 shipped DLLs | PASS | `dll-inventory.tsv` has exactly 187 non-empty data rows (first row clp64.dll) |

## 4. Three specific addresses from F300-F380

| address | claimed role | verdict | reason |
|---|---|---|---|
| 0x10011d7d0 | F303 simpleline_place_t__compare, with compare2 resolving to the SAME function | PASS | `dll_simpleline_place_t__compare_10011d7d0.c` ("resolved: simpleline_place_t__compare @ 10011d7d0") and `dll_simpleline_place_t__compare2_10011d7d0.c` both exist at that address |
| 0x180001c90 (interr 0x7797) | F323 idapython3 init raises interr(0x7797) when the Python C-API table is missing | PASS | `dll_0x180001c90_180001c90.c:59` contains `interr(0x7797);` |
| z80 LPH [33] | F339 0xffffffff80000000 = 32-bit address mask | PASS | ghidra-z80-lph-table.log:77 `[33] 130010108 = 0xffffffff80000000` |

## 5. F369 - procs selector 0x59

| claim | verdict | reason |
|---|---|---|
| ARM init FUN_1300223a0 gates on param_2 == 0x59 | PASS | dll-decomp/dll_0x1300223a0_1300223a0.c:11 `if (param_2 != 0x59) {` |
| x86 init FUN_13005b0c0 gates on param_2 == 0x59 | PASS | dll-decomp/dll_0x13005b0c0_13005b0c0.c:11 `if (param_2 != 0x59) {` |

## Defect list (Audit 4)

None. One note: `coverage-now.txt` in evidence is an outdated snapshot; the live coverage tool
reports 1,897/1,897 covered (remaining 0).

---

# Audit 5 - F100-F300 (ida.exe / early-DLL range), verifier-w1

201 F entries (F100-F300 inclusive), read as full blocks (heading + body). Read-only check against
`ida-re/evidence` and the install tree.

## 1. Entries claiming ida.exe functions analyzed

| claim | verdict | reason |
|---|---|---|
| three F entries with analyzed ida.exe functions | UNVERIFIABLE (not applicable) | no entry in F100-F300 claims analysis of an ida.exe function; the ida.exe findings are F1-F12, outside this range |
| auxiliary: the ida.exe mentions in range cite ida.dll addresses | PASS | F174, F221, F252, F270, F275 mention ida.exe only in prose; their cited exports hvui_get_idaexe_path, pack_dw, qmutex_lock, qvprintf are all present in ida-dll-exports.txt (mbui_place_t is a type, not an export) |

## 2. Entries citing REA evidence IDs

| claim | verdict | reason |
|---|---|---|
| three cited REA evidence IDs | UNVERIFIABLE (not applicable) | no entry in F100-F300 cites an ev_<hex> REA evidence ID (the ev_ matches are the word "event") |
| auxiliary: evidence files cited by three range entries exist | PASS | idalib-findings.md (F121), libsrest-findings.md (F139), ida5-findings.md (F163) all present in ida-re/evidence |

## 3. Count claims

| F entry | claim | verdict | reason |
|---|---|---|---|
| F121 | idalib.dll 7 exports, 762 ida.dll imports | PASS | idalib-findings.md:6,18,22; independently re-parsed idalib.dll: 7 exports; own import-table parse: 762 from ida.dll |
| F139 | idalib32 7 exports / 761 ida32 imports; libdwarf 345; libSwiftDemangle 5; librustdemangle 1 | PASS | libsrest-findings.md:10,12,41,55,79; independent export parse 345/5/1; own import parse idalib32 <- ida32.dll = 761 |
| F163 | 24 exports decompiled in one run, 10 written up | PASS | ida5-findings.md:6 says 24 candidate exports decompiled in a single -process run; the entry lists exactly 10 names |

## 4. Address uniqueness spot-check

| address | role | verdict | reason |
|---|---|---|---|
| 0x1800c0680 | F121 idalib init_library | PASS | corpus hits only idalib-findings.md:13,26 (its own evidence) |
| 0x180043a00 | F139 libdwarf dwarf_attr | PASS with note | libsrest-findings.md:48 (own) plus libdwarf-deep-findings.md:77 - an earlier F338 mention of the SAME export, corroborating, not a conflicting section |
| 0x10025e700 | F163 mem2base | PASS | corpus hit only ida5-findings.md:43 |

## 5. Entries citing the shared Ghidra project

None in F100-F300. (Nearest cases outside the range: F332 states it decompiled ida32.dll "in the
shared project", and the plan text at report line 2881 refers to the existing `ghidra-dll-project`.)

## Defect list (Audit 5)

None. Items 1 and 2 have no matching entries in this range, so they are marked not-applicable
rather than guessed; the auxiliary checks on the closest claims pass.

---

# Audit 6 - F380-F559, verifier-w1

180 entries read as full blocks. Read-only check against `ida-re/evidence`, `dll-decomp` and
`zerg-work`.

## 1. Loader callback convention [1]=accept, [2]=load

| loader | callbacks | verdict | reason |
|---|---|---|---|
| ELF (F380) | [1] 0x1400224f0, [2] 0x1400218f0 | PASS | `dll_0x1400224f0_1400224f0.c` is the accept path (reads the header, validates via FUN_140041eb0/FUN_140041680); `dll_0x1400218f0_1400218f0.c` (21 lines) funnels straight into the LOAD body FUN_140035780 then finalizes |
| NE (F388) | [1] 0x140001600, [2] 0x140001000 | PASS | `dll_0x140001600_140001600.c` reads 0x1c bytes, checks NE/MZ, seeks e_lfanew, reads 0x40, checks NE and picks the format-name table (accept); `dll_0x140001000_140001000.c` parses the 0x80-byte NE header and drives segment creation (load) |

Supporting: loader-body-w2-findings.md documents six accept/load pairs, F413 (loader-body-w3)
states the convention is universal and F380 corrects F335's ELF role guess to [1]=accept/[2]=load/[3]=save.

## 2. F432/F514 plugin vtables

| address | claim | verdict | reason |
|---|---|---|---|
| 0x1802e8180 | F432: hexx64 state vtable with 4 slots | PASS | plugin-chain-w6-findings.md:43,49 (raw DumpQwords dump + all four slots decompiled; summary at line 775) |
| 0x1802d5f60 | F514: hexmips bank, main table 0x1802d5fb0 + five interior views | PASS | plugin-chain-w7-findings.md:131-135 (bank dump showing six interior interface pointers) and line 583 |

## 3. F507 - 48 hexdsp families

PASS. hexapi-w12-findings.md:24-31 lists 41 already-merged families (5+4+4+4+4+4+4+4+4+4) plus the
seven remaining (1, 2, 3, 6, 7, 12, 47) = 48, and explicitly excludes family 48 (the four-opcode
incomplete tail at 0x270-0x273). 13 opcodes x 48 families = 624 opcodes + 1 tail opcode = the 625
opcodes of F402's dispatcher.

## 4. ida32 running-total chain F380-F559

PASS with the bookkeeping deviations the report itself documents. Extracted totals in order:
50 (F381, spelled out) -> 58 (F384) -> 66 (F385) -> 69 (F394) -> 77 (F396) -> 85 (F400) -> 93 ->
101 -> 109 -> 117 -> 125 -> 133 -> 141 -> 149 -> 157 -> 165 -> 173 -> 181 -> 189 -> 197 -> 205 ->
213 -> 221 -> 229 -> 237 -> 245 -> 253 -> 261 -> 269 -> 277 -> 285 -> 293 -> 301 -> 309 -> 317 ->
325 -> 333 -> 341 -> 349 -> 357 -> 365 -> 373 (F529) -> 381 -> 389 -> 397 -> 405 -> 413 -> 421 ->
427 (F548) -> 435 -> 443 -> 451 (F557). Every consecutive step is +8 except:
- F394: 66 -> 69 (+3), because five of its eight exports were already compared (F372/F381) - documented in F394;
- F548: 421 -> 427 (+6), because del_segm (F381) and get_selector_qty (F385) were already compared - documented in F548 (worker said 429, corrected to 427);
- F396: the worker said 74 but the unique total is 77 - documented correction (not a chain break: 69 + 8 = 77).
No unexplained arithmetic inconsistency.

## 5. Three addresses - uniqueness

| address | entry | verdict | reason |
|---|---|---|---|
| 0x140001120 | F399 w32run load | PASS | corpus hits only in its own evidence (`dll_0x140001120_140001120.c`, ghidra-w32run-core1.log) |
| 0x180232560 | F402 hexdsp table | PASS | earliest hit is F402's own hexdispatch-w2-findings.md; the hexapi-w2..w12 hits are later waves working over the same table |
| 0x13001c8e0 | F391 mips init | PASS with note | corpus hits include earlier mips waves (procs-body-w3/w15 findings and ghidra logs) that reference the same mips LPH/init table - references to the same object, not a conflicting section |

## Defect list (Audit 6)

None. Two running-total deviations (+3 at F394, +6 at F548) are the report's own documented
dedup bookkeeping, not errors.
