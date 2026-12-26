"""Optional MCP (Model Context Protocol) stdio server over `donkey-cli serve`.

Run directly with Python 3 (stdlib only, zero third-party packages):

    python -m donkey.mcp_server [--cli <path>] [--project <db>] [--allow-write]

Security boundaries:
- Read-only by default: all 14 mutating tools require both `--project <db>` and `--allow-write`,
  enforced here and again by `donkey-cli serve`.
- Never spawns a shell, never runs raw SQL, and never exposes debugger launch/execution (`debug.*`)
  or desktop UI (`ui.*`) methods.
- Preserves Donkey's honesty invariants verbatim (`status`, `partial`, `notes`, `diagnostics`,
  `truncated`, `schema`, `signature_inferred`).
- Bounds input lines to 16 MiB, JSON nesting depth to 64, and serialized tool results to 16 MiB;
  rejects duplicate JSON keys, non-standard constants (NaN/Infinity), invalid UTF-8, and batches.
"""

from __future__ import annotations

import argparse
import json
import os
import signal
import sys
from dataclasses import dataclass
from typing import Any, BinaryIO, Callable, Optional, Sequence

from .client import Client, RpcError, _address

SUPPORTED_PROTOCOL_VERSIONS = ("2025-03-26", "2024-11-05")
DEFAULT_PROTOCOL_VERSION = "2024-11-05"
SERVER_NAME = "donkey"
SERVER_VERSION = "0.1.0"

MAX_LINE_BYTES = 16 * 1024 * 1024
MAX_JSON_DEPTH = 64
MAX_RESULT_BYTES = 16 * 1024 * 1024
MAX_U64 = 0xFFFFFFFFFFFFFFFF

# JSON-RPC 2.0 standard error codes.
PARSE_ERROR = -32700
INVALID_REQUEST = -32600
METHOD_NOT_FOUND = -32601
INVALID_PARAMS = -32602


@dataclass(frozen=True)
class ToolSpec:
    name: str
    rpc_method: str
    description: str
    input_schema: dict[str, Any]
    write: bool = False
    destructive: bool = False


def _addr_schema(description: str) -> dict[str, Any]:
    return {
        "oneOf": [{"type": "string"}, {"type": "integer", "minimum": 0, "maximum": MAX_U64}],
        "description": description,
    }


def _int_schema(minimum: int, maximum: int, description: str) -> dict[str, Any]:
    return {"type": "integer", "minimum": minimum, "maximum": maximum, "description": description}


def _obj_schema(
    properties: dict[str, Any], required: Sequence[str] = ()
) -> dict[str, Any]:
    schema: dict[str, Any] = {
        "type": "object",
        "properties": properties,
        "additionalProperties": False,
    }
    if required:
        schema["required"] = list(required)
    return schema


