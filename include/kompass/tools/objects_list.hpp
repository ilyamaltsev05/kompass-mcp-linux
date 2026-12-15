#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class ObjectsListTool final : public AdapterTool {
public:
  explicit ObjectsListTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
