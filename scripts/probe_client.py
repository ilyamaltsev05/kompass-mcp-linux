"""Минимальная совместимость C++/.so с официальным MCP-клиентом по HTTP."""

import argparse
import asyncio
from datetime import timedelta
import selectors
import subprocess

from mcp import ClientSession
from mcp.client.streamable_http import streamable_http_client


async def check(url):
    async with streamable_http_client(url) as (read, write, _):
        async with ClientSession(read, write, read_timeout_seconds=timedelta(seconds=5)) as session:
            initialized = await session.initialize()
            assert initialized.protocolVersion == "2025-11-25"
            assert initialized.capabilities.tools is not None
            await session.send_ping()
            tools = await session.list_tools()
            assert [tool.name for tool in tools.tools] == ["echo"]
            result = await session.call_tool("echo", {"value": "Привет из MCP"})
            assert not result.isError
            assert result.structuredContent == {"value": "Привет из MCP"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--server", required=True)
    args = parser.parse_args()
    process = subprocess.Popen([args.server, "0"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        with selectors.DefaultSelector() as selector:
            selector.register(process.stdout, selectors.EVENT_READ)
            if not selector.select(timeout=10):
                raise RuntimeError("Прототип не запустился за 10 секунд.")
        url = process.stdout.readline().strip()
        assert url.startswith("http://127.0.0.1:") and url.endswith("/mcp"), url
        asyncio.run(asyncio.wait_for(check(url), timeout=15))
    finally:
        process.terminate()
        try:
            process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
        if process.returncode not in (0, -15):
            raise RuntimeError(process.stderr.read())
    print("MCP 1.26.0: initialize → ping → tools/list → echo через C++/.so и HTTP: OK")


if __name__ == "__main__":
    main()
