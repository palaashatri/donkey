#!/usr/bin/env python3
"""Deterministic synthetic Mach-O Objective-C fixtures for G25-T3.

No toolchain output is involved: there is no ``llvm-objdump`` (nor a clang
Mach-O Objective-C link) on the generating host, so these files are the
ground truth for ``objc_test.cpp`` by construction, in the style of
``tests/fixtures/dyld_cache/make_sample_dyld_cache.py``.  The layouts are
the public on-disk ones llvm-objdump's ``--objc-meta-data`` printer uses
(``MachODump.cpp``): ``class_t`` {isa, superclass, cache, vtable, data}
with ``data & ~7`` naming a ``class_ro_t`` in the file (the runtime's
``class_rw_t`` replacement exists only after realization, in memory),
``class_ro_t`` holding the name and base method list, the metaclass
reached through ``isa``, and method lists in the absolute
(three pointers) or relative (three per-field 32-bit offsets, the name
offset reaching a ``__objc_selrefs`` slot unless the direct flag is set)
form, and a ``category_t`` {name, cls, instanceMethods, classMethods,
protocols} (the public Objective-C runtime headers' field order,
``objc-runtime-new.h``) listed by pointer in a ``__objc_catlist`` section.
Nothing is vendored; the numbers below are this generator's own.

Layout (both flavours, 64-bit little-endian, MH_EXECUTE, no LC_SYMTAB --
a stripped image):

    BASE = 0x100000000
    0x000  mach_header_64 + LC_SEGMENT_64 __TEXT (4 sections)
                     + LC_SEGMENT_64 __DATA_CONST (5 sections)
                     + LC_MAIN (entry = first imp), all padded to 0x400
          (__TEXT segment, vmaddr BASE, fileoff 0):
    0x400  __text, 9 imp slots of 16 bytes:
             0x400 -[Foo bar:]   0x410 -[Foo name]   0x420 +[Foo make]
             0x430 -[Bar baz]    0x440 unused
             0x450 -[Foo(Extras) extraOne]  0x460 -[Foo(Extras) extraTwo]
             0x470 +[Foo(Extras) extraMake]
             0x480 -[Ghost(Orphan) ghostMethod]
           (__objc_methname / __objc_classname / __objc_methtype follow)
    0x1000 __DATA_CONST (vmaddr BASE+0x1000, fileoff 0x1000):
             __objc_const   6 class_ro_t (72 bytes each: Foo, FooMeta, Bar,
                            BarMeta, Ghost, GhostMeta) then the method
                            lists of Foo (instance, class), Bar and the two
                            categories, then the two category_t (40 each)
             __objc_data    Foo, FooMeta, Bar, BarMeta, Ghost, GhostMeta
                            class_t (40 each)
             __objc_classlist  pointers to Foo, Bar (Ghost deliberately
                               absent: the Orphan category on it is orphaned)
             __objc_catlist    pointers to the Foo(Extras) and Ghost(Orphan)
                               category_t
             __objc_selrefs    pointers to bar:, name, baz, make, alias,
                               selOnly, extraOne, extraTwo, extraMake,
                               ghostMethod (in __objc_methname)

x86_64 uses absolute method lists; arm64 uses relative ones.  Bar carries
an ``alias`` method whose imp is Foo's ``bar:`` imp (the first class in
class-list order wins the name).  On x86_64 the ``bar:`` imp begins with
``lea rax, [rip+selref(bar:)]`` so an xref to the selref slot exists.
``objc_chained_x86_64`` is the x86_64 image plus an
LC_DYLD_CHAINED_FIXUPS command (16 zero payload bytes appended).

``objc_msgsend_x86_64`` / ``objc_msgsend_arm64`` are the same images with
a larger ``__text``: after the imp slots a 16-byte stub at ``BASE+0x490``
and five hand-encoded send cases at ``BASE+0x4a0`` (the entry point), each
ending in ``ret`` and calling the stub directly:
  proven     load selref(name) into the selector register, call
  copy       load selref(bar:) into a scratch register, copy it into the
             selector register, call
  wrongreg   load selref(baz) into a non-selector register, call
  clobbered  load selref(make) into the selector register, zero that
             register, call
  nonselref  load the first classlist slot (a class pointer, not a
             selector) into the selector register, call
An LC_SYMTAB names one defined symbol ``_objc_msgSend`` at the stub:
Donkey has no Mach-O ``__stubs`` reader (G15), so a named stub is the only
way it can know a call goes to ``objc_msgSend`` today (an ELF PLT stub or a
PE import thunk would be named the same way).  The symbol is a synthetic
stand-in for that named stub, not a claim about real Mach-O stub symbols.

Regenerate with:  python tests/fixtures/objc/make_sample_objc.py
Writes the five fixtures here and copies/truncations under
tests/fuzz/corpus/objc/.
"""

