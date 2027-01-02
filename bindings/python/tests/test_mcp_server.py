"""Tests of the optional MCP stdio server adapter over `donkey-cli serve` (#259, G37)."""

from __future__ import annotations

import io
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

from donkey import find_cli
from donkey.mcp_server import (
    INVALID_PARAMS,
    INVALID_REQUEST,
    MAX_JSON_DEPTH,
    MAX_LINE_BYTES,
    MAX_RESULT_BYTES,
    METHOD_NOT_FOUND,
    PARSE_ERROR,
    TOOLS,
    McpServer,
)

REPO = Path(__file__).resolve().parents[3]
FIXTURE = REPO / "tests" / "fixtures" / "binaries" / "tiny-elf-x86_64"


def _send(server: McpServer, *messages: dict) -> list[dict]:
    stdin = io.BytesIO(
        b"".join(json.dumps(m).encode("utf-8") + b"\n" for m in messages)
    )
    stdout = io.BytesIO()
    assert server.serve_streams(stdin, stdout) == 0
    lines = [line for line in stdout.getvalue().split(b"\n") if line]
    return [json.loads(line.decode("utf-8")) for line in lines]


def _call_tool(server: McpServer, req_id: int, name: str, arguments: dict | None = None) -> dict:
    params: dict = {"name": name}
    if arguments is not None:
        params["arguments"] = arguments
    reply = server.handle_message({"jsonrpc": "2.0", "id": req_id, "method": "tools/call", "params": params})
    assert reply is not None
    return reply


def test_initialize_ping_notification_and_tools_list():
    with McpServer() as server:
        replies = _send(
            server,
            {
                "jsonrpc": "2.0",
                "id": 1,
                "method": "initialize",
                "params": {"protocolVersion": "2025-03-26", "capabilities": {}, "clientInfo": {"name": "t", "version": "1"}},
            },
            {"jsonrpc": "2.0", "method": "notifications/initialized"},
            {"jsonrpc": "2.0", "id": 2, "method": "ping"},
            {"jsonrpc": "2.0", "id": 3, "method": "tools/list"},
            {
                "jsonrpc": "2.0",
                "id": 4,
                "method": "initialize",
                "params": {"protocolVersion": "1999-01-01"},
            },
        )
    assert len(replies) == 4
    init = replies[0]["result"]
    assert init["protocolVersion"] == "2025-03-26"
    assert init["serverInfo"]["name"] == "donkey"
    assert init["capabilities"]["tools"]["listChanged"] is False
    assert "read-only" in init["instructions"].lower()
    assert replies[1] == {"jsonrpc": "2.0", "id": 2, "result": {}}

    listed = replies[2]["result"]["tools"]
    assert len(listed) == 35
    names = [tool["name"] for tool in listed]
    assert names == sorted(names)
    assert all("." not in name for name in names)
    assert not any(name.startswith(("donkey_debug_", "donkey_ui_")) for name in names)
    assert "donkey_emulate" in names
    read_count = sum(1 for t in listed if t["annotations"]["readOnlyHint"])
    write_count = sum(1 for t in listed if not t["annotations"]["readOnlyHint"])
    assert (read_count, write_count) == (21, 14)
    for tool in listed:
        assert tool["inputSchema"]["type"] == "object"
        assert tool["inputSchema"]["additionalProperties"] is False

    # Unsupported version falls back to default.
    assert replies[3]["result"]["protocolVersion"] == "2024-11-05"


