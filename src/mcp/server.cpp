#include <kompass/server.hpp>

namespace kompass {
void Server::register_tool(std::unique_ptr<ITool> tool) {
  if (!tool)
    throw std::invalid_argument("Пустой тул.");
  for (const auto &existing : tools_)
    if (existing->describe().at("name") == tool->describe().at("name"))
      throw std::invalid_argument("Повтор имени тула.");
  tools_.push_back(std::move(tool));
}
Json Server::list_tools() const {
  auto result = Json::array();
  for (const auto &tool : tools_)
    result.push_back(tool->describe());
  return {{"tools", result}};
}
Json Server::call_tool(const std::string &name, const Json &input) {
  for (const auto &tool : tools_)
    if (tool->describe().at("name") == name)
      return tool->execute(input);
  // The protocol layer must map this to a JSON-RPC error, not isError.
  throw std::invalid_argument("Неизвестный инструмент: " + name);
}
} // namespace kompass
