# `donkey-cli serve`: JSON-RPC protocol (`donkey.rpc.v1`)

Status: **implemented** for the G11-T1 method set plus the G31-T1 coverage methods below (31
methods in all). Every method in the table below works and is tested (`cli.serve_session`,
`cli.serve_project`, and the Python client's `python.rpc_client`); the write methods run only when
the server is started with a project and `--allow-write`. Fuzzed with `fuzz_rpc`, which runs the
request handling on arbitrary bytes. See `docs/IDA_GAP_LEDGER.md` G11 and G31.

## Running it

```bash
donkey-cli serve [--project <database>] [--allow-write]
```

The server reads requests from stdin and writes responses to stdout. Nothing else goes to stdout,
and it exits with 0 at end of input.

- `--project <database>` opens a project database (see `donkey-cli project save`). `annotations.list`
  reads the annotations the project holds for the open binary, and the write methods change them.
  The binary must have been saved in that project, matched by its SHA-256.
- `--allow-write` lets the write methods change the project. It needs `--project`; without it the
  server refuses to start with exit status 2. Writes go through the project's transactions, so a
  failed write changes nothing.

## Framing

- JSON-RPC 2.0. One request per line; one response per line. A line may end in LF or CRLF.
- Empty lines are ignored.
- A request line is limited to 16 MiB. A longer line is discarded to its end and answered with
  `rpc.too_large`; the next request is processed normally.
- A valid request with no `id` member is a notification: it runs, and no response is written,
  even if the method fails. A malformed request always gets a response, with `"id": null` when
  it has no usable id.
- The `id` of a response is the request's `id` (string, number or null), echoed as sent. When a
  request cannot be read well enough to find its id, the response carries `"id": null`.
- Requests are processed one at a time, in order. A method that needs analysis (below) runs to
  completion before the next request is read, so a slow analysis delays the responses after it.
- Batch requests (JSON arrays) are not supported and are answered with `rpc.invalid_request`.

Every response is valid UTF-8 JSON. Names and text taken from a binary are written with invalid
UTF-8 bytes replaced by U+FFFD.

## Session

The server holds one binary at a time. `open` loads a binary and replaces the previous one (and
drops any patches staged for the old one). The analysis runs the first time a method needs it and
is kept until the next `open` or until a boundary write drops it (below).

With a project that holds the open binary, the analysis options are derived from the project's
annotations — code starts, data ranges and function starts the user defined or removed — by the
same construction the desktop session uses, over the server's default options. Without such a
project image the defaults stand alone, as before.

Boundary writes (`make_code`, `make_data`, `define_string`, `define_string16`, `undefine`,
`function_edit`) invalidate the cached analysis at once: the next read re-analyses with the
project's edits and answers from the new result, in the same session. `analyze` forces the same
rebuild on demand and reports the outcome, for example after the project was edited by another
process. The other writes are display-only and keep the cache: project renames overlay the names
in `functions` and `decompile` immediately, and local names are applied on each `decompile`.

Addresses are JSON strings in hexadecimal (`"0x400100"`) or decimal, or JSON numbers. Responses
write addresses as hexadecimal strings.

## Methods

| Method | Parameters | Result |
|---|---|---|
| `hello` | none | `protocol` (`donkey.rpc.v1`), `tool`, `tool_version`, the implemented `methods`, the `not_implemented` names (none now), and `writes` (`enabled` only with a project and `--allow-write`, otherwise `disabled`) |
| `open` | `path` (string, required) | `path`, `format`, `architecture`, `bits`, `endian`, `file_size`, `sha256`, the counts of `sections` and `symbols`, and `partial` |
| `info` | `limit` (1 to 100000, default 1000) | `format`, `architecture`, `bits`, `endian`, `image_base`, `entry_point` (or null), `sha256`, `partial`, `sections`, `symbols_total`, `symbols` (up to `limit`), and `diagnostics` |
| `functions` | `limit` | `status` (`Complete` or `Partial`), `count`, `functions` (name, address, end_address or null, blocks, estimated, exported), and `diagnostics` |
| `strings` | `limit` | `count` and `strings` (address, file_offset, mapped, encoding, text). Strings use the default minimum length of 4 |
| `xrefs` | `address` (optional), `limit` | `count` (matching xrefs, not capped by `limit`) and `xrefs` (from, to, kind). With `address`, only xrefs to that address |
| `disasm` | `address` (required), `count` (1 to 4096, default 64) | `address` and `instructions` (address, bytes, length, mnemonic, operands, class, target or null), starting at the decoded instruction at `address` |
| `callgraph` | `limit` | `edge_count`, `edges` (caller, callee, site), `unresolved` and `orphan_sites` |
| `decompile` | `address` (required, the start of a function) | `address`, `name`, `partial`, `notes` (why the result is Partial, if it is), and `pseudocode`. Names come from the binary's debug information when it has any, as in `donkey-cli decompile`; a project rename names the function, and project local names are applied after the debug names, then project local types after the names (G12-T3), as in `donkey-cli decompile --project` |
| `annotations.list` | none; needs `--project` | `count` and `annotations` (kind, address, text) the project holds for the open binary |
| `local_types.list` | none; needs `--project` | `count` and `local_types` (function, variable, type) the project holds for the open binary; `type` is the stored declaration template (see `local_type`) |
| `rename` | `address` (required), `text` (required; empty clears it) | `method`, `address`, `text`. Needs `--project` and `--allow-write` |
| `comment` | `address` (required), `text` (required; empty clears it) | `method`, `address`, `text`. Needs `--project` and `--allow-write` |
| `type.apply` | `address` (required), `type_id` (required, a whole number; 0 clears the application), `kind` (`prototype` by default, or `data`) | `method`, `address`, `type_id`, `kind`. The type must be in the project; a prototype must name a function type. Needs `--project` and `--allow-write` |
| `make_code` | `address` (required) | `method`, `address`, `text` (`"code"`). Needs `--project` and `--allow-write` |
| `make_data` | `address` (required), `text` (required data-range form: `"<element size>:<count>"`, `"string:<bytes>"` or `"string16:<bytes>"`) | `method`, `address`, `text`. Needs `--project` and `--allow-write` |
| `define_string` | `address` (required) | `method`, `address`, `text` (`"string:<bytes>"`, the NUL-terminated string there, terminator included, within a 4096-byte scan). `rpc.not_found` when there is none. Needs `--project` and `--allow-write` |
| `define_string16` | `address` (required) | `method`, `address`, `text` (`"string16:<bytes>"`, the UTF-16LE string there). `rpc.not_found` when there is none. Needs `--project` and `--allow-write` |
| `undefine` | `address` (required) | `method`, `address`, `kind` (`data` or `code`, what was cleared or written), `text` (the data-range text written, or empty when an annotation was cleared). Needs `--project` and `--allow-write` |
| `function_edit` | `address` (required), `action` (`define`, `remove` or `clear`) | `method`, `address`, `action`, `text` (the stored annotation text). Needs `--project` and `--allow-write` |
| `local_rename` | `function` (required; `address` is accepted too), `variable` (required local key), `name` (required; empty clears it) | `method`, `function`, `variable`, `name`. The key must be `arg:<index>` or `frame:<base register>:<offset>`; the name must be a C identifier that is not a keyword. Needs `--project` and `--allow-write` |
| `bookmark` | `address` (required), `text` (required; empty clears it) | `method`, `address`, `text`. An explicit set or clear, never a toggle. Needs `--project` and `--allow-write` |
| `bytes` | `address` (required), `count` (1 to 4096, default 32) | `address`, `file_offset`, `count` (the bytes actually read, clamped at the mapped range), `hex`. `rpc.not_found` when no file-backed byte is there |
| `patch.stage` | `address` (required), `replacement` (required hex bytes, `"90 90"` or `"9090"`), `original` (optional hex bytes; must match the file, or `rpc.patch_failed`), `comment` (optional string) | `method`, `id`, `address`, `file_offset`, `original`, `replacement`, `applied` (true). Needs `--project` and `--allow-write` |
| `patch.list` | none | `count` and `patches` (id, file_offset, virtual_address or null, original, replacement, comment, applied, reverted) staged in this session |
| `patch.export` | `path` (required, the destination file), `force` (optional boolean, default false) | `method`, `path`, `sha256`, `bytes_written`, `signature_invalidated`, `warnings`. Refuses to overwrite the open binary unless `force` is true (`rpc.patch_failed`); only the destination file is written. Needs `--project` and `--allow-write` |
| `search.bytes` | `pattern` (required hex byte pairs with `??` wildcards, e.g. `"48 8b ?? 24"`), `limit` (1 to 10000, default 1000) | `count`, `truncated`, `addresses`. A bad pattern is `rpc.invalid_params` carrying `search.pattern` |
| `search.immediate` | `value` (required number or address string), `limit` | `count`, `truncated`, `addresses` (instructions whose operand text contains the number) |
| `search.text` | `pattern` (required regular expression over "mnemonic operands"), `limit` | `count`, `truncated`, `addresses`. A bad pattern is `rpc.invalid_params` carrying `search.regex` |
| `types.list` | `limit` (1 to 100000, default 1000); needs `--project` (no binary need be open) | `count` and `types` (id, name, kind, provenance, size, signed, count, target, variadic, library, declaration) in the project's type store |
| `type.applications` | `address` (optional filter), `limit`; needs `--project` | `count` and `applications` (address, kind, type_id, source) for the open binary. This is the read-back of `type.apply` |
| `local_type` | `address` (required, the start of a function), `variable` (required local key: `arg:<index>` or `frame:<base>:<offset>`), `type` (required; a type-store name or a declaration snippet such as `char *`, empty clears it) | `method`, `address`, `variable`, `type` (the stored declaration template, or null when cleared). The type is resolved against the project's type store through the bounded C declaration parser, as `donkey-cli project local-type` resolves it; an unknown or unusable type is refused. Needs `--project` and `--allow-write` |
| `analyze` | none | `status` (`Complete` or `Partial`), `partial`, `functions`, `instructions`, `diagnostics`. Forces a re-analysis with the project's annotations |

Methods that need an open binary return `rpc.no_image` until `open` succeeds. `disasm` returns
`rpc.not_found` when no decoded instruction starts at the address. `decompile` returns
`rpc.unknown_function` when no function starts at the address. The live-only namespaces are not
registered here: `ui.*` (navigation) and `debug.*` (the debugger) return `rpc.method_not_found`
from this transport and are not listed in `hello.methods` (G31-T2).

### Writes

A write method is refused with `rpc.write_disabled` unless the server has a project and was started
with `--allow-write`. The refusal says which of the two is missing. Writes are persisted to the
project database at once through the project API, with its validation;
`donkey-cli project annotations <database> <image-id>` reads them back. The write methods are
`rename`, `comment`, `bookmark`, `type.apply`, `make_code`, `make_data`, `define_string`,
`define_string16`, `undefine`, `function_edit`, `local_rename`, `local_type`, `patch.stage`
and `patch.export`.
Except for the patch methods, each one changes the project; `patch.stage`/`patch.list`/
`patch.export` keep their state in this session's patch manager, and `patch.export` writes only
its destination file.

## Coverage (G31-T1)

Every user action against its CLI `serve` method, from the code (`apps/donkey-cli/serve.cpp`
`dispatch` and `hello`). Verdicts: *Covered* = a method performs the action; *Partial* = a method
exists but a named part is missing; *Missing (live-only)* = no method here by design (the desktop
session owns it; G31-T2).

| # | User action | `serve` method(s) | Status |
|---|---|---|---|
| 1 | Open a binary; image info | `open`, `info` | Partial (no project attach/close at runtime; the project is fixed at start-up, and batch has none) |
| 2 | List functions, strings; disassemble; call graph | `functions`, `strings`, `disasm`, `callgraph` | Covered |
| 3 | Cross-references to an address | `xrefs` | Covered |
| 4 | Decompile a function | `decompile` | Partial (pseudocode text with project renames, local names and string literals; no line/source map, and the verified IR is not exposed — G31-T3) |
| 5 | Rename at an address | `rename` | Covered |
| 6 | Comment at an address | `comment` | Covered |
| 7 | Make code | `make_code` | Covered |
| 8 | Make data, array, string; undefine | `make_data`, `define_string`, `define_string16`, `undefine` | Covered |
| 9 | Define/remove a function start | `function_edit` | Covered |
| 10 | Rename a local | `local_rename` (read back through `decompile`) | Covered |
| 11 | Bookmark set/clear | `bookmark` | Covered |
| 12 | Patch bytes; read bytes; export | `bytes`, `patch.stage`, `patch.list`, `patch.export` | Covered |
| 13 | Navigate (go-to, back/forward) | — | Missing (live-only; render-thread state) |
| 14 | Search bytes / immediate / regex | `search.bytes`, `search.immediate`, `search.text` | Covered |
| 15 | Types: list, add, apply, read back, clear | `types.list`, `type.apply`, `type.applications` | Partial (adding types is `donkey-cli project type add`; no RPC method) |
| 16 | Debugger control | — | Missing (live-only; no debuggee in this transport) |
| 17 | Analysis control: re-run with user edits, cancel, options | `analyze`; boundary writes re-analyse on the next read | Partial (cancelling an in-flight analysis is a live-session action; this sequential loop cannot cancel its own request) |

## Batch mode

`donkey-cli batch <script.json>` runs a JSON array of requests in order, in one session, and
prints one JSON array of responses. The script is limited to 16 MiB. Notifications have no
response, and a malformed element gets its own error in its place. Exit status is 0 when the
script was read and run (even if some requests failed), 1 when the file is missing, is not valid
JSON, or is not an array, and 2 for a usage error.

```bash
donkey-cli batch session.json
```

## Errors

An error response has `error.code`, `error.message` and `error.data.donkey_code`. The codes below
are stable; the messages are for people and may change.

| `code` | `donkey_code` | Meaning |
|---|---|---|
| -32700 | `rpc.parse` | The line is not valid JSON. The message names the JSON error (`json.*`) |
| -32600 | `rpc.invalid_request` | Not a JSON object, `jsonrpc` is not `"2.0"`, `method` is missing or not a string, or `id` has the wrong type |
| -32600 | `rpc.too_large` | The line is over 16 MiB |
| -32601 | `rpc.method_not_found` | Unknown method |
| -32602 | `rpc.invalid_params` | A parameter is missing, has the wrong type, or is out of range |
| -32000 | `rpc.open_failed` | The file could not be loaded. The message carries the loader's code |
| -32001 | `rpc.no_image` | No binary is open |
| -32002 | (retired) | Formerly `rpc.not_implemented`; no method returns it now |
| -32003 | `rpc.write_disabled` | A write method was called without a project or without `--allow-write` |
| -32004 | `rpc.unknown_function` | `decompile` found no function at the address |
| -32005 | `rpc.analysis_failed` | The analysis, lift or format failed. The message carries its code |
| -32006 | `rpc.not_found` | `disasm` found no decoded instruction at the address |
| -32008 | `rpc.no_project` | `annotations.list`, `types.list`, `type.applications` or a write method needs a project (`--project`) |
| -32009 | `rpc.project_failed` | The project refused the read or the write. The message carries its code (for example `project.type_not_found`) |
| -32010 | `rpc.image_not_in_project` | The open binary has not been saved in the project |
| -32011 | `rpc.patch_failed` | A patch stage or export refused (original-byte mismatch, overlap, overwriting the source without `force`, an out-of-bounds offset). The message carries its code (`patch.*`) |

## Example

```text
→ {"jsonrpc":"2.0","id":1,"method":"open","params":{"path":"tests/fixtures/binaries/tiny-elf-x86_64"}}
← {"jsonrpc": "2.0", "id": 1, "result": {"path": "tests/fixtures/binaries/tiny-elf-x86_64", "format": "ELF", "architecture": "x86_64", "bits": 64, ...}}
→ {"jsonrpc":"2.0","id":2,"method":"xrefs","params":{"address":"0x400109"}}
← {"jsonrpc": "2.0", "id": 2, "result": {"count": 1, "xrefs": [{"from": "0x400104", "to": "0x400109", "kind": "call"}]}}
→ {"jsonrpc":"2.0","method":"hello"}
→ {"jsonrpc":"2.0","id":3,"method":"rename","params":{}}
← {"jsonrpc": "2.0", "id": 3, "error": {"code": -32003, "message": "rename is a write method; writes are disabled (no project, no --allow-write)", "data": {"donkey_code": "rpc.write_disabled"}}}
```

The notification (`hello` with no `id`) produces no line. The check that runs this session is
`cmake/checks/check_serve.cmake` (CTest `cli.serve_session`). `cmake/checks/check_serve_project.cmake`
(CTest `cli.serve_project`) checks decompile, the project methods, persisted writes, the refusals
and the G31-T1 coverage methods with their in-session effects.
`cmake/checks/check_batch.cmake` (CTest `cli.batch_script`) checks batch mode.

## Limits and what is not covered

- A request is read whole into memory, up to 16 MiB. A binary is loaded and analysed with the
  same bounds as the CLI; the RPC layer adds none of its own beyond the list limits.
- Lists are capped by `limit`; the caps are reported as counts where a count is cheap to give.
- The JSON reader (`include/donkey/core/json.h`) rejects duplicate object keys and nesting deeper
  than 64. It is fuzzed (`fuzz_json`).
- The transport is stdin and stdout only. There is no network transport, and no authentication,
  because the server runs with the caller's own rights on the caller's own files.

## Python client

`bindings/python/donkey` is an optional package that starts `donkey-cli serve` and wraps every
implemented method (see `bindings/python/README.md`). `Client(project=..., allow_write=True)`
starts the server with `--project` and `--allow-write`, so the write wrappers (`rename`,
`make_code`, `patch_stage` and the rest) work against that project; without them the server
refuses writes as above. It is not part of the core build; CTest runs its pytest suite
(`python.rpc_client`) only when Python and pytest are installed.
