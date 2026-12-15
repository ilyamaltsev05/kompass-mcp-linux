#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DrawCircleTool final : public AdapterTool {
public:
  explicit DrawCircleTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