def test_read_only_tools_end_to_end_and_preserve_honesty_fields():
    with McpServer() as server:
        # Before open: exact rpc.no_image propagated with isError=True.
        no_img = _call_tool(server, 1, "donkey_info")["result"]
        assert no_img["isError"] is True
        err = json.loads(no_img["content"][0]["text"])["error"]
        assert err["donkey_code"] == "rpc.no_image"
        assert err["code"] == -32001

        assert _call_tool(server, 2, "donkey_hello")["result"]["structuredContent"]["writes"] == "disabled"
        opened = _call_tool(server, 3, "donkey_open", {"path": str(FIXTURE)})["result"]
        assert opened["isError"] is False
        assert opened["structuredContent"]["format"] == "ELF"

        info = _call_tool(server, 4, "donkey_info", {"limit": 2})["result"]["structuredContent"]
        assert info["architecture"] == "x86_64"
        assert info["symbols_total"] == 3
        assert len(info["symbols"]) == 2

        fns = _call_tool(server, 5, "donkey_functions")["result"]["structuredContent"]
        assert fns["status"] == "Complete"
        assert "diagnostics" in fns

        assert _call_tool(server, 6, "donkey_strings")["result"]["structuredContent"]["count"] == 1
        assert _call_tool(server, 7, "donkey_xrefs", {"address": 0x400109})["result"]["structuredContent"]["count"] == 1
        assert _call_tool(server, 8, "donkey_disasm", {"address": "0x400100", "count": 2})["result"]["structuredContent"]["instructions"][0]["mnemonic"] == "push"
        assert len(_call_tool(server, 9, "donkey_callgraph")["result"]["structuredContent"]["edges"]) == 1

        decomp = _call_tool(server, 10, "donkey_decompile", {"address": "0x400100"})["result"]["structuredContent"]
        assert "partial" in decomp and "notes" in decomp and "pseudocode" in decomp

        ir = _call_tool(server, 11, "donkey_ir", {"address": "0x400100"})["result"]["structuredContent"]
        assert ir["schema"] == "donkey.ir.v2"
        assert "partial" in ir and "notes" in ir and ir["blocks"]

        emu = _call_tool(server, 110, "donkey_emulate", {"address": "0x400100"})["result"]["structuredContent"]
        preset = _call_tool(
            server,
            111,
            "donkey_emulate",
            {"address": "0x400100", "args": [1], "registers": {"rax": "0x1"}},
        )["result"]
        assert not preset["isError"], preset
        empty = _call_tool(
            server,
            113,
            "donkey_emulate",
            {"address": "0x400100", "args": [], "registers": {}},
        )["result"]
        assert not empty["isError"], empty
        refused = _call_tool(
            server, 112, "donkey_emulate", {"address": "0x400100", "args": [True]}
        )
        assert "mcp.invalid_params" in json.dumps(refused)
        assert "stop" in emu and "steps" in emu and "partial" in emu and "notes" in emu

        assert _call_tool(server, 12, "donkey_bytes", {"address": 0x400100, "count": 1})["result"]["structuredContent"]["hex"] == "55"
        assert _call_tool(server, 13, "donkey_search_bytes", {"pattern": "68 65 6c 6c 6f"})["result"]["structuredContent"]["addresses"] == ["0x400180"]
        assert _call_tool(server, 14, "donkey_search_immediate", {"value": 0x400109})["result"]["structuredContent"]["addresses"] == ["0x400104"]
        assert _call_tool(server, 15, "donkey_search_text", {"pattern": "^call"})["result"]["structuredContent"]["addresses"] == ["0x400104"]
        assert _call_tool(server, 16, "donkey_analyze")["result"]["structuredContent"]["status"] == "Complete"
        assert _call_tool(server, 17, "donkey_patch_list")["result"]["structuredContent"]["count"] == 0

        # Unknown function preserves rpc.unknown_function.
        bad_fn = _call_tool(server, 18, "donkey_decompile", {"address": "0x400101"})["result"]
        assert bad_fn["isError"] is True
        assert json.loads(bad_fn["content"][0]["text"])["error"]["donkey_code"] == "rpc.unknown_function"

        # Every single write tool is refused when --allow-write is absent.
        write_calls = [
            ("donkey_rename", {"address": "0x400100", "text": "x"}),
            ("donkey_comment", {"address": "0x400100", "text": "x"}),
            ("donkey_bookmark", {"address": "0x400100", "text": "x"}),
            ("donkey_type_apply", {"address": "0x400100", "type_id": 0}),
            ("donkey_local_type", {"address": "0x400100", "variable": "arg:0", "type": "int"}),
            ("donkey_local_rename", {"function": "0x400100", "variable": "arg:0", "name": "a"}),
            ("donkey_make_code", {"address": "0x400104"}),
            ("donkey_make_data", {"address": "0x400180", "text": "1:4"}),
            ("donkey_define_string", {"address": "0x400180"}),
            ("donkey_define_string16", {"address": "0x400180"}),
            ("donkey_undefine", {"address": "0x400104"}),
            ("donkey_function_edit", {"address": "0x400104", "action": "define"}),
            ("donkey_patch_stage", {"address": "0x400100", "replacement": "90"}),
            ("donkey_patch_export", {"path": "out.bin"}),
        ]
        assert len(write_calls) == 14

        class RefusingIfCalledClient:
            def call(self, method: str, **_params):
                raise AssertionError(f"backend must not receive {method}")

            def close(self) -> None:
                pass

        with McpServer(client_factory=RefusingIfCalledClient) as gated:
            for idx, (tool_name, args) in enumerate(write_calls, start=100):
                res = _call_tool(gated, idx, tool_name, args)["result"]
                assert res["isError"] is True, tool_name
                text = res["content"][0]["text"]
                assert json.loads(text)["error"]["donkey_code"] == "rpc.write_disabled"
                assert "--allow-write" in text

        for idx, (tool_name, args) in enumerate(write_calls, start=200):
            res = _call_tool(server, idx, tool_name, args)["result"]
            assert res["isError"] is True, tool_name
            assert json.loads(res["content"][0]["text"])["error"]["donkey_code"] == "rpc.write_disabled"


