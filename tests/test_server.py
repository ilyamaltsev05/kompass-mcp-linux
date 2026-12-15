import json
import subprocess

import pytest


def message(method, params=None, id=1):
    result = {"jsonrpc": "2.0", "id": id, "method": method}
    if params is not None:
        result["params"] = params
    return result


@pytest.fixture
def rpc(request):
    def run(messages, behavior=""):
        process = subprocess.run(
            [request.config.getoption("--rpc-driver")],
            input=json.dumps({"messages": messages, "behavior": behavior}),
            text=True, capture_output=True, check=True,
        )
        return json.loads(process.stdout)
    return run


def test_registration_and_list(rpc):
    result = rpc([message("tools/list")])
    assert result["duplicate_rejected"] and result["null_rejected"]
    tools = result["replies"][0]["result"]["tools"]
    assert [tool["name"] for tool in tools] == ["alpha", "beta"]
    assert tools[0]["inputSchema"]["required"] == ["value"]
    assert tools[0]["outputSchema"]["properties"]["value"]["type"] == "integer"


@pytest.mark.parametrize("version", ["2025-11-25", "unsupported"])
def test_initialize(rpc, version):
    params = {"protocolVersion": version, "capabilities": {}, "clientInfo": {"name": "probe", "version": "1"}}
    reply = rpc([message("initialize", params, "init-id")])["replies"][0]
    assert reply["id"] == "init-id"
    assert reply["result"]["protocolVersion"] == "2025-11-25"
    assert reply["result"]["capabilities"] == {"tools": {}}
    assert reply["result"]["serverInfo"]["name"] == "kompass-mcp-linux"


def test_ping_and_notifications(rpc):
    messages = [message("ping"), {"jsonrpc": "2.0", "method": "notifications/initialized"},
                {"jsonrpc": "2.0", "method": "notifications/unknown"}]
    result = rpc(messages)
    assert result["replies"] == [{"jsonrpc": "2.0", "id": 1, "result": {}}, None, None]
    assert not result["calls"]["alpha"]


def test_dispatch_to_selected_tool(rpc):
    result = rpc([message("tools/call", {"name": "beta", "arguments": {"value": 23}}, "call-id")])
    reply = result["replies"][0]
    assert reply["id"] == "call-id"
    assert reply["result"]["structuredContent"] == {"value": 23}
    assert result["calls"] == {"alpha": [], "beta": [{"value": 23}]}


@pytest.mark.parametrize("args", [{}, {"value": "wrong"}, {"value": 1, "extra": True}, [], None])
def test_invalid_tool_arguments_never_execute(rpc, args):
    result = rpc([message("tools/call", {"name": "alpha", "arguments": args})])
    reply = result["replies"][0]["result"]
    assert reply["isError"]
    assert json.loads(reply["content"][0]["text"])["code"] == "INVALID_ARGUMENT"
    assert result["calls"] == {"alpha": [], "beta": []}


@pytest.mark.parametrize("behavior,code", [("tool_error", "SAVE_FAILED"), ("runtime_error", "OPERATION_FAILED"),
                                          ("bad_output", "INVALID_TOOL_RESULT"), ("empty", "INVALID_TOOL_RESULT")])
def test_tool_failures(rpc, behavior, code):
    result = rpc([message("tools/call", {"name": "alpha", "arguments": {"value": 1}})], behavior)
    reply = result["replies"][0]["result"]
    assert reply["isError"]
    assert json.loads(reply["content"][0]["text"])["code"] == code
    assert len(result["calls"]["alpha"]) == 1


@pytest.mark.parametrize("payload,code", [
    (message("unknown"), -32601),
    (message("tools/call", {"name": "missing"}), -32602),
    (message("tools/call", {}), -32602),
    (message("ping", []), -32602),
    (message("initialize", {}), -32602),
    (message("tools/list", {"cursor": "unsupported"}), -32602),
    ([], -32600), (None, -32600), ({}, -32600),
    ({"jsonrpc": "1.0", "id": 1, "method": "ping"}, -32600),
    ({"jsonrpc": "2.0", "id": None, "method": "ping"}, -32600),
    ({"jsonrpc": "2.0", "id": 1.5, "method": "ping"}, -32600),
    ({"jsonrpc": "2.0", "id": 1, "method": 2}, -32600),
    ({"jsonrpc": "2.0", "id": 1, "method": "ping", "result": {}}, -32600),
])
def test_protocol_errors(rpc, payload, code):
    result = rpc([payload])
    assert result["replies"][0]["error"]["code"] == code
    assert result["calls"] == {"alpha": [], "beta": []}


def test_client_response_is_accepted_without_reply(rpc):
    result = rpc([{"jsonrpc": "2.0", "id": 1, "result": {}}])
    assert result["replies"] == [None]
