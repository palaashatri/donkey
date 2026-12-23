import glob
import json
import os
import re

OUT = r"C:\Users\palaa\code\ida-re\evidence"
mapping = json.load(open(os.path.join(OUT, "netnode-name-initializers.json"), encoding="utf-8"))

# name -> first initializer function
name_to_fn = {n: v[0] for n, v in mapping.items() if v}

rows = []
for path in sorted(glob.glob(os.path.join(OUT, "netnode-init-*.c"))):
    fn = re.search(r"netnode-init-([0-9a-f]+)\.c", path).group(1)
    text = open(path, encoding="utf-8").read()
    names = sorted(n for n, f in name_to_fn.items() if f == fn)
    # large displacements on register-based objects (not stack locals rsp/rbp)
    disps = sorted(set(re.findall(r"\[(?!RSP|RBP|ESP|EBP)[A-Z0-9]+ \+ (0x[0-9a-f]{3,})\]", text)))
    if names or disps:
        rows.append((fn, names, disps))

print(f"functions with names or large displacements: {len(rows)}")
for fn, names, disps in rows:
    print(f"{fn}: names={names} offsets={disps[:8]}")
