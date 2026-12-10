# Provenance: Objective-C metadata fixtures (G25-T3, plus the objc_msgSend and category follow-ups)

Every binary in this directory is **synthetic and hand-built by
`make_sample_objc.py`**, a generator written for this repository (Python 3.13.17 on the
generating host, Windows x64, 2026-12-11). **No `llvm-objdump --objc-meta-data` run was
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
  masked by `0x0000fffc`;
- `category_t` {name, cls, instanceMethods, classMethods, protocols} (40 bytes for the
  first five pointers of the LP64 public runtime header `objc-runtime-new.h`), one
  pointer per entry in `__objc_catlist`, with `cls` naming a `class_t` the class list
  is expected to list.

## Files

Regenerate with:

```
python tests/fixtures/objc/make_sample_objc.py
```

| File | Bytes | SHA-256 | Contents |
|---|---|---|---|
| `objc_x86_64` | 5,224 | `373c07d8dfa9dad74f2dccbde7d497b7a55a60cad6a5bf0b99cf5e0cdf80e4af` | x86_64 MH_EXECUTE, absolute method lists, `LC_MAIN` to the first imp, no `LC_SYMTAB` (stripped shape) |
| `objc_arm64` | 5,128 | `94003d396c83c3870f7248c9ddee60146dd33cfd4bdc13fbc9b934973c8cb5e6` | arm64 MH_EXECUTE, relative method lists, otherwise identical tables |
| `objc_chained_x86_64` | 5,240 | `af3f17f6e1c9297943b315da0738b1e9b73b802d9e34e37e7c0313ddc9061f5a` | the x86_64 image plus `LC_DYLD_CHAINED_FIXUPS` (16 zero payload bytes) |
| `objc_msgsend_x86_64` | 5,224 | `a716caaf59bdd6dc60712745e0cd31dd474963648dd0058e8384536d6c48e4c5` | the x86_64 image with a larger `__text` (stub + send cases, the entry point) and one `LC_SYMTAB` symbol naming the stub (follow-up, below) |
| `objc_msgsend_arm64` | 5,128 | `d495fc745a648eadc5c526062a2098ad7c9d49f277bae5796f5ac0b42c1e1fb8` | the arm64 image, likewise |

Copies of all five, plus `objc_x86_64.truncated` (the first 0x900 bytes of the x86_64
image), are written to `tests/fuzz/corpus/objc/` as `fuzz_objc` seeds.

Layout (both flavours; `BASE = 0x100000000`): `__TEXT` holds `__text` (nine imp slots
at `BASE+0x400` `bar:`, `+0x410` `name`, `+0x420` `make`, `+0x430` `baz`, `+0x440`
unused, `+0x450` `extraOne`, `+0x460` `extraTwo`, `+0x470` `extraMake`, `+0x480`
`ghostMethod`), then `__objc_methname`, `__objc_classname` and `__objc_methtype`;
`__DATA_CONST` at `BASE+0x1000` holds `__objc_const` (six `class_ro_t`, then Foo's
instance list, Foo's class list, Bar's instance list, the `Foo(Extras)` instance and
class lists and the `Ghost(Orphan)` instance list, then the two `category_t`),
`__objc_data` (Foo, FooMeta, Bar, BarMeta, Ghost, GhostMeta `class_t`),
`__objc_classlist` (Foo, Bar; Ghost is deliberately absent),
`__objc_catlist` (`Foo(Extras)`, `Ghost(Orphan)`) and `__objc_selrefs` (`bar:`, `name`,
`baz`, `make`, `alias`, `selOnly`, `extraOne`, `extraTwo`, `extraMake`, `ghostMethod` --
`selOnly` used by no method). Bar's `alias` method shares Foo's `bar:` imp, so the first
class in class-list order names it. On x86_64 the `bar:` imp starts with
`lea rax, [rip+selref(bar:)]`, so a data xref to that slot exists.

