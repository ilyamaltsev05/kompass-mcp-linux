#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DocumentCloseTool final : public AdapterTool {
public:
  explicit DocumentCloseTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