def _build_tools() -> tuple[ToolSpec, ...]:
    write_note = " Requires --project <db> and --allow-write."
    specs = [
        # --- Read-only tools (20) ---
        ToolSpec(
            "donkey_hello",
            "hello",
            "Report Donkey RPC protocol version, tool version, implemented methods, and write state.",
            _obj_schema({}),
        ),
        ToolSpec(
            "donkey_open",
            "open",
            "Load a binary file into the analysis session (never executed). Replaces any previously open binary.",
            _obj_schema(
                {"path": {"type": "string", "minLength": 1, "description": "Path to the binary file."}},
                required=("path",),
            ),
        ),
        ToolSpec(
            "donkey_info",
            "info",
            "Return binary format, architecture, endianness, entry point, SHA-256, sections, symbols, and diagnostics.",
            _obj_schema({"limit": _int_schema(1, 100000, "Maximum number of symbols to return.")}),
        ),
        ToolSpec(
            "donkey_functions",
            "functions",
            "List discovered functions with Complete/Partial status and diagnostics.",
            _obj_schema({"limit": _int_schema(1, 100000, "Maximum number of functions to return.")}),
        ),
        ToolSpec(
            "donkey_strings",
            "strings",
            "List extracted strings (minimum length 4).",
            _obj_schema({"limit": _int_schema(1, 100000, "Maximum number of strings to return.")}),
        ),
        ToolSpec(
            "donkey_xrefs",
            "xrefs",
            "List cross-references, optionally filtered to references targeting `address`.",
            _obj_schema(
                {
                    "address": _addr_schema("Optional target address (hex string or integer)."),
                    "limit": _int_schema(1, 100000, "Maximum number of xrefs to return."),
                }
            ),
        ),
        ToolSpec(
            "donkey_disasm",
            "disasm",
            "Disassemble decoded instructions starting at `address`.",
            _obj_schema(
                {
                    "address": _addr_schema("Start address (hex string or integer)."),
                    "count": _int_schema(1, 4096, "Maximum number of instructions to return."),
                },
                required=("address",),
            ),
        ),
        ToolSpec(
            "donkey_callgraph",
            "callgraph",
            "Return call-graph edges, unresolved call count, and orphan call sites.",
            _obj_schema({"limit": _int_schema(1, 100000, "Maximum number of edges to return.")}),
        ),
        ToolSpec(
            "donkey_decompile",
            "decompile",
            "Decompile the function starting at `address` from Donkey's verified IR; preserves partial and notes verbatim.",
            _obj_schema(
                {"address": _addr_schema("Function start address (hex string or integer).")},
                required=("address",),
            ),
        ),
        ToolSpec(
            "donkey_ir",
            "ir",
            "Return the verified IR of the function starting at `address` as `donkey.ir.v1` JSON; preserves partial and notes verbatim.",
            _obj_schema(
                {"address": _addr_schema("Function start address (hex string or integer).")},
                required=("address",),
            ),
        ),
        ToolSpec(
            "donkey_emulate",
            "emulate",
            "Emulate the verified IR of the function at `address` over a copy of the image bytes (never executes native code); preserves stop code, partial and notes verbatim.",
            _obj_schema(
                {
                    "address": _addr_schema("Function start address (hex string or integer)."),
                    "args": {
                        "type": "array",
                        "maxItems": 16,
                        "items": _addr_schema("Positional ABI argument."),
                        "description": "Optional positional integer arguments (up to 16).",
                    },
                    "registers": {
                        "type": "object",
                        "maxProperties": 32,
                        "additionalProperties": _addr_schema("Initial register value."),
                        "description": "Optional initial register presets (up to 32).",
                    },
                    "max_steps": _int_schema(1, 1000000, "Maximum IR steps (default 100000)."),
                    "writable_image": {
                        "type": "boolean",
                        "description": "Allow writes to an in-memory copy of the image (default false).",
                    },
                    "heap_size": _int_schema(0, 16777216, "Optional stub heap size in bytes (max 16 MiB)."),
                },
                required=("address",),
            ),
        ),
        ToolSpec(
            "donkey_analyze",
            "analyze",
            "Force re-analysis of the open binary using current project annotations.",
            _obj_schema({}),
        ),
        ToolSpec(
            "donkey_bytes",
            "bytes",
            "Read raw file-backed bytes at `address` (clamped to the mapped range).",
            _obj_schema(
                {
                    "address": _addr_schema("Start address (hex string or integer)."),
                    "count": _int_schema(1, 4096, "Number of bytes to read."),
                },
                required=("address",),
            ),
        ),
        ToolSpec(
            "donkey_search_bytes",
            "search.bytes",
            "Search for a hex byte pattern with optional `??` wildcards.",
            _obj_schema(
                {
                    "pattern": {"type": "string", "minLength": 1, "description": "Hex byte pattern (e.g. '48 8b ?? 24')."},
                    "limit": _int_schema(1, 10000, "Maximum number of matches."),
                },
                required=("pattern",),
            ),
        ),
        ToolSpec(
            "donkey_search_immediate",
            "search.immediate",
            "Search decoded instructions whose operand text contains `value`.",
            _obj_schema(
                {
                    "value": _addr_schema("Immediate value (integer or hex/decimal string)."),
                    "limit": _int_schema(1, 10000, "Maximum number of matches."),
                },
                required=("value",),
            ),
        ),
        ToolSpec(
            "donkey_search_text",
            "search.text",
            "Search decoded instruction text ('mnemonic operands') using a regular expression.",
            _obj_schema(
                {
                    "pattern": {"type": "string", "minLength": 1, "description": "Regular expression pattern."},
                    "limit": _int_schema(1, 10000, "Maximum number of matches."),
                },
                required=("pattern",),
            ),
        ),
        ToolSpec(
            "donkey_annotations_list",
            "annotations.list",
            "List project annotations for the open binary (requires --project).",
            _obj_schema({}),
        ),
        ToolSpec(
            "donkey_local_types_list",
            "local_types.list",
            "List stored local variable types for the open binary (requires --project).",
            _obj_schema({}),
        ),
        ToolSpec(
            "donkey_types_list",
            "types.list",
            "List types in the project's type store (requires --project).",
            _obj_schema({"limit": _int_schema(1, 100000, "Maximum number of types to return.")}),
        ),
        ToolSpec(
            "donkey_type_applications",
            "type.applications",
            "List type applications for the open binary (requires --project).",
            _obj_schema(
                {
                    "address": _addr_schema("Optional address filter (hex string or integer)."),
                    "limit": _int_schema(1, 100000, "Maximum number of applications to return."),
                }
            ),
        ),
        ToolSpec(
            "donkey_patch_list",
            "patch.list",
            "List byte patches staged in this session.",
            _obj_schema({}),
        ),
        # --- Write-gated tools (14) ---
        ToolSpec(
            "donkey_rename",
            "rename",
            "Set or clear (empty string) the name annotation at `address`." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "text": {"type": "string", "description": "New name, or empty string to clear."},
                },
                required=("address", "text"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_comment",
            "comment",
            "Set or clear (empty string) the comment annotation at `address`." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "text": {"type": "string", "description": "Comment text, or empty string to clear."},
                },
                required=("address", "text"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_bookmark",
            "bookmark",
            "Set or clear (empty string) the bookmark annotation at `address`." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "text": {"type": "string", "description": "Bookmark text, or empty string to clear."},
                },
                required=("address", "text"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_type_apply",
            "type.apply",
            "Apply a project type id at `address` (0 clears)." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "type_id": {"type": "integer", "minimum": 0, "maximum": MAX_U64, "description": "Project type id (0 clears)."},
                    "kind": {"type": "string", "enum": ["prototype", "data"], "description": "Application kind (default: prototype)."},
                },
                required=("address", "type_id"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_local_type",
            "local_type",
            "Set or clear (empty string) a local variable's type template." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Function start address."),
                    "variable": {"type": "string", "minLength": 1, "description": "Local key (`arg:<index>` or `frame:<base>:<offset>`)."},
                    "type": {"type": "string", "description": "Type-store name or C declaration snippet; empty clears."},
                },
                required=("address", "variable", "type"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_local_rename",
            "local_rename",
            "Set or clear (empty string) a local variable's name." + write_note,
            _obj_schema(
                {
                    "function": _addr_schema("Function start address."),
                    "variable": {"type": "string", "minLength": 1, "description": "Local key (`arg:<index>` or `frame:<base>:<offset>`)."},
                    "name": {"type": "string", "description": "New C identifier, or empty string to clear."},
                },
                required=("function", "variable", "name"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_make_code",
            "make_code",
            "Mark `address` as a code start (triggers re-analysis on next read)." + write_note,
            _obj_schema({"address": _addr_schema("Target address.")}, required=("address",)),
            write=True,
        ),
        ToolSpec(
            "donkey_make_data",
            "make_data",
            "Define a data range at `address` (`<size>:<count>`, `string:<bytes>`, or `string16:<bytes>`)." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "text": {"type": "string", "minLength": 1, "description": "Data range specification."},
                },
                required=("address", "text"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_define_string",
            "define_string",
            "Define a NUL-terminated ASCII string at `address`." + write_note,
            _obj_schema({"address": _addr_schema("Target address.")}, required=("address",)),
            write=True,
        ),
        ToolSpec(
            "donkey_define_string16",
            "define_string16",
            "Define a UTF-16LE string at `address`." + write_note,
            _obj_schema({"address": _addr_schema("Target address.")}, required=("address",)),
            write=True,
        ),
        ToolSpec(
            "donkey_undefine",
            "undefine",
            "Clear a code/data annotation at `address`, or mark an instruction as data." + write_note,
            _obj_schema({"address": _addr_schema("Target address.")}, required=("address",)),
            write=True,
            destructive=True,
        ),
        ToolSpec(
            "donkey_function_edit",
            "function_edit",
            "Define, remove, or clear a function start at `address`." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "action": {"type": "string", "enum": ["define", "remove", "clear"], "description": "Function boundary edit action."},
                },
                required=("address", "action"),
            ),
            write=True,
            destructive=True,
        ),
        ToolSpec(
            "donkey_patch_stage",
            "patch.stage",
            "Stage a byte patch at `address` in this session (never modifies the opened file)." + write_note,
            _obj_schema(
                {
                    "address": _addr_schema("Target address."),
                    "replacement": {"type": "string", "minLength": 1, "description": "Replacement hex bytes."},
                    "original": {"type": "string", "description": "Expected original hex bytes."},
                    "comment": {"type": "string", "description": "Optional patch comment."},
                },
                required=("address", "replacement"),
            ),
            write=True,
        ),
        ToolSpec(
            "donkey_patch_export",
            "patch.export",
            "Write the staged patches to a new file at `path` (refuses overwriting open binary unless `force` is true)." + write_note,
            _obj_schema(
                {
                    "path": {"type": "string", "minLength": 1, "description": "Destination file path."},
                    "force": {"type": "boolean", "description": "Allow overwriting the open binary (default: false)."},
                },
                required=("path",),
            ),
            write=True,
            destructive=True,
        ),
    ]
    return tuple(sorted(specs, key=lambda spec: spec.name))


