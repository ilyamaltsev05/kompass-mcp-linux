#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/draw_polyline.hpp>
#include <numbers>
#include <set>
namespace kompass {
DrawPolylineTool::DrawPolylineTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("draw_polyline"), adapter) {}
Json DrawPolylineTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    const auto &points = input.at("points");
    std::set<std::pair<double, double>> vertices;
    for (std::size_t i = 0; i < points.size(); ++i) {
      const auto &p = points.at(i);
      if (i && p == points.at(i - 1))
        invalid("Соседние вершины должны различаться.");
      vertices.emplace(p.at("x").get<double>(), p.at("y").get<double>());
    }
    if (input.at("closed").get<bool>()) {
      if (vertices.size() < 3)
        invalid("Замкнутый контур требует три разные вершины.");
      if (points.front() == points.back())
        invalid("Не повторяйте первую вершину в конце.");
    }
    document(input, true);
    return adapter_.draw_polyline(input);
  });
}
} // namespace kompass
