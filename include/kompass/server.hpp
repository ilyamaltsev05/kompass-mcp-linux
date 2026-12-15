#pragma once
#include <kompass/adapter.hpp>
#include <memory>
#include <string>
#include <vector>

namespace kompass {
// Transport-independent skeleton (#10). HTTP lifecycle belongs to #28/#29.
class Server {
public:
  void register_tool(std::unique_ptr<ITool> tool);
  Json list_tools() const;
  Json call_tool(const std::string &name, const Json &input);

private:
  std::vector<std::unique_ptr<ITool>> tools_;
};
void register_tools(Server &server, IKompasAdapter &adapter);
} // namespace kompass
