# runtimes-w9 findings - Python runtime shipped with IDA 9.3

Scope: one bounded analysis of the Python runtime in `C:\Program Files\IDA Professional 9.3`.
Work dir: `C:\Users\palaa\code\zerg-work\runtimes-w9\` (scripts + raw outputs: `scan-output.txt`,
`version-evidence.txt`, `host-evidence.txt`, `final-evidence.txt`, `consumers.json`).

## 1. Paths - headline result: NO python3*.dll is shipped

Recursive walk of the entire install (271 PE files matching `*.dll`, `*.exe`, `*.pyd`):

| searched | result |
|---|---|
| `python3.dll` | **absent** |
| `python3NN.dll` (any versioned name, e.g. python313.dll) | **absent** |
| any file matching `python3*.dll` | **0 hits** |

The only Python-named DLL in the install is `plugins\idapython3.dll` (the IDAPython plugin).
The `python\` tree contains IDA's pure-Python modules, `lib-dynload\`, `PySide6\`, `PyQt5\`,
`shiboken6\` and examples - but no CPython interpreter, stdlib or runtime DLL.
`idalib\python` holds only the `idapro` wheel + `py-activate-idalib.py`.

## 2. PE facts

### plugins\idapython3.dll (the runtime carrier that IS shipped)
- Size 130,560 bytes; Machine 0x8664 (x64); Characteristics 0x2022 (DLL, executable, large address aware)
- TimeDateStamp 0xbc5fd552 (renders as 2070-02-23; a reproducible-build hash stamp, not a real date)
- ImageBase 0x180000000; EntryPoint RVA 0x15af4; Subsystem 2 (GUI); DllCharacteristics 0x160
- Sections: `.text` VA 0x1000 vsize 0x1660c; `.rdata` 0x18000 vsize 0x7c16; `.data` 0x20000 vsize 0xa78;
  `.pdata` 0x21000 vsize 0xd98; `.reloc` 0x22000 vsize 0x128
- Version resource: **none** (no FileVersion/ProductVersion)
- Imports (DLL -> named symbols): ida.dll 73, KERNEL32 27, VCRUNTIME140 13, VCRUNTIME140_1 1,
  USER32 1, plus 6 api-ms-win-crt-* entries. **No Python DLL of any kind is imported.**

### Representative abi3 consumers
| file | machine | timestamp | size |
|---|---|---|---|
| `python\lib-dynload\_ida_idaapi.pyd` | 0x8664 | 0x4dea548 | 93,696 |
| `python\PySide6\QtCore.pyd` | 0x8664 | 0x694a8c30 | 3,587,584 |
| `python\shiboken6\shiboken6.abi3.dll` | 0x8664 | 0x694a8c0e | 371,200 |

(ida.exe ProductVersion 9.3.26.0213 for reference.)

## 3. Export summaries

- `python3.dll` (stable-ABI surface): **N/A - the DLL does not exist in the install**, so it has no exports
  to summarize here. Its surface is whatever external CPython provides at runtime.
- versioned `python3NN.dll` (Py* C API count): **N/A - does not exist in the install**.
- `plugins\idapython3.dll`: 86 exports total, of which 25 are `PyW_*` IDAPython wrapper helpers
  (`PyW_GetError`, `PyW_PySeqToEa64Vec`, `PyW_TryImportModule`, ...), plus `PLUGIN` and
  `enable_extlang_python`, `enable_python_cli`, `get_idapython_hexdsp`, hexrays registration helpers.
  **No core `Py_*` C API is exported by idapython3.dll.**
- `ida.dll`: 1,897 exports, **0** `Py*`/`_Py*`. `ida.exe`: 2 exports, **0** `Py*`/`_Py*`.
  No PE in the install exports the CPython C API under any name checked.

## 4. Consumer table - PEs importing python3.dll

57 files import **`python3.dll`** (abi3, unversioned) with 4,809 named symbols total:

| directory | files | imported symbols | file kinds |
|---|---|---|---|
| `python\lib-dynload` (all `_ida_*.pyd`) | 49 | 4,165 | .pyd |
| `python\PySide6` | 6 | 441 | .pyd + .dll (`pyside6.abi3.dll`) |
| `python\shiboken6` | 2 | 203 | `Shiboken.pyd` + `shiboken6.abi3.dll` |
| **total** | **57** | **4,809** | |

Notable per-file counts: `shiboken6.abi3.dll` 185, `pyside6.abi3.dll` 131, `QtCore.pyd` 117,
`_ida_kernwin.pyd` 113, `_ida_idp.pyd` 107. Full per-file list in `consumers.json`.

Importers of a **versioned** `python3NN.dll`: **none**.
Importers of `python3.dll` in the IDA root / `plugins\` / `ida.exe`: **none** - ida.exe and idapython3.dll
do not import any Python DLL; the `_ida_*.pyd` files additionally import `idapython3.dll`.
2 PEs were unparseable (`plugins\bochs\bochsys.dll`, `bochsys32.dll` - not valid PE images), irrelevant here.

## 5. Python version

- **No version is pinned inside the install**: no versioned DLL name exists, no version string is
  embedded in the abi3 modules (the only 3.1x literal found is one "3.10" in shiboken6.abi3.dll,
  inside the supported range and not a version pin), docs mention no Python version, and the idapro wheel only says
  `Requires-Python: >=3.8`. (`python\init.py`'s "Python 3.11" is a DLL-path workaround comment, not a version pin.)
- **Supported range is pinned by the bundled packages**: `shiboken6\__init__.py` declares
  `__minimum_python_version__ = (3, 9)` and `__maximum_python_version__ = (3, 13)`;
  `PySide6\__init__.py` (6.8.0) rejects `sys.version_info[1] >= 14`. So the runtime is abi3-compatible
  with CPython 3.9-3.13, **max supported 3.13**.
- **Effective runtime on this machine** (outside the install): `python` on PATH is CPython **3.13.17**
  at `C:\Users\palaa\AppData\Local\Programs\Python\Python313\` (`python3.dll` + `python313.dll` present);
  `py -0p` also lists a uv-managed CPython 3.11.15. Other python3*.dll instances on disk belong to
  Sublime Text (3.14, 3.3) and GOG Galaxy (3.7) and are unrelated.

Conclusion: IDA 9.3 here ships the abi3 extension surface (`_ida_*.pyd`, PySide6, shiboken6) but not
the interpreter; CPython comes from an external installation at runtime, so the exact version is a
deployment property, not an install property. On this machine it resolves to CPython 3.13.17.
