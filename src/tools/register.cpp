#include <kompass/server.hpp>
#include <kompass/tools/add_dimension.hpp>
#include <kompass/tools/add_hatch.hpp>
#include <kompass/tools/add_text.hpp>
#include <kompass/tools/configure_sheet.hpp>
#include <kompass/tools/document_close.hpp>
#include <kompass/tools/document_create.hpp>
#include <kompass/tools/document_info.hpp>
#include <kompass/tools/document_open.hpp>
#include <kompass/tools/document_save.hpp>
#include <kompass/tools/draw_arc.hpp>
#include <kompass/tools/draw_circle.hpp>
#include <kompass/tools/draw_polyline.hpp>
#include <kompass/tools/export_drawing.hpp>
#include <kompass/tools/kompas_status.hpp>
#include <kompass/tools/object_delete.hpp>
#include <kompass/tools/objects_list.hpp>
#include <kompass/tools/set_title_block.hpp>
namespace kompass {
void register_tools(Server &server, IKompasAdapter &adapter) {
  server.register_tool(std::make_unique<KompasStatusTool>(adapter));
  server.register_tool(std::make_unique<DocumentCreateTool>(adapter));
  server.register_tool(std::make_unique<DocumentInfoTool>(adapter));
  server.register_tool(std::make_unique<DocumentOpenTool>(adapter));
  server.register_tool(std::make_unique<DocumentSaveTool>(adapter));
  server.register_tool(std::make_unique<DocumentCloseTool>(adapter));
  server.register_tool(std::make_unique<ObjectsListTool>(adapter));
  server.register_tool(std::make_unique<ObjectDeleteTool>(adapter));
  server.register_tool(std::make_unique<DrawCircleTool>(adapter));
  server.register_tool(std::make_unique<DrawPolylineTool>(adapter));
  server.register_tool(std::make_unique<DrawArcTool>(adapter));
  server.register_tool(std::make_unique<AddDimensionTool>(adapter));
  server.register_tool(std::make_unique<ConfigureSheetTool>(adapter));
  server.register_tool(std::make_unique<AddTextTool>(adapter));
  server.register_tool(std::make_unique<AddHatchTool>(adapter));
  server.register_tool(std::make_unique<SetTitleBlockTool>(adapter));
  server.register_tool(std::make_unique<ExportDrawingTool>(adapter));
}
} // namespace kompass
