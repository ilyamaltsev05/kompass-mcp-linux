#pragma once
#include <kompass/adapter.hpp>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace kompass {
// Register tools before starting HTTP. Requests are stateless; invocation is serialized.
class Server {
public:
  void register_tool(std::unique_ptr<ITool> tool);
  Json list_tools() const;
  bool has_tool(const std::string &name) const;
  std::optional<Json> handle(const Json &request);
  Json call_tool(const std::string &name, const Json &input);

private:
  std::vector<std::unique_ptr<ITool>> tools_;
  std::mutex invocation_mutex_;
};
void register_tools(Server &server, IKompasAdapter &adapter);
} // namespace kompass
