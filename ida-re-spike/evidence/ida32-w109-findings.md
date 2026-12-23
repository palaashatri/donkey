# ida32-w109 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w109 (swarm worker). Own scope: comparison of eight ida32.dll functions against
their ida.dll twins. Nothing else touched; the shared projects, the report and the board were
read-only.

## Selection

Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`del_regvar`, `del_sourcefile`, `del_til`, `cleanup_name`, `clear_strlist`, `compile_idc_text`,
`auto_is_ok`, `cancel_undo_point`.

Verification against the record (independent script, not a name list):
- 113 `ida32-*findings.md` files, the report and the board were scanned. Every candidate name has
  **zero whole-token mentions** in the findings corpus, and the **ida32 address of each of the
  eight occurs zero times** in the whole `ida-re` record (decisive check: every earlier comparison
  cites the ida32 address, validated on the known pairs such as `get_loader_name`).
- The report mentions each name only in ida.dll-side catalog sections (F60/F72/F108/F109/F128/
  F152/F156/F216 context, always with the ida64 address `0x100...`), never as an ida32 pair.
- `dll-decomp` holds an ida.dll evidence file for all eight; the fresh ida.dll decompiles were
  checked byte-identical to those evidence files (provenance below).
- None is one of the seven known logic-differing exports (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w109\ghidra-proj` (project `ida32w109`, program names
   `ida32.dll` and `ida.dll`) with `-noanalysis`, 8 GB heap (`JAVA_TOOL_OPTIONS=-Xmx8g`),
   JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `DecompileSelected.java`
   (`ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `zerg-work\ida32-w109\decomp-ida32` and `decomp-ida64`.
3. Normalization and diff with `zerg-work\ida32-w109\work\diff_pairs.py` (same rules as the
   earlier ida32 rounds): std rules strip the 3-line header, comments, address-suffixed symbols
   (`FUN_`, `func_0x`, `UNK_`, `DAT_`, `local_`, `Stack_`, ...), `(ram,0x...)` and any hex token
   `>= 0x100000000`; extended rules additionally unify scalar widths
   (`undefined4/8`, `int/long/ulonglong/...`, `byte/word/dword/qword`, `0xffffffff[ffffffff]`).

Addresses were confirmed twice: from the PE export table and from Ghidra's resolved entry points
(the `// resolved:` header of each decompile) - both agree.

## Results

| export | ida32 address | ida.dll address | raw diff | std diff | extended diff | verdict |
|---|---|---|---|---|---|---|
| `del_regvar` | `0x10024d160` | `0x100258300` | 6 | 4 | 2 | WIDTH-ONLY |
| `del_sourcefile` | `0x100079750` | `0x10007bf60` | 40 | 36 | 32 | WIDTH-ONLY |
| `del_til` | `0x100264f70` | `0x100270a90` | 16 | 2 | 2 | WIDTH-ONLY |
| `cleanup_name` | `0x100094280` | `0x1000970f0` | 6 | 4 | 2 | WIDTH-ONLY |
| `clear_strlist` | `0x1002db110` | `0x1002e76d0` | 12 | 10 | 10 | WIDTH-ONLY |
| `compile_idc_text` | `0x100345560` | `0x100353010` | 12 | 0 | 0 | IDENTICAL |
| `auto_is_ok` | `0x1000ecde0` | `0x1000f1760` | 62 | 60 | 58 | WIDTH-ONLY |
| `cancel_undo_point` | `0x100108930` | `0x10010ea10` | 16 | 2 | 2 | WIDTH-ONLY |

No export of this round has a logic difference. The seven logic-differing exports of the record
are unchanged.

## Adjudication of the residual (extended-rule) lines

All residual lines are one of the two documented data-model artifacts:
- the kernel/global context pointer at `+0x5a8` (ida32) vs `+0x668` (ida64), a `0xc0` shift
  (`+0x628` vs `+0x6e8`, `+0x658` vs `+0x718`), and
- inner struct offsets that move because `ea_t`/pointer-sized members are 4 bytes shorter in
  ida32 (`+0x440` vs `+0x468`, `+0x54` vs `+0x74`, `+0x1c` vs `+0x20`, ...).

Per export:
- `del_regvar`, `cleanup_name`: one-line forwarders into the kernel (`FUN_10024c880` /
  `FUN_100087fd0`); only the context offset and two `undefined4` vs `undefined8` parameters differ.
- `del_til`: identical body (qvector reserve, `func_0x1015e...` helpers, `FUN_100256190` /
  `FUN_1002619e0` call, error report `0x95`); only the context offset differs.
- `compile_idc_text`: byte-identical after address normalization (same mutex lock/unlock
  structure, `lex_init_string`+compiler call); mutex and callees are at different addresses.
- `cancel_undo_point`: identical journal-cancel body; the only difference is the context slot
  (`+0x658` vs `+0x718`).
- `del_sourcefile`: same condition chain (source-file container empty / iterator equality /
  `param_1` range check), same five calls in the same order; `param_1` is `uint` in ida32 and
  `ulonglong` in ida64, i.e. the `ea_t` width.
- `auto_is_ok`: same phase-mask loop (`0xe` phases, pending-map tree walk, first pending index or
  1 when all done); the two builds differ in the mask/pending offsets (`+0x54`/`+0x70` vs
  `+0x74`/`+0x90`) and in tree-node field offsets shifted by the 4-byte `ea_t` field.
- `clear_strlist`: passed to the same vtable slot (`+0x40`) on the same settings object. The
  stack temporary is a `range_t` (two `ea_t`): ida32 initializes **one** qword
  (`mov qword ptr [rsp+0x30], 0xffffffffffffffff`; range_t = 2 x 4 bytes) while ida64
  initializes **two** qwords (`[rsp+0x20]`, `[rsp+0x28]`; range_t = 2 x 8 bytes). Verified by
  direct disassembly with Capstone on both PE sections - a pure `ea_t`-width difference, not a
  logic change.

## Evidence

- Decompiles: `C:\Users\palaa\code\zerg-work\ida32-w109\decomp-ida32\dll_<name>_<addr>_ida32.dll.c`
  and `...\decomp-ida64\dll_<name>_<addr>_ida.dll.c` (8 + 8 files).
- Diffs: `C:\Users\palaa\code\zerg-work\ida32-w109\work\diffs\<name>.{raw,diff,width}.diff`,
  results `...\work\diff-results.json`, driver `...\work\diff_pairs.py`.
- ida.dll provenance: for all eight, the fresh ida64 decompile body is **identical** to the
  existing `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c` evidence file.
- Ghidra project: `C:\Users\palaa\code\zerg-work\ida32-w109\ghidra-proj` (project `ida32w109`,
  one import each of `ida32.dll` and `ida.dll`, `-noanalysis`).
- Selection checks: `...\work\` scripts/output - 583 candidates remained after the conservative
  mention filter; all eight chosen have zero findings-corpus mentions and zero ida32-address
  hits in the report.

Bookkeeping: 8 new unique exports compared. Running ida32 total 899 (891 + 8). Logic-differing
set unchanged at seven.
