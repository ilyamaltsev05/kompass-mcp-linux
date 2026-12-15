#include <algorithm>
#include <cmath>
#include <kompass/schemas.hpp>
#include <kompass/tools/document_open.hpp>
#include <numbers>
#include <set>
namespace kompass {
DocumentOpenTool::DocumentOpenTool(IKompasAdapter &adapter)
    : AdapterTool(schema_catalog().at("document_open"), adapter) {}
Json DocumentOpenTool::execute(const Json &input) {
  return run(input, [&]() -> Json {
    auto args = input;
    args["path"] = checked_path(input.at("path"));
    args["read_only"] = input.value("read_only", false);
    check_native_extension(args.at("path"), "");
    connected();
    return adapter_.open_document(args);
  });
}
} // namespace kompass
