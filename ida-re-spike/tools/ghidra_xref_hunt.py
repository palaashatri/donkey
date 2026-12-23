import asyncio
import json
import os

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.dll"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"

TARGETS = {
    "id_numbers": "0x101d61700",
    "trusted_idbs": "0x1019ba950",
}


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

            report = []
            for label, addr in TARGETS.items():
                xr = await call("get_xrefs_to", {"address": addr})
                save(f"xrefs-{label}.json", xr)
                report.append(f"== xrefs to {label} ({addr}) ==\n{xr}\n")
                data = None
                try:
                    data = json.loads(xr)
                except Exception:
                    pass
                funcs = []
                if data:
                    for it in data.get("items", []):
                        fn = (it.get("from_function") or {}).get("address")
                        if fn and fn not in funcs:
                            funcs.append(fn)
                for fn in funcs[:6]:
                    code = await call("decompile_function_by_address", {"address": fn})
                    save(f"decomp-{label}-{fn}.c", code)
                    report.append(f"decompiled {label} xref function {fn}: {len(code)} bytes")
            save("xref-hunt-summary.txt", "\n".join(report))
            print("\n".join(report)[:2000])


asyncio.run(main())
