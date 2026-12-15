"""Настоящие C++ инструменты через HTTP; заменены только вызовы адаптера SDK."""

import asyncio
from datetime import timedelta
import json
from pathlib import Path

import httpx
from mcp import ClientSession
from mcp.client.streamable_http import streamable_http_client
import pytest

VERSION = "2025-11-25"
HEADERS = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream",
           "MCP-Protocol-Version": VERSION}


def rpc(url, method, params=None):
    request = {"jsonrpc": "2.0", "id": 1, "method": method}
    if params is not None:
        request["params"] = params
    response = httpx.post(url, json=request, headers=HEADERS, timeout=5)
    assert response.status_code == 200, response.text
    return response.json()


def tool(url, name, arguments):
    return rpc(url, "tools/call", {"name": name, "arguments": arguments})["result"]


def test_official_client_and_real_tools(endpoint, tmp_path):
    url = endpoint()
    path = str(tmp_path / "plate.cdw")

    async def scenario():
        async with streamable_http_client(url) as (read, write, session_id):
            async with ClientSession(read, write, read_timeout_seconds=timedelta(seconds=5)) as session:
                init = await session.initialize()
                assert init.protocolVersion == VERSION
                assert init.capabilities.tools.listChanged is None
                assert init.capabilities.resources is None
                assert init.capabilities.prompts is None
                assert session_id() is None
                await session.send_ping()
                tools = await session.list_tools()
                assert len(tools.tools) == 17
                assert len({item.name for item in tools.tools}) == 17
                created = await session.call_tool("document_create", {"kind": "drawing"})
                assert not created.isError
                document = created.structuredContent["document_id"]
                circle = await session.call_tool("draw_circle", {"document_id": document,
                    "center": {"x": 25, "y": 30}, "radius": 5, "line_style": "center"})
                assert not circle.isError
                object_id = circle.structuredContent["objects"][0]["object_id"]
                saved = await session.call_tool("document_save", {"document_id": document, "path": path})
                assert not saved.isError
                assert saved.structuredContent == {"document_id": document, "path": path}
                info = await session.call_tool("document_info", {"document_id": document})
                assert info.structuredContent["modified"] is False
                objects = await session.call_tool("objects_list", {"document_id": document})
                assert objects.structuredContent["objects"][0]["object_id"] == object_id
                assert objects.structuredContent["objects"][0]["geometry"] == {"center": {"x": 25, "y": 30}, "radius": 5}
                assert objects.structuredContent["objects"][0]["line_style"] == "center"
    asyncio.run(asyncio.wait_for(scenario(), 20))
    assert not Path(path).exists(), "Тестовый адаптер не должен выдавать файл стаба за файл КОМПАС."


def test_invalid_arguments_do_not_mutate(endpoint):
    url = endpoint()
    document = tool(url, "document_create", {"kind": "drawing"})["structuredContent"]["document_id"]
    failed = tool(url, "draw_circle", {"document_id": document, "center": {"x": 0, "y": 0}, "radius": 0, "line_style": "solid"})
    assert failed["isError"]
    assert json.loads(failed["content"][0]["text"])["code"] == "INVALID_ARGUMENT"
    assert tool(url, "objects_list", {"document_id": document})["structuredContent"]["objects"] == []
    assert tool(url, "document_info", {"document_id": document})["structuredContent"]["modified"] is False


def test_document_ownership(endpoint):
    url = endpoint()
    first = tool(url, "document_create", {"kind": "drawing"})["structuredContent"]["document_id"]
    second = tool(url, "document_create", {"kind": "drawing"})["structuredContent"]["document_id"]
    created = tool(url, "draw_circle", {"document_id": first, "center": {"x": 0, "y": 0}, "radius": 5, "line_style": "solid"})
    object_id = created["structuredContent"]["objects"][0]["object_id"]
    failed = tool(url, "object_delete", {"document_id": second, "object_id": object_id})
    assert failed["isError"]
    assert json.loads(failed["content"][0]["text"])["code"] == "OBJECT_NOT_FOUND"
    assert len(tool(url, "objects_list", {"document_id": first})["structuredContent"]["objects"]) == 1
    assert tool(url, "objects_list", {"document_id": second})["structuredContent"]["objects"] == []


