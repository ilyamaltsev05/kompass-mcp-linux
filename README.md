# kompass-mcp-linux

HTTP MCP сервер для работы с КОМПАС в Linux: управление файлами чертежей
и инструменты рисования для AI агентов. Язык реализации — C++20.

Реализуется библиотека инструментов и независимый от транспорта каркас сервера.
Реализован stateless Streamable HTTP (MCP 2025-11-25); адаптера KsAPI пока нет.
Стабы используются только в тестах и не создают файлов КОМПАС.

## Документация

- [Функциональные требования](docs/requirements.md).
- Архитектура: [PlantUML](docs/arch.puml), [диаграмма компонентов](docs/arch.svg).
- [Инструкции для агентов](AGENTS.md).
- [Устройство реализации и граница SDK](docs/tool-implementation.md).

## Сборка и тестирование без КОМПАС

Нужны C++20-компилятор, Git и Python 3.12+. После установки зависимостей
из следующего раздела:

```bash
export PATH="$PWD/.venv/bin:$PATH"
.venv/bin/cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
.venv/bin/cmake --build build --parallel 2
.venv/bin/ctest --test-dir build --output-on-failure
```

CMake загружает nlohmann/json 3.11.3 (MIT) и json-schema-validator 2.3.0 (MIT)
по закреплённым URL с проверкой SHA256. Первая конфигурация требует сети.
Собирается статическая библиотека `kompass_tools` с PIC для будущего включения в `.so`.
Исполняемый `tool_test_driver` — исключительно тестовый драйвер со стабом адаптера.
CTest запускает pytest: проверяются реальные C++-обработчики и JSON-контракты,
а обращения к SDK заменены стабами. Установка КОМПАС для этих тестов не нужна.
Отдельный тест `transport-prototype` проверяет HTTP официальным MCP-клиентом.
Это не проверка SDK или сохранения настоящего `.cdw`/`.frw`.

## Проверки репозитория

Нужны Git и Python 3.12 или новее. Из корня репозитория:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/pre-commit install
.venv/bin/pre-commit run --all-files
git diff --check
```

pre-commit проверяет Markdown, YAML, JSON, маркеры конфликтов слияния,
размер добавляемых файлов, окончания строк и пробелы в конце строк.
actionlint проверяет синтаксис и выражения GitHub Actions.
Формат C++ проверяется clang-format 19.1.7; `clang-tidy` 19.1.0 анализирует
исходники проекта по `compile_commands.json` без сторонних библиотек.
Тестовый фреймворк — pytest: он проверяет контракты C++ через драйвер и JSON Schema.
Версии хуков закреплены в `.pre-commit-config.yaml`.
Первый запуск требует сети и загружает окружения хуков, включая Node.js и Go,
если подходящей версии нет на машине. Последующие запуски используют кеш.
Хуки форматирования могут исправлять файлы: просмотрите diff и запустите проверки ещё раз.

GitHub Actions выполняет тот же `pre-commit run --all-files`, сборку C++ и CTest
при push и pull request в любую ветку, а также по ручному запуску.
Интеграционный прогон в КОМПАС Linux выполняется отдельно на целевой установке.

После сборки статический анализ запускается так:

```bash
.venv/bin/python scripts/check_cpp.py tidy --build-dir build
```

## Запуск HTTP MCP

```bash
build/kompass_mcp 8000
```

Эндпоинт — `http://127.0.0.1:8000/mcp`, transport — Streamable HTTP.
Порт `0` выбирает свободный порт и печатает фактический URL.
Регистрируются все 17 инструментов; без SDK `kompas_status` сообщает
`connected: false`, документные операции дают `KOMPAS_UNAVAILABLE`.
Тестовые документы и геометрия в обычном исполняемом сервере не имитируются.
SIGINT/SIGTERM останавливает приём запросов и завершает HTTP-потоки.
[Выбор транспорта](docs/http-transport.md), [контракт сервера](src/mcp/README.md).

## Проверки сервера и HTTP

```bash
.venv/bin/ctest --test-dir build -R '^(core|tools)$' --output-on-failure
.venv/bin/ctest --test-dir build -R '^(transport-prototype|http-integration)$' --output-on-failure
```

Первая группа проверяет C++ и JSON-RPC без сетевого сокета и КОМПАС.
Вторая открывает настоящие loopback-сокеты и использует официальный Python
MCP-клиент. Интеграционный драйвер запускает штатный сервер и все штатные тулы,
заменяя только `IKompasAdapter` тестовым состоянием в памяти.
Проверяется передача ID в цепочке «создать → окружность → сохранить → перечитать»,
отказы без изменения документа и HTTP-заголовки/ошибки/уведомления.
Также проверяется обычный исполняемый сервер без подключённого SDK.
Файлы `.cdw` в этих тестах не создаются; прогон в КОМПАС Linux остаётся отдельным.
