#pragma once
#include <kompass/tool.hpp>
#include <mutex>

namespace kompass {
// DTOs use JSON; these methods are project contracts, not signatures from KsAPI.
// A concrete SDK adapter must enforce document ownership, SDK thread affinity,
// atomic file replacement and report partial mutation/cleanup through ToolError.
class IKompasAdapter {
public:
  virtual ~IKompasAdapter() = default;
  std::mutex operation_mutex;
  virtual Json status();
  virtual Json document_info(const std::string &document_id);
  virtual Json object_info(const std::string &document_id, const std::string &object_id);
  virtual bool path_exists(const std::string &path);
  virtual Json create_document(const Json &arguments);
  virtual Json open_document(const Json &arguments);
  virtual Json save_document(const Json &arguments);
  virtual Json close_document(const Json &arguments);
  virtual Json list_objects(const Json &arguments);
  virtual Json delete_object(const Json &arguments);
  virtual Json draw_circle(const Json &arguments);
  virtual Json draw_polyline(const Json &arguments);
  virtual Json draw_arc(const Json &arguments);
  virtual Json add_dimension(const Json &arguments);
  virtual Json configure_sheet(const Json &arguments);
  virtual Json add_text(const Json &arguments);
  virtual Json add_hatch(const Json &arguments);
  virtual Json set_title_block(const Json &arguments);
  virtual Json export_drawing(const Json &arguments);
};

class AdapterTool : public ITool {
public:
  AdapterTool(Json description, IKompasAdapter &adapter);

protected:
  IKompasAdapter &adapter_;
  Json run(const Json &input, const std::function<Json()> &operation) const;
  void connected() const;
  Json document(const Json &input, bool writable = false, bool sheet = false) const;
  Json object(const Json &input, const std::string &object_id) const;
};
std::string checked_path(const std::string &path);
void check_native_extension(const std::string &path, const std::string &kind);
} // namespace kompass
