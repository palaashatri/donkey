import os

EVID = os.path.join(r"C:\Users\palaa\code\ida-re\evidence")

names = [l.strip() for l in open(os.path.join(EVID, "ida-dll-exports.txt")) if l.strip()]
files = os.listdir(os.path.join(EVID, "dll-decomp"))
report = open(os.path.join(r"C:\Users\palaa\code\ida-re\report", "ida-pro-reverse-engineering.md"), encoding="utf-8").read()

covered_by_file = [n for n in names if any(n in f for f in files)]
covered_by_report = [n for n in names if f"`{n}`" in report]
covered = set(covered_by_file) | set(covered_by_report)
print(f"ida.dll exports: {len(names)}")
print(f"covered by dll-decomp file name: {len(covered_by_file)}")
print(f"covered by report mention:      {len(covered_by_report)}")
print(f"union covered:                  {len(covered)}")
print(f"remaining:                      {len(names) - len(covered)}")
