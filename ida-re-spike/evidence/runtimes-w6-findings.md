# runtimes-w6: PySide6 binding core (pyside6.abi3.dll) - PE facts, exports, consumers, versions

Scope: the PySide6/shiboken6 binding core shipped under `C:\Program Files\IDA Professional 9.3\python\`.
Method: own pefile/struct parse (`pe_facts.py`, `consumer_scan.py`, `strings_probe.py` in `zerg-work/runtimes-w6/`);
consumer sweep parsed the import tables of all 271 PE files (.dll/.exe/.pyd) under the install tree (269 parsed;
`plugins\bochs\bochsys.dll` and `bochsys32.dll` are non-PE DOS images and were skipped).

## Paths

| file | role | size | sha256 |
|---|---|---|---|
| `C:\Program Files\IDA Professional 9.3\python\PySide6\pyside6.abi3.dll` | binding core (analyzed) | 236,032 | `4abd3f76cf1336ccebf775cb1db076e92d525e7aefe88b30bbc01757e2413f57` |
| `C:\Program Files\IDA Professional 9.3\python\shiboken6\shiboken6.abi3.dll` | sibling shiboken runtime | 371,200 | `32f4eb5f7f07edf80b299cd8e9f735111da096aed557c867b522da8ccc0df126` |

No other `pyside6*.dll` / `shiboken*.dll` exists anywhere in the install tree (searched recursively).

## PE facts

`pyside6.abi3.dll`
- Machine AMD64, timestamp `1766493222` = 2025-12-23T12:33:42Z, image base `0x180000000`, entry point `0x18002146c`, SizeOfImage `0x3e000`, 6 sections.
- Sections: `.text` va 0x180001000 vsize 0x21d57; `.rdata` va 0x180023000 vsize 0x1433c; `.data` va 0x180038000 vsize 0x1828; `.pdata` va 0x18003a000 vsize 0x1d70; `.rsrc` va 0x18003c000 vsize 0x1e0; `.reloc` va 0x18003d000 vsize 0x22c.
- Version resource: ABSENT. `.rsrc` holds only the application manifest (resource type 24, name 2, lang 1033, 381 bytes, `requestedExecutionLevel level='asInvoker'`).

`shiboken6.abi3.dll`
- Machine AMD64, timestamp `1766493198` = 2025-12-23T12:33:18Z, image base `0x180000000`, entry point `0x180030154`, SizeOfImage `0x60000`, 6 sections.
- Sections: `.text` vsize 0x308f7; `.rdata` vsize 0x2542a; `.data` vsize 0x1ea8; `.pdata` vsize 0x34e0; `.rsrc` vsize 0x1e0; `.reloc` vsize 0x1b4.
- Version resource: ABSENT (same manifest-only `.rsrc`).

## Export summary

`pyside6.abi3.dll` - export directory name `pyside6.abi3.dll`, ordinal base 1, **153 named exports / 153 ordinals**, no forwarders, no `PyInit_` export (it is the shared support library, not an importable Python module).
- 130 MSVC-mangled C++ symbols in the `PySide::` namespace (e.g. `?instance@BindingManager@Shiboken@@...` style mangling for PySide classes: `PyObjectWrapper`, `PySidePropertyPrivate`, `ClassDecorator`, `Feature`, `Signal`, `Numpy` helpers).
- 17 MSVC-mangled C++ symbols outside `PySide::` (global/QT/std operators, e.g. `??5PySide@@...QDataStream`).
- 6 plain-C data symbols: `PyClassProperty_TypeF`, `PySideClassInfo_TypeF`, `PySideMetaFunction_TypeF`, `PySideProperty_TypeF`, `PySideSignalInstance_TypeF`, `PySideSignal_TypeF`.
- Imports: `shiboken6.abi3.dll` (99), `python3.dll` (131), `Qt6Core.dll` (**246** - corroborates the Qt consumer table's 246 Qt6Core imports for `pyside6.abi3`), `MSVCP140.dll` (1), `VCRUNTIME140.dll` (18), `VCRUNTIME140_1.dll` (1), CRT api-sets (24), `KERNEL32.dll` (19). No delay imports.

`shiboken6.abi3.dll` - export directory name `shiboken6.abi3.dll`, ordinal base 1, **412 named exports / 412 ordinals**.
- 311 MSVC-mangled C++ symbols in the `Shiboken::` namespace (BindingManager, GilState, Object, ObjectType, Conversions, String, PyName/PyMagicName, Numpy::View, Errors, Module...).
- 10 MSVC-mangled C++ symbols outside `Shiboken::` (global operators/structs).
- 25 plain-C `Sbk*` shiboken C API symbols: `SbkObjectType_*` (6), `SbkObject_*` (5), `SbkType_*` (5), `Sbk_TypeGet*` (2), plus `SbkDeallocQAppWrapper`, `SbkDeallocWrapper`, `SbkDeallocWrapperWithPrivateDtor`, `SbkDummyNew`, `SbkQApp_Init`, `SbkVoidPtr_Init`, `Sbk_object_Type`.
- 66 other plain-C symbols (`init_enum`, `enumIsFlag`, `mangled_type_getattro`, `setDestroyQApplication`, ...).
- Imports: `python3.dll` (185), `MSVCP140.dll` (81), `KERNEL32.dll` (20), `VCRUNTIME140.dll` (15), CRT api-sets (33), `VCRUNTIME140_1.dll` (1).

## Consumers (import-table sweep of all 271 PEs)

Static importers of `pyside6.abi3.dll` (8, all in `python\PySide6\`):
`QtCore.pyd`, `QtGui.pyd`, `QtOpenGL.pyd`, `QtOpenGLWidgets.pyd`, `QtPrintSupport.pyd`, `QtSvg.pyd`, `QtWidgets.pyd`, `QtXml.pyd`.

Static importers of `shiboken6.abi3.dll` (7):
`python\PySide6\pyside6.abi3.dll`, `python\PySide6\QtCore.pyd`, `python\PySide6\QtOpenGLWidgets.pyd`, `python\PySide6\QtPrintSupport.pyd`, `python\PySide6\QtSvg.pyd`, `python\PySide6\QtXml.pyd`, `python\shiboken6\Shiboken.pyd`.

IDA binaries:
- `ida.exe` (and ida.dll/ida64.dll): **no reference at all** - not in the import table, and the ASCII name does not even occur in the file.
- `plugins\idapython3.dll`: **no static import**. The only name occurrence is the string `pyside6` at file offset 0x189a0, the value of the `QT_API` environment variable (`QT_API\0...\0pyside6\0python\0`). It imports only `ida.dll`, USER32, KERNEL32 and the VC/CRT DLLs - not even `python3.dll`. So PySide6 is neither statically nor dynamically loaded by idapython3.dll itself; the name is only advertised as the Qt API choice, and the actual loading happens inside the Python runtime when a `.pyd` under `python\PySide6\` is imported.

## Version strings

- No VERSIONINFO in either binding DLL; the only embedded version text is in the Python packages:
- `python\PySide6\__init__.py`: `__version__ = "6.8.0"`, `__version_info__ = (6, 8, 0, "", "")`; requires Python >= 3.9, warns for >= 3.14.
- `python\shiboken6\__init__.py`: `__version__ = "6.8.0"`; `__minimum_python_version__ = (3, 9)`, `__maximum_python_version__ = (3, 13)`.
- shiboken6.abi3.dll embeds the shibokensupport sources (signature loader), incl. `import shiboken6 as root` and comments referencing Python 3.10 behavior (`PYSIDE-1436`).
- Python itself is not pinned by these DLLs: they link the stable ABI `python3.dll` (abi3), and no `python3*.dll` ships inside the IDA directory - the runtime is chosen externally via idapyswitch.
- Qt6 in the IDA install is 6.8.2 (project context; not re-derived here - the binding DLLs themselves only name `Qt6Core.dll`).
