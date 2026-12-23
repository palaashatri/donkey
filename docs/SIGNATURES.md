# Library function signatures (G09)

Status: **G09-T1 partial, G09-T2 partial, G09-T3 partial.** The format, the reader and writer, the
matcher (`include/donkey/analysis/signatures.h`, `src/analysis/signatures.cpp`), and the CLI matcher
(`donkey-cli sig match`) are implemented and tested. The generator (G09-T2,
`include/donkey/analysis/signature_gen.h`, `src/analysis/signature_gen.cpp`, `donkey-cli sig make`)
makes a set from ELF relocatable objects and shared objects (x86-64 and AArch64), PE COFF objects
(x86-64), and static archives of them, PE import libraries included. One set is shipped: musl 1.2.4
(`signatures/musl-1.2.4.json`, MIT), identified in a static program by
`Signatures.IdentifyMuslFunctionsInAStaticBinary` and `cli.sig_match_musl_json`; see "Shipped set:
musl 1.2.4". Not yet: Mach-O objects, 32-bit objects, COFF for machines other than x86-64,
signatures for import stubs, passing project user names to `donkey-cli sig match`, desktop UI
integration, the other libraries of the plan (compiler-rt, libc++, MinGW CRT, FreeBSD libc), and the
owner's decision on the naming bar (see below). Nothing is named from signatures unless a user loads
a set.

## The format: `donkey.signatures.v1`

A signature set is a JSON object (RFC 8259, read with the strict reader that the RPC front end uses):

```json
{
  "format": "donkey.signatures.v1",
  "library": "testlib",
  "version": "1.0",
  "license": "MIT",
  "architecture": "x86_64",
  "signatures": [
    {"name": "plain", "length": 40, "prefix": "<64 hex digits>", "wildcards": [], "crc32": 3405691582},
    {"name": "relocated", "length": 48, "prefix": "<64 hex digits>", "wildcards": [[20, 4], [36, 4]], "crc32": 305419896}
  ]
}
```

- `format` must be exactly `donkey.signatures.v1`; any other value is refused with `sig.format`.
- `library`, `version`, `license` and `architecture` are required and not empty. `architecture` is the
  name `architecture_name()` gives (for example `x86_64`); a set for another architecture is refused
  with `sig.architecture`.
- Each signature has a `name` (1 to 4096 bytes), a `length` (the function's size in bytes, 1 to
  16 MiB), a `prefix`, the `wildcards` and a `crc32`.
- `prefix` is the first `min(32, length)` bytes of the function, as hex. Its length must be exactly
  that many bytes.
- `wildcards` is a list of `[offset, length]` pairs: the bytes a build may change (a relocated
  address, for example). They are sorted, non-overlapping, non-empty and inside the function.
- `crc32` is the IEEE CRC-32 (the zlib one) of the bytes after the prefix, with every wildcard byte
  replaced by zero.

Anything else is refused with a diagnostic that names the field (`sig.field` or `sig.value`); nothing is
returned partially. The writer produces the canonical form (fixed key order, one signature per line),
and reading that back gives the same set.

## How a function matches

A function (its start address and the address just past its last byte, from the analysis) matches a
signature when all of these hold:

1. Its length equals the signature's `length`.
2. Every prefix byte that is not a wildcard equals the signature's prefix byte.
3. The CRC-32 of its bytes after the prefix, with the wildcard bytes zeroed, equals `crc32`.

A match requires every masked byte and the CRC; a change to any other byte of the function is a
different function.

### Names and provenance

- **One name:** every matching signature names the same function. The match names it, with the
  provenance `signature <library> <version>`.
- **Ambiguous:** two or more matching signatures name different functions. The match names nothing,
  is marked `ambiguous`, and lists how many signatures matched. Ambiguity is never resolved by guessing.
- **User names are never replaced.** The caller passes the addresses the user has named, and those
  functions are skipped entirely. A name the user gave always wins over a name from a signature.
