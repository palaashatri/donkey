# Import library fixture (G09-T2)

`mydll.def` and this note were written for this repository. `libmydll.a` is the import
library of `mydll.dll` for the two exports `dll_add` and `dll_mul`, made on x86-64 Windows
with GNU dlltool 2.47.20260726 (MinGW-w64, Brecht Sanders r3):

    dlltool -d mydll.def -l libmydll.a -k

It is an archive of short import objects: each member's `.text` is the import stub
`jmp [rip + disp32]`, with a relocation on the displacement, and `__imp_dll_add` names the
IAT slot. The stub's bytes carry neither the DLL nor the function name, so the generator
reports the stubs and signs nothing (docs/SIGNATURES.md).