TOOLS: tuple[ToolSpec, ...] = _build_tools()
TOOLS_BY_NAME: dict[str, ToolSpec] = {spec.name: spec for spec in TOOLS}


def _check_json_depth(text: str, max_depth: int = MAX_JSON_DEPTH) -> None:
    """Iterative JSON nesting-depth guard matching Donkey's 64-level JSON limit."""
    depth = 0
    in_string = False
    escaped = False
    for ch in text:
        if in_string:
            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == '"':
                in_string = False
            continue
        if ch == '"':
            in_string = True
        elif ch in "{[":
            depth += 1
            if depth > max_depth:
                raise ValueError(f"JSON nesting exceeds limit of {max_depth}")
        elif ch in "}]":
            if depth > 0:
                depth -= 1


def _no_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    obj: dict[str, Any] = {}
    for key, value in pairs:
        if key in obj:
            raise ValueError(f"duplicate JSON object key: {key!r}")
        obj[key] = value
    return obj


def _reject_constant(token: str) -> Any:
    raise ValueError(f"non-standard JSON constant not allowed: {token}")


def parse_json_message(raw_line: bytes) -> dict[str, Any]:
    """Decode and strictly parse one UTF-8 JSON-RPC line with depth and duplicate-key checks."""
    text = raw_line.decode("utf-8", errors="strict")
    _check_json_depth(text, MAX_JSON_DEPTH)
    parsed = json.loads(
        text,
        object_pairs_hook=_no_duplicate_keys,
        parse_constant=_reject_constant,
    )
    if not isinstance(parsed, dict):
        raise TypeError("JSON-RPC message must be a JSON object (batches are not supported)")
    return parsed


