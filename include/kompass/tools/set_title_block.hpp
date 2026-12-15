#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class SetTitleBlockTool final : public AdapterTool {
public:
  explicit SetTitleBlockTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
