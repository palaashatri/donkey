p = r"C:\Users\palaa\code\ida-re\report\ida-pro-reverse-engineering.md"
t = open(p, encoding="utf-8").read()
anchor = "builds a 24-byte (`0x18`) query"
print("anchor present:", anchor in t)
if anchor in t:
    t = t.replace(
        anchor,
        "builds a 0x90-byte buffer (6 entries of 0x18 bytes via `FUN_1015efb3c(buf, 0x18, 6, ...)`; "
        "an earlier revision said 24 bytes - corrected in F48)",
        1,
    )
    open(p, "w", encoding="utf-8", newline="").write(t)
    print("corrected F33")
