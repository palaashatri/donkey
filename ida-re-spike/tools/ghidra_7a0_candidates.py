import asyncio
import os

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

TARGET = r"C:\Program Files\IDA Professional 9.3\ida.dll"
OUT = r"C:\Users\palaa\code\ida-re\evidence"
PROJECT = r"C:\Users\palaa\code\ida-re\ghidra-project"
CANDS = ["0x100063870", "0x100206d30", "0x100093d20"]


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

            for addr in CANDS:
                code = await call("decompile_function_by_address", {"address": addr})
                with open(os.path.join(OUT, f"cand-7a0-{addr}.c"), "w", encoding="utf-8") as f:
                    f.write(code)
                has668 = "0x668" in code
                print(addr, "len:", len(code), "mentions ctx+0x668:", has668)


asyncio.run(main())
