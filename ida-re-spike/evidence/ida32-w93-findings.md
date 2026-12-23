# ida32-w93 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w93 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w93/ghidra-project` (project `ida32w93`), one import each of `ida32.dll` and
`ida.dll` with `-noanalysis` (8 GB heap via `GHIDRA_HEADLESS_MAXMEM=8G`, JDK 25
`C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`), decompiled by name with
`ida-re/tools/ghidra-scripts/DecompileSelected.java`. Raw decompiles in
`zerg-work/ida32-w93/decomp-ida32` and `decomp-ida`; normalized diffs in
`zerg-work/ida32-w93/diffs/` and `normalized/diff-results.json` (driver
`scripts/diff_pairs2.py`).

Both binaries are the AMD64 PEs from `C:\Program Files\IDA Professional 9.3` (image base
`0x100000000` in this project).

## Selection

The already-compared set was rebuilt from `ida-re/evidence/*ida32*findings*.md` summary-table
rows plus every retained `*_ida32.dll.c` decompile artifact across `zerg-work/`
(`scripts/already_compared.py`): **750 unique names**. Candidates were restricted to exports of
`ida32-dll-exports.txt` having exactly one `dll-decomp` evidence file matching exactly
`dll_<name>_<hexaddr>.c` whose `<hexaddr>` equals the real ida.dll export address, excluding the
seven known logic-differing exports (`init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`). Each of the
eight chosen was then re-checked (scripts/verify_picks2.py) to be:
absent from the 750-name set, absent from every `*ida32*findings*.md` file, absent from
`swarm-board.md`, and absent from every report F-entry that mentions ida32. They appear in the
report only as ida.dll-side export documentation (F199/F223/F279/F293 families), never as ida32
comparisons.

Addresses were resolved twice: from the Ghidra-resolved export symbols during decompilation and
independently from each PE export directory (scripts/verify_addresses2.py) - all 16 addresses
MATCH. The eight ida.dll evidence twins in `dll-decomp` were provenance-checked against the
fresh ida.dll decompiles (scripts/check_evidence_twin2.py): 8/8 match with no body difference
(the only residual lines are unresolved thunks `func_0x...` in this no-analysis project where
the evidence file printed the resolved name, e.g. `qfree`, `get_idati`, `get_merge_state`).

## Normalization

Addresses (prefixed symbols `FUN_`/`UNK_`/`DAT_`/`LAB_`/`code_r0x`/`func_0x`/`lRam`/`puRam`/...,
`0x`-prefixed and bare image-range hex) replaced with `<ADDR>`, and the per-line
`/* <addr>  <ordinal>  <name> */` comment folded to `/* <ADDR>  <ORD>  <name> */`.
Diff-line counts are changed (+/-) lines of the unified diff after that normalization.

## Results

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines | verdict |
|---|---|---|---|---|---|
| read_ioports | 0x101926db0 | 0x10193e8e0 | no | 892 | width-only (+ inlining) |
| idt_open | 0x100300780 | 0x10030dea0 | yes | 0 | identical |
| delete_switch_table | 0x10013ae00 | 0x100148380 | no | 237 | width-only |
| get_fixups | 0x10009ada0 | 0x10009ddd0 | no | 184 | width-only |
| set_cp_validity | 0x100095550 | 0x100098450 | yes | 0 | identical |
| find_notype | 0x1001e44e0 | 0x1001edc10 | no | 279 | width-only (+ ctor inlining) |
| get_tinfo_tid | 0x1000de2a0 | 0x1000e1ec0 | no | 50 | width-only |
| get_debug_name | 0x1000946e0 | 0x100097550 | no | 34 | width-only |

**No new logic difference.** The logic-differing set stays at seven
(`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`, `get_loader_name_from_dll`).

## Per-export adjudication

