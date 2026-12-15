#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/objects_list.hpp>
#include <numbers>
#include <set>
namespace kompass {
ObjectsListTool::ObjectsListTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("objects_list"), adapter) {}
Json ObjectsListTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input);
    auto snapshot = adapter_.list_objects({{"document_id", input.at("document_id")}});
    const auto revision = snapshot.at("revision").get<std::string>();
    const auto filter = input.value("type", std::string{});
    Json items = Json::array();
    std::set<std::string> ids;
    for (auto item : snapshot.at("objects")) {
      if (item.at("document_id") != input.at("document_id"))
        throw ToolError("ADAPTER_ERROR", "Чужой объект в снимке документа.", "Проверьте адаптер.");
      const auto id = item.at("object_id").get<std::string>();
      if (!ids.insert(id).second)
        throw ToolError("ADAPTER_ERROR", "Повтор ID в снимке документа.", "Проверьте адаптер.");
      if (!filter.empty() && item.at("type") != filter)
        continue;
      item.erase("document_id");
      items.push_back(item);
    }
    std::sort(items.begin(), items.end(), [](const Json &a, const Json &b) {
      return a.at("object_id").get<std::string>() < b.at("object_id").get<std::string>();
    });
    std::size_t offset = 0;
    if (input.contains("cursor")) {
      Json cursor;
      try {
        cursor = Json::parse(input.at("cursor").get<std::string>());
      } catch (const std::exception &) {
        invalid("Некорректный cursor.");
      }
      if (!cursor.is_object() || cursor.value("document", Json{}) != input.at("document_id") ||
          cursor.value("type", Json{}) != filter || !cursor.contains("offset") ||
          !cursor.at("offset").is_number_unsigned())
        invalid("Cursor не соответствует запросу.");
      if (cursor.value("revision", Json{}) != revision)
        throw ToolError("STALE_CURSOR", "Документ изменился между страницами.",
                        "Начните чтение без cursor.");
      offset = cursor.at("offset").get<std::size_t>();
      if (offset > items.size())
        invalid("Cursor вне диапазона снимка.");
    }
    const auto end = std::min(items.size(), offset + input.value("limit", std::size_t{100}));
    Json page = Json::array();
    for (auto i = offset; i < end; ++i)
      page.push_back(items.at(i));
    Json next = nullptr;
    if (end < items.size())
      next = Json({{"document", input.at("document_id")},
                   {"type", filter},
                   {"revision", revision},
                   {"offset", end}})
                 .dump();
    return {{"document_id", input.at("document_id")}, {"objects", page}, {"next_cursor", next}};
  });
}
} // namespace kompass
