# ida32-w110 findings: eight more ida32.dll vs ida.dll export comparisons

Worker: ida32-w110 (swarm worker). Own scope: comparison of eight ida32.dll functions against
their ida.dll twins. Nothing else touched; the shared projects, the report and the board were
read-only.

## Selection

Eight exports chosen from `ida-re/evidence/ida32-dll-exports.txt` after verifying each is
absent from the already-compared record and each has an ida.dll evidence file in
`ida-re/evidence/dll-decomp`:

`append_notification_point`, `create_multirange_qflow_chart`, `get_edm_by_tid`,
`patch_fixup_value`, `create_std_modmerge_handlers`, `extract_insn_cmts_from_metadata`,
`dto_copy_from_inf`, `get_next_fixup_ea`.

Verification against the record (script, not a name list):
- 115 `ida32*findings.md` files, the report and the board were scanned. Every candidate name has
  **zero whole-token mentions** in the ida32 findings corpus, and the **ida32 address of each of
  the eight occurs zero times** in the whole `ida-re` record (the decisive check used by the
  earlier rounds: every prior comparison cites the ida32 address).
- The report mentions each name only in ida.dll-side catalog sections (F62/F63/F67 lists,
  F107, F254, F286/F287, ...), never as an ida32 pair. `create_std_modmerge_handlers` has 28
  report mentions - all in those ida.dll catalog lists, none with an ida32 address.
- `dll-decomp` holds an ida.dll evidence file for all eight; the fresh ida.dll decompiles were
  checked against those evidence files (provenance below).
- None is one of the seven known logic-differing exports (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).

## Method