- **Unreadable functions are skipped**: a function whose bytes are outside the file, or whose length is
  zero, is not matched and is not reported.
- A function with no matching signature gets no entry at all.

## Matching from the CLI (G09-T1)

    donkey-cli sig match <binary> <sigfile> [--json] [--help]

Reads `<sigfile>` (regular file, capped at 16 MiB matching `JsonLimits::max_bytes`) with
`parse_signature_set`, loads `<binary>` (the common load flags such as `--raw`, `--isolate` and
`--dyld-image` are accepted), refuses an architecture mismatch before running analysis, and runs
`identify_at_starts` over every analyzed function start plus every 16-byte boundary inside
executable sections that have file bytes (overflow-safe bounds, capped at 1,000,000 candidate
starts). `donkey-cli sig --help` and `donkey-cli sig match --help` print usage and exit 0.

- **Text output:** one summary line (`matched <lib> <version> (<license>, <arch>) against <binary>:
  <named> named, <ambiguous> ambiguous, <unmatched> unmatched (<functions> analyzed functions,
  <matched_functions> matched; <candidate_starts> candidate starts)`), then one line per match
  sorted by address, plus a note when the image or its analysis is partial.
- **JSON output (`--json`):** versioned envelope (`schema_version`, `tool`, `tool_version`),
  `binary` (`path`, `sha256`, `format`, `architecture`, `bits`), `signatures` (`path`, `format`,
  `library`, `version`, `license`, `architecture`, `count`), `mode` (`"starts"`), `partial`,
  `summary` (`functions`, `candidate_starts`, `named`, `ambiguous`, `matched_functions`,
  `unmatched`, `matches`), and `matches` (each with `address`, `length`, `status` (`"named"` or
  `"ambiguous"`), `name`, `provenance`, `candidates`). Because candidate starts include 16-byte
  boundaries not in `analysis.functions`, `named + ambiguous == matches` while
  `matched_functions + unmatched == functions` (analyzed functions with and without a match).
- **Refusals:** invalid flags or wrong argument count exit 2. Missing, unreadable, non-regular or
  directory signature paths (`sig.read`), files larger than 16 MiB (`sig.file_too_large`), invalid
  or truncated JSON (`json.*`), bad format/fields/values (`sig.format`, `sig.field`, `sig.value`),
  architecture mismatches (`sig.architecture`), and exceeding the candidate-start cap (`sig.limit`)
  exit 1 with a diagnostic on stderr.
- **Not wired yet:** project user-named addresses (`--project` is not accepted; `user_named` is
  empty in the CLI) and desktop UI integration.

Tests: `cli.sig_match_musl_json`, `cli.sig_match_refuses_wrong_arch`, and
`cli.sig_match_refuses_bad_inputs` (`tests/cli/sig_match.cmake`).

## Generating a set (G09-T2)

    donkey-cli sig make <object|archive> --lib foo --version 1.2 --license MIT --out foo.sig.json [--json]

The input is one object file or a static archive (`ar`, PE import libraries included). The objects
read are:

- **ELF relocatable objects** (`.o`, `ET_REL`) and **ELF shared objects** (`.so`, `ET_DYN` with entry
  point 0), 64-bit little-endian, x86-64 or AArch64. A shared object is already laid out and linked;
  its dynamic relocations (`.rela.dyn`) carry virtual addresses, which are mapped back to their
  sections. A PIE or an ELF executable is refused (`sig.not_relocatable`).
- **PE COFF objects** (`.o`, `.obj`), x86-64 only. A PE image (`.exe`, `.dll`) is refused
  (`sig.not_relocatable`), and COFF for another machine (i386, ARM, ARM64) is `sig.machine`.
- **Static archives** of any of them, read member by member. A member that is not an object is skipped
  with a note, and so is an object whose architecture differs from the set's first.

The file is read as the compiler or linker wrote it. Nothing is laid out by the generator and nothing
is run.

