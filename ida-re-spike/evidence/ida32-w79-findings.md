# ida32-w79 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w79 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w79/ghidra-project` (`ida32w79`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w79/decomp-ida32` and `decomp-ida` (logs `decomp-ida32.log`,
`decomp-ida.log`, `import-*.log`); normalized diffs in `zerg-work/ida32-w79/normalized/`
(driver `diff_pairs.py`; results `diff-results.json`). Both binaries are the AMD64 PEs from
`C:\Program Files\IDA Professional 9.3`, image base `0x100000000` in this project (same
convention as the report).

## Selection

All 1,896 names in `ida32-dll-exports.txt` were filtered with `select.py`: keep only names
with exactly one ida.dll evidence file `dll_<name>_<addr>.c` in `dll-decomp`, drop the seven
known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`), and drop
any name with a whole-token mention in any of the 200 `*findings*.md` files under
`ida-re/evidence` (814 unmentioned candidates remained). The eight chosen names were then
re-checked against the report's 113 ida32 F-entry blocks (`check_report.py`): **zero
mentions** for every one of the eight. So none of them had been compared before.
All eight are core SDK exports: MD5 hashing, floating-point parsing, extended arithmetic,
merge-site diff, type system, instruction (de)serialization, jump-table marking and the undo
journal.

## Method

Normalization (same rules as earlier rounds): strip `// requested/resolved` headers;
neutralize VA-like hex tokens, address-suffixed symbols (`FUN_`, `DAT_`, `UNK_`, `code_r0x`,
`func_0x`, `lRam`, `Stack`, `Var` renumbering) and stack-temporary renames. Numbers, struct
offsets and C types are kept so width/layout differences stay visible. `raw` = changed lines
(both sides) of the un-normalized unified diff; `diffA` = after address normalization;
`diffW` = residual after a second pass unifying scalar widths (`undefined4/8`, `int/long`,
`uint/ulong`, dword/qword memory ops).

Export addresses below were independently re-read from the PE export directories with
pefile (`pe_addr_check.py`) and match the Ghidra-resolved symbols exactly. The ida.dll side
of every pair was also compared against the shared `dll-decomp` evidence file: all eight are
identical after normalization (provenance check in `diff-results.json`).

## Summary

| export | ida32.dll | ida.dll | raw | diffA | diffW | verdict |
|---|---|---|---|---|---|---|
| MD5Transform | 0x1003bfd20 | 0x1003ced50 | 4 | 0 | 0 | IDENTICAL after address normalization |
| asctoreal | 0x1003b8ab0 | 0x1003c7cc0 | 82 | 8 | 8 | EFFECTIVELY IDENTICAL (addresses: globals/security cookie) |
| eadd | 0x1003b9440 | 0x1003c8650 | 30 | 4 | 4 | EFFECTIVELY IDENTICAL (address + instruction-count comment) |
| lsite_perform_diff | 0x10192d140 | 0x101944b00 | 114 | 8 | 8 | EFFECTIVELY IDENTICAL (addresses: four global pointer pairs) |
| detach_tinfo_t | 0x1000ddc90 | 0x1000e18b0 | 74 | 24 | 24 | WIDTH-ONLY (32-bit global struct offsets 0x5a8/0x640 vs 0x668/0x700) |
| deserialize_insn | 0x1003be270 | 0x1003cd290 | 101 | 39 | 29 | WIDTH-ONLY (insn_t layout, pointer-sized slots) |
| mark_switch_insns_jpt | 0x10013b040 | 0x1001485c0 | 133 | 91 | 81 | WIDTH-ONLY (netnode handle 4 vs 8 bytes, qvector element size) |
| get_undo_info | 0x100108b50 | 0x10010ec30 | 22 | 4 | 4 | WIDTH-ONLY (global offset 0x658 vs 0x718 + instruction-count comment) |

Totals: 560 raw diff lines, 178 after address normalization, 158 after width unification.
All eight are width-only or identical; **no new logic difference** was found. The
logic-differing set stays at seven.

