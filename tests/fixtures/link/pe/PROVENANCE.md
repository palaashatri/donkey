# PE link fixtures

`consumer.c`, `provider.c` and `other.c` are written for this repository (MIT, like the rest of
Donkey). `consumer.exe` imports `provided_fn`, `provided_thunk_fn` and `provided_value` from
`provider.dll`; `other.dll` exports a second `provided_fn`, which the consumer does not import.
`provided_thunk_fn` is declared without `dllimport`, so the MinGW linker makes a `jmp *slot(%rip)`
thunk for it and the call goes to the thunk; `provided_fn` is called through its IAT slot
directly; `provided_value` is only read.

They were built on Windows x64 with GCC 16.2.0 (MinGW-w64, UCRT), with the timestamps left out so
the bytes are reproducible:

    gcc -O1 -shared -Wl,--no-insert-timestamp -Wl,--out-implib,libprovider.dll.a -o provider.dll provider.c
    gcc -O1 -shared -Wl,--no-insert-timestamp -Wl,--out-implib,libother.dll.a -o other.dll other.c
    gcc -O1 -Wl,--no-insert-timestamp -o consumer.exe consumer.c -L. -lprovider

The import libraries (`libprovider.dll.a`, `libother.dll.a`) are build products and are not
committed. Built twice in separate directories, the three files are byte-identical.

| File | SHA-256 | What it holds |
|---|---|---|
| `consumer.exe` | `8cecd7b18fb47db9d5423088f7b3cba8edf1ca044fdd2d0857f03bdba2129b87` | PE32+ x86-64: `call *slot(%rip)` for `provided_fn`, a call to the `provided_thunk_fn` thunk, a load of `provided_value`'s slot |
| `provider.dll` | `3e801eb2f92794f2944cda09e97ca9828067dcf32d13bbf1e94dcfb63640c550` | PE32+ x86-64 DLL exporting `provided_fn`, `provided_thunk_fn` and `provided_value` |
| `other.dll` | `faca0d233691024921a10598a2e5e2835d7134d31ee63f881f26a10b0a995da9` | PE32+ x86-64 DLL exporting a second `provided_fn` |

The binaries link the MinGW-w64 startup code statically (ZPL-2.1 for most of `mingw-w64-crt`;
GCC Runtime Library Exception for libgcc pieces) and import Windows system DLLs (KERNEL32,
msvcrt, the UCRT API sets), as any MinGW-built program does. The oracle is `objdump -p` and
`objdump -d` (MinGW binutils): the import tables name the DLL and the IAT addresses, and the
disassembly shows the call through the slot and the thunk.