def test_write_opt_in_persists_with_project_and_allow_write(tmp_path):
    db = tmp_path / "project.db"
    patched = tmp_path / "patched.bin"
    subprocess.run(
        [find_cli(), "project", "save", str(db), str(FIXTURE), "--json"],
        check=True,
        capture_output=True,
    )
    with McpServer(project=str(db), allow_write=True) as server:
        assert _call_tool(server, 1, "donkey_hello")["result"]["structuredContent"]["writes"] == "enabled"
        assert _call_tool(server, 2, "donkey_open", {"path": str(FIXTURE)})["result"]["isError"] is False
        assert _call_tool(server, 3, "donkey_rename", {"address": "0x400109", "text": "helper"})["result"]["isError"] is False
        assert _call_tool(server, 4, "donkey_comment", {"address": "0x400100", "text": "mcp note"})["result"]["isError"] is False
        assert _call_tool(server, 5, "donkey_bookmark", {"address": "0x400100", "text": "entry"})["result"]["isError"] is False
        assert _call_tool(server, 6, "donkey_local_types_list")["result"]["structuredContent"]["count"] == 0
        assert _call_tool(server, 7, "donkey_types_list")["result"]["structuredContent"]["count"] == 0
        assert _call_tool(server, 8, "donkey_type_apply", {"address": "0x400100", "type_id": 0})["result"]["isError"] is False
        assert _call_tool(server, 9, "donkey_type_applications", {"address": "0x400100"})["result"]["structuredContent"]["count"] == 0
        assert _call_tool(server, 10, "donkey_patch_stage", {"address": "0x400100", "replacement": "90"})["result"]["structuredContent"]["applied"] is True
        assert _call_tool(server, 11, "donkey_patch_export", {"path": str(patched)})["result"]["isError"] is False
        assert patched.read_bytes()[256] == 0x90
        assert FIXTURE.read_bytes()[256] == 0x55
        anns = _call_tool(server, 12, "donkey_annotations_list")["result"]["structuredContent"]["annotations"]
        assert {"kind": "rename", "address": "0x400109", "text": "helper"} in anns
        assert {"kind": "comment", "address": "0x400100", "text": "mcp note"} in anns
        assert {"kind": "bookmark", "address": "0x400100", "text": "entry"} in anns

        # Boundary & local-edit round-trips via MCP tools.
        assert _call_tool(server, 13, "donkey_define_string", {"address": "0x400180"})["result"]["structuredContent"]["text"] == "string:12"
        assert _call_tool(server, 14, "donkey_make_code", {"address": "0x400104"})["result"]["isError"] is False
        assert _call_tool(server, 15, "donkey_undefine", {"address": "0x400104"})["result"]["isError"] is False
        assert _call_tool(server, 16, "donkey_function_edit", {"address": "0x400109", "action": "define"})["result"]["isError"] is False
        bad_local = _call_tool(server, 17, "donkey_local_rename", {"function": "0x400100", "variable": "arg:0", "name": "int"})["result"]
        assert bad_local["isError"] is True
        assert json.loads(bad_local["content"][0]["text"])["error"]["donkey_code"] == "rpc.invalid_params"
        bad_type = _call_tool(server, 18, "donkey_local_type", {"address": "0x400100", "variable": "arg:0", "type": "no_such_type"})["result"]
        assert bad_type["isError"] is True

    # Verify persistence after closing the server.
    persisted = subprocess.run(
        [find_cli(), "project", "annotations", str(db), "1", "--json"],
        check=True,
        capture_output=True,
        text=True,
    )
    data = json.loads(persisted.stdout)
    persisted_kinds = {(a["kind"], a["address"], a["text"]) for a in data["annotations"]}
    assert ("rename", "0x400109", "helper") in persisted_kinds
    assert ("comment", "0x400100", "mcp note") in persisted_kinds
    assert ("bookmark", "0x400100", "entry") in persisted_kinds


