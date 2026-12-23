# runtimes-w2 - libclang.dll (IDA Pro 9.3 runtime)

Worker: runtimes-w2. Target: `C:\Program Files\IDA Professional 9.3\libclang.dll` (50.49 MB, 52,947,456 bytes).
Scripts/raw outputs: `zerg-work\runtimes-w2\` (`pe_facts.py/json`, `consumers.py/json`, `string_scan.py`, `version_scan.py`, `libclang_string_hits.json`).

## 1. PE facts (pefile 2024.8.26)

- SHA256 `b049c8f1f316c736fdf09d207d59188959363cca2ff6f11fc03d439de1fc9317`
- Machine AMD64 (0x8664), PE32+, ImageBase `0x180000000`, entry point RVA `0x241f24c`, SizeOfImage `0x32c2000`, headers `0x400`, checksum 0
- TimeDateStamp `1744033224` = 2025-04-07 13:40:24 UTC; Characteristics `0x2022` (DLL, large-address-aware); DllCharacteristics `0x160` (NX, dynamic base, high-entropy VA)
- 6 sections: `.text` VA `0x1000` vsz `0x24c27b7`; `.rdata` `0x24c4000` vsz `0xb9f2aa`; `.data` `0x3064000` vsz `0x9b7d0`; `.pdata` `0x3100000` vsz `0x150b28`; `.rsrc` `0x3251000` vsz `0x430`; `.reloc` `0x3252000` vsz `0x6f0dc`
- Imports (333 names, 18 DLLs): KERNEL32 102, MSVCP140 83, VCRUNTIME140 16, VCRUNTIME140_1 1, ntdll 4, ADVAPI32 8, VERSION 3, OLEAUT32 1, and 10 `api-ms-win-crt-*` UCRT DLLs (114 total). No import of any other IDA module.
- Version resource: `ProductName=clang`, `InternalName=libclang`, `FileVersion=20.1.0`, `ProductVersion=20.1.0`, CompanyName/FileDescription empty

## 2. Export surface

- **440 named exports, ordinals 1-440, all `clang_*`** (zero non-clang names), no forwarded exports.
- 434 distinct RVAs; 4 ICF-aliased groups: `clang_CompileCommand_getMappedSourceContent` = `getMappedSourcePath` (0xd5840); `clang_CompileCommand_getNumMappedSources` = `clang_defaultReparseOptions` = `clang_defaultSaveOptions` (0x78fb0); `clang_EvalResult_getAsLongLong` = `getAsStr` = `getAsUnsigned` (0x833f0); `clang_getCursorKind` = `clang_getTokenKind` (0x87640).
- Core C API present: `clang_createIndex`, `clang_disposeIndex`, `clang_parseTranslationUnit`, `clang_parseTranslationUnit2`, `clang_parseTranslationUnit2FullArgv`, `clang_reparseTranslationUnit`, `clang_disposeTranslationUnit`, `clang_saveTranslationUnit`, `clang_suspendTranslationUnit`, `clang_getTranslationUnitCursor`, `clang_visitChildren`, `clang_getInclusions`, `clang_getFileContents`, `clang_getClangVersion`.
- Family counts by first token: `Cursor`_ 49, `Type`_ 26, `index`/`indexLoc` 14, `CXXMethod`_ 9, `EvalResult`_ 8, `CXRewriter`_ 7, `CompileCommand`_ 7, `Module`_ 7, `TargetInfo`_ 6, `constructUSR`_ 6, `ModuleMapDescriptor`_ 5, `ParamCommandComment`_ 5, `VirtualFileOverlay`_ 5, plus `get`/`is` singletons, comment API, compilation database, remappings, token API, diagnostics.
- This is the standard libclang `Index.h` C API (a subset of the full header: e.g. `clang_Type_visitFields` and `clang_CXXMethod_isDefaulted` are present; the API is deliberately trimmed - a "specialized build" per IDA docs).

## 3. Consumers - who loads it

Method: (a) recursive walk of the install tree for 271 PE-like files (`.dll/.exe/.pyd/.node/.efi/.ocx`) with pefile parsing of import AND delay-import directories; (b) byte-grep of every file for `libclang` and for `clang_createIndex`/`clang_parseTranslationUnit`.

- **No PE in the install imports libclang.dll statically** (0 hits across 271 files; `plugins\bochs\bochsys.dll` / `bochsys32.dll` are not PE files - no MZ header - and were the only parse errors).
- **`plugins\idaclang.dll`** (the IDAClang plugin, F426 bank) is the primary consumer: it imports `LoadLibraryA`, `GetProcAddress`, `FreeLibrary` from KERNEL32 and contains the string block `libclang.dll` / `failed to locate library` / `failed to load library %s: %s` plus per-function errors (`could not find function clang_createIndex in %s`). It references 122 libclang API names; all 122 are present in this DLL's export table (the 123rd `clang_*` string, `clang_parser`, is an IDA-side symbol, not a libclang export).
- **`tools\idaclang\idaclang.exe`** (the standalone type-library generator) has the same dynamic-loader string set and references the same 122 names, all exported.
- `cfg\idaclang.cfg` configures the libclang invocation (comment: "Command-line style options passed to libclang"); docs (`docs\print.html`, `docs\user-guide\type-libraries\idaclang\idaclang_tutorial.html`, `docs\searchindex-*.js`) describe IDAClang as the consumer; `tools\idaclang\readme.txt` says the tool uses libclang.
- `ida.dll`/`ida32.dll`/`tilib.exe` contain only `libclang_rt.*` compiler-runtime references (unrelated to libclang.dll).

## 4. LLVM/clang version

- **`LLVM version 20.1.0 (467a9a187b1719cbcec140c86fa10a677ef18f49)`** - string at VA `0x182e72960` (`.rdata`).
- Corroborating strings: `Clang 20.1.0` and ` version 20.1.0` preceded by commit `467a9a187b1719cbcec140c86fa10a677ef18f49` and `git@gitlab.hex-rays.io:engineering/dev/third_party.git` at VA `0x1825a0d31`; `llvm-mc (based on LLVM 20.1.0)` at `0x182ed7dd2`; `20.1.0 467a9a187b1719cbcec140c86fa10a677ef18f49` at `0x1830b8100`; version resource 20.1.0.
- Discrepancy: IDA's shipped documentation still says "Our build of libclang is from Clang v13.0" - the shipped DLL is 20.1.0 from Hex-Rays' third_party repo at commit 467a9a1.
