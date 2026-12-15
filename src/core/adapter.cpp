#include <filesystem>
#include <kompass/adapter.hpp>
#include <utility>

namespace kompass {
namespace {
[[noreturn]] void unsupported() {
  throw ToolError("UNSUPPORTED_CAPABILITY", "Функция не реализована адаптером.",
                  "Подключите адаптер для целевой версии SDK КОМПАС Linux.");
}
} // namespace
Json IKompasAdapter::status() {
  return {{"connected", false},
          {"reason", "Адаптер КОМПАС не подключён."},
          {"version", nullptr},
          {"capabilities", Json::array()},
          {"documents", Json::array()}};
}
Json IKompasAdapter::document_info(const std::string &) { unsupported(); }
Json IKompasAdapter::object_info(const std::string &, const std::string &) { unsupported(); }
bool IKompasAdapter::path_exists(const std::string &) { unsupported(); }
Json IKompasAdapter::create_document(const Json &) { unsupported(); }
Json IKompasAdapter::open_document(const Json &) { unsupported(); }
Json IKompasAdapter::save_document(const Json &) { unsupported(); }
Json IKompasAdapter::close_document(const Json &) { unsupported(); }
Json IKompasAdapter::list_objects(const Json &) { unsupported(); }
Json IKompasAdapter::delete_object(const Json &) { unsupported(); }
Json IKompasAdapter::draw_circle(const Json &) { unsupported(); }
Json IKompasAdapter::draw_polyline(const Json &) { unsupported(); }
Json IKompasAdapter::draw_arc(const Json &) { unsupported(); }
Json IKompasAdapter::add_dimension(const Json &) { unsupported(); }
Json IKompasAdapter::configure_sheet(const Json &) { unsupported(); }
Json IKompasAdapter::add_text(const Json &) { unsupported(); }
Json IKompasAdapter::add_hatch(const Json &) { unsupported(); }
Json IKompasAdapter::set_title_block(const Json &) { unsupported(); }
Json IKompasAdapter::export_drawing(const Json &) { unsupported(); }
AdapterTool::AdapterTool(Json description, IKompasAdapter &adapter)
    : ITool(std::move(description)), adapter_(adapter) {}
Json AdapterTool::run(const Json &input, const std::function<Json()> &operation) const {
  return checked(input, [&] {
    // Serialize the entire read/validate/write sequence for a shared adapter.
    std::lock_guard lock(adapter_.operation_mutex);
    return operation();
  });
}
Json AdapterTool::document(const Json &input, bool writable, bool sheet) const {
  connected();
  auto doc = adapter_.document_info(input.at("document_id"));
  if (doc.at("document_id") != input.at("document_id"))
    throw ToolError("DOCUMENT_NOT_FOUND", "Документ не найден.", "Перечитайте kompas_status.");
  if (writable && doc.at("read_only").get<bool>())
    throw ToolError("READ_ONLY", "Документ открыт только для чтения.",
                    "Откройте документ для записи.");
  if (sheet && doc.at("kind") != "drawing")
    throw ToolError("DOCUMENT_TYPE_MISMATCH", "У фрагмента нет листа.",
                    "Используйте чертёж drawing.");
  return doc;
}
void AdapterTool::connected() const {
  auto state = adapter_.status();
  if (!state.at("connected").get<bool>())
    throw ToolError("KOMPAS_UNAVAILABLE", state.value("reason", "КОМПАС недоступен."),
                    "Запустите КОМПАС и проверьте подключение адаптера.");
}
Json AdapterTool::object(const Json &input, const std::string &object_id) const {
  auto item = adapter_.object_info(input.at("document_id"), object_id);
  if (item.at("document_id") != input.at("document_id") || item.at("object_id") != object_id)
    throw ToolError("OBJECT_NOT_FOUND", "Объект не принадлежит документу или устарел.",
                    "Перечитайте objects_list этого документа.");
  return item;
}
std::string checked_path(const std::string &path) {
  if (path.find('\0') != std::string::npos || !std::filesystem::path(path).is_absolute())
    invalid("Путь должен быть абсолютным и не содержать NUL.");
  return std::filesystem::path(path).lexically_normal().string();
}
void check_native_extension(const std::string &path, const std::string &kind) {
  const auto extension = std::filesystem::path(path).extension().string();
  if ((kind == "drawing" && extension != ".cdw") || (kind == "fragment" && extension != ".frw") ||
      (kind.empty() && extension != ".cdw" && extension != ".frw"))
    invalid("Расширение файла должно соответствовать типу документа: .cdw или .frw.");
}
} // namespace kompass
