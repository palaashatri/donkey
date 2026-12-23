import asyncio
import json
import os

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.dll"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"
SETTER = "0x1001dea50"
MARKERS = ["0x4c", "0x50", "0x5c"]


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
            "--ready-timeout", "1800",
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
            for _ in range(60):
                if "NOT_READY" not in info and not info.startswith("Error"):
                    break
                await asyncio.sleep(10)
                info = await call("get_program_info")
            print("READY")

            xr = await call("get_xrefs_to", {"address": SETTER})
            try:
                data = json.loads(xr)
            except Exception:
                data = {}
            funcs = []
            for it in data.get("items", []):
                fn = (it.get("from_function") or {}).get("address")
                if fn and fn not in funcs:
                    funcs.append(fn)
            print("setinf callers:", len(funcs))

            hits = []
            for i, fn in enumerate(funcs[:70]):
                code = await call("decompile_function_by_address", {"address": fn})
                for line in code.splitlines():
                    if "setinf" in line or "FUN_1001dea50" in line:
                        if any(m in line for m in MARKERS):
                            hits.append(f"{fn}: {line.strip()}")
                            with open(os.path.join(OUT, f"checksum-setter-{fn}.c"), "w", encoding="utf-8") as f:
                                f.write(code)
                            break
                if (i + 1) % 10 == 0:
                    print(f"scanned {i+1}/{min(len(funcs),70)}")
            with open(os.path.join(OUT, "checksum-setter-hits.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(hits))
            print("HITS:")
            print("\n".join(hits) if hits else "(none)")


asyncio.run(main())
