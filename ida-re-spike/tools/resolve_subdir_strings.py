import pefile

pe = pefile.PE(r"C:\Program Files\IDA Professional 9.3\ida.dll")
img = pe.get_memory_mapped_image()
base = pe.OPTIONAL_HEADER.ImageBase


def s(va):
    off = va - base
    z = img[off : off + 200].split(b"\x00")[0]
    return z.decode(errors="replace")


vas = {
    "subdir name match 1": 0x1019AE0E4,
    "subdir name match 2": 0x1019BB71C,
    "subdir name match 3": 0x1019AE35C,
    "subdir name match 4": 0x1019B39E8,
    "env var 1": 0x1019C7F88,
    "env var 2": 0x1019C7F90,
    "env var 3": 0x1019C7F98,
    "env var 4": 0x1019C7FA0,
}
for label, va in vas.items():
    print(f"{label}: {s(va)!r}")
