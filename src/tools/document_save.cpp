#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/document_save.hpp>
#include <numbers>
#include <set>
namespace kompass {
DocumentSaveTool::DocumentSaveTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("document_save"), adapter) {}
Json DocumentSaveTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    auto doc = document(input, true);
    auto args = input;
    const auto &current = doc.at("path");
    if (!input.contains("path") && current.is_null())
      invalid("Для нового документа требуется path.");
    const auto target = checked_path(input.contains("path") ? input.at("path").get<std::string>()
                                                            : current.get<std::string>());
    check_native_extension(target, doc.at("kind"));
    const bool own = current.is_string() && checked_path(current) == target;
    if (!own && adapter_.path_exists(target) && !input.value("overwrite", false))
      throw ToolError("FILE_EXISTS", "Файл назначения уже существует.",
                      "Выберите другой путь или явно задайте overwrite: true.");
    args["path"] = target;
    args["overwrite"] = input.value("overwrite", false);
    return adapter_.save_document(args);
  });
}
} // namespace kompass
