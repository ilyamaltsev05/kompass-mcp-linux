#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class ObjectDeleteTool final : public AdapterTool {
public:
  explicit ObjectDeleteTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