1. One import each of `ida32.dll` and `ida.dll` (IDA Professional 9.3,
   `C:\Program Files\IDA Professional 9.3\`) into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32-w110\ghidra-proj` (project `ida32w110`, program names
   `ida32.dll` and `ida.dll`) with `-noanalysis`, 8 GB heap (`JAVA_TOOL_OPTIONS=-Xmx8g`),
   JAVA_HOME `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `DecompileSelected.java`
   (`ida-re\tools\ghidra-scripts`) decompiling the same eight exports by name into
   `zerg-work\ida32-w110\decomp-ida32` and `decomp-ida64`.
3. Normalization and diff with `zerg-work\ida32-w110\work\diff_pairs.py` (same rules as the
   earlier ida32 rounds): std rules strip the 3-line header, comments, address-suffixed symbols
   (`FUN_`, `func_0x`, `UNK_`, `DAT_`, `local_`, `Stack_`, ...), `(ram,0x...)` and any hex token
   `>= 0x100000000`; extended rules additionally unify scalar widths
   (`undefined4/8`, `int/long/ulonglong/...`, `byte/word/dword/qword`, `0xffffffff[ffffffff]`).

Addresses were confirmed twice: from the PE export table (pefile) and from Ghidra's resolved
entry points (the `// resolved:` header of each decompile) - both agree.

## Results

| export | ida32 address | ida.dll address | raw diff | std diff | extended diff | verdict |
|---|---|---|---|---|---|---|
| `append_notification_point` | `0x1000e10a0` | `0x1000e4db0` | 32 | 20 | 20 | WIDTH-ONLY |
| `create_multirange_qflow_chart` | `0x100240250` | `0x10024b660` | 101 | 99 | 97 | WIDTH-ONLY |
| `get_edm_by_tid` | `0x1001f6bc0` | `0x100200330` | 22 | 8 | 6 | WIDTH-ONLY |
| `patch_fixup_value` | `0x10009b0e0` | `0x10009e120` | 112 | 108 | 102 | WIDTH-ONLY |
| `create_std_modmerge_handlers` | `0x10012afb0` | `0x100131830` | 12 | 2 | 2 | WIDTH-ONLY |
| `extract_insn_cmts_from_metadata` | `0x100383dc0` | `0x100393570` | 8 | 0 | 0 | IDENTICAL |
| `dto_copy_from_inf` | `0x1001d9060` | `0x1001e2370` | 32 | 28 | 26 | WIDTH-ONLY |
| `get_next_fixup_ea` | `0x10009adc0` | `0x10009ddf0` | 14 | 12 | 10 | WIDTH-ONLY |

No export of this round has a logic difference. The seven logic-differing exports of the record
are unchanged. 273 normalized diff lines total (std); one identical pair.

## Adjudication of the residual (extended-rule) lines

All residual lines are the documented data-model artifacts:
- the kernel/global context pointer at `+0x5a8` (ida32) vs `+0x668` (ida64), a `0xc0` shift,
  and inner struct offsets that move because `ea_t`/pointer-sized members are 4 bytes shorter
  in ida32, and
- callee/data addresses that differ between the builds (stripped by the address rules but
  visible in the raw diff).

Per export:
- `append_notification_point`: same listener registration body (allocate `0x20`-byte node,
  fill `+0x1c` flag, mutex-guarded insert via the same vtable call). Residuals are callee
  addresses, global data addresses and the `+0x5d0` vs `+0x690` context field.
- `create_multirange_qflow_chart`: same qflow_chart_t construction (vtable set, multirange
  clear, block tree alloc, per-range loop with `range_t` pairs, tree teardown). Every
  `param_1` offset is exactly +8 in ida64 (`+0x30`->`+0x38`, `+0x38`->`+0x40`,
  `+0x40`->`+0x48`, `+0x58`->`+0x60`), the tree node is `0x28` vs `0x30` bytes, and the
  range element stride is 8 vs 0x10 (`CONCAT44` of two 4-byte fields vs one 8-byte load) - all
  `ea_t`-width effects.
- `get_edm_by_tid`: identical edm lookup body; only the context slot (`+0x5a8` vs `+0x668`)
  and two callee addresses differ.
- `patch_fixup_value`: same fixup-handler dispatch (descriptor table indexing, `+0x30`
  callback, bit-field extraction, byte/word/dword/qword patch calls). Residuals are register
  allocation (`uVar8`/`uVar9`, `uVar6`/`uVar7`), stack temporaries (`auStackX_10[2]` = two
  4-byte range_t halves vs one 8-byte `uStackX_10`), shift limits `0x1f`/`0x20` vs
  `0x3f`/`0x40`, struct offsets and callee addresses.
- `create_std_modmerge_handlers`: one line - a stored field at `+0x8c` (ida32) vs `+0x90`
  (ida64) in the allocated merge-handler object, i.e. an inner struct offset shift.
- `extract_insn_cmts_from_metadata`: byte-identical after address normalization; the 8 raw
  lines are callee addresses only.
- `dto_copy_from_inf`: same inf descriptor copy (0x10 type tag, packed field extracts, the
  `+0x208`/`+0x260` source sub-object, the same `FUN(&lStack_28,&UNK)` call). Every field
  offset is shifted by a multiple of 4 (`+0x58`, `+0x9c`, `0xbc`) - the inf structure is
  larger in ida64 because of its pointer/`ea_t` members.
- `get_next_fixup_ea`: same B-tree walk over the fixup tree. The node EA field is
  `*(intN *)(node + 0x1c)` in ida32 vs `node[4]` (`+0x20`) in ida64, and the miss path
  returns `BADADDR`: `0xffffffff` (ida32) vs `0xffffffffffffffff` (ida64) - confirmed in the
  raw decompiles.

## Evidence

- Decompiles: `C:\Users\palaa\code\zerg-work\ida32-w110\decomp-ida32\dll_<name>_<addr>_ida32.dll.c`
  and `...\decomp-ida64\dll_<name>_<addr>_ida.dll.c` (8 + 8 files).
- Diffs: `C:\Users\palaa\code\zerg-work\ida32-w110\work\diffs\<name>.{raw,std,width}.diff`,
  results `...\work\diff-results.json`, driver `...\work\diff_pairs.py`.
- ida.dll provenance: 7 of 8 fresh ida64 decompile bodies are identical to the existing
  `ida-re\evidence\dll-decomp\dll_<name>_<addr>.c` evidence files after address normalization;
  `patch_fixup_value` differs only in resolved helper names (`get_byte`/`get_word`/
  `get_dword`/`get_qword` in the evidence file vs raw `func_0x...` addresses in the fresh
  `-noanalysis` decompile) - the same four calls, no body difference.
- Ghidra project: `C:\Users\palaa\code\zerg-work\ida32-w110\ghidra-proj` (project `ida32w110`,
  one import each of `ida32.dll` and `ida.dll`, `-noanalysis`).
- Selection checks: `...\work\select.py` (+ `free-candidates.json`).

Bookkeeping: 8 new unique exports compared. Running ida32 total 907 (899 + 8). Logic-differing
set unchanged at seven.
