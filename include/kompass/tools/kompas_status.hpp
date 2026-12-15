#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class KompasStatusTool final : public AdapterTool {
public:
  explicit KompasStatusTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
