#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/document_close.hpp>
#include <numbers>
#include <set>
namespace kompass {
DocumentCloseTool::DocumentCloseTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("document_close"), adapter) {}
Json DocumentCloseTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    auto doc = document(input);
    if (doc.at("modified").get<bool>() && !input.value("discard_changes", false))
      throw ToolError("UNSAVED_CHANGES", "В документе есть несохранённые изменения.",
                      "Сохраните документ или задайте discard_changes: true.");
    auto args = input;
    args["discard_changes"] = input.value("discard_changes", false);
    return adapter_.close_document(args);
  });
}
} // namespace kompass
