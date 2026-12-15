#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/object_delete.hpp>
#include <numbers>
#include <set>
namespace kompass {
ObjectDeleteTool::ObjectDeleteTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("object_delete"), adapter) {}
Json ObjectDeleteTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true);
    auto item = object(input, input.at("object_id"));
    if (!item.at("dependents").empty())
      throw ToolError("DEPENDENCY_EXISTS", "На объект ссылаются размеры или штриховки.",
                      "Сначала удалите зависимые объекты.",
                      {{"dependent_ids", item.at("dependents")}});
    return adapter_.delete_object(input);
  });
}
} // namespace kompass
