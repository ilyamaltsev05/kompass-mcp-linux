#include <iostream>
#include <kompass/server.hpp>
#include <limits>

using namespace kompass;
class Probe final : public ITool {
public:
  int calls = 0;
  Probe()
      : ITool({{"name", "probe"},
               {"description", "Проверка каркаса."},
               {"inputSchema",
                {{"type", "object"},
                 {"properties", {{"n", {{"type", "number"}}}}},
                 {"required", {"n"}},
                 {"additionalProperties", false}}},
               {"outputSchema",
                {{"type", "object"},
                 {"properties", {{"n", {{"type", "number"}}}}},
                 {"required", {"n"}}}}}) {}
  Json execute(const Json &a) override {
    return checked(a, [&] {
      ++calls;
      return a;
    });
  }
};
void check(bool value) {
  if (!value)
    throw std::runtime_error("Проверка каркаса не прошла.");
}
int main() {
  try {
    Server server;
    auto probe = std::make_unique<Probe>();
    auto *observed = probe.get();
    server.register_tool(std::move(probe));
    check(server.list_tools().at("tools").size() == 1);
    check(!server.call_tool("probe", {{"n", 2}}).at("isError").get<bool>());
    check(server.call_tool("probe", {{"n", "bad"}}).at("isError").get<bool>());
    check(server.call_tool("probe", {{"n", std::numeric_limits<double>::infinity()}})
              .at("isError")
              .get<bool>());
    check(server.call_tool("probe", {{"n", std::numeric_limits<double>::quiet_NaN()}})
              .at("isError")
              .get<bool>());
    check(observed->calls == 1);
    bool duplicate = false, unknown = false, null_tool = false;
    try {
      server.register_tool(std::make_unique<Probe>());
    } catch (const std::invalid_argument &) {
      duplicate = true;
    }
    try {
      server.call_tool("missing", Json::object());
    } catch (const std::invalid_argument &) {
      unknown = true;
    }
    try {
      server.register_tool(nullptr);
    } catch (const std::invalid_argument &) {
      null_tool = true;
    }
    check(duplicate && unknown && null_tool);
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
