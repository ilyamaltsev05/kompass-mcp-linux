import selectors
import subprocess

import pytest


def pytest_addoption(parser):
    parser.addoption("--server", required=True)
    parser.addoption("--production-server", required=True)


@pytest.fixture
def endpoint(request):
    processes = []

    def start(*options, production=False):
        binary = request.config.getoption("--production-server" if production else "--server")
        process = subprocess.Popen([binary, "0", *options], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        processes.append(process)
        with selectors.DefaultSelector() as selector:
            selector.register(process.stdout, selectors.EVENT_READ)
            if not selector.select(timeout=10):
                pytest.fail("HTTP-сервер не запустился за 10 секунд.")
        url = process.stdout.readline().strip()
        assert url.startswith("http://127.0.0.1:") and url.endswith("/mcp"), url
        return url

    yield start
    for process in processes:
        process.terminate()
        try:
            process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            pytest.fail("Сервер не завершился после SIGTERM.")
        assert process.returncode == 0, process.stderr.read()
