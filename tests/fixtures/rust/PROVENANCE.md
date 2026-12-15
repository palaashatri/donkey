# Provenance: Rust demangling corpus (G25-T2)

These fixtures test `demangle_rust` (`src/binary/demangle_rust.cpp`) for both Rust
mangling schemes: the legacy `_ZN...E` scheme and the v0 scheme of RFC 2603 (`_R...`).
The expected text in `rust-pairs.txt` is `rustfilt`'s output; it was not written by
hand and not copied from a demangler's source code.

## Sources

- `sample.rs`: a crate written for this repository (MIT, like the repository),
  covering nested modules, inherent and trait impls, a generic function and type,
  closures, an `async` function, trait objects (including `dyn for<'a> Fn`),
  function-pointer types (plain, `unsafe`, `extern "C"`, variadic, higher-ranked),
  const generics (`usize`, `bool`, `char`, negative `i32`), a static inside a
  function, and Unicode identifiers (`café`, `gödel::føø`).
- `rust-pairs.txt`: each line is a defined `_R` or `_ZN` symbol from the two builds
  of `sample.rs` below, followed by a tab and `rustfilt`'s output for it: 218 pairs
  (109 v0, 109 legacy), sorted. The symbols are the crate's own plus the
  `core`/`alloc` symbols monomorphised into it.
- `exports.rs` and the two `rust-*-exports-x86_64.o` objects: a minimal crate and
  its relocatable ELF objects (below), carrying the globals
  `cli.info_demangles_rust_exports` and `cli.info_demangles_rust_legacy_exports`
  check. An object is used instead of the cdylib the G25-T0 plan sketched because a
  cdylib exports only its `extern "C"` names; the same mangled globals appear in
  the object rustc emits, which is also what a linked image carries.

## Toolchain

Recorded on a Windows x64 host with:

- `rustc 1.100.1 (20ddd0171 2026-11-25)`, target `x86_64-pc-windows-msvc` for the
  pairs builds and `x86_64-unknown-linux-gnu` (object emission only) for the two
  export objects; installed through rustup on the generating host only.
- `rustfilt 0.2.2` (`rust_demangle 0.2.2`), installed with
  `cargo install rustfilt --locked` (it uses `rustc-demangle 0.1.28` as the oracle
  library; no demangler source was copied into this repository).
- GNU `nm` (Binutils for MinGW-W64 2.47) to list the objects' symbols.

SHA-256:

- `rust-pairs.txt` (as stored here, LF line endings; the digest of the file in this
  repository):
  `b6c518d79a8c49b280cb6359671545ee655d6641dd3c42376fe9c6739ad339d6`. The generating
  host wrote the same text with CRLF line endings, digest
  `53689ffa8e2d38be2706d150ab053058c023f42c4100ef66433de9cdc8a45397`; converting that copy
  to LF gives the digest above.
- `rust-exports-x86_64.o`:
  `18f51692fb5b616e5e96fb8327f082bac6ab5eb68f8a5c01c043687951ef9012`
- `rust-legacy-exports-x86_64.o`:
  `cc4bebdfade80cfaf95fa64b78cd30ec10f2702607c8cc93c323f5b388fd703a`

## Recipe

Run from the repository root on the generating host. The `rustc` steps work in
PowerShell (backtick continuation), but the `rustfilt` step must run in `cmd.exe`:
PowerShell has no `<` input redirection (and `>` re-encodes the output), so use cmd.exe
for that step to get byte-exact text.

```powershell
rustc --edition 2021 --crate-name sample --crate-type lib `
  -C symbol-mangling-version=v0 -C panic=abort `
  tests/fixtures/rust/sample.rs -o sample-v0.rlib
$env:RUSTC_BOOTSTRAP = 1
rustc --edition 2021 --crate-name sample --crate-type lib `
  -C symbol-mangling-version=legacy -Z unstable-options -C panic=abort `
  tests/fixtures/rust/sample.rs -o sample-legacy.rlib
# Defined `_R`/`_ZN` symbols of both rlibs (GNU nm), sorted and deduplicated,
# one per line in mangled.txt (218 names), then, in cmd.exe:
#   rustfilt < mangled.txt > demangled.txt
# rust-pairs.txt: the four `#` header lines, then mangled TAB demangled per line.
```

The legacy build needs `-Z unstable-options` (with `RUSTC_BOOTSTRAP=1` on a
stable-channel rustc) because `symbol-mangling-version=legacy` is unstable.

The export objects come from `exports.rs` the same way, with
`--target x86_64-unknown-linux-gnu --emit=obj` and the two mangling versions.

CI installs no rustc or rustfilt, so the pairs file is the evidence: no test
calls either tool.

## Known residuals

None. All 109 v0 pairs and all 109 legacy pairs match `rustfilt` exactly, so the
unsupported residual list in `tests/unit/demangle_rust_test.cpp`
(`kUnsupportedResidual`) is empty; a pair the demangler reports as
`demangle.unsupported` fails that test until the name is recorded here and there
with the reason.

Forms outside the tested pairs stay refused rather than guessed, among them:
versioned v0 names (`_R0...`), `$` vendor suffixes, const arguments of float,
unit or never types or of non-basic types, and a legacy name whose final element
is not the 17-byte `h` plus 16-hex-digit hash form. A rejected name keeps its raw
spelling in the CLI and the desktop app.
