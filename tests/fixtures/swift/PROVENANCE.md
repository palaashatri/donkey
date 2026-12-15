# Provenance: Swift demangling corpus (G25-T4)

These fixtures test `demangle_swift` (`src/binary/demangle_swift.cpp`) for the stable
`$s`/`$S` Swift mangling scheme. **No pair in this directory was verified against a local
`swift demangle` run.** The generating host (Windows x64, 2026-12-10) has no Swift
toolchain: `swift --version`, `where swift` and `swift-demangle --help` all report the
commands as not found. The corpus is therefore docs-derived, in two sections, and must be
re-verified with a real toolchain before it is described as oracle-checked:

1. **Transcribed (18 pairs).** Copied verbatim, mangled name and demangled text, from
   `test/Demangle/Inputs/manglings.txt` in swiftlang/swift at commit
   `c248733e9a8538443ef8bfad7468780e44c142bd` (branch `main` when fetched).
2. **Constructed (32 pairs).** Written for this repository by applying the grammar of the
   Swift ABI Mangling document (below) by hand — nominal and nested types, standard
   substitutions, bound-generic sugar, variables and accessors, labelled and generic
   functions, a protocol-requirement generic signature, allocating and non-allocating
   constructors, a subscript getter, tuple/inout/metatype/static forms — with the expected
   text derived from the document's productions and `swift demangle`'s spelling as shown
   in the transcribed section. No demangler source was consulted; the production names in
   this file are the Mangling document's.

## Sources

- `https://raw.githubusercontent.com/swiftlang/swift/main/docs/ABI/Mangling.rst`
  at commit `c248733e9a8538443ef8bfad7468780e44c142bd`, SHA-256
  `09E5E5AD8DE5C1B15AB3B89663FD96F690C83258D25D42EF94C13E5E439DADE0`.
- `https://raw.githubusercontent.com/swiftlang/swift/main/test/Demangle/Inputs/manglings.txt`
  at the same commit, SHA-256
  `5FCCCF7F2EDE912028AD95E98BD567951D7A2A5429A88CC688A64E186B8A2980`.
- `swift-pairs.txt`: 50 pairs in the rust-pairs shape (mangled, tab, demangled), sorted
  within each of the two labelled sections, SHA-256
  `6E2EB7C89868C18E415248CE914393D556147DBD6B59CBE413C4B9A9302046D2`.
- `swift-exports-x86_64.o` (4,456 bytes, SHA-256
  `16CA32662DA419A92233C76B7F25A8FD29FFED166361C356DDA008284949A4F5`): a copy of the
  checked-in Rust exports object (`tests/fixtures/rust/rust-exports-x86_64.o`, SHA-256
  `18f51692fb5b616e5e96fb8327f082bac6ab5eb68f8a5c01c043687951ef9012`, see that directory's
  PROVENANCE.md) with one global text symbol added by GNU objcopy (Binutils for
  MinGW-W64 2.47):

  ```powershell
  objcopy --add-symbol '$s4main3fooyySiF=.text:0,function,global' `
    tests/fixtures/rust/rust-exports-x86_64.o `
    tests/fixtures/swift/swift-exports-x86_64.o
  ```

  The added name is section-2 pair `$s4main3fooyySiF` (`nm` shows it as `T`). This is
  **not** a `swiftc`-built Mach-O fixture as the G25-T0 plan sketched, because no Swift
  toolchain exists on the generating host; it carries the same mangled global a linked
  image would and exists only to exercise the CLI `info` demangling path
  (`cli.info_demangles_swift_exports`).

## Verification recipe (not run here)

On a host with a pinned Swift toolchain, re-derive both sections and diff:

```powershell
# 32 constructed symbols, one per line in symbols.txt, then in cmd.exe (PowerShell has no
# `<` input redirection and re-encodes `>`):
#   swift demangle < symbols.txt > swift-demangle-output.txt
# compare with the demangled column of swift-pairs.txt section 2, tab-joined
```

and re-run the transcription fetch above at a pinned commit. Any difference is a bug in
`demangle_swift` or in the hand derivation, and the differing pair must be corrected in
`swift-pairs.txt` with this file updated in the same change. CI installs no Swift, so no
test calls `swift demangle` live; the pairs file is the evidence.

## Known residuals and refused forms

All 50 pairs are expected to match; the recorded unsupported residual in
`tests/unit/demangle_swift_test.cpp` (`kUnsupportedResidual`) is therefore empty for
`demangle.unsupported`, and any other error on a pair fails the test.

Forms outside the implemented grammar stay refused (`demangle.unsupported` or
`demangle.syntax`) rather than guessed, among them: the pre-4.2 `_T` mangling (by
decision), type-metadata and thunk globals (`M`/`H`/`W`/`T` suffixes; type metadata is
out of scope for G25-T4), extensions (`E`), closures and other `f` entities (`fU`, `fd`,
…), associated types (`Q` forms), word substitutions and Punycode identifiers (`0…`),
operator identifiers (`o`), nested bound-generic types (more than one nesting level),
consecutive substitution lists (`A` followed by lowercase letters), same-type/base-class
and layout generic requirements (`Rs`/`Rb`/`Rl`…), differentiable and other function
attributes beyond `async`/`throws`/`@Sendable`/global-actor, and generic parameter
indexes past `Z`. A rejected name keeps its raw spelling in the CLI and the desktop app.
