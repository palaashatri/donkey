import asyncio
import json
import os
import re

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.exe"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"

KEYWORDS = [
    "license", "License",
    "plugin", "Plugin",
    "decompil", "hexrays", "Hexrays",
    "idapython", "IDAPython", "python",
    "microcode", "trex",
    "loader", "processor", "procmod",
    "debugger", "database",
    "tree_sitter", "callui",
    "Qt6", "qrc",
]

MAX_DECOMPILES_PER_KEYWORD = 3


def save(name, text):
    path = os.path.join(OUT, name)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)
    return path


def parse_items(reply):
    # The server returns JSON text; fall back to regex on non-JSON replies.
    try:
        return json.loads(reply)
    except Exception:
        return None


async def main():
    env = dict(os.environ)
    env["GHIDRA_INSTALL_DIR"] = r"C:\tools\ghidra_12.1.4_PUBLIC"
    params = StdioServerParameters(
        command="uvx",
        args=[
            "--python", "3.13",
            "--from", "ghidra-mcp[headless] @ git+https://github.com/LaurieWired/GhidraMCP",
            "ghidra-mcp",
            "--headless",
            "--binary", TARGET,
            "--project", PROJECT,
            "--extension-jar", r"C:\tools\ghidra_12.1.4_PUBLIC\Extensions\Ghidra\GhidraMCP\lib\GhidraMCP.jar",
            "--ready-timeout", "900",
        ],
        env=env,
    )
    async with stdio_client(params) as (read, write):
        async with ClientSession(read, write) as session:
            await session.initialize()

            async def call(name, args=None):
                res = await session.call_tool(name, args or {})
                return "\n".join(getattr(c, "text", "") for c in res.content)

            info = await call("get_program_info")
            for _ in range(40):
                if "NOT_READY" not in info and "Error" not in info[:30]:
                    break
                await asyncio.sleep(15)
                info = await call("get_program_info")
            print("PROGRAM_INFO:", info[:400].replace("\n", " "))
            save("gmcp-program-info.json", info)

            exports = await call("list_exports")
            save("gmcp-exports.txt", exports)
            print("EXPORTS:", exports[:300].replace("\n", " "))

            # Imports: ida.exe imports 4048 functions; page through.
            imports = []
            offset = 0
            while True:
                reply = await call("list_imports", {"offset": offset, "limit": 1000})
                imports.append(reply)
                if len(reply) < 200 or "has_more" not in reply or '"has_more": false' in reply or '"has_more":false' in reply:
                    break
                offset += 1000
                if offset > 6000:
                    break
            save("gmcp-imports.txt", "\n".join(imports))
            print("IMPORTS captured, bytes:", sum(len(i) for i in imports))

            # Strings: 14k, page through and keep address/text pairs.
            strings = []
            offset = 0
            while True:
                reply = await call("list_strings", {"offset": offset, "limit": 2000})
                data = parse_items(reply)
                if not data:
                    strings.append(reply)
                    break
                items = data.get("strings") or data.get("items") or []
                for it in items:
                    if isinstance(it, dict):
                        strings.append(it)
                if not data.get("has_more"):
                    break
                offset += 2000
                if offset > 20000:
                    break
            save("gmcp-strings.json", json.dumps(strings, indent=1)[:40_000_000])
            print("STRINGS captured:", len(strings))

            # Match keywords against string text.
            hits = {}
            for kw in KEYWORDS:
                for s in strings:
                    text = str(s.get("text") or s.get("string") or s.get("value") or "")
                    if kw in text:
                        hits.setdefault(kw, []).append(s)
            summary = {kw: len(v) for kw, v in hits.items()}
            save("gmcp-keyword-hits.json", json.dumps(summary, indent=1))
            print("KEYWORD HITS:", summary)

            # Xrefs for a few selected strings per keyword, then decompile.
            decompiled = 0
            xref_log = []
            xref_blocks = []
            for kw, items in hits.items():
                for s in items[:MAX_DECOMPILES_PER_KEYWORD]:
                    addr = str(s.get("address") or s.get("addr") or "")
                    if not addr:
                        continue
                    if not addr.startswith("0x"):
                        addr = "0x" + addr
                    xr = await call("get_xrefs_to", {"address": addr})
                    xref_log.append(f"== {kw}: {str(s.get('value',''))[:120]!r} at {addr}\n{xr}\n")
                    xref_blocks.append((kw, addr, xr))
            save("gmcp-xrefs.txt", "\n".join(xref_log))
            print("XREFS captured:", len(xref_log))

            # Decompile the functions containing the first xref of each keyword.
            seen = set()
            for kw, str_addr, xr in xref_blocks:
                data = parse_items(xr)
                funcs = []
                if data:
                    for it in data.get("items", []):
                        fn = it.get("from_function") or {}
                        if fn.get("address"):
                            funcs.append(fn["address"])
                for faddr in funcs:
                    if faddr in seen:
                        continue
                    seen.add(faddr)
                    try:
                        code = await call("decompile_function_by_address", {"address": faddr})
                    except Exception:
                        continue
                    if code and "error" not in code.lower()[:200] and len(code) > 50:
                        save(f"gmcp-decomp-{kw}-{faddr}.c", f"// keyword: {kw}  string: {str_addr}\n// function: {faddr}\n\n{code}")
                        decompiled += 1
                        break
            print("DECOMPILED saved:", decompiled)


asyncio.run(main())
