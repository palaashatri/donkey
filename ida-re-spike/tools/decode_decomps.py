import json
import os
import re

EVID = r"C:\Users\palaa\code\ida-re\evidence"
OUT = os.path.join(EVID, "decoded")
os.makedirs(OUT, exist_ok=True)

for name in sorted(os.listdir(EVID)):
    if not name.startswith("gmcp-decomp-") or not name.endswith(".c"):
        continue
    path = os.path.join(EVID, name)
    raw = open(path, encoding="utf-8").read()
    header, _, body = raw.partition("\n\n")
    try:
        data = json.loads(body)
        code = data.get("code", "")
        func = data.get("function", {}).get("name", "?")
    except Exception:
        code = body
        func = "?"
    out_name = name.replace("gmcp-decomp-", "").replace(".c", ".dec.c")
    with open(os.path.join(OUT, out_name), "w", encoding="utf-8", newline="\n") as f:
        f.write(header + f"\n// decoded function: {func}\n\n" + code.replace("\r\n", "\n"))
    print(out_name, len(code))
