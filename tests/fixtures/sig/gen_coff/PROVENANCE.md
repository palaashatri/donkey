# COFF signature generator fixtures (G09-T2)

`sig_main_coff.c` and this note were written for this repository. The library source is
`../gen/sigfuncs.c`. The binaries were built on x86-64 Windows with MinGW-w64 GCC 16.2.0
(Brecht Sanders r3, UCRT) and GNU ar 2.47.20260726:

    gcc -c -O0 -ffunction-sections -o sigfuncs_coff.o ../gen/sigfuncs.c
    ar rcs libsigfuncs_coff.a sigfuncs_coff.o
    gcc -c -O0 -o sigfuncs_plain.o ../gen/sigfuncs.c
    gcc -O0 -o sig_static.exe sig_main_coff.c libsigfuncs_coff.a

- `sigfuncs_coff.o` and `libsigfuncs_coff.a` hold `sig_add`, `sig_mul`, `sig_lookup` and
  `sig_call_external` (global) and `sig_local` (static); `sig_table` is data. Each function is
  in its own section, whose aux record gives its used length (`objdump -t` scnlen): 0x12 for
  `sig_local`, 0x14 `sig_add`, 0x13 `sig_mul`, 0x3b `sig_lookup`, 0x1e `sig_call_external`.
  The section headers are padded (0x20 and 0x40).
- Relocations (`objdump -r`): `.text$sig_lookup` has `IMAGE_REL_AMD64_REL32` at 0x21 (the
  `.rdata` address) and at 0x2e (the call to `sig_local`); `.text$sig_call_external` has one
  at 0x11.
- `sigfuncs_plain.o` is the same source without `-ffunction-sections`: the functions share
  `.text` at 0, 0x12, 0x26, 0x39 and 0x74, and the section's used length is 0x92.
- `sig_static.exe` links the archive. Its COFF symbols give the function starts, and the
  linker has filled in the relocated bytes. It links the MinGW-w64 runtime, whose licence
  permits distributing linked binaries.

Inspect with `objdump -h -t -r <file>`.