def _is_strict_int(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def _u64_value(key: str, value: Any) -> str:
    """An address or immediate value: a non-empty string or a u64 integer, as a string."""
    if isinstance(value, int) and not isinstance(value, bool):
        if value < 0 or value > MAX_U64:
            raise ValueError(f"argument {key} out of range (0..{MAX_U64})")
        return _address(value)
    if isinstance(value, str) and value:
        return value
    raise ValueError(f"argument {key} must be a non-empty string or non-negative integer")


def _validate_and_convert_args(spec: ToolSpec, arguments: Any) -> dict[str, Any]:
    if not isinstance(arguments, dict):
        raise ValueError("arguments must be a JSON object")
    props = spec.input_schema["properties"]
    required = spec.input_schema.get("required", ())
    for key in arguments:
        if key not in props:
            raise ValueError(f"unknown argument for {spec.name}: {key}")
    for key in required:
        if key not in arguments:
            raise ValueError(f"missing required argument for {spec.name}: {key}")
    out: dict[str, Any] = {}
    for key, value in arguments.items():
        field = props[key]
        if "oneOf" in field:
            out[key] = _u64_value(key, value)
        elif field.get("type") == "string":
            if not isinstance(value, str):
                raise ValueError(f"argument {key} must be a string")
            if len(value) < field.get("minLength", 0):
                raise ValueError(f"argument {key} must not be empty")
            allowed = field.get("enum")
            if allowed is not None and value not in allowed:
                raise ValueError(f"argument {key} must be one of {allowed}")
            out[key] = value
        elif field.get("type") == "integer":
            if not _is_strict_int(value):
                raise ValueError(f"argument {key} must be an integer")
            if value < field["minimum"] or value > field["maximum"]:
                raise ValueError(f"argument {key} out of range ({field['minimum']}..{field['maximum']})")
            out[key] = value
        elif field.get("type") == "array":
            if not isinstance(value, list) or len(value) > field["maxItems"]:
                raise ValueError(f"argument {key} must be a list of at most {field['maxItems']} values")
            out[key] = [_u64_value(key, item) for item in value]
        elif field.get("type") == "object":
            if not isinstance(value, dict) or len(value) > field["maxProperties"]:
                raise ValueError(
                    f"argument {key} must be an object of at most {field['maxProperties']} entries"
                )
            out[key] = {name: _u64_value(key, item) for name, item in value.items()}
        elif field.get("type") == "boolean":
            if not isinstance(value, bool):
                raise ValueError(f"argument {key} must be a boolean")
            out[key] = value
        else:
            raise ValueError(f"unsupported schema for argument {key}")
    return out


def _error_response(msg_id: Any, code: int, donkey_code: str, message: str) -> dict[str, Any]:
    return {
        "jsonrpc": "2.0",
        "id": msg_id,
        "error": {"code": code, "message": message, "data": {"donkey_code": donkey_code}},
    }


def _result_response(msg_id: Any, result: Any) -> dict[str, Any]:
    return {"jsonrpc": "2.0", "id": msg_id, "result": result}


def _tool_error(donkey_code: str, message: str, code: Optional[int] = None) -> dict[str, Any]:
    err: dict[str, Any] = {"donkey_code": donkey_code, "message": message}
    if code is not None:
        err["code"] = code
    return {
        "content": [{"type": "text", "text": json.dumps({"error": err}, ensure_ascii=False)}],
        "isError": True,
    }


def _tool_success(result: Any) -> dict[str, Any]:
    encoded = json.dumps(result, ensure_ascii=False)
    if len(encoded.encode("utf-8")) > MAX_RESULT_BYTES:
        return _tool_error(
            "mcp.response_too_large",
            f"serialized tool result exceeds {MAX_RESULT_BYTES} bytes",
        )
    response: dict[str, Any] = {
        "content": [{"type": "text", "text": encoded}],
        "isError": False,
    }
    if isinstance(result, dict):
        response["structuredContent"] = result
    return response


class McpServer:
    """Stateless-framed MCP stdio adapter over one lazy `donkey-cli serve` session."""

    def __init__(
        self,
        cli: Optional[str] = None,
        project: Optional[str] = None,
        allow_write: bool = False,
        client_factory: Optional[Callable[[], Any]] = None,
    ) -> None:
        if allow_write and not project:
            raise ValueError("--allow-write requires --project <database>")
        self._cli = cli
        self._project = project
        self._allow_write = allow_write
        self._client_factory = client_factory
        self._client: Any = None
        self._stop = False

    def request_stop(self) -> None:
        self._stop = True

    def close(self) -> None:
        if self._client is not None:
            client = self._client
            self._client = None
            client.close()

    def __enter__(self) -> "McpServer":
        return self

    def __exit__(self, *exc_info: object) -> None:
        self.close()

    def _ensure_client(self) -> Any:
        if self._client is None:
            if self._client_factory is not None:
                self._client = self._client_factory()
            else:
                self._client = Client(
                    cli=self._cli,
                    project=self._project,
                    allow_write=self._allow_write,
                )
        return self._client

    def handle_message(self, message: dict[str, Any]) -> Optional[dict[str, Any]]:
        has_id = "id" in message
        msg_id = message.get("id")
        if has_id and msg_id is not None and not (
            isinstance(msg_id, str) or _is_strict_int(msg_id)
        ):
            return _error_response(None, INVALID_REQUEST, "mcp.invalid_request", "invalid request id type")
        if message.get("jsonrpc") != "2.0":
            return _error_response(
                msg_id if has_id else None,
                INVALID_REQUEST,
                "mcp.invalid_request",
                "jsonrpc must be '2.0'",
            )
        method = message.get("method")
        if not isinstance(method, str) or not method:
            return _error_response(
                msg_id if has_id else None,
                INVALID_REQUEST,
                "mcp.invalid_request",
                "method must be a non-empty string",
            )
        params = message.get("params")
        if params is not None and not isinstance(params, dict):
            if not has_id:
                return None
            return _error_response(msg_id, INVALID_PARAMS, "mcp.invalid_params", "params must be an object")
        if not has_id:
            # Notifications (e.g. notifications/initialized, notifications/cancelled) emit no reply.
            return None
        params_dict = params if params is not None else {}

        if method == "initialize":
            requested = params_dict.get("protocolVersion")
            version = (
                requested
                if isinstance(requested, str) and requested in SUPPORTED_PROTOCOL_VERSIONS
                else DEFAULT_PROTOCOL_VERSION
            )
            return _result_response(
                msg_id,
                {
                    "protocolVersion": version,
                    "capabilities": {"tools": {"listChanged": False}},
                    "serverInfo": {"name": SERVER_NAME, "version": SERVER_VERSION},
                    "instructions": (
                        "Donkey binary analysis server over donkey-cli serve (donkey.rpc.v1). "
                        "Read-only unless started with --project <db> --allow-write. "
                        "Opened binaries are never executed; preserve Complete/Partial status, "
                        "diagnostics, notes, and truncated flags verbatim."
                    ),
                },
            )
        if method == "ping":
            return _result_response(msg_id, {})
        if method == "tools/list":
            tools = [
                {
                    "name": spec.name,
                    "description": spec.description,
                    "inputSchema": spec.input_schema,
                    "annotations": {
                        "readOnlyHint": not spec.write,
                        "destructiveHint": spec.destructive,
                        "openWorldHint": False,
                    },
                }
                for spec in TOOLS
            ]
            return _result_response(msg_id, {"tools": tools})
        if method == "tools/call":
            return self._handle_tool_call(msg_id, params_dict)
        return _error_response(
            msg_id, METHOD_NOT_FOUND, "mcp.method_not_found", f"unknown MCP method: {method}"
        )

    def _discard_client(self) -> None:
        client = self._client
        self._client = None
        if client is not None:
            try:
                client.close()
            except (OSError, ValueError):
                pass

    def _handle_tool_call(self, msg_id: Any, params: dict[str, Any]) -> dict[str, Any]:
        name = params.get("name")
        if not isinstance(name, str) or not name:
            return _error_response(msg_id, INVALID_PARAMS, "mcp.invalid_params", "tool name must be a non-empty string")
        spec = TOOLS_BY_NAME.get(name)
        if spec is None:
            return _error_response(msg_id, INVALID_PARAMS, "mcp.unknown_tool", f"unknown tool: {name}")
        arguments = params.get("arguments", {})
        try:
            rpc_params = _validate_and_convert_args(spec, arguments)
        except ValueError as exc:
            return _error_response(msg_id, INVALID_PARAMS, "mcp.invalid_params", str(exc))
        if spec.write and not self._allow_write:
            reason = "no project, no --allow-write" if not self._project else "no --allow-write"
            return _result_response(
                msg_id,
                _tool_error(
                    "rpc.write_disabled",
                    f"{spec.rpc_method} is a write method; writes are disabled ({reason})",
                    code=-32003,
                ),
            )
        try:
            client = self._ensure_client()
            result = client.call(spec.rpc_method, **rpc_params)
        except RpcError as exc:
            return _result_response(msg_id, _tool_error(exc.donkey_code, exc.message, code=exc.code))
        except (OSError, RuntimeError, ValueError) as exc:
            self._discard_client()
            return _result_response(msg_id, _tool_error("mcp.backend_error", str(exc)))
        return _result_response(msg_id, _tool_success(result))

    def _write_response(self, stdout: BinaryIO, payload: dict[str, Any]) -> None:
        text = json.dumps(payload, ensure_ascii=False, separators=(",", ":"))
        try:
            encoded = text.encode("utf-8") + b"\n"
        except UnicodeEncodeError:
            # Escape lone surrogates (e.g. "\ud800" echoed in a request id) instead of crashing.
            encoded = json.dumps(payload, ensure_ascii=True, separators=(",", ":")).encode("ascii") + b"\n"
        stdout.write(encoded)
        stdout.flush()

    def serve_streams(self, stdin: BinaryIO, stdout: BinaryIO) -> int:
        """Process newline-delimited JSON-RPC 2.0 frames until EOF or request_stop()."""
        while not self._stop:
            raw = stdin.readline(MAX_LINE_BYTES + 1)
            if not raw:
                break
            if len(raw) > MAX_LINE_BYTES:
                # Discard the rest of the oversized line without buffering it in memory.
                while raw and not raw.endswith(b"\n"):
                    raw = stdin.readline(MAX_LINE_BYTES + 1)
                self._write_response(
                    stdout,
                    _error_response(
                        None,
                        INVALID_REQUEST,
                        "mcp.too_large",
                        f"request line exceeds {MAX_LINE_BYTES} bytes",
                    ),
                )
                continue
            stripped = raw.rstrip(b"\r\n")
            if not stripped:
                continue
            try:
                message = parse_json_message(stripped)
            except UnicodeDecodeError as exc:
                self._write_response(
                    stdout,
                    _error_response(None, PARSE_ERROR, "mcp.parse", f"invalid UTF-8: {exc}"),
                )
                continue
            except json.JSONDecodeError as exc:
                self._write_response(
                    stdout,
                    _error_response(None, PARSE_ERROR, "mcp.parse", f"invalid JSON: {exc.msg}"),
                )
                continue
            except ValueError as exc:
                self._write_response(
                    stdout,
                    _error_response(None, PARSE_ERROR, "mcp.parse", str(exc)),
                )
                continue
            except TypeError as exc:
                self._write_response(
                    stdout,
                    _error_response(None, INVALID_REQUEST, "mcp.invalid_request", str(exc)),
                )
                continue
            response = self.handle_message(message)
            if response is not None:
                self._write_response(stdout, response)
        return 0


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="python -m donkey.mcp_server",
        description="Optional MCP stdio server adapter over donkey-cli serve (read-only by default).",
    )
    parser.add_argument("--cli", default=None, help="Path to donkey-cli (else $DONKEY_CLI or PATH).")
    parser.add_argument("--project", default=None, help="Path to a Donkey SQLite project database.")
    parser.add_argument(
        "--allow-write",
        action="store_true",
        help="Enable mutating tools against --project (requires --project).",
    )
    return parser


class _StopRequested(BaseException):
    """Raised from signal handlers to interrupt blocking stdin reads and trigger cleanup."""


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = _build_parser()
    args = parser.parse_args(argv)
    if args.allow_write and not args.project:
        sys.stderr.write("donkey mcp_server: --allow-write requires --project <database>\n")
        return 2
    if args.project and not os.path.exists(args.project):
        sys.stderr.write(f"donkey mcp_server: project database does not exist: {args.project}\n")
        return 2
    with McpServer(cli=args.cli, project=args.project, allow_write=args.allow_write) as server:
        def _handle_signal(_signum: int, _frame: Any) -> None:
            server.request_stop()
            raise _StopRequested()

        for sig_name in ("SIGTERM", "SIGINT"):
            sig = getattr(signal, sig_name, None)
            if sig is not None:
                signal.signal(sig, _handle_signal)
        try:
            return server.serve_streams(sys.stdin.buffer, sys.stdout.buffer)
        except _StopRequested:
            return 0


if __name__ == "__main__":
    sys.exit(main())
