import asyncio
import json
import os

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.exe"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"


def save(name, text):
    with open(os.path.join(OUT, name), "w", encoding="utf-8") as f:
        f.write(text)


def as_json(reply):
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

            for attempt in range(40):
                info = await call("get_program_info")
                if "NOT_READY" not in info and not info.startswith("Error"):
                    break
                await asyncio.sleep(15)

            log = []

            # 1. Entry point and its immediate callee (CRT -> WinMain).
            entry = await call("decompile_function_by_address", {"address": "0x14036bfa0"})
            save("gmcp-batch2-entry.c", entry)
            log.append(("entry 0x14036bfa0", entry[:300]))

            # 2. The tree_sitter_c export.
            ts = await call("decompile_function_by_address", {"address": "0x14036aba0"})
            save("gmcp-batch2-tree-sitter-c.c", ts)
            log.append(("tree_sitter_c 0x14036aba0", ts[:300]))

            # 3. LoadLibrary thunks and their callers.
            found = await call("search_functions_by_name", {"query": "LoadLibrary", "limit": 20})
            save("gmcp-batch2-loadlibrary-search.txt", found)
            data = as_json(found) or {}
            for it in (data.get("items") or data.get("functions") or [])[:6]:
                name = it.get("name") if isinstance(it, dict) else None
                addr = it.get("address") if isinstance(it, dict) else None
                if not addr:
                    continue
                xr = await call("get_xrefs_to", {"address": addr})
                save(f"gmcp-batch2-xrefs-{name}.json", xr)
                xd = as_json(xr) or {}
                for ref in (xd.get("items") or [])[:3]:
                    fn = (ref.get("from_function") or {}).get("address")
                    if not fn:
                        continue
                    code = await call("decompile_function_by_address", {"address": fn})
                    save(f"gmcp-batch2-caller-{fn}.c", code)

            # 4. Segment map for the report.
            segs = await call("list_segments")
            save("gmcp-batch2-segments.json", segs)

            for label, snippet in log:
                print(label, "->", snippet.replace("\n", " ")[:200])


asyncio.run(main())