- **Which functions:** the function symbols in executable sections that have an extent, global, weak
  and local (`static`) alike. An alias (two names for one body, in the same or in another member) gives
  two signatures with identical bytes, which the matcher reports as ambiguous and names nothing. Local
  functions are included because a static body that is byte-identical to a global one would otherwise
  be named after the global, which is a wrong name for the linked binary; with both in the set the two
  are ambiguous instead. This reversed the first design, which named only global functions (see
  Verification).
- **ELF sizes** are the symbol's `st_size`.
- **COFF sizes:** a COFF symbol has no size field. The generator takes, in order, the aux record's
  `TotalSize` (MSVC writes it), the distance to the next function symbol in the same section (MinGW
  objects), and the section's used length (a section symbol's aux record has it, else the section
  header's padded size). A MinGW `-ffunction-sections` object therefore gets exact lengths, while a
  function in a shared `.text` may include its padding.
- **Wildcards:** each relocation in a function's section that patches bytes inside the function makes a
  wildcard of the width its type patches (for example 4 bytes for `R_X86_64_PLT32`, `R_AARCH64_CALL26`
  or `IMAGE_REL_AMD64_REL32`, 8 for `R_X86_64_64`). Overlapping wildcards are merged. A
  shared object's dynamic relocations count too when they land in a function.
- **Skipped, with a note:** a function whose relocation has a type the generator does not know, whose
  relocation runs past its end, whose section is compressed or has no bytes in the file, or whose
  bytes lie outside the file. The skipped count and the notes say which, and at most 64 notes are kept.
- **Import stubs are reported, not signed:** an import library's members hold `jmp [rip + disp32]`
  stubs, whose only varying bytes are the IAT displacement (a wildcard) and padding. The bytes carry
  neither the library nor the function, so a signature could name the wrong import; each stub is
  counted and noted instead, and an import library alone gives an empty set.
- **Refused:** the whole file, with a code, when it is not an object or an archive (`sig.input`), is
  another file type (`sig.not_relocatable`), is not a supported architecture (`sig.machine`), or has a
  header or table that lies outside the file (`sig.truncated`). A member of an archive that cannot be
  read is skipped with a note instead, and the rest of the archive is still read.
- **Licence and provenance:** the library, version and licence are required, and they become the
  set's fields. The matcher reports them as the provenance of each match.

Tests: `SignatureGen.*` (twenty-six) and `cli.sig_make_*` (three) on fixture libraries, `sig/gen/`,
`sig/gen_coff/` and `sig/import/` (provenance in their `PROVENANCE.md`). They check the names, the
lengths against the object's own symbol sizes and section records, the wildcard offsets against
`readelf -r` and `objdump -r`, a match of the library's functions in a program that links it (with no
other name), the refusals, and a function with an unknown relocation type.
Mutations checked: ignoring the relocations fails three tests, including the linked-program match.
Dropping the local functions from the set (the first design) fails `Signatures.IdentifyMuslFunctionsInAStaticBinary`
with two wrong names (`0x401700` named `__libc_malloc_impl`, which is the body of the static
`__simple_malloc`, and `0x4051b0` named `__syscall_cp_c`, the body of the static `sccp`), and restoring the
local functions passes it again. `fuzz_sig_object` checks that every accepted set meets the format and
reads back to the same text.

## Two ways to match

- `identify_functions` takes each function's start and end from the caller (the analysis). A signature
  is compared only with a function of its own length.
- `identify_at_starts` takes candidate starts only. Each start is compared with every distinct signature
  length, and the longest length whose signatures match is reported, with that length in
  `SignatureMatch::length`. The extents are not needed, because each signature carries its length.
  The cost is at most starts x distinct lengths comparisons. A start that the user named is skipped.

## Shipped set: musl 1.2.4 (G09-T3)

`signatures/musl-1.2.4.json` is generated by `donkey-cli sig make` from the `libc.a` of the Ubuntu 24.04
`musl-dev` package (1.2.4-2), a MIT-licensed library. It has 2,096 signatures, 1,653 of them with
wildcards, and no skipped function. Its provenance and hashes are in `signatures/PROVENANCE.md`.

