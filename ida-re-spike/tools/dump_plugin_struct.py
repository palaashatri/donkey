import struct
import sys

import pefile

path = sys.argv[1]
pe = pefile.PE(path)
base = pe.OPTIONAL_HEADER.ImageBase
exp = pe.DIRECTORY_ENTRY_EXPORT.symbols
sym = next(s for s in exp if s.name == b"PLUGIN")
va = base + sym.address
print(f"PLUGIN export VA: {hex(va)}")


def va_to_off(v):
    rva = v - base
    for s in pe.sections:
        if s.VirtualAddress <= rva < s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData):
            return s.get_PointerToRawData_adj() + (rva - s.VirtualAddress)
    return None


data = pe.get_memory_mapped_image()
struct_bytes = data[sym.address : sym.address + 0x60]
qwords = struct.unpack("<12Q", struct_bytes)
print("first 12 qwords:")
for i, q in enumerate(qwords):
    note = ""
    off = va_to_off(q) if base < q < base + 0x1000000 else None
    if off:
        raw = pe.__data__[off : off + 80]
        z = raw.split(b"\x00")[0]
        printable = all(32 <= c < 127 for c in z) and len(z) > 1
        if printable:
            note = "-> string: " + z.decode(errors="replace")
    print(f"  [{i:2d}] {hex(q):>20} {note}")
