#include <algorithm>
#include <cmath>
#include <iomanip>
#include <kompass/schemas.hpp>
#include <kompass/tools/export_drawing.hpp>
#include <numbers>
#include <set>
#include <sstream>

#include <kompass/png.hpp>
namespace kompass {
ExportDrawingTool::ExportDrawingTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("export_drawing"), adapter) {}
Json ExportDrawingTool::execute(const Json &input) {
  Json image_data;
  auto reply = run(input, [&]() -> Json {
    if (input.at("width").get<std::uint64_t>() * input.at("height").get<std::uint64_t>() > 33554432)
      invalid("Изображение ограничено 33554432 пикселями.");
    document(input);
    auto args = input;
    args["dpi"] = input.value("dpi", 96);
    args["background"] = input.value("background", std::string{"white"});
    args["overwrite"] = input.value("overwrite", false);
    if (input.contains("path")) {
      auto path = checked_path(input.at("path"));
      if (!path.ends_with(".png"))
        invalid("Путь экспорта должен иметь расширение .png.");
      if (adapter_.path_exists(path) && !args.at("overwrite").get<bool>())
        throw ToolError("FILE_EXISTS", "Файл экспорта уже существует.",
                        "Выберите другой путь или задайте overwrite: true.");
      args["path"] = path;
    }
    auto result = adapter_.export_drawing(args);
    if (!result.contains("data") || !result.at("data").is_string() ||
        result.value("width", Json{}) != input.at("width") ||
        result.value("height", Json{}) != input.at("height"))
      throw ToolError("EXPORT_FAILED", "Экспорт не вернул изображение запрошенного размера.",
                      "Проверьте адаптер экспорта.");
    image_data = result.at("data");
    validate_png(image_data.get<std::string>(), input.at("width").get<unsigned>(),
                 input.at("height").get<unsigned>());
    result.erase("data");
    return result;
  });
  if (!reply.at("isError").get<bool>())
    reply["content"].push_back(
        {{"type", "image"}, {"mimeType", "image/png"}, {"data", image_data}});
  return reply;
}
} // namespace kompass
