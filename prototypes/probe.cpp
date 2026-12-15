#include "probe.hpp"
#include <chrono>
#include <csignal>
#include <iostream>
#include <kompass/http.hpp>
#include <thread>
namespace {
volatile std::sig_atomic_t stopped = 0;
void stop(int) { stopped = 1; }
kompass::Json error(const kompass::Json &id, int code, const std::string &message) {
  return {{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", code}, {"message", message}}}};
}
} // namespace
int run_transport_probe(unsigned port) {
  using namespace kompass;
  const Json schema = {{"type", "object"},
                       {"properties", {{"value", {{"type", "string"}}}}},
                       {"required", {"value"}},
                       {"additionalProperties", false}};
  HttpServer http(
      [&](const Json &request) -> std::optional<Json> {
        if (!request.is_object() || request.value("jsonrpc", Json{}) != "2.0" ||
            !request.contains("method") || !request.at("method").is_string())
          return error(nullptr, -32600, "Некорректный запрос.");
        if (!request.contains("id"))
          return std::nullopt;
        const auto &id = request.at("id");
        const auto method = request.at("method").get<std::string>();
        Json result;
        if (method == "initialize")
          result = {{"protocolVersion", protocol_version},
                    {"capabilities", {{"tools", Json::object()}}},
                    {"serverInfo", {{"name", "kompass-transport-probe"}, {"version", "0.1.0"}}}};
        else if (method == "ping")
          result = Json::object();
        else if (method == "tools/list")
          result = {{"tools", Json::array({{{"name", "echo"},
                                            {"description", "Проверка выбранного транспорта."},
                                            {"inputSchema", schema},
                                            {"outputSchema", schema}}})}};
        else if (method == "tools/call") {
          const auto params = request.value("params", Json::object());
          if (params.value("name", Json{}) != "echo")
            return error(id, -32602, "Неизвестный тул.");
          const auto args = params.value("arguments", Json::object());
          try {
            validate_schema(schema, args);
          } catch (const std::exception &) {
            return error(id, -32602, "Некорректные аргументы.");
          }
          result = {{"isError", false},
                    {"structuredContent", args},
                    {"content", Json::array({{{"type", "text"}, {"text", args.dump()}}})}};
        } else
          return error(id, -32601, "Неизвестный метод.");
        return Json{{"jsonrpc", "2.0"}, {"id", id}, {"result", result}};
      },
      HttpOptions{port, {}});
  const auto bound = http.start();
  std::cout << "http://127.0.0.1:" << bound << "/mcp" << '\n' << std::flush;
  const auto previous_term = std::signal(SIGTERM, stop), previous_int = std::signal(SIGINT, stop);
  while (!stopped)
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  http.stop();
  std::signal(SIGTERM, previous_term);
  std::signal(SIGINT, previous_int);
  return 0;
}
