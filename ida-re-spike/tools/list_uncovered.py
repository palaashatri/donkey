import os

EVID = r"C:\Users\palaa\code\ida-re\evidence"
names = [l.strip() for l in open(os.path.join(EVID, "ida-dll-exports.txt")) if l.strip()]
files = os.listdir(os.path.join(EVID, "dll-decomp"))
report = open(os.path.join(r"C:\Users\palaa\code\ida-re\report", "ida-pro-reverse-engineering.md"), encoding="utf-8").read()
uncovered = [n for n in names if not any(n in f for f in files) and f"`{n}`" not in report]
print(len(uncovered), "uncovered; first 60:")
for n in uncovered[:60]:
    print(n)
