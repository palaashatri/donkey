# PDB C++ class fixture (G06)

`cxx.cpp` is written for this repository: classes with data members, virtual and non-virtual
member functions, single and multiple inheritance, a polymorphic class after a non-polymorphic
base, an abstract class, virtual bases, and a variadic member function.

- Object and PDB: MSVC 19.44 (`cl` 14.44.35207) for x64, from the Visual Studio 2022 Build
  Tools, run in this directory:

  ```
  cl /nologo /c /Zi /Od /EHsc- /GR- /GS- /Fdcxx_obj.pdb cxx.cpp
  link /nologo /DEBUG:FULL /PDB:cxx.pdb /ENTRY:main /SUBSYSTEM:CONSOLE /NODEFAULTLIB cxx.obj
  ```

  `cxx_obj.pdb`, `cxx.obj`, `cxx.exe` and `cxx.ilk` are build products and are not committed.
  The PDB's GUID changes from build to build; the tests do not read it.

- SHA-256: `cxx.cpp`
  `2899516777f1742072234464fad91a4e83984ff9bc2c76903de59322a83230ce`; `cxx.pdb`
  `f3bec57dc129d22710e0e2e5df524eda0700223ebd298809577ad92a2921e00e`.

The oracle is the source and the MSVC x64 ABI layout it compiles to: the tests assert
`sizeof`/`offsetof` values (Shape 16: vfptr 0, sides 8; Square 24: Shape 0, edge 16; Colored 16:
vfptr 0, rgb 8; ColoredSquare 48: Square 0, Colored 24, alpha 40; PolyAfterPlain 16: vfptr 0,
Plain 8, extra 12; Abstract 8: vfptr 0; Variadic 4: count 0; Diamond 24, with a vbptr and virtual
bases).

The type stream holds the class records (`LF_CLASS` for `Shape`, `LF_STRUCTURE` for the rest),
`LF_BCLASS`, `LF_VBCLASS`, `LF_VFUNCTAB`, `LF_VTSHAPE`, `LF_METHOD`, `LF_ONEMETHOD`,
`LF_METHODLIST` and `LF_MFUNCTION` (the variadic method `Variadic::sum` has an argument list of
`const char *` and `T_NOTYPE`). It holds no `LF_DERIVED` record (MSVC does not emit one for this
source), so that reader is not exercised by this fixture.
