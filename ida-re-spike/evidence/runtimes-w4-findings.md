# Qt6Gui.dll characterization (runtimes-w4)

Bounded static analysis of `C:\Program Files\IDA Professional 9.3\Qt6Gui.dll` - PE metadata,
export table and import-table consumers. No code was executed. Scripts and the machine-readable
fact dump: `zerg-work\runtimes-w4\pe_analyze.py`, `export_fix.py`, `qt6gui-facts.json`.

## Identity and PE facts

| Fact | Value |
|---|---|
| Path | `C:\Program Files\IDA Professional 9.3\Qt6Gui.dll` |
| Size | 8,937,472 bytes |
| SHA-256 | `ff8438f9fc80ac1ca980d150a571c11ceceaad113808a80ffd023dbd6e217f89` |
| Machine | AMD64 (0x8664), DLL, GUI subsystem |
| COFF timestamp | 0x6835A6DF = 2025-05-06 16:06:23 UTC |
| Image base / entry | 0x180000000 / RVA 0x60ed90 (VA 0x18060ed90, inside .text) |
| SizeOfImage | 0x89aa000 |

Sections (VA is the loaded address):

| Section | VA | Virt size | Raw size | Entropy |
|---|---|---|---|---|
| .text | 0x180001000 | 0x60f88e | 0x60fa00 | 6.502 |
| .rdata | 0x180611000 | 0x20117c | 0x201200 | 5.796 |
| .data | 0x180813000 | 0x29908 | 0x1a000 | 4.436 |
| .pdata | 0x18083d000 | 0x5454c | 0x54600 | 6.505 |
| _RDATA | 0x180892000 | 0x30 | 0x200 | 0.247 |
| .rsrc | 0x180893000 | 0x580 | 0x600 | 3.910 |
| .reloc | 0x180894000 | 0x6064 | 0x6200 | 5.449 |

## Qt version (version resource)

- FileVersion = **6.8.2.0**, ProductVersion = **6.8.2.0** -> **Qt 6.8.2** (matches the Qt6Core result F663: Qt 6.8.2).
- ProductName `Qt6`, FileDescription "C++ Application Development Framework",
  CompanyName "The Qt Company Ltd.", OriginalFilename `Qt6Gui.dll`,
  Copyright "Copyright (C) The Qt Company Ltd. and other contributors."

## Export summary

Raw export tables: **9,981 EAT entries, 9,981 named, 0 unnamed, 0 forwarders**, ordinal base 1
(so every entry has a name; richer than Qt6Core's 8,143 exports). 896 distinct Qt classes.

Names are MSVC C++ mangled; class extracted from the qualified-name component of the mangling.

| Family | Exports |
|---|---|
| other (QCss, QAction, QTransform, QMatrix4x4, QStandardItem*, QFileSystemModel, ...) | 3342 |
| QText* | 1214 |
| QPlatform* (46 platform-interface classes: QPlatformWindow, QPlatformScreen, QPlatformIntegration, QPlatformTheme, QPlatformBackingStore, ...) | 687 |
| QRhi* | 545 |
| QOpenGL* | 529 |
| QWindow (+ QWindowSystemInterface) | 496 |
| QFont* (QFont, QFontEngine, QFontEngineFT, QFontMetrics...) | 476 |
| QPixmap/QImage | 404 |
| QPainter (+ QPainterPath, QRasterPaintEngine) | 304 |
| QColor* | 247 |
| QAccessible* | 231 |
| QGuiApplication (+ QGuiApplicationPrivate) | 205 |
| QStandardItem* | 166 |
| QT namespace (free functions/operators) | 151 |
| QShader* | 107 |
| QFileSystemModel | 103 |
| QIcon | 98 |
| QShortcut/QKeySequence | 94 |
| QPalette | 69 |
| QRegion/QBitmap | 65 |
| QStyleHints | 63 |
| QDrag/QMime | 62 |
| QScreen | 61 |
| QInputMethod* | 58 |
| QEvent* | 51 |
| QClipboard | 30 |
| QOffscreenSurface | 30 |
| QBackingStore | 28 |
| QSessionManager | 28 |
| QCursor | 24 |
| QRasterWindow | 13 |

(Sum = 9,981.) Top single classes: QOpenGLExtraFunctions 223, QPainter 201, QWindow 163,
QCss 152, QOpenGLFunctions 150, QImage 141, QGuiApplicationPrivate 125, QWindowSystemInterface 119,
QTextDocument 116, QColor 112. **No QWidget exports** - QWidget and friends live in Qt6Widgets.dll,
which is the correct split for this DLL.

## Consumers (import tables of all PEs in the install dir)

Recursive sweep of `C:\Program Files\IDA Professional 9.3`: **269 files with an MZ header, all 269
parsed as PEs; 19 import Qt6Gui.dll**, 9,338 imported functions in total (all regular imports, no
delay imports).

| Consumer | Imports from Qt6Gui.dll |
|---|---|
| python\PySide6\QtGui.pyd | 4437 |
| Qt6Widgets.dll | 1857 |
| plugins\platforms\qwindows.dll | 823 |
| ida.exe | 543 |
| Qt6OpenGL.dll | 465 |
| Qt6PrintSupport.dll | 336 |
| Qt6Svg.dll | 331 |
| plugins\styles\qmodernwindowsstyle.dll | 220 |
| Qt6OpenGLWidgets.dll | 83 |
| plugins\xref_graph.dll | 64 |
| plugins\imageformats\qjpeg.dll | 47 |
| plugins\imageformats\qsvg.dll | 40 |
| plugins\iconengines\qsvgicon.dll | 37 |
| plugins\imageformats\qgif.dll | 28 |
| python\PySide6\QtPrintSupport.pyd | 11 |
| picture_decoder.exe | 6 |
| plugins\picture_search.dll | 4 |
| python\PySide6\QtOpenGLWidgets.pyd | 3 |
| python\PySide6\QtSvg.pyd | 3 |

Cross-checks: `ida.exe`'s 543 imports match the 543 recorded in the running report (§3); the other
Qt6 modules seen in the same sweep are Qt6Core (9,287 imports), Qt6Widgets (8,656),
Qt6OpenGL (8,186), Qt6Xml (239), Qt6PrintSupport (176), Qt6Svg (80), Qt6OpenGLWidgets (59).

## Scope notes

- Read-only analysis of the installed DLL; nothing in the install dir was modified.
- Import counts are imported-symbol counts per consumer, from each PE's import directory.
- Export families are a name-based taxonomy, not function-level behavior evidence.
