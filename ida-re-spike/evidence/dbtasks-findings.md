# dbtasks - findings for FUN_100312880 (database writer) and FUN_100303b30 (upgrade path)

Target: `C:\Program Files\IDA Professional 9.3\ida.dll`
(SHA-256 `c73b7eba74b55b834f5b5aa024c33d6d83009166fffc79c6d83fa3a70da327a1`, 34,590,720 bytes)

## REA attempts (exact errors)

REA CLI (`npx -y rea-agents@latest`, Ghidra 12.2 at `C:\tools\ghidra_12.2_PUBLIC`,
JDK 25.0.5) was run on `0x100312880` three times:

1. Default heap. Failed:
   `error: Analysis failed` / `code: resource_constraint` /
   "Ghidra's operation-scoped process output reports java.lang.OutOfMemoryError: Java heap space."
   Stack (from Ghidra stdout): `AddressTableAnalyzer.removeNonSearchableMemory` ->
   `AddressSet.intersect` -> `OneShotAnalysisCommand.applyTo` -> `HeadlessAnalyzer.analyzeProgram`.
2. Retry with `GHIDRA_HEADLESS_MAXMEM=8G` and `REA_GHIDRA_DISABLED_ANALYZERS=AddressTableAnalyzer`.
   Rejected: `code: configuration_invalid` -
   "REA configuration is invalid: REA_GHIDRA_DISABLED_ANALYZERS names AddressTableAnalyzer,
   which is not an analyzer in this Ghidra installation."
3. Retry with `GHIDRA_HEADLESS_MAXMEM=8G` and
   `REA_GHIDRA_DISABLED_ANALYZERS="Create Address Tables"` (the analyzer's registered name).
   Failed after full analysis: `code: execution_failure` -
   "The ghidra provider could not complete analyze_function, and REA did not classify the failure."
   Diagnostics: `exit_code: 4294967295`, `failure_message: Ghidra exited before bridge startup`,
   no `observed_oome` this time. `retryable: false`, `retry_class: never`.

No REA snapshot or evidence bundle was produced by any of the three runs
(`C:\Users\palaa\code\zerg-work\dbtasks\writer.json` does not exist). There are therefore no
REA Evidence IDs; the IDs above are the REA error codes.
Raw logs: `zerg-work\dbtasks\rea-writer.log`, `rea-writer-retry.log`, `rea-writer-retry2.log`.

## Fallback path used

The shared project `ida-re\ghidra-dll-project` was copied read-only (robocopy) to
`C:\Users\palaa\code\zerg-work\dbtasks\proj` - the shared project itself was not modified - and
`ida-re\tools\ghidra-scripts\DecompileSelected.java` was run with Ghidra 12.2 headless
(`-process ida.dll -noanalysis`) against both addresses. Both decompiles succeeded:

- `zerg-work\dbtasks\decomp\dll_0x100312880_100312880.c`
- `zerg-work\dbtasks\decomp\dll_0x100303b30_100303b30.c`

The decompiler output is Ghidra's; helper names (FUN_...) are as in the current report.

## (a) FUN_100312880 @ 0x100312880 - low-level database file writer

Observed:
1. `param_3` is the file-set record built by the save routine `FUN_1002081e0` (F43): six file
   handles at offsets 0x38..0x60 (`param_3 + 7 .. param_3 + 0xc`) plus a three-word vector at
   `param_3[0xd]/[0xe]/[0xf]` (data/size/capacity). The function appends every non-null handle to
   that vector (growing it with `qvector_reserve(..., 8)`), then calls `FUN_1003be3d0` on it and
   stores the result in `param_3[0]`.
2. Opens `param_2` (the target database path) with `fopenWB` (binary write). On failure it takes
   the OS error text (`get_errdesc`), formats it into `param_1` (a qstring-like error object:
   `*param_1` buffer, `param_1[1]` length, `param_1[2]` capacity) via `FUN_10002b4d0`, and returns 0.
3. On success: `setvbuf(stream, 0, 4, 0x400)` (full buffering, 1 KiB), then hands everything to
   **`FUN_100312520(param_1, stream, param_3, param_4..param_9)`** - the payload writer - and
   closes the stream.
4. If the payload writer failed, it deletes the partial file (`qunlink(path)`); if an error text
   was set, it replaces it with a formatted message (`FUN_10002cc20(param_1, &UNK_101990938,
   path, old_text)`) and frees the old buffer. Returns the payload writer's status byte.

The IDA caller passes 4 arguments (`&err_qstring, path_buf, file_set, db_file_obj+0xf0`); the
decompiler shows 9 because `param_5..param_9` are pass-through register leftovers forwarded to
`FUN_100312520`, not values the caller sets.

## (b) Compression / checksum / header-version logic in FUN_100312880

None in this function itself. It contains no compression, no checksum and no header-version
arithmetic - it is the open/write/dispatch/cleanup wrapper. All encoded payload logic (and any
checksum/header fields of the file it writes) lives in the callee `FUN_100312520`, which is
outside this brief and was not analyzed here.

## (a) FUN_100303b30 @ 0x100303b30 - database upgrade/convert executor

Called by `validate_idb` @ 0x1003061f0 (F33) only after `FUN_1003044c0` validated the database
attribute table and the user/force condition allowed an upgrade; arguments are the global
database-info object and the 0x90-byte attribute table (`6 x 0x18` name/value entries + a flag
dword at +0x90). Observed: it dispatches on the flag byte at `param_2 + 0x90`, which
`FUN_1003044c0` fills during validation (`| 0x10` is set explicitly there when the names list
differs; the other check helpers set the remaining bits):

- bit 0x01: reads two values (`FUN_1001d9660`, `FUN_1001d9600`) and calls `FUN_100368e70` -
  the same name/attribute list reader used during validation.
- bit 0x04: `FUN_100303650(&db)` (same check helper as in validation).
- bit 0x08 or 0x01: `FUN_100303d50(&db)`.
- bit 0x10 and `db->0x731 != 0`: `switch_dbctx(db_ctx)` then `FUN_100305d80(&db, 1)` and
  `FUN_100305d80(&db, 0)` - a two-pass conversion in the target database context (this is the
  branch taken when the names/attribute list was found to differ).
- bit 0x20: `FUN_100304a10(&db)`.
- Finally frees the temporary list allocated for the bit-0 path. Returns void.

## (b) Compression / checksum / header-version logic in FUN_100303b30

No compression or checksum arithmetic, and no version comparison of its own. It is the
*executor* side of header/attribute version migration: it consumes the mismatch flags that the
validation pass computes and runs the matching per-section converter, including the DB-context
switch and two-pass `FUN_100305d80` for the names-list upgrade. The actual version/attribute
comparison is in `FUN_1003044c0` (F48); the converters it invokes (`FUN_100303650`,
`FUN_100303d50`, `FUN_100304a10`, `FUN_100305d80`, `FUN_100368e70`) are separate functions
outside this brief.

## Handoff notes

- `FUN_100312520` is the payload writer behind the save path; it is the place to look for the
  on-disk header/checksum layout.
- `FUN_100305d80` is the converter for the names-list upgrade.
