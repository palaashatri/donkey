"""A client for `donkey-cli serve`. See docs/RPC.md for the protocol and its error codes."""

from __future__ import annotations

import json
import os
import shutil
import subprocess
from typing import Any, Optional, Sequence, Union

PROTOCOL = "donkey.rpc.v1"

Address = Union[int, str]


class RpcError(Exception):
    """An error response from the server. `donkey_code` is the stable `rpc.*` code."""

    def __init__(self, code: int, donkey_code: str, message: str) -> None:
        super().__init__(f"{donkey_code} ({code}): {message}")
        self.code = code
        self.donkey_code = donkey_code
        self.message = message


def find_cli(explicit: Optional[str] = None) -> str:
    """The `donkey-cli` to run: the argument, else $DONKEY_CLI, else the one on PATH."""
    for candidate in (explicit, os.environ.get("DONKEY_CLI")):
        if candidate:
            if os.path.isfile(candidate) and os.access(candidate, os.X_OK):
                return candidate
            raise FileNotFoundError(f"donkey-cli is not an executable file: {candidate}")
    found = shutil.which("donkey-cli")
    if found:
        return found
    raise FileNotFoundError("donkey-cli not found: pass cli=, set DONKEY_CLI, or add it to PATH")


def _address(value: Address) -> str:
    """Addresses go over the wire as hexadecimal strings, which survive any integer size."""
    if isinstance(value, bool):
        raise TypeError("an address is an int or a string, not a bool")
    if isinstance(value, int):
        if value < 0:
            raise ValueError("an address cannot be negative")
        return hex(value)
    return value


