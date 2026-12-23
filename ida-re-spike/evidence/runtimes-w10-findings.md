# runtimes-w10 findings - remaining Qt 6.8.2 plugin DLLs (IDA 9.3)

Scope: `plugins\platforms`, `plugins\imageformats`, `plugins\styles`, `plugins\iconengines` under `C:\Program Files\IDA Professional 9.3`. Enumerated 6 DLLs; `platforms\qwindows.dll` (861,184 bytes) is skipped (already F669). The 5 remaining DLLs are all x86-64 (machine 0x8664), PE32+ GUI subsystem, image base 0x180000000, Qt resource version 6.8.2.0, built 2025-05-06 (reproducible-build timestamps). Every one exports exactly the 2-symbol Qt plugin ABI: `qt_plugin_instance` + `qt_plugin_query_metadata_v2` (no exceptions). Metadata is the Qt 6 `.qtmetad` section: magic `QTMETADATA !`, version bytes 01.06.08.00, then CBOR; `qt_plugin_query_metadata_v2` is `lea rax,[meta-4]; mov [rcx],rax; mov qword [rcx+8],size; ret`.

## qgif.dll
- `plugins\imageformats\qgif.dll`, 35,840 bytes, PE ts 0x681a3479 (2025-05-06T16:10:33Z), Qt 6.8.2.0; 2 exports; metadata: IID `org.qt-project.Qt.QImageIOHandlerFactoryInterface`, class `QGifPlugin`, Keys [gif], MimeTypes [image/gif]; imports Qt6Gui 28 + Qt6Core 34 (plus VCRUNTIME140 9, KERNEL32 19, CRT stubs 14).

## qjpeg.dll
- `plugins\imageformats\qjpeg.dll`, 565,248 bytes, PE ts 0x681a3479 (2025-05-06T16:10:33Z), Qt 6.8.2.0; 2 exports; metadata: IID `org.qt-project.Qt.QImageIOHandlerFactoryInterface`, class `QJpegPlugin`, Keys [jpg, jpeg, jfif], MimeTypes [image/jpeg x3]; imports Qt6Gui 47 + Qt6Core 107 (largest Qt import surface of the image plugins; plus VCRUNTIME140 11, KERNEL32 19, CRT stubs 21) - the embedded libjpeg.

## qsvg.dll
- `plugins\imageformats\qsvg.dll`, 27,136 bytes, PE ts 0x681a347a (2025-05-06T16:10:34Z), Qt 6.8.2.0; 2 exports; metadata: IID `org.qt-project.Qt.QImageIOHandlerFactoryInterface`, class `QSvgPlugin`, Keys [svg, svgz], MimeTypes [image/svg+xml, image/svg+xml-compressed]; imports Qt6Svg 7 + Qt6Gui 40 + Qt6Core 36 (plus VCRUNTIME140 8, KERNEL32 19, CRT stubs 13).

## qmodernwindowsstyle.dll
- `plugins\styles\qmodernwindowsstyle.dll`, 214,016 bytes, PE ts 0x681a3479 (2025-05-06T16:10:33Z), Qt 6.8.2.0; 2 exports; metadata: IID `org.qt-project.Qt.QStyleFactoryInterface`, class `QModernWindowsStylePlugin`, Keys [windowsvista, windows11]; imports Qt6Widgets 197 + Qt6Gui 220 + Qt6Core 108 (largest total, as expected for a style: UxTheme 16, GDI32 10, USER32 9, MSVCP140 1, VCRUNTIME140 10, KERNEL32 20, CRT stubs 13).

## qsvgicon.dll
- `plugins\iconengines\qsvgicon.dll`, 64,512 bytes, PE ts 0x681a347a (2025-05-06T16:10:34Z), Qt 6.8.2.0; 2 exports; metadata: IID `org.qt-project.Qt.QIconEngineFactoryInterface`, class `QSvgIconPlugin`, Keys [svg, svgz, svg.gz]; imports Qt6Svg 8 + Qt6Gui 37 + Qt6Core 60 (plus VCRUNTIME140 7, KERNEL32 19, CRT stubs 13).

Notes: no plugin has extra exports or delay imports; the four image/icon/style plugins import only Qt6Core/Gui/Svg/Widgets (no Qt6Network/Xml), so all Qt dependencies are satisfied by the DLLs already shipped next to IDA. Raw extraction JSON: `zerg-work/runtimes-w10/qt_plugins.json` (script `qt_plugins.py`).
