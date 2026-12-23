import json

import pefile

pe = pefile.PE(r"C:\Program Files\IDA Professional 9.3\ida.dll")
img = pe.get_memory_mapped_image()
base = pe.OPTIONAL_HEADER.ImageBase

with open(r"C:\Users\palaa\code\ida-re\evidence\i64-all-netnode-names.txt", "rb") as f:
    raw = f.read()
text = raw.decode("utf-16") if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else raw.decode("utf-8", errors="replace")
names = [n.strip() for n in text.splitlines() if n.startswith("$ ")]
out = {}
for n in names:
    off = img.find(n.encode() + b"\x00")
    if off != -1:
        out[n] = hex(base + off)
json.dump(out, open(r"C:\Users\palaa\code\ida-re\evidence\netnode-name-vas.json", "w"), indent=1)
print("resolved", len(out), "of", len(names), "names")
