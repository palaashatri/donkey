import struct
import sys

import pefile

path = sys.argv[1]
table_va = int(sys.argv[2], 16)
rows = int(sys.argv[3]) if len(sys.argv) > 3 else 100
row_size = int(sys.argv[4], 16) if len(sys.argv) > 4 else 0x40

pe = pefile.PE(path)
base = pe.OPTIONAL_HEADER.ImageBase
raw_img = pe.get_memory_mapped_image()


def va_to_off(v):
    rva = v - base
    if rva < 0 or rva >= len(raw_img):
        return None
    return rva


def resolve(q):
    off = va_to_off(q)
    if off is None:
        return None
    z = raw_img[off : off + 200].split(b"\x00")[0]
    if len(z) > 1 and all(32 <= c < 127 for c in z):
        return z.decode(errors="replace")
    return None


for i in range(rows):
    start = table_va - base + i * row_size
    chunk = raw_img[start : start + row_size]
    if len(chunk) < row_size:
        break
    qs = struct.unpack(f"<{row_size // 8}Q", chunk)
    if all(q == 0 for q in qs):
        continue
    fields = []
    for q in qs:
        s = resolve(q)
        if s:
            fields.append(repr(s))
        else:
            fields.append(hex(q))
    print(f"[{i:3d}] " + " ".join(fields))
