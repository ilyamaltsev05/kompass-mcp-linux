#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class ConfigureSheetTool final : public AdapterTool {
public:
  explicit ConfigureSheetTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
