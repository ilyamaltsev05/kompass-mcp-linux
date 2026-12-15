#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class AddTextTool final : public AdapterTool {
public:
  explicit AddTextTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
