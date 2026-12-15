#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/draw_arc.hpp>
#include <numbers>
#include <set>
namespace kompass {
DrawArcTool::DrawArcTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("draw_arc"), adapter) {}
Json DrawArcTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true);
    return adapter_.draw_arc(input);
  });
}
} // namespace kompass
