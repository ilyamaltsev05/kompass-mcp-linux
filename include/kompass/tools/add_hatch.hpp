#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class AddHatchTool final : public AdapterTool {
public:
  explicit AddHatchTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
