#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/add_text.hpp>
#include <numbers>
#include <set>
namespace kompass {
AddTextTool::AddTextTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("add_text"), adapter) {}
Json AddTextTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true);
    return adapter_.add_text(input);
  });
}
} // namespace kompass
