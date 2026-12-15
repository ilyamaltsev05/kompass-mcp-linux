#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DrawArcTool final : public AdapterTool {
public:
  explicit DrawArcTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
