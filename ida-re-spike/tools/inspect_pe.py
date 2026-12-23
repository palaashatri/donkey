import hashlib
import sys
from collections import defaultdict

import pefile

path = sys.argv[1]
data = open(path, "rb").read()
print("path:", path)
print("sha256:", hashlib.sha256(data).hexdigest())
print("size:", len(data))

pe = pefile.PE(data=data)
print("machine:", hex(pe.FILE_HEADER.Machine), pefile.MACHINE_TYPE.get(pe.FILE_HEADER.Machine))
print("timestamp:", hex(pe.FILE_HEADER.TimeDateStamp))
print("characteristics:", hex(pe.FILE_HEADER.Characteristics))
print("image_base:", hex(pe.OPTIONAL_HEADER.ImageBase))
print("entry_point (rva):", hex(pe.OPTIONAL_HEADER.AddressOfEntryPoint))
print("entry_point (va):", hex(pe.OPTIONAL_HEADER.ImageBase + pe.OPTIONAL_HEADER.AddressOfEntryPoint))
print("subsystem:", pe.OPTIONAL_HEADER.Subsystem, pefile.SUBSYSTEM_TYPE.get(pe.OPTIONAL_HEADER.Subsystem))
print("dll_characteristics:", hex(pe.OPTIONAL_HEADER.DllCharacteristics))

print("\n== sections ==")
for s in pe.sections:
    print(
        s.Name.rstrip(b"\x00").decode(),
        "va:", hex(pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress),
        "vsize:", hex(s.Misc_VirtualSize),
        "raw:", hex(s.SizeOfRawData),
        "entropy:", round(s.get_entropy(), 2),
        "exec:", bool(s.Characteristics & 0x20000000),
        "write:", bool(s.Characteristics & 0x80000000),
    )

print("\n== imports ==")
total = 0
if hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        names = []
        for imp in entry.imports:
            if imp.name:
                names.append(imp.name.decode(errors="replace"))
        total += len(entry.imports)
        print(f"{entry.dll.decode()} ({len(entry.imports)}):", ", ".join(names[:14]), "..." if len(names) > 14 else "")
print("total imported functions:", total)

print("\n== exports ==")
if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
    syms = pe.DIRECTORY_ENTRY_EXPORT.symbols
    print("count:", len(syms))
    for s in syms[:20]:
        print(" ", s.name.decode() if s.name else s.ordinal)
else:
    print("none")

print("\n== delay imports ==")
if hasattr(pe, "DIRECTORY_ENTRY_DELAY_IMPORT"):
    for entry in pe.DIRECTORY_ENTRY_DELAY_IMPORT:
        print(f"{entry.dll.decode()}: {len(entry.imports)} functions")
