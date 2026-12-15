#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class AddDimensionTool final : public AdapterTool {
public:
  explicit AddDimensionTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
