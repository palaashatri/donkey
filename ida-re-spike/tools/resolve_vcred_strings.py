import pefile

pe = pefile.PE(r"C:\Program Files\IDA Professional 9.3\ida.dll")
img = pe.get_memory_mapped_image()
base = pe.OPTIONAL_HEADER.ImageBase


def s(va):
    off = va - base
    z = img[off : off + 300].split(b"\x00")[0]
    return z.decode(errors="replace")


vas = {
    "0x1019c214c registry root": 0x1019C214C,
    "0x10199e280 key": 0x10199E280,
    "0x1019c2158 value": 0x1019C2158,
    "0x1019c23a0 key": 0x1019C23A0,
    "0x1019c23b0 value": 0x1019C23B0,
    "0x1019c23bc value": 0x1019C23BC,
    "0x1019c23f8 value": 0x1019C23F8,
    "0x1019c2178 env": 0x1019C2178,
    "0x1019c2188 sep": 0x1019C2188,
    "0x1019c2190 join": 0x1019C2190,
    "0x1019c21a0 env": 0x1019C21A0,
    "0x1019c21b0 env": 0x1019C21B0,
    "0x1019c21c0 env": 0x1019C21C0,
    "0x1019c21d0 env": 0x1019C21D0,
    "0x1019c21e0 env": 0x1019C21E0,
    "0x1019cda20 reg": 0x1019CDA20,
}
for label, va in vas.items():
    print(f"{label}: {s(va)!r}")
