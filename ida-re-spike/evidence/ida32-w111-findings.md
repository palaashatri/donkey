# ida32-w111 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w111 (swarm worker). Own scope: comparison of eight ida32.dll functions against
their ida.dll twins. Nothing else touched; the shared projects, the report and the board were
read-only.

## Selection

Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`netnode_supset_idx8`, `insn_add_dref`, `set_tinfo_attrs`, `get_dbctx_id`,
`register_loc_converter`, `op_adds_xrefs`, `l_compare2`, `make_linput`.

Verification against the record (script, not a name list):
- All 115 `ida32*findings.md` files were scanned. Every candidate name has **zero whole-token
  mentions** in the ida32 findings corpus.
- The **ida32 address of each of the eight occurs zero times** in the whole `ida-re` record
  (report, every evidence `.md`, board) - the decisive check used by the earlier rounds, since
  every prior comparison cites the ida32 address.
- `dll-decomp` holds an ida.dll evidence file for all eight; the fresh ida.dll decompiles were
  checked against those evidence files (provenance below).
- None is one of the seven known logic-differing exports (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w111\ghidra-proj` (project `ida32w111`, program names
   `ida32.dll` and `ida.dll`) with `-noanalysis`, 8 GB heap (`JAVA_TOOL_OPTIONS=-Xmx8g`),
   JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `DecompileSelected.java`
   (`ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `zerg-work\ida32-w111\decomp-ida32` and `decomp-ida64`.
3. Normalization and diff with `zerg-work\ida32-w111\work\diff_pairs.py` (same rules as the
   earlier ida32 rounds): std rules strip the 3-line header, comments, address-suffixed symbols
   (`FUN_`, `func_0x`, `code_r0x`, `UNK_`, `DAT_`, `local_`, `Stack_`, `Ram...`, ...),
   `(ram,0x...)` and any hex token `>= 0x100000000`; extended rules additionally unify scalar
   widths (`undefined4/8`, `int/long/ulonglong/...`, `byte/word/dword/qword`, `CONCAT`,
   `0xffffffff[ffffffff]`).

Addresses were confirmed twice: from the PE export table (pefile) and from Ghidra's resolved
entry points (the `// resolved:` header of each decompile) - both agree for all eight in both
builds.

## Results

| export | ida32 address | ida.dll address | raw diff | std diff | extended diff | verdict |
|---|---|---|---|---|---|---|
| `netnode_supset_idx8` | `0x100356c80` | `0x1003647c0` | 8 | 4 | 2 | WIDTH-ONLY |
| `insn_add_dref` | `0x1000b1e50` | `0x1000b51f0` | 52 | 42 | 40 | WIDTH-ONLY |
| `set_tinfo_attrs` | `0x1000de8a0` | `0x1000e24c0` | 20 | 4 | 4 | WIDTH-ONLY |
| `get_dbctx_id` | `0x10009c260` | `0x10009f3f0` | 12 | 0 | 0 | IDENTICAL |
| `register_loc_converter` | `0x1000fe7a0` | `0x100104470` | 8 | 0 | 0 | IDENTICAL |
| `op_adds_xrefs` | `0x10007b370` | `0x10007dcc0` | 6 | 0 | 0 | IDENTICAL |
| `l_compare2` | `0x10012b960` | `0x100138b10` | 4 | 0 | 0 | IDENTICAL |
| `make_linput` | `0x1003b01b0` | `0x1003bf1d0` | 6 | 0 | 0 | IDENTICAL |

No export of this round has a logic difference. The seven logic-differing exports of the record
are unchanged. 58 std diff lines total; five identical pairs.

## Adjudication of the residual (extended-rule) lines

All residual lines are the documented data-model artifacts (kernel context pointer `+0x5a8`
ida32 vs `+0x668` ida64, `0xc0` shift; inner offsets move by EA/pointer width):
- `netnode_supset_idx8`: node-number parameter is `undefined4` (ida32) vs `undefined8`
  (ida64) - `size_t` width - and the context slot `+0x5e8` vs `+0x6a8`. Same single dispatch.
- `insn_add_dref`: `param_2` is `int` vs `longlong` (`ea_t`), `insn_t` fields
  `*(int *)(param_1 + 8)` vs `*(longlong *)(param_1 + 0x10)`, opcode field `+0x1a` vs `+0x2a`,
  operand stride `0x18` vs `0x28`, register classes `iVar` vs `lVar`. Same callees in the same
  order and identical flag masks (`0x600`/`0x200`/`0x400`/`0xf0000000`/`0x60000000`).
- `set_tinfo_attrs`: context slot `+0x5a8` vs `+0x668` and the type-interface field
  `+0x640` vs `+0x700`. Same qfree teardown and same call sequence.

## Evidence

- Decompiles: `C:\Users\palaa\code\zerg-work\ida32-w111\decomp-ida32\dll_<name>_<addr>_ida32.dll.c`
  and `...\decomp-ida64\dll_<name>_<addr>_ida.dll.c` (8 + 8 files).
- Diffs: `C:\Users\palaa\code\zerg-work\ida32-w111\work\diffs\<name>.{raw,std,width}.diff`,
  results `...\work\diff-results.json`, driver `...\work\diff_pairs.py`.
- ida.dll provenance: 6 of 8 fresh ida64 decompile bodies are identical to the existing
  `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c` evidence files after address normalization.
  `insn_add_dref` and `set_tinfo_attrs` differ only in resolved helper names
  (`get_name_base_ea`, `add_dref`, `get_flags_ex`, `qfree` in the evidence files vs raw
  `func_0x...` in the fresh `-noanalysis` decompile) - the same calls, no body difference.
- Ghidra project: `C:\Users\palaa\code\zerg-work\ida32-w111\ghidra-proj` (project `ida32w111`,
  one import each of `ida32.dll` and `ida.dll`, `-noanalysis`).
- Selection checks: `...\work\addr32.py` (PE export addresses) + record-wide address grep.

Bookkeeping: 8 new unique exports compared. Running ida32 total 915 (907 + 8). Logic-differing
set unchanged at seven.
