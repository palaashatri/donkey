data = open(r"C:\Users\palaa\code\re-comparison\scratch\ida\tiny-pe-x86_64.exe.i64", "rb").read()
names = [
    "$ loader name",
    "$ original user",
    "$ structs",
    "$ dirtree/funcs",
    "$ patches",
    "$ sourcefiles",
    "$ PE header",
    "$ fixups",
    "IDA2",
]
for n in names:
    b = n.encode()
    offs = []
    i = data.find(b)
    while i >= 0 and len(offs) < 3:
        offs.append(hex(i))
        i = data.find(b, i + 1)
    print(f"{n!r}: {offs if offs else 'not found'}")