@pytest.mark.parametrize("production", [False, True])
def test_unavailable_sdk_is_not_http_failure(endpoint, production):
    url = endpoint(*([] if production else ["--unavailable"]), production=production)
    assert rpc(url, "ping")["result"] == {}
    assert tool(url, "kompas_status", {})["structuredContent"]["connected"] is False
    failed = tool(url, "document_create", {"kind": "drawing"})
    assert failed["isError"]
    assert json.loads(failed["content"][0]["text"])["code"] == "KOMPAS_UNAVAILABLE"


def test_save_failure_retains_machine_code(endpoint):
    url = endpoint()
    document = tool(url, "document_create", {"kind": "drawing"})["structuredContent"]["document_id"]
    failed = tool(url, "document_save", {"document_id": document, "path": "/denied/test.cdw"})
    assert failed["isError"]
    assert json.loads(failed["content"][0]["text"])["code"] == "SAVE_FAILED"


@pytest.mark.parametrize("method,params,code", [("unknown", {}, -32601), ("tools/call", {"name": "missing"}, -32602)])
def test_protocol_errors_on_http(endpoint, method, params, code):
    assert rpc(endpoint(), method, params)["error"]["code"] == code


@pytest.mark.parametrize("change,status", [
    ({"Content-Type": "text/plain"}, 415), ({"Accept": "application/json"}, 406),
    ({"Accept": "application/json;q=0, text/event-stream"}, 406),
    ({"MCP-Protocol-Version": "unsupported"}, 400), ({"MCP-Protocol-Version": None}, 400),
    ({"Origin": "https://evil.example"}, 403), ({"Origin": "null"}, 403), ({"Host": "evil.example"}, 403),
])
def test_http_headers(endpoint, change, status):
    headers = {**HEADERS, **change}
    headers = {key: value for key, value in headers.items() if value is not None}
    response = httpx.post(endpoint(), headers=headers, content='{"jsonrpc":"2.0","id":1,"method":"ping"}', timeout=5)
    assert response.status_code == status


def test_notifications_and_client_responses_are_empty_202(endpoint):
    url = endpoint()
    for request in ({"jsonrpc": "2.0", "method": "notifications/initialized"}, {"jsonrpc": "2.0", "id": 1, "result": {}}):
        response = httpx.post(url, json=request, headers=HEADERS, timeout=5)
        assert response.status_code == 202
        assert response.content == b""


@pytest.mark.parametrize("payload,code", [("{", -32700), ("[]", -32600), ("null", -32600)])
def test_malformed_http_payload(endpoint, payload, code):
    response = httpx.post(endpoint(), headers=HEADERS, content=payload, timeout=5)
    assert response.status_code == 400
    assert response.json()["error"]["code"] == code


@pytest.mark.parametrize("method", ["GET", "DELETE"])
def test_no_sse_or_sessions(endpoint, method):
    response = httpx.request(method, endpoint(), headers=HEADERS, timeout=5)
    assert response.status_code == 405
    assert response.headers["allow"] == "POST"
    assert "mcp-session-id" not in response.headers


def test_body_limit(endpoint):
    response = httpx.post(endpoint(), headers=HEADERS, content=b" " * (1024*1024+1), timeout=5)
    assert response.status_code == 413


def test_allowed_origin_and_rejected_duplicate_origin(endpoint):
    url = endpoint()
    payload = '{"jsonrpc":"2.0","id":1,"method":"ping"}'
    valid = httpx.post(url, headers={**HEADERS, "Origin": url.removesuffix("/mcp")}, content=payload, timeout=5)
    assert valid.status_code == 200
    headers = [*HEADERS.items(), ("Origin", url.removesuffix("/mcp")), ("Origin", "https://evil.example")]
    invalid = httpx.post(url, headers=headers, content=payload, timeout=5)
    assert invalid.status_code == 403
