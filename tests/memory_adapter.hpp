#pragma once
#include <kompass/adapter.hpp>
#include <set>
namespace kompass::tests {
// This backend exists only in the HTTP test executable. No native CAD files.
class MemoryAdapter final : public IKompasAdapter {
  Json documents_ = Json::object();
  Json objects_ = Json::object();
  std::set<std::string> paths_;
  unsigned document_sequence_ = 0, object_sequence_ = 0, revision_ = 0;

public:
  bool unavailable = false;
  Json status() override {
    if (unavailable)
      return IKompasAdapter::status();
    Json documents = Json::array();
    for (const auto &[id, doc] : documents_.items())
      documents.push_back({{"document_id", id}, {"kind", doc.at("kind")}});
    return {{"connected", true},
            {"version", "test-stub"},
            {"reason", nullptr},
            {"capabilities",
             {"document_create", "document_info", "draw_circle", "document_save", "objects_list"}},
            {"documents", documents}};
  }
  Json document_info(const std::string &id) override {
    if (!documents_.contains(id))
      throw ToolError("DOCUMENT_NOT_FOUND", "Документ не найден.", "Перечитайте kompas_status.");
    return documents_.at(id);
  }
  Json object_info(const std::string &document, const std::string &id) override {
    if (!objects_.contains(id) || objects_.at(id).at("document_id") != document)
      throw ToolError("OBJECT_NOT_FOUND", "Объект не принадлежит документу.",
                      "Перечитайте objects_list.");
    auto item = objects_.at(id);
    item["dependents"] = Json::array();
    return item;
  }
  bool path_exists(const std::string &path) override { return paths_.contains(path); }
  Json create_document(const Json &args) override {
    const auto id = "doc-" + std::to_string(++document_sequence_);
    Json sheet = nullptr;
    if (args.at("kind") == "drawing")
      sheet = {{"format", "A4"}, {"orientation", "portrait"}, {"layout_style", "standard"}};
    Json doc = {{"document_id", id},
                {"kind", args.at("kind")},
                {"path", nullptr},
                {"modified", false},
                {"read_only", false},
                {"units", "mm"},
                {"sheet", sheet},
                {"view",
                 {{"view_id", id + "-view"},
                  {"layer_id", id + "-layer"},
                  {"scale", 1.0},
                  {"position", {{"x", 0}, {"y", 0}}}}}};
    documents_[id] = doc;
    ++revision_;
    return doc;
  }
  Json draw_circle(const Json &args) override {
    const auto document = args.at("document_id").get<std::string>();
    document_info(document);
    const auto id = "object-" + std::to_string(++object_sequence_);
    Json item = {{"object_id", id},
                 {"type", "circle"},
                 {"line_style", args.at("line_style")},
                 {"geometry", {{"center", args.at("center")}, {"radius", args.at("radius")}}}};
    Json stored = item;
    stored["document_id"] = document;
    stored["details_available"] = true;
    stored["dependencies"] = Json::array();
    objects_[id] = stored;
    documents_.at(document)["modified"] = true;
    ++revision_;
    return {{"document_id", document}, {"objects", Json::array({item})}};
  }
  Json save_document(const Json &args) override {
    const auto document = args.at("document_id").get<std::string>();
    auto doc = document_info(document);
    const auto path = args.at("path").get<std::string>();
    if (path.starts_with("/denied/"))
      throw ToolError("SAVE_FAILED", "Отказ стаба сохранения.", "Выберите доступный путь.");
    doc["path"] = path;
    doc["modified"] = false;
    documents_.at(document) = doc;
    paths_.insert(path);
    ++revision_;
    return {{"document_id", document}, {"path", path}};
  }
  Json list_objects(const Json &args) override {
    Json objects = Json::array();
    for (const auto &item : objects_)
      if (item.at("document_id") == args.at("document_id"))
        objects.push_back(item);
    return {{"revision", std::to_string(revision_)}, {"objects", objects}};
  }
};
} // namespace kompass::tests