- **read_ioports** (892 lines; ida32 742 vs ida 632 decompiled lines): the largest residual, all
  width plus inlining. Same ioport-record stride `0x58` and same sub-vector stride `0x30` in both
  builds; the record's sub-vector lives at +0x38 with count +0x40 and capacity +0x48 in both.
  Differences: `param_1`/`param_2` pointer types and 4- vs 8-byte element stores (the 0x58-byte
  record is zero-filled as 22 dwords vs 11 qwords); qvector count/capacity and ea fields read as
  `uint` vs `ulonglong`; `atoea` target 4 vs 8 bytes. In ida.dll the sub-vector grow/shrink and
  fill-copy are outlined helpers (`FUN_...`), in ida32.dll the same code is inlined
  (explicit `qvector_reserve(...,0x30)` + per-element qstring copy with `qalloc_or_throw`), which
  accounts for most of the line delta. Same branches, same constants, same call sequence.
- **idt_open** (0 lines): byte-for-byte equal after address normalization.
- **delete_switch_table** (237 lines): kernel struct shift (+0x668/+0x5a8, `puVar1+0xd`/+0xc,
  sub-field +0x18/+8), switch_info_t field offsets (+0x20/+0x14, +0x18/+0x10), the -1 sentinel
  8 vs 4 bytes, and the {ea, tag} iterator pair 8+1 vs 4+1 bytes. One residual noted: ida.dll
  masks the computed case address with `& *(ulonglong *)(ctx[3] + 0x10)` while ida32.dll keeps
  plain 32-bit `uint` arithmetic (no mask). This is an address-space clamp elided under 32-bit
  truncation - not a branch, constant or call-count change (both still call the same ea setter
  twice, base then adjusted). The mask's runtime value cannot be proven from the decompile.
- **get_fixups** (184 lines): same RB-tree walk and same `interr(0x60b)`/`swi(3)` trap; the
  fixup record qvector element is 0x30 bytes with 8-byte members in ida.dll vs 0x1c with 4-byte
  members in ida32.dll (reserve, field offsets and zero-init all shift accordingly); node key at
  +0x20 vs +0x1c; kernel fields +0x668/+0x5a8, `[0xfa]`/`[0xec]`, +2000/+0x760; BADADDR
  0xffffffffffffffff vs 0xffffffff; `param_2` ea is pointer vs uint. Same loop, same qvector
  reserve element-size difference in lockstep with the struct sizes.
- **set_cp_validity** (0 lines): byte-for-byte equal after address normalization.
- **find_notype** (279 lines): EA parameter and callui out-params 8 vs 4 bytes; kernel
  +0x668/+0x5a8; `param_1 + delta` 64- vs 32-bit; BADADDR width; the 16-element output array is
  `longlong[16]` vs `int[16]`; initializer -1 differs 0xffffffffffffffff vs 0xffffffff. The
  stack object that ida.dll shows as a 368-byte array initialized by a constructor call is in
  ida32.dll shown as individual fields initialized inline (ctor inlining), same field pattern
  (qword -1, zeros, dword -1). All masks (0xf00000 / 0xf000000 families) and constants
  (0x14, 4, 0x20000, -0x10000) match.
- **get_tinfo_tid** (50 lines): BADADDR 0xffffffffffffffff vs 0xffffffff (all returns), kernel
  fields +0x700/+0x640 and +0x668/+0x5a8, and the 64-bit-wide node compare
  `puVar7[2] != 0xffffffffffffffff` vs `(int)puVar7[2] != -1`. Same branches, same calls.
- **get_debug_name** (34 lines): out-param `ulonglong *` vs `uint *` (key value stored 8 vs 4
  bytes), kernel +0x668/+0x5a8 and +0x698/+0x5d8, RB-node field offset +0x40/+0x38, and key
  compares `(ulonglong)node[4]` vs `*(uint *)(node+4)`. Control flow identical.

## Evidence

- `zerg-work/ida32-w93/decomp-ida/` and `decomp-ida32/` - the 16 fresh decompiles
  (`dll_<name>_<addr>_ida.dll.c`, `dll_<name>_<addr>_ida32.dll.c`).
- `zerg-work/ida32-w93/diffs/` - per-export normalized unified diffs.
- `zerg-work/ida32-w93/normalized/diff-results.json` - machine-readable results.
- `zerg-work/ida32-w93/scripts/` - selection (`select2.py`, `verify_picks2.py`), addresses
  (`verify_addresses2.py`), diff (`diff_pairs2.py`), provenance (`check_evidence_twin2.py`).
