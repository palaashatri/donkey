import asyncio
import json
import os

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.dll"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"


def save(name, text):
    with open(os.path.join(OUT, name), "w", encoding="utf-8") as f:
        f.write(text)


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
            print("READY:", info[:120].replace("\n", " "))

            # Size of the caller set for netnode_supset (0x100364780).
            xr = await call("get_xrefs_to", {"address": "0x100364780"})
            save("xrefs-netnode_supset.json", xr)
            data = None
            try:
                data = json.loads(xr)
            except Exception:
                pass
            print("netnode_supset xrefs total:", (data or {}).get("total"))

            # Re-decompile save_database with full analysis for field context.
            sd = await call("decompile_function_by_address", {"address": "0x10020b7f0"})
            save("decomp-save_database-analyzed.c", sd)
            print("save_database decompiled:", len(sd), "bytes")

            # Collect distinct caller functions of netnode_supset.
            funcs = []
            if data:
                for it in data.get("items", []):
                    fn = (it.get("from_function") or {}).get("address")
                    if fn and fn not in funcs:
                        funcs.append(fn)
            print("distinct callers:", len(funcs))
            save("netnode_supset-callers.json", json.dumps(funcs))

            # Decompile callers up to a cap and keep those mentioning 0x7a0/0x7a8.
            hits = []
            for i, fn in enumerate(funcs[40:]):
                code = await call("decompile_function_by_address", {"address": fn})
                if "0x7a0" in code or "0x7a8" in code:
                    hits.append(fn)
                    save(f"caller-7a0-{fn}.c", code)
                print(f"  scanned {i+1}/{min(len(funcs),66)}: {fn} {'HIT' if fn in hits else ''}")
            save("callers-7a0-hits.json", json.dumps(hits))
            print("hits with 0x7a0/0x7a8:", hits)


asyncio.run(main())