Expected reading (asserted by `Objc.*` and `Analysis.Objc*`): classes Foo and Bar; Foo
methods `bar:` (`v24@0:8@16`, instance), `name` (`@16@0:8`, instance), `make`
(`@16@0:8`, class); Bar methods `baz` (`v16@0:8`) and `alias` (`v16@0:8`, imp of
`bar:`); one category, `Foo(Extras)`, with `extraOne` (`v16@0:8`, instance), `extraTwo`
(`@16@0:8`, instance) and `extraMake` (`@16@0:8`, class); ten selector refs as above;
the `Ghost(Orphan)` category skipped and counted in `malformed` because Ghost is not in
`__objc_classlist` (its `ghostMethod` imp is never seeded, and the analysis is Partial
with `analysis.objc_incomplete`); the chained image refused whole with
`objc.chained_fixups`.

## The msgsend fixtures (G25-T3 follow-up)

`objc_msgsend_x86_64` / `objc_msgsend_arm64` keep the tables above and extend `__text`:
nine imp slots, a 16-byte stub at `BASE+0x490` whose only instruction is `ret`, then five
hand-encoded send cases from `BASE+0x4a0` (the `LC_MAIN` entry), each ending in `ret` and
calling the stub directly. An `LC_SYMTAB` carries one defined symbol, `_objc_msgSend`
(N_SECT|N_EXT, section 1) at the stub address, so the stub is named the way an ELF PLT stub
or a PE import thunk would be; Donkey has no Mach-O `__stubs` reader (G15), and the symbol
is a synthetic stand-in for a named stub, not a claim about real Mach-O stub symbols.

| Case | x86_64 call at | arm64 call at | Load | Association |
|---|---|---|---|---|
| proven | `BASE+0x4a7` | `BASE+0x4a8` | selref(`name`) into the selector register | data xref call → that slot |
| copy | `BASE+0x4b7` | `BASE+0x4bc` | selref(`bar:`) into a scratch register, copied to the selector register | data xref call → that slot |
| wrongreg | `BASE+0x4c4` | `BASE+0x4cc` | selref(`baz`) into a non-selector register | none |
| clobbered | `BASE+0x4d3` | `BASE+0x4e0` | selref(`make`) into the selector register, then zeroed | none |
| nonselref | `BASE+0x4e0` | `BASE+0x4f0` | first `__objc_classlist` slot (a class pointer) into the selector register | none |

Expected reading (asserted by `Analysis.ObjcMsgSendCallsGetSelectorXrefs` and
`cli.xrefs_objc_msgsend_json`): exactly the proven and copy calls carry a data xref to
their selref slot (whose `to_name` is the selector); every case carries its call xref to
the stub, so a missing selector xref is the association refusing, not a missing call. The
receiver register is never set up in these cases: no method `imp` is associated.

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
- A category whose `cls` is not a class in `__objc_classlist` is skipped and counted
  (an orphan); its methods are never attached to a guessed class.
- Protocols, properties, ivars and `__objc_nlclslist` are not walked (a category's
  protocol pointer is not read, like a class's).
- A selector is resolved at selref slots; associating it with a message send is done only
  for a direct call (or tail jump) to a stub Donkey can name `objc_msgSend` whose selector
  register provably holds the slot's contents in the same block (64-bit load or register
  copy, no intervening clobber, call, or aliasing store). Not done, and never guessed:
  the `objc_msgSendSuper` family (the G25-T0 plan names only `objc_msgSend`), indirect
  calls through GOT/lazy-pointer slots, loads spilled through the stack or made in
  another block, `lea` of a slot, 32-bit loads, and any receiver-to-method `imp`
  association (no class-reference slots are read). On a stripped Mach-O image the
  `__stubs` entries are unnamed (no `__stubs` reader, G15), so no association is made
  there either; the fixtures' LC_SYMTAB symbol stands in for a named stub.
- Authenticated (PAC) pointer bits are not cleared to make a chase succeed: such a class
  is malformed and skipped.
- No 32-bit fixture exists; the 32-bit offsets the reader uses are from the same public
  layouts and are unexercised by a fixture.