import struct
from pathlib import Path

BASE = 0x100000000
TEXT_OFF = 0x400
STUB_REL = 0x90     # stub slot after the nine imp slots (__text-relative)
SENDER_REL = 0xa0   # send cases after the stub (__text-relative)
# Hand-encoded sender lengths (asserted when the bytes are built below).
SENDER_LEN_X86_64 = 70    # 13 + 16 + 13 + 15 + 13
SENDER_LEN_ARM64 = 88     # 16 + 20 + 16 + 20 + 16
DATA_OFF = 0x1000
IMP_BAR = BASE + TEXT_OFF + 0x00
IMP_NAME = BASE + TEXT_OFF + 0x10
IMP_MAKE = BASE + TEXT_OFF + 0x20
IMP_BAZ = BASE + TEXT_OFF + 0x30
IMP_EXTRA_ONE = BASE + TEXT_OFF + 0x50
IMP_EXTRA_TWO = BASE + TEXT_OFF + 0x60
IMP_EXTRA_MAKE = BASE + TEXT_OFF + 0x70
IMP_GHOST = BASE + TEXT_OFF + 0x80

SELECTORS = ["bar:", "name", "make", "baz", "alias", "selOnly",
             "extraOne", "extraTwo", "extraMake", "ghostMethod"]
TYPES = {
    "bar:": "v24@0:8@16",
    "name": "@16@0:8",
    "make": "@16@0:8",
    "baz": "v16@0:8",
    "alias": "v16@0:8",
    "extraOne": "v16@0:8",
    "extraTwo": "@16@0:8",
    "extraMake": "@16@0:8",
    "ghostMethod": "v16@0:8",
}
# (class, is_class_method, selector, types, imp)
METHODS = [
    ("Foo", False, "bar:", "v24@0:8@16", IMP_BAR),
    ("Foo", False, "name", "@16@0:8", IMP_NAME),
    ("Foo", True, "make", "@16@0:8", IMP_MAKE),
    ("Bar", False, "baz", "v16@0:8", IMP_BAZ),
    ("Bar", False, "alias", "v16@0:8", IMP_BAR),  # shared imp: Foo wins the name
]
# (category, is_class_method, selector, types, imp)
CAT_METHODS = [
    ("FooExtras", False, "extraOne", "v16@0:8", IMP_EXTRA_ONE),
    ("FooExtras", False, "extraTwo", "@16@0:8", IMP_EXTRA_TWO),
    ("FooExtras", True, "extraMake", "@16@0:8", IMP_EXTRA_MAKE),
    # Ghost is not in the class list, so this category is orphaned by the
    # reader's classlist-map rule and its method seeds nothing.
    ("GhostOrphan", False, "ghostMethod", "v16@0:8", IMP_GHOST),
]
SELREF_ORDER = ["bar:", "name", "baz", "make", "alias", "selOnly",
                "extraOne", "extraTwo", "extraMake", "ghostMethod"]


def align(value, boundary):
    return (value + boundary - 1) & ~(boundary - 1)


