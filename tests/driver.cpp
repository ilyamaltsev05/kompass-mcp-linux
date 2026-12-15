#include <iostream>
#include <kompass/server.hpp>

using namespace kompass;
class StubAdapter final : public IKompasAdapter {
public:
  Json setup;
  Json calls = Json::array();
  Json invoke(const std::string &method, const Json &args) {
    calls.push_back({{"method", method}, {"arguments", args}});
    if (setup.value("errors", Json::object()).contains(method)) {
      const auto &e = setup.at("errors").at(method);
      throw ToolError(e.at("code"), e.value("message", "Отказ стаба."),
                      "Проверьте состояние документа.", e.value("details", Json::object()));
    }
    return setup.value("results", Json::object()).value(method, Json::object());
  }
  Json status() override {
    if (setup.value("results", Json::object()).contains("status"))
      return invoke("status", {});
    return {{"connected", true},
            {"version", "stub"},
            {"reason", nullptr},
            {"capabilities", Json::array()},
            {"documents", Json::array()}};
  }
  Json document_info(const std::string &id) override {
    if (setup.value("results", Json::object()).contains("document_info") ||
        setup.value("errors", Json::object()).contains("document_info"))
      return invoke("document_info", {{"document_id", id}});
    auto docs = setup.value("documents", Json::object());
    if (docs.contains(id))
      return docs.at(id);
    throw ToolError("DOCUMENT_NOT_FOUND", "Документ не найден.", "Перечитайте список документов.");
  }
  Json object_info(const std::string &doc, const std::string &id) override {
    auto objects = setup.value("objects", Json::object());
    if (objects.contains(id))
      return objects.at(id);
    throw ToolError("OBJECT_NOT_FOUND", "Объект не найден.", "Перечитайте список объектов.",
                    {{"document_id", doc}, {"object_id", id}});
  }
  bool path_exists(const std::string &path) override {
    auto paths = setup.value("paths", Json::array());
    return std::find(paths.begin(), paths.end(), Json(path)) != paths.end();
  }
  Json create_document(const Json &a) override { return invoke("create_document", a); }
  Json open_document(const Json &a) override { return invoke("open_document", a); }
  Json save_document(const Json &a) override { return invoke("save_document", a); }
  Json close_document(const Json &a) override { return invoke("close_document", a); }
  Json list_objects(const Json &a) override { return invoke("list_objects", a); }
  Json delete_object(const Json &a) override { return invoke("delete_object", a); }
  Json draw_circle(const Json &a) override { return invoke("draw_circle", a); }
  Json draw_polyline(const Json &a) override { return invoke("draw_polyline", a); }
  Json draw_arc(const Json &a) override { return invoke("draw_arc", a); }
  Json add_dimension(const Json &a) override { return invoke("add_dimension", a); }
  Json configure_sheet(const Json &a) override { return invoke("configure_sheet", a); }
  Json add_text(const Json &a) override { return invoke("add_text", a); }
  Json add_hatch(const Json &a) override { return invoke("add_hatch", a); }
  Json set_title_block(const Json &a) override { return invoke("set_title_block", a); }
  Json export_drawing(const Json &a) override { return invoke("export_drawing", a); }
};
int main() {
  try {
    Json request;
    std::cin >> request;
    StubAdapter adapter;
    adapter.setup = request.value("setup", Json::object());
    Server server;
    register_tools(server, adapter);
    Json replies = Json::array();
    for (const auto &command : request.at("commands")) {
      if (command.contains("describe"))
        replies.push_back(server.list_tools());
      else
        replies.push_back(
            server.call_tool(command.at("tool"), command.value("arguments", Json::object())));
    }
    std::cout << Json({{"replies", replies}, {"calls", adapter.calls}}).dump() << '\n';
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
