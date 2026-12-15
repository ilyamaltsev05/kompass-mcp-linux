#include <algorithm>
#include <cmath>
#include <iomanip>
#include <kompass/schemas.hpp>
#include <kompass/tools/set_title_block.hpp>
#include <numbers>
#include <set>
#include <sstream>

namespace kompass {
SetTitleBlockTool::SetTitleBlockTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("set_title_block"), adapter) {}
Json SetTitleBlockTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    auto doc = document(input, true, true);
    const auto scale = doc.at("view").at("scale").get<double>();
    if (!(scale > 0) || !std::isfinite(scale))
      throw ToolError("ADAPTER_ERROR", "Некорректный масштаб рабочего вида.",
                      "Проверьте configure_sheet.");
    auto number = [](double value) {
      std::ostringstream stream;
      stream.imbue(std::locale::classic());
      stream << std::setprecision(12) << value;
      return stream.str();
    };
    auto args = input;
    args["fields"]["scale"] = scale >= 1 ? number(scale) + ":1" : "1:" + number(1 / scale);
    return adapter_.set_title_block(args);
  });
}
} // namespace kompass
