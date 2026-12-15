"""Tests of the Python client against the built `donkey-cli serve` (G11-T2).

They run the real command-line tool on tests/fixtures/binaries/tiny-elf-x86_64: the same binary
and addresses as the CTest RPC check (cmake/checks/check_serve.cmake). The tool is found through
$DONKEY_CLI, which CTest sets to the built binary.
"""

import subprocess
from pathlib import Path

import pytest

from donkey import Client, RpcError, find_cli

REPO = Path(__file__).resolve().parents[3]
FIXTURE = REPO / "tests" / "fixtures" / "binaries" / "tiny-elf-x86_64"


@pytest.fixture
def client():
    with Client() as session:
        yield session


@pytest.fixture
def opened(client):
    client.open(str(FIXTURE))
    return client


def test_hello_names_the_protocol(client):
    hello = client.hello()
    assert hello["protocol"] == "donkey.rpc.v1"
    assert "functions" in hello["methods"]
    assert hello["writes"] == "disabled"


def test_open_reports_the_image(opened):
    # The response is the summary of the file that open loaded.
    info = opened.info(limit=2)
    assert info["format"] == "ELF"
    assert info["architecture"] == "x86_64"
    assert info["bits"] == 64
    assert info["entry_point"] == "0x400100"
    assert len(info["symbols"]) == 2
    assert info["symbols_total"] == 3


def test_functions_lists_the_entry_point(opened):
    functions = opened.functions(limit=5)
    assert functions["status"] == "Complete"
    names = {function["name"]: function for function in functions["functions"]}
    assert names["_start"]["address"] == "0x400100"
    assert names["_start"]["end_address"] == "0x40010c"


def test_disasm_takes_an_int_or_a_hex_string(opened):
    by_int = opened.disasm(0x400100, count=2)
    by_text = opened.disasm("0x400100", count=2)
    assert by_int == by_text
    first = by_int["instructions"][0]
    assert first["mnemonic"] == "push"
    assert first["bytes"] == "55"
    assert first["length"] == 1


def test_xrefs_to_the_callee_name_the_call_site(opened):
    xrefs = opened.xrefs(address=0x400109)
    assert xrefs["count"] == 1
    assert xrefs["xrefs"][0] == {"from": "0x400104", "to": "0x400109", "kind": "call"}


def test_callgraph_has_the_call_edge(opened):
    graph = opened.callgraph()
    assert graph["edges"] == [{"caller": "0x400100", "callee": "0x400109", "site": "0x400104"}]


def test_strings_return_the_literal(opened):
    strings = opened.strings(limit=2)
    assert strings["count"] == 1
    assert strings["strings"][0]["text"] == "hello world"


def test_a_method_before_open_is_refused_with_its_code(client):
    with pytest.raises(RpcError) as refused:
        client.info()
    assert refused.value.donkey_code == "rpc.no_image"
    assert refused.value.code == -32001


def test_a_missing_file_is_refused_with_the_loader_code(client):
    with pytest.raises(RpcError) as refused:
        client.open(str(REPO / "does-not-exist"))
    assert refused.value.donkey_code == "rpc.open_failed"
    assert "io.open_failed" in refused.value.message


def test_writes_and_project_methods_are_refused_without_a_project(opened):
    with pytest.raises(RpcError) as write:
        opened.call("rename", address="0x400100", text="entry")
    assert write.value.donkey_code == "rpc.write_disabled"
    with pytest.raises(RpcError) as annotations:
        opened.call("annotations.list")
    assert annotations.value.donkey_code == "rpc.no_project"


def test_decompile_returns_pseudocode_for_a_function(opened):
    result = opened.call("decompile", address="0x400100")
    assert result["address"] == "0x400100"
    assert "pseudocode" in result


def test_an_unknown_method_is_not_found(client):
    with pytest.raises(RpcError) as unknown:
        client.call("no.such.method")
    assert unknown.value.donkey_code == "rpc.method_not_found"


def test_allow_write_needs_a_project():
    with pytest.raises(ValueError):
        Client(allow_write=True)


def test_typed_wrappers_and_writes(tmp_path):
    # A project-capable client (G31-T1): every typed wrapper against a server started with
    # --project and --allow-write, with writes observable in the same session.
    database = tmp_path / "project.db"
    subprocess.run(
        [find_cli(), "project", "save", str(database), str(FIXTURE), "--json"],
        check=True,
        capture_output=True,
    )
    patched = tmp_path / "patched.bin"
    with Client(project=str(database), allow_write=True) as session:
        assert session.hello()["writes"] == "enabled"
        session.open(str(FIXTURE))

        assert session.decompile(0x400100)["address"] == "0x400100"
        ir = session.ir(0x400100)
        assert ir["schema"] == "donkey.ir.v1"
        assert ir["address"] == "0x400100"
        assert ir["blocks"]
        assert session.bytes(0x400100, count=1)["hex"] == "55"
        assert session.search_bytes("68 65 6c 6c 6f")["addresses"] == ["0x400180"]
        assert session.search_immediate(0x400109)["addresses"] == ["0x400104"]
        assert session.search_text("^call")["addresses"] == ["0x400104"]
        analyzed = session.analyze()
        assert analyzed["status"] == "Complete"
        assert analyzed["functions"] == 2

        # A boundary write changes the same session's answers: make the call a code start, then
        # undefine it twice (clear the code start, then the instruction as data).
        session.make_code(0x400104)
        names = {function["address"] for function in session.functions()["functions"]}
        assert "0x400104" in names
        session.undefine(0x400104)
        session.undefine(0x400104)
        with pytest.raises(RpcError) as gone:
            session.disasm(0x400104)
        assert gone.value.donkey_code == "rpc.not_found"
        session.undefine(0x400104)
        assert session.disasm(0x400104, count=1)["instructions"][0]["bytes"] == "e800000000"

        assert session.define_string(0x400180)["text"] == "string:12"
        session.bookmark(0x400100, "entry point")
        session.rename(0x400109, "helper")
        annotations = session.annotations_list()["annotations"]
        assert {"kind": "bookmark", "address": "0x400100", "text": "entry point"} in annotations
        assert {"kind": "data", "address": "0x400180", "text": "string:12"} in annotations
        renamed = {function["name"] for function in session.functions()["functions"]}
        assert "helper" in renamed

        with pytest.raises(RpcError) as keyword:
            session.local_rename(0x400100, "arg:0", "int")
        assert keyword.value.donkey_code == "rpc.invalid_params"

        with pytest.raises(RpcError) as mismatch:
            session.patch_stage(0x400100, "90", original="00")
        assert mismatch.value.donkey_code == "rpc.patch_failed"
        assert session.patch_stage(0x400100, "90")["applied"] is True
        assert session.patch_list()["count"] == 1
        with pytest.raises(RpcError) as overwrite:
            session.patch_export(str(FIXTURE))
        assert overwrite.value.donkey_code == "rpc.patch_failed"
        session.patch_export(str(patched))
        assert patched.read_bytes()[256] == 0x90
        assert FIXTURE.read_bytes()[256] == 0x55

        assert session.types_list()["count"] == 0
        session.type_apply(0x400100, 0)
        assert session.type_applications(0x400100)["count"] == 0


def test_the_server_stops_cleanly_when_the_client_closes():
    session = Client()
    session.hello()
    session.close()
    assert session._process.poll() == 0
