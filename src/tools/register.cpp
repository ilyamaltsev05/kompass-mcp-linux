#include <kompass/server.hpp>
#include <kompass/tools/kompas_status.hpp>
namespace kompass {
void register_tools(Server &server, IKompasAdapter &adapter) {
  server.register_tool(std::make_unique<KompasStatusTool>(adapter));
}
} // namespace kompass
