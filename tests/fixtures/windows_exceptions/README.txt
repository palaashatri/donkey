# PE x64 exception-data fixtures (G23-T5)

`seh_fixture.c` and `cpp_fixture.cpp` are written for this repository (MIT, like the rest of
Donkey). The three executables in `../binaries/` are built from them with MSVC 19.44 (toolset
14.44.35207) in a `x64 Native Tools` environment:

    cl /nologo /O1 /GS- /MD seh_fixture.c /Fe:windows-exceptions-seh-x64.exe /link /Brepro
    cl /nologo /O1 /GS- /MD /EHsc /d2FH4- cpp_fixture.cpp /Fe:windows-exceptions-cpp-x64.exe /link /Brepro
    cl /nologo /O1 /GS- /MD /EHsc cpp_fixture.cpp /Fe:windows-exceptions-cpp-fh4-x64.exe /link /Brepro

`/Brepro` keeps the PE timestamp reproducible. `/MD` links the Visual C++ runtime dynamically,
so the handler thunks jump through the import address table and the reader can name the handler
(`__C_specific_handler`, `__CxxFrameHandler3`, `__CxxFrameHandler4`) from the import table. The
executables also contain the MSVC CRT startup code, as any program built with MSVC does.
`llvm-readobj` is not installed on the machine they were built on.

## What each holds

- `windows-exceptions-seh-x64.exe`: `seh_protected` at 0x140001018 has a `__try`/`__except`
  around a call to `may_fail`; its handler is `__C_specific_handler` and its scope table has one
  record, 0x14000101c-0x140001027, filter 0x140001c46, `__except` body 0x140001027. The CRT's
  `__scrt_common_main_seh` (0x14000111c) has two scope records, 0x140001145-0x14000124a and
  0x14000127e-0x140001290, both with filter 0x140001c66 and body 0x14000124a.
- `windows-exceptions-cpp-x64.exe`: `catcher` at 0x140001000 has one try block (states 0-0,
  catch state 1) with two catches: `const MyError&` (TypeDescriptor 0x140003098,
  `.?AUMyError@@`) at 0x140001ca6, and `...` at 0x140001cca. The IP map is 0x14000100d ->
  state 0, so the call to `thrower` there is protected.
- `windows-exceptions-cpp-fh4-x64.exe`: the same source with the default `__CxxFrameHandler4`:
  `catcher` (0x140001000) has one try block (states 0-0, catch state 1) with `const MyError&`
  (TypeDescriptor 0x140003098, `.?AUMyError@@`, `adjectives=9`, `catch_object_offset=0x20`) at
  0x140001ca6 and `...` (`adjectives=0x40`) at 0x140001ccd. The IP map is 0x140001004 -> state 0,
  so the call to `thrower` there is protected.

## Cross-check

Every UNWIND_INFO field the tests use (version, flags, prolog size, code count, frame register,
each unwind code, handler RVA) was compared with `dumpbin /unwindinfo`, which lists the same
functions and fields. The scope tables and the FuncInfo were decoded from the `.xdata` bytes and
checked against the disassembly: each scope's begin/end lies inside its function, every SEH
filter, `__except` body and catch handler is a `.pdata` function start or an instruction of the
function, the try-block IP range holds the call, and the catch type name is the TypeDescriptor
the image's RTTI holds. `dumpbin` does not print the language-specific data itself.

The tests pin the addresses above. Rebuilding with another toolset or runtime can move them, so
a rebuild must update the tests.
