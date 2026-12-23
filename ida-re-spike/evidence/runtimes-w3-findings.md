# Qt6Core.dll - PE facts, exports, consumers, Qt version (runtimes-w3)

Target: `C:\Program Files\IDA Professional 9.3\Qt6Core.dll` (read-only analysis; file not modified).
SHA-256: `79e03264be83aea4161733b210fdaffa41cbb5a591ffc0a28a989a99539c1806`
Scripts/outputs: `zerg-work\runtimes-w3\` (`pe_analyze.py`, `consumer_scan.py`, `exports_analyze.py`,
`qt6core_consumers.json`, `pe_facts.json`, `exports_summary.json`).

## 1. PE header facts (pefile)

| Field | Value |
|---|---|
| Size | 6,033,408 bytes (5.75 MB) |
| Machine | 0x8664 (AMD64) |
| ImageBase | 0x180000000 |
| EntryPoint RVA | 0x376040 |
| Subsystem | 2 (GUI) - Windows GUI subsystem, like the Qt GUI stack it serves |
| Linker | 14.43 (MSVC 2022 toolchain) |
| DllCharacteristics | 0x4160 (high-entropy VA 0x20, dynamic base 0x40, NX compat 0x100, Control Flow Guard 0x4000) |
| TimeDateStamp | 1746547524 = 2025-05-06 16:05:24 UTC |
| SizeOfImage | 0x5ca000 |
| Characteristics | 0x2022 (DLL, executable image, large address aware) |
| Export DLL name | `Qt6Core.dll` |
| PDB (RSDS, GUID data1 327686278, age 1) | `C:\repos\third_party\Qt\6.8.0\build\qtbase\bin\Qt6Core.pdb` |

Sections (7): `.text` VA 0x1000 vsize 0x385b27; `.rdata` 0x387000 vsize 0x1f8e7c; `.data` 0x580000
vsize 0x12548; `.pdata` 0x593000 vsize 0x253a4; **`.qtmimed`** 0x5b9000 vsize 0xb0e9 (Qt's embedded
MIME-database section - a Qt-specific section name); `.rsrc` 0x5c5000; `.reloc` 0x5c6000.

Imports (26 DLLs, all system/CRT - **no Qt dependencies**, Qt6Core is the foundation layer):
KERNEL32 158, ADVAPI32 30, MSVCP140 28, USER32 23, VCRUNTIME140 17, api-ms-win-crt-* (runtime 19,
stdio 23, math 14, string 9, heap 7, environment 5, time 4, filesystem 3, utility 1), AUTHZ 6,
ole32 6, SHELL32 4, api-ms-win-core-synch-l1-2-0 3, VERSION 3, WS2_32 3, api-ms-win-core-winrt-string
3, NETAPI32 2, WINMM 2, MPR 1, USERENV 1, OLEAUT32 1, MSVCP140_1 1, VCRUNTIME140_1 1,
api-ms-win-core-winrt-error-l1-1-0/-1-1 1+1, api-ms-win-core-winrt 1.

## 2. Export summary

**8,143 exports, all named, zero ordinal-only.**

- **8,081 MSVC-mangled C++** (`?...@@` names): the standard Qt6Core class surface and its exported
  template instantiations. Top classes by export count: QT 1772 (namespace-level templates),
  QString 296, QByteArray 195, QtPrivate 143, QLocale 135, free functions 130, QSortFilterProxyModel
  88, QAbstractItemModel 87, QChar 85, QVariant 76, QFileInfo 72, QCborStreamReader 71, QProcess 70,
  QDir 68, QMetaType 68, QDateTime 67, QCoreApplication 66, QCborMap 65, QObject 65.
- **62 C-style**, in three families:
  - version tags: `qt_version_tag_QT_6_0` ... `qt_version_tag_QT_6_8` (9 symbols; a library
    built for 6.8 exports a tag per minor version for binary-compatibility checks);
  - `qt_startup_hook`, `qDetectCpuFeatures_QT`, `qt_cpu_features_QT`;
  - **~50 bundled zlib exports** with a `z_` prefix: `z_deflate*`, `z_inflate*`, `z_crc32*`,
    `z_adler32*`, `z_compress*`, `z_uncompress*`, `z_zlibVersion`, `z_zlibCompileFlags`,
    `z_zError`, `z_get_crc_table` - Qt compiles zlib in and re-exports it under prefixed names
    (this is the zlib the `loaders\archldr_zip.dll` path and Qt's own IO consume).

## 3. Consumers (imports resolved to Qt6Core.dll)

271 PE files (dll/exe/pyd) under the install directory were parsed; **23 consumers, 9,287 imported
functions** total. All matches are static imports; no delay-load imports of Qt6Core were found.
`plugins\bochs\bochsys.dll` and `bochsys32.dll` failed to parse ("DOS Header magic not found") -
they are flat BIOS images, not PE files, so they cannot import anything.

Top 15 consumers by import count:

| # | Consumer | Imports |
|---|---|---|
| 1 | `python\PySide6\QtCore.pyd` | 3,811 |
| 2 | `Qt6Gui.dll` | 1,326 |
| 3 | `Qt6Widgets.dll` | 1,184 |
| 4 | `ida.exe` | 602 |
| 5 | `plugins\platforms\qwindows.dll` | 486 |
| 6 | `Qt6Svg.dll` | 309 |
| 7 | `python\PySide6\pyside6.abi3.dll` | 246 |
| 8 | `Qt6PrintSupport.dll` | 215 |
| 9 | `plugins\xref_graph.dll` | 157 |
| 10 | `Qt6OpenGL.dll` | 136 |
| 11 | `Qt6Xml.dll` | 136 |
| 12 | `plugins\styles\qmodernwindowsstyle.dll` | 108 |
| 13 | `plugins\imageformats\qjpeg.dll` | 107 |
| 14 | `python\PySide6\QtSvg.pyd` | 65 |
| 15 | `python\PySide6\QtOpenGLWidgets.pyd` | 64 |

Remaining 8: `QtPrintSupport.pyd` 62, `plugins\iconengines\qsvgicon.dll` 60, `QtXml.pyd` 52,
`picture_decoder.exe` 36, `plugins\imageformats\qsvg.dll` 36, `qgif.dll` 34,
`Qt6OpenGLWidgets.dll` 30, `plugins\picture_search.dll` 25.

Notes: the four Qt6 GUI-stack DLLs (Gui, Widgets, Svg, PrintSupport) plus the PySide6 bindings
account for most of the imports; `ida.exe`'s 602 matches the count already recorded in the report's
architecture section (F-section line 54). Only two IDA plugin DLLs link Qt6Core directly:
`xref_graph.dll` and `picture_search.dll` (the rest reach Qt through the Qt6 DLLs or ida.exe).

## 4. Qt version

- Version resource: FileVersion **6.8.2.0**, ProductVersion 6.8.2.0, ProductName "Qt6",
  CompanyName "The Qt Company Ltd.", FileDescription "C++ Application Development Framework".
- Embedded runtime string: **`Qt 6.8.2 (x86_64-little_endian-llp64 shared (dynamic) release build; by MSVC 2022)`**.
- Corroborating export: `qt_version_tag_QT_6_8` is the highest version-tag export.
- Caveat: the PDB path points into a build tree named `Qt\6.8.0\...` - the build directory keeps
  the 6.8.0 minor-release name while the shipped binary is the 6.8.2 patch release.
