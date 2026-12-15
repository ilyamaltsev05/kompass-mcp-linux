#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/kompas_status.hpp>
#include <numbers>
#include <set>
namespace kompass {
KompasStatusTool::KompasStatusTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("kompas_status"), adapter) {}
Json KompasStatusTool::execute(const Json &input) {
  return run(input, [&]() -> Json { return adapter_.status(); });
}
} // namespace kompass
