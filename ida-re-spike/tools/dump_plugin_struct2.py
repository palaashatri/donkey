import struct
import sys

import pefile

path = sys.argv[1]
n = int(sys.argv[2]) if len(sys.argv) > 2 else 24
pe = pefile.PE(path)
base = pe.OPTIONAL_HEADER.ImageBase
sym = next(s for s in pe.DIRECTORY_ENTRY_EXPORT.symbols if s.name == b"PLUGIN")
va = base + sym.address
print(f"PLUGIN export VA: {hex(va)} (image base {hex(base)})")

text = next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".text")
t0, t1 = base + text.VirtualAddress, base + text.VirtualAddress + text.Misc_VirtualSize
r0, r1 = base + next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".rdata").VirtualAddress, base + next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".rdata").VirtualAddress + next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".rdata").Misc_VirtualSize


def va_to_off(v):
    rva = v - base
    for s in pe.sections:
        if s.VirtualAddress <= rva < s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData):
            return s.get_PointerToRawData_adj() + (rva - s.VirtualAddress)
    return None


data = pe.get_memory_mapped_image()
qwords = struct.unpack(f"<{n}Q", data[sym.address : sym.address + 8 * n])
for i, q in enumerate(qwords):
    note = ""
    if t0 <= q < t1:
        note = "CODE (in .text)"
    else:
        off = va_to_off(q) if base < q < base + 0x1000000 else None
        if off:
            raw = pe.__data__[off : off + 120]
            z = raw.split(b"\x00")[0]
            if all(32 <= c < 127 for c in z) and len(z) > 1:
                note = "-> string: " + z.decode(errors="replace")
            elif r0 is not None and q >= r0:
                note = "(data pointer)"
    print(f"  [{i:2d}] {hex(q):>20} {note}")
