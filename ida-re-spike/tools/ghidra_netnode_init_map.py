import asyncio
import json
import os

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.dll"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"


async def main():
    name_vas = json.load(open(os.path.join(OUT, "netnode-name-vas.json")))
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

            mapping = {}
            funcs = set()
            for name, va in sorted(name_vas.items()):
                xr = await call("get_xrefs_to", {"address": va})
                try:
                    data = json.loads(xr)
                except Exception:
                    data = {}
                fl = []
                for it in data.get("items", []):
                    fn = (it.get("from_function") or {}).get("address")
                    if fn:
                        fl.append(fn)
                        funcs.add(fn)
                mapping[name] = sorted(set(fl))
            with open(os.path.join(OUT, "netnode-name-initializers.json"), "w", encoding="utf-8") as f:
                json.dump(mapping, f, indent=1)
            print("names with xrefs:", sum(1 for v in mapping.values() if v), "distinct functions:", len(funcs))

            for i, fn in enumerate(sorted(funcs)[:30]):
                code = await call("decompile_function_by_address", {"address": fn})
                with open(os.path.join(OUT, f"netnode-init-{fn}.c"), "w", encoding="utf-8") as f:
                    f.write(code)
                print(f"decompiled {i+1}/{min(len(funcs),30)}: {fn}")


asyncio.run(main())
