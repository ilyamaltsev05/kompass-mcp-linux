#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DrawPolylineTool final : public AdapterTool {
public:
  explicit DrawPolylineTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