def test_backend_failure_discards_client_and_lone_surrogate_id_does_not_crash():
    calls = 0

    class FlakyClient:
        def __init__(self, fail_once: bool) -> None:
            self.fail_once = fail_once
            self.closed = False

        def call(self, _method: str, **_params):
            if self.fail_once:
                raise RuntimeError("backend exited")
            return {"ok": True}

        def close(self) -> None:
            self.closed = True

    created: list[FlakyClient] = []

    def factory() -> FlakyClient:
        nonlocal calls
        calls += 1
        client = FlakyClient(fail_once=(calls == 1))
        created.append(client)
        return client

    with McpServer(client_factory=factory) as server:
        first = _call_tool(server, 1, "donkey_hello")["result"]
        assert first["isError"] is True
        assert json.loads(first["content"][0]["text"])["error"]["donkey_code"] == "mcp.backend_error"
        assert created[0].closed is True
        second = _call_tool(server, 2, "donkey_hello")["result"]
        assert second["isError"] is False
        assert calls == 2

    # Escaped lone surrogate in id must serialize cleanly instead of terminating serve_streams.
    import io

    stdin = io.BytesIO(
        b'{"jsonrpc":"2.0","id":"\\ud800","method":"ping"}\n'
        b'{"jsonrpc":"2.0","id":9,"method":"ping"}\n'
    )
    stdout = io.BytesIO()
    with McpServer() as server:
        assert server.serve_streams(stdin, stdout) == 0
    lines = stdout.getvalue().decode("ascii").strip().splitlines()
    assert len(lines) == 2
    assert json.loads(lines[0])["id"] == "\ud800"
    assert json.loads(lines[1])["id"] == 9


def test_stdio_subprocess_entrypoint_and_cli_flag_refusal(tmp_path):
    # --allow-write without --project fails fast with exit 2.
    bad = subprocess.run(
        [sys.executable, "-m", "donkey.mcp_server", "--allow-write"],
        cwd=str(REPO / "bindings" / "python"),
        capture_output=True,
        text=True,
    )
    assert bad.returncode == 2
    assert "--project" in bad.stderr

    missing_db = subprocess.run(
        [sys.executable, "-m", "donkey.mcp_server", "--project", str(tmp_path / "missing.db")],
        cwd=str(REPO / "bindings" / "python"),
        capture_output=True,
        text=True,
    )
    assert missing_db.returncode == 2
    assert "does not exist" in missing_db.stderr

    # Full subprocess stdio round-trip and clean EOF exit 0.
    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["DONKEY_CLI"] = find_cli()
    requests = (
        json.dumps({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {"protocolVersion": "2024-11-05"}}) + "\n"
        + json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n"
        + json.dumps({"jsonrpc": "2.0", "id": 2, "method": "tools/call", "params": {"name": "donkey_open", "arguments": {"path": str(FIXTURE)}}}) + "\n"
        + json.dumps({"jsonrpc": "2.0", "id": 3, "method": "tools/call", "params": {"name": "donkey_ir", "arguments": {"address": "0x400100"}}}) + "\n"
    )
    proc = subprocess.run(
        [sys.executable, "-m", "donkey.mcp_server"],
        cwd=str(REPO / "bindings" / "python"),
        env=env,
        input=requests,
        capture_output=True,
        text=True,
        timeout=30,
    )
    assert proc.returncode == 0, proc.stderr
    assert proc.stderr == ""
    lines = [json.loads(line) for line in proc.stdout.splitlines() if line]
    assert [line["id"] for line in lines] == [1, 2, 3]
    assert lines[2]["result"]["structuredContent"]["schema"] == "donkey.ir.v2"