class Client:
    """One `donkey-cli serve` session. Use it as a context manager so the process is closed.

    With `project`, the server reads and (with `allow_write`) changes that project database,
    exactly as `donkey-cli serve --project <database> --allow-write` does; the binary must have
    been saved in the project (`donkey-cli project save`) before its annotations apply.
    """

    def __init__(
        self,
        cli: Optional[str] = None,
        project: Optional[str] = None,
        allow_write: bool = False,
    ) -> None:
        if allow_write and not project:
            raise ValueError("allow_write needs a project database path")
        self._cli = find_cli(cli)
        self._next_id = 1
        arguments = [self._cli, "serve"]
        if project:
            arguments += ["--project", project]
        if allow_write:
            arguments.append("--allow-write")
        self._process = subprocess.Popen(
            arguments,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            bufsize=1,
        )

    def __enter__(self) -> "Client":
        return self

    def __exit__(self, *exc_info: object) -> None:
        self.close()

    def close(self) -> None:
        if self._process.poll() is None:
            if self._process.stdin is not None:
                self._process.stdin.close()
            try:
                self._process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                self._process.kill()
                self._process.wait()

    def call(self, method: str, **params: Any) -> Any:
        """Send one request and return its result. Raises RpcError for an error response."""
        if self._process.poll() is not None:
            raise RuntimeError(f"donkey-cli serve has exited: {self._stderr()}")
        request_id = self._next_id
        self._next_id += 1
        request: dict[str, Any] = {"jsonrpc": "2.0", "id": request_id, "method": method}
        if params:
            request["params"] = params
        assert self._process.stdin is not None and self._process.stdout is not None
        self._process.stdin.write(json.dumps(request, separators=(",", ":")) + "\n")
        self._process.stdin.flush()
        line = self._process.stdout.readline()
        if not line:
            raise RuntimeError(f"donkey-cli serve closed its output: {self._stderr()}")
        response = json.loads(line)
        if response.get("id") != request_id:
            raise RuntimeError(f"response id {response.get('id')} does not match request {request_id}")
        if "error" in response:
            error = response["error"]
            data = error.get("data") or {}
            raise RpcError(error["code"], data.get("donkey_code", ""), error["message"])
        return response["result"]

    def _stderr(self) -> str:
        if self._process.stderr is None or self._process.poll() is None:
            return ""
        return self._process.stderr.read().strip()

    # Typed wrappers for the implemented methods.

    def hello(self) -> dict[str, Any]:
        return self.call("hello")

    def open(self, path: str) -> dict[str, Any]:
        return self.call("open", path=path)

    def info(self, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("info", **_optional(limit=limit))

    def functions(self, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("functions", **_optional(limit=limit))

    def strings(self, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("strings", **_optional(limit=limit))

    def xrefs(self, address: Optional[Address] = None, limit: Optional[int] = None) -> dict[str, Any]:
        params: dict[str, Any] = _optional(limit=limit)
        if address is not None:
            params["address"] = _address(address)
        return self.call("xrefs", **params)

    def disasm(self, address: Address, count: Optional[int] = None) -> dict[str, Any]:
        params: dict[str, Any] = _optional(count=count)
        params["address"] = _address(address)
        return self.call("disasm", **params)

    def callgraph(self, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("callgraph", **_optional(limit=limit))

    def decompile(self, address: Address) -> dict[str, Any]:
        return self.call("decompile", address=_address(address))

    def ir(self, address: Address) -> dict[str, Any]:
        return self.call("ir", address=_address(address))

    def emulate(
        self,
        address: Address,
        *,
        args: Optional[Sequence[Address]] = None,
        registers: Optional[dict[str, Address]] = None,
        max_steps: Optional[int] = None,
        writable_image: Optional[bool] = None,
        heap_size: Optional[int] = None,
    ) -> dict[str, Any]:
        params: dict[str, Any] = _optional(
            max_steps=max_steps, writable_image=writable_image, heap_size=heap_size
        )
        params["address"] = _address(address)
        if args is not None:
            params["args"] = [_address(a) for a in args]
        if registers is not None:
            params["registers"] = {k: _address(v) for k, v in registers.items()}
        return self.call("emulate", **params)

    def analyze(self) -> dict[str, Any]:
        return self.call("analyze")

    def bytes(self, address: Address, count: Optional[int] = None) -> dict[str, Any]:
        params: dict[str, Any] = _optional(count=count)
        params["address"] = _address(address)
        return self.call("bytes", **params)

    def search_bytes(self, pattern: str, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("search.bytes", pattern=pattern, **_optional(limit=limit))

    def search_immediate(self, value: Address, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("search.immediate", value=_address(value), **_optional(limit=limit))

    def search_text(self, pattern: str, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("search.text", pattern=pattern, **_optional(limit=limit))

    def annotations_list(self) -> dict[str, Any]:
        return self.call("annotations.list")

    def rename(self, address: Address, text: str) -> dict[str, Any]:
        return self.call("rename", address=_address(address), text=text)

    def comment(self, address: Address, text: str) -> dict[str, Any]:
        return self.call("comment", address=_address(address), text=text)

    def bookmark(self, address: Address, text: str) -> dict[str, Any]:
        return self.call("bookmark", address=_address(address), text=text)

    def make_code(self, address: Address) -> dict[str, Any]:
        return self.call("make_code", address=_address(address))

    def make_data(self, address: Address, text: str) -> dict[str, Any]:
        return self.call("make_data", address=_address(address), text=text)

    def define_string(self, address: Address) -> dict[str, Any]:
        return self.call("define_string", address=_address(address))

    def define_string16(self, address: Address) -> dict[str, Any]:
        return self.call("define_string16", address=_address(address))

    def undefine(self, address: Address) -> dict[str, Any]:
        return self.call("undefine", address=_address(address))

    def function_edit(self, address: Address, action: str) -> dict[str, Any]:
        return self.call("function_edit", address=_address(address), action=action)

    def local_rename(self, function: Address, variable: str, name: str) -> dict[str, Any]:
        return self.call(
            "local_rename", function=_address(function), variable=variable, name=name
        )

    def type_apply(
        self, address: Address, type_id: int, kind: Optional[str] = None
    ) -> dict[str, Any]:
        params: dict[str, Any] = _optional(kind=kind)
        params["address"] = _address(address)
        params["type_id"] = type_id
        return self.call("type.apply", **params)

    def types_list(self, limit: Optional[int] = None) -> dict[str, Any]:
        return self.call("types.list", **_optional(limit=limit))

    def type_applications(
        self, address: Optional[Address] = None, limit: Optional[int] = None
    ) -> dict[str, Any]:
        params: dict[str, Any] = _optional(limit=limit)
        if address is not None:
            params["address"] = _address(address)
        return self.call("type.applications", **params)

    def patch_stage(
        self,
        address: Address,
        replacement: str,
        original: Optional[str] = None,
        comment: Optional[str] = None,
    ) -> dict[str, Any]:
        params: dict[str, Any] = {"address": _address(address), "replacement": replacement}
        if original is not None:
            params["original"] = original
        if comment is not None:
            params["comment"] = comment
        return self.call("patch.stage", **params)

    def patch_list(self) -> dict[str, Any]:
        return self.call("patch.list")

    def patch_export(self, path: str, force: bool = False) -> dict[str, Any]:
        return self.call("patch.export", path=path, force=force)


def _optional(**values: Any) -> dict[str, Any]:
    return {name: value for name, value in values.items() if value is not None}
