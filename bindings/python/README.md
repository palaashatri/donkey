# donkey: Python client (optional)

A small client for `donkey-cli serve`, the JSON-RPC 2.0 interface described in `docs/RPC.md`.
It starts the command-line tool as a child process and sends one request at a time.

```python
from donkey import Client

with Client("/path/to/donkey-cli") as session:   # or set DONKEY_CLI, or put donkey-cli on PATH
    session.open("program")
    for function in session.functions(limit=10)["functions"]:
        print(function["address"], function["name"])
```

Errors from the server raise `RpcError`, with the stable `donkey_code` (for example
`rpc.open_failed`) and the JSON-RPC `code`.

Typed wrappers cover every `serve` method in `docs/RPC.md`. `Client(project=database,
allow_write=True)` starts the server with `--project` and `--allow-write`, so its write wrappers
work against that project (the binary must have been saved there first).

The package is not part of the core build and the analysis core does not depend on it. Its tests
run the built tool with pytest:

```bash
DONKEY_CLI=build/headless-linux/apps/donkey-cli/donkey-cli python3 -m pytest -p no:cacheprovider bindings/python/tests
```

CTest runs the same tests as `python.rpc_client` when Python and pytest are available.

## Optional MCP stdio server adapter (#259, G37)

`bindings/python/donkey/mcp_server.py` wraps `donkey-cli serve`'s 34 JSON-RPC methods as a
dependency-free (stdlib Python 3 only) Model Context Protocol (MCP) stdio server:

```bash
PYTHONPATH=bindings/python python3 -m donkey.mcp_server [--cli /path/to/donkey-cli] [--project project.db] [--allow-write]
```

(Run from `bindings/python` without `PYTHONPATH`, or pass `PYTHONPATH=/path/to/donkey/bindings/python`.
On Windows, use `python` instead of `python3`. If the backend subprocess exits unexpectedly, the
adapter discards the cached client so the next tool call starts a fresh backend session; callers
must reopen their binary and any staged patches from the failed session are lost.)

Example MCP client configuration (read-only by default):

```json
{
  "mcpServers": {
    "donkey": {
      "command": "python3",
      "args": ["-m", "donkey.mcp_server", "--cli", "/path/to/donkey-cli"],
      "env": { "PYTHONPATH": "/path/to/donkey/bindings/python" }
    }
  }
}
```

Security boundaries:
- Read-only by default: all 14 mutating tools require both `--project <database>` and
  `--allow-write` (enforced by the adapter and again by `donkey-cli serve`).
- Uses `Client` (`subprocess.Popen` without `shell=True`), never runs raw SQL, never executes
  opened binaries, and does not expose live-only `ui.*` or `debug.*` methods (or `emulate`, which
  has no `donkey-cli serve` method yet).
- Bounds input lines to 16 MiB, JSON nesting depth to 64, and serialized tool results to 16 MiB;
  rejects duplicate JSON keys, `NaN`/`Infinity`, invalid UTF-8, and JSON-RPC batch arrays.
- Preserves Donkey's `status`, `partial`, `notes`, `diagnostics`, `truncated`, `schema`, and
  `signature_inferred` fields verbatim; never generates pseudocode via an LLM.
