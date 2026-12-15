#include <algorithm>
#include <cmath>
#include <iomanip>
#include <kompass/hatch_geometry.hpp>
#include <kompass/schemas.hpp>
#include <kompass/tools/add_hatch.hpp>
#include <numbers>
#include <set>
#include <sstream>

namespace kompass {
AddHatchTool::AddHatchTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("add_hatch"), adapter) {}
Json AddHatchTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true);
    std::set<std::string> ids;
    std::vector<std::vector<Json>> contours;
    auto resolve = [&](const Json &boundary) {
      std::vector<Json> items;
      for (const auto &id : boundary) {
        if (!ids.insert(id.get<std::string>()).second)
          invalid("Объект повторяется в границах штриховки.");
        items.push_back(object(input, id));
      }
      contours.push_back(std::move(items));
    };
    resolve(input.at("outer"));
    for (const auto &hole : input.at("inner"))
      resolve(hole);
    auto args = input;
    args["resolved_contours"] = validate_hatch_contours(contours);
    return adapter_.add_hatch(args);
  });
}
} // namespace kompass
