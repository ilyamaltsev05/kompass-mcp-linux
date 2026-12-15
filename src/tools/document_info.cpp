#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/document_info.hpp>
#include <numbers>
#include <set>
namespace kompass {
DocumentInfoTool::DocumentInfoTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("document_info"), adapter) {}
Json DocumentInfoTool::execute(const Json &input) {
  return run(input, [&]() -> Json { return document(input); });
}
} // namespace kompass
