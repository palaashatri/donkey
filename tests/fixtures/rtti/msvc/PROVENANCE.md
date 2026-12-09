# MSVC RTTI fixture (G10-T3)

`hierarchy.cpp` was written for this repository (MIT, like the rest of the repository). It has a
polymorphic root `Shape` with a virtual destructor, `area` and `label`; `Square` derives from `Shape`;
`Tagged` derives from `Shape` and `Named`; `Named` has `name` and `rank`. It has no globals with
constructors and no runtime, so it links without the C runtime.

Built on Ubuntu 24.04 with clang 18.1.3, and linked with LLD:

    clang-18 --target=x86_64-pc-windows-msvc -fms-extensions -O0 -fno-exceptions -c hierarchy.cpp -o hierarchy.obj
    lld-link /nodefaultlib /entry:main /subsystem:console /force:unresolved /out:hierarchy.exe hierarchy.obj

`/force:unresolved` leaves `type_info`'s vftable and `_purecall` unresolved (the fixture is only read,
never run). The image has no COFF symbols, which is how LLD links by default: the reader does not need
them, because the class names are in the type descriptors.

The expected classes, bases and virtual function counts in `tests/unit/rtti_msvc_test.cpp` are read from
the source, not from the reader: `Shape` has three virtual entries (its destructor, `area`, `label`),
`Square` three (the destructor and the two overrides), `Tagged`'s `Shape` subobject three, its `Named`
subobject two (`name`, `rank`), and `Named` two.

- `hierarchy.exe`: SHA-256 is recorded by the test's commit. It is the file the reader is tested on.

## Virtual inheritance fixture

`hierarchy_virtual.cpp` was written for this repository (MIT). `Base` is a polymorphic virtual base;
`Left` and `Right` derive from it virtually, and `Diamond` derives from both, so `Base` is shared:
its offset is not a plain displacement but a virtual base table index. `Left` and `Right` are also
instantiated on their own, so each has its own vtables and complete object locators.

Built on Windows x64 with the MSVC 19.44 compiler of Visual Studio 2022 Build Tools
(`vcvars64.bat`), not with clang:

    cl /nologo /c /Od /GS- /GR /EHsc hierarchy_virtual.cpp
    link /nologo /nodefaultlib /entry:main /subsystem:console /force:unresolved /out:hierarchy_virtual.exe hierarchy_virtual.obj

`/Od` keeps the vtable stores of the objects that never escape (at `/O2` the compiler drops them,
and their complete object locators with them). `/force:unresolved` leaves `type_info`'s vftable
unresolved (the fixture is only read, never run).

The expected classes, bases and virtual bases in `tests/unit/rtti_msvc_test.cpp` come from the
source: `Diamond`'s non-virtual direct bases are `Left` and `Right`, and `Base` is its virtual base;
`Left` and `Right` have no non-virtual direct base and `Base` as virtual base.

- `hierarchy_virtual.exe`: SHA-256 `DE88D2E32548259E5C3CD752A417A69278DB078B39C82815249ED3DA59343400`.

## 32-bit fixture

`hierarchy_x86.cpp` was written for this repository (MIT): the same shape as `hierarchy.cpp` with
no heap use, so it links without the C runtime. Its complete object locators are 32-bit: the
signature is 0, there is no pSelf field, and the locator's pointer fields (and the hierarchy's
base-class array) are absolute addresses rather than RVAs, which is what the reader handles.

Built on Windows x86 with the MSVC 19.44 compiler of Visual Studio 2022 Build Tools
(`vcvars32.bat`):

    cl /nologo /c /Od /GS- /GR /EHs-c- hierarchy_x86.cpp
    link /nologo /nodefaultlib /entry:main /subsystem:console /safeseh:no /force:unresolved /out:hierarchy_x86.exe hierarchy_x86.obj

`/force:unresolved` leaves `type_info`'s vftable and the scalar deleting destructor's `operator
delete` unresolved (the fixture is only read, never run).

- `hierarchy_x86.exe`: SHA-256 `84FEC1F10B83495B9AAD6FE65E0996575FC198A1D65E51CBCE4825A1ECC88D9D`.

## Virtual call-site fixture

`virtual_call.cpp` was written for this repository (MIT). `use()` constructs a `Derived` and calls
`value()` through a `Base* volatile` pointer: `/O2` inlines the constructor, so the vptr store is in
the same function, and the volatile pointer keeps the compiler from devirtualising the call. The IR
therefore proves the vtable slot of the call, which the decompiler names (`Derived::vtable[N]`; the
image has no PDB, so the slot has no method name).

Built on Windows x64 with the MSVC 19.44 compiler of Visual Studio 2022 Build Tools
(`vcvars64.bat`):

    cl /nologo /c /O2 /GS- /GR /EHsc virtual_call.cpp
    link /nologo /nodefaultlib /entry:main /subsystem:console /force:unresolved /out:virtual_call.exe virtual_call.obj

`/force:unresolved` leaves `type_info`'s vftable and `operator delete` unresolved (the fixture is
only read, never run).

- `virtual_call.exe`: SHA-256 `55C25F9CBBEC742E5F6CA50F90694B230B2B2F91C1E83D5AD4DD78ED1F5DEDBD`.