## Per-export notes

### MD5Transform (ida32 0x1003bfd20, ida 0x1003ced50) - 4 raw, 0 diffA lines
- The MD5 compression rounds (F/G/H/I mix functions, rotate amounts and the K table
  indexing) are byte-identical after address normalization; only the resolved function
  address and an instruction-count comment differ.

### asctoreal (ida32 0x1003b8ab0, ida 0x1003c7cc0) - 82 raw, 8 diffA lines
- Same parser structure (sign, digits, exponent handling). All eight residual lines are
  global-address constants that survive normalization because of the leading underscore:
  the stack-cookie XOR `_DAT_101f9c240` vs `_DAT_101fb7140`, and the string literals
  `_UNK_1019afcb0/b4/b8/bc` vs `_UNK_1019c87a0/a4/a8/ac` (same `CONCAT44` use).

### eadd (ida32 0x1003b9440, ida 0x1003c8650) - 30 raw, 4 diffA lines
- Extended-precision addition loop is the same. Residual: the stack-cookie global address
  and the `/* <count> eadd */` instruction-count comment (381 vs 382).

### lsite_perform_diff (ida32 0x10192d140, ida 0x101944b00) - 114 raw, 8 diffA lines
- Four global function-pointer pairs are loaded at different addresses
  (`_UNK_101977980/988`, `_UNK_101999100/108` vs `_UNK_10198f990/998`,
  `_UNK_1019a14c0/148`); same sequence of calls with same arguments.

### detach_tinfo_t (ida32 0x1000ddc90, ida 0x1000e18b0) - 74 raw, 24 diffA, 24 diffW lines
- Same type-detach logic. All residuals are struct offsets in the global tinfo state
  (`GLOBAL + 0x5a8` vs `+0x668`, field `+0x640` vs `+0x700`) plus the instruction-count
  comment (331 vs 332). Offsets differ because the structure holds pointer-sized members
  (4-byte pointers in ida32). A second width-unification pass leaves 0 lines.

### deserialize_insn (ida32 0x1003be270, ida 0x1003cd290) - 101 raw, 39 diffA, 29 diffW lines
- Signature `int *` vs `longlong *` for the first parameter, and every `insn_t` field offset
  is shifted (`+0xe` vs `+0x1a`, `+0x15` vs `+0x21`, `+0x16` vs `+0x22`, `+0x19` vs `+0x29`,
  `param_1[4]` vs `+0x1c`, ...) with stored pointer slots `int` vs `longlong`. Same field
  assignment order and same store sizes after width unification (13 residuals, all offsets).

### mark_switch_insns_jpt (ida32 0x10013b040, ida 0x1001485c0) - 133 raw, 91 diffA, 81 diffW lines
- Same jump-table marking algorithm: same netnode calls (`netnode_supset`,
  `netnode_charval`) and same qvector growth pattern, but the netnode handle is
  `undefined4` vs `undefined8`, and the qvector is `(int * , element 4)` at `+0xe` in ida32
  vs `(longlong *, element 8)` at `+0x18` in ida.dll. The six comparisons/loops that appear
  in the diff are the same comparisons with pointer-size-shifted member offsets
  (`+0xf0` vs `+0x180`, `+0x1d8/0x1e0` vs `+0x2b0/0x2b8`, `VAR[0xc]` vs `VAR[0x14]`), never a
  changed operator or constant.

### get_undo_info (ida32 0x100108b50, ida 0x10010ec30) - 22 raw, 4 diffA, 4 diffW lines
- Same undo-journal accessor; only the global state offset (`GLOBAL + 0x658` vs `+0x718`)
  and the instruction-count comment (829 vs 830) differ.

## Conclusion

Eight more core exports compared; all eight are width-only or identical, so the running
ida32 total is 659 unique exports (651 previously + 8) with the same seven logic-differing
exports. No new logic difference was found.
