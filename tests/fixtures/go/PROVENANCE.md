# Go pclntab fixtures (G25-T1)

`main.go` is written for this repository: a `main` package with `leaf`, `helper` (reached
only through the function value `f`, so only the pclntab names it), `add` (each marked
`//go:noinline`) and `main`. The binaries are built from it twice per target, unstripped
and stripped, on a Windows host with Go 1.23.0 (`go version go1.23.0 windows/amd64`),
cross-compiling (`CGO_ENABLED=0`):

    GOOS=linux  GOARCH=amd64 go build -o go-linux-amd64-full .
    GOOS=linux  GOARCH=amd64 go build -ldflags="-s -w" -o go-linux-amd64-stripped .
    GOOS=darwin GOARCH=arm64 go build -o go-darwin-arm64-full .
    GOOS=darwin GOARCH=arm64 go build -ldflags="-s -w" -o go-darwin-arm64-stripped .

The stripped builds are committed. The unstripped builds are not: their oracle output is
checked in instead, as `nm-linux-amd64.txt` and `nm-darwin-arm64.txt` — the text (`T`/`t`)
lines of `go tool nm` on each unstripped build, normalised to `<hex address> T <name>`.
CI installs no Go toolchain, so no test calls one; the regeneration commands above plus
`go tool nm` reproduce the lists.

Observed section names (the G25-T0 plan sketched `__TEXT,__gopclntab` for Mach-O; the
Go 1.23 linker actually writes):

| File | Table section | Build-info section |
|---|---|---|
| `go-linux-amd64-stripped` | `.gopclntab` at 0x496d00, 346776 bytes | `.go.buildinfo` |
| `go-darwin-arm64-stripped` | `__DATA_CONST,__gopclntab` at 0x10009a500, 334344 bytes | `__DATA,__go_buildinfo` |

The reader therefore matches the Mach-O section component after the comma. Build
information is parsed by the G25-T1 follow-up reader (`read_gobuildinfo_of_image`,
`GoBuildInfo.*` tests) from exactly these named sections, at offset 0; the blob is
never searched for in the file. Both fixture sections are 272 bytes and hold the
inline (Go 1.18+) form: Go version `go1.23.0`, main-package path and main module
`donkeyfixture` at version `(devel)` with an empty sum, and seven build settings
(`-buildmode=exe`, `-compiler=gc`, `-ldflags="-s -w"`, `CGO_ENABLED=0`, `GOARCH`,
`GOOS`, and `GOAMD64=v1` on linux/amd64 or `GOARM64=v8.0` on darwin/arm64).
`donkey-cli info` reports them as its `go_buildinfo` field.

SHA-256 (committed stripped builds):

- `go-linux-amd64-stripped` `e77c67d563c39d09eb55a5a70518585ea31e552b7ebe962f0f8b8bd60daf9bf9`
- `go-darwin-arm64-stripped` `0bc10d6190909b4820de21c452fbd361ce7f3a2c3c9f891de67297b3ba9e3021`

Unstripped builds at the time of recording (not committed): linux
`52749e6926461fe9a2e7a2b9005d690e15964414483186ecbb404d8f7558f663`, darwin
`41defb6be1e61b50b48c0b91f3ab4d9d0dab221902bfdf7b15f83f82f2ad8b3a`.

Measured against the oracle (`GoPcLnTab.ReadsTheStripped*FixtureAgainstTheUnstrippedBuild`):

- linux/amd64: the table names 1272 functions. The nm list has 1274 text symbols; the two
  the table does not name as functions are `runtime.text` (aliasing the first entry's
  address) and `runtime.etext` (the end marker). Every table address is an nm text address.
- darwin/arm64: the table names 1301 functions; the nm list has 1303 text symbols, the
  same two exceptions.

Names agree except the spellings `nm` adds: a leading underscore on Mach-O, a `.abi0`
suffix on assembly wrappers (the pclntab name has none), and `runtime.text`. One function
per binary, `type:.eq.runtime.untracedG` + U+00B7 + `4`, contains a non-ASCII byte in its
pclntab name; the reader's printable-ASCII rule keeps its start unnamed and counts it
malformed, so analyzing either fixture is Partial with
`analysis.gopclntab_incomplete` (1 malformed entry) while every start is still seeded.

Fuzz seeds `tests/fuzz/corpus/gopclntab/go-linux-amd64.pclntab` and
`go-darwin-arm64.pclntab` are the two tables above extracted byte-for-byte.
`tests/fuzz/corpus/gobuildinfo/go-linux-amd64.buildinfo` and
`go-darwin-arm64.buildinfo` are the two build-info sections above extracted
byte-for-byte (272 bytes each, at file offset 0xec000 in both binaries);
SHA-256 `e89b24d5123d328d96a53b97037d627657342923af2d45f4f08d5191a8bb6800` (linux)
and `f206688ab7015de80aa104c6b89df6e5f680e503d15b1930d1756d81ed5d264b` (darwin).
