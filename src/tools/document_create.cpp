#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/document_create.hpp>
#include <numbers>
#include <set>
namespace kompass {
DocumentCreateTool::DocumentCreateTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("document_create"), adapter) {}
Json DocumentCreateTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    connected();
    return adapter_.create_document(input);
  });
}
} // namespace kompass
