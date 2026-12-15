import json
import subprocess

import jsonschema
import pytest


def pytest_addoption(parser):
    parser.addoption("--driver", required=True)
    parser.addoption("--rpc-driver")


@pytest.fixture
def driver(request):
    def run(commands, setup=None):
        result = subprocess.run(
            [request.config.getoption("--driver")],
            input=json.dumps({"commands": commands, "setup": setup or {}}),
            text=True, capture_output=True, check=True,
        )
        return json.loads(result.stdout)
    return run


@pytest.fixture
def doc():
    return {
        "document_id": "doc-1", "kind": "drawing", "path": None,
        "modified": False, "read_only": False, "units": "mm",
        "view": {"view_id": "view-1", "layer_id": "layer-1", "scale": 1.0,
                 "position": {"x": 0.0, "y": 0.0}},
        "sheet": {"format": "A4", "orientation": "portrait", "layout_style": "standard"},
    }


@pytest.fixture
def call(driver, doc):
    def run(name, arguments, result=None, method=None, setup=None):
        config = {"documents": {"doc-1": doc}, "results": {}}
        config.update(setup or {})
        if result is not None:
            config.setdefault("results", {})[method or name] = result
        data = driver([{"tool": name, "arguments": arguments}, {"describe": True}], config)
        reply = data["replies"][0]
        schema = next(x for x in data["replies"][1]["tools"] if x["name"] == name)
        if not reply["isError"]:
            jsonschema.validate(reply["structuredContent"], schema["outputSchema"])
        return reply, data["calls"]
    return run


def error_code(reply):
    assert reply["isError"] is True
    error = json.loads(reply["content"][0]["text"])
    assert error["message"] and error["remedy"]
    return error["code"]