The test program is `tests/fixtures/sig/musl/sig_musl.c`, linked statically against musl and stripped.
`symbols.txt` lists the symbols of the unstripped build. The test finds the functions with the analysis,
gives every 16-byte boundary in an executable section as a candidate start, and compares the names with
the symbols. Measured on the fixture, with 67 known functions (the symbols the set has a signature for):

| Outcome | Functions |
|---|---|
| Named, and correct | 34 |
| Ambiguous (byte-identical alias of another library function; named nothing) | 28 |
| No signature matched | 5 |
| Named wrongly | 0 |

The ledger asks for at least 90 % of the known functions named. That is not reached, and it cannot be
reached by a rule that is sound here: under the ambiguity rule above, a function with a byte-identical
alias is never named, and 28 of the 67 have one (for example `strtol` and `strtoll`, whose signatures match
the same bytes). The owner decides whether a byte-identical alias may be named after one of its
names, or whether 90 % identified (named or flagged ambiguous, 62 of 67 here) is the bar. The test
asserts the properties that hold: no wrong name, at least 90 % identified, and at least half named.

Two of the five unmatched functions were checked byte by byte: `__init_libc` and `__init_ssp` match
their signature's prefix, and the bytes differ in the tail, outside the wildcards. That fits a linker
relaxation (for example GOTPCRELX, which rewrites `mov` to `lea`) that the generator does not mask.
The other three are not examined yet. A missed name is the safe direction, and the gap is in the
generator's wildcards, not in the matcher.

## Limits

- **The wildcards are what the generator must find.** Relocated bytes are the only bytes a build may
  change in a matching function. A function that differs in any other byte is not identified, which
  is the safe direction: a missed name is better than a wrong one. The generator (G09-T2) reads the
  relocations to find them.
- **A COFF length can include padding.** COFF symbols carry no size, so a function that is not the
  last of its section ends where the next symbol starts, padding included, and a MinGW object gets
  the section's used length from its aux record. A signature with padding still matches the same
  bytes in a linked program; it just fails on a build that lays the padding out differently.
- **Import stubs have no signature.** Their bytes are the same for every import of every library.
- **The start mode looks only at candidate starts** (the analysis's functions and each 16-byte boundary
  in an executable section). Code that starts at another offset is not searched; a byte-by-byte scan
  would cost one comparison per byte and is not done.
- **The CRC covers the whole tail.** A signature cannot match a function that is the same code with a
  different length or a different ending.
- **Only the names in the set are known.** A set from one library does not say what other code is
  there. Ambiguity between libraries is detected only when both sets are loaded.
- **Architectures** are matched by name; there is no check that the bytes decode as that architecture.

## Verification

- `Signatures.*` (thirteen unit tests): the CRC check value; a function matches its own signature with the
  provenance; wildcards leave relocated bytes out (in the prefix and in the tail) and nothing else;
  ambiguity names nothing; user-named functions are skipped; another architecture is refused; the
  canonical text round-trips; malformed sets are refused, each with its reason; bad inputs to the
  builder are refused; the start mode matches at its start with the signature's own length, skips
  user-named starts and reports the longest of several matching lengths; and the musl identification
  described above.
- Mutation checks: naming the first candidate when names differ fails the ambiguity test; not skipping
  user-named functions fails the user-name test; not zeroing the wildcard bytes in the tail fails the
  wildcard test. (The first form of the wildcard test put its only wildcard in the prefix, and the
  tail mutation survived it; the test now has a wildcard in the tail as well.)
- `fuzz_sig` (`fuzz/fuzz_sig.cpp`, corpus `tests/fuzz/corpus/sig`): 2,277,135 runs in 91 seconds under
  ASan and UBSan with no finding. An accepted set must write back to the same canonical text, and each
  signature's prefix, length and wildcards must agree.