def test_malformed_oversized_deep_and_invalid_params_frames():
    deep_bad = (b"[" * (MAX_JSON_DEPTH + 1)) + (b"]" * (MAX_JSON_DEPTH + 1)) + b"\n"
    # Build a valid 64-level nested object inside params (well-formed, should not trip depth check).
    nested: dict = {"leaf": 1}
    for _ in range(MAX_JSON_DEPTH - 2):
        nested = {"n": nested}
    deep_ok = json.dumps({"jsonrpc": "2.0", "id": 10, "method": "ping", "params": nested}).encode("utf-8") + b"\n"
    oversized = b'{"jsonrpc":"2.0","id":1,"method":"' + (b"a" * MAX_LINE_BYTES) + b'"}\n'

    # Braces/brackets inside JSON strings must not trip the nesting-depth guard.
    braces_in_str = json.dumps({"jsonrpc": "2.0", "id": 13, "method": "ping", "params": {"s": "{" * 200 + "}" * 200}}).encode("utf-8") + b"\n"
    raw_stream = b"".join(
        [
            b"\xff\xfe\n",  # invalid UTF-8
            b"{not json\n",  # parse error
            b'{"jsonrpc":"2.0","id":1,"method":"ping","method":"ping"}\n',  # duplicate key
            b'{"jsonrpc":"2.0","id":2,"method":"ping","params":{"x":NaN}}\n',  # non-standard constant
            b'[{"jsonrpc":"2.0","id":3,"method":"ping"}]\n',  # batch array
            b'{"jsonrpc":"1.0","id":4,"method":"ping"}\n',  # wrong version
            b'{"jsonrpc":"2.0","id":true,"method":"ping"}\n',  # bad id type
            deep_bad,  # depth 65 rejected iteratively
            deep_ok,  # depth 64 accepted
            oversized,  # >16 MiB line discarded cleanly
            b'{"jsonrpc":"2.0","id":11,"method":"no.such"}\n',  # unknown method
            b'{"jsonrpc":"2.0","id":12,"method":"ping"}\n',  # recovery after oversized line
            braces_in_str,
        ]
    )
    with McpServer() as server:
        stdout = io.BytesIO()
        assert server.serve_streams(io.BytesIO(raw_stream), stdout) == 0
        replies = [json.loads(line.decode("utf-8")) for line in stdout.getvalue().splitlines() if line]
        codes = [(r["id"], r.get("error", {}).get("code"), r.get("error", {}).get("data", {}).get("donkey_code")) for r in replies]
        assert codes == [
            (None, PARSE_ERROR, "mcp.parse"),
            (None, PARSE_ERROR, "mcp.parse"),
            (None, PARSE_ERROR, "mcp.parse"),
            (None, PARSE_ERROR, "mcp.parse"),
            (None, INVALID_REQUEST, "mcp.invalid_request"),
            (4, INVALID_REQUEST, "mcp.invalid_request"),
            (None, INVALID_REQUEST, "mcp.invalid_request"),
            (None, PARSE_ERROR, "mcp.parse"),
            (10, None, None),
            (None, INVALID_REQUEST, "mcp.too_large"),
            (11, METHOD_NOT_FOUND, "mcp.method_not_found"),
            (12, None, None),
            (13, None, None),
        ]

        # Argument validation checks (unknown tool, unknown key, missing required, bool as int, oversized result).
        assert _call_tool(server, 20, "donkey_no_such_tool")["error"]["code"] == INVALID_PARAMS
        assert _call_tool(server, 21, "donkey_info", {"extra": 1})["error"]["code"] == INVALID_PARAMS
        assert _call_tool(server, 22, "donkey_disasm", {})["error"]["code"] == INVALID_PARAMS
        assert _call_tool(server, 23, "donkey_info", {"limit": True})["error"]["code"] == INVALID_PARAMS
        assert _call_tool(server, 24, "donkey_disasm", {"address": True})["error"]["code"] == INVALID_PARAMS
        assert _call_tool(server, 25, "donkey_function_edit", {"address": "0x1", "action": "bogus"})["error"]["code"] == INVALID_PARAMS

    # Oversized serialized tool result is refused cleanly.
    class HugeClient:
        def call(self, _method: str, **_params):
            return {"blob": "x" * (MAX_RESULT_BYTES + 10)}

        def close(self) -> None:
            pass

    with McpServer(client_factory=HugeClient) as server:
        huge = _call_tool(server, 30, "donkey_hello")["result"]
        assert huge["isError"] is True
        assert json.loads(huge["content"][0]["text"])["error"]["donkey_code"] == "mcp.response_too_large"

    # Partial honesty fields and backend failures pass through verbatim.
    class PartialAndFailingClient:
        def call(self, method: str, **_params):
            if method == "decompile":
                return {"address": "0x1", "partial": True, "notes": ["unmodelled call"], "pseudocode": ""}
            raise RuntimeError("backend exited")

        def close(self) -> None:
            pass

    with McpServer(client_factory=PartialAndFailingClient) as server:
        partial_res = _call_tool(server, 31, "donkey_decompile", {"address": "0x1"})["result"]
        assert partial_res["isError"] is False
        assert partial_res["structuredContent"]["partial"] is True
        assert partial_res["structuredContent"]["notes"] == ["unmodelled call"]
        fail_res = _call_tool(server, 32, "donkey_hello")["result"]
        assert fail_res["isError"] is True
        assert json.loads(fail_res["content"][0]["text"])["error"]["donkey_code"] == "mcp.backend_error"
