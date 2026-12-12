#!/usr/bin/env python3
"""Build `indirect_dispatch-x86_64`, the G21-T6-S5 CLI fixture: a tiny ELF64 with one
caller (the entry at 0x1000) that dispatches through a four-entry read-only table of
two function starts, so the analysis proves the whole target set and the lifter gives
the indirect call the agreement of their signatures.

Written for this repository, no C library, no linker: every byte is laid out here.
Usage: python make_indirect_dispatch.py [output]
The output is byte-identical on every run (no timestamps, no host data).
"""

import struct
import sys

BASE = 0x1000
CALLER = 0x1000
TARGET_A = 0x1040
TARGET_B = 0x1050
TABLE = 0x1080

# The caller: two paths of the first bounds check both load the table's address,
# then the second check bounds the index before `call [rax + rdi*8]`. The gaps are
# one-byte NOPs so a linear decode from one function lands exactly on the next start.
CODE = bytearray([0x90] * 0x100)
CODE[0x000:0x003] = bytes([0x83, 0xFF, 0x01])                    # cmp edi, 1
CODE[0x003:0x005] = bytes([0x77, 0x1B])                          # ja 0x1020
CODE[0x005:0x00C] = bytes([0x48, 0x8D, 0x05, 0x74, 0x00, 0x00, 0x00])  # lea rax, [rip+0x74]
CODE[0x00C:0x00F] = bytes([0x83, 0xFF, 0x03])                    # cmp edi, 3
CODE[0x00F:0x011] = bytes([0x77, 0x1F])                          # ja 0x1030
CODE[0x011:0x014] = bytes([0xFF, 0x14, 0xF8])                    # call [rax + rdi*8]
CODE[0x014:0x015] = bytes([0xC3])                                # ret
CODE[0x020:0x027] = bytes([0x48, 0x8D, 0x05, 0x59, 0x00, 0x00, 0x00])  # lea rax, [rip+0x59]
CODE[0x027:0x029] = bytes([0xEB, 0xE3])                          # jmp 0x100c
CODE[0x030:0x033] = bytes([0x31, 0xC0, 0xC3])                    # xor eax, eax; ret
CODE[0x040:0x043] = bytes([0x89, 0xF8, 0xC3])                    # mov eax, edi; ret
CODE[0x050:0x053] = bytes([0x89, 0xF8, 0xC3])                    # mov eax, edi; ret
for i, entry in enumerate([TARGET_A, TARGET_B, TARGET_A, TARGET_B]):
    CODE[0x080 + 8 * i:0x088 + 8 * i] = struct.pack("<Q", entry)


def build():
    ehsize = 64
    phentsize = 56
    shentsize = 64
    code_offset = 0x1000
    text_size = 0x1000

    # Sections: null, .text, .symtab, .strtab, .shstrtab.
    shstr = b"\x00.text\x00.symtab\x00.strtab\x00.shstrtab\x00"
    strtab = b"\x00target_a\x00target_b\x00caller\x00"
    symbols = [
        # name, info (bind, type), other, shndx, value, size
        (0, 0, 0, 0, 0, 0),                          # null
        (1, (0 << 4) | 2, 0, 1, TARGET_A, 3),        # target_a: local FUNC
        (10, (0 << 4) | 2, 0, 1, TARGET_B, 3),       # target_b: local FUNC
        (19, (1 << 4) | 2, 0, 1, CALLER, 0x15),      # caller: global FUNC (entry)
    ]
    symtab = b"".join(struct.pack("<IBBHQQ", *s) for s in symbols)
    symtab_offset = code_offset + text_size
    strtab_offset = symtab_offset + len(symtab)
    shstr_offset = strtab_offset + len(strtab)
    shoff = (shstr_offset + len(shstr) + 7) & ~7

    header = struct.pack(
        "<16sHHIQQQIHHHHHH",
        b"\x7fELF\x02\x01\x01" + b"\x00" * 9,
        2,          # ET_EXEC
        62,         # EM_X86_64
        1,
        CALLER,     # e_entry
        ehsize,     # e_phoff
        shoff,
        0,
        ehsize,
        phentsize,
        1,
        shentsize,
        5,
        4,          # e_shstrndx
    )
    program = struct.pack(
        "<IIQQQQQQ", 1, 5, code_offset, BASE, BASE, text_size, text_size, 0x1000
    )

    def section(name, kind, flags, addr, offset, size, link=0, info=0, align=1, entsize=0):
        return struct.pack("<IIQQQQIIQQ", name, kind, flags, addr, offset, size, link, info,
                           align, entsize)

    sections = b"".join([
        section(0, 0, 0, 0, 0, 0),
        section(1, 1, 0x6, BASE, code_offset, text_size, align=16),        # .text
        section(7, 2, 0, 0, symtab_offset, len(symtab), 3, 1, 8, 24),      # .symtab
        section(15, 3, 0, 0, strtab_offset, len(strtab), align=1),         # .strtab
        section(23, 3, 0, 0, shstr_offset, len(shstr), align=1),           # .shstrtab
    ])

    out = bytearray(header + program)
    out.extend(b"\x00" * (code_offset - len(out)))
    out.extend(CODE)
    out.extend(b"\x00" * (text_size - len(CODE)))
    out.extend(symtab)
    out.extend(strtab)
    out.extend(shstr)
    out.extend(b"\x00" * (shoff - len(out)))
    out.extend(sections)
    return bytes(out)


if __name__ == "__main__":
    path = sys.argv[1] if len(sys.argv) > 1 else "indirect_dispatch-x86_64"
    with open(path, "wb") as handle:
        handle.write(build())
