# Provenance: Objective-C metadata fixtures (G25-T3)

Every binary in this directory is **synthetic and hand-built by
`make_sample_objc.py`**, a generator written for this repository (Python 3.13.17 on the
generating host, Windows x64, 2026-12-10). **No `llvm-objdump --objc-meta-data` run was
made**: `where llvm-objdump` and `Get-Command llvm-objdump` both report the command as not
found on that host, and no clang/ld64 Mach-O Objective-C toolchain was used either. The
fixtures therefore cannot be described as oracle-verified; they are the ground truth by
construction, in the style of `tests/fixtures/dyld_cache/`, and `tests/unit/objc_test.cpp`
mirrors the generator's tables. `sample.m` is the Objective-C source the layout stands
for; it was not compiled.

The layouts follow the public on-disk forms llvm-objdump's `--objc-meta-data` printer
uses (`llvm/tools/llvm-objdump/MachODump.cpp` on the main branch when checked):

- `class_t` {isa, superclass, cache, vtable, data} (40 bytes LP64), with
  `(data & ~7)` naming the `class_ro_t` in the file;
- `class_ro_t` (72 bytes LP64): flags, instanceStart, instanceSize, reserved,
  ivarLayout, name, baseMethods, then protocol/ivar/property pointers the reader does
  not walk;
- the metaclass reached through `isa`, holding the class methods;
- a method list header {entsizeAndFlags, count} with either absolute entries (three
  pointers: selector, types, imp) or relative entries (three 32-bit offsets, each from
  its own field's address; the selector offset reaches a `__objc_selrefs` slot unless
  flag `0x40000000` is set), selected by flag `0x80000000`; the entry size is the header
  masked by `0x0000fffc`.

## Files

Regenerate with:

```
python tests/fixtures/objc/make_sample_objc.py
```

| File | Bytes | SHA-256 | Contents |
|---|---|---|---|
| `objc_x86_64` | 4,752 | `0000394c05a624a9ea2e33f4a1392442ed94b509159bb1e5090f75341833bef5` | x86_64 MH_EXECUTE, absolute method lists, `LC_MAIN` to the first imp, no `LC_SYMTAB` (stripped shape) |
| `objc_arm64` | 4,696 | `6e2865c9099d5db991d441eca5fad1535ac4072d4a0bc183a2b0f3c7ed323001` | arm64 MH_EXECUTE, relative method lists, otherwise identical tables |
| `objc_chained_x86_64` | 4,768 | `4f6a059ef4ee65dd50f69df5c8e600ce5a125b51cda01cdfb348562d5ec3431f` | the x86_64 image plus `LC_DYLD_CHAINED_FIXUPS` (16 zero payload bytes) |

Copies of the three, plus `objc_x86_64.truncated` (the first 0x900 bytes of the x86_64
image), are written to `tests/fuzz/corpus/objc/` as `fuzz_objc` seeds.

Layout (both flavours; `BASE = 0x100000000`): `__TEXT` holds `__text` (imp slots at
`BASE+0x400` `bar:`, `+0x410` `name`, `+0x420` `make`, `+0x430` `baz`), then
`__objc_methname`, `__objc_classname` and `__objc_methtype`; `__DATA_CONST` at
`BASE+0x1000` holds `__objc_const` (four `class_ro_t`, then Foo's instance list, Foo's
class list and Bar's instance list), `__objc_data` (Foo, FooMeta, Bar, BarMeta
`class_t`), `__objc_classlist` (Foo, Bar) and `__objc_selrefs` (`bar:`, `name`, `baz`,
`make`, `alias`, `selOnly` — the last used by no method). Bar's `alias` method shares
Foo's `bar:` imp, so the first class in class-list order names it. On x86_64 the `bar:`
imp starts with `lea rax, [rip+selref(bar:)]`, so a data xref to that slot exists.

Expected reading (asserted by `Objc.*` and `Analysis.Objc*`): classes Foo and Bar; Foo
methods `bar:` (`v24@0:8@16`, instance), `name` (`@16@0:8`, instance), `make`
(`@16@0:8`, class); Bar methods `baz` (`v16@0:8`) and `alias` (`v16@0:8`, imp of
`bar:`); six selector refs as above; the chained image refused whole with
`objc.chained_fixups`.

## Verification recipe (not run here)

On a host with LLVM, re-derive the oracle listing and diff it against the tables above:

```
llvm-objdump --macho --objc-meta-data objc_x86_64
llvm-objdump --macho --objc-meta-data objc_arm64
```

and, separately, build `sample.m` with clang + ld64.lld for both architectures, strip
it, and check Donkey's functions against `llvm-objdump --macho --objc-meta-data` on the
real link. Any difference is a bug in `read_objc_of_image` or in this generator, and the
differing expectation must be corrected here and in `objc_test.cpp`. CI installs no
`llvm-objdump`, so no test calls it live; the fixtures are the evidence.

## Known limits (refused, never guessed)

- Images with `LC_DYLD_CHAINED_FIXUPS`: refused whole (`objc.chained_fixups`) whenever an
  Objective-C section is present; encoded pointers are never read as plain addresses.
  Modern arm64e images therefore read nothing today.
- `MH_OBJECT` images: refused whole (`objc.object_file`); their pointers need relocations.
- Categories, protocols, `__objc_nlclslist`, ivars and properties are not walked.
- A selector is resolved at selref slots only; associating it with the preceding
  `objc_msgSend` call (block-local dataflow) is a recorded follow-up, as the G25-T0 plan
  states. No association is guessed from proximity.
- Authenticated (PAC) pointer bits are not cleared to make a chase succeed: such a class
  is malformed and skipped.
- No 32-bit fixture exists; the 32-bit offsets the reader uses are from the same public
  layouts and are unexercised by a fixture.
