# runtimes-w7: qwindows.dll (Qt Windows platform plugin)

Worker: runtimes-w7 (swarm). Scope: one bounded analysis of the Qt Windows platform plugin shipped with
IDA Professional 9.3. Work dir: `zerg-work/runtimes-w7/`.

## 1. Exact path and identity

- Path: `C:\Program Files\IDA Professional 9.3\plugins\platforms\qwindows.dll`
  (only copy in the install tree; `plugins\platforms\` contains this one file)
- Size: 861,184 bytes
- SHA-256: `1eadc3b30be6b1d2ba244f5c7a546fe5859a9645f38477836a3534d071df2c81`

## 2. PE headers (pefile)

- Machine: AMD64 (`0x8664`), PE32+ (`0x20b`), DLL (`characteristics 0x2022`)
- Image base `0x180000000`, entry point RVA `0x850e0`, subsystem 2 (Windows GUI)
- Linker 14.43; OS/subsystem version 6.0; DllCharacteristics `0x4160`
  (HIGH_ENTROPY_VA, DYNAMIC_BASE, NX_COMPAT, GUARD_CF)
- TimeDateStamp: `1746547623` = **2025-05-06 16:07:03 UTC**

| section | VA | vsize | raw ptr | raw size | chars |
|---|---|---|---|---|---|
| .text | 0x1000 | 0x850b5 | 0x400 | 0x85200 | 0x60000020 |
| .rdata | 0x87000 | 0x3f728 | 0x85600 | 0x3f800 | 0x40000040 |
| .data | 0xc7000 | 0x6dc8 | 0xc4e00 | 0x4200 | 0xc0000040 |
| .pdata | 0xce000 | 0x7470 | 0xc9000 | 0x7600 | 0x40000040 |
| .qtmetad | 0xd6000 | 0x7f | 0xd0600 | 0x200 | 0x50000040 |
| .rsrc | 0xd7000 | 0x580 | 0xd0800 | 0x600 | 0x40000040 |
| .reloc | 0xd8000 | 0x154c | 0xd0e00 | 0x1600 | 0x42000040 |

Notable: the dedicated `.qtmetad` section (0x7f bytes) holds the Qt plugin metadata; `.rsrc` holds
RT_VERSION (864 bytes) and RT_MANIFEST (381 bytes, `asInvoker`).

Imports (static, no delay imports): **Qt6Gui.dll 823**, **Qt6Core.dll 486** (matches the brief's
F663/F664 figures), plus USER32 154, KERNEL32 37, GDI32 20, ole32 15, SHELL32 13, IMM32 11,
VCRUNTIME140 11, OLEAUT32 6, UIAutomationCore 6, SETUPAPI 5, api-ms-win-crt-math 5, ADVAPI32 2,
dwmapi 2, WTSAPI32 2, COMDLG32 2 + single-function api-ms/winmm/d3d9/SHLWAPI/MSVCP140 imports.

## 3. Export summary

Exactly **2 exports**, both the Qt plugin ABI (not the platform classes):

| ordinal | name | VA |
|---|---|---|
| 1 | `qt_plugin_instance` | 0x180001b60 |
| 2 | `qt_plugin_query_metadata_v2` | 0x180001c70 |

The `QWindows*` platform classes are **internal, not exported** - they appear only as RTTI/type
strings and decorated member names. Family inventory from the string table (representative):
`QWindowsIntegration`, `QWindowsIntegrationPlugin`, `QWindowsWindow` (+ `Private::QNativeInterface::QWindowsWindow`),
`QWindowsContext`, `QWindowsScreen`, `QWindowsApplication` (+ native interface), `QWindowsGdiIntegration`,
`QWindowsGLIntegration`/`QWindowsGLContext`/`QWindowsStaticOpenGLContext`, `QWindowsBackingStore`,
`QWindowsCursor`, `QWindowsKeyMapper`, `QWindowsTheme`/`QWindowsThemeCache`, `QWindowsMenu`/`QWindowsMenuBar`/
`QWindowsMenuItem`/`QWindowsPopupMenu`, `QWindowsFontDatabase` (+ `Base`, `FT`, `DirectWrite` variants),
`QWindowsInputContext`, `QWindowsClipboard` (+ retrieval mime data), `QWindowsDrag`/`QWindowsDropMimeData`/
`QWindowsOleDropSource`/`QWindowsOleDropTarget`/`QWindowsDragCursorWindow`, `QWindowsMimeConverter`
(+ Text/Html/Image/URI), `QWindowsOleDataObject`/`QWindowsOleEnumFmtEtc`, `QWindowsNativeInterface`/
`QWindowsGdiNativeInterface`, `QWindowsNativeFileDialogBase` (+ Open/Save/Xp variants), `QWindowsFileDialogHelper`,
`QWindowsSystemTrayIcon`, `QWindowsSessionManager`, and the UI Automation providers
`QWindowsUiaAccessibility`, `QWindowsUiaBaseProvider`, `QWindowsUiaMainProvider`,
`QWindowsUiaProviderCache`, `QWindowsUiaWindowProvider`, `QWindowsUiaTextProvider`/`QWindowsUiaTextRangeProvider`,
`QWindowsUiaGridProvider`/`QWindowsUiaGridItemProvider`, `QWindowsUiaTableProvider`/`QWindowsUiaTableItemProvider`,
`QWindowsUiaSelectionProvider`/`QWindowsUiaSelectionItemProvider`, `QWindowsUiaInvokeProvider`,
`QWindowsUiaToggleProvider`, `QWindowsUiaValueProvider`, `QWindowsUiaRangeValueProvider`,
`QWindowsUiaExpandCollapseProvider`.

## 4. Who loads it

**Not statically imported by anything.** All 271 PE files (.dll/.exe/.pyd) under the IDA install were
scanned; zero import or delay-import `qwindows.dll` (two non-PE bochs DLLs were skipped).

It is a runtime-loaded Qt platform plugin:

- `qwindows.dll` `.qtmetadata` (file offset 0xd0600, RVA 0xd6000) = `QTMETADATA !` + `01 06 08 00` +
  CBOR `bf 02 78 3e "org.qt-project.Qt.QPA.QPlatformIntegrationFactoryInterface.5.3" 03 78 19
  "QWindowsIntegrationPlugin" 04 a1 64 "Keys" 81 67 "windows" ff` - i.e. IID
  `org.qt-project.Qt.QPA.QPlatformIntegrationFactoryInterface.5.3`, class `QWindowsIntegrationPlugin`,
  key `windows`. It matches the `QPlatformIntegrationFactory` IID string in Qt6Gui.dll exactly.
- `Qt6Gui.dll` contains `QPlatformIntegrationFactory`, `QPlatformIntegrationPlugin`, `?/platforms`,
  `QT_QPA_PLATFORM`, `QT_QPA_PLATFORM_PLUGIN_PATH`, `-platformpluginpath`, "Attempting to load Qt platform
  plugin", "Could not find the Qt platform plugin", "Available platform plugins are: %1", and the
  `QHighDpiScaling` platform-plugin state - the QPA platform-integration loader (QGuiApplication startup).
- `Qt6Core.dll` provides the plugin loader itself: `QPluginLoader`, `QFactoryLoader`,
  `qt_plugin_instance`, `qt_plugin_query_metadata_v2`, `qt_plugin_query_metadata`, "Got keys from plugin
  meta data", "Failed to extract plugin meta data from '%1'", "Ignoring QPA plugin due to mismatching Qt
  versions" - i.e. Qt6Core resolves the two exports of qwindows.dll and parses the metadata.
- `ida.exe` imports Qt6Gui (543 functions) and Qt6Core (602), so the chain is
  ida.exe -> Qt6Gui (QGuiApplication/QPA) -> QFactoryLoader (Qt6Core) -> `plugins/platforms/qwindows.dll`.
- `C:\Program Files\IDA Professional 9.3\qt.conf`: `[Paths]` / `Prefix = .` with the comment "We want IDA
  to load Qt plugins relative to its own install directory, not from anywhere else on the filesystem.
  That means Qt platform support must be present in plugins/platforms/."

## 5. Version strings

RT_VERSION (VS_FIXEDFILEINFO signature 0xFEEF04BD, translation 040904b0):

- FileVersion: **6.8.2.0**; ProductVersion: **6.8.2.0**
- ProductName: `Qt6`; CompanyName: `The Qt Company Ltd.`
- FileDescription: `C++ Application Development Framework`
- OriginalFilename: `qwindows.dll`
- LegalCopyright: `Copyright (C) The Qt Company Ltd. and other contributors.`

Other version-bearing strings in the binary:

- `.qtmetadata` header bytes `01 06 08 00` (identical in all 6 Qt plugins shipped:
  qwindows, qsvgicon, qgif, qjpeg, qsvg, qmodernwindowsstyle) - a metadata-format/Qt-version tag, not
  a full version (patch byte 0).
- Embedded PDB path: `C:\repos\third_party\Qt\6.8.0\build\qtbase\plugins\platforms\qwindows.pdb`
  (build-provenance string says 6.8.0; the binary's version resource says 6.8.2.0 - the resource is
  authoritative for the shipped runtime version, consistent with F663/F664/F665 declaring Qt 6.8.2).
- No other "6.8.x" literals found in the plugin.

## Artifacts

`zerg-work/runtimes-w7/`: `pe_headers.py`/`pe_headers.json`, `meta_res.py`/`meta_res.json`,
`version_manifest.py`/`version_manifest.json`, `scan_importers.py`/`scan_importers.json`,
`loader_strings.py`/`loader_strings.json`, `plugin_compare.py`/`plugin_compare.json`.
