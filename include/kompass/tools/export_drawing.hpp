#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class ExportDrawingTool final : public AdapterTool {
public:
  explicit ExportDrawingTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
