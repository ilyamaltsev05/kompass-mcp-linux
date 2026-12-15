#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DocumentInfoTool final : public AdapterTool {
public:
  explicit DocumentInfoTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
