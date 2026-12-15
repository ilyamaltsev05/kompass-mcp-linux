#include <kompass/http.hpp>
#include <kompass/server.hpp>

namespace kompass {
namespace {
Json rpc_error(const Json &id, int code, const std::string &message) {
  return {{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", code}, {"message", message}}}};
}
Json tool_error(const ToolError &error) {
  return {{"isError", true},
          {"content", Json::array({{{"type", "text"}, {"text", error.as_json().dump()}}})}};
}
bool valid_id(const Json &id) { return id.is_string() || id.is_number_integer(); }
} // namespace
void Server::register_tool(std::unique_ptr<ITool> tool) {
  if (!tool)
    throw std::invalid_argument("Пустой тул.");
  if (has_tool(tool->describe().at("name")))
    throw std::invalid_argument("Повтор имени тула.");
  tools_.push_back(std::move(tool));
}
bool Server::has_tool(const std::string &name) const {
  for (const auto &tool : tools_)
    if (tool->describe().at("name") == name)
      return true;
  return false;
}
Json Server::list_tools() const {
  Json result = Json::array();
  for (const auto &tool : tools_)
    result.push_back(tool->describe());
  return {{"tools", result}};
}
Json Server::call_tool(const std::string &name, const Json &input) {
  std::lock_guard lock(invocation_mutex_);
  for (const auto &tool : tools_) {
    if (tool->describe().at("name") != name)
      continue;
    try {
      require_finite(input);
      validate_schema(tool->describe().at("inputSchema"), input);
    } catch (const std::exception &e) {
      return tool_error(
          ToolError("INVALID_ARGUMENT", e.what(), "Исправьте аргументы по inputSchema."));
    }
    try {
      auto result = tool->execute(input);
      try {
        if (!result.is_object() || !result.contains("content") ||
            !result.at("content").is_array() ||
            (result.contains("isError") && !result.at("isError").is_boolean()))
          throw std::runtime_error("Результат не соответствует CallToolResult.");
        for (const auto &block : result.at("content")) {
          if (!block.is_object() || !block.contains("type") || !block.at("type").is_string())
            throw std::runtime_error("Некорректный блок content.");
          const auto &type = block.at("type");
          if (type == "text" && (!block.contains("text") || !block.at("text").is_string()))
            throw std::runtime_error("Текстовый блок не содержит text.");
          if (type == "image" && (!block.contains("data") || !block.at("data").is_string() ||
                                  !block.contains("mimeType") || !block.at("mimeType").is_string()))
            throw std::runtime_error("Некорректный image-блок.");
          if (type != "text" && type != "image" && type != "resource" && type != "audio" &&
              type != "resource_link")
            throw std::runtime_error("Неизвестный тип блока content.");
        }
        if (!result.value("isError", false)) {
          require_finite(result.at("structuredContent"));
          validate_schema(tool->describe().at("outputSchema"), result.at("structuredContent"));
        }
      } catch (const std::exception &e) {
        return tool_error(ToolError("INVALID_TOOL_RESULT", e.what(),
                                    "Проверьте реализацию инструмента и перечитайте документ.",
                                    {{"tool_result", result}}));
      }
      return result;
    } catch (const ToolError &e) {
      return tool_error(e);
    } catch (const std::exception &e) {
      return tool_error(
          ToolError("OPERATION_FAILED", e.what(), "Проверьте состояние документа перед повтором."));
    }
  }
  throw std::invalid_argument("Неизвестный инструмент: " + name);
}
std::optional<Json> Server::handle(const Json &request) {
  if (!request.is_object())
    return rpc_error(nullptr, -32600, "Ожидается одиночное JSON-RPC сообщение.");
  const auto id =
      request.contains("id") && valid_id(request.at("id")) ? request.at("id") : Json(nullptr);
  if (request.value("jsonrpc", Json{}) != "2.0" ||
      (request.contains("id") && !valid_id(request.at("id"))))
    return rpc_error(nullptr, -32600, "Некорректный конверт JSON-RPC или id.");
  if (!request.contains("method")) {
    if (request.contains("id") && (request.contains("result") != request.contains("error")))
      return std::nullopt;
    return rpc_error(nullptr, -32600, "Отсутствует method.");
  }
  if (!request.at("method").is_string() || request.contains("result") || request.contains("error"))
    return rpc_error(id, -32600, "Некорректный method или смешанные поля запроса и ответа.");
  if (!request.contains("id"))
    return std::nullopt;
  const auto method = request.at("method").get<std::string>();
  const auto params = request.value("params", Json::object());
  if (!params.is_object())
    return rpc_error(id, -32602, "params должен быть объектом.");
  Json result;
  if (method == "initialize") {
    if (!params.contains("protocolVersion") || !params.at("protocolVersion").is_string() ||
        !params.contains("capabilities") || !params.at("capabilities").is_object() ||
        !params.contains("clientInfo") || !params.at("clientInfo").is_object() ||
        !params.at("clientInfo").contains("name") ||
        !params.at("clientInfo").at("name").is_string() ||
        !params.at("clientInfo").contains("version") ||
        !params.at("clientInfo").at("version").is_string())
      return rpc_error(id, -32602,
                       "initialize требует protocolVersion, capabilities и clientInfo.");
    result = {{"protocolVersion", protocol_version},
              {"capabilities", {{"tools", Json::object()}}},
              {"serverInfo", {{"name", "kompass-mcp-linux"}, {"version", "0.1.0"}}}};
  } else if (method == "ping")
    result = Json::object();
  else if (method == "tools/list") {
    if (params.contains("cursor"))
      return rpc_error(id, -32602, "tools/list возвращает полный список без cursor.");
    result = list_tools();
  } else if (method == "tools/call") {
    if (!params.contains("name") || !params.at("name").is_string())
      return rpc_error(id, -32602, "Требуется имя инструмента.");
    const auto name = params.at("name").get<std::string>();
    if (!has_tool(name))
      return rpc_error(id, -32602, "Неизвестный инструмент: " + name);
    result = call_tool(name, params.value("arguments", Json::object()));
  } else
    return rpc_error(id, -32601, "Неизвестный метод: " + method);
  return Json{{"jsonrpc", "2.0"}, {"id", id}, {"result", result}};
}
} // namespace kompass
