import re

data = open(r"C:\Users\palaa\code\re-comparison\scratch\ida\tiny-pe-x86_64.exe.i64", "rb").read()
strings = re.findall(rb"[\x20-\x7e]{5,}", data)
names = []
for s in strings:
    t = s.decode(errors="replace")
    if t.startswith("$ "):
        names.append(t)
uniq = sorted(set(names))
print(f"total '$ '-prefixed strings in file: {len(names)}, unique: {len(uniq)}")
for n in uniq:
    print(n)
