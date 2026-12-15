#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DocumentOpenTool final : public AdapterTool {
public:
  explicit DocumentOpenTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
