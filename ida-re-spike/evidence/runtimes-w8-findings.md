# runtimes-w8 - remaining Qt6 runtime DLLs (PE level)

Scope: the five Qt6 DLLs in `C:\Program Files\IDA Professional 9.3` not covered by the earlier Qt runtime passes
(Qt6OpenGL, Qt6Svg, Qt6PrintSupport, Qt6Xml, Qt6OpenGLWidgets). Method: pefile for PE headers, sections,
version resources and import tables, plus an independent Python `struct` parse of the export directory
(the raw `NumberOfNames`/`AddressOfNames` fields) because pefile silently caps export parsing at its
safety boundary (it reported 8,192 of Qt6OpenGL's 15,766 named exports). Consumer counts come from parsing
the import tables of all 269 PE files (.dll/.exe/.pyd) under the install dir; 2 files are not PEs and were
excluded (`plugins\bochs\bochsys.dll`, `plugins\bochs\bochsys32.dll` - no DOS header). No delay-load imports
of these five DLLs exist anywhere in the install. All five are AMD64 (machine 0x8664), GUI subsystem,
image base 0x180000000, ordinal base 1, built in one batch on 2025-05-06 (timestamps below).

## Qt6OpenGL.dll

- **PE**: 2,016,768 bytes, timestamp 2025-05-06T16:06:57Z. Six sections: .text 0x93c3e, .rdata 0x14c580,
  .data 0x2aa8, .pdata 0x8c28, .rsrc 0x580, .reloc 0x704. Export dir at RVA 0xbf630, size 0x118b34.
- **Exports**: 15,766 named (NumberOfNames = NumberOfFunctions = 15,766), all C++ mangled, zero C-style.
  Leading families are the OpenGL function-set classes: QOpenGLFunctions_4_5_Compatibility 1084,
  4_4 957, 4_3 938, 4_2 905, 4_1 893, 4_0 805, 3_3 759, 3_2 701 (the full ES2/1.x and 2.x-4.5 ladder).
- **Consumers**: 2 - Qt6OpenGLWidgets.dll (25 imports), python\PySide6\QtOpenGL.pyd (8,161 imports).
  Itself links Qt6Gui (465), Qt6Core (136), opengl32 (4).
- **Version resource**: Qt 6.8.2 (FileVersion/ProductVersion 6.8.2.0), The Qt Company Ltd.,
  OriginalFilename Qt6OpenGL.dll, FileDescription "C++ Application Development Framework".

## Qt6Svg.dll

- **PE**: 518,144 bytes, timestamp 2025-05-06T16:06:56Z. Six sections: .text 0x50651, .rdata 0x27156,
  .data 0x19b8, .pdata 0x46f8, .rsrc 0x580, .reloc 0x70c. Export dir at RVA 0x626a0, size 0xd860.
- **Exports**: 887 named, all C++ mangled. Leading families: classes in the Qt inline namespace `QT` 372,
  QSvgNode 65, QSvgTinyDocument 39, QSvgRenderer 37, QSvgHandler 28, QSvgVisitor 27, QSvgStrokeStyle 21,
  QSvgGenerator 21.
- **Consumers**: 4 - ida.exe (6), plugins\iconengines\qsvgicon.dll (8), plugins\imageformats\qsvg.dll (7),
  python\PySide6\QtSvg.pyd (59). Itself links Qt6Gui (331), Qt6Core (309).
- **Version resource**: Qt 6.8.2 (6.8.2.0), The Qt Company Ltd., OriginalFilename Qt6Svg.dll.

## Qt6PrintSupport.dll

- **PE**: 396,800 bytes, timestamp 2025-05-06T16:08:25Z. Six sections: .text 0x2bd9f, .rdata 0x2e690,
  .data 0x2318, .pdata 0x30f0, .rsrc 0x590, .reloc 0xdd8. Export dir at RVA 0x44c00, size 0x7d30.
- **Exports**: 473 named, all C++ mangled. Leading families: `QT` namespace 99, QPrinter 55,
  QPlatformPrintDevice 46, QPrintDevice 38, QPrintPreviewWidget 33, QWindowsPrintDevice 25,
  QPrinterInfo 25, QWin32PrintEngine 24.
- **Consumers**: 2 - ida.exe (8), python\PySide6\QtPrintSupport.pyd (168). Itself links Qt6Widgets (415),
  Qt6Gui (336), Qt6Core (215), gdi32 (41), winspool.drv (7).
- **Version resource**: Qt 6.8.2 (6.8.2.0), The Qt Company Ltd., OriginalFilename Qt6PrintSupport.dll.

## Qt6Xml.dll

- **PE**: 143,360 bytes, timestamp 2025-05-06T16:05:43Z. Six sections: .text 0x15258, .rdata 0xafea,
  .data 0xaa0, .pdata 0x17ac, .rsrc 0x580, .reloc 0x214. Export dir at RVA 0x1b690, size 0x42a8.
- **Exports**: 283 named, all C++ mangled. Leading families: `QT` namespace 95, QDomNode 62,
  QDomElement 31, QDomDocument 31, QDomNamedNodeMap 12, QDomCharacterData 9, QDomDocumentType 7,
  QDomNodeList 6.
- **Consumers**: 1 - python\PySide6\QtXml.pyd (239 imports) only; no IDA-native PE imports it.
  Itself links Qt6Core (136).
- **Version resource**: Qt 6.8.2 (6.8.2.0), The Qt Company Ltd., OriginalFilename Qt6Xml.dll.

## Qt6OpenGLWidgets.dll

- **PE**: 53,248 bytes, timestamp 2025-05-06T16:08:21Z. Six sections: .text 0x48d8, .rdata 0x6b9c,
  .data 0xbd0, .pdata 0x6f0, .rsrc 0x590, .reloc 0x1b4. Export dir at RVA 0x8c50, size 0xa68.
- **Exports**: 42 named, all C++ mangled. Leading families: QOpenGLWidget 37, `QT` namespace 5.
- **Consumers**: 3 - ida.exe (14), plugins\xref_graph.dll (14), python\PySide6\QtOpenGLWidgets.pyd (31).
  Itself links Qt6Gui (83), Qt6Widgets (66), Qt6Core (30), Qt6OpenGL (25).
- **Version resource**: Qt 6.8.2 (6.8.2.0), The Qt Company Ltd., OriginalFilename Qt6OpenGLWidgets.dll.

Summary: all five are Qt 6.8.2.0 x64 GUI DLLs from one 2025-05-06 build; the runtime import graph is
tiny - the only IDA-native consumers are ida.exe (Qt6Svg 6, Qt6PrintSupport 8, Qt6OpenGLWidgets 14),
plugins\xref_graph.dll (Qt6OpenGLWidgets 14), plugins\iconengines\qsvgicon.dll and plugins\imageformats\qsvg.dll
(Qt6Svg), and Qt6OpenGLWidgets.dll (Qt6OpenGL); everything else is the PySide6 Qt*.pyd bindings.
