import pefile

pe = pefile.PE(r"C:\Program Files\IDA Professional 9.3\ida.dll")
img = pe.get_memory_mapped_image()
base = pe.OPTIONAL_HEADER.ImageBase
for pat in [b"$ id numbers\x00", b"$ IDA trusted_idbs\x00", b"$ original user\x00"]:
    off = img.find(pat)
    print(pat[:-1].decode(), "->", hex(base + off) if off != -1 else "not found")
