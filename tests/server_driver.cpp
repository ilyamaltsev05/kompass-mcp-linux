#include <iostream>
#include <kompass/server.hpp>
using namespace kompass;
namespace {
class Probe final : public ITool {
  std::string name_;
  std::string behavior_;
  Json &calls_;

public:
  Probe(std::string name, std::string behavior, Json &calls)
      : ITool({{"name", name},
               {"description", "Стаб серверного инструмента."},
               {"inputSchema",
                {{"type", "object"},
                 {"properties", {{"value", {{"type", "integer"}}}}},
                 {"required", {"value"}},
                 {"additionalProperties", false}}},
               {"outputSchema",
                {{"type", "object"},
                 {"properties", {{"value", {{"type", "integer"}}}}},
                 {"required", {"value"}},
                 {"additionalProperties", false}}}}),
        name_(std::move(name)), behavior_(std::move(behavior)), calls_(calls) {}
  Json execute(const Json &arguments) override {
    calls_.at(name_).push_back(arguments);
    if (behavior_ == "tool_error")
      throw ToolError("SAVE_FAILED", "Отказ стаба SDK.", "Проверьте путь.");
    if (behavior_ == "runtime_error")
      throw std::runtime_error("Отказ обработчика.");
    if (behavior_ == "empty")
      return Json::object();
    const Json result = behavior_ == "bad_output" ? Json{{"value", "wrong"}} : arguments;
    return {{"isError", false},
            {"structuredContent", result},
            {"content", Json::array({{{"type", "text"}, {"text", result.dump()}}})}};
  }
};
} // namespace
int main() {
  try {
    Json request;
    std::cin >> request;
    Json calls = {{"alpha", Json::array()}, {"beta", Json::array()}};
    Server server;
    server.register_tool(
        std::make_unique<Probe>("alpha", request.value("behavior", std::string{}), calls));
    server.register_tool(std::make_unique<Probe>("beta", "", calls));
    bool duplicate = false, null_tool = false;
    try {
      server.register_tool(std::make_unique<Probe>("alpha", "", calls));
    } catch (const std::invalid_argument &) {
      duplicate = true;
    }
    try {
      server.register_tool(nullptr);
    } catch (const std::invalid_argument &) {
      null_tool = true;
    }
    Json replies = Json::array();
    for (const auto &message : request.at("messages"))
      replies.push_back(server.handle(message).value_or(Json(nullptr)));
    std::cout << Json({{"replies", replies},
                       {"calls", calls},
                       {"duplicate_rejected", duplicate},
                       {"null_rejected", null_tool}})
                     .dump()
              << '\n';
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
