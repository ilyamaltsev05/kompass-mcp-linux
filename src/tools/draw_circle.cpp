#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/draw_circle.hpp>
#include <numbers>
#include <set>
namespace kompass {
DrawCircleTool::DrawCircleTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("draw_circle"), adapter) {}
Json DrawCircleTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true);
    return adapter_.draw_circle(input);
  });
}
} // namespace kompass
