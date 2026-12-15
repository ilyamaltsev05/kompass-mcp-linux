#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/add_dimension.hpp>
#include <numbers>
#include <set>
namespace kompass {
AddDimensionTool::AddDimensionTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("add_dimension"), adapter) {}
Json AddDimensionTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true);
    auto args = input;
    Json references = Json::array();
    auto line = [&](const std::string &id) -> std::pair<Json, Json> {
      auto item = object(input, id);
      references.push_back(id);
      const auto &g = item.at("geometry");
      if (item.at("type") == "line")
        return {g.at("start"), g.at("end")};
      if (item.at("type") == "polyline" && !g.at("closed").get<bool>() &&
          g.at("points").size() == 2)
        return {g.at("points").at(0), g.at("points").at(1)};
      invalid("Опорой должен быть отрезок или открытая полилиния из двух точек.");
    };
    auto delta = [](const Json &a, const Json &b) {
      return std::pair<double, double>{b.at("x").get<double>() - a.at("x").get<double>(),
                                       b.at("y").get<double>() - a.at("y").get<double>()};
    };
    const auto kind = input.at("kind").get<std::string>();
    double value = 0;
    if (kind == "linear") {
      auto support = input.contains("object_id")
                         ? line(input.at("object_id"))
                         : std::pair<Json, Json>{input.at("p1"), input.at("p2")};
      auto [dx, dy] = delta(support.first, support.second);
      const auto &direction = input.at("direction");
      value = direction == "horizontal" ? std::abs(dx)
              : direction == "vertical" ? std::abs(dy)
                                        : std::hypot(dx, dy);
      args["p1"] = support.first;
      args["p2"] = support.second;
    } else if (kind == "radial" || kind == "diameter") {
      auto item = object(input, input.at("object_id"));
      if (item.at("type") != "circle" && item.at("type") != "arc")
        invalid("Опора размера должна быть окружностью или дугой.");
      references.push_back(input.at("object_id"));
      value = item.at("geometry").at("radius").get<double>() * (kind == "diameter" ? 2 : 1);
    } else {
      std::pair<double, double> a, b;
      if (input.contains("object_ids")) {
        auto first = line(input.at("object_ids").at(0));
        auto second = line(input.at("object_ids").at(1));
        a = delta(first.first, first.second);
        b = delta(second.first, second.second);
      } else {
        a = delta(input.at("vertex"), input.at("first"));
        b = delta(input.at("vertex"), input.at("second"));
      }
      const auto alen = std::hypot(a.first, a.second), blen = std::hypot(b.first, b.second);
      if (!(alen > 0) || !(blen > 0) || !std::isfinite(alen) || !std::isfinite(blen))
        invalid("Направления угла должны иметь конечную ненулевую длину.");
      value = std::acos(std::clamp((a.first / alen) * (b.first / blen) +
                                       (a.second / alen) * (b.second / blen),
                                   -1.0, 1.0)) *
              180 / std::numbers::pi;
    }
    if (!(value > 0) || !std::isfinite(value))
      invalid("Размер должен иметь конечный положительный номинал.");
    args["references"] = references;
    args["nominal_value"] = value;
    auto result = adapter_.add_dimension(args);
    if (result.contains("objects") && result.at("objects").is_array() &&
        result.at("objects").size() == 1) {
      const auto &geometry = result.at("objects").at(0).at("geometry");
      if (geometry.at("kind") != kind ||
          std::abs(geometry.at("value").get<double>() - value) > 1e-6 * std::max(1.0, value))
        throw ToolError("ADAPTER_ERROR", "Прочитанный размер не совпадает с геометрией.",
                        "Перечитайте созданный объект и проверьте адаптер.",
                        {{"adapter_result", result}, {"expected_value", value}});
    }
    return result;
  });
}
} // namespace kompass
