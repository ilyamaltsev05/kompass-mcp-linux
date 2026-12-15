#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DocumentSaveTool final : public AdapterTool {
public:
  explicit DocumentSaveTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