def cstr(blob, text):
    """Append text+NUL to blob; return its offset."""
    at = len(blob)
    blob += text.encode() + b"\0"
    return at


def build(arch, chained=False, msgsend=False):
    cputype = 0x01000007 if arch == "x86_64" else 0x0100000C
    relative = arch == "arm64"
    entry_size = 12 if relative else 24

    # --- __TEXT string sections -------------------------------------------
    methname = bytearray()
    sel_off = {s: cstr(methname, s) for s in SELECTORS}
    classname = bytearray()
    cls_off = {s: cstr(classname, s)
               for s in ("Foo", "Bar", "Ghost", "Extras", "Orphan")}
    # Type strings deduplicated by value (name/make share one encoding).
    methtype = bytearray()
    seen = {}
    for text in TYPES.values():
        if text not in seen:
            seen[text] = cstr(methtype, text)

    if msgsend:
        sender_len = SENDER_LEN_X86_64 if arch == "x86_64" else SENDER_LEN_ARM64
        text_size = align(SENDER_REL + sender_len, 8)
    else:
        text_size = STUB_REL
    methname_off = align(TEXT_OFF + text_size, 8)
    classname_off = align(methname_off + len(methname), 8)
    methtype_off = align(classname_off + len(classname), 8)
    text_end = methtype_off + len(methtype)
    # The msgsend fixtures carry one LC_SYMTAB symbol naming the stub (see the
    # module docstring); its bytes sit after the methtype strings.
    stub_va = BASE + TEXT_OFF + STUB_REL
    symtab_off = align(text_end, 8)
    sym_strings = b"\0_objc_msgSend\0"
    if msgsend:
        text_end = symtab_off + 16 + len(sym_strings)

    def text_va(off):
        return BASE + off

    sel_va = {s: text_va(methname_off + o) for s, o in sel_off.items()}
    cls_name_va = {s: text_va(classname_off + o) for s, o in cls_off.items()}
    type_va = {text: text_va(methtype_off + o) for text, o in seen.items()}
    type_by_selector = {s: type_va[t] for s, t in TYPES.items()}

    # --- __DATA_CONST layout ----------------------------------------------
    const_off = DATA_OFF
    ro_size = 72
    # class order in __objc_const / __objc_data: Foo, FooMeta, Bar, BarMeta,
    # Ghost, GhostMeta (Ghost is in neither the class list, by design).
    class_order = ("Foo", "FooMeta", "Bar", "BarMeta", "Ghost", "GhostMeta")
    ro_va = {name: BASE + const_off + i * ro_size
             for i, name in enumerate(class_order)}
    lists = {}  # (class, is_class) -> (va, count, entries)
    cursor = const_off + len(class_order) * ro_size

    def list_layout(key, entries):
        nonlocal cursor
        cursor = align(cursor, 8)
        va = BASE + cursor
        lists[key] = (va, entries)
        cursor += 8 + len(entries) * entry_size
        return va

    foo_inst = [m for m in METHODS if m[0] == "Foo" and not m[1]]
    foo_cls = [m for m in METHODS if m[0] == "Foo" and m[1]]
    bar_inst = [m for m in METHODS if m[0] == "Bar" and not m[1]]
    list_layout(("Foo", False), foo_inst)
    list_layout(("Foo", True), foo_cls)
    list_layout(("Bar", False), bar_inst)
    extras_inst = [m for m in CAT_METHODS if m[0] == "FooExtras" and not m[1]]
    extras_cls = [m for m in CAT_METHODS if m[0] == "FooExtras" and m[1]]
    ghost_inst = [m for m in CAT_METHODS if m[0] == "GhostOrphan" and not m[1]]
    list_layout(("FooExtras", False), extras_inst)
    list_layout(("FooExtras", True), extras_cls)
    list_layout(("GhostOrphan", False), ghost_inst)
    # category_t x2 {name, cls, instanceMethods, classMethods, protocols}:
    # Foo(Extras) and Ghost(Orphan), in that catlist order.
    cursor = align(cursor, 8)
    cat_va = {"Extras": BASE + cursor, "Orphan": BASE + cursor + 40}
    cursor += 2 * 40
    data_off = align(cursor, 8)
    class_va = {name: BASE + data_off + i * 40
                for i, name in enumerate(class_order)}
    classlist_off = align(data_off + len(class_order) * 40, 8)
    catlist_off = align(classlist_off + 2 * 8, 8)
    selrefs_off = align(catlist_off + 2 * 8, 8)
    selref_va = {s: BASE + selrefs_off + i * 8
                 for i, s in enumerate(SELREF_ORDER)}
    data_end = selrefs_off + len(SELREF_ORDER) * 8

    # --- load commands ------------------------------------------------------
    sections_text = [
        (b"__text", b"__TEXT", BASE + TEXT_OFF, text_size, TEXT_OFF, 4, 0x80000400),
        (b"__objc_methname", b"__TEXT", text_va(methname_off), len(methname),
         methname_off, 3, 0),
        (b"__objc_classname", b"__TEXT", text_va(classname_off), len(classname),
         classname_off, 3, 0),
        (b"__objc_methtype", b"__TEXT", text_va(methtype_off), len(methtype),
         methtype_off, 3, 0),
    ]
    sections_data = [
        (b"__objc_const", b"__DATA_CONST", BASE + const_off,
         data_off - const_off, const_off, 3, 0),
        (b"__objc_data", b"__DATA_CONST", BASE + data_off,
         classlist_off - data_off, data_off, 3, 0),
        (b"__objc_classlist", b"__DATA_CONST", BASE + classlist_off, 16,
         classlist_off, 3, 0),
        (b"__objc_catlist", b"__DATA_CONST", BASE + catlist_off, 16,
         catlist_off, 3, 0),
        (b"__objc_selrefs", b"__DATA_CONST", BASE + selrefs_off,
         len(SELREF_ORDER) * 8, selrefs_off, 3, 0),
    ]

    def segment(name, vmaddr, vmsize, fileoff, filesize, initprot, sections):
        out = struct.pack("<II16sQQQQIIII", 0x19, 72 + 80 * len(sections),
                          name.ljust(16, b"\0")[:16], vmaddr, vmsize, fileoff,
                          filesize, 7, initprot, len(sections), 0)
        for sect, seg, addr, size, off, align_log2, flags in sections:
            out += struct.pack(
                "<16s16sQQIIIIIIII", sect.ljust(16, b"\0")[:16],
                seg.ljust(16, b"\0")[:16], addr, size, off, align_log2, 0, 0,
                flags, 0, 0, 0)
        return out

    text_cmd = segment(b"__TEXT", BASE, text_end, 0, text_end, 5, sections_text)
    data_cmd = segment(b"__DATA_CONST", BASE + DATA_OFF, data_end - DATA_OFF,
                       DATA_OFF, data_end - DATA_OFF, 1, sections_data)
    entry_off = TEXT_OFF + SENDER_REL if msgsend else TEXT_OFF
    main_cmd = struct.pack("<IIQQ", 0x80000028, 24, entry_off, 0)
    commands = [text_cmd, data_cmd, main_cmd]
    if msgsend:
        # LC_SYMTAB: one nlist64, _objc_msgSend (N_SECT|N_EXT, section 1) at the stub.
        commands.append(struct.pack("<IIIIII", 0x2, 24, symtab_off, 1,
                                    symtab_off + 16, len(sym_strings)))
    chained_payload_off = data_end
    if chained:
        commands.append(struct.pack("<IIII", 0x80000034, 16,
                                    chained_payload_off, 16))
    header = struct.pack("<IIIIIIII", 0xFEEDFACF, cputype, 3, 2, len(commands),
                         sum(len(c) for c in commands), 0x00200000, 0)
    assert len(header) + sum(len(c) for c in commands) <= TEXT_OFF

    blob_out = bytearray()
    blob_out += header + b"".join(commands)
    blob_out += b"\0" * (TEXT_OFF - len(blob_out))

    # --- __text -------------------------------------------------------------
    code = bytearray()
    if arch == "x86_64":
        disp = selref_va["bar:"] - (IMP_BAR + 7)
        slot0 = b"\x48\x8d\x05" + struct.pack("<i", disp) + b"\xc3" + b"\xcc" * 8
        assert len(slot0) == 16
        code += slot0
        code += (b"\xc3" + b"\xcc" * 15) * 8  # the other eight imp slots
    else:
        code += struct.pack("<I", 0xD65F03C0) * 36  # ret x9 slots
    if msgsend:
        sender_va = BASE + TEXT_OFF + SENDER_REL
        classlist_va = BASE + classlist_off
        if arch == "x86_64":
            code += b"\xc3" + b"\xcc" * 15  # the stub: ret, padded
            sender = bytearray()

            def at():
                return sender_va + len(sender)

            def mov_load(modrm, target_va):
                sender.extend(b"\x48\x8b" + bytes([modrm]) +
                              struct.pack("<i", target_va - (at() + 7)))

            def call_stub():
                sender.extend(b"\xe8" + struct.pack("<i", stub_va - (at() + 5)))

            # proven: mov rsi, [rip+selref(name)]; call stub; ret
            mov_load(0x35, selref_va["name"])
            call_stub()
            sender += b"\xc3"
            # copy: mov rax, [rip+selref(bar:)]; mov rsi, rax; call stub; ret
            mov_load(0x05, selref_va["bar:"])
            sender += b"\x48\x89\xc6"
            call_stub()
            sender += b"\xc3"
            # wrongreg: mov rdx, [rip+selref(baz)]; call stub; ret
            mov_load(0x15, selref_va["baz"])
            call_stub()
            sender += b"\xc3"
            # clobbered: mov rsi, [rip+selref(make)]; xor esi, esi; call stub; ret
            mov_load(0x35, selref_va["make"])
            sender += b"\x31\xf6"
            call_stub()
            sender += b"\xc3"
            # nonselref: mov rsi, [rip+classlist]; call stub; ret
            mov_load(0x35, classlist_va)
            call_stub()
            sender += b"\xc3"
            assert len(sender) == SENDER_LEN_X86_64, len(sender)
        else:
            code += struct.pack("<I", 0xD65F03C0) * 4  # the stub: ret
            sender = bytearray()

            def emit(word):
                sender.extend(struct.pack("<I", word))

            def adrp(rd, target_va):
                imm21 = ((target_va & ~0xFFF) - (at() & ~0xFFF)) >> 12 & 0x1FFFFF
                emit(0x90000000 | ((imm21 & 0x3) << 29) | (((imm21 >> 2) & 0x7FFFF) << 5) | rd)

            def ldr_from(rd, target_va):
                # rd currently holds the page of target_va (the adrp just emitted).
                emit(0xF9400000 | (((target_va & 0xFFF) // 8) << 10) | (rd << 5) | rd)

            def at():
                return sender_va + len(sender)

            def call_stub():
                emit(0x94000000 | (((stub_va - at()) // 4) & 0x3FFFFFF))

            # proven: adrp x1, selref(name); ldr x1, [x1, #off]; bl stub; ret
            adrp(1, selref_va["name"])
            ldr_from(1, selref_va["name"])
            call_stub()
            emit(0xD65F03C0)
            # copy: adrp x0, selref(bar:); ldr x0, [x0, #off]; mov x1, x0; bl stub; ret
            adrp(0, selref_va["bar:"])
            ldr_from(0, selref_va["bar:"])
            emit(0xAA0003E1)  # mov x1, x0
            call_stub()
            emit(0xD65F03C0)
            # wrongreg: adrp x2, selref(baz); ldr x2, [x2, #off]; bl stub; ret
            adrp(2, selref_va["baz"])
            ldr_from(2, selref_va["baz"])
            call_stub()
            emit(0xD65F03C0)
            # clobbered: adrp x1, selref(make); ldr x1, [x1, #off]; mov x1, #0;
            #            bl stub; ret
            adrp(1, selref_va["make"])
            ldr_from(1, selref_va["make"])
            emit(0xD2800001)  # movz x1, #0
            call_stub()
            emit(0xD65F03C0)
            # nonselref: adrp x1, classlist; ldr x1, [x1, #off]; bl stub; ret
            adrp(1, classlist_va)
            ldr_from(1, classlist_va)
            call_stub()
            emit(0xD65F03C0)
            assert len(sender) == SENDER_LEN_ARM64, len(sender)
        code += sender
        # The x86_64 sender length is not 8-aligned; pad to text_size with traps.
        while len(code) < text_size:
            code += b"\xcc" if arch == "x86_64" else struct.pack("<I", 0xD65F03C0)
    assert len(code) == text_size
    blob_out += code
    assert len(blob_out) == methname_off
    blob_out += methname
    blob_out += b"\0" * (classname_off - len(blob_out))
    blob_out += classname
    blob_out += b"\0" * (methtype_off - len(blob_out))
    blob_out += methtype
    if msgsend:
        blob_out += b"\0" * (symtab_off - len(blob_out))
        assert len(blob_out) == symtab_off
        # nlist64: strx 1, N_SECT|N_EXT (0x0f), section 1 (__text), desc 0, value stub.
        blob_out += struct.pack("<IBBHQ", 1, 0x0F, 1, 0, stub_va)
        blob_out += sym_strings
        assert len(blob_out) == text_end, (len(blob_out), text_end)
    blob_out += b"\0" * (DATA_OFF - len(blob_out))

    # --- __objc_const: class_ro_t x6 ---------------------------------------
    ro_flags = {"Foo": 0x2, "FooMeta": 0x3, "Bar": 0x0, "BarMeta": 0x1,
                "Ghost": 0x2, "GhostMeta": 0x3}
    ro_methods = {
        "Foo": lists[("Foo", False)][0],
        "FooMeta": lists[("Foo", True)][0],
        "Bar": lists[("Bar", False)][0],
        "BarMeta": 0,
        "Ghost": 0,
        "GhostMeta": 0,
    }
    ro_name = {"Foo": "Foo", "FooMeta": "Foo", "Bar": "Bar", "BarMeta": "Bar",
               "Ghost": "Ghost", "GhostMeta": "Ghost"}
    for name in class_order:
        is_meta = name.endswith("Meta")
        blob_out += struct.pack(
            "<IIII", ro_flags[name], 40 if is_meta else 16,
            40 if is_meta else 16, 0)
        # ivarLayout, name, baseMethods, baseProtocols, ivars,
        # weakIvarLayout, baseProperties: seven pointers after the header.
        blob_out += struct.pack(
            "<QQQQQQQ", 0, cls_name_va[ro_name[name]], ro_methods[name], 0, 0,
            0, 0)
    assert len(blob_out) == const_off + len(class_order) * ro_size, len(blob_out)

    # --- method lists --------------------------------------------------------
    for key in (("Foo", False), ("Foo", True), ("Bar", False),
                ("FooExtras", False), ("FooExtras", True), ("GhostOrphan", False)):
        va, entries = lists[key]
        at = va - BASE
        assert len(blob_out) <= at
        blob_out += b"\0" * (at - len(blob_out))
        if relative:
            blob_out += struct.pack("<II", 0x80000000 | 12, len(entries))
        else:
            blob_out += struct.pack("<II", 24, len(entries))
        for _, _, selector, types, imp in entries:
            entry_va = BASE + len(blob_out)
            if relative:
                name_off = selref_va[selector] - entry_va
                types_off = type_by_selector[selector] - (entry_va + 4)
                imp_off = imp - (entry_va + 8)
                blob_out += struct.pack("<iii", name_off, types_off, imp_off)
            else:
                blob_out += struct.pack("<QQQ", sel_va[selector],
                                        type_by_selector[selector], imp)

    # --- category_t x2 ---------------------------------------------------------
    # {name, cls, instanceMethods, classMethods, protocols}; protocols is 0
    # (the reader does not walk protocol lists, as it does not walk a class's).
    blob_out += b"\0" * (cat_va["Extras"] - BASE - len(blob_out))
    assert len(blob_out) == cat_va["Extras"] - BASE
    blob_out += struct.pack("<QQQQQ", cls_name_va["Extras"], class_va["Foo"],
                            lists[("FooExtras", False)][0],
                            lists[("FooExtras", True)][0], 0)
    blob_out += struct.pack("<QQQQQ", cls_name_va["Orphan"], class_va["Ghost"],
                            lists[("GhostOrphan", False)][0], 0, 0)
    assert len(blob_out) == cat_va["Orphan"] - BASE + 40

    # --- __objc_data: class_t x6 --------------------------------------------
    blob_out += b"\0" * (data_off - len(blob_out))
    isa = {"Foo": class_va["FooMeta"], "FooMeta": 0,
           "Bar": class_va["BarMeta"], "BarMeta": 0,
           "Ghost": class_va["GhostMeta"], "GhostMeta": 0}
    superclass = {"Foo": 0, "FooMeta": 0, "Bar": class_va["Foo"],
                  "BarMeta": class_va["FooMeta"], "Ghost": 0, "GhostMeta": 0}
    ro_of = {"Foo": "Foo", "FooMeta": "FooMeta", "Bar": "Bar",
             "BarMeta": "BarMeta", "Ghost": "Ghost", "GhostMeta": "GhostMeta"}
    for name in class_order:
        blob_out += struct.pack("<QQQQQ", isa[name], superclass[name], 0, 0,
                                ro_va[ro_of[name]])

    # --- classlist + catlist + selrefs -----------------------------------------
    blob_out += b"\0" * (classlist_off - len(blob_out))
    blob_out += struct.pack("<QQ", class_va["Foo"], class_va["Bar"])
    blob_out += b"\0" * (catlist_off - len(blob_out))
    blob_out += struct.pack("<QQ", cat_va["Extras"], cat_va["Orphan"])
    blob_out += b"\0" * (selrefs_off - len(blob_out))
    for selector in SELREF_ORDER:
        blob_out += struct.pack("<Q", sel_va[selector])
    assert len(blob_out) == data_end, (len(blob_out), data_end)
    if chained:
        blob_out += b"\0" * 16
    return bytes(blob_out)


def main():
    here = Path(__file__).resolve().parent
    corpus = here.parents[1] / "fuzz" / "corpus" / "objc"
    corpus.mkdir(parents=True, exist_ok=True)
    x86 = build("x86_64")
    arm = build("arm64")
    chained = build("x86_64", chained=True)
    send_x86 = build("x86_64", msgsend=True)
    send_arm = build("arm64", msgsend=True)
    for name, data in (("objc_x86_64", x86), ("objc_arm64", arm),
                       ("objc_chained_x86_64", chained),
                       ("objc_msgsend_x86_64", send_x86),
                       ("objc_msgsend_arm64", send_arm)):
        (here / name).write_bytes(data)
        (corpus / name).write_bytes(data)
    (corpus / "objc_x86_64.truncated").write_bytes(x86[:0x900])
    print(f"x86_64 {len(x86)} bytes, arm64 {len(arm)} bytes, "
          f"chained {len(chained)} bytes, msgsend x86_64 {len(send_x86)} bytes, "
          f"msgsend arm64 {len(send_arm)} bytes")


if __name__ == "__main__":
    main()
