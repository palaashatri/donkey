# Qt6Widgets.dll characterization (runtimes-w5)

Bounded static analysis of `C:\Program Files\IDA Professional 9.3\Qt6Widgets.dll` - PE metadata,
export table and import-table consumers. No code was executed. Scripts and machine-readable dumps:
`zerg-work\runtimes-w5\pe_analyze.py`, `export_families.py`, `consumer_sweep.py`,
`qt6widgets-facts.json`, `consumer-imports.json`.

## Identity and PE facts

| Fact | Value |
|---|---|
| Path | `C:\Program Files\IDA Professional 9.3\Qt6Widgets.dll` |
| Size | 6,500,352 bytes |
| SHA-256 | `f2c9a50d008d4c9db086156255ced430d39f0cd1671b2ece556b3d65777c8869` |
| Machine | AMD64 (0x8664), DLL, GUI subsystem (2) |
| COFF timestamp | 0x681A33D9 = 2025-05-06 16:07:53 UTC (Qt6Gui was 16:06:23 the same day - sequential module build) |
| Image base / entry | 0x180000000 / RVA 0x3e4110 (VA 0x1803e4110, inside .text) |
| SizeOfImage | 0x637000 |
| PDB path | `C:\repos\third_party\Qt\6.8.0\build\qtbase\bin\Qt6Widgets.pdb` (build tree named 6.8.0, shipped binaries are 6.8.2 - as in F663) |

Sections (VA is the loaded address):

| Section | VA | Virt size | Raw size | Entropy |
|---|---|---|---|---|
| .text | 0x180001000 | 0x3e3f7d | 0x3e4000 | 6.372 |
| .rdata | 0x1803e5000 | 0x1f1ce2 | 0x1f1e00 | 6.436 |
| .data | 0x1805d7000 | 0x16698 | 0x15800 | 3.736 |
| .pdata | 0x1805ee000 | 0x3b04c | 0x3b200 | 6.433 |
| .rsrc | 0x18062a000 | 0x588 | 0x600 | 3.922 |
| .reloc | 0x18062b000 | 0xbcf4 | 0xbe00 | 5.448 |

Own import table: Qt6Gui 1,857, Qt6Core 1,184, MSVCP140 26 + MSVCP140_1 1, VCRUNTIME140 12 +
VCRUNTIME140_1 1, KERNEL32 22, USER32 11, GDI32 7, UxTheme 5, dwmapi 2, plus 31 api-ms-win-crt-*.

## Qt version (version resource)

- FileVersion = **6.8.2.0**, ProductVersion = **6.8.2.0** -> **Qt 6.8.2** (matches Qt6Core F663 and
  Qt6Gui F664).
- ProductName `Qt6`, FileDescription "C++ Application Development Framework",
  CompanyName "The Qt Company Ltd.", OriginalFilename `Qt6Widgets.dll`,
  Copyright "Copyright (C) The Qt Company Ltd. and other contributors."

## Export summary

Raw export tables: **8,470 EAT entries, ordinal base 1 - 8,192 named and 278 ordinal-only, 0
forwarders**. The split is exact: every ordinal 1..8192 has a name, ordinals 8193..8470 have none.
All 8,192 named exports are MSVC C++ mangled (no C-style names); 373 distinct Qt classes.
Section distribution: .text 8,029, .rdata 418 (vftables/typeinfo), .data 23. 7,539 distinct RVAs;
234 RVAs carry more than one export (MSVC ICF/COMDAT folding) - the largest, RVA 0x16b0, is shared
by 298 trivial inline accessors (`d_func`, inline getters) and RVA 0x9a20 by 149.

Names are MSVC C++ mangled; class extracted from the qualified-name component of the mangling.

| Family | Exports |
|---|---|
| other (QLineEdit, QTabBar, QDateTimeEdit, QMenu, QTabWidget, QTreeWidgetItem, QMainWindow, QCalendarWidget, QLabel, ...) | 3056 |
| QGraphics* (QGraphicsItem, QGraphicsScene, QGraphicsView, QGraphicsWidget, effects, layout items) | 1321 |
| QWidget* (QWidget, QWidgetPrivate, QWidgetTextControl, QWidgetLineControl, QWidgetAction, QWidgetItem, QWidgetRepaintManager) | 827 |
| Dialogs (QDialog* + QFile/QColor/QInput/QMessageBox/QWizard) | 603 |
| Item views (QAbstractItemView, QTreeView, QListView, QTableView, QHeaderView, QColumnView, QUndoView) | 573 |
| QLayout* (QLayout, QBoxLayout, QGridLayout, QFormLayout, QStackedLayout, QLayoutItem...) | 521 |
| Item widgets (QListWidget, QTreeWidget, QTableWidget, QComboBox) | 323 |
| QText* widget/edit side (QTextEdit, QPlainTextEdit, QTextDocument...) | 300 |
| Widget bases (QAbstractButton, QAbstractScrollArea, QAbstractSlider, QAbstractSpinBox, QFrame) | 248 |
| QStyle* (style, option, painter, plugin, hints) | 233 |
| QApplication/QCoreApplication/QGuiApplication | 124 |
| QT namespace (free functions/operators) | 63 |

(Sum = 8,192.) Top single classes: QWidget 297, QGraphicsItem 207, QWidgetPrivate 205,
QWidgetLineControl 142, QTextEdit 134, QAbstractItemView 133, QHeaderView 120, QPlainTextEdit 118,
QGraphicsScene 113, QGraphicsView 113.

## Consumers (import tables of all PEs in the install dir)

Recursive sweep of `C:\Program Files\IDA Professional 9.3`: **269 files with an MZ header, all 269
parsed as PEs; 9 import Qt6Widgets.dll**, 8,656 imported functions in total (all regular imports, no
delay imports - checked per consumer).

| Consumer | Imports from Qt6Widgets.dll |
|---|---|
| python\PySide6\QtWidgets.pyd | 5663 |
| ida.exe | 1621 |
| plugins\xref_graph.dll | 556 |
| Qt6PrintSupport.dll | 415 |
| plugins\styles\qmodernwindowsstyle.dll | 197 |
| Qt6OpenGLWidgets.dll | 66 |
| python\PySide6\QtPrintSupport.pyd | 54 |
| plugins\picture_search.dll | 49 |
| python\PySide6\QtOpenGLWidgets.pyd | 35 |

Cross-checks: `ida.exe`'s 1,621 imports match the 1,621 recorded in the running report (§3).
Qt6Widgets' own 1,857 Qt6Gui and 1,184 Qt6Core imports match the cross-checks in F663/F664. The
same sweep reproduces the Qt-family totals: Qt6Core 9,287 (F663), Qt6Gui 9,338 (F664), Qt6Widgets
8,656, Qt6OpenGL 8,186, Qt6Xml 239, Qt6PrintSupport 176, Qt6Svg 80, Qt6OpenGLWidgets 59.

## Scope notes

- Read-only analysis of the installed DLL; nothing in the install dir was modified.
- Import counts are imported-symbol counts per consumer, from each PE's import directory.
- Export families are a name-based taxonomy, not function-level behavior evidence.
