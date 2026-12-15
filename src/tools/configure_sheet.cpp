#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/configure_sheet.hpp>
#include <numbers>
#include <set>
namespace kompass {
ConfigureSheetTool::ConfigureSheetTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("configure_sheet"), adapter) {}
Json ConfigureSheetTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    document(input, true, true);
    return adapter_.configure_sheet(input);
  });
}
} // namespace kompass
